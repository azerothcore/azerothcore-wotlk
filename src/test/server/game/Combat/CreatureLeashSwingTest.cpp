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

#include "DBCStores.h"
#include "GameTime.h"
#include "IntegrationTestFixture.h"
#include "MoveSpline.h"
#include "MoveSplineInit.h"
#include "gtest/gtest.h"
#include <memory>

namespace
{
class CreatureLeashSwingTest : public IntegrationTestFixture
{
protected:
    static constexpr time_t OldLeashAge = 100;
    static constexpr uint32 TestDisplayId = 99101;

    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        // The melee line-of-sight check reads the collision height from the native display
        if (!sCreatureModelDataStore.LookupEntry(TestDisplayId))
        {
            auto* model = new CreatureModelDataEntry{};
            model->Id = TestDisplayId;
            model->Scale = 1.0f;
            model->CollisionWidth = 1.0f;
            model->CollisionHeight = 2.0f;
            sCreatureModelDataStore.SetEntry(TestDisplayId, model);
        }

        if (!sCreatureDisplayInfoStore.LookupEntry(TestDisplayId))
        {
            auto* display = new CreatureDisplayInfoEntry{};
            display->Displayid = TestDisplayId;
            display->ModelId = TestDisplayId;
            display->scale = 1.0f;
            sCreatureDisplayInfoStore.SetEntry(TestDisplayId, display);
        }

        _attacker = CreateTestCreature(1, 12345, TEST_FACTION_HOSTILE_TO_ALL);
        _victim = CreateTestCreature(2, 12346, TEST_FACTION_HOSTILE_TO_MONSTERS);
        _attacker->SetNativeDisplayId(TestDisplayId);
        _victim->SetNativeDisplayId(TestDisplayId);
        _attacker->SetIsCombatDisallowed(false);
        _victim->SetIsCombatDisallowed(false);
        _attacker->Relocate(0.0f, 0.0f, 0.0f);
        _victim->Relocate(1.0f, 0.0f, 0.0f);

        GetTestMap()->GetObjectsStore().Insert<Creature>(_attacker->GetGUID(), _attacker);
        GetTestMap()->GetObjectsStore().Insert<Creature>(_victim->GetGUID(), _victim);

        _attacker->SetLastLeashExtensionTimePtr(std::make_shared<time_t>(Now() - OldLeashAge));
    }

    void TearDown() override
    {
        GetTestMap()->GetObjectsStore().Remove<Creature>(_attacker->GetGUID());
        GetTestMap()->GetObjectsStore().Remove<Creature>(_victim->GetGUID());
        IntegrationTestFixture::TearDown();
    }

    static time_t Now() { return GameTime::GetGameTime().count(); }

    TestCreature* _attacker = nullptr;
    TestCreature* _victim = nullptr;
};

// cppcheck-suppress syntaxError
TEST_F(CreatureLeashSwingTest, BaseAttackSwingRefreshesAttackerLeash)
{
    _attacker->AttackerStateUpdate(_victim);

    ASSERT_TRUE(_victim->IsInCombatWith(_attacker));
    EXPECT_EQ(_attacker->GetLastLeashExtensionTime(), Now());
}

TEST_F(CreatureLeashSwingTest, OffHandSwingRefreshesAttackerLeash)
{
    _attacker->AttackerStateUpdate(_victim, OFF_ATTACK);

    ASSERT_TRUE(_victim->IsInCombatWith(_attacker));
    EXPECT_EQ(_attacker->GetLastLeashExtensionTime(), Now());
}

TEST_F(CreatureLeashSwingTest, SwingWhileChasingDoesNotRefreshLeash)
{
    Movement::MoveSplineInit init(_attacker);
    init.MoveTo(5.0f, 0.0f, 0.0f, false, true);
    init.Launch();
    ASSERT_FALSE(_attacker->movespline->Finalized());

    _attacker->AttackerStateUpdate(_victim);

    ASSERT_TRUE(_victim->IsInCombatWith(_attacker));
    EXPECT_EQ(_attacker->GetLastLeashExtensionTime(), Now() - OldLeashAge);
}

TEST_F(CreatureLeashSwingTest, SwingAtMovingVictimDoesNotRefreshLeash)
{
    _victim->AddUnitMovementFlag(MOVEMENTFLAG_FORWARD);
    ASSERT_TRUE(_attacker->movespline->Finalized());

    _attacker->AttackerStateUpdate(_victim);

    ASSERT_TRUE(_victim->IsInCombatWith(_attacker));
    EXPECT_EQ(_attacker->GetLastLeashExtensionTime(), Now() - OldLeashAge);
}

TEST_F(CreatureLeashSwingTest, RangedAttackDoesNotRefreshAttackerLeash)
{
    _attacker->AttackerStateUpdate(_victim, RANGED_ATTACK);

    EXPECT_EQ(_attacker->GetLastLeashExtensionTime(), Now() - OldLeashAge);
}

TEST_F(CreatureLeashSwingTest, PacifiedAttackerDoesNotRefreshLeash)
{
    _attacker->SetUnitFlag(UNIT_FLAG_PACIFIED);
    _attacker->AttackerStateUpdate(_victim);

    EXPECT_EQ(_attacker->GetLastLeashExtensionTime(), Now() - OldLeashAge);
}

TEST_F(CreatureLeashSwingTest, SwingAtDeadVictimDoesNotRefreshLeash)
{
    _victim->SetAlive(false);
    _attacker->AttackerStateUpdate(_victim);

    EXPECT_EQ(_attacker->GetLastLeashExtensionTime(), Now() - OldLeashAge);
}

TEST_F(CreatureLeashSwingTest, PlayerOwnedAttackerDoesNotRefreshLeash)
{
    _attacker->SetOwnerGUID(ObjectGuid::Create<HighGuid::Player>(9999));
    _attacker->AttackerStateUpdate(_victim);

    EXPECT_EQ(_attacker->GetLastLeashExtensionTime(), Now() - OldLeashAge);
}

TEST_F(CreatureLeashSwingTest, PlayerCharmedAttackerDoesNotRefreshLeash)
{
    _attacker->SetCharmerGUID(ObjectGuid::Create<HighGuid::Player>(9999));
    _attacker->AttackerStateUpdate(_victim);

    EXPECT_EQ(_attacker->GetLastLeashExtensionTime(), Now() - OldLeashAge);
}
}
