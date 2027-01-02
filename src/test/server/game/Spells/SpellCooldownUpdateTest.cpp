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

#include "GameTime.h"
// before the fixture: its `using namespace testing` makes Optional ambiguous in this header
#include "SpellHistory.h"
#include "IntegrationTestFixture.h"
#include "MotionMaster.h"
#include "MovementGenerator.h"
#include "SpellInfoTestHelper.h"
#include "gtest/gtest.h"
#include <thread>

using namespace std::chrono_literals;

namespace
{
constexpr uint32 SHORT_SPELL_ID = 99301;
constexpr uint32 LONG_SPELL_ID = 99302;
constexpr uint32 CATEGORY_ID = 99303;

class SpellCooldownUpdateTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        // Unit::Update runs the motion master, which needs a movement generator.
        if (!sMovementGeneratorRegistry->HasItem(IDLE_MOTION_TYPE))
            (new IdleMovementFactory())->RegisterSelf();

        // game time only moves when the test moves it
        GameTime::UpdateGameTimers();
    }

    static SpellHistory::Clock::time_point Now() { return GameTime::GetSystemTime(); }

    static void PassTimeBeyond(SpellHistory::Clock::time_point end)
    {
        std::this_thread::sleep_until(end + 1ms);
        GameTime::UpdateGameTimers();
    }

    TestCreature* CreateIdleCreature()
    {
        TestCreature* creature = CreateTestCreature(1, 1, TEST_FACTION_HOSTILE_TO_ALL);
        creature->GetMotionMaster()->MoveIdle();
        return creature;
    }
};
}

TEST_F(SpellCooldownUpdateTest, CooldownsAreErasedByTheFirstUpdateAfterTheyEnd)
{
    TestCreature* creature = CreateIdleCreature();
    SpellHistory* history = creature->GetSpellHistory();
    EXPECT_FALSE(creature->SpellHistoryNeedsUpdate());

    auto const shortEnd = Now();
    auto const longEnd = Now() + 500ms;
    history->AddCooldown(SHORT_SPELL_ID, 0, shortEnd, 0, Now());
    history->AddCooldown(LONG_SPELL_ID, 0, longEnd, 0, Now());
    EXPECT_TRUE(creature->SpellHistoryNeedsUpdate());

    creature->Unit::Update(1);
    EXPECT_EQ(history->GetSpellCooldowns().size(), 2u);

    PassTimeBeyond(shortEnd);
    creature->Unit::Update(1);
    EXPECT_EQ(history->GetSpellCooldowns().size(), 1u);
    EXPECT_TRUE(creature->SpellHistoryNeedsUpdate());

    PassTimeBeyond(longEnd);
    creature->Unit::Update(1);
    EXPECT_TRUE(history->GetSpellCooldowns().empty());
    EXPECT_FALSE(creature->SpellHistoryNeedsUpdate());
}

TEST_F(SpellCooldownUpdateTest, CategoryCooldownEndsWithTheUpdateAfterItsEnd)
{
    TestCreature* creature = CreateIdleCreature();
    SpellHistory* history = creature->GetSpellHistory();
    SpellCategoryEntry category{};
    category.Id = CATEGORY_ID;
    auto otherSpell = SpellInfoBuilder().WithId(LONG_SPELL_ID).BuildUnique();
    otherSpell->CategoryEntry = &category;

    auto const end = Now() + 20ms;
    history->AddCooldown(SHORT_SPELL_ID, 0, end, CATEGORY_ID, end);
    EXPECT_TRUE(creature->SpellHistoryNeedsUpdate());

    creature->Unit::Update(1);
    EXPECT_TRUE(history->HasCooldown(otherSpell.get()));

    PassTimeBeyond(end);
    creature->Unit::Update(1);
    EXPECT_FALSE(history->HasCooldown(otherSpell.get()));
    EXPECT_TRUE(history->GetSpellCooldowns().empty());
    EXPECT_FALSE(creature->SpellHistoryNeedsUpdate());
}

TEST_F(SpellCooldownUpdateTest, CooldownRestoredAfterDuelIsErasedAfterItEnds)
{
    TestPlayer* player = CreateTestPlayer();
    player->GetMotionMaster()->MoveIdle();
    SpellHistory* history = player->GetSpellHistory();

    auto const end = Now() + 20ms;
    history->AddCooldown(SHORT_SPELL_ID, 0, end, 0, Now());
    history->SaveCooldownStateBeforeDuel();
    history->ResetAllCooldowns();
    player->Unit::Update(1);
    EXPECT_FALSE(player->SpellHistoryNeedsUpdate());

    history->RestoreCooldownStateAfterDuel();
    EXPECT_TRUE(player->SpellHistoryNeedsUpdate());
    player->Unit::Update(1);
    EXPECT_EQ(history->GetSpellCooldowns().size(), 1u);

    PassTimeBeyond(end);
    player->Unit::Update(1);
    EXPECT_TRUE(history->GetSpellCooldowns().empty());
    EXPECT_FALSE(player->SpellHistoryNeedsUpdate());
}
