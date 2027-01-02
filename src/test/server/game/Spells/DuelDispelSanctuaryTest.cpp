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

#include "IntegrationTestFixture.h"
#include "ObjectAccessor.h"
#include "Spell.h"
#include "SpellInfoTestHelper.h"
#include <gtest/gtest.h>
#include <initializer_list>
#include <memory>

namespace
{
constexpr uint32 TEST_DISPEL_SPELL = 99601;
constexpr uint32 TEST_BUFF_SPELL   = 99602;

// Two players in a duel and their pets, all in a sanctuary and with a magic buff
class DuelDispelSanctuaryTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        DispelSpell = SpellInfoBuilder()
            .WithId(TEST_DISPEL_SPELL)
            .WithEffect(0, SPELL_EFFECT_DISPEL)
            .WithEffectImplicitTargets(0, TARGET_UNIT_TARGET_ANY)
            .WithEffectMiscValue(0, DISPEL_MAGIC)
            .BuildUnique();
        DispelSpell->AttributesEx2 |= SPELL_ATTR2_IGNORE_LINE_OF_SIGHT;
        DispelRange.RangeMax[0] = DispelRange.RangeMax[1] = 30.0f;
        DispelSpell->RangeEntry = &DispelRange;
        DispelSpell->_InitializeExplicitTargetMask();

        BuffSpell = SpellInfoBuilder()
            .WithId(TEST_BUFF_SPELL)
            .WithEffect(0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_DUMMY)
            .BuildUnique();
        BuffSpell->Dispel = DISPEL_MAGIC;
        BuffDuration.Duration[0] = BuffDuration.Duration[1] = BuffDuration.Duration[2] = -1;
        BuffSpell->DurationEntry = &BuffDuration;

        PlayerA = CreateTestPlayer(1, "DuelistA");
        PlayerB = CreateTestPlayer(2, "DuelistB");
        PlayerA->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
        PlayerB->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
        PetA = CreateTestCreature(11, 12346, TEST_FACTION_HOSTILE_TO_MONSTERS);
        PetB = CreateTestCreature(12, 12347, TEST_FACTION_HOSTILE_TO_MONSTERS);
        PetA->SetOwnerGUID(PlayerA->GetGUID());
        PetB->SetOwnerGUID(PlayerB->GetGUID());

        for (TestPlayer* player : { PlayerA, PlayerB })
        {
            player->SetLevel(80);
            player->SetMaxHealth(10000);
            player->SetHealth(10000);
            player->SetPhaseMask(1, false);
            ObjectAccessor::AddObject<Player>(player);
        }

        PlayerA->duel = std::make_unique<DuelInfo>(PlayerB, PlayerA, false);
        PlayerB->duel = std::make_unique<DuelInfo>(PlayerA, PlayerA, false);
        PlayerA->duel->State = PlayerB->duel->State = DUEL_STATE_IN_PROGRESS;

        for (Unit* unit : std::initializer_list<Unit*>{ PlayerA, PlayerB, PetA, PetB })
        {
            unit->SetUnitFlag(UNIT_FLAG_PLAYER_CONTROLLED);
            unit->SetByteFlag(UNIT_FIELD_BYTES_2, 1, UNIT_BYTE2_FLAG_SANCTUARY);
            ASSERT_NE(unit->AddAura(BuffSpell.get(), 0x1, unit), nullptr);
        }
    }

    void TearDown() override
    {
        for (Unit* unit : std::initializer_list<Unit*>{ PlayerA, PlayerB, PetA, PetB })
            unit->RemoveAllAuras();

        for (TestPlayer* player : { PlayerA, PlayerB })
        {
            player->duel.reset();
            ObjectAccessor::RemoveObject<Player>(player);
        }

        IntegrationTestFixture::TearDown();
    }

    SpellCastResult Dispel(Unit* caster, Unit* target)
    {
        SpellCastTargets targets;
        targets.SetUnitTarget(target);
        Spell spell(caster, DispelSpell.get(), TRIGGERED_NONE);
        spell.InitExplicitTargets(targets);
        return spell.CheckCast(true);
    }

    std::unique_ptr<SpellInfo> DispelSpell;
    std::unique_ptr<SpellInfo> BuffSpell;
    SpellRangeEntry DispelRange{};
    SpellDurationEntry BuffDuration{};
    TestPlayer* PlayerA = nullptr;
    TestPlayer* PlayerB = nullptr;
    TestCreature* PetA = nullptr;
    TestCreature* PetB = nullptr;
};
}

// cppcheck-suppress syntaxError
TEST_F(DuelDispelSanctuaryTest, PetsTakePartInTheDuel)
{
    EXPECT_EQ(Dispel(PlayerA, PetB), SPELL_CAST_OK);
    EXPECT_EQ(Dispel(PetA, PlayerB), SPELL_CAST_OK);
    EXPECT_EQ(Dispel(PetA, PetB), SPELL_CAST_OK);
}
