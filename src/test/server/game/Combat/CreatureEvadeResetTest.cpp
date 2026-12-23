/*
 * This file is part of the AzerothCore Project. See AUTHORS file for Copyright information
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but
 * WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU
 * General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see <http://www.gnu.org/licenses/>.
 */

#include "CreatureAI.h"
#include "DBCStores.h"
#include "IntegrationTestFixture.h"
#include "MotionMaster.h"
#include "MovementGenerator.h"
#include "MoveSpline.h"
#include "gtest/gtest.h"

namespace
{
constexpr uint32 LOW_HEALTH = 100;
constexpr uint32 TEST_DISPLAY_ID = 99102;

// Notes what a script finds when its creature is home
class EvadeSpyAI : public CreatureAI
{
public:
    explicit EvadeSpyAI(Creature* creature) : CreatureAI(creature) { }

    void UpdateAI(uint32 /*diff*/) override { }

    void JustReachedHome() override
    {
        ReachedHome = true;
        HealthAtHome = me->GetHealth();
    }

    bool ReachedHome = false;
    uint32 HealthAtHome = 0;
};

class CreatureEvadeResetTest : public IntegrationTestFixture
{
protected:
    static void SetUpTestSuite()
    {
        if (!sMovementGeneratorRegistry->HasItem(IDLE_MOTION_TYPE))
            (new IdleMovementFactory())->RegisterSelf();

        // The way home is looked up at the collision height of the native display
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
        _creature = CreateEvader(1, _ai);
        _other = CreateEvader(2, _otherAI);
    }

    TestCreature* CreateEvader(ObjectGuid::LowType guidLow, EvadeSpyAI*& ai)
    {
        TestCreature* creature = CreateTestCreature(guidLow, 12345, TEST_FACTION_HOSTILE_TO_ALL);
        ai = new EvadeSpyAI(creature);
        creature->AIM_Initialize(ai);
        creature->SetNativeDisplayId(TEST_DISPLAY_ID);
        creature->SetHomePosition(0.0f, 0.0f, 0.0f, 0.0f);
        creature->Relocate(20.0f, 0.0f, 0.0f);
        creature->SetHealth(LOW_HEALTH);
        return creature;
    }

    static void Arrive(TestCreature* creature)
    {
        while (!creature->movespline->Finalized())
            creature->movespline->updateState(1000);

        creature->GetMotionMaster()->UpdateMotion(1);
    }

    TestCreature* _creature = nullptr;
    TestCreature* _other = nullptr;
    EvadeSpyAI* _ai = nullptr;
    EvadeSpyAI* _otherAI = nullptr;
};
}

// cppcheck-suppress syntaxError
TEST_F(CreatureEvadeResetTest, HealthIsFullOnArrival)
{
    _ai->EnterEvadeMode();
    ASSERT_FALSE(_creature->movespline->Finalized());

    _creature->GetMotionMaster()->UpdateMotion(1);
    EXPECT_EQ(_creature->GetHealth(), LOW_HEALTH);
    EXPECT_TRUE(_creature->IsInEvadeMode());

    Arrive(_creature);

    EXPECT_FALSE(_creature->IsInEvadeMode());
    ASSERT_TRUE(_ai->ReachedHome);
    EXPECT_EQ(_ai->HealthAtHome, _creature->GetMaxHealth());
    EXPECT_EQ(_creature->GetHealth(), _creature->GetMaxHealth());
}

TEST_F(CreatureEvadeResetTest, HealthIsFullAfterEvadingOnTheSpot)
{
    _creature->Relocate(0.0f, 0.0f, 0.0f);

    _ai->EnterEvadeMode();
    Arrive(_creature);

    EXPECT_FALSE(_creature->IsInEvadeMode());
    EXPECT_EQ(_ai->HealthAtHome, _creature->GetMaxHealth());
}

TEST_F(CreatureEvadeResetTest, OnlyRegeneratingCreaturesGetTheirHealthBack)
{
    _other->SetRegeneratingHealth(false);

    _ai->EnterEvadeMode();
    _otherAI->EnterEvadeMode();
    Arrive(_creature);
    Arrive(_other);

    ASSERT_TRUE(_otherAI->ReachedHome);
    EXPECT_EQ(_creature->GetHealth(), _creature->GetMaxHealth());
    EXPECT_EQ(_other->GetHealth(), LOW_HEALTH);
}

TEST_F(CreatureEvadeResetTest, PlayerDamageRequirementMatchesTheRestoredHealth)
{
    _ai->EnterEvadeMode();
    Arrive(_creature);

    EXPECT_EQ(_creature->GetPlayerDamageReq(), _creature->GetMaxHealth() / 2);
}

TEST_F(CreatureEvadeResetTest, EvadeFlagLastsUntilArrival)
{
    _ai->EnterEvadeMode();
    EXPECT_TRUE(_creature->HasUnitFlag(UNIT_FLAG_EVADING_HOME));

    Arrive(_creature);
    EXPECT_FALSE(_creature->HasUnitFlag(UNIT_FLAG_EVADING_HOME));
}

TEST_F(CreatureEvadeResetTest, DeathOnTheWayHomeRemovesTheEvadeFlag)
{
    _ai->EnterEvadeMode();
    ASSERT_TRUE(_creature->HasUnitFlag(UNIT_FLAG_EVADING_HOME));

    _creature->setDeathState(DeathState::JustDied);

    EXPECT_FALSE(_creature->HasUnitFlag(UNIT_FLAG_EVADING_HOME));
    EXPECT_EQ(_creature->GetHealth(), 0u);
}

TEST_F(CreatureEvadeResetTest, OtherMovementOnTheWayHomeRemovesTheEvadeFlag)
{
    _ai->EnterEvadeMode();
    ASSERT_TRUE(_creature->HasUnitFlag(UNIT_FLAG_EVADING_HOME));

    _creature->GetMotionMaster()->MovePoint(1, 40.0f, 0.0f, 0.0f, FORCED_MOVEMENT_NONE, 0.0f, 0.0f, false);

    EXPECT_FALSE(_creature->HasUnitFlag(UNIT_FLAG_EVADING_HOME));
    EXPECT_FALSE(_ai->ReachedHome);
    EXPECT_EQ(_creature->GetHealth(), LOW_HEALTH);
}

TEST_F(CreatureEvadeResetTest, EvadeFlagOfTheSpawnStays)
{
    _other->SetUnitFlag(UNIT_FLAG_EVADING_HOME);

    _ai->EnterEvadeMode();
    _otherAI->EnterEvadeMode();
    EXPECT_TRUE(_creature->HasUnitFlag(UNIT_FLAG_EVADING_HOME));
    Arrive(_creature);
    Arrive(_other);

    EXPECT_FALSE(_creature->HasUnitFlag(UNIT_FLAG_EVADING_HOME));
    EXPECT_TRUE(_other->HasUnitFlag(UNIT_FLAG_EVADING_HOME));
}
