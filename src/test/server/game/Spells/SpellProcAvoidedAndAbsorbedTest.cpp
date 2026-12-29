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

// Game headers first: IntegrationTestFixture.h has using namespace testing, whose Field and Optional clash with them
#include "SpellAuraDefines.h"
#include "SpellAuras.h"
#include "SpellMgr.h"
#include "Unit.h"
#include "IntegrationTestFixture.h"
#include "ProcEventInfoHelper.h"
#include "SpellInfoTestHelper.h"
#include "gtest/gtest.h"
#include <memory>
#include <vector>

namespace
{
constexpr uint32 INITIAL_PROC_CHARGES = 5;

class SpellProcAvoidedAndAbsorbedTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        Attacker = CreateTestCreature(100, 99001, TEST_FACTION_HOSTILE_TO_MONSTERS);
        Defender = CreateTestCreature(101, 99002, TEST_FACTION_HOSTILE_TO_ALL);
    }

    void TearDown() override
    {
        if (Attacker)
            Attacker->RemoveAllAuras();

        if (Defender)
            Defender->RemoveAllAuras();

        IntegrationTestFixture::TearDown();

        for (uint32 spellId : _registeredProcIds)
            sSpellMgr->SetSpellProcEntryForTest(spellId, nullptr);

        _registeredProcIds.clear();

        for (uint32 spellId : _registeredSpellIds)
            sSpellMgr->SetSpellInfoForTest(spellId, nullptr);

        _registeredSpellIds.clear();
    }

    Aura* ApplyProcAura(Unit* unit, uint32 spellId, SpellProcEntry const& procEntry,
        AuraType auraType = SPELL_AURA_DUMMY)
    {
        SpellInfo* spellInfo = SpellInfoBuilder()
            .WithId(spellId)
            .WithProcFlags(procEntry.ProcFlags)
            .WithProcChance(static_cast<uint32>(procEntry.Chance))
            .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, auraType)
            .Build();

        sSpellMgr->SetSpellInfoForTest(spellId, spellInfo);
        _registeredSpellIds.push_back(spellId);

        sSpellMgr->SetSpellProcEntryForTest(spellId, &procEntry);
        _registeredProcIds.push_back(spellId);

        Aura* aura = unit->AddAura(spellInfo, 1, unit);
        EXPECT_NE(aura, nullptr);
        if (!aura)
            return nullptr;

        EXPECT_EQ(aura->GetCharges(), INITIAL_PROC_CHARGES);
        return aura;
    }

    static std::unique_ptr<SpellInfo> CreateMeleeAbility(uint32 spellId, SpellEffects effect)
    {
        return SpellInfoBuilder()
            .WithId(spellId)
            .WithDmgClass(SPELL_DAMAGE_CLASS_MELEE)
            .WithSchoolMask(SPELL_SCHOOL_MASK_NORMAL)
            .WithEffect(EFFECT_0, effect)
            .BuildUnique();
    }

    static std::unique_ptr<SpellInfo> CreateFrostSpell(uint32 spellId)
    {
        return SpellInfoBuilder()
            .WithId(spellId)
            .WithDmgClass(SPELL_DAMAGE_CLASS_MAGIC)
            .WithSchoolMask(SPELL_SCHOOL_MASK_FROST)
            .WithEffect(EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE)
            .BuildUnique();
    }

    TestCreature* Attacker = nullptr;
    TestCreature* Defender = nullptr;

private:
    std::vector<uint32> _registeredSpellIds;
    std::vector<uint32> _registeredProcIds;
};
} // namespace

TEST_F(SpellProcAvoidedAndAbsorbedTest, DodgedDamagingAbility_TriggersTakenDamageDodgeProc)
{
    SpellProcEntry procEntry = SpellProcEntryBuilder()
        .WithProcFlags(PROC_FLAG_TAKEN_SPELL_MELEE_DMG_CLASS)
        .WithSpellTypeMask(PROC_SPELL_TYPE_DAMAGE)
        .WithSpellPhaseMask(PROC_SPELL_PHASE_HIT)
        .WithHitMask(PROC_HIT_DODGE)
        .WithChance(100.0f)
        .WithCharges(INITIAL_PROC_CHARGES)
        .Build();

    Aura* defensiveAura = ApplyProcAura(Defender, 991001, procEntry);
    ASSERT_NE(defensiveAura, nullptr);

    auto ability = CreateMeleeAbility(14126, SPELL_EFFECT_SCHOOL_DAMAGE);
    SpellNonMeleeDamage damageLog(Attacker, Defender, ability.get(), SPELL_SCHOOL_MASK_NORMAL);
    DamageInfo dmgInfo(damageLog, NODAMAGE, BASE_ATTACK, SPELL_MISS_DODGE);

    Unit::ProcSkillsAndAuras(Attacker, Defender,
        PROC_FLAG_DONE_SPELL_MELEE_DMG_CLASS, PROC_FLAG_TAKEN_SPELL_MELEE_DMG_CLASS,
        dmgInfo.GetHitMask(), 0, BASE_ATTACK, ability.get(), nullptr, -1, nullptr, &dmgInfo);

    EXPECT_EQ(defensiveAura->GetCharges(), INITIAL_PROC_CHARGES - 1);
}

TEST_F(SpellProcAvoidedAndAbsorbedTest, ParriedNonDamagingAbility_TriggersTakenDamageParryProc)
{
    SpellProcEntry procEntry = SpellProcEntryBuilder()
        .WithProcFlags(PROC_FLAG_TAKEN_SPELL_MELEE_DMG_CLASS)
        .WithSpellTypeMask(PROC_SPELL_TYPE_DAMAGE)
        .WithSpellPhaseMask(PROC_SPELL_PHASE_HIT)
        .WithHitMask(PROC_HIT_PARRY)
        .WithChance(100.0f)
        .WithCharges(INITIAL_PROC_CHARGES)
        .Build();

    Aura* defensiveAura = ApplyProcAura(Defender, 991002, procEntry);
    ASSERT_NE(defensiveAura, nullptr);

    auto ability = CreateMeleeAbility(991102, SPELL_EFFECT_APPLY_AURA);
    SpellNonMeleeDamage damageLog(Attacker, Defender, ability.get(), SPELL_SCHOOL_MASK_NORMAL);
    DamageInfo dmgInfo(damageLog, NODAMAGE, BASE_ATTACK, SPELL_MISS_PARRY);

    Unit::ProcSkillsAndAuras(Attacker, Defender,
        PROC_FLAG_DONE_SPELL_MELEE_DMG_CLASS, PROC_FLAG_TAKEN_SPELL_MELEE_DMG_CLASS,
        dmgInfo.GetHitMask(), 0, BASE_ATTACK, ability.get(), nullptr, -1, nullptr, &dmgInfo);

    EXPECT_EQ(defensiveAura->GetCharges(), INITIAL_PROC_CHARGES - 1);
}

TEST_F(SpellProcAvoidedAndAbsorbedTest, FullyBlockedAbility_TriggersTakenDamageBlockProc)
{
    SpellProcEntry procEntry = SpellProcEntryBuilder()
        .WithProcFlags(PROC_FLAG_TAKEN_SPELL_MELEE_DMG_CLASS)
        .WithSpellTypeMask(PROC_SPELL_TYPE_DAMAGE)
        .WithSpellPhaseMask(PROC_SPELL_PHASE_HIT)
        .WithHitMask(PROC_HIT_BLOCK)
        .WithChance(100.0f)
        .WithCharges(INITIAL_PROC_CHARGES)
        .Build();

    Aura* defensiveAura = ApplyProcAura(Defender, 991003, procEntry);
    ASSERT_NE(defensiveAura, nullptr);

    auto ability = CreateMeleeAbility(14126, SPELL_EFFECT_SCHOOL_DAMAGE);
    SpellNonMeleeDamage damageLog(Attacker, Defender, ability.get(), SPELL_SCHOOL_MASK_NORMAL);
    damageLog.damage = 0;
    damageLog.blocked = 300;
    DamageInfo blockedInfo(damageLog, SPELL_DIRECT_DAMAGE, BASE_ATTACK, SPELL_MISS_BLOCK);

    Unit::ProcSkillsAndAuras(Attacker, Defender,
        PROC_FLAG_DONE_SPELL_MELEE_DMG_CLASS, PROC_FLAG_TAKEN_SPELL_MELEE_DMG_CLASS,
        blockedInfo.GetHitMask(), 0, BASE_ATTACK, ability.get(), nullptr, -1, nullptr, &blockedInfo);

    EXPECT_EQ(defensiveAura->GetCharges(), INITIAL_PROC_CHARGES - 1);
}

TEST_F(SpellProcAvoidedAndAbsorbedTest, FullyAbsorbedSpell_BlocksPrayerOfMending_KeepsGenericDefenderProc)
{
    Aura* prayerOfMendingAura = ApplyProcAura(Defender, 991011, SpellProcEntryBuilder()
        .WithProcFlags(PROC_FLAG_TAKEN_SPELL_MAGIC_DMG_CLASS_NEG)
        .WithSpellTypeMask(0)
        .WithSpellPhaseMask(PROC_SPELL_PHASE_HIT)
        .WithHitMask(0)
        .WithChance(100.0f)
        .WithCharges(INITIAL_PROC_CHARGES)
        .Build(), SPELL_AURA_RAID_PROC_FROM_CHARGE_WITH_VALUE);
    Aura* genericDefenderAura = ApplyProcAura(Defender, 991012, SpellProcEntryBuilder()
        .WithProcFlags(PROC_FLAG_TAKEN_SPELL_MAGIC_DMG_CLASS_NEG)
        .WithSpellTypeMask(PROC_SPELL_TYPE_DAMAGE)
        .WithSpellPhaseMask(PROC_SPELL_PHASE_HIT)
        .WithHitMask(0)
        .WithChance(100.0f)
        .WithCharges(INITIAL_PROC_CHARGES)
        .Build());

    ASSERT_NE(prayerOfMendingAura, nullptr);
    ASSERT_NE(genericDefenderAura, nullptr);

    auto frostbolt = CreateFrostSpell(42842);

    // Fully absorbed direct spell: Prayer of Mending does not proc, generic defender procs still do
    SpellNonMeleeDamage fullAbsorbLog(Attacker, Defender, frostbolt.get(), SPELL_SCHOOL_MASK_FROST);
    fullAbsorbLog.damage = 0;
    fullAbsorbLog.absorb = 500;
    fullAbsorbLog.HitInfo = SPELL_HIT_TYPE_CRIT;
    DamageInfo fullAbsorbInfo(fullAbsorbLog, SPELL_DIRECT_DAMAGE, BASE_ATTACK, SPELL_MISS_NONE);

    Unit::ProcSkillsAndAuras(Attacker, Defender,
        PROC_FLAG_DONE_SPELL_MAGIC_DMG_CLASS_NEG, PROC_FLAG_TAKEN_SPELL_MAGIC_DMG_CLASS_NEG,
        fullAbsorbInfo.GetHitMask(), 0, BASE_ATTACK, frostbolt.get(), nullptr, -1, nullptr, &fullAbsorbInfo);

    EXPECT_EQ(prayerOfMendingAura->GetCharges(), INITIAL_PROC_CHARGES);
    EXPECT_EQ(genericDefenderAura->GetCharges(), INITIAL_PROC_CHARGES - 1);

    // Partly absorbed direct spell: Prayer of Mending procs
    SpellNonMeleeDamage partialAbsorbLog(Attacker, Defender, frostbolt.get(), SPELL_SCHOOL_MASK_FROST);
    partialAbsorbLog.damage = 100;
    partialAbsorbLog.absorb = 400;
    DamageInfo partialAbsorbInfo(partialAbsorbLog, SPELL_DIRECT_DAMAGE, BASE_ATTACK, SPELL_MISS_NONE);

    Unit::ProcSkillsAndAuras(Attacker, Defender,
        PROC_FLAG_DONE_SPELL_MAGIC_DMG_CLASS_NEG, PROC_FLAG_TAKEN_SPELL_MAGIC_DMG_CLASS_NEG,
        partialAbsorbInfo.GetHitMask(), 100, BASE_ATTACK, frostbolt.get(), nullptr, -1, nullptr, &partialAbsorbInfo);

    EXPECT_EQ(prayerOfMendingAura->GetCharges(), INITIAL_PROC_CHARGES - 1);

    // Spell hitting without damage and without absorb behaves as before
    SpellNonMeleeDamage noDamageLog(Attacker, Defender, frostbolt.get(), SPELL_SCHOOL_MASK_NORMAL);
    DamageInfo noDamageInfo(noDamageLog, NODAMAGE, BASE_ATTACK, SPELL_MISS_NONE);

    Unit::ProcSkillsAndAuras(Attacker, Defender,
        PROC_FLAG_DONE_SPELL_MAGIC_DMG_CLASS_NEG, PROC_FLAG_TAKEN_SPELL_MAGIC_DMG_CLASS_NEG,
        noDamageInfo.GetHitMask(), 0, BASE_ATTACK, frostbolt.get(), nullptr, -1, nullptr, &noDamageInfo);

    EXPECT_EQ(prayerOfMendingAura->GetCharges(), INITIAL_PROC_CHARGES - 2);

    // Event without DamageInfo behaves as before
    Unit::ProcSkillsAndAuras(Attacker, Defender,
        PROC_FLAG_DONE_SPELL_MAGIC_DMG_CLASS_NEG, PROC_FLAG_TAKEN_SPELL_MAGIC_DMG_CLASS_NEG,
        PROC_HIT_NORMAL, 0, BASE_ATTACK, frostbolt.get(), nullptr, -1, nullptr, nullptr);

    EXPECT_EQ(prayerOfMendingAura->GetCharges(), INITIAL_PROC_CHARGES - 3);
}

TEST_F(SpellProcAvoidedAndAbsorbedTest, FullyAbsorbedWhiteCrit_TriggersAttackerCritProc_BlocksDefenderDefaultProc)
{
    Aura* doneMeleeCritAura = ApplyProcAura(Attacker, 991020, SpellProcEntryBuilder()
        .WithProcFlags(PROC_FLAG_DONE_MELEE_AUTO_ATTACK)
        .WithHitMask(PROC_HIT_CRITICAL)
        .WithChance(100.0f)
        .WithCharges(INITIAL_PROC_CHARGES)
        .Build());
    Aura* takenMeleeDefaultAura = ApplyProcAura(Defender, 991021, SpellProcEntryBuilder()
        .WithProcFlags(PROC_FLAG_TAKEN_MELEE_AUTO_ATTACK)
        .WithHitMask(0)
        .WithChance(100.0f)
        .WithCharges(INITIAL_PROC_CHARGES)
        .Build());
    Aura* takenMeleeAbsorbAura = ApplyProcAura(Defender, 991022, SpellProcEntryBuilder()
        .WithProcFlags(PROC_FLAG_TAKEN_MELEE_AUTO_ATTACK)
        .WithHitMask(PROC_HIT_ABSORB)
        .WithChance(100.0f)
        .WithCharges(INITIAL_PROC_CHARGES)
        .Build());

    ASSERT_NE(doneMeleeCritAura, nullptr);
    ASSERT_NE(takenMeleeDefaultAura, nullptr);
    ASSERT_NE(takenMeleeAbsorbAura, nullptr);

    CalcDamageInfo calcInfo{};
    calcInfo.attacker = Attacker;
    calcInfo.target = Defender;
    calcInfo.HitInfo = HITINFO_CRITICALHIT | HITINFO_FULL_ABSORB;
    calcInfo.TargetState = VICTIMSTATE_HIT;
    calcInfo.hitOutCome = MELEE_HIT_CRIT;
    calcInfo.damages[0].damageSchoolMask = SPELL_SCHOOL_MASK_NORMAL;
    calcInfo.damages[0].damage = 0;
    calcInfo.damages[0].absorb = 500;
    calcInfo.procAttacker = PROC_FLAG_DONE_MELEE_AUTO_ATTACK;
    calcInfo.procVictim = PROC_FLAG_TAKEN_MELEE_AUTO_ATTACK;

    DamageInfo fullAbsorbWhiteCrit(calcInfo);
    Unit::ProcSkillsAndAuras(Attacker, Defender,
        calcInfo.procAttacker, calcInfo.procVictim,
        fullAbsorbWhiteCrit.GetHitMask(), fullAbsorbWhiteCrit.GetDamage(),
        BASE_ATTACK, nullptr, nullptr, -1, nullptr, &fullAbsorbWhiteCrit);

    EXPECT_EQ(doneMeleeCritAura->GetCharges(), INITIAL_PROC_CHARGES - 1);
    EXPECT_EQ(takenMeleeDefaultAura->GetCharges(), INITIAL_PROC_CHARGES);
    EXPECT_EQ(takenMeleeAbsorbAura->GetCharges(), INITIAL_PROC_CHARGES - 1);
}
