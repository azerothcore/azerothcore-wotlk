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

// Game headers before IntegrationTestFixture.h (which pulls in using namespace testing).
#include "Cell.h"
#include "CellImpl.h"
#include "Creature.h"
#include "DBCStructure.h"
#include "DynamicObject.h"
#include "IdleMovementGenerator.h"
#include "Map.h"
#include "MotionMaster.h"
#include "MovementGenerator.h"
#include "ObjectGuid.h"
#include "Opcodes.h"
#include "Player.h"
#include "Position.h"
#include "SharedDefines.h"
#include "SpellAuraDefines.h"
#include "SpellInfo.h"
#include "UpdateFields.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include "SpellInfoTestHelper.h"
#include "TestCreature.h"
#include "TestPlayer.h"
#include <memory>
#include <vector>

namespace
{
constexpr uint32 SPELL_FAR_SIGHT = 6196;
constexpr uint32 SPELL_BIND_SIGHT = 6277;
constexpr uint32 NPC_SENTRY_TOTEM = 3968;
constexpr uint32 NPC_LANDMARK = 31144;
constexpr float TEST_VISIBILITY_RANGE = 90.0f;

class FarSightTestPlayer : public TestPlayer
{
public:
    using TestPlayer::TestPlayer;

    void UpdateObjectVisibility(bool forced = true, bool fromUpdate = false) override
    {
        if (forced && fromUpdate)
            ++VisibilityUpdateCount;

        Player::UpdateObjectVisibility(forced, fromUpdate);
    }

    uint32 VisibilityUpdateCount = 0;
};

class FarSightViewpointTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        if (!sMovementGeneratorRegistry->HasItem(IDLE_MOTION_TYPE))
            (new IdleMovementFactory())->RegisterSelf();

        GetTestMap()->SetVisibilityRange(TEST_VISIBILITY_RANGE);

        _bindSightDuration = { 0, { -1, 0, -1 } };
        _bindSightSpell = SpellInfoBuilder()
            .WithId(SPELL_BIND_SIGHT)
            .WithAttributes(SPELL_ATTR0_PASSIVE)
            .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_BIND_SIGHT)
            .BuildUnique();
        _bindSightSpell->AttributesEx7 |= SPELL_ATTR7_DISABLE_AURA_WHILE_DEAD;
        _bindSightSpell->DurationEntry = &_bindSightDuration;
    }

    void TearDown() override
    {
        for (FarSightTestPlayer* player : _players)
            player->RemoveAllDynObjects();

        for (TestCreature* creature : _creatures)
            creature->RemoveAllAuras();

        for (FarSightTestPlayer* player : _players)
        {
            if (WorldObject* viewpoint = player->GetViewpoint())
                player->SetViewpoint(viewpoint, false);

            player->GetObjectVisibilityContainer().CleanVisibilityReferences();
        }

        GetTestMap()->RemoveAllObjectsInRemoveList();

        for (TestCreature* creature : _creatures)
        {
            creature->GetObjectVisibilityContainer().CleanVisibilityReferences();
            GetTestMap()->RemoveObjectFromMapUpdateList(creature);
            GetTestMap()->GetObjectsStore().Remove<Creature>(creature->GetGUID());
            if (creature->IsInGrid())
                creature->RemoveFromGrid();
        }

        for (FarSightTestPlayer* player : _players)
        {
            if (player->IsInGrid())
                player->RemoveFromGrid();

            if (player->IsInWorld())
                player->RemoveFromWorld();
        }

        _players.clear();
        _creatures.clear();
        IntegrationTestFixture::TearDown();
        _bindSightSpell.reset();
    }

    template <class T>
    void PlaceInTestGrid(T* obj, float x, float y)
    {
        obj->Relocate(x, y, 0.0f, 0.0f);
        Cell const cell(x, y);
        GetTestMap()->LoadGrid(x, y);
        for (auto gItr = GetTestMap()->begin(); gItr != GetTestMap()->end(); ++gItr)
        {
            MapGridType* grid = gItr->GetSource();
            if (grid && grid->GetX() == cell.GridX() && grid->GetY() == cell.GridY())
            {
                grid->AddGridObject(cell.CellX(), cell.CellY(), obj);
                return;
            }
        }
    }

    FarSightTestPlayer* SpawnPlayer(ObjectGuid::LowType guidLow, float x, float y)
    {
        auto* session = new WorldSession(guidLow, "Shaman", 0, nullptr, SEC_PLAYER,
            EXPANSION_WRATH_OF_THE_LICH_KING, 0, LOCALE_enUS, 0, false, false, 0);
        session->InitRBACDataForTest();

        auto* player = new FarSightTestPlayer(session);
        player->ForceInitValues(guidLow);
        session->SetPlayer(player);
        player->SetSession(session);
        player->SetMap(GetTestMap());
        player->AddToWorld();
        player->GetMotionMaster()->Initialize();
        player->SetPhaseMask(PHASEMASK_NORMAL, false);
        player->setDeathState(DeathState::Alive);
        PlaceInTestGrid<Player>(player, x, y);
        _players.push_back(player);
        return player;
    }

    TestCreature* SpawnCreature(ObjectGuid::LowType guidLow, uint32 entry, float x, float y)
    {
        TestCreature* creature = CreateTestCreature(guidLow, entry, TEST_FACTION_HOSTILE_TO_ALL);
        GetTestMap()->GetObjectsStore().Insert<Creature>(creature->GetGUID(), creature);
        PlaceInTestGrid<Creature>(creature, x, y);
        _creatures.push_back(creature);
        return creature;
    }

    void BindTotemSight(FarSightTestPlayer* player, TestCreature* totem)
    {
        ASSERT_NE(player->AddAura(_bindSightSpell.get(), 1, totem), nullptr);
        ASSERT_EQ(player->GetGuidValue(PLAYER_FARSIGHT), totem->GetGUID());
        ASSERT_EQ(player->GetSeer(), totem);
    }

    DynamicObject* CreateFarSight(FarSightTestPlayer* caster, ObjectGuid::LowType guidLow, float x, float y,
        bool updateViewerVisibility)
    {
        DynamicObject* dynObj = new DynamicObject();
        Position const pos(x, y, 0.0f, 0.0f);
        if (!dynObj->CreateDynamicObject(guidLow, caster, SPELL_FAR_SIGHT, pos, 50.0f, DYNAMIC_OBJECT_FARSIGHT_FOCUS))
        {
            delete dynObj;
            return nullptr;
        }

        dynObj->SetDuration(60000);
        dynObj->SetCasterViewpoint(updateViewerVisibility);
        return dynObj;
    }

private:
    SpellDurationEntry _bindSightDuration{};
    std::unique_ptr<SpellInfo> _bindSightSpell;
    std::vector<FarSightTestPlayer*> _players;
    std::vector<TestCreature*> _creatures;
};
}

TEST_F(FarSightViewpointTest, DirectSwitchBetweenSentryTotemAndFarSightRefreshesVisibility)
{
    FarSightTestPlayer* player = SpawnPlayer(1, 0.0f, 0.0f);
    TestCreature* totem = SpawnCreature(10, NPC_SENTRY_TOTEM, 0.0f, 0.0f);
    TestCreature* npcAtA = SpawnCreature(11, NPC_LANDMARK, 5.0f, 0.0f);
    TestCreature* npcAtB = SpawnCreature(12, NPC_LANDMARK, 205.0f, 0.0f);

    BindTotemSight(player, totem);
    player->UpdateVisibilityForPlayer();
    ASSERT_TRUE(player->HaveAtClient(npcAtA));
    ASSERT_FALSE(player->HaveAtClient(npcAtB));

    // Switching straight from Sentry Totem to Far Sight refreshes visibility at the destination
    DynamicObject* farSight = CreateFarSight(player, 100, 200.0f, 0.0f, false);
    ASSERT_NE(farSight, nullptr);
    EXPECT_EQ(player->GetGuidValue(PLAYER_FARSIGHT), farSight->GetGUID());
    EXPECT_EQ(player->GetSeer(), farSight);

    player->Update(1);
    EXPECT_TRUE(player->HaveAtClient(npcAtB));
    EXPECT_FALSE(player->HaveAtClient(npcAtA));

    // Ending Far Sight restores Sentry Totem and refreshes visibility around the totem
    farSight->Remove();
    EXPECT_EQ(player->GetGuidValue(PLAYER_FARSIGHT), totem->GetGUID());
    EXPECT_EQ(player->GetSeer(), totem);

    player->Update(1);
    EXPECT_TRUE(player->HaveAtClient(npcAtA));
    EXPECT_FALSE(player->HaveAtClient(npcAtB));
}

TEST_F(FarSightViewpointTest, EndingFarSightAfterSentryTotemSwapKeepsTotemSeer)
{
    FarSightTestPlayer* player = SpawnPlayer(2, 200.0f, 0.0f);
    TestCreature* totem = SpawnCreature(20, NPC_SENTRY_TOTEM, 0.0f, 0.0f);
    TestCreature* npcAtA = SpawnCreature(21, NPC_LANDMARK, 5.0f, 0.0f);
    TestCreature* npcAtB = SpawnCreature(22, NPC_LANDMARK, 205.0f, 0.0f);

    BindTotemSight(player, totem);
    DynamicObject* farSight = CreateFarSight(player, 101, 200.0f, 0.0f, false);
    ASSERT_NE(farSight, nullptr);

    // Swap back to Sentry Totem while Far Sight is still active
    WorldPacket swapPacket(CMSG_FAR_SIGHT, 1);
    swapPacket << uint8(0);
    player->GetSession()->HandleFarSightOpcode(swapPacket);
    ASSERT_EQ(player->GetGuidValue(PLAYER_FARSIGHT), totem->GetGUID());
    ASSERT_EQ(player->GetSeer(), totem);
    ASSERT_TRUE(player->HaveAtClient(npcAtA));

    // Removing another inactive viewpoint must not disturb the active totem seer
    player->SetViewpoint(npcAtB, false);
    EXPECT_EQ(player->GetGuidValue(PLAYER_FARSIGHT), totem->GetGUID());
    EXPECT_EQ(player->GetSeer(), totem);

    // Ending Far Sight must keep the Sentry Totem seer and its visible surroundings
    farSight->Remove();
    EXPECT_EQ(player->GetGuidValue(PLAYER_FARSIGHT), totem->GetGUID());
    EXPECT_EQ(player->GetSeer(), totem);

    player->UpdateVisibilityForPlayer();
    EXPECT_TRUE(player->HaveAtClient(npcAtA));
    EXPECT_FALSE(player->HaveAtClient(npcAtB));
}

TEST_F(FarSightViewpointTest, EndingLastFarSightRestoresPlayerSurroundings)
{
    FarSightTestPlayer* player = SpawnPlayer(3, 0.0f, 0.0f);
    TestCreature* npcAtPlayer = SpawnCreature(30, NPC_LANDMARK, 5.0f, 0.0f);
    TestCreature* npcAtFar = SpawnCreature(31, NPC_LANDMARK, 205.0f, 0.0f);

    DynamicObject* farSight = CreateFarSight(player, 102, 200.0f, 0.0f, false);
    ASSERT_NE(farSight, nullptr);
    player->UpdateVisibilityForPlayer();
    ASSERT_EQ(player->GetGuidValue(PLAYER_FARSIGHT), farSight->GetGUID());
    ASSERT_EQ(player->GetSeer(), farSight);
    ASSERT_TRUE(player->HaveAtClient(npcAtFar));
    ASSERT_FALSE(player->HaveAtClient(npcAtPlayer));

    farSight->Remove();
    EXPECT_FALSE(player->GetGuidValue(PLAYER_FARSIGHT));
    EXPECT_EQ(player->GetSeer(), player);

    player->Update(1);
    EXPECT_TRUE(player->HaveAtClient(npcAtPlayer));
    EXPECT_FALSE(player->HaveAtClient(npcAtFar));
}

TEST_F(FarSightViewpointTest, ChainedFarSightRunsOneDeferredVisibilityUpdate)
{
    FarSightTestPlayer* player = SpawnPlayer(4, 0.0f, 0.0f);
    TestCreature* npcAtPlayer = SpawnCreature(40, NPC_LANDMARK, 5.0f, 0.0f);
    TestCreature* npcAtFarA = SpawnCreature(41, NPC_LANDMARK, 205.0f, 0.0f);
    TestCreature* npcAtFarB = SpawnCreature(42, NPC_LANDMARK, 405.0f, 0.0f);

    DynamicObject* farSightA = CreateFarSight(player, 103, 200.0f, 0.0f, false);
    ASSERT_NE(farSightA, nullptr);
    player->UpdateVisibilityForPlayer();
    ASSERT_TRUE(player->HaveAtClient(npcAtFarA));
    ASSERT_FALSE(player->HaveAtClient(npcAtPlayer));
    ASSERT_FALSE(player->HaveAtClient(npcAtFarB));

    player->VisibilityUpdateCount = 0;

    // Replace the active Far Sight with a new one before the next player tick
    bool const updateViewerVisibility = player->RemoveDynObject(SPELL_FAR_SIGHT);
    ASSERT_TRUE(updateViewerVisibility);
    DynamicObject* farSightB = CreateFarSight(player, 104, 400.0f, 0.0f, updateViewerVisibility);
    ASSERT_NE(farSightB, nullptr);

    EXPECT_EQ(player->VisibilityUpdateCount, 0u);
    EXPECT_FALSE(player->HaveAtClient(npcAtPlayer));

    player->Update(1);
    EXPECT_EQ(player->VisibilityUpdateCount, 1u);
    EXPECT_TRUE(player->HaveAtClient(npcAtFarB));
    EXPECT_FALSE(player->HaveAtClient(npcAtFarA));
    EXPECT_FALSE(player->HaveAtClient(npcAtPlayer));
}

TEST_F(FarSightViewpointTest, EndingFarSightDoesNotRestoreKilledSentryTotem)
{
    FarSightTestPlayer* player = SpawnPlayer(5, 0.0f, 0.0f);
    TestCreature* totem = SpawnCreature(50, NPC_SENTRY_TOTEM, 0.0f, 0.0f);
    TestCreature* npcAtPlayer = SpawnCreature(51, NPC_LANDMARK, 5.0f, 0.0f);
    TestCreature* npcAtFar = SpawnCreature(52, NPC_LANDMARK, 205.0f, 0.0f);

    BindTotemSight(player, totem);
    DynamicObject* farSight = CreateFarSight(player, 105, 200.0f, 0.0f, false);
    ASSERT_NE(farSight, nullptr);
    player->UpdateVisibilityForPlayer();
    ASSERT_TRUE(player->HaveAtClient(npcAtFar));
    ASSERT_FALSE(player->HaveAtClient(npcAtPlayer));

    // Totem dies and loses bind sight while still in world until its next update removes it
    totem->SetAlive(false);
    totem->RemoveAllAurasOnDeath();
    ASSERT_FALSE(totem->HasAuraTypeWithCaster(SPELL_AURA_BIND_SIGHT, player->GetGUID()));
    ASSERT_EQ(player->GetGuidValue(PLAYER_FARSIGHT), farSight->GetGUID());
    EXPECT_EQ(player->GetSeer(), farSight);

    farSight->Remove();
    EXPECT_FALSE(player->GetGuidValue(PLAYER_FARSIGHT));
    EXPECT_EQ(player->GetSeer(), player);

    player->Update(1);
    EXPECT_TRUE(player->HaveAtClient(npcAtPlayer));
    EXPECT_FALSE(player->HaveAtClient(npcAtFar));
}

TEST_F(FarSightViewpointTest, FarSightOpcodeDoesNotRestoreKilledSentryTotem)
{
    FarSightTestPlayer* player = SpawnPlayer(6, 0.0f, 0.0f);
    TestCreature* totem = SpawnCreature(60, NPC_SENTRY_TOTEM, 400.0f, 0.0f);
    TestCreature* npcAtPlayer = SpawnCreature(61, NPC_LANDMARK, 5.0f, 0.0f);
    TestCreature* npcAtFar = SpawnCreature(62, NPC_LANDMARK, 205.0f, 0.0f);
    TestCreature* npcAtTotem = SpawnCreature(63, NPC_LANDMARK, 405.0f, 0.0f);

    BindTotemSight(player, totem);
    DynamicObject* farSight = CreateFarSight(player, 106, 200.0f, 0.0f, false);
    ASSERT_NE(farSight, nullptr);
    player->UpdateVisibilityForPlayer();
    ASSERT_TRUE(player->HaveAtClient(npcAtFar));
    ASSERT_FALSE(player->HaveAtClient(npcAtPlayer));
    ASSERT_FALSE(player->HaveAtClient(npcAtTotem));

    // Totem dies and loses bind sight before its next update removes it
    totem->SetAlive(false);
    totem->RemoveAllAurasOnDeath();
    ASSERT_FALSE(totem->HasAuraTypeWithCaster(SPELL_AURA_BIND_SIGHT, player->GetGUID()));

    WorldPacket swapPacket(CMSG_FAR_SIGHT, 1);
    swapPacket << uint8(0);
    player->GetSession()->HandleFarSightOpcode(swapPacket);

    EXPECT_EQ(player->GetGuidValue(PLAYER_FARSIGHT), farSight->GetGUID());
    EXPECT_EQ(player->GetSeer(), player);
    EXPECT_TRUE(player->HaveAtClient(npcAtPlayer));
    EXPECT_FALSE(player->HaveAtClient(npcAtFar));
    EXPECT_FALSE(player->HaveAtClient(npcAtTotem));
}
