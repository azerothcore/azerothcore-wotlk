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

// SMSG_SPELLBREAKLOG: the client reads packed victim guid, packed caster guid, uint32 breaking spell id
// (0 for melee), uint8 unused (0), uint32 count, then per broken aura uint32 spell id + uint8 harmful (1 = DEBUFF).
TEST(CombatLogPacketsTest, SpellBreakLogWritesExpectedLayout)
{
    ObjectGuid const victim = ObjectGuid::Create<HighGuid::Unit>(6, 0x42);
    ObjectGuid const caster = ObjectGuid::Create<HighGuid::Player>(0x1234);

    WorldPackets::CombatLog::SpellBreakLog packet;
    packet.Victim = victim;
    packet.Caster = caster;
    packet.BreakingSpellId = 133; // Fireball
    packet.Auras.push_back({ 118, true });  // Polymorph (debuff)
    packet.Auras.push_back({ 1243, false }); // Buff
    WorldPacket const* data = packet.Write();

    ASSERT_EQ(data->GetOpcode(), SMSG_SPELLBREAKLOG);

    WorldPacket read(*data);
    ObjectGuid readVictim;
    ObjectGuid readCaster;
    read >> readVictim.ReadAsPacked();
    read >> readCaster.ReadAsPacked();
    EXPECT_EQ(readVictim, victim);
    EXPECT_EQ(readCaster, caster);
    EXPECT_EQ(read.read<uint32>(), 133u);
    EXPECT_EQ(read.read<uint8>(), 0u);
    EXPECT_EQ(read.read<uint32>(), 2u);
    EXPECT_EQ(read.read<uint32>(), 118u);
    EXPECT_EQ(read.read<uint8>(), 1u);
    EXPECT_EQ(read.read<uint32>(), 1243u);
    EXPECT_EQ(read.read<uint8>(), 0u);
    EXPECT_EQ(read.rpos(), read.size());
}

TEST(CombatLogPacketsTest, SpellBreakLogHandlesEmptyCasterGuidAndMelee)
{
    ObjectGuid const victim = ObjectGuid::Create<HighGuid::Player>(0x55);

    WorldPackets::CombatLog::SpellBreakLog packet;
    packet.Victim = victim;
    packet.Caster = ObjectGuid::Empty;
    packet.BreakingSpellId = 0;
    packet.Auras.push_back({ 118, true });
    WorldPacket const* data = packet.Write();

    ASSERT_EQ(data->GetOpcode(), SMSG_SPELLBREAKLOG);

    WorldPacket read(*data);
    ObjectGuid readVictim;
    ObjectGuid readCaster;
    read >> readVictim.ReadAsPacked();
    read >> readCaster.ReadAsPacked();
    EXPECT_EQ(readVictim, victim);
    EXPECT_EQ(readCaster, ObjectGuid::Empty);
    EXPECT_EQ(read.read<uint32>(), 0u);
    EXPECT_EQ(read.read<uint8>(), 0u);
    EXPECT_EQ(read.read<uint32>(), 1u);
    EXPECT_EQ(read.read<uint32>(), 118u);
    EXPECT_EQ(read.read<uint8>(), 1u);
    EXPECT_EQ(read.rpos(), read.size());
}

// SMSG_DESTRUCTIBLE_BUILDING_DAMAGE: the client reads packed building guid, packed caster guid, packed owner guid,
// int32 damage (a heal unless it is above 0), uint32 spell id.
TEST(CombatLogPacketsTest, DestructibleBuildingDamageWritesExpectedLayout)
{
    ObjectGuid const building = ObjectGuid::Create<HighGuid::GameObject>(190722, 0x51);
    ObjectGuid const caster = ObjectGuid::Create<HighGuid::Vehicle>(28781, 0x42);
    ObjectGuid const owner = ObjectGuid::Create<HighGuid::Player>(0x1234);

    WorldPackets::CombatLog::DestructibleBuildingDamage packet;
    packet.Building = building;
    packet.Caster = caster;
    packet.Owner = owner;
    packet.Damage = -500;
    packet.SpellId = 50652; // Ram
    WorldPacket const* data = packet.Write();

    ASSERT_EQ(data->GetOpcode(), SMSG_DESTRUCTIBLE_BUILDING_DAMAGE);

    WorldPacket read(*data);
    ObjectGuid guid;
    read >> guid.ReadAsPacked();
    EXPECT_EQ(guid, building);
    read >> guid.ReadAsPacked();
    EXPECT_EQ(guid, caster);
    read >> guid.ReadAsPacked();
    EXPECT_EQ(guid, owner);
    EXPECT_EQ(read.read<int32>(), -500);
    EXPECT_EQ(read.read<uint32>(), 50652u);
    EXPECT_EQ(read.rpos(), read.size());
}
