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
#include "Creature.h"
#include "Pet.h"
#include "Player.h"
#include "ScriptDefines/PlayerScript.h"
#include "SharedDefines.h"
#include "SpellAuraDefines.h"
#include "SpellAuras.h"
#include "SpellInfo.h"
#include "SpellInfoTestHelper.h"
#include "Unit.h"
#include "UpdateFields.h"
#include "Util.h"
#include "IntegrationTestFixture.h"
#include <algorithm>
#include <gtest/gtest.h>
#include <limits>
#include <memory>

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

class TestStatPet : public Pet
{
public:
    explicit TestStatPet(Player* owner) : Pet(owner, HUNTER_PET) { }
    ~TestStatPet() override { RemoveAllAuras(); }

    void UpdateObjectVisibility(bool /*forced*/ = true, bool /*fromUpdate*/ = false) override { }
    void AddToWorld() override { Object::AddToWorld(); }
    void RemoveFromWorld() override { Object::RemoveFromWorld(); }
    void CleanupsBeforeDelete(bool /*finalCleanup*/ = true) override { }

    void InitForTest(ObjectGuid::LowType guidLow, CreatureTemplate const* tmpl)
    {
        Object::_Create(guidLow, 0, HighGuid::Pet);
        m_objectType |= TYPEMASK_UNIT;
        m_objectTypeId = TYPEID_UNIT;
        m_creatureInfo = tmpl;
        SetCanModifyStats(true);
    }
};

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

    float const spellCrit =
        player->GetFloatValue(static_cast<uint16>(PLAYER_SPELL_CRIT_PERCENTAGE1) + SPELL_SCHOOL_FIRE);
    ASSERT_GE(spellCrit, 25.0f);
    EXPECT_FLOAT_EQ(player->SpellDoneCritChance(nullptr, intercept.get(), SPELL_SCHOOL_MASK_NORMAL, BASE_ATTACK, false),
        spellCrit);
}

TEST_F(CharacterSheetStatsTest, MaxHealthModifierTracksHealthPercentAuras)
{
    TestPlayer* player = CreateTestPlayer();
    ConfigureWarrior(player, 80);
    player->SetCreateHealth(8121);
    player->SetCreateStat(STAT_STAMINA, 200.0f);
    player->UpdateStats(STAT_STAMINA);

    EXPECT_FLOAT_EQ(player->GetFloatValue(UNIT_FIELD_MAXHEALTHMODIFIER), 0.0f);
    uint32 const baseMaxHealth = player->GetMaxHealth();
    ASSERT_GT(baseMaxHealth, 0u);

    auto plus30Info = SpellInfoBuilder()
        .WithId(9050140)
        .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_MOD_INCREASE_HEALTH_PERCENT)
        .WithEffectBasePoints(EFFECT_0, 30)
        .BuildUnique();

    auto minus10Info = SpellInfoBuilder()
        .WithId(9050141)
        .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_MOD_INCREASE_HEALTH_PERCENT)
        .WithEffectBasePoints(EFFECT_0, -10)
        .BuildUnique();

    auto baseHealthPctInfo = SpellInfoBuilder()
        .WithId(9050142)
        .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_MOD_BASE_HEALTH_PCT)
        .WithEffectBasePoints(EFFECT_0, 5)
        .BuildUnique();

    Aura* plus30 = player->AddAura(plus30Info.get(), MAX_EFFECT_MASK, player);
    ASSERT_NE(plus30, nullptr);
    EXPECT_NEAR(player->GetFloatValue(UNIT_FIELD_MAXHEALTHMODIFIER), 0.30f, 1e-5f);

    Aura* minus10 = player->AddAura(minus10Info.get(), MAX_EFFECT_MASK, player);
    ASSERT_NE(minus10, nullptr);
    EXPECT_NEAR(player->GetFloatValue(UNIT_FIELD_MAXHEALTHMODIFIER), 1.30f * 0.90f - 1.0f, 1e-5f);

    plus30->Remove();
    EXPECT_NEAR(player->GetFloatValue(UNIT_FIELD_MAXHEALTHMODIFIER), -0.10f, 1e-5f);

    minus10->Remove();
    EXPECT_FLOAT_EQ(player->GetFloatValue(UNIT_FIELD_MAXHEALTHMODIFIER), 0.0f);

    // Base health percent (Tauren Endurance) does not scale Stamina health and must not change MaxHealthModifier.
    Aura* basePct = player->AddAura(baseHealthPctInfo.get(), MAX_EFFECT_MASK, player);
    ASSERT_NE(basePct, nullptr);
    EXPECT_FLOAT_EQ(player->GetFloatValue(UNIT_FIELD_MAXHEALTHMODIFIER), 0.0f);
    basePct->Remove();

    // Pet (Guardian): stacked +5% and +2% health percent auras yield 1.05 * 1.02 - 1 = 0.071.
    auto petPlus5Info = SpellInfoBuilder()
        .WithId(9050143)
        .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_MOD_INCREASE_HEALTH_PERCENT)
        .WithEffectBasePoints(EFFECT_0, 5)
        .BuildUnique();

    auto petPlus2Info = SpellInfoBuilder()
        .WithId(9050144)
        .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_MOD_INCREASE_HEALTH_PERCENT)
        .WithEffectBasePoints(EFFECT_0, 2)
        .BuildUnique();

    auto petTemplate = std::make_unique<CreatureTemplate>();
    auto pet = std::make_unique<TestStatPet>(player);
    pet->InitForTest(90501, petTemplate.get());
    pet->SetStatFlatModifier(UNIT_MOD_HEALTH, BASE_VALUE, 5013.0f);
    pet->SetCreateStat(STAT_STAMINA, 317.0f);
    pet->UpdateMaxHealth();
    EXPECT_FLOAT_EQ(pet->GetFloatValue(UNIT_FIELD_MAXHEALTHMODIFIER), 0.0f);

    Aura* petPlus5 = pet->AddAura(petPlus5Info.get(), MAX_EFFECT_MASK, pet.get());
    Aura* petPlus2 = pet->AddAura(petPlus2Info.get(), MAX_EFFECT_MASK, pet.get());
    ASSERT_NE(petPlus5, nullptr);
    ASSERT_NE(petPlus2, nullptr);
    EXPECT_NEAR(pet->GetFloatValue(UNIT_FIELD_MAXHEALTHMODIFIER), 1.05f * 1.02f - 1.0f, 1e-5f);
    petPlus2->Remove();
    petPlus5->Remove();
}

TEST_F(CharacterSheetStatsTest, StatBuffModsIncludeEnchantsAndPercentStatDeltas)
{
    TestPlayer* player = CreateTestPlayer();
    ConfigureWarrior(player, 80);
    player->SetCreateStat(STAT_STRENGTH, 150.0f);
    player->SetCreateStat(STAT_INTELLECT, 34.0f);
    player->UpdateStats(STAT_STRENGTH);
    player->UpdateStats(STAT_INTELLECT);

    auto bokInfo = SpellInfoBuilder()
        .WithId(9050150)
        .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_MOD_TOTAL_STAT_PERCENTAGE)
        .WithEffectBasePoints(EFFECT_0, 10)
        .WithEffectMiscValue(EFFECT_0, -1)
        .BuildUnique();

    auto minus15Info = SpellInfoBuilder()
        .WithId(9050151)
        .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_MOD_TOTAL_STAT_PERCENTAGE)
        .WithEffectBasePoints(EFFECT_0, -15)
        .WithEffectMiscValue(EFFECT_0, -1)
        .BuildUnique();

    auto resSicknessInfo = SpellInfoBuilder()
        .WithId(9050152)
        .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_MOD_PERCENT_STAT)
        .WithEffectBasePoints(EFFECT_0, -75)
        .WithEffectMiscValue(EFFECT_0, -1)
        .BuildUnique();

    auto flatBuffInfo = SpellInfoBuilder()
        .WithId(9050153)
        .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_MOD_STAT)
        .WithEffectBasePoints(EFFECT_0, 37)
        .WithEffectMiscValue(EFFECT_0, STAT_STRENGTH)
        .BuildUnique();

    auto flatDebuffInfo = SpellInfoBuilder()
        .WithId(9050154)
        .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_MOD_STAT)
        .WithEffectBasePoints(EFFECT_0, -20)
        .WithEffectMiscValue(EFFECT_0, STAT_STRENGTH)
        .BuildUnique();

    // Naked + Blessing of Kings (+10%): base stat stays 150, +15 goes to posStat.
    Aura* bok = player->AddAura(bokInfo.get(), MAX_EFFECT_MASK, player);
    ASSERT_NE(bok, nullptr);
    EXPECT_EQ(int32(player->GetStat(STAT_STRENGTH)), 165);
    EXPECT_EQ(int32(player->GetPosStat(STAT_STRENGTH)), 15);
    EXPECT_EQ(int32(player->GetNegStat(STAT_STRENGTH)), 0);
    bok->Remove();

    // Item (+315 BASE_VALUE) + gem/enchant (+20 TOTAL_VALUE) without buffs.
    player->HandleStatFlatModifier(UNIT_MOD_STAT_STRENGTH, BASE_VALUE, 315.0f, true);
    player->HandleStatFlatModifier(UNIT_MOD_STAT_STRENGTH, TOTAL_VALUE, 20.0f, true);
    EXPECT_EQ(int32(player->GetStat(STAT_STRENGTH)), 485);
    EXPECT_EQ(int32(player->GetPosStat(STAT_STRENGTH)), 335);
    EXPECT_EQ(int32(player->GetNegStat(STAT_STRENGTH)), 0);

    // Item + gem + Blessing of Kings (+10%): 485 * 1.1 = 533.5 -> 533, base = 533 - 383 = 150.
    bok = player->AddAura(bokInfo.get(), MAX_EFFECT_MASK, player);
    ASSERT_NE(bok, nullptr);
    EXPECT_EQ(int32(player->GetStat(STAT_STRENGTH)), 533);
    EXPECT_EQ(int32(player->GetPosStat(STAT_STRENGTH)), 383);
    EXPECT_EQ(int32(player->GetNegStat(STAT_STRENGTH)), 0);
    bok->Remove();

    // Remove gem, keep item (+315), apply -15% total stat debuff: 465 * 0.85 = 395.25 -> 395.
    // Retail keeps posStat=315 and puts -70 in negStat so 395 - 315 - (-70) = 150.
    player->HandleStatFlatModifier(UNIT_MOD_STAT_STRENGTH, TOTAL_VALUE, 20.0f, false);
    Aura* minus15 = player->AddAura(minus15Info.get(), MAX_EFFECT_MASK, player);
    ASSERT_NE(minus15, nullptr);
    EXPECT_EQ(int32(player->GetStat(STAT_STRENGTH)), 395);
    EXPECT_EQ(int32(player->GetPosStat(STAT_STRENGTH)), 315);
    EXPECT_EQ(int32(player->GetNegStat(STAT_STRENGTH)), -70);
    minus15->Remove();

    // Flat buff (+37) + flat debuff (-20) + gem (+10) + item (+315) -> pos=362, neg=-20, base=150.
    player->HandleStatFlatModifier(UNIT_MOD_STAT_STRENGTH, TOTAL_VALUE, 10.0f, true);
    Aura* flatBuff = player->AddAura(flatBuffInfo.get(), MAX_EFFECT_MASK, player);
    Aura* flatDebuff = player->AddAura(flatDebuffInfo.get(), MAX_EFFECT_MASK, player);
    ASSERT_NE(flatBuff, nullptr);
    ASSERT_NE(flatDebuff, nullptr);
    EXPECT_EQ(int32(player->GetStat(STAT_STRENGTH)), 492);
    EXPECT_EQ(int32(player->GetPosStat(STAT_STRENGTH)), 362);
    EXPECT_EQ(int32(player->GetNegStat(STAT_STRENGTH)), -20);
    flatBuff->Remove();
    flatDebuff->Remove();
    player->HandleStatFlatModifier(UNIT_MOD_STAT_STRENGTH, TOTAL_VALUE, 10.0f, false);

    // Resurrection Sickness (-75% BASE_PCT): naked intellect 34 -> 8, pos=0, neg=-26, base=34.
    // Geared strength (150 + 315) * 0.25 = 116.25 -> 116, pos=315, neg=-349, base=150.
    Aura* resSick = player->AddAura(resSicknessInfo.get(), MAX_EFFECT_MASK, player);
    ASSERT_NE(resSick, nullptr);
    EXPECT_EQ(int32(player->GetStat(STAT_INTELLECT)), 8);
    EXPECT_EQ(int32(player->GetPosStat(STAT_INTELLECT)), 0);
    EXPECT_EQ(int32(player->GetNegStat(STAT_INTELLECT)), -26);
    EXPECT_EQ(int32(player->GetStat(STAT_STRENGTH)), 116);
    EXPECT_EQ(int32(player->GetPosStat(STAT_STRENGTH)), 315);
    EXPECT_EQ(int32(player->GetNegStat(STAT_STRENGTH)), -349);

    // Combine BASE_PCT (-75%) + TOTAL_PCT (+10%): client base = total - pos - neg must stay exact.
    bok = player->AddAura(bokInfo.get(), MAX_EFFECT_MASK, player);
    ASSERT_NE(bok, nullptr);
    int32 const combinedTotal = int32(player->GetStat(STAT_STRENGTH));
    int32 const combinedPos = int32(player->GetPosStat(STAT_STRENGTH));
    int32 const combinedNeg = int32(player->GetNegStat(STAT_STRENGTH));
    EXPECT_EQ(combinedTotal - combinedPos - combinedNeg, 150);
    bok->Remove();
    resSick->Remove();

    // Pet (Guardian): owner stamina scaling in POSSTAT2, unscaled stats stay POSSTAT=0; BoK adds 10% to POSSTAT.
    auto ownerStamInfo = SpellInfoBuilder()
        .WithId(9050155)
        .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_MOD_STAT)
        .WithEffectBasePoints(EFFECT_0, 184)
        .WithEffectMiscValue(EFFECT_0, STAT_STAMINA)
        .BuildUnique();

    auto petTemplate = std::make_unique<CreatureTemplate>();
    auto pet = std::make_unique<TestStatPet>(player);
    pet->InitForTest(90502, petTemplate.get());
    pet->SetCreateStat(STAT_STRENGTH, 167.0f);
    pet->SetCreateStat(STAT_STAMINA, 317.0f);
    pet->UpdateStats(STAT_STRENGTH);
    pet->UpdateStats(STAT_STAMINA);

    Aura* ownerStam = pet->AddAura(ownerStamInfo.get(), MAX_EFFECT_MASK, pet.get());
    ASSERT_NE(ownerStam, nullptr);
    EXPECT_EQ(int32(pet->GetStat(STAT_STRENGTH)), 167);
    EXPECT_EQ(int32(pet->GetPosStat(STAT_STRENGTH)), 0);
    EXPECT_EQ(int32(pet->GetStat(STAT_STAMINA)), 501);
    EXPECT_EQ(int32(pet->GetPosStat(STAT_STAMINA)), 184);

    Aura* petBok = pet->AddAura(bokInfo.get(), MAX_EFFECT_MASK, pet.get());
    ASSERT_NE(petBok, nullptr);
    EXPECT_EQ(int32(pet->GetStat(STAT_STRENGTH)), 183);
    EXPECT_EQ(int32(pet->GetPosStat(STAT_STRENGTH)), 16);
    EXPECT_EQ(int32(pet->GetStat(STAT_STAMINA)), 551);
    EXPECT_EQ(int32(pet->GetPosStat(STAT_STAMINA)), 234);
    petBok->Remove();
    ownerStam->Remove();
}

TEST_F(CharacterSheetStatsTest, ResistanceBuffModsTrackPercentDeltasAndPreserveBaseArmor)
{
    TestPlayer* player = CreateTestPlayer();
    ConfigureWarrior(player, 80);
    player->SetCreateStat(STAT_AGILITY, 100.0f);
    player->UpdateStats(STAT_AGILITY); // 200 armor from agility
    player->HandleStatFlatModifier(UNIT_MOD_ARMOR, BASE_VALUE, 19801.0f, true); // total base armor = 20001

    auto faerieFireInfo = SpellInfoBuilder()
        .WithId(9050160)
        .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_MOD_RESISTANCE_PCT)
        .WithEffectBasePoints(EFFECT_0, -5)
        .WithEffectMiscValue(EFFECT_0, SPELL_SCHOOL_MASK_NORMAL)
        .BuildUnique();

    auto sunderInfo = SpellInfoBuilder()
        .WithId(9050161)
        .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_MOD_RESISTANCE_PCT)
        .WithEffectBasePoints(EFFECT_0, -20)
        .WithEffectMiscValue(EFFECT_0, SPELL_SCHOOL_MASK_NORMAL)
        .BuildUnique();

    auto devoInfo = SpellInfoBuilder()
        .WithId(9050162)
        .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_MOD_RESISTANCE)
        .WithEffectBasePoints(EFFECT_0, 1205)
        .WithEffectMiscValue(EFFECT_0, SPELL_SCHOOL_MASK_NORMAL)
        .BuildUnique();

    auto unbreakableInfo = SpellInfoBuilder()
        .WithId(9050163)
        .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_MOD_RESISTANCE_PCT)
        .WithEffectBasePoints(EFFECT_0, 25)
        .WithEffectMiscValue(EFFECT_0, SPELL_SCHOOL_MASK_NORMAL)
        .BuildUnique();

    auto frostPresenceInfo = SpellInfoBuilder()
        .WithId(9050164)
        .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_MOD_BASE_RESISTANCE_PCT)
        .WithEffectBasePoints(EFFECT_0, 60)
        .WithEffectMiscValue(EFFECT_0, SPELL_SCHOOL_MASK_NORMAL)
        .BuildUnique();

    auto tameBeastInfo = SpellInfoBuilder()
        .WithId(9050165)
        .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_MOD_RESISTANCE_PCT)
        .WithEffectBasePoints(EFFECT_0, -100)
        .WithEffectMiscValue(EFFECT_0, SPELL_SCHOOL_MASK_NORMAL)
        .BuildUnique();

    // Faerie Fire (-5%) on 20001 base armor: 20001 * 0.95 = 19000.95 -> 19000, neg = -1001, base = 20001.
    Aura* faerie = player->AddAura(faerieFireInfo.get(), MAX_EFFECT_MASK, player);
    ASSERT_NE(faerie, nullptr);
    EXPECT_EQ(player->GetArmor(), 19000u);
    EXPECT_EQ(int32(player->GetFloatValue(UNIT_FIELD_RESISTANCEBUFFMODSPOSITIVE)), 0);
    EXPECT_EQ(int32(player->GetFloatValue(UNIT_FIELD_RESISTANCEBUFFMODSNEGATIVE)), -1001);
    faerie->Remove();

    // Devotion Aura (+1205) + Sunder Armor (-20%) on 20000 base armor:
    // prePct=21205, total=16964, pos=1205, neg=-4241 -> base = 16964 - 1205 - (-4241) = 20000.
    player->HandleStatFlatModifier(UNIT_MOD_ARMOR, BASE_VALUE, 1.0f, false);
    Aura* devo = player->AddAura(devoInfo.get(), MAX_EFFECT_MASK, player);
    Aura* sunder = player->AddAura(sunderInfo.get(), MAX_EFFECT_MASK, player);
    ASSERT_NE(devo, nullptr);
    ASSERT_NE(sunder, nullptr);
    EXPECT_EQ(player->GetArmor(), 16964u);
    EXPECT_EQ(int32(player->GetFloatValue(UNIT_FIELD_RESISTANCEBUFFMODSPOSITIVE)), 1205);
    EXPECT_EQ(int32(player->GetFloatValue(UNIT_FIELD_RESISTANCEBUFFMODSNEGATIVE)), -4241);
    sunder->Remove();
    devo->Remove();

    // Unbreakable Armor (+25% TOTAL_PCT) puts +5000 in pos; adding Frost Presence (+60% BASE_PCT) updates pos to match
    // the higher base armor, and removing Unbreakable Armor leaves Frost Presence armor in base (pos=0).
    Aura* unbreakable = player->AddAura(unbreakableInfo.get(), MAX_EFFECT_MASK, player);
    ASSERT_NE(unbreakable, nullptr);
    EXPECT_EQ(player->GetArmor(), 25000u);
    EXPECT_EQ(int32(player->GetFloatValue(UNIT_FIELD_RESISTANCEBUFFMODSPOSITIVE)), 5000);
    EXPECT_EQ(int32(player->GetFloatValue(UNIT_FIELD_RESISTANCEBUFFMODSNEGATIVE)), 0);

    Aura* frostPresence = player->AddAura(frostPresenceInfo.get(), MAX_EFFECT_MASK, player);
    ASSERT_NE(frostPresence, nullptr);
    // Base armor = 19800 * 1.6 + 200 = 31880; with +25% = 39850, pos = 7970.
    EXPECT_EQ(player->GetArmor(), 39850u);
    EXPECT_EQ(int32(player->GetFloatValue(UNIT_FIELD_RESISTANCEBUFFMODSPOSITIVE)), 7970);
    EXPECT_EQ(int32(player->GetFloatValue(UNIT_FIELD_RESISTANCEBUFFMODSNEGATIVE)), 0);

    unbreakable->Remove();
    EXPECT_EQ(player->GetArmor(), 31880u);
    EXPECT_EQ(int32(player->GetFloatValue(UNIT_FIELD_RESISTANCEBUFFMODSPOSITIVE)), 0);
    EXPECT_EQ(int32(player->GetFloatValue(UNIT_FIELD_RESISTANCEBUFFMODSNEGATIVE)), 0);
    frostPresence->Remove();

    // -100% armor debuff (Tame Beast): total = 0, neg = -20000, base = 20000.
    Aura* tameBeast = player->AddAura(tameBeastInfo.get(), MAX_EFFECT_MASK, player);
    ASSERT_NE(tameBeast, nullptr);
    EXPECT_EQ(player->GetArmor(), 0u);
    EXPECT_EQ(int32(player->GetFloatValue(UNIT_FIELD_RESISTANCEBUFFMODSPOSITIVE)), 0);
    EXPECT_EQ(int32(player->GetFloatValue(UNIT_FIELD_RESISTANCEBUFFMODSNEGATIVE)), -20000);
    tameBeast->Remove();

    // Arcane Fortitude (+150% Int as armor) stays in base armor (pos=0) and is included in Sunder Armor (-20%).
    player->SetCreateStat(STAT_INTELLECT, 1000.0f);
    player->UpdateStats(STAT_INTELLECT);
    auto arcaneFortInfo = SpellInfoBuilder()
        .WithId(9050169)
        .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_MOD_RESISTANCE_OF_STAT_PERCENT)
        .WithEffectBasePoints(EFFECT_0, 150)
        .WithEffectMiscValue(EFFECT_0, SPELL_SCHOOL_MASK_NORMAL)
        .BuildUnique();
    arcaneFortInfo->Effects[EFFECT_0].MiscValueB = STAT_INTELLECT;
    Aura* arcaneFort = player->AddAura(arcaneFortInfo.get(), MAX_EFFECT_MASK, player);
    ASSERT_NE(arcaneFort, nullptr);
    EXPECT_EQ(player->GetArmor(), 21500u);
    EXPECT_EQ(int32(player->GetFloatValue(UNIT_FIELD_RESISTANCEBUFFMODSPOSITIVE)), 0);
    EXPECT_EQ(int32(player->GetFloatValue(UNIT_FIELD_RESISTANCEBUFFMODSNEGATIVE)), 0);

    sunder = player->AddAura(sunderInfo.get(), MAX_EFFECT_MASK, player);
    ASSERT_NE(sunder, nullptr);
    EXPECT_EQ(player->GetArmor(), 17200u);
    EXPECT_EQ(int32(player->GetFloatValue(UNIT_FIELD_RESISTANCEBUFFMODSPOSITIVE)), 0);
    EXPECT_EQ(int32(player->GetFloatValue(UNIT_FIELD_RESISTANCEBUFFMODSNEGATIVE)), -4300);
    sunder->Remove();
    arcaneFort->Remove();

    // Magic resistance (Fire): 100 item + 130 exclusive + 100% pct -> total=460, pos=360, neg=0, base=100.
    player->HandleStatFlatModifier(UNIT_MOD_RESISTANCE_FIRE, BASE_VALUE, 100.0f, true);
    auto fireResAuraInfo = SpellInfoBuilder()
        .WithId(9050166)
        .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_MOD_RESISTANCE_EXCLUSIVE)
        .WithEffectBasePoints(EFFECT_0, 130)
        .WithEffectMiscValue(EFFECT_0, SPELL_SCHOOL_MASK_FIRE)
        .BuildUnique();
    auto soulFlameInfo = SpellInfoBuilder()
        .WithId(9050167)
        .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_MOD_RESISTANCE_PCT)
        .WithEffectBasePoints(EFFECT_0, 100)
        .WithEffectMiscValue(EFFECT_0, SPELL_SCHOOL_MASK_FIRE)
        .BuildUnique();
    Aura* fireResAura = player->AddAura(fireResAuraInfo.get(), MAX_EFFECT_MASK, player);
    Aura* soulFlame = player->AddAura(soulFlameInfo.get(), MAX_EFFECT_MASK, player);
    ASSERT_NE(fireResAura, nullptr);
    ASSERT_NE(soulFlame, nullptr);
    uint16 const firePosField = UNIT_FIELD_RESISTANCEBUFFMODSPOSITIVE + AsUnderlyingType(SPELL_SCHOOL_FIRE);
    uint16 const fireNegField = UNIT_FIELD_RESISTANCEBUFFMODSNEGATIVE + AsUnderlyingType(SPELL_SCHOOL_FIRE);
    EXPECT_EQ(player->GetResistance(SPELL_SCHOOL_FIRE), 460u);
    EXPECT_EQ(int32(player->GetFloatValue(firePosField)), 360);
    EXPECT_EQ(int32(player->GetFloatValue(fireNegField)), 0);
    soulFlame->Remove();
    fireResAura->Remove();

    // Reductions below 0: nothing is left for the -20%, no part of it may count as positive.
    auto fireDebuffInfo = SpellInfoBuilder()
        .WithId(9050169)
        .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_MOD_RESISTANCE)
        .WithEffectBasePoints(EFFECT_0, -200)
        .WithEffectMiscValue(EFFECT_0, SPELL_SCHOOL_MASK_FIRE)
        .BuildUnique();
    auto fireDebuffPctInfo = SpellInfoBuilder()
        .WithId(9050170)
        .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_MOD_RESISTANCE_PCT)
        .WithEffectBasePoints(EFFECT_0, -20)
        .WithEffectMiscValue(EFFECT_0, SPELL_SCHOOL_MASK_FIRE)
        .BuildUnique();
    Aura* fireDebuff = player->AddAura(fireDebuffInfo.get(), MAX_EFFECT_MASK, player);
    Aura* fireDebuffPct = player->AddAura(fireDebuffPctInfo.get(), MAX_EFFECT_MASK, player);
    ASSERT_NE(fireDebuff, nullptr);
    ASSERT_NE(fireDebuffPct, nullptr);
    EXPECT_EQ(int32(player->GetFloatValue(firePosField)), 0);
    EXPECT_EQ(int32(player->GetFloatValue(fireNegField)), int32(player->GetResistance(SPELL_SCHOOL_FIRE)) - 100);
    fireDebuffPct->Remove();
    fireDebuff->Remove();

    // Pet: base armor + owner scaling aura + Sunder Armor (-20%), only the sum is shown.
    auto petArmorScaleInfo = SpellInfoBuilder()
        .WithId(9050168)
        .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_MOD_RESISTANCE)
        .WithEffectBasePoints(EFFECT_0, 2406)
        .WithEffectMiscValue(EFFECT_0, SPELL_SCHOOL_MASK_NORMAL)
        .BuildUnique();

    auto petTemplate = std::make_unique<CreatureTemplate>();
    auto pet = std::make_unique<TestStatPet>(player);
    pet->InitForTest(90503, petTemplate.get());
    pet->SetStatFlatModifier(UNIT_MOD_ARMOR, BASE_VALUE, 7618.0f);

    Aura* petScale = pet->AddAura(petArmorScaleInfo.get(), MAX_EFFECT_MASK, pet.get());
    Aura* petSunder = pet->AddAura(sunderInfo.get(), MAX_EFFECT_MASK, pet.get());
    ASSERT_NE(petScale, nullptr);
    ASSERT_NE(petSunder, nullptr);
    EXPECT_EQ(pet->GetArmor(), 8019u);
    EXPECT_EQ(int32(pet->GetFloatValue(UNIT_FIELD_RESISTANCEBUFFMODSPOSITIVE)), 401);
    EXPECT_EQ(int32(pet->GetFloatValue(UNIT_FIELD_RESISTANCEBUFFMODSNEGATIVE)), 0);
    petScale->Remove();
    EXPECT_EQ(pet->GetArmor(), 6094u);
    EXPECT_EQ(int32(pet->GetFloatValue(UNIT_FIELD_RESISTANCEBUFFMODSPOSITIVE)), 0);
    EXPECT_EQ(int32(pet->GetFloatValue(UNIT_FIELD_RESISTANCEBUFFMODSNEGATIVE)), -1524);
    petSunder->Remove();
}

TEST_F(CharacterSheetStatsTest, EnergyRegenAllowsNegativeModifierAndUsesPerFiveSeconds)
{
    TestPlayer* player = CreateTestPlayer();
    player->SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_ROGUE);
    player->SetByteValue(UNIT_FIELD_BYTES_0, 3, POWER_ENERGY);
    player->SetLevel(80);
    player->SetCanModifyStats(true);
    player->SetMaxPower(POWER_ENERGY, 100);
    player->SetPower(POWER_ENERGY, 20);

    auto zeroPowerInfo = SpellInfoBuilder()
        .WithId(9050170)
        .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_MOD_POWER_REGEN_PERCENT)
        .WithEffectBasePoints(EFFECT_0, -100)
        .WithEffectMiscValue(EFFECT_0, POWER_ENERGY)
        .BuildUnique();

    auto slow50Info = SpellInfoBuilder()
        .WithId(9050171)
        .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_MOD_POWER_REGEN_PERCENT)
        .WithEffectBasePoints(EFFECT_0, -50)
        .WithEffectMiscValue(EFFECT_0, POWER_ENERGY)
        .BuildUnique();

    auto flatRegenInfo = SpellInfoBuilder()
        .WithId(9050172)
        .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_MOD_POWER_REGEN)
        .WithEffectBasePoints(EFFECT_0, 25)
        .WithEffectMiscValue(EFFECT_0, POWER_ENERGY)
        .BuildUnique();

    // -100% energy regen: both modifier fields must be -10.0f so client (10 + field) and server regen drop to 0/s.
    uint16 const energyFlatField = UNIT_FIELD_POWER_REGEN_FLAT_MODIFIER + AsUnderlyingType(POWER_ENERGY);
    uint16 const energyIntField = UNIT_FIELD_POWER_REGEN_INTERRUPTED_FLAT_MODIFIER + AsUnderlyingType(POWER_ENERGY);
    Aura* zeroPower = player->AddAura(zeroPowerInfo.get(), MAX_EFFECT_MASK, player);
    ASSERT_NE(zeroPower, nullptr);
    EXPECT_FLOAT_EQ(player->GetFloatValue(energyFlatField), -10.0f);
    EXPECT_FLOAT_EQ(player->GetFloatValue(energyIntField), -10.0f);

    // Server energy regeneration must stop under -100% energy regen debuff.
    player->SetRegenTimerForTest(1000);
    player->Regenerate(POWER_ENERGY);
    EXPECT_EQ(player->GetPower(POWER_ENERGY), 20u);
    zeroPower->Remove();

    // -50% energy regen: modifier fields must be -5.0f (5 energy/sec).
    Aura* slow50 = player->AddAura(slow50Info.get(), MAX_EFFECT_MASK, player);
    ASSERT_NE(slow50, nullptr);
    EXPECT_FLOAT_EQ(player->GetFloatValue(energyFlatField), -5.0f);
    EXPECT_FLOAT_EQ(player->GetFloatValue(energyIntField), -5.0f);
    player->SetRegenTimerForTest(1000);
    player->Regenerate(POWER_ENERGY);
    EXPECT_EQ(player->GetPower(POWER_ENERGY), 25u);
    slow50->Remove();

    // Negative flat regen below -10/s must clamp total regen at 0/s (field = -10.0f), never draining energy.
    auto drainFlatInfo = SpellInfoBuilder()
        .WithId(9050173)
        .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_MOD_POWER_REGEN)
        .WithEffectBasePoints(EFFECT_0, -75)
        .WithEffectMiscValue(EFFECT_0, POWER_ENERGY)
        .BuildUnique();
    Aura* drainFlat = player->AddAura(drainFlatInfo.get(), MAX_EFFECT_MASK, player);
    ASSERT_NE(drainFlat, nullptr);
    EXPECT_FLOAT_EQ(player->GetFloatValue(energyFlatField), -10.0f);
    EXPECT_FLOAT_EQ(player->GetFloatValue(energyIntField), -10.0f);
    player->SetRegenTimerForTest(1000);
    player->Regenerate(POWER_ENERGY);
    EXPECT_EQ(player->GetPower(POWER_ENERGY), 25u);
    drainFlat->Remove();

    // +25 energy per 5 seconds = +5 energy/sec (must divide by 5.0f, not 5 * IN_MILLISECONDS).
    Aura* flatRegen = player->AddAura(flatRegenInfo.get(), MAX_EFFECT_MASK, player);
    ASSERT_NE(flatRegen, nullptr);
    EXPECT_FLOAT_EQ(player->GetFloatValue(energyFlatField), 5.0f);
    EXPECT_FLOAT_EQ(player->GetFloatValue(energyIntField), 5.0f);
    player->SetRegenTimerForTest(1000);
    player->Regenerate(POWER_ENERGY);
    EXPECT_EQ(player->GetPower(POWER_ENERGY), 40u);
    flatRegen->Remove();
}
