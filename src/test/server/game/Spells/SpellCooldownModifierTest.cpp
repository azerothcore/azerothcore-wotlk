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

// Game headers before the fixture: its `using namespace testing` makes Optional ambiguous in them
#include "GameTime.h"
#include "Player.h"
#include "SharedDefines.h"
#include "SpellDefines.h"
#include "SpellHistory.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "Util.h"
#include "IntegrationTestFixture.h"
#include "SpellInfoTestHelper.h"
#include "TestPlayer.h"
#include "gtest/gtest.h"
#include <vector>

namespace
{
constexpr uint32 TEST_SPELL_ID = 99304;
constexpr uint32 TEST_FAMILY_FLAG = 0x1;

class SpellCooldownModifierTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        GameTime::UpdateGameTimers();

        _caster = CreateTestPlayer();
        TestSpell = SpellInfoBuilder().WithId(TEST_SPELL_ID).WithSpellFamilyName(SPELLFAMILY_HUNTER)
            .WithSpellFamilyFlags(TEST_FAMILY_FLAG).Build();
        sSpellMgr->SetSpellInfoForTest(TEST_SPELL_ID, TestSpell);
    }

    void TearDown() override
    {
        for (SpellModifier* mod : _mods)
            _caster->AddSpellMod(mod, false);
        sSpellMgr->SetSpellInfoForTest(TEST_SPELL_ID, nullptr);
        IntegrationTestFixture::TearDown();
    }

    void AddCooldownModifier(SpellModType type, int32 value)
    {
        auto* mod = new SpellModifier();
        mod->op = SPELLMOD_COOLDOWN;
        mod->type = type;
        mod->value = value;
        mod->mask = flag96(TEST_FAMILY_FLAG);
        mod->spellId = TEST_SPELL_ID;
        _caster->AddSpellMod(mod, true);
        _mods.push_back(mod);
    }

    uint32 StartCooldown()
    {
        _caster->GetSpellHistory()->StartCooldown(TestSpell, 0);
        return _caster->GetSpellHistory()->GetRemainingCooldown(TestSpell);
    }

    SpellInfo* TestSpell = nullptr; // owned by sSpellMgr

private:
    TestPlayer* _caster = nullptr;
    std::vector<SpellModifier*> _mods;
};
}

// Bestial Wrath with its glyph and Longevity
TEST_F(SpellCooldownModifierTest, PercentModifierAppliesToTheReducedCooldown)
{
    TestSpell->RecoveryTime = 120000;
    AddCooldownModifier(SPELLMOD_FLAT, -20000);
    AddCooldownModifier(SPELLMOD_PCT, -30);

    EXPECT_NEAR(StartCooldown(), 70000, 1);
}

// Penance with its glyph and Aspiration
TEST_F(SpellCooldownModifierTest, PercentModifierAppliesToTheReducedCategoryCooldown)
{
    TestSpell->CategoryRecoveryTime = 12000;
    AddCooldownModifier(SPELLMOD_FLAT, -2000);
    AddCooldownModifier(SPELLMOD_PCT, -20);

    EXPECT_NEAR(StartCooldown(), 8000, 1);
}

// Charge with Juggernaut and Glyph of Rapid Charge
TEST_F(SpellCooldownModifierTest, PercentModifierAppliesToTheRaisedCooldown)
{
    TestSpell->CategoryRecoveryTime = 15000;
    AddCooldownModifier(SPELLMOD_FLAT, 5000);
    AddCooldownModifier(SPELLMOD_PCT, -7);

    EXPECT_NEAR(StartCooldown(), 18600, 1);
}
