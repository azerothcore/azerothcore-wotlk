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

#include "IpAddress.h"
#include "IpAllowList.h"
#include "gtest/gtest.h"

namespace
{
    bool Allows(Acore::Net::IpAllowList const& allowList, char const* address)
    {
        return allowList.IsAllowed(Acore::Net::make_address(address));
    }
}

TEST(IpAllowListTest, EmptyListAllowsEverything)
{
    for (char const* list : { "", "  ", " , ," })
    {
        Acore::Net::IpAllowList allowList;
        std::string invalidEntry;
        EXPECT_TRUE(allowList.Load(list, invalidEntry));
        EXPECT_TRUE(Allows(allowList, "203.0.113.7"));
        EXPECT_TRUE(Allows(allowList, "2001:db8::1"));
    }
}

TEST(IpAllowListTest, SingleAddressesMatchExactly)
{
    Acore::Net::IpAllowList allowList;
    std::string invalidEntry;
    ASSERT_TRUE(allowList.Load("127.0.0.1, 2001:db8::1", invalidEntry));

    EXPECT_TRUE(Allows(allowList, "127.0.0.1"));
    EXPECT_FALSE(Allows(allowList, "127.0.0.2"));
    EXPECT_TRUE(Allows(allowList, "2001:db8::1"));
    EXPECT_FALSE(Allows(allowList, "2001:db8::2"));
}

TEST(IpAllowListTest, CidrRangesIncludeNetworkAndBroadcastAddresses)
{
    Acore::Net::IpAllowList allowList;
    std::string invalidEntry;
    ASSERT_TRUE(allowList.Load("192.168.0.0/24,10.0.0.0/8", invalidEntry));

    EXPECT_TRUE(Allows(allowList, "192.168.0.0"));
    EXPECT_TRUE(Allows(allowList, "192.168.0.177"));
    EXPECT_TRUE(Allows(allowList, "192.168.0.255"));
    EXPECT_FALSE(Allows(allowList, "192.168.1.1"));
    EXPECT_TRUE(Allows(allowList, "10.255.255.255"));
    EXPECT_FALSE(Allows(allowList, "11.0.0.1"));
}

TEST(IpAllowListTest, HostBitsInRangeAreIgnored)
{
    Acore::Net::IpAllowList allowList;
    std::string invalidEntry;
    ASSERT_TRUE(allowList.Load("192.168.0.42/24", invalidEntry));

    EXPECT_TRUE(Allows(allowList, "192.168.0.1"));
    EXPECT_FALSE(Allows(allowList, "192.168.1.42"));
}

TEST(IpAllowListTest, PrefixesOffOctetBoundaries)
{
    Acore::Net::IpAllowList allowList;
    std::string invalidEntry;
    ASSERT_TRUE(allowList.Load("192.168.0.0/25, fe80::/10", invalidEntry));

    EXPECT_TRUE(Allows(allowList, "192.168.0.127"));
    EXPECT_FALSE(Allows(allowList, "192.168.0.128"));
    EXPECT_TRUE(Allows(allowList, "febf::1"));
    EXPECT_FALSE(Allows(allowList, "fec0::1"));
}

TEST(IpAllowListTest, ZeroPrefixAllowsWholeFamily)
{
    Acore::Net::IpAllowList allowList;
    std::string invalidEntry;
    ASSERT_TRUE(allowList.Load("0.0.0.0/0", invalidEntry));

    EXPECT_TRUE(Allows(allowList, "203.0.113.7"));
    EXPECT_FALSE(Allows(allowList, "2001:db8::1"));
}

TEST(IpAllowListTest, V4MappedClientsMatchIpv4Entries)
{
    Acore::Net::IpAllowList allowList;
    std::string invalidEntry;
    ASSERT_TRUE(allowList.Load("192.168.0.0/24", invalidEntry));

    EXPECT_TRUE(Allows(allowList, "::ffff:192.168.0.5"));
    EXPECT_FALSE(Allows(allowList, "::ffff:192.168.1.5"));
}

TEST(IpAllowListTest, V4MappedEntriesMatchBothClientForms)
{
    Acore::Net::IpAllowList allowList;
    std::string invalidEntry;
    ASSERT_TRUE(allowList.Load("::ffff:10.0.0.5, ::ffff:192.168.0.0/120", invalidEntry));

    EXPECT_TRUE(Allows(allowList, "::ffff:10.0.0.5"));
    EXPECT_TRUE(Allows(allowList, "10.0.0.5"));
    EXPECT_FALSE(Allows(allowList, "10.0.0.6"));
    EXPECT_TRUE(Allows(allowList, "192.168.0.9"));
    EXPECT_FALSE(Allows(allowList, "::ffff:192.168.1.9"));
}

TEST(IpAllowListTest, Ipv6RangesNeverMatchIpv4Clients)
{
    Acore::Net::IpAllowList allowList;
    std::string invalidEntry;
    ASSERT_TRUE(allowList.Load("::/0", invalidEntry));

    EXPECT_TRUE(Allows(allowList, "2001:db8::1"));
    EXPECT_FALSE(Allows(allowList, "203.0.113.7"));
    EXPECT_FALSE(Allows(allowList, "::ffff:203.0.113.7"));
}

TEST(IpAllowListTest, ScopedLinkLocalClientMatchesUnscopedRange)
{
    Acore::Net::IpAllowList allowList;
    std::string invalidEntry;
    ASSERT_TRUE(allowList.Load("fe80::/10", invalidEntry));

    boost::asio::ip::address_v6 scoped = Acore::Net::make_address("fe80::1").to_v6();
    scoped.scope_id(3);
    EXPECT_TRUE(allowList.IsAllowed(scoped));
}

TEST(IpAllowListTest, InvalidEntryDeniesEverything)
{
    for (char const* entry : { "192.168.0.%", "10.0.0.0/33", "fe80::/129", "10.0.0.0/", "localhost" })
    {
        Acore::Net::IpAllowList allowList;
        std::string invalidEntry;
        EXPECT_FALSE(allowList.Load(std::string("127.0.0.1, ") + entry, invalidEntry)) << entry;
        EXPECT_EQ(invalidEntry, entry);
        EXPECT_FALSE(Allows(allowList, "127.0.0.1")) << entry;
    }
}

TEST(IpAllowListTest, ReloadReplacesPreviousEntries)
{
    Acore::Net::IpAllowList allowList;
    std::string invalidEntry;
    ASSERT_TRUE(allowList.Load("127.0.0.1", invalidEntry));
    ASSERT_TRUE(allowList.Load("10.0.0.1", invalidEntry));

    EXPECT_FALSE(Allows(allowList, "127.0.0.1"));
    EXPECT_TRUE(Allows(allowList, "10.0.0.1"));

    ASSERT_TRUE(allowList.Load("", invalidEntry));
    EXPECT_TRUE(Allows(allowList, "192.0.2.1"));
}
