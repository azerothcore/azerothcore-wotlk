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

#include "DBCStores.h"
#include "IntegrationTestFixture.h"
#include "MovementGenerator.h"
#include "ObjectAccessor.h"
#include <gtest/gtest.h>
#include <memory>

namespace
{
constexpr uint32 TEST_MAX_HEALTH = 10000;
constexpr uint32 TEST_DISPLAY_ID = 90130;
constexpr uint32 TEST_MODEL_ID = 90130;

// Two players, a creature that takes no part in their duel, and a mount and a pet for mounted duels
class DuelValidationTest : public IntegrationTestFixture
{
protected:
    static void SetUpTestSuite()
    {
        // A dying creature reads its collision height
        auto* modelData = new CreatureModelDataEntry{};
        modelData->Id = TEST_MODEL_ID;
        modelData->Scale = 1.0f;
        modelData->CollisionHeight = 2.0f;
        sCreatureModelDataStore.SetEntry(TEST_MODEL_ID, modelData);

        auto* displayInfo = new CreatureDisplayInfoEntry{};
        displayInfo->Displayid = TEST_DISPLAY_ID;
        displayInfo->ModelId = TEST_MODEL_ID;
        displayInfo->scale = 1.0f;
        sCreatureDisplayInfoStore.SetEntry(TEST_DISPLAY_ID, displayInfo);
    }

    static void TearDownTestSuite()
    {
        sCreatureDisplayInfoStore.SetEntry(TEST_DISPLAY_ID, nullptr);
        sCreatureModelDataStore.SetEntry(TEST_MODEL_ID, nullptr);
    }

    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        if (!sMovementGeneratorRegistry->HasItem(IDLE_MOTION_TYPE))
            (new IdleMovementFactory())->RegisterSelf();

        _duelist = CreateDuelist(1, "Duelist");
        _opponent = CreateDuelist(2, "Opponent");
        _creature = AddCreature(10, 12345, TEST_FACTION_HOSTILE_TO_ALL);

        _mount = AddCreature(11, 12346, TEST_FACTION_HOSTILE_TO_MONSTERS);
        _mount->AddUnitTypeMask(UNIT_MASK_VEHICLE);
        _mount->SetControlledByPlayer(true);
        _mount->SetUInt32Value(UNIT_FIELD_DISPLAYID, TEST_DISPLAY_ID);
        _mount->SetUInt32Value(UNIT_FIELD_NATIVEDISPLAYID, TEST_DISPLAY_ID);
        _mount->SetCharmerGUID(_duelist->GetGUID());

        _opponentPet = AddCreature(12, 12347, TEST_FACTION_HOSTILE_TO_MONSTERS);
        _opponentPet->SetControlledByPlayer(true);
        _opponentPet->SetOwnerGUID(_opponent->GetGUID());
    }

    void TearDown() override
    {
        for (TestPlayer* player : { _duelist, _opponent })
        {
            player->AttackStop();
            player->RemoveAllAttackers();
            player->GetCombatManager().EndAllCombat();
            player->duel.reset();
            ObjectAccessor::RemoveObject<Player>(player);
        }

        _mount->SetCharmerGUID(ObjectGuid::Empty);
        for (TestCreature* creature : { _creature, _mount, _opponentPet })
        {
            creature->CleanupCombatState();
            GetTestMap()->GetObjectsStore().Remove<Creature>(creature->GetGUID());
        }

        IntegrationTestFixture::TearDown();
    }

    TestPlayer* CreateDuelist(ObjectGuid::LowType guidLow, std::string const& name)
    {
        TestPlayer* player = CreateTestPlayer(guidLow, name);
        player->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
        player->SetUnitFlag(UNIT_FLAG_PLAYER_CONTROLLED);
        player->SetPhaseMask(1, false);
        player->SetLevel(80);
        player->SetMaxHealth(TEST_MAX_HEALTH);
        player->SetHealth(TEST_MAX_HEALTH);
        ObjectAccessor::AddObject<Player>(player);
        return player;
    }

    TestCreature* AddCreature(ObjectGuid::LowType guidLow, uint32 entry, uint32 faction)
    {
        TestCreature* creature = CreateTestCreature(guidLow, entry, faction);
        GetTestMap()->GetObjectsStore().Insert<Creature>(creature->GetGUID(), creature);
        return creature;
    }

    void SetDuel(DuelState state, bool isMounted = false)
    {
        _duelist->duel = std::make_unique<DuelInfo>(_opponent, _opponent, isMounted);
        _opponent->duel = std::make_unique<DuelInfo>(_duelist, _opponent, isMounted);
        _duelist->duel->State = _opponent->duel->State = state;
    }

    static void Hit(Unit* attacker, Unit* victim, uint32 damage)
    {
        Unit::DealDamage(attacker, victim, damage, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
    }

    TestPlayer* _duelist = nullptr;
    TestPlayer* _opponent = nullptr;
    TestCreature* _creature = nullptr;
    TestCreature* _mount = nullptr;
    TestCreature* _opponentPet = nullptr;
};
}

// cppcheck-suppress syntaxError
TEST_F(DuelValidationTest, OtherAttackerLeavingOneHealthDoesNotEndDuel)
{
    SetDuel(DUEL_STATE_IN_PROGRESS);

    Hit(_creature, _duelist, TEST_MAX_HEALTH - 1);

    EXPECT_EQ(_duelist->GetHealth(), 1u);
    ASSERT_NE(_duelist->duel, nullptr);
    EXPECT_EQ(_duelist->duel->State, DUEL_STATE_IN_PROGRESS);

    // The opponent's next hit still decides the duel
    Hit(_opponent, _duelist, 100);

    EXPECT_EQ(_duelist->GetHealth(), 1u);
    EXPECT_EQ(_duelist->duel, nullptr);
    EXPECT_EQ(_opponent->duel, nullptr);
}

TEST_F(DuelValidationTest, OwnDamageLeavingOneHealthDoesNotEndDuel)
{
    SetDuel(DUEL_STATE_IN_PROGRESS);

    Hit(_duelist, _duelist, TEST_MAX_HEALTH - 1);

    EXPECT_EQ(_duelist->GetHealth(), 1u);
    ASSERT_NE(_duelist->duel, nullptr);
    EXPECT_EQ(_duelist->duel->State, DUEL_STATE_IN_PROGRESS);
}

TEST_F(DuelValidationTest, OtherAttackerLeavingMountOneHealthDoesNotEndMountedDuel)
{
    SetDuel(DUEL_STATE_IN_PROGRESS, true);

    Hit(_creature, _mount, TEST_MAX_HEALTH - 1);

    EXPECT_EQ(_mount->GetHealth(), 1u);
    ASSERT_NE(_duelist->duel, nullptr);
    EXPECT_EQ(_duelist->duel->State, DUEL_STATE_IN_PROGRESS);
}

TEST_F(DuelValidationTest, OpponentPetEndsMountedDuelWithoutKillingMount)
{
    SetDuel(DUEL_STATE_IN_PROGRESS, true);

    Hit(_opponentPet, _mount, TEST_MAX_HEALTH);

    EXPECT_TRUE(_mount->IsAlive());
    EXPECT_EQ(_mount->GetHealth(), 1u);
    EXPECT_EQ(_duelist->duel, nullptr);
    EXPECT_EQ(_opponent->duel, nullptr);
}

TEST_F(DuelValidationTest, LethalHitBeforeDuelStartsKills)
{
    for (DuelState state : { DUEL_STATE_CHALLENGED, DUEL_STATE_COUNTDOWN })
    {
        SCOPED_TRACE(state);
        _duelist->setDeathState(DeathState::Alive);
        _duelist->SetHealth(TEST_MAX_HEALTH);
        SetDuel(state);

        Hit(_opponent, _duelist, TEST_MAX_HEALTH);

        EXPECT_FALSE(_duelist->IsAlive());
        EXPECT_EQ(_duelist->GetHealth(), 0u);
        EXPECT_EQ(_duelist->duel, nullptr);
        EXPECT_EQ(_opponent->duel, nullptr);
    }
}
