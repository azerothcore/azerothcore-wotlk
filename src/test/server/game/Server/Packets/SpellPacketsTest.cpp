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
#include "ObjectGuid.h"
#include "Opcodes.h"
#include "Position.h"
#include "WorldPacket.h"
#include "gtest/gtest.h"
#include <array>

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

// SMSG_NOTIFY_DEST_LOC_SPELL_CAST: fixed 64-byte struct (full guids, spell id, start/dest xyz, trajectory,
// cast counts, and trailing padding).
TEST(SpellPacketsTest, NotifyDestLocSpellCastWritesExpectedLayout)
{
    ObjectGuid const caster = ObjectGuid::Create<HighGuid::GameObject>(179784, 42);
    ObjectGuid const transport = ObjectGuid::Create<HighGuid::Mo_Transport>(7);

    WorldPackets::Spells::NotifyDestLocSpellCast packet;
    packet.Caster = caster;
    packet.DestTransport = transport;
    packet.SpellID = 22247;
    packet.Start = Position(1.5f, -2.5f, 3.25f);
    packet.Dest = Position(4.0f, 5.5f, -6.75f);
    packet.Elevation = 0.5f;
    packet.MissileSpeed = 24.0f;
    packet.Delay = 750;
    packet.CastCount = 3;
    packet.MissileCastCount = 9;
    WorldPacket const* data = packet.Write();

    ASSERT_EQ(data->GetOpcode(), SMSG_NOTIFY_DEST_LOC_SPELL_CAST);
    ASSERT_EQ(data->size(), 64u);

    WorldPacket read(*data);
    EXPECT_EQ(read.read<ObjectGuid>(), caster);
    EXPECT_EQ(read.read<ObjectGuid>(), transport);
    EXPECT_EQ(read.read<uint32>(), 22247u);
    EXPECT_FLOAT_EQ(read.read<float>(), 1.5f);
    EXPECT_FLOAT_EQ(read.read<float>(), -2.5f);
    EXPECT_FLOAT_EQ(read.read<float>(), 3.25f);
    EXPECT_FLOAT_EQ(read.read<float>(), 4.0f);
    EXPECT_FLOAT_EQ(read.read<float>(), 5.5f);
    EXPECT_FLOAT_EQ(read.read<float>(), -6.75f);
    EXPECT_FLOAT_EQ(read.read<float>(), 0.5f);
    EXPECT_FLOAT_EQ(read.read<float>(), 24.0f);
    EXPECT_EQ(read.read<uint32>(), 750u);
    EXPECT_EQ(read.read<uint8>(), 3u);
    EXPECT_EQ(read.read<uint8>(), 9u);
    EXPECT_EQ(read.read<uint16>(), 0u);
    EXPECT_EQ(read.read<uint32>(), 0u);
    EXPECT_EQ(read.rpos(), read.size());
}

// SMSG_MIRRORIMAGE_DATA with RaceID == 0: 13 bytes (guid, display id, zero race) and no trailing player fields.
TEST(SpellPacketsTest, MirrorImageDataWritesShortLayoutWhenRaceIsZero)
{
    ObjectGuid const unitGuid = ObjectGuid::Create<HighGuid::Unit>(31216, 77);

    WorldPackets::Spells::MirrorImageData packet;
    packet.UnitGUID = unitGuid;
    packet.DisplayID = 4620;
    packet.RaceID = 0;
    packet.Gender = 1;
    packet.ClassID = 8;
    packet.GuildID = 999;
    packet.ItemDisplayIDs[0] = 12345;
    WorldPacket const* data = packet.Write();

    ASSERT_EQ(data->GetOpcode(), SMSG_MIRRORIMAGE_DATA);
    ASSERT_EQ(data->size(), 13u);

    WorldPacket read(*data);
    EXPECT_EQ(read.read<ObjectGuid>(), unitGuid);
    EXPECT_EQ(read.read<uint32>(), 4620u);
    EXPECT_EQ(read.read<uint8>(), 0u);
    EXPECT_EQ(read.rpos(), read.size());
}

// SMSG_MIRRORIMAGE_DATA with RaceID != 0: 68 bytes (guid, display id, appearance, guild id, and 11 visible item slots).
TEST(SpellPacketsTest, MirrorImageDataWritesFullPlayerLayoutWhenRaceIsNonZero)
{
    ObjectGuid const unitGuid = ObjectGuid::Create<HighGuid::Unit>(31216, 88);
    std::array<uint32, WorldPackets::Spells::MirrorImageData::VisibleItemCount> const expectedItems =
    {
        101, 102, 103, 104, 105, 106, 107, 108, 109, 110, 111
    };

    WorldPackets::Spells::MirrorImageData packet;
    packet.UnitGUID = unitGuid;
    packet.DisplayID = 20581;
    packet.RaceID = 7;
    packet.Gender = 1;
    packet.ClassID = 8;
    packet.SkinColor = 2;
    packet.Face = 3;
    packet.HairStyle = 4;
    packet.HairColor = 5;
    packet.FacialHair = 6;
    packet.GuildID = 4242;
    packet.ItemDisplayIDs = expectedItems;
    WorldPacket const* data = packet.Write();

    ASSERT_EQ(data->GetOpcode(), SMSG_MIRRORIMAGE_DATA);
    ASSERT_EQ(data->size(), 68u);

    WorldPacket read(*data);
    EXPECT_EQ(read.read<ObjectGuid>(), unitGuid);
    EXPECT_EQ(read.read<uint32>(), 20581u);
    EXPECT_EQ(read.read<uint8>(), 7u);
    EXPECT_EQ(read.read<uint8>(), 1u);
    EXPECT_EQ(read.read<uint8>(), 8u);
    EXPECT_EQ(read.read<uint8>(), 2u);
    EXPECT_EQ(read.read<uint8>(), 3u);
    EXPECT_EQ(read.read<uint8>(), 4u);
    EXPECT_EQ(read.read<uint8>(), 5u);
    EXPECT_EQ(read.read<uint8>(), 6u);
    EXPECT_EQ(read.read<uint32>(), 4242u);
    for (uint32 expectedItem : expectedItems)
        EXPECT_EQ(read.read<uint32>(), expectedItem);

    EXPECT_EQ(read.rpos(), read.size());
}
