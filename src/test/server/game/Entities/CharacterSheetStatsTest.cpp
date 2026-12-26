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
#include "Player.h"
#include "ScriptDefines/PlayerScript.h"
#include "SpellAuras.h"
#include "SpellInfoTestHelper.h"
#include "IntegrationTestFixture.h"
#include <gtest/gtest.h>
#include <limits>

namespace
{
void ConfigureWarrior(Player* player, uint8 level)
{
    player->SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_WARRIOR);
    player->SetLevel(level);
    player->SetCanModifyStats(true);
    player->SetCanParry(true);
    player->SetStat(STAT_STRENGTH, 100);
    player->SetStat(STAT_AGILITY, 100);
    player->SetStat(STAT_STAMINA, 100);
    player->SetStat(STAT_INTELLECT, 50);
    player->SetStat(STAT_SPIRIT, 50);
}

void ConfigureCaster(Player* player, uint8 level)
{
    player->SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_MAGE);
    player->SetLevel(level);
    player->SetCanModifyStats(true);
}

class AttackPowerHookMod : public PlayerScript
{
public:
    AttackPowerHookMod()
        : PlayerScript("CharacterSheetStatsAPHookMod", { PLAYERHOOK_ON_AFTER_UPDATE_ATTACK_POWER_AND_DAMAGE }) { }

    void OnPlayerAfterUpdateAttackPowerAndDamage(Player* /*player*/, float& /*level*/, float& /*base_attPower*/,
        float& attPowerMod, float& /*attPowerMultiplier*/, bool /*ranged*/) override
    {
        if (Active)
            attPowerMod += Delta;
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new AttackPowerHookMod();
    }

    inline static AttackPowerHookMod* Instance = nullptr;
    inline static bool Active = false;
    inline static float Delta = 0.0f;
};

int16 GetAttackPowerModPosField(Unit const* unit, bool ranged = false)
{
    uint16 field = ranged ? UNIT_FIELD_RANGED_ATTACK_POWER_MODS : UNIT_FIELD_ATTACK_POWER_MODS;
    return static_cast<int16>(unit->GetUInt16Value(field, 0));
}

int16 GetAttackPowerModNegField(Unit const* unit, bool ranged = false)
{
    uint16 field = ranged ? UNIT_FIELD_RANGED_ATTACK_POWER_MODS : UNIT_FIELD_ATTACK_POWER_MODS;
    return static_cast<int16>(unit->GetUInt16Value(field, 1));
}

class CharacterSheetStatsTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        AttackPowerHookMod::EnsureRegistered();
        AttackPowerHookMod::Active = false;
        AttackPowerHookMod::Delta = 0.0f;
    }

    void TearDown() override
    {
        AttackPowerHookMod::Active = false;
        AttackPowerHookMod::Delta = 0.0f;
        IntegrationTestFixture::TearDown();
    }
};
} // namespace

TEST_F(CharacterSheetStatsTest, DodgeAndParryWriteDiminishedValues)
{
    TestPlayer* player = CreateTestPlayer();
    ConfigureWarrior(player, 1);

    // With no DBC combat rating table loaded, GetRatingMultiplier falls back to 1.0f,
    // so raw combat rating values map 1:1 to diminishable percentages.
    player->SetUInt32Value(static_cast<uint16>(PLAYER_FIELD_COMBAT_RATING_1) + CR_DODGE, 30);
    player->SetUInt32Value(static_cast<uint16>(PLAYER_FIELD_COMBAT_RATING_1) + CR_PARRY, 20);

    player->UpdateDodgePercentage();
    player->UpdateParryPercentage();

    // Warrior DR constants: k = 0.9560, dodge_cap = 88.129021, parry_cap = 47.003525.
    // Level 1 has max defense skill 5 and current skill 0, contributing -5 * 0.04 = -0.2% nondiminishing.
    float const k = 0.9560f;
    float const dodgeCap = 88.129021f;
    float const parryCap = 47.003525f;
    float const expectedDodge = -0.2f + (30.0f * dodgeCap / (30.0f + dodgeCap * k));
    float const expectedParry = 4.8f + (20.0f * parryCap / (20.0f + parryCap * k));

    EXPECT_NEAR(player->GetRealDodge(), expectedDodge, 1e-4f);
    EXPECT_NEAR(player->GetFloatValue(PLAYER_DODGE_PERCENTAGE), expectedDodge, 1e-4f);
    EXPECT_FLOAT_EQ(player->GetFloatValue(PLAYER_DODGE_PERCENTAGE), player->GetRealDodge());

    EXPECT_NEAR(player->GetRealParry(), expectedParry, 1e-4f);
    EXPECT_NEAR(player->GetFloatValue(PLAYER_PARRY_PERCENTAGE), expectedParry, 1e-4f);
    EXPECT_FLOAT_EQ(player->GetFloatValue(PLAYER_PARRY_PERCENTAGE), player->GetRealParry());
}

TEST_F(CharacterSheetStatsTest, SpellPowerNegativeAuraNotDoubleCountedOnRecalc)
{
    TestPlayer* player = CreateTestPlayer();
    ConfigureCaster(player, 80);
    player->ApplySpellPowerBonus(500, true);

    auto debuffInfo = SpellInfoBuilder()
        .WithId(9050132)
        .WithEffect(0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_MOD_DAMAGE_DONE)
        .WithEffectBasePoints(0, -225)
        .WithEffectMiscValue(0, SPELL_SCHOOL_MASK_MAGIC)
        .BuildUnique();

    Aura* debuff = player->AddAura(debuffInfo.get(), MAX_EFFECT_MASK, player);
    ASSERT_NE(debuff, nullptr);

    // Trigger a stat recalculation while the debuff is active (e.g. Arcane Intellect / UpdateStats).
    player->UpdateSpellDamageAndHealingBonus();

    for (uint16 i = SPELL_SCHOOL_HOLY; i < MAX_SPELL_SCHOOL; ++i)
    {
        int32 const pos = player->GetInt32Value(PLAYER_FIELD_MOD_DAMAGE_DONE_POS + i);
        int32 const neg = player->GetInt32Value(PLAYER_FIELD_MOD_DAMAGE_DONE_NEG + i);
        EXPECT_EQ(pos, 500);
        EXPECT_EQ(neg, -225);
        EXPECT_EQ(pos + neg, 275);
    }

    // Removing the debuff must restore full spell power without needing another recalculation.
    debuff->Remove();

    for (uint16 i = SPELL_SCHOOL_HOLY; i < MAX_SPELL_SCHOOL; ++i)
    {
        int32 const pos = player->GetInt32Value(PLAYER_FIELD_MOD_DAMAGE_DONE_POS + i);
        int32 const neg = player->GetInt32Value(PLAYER_FIELD_MOD_DAMAGE_DONE_NEG + i);
        EXPECT_EQ(pos, 500);
        EXPECT_EQ(neg, 0);
        EXPECT_EQ(pos + neg, 500);
    }
}

TEST_F(CharacterSheetStatsTest, SpellPowerNegativeAuraMatchesSpellBaseDamageFilter)
{
    TestPlayer* player = CreateTestPlayer();
    ConfigureCaster(player, 80);
    player->ApplySpellPowerBonus(500, true);

    // An aura with EquippedItemClass != -1 is ignored by SpellBaseDamageBonusDone,
    // so UpdateSpellDamageAndHealingBonus must not place it in NEG either.
    auto itemRestrictedInfo = SpellInfoBuilder()
        .WithId(9050133)
        .WithEffect(0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_MOD_DAMAGE_DONE)
        .WithEffectBasePoints(0, -100)
        .WithEffectMiscValue(0, SPELL_SCHOOL_MASK_FIRE)
        .BuildUnique();
    itemRestrictedInfo->EquippedItemClass = ITEM_CLASS_WEAPON;

    Aura* restricted = player->AddAura(itemRestrictedInfo.get(), MAX_EFFECT_MASK, player);
    ASSERT_NE(restricted, nullptr);

    EXPECT_EQ(player->GetInt32Value(static_cast<uint16>(PLAYER_FIELD_MOD_DAMAGE_DONE_POS) + SPELL_SCHOOL_FIRE), 500);
    EXPECT_EQ(player->GetInt32Value(static_cast<uint16>(PLAYER_FIELD_MOD_DAMAGE_DONE_NEG) + SPELL_SCHOOL_FIRE), 0);

    player->UpdateSpellDamageAndHealingBonus();

    EXPECT_EQ(player->GetInt32Value(static_cast<uint16>(PLAYER_FIELD_MOD_DAMAGE_DONE_POS) + SPELL_SCHOOL_FIRE), 500);
    EXPECT_EQ(player->GetInt32Value(static_cast<uint16>(PLAYER_FIELD_MOD_DAMAGE_DONE_NEG) + SPELL_SCHOOL_FIRE), 0);

    restricted->Remove();

    EXPECT_EQ(player->GetInt32Value(static_cast<uint16>(PLAYER_FIELD_MOD_DAMAGE_DONE_POS) + SPELL_SCHOOL_FIRE), 500);
    EXPECT_EQ(player->GetInt32Value(static_cast<uint16>(PLAYER_FIELD_MOD_DAMAGE_DONE_NEG) + SPELL_SCHOOL_FIRE), 0);
}

TEST_F(CharacterSheetStatsTest, PlayerMeleeAttackPowerModsSplitPosNeg)
{
    TestPlayer* player = CreateTestPlayer();
    ConfigureWarrior(player, 80);
    player->UpdateAttackPowerAndDamage(false);

    int32 const baseAp = player->GetInt32Value(UNIT_FIELD_ATTACK_POWER);
    ASSERT_GT(baseAp, 0);
    EXPECT_EQ(GetAttackPowerModPosField(player, false), 0);
    EXPECT_EQ(GetAttackPowerModNegField(player, false), 0);
    EXPECT_FLOAT_EQ(player->GetTotalAttackPowerValue(BASE_ATTACK), static_cast<float>(baseAp));

    auto buffInfo = SpellInfoBuilder()
        .WithId(9047436)
        .WithEffect(0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_MOD_ATTACK_POWER)
        .WithEffectBasePoints(0, 548)
        .BuildUnique();

    auto debuffInfo = SpellInfoBuilder()
        .WithId(9047437)
        .WithEffect(0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_MOD_ATTACK_POWER)
        .WithEffectBasePoints(0, -410)
        .BuildUnique();

    Aura* buff = player->AddAura(buffInfo.get(), MAX_EFFECT_MASK, player);
    ASSERT_NE(buff, nullptr);
    Aura* debuff = player->AddAura(debuffInfo.get(), MAX_EFFECT_MASK, player);
    ASSERT_NE(debuff, nullptr);

    EXPECT_EQ(GetAttackPowerModPosField(player, false), 548);
    EXPECT_EQ(GetAttackPowerModNegField(player, false), -410);
    EXPECT_FLOAT_EQ(player->GetTotalAttackPowerValue(BASE_ATTACK), static_cast<float>(baseAp + 548 - 410));

    // Remove positive buff -> net negative mod (-410) must sit in neg half, pos half 0.
    buff->Remove();

    EXPECT_EQ(GetAttackPowerModPosField(player, false), 0);
    EXPECT_EQ(GetAttackPowerModNegField(player, false), -410);
    EXPECT_FLOAT_EQ(player->GetTotalAttackPowerValue(BASE_ATTACK),
        static_cast<float>(std::max(0, baseAp - 410)));

    debuff->Remove();

    EXPECT_EQ(GetAttackPowerModPosField(player, false), 0);
    EXPECT_EQ(GetAttackPowerModNegField(player, false), 0);
    EXPECT_FLOAT_EQ(player->GetTotalAttackPowerValue(BASE_ATTACK), static_cast<float>(baseAp));
}

TEST_F(CharacterSheetStatsTest, PlayerRangedAttackPowerModsSplitPosNeg)
{
    TestPlayer* player = CreateTestPlayer();
    ConfigureWarrior(player, 80);
    player->UpdateAttackPowerAndDamage(true);

    int32 const baseRap = player->GetInt32Value(UNIT_FIELD_RANGED_ATTACK_POWER);

    auto buffInfo = SpellInfoBuilder()
        .WithId(9047438)
        .WithEffect(0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_MOD_RANGED_ATTACK_POWER)
        .WithEffectBasePoints(0, 320)
        .BuildUnique();

    auto debuffInfo = SpellInfoBuilder()
        .WithId(9047439)
        .WithEffect(0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_MOD_RANGED_ATTACK_POWER)
        .WithEffectBasePoints(0, -150)
        .BuildUnique();

    Aura* buff = player->AddAura(buffInfo.get(), MAX_EFFECT_MASK, player);
    ASSERT_NE(buff, nullptr);
    Aura* debuff = player->AddAura(debuffInfo.get(), MAX_EFFECT_MASK, player);
    ASSERT_NE(debuff, nullptr);

    EXPECT_EQ(GetAttackPowerModPosField(player, true), 320);
    EXPECT_EQ(GetAttackPowerModNegField(player, true), -150);
    EXPECT_FLOAT_EQ(player->GetTotalAttackPowerValue(RANGED_ATTACK),
        static_cast<float>(std::max(0, baseRap + 320 - 150)));

    buff->Remove();
    EXPECT_EQ(GetAttackPowerModPosField(player, true), 0);
    EXPECT_EQ(GetAttackPowerModNegField(player, true), -150);
    EXPECT_FLOAT_EQ(player->GetTotalAttackPowerValue(RANGED_ATTACK),
        static_cast<float>(std::max(0, baseRap - 150)));

    debuff->Remove();
    EXPECT_EQ(GetAttackPowerModPosField(player, true), 0);
    EXPECT_EQ(GetAttackPowerModNegField(player, true), 0);
}

TEST_F(CharacterSheetStatsTest, CreatureAttackPowerModsSplitPosNeg)
{
    TestCreature* creature = CreateTestCreature(100, 99010, TEST_FACTION_HOSTILE_TO_ALL);
    creature->SetCanModifyStats(true);
    creature->SetStatFlatModifier(UNIT_MOD_ATTACK_POWER, BASE_VALUE, 1000.0f);

    creature->HandleStatFlatModifier(UNIT_MOD_ATTACK_POWER, TOTAL_VALUE, 500.0f, true);
    creature->HandleStatFlatModifier(UNIT_MOD_ATTACK_POWER, TOTAL_VALUE, -300.0f, true);

    EXPECT_EQ(GetAttackPowerModPosField(creature, false), 500);
    EXPECT_EQ(GetAttackPowerModNegField(creature, false), -300);
    EXPECT_FLOAT_EQ(creature->GetTotalAttackPowerValue(BASE_ATTACK), 1200.0f);

    creature->HandleStatFlatModifier(UNIT_MOD_ATTACK_POWER, TOTAL_VALUE, 500.0f, false);

    EXPECT_EQ(GetAttackPowerModPosField(creature, false), 0);
    EXPECT_EQ(GetAttackPowerModNegField(creature, false), -300);
    EXPECT_FLOAT_EQ(creature->GetTotalAttackPowerValue(BASE_ATTACK), 700.0f);
}

TEST_F(CharacterSheetStatsTest, AttackPowerModsClampToInt16)
{
    TestCreature* creature = CreateTestCreature(101, 99011, TEST_FACTION_HOSTILE_TO_ALL);
    creature->SetCanModifyStats(true);
    creature->SetStatFlatModifier(UNIT_MOD_ATTACK_POWER, BASE_VALUE, 1000.0f);

    creature->HandleStatFlatModifier(UNIT_MOD_ATTACK_POWER, TOTAL_VALUE, 40000.0f, true);
    creature->HandleStatFlatModifier(UNIT_MOD_ATTACK_POWER, TOTAL_VALUE, -40000.0f, true);

    EXPECT_EQ(GetAttackPowerModPosField(creature, false), std::numeric_limits<int16>::max());
    EXPECT_EQ(GetAttackPowerModNegField(creature, false), std::numeric_limits<int16>::min());
}

TEST_F(CharacterSheetStatsTest, PlayerAttackPowerHookDeltaPreservesTotal)
{
    TestPlayer* player = CreateTestPlayer();
    ConfigureWarrior(player, 80);
    player->HandleStatFlatModifier(UNIT_MOD_ATTACK_POWER, TOTAL_VALUE, 200.0f, true);

    AttackPowerHookMod::Active = true;
    AttackPowerHookMod::Delta = 150.0f;
    player->UpdateAttackPowerAndDamage(false);

    EXPECT_EQ(GetAttackPowerModPosField(player, false), 350);
    EXPECT_EQ(GetAttackPowerModNegField(player, false), 0);

    AttackPowerHookMod::Delta = -80.0f;
    player->UpdateAttackPowerAndDamage(false);

    EXPECT_EQ(GetAttackPowerModPosField(player, false), 200);
    EXPECT_EQ(GetAttackPowerModNegField(player, false), -80);
}

// Arcane Fortitude (rank 3) gives armor, its school mask is physical
TEST_F(CharacterSheetStatsTest, ArmorFromIntellectAddsNoHolyResistance)
{
    TestPlayer* player = CreateTestPlayer();
    ConfigureCaster(player, 80);
    player->SetStat(STAT_INTELLECT, 1000);

    auto fortitudeInfo = SpellInfoBuilder()
        .WithId(9050134)
        .WithEffect(0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_MOD_RESISTANCE_OF_STAT_PERCENT)
        .WithEffectBasePoints(0, 150)
        .WithEffectMiscValue(0, SPELL_SCHOOL_MASK_NORMAL)
        .BuildUnique();
    fortitudeInfo->Effects[EFFECT_0].MiscValueB = STAT_INTELLECT;

    Aura* fortitude = player->AddAura(fortitudeInfo.get(), MAX_EFFECT_MASK, player);
    ASSERT_NE(fortitude, nullptr);

    player->UpdateAllResistances();

    EXPECT_EQ(player->GetResistance(SPELL_SCHOOL_HOLY), 0u);

    fortitude->Remove();
}

// Intercept (20253) deals physical damage but has the magic damage class
TEST_F(CharacterSheetStatsTest, PhysicalMagicClassSpellUsesSpellCrit)
{
    TestPlayer* player = CreateTestPlayer();
    ConfigureWarrior(player, 80);
    player->SetUInt32Value(static_cast<uint16>(PLAYER_FIELD_COMBAT_RATING_1) + CR_CRIT_SPELL, 25);
    player->UpdateAllSpellCritChances();
    player->SetFloatValue(PLAYER_CRIT_PERCENTAGE, 50.0f);

    auto intercept = SpellInfoBuilder()
        .WithId(9050135)
        .WithSchoolMask(SPELL_SCHOOL_MASK_NORMAL)
        .WithDmgClass(SPELL_DAMAGE_CLASS_MAGIC)
        .WithEffect(0, SPELL_EFFECT_SCHOOL_DAMAGE)
        .BuildUnique();
    intercept->SetCritCapable(true);

    float const spellCrit = player->GetFloatValue(static_cast<uint16>(PLAYER_SPELL_CRIT_PERCENTAGE1) + SPELL_SCHOOL_FIRE);
    ASSERT_GE(spellCrit, 25.0f);
    EXPECT_FLOAT_EQ(player->SpellDoneCritChance(nullptr, intercept.get(), SPELL_SCHOOL_MASK_NORMAL, BASE_ATTACK, false),
        spellCrit);
}
