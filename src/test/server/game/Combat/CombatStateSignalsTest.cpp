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
#include "Opcodes.h"
#include "PassiveAI.h"
#include "ScriptDefines/PlayerScript.h"
#include "ScriptDefines/ServerScript.h"
#include "Spell.h"
#include "SpellInfoTestHelper.h"
#include "WorldPacket.h"
// Last: the fixture opens the testing namespace, whose Optional and Field clash with those of the core headers
#include "IntegrationTestFixture.h"
#include <initializer_list>
#include <memory>
#include <vector>

/**
 * @file CombatStateSignalsTest.cpp
 * @brief What the client and the scripts are told about a unit's combat state
 *
 * - UNIT_FLAG_PET_IN_COMBAT on a pet lights the Attack button on its bar
 * - SMSG_CANCEL_COMBAT, sent at the cast, makes the client leave its auto attack mode. Auto Shot is ended on the server
 *   too, because the client keeps it on when the player has turned off the switch between auto attack and Auto Shot
 * - OnPlayerLeaveCombat is called once for each time a player leaves combat
 * - SMSG_ATTACKSTOP makes the client leave its auto attack mode. Fear and confuse send it only if they stop an attack
 */

namespace
{
constexpr uint32 TEST_CANCEL_ATTACK_SPELL = 99701;
constexpr uint32 TEST_AUTO_REPEAT_SPELL = 99702;

class CancelCombatCapture : public ServerScript
{
public:
    CancelCombatCapture() : ServerScript("CancelCombatCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* /*session*/, WorldPacket const& packet) override
    {
        if (packet.GetOpcode() == SMSG_CANCEL_COMBAT)
            ++Sent;
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new CancelCombatCapture();
    }

    inline static CancelCombatCapture* Instance = nullptr;
    inline static uint32 Sent = 0;
};

class AttackStopCapture : public ServerScript
{
public:
    AttackStopCapture() : ServerScript("AttackStopCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* /*session*/, WorldPacket const& packet) override
    {
        if (packet.GetOpcode() != SMSG_ATTACKSTOP)
            return;

        WorldPacket data(packet);
        ObjectGuid attacker;
        ObjectGuid victim;
        data >> attacker.ReadAsPacked() >> victim.ReadAsPacked();
        Victims.push_back(victim);
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new AttackStopCapture();
    }

    inline static AttackStopCapture* Instance = nullptr;
    inline static std::vector<ObjectGuid> Victims;
};

class LeaveCombatCapture : public PlayerScript
{
public:
    LeaveCombatCapture() : PlayerScript("LeaveCombatCapture", { PLAYERHOOK_ON_PLAYER_LEAVE_COMBAT }) { }

    void OnPlayerLeaveCombat(Player* /*player*/) override
    {
        ++Calls;
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new LeaveCombatCapture();
    }

    inline static LeaveCombatCapture* Instance = nullptr;
    inline static uint32 Calls = 0;
};

class CombatStateSignalsTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        if (!sMovementGeneratorRegistry->HasItem(IDLE_MOTION_TYPE))
            (new IdleMovementFactory())->RegisterSelf();

        AttackStopCapture::EnsureRegistered();
        CancelCombatCapture::EnsureRegistered();
        LeaveCombatCapture::EnsureRegistered();

        Tester = CreateTestPlayer(1, "Tester");
        Tester->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
        Tester->SetUnitFlag(UNIT_FLAG_PLAYER_CONTROLLED);
        Tester->SetMaxHealth(10000);
        Tester->SetHealth(10000);
        Tester->SetPhaseMask(1, false);
        ObjectAccessor::AddObject<Player>(Tester);

        Enemy = CreateEnemy(11);
        Pet = CreateTestCreature(12, 12346, TEST_FACTION_HOSTILE_TO_MONSTERS);
        Pet->SetControlledByPlayer(true);
        Pet->AddUnitTypeMask(UNIT_MASK_PET);
        Pet->InitCharmInfo();
        Pet->AIM_Initialize(new PossessedAI(Pet));

        AttackStopCapture::Victims.clear();
        CancelCombatCapture::Sent = 0;
        LeaveCombatCapture::Calls = 0;
    }

    void TearDown() override
    {
        for (Unit* unit : std::initializer_list<Unit*>{ Tester, Pet, Enemy })
        {
            unit->AttackStop();
            unit->GetCombatManager().EndAllCombat();
            unit->GetObjectVisibilityContainer().CleanVisibilityReferences();
        }

        Tester->m_Controlled.clear();
        ObjectAccessor::RemoveObject<Player>(Tester);
        IntegrationTestFixture::TearDown();
    }

    TestCreature* CreateEnemy(ObjectGuid::LowType guidLow)
    {
        TestCreature* enemy = CreateTestCreature(guidLow, 12345, TEST_FACTION_HOSTILE_TO_ALL);
        enemy->SetIsCombatDisallowed(false);
        return enemy;
    }

    // UNIT_FLAG_DISABLE_MOVE: the test map has no terrain for the movement of a fear or confuse
    void ApplyControl(UnitState state)
    {
        Tester->SetUnitFlag(UNIT_FLAG_DISABLE_MOVE);
        Tester->SetControlled(true, state, Enemy, true);
    }

    static std::unique_ptr<SpellInfo> CreateCancelAttackSpell()
    {
        auto spellInfo = SpellInfoBuilder()
            .WithId(TEST_CANCEL_ATTACK_SPELL)
            .WithEffect(0, SPELL_EFFECT_DUMMY)
            .WithEffectImplicitTargets(0, TARGET_UNIT_CASTER)
            .BuildUnique();
        spellInfo->Attributes |= SPELL_ATTR0_CANCELS_AUTO_ATTACK_COMBAT;
        return spellInfo;
    }

    TestPlayer* Tester = nullptr;
    TestCreature* Enemy = nullptr;
    TestCreature* Pet = nullptr;
};
}

// Eyes of the Beast on a pet that attacks: the possession ends the attack
// cppcheck-suppress syntaxError
TEST_F(CombatStateSignalsTest, PossessedPetNoLongerShowsAnAttack)
{
    ASSERT_TRUE(Pet->Attack(Enemy, true));
    Pet->SetUnitFlag(UNIT_FLAG_PET_IN_COMBAT);              // as PetAI does

    ASSERT_TRUE(Pet->SetCharmedBy(Tester, CHARM_TYPE_POSSESS));

    EXPECT_EQ(Pet->GetVictim(), nullptr);
    EXPECT_FALSE(Pet->HasUnitFlag(UNIT_FLAG_PET_IN_COMBAT));

    Pet->RemoveCharmedBy(Tester);
}

// The pet was sent to attack, but the fight has not started yet
// cppcheck-suppress syntaxError
TEST_F(CombatStateSignalsTest, OwnerFlagEndsWithTheAttackOfThePossessedPet)
{
    Pet->SetOwnerGUID(Tester->GetGUID());
    Tester->m_Controlled.insert(Pet);
    ASSERT_EQ(Pet->GetOwner(), Tester);
    Pet->SetUnitFlag(UNIT_FLAG_PET_IN_COMBAT);              // both as PetAI does
    Tester->SetUnitFlag(UNIT_FLAG_PET_IN_COMBAT);
    ASSERT_FALSE(Pet->IsInCombat());

    ASSERT_TRUE(Pet->SetCharmedBy(Tester, CHARM_TYPE_POSSESS));

    EXPECT_FALSE(Tester->HasUnitFlag(UNIT_FLAG_PET_IN_COMBAT));

    Pet->RemoveCharmedBy(Tester);
}

// Nothing is attacked on the server, but the client may still be in its auto attack mode
// cppcheck-suppress syntaxError
TEST_F(CombatStateSignalsTest, SpellThatCancelsAutoAttackTellsTheClient)
{
    std::unique_ptr<SpellInfo> spellInfo = CreateCancelAttackSpell();

    ASSERT_EQ(Tester->CastSpell(Tester, spellInfo.get(), true), SPELL_CAST_OK);
    EXPECT_EQ(CancelCombatCapture::Sent, 1u);

    Tester->m_Events.KillAllEvents(true);
    EXPECT_EQ(CancelCombatCapture::Sent, 1u);
}

// Wyvern Sting: another shot on the way would wake the target
// cppcheck-suppress syntaxError
TEST_F(CombatStateSignalsTest, SpellWithTravelTimeEndsTheAttackAtTheCast)
{
    std::unique_ptr<SpellInfo> spellInfo = CreateCancelAttackSpell();
    spellInfo->Speed = 1.0f;
    ASSERT_TRUE(Tester->Attack(Enemy, true));

    ASSERT_EQ(Tester->CastSpell(Tester, spellInfo.get(), true), SPELL_CAST_OK);

    EXPECT_EQ(Tester->GetVictim(), nullptr);
    EXPECT_EQ(CancelCombatCapture::Sent, 1u);
    Tester->m_Events.KillAllEvents(true);
}

// cppcheck-suppress syntaxError
TEST_F(CombatStateSignalsTest, SpellThatCancelsAutoAttackEndsAutoShot)
{
    SpellRangeEntry range = {};
    range.RangeMax[0] = 40.0f;
    range.RangeMax[1] = 40.0f;
    auto autoShotInfo = SpellInfoBuilder()
        .WithId(TEST_AUTO_REPEAT_SPELL)
        .WithSchoolMask(SPELL_SCHOOL_MASK_NORMAL)
        .WithDmgClass(SPELL_DAMAGE_CLASS_RANGED)
        .WithEffect(0, SPELL_EFFECT_SCHOOL_DAMAGE)
        .WithEffectImplicitTargets(0, TARGET_UNIT_TARGET_ENEMY)
        .BuildUnique();
    autoShotInfo->AttributesEx2 |= SPELL_ATTR2_AUTO_REPEAT | SPELL_ATTR2_IGNORE_LINE_OF_SIGHT;
    autoShotInfo->RangeEntry = &range;
    autoShotInfo->ExplicitTargetMask = TARGET_FLAG_UNIT_ENEMY;

    SpellCastTargets targets;
    targets.SetUnitTarget(Enemy);
    auto* autoShot = new Spell(Tester, autoShotInfo.get(), TRIGGERED_NONE);
    ASSERT_EQ(autoShot->prepare(&targets), SPELL_CAST_OK);
    ASSERT_EQ(Tester->GetCurrentSpell(CURRENT_AUTOREPEAT_SPELL), autoShot);

    std::unique_ptr<SpellInfo> spellInfo = CreateCancelAttackSpell();
    ASSERT_EQ(Tester->CastSpell(Tester, spellInfo.get(), true), SPELL_CAST_OK);

    EXPECT_EQ(Tester->GetCurrentSpell(CURRENT_AUTOREPEAT_SPELL), nullptr);
    Tester->InterruptSpell(CURRENT_AUTOREPEAT_SPELL);
    Tester->m_Events.KillAllEvents(true);
}

// cppcheck-suppress syntaxError
TEST_F(CombatStateSignalsTest, LeavingCombatCallsTheHookOnce)
{
    ASSERT_TRUE(Tester->GetCombatManager().SetInCombatWith(Enemy));
    ASSERT_TRUE(Tester->IsInCombat());

    Tester->ClearInCombat();

    EXPECT_FALSE(Tester->IsInCombat());
    EXPECT_EQ(LeaveCombatCapture::Calls, 1u);
}

// cppcheck-suppress syntaxError
TEST_F(CombatStateSignalsTest, NoLeaveCombatHookOutsideCombat)
{
    ASSERT_FALSE(Tester->IsInCombat());

    Tester->ClearInCombat();

    EXPECT_EQ(LeaveCombatCapture::Calls, 0u);
}

// cppcheck-suppress syntaxError
TEST_F(CombatStateSignalsTest, ConfusedPlayerThatDoesNotAttackGetsNoAttackStop)
{
    ApplyControl(UNIT_STATE_CONFUSED);

    EXPECT_TRUE(AttackStopCapture::Victims.empty());
    Tester->SetControlled(false, UNIT_STATE_CONFUSED);
}

// cppcheck-suppress syntaxError
TEST_F(CombatStateSignalsTest, FearedPlayerThatDoesNotAttackGetsNoAttackStop)
{
    ApplyControl(UNIT_STATE_FLEEING);

    EXPECT_TRUE(AttackStopCapture::Victims.empty());
    Tester->SetControlled(false, UNIT_STATE_FLEEING);
}

// cppcheck-suppress syntaxError
TEST_F(CombatStateSignalsTest, ConfuseThatStopsAnAttackNamesTheVictim)
{
    ASSERT_TRUE(Tester->Attack(Enemy, true));

    ApplyControl(UNIT_STATE_CONFUSED);

    EXPECT_FALSE(Tester->HasUnitState(UNIT_STATE_MELEE_ATTACKING));
    EXPECT_EQ(AttackStopCapture::Victims, std::vector<ObjectGuid>{ Enemy->GetGUID() });
    Tester->SetControlled(false, UNIT_STATE_CONFUSED);
}

// cppcheck-suppress syntaxError
TEST_F(CombatStateSignalsTest, FearThatStopsAnAttackNamesTheVictim)
{
    ASSERT_TRUE(Tester->Attack(Enemy, true));

    ApplyControl(UNIT_STATE_FLEEING);

    EXPECT_FALSE(Tester->HasUnitState(UNIT_STATE_MELEE_ATTACKING));
    EXPECT_EQ(AttackStopCapture::Victims, std::vector<ObjectGuid>{ Enemy->GetGUID() });
    Tester->SetControlled(false, UNIT_STATE_FLEEING);
}
