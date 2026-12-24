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

#include "IntegrationTestFixture.h"
#include "SpellInfoTestHelper.h"
#include <gtest/gtest.h>
#include <memory>
#include <string>

namespace
{
constexpr uint32 TEST_AREA_SPELL = 99611;

class AreaEffectFreeForAllTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        AreaSpell = SpellInfoBuilder()
            .WithId(TEST_AREA_SPELL)
            .WithEffect(0, SPELL_EFFECT_SCHOOL_DAMAGE)
            .WithEffectImplicitTargets(0, TARGET_SRC_CASTER, TARGET_UNIT_SRC_AREA_ENEMY)
            .BuildUnique();

        Caster = CreateFighter(1, "Caster");
        Target = CreateFighter(2, "Target");
    }

    TestPlayer* CreateFighter(ObjectGuid::LowType guidLow, std::string const& name)
    {
        TestPlayer* player = CreateTestPlayer(guidLow, name);
        player->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
        player->SetUnitFlag(UNIT_FLAG_PLAYER_CONTROLLED);
        player->SetMaxHealth(10000);
        player->SetHealth(10000);
        player->SetPhaseMask(1, false);
        return player;
    }

    static void SetFreeForAll(Unit* unit) { unit->SetByteFlag(UNIT_FIELD_BYTES_2, 1, UNIT_BYTE2_FLAG_FFA_PVP); }

    std::unique_ptr<SpellInfo> AreaSpell;
    TestPlayer* Caster = nullptr;
    TestPlayer* Target = nullptr;
};
}

// cppcheck-suppress syntaxError
TEST_F(AreaEffectFreeForAllTest, AreaSpellHitsWithoutThePvPFlagOnlyWhenBothAreFreeForAll)
{
    SetFreeForAll(Caster);
    EXPECT_TRUE(Caster->IsAreaEffectPvPBlocked(Target, AreaSpell.get()));

    SetFreeForAll(Target);
    ASSERT_TRUE(Caster->IsValidAttackTarget(Target));
    EXPECT_FALSE(Caster->IsAreaEffectPvPBlocked(Target, AreaSpell.get()));
    EXPECT_TRUE(Caster->IsValidAttackTarget(Target, AreaSpell.get()));
}
