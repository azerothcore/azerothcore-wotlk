/*
 * This file is part of the AzerothCore Project. See AUTHORS file for Copyright information
 *
 * This program is free software; you can redistribute it and/or modify it under
 * the terms of the GNU General Public License as published by the Free Software
 * Foundation; either version 2 of the License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS
 * FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program. If not, see <http://www.gnu.org/licenses/>.
 */

// Game headers first: IntegrationTestFixture.h has using namespace testing, whose Field and Optional clash with them
#include "CharmInfo.h"
#include "CreatureData.h"
#include "DBCStores.h"
#include "DBCStructure.h"
#include "Define.h"
#include "GameTime.h"
#include "MotionMaster.h"
#include "MovementGenerator.h"
#include "ObjectGuid.h"
#include "ObjectMgr.h"
#include "Pet.h"
#include "PetDefines.h"
#include "Player.h"
#include "SharedDefines.h"
#include "Spell.h"
#include "SpellAuraDefines.h"
#include "SpellDefines.h"
#include "SpellHistory.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "Unit.h"
#include "UnitDefines.h"
#include "UpdateFields.h"
#include "IntegrationTestFixture.h"
#include "gtest/gtest.h"

/*
 * Verifies that spells with SPELL_ATTR1_DISMISS_PET_FIRST keep an active pet or charm when the
 * final cast check fails, and still dismiss or uncharm it when the cast succeeds.
 */

namespace
{
constexpr uint32 TEST_MODEL_ID = 99910;
constexpr uint32 TEST_DURATION_5S_ID = 99910;
constexpr uint32 TEST_CAST_TIME_500MS_ID = 99910;
constexpr uint32 TEST_RANGE_30YD_ID = 99910;

constexpr uint32 TEST_DEMON_ENTRY = 99910;
constexpr uint32 TEST_PET_ENTRY = 99911;

constexpr uint32 TEST_SPELL_DISMISS_CAST = 99910;
constexpr uint32 TEST_SPELL_CHARM_AURA = 99911;

SpellEntry* MakeBaseSpellEntry(uint32 id)
{
    auto* entry = new SpellEntry{};
    entry->Id = id;
    entry->EquippedItemClass = -1;
    entry->SchoolMask = SPELL_SCHOOL_MASK_NORMAL;
    entry->RangeIndex = TEST_RANGE_30YD_ID;
    for (auto& name : entry->SpellName)
        name = "";
    for (auto& rank : entry->Rank)
        rank = "";
    return entry;
}

class TestPet : public Pet
{
public:
    TestPet(Player* owner, PetType type) : Pet(owner, type) { }

    void UpdateObjectVisibility(bool /*forced*/ = true, bool /*fromUpdate*/ = false) override { }
    void AddToWorld() override { Object::AddToWorld(); }
    void RemoveFromWorld() override { Object::RemoveFromWorld(); }
    void CleanupsBeforeDelete(bool /*finalCleanup*/ = true) override { }

    void ForceInitValues(ObjectGuid::LowType guidLow, CreatureTemplate const* tmpl)
    {
        Object::_Create(guidLow, 0, HighGuid::Pet);
        m_objectType |= TYPEMASK_UNIT;
        m_objectTypeId = TYPEID_UNIT;
        m_creatureInfo = tmpl;
        SetLevel(80);
        SetMaxHealth(1000);
        SetHealth(1000);
        GetCharmInfo()->SetPetNumber(guidLow, false);
    }
};

class TestDemon : public TestCreature
{
public:
    void SetCreatureTemplateForTest(CreatureTemplate const* tmpl)
    {
        m_creatureInfo = tmpl;
    }
};

class DismissPetOnCastTest : public IntegrationTestFixture
{
protected:
    static void SetUpTestSuite()
    {
        if (!sMovementGeneratorRegistry->HasItem(IDLE_MOTION_TYPE))
            (new IdleMovementFactory())->RegisterSelf();

        auto* modelData = new CreatureModelDataEntry{};
        modelData->Id = TEST_MODEL_ID;
        modelData->Scale = 1.0f;
        modelData->CollisionWidth = 1.0f;
        modelData->CollisionHeight = 2.0f;
        sCreatureModelDataStore.SetEntry(TEST_MODEL_ID, modelData);

        auto* displayInfo = new CreatureDisplayInfoEntry{};
        displayInfo->Displayid = TEST_MODEL_ID;
        displayInfo->ModelId = TEST_MODEL_ID;
        displayInfo->scale = 1.0f;
        sCreatureDisplayInfoStore.SetEntry(TEST_MODEL_ID, displayInfo);

        auto* duration = new SpellDurationEntry{};
        duration->ID = TEST_DURATION_5S_ID;
        duration->Duration[0] = 5000;
        duration->Duration[1] = 0;
        duration->Duration[2] = 5000;
        sSpellDurationStore.SetEntry(TEST_DURATION_5S_ID, duration);

        auto* castTime = new SpellCastTimesEntry{};
        castTime->ID = TEST_CAST_TIME_500MS_ID;
        castTime->CastTime = 500;
        sSpellCastTimesStore.SetEntry(TEST_CAST_TIME_500MS_ID, castTime);

        auto* range = new SpellRangeEntry{};
        range->ID = TEST_RANGE_30YD_ID;
        range->RangeMin[0] = 0.0f;
        range->RangeMin[1] = 0.0f;
        range->RangeMax[0] = 30.0f;
        range->RangeMax[1] = 30.0f;
        sSpellRangeStore.SetEntry(TEST_RANGE_30YD_ID, range);

        auto registerSpell = [](SpellEntry* entry)
        {
            sSpellStore.SetEntry(entry->Id, entry);
            auto* spellInfo = new SpellInfo(entry);
            spellInfo->_LoadImmunityInfo();
            spellInfo->_InitializeExplicitTargetMask();
            sSpellMgr->SetSpellInfoForTest(entry->Id, spellInfo);
        };

        SpellEntry* dismissCast = MakeBaseSpellEntry(TEST_SPELL_DISMISS_CAST);
        dismissCast->AttributesEx = SPELL_ATTR1_DISMISS_PET_FIRST;
        dismissCast->CastingTimeIndex = TEST_CAST_TIME_500MS_ID;
        dismissCast->PowerType = POWER_MANA;
        dismissCast->ManaCost = 200;
        dismissCast->Effect[EFFECT_0] = SPELL_EFFECT_DUMMY;
        dismissCast->EffectImplicitTargetA[EFFECT_0] = TARGET_UNIT_CASTER;
        registerSpell(dismissCast);

        SpellEntry* charmAura = MakeBaseSpellEntry(TEST_SPELL_CHARM_AURA);
        charmAura->DurationIndex = TEST_DURATION_5S_ID;
        charmAura->Effect[EFFECT_0] = SPELL_EFFECT_APPLY_AURA;
        charmAura->EffectApplyAuraName[EFFECT_0] = SPELL_AURA_MOD_CHARM;
        charmAura->EffectImplicitTargetA[EFFECT_0] = TARGET_UNIT_TARGET_ENEMY;
        registerSpell(charmAura);
    }

    static void TearDownTestSuite()
    {
        for (uint32 id : { TEST_SPELL_DISMISS_CAST, TEST_SPELL_CHARM_AURA })
        {
            sSpellMgr->SetSpellInfoForTest(id, nullptr);
            sSpellStore.SetEntry(id, nullptr);
        }

        sSpellRangeStore.SetEntry(TEST_RANGE_30YD_ID, nullptr);
        sSpellCastTimesStore.SetEntry(TEST_CAST_TIME_500MS_ID, nullptr);
        sSpellDurationStore.SetEntry(TEST_DURATION_5S_ID, nullptr);
        sCreatureDisplayInfoStore.SetEntry(TEST_MODEL_ID, nullptr);
        sCreatureModelDataStore.SetEntry(TEST_MODEL_ID, nullptr);
    }

    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        GameTime::UpdateGameTimers();

        Warlock = CreateTestPlayer(9911, "WarlockCaster");
        Warlock->SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_WARLOCK);
        Warlock->SetLevel(80);
        Warlock->SetMaxHealth(10000);
        Warlock->SetHealth(10000);
        Warlock->SetMaxPower(POWER_MANA, 1000);
        Warlock->SetPower(POWER_MANA, 1000);
        Warlock->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
        Warlock->SetUnitFlag(UNIT_FLAG_PLAYER_CONTROLLED);
        Warlock->SetDisplayId(TEST_MODEL_ID);
        Warlock->SetNativeDisplayId(TEST_MODEL_ID);
        Warlock->Relocate(0.0f, 0.0f, 0.0f, 0.0f);
        Warlock->GetOrInitPetStable();

        CreatureTemplate petTmpl{};
        petTmpl.Entry = TEST_PET_ENTRY;
        petTmpl.type = CREATURE_TYPE_DEMON;
        petTmpl.faction = TEST_FACTION_HOSTILE_TO_MONSTERS;
        petTmpl.unit_class = CLASS_MAGE;
        sObjectMgr->AddCreatureTemplateForTest(petTmpl);
        _petTemplate = sObjectMgr->GetCreatureTemplate(TEST_PET_ENTRY);

        CreatureTemplate demonTmpl{};
        demonTmpl.Entry = TEST_DEMON_ENTRY;
        demonTmpl.type = CREATURE_TYPE_DEMON;
        demonTmpl.faction = TEST_FACTION_HOSTILE_TO_ALL;
        demonTmpl.unit_class = CLASS_WARRIOR;
        demonTmpl.minlevel = 80;
        demonTmpl.maxlevel = 80;
        demonTmpl.BaseAttackTime = 2000;
        demonTmpl.RangeAttackTime = 2000;
        demonTmpl.DamageModifier = 1.0f;
        demonTmpl.BaseVariance = 1.0f;
        demonTmpl.RangeVariance = 1.0f;
        demonTmpl.ModHealth = 1.0f;
        demonTmpl.ModMana = 1.0f;
        demonTmpl.ModArmor = 1.0f;
        demonTmpl.ModExperience = 1.0f;
        demonTmpl.HoverHeight = 1.0f;
        demonTmpl.detection_range = 20.0f;
        demonTmpl.speed_walk = 1.0f;
        demonTmpl.speed_run = 1.14286f;
        demonTmpl.speed_swim = 1.0f;
        demonTmpl.speed_flight = 1.0f;
        sObjectMgr->AddCreatureTemplateForTest(demonTmpl);
        _demonTemplate = sObjectMgr->GetCreatureTemplate(TEST_DEMON_ENTRY);
    }

    void TearDown() override
    {
        if (Warlock)
        {
            Warlock->InterruptSpell(CURRENT_GENERIC_SPELL);
            Warlock->m_Events.KillAllEvents(true);
            Warlock->RemoveAllAuras();
        }

        DetachActivePet();
        DetachCharmedDemon();

        if (Warlock)
            Warlock->CombatStop();

        sObjectMgr->RemoveCreatureTemplateForTest(TEST_DEMON_ENTRY);
        sObjectMgr->RemoveCreatureTemplateForTest(TEST_PET_ENTRY);

        IntegrationTestFixture::TearDown();
    }

    TestPet* AttachPet(ObjectGuid::LowType guidLow)
    {
        DetachActivePet();

        _activePet = new TestPet(Warlock, SUMMON_PET);
        _activePet->ForceInitValues(guidLow, _petTemplate);
        _activePet->SetMap(GetTestMap());
        GetTestMap()->GetObjectsStore().Insert<Creature>(_activePet->GetGUID(), _activePet);
        _activePet->AddToWorld();
        Warlock->SetMinion(_activePet, true);
        return _activePet;
    }

    TestDemon* AttachCharmedDemon(ObjectGuid::LowType guidLow)
    {
        DetachCharmedDemon();

        _charmedDemon = new TestDemon();
        _charmedDemon->ForceInitValues(guidLow, TEST_DEMON_ENTRY);
        _charmedDemon->SetCreatureTemplateForTest(_demonTemplate);
        _charmedDemon->SetTestMap(GetTestMap());
        _charmedDemon->SetInWorld(true);
        _charmedDemon->SetAlive(true);
        _charmedDemon->SetPhase(1);
        _charmedDemon->SetFaction(TEST_FACTION_HOSTILE_TO_ALL);
        _charmedDemon->SetLevel(80);
        _charmedDemon->SetMaxHealth(10000);
        _charmedDemon->SetHealth(10000);
        _charmedDemon->SetDisplayId(TEST_MODEL_ID);
        _charmedDemon->SetNativeDisplayId(TEST_MODEL_ID);
        _charmedDemon->Relocate(5.0f, 0.0f, 0.0f, 0.0f);
        _charmedDemon->InitializeThreatManager();
        GetTestMap()->GetObjectsStore().Insert<Creature>(_charmedDemon->GetGUID(), _charmedDemon);

        Warlock->AddAura(sSpellMgr->GetSpellInfo(TEST_SPELL_CHARM_AURA), 0x1, _charmedDemon);
        return _charmedDemon;
    }

    void DetachActivePet()
    {
        if (!_activePet)
            return;

        if (Warlock && Warlock->GetPetGUID() == _activePet->GetGUID())
            Warlock->SetMinion(_activePet, false);

        GetTestMap()->GetObjectsStore().Remove<Creature>(_activePet->GetGUID());
        if (_activePet->IsInWorld())
            _activePet->RemoveFromWorld();

        delete _activePet;
        _activePet = nullptr;
    }

    void DetachCharmedDemon()
    {
        if (!_charmedDemon)
            return;

        _charmedDemon->RemoveAllAuras();
        // The demon attacks its former master as soon as the charm is gone
        _charmedDemon->CombatStop();
        _charmedDemon->GetMotionMaster()->Clear();
        _charmedDemon->CleanupCombatState();
        GetTestMap()->GetObjectsStore().Remove<Creature>(_charmedDemon->GetGUID());
        delete _charmedDemon;
        _charmedDemon = nullptr;
    }

    TestPlayer* Warlock = nullptr;

private:
    TestPet* _activePet = nullptr;
    TestDemon* _charmedDemon = nullptr;
    CreatureTemplate const* _petTemplate = nullptr;
    CreatureTemplate const* _demonTemplate = nullptr;
};
} // namespace

TEST_F(DismissPetOnCastTest, FailedFinalCheckKeepsPetAndSucceedingCastDismissesIt)
{
    TestPet* pet = AttachPet(9912);
    ASSERT_EQ(Warlock->GetPet(), pet);

    SpellInfo const* dismissSpell = sSpellMgr->GetSpellInfo(TEST_SPELL_DISMISS_CAST);
    SpellCastTargets targets;

    auto* failedCast = new Spell(Warlock, dismissSpell, TRIGGERED_NONE);
    ASSERT_EQ(failedCast->prepare(&targets), SPELL_CAST_OK);
    ASSERT_EQ(failedCast->getState(), SPELL_STATE_PREPARING);

    // Lose mana mid-cast so the final check at cast completion fails with SPELL_FAILED_NO_POWER.
    Warlock->SetPower(POWER_MANA, 0);
    failedCast->update(500);

    EXPECT_EQ(Warlock->GetPet(), pet);
    EXPECT_EQ(Warlock->GetPetGUID(), pet->GetGUID());

    // With mana restored, a succeeding cast still dismisses the pet.
    Warlock->SetPower(POWER_MANA, 1000);
    Warlock->GetSpellHistory()->CancelGlobalCooldown(dismissSpell);

    auto* okCast = new Spell(Warlock, dismissSpell, TRIGGERED_NONE);
    ASSERT_EQ(okCast->prepare(&targets), SPELL_CAST_OK);
    okCast->update(500);

    EXPECT_EQ(Warlock->GetPet(), nullptr);
    EXPECT_TRUE(Warlock->GetPetGUID().IsEmpty());
}

TEST_F(DismissPetOnCastTest, FailedFinalCheckKeepsCharmAndSucceedingCastRemovesIt)
{
    TestDemon* demon = AttachCharmedDemon(9913);
    ASSERT_EQ(Warlock->GetCharm(), demon);
    ASSERT_TRUE(demon->HasAura(TEST_SPELL_CHARM_AURA, Warlock->GetGUID()));

    SpellInfo const* dismissSpell = sSpellMgr->GetSpellInfo(TEST_SPELL_DISMISS_CAST);
    SpellCastTargets targets;

    auto* failedCast = new Spell(Warlock, dismissSpell, TRIGGERED_NONE);
    ASSERT_EQ(failedCast->prepare(&targets), SPELL_CAST_OK);
    ASSERT_EQ(failedCast->getState(), SPELL_STATE_PREPARING);

    // Lose mana mid-cast so the final check at cast completion fails with SPELL_FAILED_NO_POWER.
    Warlock->SetPower(POWER_MANA, 0);
    failedCast->update(500);

    EXPECT_EQ(Warlock->GetCharm(), demon);
    EXPECT_EQ(Warlock->GetCharmGUID(), demon->GetGUID());
    EXPECT_TRUE(demon->HasAura(TEST_SPELL_CHARM_AURA, Warlock->GetGUID()));

    // With mana restored, a succeeding cast still removes the charm.
    Warlock->SetPower(POWER_MANA, 1000);
    Warlock->GetSpellHistory()->CancelGlobalCooldown(dismissSpell);

    auto* okCast = new Spell(Warlock, dismissSpell, TRIGGERED_NONE);
    ASSERT_EQ(okCast->prepare(&targets), SPELL_CAST_OK);
    okCast->update(500);

    EXPECT_EQ(Warlock->GetCharm(), nullptr);
    EXPECT_TRUE(Warlock->GetCharmGUID().IsEmpty());
    EXPECT_FALSE(demon->HasAura(TEST_SPELL_CHARM_AURA, Warlock->GetGUID()));
}
