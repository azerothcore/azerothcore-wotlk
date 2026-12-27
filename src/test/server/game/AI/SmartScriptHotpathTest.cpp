/*
 * This file is part of the AzerothCore Project. See AUTHORS file for Copyright information
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the
 * Free Software Foundation; either version 2 of the License, or (at your
 * option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for
 * more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program. If not, see <http://www.gnu.org/licenses/>.
 */

#include "Creature.h"
#include "CreatureAI.h"
#include "DBCStores.h"
#include "DBCStructure.h"
#include "GridDefines.h"
#include "GridNotifiers.h"
#include "MotionMaster.h"
#include "MovementGenerator.h"
#include "ObjectMgr.h"
#include "PassiveAI.h"
#include "SmartAI.h"
#include "SmartScript.h"
#include "SmartScriptMgr.h"
// Include IntegrationTestFixture.h after game headers: it pulls in `using namespace testing;`
// which clashes with core `Field` and `Optional` in headers included below it.
#include "IntegrationTestFixture.h"
#include "gtest/gtest.h"
#include <memory>
#include <string>
#include <vector>

namespace
{
constexpr uint32 TEST_FACTION_FRIENDLY_PASSIVE = 90010;
constexpr uint32 TEST_FACTION_CONTESTED_GUARD = 90011;
constexpr uint32 TEST_FACTION_REPUTATION_NEUTRAL = 90012;
constexpr uint32 TEST_FACTION_ENTRY_REPUTABLE = 90012;
constexpr uint32 TEST_FACTION_FRIENDLY_ALLY = 90013;
constexpr uint32 TEST_FACTION_ENTRY_NON_REPUTABLE = 90013;
constexpr uint32 TEST_FACTION_NEUTRAL_TO_ALL = 90014;

class SmartHotpathTestCreature : public TestCreature
{
public:
    void SetCustomTemplate(CreatureTemplate const* tmpl)
    {
        m_creatureInfo = tmpl;
    }

    void ForceFactionRaw(uint32 faction)
    {
        SetUInt32Value(UNIT_FIELD_FACTIONTEMPLATE, faction);
    }
};

SmartScriptHolder MakeHolder(uint32 eventId, SMART_EVENT eventType, SMART_ACTION actionType,
                             uint32 eventFlags = 0, uint32 phaseMask = 0, uint32 link = 0)
{
    SmartScriptHolder holder;
    holder.entryOrGuid = 999001;
    holder.source_type = SMART_SCRIPT_TYPE_CREATURE;
    holder.event_id = eventId;
    holder.link = link;
    holder.event.type = eventType;
    holder.event.event_flags = eventFlags;
    holder.event.event_phase_mask = phaseMask;
    holder.event.event_chance = 100;
    holder.action.type = actionType;
    holder.target.type = SMART_TARGET_SELF;
    SmartScript::InitTimer(holder);
    return holder;
}

class SmartScriptHotpathTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        EnsureFriendlyFactionTemplate();

        if (!sMovementGeneratorRegistry->HasItem(IDLE_MOTION_TYPE))
            (new IdleMovementFactory())->RegisterSelf();
    }

    void TearDown() override
    {
        for (SmartHotpathTestCreature* creature : _customCreatures)
        {
            creature->AttackStop();
            creature->RemoveAllAttackers();
        }

        for (SmartHotpathTestCreature* creature : _customCreatures)
        {
            GetTestMap()->GetObjectsStore().Remove<Creature>(creature->GetGUID());
            if (creature->IsInGrid())
                creature->RemoveFromGrid();

            if (creature->IsInWorld())
                creature->RemoveFromWorld();

            delete creature;
        }
        _customCreatures.clear();
        _customTemplates.clear();

        for (uint32 entry : _registeredTemplateEntries)
            sObjectMgr->RemoveCreatureTemplateForTest(entry);

        _registeredTemplateEntries.clear();

        IntegrationTestFixture::TearDown();
    }

    SmartHotpathTestCreature* CreateSmartCreature(ObjectGuid::LowType guidLow, uint32 entry, uint32 factionId,
                                                  uint32 flagsExtra = 0, uint32 creatureType = CREATURE_TYPE_HUMANOID,
                                                  uint32 typeFlags = 0, std::string const& aiName = "SmartAI")
    {
        auto tmpl = std::make_unique<CreatureTemplate>();
        tmpl->Entry = entry;
        tmpl->faction = factionId;
        tmpl->minlevel = 80;
        tmpl->maxlevel = 80;
        tmpl->unit_class = CLASS_WARRIOR;
        tmpl->DamageModifier = 1.0f;
        tmpl->BaseAttackTime = 2000;
        tmpl->RangeAttackTime = 2000;
        tmpl->BaseVariance = 1.0f;
        tmpl->RangeVariance = 1.0f;
        tmpl->ModHealth = 1.0f;
        tmpl->ModMana = 1.0f;
        tmpl->ModArmor = 1.0f;
        tmpl->ModExperience = 1.0f;
        tmpl->HoverHeight = 1.0f;
        tmpl->detection_range = 20.0f;
        tmpl->flags_extra = flagsExtra;
        tmpl->type = creatureType;
        tmpl->type_flags = typeFlags;
        tmpl->AIName = aiName;
        tmpl->ScriptID = 0;

        CreatureTemplate const* rawTmpl = tmpl.get();
        _customTemplates.push_back(std::move(tmpl));

        auto* creature = new SmartHotpathTestCreature();
        creature->ForceInitValues(guidLow, entry);
        creature->SetEntry(entry);
        creature->SetCustomTemplate(rawTmpl);
        creature->SetTestMap(GetTestMap());
        creature->SetInWorld(true);
        creature->SetAlive(true);
        creature->SetPhase(1);
        creature->ForceFactionRaw(factionId);
        creature->SetLevel(80);
        creature->SetMaxHealth(10000);
        creature->SetHealth(10000);
        creature->SetUInt32Value(UNIT_FIELD_NATIVEDISPLAYID, 1);
        creature->SetUInt32Value(UNIT_FIELD_DISPLAYID, 1);
        creature->InitializeThreatManager();
        _customCreatures.push_back(creature);
        return creature;
    }

    static void EnsureFriendlyFactionTemplate()
    {
        if (sFactionTemplateStore.LookupEntry(TEST_FACTION_FRIENDLY_PASSIVE))
            return;

        auto* ft = new FactionTemplateEntry();
        ft->ID = TEST_FACTION_FRIENDLY_PASSIVE;
        ft->faction = 0;
        ft->factionFlags = 0;
        ft->ourMask = FACTION_MASK_PLAYER;
        ft->friendlyMask = FACTION_MASK_PLAYER;
        ft->hostileMask = 0;
        for (uint32 i = 0; i < MAX_FACTION_RELATIONS; ++i)
        {
            ft->enemyFaction[i] = 0;
            ft->friendFaction[i] = 0;
        }
        sFactionTemplateStore.SetEntry(TEST_FACTION_FRIENDLY_PASSIVE, ft);

        auto* guardFt = new FactionTemplateEntry();
        guardFt->ID = TEST_FACTION_CONTESTED_GUARD;
        guardFt->faction = TEST_FACTION_ENTRY_NON_REPUTABLE;
        guardFt->factionFlags = FACTION_TEMPLATE_FLAG_ATTACK_PVP_ACTIVE_PLAYERS;
        guardFt->ourMask = FACTION_MASK_PLAYER;
        guardFt->friendlyMask = FACTION_MASK_PLAYER;
        guardFt->hostileMask = 0;
        for (uint32 i = 0; i < MAX_FACTION_RELATIONS; ++i)
        {
            guardFt->enemyFaction[i] = 0;
            guardFt->friendFaction[i] = 0;
        }
        sFactionTemplateStore.SetEntry(TEST_FACTION_CONTESTED_GUARD, guardFt);

        auto* repFaction = new FactionEntry();
        repFaction->ID = TEST_FACTION_ENTRY_REPUTABLE;
        repFaction->reputationListID = 1;
        sFactionStore.SetEntry(TEST_FACTION_ENTRY_REPUTABLE, repFaction);

        auto* repFt = new FactionTemplateEntry();
        repFt->ID = TEST_FACTION_REPUTATION_NEUTRAL;
        repFt->faction = TEST_FACTION_ENTRY_REPUTABLE;
        repFt->factionFlags = 0;
        repFt->ourMask = FACTION_MASK_PLAYER;
        repFt->friendlyMask = 0;
        repFt->hostileMask = 0;
        for (uint32 i = 0; i < MAX_FACTION_RELATIONS; ++i)
        {
            repFt->enemyFaction[i] = 0;
            repFt->friendFaction[i] = 0;
        }
        sFactionTemplateStore.SetEntry(TEST_FACTION_REPUTATION_NEUTRAL, repFt);

        auto* nonRepFaction = new FactionEntry();
        nonRepFaction->ID = TEST_FACTION_ENTRY_NON_REPUTABLE;
        nonRepFaction->reputationListID = -1;
        sFactionStore.SetEntry(TEST_FACTION_ENTRY_NON_REPUTABLE, nonRepFaction);

        auto* allyFt = new FactionTemplateEntry();
        allyFt->ID = TEST_FACTION_FRIENDLY_ALLY;
        allyFt->faction = TEST_FACTION_ENTRY_NON_REPUTABLE;
        allyFt->factionFlags = 0;
        allyFt->ourMask = FACTION_MASK_PLAYER;
        allyFt->friendlyMask = FACTION_MASK_PLAYER;
        allyFt->hostileMask = 0;
        for (uint32 i = 0; i < MAX_FACTION_RELATIONS; ++i)
        {
            allyFt->enemyFaction[i] = 0;
            allyFt->friendFaction[i] = 0;
        }
        sFactionTemplateStore.SetEntry(TEST_FACTION_FRIENDLY_ALLY, allyFt);

        auto* neutralAllFt = new FactionTemplateEntry();
        neutralAllFt->ID = TEST_FACTION_NEUTRAL_TO_ALL;
        neutralAllFt->faction = TEST_FACTION_ENTRY_NON_REPUTABLE;
        neutralAllFt->factionFlags = 0;
        neutralAllFt->ourMask = 0;
        neutralAllFt->friendlyMask = 0;
        neutralAllFt->hostileMask = 0;
        for (uint32 i = 0; i < MAX_FACTION_RELATIONS; ++i)
        {
            neutralAllFt->enemyFaction[i] = 0;
            neutralAllFt->friendFaction[i] = 0;
        }
        sFactionTemplateStore.SetEntry(TEST_FACTION_NEUTRAL_TO_ALL, neutralAllFt);

        if (!sCreatureModelDataStore.LookupEntry(1))
        {
            auto* md = new CreatureModelDataEntry();
            md->Id = 1;
            md->Scale = 1.0f;
            md->CollisionWidth = 1.0f;
            md->CollisionHeight = 2.0f;
            sCreatureModelDataStore.SetEntry(1, md);
        }

        if (!sCreatureDisplayInfoStore.LookupEntry(1))
        {
            auto* di = new CreatureDisplayInfoEntry();
            di->Displayid = 1;
            di->ModelId = 1;
            di->scale = 1.0f;
            sCreatureDisplayInfoStore.SetEntry(1, di);
        }
    }

    void RegisterNormalTemplate(uint32 entry, std::string const& aiName)
    {
        CreatureTemplate normalTmpl{};
        normalTmpl.Entry = entry;
        normalTmpl.AIName = aiName;
        normalTmpl.ScriptID = 0;
        sObjectMgr->AddCreatureTemplateForTest(normalTmpl);
        _registeredTemplateEntries.push_back(entry);
    }

    std::vector<std::unique_ptr<CreatureTemplate>> _customTemplates;
    std::vector<SmartHotpathTestCreature*> _customCreatures;
    std::vector<uint32> _registeredTemplateEntries;
};
}

TEST_F(SmartScriptHotpathTest, TimedAndCombatOnlyEventClassification)
{
    EXPECT_TRUE(SmartScript::IsTimedEvent(SMART_EVENT_UPDATE_IC));
    EXPECT_TRUE(SmartScript::IsTimedEvent(SMART_EVENT_UPDATE_OOC));
    EXPECT_TRUE(SmartScript::IsTimedEvent(SMART_EVENT_UPDATE));
    EXPECT_TRUE(SmartScript::IsTimedEvent(SMART_EVENT_HEALTH_PCT));
    EXPECT_TRUE(SmartScript::IsTimedEvent(SMART_EVENT_MANA_PCT));
    EXPECT_TRUE(SmartScript::IsTimedEvent(SMART_EVENT_RANGE));
    EXPECT_TRUE(SmartScript::IsTimedEvent(SMART_EVENT_HAS_AURA));
    EXPECT_TRUE(SmartScript::IsTimedEvent(SMART_EVENT_FRIENDLY_MISSING_BUFF));
    EXPECT_TRUE(SmartScript::IsTimedEvent(SMART_EVENT_IS_IN_MELEE_RANGE));
    EXPECT_TRUE(SmartScript::IsTimedEvent(SMART_EVENT_NEAR_PLAYERS));

    EXPECT_FALSE(SmartScript::IsTimedEvent(SMART_EVENT_AGGRO));
    EXPECT_FALSE(SmartScript::IsTimedEvent(SMART_EVENT_DEATH));
    EXPECT_FALSE(SmartScript::IsTimedEvent(SMART_EVENT_OOC_LOS));
    EXPECT_FALSE(SmartScript::IsTimedEvent(SMART_EVENT_IC_LOS));
    EXPECT_FALSE(SmartScript::IsTimedEvent(SMART_EVENT_LINK));
    EXPECT_FALSE(SmartScript::IsTimedEvent(SMART_EVENT_DATA_SET));
    EXPECT_FALSE(SmartScript::IsTimedEvent(SMART_EVENT_RESPAWN));
    EXPECT_FALSE(SmartScript::IsTimedEvent(SMART_EVENT_RESET));

    EXPECT_TRUE(SmartScript::IsCombatOnlyTimedEvent(SMART_EVENT_UPDATE_IC));
    EXPECT_TRUE(SmartScript::IsCombatOnlyTimedEvent(SMART_EVENT_HEALTH_PCT));
    EXPECT_TRUE(SmartScript::IsCombatOnlyTimedEvent(SMART_EVENT_RANGE));
    EXPECT_TRUE(SmartScript::IsCombatOnlyTimedEvent(SMART_EVENT_FRIENDLY_HEALTH_PCT));
    EXPECT_FALSE(SmartScript::IsCombatOnlyTimedEvent(SMART_EVENT_UPDATE_OOC));
    EXPECT_FALSE(SmartScript::IsCombatOnlyTimedEvent(SMART_EVENT_UPDATE));
    EXPECT_FALSE(SmartScript::IsCombatOnlyTimedEvent(SMART_EVENT_HAS_AURA));
    EXPECT_FALSE(SmartScript::IsCombatOnlyTimedEvent(SMART_EVENT_NEAR_PLAYERS));
}

TEST_F(SmartScriptHotpathTest, EventMaskTracksFillAndDynamicInstall)
{
    SmartHotpathTestCreature* creature = CreateSmartCreature(101, 99101, TEST_FACTION_HOSTILE_TO_ALL);
    creature->AIM_Initialize(new SmartAI(creature));
    SmartScript* script = CAST_AI(SmartAI, creature->AI())->GetScript();

    EXPECT_FALSE(script->HasEvent(SMART_EVENT_AGGRO));
    EXPECT_FALSE(script->HasLOSEvent());
    EXPECT_FALSE(script->HasEvent(SMART_EVENT_AC_END));

    SmartAIEventList list;
    list.push_back(MakeHolder(0, SMART_EVENT_DATA_SET, SMART_ACTION_SET_COUNTER));
    list.push_back(MakeHolder(1, SMART_EVENT_UPDATE_IC, SMART_ACTION_NONE));
    script->FillScript(list, creature, nullptr);

    EXPECT_TRUE(script->HasEvent(SMART_EVENT_DATA_SET));
    EXPECT_TRUE(script->HasEvent(SMART_EVENT_UPDATE_IC));
    EXPECT_FALSE(script->HasEvent(SMART_EVENT_DEATH));
    EXPECT_FALSE(script->HasLOSEvent());

    // Dynamically adding a LOS event updates the mask on OnUpdate (InstallEvents)
    script->AddEvent(SMART_EVENT_OOC_LOS, 0, 0, 10, 0, 0, 0, 0,
                     SMART_ACTION_NONE, 0, 0, 0, 0, 0, 0,
                     SMART_TARGET_NONE, 0, 0, 0, 0, 0);
    EXPECT_FALSE(script->HasLOSEvent());

    script->OnUpdate(50);
    EXPECT_TRUE(script->HasEvent(SMART_EVENT_OOC_LOS));
    EXPECT_TRUE(script->HasLOSEvent());
}

TEST_F(SmartScriptHotpathTest, NonTimedEventCooldownTicksAndReArms)
{
    SmartHotpathTestCreature* creature = CreateSmartCreature(102, 99102, TEST_FACTION_HOSTILE_TO_ALL);
    creature->AIM_Initialize(new SmartAI(creature));
    SmartScript* script = CAST_AI(SmartAI, creature->AI())->GetScript();

    SmartScriptHolder ev = MakeHolder(0, SMART_EVENT_DATA_SET, SMART_ACTION_SET_COUNTER);
    ev.event.dataSet.id = 7;
    ev.event.dataSet.value = 1;
    ev.event.dataSet.cooldownMin = 500;
    ev.event.dataSet.cooldownMax = 500;
    ev.action.setCounter.counterId = 1;
    ev.action.setCounter.value = 1;
    ev.action.setCounter.reset = 0;
    ev.action.setCounter.subtract = 0;

    SmartAIEventList list;
    list.push_back(ev);
    script->FillScript(list, creature, nullptr);

    // Idle updates before trigger leave the active non-timed event ready
    script->OnUpdate(50);
    script->OnUpdate(50);
    EXPECT_EQ(script->GetCounterValue(1), 0u);

    // First trigger fires and starts the 500 ms cooldown
    script->ProcessEventsFor(SMART_EVENT_DATA_SET, nullptr, 7, 1);
    EXPECT_EQ(script->GetCounterValue(1), 1u);

    // While on cooldown, a second trigger is ignored
    script->OnUpdate(300);
    script->ProcessEventsFor(SMART_EVENT_DATA_SET, nullptr, 7, 1);
    EXPECT_EQ(script->GetCounterValue(1), 1u);

    // Once cooldown expires via OnUpdate, the event fires again
    script->OnUpdate(250);
    script->ProcessEventsFor(SMART_EVENT_DATA_SET, nullptr, 7, 1);
    EXPECT_EQ(script->GetCounterValue(1), 2u);
}

TEST_F(SmartScriptHotpathTest, LinkedEventChainExecutesOnVectorStack)
{
    SmartHotpathTestCreature* creature = CreateSmartCreature(103, 99103, TEST_FACTION_HOSTILE_TO_ALL);
    creature->AIM_Initialize(new SmartAI(creature));
    SmartScript* script = CAST_AI(SmartAI, creature->AI())->GetScript();

    SmartAIEventList list;
    for (uint32 i = 0; i < 12; ++i)
    {
        SMART_EVENT const evType = (i == 0) ? SMART_EVENT_DATA_SET : SMART_EVENT_LINK;
        uint32 const nextLink = (i + 1 < 12) ? (i + 1) : 0;
        SmartScriptHolder h = MakeHolder(i, evType, SMART_ACTION_SET_COUNTER, 0, 0, nextLink);
        if (i == 0)
        {
            h.event.dataSet.id = 42;
            h.event.dataSet.value = 99;
        }
        h.action.setCounter.counterId = 5;
        h.action.setCounter.value = 1;
        h.action.setCounter.reset = 0;
        h.action.setCounter.subtract = 0;
        list.push_back(h);
    }

    script->FillScript(list, creature, nullptr);
    script->ProcessEventsFor(SMART_EVENT_DATA_SET, nullptr, 42, 99);
    EXPECT_EQ(script->GetCounterValue(5), 12u);
}

TEST_F(SmartScriptHotpathTest, OneShotTimedEventFiresOnceUntilReset)
{
    SmartHotpathTestCreature* creature = CreateSmartCreature(104, 99104, TEST_FACTION_HOSTILE_TO_ALL);
    creature->AIM_Initialize(new SmartAI(creature));
    SmartScript* script = CAST_AI(SmartAI, creature->AI())->GetScript();

    SmartScriptHolder ev = MakeHolder(0, SMART_EVENT_UPDATE_OOC, SMART_ACTION_SET_COUNTER,
                                      SMART_EVENT_FLAG_NOT_REPEATABLE);
    ev.event.minMaxRepeat.min = 100;
    ev.event.minMaxRepeat.max = 100;
    ev.event.minMaxRepeat.repeatMin = 100;
    ev.event.minMaxRepeat.repeatMax = 100;
    ev.action.setCounter.counterId = 2;
    ev.action.setCounter.value = 1;
    ev.action.setCounter.reset = 0;
    ev.action.setCounter.subtract = 0;
    SmartScript::InitTimer(ev);

    SmartAIEventList list;
    list.push_back(ev);
    script->FillScript(list, creature, nullptr);

    script->OnUpdate(50);
    EXPECT_EQ(script->GetCounterValue(2), 0u);

    script->OnUpdate(60);
    EXPECT_EQ(script->GetCounterValue(2), 1u);

    // Spent one-shot timed event must not re-fire
    script->OnUpdate(500);
    script->OnUpdate(500);
    EXPECT_EQ(script->GetCounterValue(2), 1u);

    // OnReset clears counters and re-arms the one-shot event
    script->OnReset();
    EXPECT_EQ(script->GetCounterValue(2), 0u);
    script->OnUpdate(150);
    EXPECT_EQ(script->GetCounterValue(2), 1u);
}

TEST_F(SmartScriptHotpathTest, CombatOnlyTimedEventSkipsOOCAndFiresInCombat)
{
    SmartHotpathTestCreature* creature = CreateSmartCreature(105, 99105, TEST_FACTION_HOSTILE_TO_ALL);
    SmartHotpathTestCreature* enemy = CreateSmartCreature(106, 99106, TEST_FACTION_HOSTILE_TO_MONSTERS);
    creature->AIM_Initialize(new SmartAI(creature));
    SmartScript* script = CAST_AI(SmartAI, creature->AI())->GetScript();

    // Put creature at 40% HP so SMART_EVENT_HEALTH_PCT (0..50%) would trigger if engaged
    creature->SetHealth(4000);

    SmartScriptHolder hpEv = MakeHolder(0, SMART_EVENT_HEALTH_PCT, SMART_ACTION_SET_COUNTER);
    hpEv.event.minMaxRepeat.min = 0;
    hpEv.event.minMaxRepeat.max = 50;
    hpEv.event.minMaxRepeat.repeatMin = 500;
    hpEv.event.minMaxRepeat.repeatMax = 500;
    hpEv.action.setCounter.counterId = 3;
    hpEv.action.setCounter.value = 1;
    hpEv.action.setCounter.reset = 0;
    hpEv.action.setCounter.subtract = 0;
    SmartScript::InitTimer(hpEv);

    SmartAIEventList list;
    list.push_back(hpEv);
    script->FillScript(list, creature, nullptr);

    // Out of combat: must not fire
    script->OnUpdate(50);
    script->OnUpdate(50);
    EXPECT_EQ(script->GetCounterValue(3), 0u);

    // Enter combat: must fire immediately on next tick and start 500 ms cooldown
    creature->AI()->EngagementStart(enemy);
    ASSERT_TRUE(creature->IsEngaged());

    script->OnUpdate(50);
    EXPECT_EQ(script->GetCounterValue(3), 1u);

    // Leave combat without OnReset(): the 500 ms cooldown must still count down while OOC
    creature->AI()->EngagementOver();
    ASSERT_FALSE(creature->IsEngaged());
    script->OnUpdate(300);
    script->OnUpdate(250);
    EXPECT_EQ(script->GetCounterValue(3), 1u);

    // Re-enter combat: cooldown already expired OOC, so it fires on the first combat tick
    creature->AI()->EngagementStart(enemy);
    script->OnUpdate(50);
    EXPECT_EQ(script->GetCounterValue(3), 2u);
}

TEST_F(SmartScriptHotpathTest, CombatOnlyTimedEventResetsStaleTimerAcrossOnResetAndOOC)
{
    SmartHotpathTestCreature* boss = CreateSmartCreature(108, 99108, TEST_FACTION_HOSTILE_TO_ALL);
    SmartHotpathTestCreature* player = CreateSmartCreature(109, 99109, TEST_FACTION_HOSTILE_TO_MONSTERS);
    boss->AIM_Initialize(new SmartAI(boss));
    CAST_AI(SmartAI, boss->AI())->SetSuppressEvade(true);
    SmartScript* script = CAST_AI(SmartAI, boss->AI())->GetScript();

    boss->SetHealth(4000); // 40% HP

    SmartScriptHolder hpEv = MakeHolder(0, SMART_EVENT_HEALTH_PCT, SMART_ACTION_SET_COUNTER);
    hpEv.event.minMaxRepeat.min = 0;
    hpEv.event.minMaxRepeat.max = 50;
    hpEv.event.minMaxRepeat.repeatMin = 30000;
    hpEv.event.minMaxRepeat.repeatMax = 30000;
    hpEv.action.setCounter.counterId = 1;
    hpEv.action.setCounter.value = 1;
    SmartScript::InitTimer(hpEv);

    SmartAIEventList list;
    list.push_back(hpEv);
    script->FillScript(list, boss, nullptr);

    // Pull 1: fires immediately and arms 30s repeat timer
    boss->AI()->EngagementStart(player);
    script->OnUpdate(50);
    ASSERT_EQ(script->GetCounterValue(1), 1u);

    // Wipe 1s later -> OnReset() must clear the stale 29s timer as well as re-arming active
    script->OnUpdate(1000);
    boss->AI()->EngagementOver();
    script->OnReset();
    EXPECT_EQ(script->GetCounterValue(1), 0u);
    EXPECT_TRUE(script->GetEvents()[0].active);
    EXPECT_EQ(script->GetEvents()[0].timer, 0u);

    // OOC idle ticks keep it ready
    for (int i = 0; i < 10; ++i)
        script->OnUpdate(50);

    // Pull 2: must fire on the very first 50 ms tick (not frozen for 29s)
    boss->AI()->EngagementStart(player);
    script->OnUpdate(50);
    EXPECT_EQ(script->GetCounterValue(1), 1u);
}

TEST_F(SmartScriptHotpathTest, CombatOnlyResidualTimerCountsDownOOCAfterVariableTickExit)
{
    SmartHotpathTestCreature* boss = CreateSmartCreature(110, 99110, TEST_FACTION_HOSTILE_TO_ALL);
    SmartHotpathTestCreature* player = CreateSmartCreature(111, 99111, TEST_FACTION_HOSTILE_TO_MONSTERS);
    boss->AIM_Initialize(new SmartAI(boss));
    CAST_AI(SmartAI, boss->AI())->SetSuppressEvade(true);
    SmartScript* script = CAST_AI(SmartAI, boss->AI())->GetScript();

    // Start at 40% HP so first fire arms a 70 ms repeat cooldown
    boss->SetHealth(4000);

    SmartScriptHolder hpEv = MakeHolder(0, SMART_EVENT_HEALTH_PCT, SMART_ACTION_SET_COUNTER);
    hpEv.event.minMaxRepeat.min = 0;
    hpEv.event.minMaxRepeat.max = 50;
    hpEv.event.minMaxRepeat.repeatMin = 70;
    hpEv.event.minMaxRepeat.repeatMax = 70;
    hpEv.action.setCounter.counterId = 4;
    hpEv.action.setCounter.value = 1;
    SmartScript::InitTimer(hpEv);

    SmartAIEventList list;
    list.push_back(hpEv);
    script->FillScript(list, boss, nullptr);

    boss->AI()->EngagementStart(player);
    script->OnUpdate(50);
    ASSERT_EQ(script->GetCounterValue(4), 1u);

    // Heal above 50% so when the 70 ms timer expires on a 50 ms tick (leaving residual timer = 20, active = true),
    // ProcessEvent does not call RecalcTimer
    boss->SetHealth(9000);
    script->OnUpdate(50); // timer: 70 -> 20
    script->OnUpdate(50); // 20 < 50: active = true, residual timer = 20

    // Exit combat without OnReset(), then tick OOC so residual timer drains to 0
    boss->AI()->EngagementOver();
    script->OnUpdate(50);
    EXPECT_EQ(script->GetEvents()[0].timer, 0u);

    // Re-engage at 40% HP with a short 10 ms tick: must fire immediately (not blocked by residual timer 20 > 10)
    boss->SetHealth(4000);
    boss->AI()->EngagementStart(player);
    script->OnUpdate(10);
    EXPECT_EQ(script->GetCounterValue(4), 2u);
}

TEST_F(SmartScriptHotpathTest, PhaseChangeEnablesPhaseGatedTimedEvent)
{
    SmartHotpathTestCreature* creature = CreateSmartCreature(107, 99107, TEST_FACTION_HOSTILE_TO_ALL);
    creature->AIM_Initialize(new SmartAI(creature));
    SmartScript* script = CAST_AI(SmartAI, creature->AI())->GetScript();

    SmartScriptHolder setPhaseEv = MakeHolder(0, SMART_EVENT_DATA_SET, SMART_ACTION_SET_EVENT_PHASE);
    setPhaseEv.event.dataSet.id = 1;
    setPhaseEv.event.dataSet.value = 1;
    setPhaseEv.action.setEventPhase.phase = SMART_EVENT_PHASE_1;

    SmartScriptHolder phaseTimedEv = MakeHolder(1, SMART_EVENT_UPDATE_OOC, SMART_ACTION_SET_COUNTER,
                                                0, SMART_EVENT_PHASE_1_BIT);
    phaseTimedEv.event.minMaxRepeat.min = 100;
    phaseTimedEv.event.minMaxRepeat.max = 100;
    phaseTimedEv.event.minMaxRepeat.repeatMin = 1000;
    phaseTimedEv.event.minMaxRepeat.repeatMax = 1000;
    phaseTimedEv.action.setCounter.counterId = 9;
    phaseTimedEv.action.setCounter.value = 1;
    SmartScript::InitTimer(phaseTimedEv);

    SmartAIEventList list;
    list.push_back(setPhaseEv);
    list.push_back(phaseTimedEv);
    script->FillScript(list, creature, nullptr);

    // In phase 0, phase-1 timer must neither tick nor fire
    script->OnUpdate(200);
    EXPECT_EQ(script->GetCounterValue(9), 0u);

    // Switch to phase 1 via DATA_SET; timer should now count down 100 ms and fire
    script->ProcessEventsFor(SMART_EVENT_DATA_SET, nullptr, 1, 1);
    script->OnUpdate(50);
    EXPECT_EQ(script->GetCounterValue(9), 0u);

    script->OnUpdate(60);
    EXPECT_EQ(script->GetCounterValue(9), 1u);
}

TEST_F(SmartScriptHotpathTest, SmartAIMgrGetScriptReturnsZeroCopyEmptyReference)
{
    SmartAIEventList const& missing1 = sSmartScriptMgr->GetScript(9999999, SMART_SCRIPT_TYPE_CREATURE);
    SmartAIEventList const& missing2 = sSmartScriptMgr->GetScript(9999998, SMART_SCRIPT_TYPE_CREATURE);
    SmartAIEventList const& outOfRange = sSmartScriptMgr->GetScript(1, SMART_SCRIPT_TYPE_MAX);

    EXPECT_TRUE(missing1.empty());
    EXPECT_TRUE(outOfRange.empty());
    EXPECT_EQ(&missing1, &missing2);
    EXPECT_EQ(&missing1, &outOfRange);
}

TEST_F(SmartScriptHotpathTest, SmartAILineOfSightOptInAndStateTransitions)
{
    // 1. Passive SmartAI without LOS events -> strictly disabled; switching to aggressive re-enables
    SmartHotpathTestCreature* hostile = CreateSmartCreature(201, 99201, TEST_FACTION_HOSTILE_TO_ALL);
    hostile->AIM_Initialize(new SmartAI(hostile));
    EXPECT_FALSE(hostile->IsMoveInLineOfSightStrictlyDisabled());
    EXPECT_FALSE(hostile->IsMoveInLineOfSightDisabled());

    hostile->SetReactState(REACT_PASSIVE);
    EXPECT_TRUE(hostile->IsMoveInLineOfSightStrictlyDisabled());
    EXPECT_TRUE(hostile->IsMoveInLineOfSightDisabled());

    hostile->SetReactState(REACT_AGGRESSIVE);
    EXPECT_FALSE(hostile->IsMoveInLineOfSightStrictlyDisabled());
    EXPECT_FALSE(hostile->IsMoveInLineOfSightDisabled());

    // 2. Passive SmartAI WITH dynamic OOC_LOS event -> re-enables LOS automatically on InstallEvents
    hostile->SetReactState(REACT_PASSIVE);
    EXPECT_TRUE(hostile->IsMoveInLineOfSightStrictlyDisabled());
    SmartScript* script = CAST_AI(SmartAI, hostile->AI())->GetScript();
    script->AddEvent(SMART_EVENT_OOC_LOS, 0, 0, 15, 0, 0, 0, 0,
                     SMART_ACTION_NONE, 0, 0, 0, 0, 0, 0,
                     SMART_TARGET_NONE, 0, 0, 0, 0, 0);
    script->OnUpdate(50);
    EXPECT_FALSE(hostile->IsMoveInLineOfSightStrictlyDisabled());
    EXPECT_FALSE(hostile->IsMoveInLineOfSightDisabled());

    // 3. Civilian SmartAI without LOS events or CAN_ASSIST -> strictly disabled
    SmartHotpathTestCreature* civilian = CreateSmartCreature(202, 99202, TEST_FACTION_FRIENDLY_PASSIVE,
                                                             CREATURE_FLAG_EXTRA_CIVILIAN);
    civilian->AIM_Initialize(new SmartAI(civilian));
    EXPECT_TRUE(civilian->IsMoveInLineOfSightStrictlyDisabled());
    EXPECT_TRUE(civilian->IsMoveInLineOfSightDisabled());

    // 4. Hostile non-civilian trigger SmartAI (e.g., Dormant Infernal / Ominous Cloud) -> stays enabled
    SmartHotpathTestCreature* trigger = CreateSmartCreature(203, 99203, TEST_FACTION_HOSTILE_TO_ALL,
                                                            CREATURE_FLAG_EXTRA_TRIGGER);
    trigger->AIM_Initialize(new SmartAI(trigger));
    EXPECT_FALSE(trigger->IsMoveInLineOfSightStrictlyDisabled());
    EXPECT_FALSE(trigger->IsMoveInLineOfSightDisabled());

    // 5. Hostile critter SmartAI (e.g., Stratholme Plagued Rat) -> stays enabled
    SmartHotpathTestCreature* critter = CreateSmartCreature(204, 99204, TEST_FACTION_HOSTILE_TO_ALL,
                                                            0, CREATURE_TYPE_CRITTER);
    critter->AIM_Initialize(new SmartAI(critter));
    EXPECT_FALSE(critter->IsMoveInLineOfSightStrictlyDisabled());
    EXPECT_FALSE(critter->IsMoveInLineOfSightDisabled());

    // 6. IsNeutralToAll() SmartAI without CAN_ASSIST -> strictly disabled; CAN_ASSIST -> enabled
    SmartHotpathTestCreature* friendly = CreateSmartCreature(205, 99205, TEST_FACTION_FRIENDLY_PASSIVE);
    friendly->AIM_Initialize(new SmartAI(friendly));
    ASSERT_TRUE(friendly->IsNeutralToAll());
    EXPECT_TRUE(friendly->IsMoveInLineOfSightStrictlyDisabled());
    EXPECT_TRUE(friendly->IsMoveInLineOfSightDisabled());

    SmartHotpathTestCreature* neutralAll = CreateSmartCreature(210, 99210, TEST_FACTION_NEUTRAL_TO_ALL);
    neutralAll->AIM_Initialize(new SmartAI(neutralAll));
    ASSERT_TRUE(neutralAll->IsNeutralToAll());
    EXPECT_TRUE(neutralAll->IsMoveInLineOfSightStrictlyDisabled());
    EXPECT_TRUE(neutralAll->IsMoveInLineOfSightDisabled());

    SmartHotpathTestCreature* guard = CreateSmartCreature(206, 99206, TEST_FACTION_FRIENDLY_PASSIVE,
                                                          0, CREATURE_TYPE_HUMANOID, CREATURE_TYPE_FLAG_CAN_ASSIST);
    guard->AIM_Initialize(new SmartAI(guard));
    EXPECT_FALSE(guard->IsMoveInLineOfSightStrictlyDisabled());
    EXPECT_FALSE(guard->IsMoveInLineOfSightDisabled());

    // 7. Non-IsNeutralToAll() neutral-template factions (contested PvP guard, reputation At-War,
    //    or friendly-mask factions targetable by SPELL_AURA_FORCE_REACTION) stay enabled
    SmartHotpathTestCreature* pvpGuard = CreateSmartCreature(207, 99207, TEST_FACTION_CONTESTED_GUARD);
    pvpGuard->AIM_Initialize(new SmartAI(pvpGuard));
    ASSERT_FALSE(pvpGuard->IsNeutralToAll());
    EXPECT_FALSE(pvpGuard->IsMoveInLineOfSightStrictlyDisabled());
    EXPECT_FALSE(pvpGuard->IsMoveInLineOfSightDisabled());

    SmartHotpathTestCreature* repNpc = CreateSmartCreature(208, 99208, TEST_FACTION_REPUTATION_NEUTRAL);
    repNpc->AIM_Initialize(new SmartAI(repNpc));
    ASSERT_FALSE(repNpc->IsNeutralToAll());
    EXPECT_FALSE(repNpc->IsMoveInLineOfSightStrictlyDisabled());
    EXPECT_FALSE(repNpc->IsMoveInLineOfSightDisabled());

    SmartHotpathTestCreature* forceReactionNpc = CreateSmartCreature(211, 99211, TEST_FACTION_FRIENDLY_ALLY);
    forceReactionNpc->AIM_Initialize(new SmartAI(forceReactionNpc));
    ASSERT_FALSE(forceReactionNpc->IsNeutralToAll());
    EXPECT_FALSE(forceReactionNpc->IsMoveInLineOfSightStrictlyDisabled());
    EXPECT_FALSE(forceReactionNpc->IsMoveInLineOfSightDisabled());

    // 8. Active SmartAI with LOS event stays enabled even if template swaps to a non-SmartAI civilian template
    SmartHotpathTestCreature* morphed = CreateSmartCreature(209, 99209, TEST_FACTION_FRIENDLY_PASSIVE);
    morphed->AIM_Initialize(new SmartAI(morphed));
    SmartScript* morphedScript = CAST_AI(SmartAI, morphed->AI())->GetScript();
    morphedScript->AddEvent(SMART_EVENT_OOC_LOS, 0, 0, 15, 0, 0, 0, 0,
                            SMART_ACTION_NONE, 0, 0, 0, 0, 0, 0,
                            SMART_TARGET_NONE, 0, 0, 0, 0, 0);
    morphedScript->OnUpdate(50);

    auto civilianNonSmart = std::make_unique<CreatureTemplate>();
    civilianNonSmart->Entry = 99209;
    civilianNonSmart->faction = TEST_FACTION_FRIENDLY_PASSIVE;
    civilianNonSmart->flags_extra = CREATURE_FLAG_EXTRA_CIVILIAN;
    civilianNonSmart->AIName = "NullCreatureAI";
    CreatureTemplate const* rawCivilianNonSmart = civilianNonSmart.get();
    _customTemplates.push_back(std::move(civilianNonSmart));
    morphed->SetCustomTemplate(rawCivilianNonSmart);
    morphed->UpdateMoveInLineOfSightState();
    EXPECT_FALSE(morphed->IsMoveInLineOfSightStrictlyDisabled());
    EXPECT_FALSE(morphed->IsMoveInLineOfSightDisabled());
}

TEST_F(SmartScriptHotpathTest, SelectVictimValidatesAndDropsOfflineTarget)
{
    SmartHotpathTestCreature* attacker = CreateSmartCreature(301, 99301, TEST_FACTION_HOSTILE_TO_ALL);
    SmartHotpathTestCreature* victim = CreateSmartCreature(302, 99302, TEST_FACTION_HOSTILE_TO_MONSTERS);
    attacker->SetIsCombatDisallowed(false);
    victim->SetIsCombatDisallowed(false);
    attacker->Relocate(0.0f, 0.0f, 0.0f);
    victim->Relocate(0.0f, 5.0f, 0.0f);
    attacker->AIM_Initialize(new SmartAI(attacker));
    CAST_AI(SmartAI, attacker->AI())->SetSuppressEvade(true);

    attacker->GetThreatMgr().AddThreat(victim, 100.0f, nullptr, true, true);
    ASSERT_EQ(attacker->SelectVictim(), victim);

    // Making the victim dead causes ThreatManager::GetCurrentVictim() -> ShouldBeOffline() to drop it
    victim->SetAlive(false);
    EXPECT_EQ(attacker->SelectVictim(), nullptr);
}

TEST_F(SmartScriptHotpathTest, OnUpdateRefreshesEngagementAfterOOCAttackStart)
{
    SmartHotpathTestCreature* creature = CreateSmartCreature(311, 99311, TEST_FACTION_HOSTILE_TO_ALL);
    SmartHotpathTestCreature* enemy = CreateSmartCreature(312, 99312, TEST_FACTION_HOSTILE_TO_MONSTERS);
    creature->SetIsCombatDisallowed(false);
    enemy->SetIsCombatDisallowed(false);
    GetTestMap()->GetObjectsStore().Insert<Creature>(creature->GetGUID(), creature);
    GetTestMap()->GetObjectsStore().Insert<Creature>(enemy->GetGUID(), enemy);
    creature->AIM_Initialize(new SmartAI(creature));
    SmartScript* script = CAST_AI(SmartAI, creature->AI())->GetScript();

    ObjectVector stored;
    stored.push_back(enemy);
    script->StoreTargetList(stored, 1);

    // Event 0: OOC update engages enemy synchronously via SMART_ACTION_ATTACK_START
    SmartScriptHolder oocAttack = MakeHolder(0, SMART_EVENT_UPDATE_OOC, SMART_ACTION_ATTACK_START);
    oocAttack.event.minMaxRepeat.min = 0;
    oocAttack.event.minMaxRepeat.max = 0;
    oocAttack.event.minMaxRepeat.repeatMin = 1000;
    oocAttack.event.minMaxRepeat.repeatMax = 1000;
    oocAttack.target.type = SMART_TARGET_STORED;
    oocAttack.target.stored.id = 1;
    SmartScript::InitTimer(oocAttack);

    // Event 1: ready IC update in the same OnUpdate tick must see the updated engaged state
    SmartScriptHolder icEvent = MakeHolder(1, SMART_EVENT_UPDATE_IC, SMART_ACTION_SET_COUNTER);
    icEvent.event.minMaxRepeat.min = 0;
    icEvent.event.minMaxRepeat.max = 0;
    icEvent.event.minMaxRepeat.repeatMin = 1000;
    icEvent.event.minMaxRepeat.repeatMax = 1000;
    icEvent.action.setCounter.counterId = 7;
    icEvent.action.setCounter.value = 1;
    SmartScript::InitTimer(icEvent);

    SmartAIEventList list;
    list.push_back(oocAttack);
    list.push_back(icEvent);
    script->FillScript(list, creature, nullptr);

    ASSERT_FALSE(creature->IsEngaged());
    script->OnUpdate(50);

    EXPECT_TRUE(creature->IsEngaged());
    EXPECT_EQ(script->GetCounterValue(7), 1u);
}

TEST_F(SmartScriptHotpathTest, SelectVictimRevalidatesAfterProcessAIUpdatesCallback)
{
    SmartHotpathTestCreature* npc = CreateSmartCreature(321, 99321, TEST_FACTION_HOSTILE_TO_ALL);
    SmartHotpathTestCreature* enemy = CreateSmartCreature(322, 99322, TEST_FACTION_HOSTILE_TO_MONSTERS);
    npc->SetIsCombatDisallowed(false);
    enemy->SetIsCombatDisallowed(false);
    npc->AIM_Initialize(new SmartAI(npc));
    CAST_AI(SmartAI, npc->AI())->SetSuppressEvade(true);
    SmartScript* script = CAST_AI(SmartAI, npc->AI())->GetScript();

    // On aggro callback, switch NPC to friendly faction so enemy is no longer acceptable
    SmartScriptHolder aggroEv = MakeHolder(0, SMART_EVENT_AGGRO, SMART_ACTION_SET_FACTION);
    aggroEv.action.faction.factionID = TEST_FACTION_FRIENDLY_PASSIVE;
    SmartAIEventList list;
    list.push_back(aggroEv);
    script->FillScript(list, npc, nullptr);

    // Add threat while enemy is offline (untargetable) so no victim is selected and aggro has not fired
    enemy->SetUnitFlag(UNIT_FLAG_NOT_SELECTABLE);
    npc->GetThreatMgr().AddThreat(enemy, 100.0f, nullptr, true, true);
    ASSERT_FALSE(npc->IsEngaged());

    // Bring enemy back online: GetCurrentVictim() selects enemy, then ProcessAIUpdates() runs
    // SMART_EVENT_AGGRO -> SMART_ACTION_SET_FACTION, so SelectVictim() must revalidate and reject it
    enemy->RemoveUnitFlag(UNIT_FLAG_NOT_SELECTABLE);
    EXPECT_EQ(npc->SelectVictim(), nullptr);
    EXPECT_EQ(npc->GetFaction(), TEST_FACTION_FRIENDLY_PASSIVE);
}

TEST_F(SmartScriptHotpathTest, FriendlyMaskSmartAIPreservesNormalAssistRange)
{
    SmartHotpathTestCreature* helper = CreateSmartCreature(331, 99331, TEST_FACTION_FRIENDLY_ALLY);
    SmartHotpathTestCreature* ally = CreateSmartCreature(332, 99332, TEST_FACTION_FRIENDLY_ALLY);
    SmartHotpathTestCreature* attacker = CreateSmartCreature(333, 99333, TEST_FACTION_HOSTILE_TO_ALL);
    helper->SetIsCombatDisallowed(false);
    ally->SetIsCombatDisallowed(false);
    attacker->SetIsCombatDisallowed(false);
    helper->Relocate(0.0f, 0.0f, 0.0f);
    ally->Relocate(0.0f, 10.0f, 0.0f);
    attacker->Relocate(0.0f, 10.0f, 0.0f);
    helper->AIM_Initialize(new SmartAI(helper));
    ally->AIM_Initialize(new SmartAI(ally));
    attacker->AIM_Initialize(new SmartAI(attacker));

    // Friendly-mask-only SmartAI is not IsNeutralToAll(), so LOS stays enabled
    ASSERT_FALSE(helper->IsNeutralToAll());
    ASSERT_FALSE(helper->IsMoveInLineOfSightDisabled());
    ASSERT_FALSE(helper->IsMoveInLineOfSightStrictlyDisabled());

    // Out-of-combat attacker at 10 yd is ignored
    helper->AI()->MoveInLineOfSight_Safe(attacker);
    EXPECT_EQ(helper->GetVictim(), nullptr);

    // Attacker fighting ally at 10 yd (> 5 yd ATTACK_DISTANCE, within aggro range) triggers normal assist
    attacker->Attack(ally, true);
    ASSERT_TRUE(attacker->IsInCombat());
    helper->AI()->MoveInLineOfSight_Safe(attacker);
    EXPECT_EQ(helper->GetVictim(), attacker);
}

TEST_F(SmartScriptHotpathTest, HeroicDifficultyTemplateReadsNormalModeAIName)
{
    // Heroic / 25-player difficulty templates leave AIName empty; normal mode entry holds it.
    RegisterNormalTemplate(99341, "NullCreatureAI");
    SmartHotpathTestCreature* heroicNull = CreateSmartCreature(341, 99341, TEST_FACTION_HOSTILE_TO_ALL,
                                                               0, CREATURE_TYPE_HUMANOID, 0, "");
    heroicNull->AIM_Initialize(new NullCreatureAI(heroicNull));
    EXPECT_TRUE(heroicNull->IsMoveInLineOfSightStrictlyDisabled());
    EXPECT_TRUE(heroicNull->IsMoveInLineOfSightDisabled());

    // Before SmartAI is installed (or while temporarily charmed), heroic SmartAI creature must
    // still recognize "SmartAI" from the normal-mode template rather than disabling LOS as civilian.
    RegisterNormalTemplate(99342, "SmartAI");
    SmartHotpathTestCreature* heroicSmart = CreateSmartCreature(342, 99342, TEST_FACTION_FRIENDLY_PASSIVE,
                                                                CREATURE_FLAG_EXTRA_CIVILIAN,
                                                                CREATURE_TYPE_HUMANOID, 0, "");
    heroicSmart->UpdateMoveInLineOfSightState();
    EXPECT_FALSE(heroicSmart->IsMoveInLineOfSightStrictlyDisabled());
    EXPECT_FALSE(heroicSmart->IsMoveInLineOfSightDisabled());
}

TEST_F(SmartScriptHotpathTest, AIRelocationNotifierStillNotifiesNeighborsForLOSDisabledSpawn)
{
    // Newly loaded civilian SmartAI has LOS strictly disabled, while an idle hostile neighbor has LOS enabled
    SmartHotpathTestCreature* civilian = CreateSmartCreature(351, 99351, TEST_FACTION_FRIENDLY_ALLY,
                                                             CREATURE_FLAG_EXTRA_CIVILIAN);
    SmartHotpathTestCreature* hostile = CreateSmartCreature(352, 99352, TEST_FACTION_HOSTILE_TO_ALL);
    civilian->SetIsCombatDisallowed(false);
    hostile->SetIsCombatDisallowed(false);
    hostile->m_SightDistance = 50.0f;
    civilian->Relocate(0.0f, 0.0f, 0.0f);
    hostile->Relocate(0.0f, 5.0f, 0.0f);
    hostile->RemoveFromNotify(NOTIFY_VISIBILITY_CHANGED | NOTIFY_AI_RELOCATION);
    civilian->AIM_Initialize(new SmartAI(civilian));
    hostile->AIM_Initialize(new SmartAI(hostile));

    ASSERT_TRUE(civilian->IsMoveInLineOfSightDisabled());
    ASSERT_TRUE(civilian->IsMoveInLineOfSightStrictlyDisabled());
    ASSERT_FALSE(hostile->IsMoveInLineOfSightStrictlyDisabled());

    // Register a SMART_EVENT_OOC_LOS on the neighbor to verify it receives MoveInLineOfSight_Safe(civilian)
    SmartScript* hostileScript = CAST_AI(SmartAI, hostile->AI())->GetScript();
    SmartScriptHolder oocLos = MakeHolder(0, SMART_EVENT_OOC_LOS, SMART_ACTION_SET_COUNTER);
    oocLos.event.los.hostilityMode = 2; // all units
    oocLos.event.los.maxDist = 30;
    oocLos.event.los.cooldownMin = 0;
    oocLos.event.los.cooldownMax = 0;
    oocLos.action.setCounter.counterId = 9;
    oocLos.action.setCounter.value = 1;
    SmartAIEventList list;
    list.push_back(oocLos);
    hostileScript->FillScript(list, hostile, nullptr);

    CreatureMapType gridCreatures;
    hostile->AddToGrid(gridCreatures);
    civilian->AddToGrid(gridCreatures);

    Acore::AIRelocationNotifier notifier(*civilian);
    notifier.Visit(gridCreatures);

    EXPECT_EQ(hostileScript->GetCounterValue(9), 1u);
    EXPECT_EQ(civilian->GetVictim(), nullptr);
}
