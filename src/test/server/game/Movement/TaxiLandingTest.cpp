/*
 * This file is part of the AzerothCore Project. See AUTHORS file for Copyright information
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program. If not, see <http://www.gnu.org/licenses/>.
 */

#include "DBCStores.h"
#include "MotionMaster.h"
#include "MoveSpline.h"
#include "MovementGenerator.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "SpellAuras.h"
#include "SpellMgr.h"
#include "WorldConfig.h"
#include "WorldSession.h"
// After game headers: IntegrationTestFixture.h pulls in using namespace testing (clashes with Field).
#include "IntegrationTestFixture.h"
#include "SpellInfoTestHelper.h"
#include <algorithm>
#include <array>
#include <cstddef>
#include <vector>

namespace
{
constexpr uint32 SPELL_HONORLESS_TARGET = 2479;

// Test-only taxi nodes A -> B -> C
constexpr uint32 TEST_NODE_A = 21;
constexpr uint32 TEST_NODE_B = 22;
constexpr uint32 TEST_NODE_C = 23;
constexpr uint32 TEST_PATH_AB = 21;
constexpr uint32 TEST_PATH_BC = 22;
constexpr uint32 TEST_MOUNT_ENTRY = 541;
constexpr uint32 TEST_DISPLAY = 99631;
constexpr uint32 TEST_MODEL = 99632;
constexpr uint32 TEST_LANDING_EVENT = 99633;

constexpr uint32 SPELL_TEST_FLIGHT = 99634;
constexpr uint32 SPELL_TEST_TRANSFORM = 99635;

class TaxiLandingTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        ON_CALL(*GetWorldMock(), getFloatConfig(CONFIG_TAXI_FLIGHT_SPEED)).WillByDefault(Return(32.0f));

        if (!sMovementGeneratorRegistry->HasItem(IDLE_MOTION_TYPE))
            (new IdleMovementFactory())->RegisterSelf();

        CreatureModelDataEntry* model = new CreatureModelDataEntry();
        model->Id = TEST_MODEL;
        sCreatureModelDataStore.SetEntry(TEST_MODEL, model);
        CreatureDisplayInfoEntry* display = new CreatureDisplayInfoEntry();
        display->Displayid = TEST_DISPLAY;
        display->ModelId = TEST_MODEL;
        sCreatureDisplayInfoStore.SetEntry(TEST_DISPLAY, display);

        AddNode(TEST_NODE_A, 0.0f);
        AddNode(TEST_NODE_B, 300.0f);
        AddNode(TEST_NODE_C, 600.0f);
        sTaxiPathSetBySource[TEST_NODE_A][TEST_NODE_B] = &_pathAB;
        sTaxiPathSetBySource[TEST_NODE_B][TEST_NODE_C] = &_pathBC;

        _savedPathNodes = sTaxiPathNodesByPath;
        sTaxiPathNodesByPath.resize(std::max<std::size_t>(sTaxiPathNodesByPath.size(), TEST_PATH_BC + 1));
        AddPathNodes(TEST_PATH_AB, _nodesAB, 0.0f);
        AddPathNodes(TEST_PATH_BC, _nodesBC, 300.0f);

        AddAuraSpell(SPELL_HONORLESS_TARGET);
        AddAuraSpell(SPELL_TEST_FLIGHT);
        AddAuraSpell(SPELL_TEST_TRANSFORM);

        Tester = CreateTestPlayer(9811, "TaxiLander");
        Tester->SetNativeDisplayId(TEST_DISPLAY);
        Tester->SetMaxHealth(1000);
        Tester->SetHealth(1000);
        Tester->SetMoney(1000);
        Tester->GetMotionMaster()->Initialize();
        ObjectAccessor::AddObject<Player>(Tester);
    }

    void TearDown() override
    {
        ObjectAccessor::RemoveObject<Player>(Tester);
        Tester->RemoveAllAuras();

        for (uint32 spellId : { SPELL_HONORLESS_TARGET, SPELL_TEST_FLIGHT, SPELL_TEST_TRANSFORM })
            sSpellMgr->SetSpellInfoForTest(spellId, nullptr);

        sEventScripts.erase(TEST_LANDING_EVENT);
        sTaxiPathSetBySource.erase(TEST_NODE_A);
        sTaxiPathSetBySource.erase(TEST_NODE_B);
        for (uint32 nodeId : { TEST_NODE_A, TEST_NODE_B, TEST_NODE_C })
            sTaxiNodesStore.SetEntry(nodeId, nullptr);

        sTaxiPathNodesByPath = _savedPathNodes;
        sCreatureDisplayInfoStore.SetEntry(TEST_DISPLAY, nullptr);
        sCreatureModelDataStore.SetEntry(TEST_MODEL, nullptr);
        IntegrationTestFixture::TearDown();
    }

    static void AddNode(uint32 id, float x)
    {
        auto* node = new TaxiNodesEntry{};
        node->ID = id;
        node->x = x;
        node->MountCreatureID[0] = TEST_MOUNT_ENTRY;
        node->MountCreatureID[1] = TEST_MOUNT_ENTRY;
        sTaxiNodesStore.SetEntry(id, node);
    }

    static void AddPathNodes(uint32 pathId, std::array<TaxiPathNodeEntry, 4>& nodes, float x)
    {
        sTaxiPathNodesByPath[pathId].clear();
        for (TaxiPathNodeEntry& node : nodes)
        {
            node.path = pathId;
            node.x = x;
            node.z = 50.0f;
            x += 100.0f;
            sTaxiPathNodesByPath[pathId].push_back(&node);
        }
    }

    void AddAuraSpell(uint32 spellId)
    {
        SpellInfo* spellInfo = SpellInfoBuilder()
            .WithId(spellId)
            .WithEffect(0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_DUMMY)
            .Build();
        spellInfo->Effects[EFFECT_0].TargetA = SpellImplicitTargetInfo(TARGET_UNIT_CASTER);
        spellInfo->DurationEntry = &_duration;
        sSpellMgr->SetSpellInfoForTest(spellId, spellInfo);
    }

    // A flight started by SPELL_TEST_FLIGHT, which leaves its aura on the player
    bool Fly(std::vector<uint32> const& nodes)
    {
        Tester->AddAura(SPELL_TEST_FLIGHT, Tester);
        return Tester->ActivateTaxiPathTo(nodes, nullptr, SPELL_TEST_FLIGHT);
    }

    // What Player::ContinueTaxiFlight does after a login between the last two nodes, 50 yards before the landing.
    // The function itself needs a mount from the creature templates
    void ResumeOnTheLastSegment()
    {
        Tester->pvpInfo.IsHostile = true;
        Tester->m_taxi.AddTaxiDestination(TEST_NODE_B);
        Tester->m_taxi.AddTaxiDestination(TEST_NODE_C);
        Tester->Relocate(550.0f, 0.0f, 50.0f);
        Tester->GetSession()->SendDoFlight(0, TEST_PATH_BC, uint32(_nodesBC.size() - 1));
        ASSERT_EQ(Tester->GetMotionMaster()->GetCurrentMovementGeneratorType(), FLIGHT_MOTION_TYPE);
    }

    void AdvanceFlight(int32 time)
    {
        Tester->movespline->updateState(time);
        Tester->GetMotionMaster()->UpdateMotion(0);
    }

    TestPlayer* Tester = nullptr;
    std::array<TaxiPathNodeEntry, 4> _nodesBC{};

private:
    TaxiPathEntry _pathAB{ TEST_PATH_AB, TEST_NODE_A, TEST_NODE_B, 110 };
    TaxiPathEntry _pathBC{ TEST_PATH_BC, TEST_NODE_B, TEST_NODE_C, 110 };
    TaxiPathNodesByPath _savedPathNodes;
    std::array<TaxiPathNodeEntry, 4> _nodesAB{};
    SpellDurationEntry _duration{ 0, { 30000, 0, 30000 } };
};
}

// cppcheck-suppress syntaxError
TEST_F(TaxiLandingTest, AuraOfTheFlightSpellEndsAtTheLastStop)
{
    ASSERT_TRUE(Fly({ TEST_NODE_A, TEST_NODE_B, TEST_NODE_C }));

    AdvanceFlight(12 * IN_MILLISECONDS); // past node B
    ASSERT_EQ(Tester->m_taxi.GetTaxiSource(), TEST_NODE_B);
    EXPECT_TRUE(Tester->IsInFlight());
    EXPECT_TRUE(Tester->HasAura(SPELL_TEST_FLIGHT));

    AdvanceFlight(MINUTE * IN_MILLISECONDS);
    EXPECT_FALSE(Tester->IsInFlight());
    EXPECT_FALSE(Tester->HasAura(SPELL_TEST_FLIGHT));
}

TEST_F(TaxiLandingTest, HostileLandingGivesHonorlessTarget)
{
    Tester->pvpInfo.IsHostile = true;
    ASSERT_TRUE(Fly({ TEST_NODE_A, TEST_NODE_B, TEST_NODE_C }));

    AdvanceFlight(12 * IN_MILLISECONDS); // past node B
    ASSERT_EQ(Tester->m_taxi.GetTaxiSource(), TEST_NODE_B);
    EXPECT_FALSE(Tester->HasAura(SPELL_HONORLESS_TARGET));

    AdvanceFlight(MINUTE * IN_MILLISECONDS);
    EXPECT_FALSE(Tester->IsInFlight());
    EXPECT_TRUE(Tester->HasAura(SPELL_HONORLESS_TARGET));
}

// "As the Crow Flies": the arrival event of the last node ends the transform of the ride
TEST_F(TaxiLandingTest, ArrivalEventOfTheLastNodeRuns)
{
    _nodesBC.back().arrivalEventID = TEST_LANDING_EVENT;

    ScriptInfo script{};
    script.type = SCRIPTS_EVENT;
    script.id = TEST_LANDING_EVENT;
    script.command = SCRIPT_COMMAND_REMOVE_AURA;
    script.RemoveAura.SpellID = SPELL_TEST_TRANSFORM;
    sEventScripts[TEST_LANDING_EVENT].insert({ 0, script });

    Tester->AddAura(SPELL_TEST_TRANSFORM, Tester);
    ASSERT_TRUE(Fly({ TEST_NODE_A, TEST_NODE_B, TEST_NODE_C }));

    AdvanceFlight(12 * IN_MILLISECONDS); // past node B
    ASSERT_EQ(Tester->m_taxi.GetTaxiSource(), TEST_NODE_B);
    EXPECT_TRUE(Tester->HasAura(SPELL_TEST_TRANSFORM));

    AdvanceFlight(MINUTE * IN_MILLISECONDS);
    EXPECT_FALSE(Tester->IsInFlight());
    EXPECT_FALSE(Tester->HasAura(SPELL_TEST_TRANSFORM));
}

TEST_F(TaxiLandingTest, FlightResumedOnTheLastSegmentGoesOnUntilTheLanding)
{
    ASSERT_NO_FATAL_FAILURE(ResumeOnTheLastSegment());

    AdvanceFlight(1 * IN_MILLISECONDS);
    EXPECT_FALSE(Tester->HasAura(SPELL_HONORLESS_TARGET));
    ASSERT_TRUE(Tester->IsInFlight());

    AdvanceFlight(1 * IN_MILLISECONDS);
    EXPECT_FALSE(Tester->IsInFlight());
    EXPECT_TRUE(Tester->HasAura(SPELL_HONORLESS_TARGET));
}

// A teleport ends the flight like this, before it stops the spline
TEST_F(TaxiLandingTest, InterruptedFlightOnTheLastSegmentIsNoLanding)
{
    ASSERT_NO_FATAL_FAILURE(ResumeOnTheLastSegment());

    Tester->GetMotionMaster()->MovementExpired();
    EXPECT_FALSE(Tester->IsInFlight());
    EXPECT_FALSE(Tester->HasAura(SPELL_HONORLESS_TARGET));
}
