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
#include "DBCStores.h"
#include "DBCStructure.h"
#include "SharedDefines.h"
#include "SpellInfo.h"
#include "UnitDefines.h"
#include "IntegrationTestFixture.h"
#include "SpellInfoTestHelper.h"
#include <gtest/gtest.h>
#include <memory>

namespace
{
constexpr uint32 SPELL_SHIV = 5938;

class WeaponSpeedCostScalingTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        InstallForm(FORM_CAT, 1000);
        InstallForm(FORM_BEAR, 2500);
        InstallForm(FORM_SHADOW_DANCE, 0);
        InstallForm(FORM_STEALTH, 0);

        _shiv = SpellInfoBuilder()
            .WithId(SPELL_SHIV)
            .WithEffect(EFFECT_0, SPELL_EFFECT_WEAPON_DAMAGE)
            .BuildUnique();
        _shiv->PowerType = POWER_ENERGY;
        _shiv->ManaCost = 20;
        _shiv->AttributesEx3 |= SPELL_ATTR3_REQUIRES_OFF_HAND_WEAPON;
        _shiv->AttributesEx4 |= SPELL_ATTR4_WEAPON_SPEED_COST_SCALING;

        _rogue = CreateTestPlayer(9821, "Shivrogue");
        _rogue->SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_ROGUE);
        _rogue->SetLevel(80);
        _rogue->SetAttackTime(OFF_ATTACK, 1800);
    }

    void TearDown() override
    {
        sSpellShapeshiftFormStore.SetEntry(FORM_STEALTH, nullptr);
        sSpellShapeshiftFormStore.SetEntry(FORM_SHADOW_DANCE, nullptr);
        sSpellShapeshiftFormStore.SetEntry(FORM_BEAR, nullptr);
        sSpellShapeshiftFormStore.SetEntry(FORM_CAT, nullptr);
        IntegrationTestFixture::TearDown();
    }

    static void InstallForm(ShapeshiftForm form, uint32 attackSpeed)
    {
        auto* entry = new SpellShapeshiftFormEntry{};
        entry->ID = form;
        entry->attackSpeed = attackSpeed;
        sSpellShapeshiftFormStore.SetEntry(form, entry);
    }

    int32 ShivCost() const
    {
        return _shiv->CalcPowerCost(_rogue, SPELL_SCHOOL_MASK_NORMAL);
    }

    TestPlayer* Rogue() const { return _rogue; }

private:
    std::unique_ptr<SpellInfo> _shiv;
    TestPlayer* _rogue = nullptr;
};
}

// cppcheck-suppress syntaxError
TEST_F(WeaponSpeedCostScalingTest, ZeroSpeedFormsUseOffHandAttackTime)
{
    Rogue()->SetShapeshiftForm(FORM_STEALTH);
    EXPECT_EQ(ShivCost(), 38);

    // haste doesn't change the cost, the attack time is 1799 here
    Rogue()->ApplyAttackTimePercentMod(OFF_ATTACK, 30.0f, true);
    EXPECT_EQ(Rogue()->GetAttackTime(OFF_ATTACK), 1799u);
    EXPECT_EQ(ShivCost(), 38);
    Rogue()->ApplyAttackTimePercentMod(OFF_ATTACK, 30.0f, false);

    Rogue()->SetShapeshiftForm(FORM_SHADOW_DANCE);
    EXPECT_EQ(ShivCost(), 38);

    // Forms with their own attackSpeed still use it
    Rogue()->SetShapeshiftForm(FORM_CAT);
    EXPECT_EQ(ShivCost(), 30);

    Rogue()->SetShapeshiftForm(FORM_BEAR);
    EXPECT_EQ(ShivCost(), 45);
}
