/*
 * This file is part of the AzerothCore Project. See AUTHORS file for Copyright information
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS
 * FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program. If not, see <http://www.gnu.org/licenses/>.
 */

// Game headers before IntegrationTestFixture.h (which pulls in using namespace testing).
#include "DBCStores.h"
#include "DBCStructure.h"
#include "Define.h"
#include "GameTime.h"
#include "MotionMaster.h"
#include "MovementGenerator.h"
#include "ObjectGuid.h"
#include "Player.h"
#include "SharedDefines.h"
#include "Spell.h"
#include "SpellAuraDefines.h"
#include "SpellDefines.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "Unit.h"
#include "UnitDefines.h"
#include "UpdateFields.h"
#include "Util.h"
#include "IntegrationTestFixture.h"
#include "gtest/gtest.h"

/*
 * Verifies that CheckCast does not strip Warbringer movement-impairing auras before a charge cast
 * actually launches, while a launching charge still clears them even when the target is immune.
 */

namespace
{
constexpr uint32 TEST_MODEL_ID = 99890;
constexpr uint32 TEST_DURATION_5S_ID = 99890;
constexpr uint32 TEST_RANGE_30YD_ID = 99890;

constexpr uint32 TEST_SPELL_WARBRINGER = 99890;
constexpr uint32 TEST_SPELL_INTERVENE = 99891;
constexpr uint32 TEST_SPELL_INTERVENE_DEAD_TARGET = 99892;
constexpr uint32 TEST_SPELL_ROOT = 99893;
constexpr uint32 TEST_SPELL_SNARE = 99894;
constexpr uint32 TEST_SPELL_NON_MECHANIC_ROOT = 99895;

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

class FailedCastSideEffectsTest : public IntegrationTestFixture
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

        SpellEntry* warbringer = MakeBaseSpellEntry(TEST_SPELL_WARBRINGER);
        warbringer->Attributes = SPELL_ATTR0_PASSIVE;
        warbringer->SpellFamilyName = SPELLFAMILY_WARRIOR;
        warbringer->Effect[EFFECT_0] = SPELL_EFFECT_APPLY_AURA;
        warbringer->EffectApplyAuraName[EFFECT_0] = SPELL_AURA_OVERRIDE_CLASS_SCRIPTS;
        warbringer->EffectImplicitTargetA[EFFECT_0] = TARGET_UNIT_CASTER;
        warbringer->EffectMiscValue[EFFECT_0] = 6953;
        warbringer->EffectSpellClassMask[EFFECT_0] = flag96(0, 0x10000, 0);
        registerSpell(warbringer);

        SpellEntry* intervene = MakeBaseSpellEntry(TEST_SPELL_INTERVENE);
        intervene->SpellFamilyName = SPELLFAMILY_WARRIOR;
        intervene->SpellFamilyFlags = flag96(0, 0x10000, 0);
        intervene->Effect[EFFECT_0] = SPELL_EFFECT_CHARGE;
        intervene->EffectImplicitTargetA[EFFECT_0] = TARGET_UNIT_TARGET_ALLY;
        registerSpell(intervene);

        SpellEntry* interveneDead = MakeBaseSpellEntry(TEST_SPELL_INTERVENE_DEAD_TARGET);
        interveneDead->AttributesEx2 = SPELL_ATTR2_ALLOW_DEAD_TARGET;
        interveneDead->SpellFamilyName = SPELLFAMILY_WARRIOR;
        interveneDead->SpellFamilyFlags = flag96(0, 0x10000, 0);
        interveneDead->Effect[EFFECT_0] = SPELL_EFFECT_CHARGE;
        interveneDead->EffectImplicitTargetA[EFFECT_0] = TARGET_UNIT_TARGET_ALLY;
        registerSpell(interveneDead);

        SpellEntry* rootSpell = MakeBaseSpellEntry(TEST_SPELL_ROOT);
        rootSpell->DurationIndex = TEST_DURATION_5S_ID;
        rootSpell->Mechanic = MECHANIC_ROOT;
        rootSpell->Effect[EFFECT_0] = SPELL_EFFECT_APPLY_AURA;
        rootSpell->EffectApplyAuraName[EFFECT_0] = SPELL_AURA_MOD_ROOT;
        rootSpell->EffectImplicitTargetA[EFFECT_0] = TARGET_UNIT_CASTER;
        registerSpell(rootSpell);

        SpellEntry* snareSpell = MakeBaseSpellEntry(TEST_SPELL_SNARE);
        snareSpell->DurationIndex = TEST_DURATION_5S_ID;
        snareSpell->Mechanic = MECHANIC_SNARE;
        snareSpell->Effect[EFFECT_0] = SPELL_EFFECT_APPLY_AURA;
        snareSpell->EffectApplyAuraName[EFFECT_0] = SPELL_AURA_MOD_DECREASE_SPEED;
        snareSpell->EffectBasePoints[EFFECT_0] = -50;
        snareSpell->EffectImplicitTargetA[EFFECT_0] = TARGET_UNIT_CASTER;
        registerSpell(snareSpell);

        SpellEntry* nonMechanicRoot = MakeBaseSpellEntry(TEST_SPELL_NON_MECHANIC_ROOT);
        nonMechanicRoot->DurationIndex = TEST_DURATION_5S_ID;
        nonMechanicRoot->Effect[EFFECT_0] = SPELL_EFFECT_APPLY_AURA;
        nonMechanicRoot->EffectApplyAuraName[EFFECT_0] = SPELL_AURA_MOD_ROOT;
        nonMechanicRoot->EffectImplicitTargetA[EFFECT_0] = TARGET_UNIT_CASTER;
        registerSpell(nonMechanicRoot);
    }

    static void TearDownTestSuite()
    {
        for (uint32 id : { TEST_SPELL_WARBRINGER, TEST_SPELL_INTERVENE, TEST_SPELL_INTERVENE_DEAD_TARGET,
            TEST_SPELL_ROOT, TEST_SPELL_SNARE, TEST_SPELL_NON_MECHANIC_ROOT })
        {
            sSpellMgr->SetSpellInfoForTest(id, nullptr);
            sSpellStore.SetEntry(id, nullptr);
        }

        sSpellRangeStore.SetEntry(TEST_RANGE_30YD_ID, nullptr);
        sSpellDurationStore.SetEntry(TEST_DURATION_5S_ID, nullptr);
        sCreatureDisplayInfoStore.SetEntry(TEST_MODEL_ID, nullptr);
        sCreatureModelDataStore.SetEntry(TEST_MODEL_ID, nullptr);
    }

    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        GameTime::UpdateGameTimers();

        Warrior = CreateConfiguredPlayer(9891, "WarrCaster", CLASS_WARRIOR, 0.0f, 0.0f);
        Ally = CreateConfiguredPlayer(9892, "AllyTarget", CLASS_PRIEST, 10.0f, 0.0f);
    }

    void TearDown() override
    {
        for (Player* player : { Warrior, Ally })
        {
            player->RemoveAllAuras();
            player->InterruptSpell(CURRENT_GENERIC_SPELL);
            player->m_Events.KillAllEvents(true);
        }

        IntegrationTestFixture::TearDown();
    }

    TestPlayer* CreateConfiguredPlayer(ObjectGuid::LowType guid, char const* name, Classes cls, float x, float y)
    {
        TestPlayer* player = CreateTestPlayer(guid, name);
        player->SetByteValue(UNIT_FIELD_BYTES_0, 1, cls);
        player->SetLevel(80);
        player->SetMaxHealth(10000);
        player->SetHealth(10000);
        player->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
        player->SetUnitFlag(UNIT_FLAG_PLAYER_CONTROLLED);
        player->SetDisplayId(TEST_MODEL_ID);
        player->SetNativeDisplayId(TEST_MODEL_ID);
        player->Relocate(x, y, 0.0f, 0.0f);
        return player;
    }

    TestPlayer* Warrior = nullptr;
    TestPlayer* Ally = nullptr;
};
} // namespace

TEST_F(FailedCastSideEffectsTest, WarbringerCheckCastKeepsRootUntilChargeLaunches)
{
    ASSERT_NE(Warrior->AddAura(sSpellMgr->GetSpellInfo(TEST_SPELL_WARBRINGER), 0x1, Warrior), nullptr);
    ASSERT_NE(Warrior->AddAura(sSpellMgr->GetSpellInfo(TEST_SPELL_ROOT), 0x1, Warrior), nullptr);
    ASSERT_NE(Warrior->AddAura(sSpellMgr->GetSpellInfo(TEST_SPELL_SNARE), 0x1, Warrior), nullptr);
    ASSERT_TRUE(Warrior->HasUnitState(UNIT_STATE_ROOT));

    SpellCastTargets targets;
    targets.SetUnitTarget(Ally);

    // CheckCast alone must not remove movement-impairing auras before the cast launches.
    {
        Spell checkSpell(Warrior, sSpellMgr->GetSpellInfo(TEST_SPELL_INTERVENE), TRIGGERED_NONE);
        checkSpell.InitExplicitTargets(targets);
        EXPECT_EQ(checkSpell.CheckCast(true), SPELL_CAST_OK);
    }

    EXPECT_TRUE(Warrior->HasAura(TEST_SPELL_ROOT));
    EXPECT_TRUE(Warrior->HasAura(TEST_SPELL_SNARE));
    EXPECT_TRUE(Warrior->HasUnitState(UNIT_STATE_ROOT));

    // A cast clears them, also when the target is immune to the charge.
    Ally->ApplySpellImmune(0, IMMUNITY_EFFECT, SPELL_EFFECT_CHARGE, true);
    auto* immuneSpell = new Spell(Warrior, sSpellMgr->GetSpellInfo(TEST_SPELL_INTERVENE), TRIGGERED_NONE);
    EXPECT_EQ(immuneSpell->prepare(&targets), SPELL_CAST_OK);

    EXPECT_FALSE(Warrior->HasAura(TEST_SPELL_ROOT));
    EXPECT_FALSE(Warrior->HasAura(TEST_SPELL_SNARE));
    EXPECT_FALSE(Warrior->HasUnitState(UNIT_STATE_ROOT));

    ASSERT_NE(Warrior->AddAura(sSpellMgr->GetSpellInfo(TEST_SPELL_ROOT), 0x1, Warrior), nullptr);
    ASSERT_NE(Warrior->AddAura(sSpellMgr->GetSpellInfo(TEST_SPELL_SNARE), 0x1, Warrior), nullptr);
    Ally->ApplySpellImmune(0, IMMUNITY_EFFECT, SPELL_EFFECT_CHARGE, false);
    auto* launchSpell = new Spell(Warrior, sSpellMgr->GetSpellInfo(TEST_SPELL_INTERVENE), TRIGGERED_NONE);
    EXPECT_EQ(launchSpell->prepare(&targets), SPELL_CAST_OK);

    EXPECT_FALSE(Warrior->HasAura(TEST_SPELL_ROOT));
    EXPECT_FALSE(Warrior->HasAura(TEST_SPELL_SNARE));
    EXPECT_FALSE(Warrior->HasUnitState(UNIT_STATE_ROOT));
}

TEST_F(FailedCastSideEffectsTest, WarbringerFailedChargeKeepsRootAndSnare)
{
    ASSERT_NE(Warrior->AddAura(sSpellMgr->GetSpellInfo(TEST_SPELL_WARBRINGER), 0x1, Warrior), nullptr);
    ASSERT_NE(Warrior->AddAura(sSpellMgr->GetSpellInfo(TEST_SPELL_ROOT), 0x1, Warrior), nullptr);
    ASSERT_NE(Warrior->AddAura(sSpellMgr->GetSpellInfo(TEST_SPELL_SNARE), 0x1, Warrior), nullptr);
    ASSERT_TRUE(Warrior->HasUnitState(UNIT_STATE_ROOT));

    Ally->setDeathState(DeathState::Dead);

    SpellCastTargets targets;
    targets.SetUnitTarget(Ally);

    auto* spell = new Spell(Warrior, sSpellMgr->GetSpellInfo(TEST_SPELL_INTERVENE_DEAD_TARGET), TRIGGERED_NONE);
    EXPECT_EQ(spell->prepare(&targets), SPELL_FAILED_BAD_TARGETS);

    EXPECT_TRUE(Warrior->HasAura(TEST_SPELL_ROOT));
    EXPECT_TRUE(Warrior->HasAura(TEST_SPELL_SNARE));
    EXPECT_TRUE(Warrior->HasUnitState(UNIT_STATE_ROOT));
}

TEST_F(FailedCastSideEffectsTest, WarbringerNonRemovableRootFailsWithoutStrippingRoot)
{
    ASSERT_NE(Warrior->AddAura(sSpellMgr->GetSpellInfo(TEST_SPELL_WARBRINGER), 0x1, Warrior), nullptr);
    ASSERT_NE(Warrior->AddAura(sSpellMgr->GetSpellInfo(TEST_SPELL_ROOT), 0x1, Warrior), nullptr);
    ASSERT_NE(Warrior->AddAura(sSpellMgr->GetSpellInfo(TEST_SPELL_NON_MECHANIC_ROOT), 0x1, Warrior), nullptr);
    ASSERT_TRUE(Warrior->HasUnitState(UNIT_STATE_ROOT));

    SpellCastTargets targets;
    targets.SetUnitTarget(Ally);

    auto* spell = new Spell(Warrior, sSpellMgr->GetSpellInfo(TEST_SPELL_INTERVENE), TRIGGERED_NONE);
    EXPECT_EQ(spell->prepare(&targets), SPELL_FAILED_ROOTED);

    EXPECT_TRUE(Warrior->HasAura(TEST_SPELL_ROOT));
    EXPECT_TRUE(Warrior->HasAura(TEST_SPELL_NON_MECHANIC_ROOT));
    EXPECT_TRUE(Warrior->HasUnitState(UNIT_STATE_ROOT));
}
