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

#include "CombatManager.h"
#include "MovementGenerator.h"
#include "ObjectAccessor.h"
#include "PassiveAI.h"
// Last: the fixture opens the testing namespace, whose Optional and Field clash with those of the core headers
#include "IntegrationTestFixture.h"
#include <initializer_list>

/**
 * @file CreatureAttackingFlagTest.cpp
 * @brief UNIT_FLAG_PET_IN_COMBAT on creatures that no player controls
 *
 * The creature gets the flag when it starts to attack, not when it is only in combat. It keeps the flag while it has no
 * target for a moment, and loses it when the fight ends.
 */

namespace
{
class CreatureAttackingFlagTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        if (!sMovementGeneratorRegistry->HasItem(IDLE_MOTION_TYPE))
            (new IdleMovementFactory())->RegisterSelf();

        Enemy = CreateTestPlayer(1, "Enemy");
        Enemy->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
        Enemy->SetUnitFlag(UNIT_FLAG_PLAYER_CONTROLLED);
        Enemy->SetMaxHealth(10000);
        Enemy->SetHealth(10000);
        Enemy->SetPhaseMask(1, false);
        ObjectAccessor::AddObject<Player>(Enemy);

        Attacker = CreateMonster(11);
        Minion = CreateMonster(12);
        GetTestMap()->GetObjectsStore().Insert<Creature>(Attacker->GetGUID(), Attacker);
    }

    void TearDown() override
    {
        Attacker->m_Controlled.clear();
        Enemy->m_Controlled.clear();
        for (Unit* unit : std::initializer_list<Unit*>{ Enemy, Attacker, Minion })
        {
            unit->AttackStop();
            unit->GetCombatManager().EndAllCombat();
            unit->GetObjectVisibilityContainer().CleanVisibilityReferences();
        }

        GetTestMap()->GetObjectsStore().Remove<Creature>(Attacker->GetGUID());
        ObjectAccessor::RemoveObject<Player>(Enemy);
        IntegrationTestFixture::TearDown();
    }

    TestCreature* CreateMonster(ObjectGuid::LowType guidLow)
    {
        TestCreature* monster = CreateTestCreature(guidLow, 12345, TEST_FACTION_HOSTILE_TO_ALL);
        monster->SetIsCombatDisallowed(false);
        monster->InitCharmInfo();
        monster->AIM_Initialize(new NullCreatureAI(monster));
        return monster;
    }

    static bool IsShownAsAttacking(Unit const* unit)
    {
        return unit->HasUnitFlag(UNIT_FLAG_PET_IN_COMBAT);
    }

    TestPlayer* Enemy = nullptr;
    TestCreature* Attacker = nullptr;
    TestCreature* Minion = nullptr;
};
}

// cppcheck-suppress syntaxError
TEST_F(CreatureAttackingFlagTest, StartsWithTheAttackNotWithCombat)
{
    ASSERT_TRUE(Attacker->GetCombatManager().SetInCombatWith(Enemy));
    ASSERT_TRUE(Attacker->IsInCombat());
    EXPECT_FALSE(IsShownAsAttacking(Attacker));

    ASSERT_TRUE(Attacker->Attack(Enemy, true));
    EXPECT_TRUE(IsShownAsAttacking(Attacker));
}

// cppcheck-suppress syntaxError
TEST_F(CreatureAttackingFlagTest, StaysWithoutATargetUntilTheFightEnds)
{
    ASSERT_TRUE(Attacker->Attack(Enemy, true));
    ASSERT_TRUE(Attacker->IsInCombat());

    ASSERT_TRUE(Attacker->AttackStop());
    EXPECT_TRUE(IsShownAsAttacking(Attacker));

    Attacker->CombatStop();                                 // evade and death
    EXPECT_FALSE(IsShownAsAttacking(Attacker));
}

// cppcheck-suppress syntaxError
TEST_F(CreatureAttackingFlagTest, EndsWithTheAttackWhenThereWasNoCombat)
{
    Attacker->SetIsCombatDisallowed(true);
    ASSERT_TRUE(Attacker->Attack(Enemy, true));
    ASSERT_FALSE(Attacker->IsInCombat());
    EXPECT_TRUE(IsShownAsAttacking(Attacker));

    ASSERT_TRUE(Attacker->AttackStop());
    EXPECT_FALSE(IsShownAsAttacking(Attacker));
}

// cppcheck-suppress syntaxError
TEST_F(CreatureAttackingFlagTest, MinionsDoNotChangeTheFlagOfTheirMaster)
{
    Minion->SetOwnerGUID(Attacker->GetGUID());
    Attacker->m_Controlled.insert(Minion);
    ASSERT_EQ(Minion->GetOwner(), Attacker);

    ASSERT_TRUE(Minion->Attack(Enemy, true));
    Attacker->UpdatePetCombatState();
    EXPECT_FALSE(IsShownAsAttacking(Attacker));

    ASSERT_TRUE(Attacker->Attack(Enemy, true));
    Minion->ClearInPetCombat();
    Attacker->UpdatePetCombatState();
    EXPECT_TRUE(IsShownAsAttacking(Attacker));
}

// Else the Attack button of the player who takes control would be lit
// cppcheck-suppress syntaxError
TEST_F(CreatureAttackingFlagTest, EndsWhenAPlayerTakesControl)
{
    ASSERT_TRUE(Attacker->Attack(Enemy, true));
    ASSERT_TRUE(IsShownAsAttacking(Attacker));

    Attacker->AddUnitTypeMask(UNIT_MASK_MINION);            // skips a template lookup, the test template is not loaded
    ASSERT_TRUE(Attacker->SetCharmedBy(Enemy, CHARM_TYPE_POSSESS));
    EXPECT_FALSE(IsShownAsAttacking(Attacker));

    Attacker->RemoveCharmedBy(Enemy);
}

// cppcheck-suppress syntaxError
TEST_F(CreatureAttackingFlagTest, FlagSetByAMinionEndsWithTheControl)
{
    Attacker->AddUnitTypeMask(UNIT_MASK_MINION);
    ASSERT_TRUE(Attacker->SetCharmedBy(Enemy, CHARM_TYPE_POSSESS));
    ASSERT_TRUE(Attacker->GetCombatManager().SetInCombatWith(Minion));
    Attacker->m_Controlled.insert(Minion);
    Attacker->UpdatePetCombatState();
    ASSERT_TRUE(IsShownAsAttacking(Attacker));

    Enemy->WorldObject::SetPhaseMask(2, false);             // only the player, so that the creature can't attack them
    Minion->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);   // keeps the two in combat when the faction is restored
    Attacker->RemoveCharmedBy(Enemy);
    ASSERT_TRUE(Attacker->IsInCombat());
    ASSERT_EQ(Attacker->GetVictim(), nullptr);
    EXPECT_FALSE(IsShownAsAttacking(Attacker));
}

// cppcheck-suppress syntaxError
TEST_F(CreatureAttackingFlagTest, DoesNotLetAFlyingCreatureSwim)
{
    Attacker->AddUnitMovementFlag(MOVEMENTFLAG_FLYING);
    ASSERT_TRUE(Attacker->CanFly());

    ASSERT_TRUE(Attacker->Attack(Enemy, true));
    Attacker->RemoveUnitFlag(UNIT_FLAG_SWIMMING);           // set by the test template, which allows swimming
    EXPECT_TRUE(IsShownAsAttacking(Attacker));
    EXPECT_FALSE(Attacker->CanSwim());
}
