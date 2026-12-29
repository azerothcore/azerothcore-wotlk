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

#include "DBCStores.h"
#include "IntegrationTestFixture.h"
#include "gtest/gtest.h"

namespace
{

// Front range below zero for a level 80 target: only the minimum distance can detect
constexpr int32 STEALTH_MINIMUM_DISTANCE_ONLY = 1000;

// Front range of (30 + 79 * 5 - 400) * 0.3 = 7.5 yards plus the detector's combat reach
constexpr int32 STEALTH_WITH_FRONT_RANGE = 400;

constexpr uint32 TEST_DISPLAY_ID = 99651;
constexpr uint32 TEST_MODEL_ID = 99652;

class StealthDetectionTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        // a player that grows sends its collision height
        CreatureModelDataEntry* model = new CreatureModelDataEntry();
        model->Id = TEST_MODEL_ID;
        sCreatureModelDataStore.SetEntry(TEST_MODEL_ID, model);
        CreatureDisplayInfoEntry* display = new CreatureDisplayInfoEntry();
        display->Displayid = TEST_DISPLAY_ID;
        display->ModelId = TEST_MODEL_ID;
        sCreatureDisplayInfoStore.SetEntry(TEST_DISPLAY_ID, display);

        _target = CreateTestPlayer(1, "Rogue");
        _target->SetUInt32Value(UNIT_FIELD_LEVEL, 80);
        _target->m_stealth.AddFlag(STEALTH_GENERAL);
        SetTargetStealth(STEALTH_MINIMUM_DISTANCE_ONLY);
    }

    void TearDown() override
    {
        sCreatureDisplayInfoStore.SetEntry(TEST_DISPLAY_ID, nullptr);
        sCreatureModelDataStore.SetEntry(TEST_MODEL_ID, nullptr);
        IntegrationTestFixture::TearDown();
    }

    void SetTargetStealth(int32 value)
    {
        _target->m_stealth.SetValue(STEALTH_GENERAL, value);
    }

    TestCreature* CreateCreatureDetector(float combatReach)
    {
        TestCreature* creature = CreateTestCreature(100, 99001, TEST_FACTION_HOSTILE_TO_ALL);
        creature->SetFloatValue(UNIT_FIELD_COMBATREACH, combatReach);
        return creature;
    }

    // Setting the scale also sets the combat reach, which the fixture leaves at 0
    TestPlayer* CreatePlayerDetector(float scale)
    {
        TestPlayer* player = CreateTestPlayer(2, "Observer");
        player->SetUInt32Value(UNIT_FIELD_LEVEL, 80);
        player->SetNativeDisplayId(TEST_DISPLAY_ID);
        player->SetObjectScale(scale);
        return player;
    }

    // The detector faces +X: the target is in front when x is positive, behind when it is negative
    bool DetectsAt(Unit* detector, float x, bool checkAlert = false)
    {
        detector->Relocate(0.0f, 0.0f, 0.0f, 0.0f);
        _target->Relocate(x, 0.0f, 0.0f, 0.0f);
        return detector->CanSeeOrDetect(_target, false, false, checkAlert);
    }

    TestPlayer* _target = nullptr;
};

// cppcheck-suppress syntaxError
TEST_F(StealthDetectionTest, LargeCreatureDoesNotDetectBehindInsideCombatReach)
{
    TestCreature* creature = CreateCreatureDetector(3.0f);

    EXPECT_FALSE(DetectsAt(creature, -2.0f));
    EXPECT_FALSE(DetectsAt(creature, -1.5f));
    EXPECT_TRUE(DetectsAt(creature, -1.4f));
}

// cppcheck-suppress syntaxError
TEST_F(StealthDetectionTest, SmallCreatureDetectsBehindBelowMinimumDistance)
{
    TestCreature* creature = CreateCreatureDetector(1.0f);

    EXPECT_TRUE(DetectsAt(creature, -1.4f));
    EXPECT_FALSE(DetectsAt(creature, -1.6f));
}

// cppcheck-suppress syntaxError
TEST_F(StealthDetectionTest, PlayerDetectsBehindBelowMinimumDistance)
{
    TestPlayer* observer = CreatePlayerDetector(1.0f);

    EXPECT_TRUE(DetectsAt(observer, -1.4f));
    EXPECT_FALSE(DetectsAt(observer, -1.6f));
}

// cppcheck-suppress syntaxError
TEST_F(StealthDetectionTest, ScaledPlayerDoesNotDetectBehindInsideCombatReach)
{
    TestPlayer* observer = CreatePlayerDetector(1.5f);
    ASSERT_FLOAT_EQ(observer->GetCombatReach(), 2.25f);

    EXPECT_FALSE(DetectsAt(observer, -1.6f));
    EXPECT_TRUE(DetectsAt(observer, -1.4f));
}

// cppcheck-suppress syntaxError
TEST_F(StealthDetectionTest, CreatureDetectsInFrontBelowMinimumDistance)
{
    TestCreature* creature = CreateCreatureDetector(1.0f);
    EXPECT_TRUE(DetectsAt(creature, 1.4f));

    creature->SetFloatValue(UNIT_FIELD_COMBATREACH, 3.0f);
    EXPECT_TRUE(DetectsAt(creature, 1.4f));
    EXPECT_FALSE(DetectsAt(creature, 2.0f));
}

// cppcheck-suppress syntaxError
TEST_F(StealthDetectionTest, FrontRangeStillAddsCombatReach)
{
    SetTargetStealth(STEALTH_WITH_FRONT_RANGE);

    TestCreature* creature = CreateCreatureDetector(3.0f);
    EXPECT_TRUE(DetectsAt(creature, 10.0f));
    EXPECT_FALSE(DetectsAt(creature, 11.0f));

    creature->SetFloatValue(UNIT_FIELD_COMBATREACH, 1.0f);
    EXPECT_TRUE(DetectsAt(creature, 8.0f));
    EXPECT_FALSE(DetectsAt(creature, 9.0f));
}

// The alert range is 10.5 * 1.08 + 1.5 = 12.84 yards, below the 20 yard attack distance that would cancel the alert
// cppcheck-suppress syntaxError
TEST_F(StealthDetectionTest, AlertRangeStillAddsCombatReach)
{
    SetTargetStealth(STEALTH_WITH_FRONT_RANGE);

    TestCreature* creature = CreateCreatureDetector(3.0f);
    EXPECT_TRUE(DetectsAt(creature, 12.0f, true));
    EXPECT_FALSE(DetectsAt(creature, 13.0f, true));
    EXPECT_FALSE(DetectsAt(creature, 12.0f));
}

} // namespace
