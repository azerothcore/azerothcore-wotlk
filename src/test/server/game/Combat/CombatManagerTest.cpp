/*
 * This file is part of the AzerothCore Project. See AUTHORS file for Copyright information
 *
 * This program is free software; you can redistribute it and/or modify it under
 * the terms of the GNU General Public License as published by the Free Software
 * Foundation; either version 2 of the License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS
 * FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License along with
 * this program. If not, see <http://www.gnu.org/licenses/>.
 */

#include "CombatManager.h"
#include "DBCStores.h"
#include "gmock/gmock.h"
#include "gtest/gtest.h"
#include "TestCreature.h"
#include "TestMap.h"
#include "ThreatManager.h"
#include "World.h"
#include "WorldMock.h"

using namespace testing;

namespace
{

// ============================================================================
// Integration tests for CombatManager and evade timer system.
// Uses TestCreature/TestMap with hostile DBC faction entries.
// ============================================================================
class CombatManagerIntegrationTest : public ::testing::Test
{
protected:
    void SetUp() override
    {
        _previousWorld = std::move(sWorld);
        _worldMock = new NiceMock<WorldMock>();

        ON_CALL(*_worldMock, getIntConfig(_)).WillByDefault(Return(0));
        ON_CALL(*_worldMock, getFloatConfig(_)).WillByDefault(Return(1.0f));
        ON_CALL(*_worldMock, getBoolConfig(_)).WillByDefault(Return(false));
        static std::string emptyString;
        ON_CALL(*_worldMock, GetDataPath()).WillByDefault(ReturnRef(emptyString));

        sWorld.reset(_worldMock);

        // Insert two mutually hostile DBC faction entries
        auto* factionA = new FactionTemplateEntry{};
        factionA->ID = 90001;
        factionA->faction = 90001;
        factionA->factionFlags = 0;
        factionA->ourMask = 1;
        factionA->friendlyMask = 0;
        factionA->hostileMask = 2;
        for (auto& e : factionA->enemyFaction) e = 0;
        for (auto& f : factionA->friendFaction) f = 0;
        sFactionTemplateStore.SetEntry(90001, factionA);

        auto* factionB = new FactionTemplateEntry{};
        factionB->ID = 90002;
        factionB->faction = 90002;
        factionB->factionFlags = 0;
        factionB->ourMask = 2;
        factionB->friendlyMask = 0;
        factionB->hostileMask = 1;
        for (auto& e : factionB->enemyFaction) e = 0;
        for (auto& f : factionB->friendFaction) f = 0;
        sFactionTemplateStore.SetEntry(90002, factionB);

        TestMap::EnsureDBC();
        _map = new TestMap();

        _creatureA = new TestCreature();
        _creatureA->SetupForCombatTest(_map, 1, 12345);
        _creatureA->SetFaction(90001);

        _creatureB = new TestCreature();
        _creatureB->SetupForCombatTest(_map, 2, 12346);
        _creatureB->SetFaction(90002);
    }

    void TearDown() override
    {
        _creatureA->CleanupCombatState();
        _creatureB->CleanupCombatState();
        delete _creatureA;
        delete _creatureB;
        delete _map;
        sWorld = std::move(_previousWorld);
    }

    std::unique_ptr<IWorld> _previousWorld;
    NiceMock<WorldMock>* _worldMock = nullptr;
    TestMap* _map = nullptr;
    TestCreature* _creatureA = nullptr;
    TestCreature* _creatureB = nullptr;
};

// ============================================================================
// SetInCombatWith Tests
// ============================================================================

// cppcheck-suppress syntaxError
TEST_F(CombatManagerIntegrationTest, SetInCombatWith_CreatesReference)
{
    EXPECT_FALSE(_creatureA->TestGetCombatMgr().HasCombat());

    bool result = _creatureA->TestGetCombatMgr().SetInCombatWith(_creatureB);

    EXPECT_TRUE(result);
    EXPECT_TRUE(_creatureA->TestGetCombatMgr().HasCombat());
    EXPECT_TRUE(_creatureA->TestGetCombatMgr().IsInCombatWith(_creatureB));
    // Combat is bidirectional
    EXPECT_TRUE(_creatureB->TestGetCombatMgr().HasCombat());
    EXPECT_TRUE(_creatureB->TestGetCombatMgr().IsInCombatWith(_creatureA));
}

TEST_F(CombatManagerIntegrationTest, SetInCombatWith_SameUnit_Fails)
{
    EXPECT_FALSE(CombatManager::CanBeginCombat(_creatureA, _creatureA));
}

TEST_F(CombatManagerIntegrationTest, SetInCombatWith_DeadUnit_Fails)
{
    _creatureB->SetAlive(false);

    EXPECT_FALSE(CombatManager::CanBeginCombat(_creatureA, _creatureB));
}

TEST_F(CombatManagerIntegrationTest, SetInCombatWith_DifferentPhase_Fails)
{
    _creatureB->SetPhase(2);

    EXPECT_FALSE(CombatManager::CanBeginCombat(_creatureA, _creatureB));
}

// ============================================================================
// EndAllPvECombat Tests
// ============================================================================

TEST_F(CombatManagerIntegrationTest, EndAllPvECombat_ClearsAll)
{
    _creatureA->TestGetCombatMgr().SetInCombatWith(_creatureB);
    EXPECT_TRUE(_creatureA->TestGetCombatMgr().HasCombat());

    _creatureA->TestGetCombatMgr().EndAllPvECombat();

    EXPECT_FALSE(_creatureA->TestGetCombatMgr().HasCombat());
}

TEST_F(CombatManagerIntegrationTest, EndAllPvECombat_AlsoClearsThreat)
{
    _creatureA->TestGetThreatMgr().AddThreat(_creatureB, 100.0f);
    EXPECT_TRUE(_creatureA->TestGetThreatMgr().IsThreatenedBy(_creatureB));

    _creatureA->TestGetCombatMgr().EndAllPvECombat();

    EXPECT_FALSE(_creatureA->TestGetThreatMgr().IsThreatenedBy(_creatureB));
    EXPECT_EQ(_creatureA->TestGetThreatMgr().GetThreatListSize(), 0u);
}

// ============================================================================
// HasCombat Tests
// ============================================================================

TEST_F(CombatManagerIntegrationTest, HasCombat_ReflectsState)
{
    EXPECT_FALSE(_creatureA->TestGetCombatMgr().HasCombat());

    _creatureA->TestGetCombatMgr().SetInCombatWith(_creatureB);
    EXPECT_TRUE(_creatureA->TestGetCombatMgr().HasCombat());

    _creatureA->TestGetCombatMgr().EndAllPvECombat();
    EXPECT_FALSE(_creatureA->TestGetCombatMgr().HasCombat());
}

// ============================================================================
// Evade Timer Tests
// ============================================================================

TEST_F(CombatManagerIntegrationTest, EvadeTimer_StartAndExpiry)
{
    EXPECT_FALSE(_creatureA->TestGetCombatMgr().IsInEvadeMode());

    _creatureA->TestGetCombatMgr().StartEvadeTimer();

    EXPECT_TRUE(_creatureA->TestGetCombatMgr().IsInEvadeMode());
}

TEST_F(CombatManagerIntegrationTest, EvadeState_Transitions)
{
    EXPECT_EQ(_creatureA->TestGetCombatMgr().GetEvadeState(), EVADE_STATE_NONE);

    _creatureA->TestGetCombatMgr().SetEvadeState(EVADE_STATE_HOME);
    EXPECT_EQ(_creatureA->TestGetCombatMgr().GetEvadeState(), EVADE_STATE_HOME);
    EXPECT_TRUE(_creatureA->TestGetCombatMgr().IsEvadingHome());
    EXPECT_TRUE(_creatureA->TestGetCombatMgr().IsInEvadeMode());

    _creatureA->TestGetCombatMgr().StopEvade();
    EXPECT_EQ(_creatureA->TestGetCombatMgr().GetEvadeState(), EVADE_STATE_NONE);
    EXPECT_FALSE(_creatureA->TestGetCombatMgr().IsInEvadeMode());
}

// ============================================================================
// ContinueEvadeRegen Tests
// ============================================================================

TEST_F(CombatManagerIntegrationTest, ContinueEvadeRegen_KeepsRegenActive)
{
    auto& cm = _creatureA->TestGetCombatMgr();

    // StartEvadeTimer begins at 10s — NOT in regen zone yet
    cm.StartEvadeTimer();
    EXPECT_TRUE(cm.IsInEvadeMode());
    EXPECT_FALSE(cm.IsEvadeRegen());

    // ContinueEvadeRegen sets timer to regen threshold
    cm.ContinueEvadeRegen();
    EXPECT_TRUE(cm.IsInEvadeMode());
    EXPECT_TRUE(cm.IsEvadeRegen());

    // After partial countdown, still in regen zone
    cm.Update(3000);
    EXPECT_TRUE(cm.IsEvadeRegen());
}

TEST_F(CombatManagerIntegrationTest, ContinueEvadeRegen_StopEvadeClearsIt)
{
    auto& cm = _creatureA->TestGetCombatMgr();

    cm.ContinueEvadeRegen();
    EXPECT_TRUE(cm.IsEvadeRegen());

    cm.StopEvade();
    EXPECT_FALSE(cm.IsEvadeRegen());
    EXPECT_FALSE(cm.IsInEvadeMode());
}

// ============================================================================
// Constants Tests (compacted)
// ============================================================================

TEST_F(CombatManagerIntegrationTest, EvadeConstants)
{
    constexpr uint32 duration = CombatManager::EVADE_TIMER_DURATION;
    constexpr uint32 delay = CombatManager::EVADE_REGEN_DELAY;
    constexpr uint32 pvpTimeout = PvPCombatReference::PVP_COMBAT_TIMEOUT;

    EXPECT_EQ(duration, 10000u);
    EXPECT_EQ(delay, 5000u);
    EXPECT_EQ(pvpTimeout, 5000u);
    EXPECT_EQ(delay * 2, duration);

    EXPECT_EQ(static_cast<uint8>(EVADE_STATE_NONE), 0);
    EXPECT_EQ(static_cast<uint8>(EVADE_STATE_COMBAT), 1);
    EXPECT_EQ(static_cast<uint8>(EVADE_STATE_HOME), 2);
}

// ============================================================================
// Individual CombatReference::EndCombat Tests (Issue #4 regression)
// Used by SetImmuneToPC/NPC to end specific combat references
// ============================================================================

TEST_F(CombatManagerIntegrationTest, EndCombat_SingleReference_KeepsOthers)
{
    TestCreature* creatureC = new TestCreature();
    creatureC->SetupForCombatTest(_map, 3, 12347);
    creatureC->SetFaction(90002);

    // A in combat with both B and C
    _creatureA->TestGetCombatMgr().SetInCombatWith(_creatureB);
    _creatureA->TestGetCombatMgr().SetInCombatWith(creatureC);
    EXPECT_TRUE(_creatureA->TestGetCombatMgr().IsInCombatWith(_creatureB));
    EXPECT_TRUE(_creatureA->TestGetCombatMgr().IsInCombatWith(creatureC));

    // End only the reference with B
    auto const& refs = _creatureA->TestGetCombatMgr().GetPvECombatRefs();
    CombatReference* refToEnd = nullptr;
    for (auto const& pair : refs)
        if (pair.second->GetOther(_creatureA) == _creatureB)
            refToEnd = pair.second;

    ASSERT_NE(refToEnd, nullptr);
    refToEnd->EndCombat();

    // B reference gone, C reference remains
    EXPECT_FALSE(_creatureA->TestGetCombatMgr().IsInCombatWith(_creatureB));
    EXPECT_TRUE(_creatureA->TestGetCombatMgr().IsInCombatWith(creatureC));
    EXPECT_TRUE(_creatureA->TestGetCombatMgr().HasCombat());

    creatureC->CleanupCombatState();
    delete creatureC;
}

TEST_F(CombatManagerIntegrationTest, EndCombat_AlsoClearsThreatForThatRef)
{
    // Add threat (which implies combat)
    _creatureA->TestGetThreatMgr().AddThreat(_creatureB, 100.0f);
    EXPECT_TRUE(_creatureA->TestGetThreatMgr().IsThreatenedBy(_creatureB));
    EXPECT_TRUE(_creatureA->TestGetCombatMgr().IsInCombatWith(_creatureB));

    // End the combat reference directly
    auto const& refs = _creatureA->TestGetCombatMgr().GetPvECombatRefs();
    ASSERT_FALSE(refs.empty());
    auto it = refs.begin();
    it->second->EndCombat();

    // Both combat and threat should be cleared
    EXPECT_FALSE(_creatureA->TestGetCombatMgr().IsInCombatWith(_creatureB));
    EXPECT_FALSE(_creatureA->TestGetThreatMgr().IsThreatenedBy(_creatureB));
}

TEST_F(CombatManagerIntegrationTest, EndCombat_BidirectionalCleanup)
{
    _creatureA->TestGetCombatMgr().SetInCombatWith(_creatureB);

    // End from A's side
    auto const& refs = _creatureA->TestGetCombatMgr().GetPvECombatRefs();
    ASSERT_FALSE(refs.empty());
    refs.begin()->second->EndCombat();

    // Both sides should be cleaned up
    EXPECT_FALSE(_creatureA->TestGetCombatMgr().HasCombat());
    EXPECT_FALSE(_creatureB->TestGetCombatMgr().HasCombat());
}

// ============================================================================
// SetImmuneToNPC Tests (selective EndCombat by unit flag)
// ============================================================================

TEST_F(CombatManagerIntegrationTest, SetImmuneToNPC_EndsCombatWithNPCs)
{
    TestCreature* creatureC = new TestCreature();
    creatureC->SetupForCombatTest(_map, 3, 12347);
    creatureC->SetFaction(90002);

    // A in combat with both B and C (all NPCs, none have UNIT_FLAG_PLAYER_CONTROLLED)
    _creatureA->TestGetCombatMgr().SetInCombatWith(_creatureB);
    _creatureA->TestGetCombatMgr().SetInCombatWith(creatureC);
    EXPECT_TRUE(_creatureA->TestGetCombatMgr().HasCombat());

    // SetImmuneToNPC should end combat with non-player-controlled units
    _creatureA->SetImmuneToNPC(true, false);

    EXPECT_FALSE(_creatureA->TestGetCombatMgr().IsInCombatWith(_creatureB));
    EXPECT_FALSE(_creatureA->TestGetCombatMgr().IsInCombatWith(creatureC));
    EXPECT_FALSE(_creatureA->TestGetCombatMgr().HasCombat());

    _creatureA->SetImmuneToNPC(false, false);

    creatureC->CleanupCombatState();
    delete creatureC;
}

TEST_F(CombatManagerIntegrationTest, SetImmuneToNPC_KeepCombat_PreservesRefs)
{
    _creatureA->TestGetCombatMgr().SetInCombatWith(_creatureB);
    EXPECT_TRUE(_creatureA->TestGetCombatMgr().HasCombat());

    // keepCombat=true should not end any combat
    _creatureA->SetImmuneToNPC(true, true);

    EXPECT_TRUE(_creatureA->TestGetCombatMgr().IsInCombatWith(_creatureB));

    _creatureA->SetImmuneToNPC(false, false);
}

// ============================================================================
// StopAttackFaction Tests (EndCombat instead of ClearThreat)
// ============================================================================

TEST_F(CombatManagerIntegrationTest, StopAttackFaction_EndsCombatForFaction)
{
    TestCreature* creatureC = new TestCreature();
    creatureC->SetupForCombatTest(_map, 3, 12347);
    creatureC->SetFaction(90001); // same faction as A

    // A in combat with B (faction 90002), threat too
    _creatureA->TestGetThreatMgr().AddThreat(_creatureB, 100.0f);
    EXPECT_TRUE(_creatureA->TestGetCombatMgr().IsInCombatWith(_creatureB));
    EXPECT_TRUE(_creatureA->TestGetThreatMgr().IsThreatenedBy(_creatureB));

    // Also have C fight B
    creatureC->TestGetThreatMgr().AddThreat(_creatureB, 200.0f);
    EXPECT_TRUE(creatureC->TestGetCombatMgr().IsInCombatWith(_creatureB));

    // A stops attacking faction 90002 (B's faction)
    _creatureA->StopAttackFaction(90002);

    // A should no longer be in combat with B, and threat should be cleared
    EXPECT_FALSE(_creatureA->TestGetCombatMgr().IsInCombatWith(_creatureB));
    EXPECT_FALSE(_creatureA->TestGetThreatMgr().IsThreatenedBy(_creatureB));

    // C's combat with B should be unaffected
    EXPECT_TRUE(creatureC->TestGetCombatMgr().IsInCombatWith(_creatureB));

    creatureC->CleanupCombatState();
    delete creatureC;
}

// ============================================================================
// ClearInCombat Tests (deferred flag removal)
// ============================================================================

TEST_F(CombatManagerIntegrationTest, ClearInCombat_ClearsAllState)
{
    _creatureA->TestGetThreatMgr().AddThreat(_creatureB, 100.0f);
    EXPECT_TRUE(_creatureA->TestGetCombatMgr().HasCombat());

    _creatureA->ClearInCombat();

    // All combat and threat should be cleared
    EXPECT_FALSE(_creatureA->TestGetCombatMgr().HasCombat());
    EXPECT_FALSE(_creatureA->IsInCombat());
    EXPECT_EQ(_creatureA->TestGetThreatMgr().GetThreatListSize(), 0u);
}

// ============================================================================
// Evade Timer Flow Tests
// Tests the complete evade timer lifecycle:
//   StartEvadeTimer -> countdown -> expiry -> EvadeTimerExpired callback
// ============================================================================

TEST_F(CombatManagerIntegrationTest, EvadeTimer_PartialCountdown_StillActive)
{
    auto& cm = _creatureA->TestGetCombatMgr();

    cm.StartEvadeTimer();
    EXPECT_TRUE(cm.IsInEvadeMode());

    // Advance 3 seconds — timer started at 10s, should still be active
    cm.Update(3000);
    EXPECT_TRUE(cm.IsInEvadeMode());

    // Advance another 3 seconds — 6s total, still active
    cm.Update(3000);
    EXPECT_TRUE(cm.IsInEvadeMode());

    cm.StopEvade();
}

TEST_F(CombatManagerIntegrationTest, EvadeTimer_FullCountdown_Expires)
{
    auto& cm = _creatureA->TestGetCombatMgr();

    cm.StartEvadeTimer();
    EXPECT_TRUE(cm.IsInEvadeMode());

    // Advance the full 10 seconds — timer should expire
    // Note: EvadeTimerExpired would be called but no AI is set in tests,
    // so it's a no-op. We verify the timer state itself.
    cm.Update(CombatManager::EVADE_TIMER_DURATION);

    // Timer has expired and no evade state was set by AI callback
    EXPECT_FALSE(cm.IsInEvadeMode());
}

TEST_F(CombatManagerIntegrationTest, EvadeTimer_Overshoot_StillExpires)
{
    auto& cm = _creatureA->TestGetCombatMgr();

    cm.StartEvadeTimer();

    // Advance more than the timer duration
    cm.Update(CombatManager::EVADE_TIMER_DURATION + 5000);

    EXPECT_FALSE(cm.IsInEvadeMode());
}

TEST_F(CombatManagerIntegrationTest, EvadeTimer_IncrementalCountdown_Expires)
{
    auto& cm = _creatureA->TestGetCombatMgr();

    cm.StartEvadeTimer();

    // Advance in 1-second increments
    for (uint32 i = 0; i < 9; ++i)
    {
        cm.Update(1000);
        EXPECT_TRUE(cm.IsInEvadeMode()) << "Timer should be active at " << (i + 1) << "s";
    }

    // 10th second — should expire
    cm.Update(1000);
    EXPECT_FALSE(cm.IsInEvadeMode());
}

TEST_F(CombatManagerIntegrationTest, EvadeTimer_StopEvade_CancelsBeforeExpiry)
{
    auto& cm = _creatureA->TestGetCombatMgr();

    cm.StartEvadeTimer();
    cm.Update(5000); // 5 seconds in
    EXPECT_TRUE(cm.IsInEvadeMode());

    cm.StopEvade();
    EXPECT_FALSE(cm.IsInEvadeMode());

    // Further updates should not re-trigger anything
    cm.Update(10000);
    EXPECT_FALSE(cm.IsInEvadeMode());
}

TEST_F(CombatManagerIntegrationTest, EvadeTimer_RestartAfterStop_WorksAgain)
{
    auto& cm = _creatureA->TestGetCombatMgr();

    cm.StartEvadeTimer();
    cm.Update(5000);
    cm.StopEvade();
    EXPECT_FALSE(cm.IsInEvadeMode());

    // Restart the timer
    cm.StartEvadeTimer();
    EXPECT_TRUE(cm.IsInEvadeMode());

    cm.Update(5000);
    EXPECT_TRUE(cm.IsInEvadeMode()); // Still active — 5s into new 10s timer

    cm.Update(5000);
    EXPECT_FALSE(cm.IsInEvadeMode()); // Expired
}

// ============================================================================
// Evade Timer + Regen Phase Interaction
// Tests the IsEvadeRegen state machine.
// Timer > EVADE_REGEN_DELAY: not in regen (just counting down)
// Timer <= EVADE_REGEN_DELAY: in regen (creature should regenerate)
// ============================================================================

TEST_F(CombatManagerIntegrationTest, EvadeTimer_InitialStart_NotInRegen)
{
    auto& cm = _creatureA->TestGetCombatMgr();

    // StartEvadeTimer sets timer to 10s — above the 5s regen threshold
    cm.StartEvadeTimer();
    EXPECT_TRUE(cm.IsInEvadeMode());
    EXPECT_FALSE(cm.IsEvadeRegen());
}

TEST_F(CombatManagerIntegrationTest, EvadeTimer_CountdownToRegenPhase)
{
    auto& cm = _creatureA->TestGetCombatMgr();

    cm.StartEvadeTimer();

    // Advance 5 seconds — timer is now at exactly EVADE_REGEN_DELAY (5000)
    cm.Update(CombatManager::EVADE_TIMER_DURATION - CombatManager::EVADE_REGEN_DELAY);
    EXPECT_TRUE(cm.IsInEvadeMode());
    EXPECT_TRUE(cm.IsEvadeRegen()); // timer <= EVADE_REGEN_DELAY

    // Advance 1 more second — timer at 4000, still in regen
    cm.Update(1000);
    EXPECT_TRUE(cm.IsEvadeRegen());
}

TEST_F(CombatManagerIntegrationTest, EvadeTimer_ContinueEvadeRegen_ResetsToRegenDelay)
{
    auto& cm = _creatureA->TestGetCombatMgr();

    // Start from a non-regen state
    cm.StartEvadeTimer();
    EXPECT_FALSE(cm.IsEvadeRegen());

    // ContinueEvadeRegen jumps the timer directly to the regen delay value
    cm.ContinueEvadeRegen();
    EXPECT_TRUE(cm.IsEvadeRegen());
    EXPECT_TRUE(cm.IsInEvadeMode());

    // Advance 4 seconds — timer at 1000, still regen
    cm.Update(4000);
    EXPECT_TRUE(cm.IsEvadeRegen());

    // Advance final 1 second — timer expires
    cm.Update(1000);
    EXPECT_FALSE(cm.IsInEvadeMode());
    EXPECT_FALSE(cm.IsEvadeRegen());
}

TEST_F(CombatManagerIntegrationTest, EvadeTimer_ContinueEvadeRegen_RepeatKeepsRegen)
{
    auto& cm = _creatureA->TestGetCombatMgr();

    // In raids, ContinueEvadeRegen is called repeatedly to keep regen going
    cm.ContinueEvadeRegen();
    EXPECT_TRUE(cm.IsEvadeRegen());

    // Advance 3 seconds
    cm.Update(3000);
    EXPECT_TRUE(cm.IsEvadeRegen());

    // Call ContinueEvadeRegen again (simulates raid behavior — reset timer)
    cm.ContinueEvadeRegen();
    EXPECT_TRUE(cm.IsEvadeRegen());

    // Advance another 3 seconds (timer reset to 5s, so 3s in, still active)
    cm.Update(3000);
    EXPECT_TRUE(cm.IsEvadeRegen());
}

// ============================================================================
// Evade State + Timer Interaction Tests
// Tests how SetEvadeState interacts with the evade timer.
// ============================================================================

TEST_F(CombatManagerIntegrationTest, EvadeState_SetToNone_ClearsTimer)
{
    auto& cm = _creatureA->TestGetCombatMgr();

    cm.StartEvadeTimer();
    EXPECT_TRUE(cm.IsInEvadeMode());

    // SetEvadeState(NONE) has an early return if _evadeState is already NONE.
    // Set to HOME first so that the NONE transition actually executes.
    cm.SetEvadeState(EVADE_STATE_HOME);
    EXPECT_TRUE(cm.IsInEvadeMode());

    // Now setting to NONE should clear the timer
    cm.SetEvadeState(EVADE_STATE_NONE);
    EXPECT_FALSE(cm.IsInEvadeMode());
    EXPECT_EQ(cm.GetEvadeState(), EVADE_STATE_NONE);
}

TEST_F(CombatManagerIntegrationTest, EvadeState_HomeState_IsInEvadeMode)
{
    auto& cm = _creatureA->TestGetCombatMgr();

    cm.SetEvadeState(EVADE_STATE_HOME);

    EXPECT_TRUE(cm.IsInEvadeMode());
    EXPECT_TRUE(cm.IsEvadingHome());
    EXPECT_TRUE(cm.IsEvadeRegen()); // _evadeState != NONE triggers regen
}

TEST_F(CombatManagerIntegrationTest, EvadeState_CombatState_IsInEvadeMode)
{
    auto& cm = _creatureA->TestGetCombatMgr();

    cm.SetEvadeState(EVADE_STATE_COMBAT);

    EXPECT_TRUE(cm.IsInEvadeMode());
    EXPECT_FALSE(cm.IsEvadingHome());
    EXPECT_TRUE(cm.IsEvadeRegen());
}

TEST_F(CombatManagerIntegrationTest, EvadeState_FullLifecycle)
{
    auto& cm = _creatureA->TestGetCombatMgr();

    // Phase 1: Target unreachable → start evade timer
    EXPECT_EQ(cm.GetEvadeState(), EVADE_STATE_NONE);
    EXPECT_FALSE(cm.IsInEvadeMode());

    cm.StartEvadeTimer();
    EXPECT_TRUE(cm.IsInEvadeMode());
    EXPECT_FALSE(cm.IsEvadeRegen()); // Timer at 10s, above regen threshold
    EXPECT_EQ(cm.GetEvadeState(), EVADE_STATE_NONE); // State not changed yet

    // Phase 2: Timer counts down past regen threshold
    cm.Update(6000); // 4s left
    EXPECT_TRUE(cm.IsEvadeRegen());

    // Phase 3: Timer expires
    cm.Update(4000);
    EXPECT_FALSE(cm.IsInEvadeMode()); // No AI to set state

    // Phase 4: Simulate what AI would do — set state to HOME
    cm.SetEvadeState(EVADE_STATE_HOME);
    EXPECT_TRUE(cm.IsInEvadeMode());
    EXPECT_TRUE(cm.IsEvadingHome());

    // Phase 5: Creature arrives home — state cleared
    cm.SetEvadeState(EVADE_STATE_NONE);
    EXPECT_FALSE(cm.IsInEvadeMode());
    EXPECT_FALSE(cm.IsEvadingHome());
    EXPECT_FALSE(cm.IsEvadeRegen());
}

TEST_F(CombatManagerIntegrationTest, EvadeTimer_StopEvade_WithActiveState_ClearsState)
{
    auto& cm = _creatureA->TestGetCombatMgr();

    // Set evade state (no timer involved)
    cm.SetEvadeState(EVADE_STATE_HOME);
    EXPECT_TRUE(cm.IsInEvadeMode());

    // StopEvade should clear the state
    cm.StopEvade();
    EXPECT_FALSE(cm.IsInEvadeMode());
    EXPECT_EQ(cm.GetEvadeState(), EVADE_STATE_NONE);
}

TEST_F(CombatManagerIntegrationTest, EvadeTimer_StopEvade_TimerAndState_ClearsBoth)
{
    auto& cm = _creatureA->TestGetCombatMgr();

    // Both timer and state active
    cm.StartEvadeTimer();
    cm.SetEvadeState(EVADE_STATE_COMBAT);
    EXPECT_TRUE(cm.IsInEvadeMode());

    // StopEvade clears both timer and state in a single call
    cm.StopEvade();
    EXPECT_FALSE(cm.IsInEvadeMode());
    EXPECT_EQ(cm.GetEvadeState(), EVADE_STATE_NONE);
}

// ============================================================================
// SetCannotReachTarget Integration Tests
// Verifies Creature::SetCannotReachTarget starts/stops evade timer.
// ============================================================================

TEST_F(CombatManagerIntegrationTest, SetCannotReachTarget_StartsEvadeTimer)
{
    auto& cm = _creatureA->TestGetCombatMgr();

    EXPECT_FALSE(cm.IsInEvadeMode());

    // Setting a target as unreachable starts the evade timer
    _creatureA->SetCannotReachTarget(_creatureB->GetGUID());
    EXPECT_TRUE(cm.IsInEvadeMode());
    EXPECT_TRUE(_creatureA->CanNotReachTarget());
}

TEST_F(CombatManagerIntegrationTest, SetCannotReachTarget_Clear_StopsEvade)
{
    auto& cm = _creatureA->TestGetCombatMgr();

    _creatureA->SetCannotReachTarget(_creatureB->GetGUID());
    EXPECT_TRUE(cm.IsInEvadeMode());

    // Clear unreachable target — should stop evade
    _creatureA->SetCannotReachTarget();
    EXPECT_FALSE(cm.IsInEvadeMode());
    EXPECT_FALSE(_creatureA->CanNotReachTarget());
}

TEST_F(CombatManagerIntegrationTest, SetCannotReachTarget_SameTarget_NoDuplicate)
{
    auto& cm = _creatureA->TestGetCombatMgr();

    _creatureA->SetCannotReachTarget(_creatureB->GetGUID());
    EXPECT_TRUE(cm.IsInEvadeMode());

    // Count down 5 seconds
    cm.Update(5000);

    // Setting the same target again should be a no-op (early return)
    _creatureA->SetCannotReachTarget(_creatureB->GetGUID());

    // Timer should NOT have been restarted — still mid-countdown
    // Advance 5 more seconds, timer should expire (was at 5s remaining)
    cm.Update(5000);
    EXPECT_FALSE(cm.IsInEvadeMode());
}

TEST_F(CombatManagerIntegrationTest, IsNotReachableAndNeedRegen_Integration)
{
    auto& cm = _creatureA->TestGetCombatMgr();

    EXPECT_FALSE(_creatureA->IsNotReachableAndNeedRegen());

    // Set unreachable — starts timer at 10s, not in regen yet
    _creatureA->SetCannotReachTarget(_creatureB->GetGUID());
    EXPECT_FALSE(_creatureA->IsNotReachableAndNeedRegen());

    // Advance past the regen threshold
    cm.Update(6000); // 4s left, within regen range
    EXPECT_TRUE(_creatureA->IsNotReachableAndNeedRegen());

    // Clear unreachable — regen stops
    _creatureA->SetCannotReachTarget();
    EXPECT_FALSE(_creatureA->IsNotReachableAndNeedRegen());
}

// ============================================================================
// CombatReference Suppression Tests
// Verifies that suppressed combat refs don't generate combat state.
// ============================================================================

TEST_F(CombatManagerIntegrationTest, SuppressedRef_DoesNotGenerateCombat)
{
    // Create combat with second unit suppressed
    bool result = _creatureA->TestGetCombatMgr().SetInCombatWith(
        _creatureB, /* addSecondUnitSuppressed */ true);
    EXPECT_TRUE(result);

    // A should be in combat (not suppressed)
    EXPECT_TRUE(_creatureA->TestGetCombatMgr().HasPvECombat());
    // B's side is suppressed — check HasPvECombat (which skips suppressed refs)
    EXPECT_FALSE(_creatureB->TestGetCombatMgr().HasPvECombat());

    // But the reference still exists on both sides
    EXPECT_TRUE(_creatureA->TestGetCombatMgr().IsInCombatWith(_creatureB));
    EXPECT_TRUE(_creatureB->TestGetCombatMgr().IsInCombatWith(_creatureA));
}

// ============================================================================
// GAP COVERAGE: GetAnyTarget (CombatManager)
// ============================================================================

TEST_F(CombatManagerIntegrationTest, GetAnyTarget_NoCombat_ReturnsNull)
{
    EXPECT_EQ(_creatureA->TestGetCombatMgr().GetAnyTarget(), nullptr);
}

TEST_F(CombatManagerIntegrationTest, GetAnyTarget_WithCombat_ReturnsTarget)
{
    _creatureA->TestGetCombatMgr().SetInCombatWith(_creatureB);
    Unit* target = _creatureA->TestGetCombatMgr().GetAnyTarget();
    EXPECT_EQ(target, _creatureB);
}

TEST_F(CombatManagerIntegrationTest, GetAnyTarget_SuppressedOnly_ReturnsNull)
{
    _creatureA->TestGetCombatMgr().SetInCombatWith(_creatureB, true);
    // A's ref is not suppressed, but B's is
    EXPECT_NE(_creatureA->TestGetCombatMgr().GetAnyTarget(), nullptr);
    // B's only ref is suppressed, so GetAnyTarget skips it
    EXPECT_EQ(_creatureB->TestGetCombatMgr().GetAnyTarget(), nullptr);
}

// ============================================================================
// GAP COVERAGE: HasPvECombatWithPlayers (creatures only → always false)
// ============================================================================

TEST_F(CombatManagerIntegrationTest, HasPvECombatWithPlayers_CreaturesOnly_ReturnsFalse)
{
    _creatureA->TestGetCombatMgr().SetInCombatWith(_creatureB);
    // All our units are creatures, not players
    EXPECT_FALSE(_creatureA->TestGetCombatMgr().HasPvECombatWithPlayers());
}

// ============================================================================
// GAP COVERAGE: EndAllCombat
// ============================================================================

TEST_F(CombatManagerIntegrationTest, EndAllCombat_ClearsEverything)
{
    TestCreature* creatureC = new TestCreature();
    creatureC->SetupForCombatTest(_map, 3, 12347);
    creatureC->SetFaction(90002);

    _creatureA->TestGetThreatMgr().AddThreat(_creatureB, 100.0f);
    _creatureA->TestGetCombatMgr().SetInCombatWith(creatureC);
    EXPECT_TRUE(_creatureA->TestGetCombatMgr().HasCombat());

    _creatureA->TestGetCombatMgr().EndAllCombat();

    EXPECT_FALSE(_creatureA->TestGetCombatMgr().HasCombat());
    EXPECT_FALSE(_creatureA->TestGetCombatMgr().IsInCombatWith(_creatureB));
    EXPECT_FALSE(_creatureA->TestGetCombatMgr().IsInCombatWith(creatureC));
    EXPECT_EQ(_creatureA->TestGetThreatMgr().GetThreatListSize(), 0u);

    creatureC->CleanupCombatState();
    delete creatureC;
}

// ============================================================================
// GAP COVERAGE: EndAllPvPCombat (no PvP refs with creatures, verify no crash)
// ============================================================================

TEST_F(CombatManagerIntegrationTest, EndAllPvPCombat_NoRefs_DoesNotCrash)
{
    _creatureA->TestGetCombatMgr().SetInCombatWith(_creatureB);
    // PvE combat exists but no PvP
    EXPECT_TRUE(_creatureA->TestGetCombatMgr().HasPvECombat());
    EXPECT_FALSE(_creatureA->TestGetCombatMgr().HasPvPCombat());

    // Should not crash, should not affect PvE
    _creatureA->TestGetCombatMgr().EndAllPvPCombat();

    EXPECT_TRUE(_creatureA->TestGetCombatMgr().HasPvECombat());
}

// ============================================================================
// GAP COVERAGE: InheritCombatStatesFrom
// ============================================================================

TEST_F(CombatManagerIntegrationTest, InheritCombatStatesFrom_InheritsPvERefs)
{
    // C must be faction 90001 (hostile to B's 90002) so it can enter combat with B
    TestCreature* creatureC = new TestCreature();
    creatureC->SetupForCombatTest(_map, 3, 12347);
    creatureC->SetFaction(90001);

    // A is in combat with B
    _creatureA->TestGetCombatMgr().SetInCombatWith(_creatureB);
    EXPECT_TRUE(_creatureA->TestGetCombatMgr().IsInCombatWith(_creatureB));
    EXPECT_FALSE(creatureC->TestGetCombatMgr().IsInCombatWith(_creatureB));

    // C inherits A's combat states — should now be in combat with B
    creatureC->TestGetCombatMgr().InheritCombatStatesFrom(_creatureA);

    EXPECT_TRUE(creatureC->TestGetCombatMgr().IsInCombatWith(_creatureB));

    creatureC->CleanupCombatState();
    delete creatureC;
}

TEST_F(CombatManagerIntegrationTest, InheritCombatStatesFrom_SkipsDuplicate)
{
    // C must be faction 90001 (hostile to B's 90002) so it can enter combat with B
    TestCreature* creatureC = new TestCreature();
    creatureC->SetupForCombatTest(_map, 3, 12347);
    creatureC->SetFaction(90001);

    // Both A and C already in combat with B
    _creatureA->TestGetCombatMgr().SetInCombatWith(_creatureB);
    creatureC->TestGetCombatMgr().SetInCombatWith(_creatureB);

    // Should be a no-op (already in combat with B)
    creatureC->TestGetCombatMgr().InheritCombatStatesFrom(_creatureA);

    EXPECT_TRUE(creatureC->TestGetCombatMgr().IsInCombatWith(_creatureB));

    creatureC->CleanupCombatState();
    delete creatureC;
}

TEST_F(CombatManagerIntegrationTest, InheritCombatStatesFrom_SkipsImmuneTargets)
{
    TestCreature* creatureC = new TestCreature();
    creatureC->SetupForCombatTest(_map, 3, 12347);
    creatureC->SetFaction(90002);

    _creatureA->TestGetCombatMgr().SetInCombatWith(_creatureB);

    // Make C immune to NPCs — should skip inheriting combat with B
    creatureC->SetImmuneToNPC(true, false);
    creatureC->TestGetCombatMgr().InheritCombatStatesFrom(_creatureA);

    EXPECT_FALSE(creatureC->TestGetCombatMgr().IsInCombatWith(_creatureB));

    creatureC->SetImmuneToNPC(false, false);
    creatureC->CleanupCombatState();
    delete creatureC;
}

// B's missile is still on its way to A: A is not in combat with B yet, so its helper C isn't either
TEST_F(CombatManagerIntegrationTest, InheritCombatStatesFrom_SkipsMissileThatHasNotLanded)
{
    TestCreature* creatureC = new TestCreature();
    creatureC->SetupForCombatTest(_map, 3, 12347);
    creatureC->SetFaction(90001);
    TestCreature* creatureD = new TestCreature();
    creatureD->SetupForCombatTest(_map, 4, 12348);
    creatureD->SetFaction(90002);

    ASSERT_TRUE(_creatureB->TestGetCombatMgr().SetInCombatWith(_creatureA, true));
    ASSERT_FALSE(_creatureA->TestGetCombatMgr().HasCombat());
    ASSERT_TRUE(_creatureA->TestGetCombatMgr().SetInCombatWith(creatureD));

    creatureC->TestGetCombatMgr().InheritCombatStatesFrom(_creatureA);

    EXPECT_TRUE(creatureC->TestGetCombatMgr().IsInCombatWith(creatureD));
    EXPECT_FALSE(creatureC->TestGetCombatMgr().IsInCombatWith(_creatureB));

    creatureC->CleanupCombatState();
    creatureD->CleanupCombatState();
    delete creatureC;
    delete creatureD;
}

// A vanished from its fight with B, then fights D: C, who helps A, joins the fight with D only
TEST_F(CombatManagerIntegrationTest, InheritCombatStatesFrom_SkipsPvPCombatLeftByVanish)
{
    TestCreature* creatureC = new TestCreature();
    creatureC->SetupForCombatTest(_map, 3, 12347);
    creatureC->SetFaction(90001);
    TestCreature* creatureD = new TestCreature();
    creatureD->SetupForCombatTest(_map, 4, 12348);
    creatureD->SetFaction(90002);
    for (TestCreature* creature : { _creatureA, _creatureB, creatureC })
        creature->SetControlledByPlayer(true);

    ASSERT_TRUE(_creatureA->TestGetCombatMgr().SetInCombatWith(_creatureB));
    ASSERT_TRUE(_creatureA->TestGetCombatMgr().HasPvPCombat());
    _creatureA->TestGetCombatMgr().SuppressPvPCombat();
    ASSERT_FALSE(_creatureA->TestGetCombatMgr().HasCombat());
    ASSERT_TRUE(_creatureA->TestGetCombatMgr().SetInCombatWith(creatureD));

    creatureC->TestGetCombatMgr().InheritCombatStatesFrom(_creatureA);

    EXPECT_TRUE(creatureC->TestGetCombatMgr().IsInCombatWith(creatureD));
    EXPECT_FALSE(creatureC->TestGetCombatMgr().IsInCombatWith(_creatureB));

    creatureC->CleanupCombatState();
    creatureD->CleanupCombatState();
    delete creatureC;
    delete creatureD;
}

// A's missile is still on its way to B: C, who helps A, is in combat, but B isn't yet
TEST_F(CombatManagerIntegrationTest, InheritCombatStatesFrom_KeepsTargetOfMissileOutOfCombat)
{
    TestCreature* creatureC = new TestCreature();
    creatureC->SetupForCombatTest(_map, 3, 12347);
    creatureC->SetFaction(90001);

    ASSERT_TRUE(_creatureA->TestGetCombatMgr().SetInCombatWith(_creatureB, true));
    ASSERT_FALSE(_creatureB->TestGetCombatMgr().HasCombat());

    creatureC->TestGetCombatMgr().InheritCombatStatesFrom(_creatureA);

    EXPECT_TRUE(creatureC->TestGetCombatMgr().HasCombat());
    EXPECT_FALSE(_creatureB->TestGetCombatMgr().HasCombat());

    creatureC->CleanupCombatState();
    delete creatureC;
}

// B vanished from its fight with A: C, who helps A, doesn't bring B back, whether or not C fought B before
TEST_F(CombatManagerIntegrationTest, InheritCombatStatesFrom_KeepsVanishedEnemyOutOfCombat)
{
    for (bool const helperFoughtToo : { false, true })
    {
        TestCreature* creatureC = new TestCreature();
        creatureC->SetupForCombatTest(_map, 3, 12347);
        creatureC->SetFaction(90001);
        for (TestCreature* creature : { _creatureA, _creatureB, creatureC })
            creature->SetControlledByPlayer(true);

        ASSERT_TRUE(_creatureA->TestGetCombatMgr().SetInCombatWith(_creatureB));
        if (helperFoughtToo)
        {
            ASSERT_TRUE(creatureC->TestGetCombatMgr().SetInCombatWith(_creatureB));
        }
        _creatureB->TestGetCombatMgr().SuppressPvPCombat();
        ASSERT_FALSE(_creatureB->TestGetCombatMgr().HasCombat());

        creatureC->TestGetCombatMgr().InheritCombatStatesFrom(_creatureA);

        EXPECT_TRUE(creatureC->TestGetCombatMgr().HasCombat()) << helperFoughtToo;
        EXPECT_FALSE(_creatureB->TestGetCombatMgr().HasCombat()) << helperFoughtToo;

        _creatureA->TestGetCombatMgr().EndAllCombat();
        creatureC->CleanupCombatState();
        delete creatureC;
    }
}

// B vanished from its fight with A and C: C helps A and fights on for the full time, whether or not C vanished too
TEST_F(CombatManagerIntegrationTest, InheritCombatStatesFrom_RefreshesOnlyTheHelper)
{
    for (bool const helperVanishedToo : { false, true })
    {
        TestCreature* creatureC = new TestCreature();
        creatureC->SetupForCombatTest(_map, 3, 12347);
        creatureC->SetFaction(90001);
        for (TestCreature* creature : { _creatureA, _creatureB, creatureC })
            creature->SetControlledByPlayer(true);

        ASSERT_TRUE(_creatureA->TestGetCombatMgr().SetInCombatWith(_creatureB));
        ASSERT_TRUE(creatureC->TestGetCombatMgr().SetInCombatWith(_creatureB));
        creatureC->TestGetCombatMgr().Update(4000);
        _creatureB->TestGetCombatMgr().SuppressPvPCombat();
        if (helperVanishedToo)
            creatureC->TestGetCombatMgr().SuppressPvPCombat();

        creatureC->TestGetCombatMgr().InheritCombatStatesFrom(_creatureA);
        creatureC->TestGetCombatMgr().Update(4000);

        EXPECT_TRUE(creatureC->TestGetCombatMgr().HasCombat()) << helperVanishedToo;
        EXPECT_FALSE(_creatureB->TestGetCombatMgr().HasCombat()) << helperVanishedToo;

        _creatureA->TestGetCombatMgr().EndAllCombat();
        creatureC->CleanupCombatState();
        delete creatureC;
    }
}

// ============================================================================
// GAP COVERAGE: EndCombatBeyondRange
// ============================================================================

TEST_F(CombatManagerIntegrationTest, EndCombatBeyondRange_InRange_KeepsCombat)
{
    // Both creatures at origin (0,0,0) — distance is 0
    _creatureA->TestGetCombatMgr().SetInCombatWith(_creatureB);
    EXPECT_TRUE(_creatureA->TestGetCombatMgr().IsInCombatWith(_creatureB));

    // Range of 50 — creatures are well within range
    _creatureA->TestGetCombatMgr().EndCombatBeyondRange(50.0f);
    EXPECT_TRUE(_creatureA->TestGetCombatMgr().IsInCombatWith(_creatureB));
}

TEST_F(CombatManagerIntegrationTest, EndCombatBeyondRange_OutOfRange_EndsCombat)
{
    // Place B far away
    _creatureB->Relocate(200.0f, 200.0f, 0.0f);

    _creatureA->TestGetCombatMgr().SetInCombatWith(_creatureB);
    EXPECT_TRUE(_creatureA->TestGetCombatMgr().IsInCombatWith(_creatureB));

    // Range of 50 — B is ~283 units away
    _creatureA->TestGetCombatMgr().EndCombatBeyondRange(50.0f);
    EXPECT_FALSE(_creatureA->TestGetCombatMgr().IsInCombatWith(_creatureB));
}

TEST_F(CombatManagerIntegrationTest, EndCombatBeyondRange_MixedDistances_EndsOnlyFar)
{
    TestCreature* creatureC = new TestCreature();
    creatureC->SetupForCombatTest(_map, 3, 12347);
    creatureC->SetFaction(90002);

    // B at origin (close), C far away
    creatureC->Relocate(200.0f, 200.0f, 0.0f);

    _creatureA->TestGetCombatMgr().SetInCombatWith(_creatureB);
    _creatureA->TestGetCombatMgr().SetInCombatWith(creatureC);

    _creatureA->TestGetCombatMgr().EndCombatBeyondRange(50.0f);

    // B should remain, C should be gone
    EXPECT_TRUE(_creatureA->TestGetCombatMgr().IsInCombatWith(_creatureB));
    EXPECT_FALSE(_creatureA->TestGetCombatMgr().IsInCombatWith(creatureC));

    creatureC->CleanupCombatState();
    delete creatureC;
}

// ============================================================================
// GAP COVERAGE: RevalidateCombat
// ============================================================================

TEST_F(CombatManagerIntegrationTest, RevalidateCombat_ValidRefs_KeepsAll)
{
    _creatureA->TestGetCombatMgr().SetInCombatWith(_creatureB);
    EXPECT_TRUE(_creatureA->TestGetCombatMgr().IsInCombatWith(_creatureB));

    _creatureA->TestGetCombatMgr().RevalidateCombat();
    EXPECT_TRUE(_creatureA->TestGetCombatMgr().IsInCombatWith(_creatureB));
}

TEST_F(CombatManagerIntegrationTest, RevalidateCombat_InvalidRef_RemovesIt)
{
    _creatureA->TestGetCombatMgr().SetInCombatWith(_creatureB);
    EXPECT_TRUE(_creatureA->TestGetCombatMgr().IsInCombatWith(_creatureB));

    // Make B dead — CanBeginCombat will now return false
    _creatureB->SetAlive(false);

    _creatureA->TestGetCombatMgr().RevalidateCombat();
    EXPECT_FALSE(_creatureA->TestGetCombatMgr().IsInCombatWith(_creatureB));

    _creatureB->SetAlive(true);
}

TEST_F(CombatManagerIntegrationTest, RevalidateCombat_DifferentPhase_RemovesIt)
{
    _creatureA->TestGetCombatMgr().SetInCombatWith(_creatureB);

    _creatureB->SetPhase(2);

    _creatureA->TestGetCombatMgr().RevalidateCombat();
    EXPECT_FALSE(_creatureA->TestGetCombatMgr().IsInCombatWith(_creatureB));
}

// ============================================================================
// GAP COVERAGE: CombatReference::Refresh (Un-suppress)
// ============================================================================

TEST_F(CombatManagerIntegrationTest, CombatRefresh_UnsuppressesRef)
{
    // Create combat with B suppressed
    _creatureA->TestGetCombatMgr().SetInCombatWith(_creatureB, true);
    EXPECT_FALSE(_creatureB->TestGetCombatMgr().HasPvECombat()); // B is suppressed

    // SetInCombatWith again should refresh the existing ref (un-suppress)
    _creatureA->TestGetCombatMgr().SetInCombatWith(_creatureB);
    EXPECT_TRUE(_creatureB->TestGetCombatMgr().HasPvECombat()); // B un-suppressed
}

// ============================================================================
// GAP COVERAGE: CombatReference::SuppressFor
// ============================================================================

TEST_F(CombatManagerIntegrationTest, SuppressFor_SuppressesOneSide)
{
    _creatureA->TestGetCombatMgr().SetInCombatWith(_creatureB);
    EXPECT_TRUE(_creatureA->TestGetCombatMgr().HasPvECombat());
    EXPECT_TRUE(_creatureB->TestGetCombatMgr().HasPvECombat());

    // Suppress B's side
    auto const& refs = _creatureA->TestGetCombatMgr().GetPvECombatRefs();
    ASSERT_FALSE(refs.empty());
    refs.begin()->second->SuppressFor(_creatureB);

    // A still in combat, B no longer
    EXPECT_TRUE(_creatureA->TestGetCombatMgr().HasPvECombat());
    EXPECT_FALSE(_creatureB->TestGetCombatMgr().HasPvECombat());

    // But reference still exists on both sides
    EXPECT_TRUE(_creatureA->TestGetCombatMgr().IsInCombatWith(_creatureB));
    EXPECT_TRUE(_creatureB->TestGetCombatMgr().IsInCombatWith(_creatureA));
}

// ============================================================================
// GAP COVERAGE: CanBeginCombat Edge Cases
// ============================================================================

TEST_F(CombatManagerIntegrationTest, CanBeginCombat_UnitStateEvade_Fails)
{
    _creatureB->AddUnitState(UNIT_STATE_EVADE);
    EXPECT_FALSE(CombatManager::CanBeginCombat(_creatureA, _creatureB));
    _creatureB->ClearUnitState(UNIT_STATE_EVADE);
}

TEST_F(CombatManagerIntegrationTest, CanBeginCombat_UnitStateInFlight_Fails)
{
    _creatureB->AddUnitState(UNIT_STATE_IN_FLIGHT);
    EXPECT_FALSE(CombatManager::CanBeginCombat(_creatureA, _creatureB));
    _creatureB->ClearUnitState(UNIT_STATE_IN_FLIGHT);
}

TEST_F(CombatManagerIntegrationTest, CanBeginCombat_CombatDisallowed_Fails)
{
    _creatureB->SetIsCombatDisallowed(true);
    EXPECT_FALSE(CombatManager::CanBeginCombat(_creatureA, _creatureB));
    _creatureB->SetIsCombatDisallowed(false);
}

TEST_F(CombatManagerIntegrationTest, CanBeginCombat_FriendlyFactions_Fails)
{
    // Set both to same faction — they should be friendly
    _creatureB->SetFaction(90001); // same as A
    EXPECT_FALSE(CombatManager::CanBeginCombat(_creatureA, _creatureB));
}

TEST_F(CombatManagerIntegrationTest, CanBeginCombat_ValidUnits_Succeeds)
{
    EXPECT_TRUE(CombatManager::CanBeginCombat(_creatureA, _creatureB));
}

// Asymmetric factions: A is hostile to the target, but the target's faction still considers A
// friendly (e.g. Dragonblight Mage Hunters vs Moonrest Highborne). The aggressor's hostility must
// win so combat can begin.
TEST_F(CombatManagerIntegrationTest, CanBeginCombat_AsymmetricHostileVsFriendly_Succeeds)
{
    auto* factionC = new FactionTemplateEntry{};
    factionC->ID = 90003;
    factionC->faction = 90003;
    factionC->factionFlags = 0;
    factionC->ourMask = 2;       // A (hostileMask=2) is hostile to this group...
    factionC->friendlyMask = 1;  // ...but this faction considers A's group (ourMask=1) friendly
    factionC->hostileMask = 0;
    for (auto& e : factionC->enemyFaction) e = 0;
    for (auto& f : factionC->friendFaction) f = 0;
    sFactionTemplateStore.SetEntry(90003, factionC);

    _creatureB->SetFaction(90003);
    ASSERT_TRUE(_creatureA->IsHostileTo(_creatureB));
    ASSERT_TRUE(_creatureB->IsFriendlyTo(_creatureA));
    EXPECT_TRUE(CombatManager::CanBeginCombat(_creatureA, _creatureB));
}

// One side friendly and neither side hostile: combat must still be blocked so neutral/friendly
// bystanders are not dragged into combat.
TEST_F(CombatManagerIntegrationTest, CanBeginCombat_FriendlyWithoutHostility_Fails)
{
    auto* factionD = new FactionTemplateEntry{};
    factionD->ID = 90004;
    factionD->faction = 90004;
    factionD->factionFlags = 0;
    factionD->ourMask = 4;       // A (hostileMask=2) is NOT hostile to this group...
    factionD->friendlyMask = 1;  // ...and this faction considers A's group friendly
    factionD->hostileMask = 0;
    for (auto& e : factionD->enemyFaction) e = 0;
    for (auto& f : factionD->friendFaction) f = 0;
    sFactionTemplateStore.SetEntry(90004, factionD);

    _creatureB->SetFaction(90004);
    ASSERT_FALSE(_creatureA->IsHostileTo(_creatureB));
    ASSERT_FALSE(_creatureB->IsHostileTo(_creatureA));
    EXPECT_FALSE(CombatManager::CanBeginCombat(_creatureA, _creatureB));
}

// ============================================================================
// GAP COVERAGE: CombatManager::IsInCombatWith (ObjectGuid variant)
// ============================================================================

TEST_F(CombatManagerIntegrationTest, IsInCombatWith_ObjectGuid_Variant)
{
    EXPECT_FALSE(_creatureA->TestGetCombatMgr().IsInCombatWith(_creatureB->GetGUID()));

    _creatureA->TestGetCombatMgr().SetInCombatWith(_creatureB);
    EXPECT_TRUE(_creatureA->TestGetCombatMgr().IsInCombatWith(_creatureB->GetGUID()));
}

// ============================================================================
// GAP COVERAGE: CombatManager::Update with evade timer and no PvP refs
// ============================================================================

TEST_F(CombatManagerIntegrationTest, Update_NoPvPRefs_DoesNotCrash)
{
    _creatureA->TestGetCombatMgr().SetInCombatWith(_creatureB);

    // Update should handle PvP iteration gracefully when no PvP refs exist
    _creatureA->TestGetCombatMgr().Update(1000);
    EXPECT_TRUE(_creatureA->TestGetCombatMgr().HasCombat());
}

TEST_F(CombatManagerIntegrationTest, Update_EvadeTimerAndCombat_BothWork)
{
    _creatureA->TestGetCombatMgr().SetInCombatWith(_creatureB);
    _creatureA->TestGetCombatMgr().StartEvadeTimer();

    // Both combat and evade timer are active
    EXPECT_TRUE(_creatureA->TestGetCombatMgr().HasCombat());
    EXPECT_TRUE(_creatureA->TestGetCombatMgr().IsInEvadeMode());

    // Update ticks both
    _creatureA->TestGetCombatMgr().Update(5000);
    EXPECT_TRUE(_creatureA->TestGetCombatMgr().HasCombat()); // combat unchanged
    EXPECT_TRUE(_creatureA->TestGetCombatMgr().IsInEvadeMode()); // timer still active
}

// ============================================================================
// GAP COVERAGE: CombatReference::GetOther
// ============================================================================

TEST_F(CombatManagerIntegrationTest, CombatReference_GetOther_ReturnsPeer)
{
    _creatureA->TestGetCombatMgr().SetInCombatWith(_creatureB);

    auto const& aRefs = _creatureA->TestGetCombatMgr().GetPvECombatRefs();
    ASSERT_FALSE(aRefs.empty());

    CombatReference* ref = aRefs.begin()->second;
    EXPECT_EQ(ref->GetOther(_creatureA), _creatureB);
    EXPECT_EQ(ref->GetOther(_creatureB), _creatureA);
}

// ============================================================================
// GAP COVERAGE: HasPvPCombat with no PvP refs
// ============================================================================

TEST_F(CombatManagerIntegrationTest, HasPvPCombat_NoPvPRefs_ReturnsFalse)
{
    EXPECT_FALSE(_creatureA->TestGetCombatMgr().HasPvPCombat());

    _creatureA->TestGetCombatMgr().SetInCombatWith(_creatureB);
    // Creatures create PvE refs, not PvP
    EXPECT_FALSE(_creatureA->TestGetCombatMgr().HasPvPCombat());
    EXPECT_TRUE(_creatureA->TestGetCombatMgr().HasPvECombat());
}

// ============================================================================
// GAP COVERAGE: SuppressPvPCombat (no PvP refs, verify no crash)
// ============================================================================

TEST_F(CombatManagerIntegrationTest, SuppressPvPCombat_NoPvPRefs_DoesNotCrash)
{
    _creatureA->TestGetCombatMgr().SetInCombatWith(_creatureB);

    // Should not crash with no PvP refs
    _creatureA->TestGetCombatMgr().SuppressPvPCombat();

    // PvE combat should be unaffected
    EXPECT_TRUE(_creatureA->TestGetCombatMgr().HasPvECombat());
}

// ============================================================================
// GAP COVERAGE: SetInCombatWith existing combat (refresh path)
// ============================================================================

TEST_F(CombatManagerIntegrationTest, SetInCombatWith_ExistingPvE_RefreshesRef)
{
    // Create initial combat with B suppressed
    _creatureA->TestGetCombatMgr().SetInCombatWith(_creatureB, true);
    EXPECT_FALSE(_creatureB->TestGetCombatMgr().HasPvECombat()); // suppressed

    // SetInCombatWith again (existing ref path) — should un-suppress via Refresh
    bool result = _creatureA->TestGetCombatMgr().SetInCombatWith(_creatureB);
    EXPECT_TRUE(result);
    EXPECT_TRUE(_creatureB->TestGetCombatMgr().HasPvECombat()); // refreshed
}

// ============================================================================
// GAP COVERAGE: Multiple combat references lifecycle
// ============================================================================

TEST_F(CombatManagerIntegrationTest, MultipleRefs_IndependentLifecycle)
{
    TestCreature* creatureC = new TestCreature();
    creatureC->SetupForCombatTest(_map, 3, 12347);
    creatureC->SetFaction(90002);

    TestCreature* creatureD = new TestCreature();
    creatureD->SetupForCombatTest(_map, 4, 12348);
    creatureD->SetFaction(90002);

    _creatureA->TestGetCombatMgr().SetInCombatWith(_creatureB);
    _creatureA->TestGetCombatMgr().SetInCombatWith(creatureC);
    _creatureA->TestGetCombatMgr().SetInCombatWith(creatureD);

    EXPECT_TRUE(_creatureA->TestGetCombatMgr().IsInCombatWith(_creatureB));
    EXPECT_TRUE(_creatureA->TestGetCombatMgr().IsInCombatWith(creatureC));
    EXPECT_TRUE(_creatureA->TestGetCombatMgr().IsInCombatWith(creatureD));

    // End combat with C only
    auto const& refs = _creatureA->TestGetCombatMgr().GetPvECombatRefs();
    for (auto const& pair : refs)
    {
        if (pair.second->GetOther(_creatureA) == creatureC)
        {
            pair.second->EndCombat();
            break;
        }
    }

    EXPECT_TRUE(_creatureA->TestGetCombatMgr().IsInCombatWith(_creatureB));
    EXPECT_FALSE(_creatureA->TestGetCombatMgr().IsInCombatWith(creatureC));
    EXPECT_TRUE(_creatureA->TestGetCombatMgr().IsInCombatWith(creatureD));
    EXPECT_TRUE(_creatureA->TestGetCombatMgr().HasCombat());

    creatureC->CleanupCombatState();
    creatureD->CleanupCombatState();
    delete creatureC;
    delete creatureD;
}

// ============================================================================
// GAP COVERAGE: CanBeginCombat — different maps
// Units on different maps cannot enter combat.
// ============================================================================

TEST_F(CombatManagerIntegrationTest, CanBeginCombat_DifferentMaps_Fails)
{
    TestMap* map2 = new TestMap();

    TestCreature* creatureC = new TestCreature();
    creatureC->SetupForCombatTest(map2, 3, 12347);
    creatureC->SetFaction(90002);

    // A is on _map, C is on map2 — different maps
    EXPECT_NE(_creatureA->GetMap(), creatureC->GetMap());
    EXPECT_FALSE(CombatManager::CanBeginCombat(_creatureA, creatureC));

    creatureC->CleanupCombatState();
    delete creatureC;
    delete map2;
}

// ============================================================================
// GAP COVERAGE: SetEvadeState — same-state early return
// Setting the same evade state twice should be a no-op.
// ============================================================================

TEST_F(CombatManagerIntegrationTest, SetEvadeState_SameState_NoOp)
{
    auto& cm = _creatureA->TestGetCombatMgr();

    // Set to HOME
    cm.SetEvadeState(EVADE_STATE_HOME);
    EXPECT_EQ(cm.GetEvadeState(), EVADE_STATE_HOME);
    EXPECT_TRUE(cm.IsEvadingHome());

    // Set to HOME again — early return, no crash, state unchanged
    cm.SetEvadeState(EVADE_STATE_HOME);
    EXPECT_EQ(cm.GetEvadeState(), EVADE_STATE_HOME);
    EXPECT_TRUE(cm.IsEvadingHome());

    // Same for NONE (after transitioning away first)
    cm.SetEvadeState(EVADE_STATE_NONE);
    EXPECT_EQ(cm.GetEvadeState(), EVADE_STATE_NONE);

    // NONE → NONE early return
    cm.SetEvadeState(EVADE_STATE_NONE);
    EXPECT_EQ(cm.GetEvadeState(), EVADE_STATE_NONE);
    EXPECT_FALSE(cm.IsInEvadeMode());
}

TEST_F(CombatManagerIntegrationTest, SetEvadeState_SameState_DoesNotClearTimer)
{
    auto& cm = _creatureA->TestGetCombatMgr();

    // Start evade timer (sets timer to 10s) and set evade state to COMBAT
    cm.StartEvadeTimer();
    cm.SetEvadeState(EVADE_STATE_COMBAT);
    EXPECT_TRUE(cm.IsInEvadeMode());

    // Set to COMBAT again — should be no-op, timer should NOT be affected
    cm.SetEvadeState(EVADE_STATE_COMBAT);
    EXPECT_TRUE(cm.IsInEvadeMode());

    // Timer should still be counting down normally
    cm.Update(5000);
    EXPECT_TRUE(cm.IsInEvadeMode());

    cm.StopEvade();
}

// ============================================================================
// PvP combat after death (#27967)
// The victim leaves combat at death; its enemies keep the PvP reference and
// leave combat a full PVP_COMBAT_TIMEOUT after the death.
// ============================================================================

class CombatManagerPvPDeathTest : public CombatManagerIntegrationTest
{
protected:
    void SetUp() override
    {
        CombatManagerIntegrationTest::SetUp();
        _creatureA->SetControlledByPlayer(true);
        _creatureB->SetControlledByPlayer(true);
    }

    // what Unit::setDeathState does to the combat state of a dying unit
    static void Die(TestCreature* unit)
    {
        unit->SetAlive(false);
        unit->TestGetCombatMgr().RestartPvPCombatTimers();
        unit->TestGetCombatMgr().SuppressPvPCombat();
    }
};

TEST_F(CombatManagerPvPDeathTest, SetInCombatWith_PlayerControlled_CreatesPvPRef)
{
    EXPECT_TRUE(_creatureA->TestGetCombatMgr().SetInCombatWith(_creatureB));

    EXPECT_TRUE(_creatureA->TestGetCombatMgr().HasPvPCombat());
    EXPECT_TRUE(_creatureB->TestGetCombatMgr().HasPvPCombat());
    EXPECT_FALSE(_creatureA->TestGetCombatMgr().HasPvECombat());
    EXPECT_FALSE(_creatureB->TestGetCombatMgr().HasPvECombat());
}

TEST_F(CombatManagerPvPDeathTest, VictimLeavesCombat_KillerStays)
{
    _creatureA->TestGetCombatMgr().SetInCombatWith(_creatureB);

    Die(_creatureB);

    EXPECT_FALSE(_creatureB->IsInCombat());
    EXPECT_FALSE(_creatureB->TestGetCombatMgr().HasCombat());
    EXPECT_TRUE(_creatureA->IsInCombat());
    // the reference itself is kept until the timer runs out
    EXPECT_TRUE(_creatureA->TestGetCombatMgr().IsInCombatWith(_creatureB));
    EXPECT_TRUE(_creatureB->TestGetCombatMgr().IsInCombatWith(_creatureA));
}

TEST_F(CombatManagerPvPDeathTest, KillerGetsFullTimeoutFromDeath)
{
    _creatureA->TestGetCombatMgr().SetInCombatWith(_creatureB);
    _creatureA->TestGetCombatMgr().Update(PvPCombatReference::PVP_COMBAT_TIMEOUT - 1000);

    Die(_creatureB);

    _creatureA->TestGetCombatMgr().Update(PvPCombatReference::PVP_COMBAT_TIMEOUT - 1);
    EXPECT_TRUE(_creatureA->IsInCombat());

    _creatureA->TestGetCombatMgr().Update(1);
    EXPECT_FALSE(_creatureA->IsInCombat());
    EXPECT_TRUE(_creatureA->TestGetCombatMgr().GetPvPCombatRefs().empty());
    EXPECT_TRUE(_creatureB->TestGetCombatMgr().GetPvPCombatRefs().empty());
}

TEST_F(CombatManagerPvPDeathTest, VictimIsFirst_TimerStillTicks)
{
    // B starts the fight, so only B's manager ticks the reference timer
    _creatureB->TestGetCombatMgr().SetInCombatWith(_creatureA);

    Die(_creatureB);
    EXPECT_TRUE(_creatureA->IsInCombat());

    _creatureB->TestGetCombatMgr().Update(PvPCombatReference::PVP_COMBAT_TIMEOUT);
    EXPECT_FALSE(_creatureA->IsInCombat());
    EXPECT_FALSE(_creatureA->TestGetCombatMgr().HasCombat());
}

TEST_F(CombatManagerPvPDeathTest, OtherEnemyKeepsKillerInCombat)
{
    TestCreature* creatureC = new TestCreature();
    creatureC->SetupForCombatTest(_map, 3, 12347);
    creatureC->SetFaction(90002);
    creatureC->SetControlledByPlayer(true);

    _creatureA->TestGetCombatMgr().SetInCombatWith(_creatureB);
    _creatureA->TestGetCombatMgr().SetInCombatWith(creatureC);

    Die(_creatureB);
    _creatureA->TestGetCombatMgr().Update(PvPCombatReference::PVP_COMBAT_TIMEOUT - 1000);
    // keep the fight with C going while B's timeout runs out
    _creatureA->TestGetCombatMgr().SetInCombatWith(creatureC);
    _creatureA->TestGetCombatMgr().Update(1000);

    EXPECT_FALSE(_creatureA->TestGetCombatMgr().IsInCombatWith(_creatureB));
    EXPECT_TRUE(_creatureA->TestGetCombatMgr().IsInCombatWith(creatureC));
    EXPECT_TRUE(_creatureA->IsInCombat());

    creatureC->CleanupCombatState();
    delete creatureC;
}

TEST_F(CombatManagerPvPDeathTest, SetInCombatWithDeadUnit_DoesNotRefreshOrUnsuppress)
{
    _creatureA->TestGetCombatMgr().SetInCombatWith(_creatureB);
    Die(_creatureB);

    _creatureA->TestGetCombatMgr().Update(PvPCombatReference::PVP_COMBAT_TIMEOUT - 1000);
    EXPECT_TRUE(_creatureA->TestGetCombatMgr().SetInCombatWith(_creatureB));
    EXPECT_FALSE(_creatureB->IsInCombat());

    // the timer was not refreshed by the call above
    _creatureA->TestGetCombatMgr().Update(1000);
    EXPECT_FALSE(_creatureA->IsInCombat());
    EXPECT_FALSE(_creatureA->TestGetCombatMgr().IsInCombatWith(_creatureB));
}

TEST_F(CombatManagerPvPDeathTest, ResurrectedVictim_NotInCombatUntilNewInteraction)
{
    _creatureA->TestGetCombatMgr().SetInCombatWith(_creatureB);
    Die(_creatureB);

    _creatureB->SetAlive(true);
    EXPECT_FALSE(_creatureB->IsInCombat());

    _creatureA->TestGetCombatMgr().SetInCombatWith(_creatureB);
    EXPECT_TRUE(_creatureB->IsInCombat());
}

TEST_F(CombatManagerPvPDeathTest, ClearInCombat_KeepPvPForOthers_OnlyOwnerLeaves)
{
    _creatureA->TestGetCombatMgr().SetInCombatWith(_creatureB);

    _creatureB->ClearInCombat(/*keepPvPForOthers*/ true);

    EXPECT_FALSE(_creatureB->IsInCombat());
    EXPECT_TRUE(_creatureA->IsInCombat());
    EXPECT_TRUE(_creatureA->TestGetCombatMgr().IsInCombatWith(_creatureB));
}

TEST_F(CombatManagerPvPDeathTest, ClearInCombat_Default_EndsPvPOnBothSides)
{
    _creatureA->TestGetCombatMgr().SetInCombatWith(_creatureB);

    _creatureB->ClearInCombat();

    EXPECT_FALSE(_creatureB->IsInCombat());
    EXPECT_FALSE(_creatureA->IsInCombat());
    EXPECT_TRUE(_creatureA->TestGetCombatMgr().GetPvPCombatRefs().empty());
    EXPECT_TRUE(_creatureB->TestGetCombatMgr().GetPvPCombatRefs().empty());
}

} // namespace
