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
#include "DBCStores.h"
#include "IntegrationTestFixture.h"
#include "MovementGenerator.h"
#include "ObjectAccessor.h"
#include "Opcodes.h"
#include "ScriptDefines/ServerScript.h"
#include "Spell.h"
#include "SpellAuras.h"
#include "SpellInfoTestHelper.h"
#include "ThreatManager.h"
#include "WorldConfig.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include <algorithm>
#include <gtest/gtest.h>
#include <memory>
#include <utility>
#include <vector>

namespace
{
constexpr uint32 TEST_AREA_NO_DUELS = 90140;

// Collects who gets SMSG_CANCEL_COMBAT and SMSG_SPELL_GO (the test sessions have no socket)
class DuelPacketCapture : public ServerScript
{
public:
    DuelPacketCapture() : ServerScript("DuelPacketCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (Capturing && (packet.GetOpcode() == SMSG_CANCEL_COMBAT || packet.GetOpcode() == SMSG_SPELL_GO))
            Sent.emplace_back(session, packet.GetOpcode());
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new DuelPacketCapture();
    }

    static bool HasSent(Player const* player, uint16 opcode)
    {
        return std::ranges::find(Sent, std::make_pair(player->GetSession(), opcode)) != Sent.end();
    }

    inline static DuelPacketCapture* Instance = nullptr;
    inline static bool Capturing = false;
    inline static std::vector<std::pair<WorldSession*, uint16>> Sent;
};

// Adds targets to a spell before its cast
struct SpellTargetAccess : Spell
{
    static void Add(Spell* spell, Unit* target)
    {
        (spell->*&SpellTargetAccess::AddUnitTarget)(target, 0x1, true, true);
    }
};

class DuelEndCombatTest : public IntegrationTestFixture
{
protected:
    static constexpr uint32 PlayerMaxHealth = 10000;

    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        DuelPacketCapture::EnsureRegistered();
        DuelPacketCapture::Sent.clear();
        DuelPacketCapture::Capturing = true;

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
        DuelPacketCapture::Capturing = false;
        for (Unit* unit : std::initializer_list<Unit*>{ _playerA, _playerB, _playerC, _creature, _petA, _petB })
            unit->RemoveAllAuras();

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

    // The way a duel ends when a duelist stays too far away from the flag
    void Flee(TestPlayer* player)
    {
        player->DuelComplete(DUEL_FLED);
    }

    // A debuff without a duration limit
    SpellInfo const* GetDebuff()
    {
        DebuffDuration.Duration[0] = DebuffDuration.Duration[1] = DebuffDuration.Duration[2] = -1;
        DebuffInfo = SpellInfoBuilder()
            .WithId(900103)
            .WithSchoolMask(SPELL_SCHOOL_MASK_NATURE)
            .WithEffect(0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_DUMMY)
            .BuildUnique();
        DebuffInfo->DurationEntry = &DebuffDuration;
        DebuffInfo->AttributesCu |= SPELL_ATTR0_CU_NEGATIVE;
        return DebuffInfo.get();
    }

    // A damage shield, each one with its own spell
    void AddDamageShield(Unit* unit, uint32 spellId, int32 damage)
    {
        DebuffDuration.Duration[0] = DebuffDuration.Duration[1] = DebuffDuration.Duration[2] = -1;
        std::unique_ptr<SpellInfo>& info = ShieldInfos.emplace_back(SpellInfoBuilder()
            .WithId(spellId)
            .WithSchoolMask(SPELL_SCHOOL_MASK_NATURE)
            .WithDmgClass(SPELL_DAMAGE_CLASS_MAGIC)
            .WithEffect(0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_DAMAGE_SHIELD)
            .WithEffectBasePoints(0, damage)
            .BuildUnique());
        info->DurationEntry = &DebuffDuration;
        info->AttributesEx3 |= SPELL_ATTR3_ALWAYS_HIT;
        ASSERT_NE(unit->AddAura(info.get(), 0x1, unit), nullptr);
    }

    // Launches a triggered missile, like each shot of Auto Shot or Arcane Missiles
    void LaunchMissile(Unit* caster, Unit* target)
    {
        CastDamageSpell(caster, target, 20.0f);
    }

    // Without speed the spell hits at once, first the target, then the others
    void CastDamageSpell(Unit* caster, Unit* target, float speed, std::vector<Unit*> const& others = {},
        uint32 customAttributes = 0)
    {
        _spellRange.RangeMax[0] = _spellRange.RangeMax[1] = 40.0f;
        _castSpellInfo = SpellInfoBuilder()
            .WithId(900104)
            .WithSchoolMask(SPELL_SCHOOL_MASK_ARCANE)
            .WithEffect(0, SPELL_EFFECT_SCHOOL_DAMAGE)
            .WithEffectBasePoints(0, 100)
            .BuildUnique();
        _castSpellInfo->AttributesEx2 |= SPELL_ATTR2_IGNORE_LINE_OF_SIGHT;
        _castSpellInfo->AttributesEx3 |= SPELL_ATTR3_ALWAYS_HIT;
        _castSpellInfo->AttributesCu |= SPELL_ATTR0_CU_NEGATIVE | customAttributes;
        _castSpellInfo->CastTimeEntry = &_castTime;
        _castSpellInfo->RangeEntry = &_spellRange;
        _castSpellInfo->Speed = speed;
        _castSpellInfo->Effects[0].TargetA = SpellImplicitTargetInfo(TARGET_UNIT_TARGET_ENEMY);
        _castSpellInfo->ExplicitTargetMask = TARGET_FLAG_UNIT_ENEMY;

        SpellCastTargets targets;
        targets.SetUnitTarget(target);
        auto* spell = new Spell(caster, _castSpellInfo.get(), TRIGGERED_FULL_MASK);
        if (!others.empty())
            SpellTargetAccess::Add(spell, target);
        for (Unit* other : others)
            SpellTargetAccess::Add(spell, other);
        ASSERT_EQ(spell->prepare(&targets), SPELL_CAST_OK);
    }

    static void LandMissile(Unit* caster)
    {
        caster->m_Events.Update(1);
        caster->m_Events.Update(2000);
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
    SpellDurationEntry DebuffDuration{};
    std::unique_ptr<SpellInfo> DebuffInfo;
    std::vector<std::unique_ptr<SpellInfo>> ShieldInfos;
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

TEST_F(DuelEndCombatTest, DuelFled_EndsDuelCombatOnly)
{
    StartActiveDuel(_playerA, _playerB);
    ASSERT_TRUE(_playerA->GetCombatManager().SetInCombatWith(_playerB));
    ASSERT_TRUE(_petA->TestGetCombatMgr().SetInCombatWith(_playerB));
    ASSERT_TRUE(_petA->Attack(_playerB, true));
    ASSERT_TRUE(_playerB->Attack(_playerA, true));
    _creature->TestGetThreatMgr().AddThreat(_playerA, 100.0f);
    ASSERT_TRUE(_playerA->Attack(_creature, true));

    Flee(_playerA);

    EXPECT_EQ(_playerB->GetVictim(), nullptr);
    EXPECT_TRUE(DuelPacketCapture::HasSent(_playerB, SMSG_CANCEL_COMBAT));
    EXPECT_EQ(_petA->GetVictim(), nullptr);
    EXPECT_FALSE(_petA->IsInCombat());
    EXPECT_FALSE(_playerB->IsInCombat());

    EXPECT_EQ(_playerA->GetVictim(), _creature);
    EXPECT_TRUE(_playerA->GetCombatManager().IsInCombatWith(_creature));
}

TEST_F(DuelEndCombatTest, DuelEnd_RemovesDebuffsOfAndOnPets)
{
    StartActiveDuel(_playerA, _playerB);
    SpellInfo const* debuff = GetDebuff();
    ASSERT_NE(_petA->AddAura(debuff, 0x1, _playerB), nullptr);
    ASSERT_NE(_playerB->AddAura(debuff, 0x1, _petA), nullptr);
    ASSERT_NE(_petA->AddAura(debuff, 0x1, _petB), nullptr);
    ASSERT_NE(_creature->AddAura(debuff, 0x1, _petB), nullptr);

    SendDuelCancel(_playerA);

    EXPECT_FALSE(_playerB->HasAura(debuff->Id));
    EXPECT_FALSE(_petA->HasAura(debuff->Id));
    EXPECT_FALSE(_petB->HasAura(debuff->Id, _petA->GetGUID()));
    EXPECT_TRUE(_petB->HasAura(debuff->Id, _creature->GetGUID()));
}

TEST_F(DuelEndCombatTest, DeclinedDuel_KeepsDebuffs)
{
    SpellInfo const* debuff = GetDebuff();
    ASSERT_NE(_playerA->AddAura(debuff, 0x1, _playerB), nullptr);
    _playerA->duel = std::make_unique<DuelInfo>(_playerB, _playerA, false);
    _playerB->duel = std::make_unique<DuelInfo>(_playerA, _playerA, false);

    SendDuelCancel(_playerB);

    EXPECT_EQ(_playerB->duel, nullptr);
    EXPECT_TRUE(_playerB->HasAura(debuff->Id));
}

TEST_F(DuelEndCombatTest, DuelEnd_MissileInFlightDoesNotHitPlayer)
{
    StartActiveDuel(_playerA, _playerB);
    LaunchMissile(_playerB, _playerA);

    SendDuelCancel(_playerA);
    LandMissile(_playerB);

    EXPECT_EQ(_playerA->GetHealth(), PlayerMaxHealth);
    EXPECT_FALSE(_playerA->IsInCombat());
}

TEST_F(DuelEndCombatTest, DuelEnd_MissileInFlightDoesNotHitPet)
{
    StartActiveDuel(_playerA, _playerB);
    uint32 const health = _petA->GetHealth();
    LaunchMissile(_playerB, _petA);

    SendDuelCancel(_playerA);
    LandMissile(_playerB);

    EXPECT_EQ(_petA->GetHealth(), health);
}

TEST_F(DuelEndCombatTest, DuelEnd_DamageShieldStopsWithTheDuel)
{
    StartActiveDuel(_playerA, _playerB);
    AddDamageShield(_playerA, 900105, 100);
    _playerB->SetHealth(50);

    CalcDamageInfo hit{};
    hit.attacker = _playerB;
    hit.target = _playerA;
    hit.damages[0].damageSchoolMask = SPELL_SCHOOL_MASK_NORMAL;
    hit.damages[0].damage = PlayerMaxHealth;
    hit.attackType = BASE_ATTACK;
    hit.TargetState = VICTIMSTATE_HIT;
    hit.hitOutCome = MELEE_HIT_NORMAL;
    _playerB->DealMeleeDamage(&hit, false);

    EXPECT_EQ(_playerA->duel, nullptr);
    EXPECT_EQ(_playerA->GetHealth(), 1u);
    EXPECT_EQ(_playerB->GetHealth(), 50u);
}

TEST_F(DuelEndCombatTest, DuelEnd_SecondDamageShieldStopsWithTheDuel)
{
    StartActiveDuel(_playerA, _playerB);
    AddDamageShield(_playerA, 900105, 100);
    AddDamageShield(_playerA, 900106, 100);
    _playerB->SetHealth(50);

    _playerB->DealDamageShieldDamage(_playerA);

    EXPECT_EQ(_playerB->duel, nullptr);
    EXPECT_TRUE(_playerB->IsAlive());
    EXPECT_EQ(_playerB->GetHealth(), 1u);
}

TEST_F(DuelEndCombatTest, DuelEnd_MeleeSpellStopsWithTheDuel)
{
    StartActiveDuel(_playerA, _playerB);
    AddDamageShield(_playerA, 900105, 100);
    _playerA->SetHealth(50);
    _playerB->SetHealth(50);

    _castSpellInfo = SpellInfoBuilder()
        .WithId(900107)
        .WithSchoolMask(SPELL_SCHOOL_MASK_NORMAL)
        .WithDmgClass(SPELL_DAMAGE_CLASS_MELEE)
        .WithEffect(0, SPELL_EFFECT_SCHOOL_DAMAGE)
        .BuildUnique();
    Unit::DealDamage(_playerB, _playerA, 100, nullptr, SPELL_DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL,
        _castSpellInfo.get(), false);

    EXPECT_EQ(_playerB->duel, nullptr);
    EXPECT_EQ(_playerB->GetHealth(), 1u);
    EXPECT_TRUE(_playerA->IsAlive());
    EXPECT_EQ(_playerA->GetHealth(), 50u);
}

// The pet that cast the debuff can be gone before the duel ends
TEST_F(DuelEndCombatTest, DuelEnd_RemovesDebuffsOfDespawnedPets)
{
    StartActiveDuel(_playerA, _playerB);
    SpellInfo const* debuff = GetDebuff();
    ASSERT_NE(_petB->AddAura(debuff, 0x1, _playerA), nullptr);
    GetTestMap()->GetObjectsStore().Remove<Creature>(_petB->GetGUID());

    SendDuelCancel(_playerA);

    EXPECT_FALSE(_playerA->HasAura(debuff->Id));
    GetTestMap()->GetObjectsStore().Insert<Creature>(_petB->GetGUID(), _petB);
}

// Players of the two factions stay hostile to each other after their duel
TEST_F(DuelEndCombatTest, DuelEnd_LastSpellBetweenEnemiesStartsNoCombat)
{
    _playerA->SetFaction(TEST_FACTION_HOSTILE_TO_ALL);
    StartActiveDuel(_playerA, _playerB);
    ASSERT_FALSE(_playerB->IsFriendlyTo(_playerA));
    _playerA->SetHealth(50);
    LaunchMissile(_playerB, _playerA);

    LandMissile(_playerB);

    EXPECT_EQ(_playerA->duel, nullptr);
    EXPECT_EQ(_playerA->GetHealth(), 1u);
    EXPECT_FALSE(_playerA->IsInCombat());
    EXPECT_FALSE(_playerB->IsInCombat());
    EXPECT_FALSE(_playerB->IsPvP());
}

// A weapon proc is cast after the damage of the hit
TEST_F(DuelEndCombatTest, DuelEnd_ProcOfTheDecidingHitDoesNotKillAnEnemy)
{
    _playerA->SetFaction(TEST_FACTION_HOSTILE_TO_ALL);
    _playerA->SetPvP(true);
    StartActiveDuel(_playerA, _playerB);

    Unit::DealDamage(_playerB, _playerA, PlayerMaxHealth, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr,
        false);
    ASSERT_EQ(_playerA->duel, nullptr);
    CastDamageSpell(_playerB, _playerA, 0.0f);

    ASSERT_TRUE(_playerB->CanFightPlayerUnit(_playerA));
    EXPECT_TRUE(_playerA->IsAlive());
    EXPECT_EQ(_playerA->GetHealth(), 1u);
}

// The next update forgets the duel, a proc that waited for its spell batch would land after that
TEST_F(DuelEndCombatTest, DuelEnd_BatchedProcOfTheDecidingHitDoesNotKillAnEnemy)
{
    ON_CALL(*GetWorldMock(), getBoolConfig(CONFIG_SPELL_BATCHING_ENABLED)).WillByDefault(Return(true));
    ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_SPELL_BATCHING_WINDOW)).WillByDefault(Return(400));
    _playerA->SetFaction(TEST_FACTION_HOSTILE_TO_ALL);
    _playerA->SetPvP(true);
    StartActiveDuel(_playerA, _playerB);

    Unit::DealDamage(_playerB, _playerA, PlayerMaxHealth, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr,
        false);
    ASSERT_EQ(_playerA->duel, nullptr);
    CastDamageSpell(_playerB, _playerA, 0.0f, {}, SPELL_ATTR0_CU_DIRECT_DAMAGE);
    _playerB->SetEndedDuelOpponent(ObjectGuid::Empty);
    LandMissile(_playerB);

    ASSERT_TRUE(_playerB->CanFightPlayerUnit(_playerA));
    EXPECT_TRUE(_playerA->IsAlive());
    EXPECT_EQ(_playerA->GetHealth(), 1u);
}

TEST_F(DuelEndCombatTest, DuelEnd_WaitingSpellDoesNotHitAnEnemy)
{
    ON_CALL(*GetWorldMock(), getBoolConfig(CONFIG_SPELL_BATCHING_ENABLED)).WillByDefault(Return(true));
    ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_SPELL_BATCHING_WINDOW)).WillByDefault(Return(400));
    _playerA->SetFaction(TEST_FACTION_HOSTILE_TO_ALL);
    _playerA->SetPvP(true);
    StartActiveDuel(_playerA, _playerB);

    CastDamageSpell(_playerB, _playerA, 0.0f, {}, SPELL_ATTR0_CU_DIRECT_DAMAGE);
    Unit::DealDamage(_playerB, _playerA, PlayerMaxHealth, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr,
        false);
    ASSERT_EQ(_playerA->duel, nullptr);
    _playerB->SetEndedDuelOpponent(ObjectGuid::Empty);
    LandMissile(_playerB);

    EXPECT_TRUE(_playerB->CanFightPlayerUnit(_playerA));
    EXPECT_TRUE(_playerA->IsAlive());
    EXPECT_EQ(_playerA->GetHealth(), 1u);
}

TEST_F(DuelEndCombatTest, DuelEnd_WaitingDispelDoesNotHitAnEnemy)
{
    ON_CALL(*GetWorldMock(), getBoolConfig(CONFIG_SPELL_BATCHING_ENABLED)).WillByDefault(Return(true));
    ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_SPELL_BATCHING_WINDOW)).WillByDefault(Return(400));
    _playerA->SetFaction(TEST_FACTION_HOSTILE_TO_ALL);
    _playerA->SetPvP(true);
    DebuffDuration.Duration[0] = DebuffDuration.Duration[1] = DebuffDuration.Duration[2] = -1;
    DebuffInfo = SpellInfoBuilder().WithId(900105)
        .WithEffect(0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_DUMMY).BuildUnique();
    DebuffInfo->Dispel = DISPEL_MAGIC;
    DebuffInfo->DurationEntry = &DebuffDuration;
    ASSERT_NE(_playerA->AddAura(DebuffInfo.get(), 0x1, _playerA), nullptr);
    StartActiveDuel(_playerA, _playerB);

    _spellRange.RangeMax[0] = _spellRange.RangeMax[1] = 40.0f;
    _castSpellInfo = SpellInfoBuilder().WithId(900106).WithEffect(0, SPELL_EFFECT_DISPEL)
        .WithEffectBasePoints(0, 1).WithEffectMiscValue(0, DISPEL_MAGIC)
        .WithEffectImplicitTargets(0, TARGET_UNIT_TARGET_ANY).BuildUnique();
    _castSpellInfo->AttributesEx2 |= SPELL_ATTR2_IGNORE_LINE_OF_SIGHT;
    _castSpellInfo->AttributesEx3 |= SPELL_ATTR3_ALWAYS_HIT;
    _castSpellInfo->CastTimeEntry = &_castTime;
    _castSpellInfo->RangeEntry = &_spellRange;
    _castSpellInfo->ExplicitTargetMask = TARGET_FLAG_UNIT;
    SpellCastTargets targets;
    targets.SetUnitTarget(_playerA);
    ASSERT_EQ((new Spell(_playerB, _castSpellInfo.get(), TRIGGERED_NONE))->prepare(&targets), SPELL_CAST_OK);
    _playerA->DuelComplete(DUEL_FLED);
    ASSERT_EQ(_playerA->duel, nullptr);
    LandMissile(_playerB);

    EXPECT_TRUE(_playerB->CanFightPlayerUnit(_playerA));
    EXPECT_TRUE(_playerA->HasAura(900105));
}

// An area spell can hit the opponent first and then the pet
TEST_F(DuelEndCombatTest, DuelEnd_AreaSpellDoesNotHitNextTarget)
{
    StartActiveDuel(_playerA, _playerB);
    _playerA->SetHealth(50);
    uint32 const petHealth = _petA->GetHealth();

    CastDamageSpell(_playerB, _playerA, 0.0f, { _petA });

    EXPECT_EQ(_playerA->duel, nullptr);
    EXPECT_EQ(_playerA->GetHealth(), 1u);
    EXPECT_EQ(_petA->GetHealth(), petHealth);
}

TEST_F(DuelEndCombatTest, DuelInNoDuelAreaFailsBeforeTheCast)
{
    auto* area = new AreaTableEntry{};
    area->ID = TEST_AREA_NO_DUELS;
    sAreaTableStore.SetEntry(TEST_AREA_NO_DUELS, area);

    _spellRange.RangeMax[0] = _spellRange.RangeMax[1] = 40.0f;
    _castSpellInfo = SpellInfoBuilder()
        .WithId(900108)
        .WithEffect(0, SPELL_EFFECT_DUEL)
        .BuildUnique();
    _castSpellInfo->AttributesEx2 |= SPELL_ATTR2_IGNORE_LINE_OF_SIGHT;
    _castSpellInfo->CastTimeEntry = &_castTime;
    _castSpellInfo->RangeEntry = &_spellRange;
    _castSpellInfo->Effects[0].TargetA = SpellImplicitTargetInfo(TARGET_UNIT_TARGET_ANY);
    _castSpellInfo->ExplicitTargetMask = TARGET_FLAG_UNIT;

    // Either player can be the one in the area
    for (TestPlayer* player : { _playerA, _playerB })
    {
        SCOPED_TRACE(player->GetName());
        player->SetZoneAndAreaForTest(TEST_AREA_NO_DUELS, TEST_AREA_NO_DUELS);

        SpellCastTargets targets;
        targets.SetUnitTarget(_playerB);
        auto* spell = new Spell(_playerA, _castSpellInfo.get(), TRIGGERED_NONE);
        EXPECT_EQ(spell->prepare(&targets), SPELL_FAILED_NO_DUELING);
        EXPECT_FALSE(DuelPacketCapture::HasSent(_playerA, SMSG_SPELL_GO));
        EXPECT_EQ(_playerA->duel, nullptr);

        player->SetZoneAndAreaForTest(0, 0);
    }

    sAreaTableStore.SetEntry(TEST_AREA_NO_DUELS, nullptr);
}
