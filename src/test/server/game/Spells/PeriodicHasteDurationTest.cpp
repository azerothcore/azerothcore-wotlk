/*
 * This file is part of the AzerothCore Project. See AUTHORS file for Copyright information
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License
 * for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see <http://www.gnu.org/licenses/>.
 */

// Game headers first: IntegrationTestFixture.h has using namespace testing, whose Field and Optional clash with them
#include "DBCStructure.h"
#include "Define.h"
#include "ObjectAccessor.h"
#include "ObjectGuid.h"
#include "Opcodes.h"
#include "ScriptDefines/ServerScript.h"
#include "SharedDefines.h"
#include "Spell.h"
#include "SpellAuraDefines.h"
#include "SpellAuraEffects.h"
#include "SpellAuras.h"
#include "SpellDefines.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "Unit.h"
#include "UpdateFields.h"
#include "Util.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include "SpellInfoTestHelper.h"
#include "gtest/gtest.h"
#include <string>
#include <vector>

namespace
{
constexpr uint32 SPELL_SHADOWFORM_HASTE = 900701;
constexpr uint32 SPELL_IMPROVED_DP_TALENT = 900702;
constexpr uint32 SPELL_DEVOURING_PLAGUE = 900703;
constexpr uint32 SPELL_IMPROVED_DP_DAMAGE = 63675;
constexpr uint32 SPELL_IMPROVED_DP_HEAL = 75999;
constexpr uint32 SPELL_ATTR_PERIODIC_DOT = 900704;
constexpr uint32 SPELL_DURATION_MOD_BUFF = 900705;
constexpr uint32 SPELL_PERMANENT_ATTR_AURA = 900706;

constexpr uint32 DP_FAMILY_FLAG = 0x02000000;
constexpr uint32 ATTR_DOT_FAMILY_FLAG = 0x10000000;
constexpr uint32 IMPROVED_DP_ICON_ID = 3790;
constexpr int32 DP_TICK_DAMAGE = 1000;
constexpr int32 IMPROVED_DP_PCT = 30;
constexpr float HASTE_33_PCT_CAST_SPEED = 0.75f;

class PeriodicHasteTestSpell : public Spell
{
public:
    using Spell::Spell;
    using Spell::DoSpellHitOnUnit;
};

class SpellDamageLogCapture : public ServerScript
{
public:
    SpellDamageLogCapture() : ServerScript("PeriodicHasteDamageLogCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (session != Receiver || packet.GetOpcode() != SMSG_SPELLNONMELEEDAMAGELOG)
            return;

        WorldPacket copy(packet);
        ObjectGuid target;
        ObjectGuid attacker;
        uint32 spellId = 0;
        uint32 damage = 0;
        copy >> target.ReadAsPacked() >> attacker.ReadAsPacked() >> spellId >> damage;
        if (spellId == TrackedSpellId)
            Damages.push_back(damage);
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new SpellDamageLogCapture();
    }

    inline static SpellDamageLogCapture* Instance = nullptr;
    inline static WorldSession* Receiver = nullptr;
    inline static uint32 TrackedSpellId = 0;
    inline static std::vector<uint32> Damages;
};

class PeriodicHasteDurationTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        SpellDamageLogCapture::EnsureRegistered();
        SpellDamageLogCapture::Damages.clear();

        PermanentDuration = { 1, { -1, 0, -1 } };
        Duration24s = { 2, { 24000, 0, 24000 } };
        Duration18s = { 3, { 18000, 0, 18000 } };
        Range.RangeMax[0] = Range.RangeMax[1] = 30.0f;

        Caster = CreatePlayer(90701, "HasteCaster", TEST_FACTION_HOSTILE_TO_MONSTERS);
        Target = CreatePlayer(90702, "HasteTarget", TEST_FACTION_HOSTILE_TO_ALL);
        Caster->GetObjectVisibilityContainer().LinkWorldObjectVisibility(Target);
        Caster->SetFloatValue(UNIT_MOD_CAST_SPEED, HASTE_33_PCT_CAST_SPEED);

        SpellDamageLogCapture::Receiver = Caster->GetSession();
        SpellDamageLogCapture::TrackedSpellId = SPELL_IMPROVED_DP_DAMAGE;
    }

    void TearDown() override
    {
        SpellDamageLogCapture::Receiver = nullptr;
        SpellDamageLogCapture::TrackedSpellId = 0;
        SpellDamageLogCapture::Damages.clear();

        for (TestPlayer* player : { Caster, Target })
        {
            player->RemoveAllAuras();
            ObjectAccessor::RemoveObject<Player>(player);
        }

        for (uint32 spellId : RegisteredSpells)
            sSpellMgr->SetSpellInfoForTest(spellId, nullptr);

        IntegrationTestFixture::TearDown();
    }

    TestPlayer* CreatePlayer(ObjectGuid::LowType guidLow, std::string const& name, uint32 factionId)
    {
        TestPlayer* player = CreateTestPlayer(guidLow, name);
        player->SetFaction(factionId);
        player->SetLevel(80);
        player->SetMaxHealth(50000);
        player->SetHealth(50000);
        ObjectAccessor::AddObject<Player>(player);
        return player;
    }

    SpellInfo* RegisterSpell(SpellInfo* spellInfo)
    {
        sSpellMgr->SetSpellInfoForTest(spellInfo->Id, spellInfo);
        RegisteredSpells.push_back(spellInfo->Id);
        return spellInfo;
    }

    SpellInfo* AddShadowformPeriodicHaste()
    {
        SpellInfo* spell = SpellInfoBuilder()
            .WithId(SPELL_SHADOWFORM_HASTE)
            .WithSpellFamilyName(SPELLFAMILY_PRIEST)
            .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_PERIODIC_HASTE)
            .Build();
        spell->DurationEntry = &PermanentDuration;
        spell->Effects[EFFECT_0].SpellClassMask = flag96(DP_FAMILY_FLAG, 0, 0);
        return RegisterSpell(spell);
    }

    SpellInfo* AddImprovedDevouringPlagueTalent()
    {
        SpellInfo* talent = SpellInfoBuilder()
            .WithId(SPELL_IMPROVED_DP_TALENT)
            .WithSpellFamilyName(SPELLFAMILY_PRIEST)
            .WithEffect(EFFECT_1, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_DUMMY)
            .WithEffectBasePoints(EFFECT_1, IMPROVED_DP_PCT)
            .Build();
        talent->SpellIconID = IMPROVED_DP_ICON_ID;
        talent->DurationEntry = &PermanentDuration;
        RegisterSpell(talent);

        SpellInfo* damageSpell = SpellInfoBuilder()
            .WithId(SPELL_IMPROVED_DP_DAMAGE)
            .WithSchoolMask(SPELL_SCHOOL_MASK_SHADOW)
            .WithAttributesEx3(SPELL_ATTR3_IGNORE_CASTER_MODIFIERS | SPELL_ATTR3_ALWAYS_HIT)
            .WithEffect(EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE)
            .WithEffectImplicitTargets(EFFECT_0, TARGET_UNIT_TARGET_ENEMY)
            .Build();
        damageSpell->AttributesEx2 = SPELL_ATTR2_IGNORE_LINE_OF_SIGHT | SPELL_ATTR2_CANT_CRIT;
        damageSpell->AttributesCu |= SPELL_ATTR0_CU_NEGATIVE_EFF0;
        damageSpell->RangeEntry = &Range;
        damageSpell->Effects[EFFECT_0].BonusMultiplier = 0.0f;
        damageSpell->_InitializeExplicitTargetMask();
        RegisterSpell(damageSpell);

        SpellInfo* healSpell = SpellInfoBuilder()
            .WithId(SPELL_IMPROVED_DP_HEAL)
            .WithSchoolMask(SPELL_SCHOOL_MASK_SHADOW)
            .WithAttributesEx3(SPELL_ATTR3_IGNORE_CASTER_MODIFIERS | SPELL_ATTR3_ALWAYS_HIT)
            .WithEffect(EFFECT_0, SPELL_EFFECT_HEAL)
            .WithEffectImplicitTargets(EFFECT_0, TARGET_UNIT_CASTER)
            .Build();
        healSpell->AttributesEx2 = SPELL_ATTR2_IGNORE_LINE_OF_SIGHT | SPELL_ATTR2_CANT_CRIT;
        healSpell->RangeEntry = &Range;
        healSpell->Effects[EFFECT_0].BonusMultiplier = 0.0f;
        healSpell->_InitializeExplicitTargetMask();
        RegisterSpell(healSpell);

        return talent;
    }

    SpellInfo* AddDevouringPlague()
    {
        SpellInfo* spell = SpellInfoBuilder()
            .WithId(SPELL_DEVOURING_PLAGUE)
            .WithSpellFamilyName(SPELLFAMILY_PRIEST)
            .WithSpellFamilyFlags(DP_FAMILY_FLAG)
            .WithSchoolMask(SPELL_SCHOOL_MASK_SHADOW)
            .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_PERIODIC_LEECH)
            .WithEffectBasePoints(EFFECT_0, DP_TICK_DAMAGE)
            .WithEffectImplicitTargets(EFFECT_0, TARGET_UNIT_TARGET_ENEMY)
            .Build();
        spell->DurationEntry = &Duration24s;
        spell->Effects[EFFECT_0].Amplitude = 3000;
        spell->AttributesCu |= SPELL_ATTR0_CU_NEGATIVE_EFF0;
        return RegisterSpell(spell);
    }

    SpellMissInfo CastHit(SpellInfo const* spellInfo, Unit* target)
    {
        PeriodicHasteTestSpell spell(Caster, spellInfo, TRIGGERED_NONE);
        return spell.DoSpellHitOnUnit(target, 1 << EFFECT_0, false);
    }

    SpellDurationEntry PermanentDuration{};
    SpellDurationEntry Duration24s{};
    SpellDurationEntry Duration18s{};
    SpellRangeEntry Range{};
    std::vector<uint32> RegisteredSpells;
    TestPlayer* Caster = nullptr;
    TestPlayer* Target = nullptr;
};
} // namespace

// cppcheck-suppress syntaxError
TEST_F(PeriodicHasteDurationTest, RefreshTimersScalesDurationWithPeriodicHaste)
{
    ASSERT_NE(Caster->AddAura(AddShadowformPeriodicHaste(), 1 << EFFECT_0, Caster), nullptr);
    SpellInfo* dp = AddDevouringPlague();

    ASSERT_EQ(CastHit(dp, Target), SPELL_MISS_NONE);
    Aura* aura = Target->GetAura(dp->Id, Caster->GetGUID());
    ASSERT_NE(aura, nullptr);
    ASSERT_EQ(aura->GetMaxDuration(), 18000);
    ASSERT_EQ(aura->GetEffect(EFFECT_0)->GetAmplitude(), 2250);
    ASSERT_EQ(aura->GetEffect(EFFECT_0)->GetTotalTicks(), 8);

    aura->RefreshTimers(true);

    EXPECT_EQ(aura->GetMaxDuration(), 18000);
    EXPECT_EQ(aura->GetDuration(), 18000);
    EXPECT_EQ(aura->GetEffect(EFFECT_0)->GetAmplitude(), 2250);
    EXPECT_EQ(aura->GetEffect(EFFECT_0)->GetTotalTicks(), 8);
}

TEST_F(PeriodicHasteDurationTest, RefreshedDevouringPlagueMatchesFreshImprovedHit)
{
    ASSERT_NE(Caster->AddAura(AddShadowformPeriodicHaste(), 1 << EFFECT_0, Caster), nullptr);
    ASSERT_NE(Caster->AddAura(AddImprovedDevouringPlagueTalent(), 1 << EFFECT_1, Caster), nullptr);
    SpellInfo* dp = AddDevouringPlague();

    ASSERT_EQ(CastHit(dp, Target), SPELL_MISS_NONE);
    ASSERT_EQ(SpellDamageLogCapture::Damages.size(), 1u);
    uint32 const freshHit = SpellDamageLogCapture::Damages[0];
    EXPECT_EQ(freshHit, uint32(DP_TICK_DAMAGE * 8 * IMPROVED_DP_PCT / 100));

    ASSERT_EQ(CastHit(dp, Target), SPELL_MISS_NONE);
    ASSERT_EQ(SpellDamageLogCapture::Damages.size(), 2u);
    EXPECT_EQ(SpellDamageLogCapture::Damages[1], freshHit);

    Aura* aura = Target->GetAura(dp->Id, Caster->GetGUID());
    ASSERT_NE(aura, nullptr);
    EXPECT_EQ(aura->GetMaxDuration(), 18000);
    EXPECT_EQ(aura->GetDuration(), 18000);
    EXPECT_EQ(aura->GetEffect(EFFECT_0)->GetAmplitude(), 2250);
    EXPECT_EQ(aura->GetEffect(EFFECT_0)->GetTotalTicks(), 8);
}

TEST_F(PeriodicHasteDurationTest, SpellAttributeHasteAppliesOnceAcrossAddAndRefreshPaths)
{
    SpellInfo* durationBonus = SpellInfoBuilder()
        .WithId(SPELL_DURATION_MOD_BUFF)
        .WithSpellFamilyName(SPELLFAMILY_SHAMAN)
        .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_ADD_FLAT_MODIFIER)
        .WithEffectMiscValue(EFFECT_0, SPELLMOD_DURATION)
        .WithEffectBasePoints(EFFECT_0, 9000)
        .Build();
    durationBonus->DurationEntry = &PermanentDuration;
    durationBonus->Effects[EFFECT_0].SpellClassMask = flag96(ATTR_DOT_FAMILY_FLAG, 0, 0);
    ASSERT_NE(Caster->AddAura(RegisterSpell(durationBonus), 1 << EFFECT_0, Caster), nullptr);

    SpellInfo* dot = SpellInfoBuilder()
        .WithId(SPELL_ATTR_PERIODIC_DOT)
        .WithSpellFamilyName(SPELLFAMILY_SHAMAN)
        .WithSpellFamilyFlags(ATTR_DOT_FAMILY_FLAG)
        .WithSchoolMask(SPELL_SCHOOL_MASK_FIRE)
        .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_PERIODIC_DAMAGE)
        .WithEffectBasePoints(EFFECT_0, 500)
        .WithEffectImplicitTargets(EFFECT_0, TARGET_UNIT_TARGET_ENEMY)
        .Build();
    dot->DurationEntry = &Duration18s;
    dot->Effects[EFFECT_0].Amplitude = 3000;
    dot->AttributesEx5 |= SPELL_ATTR5_SPELL_HASTE_AFFECTS_PERIODIC;
    dot->AttributesCu |= SPELL_ATTR0_CU_NEGATIVE_EFF0;
    RegisterSpell(dot);

    // 18s base + 9s duration mod = 27s (9 ticks of 3s); with 33% haste: 20250ms and 2250ms amplitude
    Aura* aura = Caster->AddAura(dot, 1 << EFFECT_0, Target);
    ASSERT_NE(aura, nullptr);
    EXPECT_EQ(aura->GetMaxDuration(), 20250);
    EXPECT_EQ(aura->GetDuration(), 20250);
    EXPECT_EQ(aura->GetEffect(EFFECT_0)->GetAmplitude(), 2250);
    EXPECT_EQ(aura->GetEffect(EFFECT_0)->GetTotalTicks(), 9);

    aura->RefreshTimersWithMods();
    EXPECT_EQ(aura->GetMaxDuration(), 20250);
    EXPECT_EQ(aura->GetDuration(), 20250);
    EXPECT_EQ(aura->GetEffect(EFFECT_0)->GetAmplitude(), 2250);
    EXPECT_EQ(aura->GetEffect(EFFECT_0)->GetTotalTicks(), 9);

    ASSERT_EQ(CastHit(dot, Target), SPELL_MISS_NONE);
    EXPECT_EQ(aura->GetMaxDuration(), 20250);
    EXPECT_EQ(aura->GetDuration(), 20250);
    EXPECT_EQ(aura->GetEffect(EFFECT_0)->GetAmplitude(), 2250);
    EXPECT_EQ(aura->GetEffect(EFFECT_0)->GetTotalTicks(), 9);
}

TEST_F(PeriodicHasteDurationTest, PermanentPeriodicHasteAuraKeepsPermanentDuration)
{
    SpellInfo* perm = SpellInfoBuilder()
        .WithId(SPELL_PERMANENT_ATTR_AURA)
        .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_PERIODIC_DUMMY)
        .WithEffectImplicitTargets(EFFECT_0, TARGET_UNIT_CASTER)
        .Build();
    perm->DurationEntry = &PermanentDuration;
    perm->Effects[EFFECT_0].Amplitude = 3000;
    perm->AttributesEx5 |= SPELL_ATTR5_SPELL_HASTE_AFFECTS_PERIODIC;
    RegisterSpell(perm);

    ASSERT_EQ(CastHit(perm, Caster), SPELL_MISS_NONE);
    Aura* aura = Caster->GetAura(perm->Id, Caster->GetGUID());
    ASSERT_NE(aura, nullptr);
    EXPECT_TRUE(aura->IsPermanent());
    EXPECT_EQ(aura->GetMaxDuration(), -1);
    EXPECT_EQ(aura->GetDuration(), -1);
}
