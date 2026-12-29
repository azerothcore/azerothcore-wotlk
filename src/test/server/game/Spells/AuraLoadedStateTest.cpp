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
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program. If not, see <http://www.gnu.org/licenses/>.
 */

#include "Common.h"
#include "ObjectGuid.h"
#include "SharedDefines.h"
#include "SpellAuraDefines.h"
#include "SpellAuraEffects.h"
#include "SpellAuras.h"
#include "SpellInfo.h"
#include "SpellInfoTestHelper.h"
#include "Unit.h"
#include "UpdateFields.h"
#include "gtest/gtest.h"
#include "IntegrationTestFixture.h"
#include <memory>

#ifndef TEST_F
#define TEST_F(fixture, name) void fixture##_##name()
#endif

namespace
{
constexpr uint32 TEST_AURA_SPELL_ID = 900001;
constexpr int32 BASE_AMOUNT = 2;
constexpr int32 SAVED_AMOUNT = 83;
constexpr int32 AURA_DURATION = 60 * MINUTE * IN_MILLISECONDS;

class AuraLoadedStateTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        _spellInfo = SpellInfoBuilder()
            .WithId(TEST_AURA_SPELL_ID)
            .WithEffect(0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_MOD_RESISTANCE)
            .WithEffectBasePoints(0, BASE_AMOUNT)
            .WithEffectMiscValue(0, SPELL_SCHOOL_MASK_FIRE)
            .BuildUnique();
    }

    std::unique_ptr<SpellInfo> _spellInfo;
};

TEST_F(AuraLoadedStateTest, UnresolvedCasterPreservesSavedAmount)
{
    TestPlayer* target = CreateTestPlayer();
    ObjectGuid casterGuid = ObjectGuid::Create<HighGuid::Unit>(9098, 1);
    Aura* aura = Aura::TryCreate(_spellInfo.get(), 1, target, nullptr, nullptr, nullptr, casterGuid);
    ASSERT_NE(aura, nullptr);

    int32 amounts[MAX_SPELL_EFFECTS] = { SAVED_AMOUNT, 0, 0 };
    aura->SetLoadedState(AURA_DURATION, AURA_DURATION, 0, 1, 1, amounts);

    AuraEffect const* effect = aura->GetEffect(0);
    ASSERT_NE(effect, nullptr);
    EXPECT_EQ(effect->GetAmount(), SAVED_AMOUNT);

    aura->Remove();
}

TEST_F(AuraLoadedStateTest, ResolvedCasterStillRecalculatesAmount)
{
    TestPlayer* target = CreateTestPlayer();
    Aura* aura = Aura::TryCreate(_spellInfo.get(), 1, target, target);
    ASSERT_NE(aura, nullptr);

    int32 amounts[MAX_SPELL_EFFECTS] = { SAVED_AMOUNT, 0, 0 };
    aura->SetLoadedState(AURA_DURATION, AURA_DURATION, 0, 1, 1, amounts);

    AuraEffect const* effect = aura->GetEffect(0);
    ASSERT_NE(effect, nullptr);
    EXPECT_EQ(effect->GetAmount(), BASE_AMOUNT);

    aura->Remove();
}

constexpr uint32 TEST_PERIODIC_SPELL_ID = 900002;
constexpr int32 FEL_ARMOR_DURATION = 30 * MINUTE * IN_MILLISECONDS;
constexpr int32 FEL_ARMOR_AMPLITUDE = 5000;
constexpr int32 HOT_DURATION = 15000;
constexpr int32 HOT_AMPLITUDE = 3000;

class AuraLoadedPeriodicTest : public IntegrationTestFixture
{
protected:
    static std::unique_ptr<SpellInfo> BuildPeriodicSpell(uint32 auraType, uint32 amplitude, uint32 attrEx5 = 0)
    {
        std::unique_ptr<SpellInfo> spellInfo = SpellInfoBuilder()
            .WithId(TEST_PERIODIC_SPELL_ID)
            .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, auraType)
            .WithEffectBasePoints(EFFECT_0, 100)
            .BuildUnique();
        spellInfo->Effects[EFFECT_0].Amplitude = amplitude;
        spellInfo->AttributesEx5 |= attrEx5;
        return spellInfo;
    }

    static uint32 AdvanceUntilExpired(Aura* aura, AuraEffect* effect, Unit* caster, uint32 stepMs)
    {
        uint32 ticksFired = 0;
        while (aura->GetDuration() > 0)
        {
            uint32 const before = effect->GetTickNumber();
            aura->Update(stepMs, caster);
            effect->Update(stepMs, caster);
            ticksFired += effect->GetTickNumber() - before;
        }
        return ticksFired;
    }
};
}

TEST_F(AuraLoadedPeriodicTest, LoadedPeriodicUsesElapsedTickNumberAndRemainingPeriod)
{
    TestPlayer* target = CreateTestPlayer();
    std::unique_ptr<SpellInfo> spellInfo = BuildPeriodicSpell(SPELL_AURA_OBS_MOD_HEALTH, FEL_ARMOR_AMPLITUDE);

    Aura* aura = Aura::TryCreate(spellInfo.get(), 1, target, target);
    ASSERT_NE(aura, nullptr);

    int32 amounts[MAX_SPELL_EFFECTS] = { 100, 0, 0 };
    aura->SetLoadedState(FEL_ARMOR_DURATION, FEL_ARMOR_DURATION - 60000, 0, 1, 0, amounts);

    AuraEffect const* effect = aura->GetEffect(EFFECT_0);
    ASSERT_NE(effect, nullptr);
    EXPECT_EQ(effect->GetTickNumber(), 12u);
    EXPECT_EQ(effect->GetPeriodicTimer(), FEL_ARMOR_AMPLITUDE);

    aura->SetLoadedState(FEL_ARMOR_DURATION, FEL_ARMOR_DURATION - 62000, 0, 1, 0, amounts);
    EXPECT_EQ(effect->GetTickNumber(), 12u);
    EXPECT_EQ(effect->GetPeriodicTimer(), 3000);

    aura->Remove();
}

TEST_F(AuraLoadedPeriodicTest, LoadedPeriodicTotalTicksMatchesUninterruptedAura)
{
    TestPlayer* target = CreateTestPlayer();
    std::unique_ptr<SpellInfo> spellInfo = BuildPeriodicSpell(SPELL_AURA_PERIODIC_HEAL, HOT_AMPLITUDE);

    Aura* fullAura = Aura::TryCreate(spellInfo.get(), 1, target, target);
    ASSERT_NE(fullAura, nullptr);
    fullAura->SetMaxDuration(HOT_DURATION);
    fullAura->SetDuration(HOT_DURATION);
    AuraEffect* fullEffect = fullAura->GetEffect(EFFECT_0);
    ASSERT_NE(fullEffect, nullptr);
    uint32 const fullTicks = AdvanceUntilExpired(fullAura, fullEffect, target, 500);
    fullAura->Remove();

    Aura* beforeRelog = Aura::TryCreate(spellInfo.get(), 1, target, target);
    ASSERT_NE(beforeRelog, nullptr);
    beforeRelog->SetMaxDuration(HOT_DURATION);
    beforeRelog->SetDuration(HOT_DURATION);
    AuraEffect* beforeEffect = beforeRelog->GetEffect(EFFECT_0);
    ASSERT_NE(beforeEffect, nullptr);

    uint32 ticksBefore = 0;
    for (int i = 0; i < 8; ++i)
    {
        uint32 const before = beforeEffect->GetTickNumber();
        beforeRelog->Update(500, target);
        beforeEffect->Update(500, target);
        ticksBefore += beforeEffect->GetTickNumber() - before;
    }

    int32 const savedMax = beforeRelog->GetMaxDuration();
    int32 const savedRem = beforeRelog->GetDuration();
    beforeRelog->Remove();
    ASSERT_EQ(ticksBefore, 1u);
    ASSERT_EQ(savedRem, 11000);

    Aura* afterRelog = Aura::TryCreate(spellInfo.get(), 1, target, target);
    ASSERT_NE(afterRelog, nullptr);
    int32 amounts[MAX_SPELL_EFFECTS] = { 100, 0, 0 };
    afterRelog->SetLoadedState(savedMax, savedRem, 0, 1, 0, amounts);

    AuraEffect* afterEffect = afterRelog->GetEffect(EFFECT_0);
    ASSERT_NE(afterEffect, nullptr);
    EXPECT_EQ(afterEffect->GetTickNumber(), 1u);
    EXPECT_EQ(afterEffect->GetPeriodicTimer(), 2000);

    uint32 const ticksAfter = AdvanceUntilExpired(afterRelog, afterEffect, target, 500);
    EXPECT_EQ(ticksBefore + ticksAfter, fullTicks);
    afterRelog->Remove();

    // Non-multiple duration (10s max, 3s amplitude -> 3 ticks), relogged after 1s
    Aura* oddAura = Aura::TryCreate(spellInfo.get(), 1, target, target);
    ASSERT_NE(oddAura, nullptr);
    oddAura->SetLoadedState(10000, 9000, 0, 1, 0, amounts);
    AuraEffect* oddEffect = oddAura->GetEffect(EFFECT_0);
    ASSERT_NE(oddEffect, nullptr);
    EXPECT_EQ(oddEffect->GetTickNumber(), 0u);
    EXPECT_EQ(oddEffect->GetPeriodicTimer(), 2000);
    EXPECT_EQ(AdvanceUntilExpired(oddAura, oddEffect, target, 500), 3u);
    oddAura->Remove();
}

TEST_F(AuraLoadedPeriodicTest, LoadedExtraInitialPeriodCountsInitialAndElapsedTicks)
{
    TestPlayer* target = CreateTestPlayer();
    std::unique_ptr<SpellInfo> spellInfo = BuildPeriodicSpell(
        SPELL_AURA_PERIODIC_HEAL, HOT_AMPLITUDE, SPELL_ATTR5_EXTRA_INITIAL_PERIOD);

    Aura* aura = Aura::TryCreate(spellInfo.get(), 1, target, target);
    ASSERT_NE(aura, nullptr);

    int32 amounts[MAX_SPELL_EFFECTS] = { 100, 0, 0 };
    aura->SetLoadedState(HOT_DURATION, 11000, 0, 1, 0, amounts);

    AuraEffect* effect = aura->GetEffect(EFFECT_0);
    ASSERT_NE(effect, nullptr);
    EXPECT_EQ(effect->GetTickNumber(), 2u);
    EXPECT_EQ(effect->GetPeriodicTimer(), 2000);
    EXPECT_EQ(AdvanceUntilExpired(aura, effect, target, 500), 4u);
    EXPECT_EQ(effect->GetTickNumber(), 6u);

    aura->Remove();
}

TEST_F(AuraLoadedPeriodicTest, LoadedPermanentPeriodicWaitsFullPeriod)
{
    TestPlayer* target = CreateTestPlayer();
    std::unique_ptr<SpellInfo> spellInfo = BuildPeriodicSpell(SPELL_AURA_OBS_MOD_HEALTH, FEL_ARMOR_AMPLITUDE);

    Aura* aura = Aura::TryCreate(spellInfo.get(), 1, target, target);
    ASSERT_NE(aura, nullptr);

    int32 amounts[MAX_SPELL_EFFECTS] = { 100, 0, 0 };
    aura->SetLoadedState(-1, -1, 0, 1, 0, amounts);

    AuraEffect* effect = aura->GetEffect(EFFECT_0);
    ASSERT_NE(effect, nullptr);
    EXPECT_EQ(effect->GetTickNumber(), 0u);
    EXPECT_EQ(effect->GetPeriodicTimer(), FEL_ARMOR_AMPLITUDE);

    effect->Update(4999, target);
    EXPECT_EQ(effect->GetTickNumber(), 0u);
    effect->Update(1, target);
    EXPECT_EQ(effect->GetTickNumber(), 1u);

    aura->Remove();
}

TEST_F(AuraLoadedPeriodicTest, LoadedDurationAboveMaxStartsFromZeroTicks)
{
    TestPlayer* target = CreateTestPlayer();
    std::unique_ptr<SpellInfo> spellInfo = BuildPeriodicSpell(SPELL_AURA_PERIODIC_HEAL, HOT_AMPLITUDE);

    Aura* aura = Aura::TryCreate(spellInfo.get(), 1, target, target);
    ASSERT_NE(aura, nullptr);

    int32 amounts[MAX_SPELL_EFFECTS] = { 100, 0, 0 };
    aura->SetLoadedState(HOT_DURATION, HOT_DURATION + 3000, 0, 1, 0, amounts);

    AuraEffect* effect = aura->GetEffect(EFFECT_0);
    ASSERT_NE(effect, nullptr);
    EXPECT_EQ(effect->GetTickNumber(), 0u);
    EXPECT_EQ(effect->GetPeriodicTimer(), HOT_AMPLITUDE);
    EXPECT_EQ(AdvanceUntilExpired(aura, effect, target, 500), 5u);

    aura->Remove();
}

TEST_F(AuraLoadedPeriodicTest, LoadedHastedPeriodicUsesNewAmplitudeConsistently)
{
    TestPlayer* target = CreateTestPlayer();
    std::unique_ptr<SpellInfo> spellInfo = BuildPeriodicSpell(
        SPELL_AURA_PERIODIC_HEAL, HOT_AMPLITUDE, SPELL_ATTR5_SPELL_HASTE_AFFECTS_PERIODIC);

    // Saved while hasted (maxDuration=10000, duration=8000), loaded with offline caster (amplitude=3000)
    ObjectGuid offlineCaster = ObjectGuid::Create<HighGuid::Player>(99999);
    Aura* aura = Aura::TryCreate(spellInfo.get(), 1, target, nullptr, nullptr, nullptr, offlineCaster);
    ASSERT_NE(aura, nullptr);

    int32 amounts[MAX_SPELL_EFFECTS] = { 100, 0, 0 };
    aura->SetLoadedState(10000, 8000, 0, 1, 0, amounts);

    AuraEffect* effect = aura->GetEffect(EFFECT_0);
    ASSERT_NE(effect, nullptr);
    EXPECT_EQ(effect->GetAmplitude(), HOT_AMPLITUDE);
    EXPECT_EQ(effect->GetTickNumber(), 0u);
    EXPECT_EQ(effect->GetPeriodicTimer(), 1000);
    EXPECT_EQ(AdvanceUntilExpired(aura, effect, nullptr, 500), 3u);
    aura->Remove();

    // Saved un-hasted (maxDuration=15000, duration=12000), loaded with 100% haste (amplitude=1500)
    target->SetFloatValue(UNIT_MOD_CAST_SPEED, 0.5f);
    Aura* hastedAura = Aura::TryCreate(spellInfo.get(), 1, target, target);
    ASSERT_NE(hastedAura, nullptr);
    hastedAura->SetLoadedState(HOT_DURATION, 12000, 0, 1, 0, amounts);

    AuraEffect* hastedEffect = hastedAura->GetEffect(EFFECT_0);
    ASSERT_NE(hastedEffect, nullptr);
    EXPECT_EQ(hastedEffect->GetAmplitude(), 1500);
    EXPECT_EQ(hastedEffect->GetTickNumber(), 2u);
    EXPECT_EQ(hastedEffect->GetPeriodicTimer(), 1500);
    EXPECT_EQ(AdvanceUntilExpired(hastedAura, hastedEffect, target, 500), 8u);
    hastedAura->Remove();
}
