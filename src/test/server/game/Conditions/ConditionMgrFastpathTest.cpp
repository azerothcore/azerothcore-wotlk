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

// Game headers first: IntegrationTestFixture.h has using namespace testing
#include "ConditionMgr.h"
#include "Define.h"
#include "GridDefines.h"
#include "SharedDefines.h"
#include "IntegrationTestFixture.h"
#include "TestCreature.h"
#include "gtest/gtest.h"
#include <memory>

namespace
{
Condition MakeLevelCondition(uint32 elseGroup, uint32 level, uint32 compType, bool negative = false)
{
    Condition cond;
    cond.SourceType = CONDITION_SOURCE_TYPE_SPELL;
    cond.ElseGroup = elseGroup;
    cond.ConditionType = CONDITION_LEVEL;
    cond.ConditionValue1 = level;
    cond.ConditionValue2 = compType;
    cond.NegativeCondition = negative;
    return cond;
}

Condition MakeMaskCondition(uint32 elseGroup, ConditionTypes type)
{
    Condition cond;
    cond.SourceType = CONDITION_SOURCE_TYPE_SPELL_IMPLICIT_TARGET;
    cond.ElseGroup = elseGroup;
    cond.ConditionType = type;
    return cond;
}

class ConditionMgrFastpathTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        Unit50 = std::make_unique<TestCreature>();
        Unit50->SetupForCombatTest(GetTestMap(), 91901, 91901);
        Unit50->SetLevel(50);
    }

    void TearDown() override
    {
        if (Unit50)
        {
            if (Unit50->IsInWorld())
                Unit50->RemoveFromWorld();

            Unit50.reset();
        }

        IntegrationTestFixture::TearDown();
    }

    std::unique_ptr<TestCreature> Unit50;
};
} // namespace

// cppcheck-suppress syntaxError
TEST_F(ConditionMgrFastpathTest, ZeroCopyMissReturnsSharedStaticEmptyList)
{
    ConditionList const& a = sConditionMgr->GetConditionsForNotGroupedEntry(CONDITION_SOURCE_TYPE_SPELL_PROC, 999999);
    ConditionList const& b = sConditionMgr->GetConditionsForSpellClickEvent(999999, 999999);
    ConditionList const& c = sConditionMgr->GetConditionsForSmartEvent(999999, 0, 0);
    ConditionList const& d = sConditionMgr->GetConditionsForVehicleSpell(999999, 999999);
    ConditionList const& e = sConditionMgr->GetConditionsForNpcVendorEvent(999999, 999999);
    ConditionList const& f = sConditionMgr->GetConditionsForObjectVisibility(Unit50.get());
    ConditionList const& g = sConditionMgr->GetConditionReferences(999999);

    EXPECT_TRUE(a.empty());
    EXPECT_EQ(&a, &b);
    EXPECT_EQ(&a, &c);
    EXPECT_EQ(&a, &d);
    EXPECT_EQ(&a, &e);
    EXPECT_EQ(&a, &f);
    EXPECT_EQ(&a, &g);
}

TEST_F(ConditionMgrFastpathTest, EmptyAndUnloadedConditionsMatchLegacySemantics)
{
    ConditionList empty;
    EXPECT_TRUE(sConditionMgr->IsObjectMeetToConditions(Unit50.get(), empty));

    Condition unloaded;
    unloaded.ElseGroup = 0;
    unloaded.ConditionType = CONDITION_NONE;
    unloaded.ReferenceId = 0;
    ConditionList unloadedOnly{ &unloaded };
    EXPECT_FALSE(sConditionMgr->IsObjectMeetToConditions(Unit50.get(), unloadedOnly));

    Condition pass = MakeLevelCondition(0, 50, COMP_TYPE_EQ);
    ConditionList mixedUnloadedAndPass{ &unloaded, &pass };
    EXPECT_TRUE(sConditionMgr->IsObjectMeetToConditions(Unit50.get(), mixedUnloadedAndPass));
}

TEST_F(ConditionMgrFastpathTest, SortedMultiElseGroupAndOrShortCircuitAndLastFailedCondition)
{
    // Group 0: level == 60 (fail) AND level == 50 (skipped)
    // Group 1: level >= 40 (pass) AND level <= 60 (pass) -> short-circuits true
    // Group 2: level == 70 (fail, must not be evaluated after Group 1 succeeds)
    Condition g0Fail = MakeLevelCondition(0, 60, COMP_TYPE_EQ);
    Condition g0Pass = MakeLevelCondition(0, 50, COMP_TYPE_EQ);
    Condition g1PassA = MakeLevelCondition(1, 40, COMP_TYPE_HIGH_EQ);
    Condition g1PassB = MakeLevelCondition(1, 60, COMP_TYPE_LOW_EQ);
    Condition g2Fail = MakeLevelCondition(2, 70, COMP_TYPE_EQ);

    ConditionList listPass{ &g0Fail, &g0Pass, &g1PassA, &g1PassB, &g2Fail };
    ConditionSourceInfo infoPass(Unit50.get());
    EXPECT_TRUE(sConditionMgr->IsObjectMeetToConditions(infoPass, listPass));
    // Group 0 failed on g0Fail, Group 1 passed and short-circuited before Group 2
    EXPECT_EQ(infoPass.mLastFailedCondition, &g0Fail);

    // All groups fail: Group 0 fails on g0Fail, Group 1 fails on g1Fail
    Condition g1Fail = MakeLevelCondition(1, 80, COMP_TYPE_EQ);
    ConditionList listFail{ &g0Fail, &g0Pass, &g1PassA, &g1Fail };
    ConditionSourceInfo infoFail(Unit50.get());
    EXPECT_FALSE(sConditionMgr->IsObjectMeetToConditions(infoFail, listFail));
    EXPECT_EQ(infoFail.mLastFailedCondition, &g1Fail);
}

TEST_F(ConditionMgrFastpathTest, UnsortedInterleavedElseGroupsEvaluateCorrectly)
{
    // Interleaved Group 0: first condition passes, second condition fails after Group 1.
    // Sorted fast-path must NOT prematurely short-circuit on the first Group 0 condition.
    Condition g0Pass = MakeLevelCondition(0, 50, COMP_TYPE_EQ);
    Condition g1Fail = MakeLevelCondition(1, 70, COMP_TYPE_EQ);
    Condition g0Fail = MakeLevelCondition(0, 60, COMP_TYPE_EQ);

    ConditionList interleavedFail{ &g0Pass, &g1Fail, &g0Fail };
    EXPECT_FALSE(sConditionMgr->IsObjectMeetToConditions(Unit50.get(), interleavedFail));

    // Interleaved where Group 0 passes both parts despite being split across Group 1 and Group 2
    Condition g2Fail = MakeLevelCondition(2, 80, COMP_TYPE_EQ);
    Condition g0PassB = MakeLevelCondition(0, 40, COMP_TYPE_HIGH_EQ);
    ConditionList interleavedPass{ &g2Fail, &g0Pass, &g1Fail, &g0PassB };
    EXPECT_TRUE(sConditionMgr->IsObjectMeetToConditions(Unit50.get(), interleavedPass));
}

TEST_F(ConditionMgrFastpathTest, NegativeConditionsWorkAcrossElseGroups)
{
    Condition notLevel50 = MakeLevelCondition(0, 50, COMP_TYPE_EQ, true);
    Condition notLevel60 = MakeLevelCondition(1, 60, COMP_TYPE_EQ, true);

    ConditionList failOnly{ &notLevel50 };
    EXPECT_FALSE(sConditionMgr->IsObjectMeetToConditions(Unit50.get(), failOnly));

    ConditionList orPass{ &notLevel50, &notLevel60 };
    EXPECT_TRUE(sConditionMgr->IsObjectMeetToConditions(Unit50.get(), orPass));
}

TEST_F(ConditionMgrFastpathTest, SearcherTypeMaskParitySortedAndUnsorted)
{
    ConditionList empty;
    EXPECT_EQ(sConditionMgr->GetSearcherTypeMaskForConditionList(empty), uint32(GRID_MAP_TYPE_MASK_ALL));

    // Sorted: Group 0 = (CREATURE|PLAYER) & CREATURE = CREATURE; Group 1 = PLAYER -> union = CREATURE|PLAYER
    Condition alive0 = MakeMaskCondition(0, CONDITION_ALIVE);
    Condition creature0 = MakeMaskCondition(0, CONDITION_CREATURE_TYPE);
    Condition player1 = MakeMaskCondition(1, CONDITION_TITLE);
    ConditionList sorted{ &alive0, &creature0, &player1 };
    EXPECT_EQ(sConditionMgr->GetSearcherTypeMaskForConditionList(sorted),
        uint32(GRID_MAP_TYPE_MASK_CREATURE | GRID_MAP_TYPE_MASK_PLAYER));

    // Unsorted interleaved: Group 0 = CREATURE & PLAYER = 0; Group 1 = PLAYER -> union = PLAYER
    Condition player0 = MakeMaskCondition(0, CONDITION_TITLE);
    ConditionList unsorted{ &creature0, &player1, &player0 };
    EXPECT_EQ(sConditionMgr->GetSearcherTypeMaskForConditionList(unsorted), uint32(GRID_MAP_TYPE_MASK_PLAYER));
}
