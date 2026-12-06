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

#ifndef IpAllowList_h__
#define IpAllowList_h__

#include "Define.h"
#include <boost/asio/ip/address.hpp>
#include <boost/asio/ip/network_v4.hpp>
#include <boost/asio/ip/network_v6.hpp>
#include <string>
#include <string_view>
#include <vector>

namespace Acore::Net
{
    class AC_COMMON_API IpAllowList
    {
    public:
        // Parses a comma-separated list of addresses and CIDR ranges ("127.0.0.1, 192.168.0.0/24, fe80::/10").
        // An empty list allows every address. On an invalid entry it returns false, stores that entry in
        // invalidEntry and denies every address.
        bool Load(std::string_view list, std::string& invalidEntry);

        // IPv4-mapped IPv6 clients and entries (::ffff:a.b.c.d) are treated as their IPv4 address, so other
        // IPv6 ranges such as ::/0 never match an IPv4 client.
        [[nodiscard]] bool IsAllowed(boost::asio::ip::address const& address) const;

    private:
        void AddNetworkV6(boost::asio::ip::address_v6 const& address, uint16 prefixLength);

        bool _allowAll = true;
        std::vector<boost::asio::ip::network_v4> _networksV4;
        std::vector<boost::asio::ip::network_v6> _networksV6;
    };
}

#endif // IpAllowList_h__
