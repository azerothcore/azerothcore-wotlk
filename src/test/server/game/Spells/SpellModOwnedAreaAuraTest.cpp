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

#include "Define.h"
#include "IntegrationTestFixture.h"
#include "Player.h"
#include "SharedDefines.h"
#include "SpellAuraDefines.h"
#include "SpellAuraEffects.h"
#include "SpellAuras.h"
#include "SpellDefines.h"
#include "SpellInfo.h"
#include "SpellInfoTestHelper.h"
#include "SpellMgr.h"
#include "TestPlayer.h"
#include "Util.h"
#include "gtest/gtest.h"

namespace
{
constexpr uint32 TEST_AREA_AURA_ID = 99320;
constexpr uint32 TEST_MODIFIER_ID = 99321;
constexpr uint32 TEST_FAMILY_FLAG = 0x40;

class SpellModOwnedAreaAuraTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        // Devotion Aura
        SpellInfo* areaAura = SpellInfoBuilder().WithId(TEST_AREA_AURA_ID).WithSpellFamilyName(SPELLFAMILY_PALADIN)
            .WithSpellFamilyFlags(TEST_FAMILY_FLAG)
            .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AREA_AURA_RAID, SPELL_AURA_DUMMY)
            .WithEffectBasePoints(EFFECT_0, 1204).WithEffectDieSides(EFFECT_0, 1).Build();
        sSpellMgr->SetSpellInfoForTest(TEST_AREA_AURA_ID, areaAura);

        // Aura Mastery
        SpellInfo* modifier = SpellInfoBuilder().WithId(TEST_MODIFIER_ID).WithSpellFamilyName(SPELLFAMILY_PALADIN)
            .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_ADD_PCT_MODIFIER)
            .WithEffectBasePoints(EFFECT_0, 99).WithEffectDieSides(EFFECT_0, 1)
            .WithEffectMiscValue(EFFECT_0, SPELLMOD_EFFECT1).Build();
        modifier->Effects[EFFECT_0].SpellClassMask = flag96(TEST_FAMILY_FLAG);
        sSpellMgr->SetSpellInfoForTest(TEST_MODIFIER_ID, modifier);

        _paladin = CreateTestPlayer();
        _areaAura = _paladin->AddAura(areaAura, 1, _paladin);
        ASSERT_NE(_areaAura, nullptr);
        _areaAura->SetMaxDuration(-1);
        _areaAura->SetDuration(-1);
        ASSERT_EQ(Amount(), 1205);
        ASSERT_TRUE(_paladin->HasAura(TEST_AREA_AURA_ID));
    }

    void TearDown() override
    {
        _paladin->RemoveAllAuras();
        sSpellMgr->SetSpellInfoForTest(TEST_AREA_AURA_ID, nullptr);
        sSpellMgr->SetSpellInfoForTest(TEST_MODIFIER_ID, nullptr);
        IntegrationTestFixture::TearDown();
    }

    int32 Amount() const { return _areaAura->GetEffect(EFFECT_0)->GetAmount(); }

    // Cyclone and Banish leave the area auras of their target without targets
    void SetBanished(bool banished)
    {
        _paladin->ModifyAuraState(AURA_STATE_BANISHED, banished);
        _areaAura->UpdateTargetMap(_paladin);
        ASSERT_EQ(_paladin->HasAura(TEST_AREA_AURA_ID), !banished);
    }

    void AddModifier() { ASSERT_NE(_paladin->AddAura(TEST_MODIFIER_ID, _paladin), nullptr); }
    void RemoveModifier() { _paladin->RemoveAurasDueToSpell(TEST_MODIFIER_ID); }

private:
    TestPlayer* _paladin = nullptr;
    Aura* _areaAura = nullptr;
};
}

TEST_F(SpellModOwnedAreaAuraTest, ModifierChangesAnAppliedAreaAura)
{
    AddModifier();
    EXPECT_EQ(Amount(), 2410);

    RemoveModifier();
    EXPECT_EQ(Amount(), 1205);
}

TEST_F(SpellModOwnedAreaAuraTest, ModifierThatEndsWhileBanishedIsRemovedFromTheAreaAura)
{
    AddModifier();
    SetBanished(true);
    RemoveModifier();
    SetBanished(false);

    EXPECT_EQ(Amount(), 1205);
}
