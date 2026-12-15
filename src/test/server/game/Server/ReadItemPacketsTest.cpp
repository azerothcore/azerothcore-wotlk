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

#include "ItemPackets.h"
#include "Opcodes.h"
#include "WorldPacket.h"
#include "gtest/gtest.h"

namespace
{
uint64 const ItemGuid = UI64LIT(0x4000000000046FCA);
}

// The client reads SMSG_READ_ITEM_OK as the item guid alone.
TEST(ReadItemPacketsTest, OkWritesItemGuid)
{
    WorldPackets::Item::ReadItemResultOK packet;
    packet.Item = ObjectGuid(ItemGuid);
    WorldPacket const* data = packet.Write();

    EXPECT_EQ(data->GetOpcode(), SMSG_READ_ITEM_OK);
    ASSERT_EQ(data->size(), 8u);
    EXPECT_EQ(data->read<uint64>(0), ItemGuid);
}

// The client reads SMSG_READ_ITEM_FAILED as the item guid, then a uint8 subcode.
TEST(ReadItemPacketsTest, FailedWritesSubcodeAfterItemGuid)
{
    WorldPackets::Item::ReadItemResultFailed packet;
    packet.Item = ObjectGuid(ItemGuid);
    WorldPacket const* data = packet.Write();

    EXPECT_EQ(data->GetOpcode(), SMSG_READ_ITEM_FAILED);
    ASSERT_EQ(data->size(), 9u);
    EXPECT_EQ(data->read<uint64>(0), ItemGuid);
    // Any subcode but 0 and 1 closes the item text the client opened while waiting.
    EXPECT_EQ(data->read<uint8>(8), 2);
}

// Only subcode 1 is followed by a uint32 delay.
TEST(ReadItemPacketsTest, FailedWritesDelayOnlyWithSubcode1)
{
    WorldPackets::Item::ReadItemResultFailed packet;
    packet.Item = ObjectGuid(ItemGuid);
    packet.Subcode = 1;
    packet.Delay = 5000;
    WorldPacket const* data = packet.Write();

    ASSERT_EQ(data->size(), 13u);
    EXPECT_EQ(data->read<uint64>(0), ItemGuid);
    EXPECT_EQ(data->read<uint8>(8), 1);
    EXPECT_EQ(data->read<uint32>(9), 5000u);
}
