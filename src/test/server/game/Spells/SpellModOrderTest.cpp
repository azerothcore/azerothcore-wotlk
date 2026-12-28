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
#include "DBCStructure.h"
#include "Player.h"
#include "SharedDefines.h"
#include "SpellDefines.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "UpdateFields.h"
#include "Util.h"
#include "IntegrationTestFixture.h"
#include "SpellInfoTestHelper.h"
#include "TestPlayer.h"
#include <gtest/gtest.h>
#include <vector>

namespace
{
constexpr uint32 TEST_SPELL_ID = 99310;
constexpr uint32 TEST_FAMILY_FLAG = 0x1;

class SpellModOrderTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        _caster = CreateTestPlayer();
        TestSpell = SpellInfoBuilder()
            .WithId(TEST_SPELL_ID)
            .WithSpellFamilyName(SPELLFAMILY_MAGE)
            .WithSpellFamilyFlags(TEST_FAMILY_FLAG)
            .Build();
        sSpellMgr->SetSpellInfoForTest(TEST_SPELL_ID, TestSpell);
    }

    void TearDown() override
    {
        ClearSpellMods();
        sSpellMgr->SetSpellInfoForTest(TEST_SPELL_ID, nullptr);
        IntegrationTestFixture::TearDown();
    }

    void AddSpellMod(SpellModOp op, SpellModType type, int32 value)
    {
        auto* mod = new SpellModifier();
        mod->op = op;
        mod->type = type;
        mod->value = value;
        mod->mask = flag96(TEST_FAMILY_FLAG);
        mod->spellId = TEST_SPELL_ID;
        _caster->AddSpellMod(mod, true);
        _mods.push_back(mod);
    }

    void ClearSpellMods()
    {
        for (SpellModifier* mod : _mods)
            _caster->AddSpellMod(mod, false);
        _mods.clear();
    }

    TestPlayer* Caster() const { return _caster; }

    SpellInfo* TestSpell = nullptr; // owned by sSpellMgr

private:
    TestPlayer* _caster = nullptr;
    std::vector<SpellModifier*> _mods;
};
}

// Deep Freeze (30 yd) with Glyph of Deep Freeze (+10 yd) and Arctic Reach (+20%)
TEST_F(SpellModOrderTest, RangePercentModifierAppliesAfterFlatModifier)
{
    SpellRangeEntry rangeEntry{};
    rangeEntry.ID = 4;
    rangeEntry.RangeMax[0] = 30.0f;
    rangeEntry.RangeMax[1] = 30.0f;
    TestSpell->RangeEntry = &rangeEntry;

    AddSpellMod(SPELLMOD_RANGE, SPELLMOD_FLAT, 10);
    AddSpellMod(SPELLMOD_RANGE, SPELLMOD_PCT, 20);

    EXPECT_FLOAT_EQ(TestSpell->GetMaxRange(false, Caster()), 48.0f);
    TestSpell->RangeEntry = nullptr;
}

// Typhoon (30 yd radius) with Glyph of Typhoon (+10 yd) and Nature's Reach (+20%)
TEST_F(SpellModOrderTest, RadiusPercentModifierAppliesAfterFlatModifier)
{
    SpellRadiusEntry radiusEntry{};
    radiusEntry.ID = 10;
    radiusEntry.RadiusMin = 30.0f;
    radiusEntry.RadiusMax = 30.0f;
    TestSpell->Effects[EFFECT_0].RadiusEntry = &radiusEntry;

    AddSpellMod(SPELLMOD_RADIUS, SPELLMOD_FLAT, 10);
    AddSpellMod(SPELLMOD_RADIUS, SPELLMOD_PCT, 20);

    EXPECT_FLOAT_EQ(TestSpell->Effects[EFFECT_0].CalcRadius(Caster()), 48.0f);
    TestSpell->Effects[EFFECT_0].RadiusEntry = nullptr;
}

// Devotion Aura (1205 armor) with flat effect bonus (+110) and Improved Devotion Aura (+50%)
TEST_F(SpellModOrderTest, EffectPercentModifierAppliesAfterFlatModifier)
{
    AddSpellMod(SPELLMOD_EFFECT1, SPELLMOD_FLAT, 110);
    AddSpellMod(SPELLMOD_EFFECT1, SPELLMOD_PCT, 50);

    EXPECT_FLOAT_EQ(Caster()->ApplyEffectModifiers(TestSpell, EFFECT_0, 1205.0f), 1972.5f);

    // (900 + 100) - 30% must not lose one when it is cut to an integer
    AddSpellMod(SPELLMOD_EFFECT2, SPELLMOD_FLAT, 100);
    AddSpellMod(SPELLMOD_EFFECT2, SPELLMOD_PCT, -30);
    int32 amount = 900;
    Caster()->ApplySpellMod(TEST_SPELL_ID, SPELLMOD_EFFECT2, amount);
    EXPECT_EQ(amount, 700);
}

// Threat percent reductions totaling below -100% clamp the multiplier at zero
TEST_F(SpellModOrderTest, NegativePercentModifierClampsToZeroForNonCritMods)
{
    AddSpellMod(SPELLMOD_THREAT, SPELLMOD_PCT, -70);
    AddSpellMod(SPELLMOD_THREAT, SPELLMOD_PCT, -60);

    float threat = 100.0f;
    Caster()->ApplySpellMod(TEST_SPELL_ID, SPELLMOD_THREAT, threat);

    EXPECT_FLOAT_EQ(threat, 0.0f);
}

// Holy Light (1274 mana) under Divine Illumination (-50%) with Soul Preserver (-800) or Libram of Renewal (-113)
TEST_F(SpellModOrderTest, SchoolCostMultiplierAppliesBeforeFlatSpellCostMod)
{
    TestSpell->PowerType = POWER_MANA;
    TestSpell->ManaCost = 1274;
    TestSpell->SchoolMask = SPELL_SCHOOL_MASK_HOLY;
    Caster()->SetFloatValue(static_cast<uint16>(UNIT_FIELD_POWER_COST_MULTIPLIER) + SPELL_SCHOOL_HOLY, -0.5f);

    AddSpellMod(SPELLMOD_COST, SPELLMOD_FLAT, -800);
    EXPECT_EQ(TestSpell->CalcPowerCost(Caster(), SPELL_SCHOOL_MASK_HOLY), 0);

    ClearSpellMods();
    AddSpellMod(SPELLMOD_COST, SPELLMOD_FLAT, -113);
    EXPECT_EQ(TestSpell->CalcPowerCost(Caster(), SPELL_SCHOOL_MASK_HOLY), 524);
}

// Multi-school spell (Fire | Frost) picks the lowest school flat modifier and school multiplier across its school mask
TEST_F(SpellModOrderTest, MultiSchoolCostUsesMinimumSchoolModifierAndMultiplier)
{
    TestSpell->PowerType = POWER_MANA;
    TestSpell->ManaCost = 457;
    TestSpell->SchoolMask = SPELL_SCHOOL_MASK_FIRE | SPELL_SCHOOL_MASK_FROST;

    Caster()->SetInt32Value(static_cast<uint16>(UNIT_FIELD_POWER_COST_MODIFIER) + SPELL_SCHOOL_FROST, -100);
    Caster()->SetFloatValue(static_cast<uint16>(UNIT_FIELD_POWER_COST_MULTIPLIER) + SPELL_SCHOOL_FROST, -0.5f);

    // (457 - 100) * 0.5 = 178.5, the client rounds halves to the even number
    EXPECT_EQ(TestSpell->CalcPowerCost(Caster(), TestSpell->GetSchoolMask()), 178);

    // (459 - 100) * 0.5 = 179.5
    TestSpell->ManaCost = 459;
    EXPECT_EQ(TestSpell->CalcPowerCost(Caster(), TestSpell->GetSchoolMask()), 180);
}
