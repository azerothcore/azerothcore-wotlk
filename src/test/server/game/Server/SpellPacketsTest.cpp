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

#include "Opcodes.h"
#include "SpellPackets.h"
#include "WorldPacket.h"
#include "gtest/gtest.h"
#include <algorithm>
#include <vector>

namespace
{
struct ResurrectRequestFields
{
    ObjectGuid Offerer;
    uint32 NameLength = 0;
    std::string Name;
    uint8 Sickness = 0;
    uint8 UseTimer = 0;
    size_t Size = 0;
};

// Reads SMSG_RESURRECT_REQUEST as the 3.3.5a client does: guid, uint32 name length, that many name bytes,
// uint8 sickness, uint8 useTimer, and nothing after them.
ResurrectRequestFields ReadAsClient(WorldPackets::Spells::ResurrectRequest& packet)
{
    WorldPacket data(*packet.Write());
    EXPECT_EQ(data.GetOpcode(), uint16(SMSG_RESURRECT_REQUEST));

    ResurrectRequestFields fields;
    fields.Size = data.size();
    data >> fields.Offerer;
    data >> fields.NameLength;
    std::vector<uint8> name(fields.NameLength);
    if (fields.NameLength)
        data.read(name.data(), fields.NameLength);
    fields.Name.assign(reinterpret_cast<char const*>(name.data()), std::find(name.begin(), name.end(), 0) - name.begin());
    EXPECT_TRUE(!name.empty() && name.back() == 0) << "name not null terminated";
    data >> fields.Sickness;
    data >> fields.UseTimer;
    EXPECT_EQ(data.rpos(), data.size()) << "bytes the client does not read";
    return fields;
}
}

TEST(SpellPacketsTest, ResurrectRequestFromPlayer)
{
    WorldPackets::Spells::ResurrectRequest packet;
    packet.ResurrectOffererGUID = ObjectGuid::Create<HighGuid::Player>(42);
    packet.Sickness = false;
    packet.UseTimer = true;

    ResurrectRequestFields read = ReadAsClient(packet);
    EXPECT_EQ(read.Size, 8u + 4u + 1u + 1u + 1u);
    EXPECT_EQ(read.Offerer, packet.ResurrectOffererGUID);
    EXPECT_EQ(read.NameLength, 1u);
    EXPECT_EQ(read.Name, "");
    EXPECT_EQ(read.Sickness, 0);
    EXPECT_EQ(read.UseTimer, 1);
}

TEST(SpellPacketsTest, ResurrectRequestWithoutTimer)
{
    // SPELL_ATTR3_NO_RES_TIMER (Rebirth): Accept is usable at once.
    WorldPackets::Spells::ResurrectRequest packet;
    packet.ResurrectOffererGUID = ObjectGuid::Create<HighGuid::Player>(42);
    packet.UseTimer = false;

    ResurrectRequestFields read = ReadAsClient(packet);
    EXPECT_EQ(read.Size, 8u + 4u + 1u + 1u + 1u);
    EXPECT_EQ(read.Sickness, 0);
    EXPECT_EQ(read.UseTimer, 0);
}

TEST(SpellPacketsTest, ResurrectRequestFromNamedCreature)
{
    WorldPackets::Spells::ResurrectRequest packet;
    packet.ResurrectOffererGUID = ObjectGuid::Create<HighGuid::Unit>(6491, 87062);
    packet.Name = "Spirit Healer";
    packet.Sickness = true;
    packet.UseTimer = true;

    ResurrectRequestFields read = ReadAsClient(packet);
    EXPECT_EQ(read.Size, 8u + 4u + packet.Name.size() + 1u + 1u + 1u);
    EXPECT_EQ(read.Offerer, packet.ResurrectOffererGUID);
    EXPECT_EQ(read.NameLength, packet.Name.size() + 1);
    EXPECT_EQ(read.Name, "Spirit Healer");
    EXPECT_EQ(read.Sickness, 1);
    EXPECT_EQ(read.UseTimer, 1);
}
