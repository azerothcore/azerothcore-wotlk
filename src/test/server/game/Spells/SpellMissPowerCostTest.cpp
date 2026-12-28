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
#include "Define.h"
#include "Player.h"
#include "SharedDefines.h"
#include "Spell.h"
#include "SpellAuraDefines.h"
#include "SpellDefines.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "Util.h"
#include "IntegrationTestFixture.h"
#include "SpellInfoTestHelper.h"
#include "TestCreature.h"
#include "TestPlayer.h"
#include "gtest/gtest.h"
#include <initializer_list>

namespace
{
constexpr uint32 TEST_ENERGY_FULL_COST_SPELL_ID = 99501;
constexpr uint32 TEST_RAGE_DISCOUNT_SPELL_ID    = 99502;
constexpr uint32 TEST_RAGE_FULL_COST_SPELL_ID   = 99503;
constexpr uint32 TEST_RP_FULL_COST_SPELL_ID     = 99504;
constexpr uint32 TEST_REFUND_MOD_AURA_ID        = 99505;
constexpr uint32 TEST_FINISHER_FAMILY_FLAG      = 0x1;

struct TakePowerSpellAccessor : public Spell
{
    using Spell::Spell;
    using Spell::m_UniqueTargetInfo;
    using Spell::m_powerCost;
};

class SpellMissPowerCostTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        EnergyFullCostSpell = SpellInfoBuilder()
            .WithId(TEST_ENERGY_FULL_COST_SPELL_ID)
            .WithSpellFamilyName(SPELLFAMILY_DRUID)
            .WithSpellFamilyFlags(TEST_FINISHER_FAMILY_FLAG)
            .Build();
        EnergyFullCostSpell->PowerType = POWER_ENERGY;
        EnergyFullCostSpell->ManaCost = 35;
        sSpellMgr->SetSpellInfoForTest(TEST_ENERGY_FULL_COST_SPELL_ID, EnergyFullCostSpell);

        RageDiscountSpell = SpellInfoBuilder()
            .WithId(TEST_RAGE_DISCOUNT_SPELL_ID)
            .WithAttributesEx(SPELL_ATTR1_DISCOUNT_POWER_ON_MISS)
            .Build();
        RageDiscountSpell->PowerType = POWER_RAGE;
        RageDiscountSpell->ManaCost = 300;
        sSpellMgr->SetSpellInfoForTest(TEST_RAGE_DISCOUNT_SPELL_ID, RageDiscountSpell);

        RageFullCostSpell = SpellInfoBuilder()
            .WithId(TEST_RAGE_FULL_COST_SPELL_ID)
            .Build();
        RageFullCostSpell->PowerType = POWER_RAGE;
        RageFullCostSpell->ManaCost = 250;
        sSpellMgr->SetSpellInfoForTest(TEST_RAGE_FULL_COST_SPELL_ID, RageFullCostSpell);

        RpFullCostSpell = SpellInfoBuilder()
            .WithId(TEST_RP_FULL_COST_SPELL_ID)
            .Build();
        RpFullCostSpell->PowerType = POWER_RUNIC_POWER;
        RpFullCostSpell->ManaCost = 400;
        sSpellMgr->SetSpellInfoForTest(TEST_RP_FULL_COST_SPELL_ID, RpFullCostSpell);

        RefundModAura = SpellInfoBuilder()
            .WithId(TEST_REFUND_MOD_AURA_ID)
            .WithSpellFamilyName(SPELLFAMILY_DRUID)
            .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_ADD_PCT_MODIFIER)
            .WithEffectBasePoints(EFFECT_0, -51)
            .WithEffectMiscValue(EFFECT_0, SPELLMOD_SPELL_COST_REFUND_ON_FAIL)
            .WithEffectImplicitTargets(EFFECT_0, TARGET_UNIT_CASTER)
            .Build();
        RefundModAura->Effects[EFFECT_0].DieSides = 1;
        RefundModAura->Effects[EFFECT_0].SpellClassMask = flag96(TEST_FINISHER_FAMILY_FLAG);
        sSpellMgr->SetSpellInfoForTest(TEST_REFUND_MOD_AURA_ID, RefundModAura);

        Caster = CreateTestPlayer(1, "Caster");
        Target = CreateTestCreature(10, 10001, TEST_FACTION_HOSTILE_TO_ALL);
    }

    void TearDown() override
    {
        if (Caster)
            Caster->RemoveAura(TEST_REFUND_MOD_AURA_ID);

        sSpellMgr->SetSpellInfoForTest(TEST_ENERGY_FULL_COST_SPELL_ID, nullptr);
        sSpellMgr->SetSpellInfoForTest(TEST_RAGE_DISCOUNT_SPELL_ID, nullptr);
        sSpellMgr->SetSpellInfoForTest(TEST_RAGE_FULL_COST_SPELL_ID, nullptr);
        sSpellMgr->SetSpellInfoForTest(TEST_RP_FULL_COST_SPELL_ID, nullptr);
        sSpellMgr->SetSpellInfoForTest(TEST_REFUND_MOD_AURA_ID, nullptr);
        IntegrationTestFixture::TearDown();
    }

    void TakePowerOnMiss(SpellInfo const* spellInfo, int32 powerCost, SpellMissInfo missInfo)
    {
        TakePowerSpellAccessor spell(Caster, spellInfo, TRIGGERED_NONE);
        spell.m_targets.SetUnitTarget(Target);
        spell.m_powerCost = powerCost;

        TargetInfo targetInfo{};
        targetInfo.targetGUID = Target->GetGUID();
        targetInfo.missCondition = missInfo;
        targetInfo.effectMask = 1 << EFFECT_0;
        targetInfo.alive = true;
        spell.m_UniqueTargetInfo.push_back(targetInfo);

        spell.TakePower();
    }

    TestPlayer* Caster = nullptr;
    TestCreature* Target = nullptr;
    SpellInfo* EnergyFullCostSpell = nullptr;
    SpellInfo* RageDiscountSpell = nullptr;
    SpellInfo* RageFullCostSpell = nullptr;
    SpellInfo* RpFullCostSpell = nullptr;
    SpellInfo* RefundModAura = nullptr;
};
}

TEST_F(SpellMissPowerCostTest, MissedSpellWithoutDiscountAttributeConsumesFullPower)
{
    Caster->SetMaxPower(POWER_ENERGY, 100);
    Caster->SetPower(POWER_ENERGY, 100);
    TakePowerOnMiss(EnergyFullCostSpell, 35, SPELL_MISS_DODGE);
    EXPECT_EQ(Caster->GetPower(POWER_ENERGY), 65u);

    Caster->SetMaxPower(POWER_RAGE, 1000);
    Caster->SetPower(POWER_RAGE, 1000);
    TakePowerOnMiss(RageFullCostSpell, 250, SPELL_MISS_PARRY);
    EXPECT_EQ(Caster->GetPower(POWER_RAGE), 750u);

    Caster->SetMaxPower(POWER_RUNIC_POWER, 1000);
    Caster->SetPower(POWER_RUNIC_POWER, 1000);
    TakePowerOnMiss(RpFullCostSpell, 400, SPELL_MISS_MISS);
    EXPECT_EQ(Caster->GetPower(POWER_RUNIC_POWER), 600u);
}

TEST_F(SpellMissPowerCostTest, MissedSpellWithDiscountAttributeCostsOneFifth)
{
    Caster->SetMaxPower(POWER_RAGE, 1000);
    Caster->SetPower(POWER_RAGE, 1000);

    for (uint32 rageLeft : { 940u, 880u, 820u })
    {
        TakePowerOnMiss(RageDiscountSpell, 300, SPELL_MISS_DODGE);
        EXPECT_EQ(Caster->GetPower(POWER_RAGE), rageLeft);
    }
}

TEST_F(SpellMissPowerCostTest, MissedSpellWithCostRefundModifierDoesNotDoubleDiscount)
{
    ASSERT_NE(Caster->AddAura(TEST_REFUND_MOD_AURA_ID, Caster), nullptr);

    Caster->SetMaxPower(POWER_ENERGY, 100);
    Caster->SetPower(POWER_ENERGY, 100);
    TakePowerOnMiss(EnergyFullCostSpell, 30, SPELL_MISS_DODGE);

    // 50% refund modifier reduces 30 energy cost to 15 without an additional miss discount
    EXPECT_EQ(Caster->GetPower(POWER_ENERGY), 85u);
}
