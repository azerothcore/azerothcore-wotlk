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

// Game headers first: IntegrationTestFixture.h has using namespace testing, whose Field/Optional clash with them
#include "DBCStructure.h"
#include "Player.h"
#include "SharedDefines.h"
#include "SpellAuraDefines.h"
#include "SpellAuraEffects.h"
#include "SpellAuras.h"
#include "SpellInfo.h"
#include "Unit.h"
#include "UpdateFields.h"
#include "IntegrationTestFixture.h"
#include "SpellInfoTestHelper.h"
#include <gtest/gtest.h>
#include <memory>

namespace
{
constexpr uint32 SPELL_STAMINA_BUFF = 99751;
constexpr uint32 SPELL_ARMOR_CHARGES_BUFF = 99752;

constexpr int32 SHORT_DURATION_MS = 30 * IN_MILLISECONDS;
constexpr int32 LONG_DURATION_MS = 60 * IN_MILLISECONDS;

class SpellstealRefreshTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        _duration.Duration[0] = LONG_DURATION_MS;
        _duration.Duration[1] = LONG_DURATION_MS;
        _duration.Duration[2] = LONG_DURATION_MS;

        _staminaBuff = SpellInfoBuilder()
            .WithId(SPELL_STAMINA_BUFF)
            .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_MOD_STAT)
            .WithEffectBasePoints(EFFECT_0, 100)
            .WithEffectMiscValue(EFFECT_0, STAT_STAMINA)
            .BuildUnique();
        _staminaBuff->Dispel = DISPEL_MAGIC;
        _staminaBuff->DurationEntry = &_duration;

        _armorChargesBuff = SpellInfoBuilder()
            .WithId(SPELL_ARMOR_CHARGES_BUFF)
            .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_MOD_RESISTANCE)
            .WithEffectBasePoints(EFFECT_0, 1000)
            .WithEffectMiscValue(EFFECT_0, SPELL_SCHOOL_MASK_NORMAL)
            .BuildUnique();
        _armorChargesBuff->Dispel = DISPEL_MAGIC;
        _armorChargesBuff->DurationEntry = &_duration;
        _armorChargesBuff->ProcCharges = 20;

        _stealer = CreateTestPlayer(9851, "Stealer");
        _stealer->SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_MAGE);
        _stealer->SetLevel(80);
        _stealer->SetCanModifyStats(true);
        _stealer->SetCreateStat(STAT_STAMINA, 300.0f);
        _stealer->UpdateStats(STAT_STAMINA);
        _stealer->HandleStatFlatModifier(UNIT_MOD_ARMOR, BASE_VALUE, 2000.0f, true);

        _victimA = CreateTestCreature(9852, 6, TEST_FACTION_HOSTILE_TO_ALL);
        _victimA->SetLevel(80);
        _victimB = CreateTestCreature(9853, 6, TEST_FACTION_HOSTILE_TO_ALL);
        _victimB->SetLevel(80);
        GetTestMap()->GetObjectsStore().Insert<Creature>(_victimA->GetGUID(), _victimA);
        GetTestMap()->GetObjectsStore().Insert<Creature>(_victimB->GetGUID(), _victimB);
    }

    void TearDown() override
    {
        _stealer->RemoveAllAuras();
        _victimA->RemoveAllAuras();
        _victimB->RemoveAllAuras();
        GetTestMap()->GetObjectsStore().Remove<Creature>(_victimA->GetGUID());
        GetTestMap()->GetObjectsStore().Remove<Creature>(_victimB->GetGUID());
        IntegrationTestFixture::TearDown();
    }

    Aura* ApplyCustomBuff(Unit* victim, SpellInfo const* spellInfo, int32 amount, int32 durationMs, uint8 charges = 0)
    {
        Aura* aura = victim->AddAura(spellInfo, MAX_EFFECT_MASK, victim);
        if (!aura)
            return nullptr;

        aura->SetMaxDuration(durationMs);
        aura->SetDuration(durationMs);
        if (charges)
            aura->SetCharges(charges);

        if (AuraEffect* eff = aura->GetEffect(EFFECT_0))
            eff->ChangeAmount(amount);

        return aura;
    }

    TestPlayer* Stealer() const { return _stealer; }
    TestCreature* VictimA() const { return _victimA; }
    TestCreature* VictimB() const { return _victimB; }
    SpellInfo const* StaminaBuff() const { return _staminaBuff.get(); }
    SpellInfo const* ArmorChargesBuff() const { return _armorChargesBuff.get(); }

private:
    SpellDurationEntry _duration{};
    std::unique_ptr<SpellInfo> _staminaBuff;
    std::unique_ptr<SpellInfo> _armorChargesBuff;
    TestPlayer* _stealer = nullptr;
    TestCreature* _victimA = nullptr;
    TestCreature* _victimB = nullptr;
};
}

// cppcheck-suppress syntaxError
TEST_F(SpellstealRefreshTest, StatBuffRefreshUpdatesStatWithoutLeak)
{
    int32 const baseStamina = int32(Stealer()->GetStat(STAT_STAMINA));

    ASSERT_NE(ApplyCustomBuff(VictimA(), StaminaBuff(), 200, SHORT_DURATION_MS), nullptr);
    VictimA()->RemoveAurasDueToSpellBySteal(SPELL_STAMINA_BUFF, VictimA()->GetGUID(), Stealer());

    Aura* stolen = Stealer()->GetAura(SPELL_STAMINA_BUFF, Stealer()->GetGUID());
    ASSERT_NE(stolen, nullptr);
    ASSERT_NE(stolen->GetEffect(EFFECT_0), nullptr);
    EXPECT_EQ(stolen->GetEffect(EFFECT_0)->GetAmount(), 200);
    EXPECT_EQ(stolen->GetDuration(), SHORT_DURATION_MS);
    EXPECT_EQ(stolen->GetMaxDuration(), SHORT_DURATION_MS);
    EXPECT_EQ(int32(Stealer()->GetStat(STAT_STAMINA)), baseStamina + 200);

    ASSERT_NE(ApplyCustomBuff(VictimB(), StaminaBuff(), 300, LONG_DURATION_MS), nullptr);
    VictimB()->RemoveAurasDueToSpellBySteal(SPELL_STAMINA_BUFF, VictimB()->GetGUID(), Stealer());

    stolen = Stealer()->GetAura(SPELL_STAMINA_BUFF, Stealer()->GetGUID());
    ASSERT_NE(stolen, nullptr);
    ASSERT_NE(stolen->GetEffect(EFFECT_0), nullptr);
    EXPECT_EQ(stolen->GetEffect(EFFECT_0)->GetAmount(), 300);
    EXPECT_FALSE(stolen->GetEffect(EFFECT_0)->CanBeRecalculated());
    EXPECT_EQ(stolen->GetDuration(), LONG_DURATION_MS);
    EXPECT_EQ(stolen->GetMaxDuration(), LONG_DURATION_MS);
    EXPECT_EQ(int32(Stealer()->GetStat(STAT_STAMINA)), baseStamina + 300);

    Stealer()->RemoveAurasDueToSpell(SPELL_STAMINA_BUFF);
    EXPECT_EQ(int32(Stealer()->GetStat(STAT_STAMINA)), baseStamina);
    EXPECT_EQ(int32(Stealer()->GetPosStat(STAT_STAMINA)), 0);
    EXPECT_EQ(int32(Stealer()->GetNegStat(STAT_STAMINA)), 0);
}

TEST_F(SpellstealRefreshTest, ResistanceBuffWithChargesRefreshUpdatesArmorAndCharges)
{
    uint32 const baseArmor = Stealer()->GetArmor();

    ASSERT_NE(ApplyCustomBuff(VictimA(), ArmorChargesBuff(), 1450, SHORT_DURATION_MS, 10), nullptr);
    VictimA()->RemoveAurasDueToSpellBySteal(SPELL_ARMOR_CHARGES_BUFF, VictimA()->GetGUID(), Stealer());

    Aura* stolen = Stealer()->GetAura(SPELL_ARMOR_CHARGES_BUFF, Stealer()->GetGUID());
    ASSERT_NE(stolen, nullptr);
    ASSERT_NE(stolen->GetEffect(EFFECT_0), nullptr);
    EXPECT_EQ(stolen->GetEffect(EFFECT_0)->GetAmount(), 1450);
    EXPECT_EQ(stolen->GetCharges(), 10u);
    EXPECT_EQ(Stealer()->GetArmor(), baseArmor + 1450u);

    ASSERT_NE(ApplyCustomBuff(VictimB(), ArmorChargesBuff(), 1600, LONG_DURATION_MS, 12), nullptr);
    VictimB()->RemoveAurasDueToSpellBySteal(SPELL_ARMOR_CHARGES_BUFF, VictimB()->GetGUID(), Stealer());

    stolen = Stealer()->GetAura(SPELL_ARMOR_CHARGES_BUFF, Stealer()->GetGUID());
    ASSERT_NE(stolen, nullptr);
    ASSERT_NE(stolen->GetEffect(EFFECT_0), nullptr);
    EXPECT_EQ(stolen->GetEffect(EFFECT_0)->GetAmount(), 1600);
    EXPECT_FALSE(stolen->GetEffect(EFFECT_0)->CanBeRecalculated());
    EXPECT_EQ(stolen->GetCharges(), 12u);
    EXPECT_EQ(stolen->GetDuration(), LONG_DURATION_MS);
    EXPECT_EQ(stolen->GetMaxDuration(), LONG_DURATION_MS);
    EXPECT_EQ(Stealer()->GetArmor(), baseArmor + 1600u);

    Stealer()->RemoveAurasDueToSpell(SPELL_ARMOR_CHARGES_BUFF);
    EXPECT_EQ(Stealer()->GetArmor(), baseArmor);
}
