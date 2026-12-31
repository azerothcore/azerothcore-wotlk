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

#include "gtest/gtest.h"
#include "IntegrationTestFixture.h"

// Haste must shorten the swing interval but never the per-swing rage reward.
TEST_F(IntegrationTestFixture, HasteChangesIntervalNotRage)
{
    TestPlayer* player = CreateTestPlayer(1, "RageTest", SEC_PLAYER);
    player->SetUInt32Value(UNIT_FIELD_LEVEL, 80);
    player->SetMaxPower(POWER_RAGE, 10000);
    player->SetAttackTime(BASE_ATTACK, 2000);

    uint32 const before = player->GetPower(POWER_RAGE);
    player->RewardRage(1000, player->GetRageWeaponSpeedHitFactor(BASE_ATTACK), true);
    uint32 const rageNoHaste = player->GetPower(POWER_RAGE) - before;
    EXPECT_GT(rageNoHaste, 0u); // rage was granted

    player->ApplyAttackTimePercentMod(BASE_ATTACK, 50.0f, true); // 50% haste

    EXPECT_FLOAT_EQ(player->GetRageWeaponSpeedHitFactor(BASE_ATTACK), 7.0f); // 2000/1000 * 3.5

    uint32 const beforeHasted = player->GetPower(POWER_RAGE);
    player->RewardRage(1000, player->GetRageWeaponSpeedHitFactor(BASE_ATTACK), true);
    uint32 const rageHasted = player->GetPower(POWER_RAGE) - beforeHasted;

    EXPECT_EQ(rageHasted, rageNoHaste); // per-swing rage unaffected by haste

    player->resetAttackTimer(BASE_ATTACK);
    EXPECT_EQ(player->getAttackTimer(BASE_ATTACK), 1333); // 2000 / 1.5 (50% haste)
}

// 1.6 * 3.5 = 5.6: a 332 damage hit at level 70 gives 7.3 rage, not the 7.0 of a factor cut to 5
TEST_F(IntegrationTestFixture, WeaponSpeedFactorKeepsItsFraction)
{
    TestPlayer* player = CreateTestPlayer(1, "RageFraction", SEC_PLAYER);
    player->SetUInt32Value(UNIT_FIELD_LEVEL, 70);
    player->SetMaxPower(POWER_RAGE, 10000);
    player->SetAttackTime(BASE_ATTACK, 1600);
    player->SetAttackTime(OFF_ATTACK, 1700);

    EXPECT_FLOAT_EQ(player->GetRageWeaponSpeedHitFactor(BASE_ATTACK), 5.6f);
    EXPECT_FLOAT_EQ(player->GetRageWeaponSpeedHitFactor(OFF_ATTACK), 2.975f); // 1.7 * 1.75

    uint32 const before = player->GetPower(POWER_RAGE);
    player->RewardRage(332, player->GetRageWeaponSpeedHitFactor(BASE_ATTACK), true);
    EXPECT_EQ(player->GetPower(POWER_RAGE) - before, 73u);
}
