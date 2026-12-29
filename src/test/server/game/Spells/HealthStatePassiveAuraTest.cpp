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

// Game headers before IntegrationTestFixture.h: its `using namespace testing` clashes with Field/Optional
#include "Creature.h"
#include "CreatureData.h"
#include "Define.h"
#include "Map.h"
#include "Object.h"
#include "ObjectGuid.h"
#include "Opcodes.h"
#include "Pet.h"
#include "Player.h"
#include "ScriptDefines/ServerScript.h"
#include "ScriptDefines/UnitScript.h"
#include "SharedDefines.h"
#include "SpellAuraDefines.h"
#include "SpellAuras.h"
#include "SpellDefines.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "Unit.h"
#include "UpdateFields.h"
#include "Util.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include "SpellInfoTestHelper.h"
#include "TestPlayer.h"
#include "gtest/gtest.h"
#include <memory>
#include <string>
#include <vector>

namespace
{
constexpr uint32 TEST_LOW_HP_PASSIVE_ID = 99501;
constexpr uint32 TEST_HIGH_HP_PASSIVE_ID = 99502;
constexpr uint32 TEST_PET_LOW_HP_PASSIVE_ID = 99503;
constexpr uint32 TEST_ENRAGE_ACTIVE_AURA_ID = 99504;
constexpr uint32 TEST_HIGH_HP_STAT_PASSIVE_ID = 99505;
constexpr uint32 TEST_PYROBLAST_FAMILY_FLAG = 0x1000; // bit 12

float DamageTakenMult(Unit const* unit)
{
    return unit->GetTotalAuraMultiplierByMiscMask(SPELL_AURA_MOD_DAMAGE_PERCENT_TAKEN, SPELL_SCHOOL_MASK_ALL);
}

float DamageDoneMult(Unit const* unit)
{
    return unit->GetTotalAuraMultiplierByMiscMask(SPELL_AURA_MOD_DAMAGE_PERCENT_DONE, SPELL_SCHOOL_MASK_NORMAL);
}

struct SpellModPacket
{
    uint16 Opcode = 0;
    uint8 Eff = 0;
    uint8 Op = 0;
    int32 Value = 0;
};

class SpellModPacketCapture : public ServerScript
{
public:
    SpellModPacketCapture()
        : ServerScript("HealthStateSpellModPacketCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (session != Session)
            return;

        uint16 const opcode = packet.GetOpcode();
        if (opcode != SMSG_SET_FLAT_SPELL_MODIFIER && opcode != SMSG_SET_PCT_SPELL_MODIFIER)
            return;

        WorldPacket copy(packet);
        copy.rpos(0);
        SpellModPacket rec;
        rec.Opcode = opcode;
        copy >> rec.Eff >> rec.Op >> rec.Value;
        Packets.push_back(rec);
    }

    static void Start(WorldSession* session)
    {
        if (!Instance)
            Instance = new SpellModPacketCapture();

        Session = session;
        Packets.clear();
    }

    static void Stop()
    {
        Session = nullptr;
        Packets.clear();
    }

    inline static SpellModPacketCapture* Instance = nullptr;
    inline static WorldSession* Session = nullptr;
    inline static std::vector<SpellModPacket> Packets;
};

class AuraApplyCounter : public UnitScript
{
public:
    AuraApplyCounter()
        : UnitScript("HealthStateAuraApplyCounter", true, { UNITHOOK_ON_AURA_APPLY }) { }

    void OnAuraApply(Unit* unit, Aura* aura) override
    {
        if (unit->GetGUID() == Target && aura && aura->GetId() == SpellId)
            ++Count;
    }

    static void Start(Unit* target, uint32 spellId)
    {
        if (!Instance)
            Instance = new AuraApplyCounter();

        Target = target->GetGUID();
        SpellId = spellId;
        Count = 0;
    }

    static void Stop()
    {
        Target.Clear();
        SpellId = 0;
        Count = 0;
    }

    inline static AuraApplyCounter* Instance = nullptr;
    inline static ObjectGuid Target;
    inline static uint32 SpellId = 0;
    inline static uint32 Count = 0;
};

class SpellUpdateTestPlayer : public TestPlayer
{
public:
    using TestPlayer::TestPlayer;

    void RunUpdateSpells(uint32 diff) { _UpdateSpells(diff); }
};

class HealthStateTestPet : public Pet
{
public:
    explicit HealthStateTestPet(Player* owner) : Pet(owner, HUNTER_PET) { }
    ~HealthStateTestPet() override
    {
        RemoveAllAuras();
        if (IsInWorld())
            RemoveFromWorld();
    }

    void UpdateObjectVisibility(bool /*forced*/ = true, bool /*fromUpdate*/ = false) override { }
    void AddToWorld() override { Object::AddToWorld(); }
    void RemoveFromWorld() override { Object::RemoveFromWorld(); }
    void CleanupsBeforeDelete(bool /*finalCleanup*/ = true) override { }

    void InitForTest(ObjectGuid::LowType guidLow, Map* map, CreatureTemplate const* tmpl)
    {
        Object::_Create(guidLow, 0, HighGuid::Pet);
        m_objectType |= TYPEMASK_UNIT;
        m_objectTypeId = TYPEID_UNIT;
        m_creatureInfo = tmpl;
        SetMap(map);
        AddToWorld();
        SetLevel(80);
        SetMaxHealth(10000);
        SetHealth(10000);
        SetCanModifyStats(true);
    }

    void RunUpdateSpells(uint32 diff) { _UpdateSpells(diff); }
};

class HealthStatePassiveAuraTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        auto* lowHp = SpellInfoBuilder()
            .WithId(TEST_LOW_HP_PASSIVE_ID)
            .WithAttributes(SPELL_ATTR0_PASSIVE)
            .WithSpellFamilyName(SPELLFAMILY_MAGE)
            .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_MOD_DAMAGE_PERCENT_TAKEN)
            .WithEffectImplicitTargets(EFFECT_0, TARGET_UNIT_CASTER)
            .WithEffectBasePoints(EFFECT_0, -21)
            .WithEffectDieSides(EFFECT_0, 1)
            .WithEffectMiscValue(EFFECT_0, SPELL_SCHOOL_MASK_ALL)
            .WithEffect(EFFECT_1, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_ADD_FLAT_MODIFIER)
            .WithEffectImplicitTargets(EFFECT_1, TARGET_UNIT_CASTER)
            .WithEffectBasePoints(EFFECT_1, -3501)
            .WithEffectDieSides(EFFECT_1, 1)
            .WithEffectMiscValue(EFFECT_1, SPELLMOD_CASTING_TIME)
            .WithEffect(EFFECT_2, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_ADD_FLAT_MODIFIER)
            .WithEffectImplicitTargets(EFFECT_2, TARGET_UNIT_CASTER)
            .WithEffectBasePoints(EFFECT_2, 4999)
            .WithEffectDieSides(EFFECT_2, 1)
            .WithEffectMiscValue(EFFECT_2, SPELLMOD_COOLDOWN)
            .Build();
        lowHp->CasterAuraState = AURA_STATE_HEALTHLESS_35_PERCENT;
        lowHp->Effects[EFFECT_1].SpellClassMask = flag96(TEST_PYROBLAST_FAMILY_FLAG);
        lowHp->Effects[EFFECT_2].SpellClassMask = flag96(TEST_PYROBLAST_FAMILY_FLAG);
        sSpellMgr->SetSpellInfoForTest(TEST_LOW_HP_PASSIVE_ID, lowHp);

        auto* highHp = SpellInfoBuilder()
            .WithId(TEST_HIGH_HP_PASSIVE_ID)
            .WithAttributes(SPELL_ATTR0_PASSIVE)
            .WithSpellFamilyName(SPELLFAMILY_DEATHKNIGHT)
            .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_MOD_DAMAGE_PERCENT_DONE)
            .WithEffectImplicitTargets(EFFECT_0, TARGET_UNIT_CASTER)
            .WithEffectBasePoints(EFFECT_0, 9)
            .WithEffectDieSides(EFFECT_0, 1)
            .WithEffectMiscValue(EFFECT_0, SPELL_SCHOOL_MASK_ALL)
            .Build();
        highHp->CasterAuraState = AURA_STATE_HEALTH_ABOVE_75_PERCENT;
        sSpellMgr->SetSpellInfoForTest(TEST_HIGH_HP_PASSIVE_ID, highHp);

        auto* petLowHp = SpellInfoBuilder()
            .WithId(TEST_PET_LOW_HP_PASSIVE_ID)
            .WithAttributes(SPELL_ATTR0_PASSIVE)
            .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_MOD_DAMAGE_PERCENT_DONE)
            .WithEffectImplicitTargets(EFFECT_0, TARGET_UNIT_CASTER)
            .WithEffectBasePoints(EFFECT_0, 49)
            .WithEffectDieSides(EFFECT_0, 1)
            .WithEffectMiscValue(EFFECT_0, SPELL_SCHOOL_MASK_ALL)
            .WithEffect(EFFECT_1, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_MOD_ATTACKER_SPELL_AND_WEAPON_CRIT_CHANCE)
            .WithEffectImplicitTargets(EFFECT_1, TARGET_UNIT_CASTER)
            .WithEffectBasePoints(EFFECT_1, -61)
            .WithEffectDieSides(EFFECT_1, 1)
            .Build();
        petLowHp->CasterAuraState = AURA_STATE_HEALTHLESS_35_PERCENT;
        sSpellMgr->SetSpellInfoForTest(TEST_PET_LOW_HP_PASSIVE_ID, petLowHp);

        auto* enrageActive = SpellInfoBuilder()
            .WithId(TEST_ENRAGE_ACTIVE_AURA_ID)
            .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_MOD_DAMAGE_PERCENT_TAKEN)
            .WithEffectImplicitTargets(EFFECT_0, TARGET_UNIT_CASTER)
            .WithEffectBasePoints(EFFECT_0, -11)
            .WithEffectDieSides(EFFECT_0, 1)
            .WithEffectMiscValue(EFFECT_0, SPELL_SCHOOL_MASK_ALL)
            .Build();
        enrageActive->CasterAuraState = AURA_STATE_ENRAGE;
        sSpellMgr->SetSpellInfoForTest(TEST_ENRAGE_ACTIVE_AURA_ID, enrageActive);

        auto* highHpStat = SpellInfoBuilder()
            .WithId(TEST_HIGH_HP_STAT_PASSIVE_ID)
            .WithAttributes(SPELL_ATTR0_PASSIVE)
            .WithSpellFamilyName(SPELLFAMILY_DEATHKNIGHT)
            .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_MOD_DAMAGE_PERCENT_DONE)
            .WithEffectImplicitTargets(EFFECT_0, TARGET_UNIT_CASTER)
            .WithEffectBasePoints(EFFECT_0, 9)
            .WithEffectDieSides(EFFECT_0, 1)
            .WithEffectMiscValue(EFFECT_0, SPELL_SCHOOL_MASK_ALL)
            .WithEffect(EFFECT_1, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_MOD_DAMAGE_DONE)
            .WithEffectImplicitTargets(EFFECT_1, TARGET_UNIT_CASTER)
            .WithEffectBasePoints(EFFECT_1, 49)
            .WithEffectDieSides(EFFECT_1, 1)
            .WithEffectMiscValue(EFFECT_1, SPELL_SCHOOL_MASK_ALL)
            .Build();
        highHpStat->CasterAuraState = AURA_STATE_HEALTH_ABOVE_75_PERCENT;
        sSpellMgr->SetSpellInfoForTest(TEST_HIGH_HP_STAT_PASSIVE_ID, highHpStat);
    }

    void TearDown() override
    {
        SpellModPacketCapture::Stop();
        AuraApplyCounter::Stop();

        for (SpellUpdateTestPlayer* player : _extraPlayers)
        {
            player->RemoveAllAuras();
            if (player->IsInWorld())
                player->RemoveFromWorld();
        }
        _extraPlayers.clear();

        sSpellMgr->SetSpellInfoForTest(TEST_LOW_HP_PASSIVE_ID, nullptr);
        sSpellMgr->SetSpellInfoForTest(TEST_HIGH_HP_PASSIVE_ID, nullptr);
        sSpellMgr->SetSpellInfoForTest(TEST_PET_LOW_HP_PASSIVE_ID, nullptr);
        sSpellMgr->SetSpellInfoForTest(TEST_ENRAGE_ACTIVE_AURA_ID, nullptr);
        sSpellMgr->SetSpellInfoForTest(TEST_HIGH_HP_STAT_PASSIVE_ID, nullptr);
        IntegrationTestFixture::TearDown();
    }

    SpellUpdateTestPlayer* CreateConfiguredPlayer(uint8 cls)
    {
        auto* session = new WorldSession(1, std::string("TestPlayer"), 0, nullptr, SEC_PLAYER,
            EXPANSION_WRATH_OF_THE_LICH_KING, 0, LOCALE_enUS, 0, false, false, 0);
        session->InitRBACDataForTest();

        auto* player = new SpellUpdateTestPlayer(session);
        player->ForceInitValues(1);
        session->SetPlayer(player);
        player->SetSession(session);
        player->SetMap(GetTestMap());
        player->AddToWorld();
        player->SetByteValue(UNIT_FIELD_BYTES_0, 1, cls);
        player->SetLevel(80);
        player->SetMaxHealth(10000);
        player->SetHealth(10000);
        player->SetCanModifyStats(true);
        player->ModifyAuraState(AURA_STATE_HEALTH_ABOVE_75_PERCENT, true);
        _extraPlayers.push_back(player);
        return player;
    }

private:
    std::vector<SpellUpdateTestPlayer*> _extraPlayers;
};
} // namespace

TEST_F(HealthStatePassiveAuraTest, LearnLowHealthPassiveAtFullHpAndToggleTwice)
{
    SpellUpdateTestPlayer* player = CreateConfiguredPlayer(CLASS_MAGE);
    SpellModPacketCapture::Start(player->GetSession());
    AuraApplyCounter::Start(player, TEST_LOW_HP_PASSIVE_ID);

    player->learnSpell(TEST_LOW_HP_PASSIVE_ID);

    EXPECT_EQ(AuraApplyCounter::Count, 1u);

    AuraApplication const* aurApp = player->GetAuraApplication(TEST_LOW_HP_PASSIVE_ID);
    ASSERT_NE(aurApp, nullptr);
    EXPECT_EQ(aurApp->GetEffectMask(), 0u);
    EXPECT_EQ(player->GetAuraEffect(TEST_LOW_HP_PASSIVE_ID, EFFECT_0), nullptr);
    EXPECT_FLOAT_EQ(DamageTakenMult(player), 1.0f);
    EXPECT_TRUE(player->GetSpellModList(SPELLMOD_CASTING_TIME).empty());
    EXPECT_TRUE(SpellModPacketCapture::Packets.empty());

    // Target-map maintenance must not remove or reactivate the waiting passive aura
    player->RunUpdateSpells(600);
    ASSERT_NE(player->GetAuraApplication(TEST_LOW_HP_PASSIVE_ID), nullptr);
    EXPECT_EQ(player->GetAuraApplication(TEST_LOW_HP_PASSIVE_ID)->GetEffectMask(), 0u);
    EXPECT_FLOAT_EQ(DamageTakenMult(player), 1.0f);

    for (int cycle = 0; cycle < 2; ++cycle)
    {
        SpellModPacketCapture::Packets.clear();
        player->SetHealth(3000);
        player->ModifyAuraState(AURA_STATE_HEALTHLESS_35_PERCENT, true);

        EXPECT_EQ(aurApp->GetEffectMask(), 0x07u);
        EXPECT_FLOAT_EQ(DamageTakenMult(player), 0.8f);
        EXPECT_EQ(player->GetSpellModList(SPELLMOD_CASTING_TIME).size(), 1u);
        ASSERT_EQ(SpellModPacketCapture::Packets.size(), 2u);
        EXPECT_EQ(SpellModPacketCapture::Packets[0].Op, SPELLMOD_CASTING_TIME);
        EXPECT_EQ(SpellModPacketCapture::Packets[0].Value, -3500);
        EXPECT_EQ(SpellModPacketCapture::Packets[1].Op, SPELLMOD_COOLDOWN);
        EXPECT_EQ(SpellModPacketCapture::Packets[1].Value, 5000);

        SpellModPacketCapture::Packets.clear();
        player->SetHealth(10000);
        player->ModifyAuraState(AURA_STATE_HEALTHLESS_35_PERCENT, false);

        EXPECT_EQ(aurApp->GetEffectMask(), 0u);
        EXPECT_FLOAT_EQ(DamageTakenMult(player), 1.0f);
        EXPECT_TRUE(player->GetSpellModList(SPELLMOD_CASTING_TIME).empty());
        ASSERT_EQ(SpellModPacketCapture::Packets.size(), 2u);
        EXPECT_EQ(SpellModPacketCapture::Packets[0].Op, SPELLMOD_CASTING_TIME);
        EXPECT_EQ(SpellModPacketCapture::Packets[0].Value, 0);
        EXPECT_EQ(SpellModPacketCapture::Packets[1].Op, SPELLMOD_COOLDOWN);
        EXPECT_EQ(SpellModPacketCapture::Packets[1].Value, 0);
    }
}

TEST_F(HealthStatePassiveAuraTest, RemovingInactiveLowHealthPassiveDoesNotSendInvertedSpellMod)
{
    SpellUpdateTestPlayer* player = CreateConfiguredPlayer(CLASS_MAGE);
    player->learnSpell(TEST_LOW_HP_PASSIVE_ID);

    // Unlearn / talent reset / dual-spec swap while above 35% health
    SpellModPacketCapture::Start(player->GetSession());
    player->removeSpell(TEST_LOW_HP_PASSIVE_ID, SPEC_MASK_ALL, false);

    EXPECT_TRUE(SpellModPacketCapture::Packets.empty());
    EXPECT_TRUE(player->GetSpellModList(SPELLMOD_CASTING_TIME).empty());
    EXPECT_TRUE(player->GetSpellModList(SPELLMOD_COOLDOWN).empty());

    // Learn again, toggle below and back above 35%, then remove while inactive
    AuraApplyCounter::Start(player, TEST_LOW_HP_PASSIVE_ID);
    player->learnSpell(TEST_LOW_HP_PASSIVE_ID);
    EXPECT_EQ(AuraApplyCounter::Count, 1u);
    player->SetHealth(3000);
    player->ModifyAuraState(AURA_STATE_HEALTHLESS_35_PERCENT, true);
    player->SetHealth(10000);
    player->ModifyAuraState(AURA_STATE_HEALTHLESS_35_PERCENT, false);

    SpellModPacketCapture::Packets.clear();
    player->removeSpell(TEST_LOW_HP_PASSIVE_ID, SPEC_MASK_ALL, false);
    EXPECT_TRUE(SpellModPacketCapture::Packets.empty());

    // Removing while active (<35% HP) must cleanly clear the client spell modifiers back to 0
    player->SetHealth(3000);
    player->ModifyAuraState(AURA_STATE_HEALTHLESS_35_PERCENT, true);
    AuraApplyCounter::Count = 0;
    player->learnSpell(TEST_LOW_HP_PASSIVE_ID);
    EXPECT_EQ(AuraApplyCounter::Count, 1u);
    SpellModPacketCapture::Packets.clear();
    player->removeSpell(TEST_LOW_HP_PASSIVE_ID, SPEC_MASK_ALL, false);

    ASSERT_EQ(SpellModPacketCapture::Packets.size(), 2u);
    EXPECT_EQ(SpellModPacketCapture::Packets[0].Op, SPELLMOD_CASTING_TIME);
    EXPECT_EQ(SpellModPacketCapture::Packets[0].Value, 0);
    EXPECT_EQ(SpellModPacketCapture::Packets[1].Op, SPELLMOD_COOLDOWN);
    EXPECT_EQ(SpellModPacketCapture::Packets[1].Value, 0);
}

TEST_F(HealthStatePassiveAuraTest, DirectCastLowHealthPassiveAtFullHpDoesNotActivateOrDouble)
{
    SpellUpdateTestPlayer* player = CreateConfiguredPlayer(CLASS_MAGE);
    SpellModPacketCapture::Start(player->GetSession());
    AuraApplyCounter::Start(player, TEST_LOW_HP_PASSIVE_ID);

    player->CastSpell(player, TEST_LOW_HP_PASSIVE_ID, true);

    EXPECT_EQ(AuraApplyCounter::Count, 1u);

    AuraApplication const* aurApp = player->GetAuraApplication(TEST_LOW_HP_PASSIVE_ID);
    ASSERT_NE(aurApp, nullptr);
    EXPECT_EQ(aurApp->GetEffectMask(), 0u);
    EXPECT_FLOAT_EQ(DamageTakenMult(player), 1.0f);
    EXPECT_TRUE(player->GetSpellModList(SPELLMOD_CASTING_TIME).empty());
    EXPECT_TRUE(SpellModPacketCapture::Packets.empty());

    player->SetHealth(3000);
    player->ModifyAuraState(AURA_STATE_HEALTHLESS_35_PERCENT, true);

    EXPECT_FLOAT_EQ(DamageTakenMult(player), 0.8f);
    ASSERT_EQ(SpellModPacketCapture::Packets.size(), 2u);
    EXPECT_EQ(SpellModPacketCapture::Packets[0].Value, -3500);
    EXPECT_EQ(SpellModPacketCapture::Packets[1].Value, 5000);
}

TEST_F(HealthStatePassiveAuraTest, HighHealthPassiveTogglesAndSurvivesTargetMapUpdate)
{
    SpellUpdateTestPlayer* player = CreateConfiguredPlayer(CLASS_DEATH_KNIGHT);
    player->SetHealth(5000);
    player->ModifyAuraState(AURA_STATE_HEALTH_ABOVE_75_PERCENT, false);

    player->learnSpell(TEST_HIGH_HP_PASSIVE_ID);

    AuraApplication const* aurApp = player->GetAuraApplication(TEST_HIGH_HP_PASSIVE_ID);
    ASSERT_NE(aurApp, nullptr);
    EXPECT_EQ(aurApp->GetEffectMask(), 0u);
    EXPECT_FLOAT_EQ(DamageDoneMult(player), 1.0f);

    player->RunUpdateSpells(600);
    ASSERT_NE(player->GetAuraApplication(TEST_HIGH_HP_PASSIVE_ID), nullptr);
    EXPECT_EQ(player->GetAuraApplication(TEST_HIGH_HP_PASSIVE_ID)->GetEffectMask(), 0u);

    for (int cycle = 0; cycle < 2; ++cycle)
    {
        player->SetHealth(10000);
        player->ModifyAuraState(AURA_STATE_HEALTH_ABOVE_75_PERCENT, true);
        EXPECT_EQ(aurApp->GetEffectMask(), 0x01u);
        EXPECT_FLOAT_EQ(DamageDoneMult(player), 1.1f);
        EXPECT_FLOAT_EQ(player->GetFloatValue(PLAYER_FIELD_MOD_DAMAGE_DONE_PCT), 1.1f);

        player->SetHealth(5000);
        player->ModifyAuraState(AURA_STATE_HEALTH_ABOVE_75_PERCENT, false);
        EXPECT_EQ(aurApp->GetEffectMask(), 0u);
        EXPECT_FLOAT_EQ(DamageDoneMult(player), 1.0f);
        EXPECT_FLOAT_EQ(player->GetFloatValue(PLAYER_FIELD_MOD_DAMAGE_DONE_PCT), 1.0f);
    }
}

TEST_F(HealthStatePassiveAuraTest, PetLowHealthPassiveTogglesCleanly)
{
    SpellUpdateTestPlayer* owner = CreateConfiguredPlayer(CLASS_HUNTER);
    CreatureTemplate tmpl{};
    tmpl.Entry = 99510;
    tmpl.minlevel = 80;
    tmpl.maxlevel = 80;
    tmpl.unit_class = CLASS_WARRIOR;
    tmpl.DamageModifier = 1.0f;
    tmpl.BaseAttackTime = 2000;
    tmpl.RangeAttackTime = 2000;
    tmpl.BaseVariance = 1.0f;
    tmpl.RangeVariance = 1.0f;
    tmpl.ModHealth = 1.0f;

    auto pet = std::make_unique<HealthStateTestPet>(owner);
    pet->InitForTest(99511, GetTestMap(), &tmpl);
    pet->ModifyAuraState(AURA_STATE_HEALTH_ABOVE_75_PERCENT, true);

    ASSERT_TRUE(pet->addSpell(TEST_PET_LOW_HP_PASSIVE_ID));

    AuraApplication const* aurApp = pet->GetAuraApplication(TEST_PET_LOW_HP_PASSIVE_ID);
    ASSERT_NE(aurApp, nullptr);
    EXPECT_EQ(aurApp->GetEffectMask(), 0u);
    EXPECT_FLOAT_EQ(DamageDoneMult(pet.get()), 1.0f);
    EXPECT_EQ(pet->GetTotalAuraModifier(SPELL_AURA_MOD_ATTACKER_SPELL_AND_WEAPON_CRIT_CHANCE), 0);

    pet->RunUpdateSpells(600);
    ASSERT_NE(pet->GetAuraApplication(TEST_PET_LOW_HP_PASSIVE_ID), nullptr);
    EXPECT_EQ(pet->GetAuraApplication(TEST_PET_LOW_HP_PASSIVE_ID)->GetEffectMask(), 0u);

    for (int cycle = 0; cycle < 2; ++cycle)
    {
        pet->SetHealth(2500);
        pet->ModifyAuraState(AURA_STATE_HEALTHLESS_35_PERCENT, true);
        EXPECT_EQ(aurApp->GetEffectMask(), 0x03u);
        EXPECT_FLOAT_EQ(DamageDoneMult(pet.get()), 1.5f);
        EXPECT_EQ(pet->GetTotalAuraModifier(SPELL_AURA_MOD_ATTACKER_SPELL_AND_WEAPON_CRIT_CHANCE), -60);

        pet->SetHealth(10000);
        pet->ModifyAuraState(AURA_STATE_HEALTHLESS_35_PERCENT, false);
        EXPECT_EQ(aurApp->GetEffectMask(), 0u);
        EXPECT_FLOAT_EQ(DamageDoneMult(pet.get()), 1.0f);
        EXPECT_EQ(pet->GetTotalAuraModifier(SPELL_AURA_MOD_ATTACKER_SPELL_AND_WEAPON_CRIT_CHANCE), 0);
    }
}

TEST_F(HealthStatePassiveAuraTest, RegainingEnrageStateDoesNotDoubleApplyContinuousAura)
{
    SpellUpdateTestPlayer* player = CreateConfiguredPlayer(CLASS_WARRIOR);
    player->ModifyAuraState(AURA_STATE_ENRAGE, true);

    SpellInfo const* info = sSpellMgr->AssertSpellInfo(TEST_ENRAGE_ACTIVE_AURA_ID);
    ASSERT_NE(player->AddAura(info, 1, player), nullptr);
    EXPECT_FLOAT_EQ(DamageTakenMult(player), 0.9f);

    // Losing enrage keeps the continuous aura active; regaining it must not apply the effect twice.
    player->ModifyAuraState(AURA_STATE_ENRAGE, false);
    EXPECT_FLOAT_EQ(DamageTakenMult(player), 0.9f);

    player->ModifyAuraState(AURA_STATE_ENRAGE, true);
    EXPECT_EQ(player->GetAuraEffectsByType(SPELL_AURA_MOD_DAMAGE_PERCENT_TAKEN).size(), 1u);
    EXPECT_FLOAT_EQ(DamageTakenMult(player), 0.9f);
}

TEST_F(HealthStatePassiveAuraTest, AuraStatModReapplyRespectsActiveEffects)
{
    SpellUpdateTestPlayer* player = CreateConfiguredPlayer(CLASS_DEATH_KNIGHT);
    for (uint8 i = 0; i < MAX_SPELL_SCHOOL; ++i)
        player->SetFloatValue(PLAYER_FIELD_MOD_DAMAGE_DONE_PCT + i, 1.0f);

    player->SetHealth(5000);
    player->ModifyAuraState(AURA_STATE_HEALTH_ABOVE_75_PERCENT, false);

    player->learnSpell(TEST_HIGH_HP_STAT_PASSIVE_ID);

    AuraApplication const* aurApp = player->GetAuraApplication(TEST_HIGH_HP_STAT_PASSIVE_ID);
    ASSERT_NE(aurApp, nullptr);
    EXPECT_EQ(aurApp->GetEffectMask(), 0u);
    ASSERT_FLOAT_EQ(player->GetFloatValue(PLAYER_FIELD_MOD_DAMAGE_DONE_PCT), 1.0f);
    ASSERT_EQ(player->GetInt32Value(PLAYER_FIELD_MOD_DAMAGE_DONE_POS), 0);

    // Reapplying aura stat mods outside the range must leave damage unchanged
    player->_RemoveAllAuraStatMods();
    EXPECT_FLOAT_EQ(player->GetFloatValue(PLAYER_FIELD_MOD_DAMAGE_DONE_PCT), 1.0f);
    EXPECT_EQ(player->GetInt32Value(PLAYER_FIELD_MOD_DAMAGE_DONE_POS), 0);

    player->SetFloatValue(PLAYER_FIELD_MOD_DAMAGE_DONE_PCT, 1.0f);
    player->SetInt32Value(PLAYER_FIELD_MOD_DAMAGE_DONE_POS, 0);
    player->_ApplyAllAuraStatMods();
    EXPECT_FLOAT_EQ(player->GetFloatValue(PLAYER_FIELD_MOD_DAMAGE_DONE_PCT), 1.0f);
    EXPECT_EQ(player->GetInt32Value(PLAYER_FIELD_MOD_DAMAGE_DONE_POS), 0);

    // Inside the range, reapplying aura stat mods must count the passive once
    player->SetHealth(10000);
    player->ModifyAuraState(AURA_STATE_HEALTH_ABOVE_75_PERCENT, true);
    ASSERT_EQ(aurApp->GetEffectMask(), 0x03u);
    ASSERT_FLOAT_EQ(player->GetFloatValue(PLAYER_FIELD_MOD_DAMAGE_DONE_PCT), 1.1f);
    ASSERT_EQ(player->GetInt32Value(PLAYER_FIELD_MOD_DAMAGE_DONE_POS), 50);

    player->_RemoveAllAuraStatMods();
    EXPECT_EQ(player->GetInt32Value(PLAYER_FIELD_MOD_DAMAGE_DONE_POS), 0);

    player->SetFloatValue(PLAYER_FIELD_MOD_DAMAGE_DONE_PCT, 1.0f);
    player->SetInt32Value(PLAYER_FIELD_MOD_DAMAGE_DONE_POS, 0);
    player->_ApplyAllAuraStatMods();
    EXPECT_FLOAT_EQ(player->GetFloatValue(PLAYER_FIELD_MOD_DAMAGE_DONE_PCT), 1.1f);
    EXPECT_EQ(player->GetInt32Value(PLAYER_FIELD_MOD_DAMAGE_DONE_POS), 50);
}
