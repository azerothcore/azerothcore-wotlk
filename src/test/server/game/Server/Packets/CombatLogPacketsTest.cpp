/*
 * This file is part of the AzerothCore Project. See AUTHORS file for Copyright information
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS
 * FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program. If not, see <http://www.gnu.org/licenses/>.
 */

#include "CombatLogPackets.h"
#include "gtest/gtest.h"

// SMSG_ENVIRONMENTAL_DAMAGE_LOG: the client reads victim guid, uint8 type, uint32 damage, uint32 absorbed,
// uint32 resisted, and shows "Absorb" from the first of the two and "Resist" from the second.
TEST(CombatLogPacketsTest, EnvironmentalDamageLogWritesAbsorbedBeforeResisted)
{
    ObjectGuid const victim = ObjectGuid::Create<HighGuid::Player>(0x1234);

    WorldPackets::CombatLog::EnvironmentalDamageLog packet;
    packet.Victim = victim;
    packet.Type = DAMAGE_LAVA;
    packet.Amount = 100;
    packet.Absorbed = 450;
    packet.Resisted = 130;
    WorldPacket const* data = packet.Write();

    ASSERT_EQ(data->GetOpcode(), SMSG_ENVIRONMENTAL_DAMAGE_LOG);
    ASSERT_EQ(data->size(), 21u);

    WorldPacket read(*data);
    EXPECT_EQ(read.read<uint64>(), victim.GetRawValue());
    EXPECT_EQ(read.read<uint8>(), uint8(DAMAGE_LAVA));
    EXPECT_EQ(read.read<uint32>(), 100u); // damage
    EXPECT_EQ(read.read<uint32>(), 450u); // absorbed
    EXPECT_EQ(read.read<uint32>(), 130u); // resisted
    EXPECT_EQ(read.rpos(), read.size());
}
