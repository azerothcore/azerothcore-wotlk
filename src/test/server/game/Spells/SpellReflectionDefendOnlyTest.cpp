/*
 * This file is part of the AzerothCore Project. See AUTHORS file for Copyright information
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the
 * Free Software Foundation; either version 2 of the License, or (at your
 * option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for
 * more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program. If not, see <http://www.gnu.org/licenses/>.
 */

// Game headers first: IntegrationTestFixture.h has using namespace testing
#include "DBCStructure.h"
#include "Define.h"
#include "ObjectAccessor.h"
#include "ObjectGuid.h"
#include "Opcodes.h"
#include "SharedDefines.h"
#include "Spell.h"
#include "SpellAuraDefines.h"
#include "SpellAuras.h"
#include "SpellDefines.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "WorldPacket.h"
#include "IntegrationTestFixture.h"
#include "SpellInfoTestHelper.h"
#include "TestCreature.h"
#include "TestPlayer.h"
#include "gtest/gtest.h"
#include <vector>

namespace
{
constexpr uint32 TEST_REFLECT_AURA_SPELL_ID = 99520;
constexpr uint32 TEST_MISSILE_BOLT_SPELL_ID = 99521;
constexpr uint32 TEST_INSTANT_CURSE_SPELL_ID = 99522;
constexpr uint32 TEST_IMMUNE_PROC_AURA_SPELL_ID = 99523;

class SpellReflectionDefendOnlyTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        Duration.Duration[0] = 15000;
        Duration.Duration[1] = 15000;
        Duration.Duration[2] = 15000;
        Range.RangeMax[0] = 40.0f;
        Range.RangeMax[1] = 40.0f;

        Defender = CreateTestPlayer(1, "Defender");
        Defender->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
        Defender->SetLevel(80);
        Defender->SetMaxHealth(10000);
        Defender->SetHealth(10000);
        Defender->Relocate(0.0f, 0.0f, 0.0f, 0.0f);
        ObjectAccessor::AddObject<Player>(Defender);

        Caster = CreateTestCreature(100, 12345, TEST_FACTION_HOSTILE_TO_ALL);
        Caster->SetLevel(80);
        Caster->SetMaxHealth(10000);
        Caster->SetHealth(10000);
        Caster->Relocate(24.0f, 0.0f, 0.0f, 0.0f);
        GetTestMap()->GetObjectsStore().Insert<Creature>(Caster->GetGUID(), Caster);
        Defender->GetObjectVisibilityContainer().LinkWorldObjectVisibility(Caster);

        SpellInfo* reflectInfo = AddSpell(TEST_REFLECT_AURA_SPELL_ID, SpellInfoBuilder()
            .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_REFLECT_SPELLS)
            .WithEffectBasePoints(EFFECT_0, 100)
            .WithProcFlags(PROC_FLAG_TAKEN_SPELL_MAGIC_DMG_CLASS_NEG)
            .WithProcChance(100)
            .WithProcCharges(2));

        ReflectProcEntry.ProcFlags = PROC_FLAG_TAKEN_SPELL_MAGIC_DMG_CLASS_NEG;
        ReflectProcEntry.SpellTypeMask = PROC_SPELL_TYPE_MASK_ALL;
        ReflectProcEntry.SpellPhaseMask = PROC_SPELL_PHASE_HIT;
        ReflectProcEntry.HitMask = PROC_HIT_REFLECT;
        ReflectProcEntry.Chance = 100.0f;
        ReflectProcEntry.Charges = 2;
        sSpellMgr->SetSpellProcEntryForTest(TEST_REFLECT_AURA_SPELL_ID, &ReflectProcEntry);

        SpellInfo* immuneProcInfo = AddSpell(TEST_IMMUNE_PROC_AURA_SPELL_ID, SpellInfoBuilder()
            .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_DUMMY)
            .WithProcFlags(PROC_FLAG_TAKEN_SPELL_MAGIC_DMG_CLASS_NEG)
            .WithProcChance(100)
            .WithProcCharges(1));

        ImmuneProcEntry.ProcFlags = PROC_FLAG_TAKEN_SPELL_MAGIC_DMG_CLASS_NEG;
        ImmuneProcEntry.SpellTypeMask = PROC_SPELL_TYPE_MASK_ALL;
        ImmuneProcEntry.SpellPhaseMask = PROC_SPELL_PHASE_HIT;
        ImmuneProcEntry.HitMask = PROC_HIT_IMMUNE;
        ImmuneProcEntry.Chance = 100.0f;
        ImmuneProcEntry.Charges = 1;
        sSpellMgr->SetSpellProcEntryForTest(TEST_IMMUNE_PROC_AURA_SPELL_ID, &ImmuneProcEntry);

        ASSERT_NE(Defender->AddAura(reflectInfo, MAX_EFFECT_MASK, Defender), nullptr);
        ASSERT_NE(Defender->AddAura(immuneProcInfo, MAX_EFFECT_MASK, Defender), nullptr);
    }

    void TearDown() override
    {
        Caster->m_Events.KillAllEvents(false);
        Caster->RemoveAllAuras();
        Caster->CleanupCombatState();
        Defender->GetObjectVisibilityContainer().UnlinkWorldObjectVisibility(Caster);
        GetTestMap()->GetObjectsStore().Remove<Creature>(Caster->GetGUID());

        Defender->RemoveAllAuras();
        ObjectAccessor::RemoveObject<Player>(Defender);

        sSpellMgr->SetSpellProcEntryForTest(TEST_REFLECT_AURA_SPELL_ID, nullptr);
        sSpellMgr->SetSpellProcEntryForTest(TEST_IMMUNE_PROC_AURA_SPELL_ID, nullptr);
        for (uint32 spellId : RegisteredSpells)
            sSpellMgr->SetSpellInfoForTest(spellId, nullptr);

        IntegrationTestFixture::TearDown();
    }

    SpellInfo* AddSpell(uint32 spellId, SpellInfoBuilder& builder)
    {
        SpellInfo* spellInfo = builder.WithId(spellId).Build();
        spellInfo->DurationEntry = &Duration;
        spellInfo->RangeEntry = &Range;
        sSpellMgr->SetSpellInfoForTest(spellId, spellInfo);
        RegisteredSpells.push_back(spellId);
        return spellInfo;
    }

    void ExpectReflectGoTargets(Spell* spell)
    {
        WorldPacket goTargets(SMSG_SPELL_GO, 32);
        spell->WriteSpellGoTargets(&goTargets);

        uint8 hitCount = 0;
        uint8 missCount = 0;
        ObjectGuid missGuid;
        uint8 missReason = 0;
        uint8 reflectResult = 0;
        goTargets >> hitCount >> missCount >> missGuid >> missReason >> reflectResult;

        EXPECT_EQ(hitCount, 0u);
        EXPECT_EQ(missCount, 1u);
        EXPECT_EQ(missGuid, Defender->GetGUID());
        EXPECT_EQ(missReason, uint8(SPELL_MISS_REFLECT));
        EXPECT_EQ(reflectResult, uint8(SPELL_MISS_NONE));
        EXPECT_EQ(goTargets.rpos(), goTargets.size());
    }

    SpellDurationEntry Duration{};
    SpellRangeEntry Range{};
    SpellProcEntry ReflectProcEntry{};
    SpellProcEntry ImmuneProcEntry{};
    std::vector<uint32> RegisteredSpells;
    TestPlayer* Defender = nullptr;
    TestCreature* Caster = nullptr;
};
} // namespace

TEST_F(SpellReflectionDefendOnlyTest, MissileSpellDefendsWithoutDamagingCaster)
{
    SpellInfo* bolt = AddSpell(TEST_MISSILE_BOLT_SPELL_ID, SpellInfoBuilder()
        .WithSchoolMask(SPELL_SCHOOL_MASK_SHADOW)
        .WithDmgClass(SPELL_DAMAGE_CLASS_MAGIC)
        .WithEffect(EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE)
        .WithEffectBasePoints(EFFECT_0, 2000)
        .WithEffectImplicitTargets(EFFECT_0, TARGET_UNIT_TARGET_ENEMY));
    bolt->ExplicitTargetMask = TARGET_FLAG_UNIT;
    bolt->AttributesEx2 = SPELL_ATTR2_IGNORE_LINE_OF_SIGHT;
    bolt->AttributesEx7 = SPELL_ATTR7_REFLECTION_ONLY_DEFENDS;
    bolt->AttributesCu = SPELL_ATTR0_CU_NEGATIVE_EFF0;
    bolt->Speed = 24.0f;

    SpellCastTargets targets;
    targets.SetUnitTarget(Defender);
    // Not a triggered spell, so procs of the hit would count too
    Spell* spell = new Spell(Caster, bolt, TRIGGERED_IGNORE_CAST_IN_PROGRESS);
    ASSERT_EQ(spell->prepare(&targets), SPELL_CAST_OK);

    ASSERT_EQ(spell->GetUniqueTargetInfo()->size(), 1u);
    TargetInfo const& targetInfo = spell->GetUniqueTargetInfo()->front();
    EXPECT_EQ(targetInfo.missCondition, SPELL_MISS_REFLECT);
    EXPECT_EQ(targetInfo.reflectResult, SPELL_MISS_NONE);
    EXPECT_EQ(targetInfo.timeDelay, 1000u);

    ExpectReflectGoTargets(spell);

    // First tick records delay start; second tick reaches the 1000 ms arrival and consumes one reflect charge
    Caster->m_Events.Update(1);
    Caster->m_Events.Update(1000);

    // Advance past what a return flight (1500 ms) would take so no delayed hit lands on the caster
    Caster->m_Events.Update(500);

    EXPECT_EQ(Defender->GetHealth(), 10000u);
    EXPECT_EQ(Caster->GetHealth(), 10000u);

    Aura* reflectAura = Defender->GetAura(TEST_REFLECT_AURA_SPELL_ID);
    ASSERT_NE(reflectAura, nullptr);
    EXPECT_EQ(reflectAura->GetCharges(), 1);
    EXPECT_TRUE(Defender->HasAura(TEST_IMMUNE_PROC_AURA_SPELL_ID));
}

TEST_F(SpellReflectionDefendOnlyTest, InstantAuraSpellDefendsWithoutApplyingDebuffToCaster)
{
    SpellInfo* curse = AddSpell(TEST_INSTANT_CURSE_SPELL_ID, SpellInfoBuilder()
        .WithSchoolMask(SPELL_SCHOOL_MASK_SHADOW)
        .WithDmgClass(SPELL_DAMAGE_CLASS_MAGIC)
        .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_MOD_COOLDOWN)
        .WithEffectBasePoints(EFFECT_0, 15)
        .WithEffectImplicitTargets(EFFECT_0, TARGET_UNIT_TARGET_ENEMY));
    curse->ExplicitTargetMask = TARGET_FLAG_UNIT;
    curse->AttributesEx2 = SPELL_ATTR2_IGNORE_LINE_OF_SIGHT;
    curse->AttributesEx7 = SPELL_ATTR7_REFLECTION_ONLY_DEFENDS;
    curse->AttributesCu = SPELL_ATTR0_CU_NEGATIVE_EFF0;
    curse->Speed = 0.0f;

    SpellCastTargets targets;
    targets.SetUnitTarget(Defender);
    // Not a triggered spell, so procs of the hit would count too
    Spell* spell = new Spell(Caster, curse, TRIGGERED_IGNORE_CAST_IN_PROGRESS);
    ASSERT_EQ(spell->prepare(&targets), SPELL_CAST_OK);

    ASSERT_EQ(spell->GetUniqueTargetInfo()->size(), 1u);
    TargetInfo const& targetInfo = spell->GetUniqueTargetInfo()->front();
    EXPECT_EQ(targetInfo.missCondition, SPELL_MISS_REFLECT);
    EXPECT_EQ(targetInfo.reflectResult, SPELL_MISS_NONE);

    ExpectReflectGoTargets(spell);

    Caster->m_Events.Update(1);

    EXPECT_FALSE(Defender->HasAura(TEST_INSTANT_CURSE_SPELL_ID));
    EXPECT_FALSE(Caster->HasAura(TEST_INSTANT_CURSE_SPELL_ID));

    Aura* reflectAura = Defender->GetAura(TEST_REFLECT_AURA_SPELL_ID);
    ASSERT_NE(reflectAura, nullptr);
    EXPECT_EQ(reflectAura->GetCharges(), 1);
    EXPECT_TRUE(Defender->HasAura(TEST_IMMUNE_PROC_AURA_SPELL_ID));
}
