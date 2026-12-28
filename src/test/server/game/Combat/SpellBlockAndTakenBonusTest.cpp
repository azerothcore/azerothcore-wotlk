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

#include "SharedDefines.h"
#include "SpellAuras.h"
#include "SpellInfoTestHelper.h"
#include "SpellMgr.h"
#include "UpdateFields.h"
#include "IntegrationTestFixture.h"
#include "gtest/gtest.h"
#include <cmath>
#include <memory>
#include <utility>
#include <vector>

namespace
{
class SpellBlockAndTakenBonusTest : public IntegrationTestFixture
{
protected:
    static constexpr uint32 SpellSacredShieldProc = 58597;
    static constexpr uint32 SpellTestMaxRankHeal = 900101;
    static constexpr int32 BlockTrials = 200;

    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        _permanentDuration.Duration[0] = -1;
        _permanentDuration.Duration[1] = -1;
        _permanentDuration.Duration[2] = -1;

        DotDuration.Duration[0] = 15000;
        DotDuration.Duration[1] = 15000;
        DotDuration.Duration[2] = 15000;

        Cast1500.CastTime = 1500;
        Cast1500.MinCastTime = 1500;

        Cast3500.CastTime = 3500;
        Cast3500.MinCastTime = 3500;

        _meleeSpell = SpellInfoBuilder()
            .WithId(900100)
            .WithSchoolMask(SPELL_SCHOOL_MASK_NORMAL)
            .WithDmgClass(SPELL_DAMAGE_CLASS_MELEE)
            .WithEffect(0, SPELL_EFFECT_SCHOOL_DAMAGE)
            .BuildUnique();

        _completelyBlockedSpell = SpellInfoBuilder()
            .WithId(900110)
            .WithAttributesEx3(SPELL_ATTR3_COMPLETELY_BLOCKED)
            .WithSchoolMask(SPELL_SCHOOL_MASK_FROST)
            .WithDmgClass(SPELL_DAMAGE_CLASS_MELEE)
            .WithEffect(0, SPELL_EFFECT_SCHOOL_DAMAGE)
            .BuildUnique();
    }

    void TearDown() override
    {
        for (Unit* unit : _auraHolders)
            unit->RemoveAllAuras();

        _auraHolders.clear();
        _auraSpells.clear();

        for (uint32 spellId : _registeredSpells)
            sSpellMgr->SetSpellInfoForTest(spellId, nullptr);

        _registeredSpells.clear();
        IntegrationTestFixture::TearDown();
    }

    void TrackAuraHolder(Unit* unit)
    {
        _auraHolders.push_back(unit);
    }

    SpellInfo* RegisterSpell(uint32 spellId, std::unique_ptr<SpellInfo> spell)
    {
        SpellInfo* raw = spell.release();
        sSpellMgr->SetSpellInfoForTest(spellId, raw);
        _registeredSpells.push_back(spellId);
        return raw;
    }

    // The auras need their spell until they are removed in TearDown
    SpellInfo* KeepAuraSpell(std::unique_ptr<SpellInfo> spell)
    {
        spell->DurationEntry = &_permanentDuration;
        _auraSpells.push_back(std::move(spell));
        return _auraSpells.back().get();
    }

    int32 CountBlocks(Unit* attacker, Unit* victim) const
    {
        attacker->Relocate(0.0f, 0.0f, 0.0f, 0.0f);
        victim->Relocate(1.0f, 0.0f, 0.0f, float(M_PI));

        int32 blocks = 0;
        for (int32 i = 0; i < BlockTrials; ++i)
        {
            if (attacker->isSpellBlocked(victim, _meleeSpell.get(), BASE_ATTACK))
                ++blocks;
        }

        return blocks;
    }

    int32 CountCompleteBlocks(Unit* attacker, Unit* victim) const
    {
        attacker->Relocate(0.0f, 0.0f, 0.0f, 0.0f);
        victim->Relocate(1.0f, 0.0f, 0.0f, float(M_PI));

        int32 blocks = 0;
        for (int32 i = 0; i < BlockTrials; ++i)
        {
            if (attacker->MeleeSpellHitResult(victim, _completelyBlockedSpell.get()) == SPELL_MISS_BLOCK)
                ++blocks;
        }

        return blocks;
    }

    SpellDurationEntry DotDuration{};
    SpellCastTimesEntry Cast1500{};
    SpellCastTimesEntry Cast3500{};

private:
    SpellDurationEntry _permanentDuration{};
    std::unique_ptr<SpellInfo> _meleeSpell;
    std::unique_ptr<SpellInfo> _completelyBlockedSpell;
    std::vector<std::unique_ptr<SpellInfo>> _auraSpells;
    std::vector<uint32> _registeredSpells;
    std::vector<Unit*> _auraHolders;
};
}

// cppcheck-suppress syntaxError
TEST_F(SpellBlockAndTakenBonusTest, LowLevelCreatureDoesNotBlockHighLevelMeleeSpell)
{
    TestCreature* attacker = CreateTestCreature(1, 12345, TEST_FACTION_HOSTILE_TO_MONSTERS);
    TestCreature* victim = CreateTestCreature(2, 12346, TEST_FACTION_HOSTILE_TO_ALL);
    attacker->SetLevel(80);
    victim->SetLevel(10);

    EXPECT_EQ(CountBlocks(attacker, victim), 0);
}

TEST_F(SpellBlockAndTakenBonusTest, HigherLevelCreatureBlocksMoreAgainstLowerLevelMeleeSpell)
{
    TestCreature* attacker = CreateTestCreature(1, 12345, TEST_FACTION_HOSTILE_TO_MONSTERS);
    TestCreature* victim = CreateTestCreature(2, 12346, TEST_FACTION_HOSTILE_TO_ALL);
    attacker->SetLevel(50);
    victim->SetLevel(80);

    EXPECT_GT(CountBlocks(attacker, victim), 0);
}

TEST_F(SpellBlockAndTakenBonusTest, ShieldlessPlayerDoesNotBlockMeleeSpell)
{
    TestCreature* highAttacker = CreateTestCreature(1, 12345, TEST_FACTION_HOSTILE_TO_ALL);
    TestCreature* lowAttacker = CreateTestCreature(2, 12346, TEST_FACTION_HOSTILE_TO_ALL);
    TestPlayer* lowVictim = CreateTestPlayer(10, "LowVictim");
    TestPlayer* highVictim = CreateTestPlayer(11, "HighVictim");
    highAttacker->SetLevel(80);
    lowAttacker->SetLevel(10);
    lowVictim->SetLevel(10);
    highVictim->SetLevel(80);

    ASSERT_FLOAT_EQ(lowVictim->GetUnitBlockChance(), 0.0f);
    ASSERT_FLOAT_EQ(highVictim->GetUnitBlockChance(), 0.0f);

    EXPECT_EQ(CountBlocks(highAttacker, lowVictim), 0);
    EXPECT_EQ(CountBlocks(lowAttacker, highVictim), 0);
}

TEST_F(SpellBlockAndTakenBonusTest, ShieldlessPlayerDoesNotCompletelyBlockMeleeSpell)
{
    TestCreature* attacker = CreateTestCreature(1, 12345, TEST_FACTION_HOSTILE_TO_ALL);
    TestPlayer* victim = CreateTestPlayer(10, "Victim");
    attacker->SetLevel(40);
    victim->SetLevel(80);
    // The miss chance is calculated by class
    victim->SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_PRIEST);
    ASSERT_FLOAT_EQ(victim->GetUnitBlockChance(), 0.0f);

    EXPECT_EQ(CountCompleteBlocks(attacker, victim), 0);
}

TEST_F(SpellBlockAndTakenBonusTest, SacredShieldIncreasesFlashOfLightCritOnlyForCastingPaladin)
{
    TestPlayer* paladin = CreateTestPlayer(1, "Paladin");
    TestPlayer* otherPaladin = CreateTestPlayer(2, "OtherPaladin");
    TestPlayer* ally = CreateTestPlayer(3, "Ally");
    paladin->SetLevel(80);
    otherPaladin->SetLevel(80);
    ally->SetLevel(80);
    TrackAuraHolder(ally);
    TrackAuraHolder(paladin);

    auto flashOfLight = SpellInfoBuilder()
        .WithId(48785)
        .WithSpellFamilyName(SPELLFAMILY_PALADIN)
        .WithSpellFamilyFlags(0x40000000)
        .WithSchoolMask(SPELL_SCHOOL_MASK_HOLY)
        .WithDmgClass(SPELL_DAMAGE_CLASS_MAGIC)
        .WithEffect(0, SPELL_EFFECT_HEAL)
        .BuildUnique();
    flashOfLight->SetCritCapable(true);

    SpellInfo* sacredShieldProc = KeepAuraSpell(SpellInfoBuilder()
        .WithId(SpellSacredShieldProc)
        .WithSpellFamilyName(SPELLFAMILY_PALADIN)
        .WithSchoolMask(SPELL_SCHOOL_MASK_HOLY)
        .WithEffect(0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_SCHOOL_ABSORB)
        .WithEffectBasePoints(0, 500)
        .WithEffect(1, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_DUMMY)
        .WithEffectBasePoints(1, 50)
        .BuildUnique());

    ASSERT_NE(paladin->AddAura(sacredShieldProc, 0x3, ally), nullptr);
    EXPECT_FLOAT_EQ(
        ally->SpellTakenCritChance(paladin, flashOfLight.get(), SPELL_SCHOOL_MASK_HOLY, 10.0f, BASE_ATTACK, false),
        60.0f);
    EXPECT_FLOAT_EQ(
        ally->SpellTakenCritChance(otherPaladin, flashOfLight.get(), SPELL_SCHOOL_MASK_HOLY, 10.0f, BASE_ATTACK, false),
        10.0f);

    ASSERT_NE(paladin->AddAura(sacredShieldProc, 0x3, paladin), nullptr);
    EXPECT_FLOAT_EQ(
        paladin->SpellTakenCritChance(paladin, flashOfLight.get(), SPELL_SCHOOL_MASK_HOLY, 10.0f, BASE_ATTACK, false),
        60.0f);
    EXPECT_FLOAT_EQ(
        paladin->SpellTakenCritChance(
            otherPaladin, flashOfLight.get(), SPELL_SCHOOL_MASK_HOLY, 10.0f, BASE_ATTACK, false),
        10.0f);
}

TEST_F(SpellBlockAndTakenBonusTest, HealingBonusTakenUsesCasterLevelPenaltyAndSpellMods)
{
    TestPlayer* healer = CreateTestPlayer(1, "Healer");
    TestPlayer* lowAlly = CreateTestPlayer(2, "LowAlly");
    TestPlayer* highAlly = CreateTestPlayer(3, "HighAlly");
    TestCreature* creatureAlly = CreateTestCreature(4, 12347, TEST_FACTION_HOSTILE_TO_MONSTERS);
    healer->SetLevel(80);
    lowAlly->SetLevel(20);
    highAlly->SetLevel(80);
    creatureAlly->SetLevel(80);
    TrackAuraHolder(lowAlly);
    TrackAuraHolder(highAlly);
    TrackAuraHolder(creatureAlly);

    SpellInfo* amplifyMagic = KeepAuraSpell(SpellInfoBuilder()
        .WithId(900102)
        .WithSchoolMask(SPELL_SCHOOL_MASK_ARCANE)
        .WithDmgClass(SPELL_DAMAGE_CLASS_MAGIC)
        .WithEffect(0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_MOD_HEALING)
        .WithEffectBasePoints(0, 255)
        .WithEffectMiscValue(0, SPELL_SCHOOL_MASK_MAGIC)
        .BuildUnique());

    ASSERT_NE(healer->AddAura(amplifyMagic, 0x1, lowAlly), nullptr);
    ASSERT_NE(healer->AddAura(amplifyMagic, 0x1, highAlly), nullptr);
    ASSERT_NE(healer->AddAura(amplifyMagic, 0x1, creatureAlly), nullptr);

    // Downranked heal on low-level ally: level penalty must use caster's level (80), not target's (20).
    auto downrankedHeal = SpellInfoBuilder()
        .WithId(900103)
        .WithSchoolMask(SPELL_SCHOOL_MASK_HOLY)
        .WithDmgClass(SPELL_DAMAGE_CLASS_MAGIC)
        .WithEffect(0, SPELL_EFFECT_HEAL)
        .BuildUnique();
    downrankedHeal->SpellLevel = 20;
    downrankedHeal->MaxLevel = 25;
    downrankedHeal->CastTimeEntry = &Cast1500;

    uint32 const expectedDownranked = 100u + uint32(int32(255.0f * (1500.0f / 3500.0f * 1.88f) * (26.0f / 80.0f)));
    EXPECT_EQ(lowAlly->SpellHealingBonusTaken(healer, downrankedHeal.get(), 100, HEAL, 1), expectedDownranked);

    // SPELLMOD_BONUS_MULTIPLIER must come from the caster, not the healed target.
    auto maxRankHealPtr = SpellInfoBuilder()
        .WithId(SpellTestMaxRankHeal)
        .WithSpellFamilyName(SPELLFAMILY_PRIEST)
        .WithSpellFamilyFlags(0x1000)
        .WithSchoolMask(SPELL_SCHOOL_MASK_HOLY)
        .WithDmgClass(SPELL_DAMAGE_CLASS_MAGIC)
        .WithEffect(0, SPELL_EFFECT_HEAL)
        .BuildUnique();
    maxRankHealPtr->SpellLevel = 80;
    maxRankHealPtr->MaxLevel = 84;
    maxRankHealPtr->CastTimeEntry = &Cast3500;
    SpellInfo const* maxRankHeal = RegisterSpell(SpellTestMaxRankHeal, std::move(maxRankHealPtr));

    auto* casterMod = new SpellModifier();
    casterMod->op = SPELLMOD_BONUS_MULTIPLIER;
    casterMod->type = SPELLMOD_FLAT;
    casterMod->value = 40;
    casterMod->mask = flag96(0x1000);
    casterMod->spellId = SpellTestMaxRankHeal;
    healer->AddSpellMod(casterMod, true);

    uint32 const expectedWithMod = 100u + uint32(int32(255.0f * 2.28f));
    EXPECT_EQ(highAlly->SpellHealingBonusTaken(healer, maxRankHeal, 100, HEAL, 1), expectedWithMod);
    healer->AddSpellMod(casterMod, false);

    auto* targetMod = new SpellModifier();
    targetMod->op = SPELLMOD_BONUS_MULTIPLIER;
    targetMod->type = SPELLMOD_FLAT;
    targetMod->value = 40;
    targetMod->mask = flag96(0x1000);
    targetMod->spellId = SpellTestMaxRankHeal;
    highAlly->AddSpellMod(targetMod, true);

    uint32 const expectedWithoutMod = 100u + uint32(int32(255.0f * 1.88f));
    EXPECT_EQ(highAlly->SpellHealingBonusTaken(healer, maxRankHeal, 100, HEAL, 1), expectedWithoutMod);
    highAlly->AddSpellMod(targetMod, false);

    // Instant heal from player onto creature: default cast-time floor uses caster (1500 ms, not creature 3500 ms).
    auto instantHeal = SpellInfoBuilder()
        .WithId(900104)
        .WithSchoolMask(SPELL_SCHOOL_MASK_HOLY)
        .WithDmgClass(SPELL_DAMAGE_CLASS_MAGIC)
        .WithEffect(0, SPELL_EFFECT_HEAL)
        .BuildUnique();

    uint32 const expectedInstant = 100u + uint32(int32(255.0f * (1500.0f / 3500.0f * 1.88f)));
    EXPECT_EQ(creatureAlly->SpellHealingBonusTaken(healer, instantHeal.get(), 100, HEAL, 1), expectedInstant);
}

TEST_F(SpellBlockAndTakenBonusTest, DamageBonusTakenUsesCasterLevelPenalty)
{
    TestPlayer* caster = CreateTestPlayer(1, "Caster");
    TestCreature* victim = CreateTestCreature(2, 12348, TEST_FACTION_HOSTILE_TO_ALL);
    caster->SetLevel(80);
    victim->SetLevel(20);
    TrackAuraHolder(victim);

    SpellInfo* amplifyMagic = KeepAuraSpell(SpellInfoBuilder()
        .WithId(900105)
        .WithSchoolMask(SPELL_SCHOOL_MASK_ARCANE)
        .WithDmgClass(SPELL_DAMAGE_CLASS_MAGIC)
        .WithEffect(0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_MOD_DAMAGE_TAKEN)
        .WithEffectBasePoints(0, 240)
        .WithEffectMiscValue(0, SPELL_SCHOOL_MASK_MAGIC)
        .BuildUnique());
    ASSERT_NE(caster->AddAura(amplifyMagic, 0x1, victim), nullptr);

    auto downrankedSpell = SpellInfoBuilder()
        .WithId(900106)
        .WithSchoolMask(SPELL_SCHOOL_MASK_FROST)
        .WithDmgClass(SPELL_DAMAGE_CLASS_MAGIC)
        .WithEffect(0, SPELL_EFFECT_SCHOOL_DAMAGE)
        .BuildUnique();
    downrankedSpell->SpellLevel = 20;
    downrankedSpell->MaxLevel = 25;
    downrankedSpell->CastTimeEntry = &Cast3500;

    uint32 const expected = 100u + uint32(int32(240.0f * (26.0f / 80.0f)));
    EXPECT_EQ(victim->SpellDamageBonusTaken(caster, downrankedSpell.get(), 100, SPELL_DIRECT_DAMAGE, 1), expected);
}

TEST_F(SpellBlockAndTakenBonusTest, StackedPeriodicTakenBonusScalesLinearlyWithStacks)
{
    TestPlayer* caster = CreateTestPlayer(1, "Caster");
    TestPlayer* target = CreateTestPlayer(2, "Target");
    caster->SetLevel(80);
    target->SetLevel(80);
    TrackAuraHolder(target);

    SpellInfo* amplifyMagic = KeepAuraSpell(SpellInfoBuilder()
        .WithId(900107)
        .WithSchoolMask(SPELL_SCHOOL_MASK_ARCANE)
        .WithDmgClass(SPELL_DAMAGE_CLASS_MAGIC)
        .WithEffect(0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_MOD_DAMAGE_TAKEN)
        .WithEffectBasePoints(0, 240)
        .WithEffectMiscValue(0, SPELL_SCHOOL_MASK_MAGIC)
        .WithEffect(1, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_MOD_HEALING)
        .WithEffectBasePoints(1, 255)
        .WithEffectMiscValue(1, SPELL_SCHOOL_MASK_MAGIC)
        .BuildUnique());
    ASSERT_NE(caster->AddAura(amplifyMagic, 0x3, target), nullptr);

    auto dotSpell = SpellInfoBuilder()
        .WithId(900108)
        .WithSchoolMask(SPELL_SCHOOL_MASK_NATURE)
        .WithDmgClass(SPELL_DAMAGE_CLASS_MAGIC)
        .WithEffect(0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_PERIODIC_DAMAGE)
        .BuildUnique();
    dotSpell->DurationEntry = &DotDuration;
    dotSpell->Effects[0].Amplitude = 3000;

    // 5 ticks over 15s -> 0.2 per tick, 5 stacks -> 240 * 0.2 * 5 = 240.
    EXPECT_EQ(target->SpellDamageBonusTaken(caster, dotSpell.get(), 100, DOT, 5), 340u);

    auto hotSpell = SpellInfoBuilder()
        .WithId(900109)
        .WithSchoolMask(SPELL_SCHOOL_MASK_NATURE)
        .WithDmgClass(SPELL_DAMAGE_CLASS_MAGIC)
        .WithEffect(0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_PERIODIC_HEAL)
        .BuildUnique();
    hotSpell->DurationEntry = &DotDuration;
    hotSpell->Effects[0].Amplitude = 3000;

    // 5 ticks over 15s -> 0.2 * 1.88 per tick, 3 stacks -> int32(255 * 0.376 * 3) = 287.
    uint32 const expectedHot = 100u + uint32(int32(255.0f * (0.2f * 1.88f) * 3.0f));
    EXPECT_EQ(target->SpellHealingBonusTaken(caster, hotSpell.get(), 100, DOT, 3), expectedHot);
}
