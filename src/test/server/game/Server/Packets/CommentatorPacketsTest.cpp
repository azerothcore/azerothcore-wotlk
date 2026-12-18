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

#include "CommentatorPackets.h"
#include "SharedDefines.h"
#include "gtest/gtest.h"

namespace
{
using WorldPackets::Commentator::CommentatorPlayerInfo;

void ExpectKey(WorldPacket& read, uint32 id, uint16 instance, uint8 kind)
{
    EXPECT_EQ(read.read<uint32>(), id);
    EXPECT_EQ(read.read<uint16>(), instance);
    EXPECT_EQ(read.read<uint8>(), kind);
}

CommentatorPlayerInfo::PlayerEntry MakePlayer(uint32 counter, std::string const& name, uint32 team)
{
    CommentatorPlayerInfo::PlayerEntry entry;
    entry.Guid = ObjectGuid::Create<HighGuid::Player>(counter);
    entry.Name = name;
    entry.Team = team;
    return entry;
}
}

// The client reads uint64 player guid, uint8 enabled, and ignores the packet for any other guid.
TEST(CommentatorPacketsTest, StateChangedWritesGuidAndEnabled)
{
    ObjectGuid const guid = ObjectGuid::Create<HighGuid::Player>(0x1234);

    WorldPackets::Commentator::CommentatorStateChanged packet;
    packet.Guid = guid;
    packet.Enabled = true;
    WorldPacket const* data = packet.Write();

    ASSERT_EQ(data->GetOpcode(), SMSG_COMMENTATOR_STATE_CHANGED);
    ASSERT_EQ(data->size(), 9u);

    WorldPacket read(*data);
    EXPECT_EQ(read.read<uint64>(), guid.GetRawValue());
    EXPECT_EQ(read.read<uint8>(), 1u);
    EXPECT_EQ(read.rpos(), read.size());
}

// uint32 bracket count, uint64 current instance guid; per bracket uint32 team size, min level, max level, uint32
// instance count; per instance uint32 map id, key (uint32, uint16, uint8), uint64 instance guid, uint32 elapsed time.
TEST(CommentatorPacketsTest, MapInfoWritesBracketsAndInstances)
{
    WorldPackets::Commentator::CommentatorMapInfo packet;
    packet.CurrentInstanceGuid = 7;

    WorldPackets::Commentator::CommentatorMapInfo::Bracket& twos = packet.Brackets.emplace_back();
    twos.TeamSize = 2;
    twos.MinLevel = 80;
    twos.MaxLevel = 80;
    twos.Instances.push_back({ 559, { 7, 0, BATTLEGROUND_NA }, 7, 95 });
    twos.Instances.push_back({ 572, { 9, 0, BATTLEGROUND_RL }, 9, 12 });

    WorldPackets::Commentator::CommentatorMapInfo::Bracket& threes = packet.Brackets.emplace_back();
    threes.TeamSize = 3;
    threes.MinLevel = 70;
    threes.MaxLevel = 79;
    threes.Instances.push_back({ 618, { 11, 0, BATTLEGROUND_RV }, 11, 0 });

    WorldPacket const* data = packet.Write();
    ASSERT_EQ(data->GetOpcode(), SMSG_COMMENTATOR_MAP_INFO);
    ASSERT_EQ(data->size(), 4u + 8 + 2 * 16 + 3 * (4 + 7 + 8 + 4));

    WorldPacket read(*data);
    EXPECT_EQ(read.read<uint32>(), 2u);
    EXPECT_EQ(read.read<uint64>(), 7u);

    EXPECT_EQ(read.read<uint32>(), 2u);
    EXPECT_EQ(read.read<uint32>(), 80u);
    EXPECT_EQ(read.read<uint32>(), 80u);
    EXPECT_EQ(read.read<uint32>(), 2u);
    EXPECT_EQ(read.read<uint32>(), 559u);
    ExpectKey(read, 7, 0, BATTLEGROUND_NA);
    EXPECT_EQ(read.read<uint64>(), 7u);
    EXPECT_EQ(read.read<uint32>(), 95u);
    EXPECT_EQ(read.read<uint32>(), 572u);
    ExpectKey(read, 9, 0, BATTLEGROUND_RL);
    EXPECT_EQ(read.read<uint64>(), 9u);
    EXPECT_EQ(read.read<uint32>(), 12u);

    EXPECT_EQ(read.read<uint32>(), 3u);
    EXPECT_EQ(read.read<uint32>(), 70u);
    EXPECT_EQ(read.read<uint32>(), 79u);
    EXPECT_EQ(read.read<uint32>(), 1u);
    EXPECT_EQ(read.read<uint32>(), 618u);
    ExpectKey(read, 11, 0, BATTLEGROUND_RV);
    EXPECT_EQ(read.read<uint64>(), 11u);
    EXPECT_EQ(read.read<uint32>(), 0u);
    EXPECT_EQ(read.rpos(), read.size());
}

TEST(CommentatorPacketsTest, MapInfoWritesEmptyList)
{
    WorldPackets::Commentator::CommentatorMapInfo packet;
    WorldPacket const* data = packet.Write();

    ASSERT_EQ(data->size(), 12u);
    WorldPacket read(*data);
    EXPECT_EQ(read.read<uint32>(), 0u);
    EXPECT_EQ(read.read<uint64>(), 0u);
}

// uint32 map id, key, uint64 instance guid, uint32 count; per player uint64 guid, name, uint8 x3, uint32 x4,
// uint32 team, key, uint32 x5 and uint8. CommentatorGetPlayerInfo returns the name, the team, the four uint32
// after the second key's first uint32, and the first uint32 after the three bytes.
TEST(CommentatorPacketsTest, PlayerInfoWritesClientLayout)
{
    CommentatorPlayerInfo packet;
    packet.MapID = 559;
    packet.Key = { 7, 0, BATTLEGROUND_NA };
    packet.InstanceGuid = 7;

    CommentatorPlayerInfo::PlayerEntry& entry = packet.Players.emplace_back(MakePlayer(0x42, "Fighter", TEAM_HORDE));
    entry.Race = RACE_TROLL;
    entry.Class = CLASS_MAGE;
    entry.Gender = GENDER_FEMALE;
    entry.KillingBlows = 1;
    entry.Deaths = 2;
    entry.DamageDone = 12345;
    entry.HealingDone = 678;
    entry.Alive = true;

    WorldPacket const* data = packet.Write();
    ASSERT_EQ(data->GetOpcode(), SMSG_COMMENTATOR_PLAYER_INFO);

    WorldPacket read(*data);
    EXPECT_EQ(read.read<uint32>(), 559u);
    ExpectKey(read, 7, 0, BATTLEGROUND_NA);
    EXPECT_EQ(read.read<uint64>(), 7u);
    EXPECT_EQ(read.read<uint32>(), 1u);

    EXPECT_EQ(read.read<uint64>(), entry.Guid.GetRawValue());
    EXPECT_EQ(read.ReadCString(), "Fighter");
    EXPECT_EQ(read.read<uint8>(), uint8(RACE_TROLL));
    EXPECT_EQ(read.read<uint8>(), uint8(CLASS_MAGE));
    EXPECT_EQ(read.read<uint8>(), uint8(GENDER_FEMALE));
    EXPECT_EQ(read.read<uint32>(), uint32(CLASS_MAGE));
    EXPECT_EQ(read.read<uint32>(), 0u);
    EXPECT_EQ(read.read<uint32>(), 0u);
    EXPECT_EQ(read.read<uint32>(), 0u);
    EXPECT_EQ(read.read<uint32>(), uint32(TEAM_HORDE));
    ExpectKey(read, 7, 0, BATTLEGROUND_NA);
    EXPECT_EQ(read.read<uint32>(), 0u);
    EXPECT_EQ(read.read<uint32>(), 1u);
    EXPECT_EQ(read.read<uint32>(), 2u);
    EXPECT_EQ(read.read<uint32>(), 12345u);
    EXPECT_EQ(read.read<uint32>(), 678u);
    EXPECT_EQ(read.read<uint8>(), 1u);
    EXPECT_EQ(read.rpos(), read.size());
}

// The client stores 5 players per team without a bound check and skips a team other than 0 or 1.
TEST(CommentatorPacketsTest, PlayerInfoCapsFivePlayersPerTeam)
{
    CommentatorPlayerInfo packet;
    for (uint32 i = 0; i < 7; ++i)
        packet.Players.push_back(MakePlayer(i + 1, "A", TEAM_ALLIANCE));
    packet.Players.push_back(MakePlayer(20, "H", TEAM_HORDE));
    packet.Players.push_back(MakePlayer(21, "N", TEAM_NEUTRAL));

    WorldPacket const* data = packet.Write();
    WorldPacket read(*data);
    read.rpos(4 + 7 + 8);
    EXPECT_EQ(read.read<uint32>(), 6u);

    std::size_t const entrySize = 8 + 2 + 3 + 4 * 4 + 4 + 7 + 4 * 5 + 1;
    EXPECT_EQ(read.size(), 4 + 7 + 8 + 4 + 6 * entrySize);

    for (uint32 i = 0; i < 5; ++i)
    {
        read.rpos(4 + 7 + 8 + 4 + i * entrySize);
        EXPECT_EQ(read.read<uint64>(), ObjectGuid::Create<HighGuid::Player>(i + 1).GetRawValue());
    }

    read.rpos(4 + 7 + 8 + 4 + 5 * entrySize);
    EXPECT_EQ(read.read<uint64>(), ObjectGuid::Create<HighGuid::Player>(20).GetRawValue());
}

// CommentatorSetMode / CommentatorToggleMode send one uint32 (0 off, 1 on, 2 toggle).
TEST(CommentatorPacketsTest, EnableReadsAction)
{
    WorldPacket data(CMSG_COMMENTATOR_ENABLE, 4);
    data << uint32(2);

    WorldPackets::Commentator::CommentatorEnable packet(std::move(data));
    packet.Read();

    EXPECT_EQ(packet.Action, uint32(WorldPackets::Commentator::CommentatorEnable::ACTION_TOGGLE));
    EXPECT_EQ(packet.GetRawPacket()->rpos(), packet.GetRawPacket()->size());
}

// CommentatorUpdateMapInfo([name]) sends one string, empty when called without a name.
TEST(CommentatorPacketsTest, GetMapInfoReadsName)
{
    WorldPacket data(CMSG_COMMENTATOR_GET_MAP_INFO, 8);
    data << "Fighter";

    WorldPackets::Commentator::CommentatorGetMapInfo packet(std::move(data));
    packet.Read();

    EXPECT_EQ(std::string_view(packet.PlayerName), "Fighter");
    EXPECT_EQ(packet.GetRawPacket()->rpos(), packet.GetRawPacket()->size());
}

// CommentatorUpdatePlayerInfo sends the selected instance's map id and key.
TEST(CommentatorPacketsTest, GetPlayerInfoReadsMapAndKey)
{
    WorldPacket data(CMSG_COMMENTATOR_GET_PLAYER_INFO, 4 + 7);
    data << uint32(562) << uint32(31) << uint16(0) << uint8(BATTLEGROUND_BE);

    WorldPackets::Commentator::CommentatorGetPlayerInfo packet(std::move(data));
    packet.Read();

    EXPECT_EQ(packet.MapID, 562u);
    EXPECT_EQ(packet.Key.Id, 31u);
    EXPECT_EQ(packet.Key.Instance, 0u);
    EXPECT_EQ(packet.Key.Kind, uint8(BATTLEGROUND_BE));
    EXPECT_EQ(packet.GetRawPacket()->rpos(), packet.GetRawPacket()->size());
}

// CommentatorEnterInstance sends the map id, key and instance guid of the selected instance.
TEST(CommentatorPacketsTest, EnterInstanceReadsMapKeyAndGuid)
{
    WorldPacket data(CMSG_COMMENTATOR_ENTER_INSTANCE, 4 + 7 + 8);
    data << uint32(617) << uint32(44) << uint16(0) << uint8(BATTLEGROUND_DS) << uint64(44);

    WorldPackets::Commentator::CommentatorEnterInstance packet(std::move(data));
    packet.Read();

    EXPECT_EQ(packet.MapID, 617u);
    EXPECT_EQ(packet.Key.Id, 44u);
    EXPECT_EQ(packet.Key.Kind, uint8(BATTLEGROUND_DS));
    EXPECT_EQ(packet.InstanceGuid, 44u);
    EXPECT_EQ(packet.GetRawPacket()->rpos(), packet.GetRawPacket()->size());
}
