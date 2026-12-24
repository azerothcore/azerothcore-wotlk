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

#include "SpellPackets.h"
#include "gtest/gtest.h"

// SMSG_RESUME_CAST_BAR: the client reads packed caster guid, packed target guid, uint32 spell, uint32 time left and
// uint32 total time, and draws the bar from (now + time left - total time) to (now + time left).
TEST(SpellPacketsTest, ResumeCastBarWritesExpectedLayout)
{
    ObjectGuid const caster = ObjectGuid::Create<HighGuid::Player>(0x1234);
    ObjectGuid const target = ObjectGuid::Create<HighGuid::Unit>(6, 0x42);

    WorldPackets::Spells::ResumeCastBar packet;
    packet.Caster = caster;
    packet.Target = target;
    packet.SpellID = 48071;
    packet.TimeLeft = 1034;
    packet.TotalTime = 1367;
    WorldPacket const* data = packet.Write();

    ASSERT_EQ(data->GetOpcode(), SMSG_RESUME_CAST_BAR);
    ASSERT_EQ(data->size(), caster.WriteAsPacked().size() + target.WriteAsPacked().size() + 12);

    WorldPacket read(*data);
    ObjectGuid readCaster;
    ObjectGuid readTarget;
    read >> readCaster.ReadAsPacked();
    read >> readTarget.ReadAsPacked();
    EXPECT_EQ(readCaster, caster);
    EXPECT_EQ(readTarget, target);
    EXPECT_EQ(read.read<uint32>(), 48071u);
    EXPECT_EQ(read.read<uint32>(), 1034u);
    EXPECT_EQ(read.read<uint32>(), 1367u);
    EXPECT_EQ(read.rpos(), read.size());
}

// Without a target the guid is a single 0 byte
TEST(SpellPacketsTest, ResumeCastBarWritesEmptyTargetAsOneByte)
{
    WorldPackets::Spells::ResumeCastBar packet;
    packet.Caster = ObjectGuid::Create<HighGuid::Player>(0x1234);
    WorldPacket const* data = packet.Write();

    ASSERT_EQ(data->size(), packet.Caster.WriteAsPacked().size() + 1 + 12);
}
