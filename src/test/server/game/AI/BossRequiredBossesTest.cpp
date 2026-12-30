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

#include "CharacterDatabase.h"
#include "CombatManager.h"
#include "DatabaseEnv.h"
#include "DBCStores.h"
#include "DBCStructure.h"
#include "gtest/gtest.h"
#include "InstanceScript.h"
#include "Map.h"
#include "MotionMaster.h"
#include "MovementGenerator.h"
#include "MoveSpline.h"
#include "ObjectAccessor.h"
#include "ScriptDefines/AllMapScript.h"
#include "ScriptedCreature.h"
#include "SocialMgr.h"
#include "SQLOperation.h"
#include "TestCreature.h"
#include "TestPlayer.h"
// Last: the fixture opens the testing namespace, whose Optional and Field clash with core headers
#include "IntegrationTestFixture.h"
#include <string>

namespace
{
constexpr uint32 BOSS_PREREQ = 0;
constexpr uint32 BOSS_FINAL = 1;
constexpr uint32 MAX_TEST_BOSSES = 2;
constexpr uint32 TEST_DISPLAY_ID = 99103;

void DrainCharacterDatabaseQueue()
{
    while (SQLOperation* op = CharacterDatabase.PopQueuedOperationForTest())
        delete op;
}

class BossOrderTestInstanceScript : public InstanceScript
{
public:
    explicit BossOrderTestInstanceScript(Map* map) : InstanceScript(map)
    {
        SetHeaders("BO");
        SetBossNumber(MAX_TEST_BOSSES);
        SetBossState(BOSS_PREREQ, NOT_STARTED);
        SetBossState(BOSS_FINAL, NOT_STARTED);
    }

    bool CheckRequiredBosses(uint32 bossId, Player const* player) const override
    {
        if (_SkipCheckRequiredBosses(player))
            return true;

        if (bossId == BOSS_FINAL && GetBossState(BOSS_PREREQ) != DONE)
            return false;

        return true;
    }
};

class BossOrderTestInstanceInjector : public AllMapScript
{
public:
    BossOrderTestInstanceInjector()
        : AllMapScript("BossOrderTestInstanceInjector", { ALLMAPHOOK_ON_BEFORE_CREATE_INSTANCE_SCRIPT }) { }

    void OnBeforeCreateInstanceScript(InstanceMap* instanceMap, InstanceScript** instanceData,
        bool /*load*/, std::string /*data*/, uint32 /*completedEncounterMask*/) override
    {
        if (instanceMap == TargetMap)
            InstanceDataSlot = instanceData;
    }

    static void SetTarget(InstanceMap* map)
    {
        if (map && !Instance)
            Instance = new BossOrderTestInstanceInjector();

        TargetMap = map;
        InstanceDataSlot = nullptr;
    }

    inline static BossOrderTestInstanceInjector* Instance = nullptr;
    inline static InstanceMap* TargetMap = nullptr;
    inline static InstanceScript** InstanceDataSlot = nullptr;
};

class BossOrderTestInstanceMap : public InstanceMap
{
public:
    explicit BossOrderTestInstanceMap(Map* parent)
        : InstanceMap(0, 1, DUNGEON_DIFFICULTY_NORMAL, parent), _fakeMapEntry{}
    {
        _fakeMapEntry.map_type = MAP_INSTANCE;
        const_cast<MapEntry const*&>(i_mapEntry) = &_fakeMapEntry;
    }

private:
    MapEntry _fakeMapEntry;
};

class OrderGatedBossAI : public BossAI
{
public:
    explicit OrderGatedBossAI(Creature* creature) : BossAI(creature, BOSS_FINAL) { }

    void ScheduleTasks() override { ++ScheduleTasksCalls; }

    void EnterEvadeMode(EvadeReason why = EVADE_REASON_OTHER) override
    {
        LastEvadeReason = why;
        BossAI::EnterEvadeMode(why);
    }

    uint32 ScheduleTasksCalls = 0;
    EvadeReason LastEvadeReason = EVADE_REASON_OTHER;
};

class BossRequiredBossesTest : public IntegrationTestFixture
{
protected:
    static void SetUpTestSuite()
    {
        if (!sMovementGeneratorRegistry->HasItem(IDLE_MOTION_TYPE))
            (new IdleMovementFactory())->RegisterSelf();

        if (sCreatureDisplayInfoStore.LookupEntry(TEST_DISPLAY_ID))
            return;

        auto* model = new CreatureModelDataEntry{};
        model->Id = TEST_DISPLAY_ID;
        model->Scale = 1.0f;
        model->CollisionWidth = 1.0f;
        model->CollisionHeight = 2.0f;
        sCreatureModelDataStore.SetEntry(TEST_DISPLAY_ID, model);

        auto* display = new CreatureDisplayInfoEntry{};
        display->Displayid = TEST_DISPLAY_ID;
        display->ModelId = TEST_DISPLAY_ID;
        display->scale = 1.0f;
        sCreatureDisplayInfoStore.SetEntry(TEST_DISPLAY_ID, display);
    }

    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        CharacterDatabase.InitPreparedStatementSizesForTest(MAX_CHARACTERDATABASE_STATEMENTS, 32);
        DrainCharacterDatabaseQueue();

        DungeonMap = new BossOrderTestInstanceMap(GetTestMap());
        BossOrderTestInstanceInjector::SetTarget(DungeonMap);
        DungeonMap->CreateInstanceScript(false, "", 0);
        ASSERT_NE(BossOrderTestInstanceInjector::InstanceDataSlot, nullptr);
        *BossOrderTestInstanceInjector::InstanceDataSlot = new BossOrderTestInstanceScript(DungeonMap);
        BossOrderTestInstanceInjector::SetTarget(nullptr);
        Script = DungeonMap->GetInstanceScript();

        Challenger = CreateTestPlayer(1, "Challenger");
        Challenger->SetSocialForTest(&_social);
        Challenger->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
        Challenger->SetUnitFlag(UNIT_FLAG_PLAYER_CONTROLLED);
        Challenger->SetMaxHealth(10000);
        Challenger->SetHealth(10000);
        Challenger->SetPhaseMask(1, false);
        if (Challenger->IsInWorld())
            Challenger->RemoveFromWorld();

        Challenger->ResetMap();
        Challenger->SetMap(DungeonMap);
        Challenger->AddToWorld();
        Challenger->Relocate(5.0f, 0.0f, 0.0f);
        ObjectAccessor::AddObject<Player>(Challenger);

        Boss = CreateTestCreature(100, 27978, TEST_FACTION_HOSTILE_TO_ALL);
        Boss->SetInWorld(false);
        Boss->ResetMap();
        Boss->SetTestMap(DungeonMap);
        Boss->SetInWorld(true);
        Boss->SetIsCombatDisallowed(false);
        Boss->SetNativeDisplayId(TEST_DISPLAY_ID);
        Boss->SetHomePosition(0.0f, 0.0f, 0.0f, 0.0f);
        Boss->Relocate(0.0f, 0.0f, 0.0f);
        Boss->SetMaxHealth(10000);
        Boss->SetHealth(10000);
        Boss->SetPhaseMask(1, false);
        DungeonMap->GetObjectsStore().Insert<Creature>(Boss->GetGUID(), Boss);

        AI = new OrderGatedBossAI(Boss);
        Boss->AIM_Initialize(AI);
    }

    void TearDown() override
    {
        BossOrderTestInstanceInjector::SetTarget(nullptr);

        if (Boss)
        {
            Boss->AttackStop();
            Boss->GetCombatManager().EndAllCombat();
            Boss->GetObjectVisibilityContainer().CleanVisibilityReferences();
            DungeonMap->GetObjectsStore().Remove<Creature>(Boss->GetGUID());
            Boss->SetInWorld(false);
            Boss->ResetMap();
            Boss->SetTestMap(GetTestMap());
        }

        if (Challenger)
        {
            Challenger->AttackStop();
            Challenger->GetCombatManager().EndAllCombat();
            Challenger->SetSocialForTest(nullptr);
            Challenger->GetObjectVisibilityContainer().CleanVisibilityReferences();
            ObjectAccessor::RemoveObject<Player>(Challenger);
            if (Challenger->IsInWorld())
                Challenger->RemoveFromWorld();

            if (Challenger->IsInGrid())
                Challenger->RemoveFromGrid();

            Challenger->ResetMap();
            Challenger->SetMap(GetTestMap());
        }

        delete DungeonMap;
        DungeonMap = nullptr;
        Script = nullptr;
        DrainCharacterDatabaseQueue();
        IntegrationTestFixture::TearDown();
    }

    static void ArriveHome(TestCreature* creature)
    {
        while (!creature->movespline->Finalized())
            creature->movespline->updateState(1000);

        creature->GetMotionMaster()->UpdateMotion(1);
    }

    BossOrderTestInstanceMap* DungeonMap = nullptr;
    InstanceScript* Script = nullptr;
    TestPlayer* Challenger = nullptr;
    TestCreature* Boss = nullptr;
    OrderGatedBossAI* AI = nullptr;

private:
    PlayerSocial _social;
};
}

// cppcheck-suppress syntaxError
TEST_F(BossRequiredBossesTest, EvadesBeforeSchedulingTasksWhenRequiredBossNotDone)
{
    ASSERT_EQ(Script->GetBossState(BOSS_PREREQ), NOT_STARTED);

    Boss->EngageWithTarget(Challenger);

    EXPECT_EQ(AI->ScheduleTasksCalls, 0u);
    EXPECT_EQ(AI->LastEvadeReason, CreatureAI::EVADE_REASON_SEQUENCE_BREAK);
    EXPECT_EQ(Script->GetBossState(BOSS_FINAL), NOT_STARTED);
    EXPECT_TRUE(Boss->IsInEvadeMode());
    EXPECT_FALSE(Boss->IsInCombat());

    ArriveHome(Boss);
    ASSERT_FALSE(Boss->IsInEvadeMode());
    ASSERT_TRUE(Script->SetBossState(BOSS_PREREQ, DONE));

    Boss->EngageWithTarget(Challenger);

    EXPECT_EQ(AI->ScheduleTasksCalls, 1u);
    EXPECT_EQ(Script->GetBossState(BOSS_FINAL), IN_PROGRESS);
    EXPECT_FALSE(Boss->IsInEvadeMode());
    EXPECT_TRUE(Boss->IsInCombat());
}

// cppcheck-suppress syntaxError
TEST_F(BossRequiredBossesTest, AttackStartDoesNotChaseWhenBossEvadesOnEngage)
{
    ASSERT_EQ(Script->GetBossState(BOSS_PREREQ), NOT_STARTED);

    Boss->AI()->AttackStart(Challenger);

    EXPECT_EQ(Boss->GetVictim(), nullptr);
    EXPECT_TRUE(Boss->IsInEvadeMode());
    EXPECT_EQ(Boss->GetMotionMaster()->GetCurrentMovementGeneratorType(), HOME_MOTION_TYPE);
    EXPECT_FALSE(Boss->HasUnitFlag(UNIT_FLAG_PET_IN_COMBAT));
    EXPECT_EQ(AI->ScheduleTasksCalls, 0u);
    EXPECT_EQ(Script->GetBossState(BOSS_FINAL), NOT_STARTED);

    ArriveHome(Boss);
    ASSERT_FALSE(Boss->IsInEvadeMode());
    ASSERT_TRUE(Script->SetBossState(BOSS_PREREQ, DONE));

    Boss->AI()->AttackStart(Challenger);

    EXPECT_EQ(Boss->GetVictim(), Challenger);
    EXPECT_FALSE(Boss->IsInEvadeMode());
    EXPECT_EQ(Boss->GetMotionMaster()->GetCurrentMovementGeneratorType(), CHASE_MOTION_TYPE);
    EXPECT_TRUE(Boss->HasUnitFlag(UNIT_FLAG_PET_IN_COMBAT));
    EXPECT_EQ(Script->GetBossState(BOSS_FINAL), IN_PROGRESS);
    EXPECT_EQ(AI->ScheduleTasksCalls, 1u);
}
