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
struct DestroyItemFields
{
    uint8 Bag = 0;
    uint8 Slot = 0;
    uint32 Count = 0;
};

// CMSG_DESTROYITEM as the 3.3.5a client sends it: uint8 bag, uint8 slot, uint32 count.
DestroyItemFields ReadDestroyItem(uint8 bag, uint8 slot, uint32 count)
{
    WorldPacket data(CMSG_DESTROYITEM, 6);
    data << uint8(bag) << uint8(slot) << uint32(count);

    WorldPackets::Item::DestroyItem packet(std::move(data));
    packet.Read();
    EXPECT_EQ(packet.GetRawPacket()->rpos(), packet.GetRawPacket()->size());

    DestroyItemFields fields;
    fields.Bag = packet.Bag;
    fields.Slot = packet.Slot;
    fields.Count = packet.Count;
    return fields;
}
}

TEST(ItemPacketsTest, DestroyItemReadsBagAndSlot)
{
    DestroyItemFields packet = ReadDestroyItem(255, 23, 5);
    EXPECT_EQ(packet.Bag, 255);
    EXPECT_EQ(packet.Slot, 23);
    EXPECT_EQ(packet.Count, 5u);
}

TEST(ItemPacketsTest, DestroyItemZeroCountMeansWholeStack)
{
    EXPECT_EQ(ReadDestroyItem(255, 23, 0).Count, 0u);
}

TEST(ItemPacketsTest, DestroyItemCountAbove255IsNotTruncated)
{
    // Ammo stacks to 1000, so a split stack can hold any of these.
    EXPECT_EQ(ReadDestroyItem(255, 23, 256).Count, 256u);
    EXPECT_EQ(ReadDestroyItem(255, 23, 300).Count, 300u);
    EXPECT_EQ(ReadDestroyItem(255, 23, 1000).Count, 1000u);
}
