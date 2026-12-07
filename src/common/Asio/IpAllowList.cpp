/*
 * This file is part of the AzerothCore Project. See AUTHORS file for Copyright information
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for
 * more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program. If not, see <http://www.gnu.org/licenses/>.
 */

#include "IpAllowList.h"
#include "Tokenize.h"
#include <algorithm>

namespace
{
    std::string_view TrimSpaces(std::string_view str)
    {
        std::size_t const first = str.find_first_not_of(" \t");
        if (first == std::string_view::npos)
            return {};

        return str.substr(first, str.find_last_not_of(" \t") - first + 1);
    }

    // Scope ids are interface-local, so ranges and clients are compared without them
    boost::asio::ip::address_v6 WithoutScope(boost::asio::ip::address_v6 const& address)
    {
        return boost::asio::ip::address_v6(address.to_bytes());
    }
}

bool Acore::Net::IpAllowList::Load(std::string_view list, std::string& invalidEntry)
{
    _allowAll = true;
    _networksV4.clear();
    _networksV6.clear();

    for (std::string_view token : Acore::Tokenize(list, ',', false))
    {
        std::string const entry(TrimSpaces(token));
        if (entry.empty())
            continue;

        _allowAll = false;

        boost::system::error_code error;
        if (entry.find('/') != std::string::npos)
        {
            boost::asio::ip::network_v4 const networkV4 = boost::asio::ip::make_network_v4(entry, error);
            if (!error)
            {
                _networksV4.push_back(networkV4.canonical());
                continue;
            }

            boost::asio::ip::network_v6 const networkV6 = boost::asio::ip::make_network_v6(entry, error);
            if (!error)
            {
                AddNetworkV6(networkV6.network(), networkV6.prefix_length());
                continue;
            }
        }
        else
        {
            boost::asio::ip::address const address = boost::asio::ip::make_address(entry, error);
            if (!error)
            {
                if (address.is_v4())
                    _networksV4.emplace_back(address.to_v4(), 32);
                else
                    AddNetworkV6(address.to_v6(), 128);

                continue;
            }
        }

        invalidEntry = entry;
        _networksV4.clear();
        _networksV6.clear();
        return false;
    }

    return true;
}

void Acore::Net::IpAllowList::AddNetworkV6(boost::asio::ip::address_v6 const& address, uint16 prefixLength)
{
    // Entries inside ::ffff:0:0/96 describe IPv4 addresses, so they join the IPv4 list that IPv4 clients are matched against
    if (prefixLength >= 96 && address.is_v4_mapped())
    {
        boost::asio::ip::address_v4 const addressV4 = boost::asio::ip::make_address_v4(boost::asio::ip::v4_mapped, address);
        _networksV4.push_back(boost::asio::ip::network_v4(addressV4, prefixLength - 96).canonical());
        return;
    }

    _networksV6.emplace_back(WithoutScope(address), prefixLength);
}

bool Acore::Net::IpAllowList::IsAllowed(boost::asio::ip::address const& address) const
{
    if (_allowAll)
        return true;

    if (address.is_v6() && address.to_v6().is_v4_mapped())
        return IsAllowed(boost::asio::ip::make_address_v4(boost::asio::ip::v4_mapped, address.to_v6()));

    if (address.is_v4())
    {
        boost::asio::ip::address_v4 const addressV4 = address.to_v4();
        return std::ranges::any_of(_networksV4, [&addressV4](boost::asio::ip::network_v4 const& network)
        {
            return boost::asio::ip::network_v4(addressV4, network.prefix_length()).canonical() == network;
        });
    }

    boost::asio::ip::address_v6 const addressV6 = WithoutScope(address.to_v6());
    return std::ranges::any_of(_networksV6, [&addressV6](boost::asio::ip::network_v6 const& network)
    {
        return boost::asio::ip::network_v6(addressV6, network.prefix_length()).canonical() == network;
    });
}
