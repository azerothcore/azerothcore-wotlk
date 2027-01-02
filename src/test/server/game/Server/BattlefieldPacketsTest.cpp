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

#include "BattlefieldPackets.h"
#include "Opcodes.h"
#include "WorldPacket.h"
#include "gtest/gtest.h"

// cppcheck-suppress syntaxError
TEST(BattlefieldPacketsTest, EjectPendingWritesEveryField)
{
    for (bool remote : { false, true })
    {
        WorldPackets::Battlefield::BFMgrEjectPending packet;
        packet.BattleID = 0x01020304;
        packet.Remote = remote;

        WorldPacket data(*packet.Write());
        EXPECT_EQ(data.GetOpcode(), SMSG_BATTLEFIELD_MGR_EJECT_PENDING);
        ASSERT_EQ(data.size(), 5u);
        EXPECT_EQ(data.read<uint32>(), 0x01020304u);
        EXPECT_EQ(data.read<uint8>(), remote ? 1u : 0u);
    }
}

// cppcheck-suppress syntaxError
TEST(BattlefieldPacketsTest, QueueInviteWritesEveryField)
{
    WorldPackets::Battlefield::BFMgrQueueInvite packet;
    packet.BattleID = 0x01020304;
    packet.Warmup = true;

    WorldPacket data(*packet.Write());
    EXPECT_EQ(data.GetOpcode(), SMSG_BATTLEFIELD_MGR_QUEUE_INVITE);
    ASSERT_EQ(data.size(), 5u);
    EXPECT_EQ(data.read<uint32>(), 0x01020304u);
    EXPECT_EQ(data.read<uint8>(), 1u);
}

// cppcheck-suppress syntaxError
TEST(BattlefieldPacketsTest, QueueRequestResponseWritesEveryField)
{
    // One flag at a time, so that a swapped pair of flags can't pass.
    for (uint8 flag = 0; flag < 3; ++flag)
    {
        WorldPackets::Battlefield::BFMgrQueueRequestResponse packet;
        packet.BattleID = 0x01020304;
        packet.ZoneID = 0x05060708;
        packet.Accepted = flag == 0;
        packet.LoggingIn = flag == 1;
        packet.Warmup = flag == 2;

        WorldPacket data(*packet.Write());
        EXPECT_EQ(data.GetOpcode(), SMSG_BATTLEFIELD_MGR_QUEUE_REQUEST_RESPONSE);
        ASSERT_EQ(data.size(), 11u);
        EXPECT_EQ(data.read<uint32>(), 0x01020304u);
        EXPECT_EQ(data.read<uint32>(), 0x05060708u);
        for (uint8 i = 0; i < 3; ++i)
            EXPECT_EQ(data.read<uint8>(), i == flag ? 1u : 0u) << "flag " << uint32(i);
    }
}
