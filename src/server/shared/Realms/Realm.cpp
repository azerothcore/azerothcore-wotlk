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

#include "Realm.h"
#include "IpNetwork.h"
#include "StringFormat.h"
#include <algorithm>
#include <array>
#include <boost/asio/ip/tcp.hpp>
#include <memory> // NOTE: this import is NEEDED (even though some IDEs report it as unused)

namespace
{
    // Names the client shows as tabs in the realm list, index is `realmlist`.`timezone`
    constexpr std::array<std::string_view, 60> RealmTimezoneNames =
    {
        "", "Development", "United States", "Oceanic", "Latin America", "Tournament", "Korea", "Tournament", "English",
        "German", "French", "Spanish", "Russian", "Tournament", "Taiwan", "Tournament", "China", "CN1", "CN2", "CN3",
        "CN4", "CN5", "CN6", "CN7", "CN8", "Tournament", "Test Server", "Tournament", "QA Server", "CN9",
        "Test Server 2", "CN10", "CTC", "CNC", "CN1/4", "CN2/6/9", "CN3/7", "Russian Tournament", "CN5/8", "CN11",
        "CN12", "CN13", "CN14", "CN15", "CN16", "CN17", "CN18", "CN19", "CN20", "Brazil", "Italian", "Hyrule",
        "QA2 Test", "", "", "Recommended Realm", "Test", "Recommended Realm", "", "Future Test"
    };

    constexpr std::array<std::string_view, SEC_ADMINISTRATOR + 1> SecurityLevelNames =
    {
        "Player", "Moderator", "Gamemaster", "Administrator"
    };

    std::string_view GetRealmTypeName(uint8 type)
    {
        switch (type)
        {
            case REALM_TYPE_PVP:
            case REALM_TYPE_FFA_PVP: // shown as PvP in the client
                return "PvP";
            case REALM_TYPE_RP:
                return "RP";
            case REALM_TYPE_RPPVP:
                return "RP PvP";
            default:
                return "Normal";
        }
    }
}

std::string Realm::FormatInfo(uint32 id, std::string_view name, std::string_view version, std::string_view address,
    std::string_view localAddress, uint16 port, uint8 type, uint8 timezone, uint8 allowedSecurityLevel)
{
    std::string timezoneName = Acore::StringFormat("timezone {}", timezone);
    if (timezone < RealmTimezoneNames.size() && !RealmTimezoneNames[timezone].empty())
        timezoneName = RealmTimezoneNames[timezone];

    std::string info = Acore::StringFormat("[{}] \"{}\" [{}] ({}, {}) at {}:{}",
        id, name, version, GetRealmTypeName(type), timezoneName, address, port);
    if (localAddress != address)
        info += Acore::StringFormat(" (local: {}:{})", localAddress, port);

    if (allowedSecurityLevel > SEC_PLAYER)
    {
        uint8 const level = std::min<uint8>(allowedSecurityLevel, SEC_ADMINISTRATOR);
        info += Acore::StringFormat(", locked: only security level {} ({}) or higher",
            level, SecurityLevelNames[level]);
    }

    return info;
}

boost::asio::ip::tcp_endpoint Realm::GetAddressForClient(boost::asio::ip::address const& clientAddr) const
{
    boost::asio::ip::address realmIp;

    // Attempt to send best address for a client
    if (clientAddr.is_loopback())
    {
        // Try guessing if realm is also connected locally
        if (LocalAddress->is_loopback() || ExternalAddress->is_loopback())
        {
            realmIp = clientAddr;
        }
        else
        {
            // Assume that user connecting from the machine that bnetserver is located on
            // has all realms available in his local network
            realmIp = *LocalAddress;
        }
    }
    else
    {
        if (clientAddr.is_v4() && Acore::Net::IsInNetwork(LocalAddress->to_v4(), LocalSubnetMask->to_v4(), clientAddr.to_v4()))
        {
            realmIp = *LocalAddress;
        }
        else
        {
            realmIp = *ExternalAddress;
        }
    }

    // Return external IP
    return { realmIp, Port };
}
