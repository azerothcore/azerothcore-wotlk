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

#include "CreatureData.h"
#include "GameObject.h"
#include "GameObjectData.h"
#include "IntegrationTestFixture.h"
#include "ObjectAccessor.h"
#include "SharedDefines.h"
#include "Spell.h"
#include "SpellAuraDefines.h"
#include "SpellAuras.h"
#include "SpellDefines.h"
#include "SpellInfo.h"
#include "SpellInfoTestHelper.h"
#include "TestCreature.h"
#include "UnitDefines.h"
#include "gtest/gtest.h"
#include <memory>

namespace
{
constexpr uint32 SPELL_DIVINE_SHIELD_TEST = 90101;
constexpr uint32 SPELL_HOP_TEST = 90102;
constexpr uint32 SPELL_ICE_BLOCK_TEST = 90103;
constexpr uint32 SPELL_ELUNE_TEST = 90104;
constexpr uint32 SPELL_CYCLONE_TEST = 90105;
constexpr uint32 SPELL_DIVINE_INTERVENTION_TEST = 90106;
constexpr uint32 SPELL_MAGIC_IMMUNE_TEST = 90107;
constexpr uint32 SPELL_SHADOW_PRISON_TEST = 90108;
constexpr uint32 SPELL_OPEN_LOCK_TEST = 90109;

class ImmuneFlagTestCreature : public TestCreature
{
public:
    void SetCreatureTemplateForTest(CreatureTemplate const* tmpl) { m_creatureInfo = tmpl; }
};

class ImmuneTestGameObject : public GameObject
{
public:
    void Init(ObjectGuid::LowType guidLow, GameObjectTemplate const* goInfo, Map* map)
    {
        Object::_Create(guidLow, goInfo->entry, HighGuid::GameObject);
        m_goInfo = goInfo;
        SetMap(map);
        Relocate(1.0f, 0.0f, 0.0f, 0.0f);
        SetPhaseMask(1, false);
        SetGoType(GameobjectTypes(goInfo->type));
        SetGoState(GO_STATE_READY);
        SetUInt32Value(GAMEOBJECT_FACTION, 0);
        SetSpawnedByDefault(true);
        m_respawnTime = 0;
        m_respawnDelayTime = 0;
        Object::AddToWorld();
    }

    void Cleanup()
    {
        if (IsInWorld())
            Object::RemoveFromWorld();
    }
};

class DamageImmuneFlagTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        _player = CreateTestPlayer(9701, "ImmuneTester");
        _player->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
        _player->SetPhaseMask(1, false);
        _player->Relocate(0.0f, 0.0f, 0.0f, 0.0f);
        ObjectAccessor::AddObject<Player>(_player);
    }

    void TearDown() override
    {
        if (_player)
        {
            _player->RemoveAllAuras();
            ObjectAccessor::RemoveObject<Player>(_player);
        }

        IntegrationTestFixture::TearDown();
    }

    TestPlayer* GetPlayer() const { return _player; }

    static std::unique_ptr<SpellInfo> MakeSchoolImmunitySpell(uint32 id, int32 schoolMask,
        uint32 mechanic = MECHANIC_NONE, bool withStun = false, uint32 spellSchool = SPELL_SCHOOL_MASK_NORMAL)
    {
        SpellInfoBuilder builder;
        builder.WithId(id)
            .WithSchoolMask(spellSchool)
            .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_SCHOOL_IMMUNITY)
            .WithEffectMiscValue(EFFECT_0, schoolMask);

        if (withStun)
            builder.WithEffect(EFFECT_1, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_MOD_STUN);

        std::unique_ptr<SpellInfo> info = builder.BuildUnique();
        info->Mechanic = mechanic;
        return info;
    }

    static std::unique_ptr<SpellInfo> MakeDamageImmunitySpell(uint32 id, int32 schoolMask)
    {
        return SpellInfoBuilder()
            .WithId(id)
            .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_DAMAGE_IMMUNITY)
            .WithEffectMiscValue(EFFECT_0, schoolMask)
            .BuildUnique();
    }

private:
    TestPlayer* _player = nullptr;
};
}

TEST_F(DamageImmuneFlagTest, ImmunityShieldsSetFlagWhileCycloneAndDamageImmunityDoNot)
{
    ASSERT_FALSE(GetPlayer()->HasUnitFlag(UNIT_FLAG_IMMUNE));

    // Divine Shield-like, Hand of Protection-like, Ice Block-like (stun + MECHANIC_IMMUNE_SHIELD), Protection of Elune
    std::unique_ptr<SpellInfo> shieldSpell = MakeSchoolImmunitySpell(
        SPELL_DIVINE_SHIELD_TEST, SPELL_SCHOOL_MASK_ALL, MECHANIC_IMMUNE_SHIELD, false, SPELL_SCHOOL_MASK_HOLY);
    std::unique_ptr<SpellInfo> hopSpell = MakeSchoolImmunitySpell(
        SPELL_HOP_TEST, SPELL_SCHOOL_MASK_NORMAL, MECHANIC_IMMUNE_SHIELD);
    std::unique_ptr<SpellInfo> iceBlockSpell = MakeSchoolImmunitySpell(
        SPELL_ICE_BLOCK_TEST, SPELL_SCHOOL_MASK_NORMAL, MECHANIC_IMMUNE_SHIELD, true, SPELL_SCHOOL_MASK_FROST);
    std::unique_ptr<SpellInfo> eluneSpell = MakeSchoolImmunitySpell(
        SPELL_ELUNE_TEST, SPELL_SCHOOL_MASK_ALL, MECHANIC_NONE);

    for (SpellInfo const* spell : { shieldSpell.get(), hopSpell.get(), iceBlockSpell.get(), eluneSpell.get() })
    {
        Aura* aura = GetPlayer()->AddAura(spell, MAX_EFFECT_MASK, GetPlayer());
        ASSERT_NE(aura, nullptr) << "spell " << spell->Id;
        EXPECT_TRUE(GetPlayer()->HasUnitFlag(UNIT_FLAG_IMMUNE)) << "spell " << spell->Id;
        GetPlayer()->RemoveAura(aura);
        EXPECT_FALSE(GetPlayer()->HasUnitFlag(UNIT_FLAG_IMMUNE)) << "spell " << spell->Id;
    }

    // Cyclone-like (stun + MECHANIC_BANISH), Divine Intervention-like (stun + MECHANIC_NONE),
    // magic-only school immunity, and Shadow Prison-like (SPELL_AURA_DAMAGE_IMMUNITY) do not set the flag
    std::unique_ptr<SpellInfo> cycloneSpell = MakeSchoolImmunitySpell(
        SPELL_CYCLONE_TEST, SPELL_SCHOOL_MASK_ALL, MECHANIC_BANISH, true);
    std::unique_ptr<SpellInfo> divineInterventionSpell = MakeSchoolImmunitySpell(
        SPELL_DIVINE_INTERVENTION_TEST, SPELL_SCHOOL_MASK_ALL, MECHANIC_NONE, true);
    std::unique_ptr<SpellInfo> magicSpell = MakeSchoolImmunitySpell(
        SPELL_MAGIC_IMMUNE_TEST, SPELL_SCHOOL_MASK_SPELL, MECHANIC_NONE);
    std::unique_ptr<SpellInfo> shadowPrisonSpell = MakeDamageImmunitySpell(
        SPELL_SHADOW_PRISON_TEST, SPELL_SCHOOL_MASK_ALL);

    for (SpellInfo const* spell :
         { cycloneSpell.get(), divineInterventionSpell.get(), magicSpell.get(), shadowPrisonSpell.get() })
    {
        Aura* aura = GetPlayer()->AddAura(spell, MAX_EFFECT_MASK, GetPlayer());
        ASSERT_NE(aura, nullptr) << "spell " << spell->Id;
        EXPECT_FALSE(GetPlayer()->HasUnitFlag(UNIT_FLAG_IMMUNE)) << "spell " << spell->Id;
        GetPlayer()->RemoveAura(aura);
        EXPECT_FALSE(GetPlayer()->HasUnitFlag(UNIT_FLAG_IMMUNE)) << "spell " << spell->Id;
    }
}

TEST_F(DamageImmuneFlagTest, OverlappingImmunityAurasKeepFlagUntilLastRemoved)
{
    std::unique_ptr<SpellInfo> hopSpell = MakeSchoolImmunitySpell(
        SPELL_HOP_TEST, SPELL_SCHOOL_MASK_NORMAL, MECHANIC_IMMUNE_SHIELD);
    std::unique_ptr<SpellInfo> shieldSpell = MakeSchoolImmunitySpell(
        SPELL_DIVINE_SHIELD_TEST, SPELL_SCHOOL_MASK_ALL, MECHANIC_IMMUNE_SHIELD, false, SPELL_SCHOOL_MASK_HOLY);
    std::unique_ptr<SpellInfo> magicSpell = MakeSchoolImmunitySpell(
        SPELL_MAGIC_IMMUNE_TEST, SPELL_SCHOOL_MASK_SPELL, MECHANIC_NONE);

    Aura* magic = GetPlayer()->AddAura(magicSpell.get(), MAX_EFFECT_MASK, GetPlayer());
    ASSERT_NE(magic, nullptr);
    EXPECT_FALSE(GetPlayer()->HasUnitFlag(UNIT_FLAG_IMMUNE));

    Aura* hop = GetPlayer()->AddAura(hopSpell.get(), MAX_EFFECT_MASK, GetPlayer());
    Aura* shield = GetPlayer()->AddAura(shieldSpell.get(), MAX_EFFECT_MASK, GetPlayer());
    ASSERT_NE(hop, nullptr);
    ASSERT_NE(shield, nullptr);
    EXPECT_TRUE(GetPlayer()->HasUnitFlag(UNIT_FLAG_IMMUNE));

    GetPlayer()->RemoveAura(magic);
    EXPECT_TRUE(GetPlayer()->HasUnitFlag(UNIT_FLAG_IMMUNE));

    GetPlayer()->RemoveAura(shield);
    EXPECT_TRUE(GetPlayer()->HasUnitFlag(UNIT_FLAG_IMMUNE));

    GetPlayer()->RemoveAura(hop);
    EXPECT_FALSE(GetPlayer()->HasUnitFlag(UNIT_FLAG_IMMUNE));
}

TEST_F(DamageImmuneFlagTest, CreatureTemplateImmuneFlagSurvivesAuraRemoval)
{
    CreatureTemplate immuneTemplate{};
    immuneTemplate.Entry = 90150;
    immuneTemplate.unit_flags = UNIT_FLAG_IMMUNE;

    CreatureTemplate normalTemplate{};
    normalTemplate.Entry = 90151;
    normalTemplate.unit_flags = 0;

    ImmuneFlagTestCreature immuneCreature;
    immuneCreature.ForceInitValues(9702, immuneTemplate.Entry);
    immuneCreature.SetTestMap(GetTestMap());
    immuneCreature.SetInWorld(true);
    immuneCreature.SetAlive(true);
    immuneCreature.SetCreatureTemplateForTest(&immuneTemplate);
    immuneCreature.SetUnitFlag(UNIT_FLAG_IMMUNE);

    ImmuneFlagTestCreature normalCreature;
    normalCreature.ForceInitValues(9703, normalTemplate.Entry);
    normalCreature.SetTestMap(GetTestMap());
    normalCreature.SetInWorld(true);
    normalCreature.SetAlive(true);
    normalCreature.SetCreatureTemplateForTest(&normalTemplate);

    std::unique_ptr<SpellInfo> hopSpell = MakeSchoolImmunitySpell(
        SPELL_HOP_TEST, SPELL_SCHOOL_MASK_NORMAL, MECHANIC_IMMUNE_SHIELD);

    Aura* auraA = immuneCreature.AddAura(hopSpell.get(), MAX_EFFECT_MASK, &immuneCreature);
    ASSERT_NE(auraA, nullptr);
    immuneCreature.RemoveAura(auraA);
    EXPECT_TRUE(immuneCreature.HasUnitFlag(UNIT_FLAG_IMMUNE));

    Aura* auraB = normalCreature.AddAura(hopSpell.get(), MAX_EFFECT_MASK, &normalCreature);
    ASSERT_NE(auraB, nullptr);
    EXPECT_TRUE(normalCreature.HasUnitFlag(UNIT_FLAG_IMMUNE));
    normalCreature.RemoveAura(auraB);
    EXPECT_FALSE(normalCreature.HasUnitFlag(UNIT_FLAG_IMMUNE));

    immuneCreature.SetInWorld(false);
    normalCreature.SetInWorld(false);
}

TEST_F(DamageImmuneFlagTest, ImmunePlayerBlockedFromChestAndNoDamageImmuneObjects)
{
    GameObjectTemplate chestTemplate{};
    chestTemplate.entry = 90160;
    chestTemplate.type = GAMEOBJECT_TYPE_CHEST;

    GameObjectTemplate blockedGooberTemplate{};
    blockedGooberTemplate.entry = 90161;
    blockedGooberTemplate.type = GAMEOBJECT_TYPE_GOOBER;
    blockedGooberTemplate.goober.noDamageImmune = 1;

    GameObjectTemplate allowedGooberTemplate{};
    allowedGooberTemplate.entry = 90162;
    allowedGooberTemplate.type = GAMEOBJECT_TYPE_GOOBER;
    allowedGooberTemplate.goober.noDamageImmune = 0;

    ImmuneTestGameObject chest;
    chest.Init(9710, &chestTemplate, GetTestMap());

    ImmuneTestGameObject blockedGoober;
    blockedGoober.Init(9711, &blockedGooberTemplate, GetTestMap());

    ImmuneTestGameObject allowedGoober;
    allowedGoober.Init(9712, &allowedGooberTemplate, GetTestMap());

    std::unique_ptr<SpellInfo> shieldSpell = MakeSchoolImmunitySpell(
        SPELL_DIVINE_SHIELD_TEST, SPELL_SCHOOL_MASK_ALL, MECHANIC_IMMUNE_SHIELD, false, SPELL_SCHOOL_MASK_HOLY);
    std::unique_ptr<SpellInfo> openSpellInfo = SpellInfoBuilder()
        .WithId(SPELL_OPEN_LOCK_TEST)
        .WithEffect(EFFECT_0, SPELL_EFFECT_OPEN_LOCK)
        .WithEffectImplicitTargets(EFFECT_0, TARGET_GAMEOBJECT_TARGET)
        .BuildUnique();

    EXPECT_TRUE(chest.CanBeUsedDirectlyBy(GetPlayer()));
    EXPECT_TRUE(blockedGoober.CanBeUsedDirectlyBy(GetPlayer()));
    EXPECT_TRUE(allowedGoober.CanBeUsedDirectlyBy(GetPlayer()));

    Aura* shield = GetPlayer()->AddAura(shieldSpell.get(), MAX_EFFECT_MASK, GetPlayer());
    ASSERT_NE(shield, nullptr);

    EXPECT_FALSE(chest.CanBeUsedDirectlyBy(GetPlayer()));
    EXPECT_FALSE(blockedGoober.CanBeUsedDirectlyBy(GetPlayer()));
    EXPECT_TRUE(allowedGoober.CanBeUsedDirectlyBy(GetPlayer()));

    Spell openChest(GetPlayer(), openSpellInfo.get(), TRIGGERED_NONE);
    openChest.m_targets.SetGOTarget(&chest);
    EXPECT_EQ(openChest.CheckCast(true), SPELL_FAILED_DAMAGE_IMMUNE);

    Spell openBlockedGoober(GetPlayer(), openSpellInfo.get(), TRIGGERED_NONE);
    openBlockedGoober.m_targets.SetGOTarget(&blockedGoober);
    EXPECT_EQ(openBlockedGoober.CheckCast(true), SPELL_FAILED_DAMAGE_IMMUNE);

    GetPlayer()->RemoveAura(shield);

    EXPECT_TRUE(chest.CanBeUsedDirectlyBy(GetPlayer()));
    EXPECT_TRUE(blockedGoober.CanBeUsedDirectlyBy(GetPlayer()));

    chest.Cleanup();
    blockedGoober.Cleanup();
    allowedGoober.Cleanup();
}
