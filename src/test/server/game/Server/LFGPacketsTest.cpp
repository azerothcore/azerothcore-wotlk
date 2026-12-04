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

#include "LFGMgr.h"
#include "LFGPackets.h"
#include "Opcodes.h"
#include "WorldPacket.h"
#include "gtest/gtest.h"

namespace
{
ObjectGuid const TestMember = ObjectGuid::Create<HighGuid::Player>(42);
}

// The client always reads a party lock block (uint8 member count) after result 6, even when no member has a lock.
TEST(LFGPacketsTest, JoinResultPartyNotMeetReqsWritesEmptyLockBlock)
{
    WorldPackets::LFG::LFGJoinResult packet;
    packet.Result = lfg::LFG_JOIN_PARTY_NOT_MEET_REQS;
    WorldPacket const* data = packet.Write();

    EXPECT_EQ(data->GetOpcode(), SMSG_LFG_JOIN_RESULT);
    ASSERT_EQ(data->size(), 4u + 4u + 1u);
    EXPECT_EQ(data->read<uint32>(0), 6u);
    EXPECT_EQ(data->read<uint32>(4), uint32(lfg::LFG_ROLECHECK_DEFAULT));
    EXPECT_EQ(data->read<uint8>(8), 0);
}

// Each member is a guid, a uint32 lock count, then the dungeon entry and lock status of each lock.
TEST(LFGPacketsTest, JoinResultPartyNotMeetReqsWritesMemberLocks)
{
    WorldPackets::LFG::LFGJoinResult packet;
    packet.Result = lfg::LFG_JOIN_PARTY_NOT_MEET_REQS;
    packet.LockMap[TestMember][258] = lfg::LFG_LOCKSTATUS_TOO_LOW_LEVEL;
    packet.LockMap[TestMember][262] = lfg::LFG_LOCKSTATUS_RAID_LOCKED;
    WorldPacket const* data = packet.Write();

    ASSERT_EQ(data->size(), 4u + 4u + 1u + 8u + 4u + 2u * (4u + 4u));
    EXPECT_EQ(data->read<uint32>(0), 6u);
    EXPECT_EQ(data->read<uint8>(8), 1);
    EXPECT_EQ(data->read<uint64>(9), TestMember.GetRawValue());
    EXPECT_EQ(data->read<uint32>(17), 2u);
    EXPECT_EQ(data->read<uint32>(21), 258u);
    EXPECT_EQ(data->read<uint32>(25), uint32(lfg::LFG_LOCKSTATUS_TOO_LOW_LEVEL));
    EXPECT_EQ(data->read<uint32>(29), 262u);
    EXPECT_EQ(data->read<uint32>(33), uint32(lfg::LFG_LOCKSTATUS_RAID_LOCKED));
}

// The client reads only the result and the role check state for the other results.
TEST(LFGPacketsTest, JoinResultOkWritesNoLockBlock)
{
    WorldPackets::LFG::LFGJoinResult packet;
    WorldPacket const* data = packet.Write();

    ASSERT_EQ(data->size(), 4u + 4u);
    EXPECT_EQ(data->read<uint32>(0), uint32(lfg::LFG_JOIN_OK));
    EXPECT_EQ(data->read<uint32>(4), uint32(lfg::LFG_ROLECHECK_DEFAULT));
}

// A solo player with every chosen dungeon locked gets result 5 with locks, which the client does not read.
TEST(LFGPacketsTest, JoinResultNotMeetReqsWritesNoLockBlock)
{
    WorldPackets::LFG::LFGJoinResult packet;
    packet.Result = lfg::LFG_JOIN_NOT_MEET_REQS;
    packet.LockMap[TestMember][258] = lfg::LFG_LOCKSTATUS_TOO_LOW_LEVEL;
    WorldPacket const* data = packet.Write();

    ASSERT_EQ(data->size(), 4u + 4u);
    EXPECT_EQ(data->read<uint32>(0), uint32(lfg::LFG_JOIN_NOT_MEET_REQS));
    EXPECT_EQ(data->read<uint32>(4), uint32(lfg::LFG_ROLECHECK_DEFAULT));
}
