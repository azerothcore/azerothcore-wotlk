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

#include "MiscPackets.h"
#include "Opcodes.h"
#include "WorldPacket.h"
#include "gtest/gtest.h"

namespace
{
// `worldport 0 -9448.55 68.236 56.3225 180` (Goldshire, facing 180 degrees) as the 3.3.5a client sends it:
// uint32 time, uint32 map, uint64 transport guid (always 0), float x, y, z, facing in radians.
uint8 const WorldportBytes[] =
{
    0x4d, 0x18, 0x28, 0x00,
    0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x33, 0xa2, 0x13, 0xc6,
    0xd5, 0x78, 0x88, 0x42,
    0x3d, 0x4a, 0x61, 0x42,
    0xdb, 0x0f, 0x49, 0x40
};
}

TEST(WorldTeleportPacketsTest, ReadsClientLayout)
{
    WorldPacket data(CMSG_WORLD_TELEPORT, 4 + 4 + 8 + 4 * 4);
    data << uint32(123456) << uint32(530) << uint64(0);
    data << float(-3961.64f) << float(-13931.2f) << float(100.614f) << float(4.09213f);

    WorldPackets::Misc::WorldTeleport packet(std::move(data));
    packet.Read();

    EXPECT_EQ(packet.Time, 123456u);
    EXPECT_EQ(packet.MapID, 530u);
    EXPECT_TRUE(packet.TransportGuid.IsEmpty());
    EXPECT_FLOAT_EQ(packet.PositionX, -3961.64f);
    EXPECT_FLOAT_EQ(packet.PositionY, -13931.2f);
    EXPECT_FLOAT_EQ(packet.PositionZ, 100.614f);
    EXPECT_FLOAT_EQ(packet.Orientation, 4.09213f);
    EXPECT_EQ(packet.GetRawPacket()->rpos(), packet.GetRawPacket()->size());
}

TEST(WorldTeleportPacketsTest, ReadsWorldportCommandBytes)
{
    WorldPacket data(CMSG_WORLD_TELEPORT, sizeof(WorldportBytes));
    data.append(WorldportBytes, sizeof(WorldportBytes));

    WorldPackets::Misc::WorldTeleport packet(std::move(data));
    packet.Read();

    EXPECT_EQ(packet.Time, 0x0028184du);
    EXPECT_EQ(packet.MapID, 0u);
    EXPECT_TRUE(packet.TransportGuid.IsEmpty());
    EXPECT_FLOAT_EQ(packet.PositionX, -9448.55f);
    EXPECT_FLOAT_EQ(packet.PositionY, 68.236f);
    EXPECT_FLOAT_EQ(packet.PositionZ, 56.3225f);
    EXPECT_FLOAT_EQ(packet.Orientation, 180 * 0.017453292f);
    EXPECT_EQ(packet.GetRawPacket()->rpos(), packet.GetRawPacket()->size());
}
