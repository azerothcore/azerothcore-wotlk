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
#include "IntegrationTestFixture.h"
#include "MovementGenerator.h"
#include "ObjectAccessor.h"
#include "Opcodes.h"
#include "Spell.h"
#include "SpellInfoTestHelper.h"
#include "ThreatManager.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include <gtest/gtest.h>

namespace
{
class DuelEndCombatTest : public IntegrationTestFixture
{
protected:
    static constexpr uint32 PlayerMaxHealth = 10000;

    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        if (!sMovementGeneratorRegistry->HasItem(IDLE_MOTION_TYPE))
            (new IdleMovementFactory())->RegisterSelf();

        _playerA = CreateDuelist(1, "DuelistA");
        _playerB = CreateDuelist(2, "DuelistB");
        _playerC = CreateDuelist(3, "ThirdParty");

        _creature = CreateTestCreature(10, 12345, TEST_FACTION_HOSTILE_TO_ALL);
        _creature->SetIsCombatDisallowed(false);
        GetTestMap()->GetObjectsStore().Insert<Creature>(_creature->GetGUID(), _creature);

        _petA = CreateTestCreature(11, 12346, TEST_FACTION_HOSTILE_TO_MONSTERS);
        _petA->SetIsCombatDisallowed(false);
        _petA->SetControlledByPlayer(true);
        _petA->SetUnitFlag(UNIT_FLAG_PLAYER_CONTROLLED);
        _petA->SetOwnerGUID(_playerA->GetGUID());
        _playerA->m_Controlled.insert(_petA);
        GetTestMap()->GetObjectsStore().Insert<Creature>(_petA->GetGUID(), _petA);

        _petB = CreateTestCreature(12, 12347, TEST_FACTION_HOSTILE_TO_MONSTERS);
        _petB->SetIsCombatDisallowed(false);
        _petB->SetControlledByPlayer(true);
        _petB->SetUnitFlag(UNIT_FLAG_PLAYER_CONTROLLED);
        _petB->SetOwnerGUID(_playerB->GetGUID());
        _playerB->m_Controlled.insert(_petB);
        GetTestMap()->GetObjectsStore().Insert<Creature>(_petB->GetGUID(), _petB);
    }

    void TearDown() override
    {
        if (_playerA)
        {
            _playerA->InterruptNonMeleeSpells(true);
            _playerA->m_Events.Update(1);
            _playerA->AttackStop();
            _playerA->RemoveAllAttackers();
            _playerA->GetCombatManager().EndAllCombat();
            _playerA->m_Controlled.clear();
            _playerA->duel.reset();
            ObjectAccessor::RemoveObject<Player>(_playerA);
        }

        if (_playerB)
        {
            _playerB->InterruptNonMeleeSpells(true);
            _playerB->m_Events.Update(1);
            _playerB->AttackStop();
            _playerB->RemoveAllAttackers();
            _playerB->GetCombatManager().EndAllCombat();
            _playerB->m_Controlled.clear();
            _playerB->duel.reset();
            ObjectAccessor::RemoveObject<Player>(_playerB);
        }

        if (_playerC)
        {
            _playerC->AttackStop();
            _playerC->RemoveAllAttackers();
            _playerC->GetCombatManager().EndAllCombat();
            ObjectAccessor::RemoveObject<Player>(_playerC);
        }

        for (TestCreature* unit : { _creature, _petA, _petB })
        {
            if (!unit)
                continue;

            unit->AttackStop();
            unit->RemoveAllAttackers();
            unit->CleanupCombatState();
            GetTestMap()->GetObjectsStore().Remove<Creature>(unit->GetGUID());
        }

        IntegrationTestFixture::TearDown();
    }

    TestPlayer* CreateDuelist(ObjectGuid::LowType guidLow, std::string const& name)
    {
        TestPlayer* player = CreateTestPlayer(guidLow, name);
        player->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
        player->SetUnitFlag(UNIT_FLAG_PLAYER_CONTROLLED);
        player->SetPhaseMask(1, false);
        player->SetFloatValue(UNIT_MOD_CAST_SPEED, 1.0f);
        player->SetLevel(80);
        player->SetMaxHealth(PlayerMaxHealth);
        player->SetHealth(PlayerMaxHealth);
        player->SetIsCombatDisallowed(false);
        ObjectAccessor::AddObject<Player>(player);
        return player;
    }

    void StartActiveDuel(TestPlayer* a, TestPlayer* b)
    {
        a->duel = std::make_unique<DuelInfo>(b, a, false);
        b->duel = std::make_unique<DuelInfo>(a, a, false);
        a->duel->State = DUEL_STATE_IN_PROGRESS;
        b->duel->State = DUEL_STATE_IN_PROGRESS;
        a->duel->StartTime = 1;
        b->duel->StartTime = 1;
    }

    void SendDuelCancel(TestPlayer* player)
    {
        WorldPacket pkt(CMSG_DUEL_CANCELLED, 8);
        pkt << ObjectGuid::Empty;
        player->GetSession()->HandleDuelCancelledOpcode(pkt);
    }

    TestPlayer* _playerA = nullptr;
    TestPlayer* _playerB = nullptr;
    TestPlayer* _playerC = nullptr;
    TestCreature* _creature = nullptr;
    TestCreature* _petA = nullptr;
    TestCreature* _petB = nullptr;
    SpellCastTimesEntry _castTime{};
    SpellRangeEntry _spellRange{};
    std::unique_ptr<SpellInfo> _castSpellInfo;
    std::unique_ptr<SpellInfo> _autoRepeatSpellInfo;
};
}

// cppcheck-suppress syntaxError
TEST_F(DuelEndCombatTest, DuelForfeit_PreservesPvECombatAndThreat)
{
    StartActiveDuel(_playerA, _playerB);
    ASSERT_TRUE(_playerA->GetCombatManager().SetInCombatWith(_playerB));

    _creature->TestGetThreatMgr().AddThreat(_playerA, 500.0f);
    ASSERT_TRUE(_playerA->Attack(_creature, true));
    ASSERT_TRUE(_creature->Attack(_playerA, true));
    ASSERT_TRUE(_playerA->GetCombatManager().IsInCombatWith(_creature));
    ASSERT_TRUE(_creature->TestGetThreatMgr().IsThreatenedBy(_playerA));

    SendDuelCancel(_playerA);

    EXPECT_EQ(_playerA->duel, nullptr);
    EXPECT_EQ(_playerB->duel, nullptr);
    EXPECT_FALSE(_playerA->GetCombatManager().IsInCombatWith(_playerB));
    EXPECT_FALSE(_playerB->GetCombatManager().IsInCombatWith(_playerA));
    EXPECT_FALSE(_playerB->IsInCombat());

    EXPECT_TRUE(_playerA->IsInCombat());
    EXPECT_TRUE(_playerA->GetCombatManager().IsInCombatWith(_creature));
    EXPECT_TRUE(_creature->GetCombatManager().IsInCombatWith(_playerA));
    EXPECT_TRUE(_creature->TestGetThreatMgr().IsThreatenedBy(_playerA));
    EXPECT_FLOAT_EQ(_creature->TestGetThreatMgr().GetThreat(_playerA), 500.0f);
    EXPECT_EQ(_playerA->GetVictim(), _creature);
    EXPECT_EQ(_creature->GetVictim(), _playerA);
}

TEST_F(DuelEndCombatTest, DuelForfeit_StopsDuelAutoAttacksAndCombat)
{
    StartActiveDuel(_playerA, _playerB);
    ASSERT_TRUE(_playerA->GetCombatManager().SetInCombatWith(_playerB));
    ASSERT_TRUE(_playerA->Attack(_playerB, true));
    ASSERT_TRUE(_playerB->Attack(_playerA, true));

    SendDuelCancel(_playerA);

    EXPECT_EQ(_playerA->duel, nullptr);
    EXPECT_EQ(_playerB->duel, nullptr);
    EXPECT_EQ(_playerA->GetVictim(), nullptr);
    EXPECT_EQ(_playerB->GetVictim(), nullptr);
    EXPECT_FALSE(_playerA->IsInCombat());
    EXPECT_FALSE(_playerB->IsInCombat());
    EXPECT_FALSE(_playerA->GetCombatManager().IsInCombatWith(_playerB));
}

TEST_F(DuelEndCombatTest, DuelEndAtOneHP_PreservesPvECombatAndThreat)
{
    StartActiveDuel(_playerA, _playerB);
    ASSERT_TRUE(_playerA->GetCombatManager().SetInCombatWith(_playerB));

    _creature->TestGetThreatMgr().AddThreat(_playerA, 350.0f);
    ASSERT_TRUE(_creature->Attack(_playerA, true));
    ASSERT_TRUE(_playerA->GetCombatManager().IsInCombatWith(_creature));

    Unit::DealDamage(_playerB, _playerA, PlayerMaxHealth, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);

    EXPECT_EQ(_playerA->GetHealth(), 1u);
    EXPECT_EQ(_playerA->duel, nullptr);
    EXPECT_EQ(_playerB->duel, nullptr);
    EXPECT_FALSE(_playerA->GetCombatManager().IsInCombatWith(_playerB));
    EXPECT_FALSE(_playerB->IsInCombat());

    EXPECT_TRUE(_playerA->IsInCombat());
    EXPECT_TRUE(_playerA->GetCombatManager().IsInCombatWith(_creature));
    EXPECT_TRUE(_creature->TestGetThreatMgr().IsThreatenedBy(_playerA));
    EXPECT_FLOAT_EQ(_creature->TestGetThreatMgr().GetThreat(_playerA), 350.0f);
    EXPECT_EQ(_creature->GetVictim(), _playerA);
}

TEST_F(DuelEndCombatTest, DuelInterruptedByKill_PreservesOpponentPvECombatAndThreat)
{
    StartActiveDuel(_playerA, _playerB);
    ASSERT_TRUE(_playerA->GetCombatManager().SetInCombatWith(_playerB));

    _creature->TestGetThreatMgr().AddThreat(_playerB, 420.0f);
    ASSERT_TRUE(_creature->Attack(_playerB, true));
    ASSERT_TRUE(_playerB->GetCombatManager().IsInCombatWith(_creature));

    Unit::Kill(_creature, _playerA, false);

    EXPECT_EQ(_playerA->duel, nullptr);
    EXPECT_EQ(_playerB->duel, nullptr);
    EXPECT_FALSE(_playerA->GetCombatManager().IsInCombatWith(_playerB));
    EXPECT_FALSE(_playerB->GetCombatManager().IsInCombatWith(_playerA));

    EXPECT_TRUE(_playerB->IsInCombat());
    EXPECT_TRUE(_playerB->GetCombatManager().IsInCombatWith(_creature));
    EXPECT_TRUE(_creature->TestGetThreatMgr().IsThreatenedBy(_playerB));
    EXPECT_FLOAT_EQ(_creature->TestGetThreatMgr().GetThreat(_playerB), 420.0f);
    EXPECT_EQ(_creature->GetVictim(), _playerB);
}

TEST_F(DuelEndCombatTest, DuelForfeit_PreservesThirdPartyPvPCombat)
{
    _playerC->SetFaction(TEST_FACTION_HOSTILE_TO_ALL);
    StartActiveDuel(_playerA, _playerB);
    ASSERT_TRUE(_playerA->GetCombatManager().SetInCombatWith(_playerB));
    ASSERT_TRUE(_playerA->GetCombatManager().SetInCombatWith(_playerC));

    SendDuelCancel(_playerA);

    EXPECT_FALSE(_playerA->GetCombatManager().IsInCombatWith(_playerB));
    EXPECT_FALSE(_playerB->IsInCombat());
    EXPECT_TRUE(_playerA->IsInCombat());
    EXPECT_TRUE(_playerA->GetCombatManager().IsInCombatWith(_playerC));
    EXPECT_TRUE(_playerC->GetCombatManager().IsInCombatWith(_playerA));
}

TEST_F(DuelEndCombatTest, DuelForfeit_ControlledUnitsEndDuelCombatOnly)
{
    StartActiveDuel(_playerA, _playerB);
    ASSERT_TRUE(_petA->TestGetCombatMgr().SetInCombatWith(_playerB));
    ASSERT_TRUE(_petA->TestGetCombatMgr().SetInCombatWith(_petB));
    ASSERT_TRUE(_petA->Attack(_playerB, true));

    _creature->TestGetThreatMgr().AddThreat(_petA, 250.0f);
    ASSERT_TRUE(_creature->Attack(_petA, true));
    ASSERT_TRUE(_petA->TestGetCombatMgr().IsInCombatWith(_creature));

    SendDuelCancel(_playerA);

    EXPECT_FALSE(_petA->TestGetCombatMgr().IsInCombatWith(_playerB));
    EXPECT_FALSE(_petA->TestGetCombatMgr().IsInCombatWith(_petB));
    EXPECT_EQ(_petA->GetVictim(), nullptr);
    EXPECT_FALSE(_petB->IsInCombat());
    EXPECT_FALSE(_playerB->IsInCombat());

    EXPECT_TRUE(_petA->IsInCombat());
    EXPECT_TRUE(_petA->TestGetCombatMgr().IsInCombatWith(_creature));
    EXPECT_TRUE(_creature->TestGetThreatMgr().IsThreatenedBy(_petA));
    EXPECT_FLOAT_EQ(_creature->TestGetThreatMgr().GetThreat(_petA), 250.0f);
}

TEST_F(DuelEndCombatTest, DuelForfeit_InterruptsOpponentCastButKeepsPvECast)
{
    StartActiveDuel(_playerA, _playerB);
    ASSERT_TRUE(_playerA->GetCombatManager().SetInCombatWith(_playerB));
    _creature->TestGetThreatMgr().AddThreat(_playerA, 100.0f);

    _castTime.CastTime = 2000;
    _spellRange.RangeMax[0] = 40.0f;
    _spellRange.RangeMax[1] = 40.0f;

    _castSpellInfo = SpellInfoBuilder()
        .WithId(900101)
        .WithSchoolMask(SPELL_SCHOOL_MASK_FIRE)
        .WithDmgClass(SPELL_DAMAGE_CLASS_MAGIC)
        .WithEffect(0, SPELL_EFFECT_SCHOOL_DAMAGE)
        .BuildUnique();
    _castSpellInfo->AttributesEx2 |= SPELL_ATTR2_IGNORE_LINE_OF_SIGHT;
    _castSpellInfo->CastTimeEntry = &_castTime;
    _castSpellInfo->RangeEntry = &_spellRange;
    _castSpellInfo->Effects[0].TargetA = SpellImplicitTargetInfo(TARGET_UNIT_TARGET_ENEMY);
    _castSpellInfo->ExplicitTargetMask = TARGET_FLAG_UNIT_ENEMY;

    SpellCastTargets pveTargets;
    pveTargets.SetUnitTarget(_creature);
    auto* pveSpell = new Spell(_playerA, _castSpellInfo.get(), TRIGGERED_NONE);
    ASSERT_EQ(pveSpell->prepare(&pveTargets), SPELL_CAST_OK);
    ASSERT_EQ(_playerA->GetCurrentSpell(CURRENT_GENERIC_SPELL), pveSpell);
    ASSERT_EQ(pveSpell->getState(), SPELL_STATE_PREPARING);

    SpellCastTargets duelTargets;
    duelTargets.SetUnitTarget(_playerA);
    auto* duelSpell = new Spell(_playerB, _castSpellInfo.get(), TRIGGERED_NONE);
    ASSERT_EQ(duelSpell->prepare(&duelTargets), SPELL_CAST_OK);
    ASSERT_EQ(_playerB->GetCurrentSpell(CURRENT_GENERIC_SPELL), duelSpell);
    ASSERT_EQ(duelSpell->getState(), SPELL_STATE_PREPARING);

    SendDuelCancel(_playerA);

    EXPECT_EQ(_playerB->GetCurrentSpell(CURRENT_GENERIC_SPELL), nullptr);
    EXPECT_NE(_playerA->GetCurrentSpell(CURRENT_GENERIC_SPELL), nullptr);
}

TEST_F(DuelEndCombatTest, DuelForfeit_InterruptsOpponentAutoRepeatButKeepsPvEAutoRepeat)
{
    StartActiveDuel(_playerA, _playerB);
    ASSERT_TRUE(_playerA->GetCombatManager().SetInCombatWith(_playerB));
    _creature->TestGetThreatMgr().AddThreat(_playerA, 100.0f);

    _spellRange.RangeMax[0] = 40.0f;
    _spellRange.RangeMax[1] = 40.0f;

    _autoRepeatSpellInfo = SpellInfoBuilder()
        .WithId(900102)
        .WithSchoolMask(SPELL_SCHOOL_MASK_NORMAL)
        .WithDmgClass(SPELL_DAMAGE_CLASS_RANGED)
        .WithEffect(0, SPELL_EFFECT_SCHOOL_DAMAGE)
        .BuildUnique();
    _autoRepeatSpellInfo->AttributesEx2 |= SPELL_ATTR2_AUTO_REPEAT | SPELL_ATTR2_IGNORE_LINE_OF_SIGHT;
    _autoRepeatSpellInfo->RangeEntry = &_spellRange;
    _autoRepeatSpellInfo->Effects[0].TargetA = SpellImplicitTargetInfo(TARGET_UNIT_TARGET_ENEMY);
    _autoRepeatSpellInfo->ExplicitTargetMask = TARGET_FLAG_UNIT_ENEMY;

    SpellCastTargets pveTargets;
    pveTargets.SetUnitTarget(_creature);
    auto* pveAutoSpell = new Spell(_playerA, _autoRepeatSpellInfo.get(), TRIGGERED_NONE);
    ASSERT_EQ(pveAutoSpell->prepare(&pveTargets), SPELL_CAST_OK);
    ASSERT_EQ(_playerA->GetCurrentSpell(CURRENT_AUTOREPEAT_SPELL), pveAutoSpell);
    ASSERT_EQ(pveAutoSpell->getState(), SPELL_STATE_PREPARING);
    ASSERT_EQ(pveAutoSpell->GetCastTime(), 0);

    SpellCastTargets duelTargets;
    duelTargets.SetUnitTarget(_playerA);
    auto* duelAutoSpell = new Spell(_playerB, _autoRepeatSpellInfo.get(), TRIGGERED_NONE);
    ASSERT_EQ(duelAutoSpell->prepare(&duelTargets), SPELL_CAST_OK);
    ASSERT_EQ(_playerB->GetCurrentSpell(CURRENT_AUTOREPEAT_SPELL), duelAutoSpell);
    ASSERT_EQ(duelAutoSpell->getState(), SPELL_STATE_PREPARING);
    ASSERT_EQ(duelAutoSpell->GetCastTime(), 0);

    SendDuelCancel(_playerA);

    EXPECT_EQ(_playerB->GetCurrentSpell(CURRENT_AUTOREPEAT_SPELL), nullptr);
    EXPECT_EQ(_playerA->GetCurrentSpell(CURRENT_AUTOREPEAT_SPELL), pveAutoSpell);
}
