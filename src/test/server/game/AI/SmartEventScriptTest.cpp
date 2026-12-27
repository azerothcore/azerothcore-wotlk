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

#include "Map.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "ScriptDefines/EventScript.h"
#include "ScriptMgr.h"
#include "SmartScriptMgr.h"
#include "SpellAuras.h"
#include "SpellMgr.h"
// After game headers: IntegrationTestFixture.h pulls in using namespace testing (clashes with Field).
#include "IntegrationTestFixture.h"
#include "SpellInfoTestHelper.h"

void AddSC_SmartScripts();

namespace
{
constexpr uint32 TEST_EVENT = 99641;
constexpr uint32 TEST_SCRIPT_ID = 1;
constexpr uint32 TEST_CREATURE_ENTRY = 99642;
constexpr uint32 TEST_DELAY = 2000;

constexpr uint32 SPELL_AT_ONCE = 99643;
constexpr uint32 SPELL_DELAYED = 99644;
constexpr uint32 SPELL_FROM_PLAYER = 99645;

// Rows added by AddRow remove one aura from their target, a missing aura shows that the row ran on the player
class SmartEventScriptTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        ScriptRegistry<EventScript>::ScriptPointerList[TEST_SCRIPT_ID] = GetSmartEventTrigger();
        sObjectMgr->AddEventScriptForTest(TEST_EVENT, TEST_SCRIPT_ID);

        AddAuraSpell(SPELL_AT_ONCE);
        AddAuraSpell(SPELL_DELAYED);
        AddAuraSpell(SPELL_FROM_PLAYER);

        Tester = CreateTestPlayer(9821, "EventTester");
        Tester->SetMaxHealth(1000);
        Tester->SetHealth(1000);
        ObjectAccessor::AddObject<Player>(Tester);

        Tester->AddAura(SPELL_AT_ONCE, Tester);
        Tester->AddAura(SPELL_DELAYED, Tester);
        ASSERT_TRUE(Tester->HasAura(SPELL_AT_ONCE));
        ASSERT_TRUE(Tester->HasAura(SPELL_DELAYED));
    }

    void TearDown() override
    {
        ObjectAccessor::RemoveObject<Player>(Tester);
        Tester->RemoveAllAuras();

        for (uint32 spellId : { SPELL_AT_ONCE, SPELL_DELAYED, SPELL_FROM_PLAYER })
            sSpellMgr->SetSpellInfoForTest(spellId, nullptr);

        sSmartScriptMgr->RemoveScriptForTest(TEST_EVENT, SMART_SCRIPT_TYPE_EVENT);
        sObjectMgr->RemoveEventScriptForTest(TEST_EVENT);
        ScriptRegistry<EventScript>::ScriptPointerList.erase(TEST_SCRIPT_ID);
        IntegrationTestFixture::TearDown();
    }

    static EventScript* GetSmartEventTrigger()
    {
        static EventScript* const smartEventTrigger = []()
        {
            AddSC_SmartScripts();
            return ScriptRegistry<EventScript>::ALScripts.back().first;
        }();

        return smartEventTrigger;
    }

    void AddAuraSpell(uint32 spellId)
    {
        SpellInfo* spellInfo = SpellInfoBuilder()
            .WithId(spellId)
            .WithEffect(0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_DUMMY)
            .Build();
        spellInfo->Effects[EFFECT_0].TargetA = SpellImplicitTargetInfo(TARGET_UNIT_CASTER);
        spellInfo->DurationEntry = &_duration;
        sSpellMgr->SetSpellInfoForTest(spellId, spellInfo);
    }

    static SmartScriptHolder CreateRow(uint32 id, uint32 delay)
    {
        SmartScriptHolder row;
        row.entryOrGuid = TEST_EVENT;
        row.source_type = SMART_SCRIPT_TYPE_EVENT;
        row.event_id = id;
        row.event.type = SMART_EVENT_SEND_EVENT_TRIGGER;
        row.event.event_chance = 100;
        row.event.sendEvent.delay = delay;
        return row;
    }

    static void AddRow(uint32 id, uint32 delay, uint32 spellId, SMARTAI_TARGETS target = SMART_TARGET_ACTION_INVOKER, uint32 phaseMask = 0)
    {
        SmartScriptHolder row = CreateRow(id, delay);
        row.event.event_phase_mask = phaseMask;
        row.action.type = SMART_ACTION_REMOVEAURASFROMSPELL;
        row.action.removeAura.spell = spellId;
        row.target.type = target;
        sSmartScriptMgr->AddScriptForTest(row);
    }

    TestPlayer* Tester = nullptr;

private:
    SpellDurationEntry _duration{ 0, { 30000, 0, 30000 } };
};
}

// cppcheck-suppress syntaxError
TEST_F(SmartEventScriptTest, RowsRunAfterTheirOwnDelay)
{
    AddRow(0, 0, SPELL_AT_ONCE);
    AddRow(1, TEST_DELAY, SPELL_DELAYED);

    GetTestMap()->TriggerEvent(TEST_EVENT, Tester, Tester);
    EXPECT_FALSE(Tester->HasAura(SPELL_AT_ONCE));
    EXPECT_TRUE(Tester->HasAura(SPELL_DELAYED));

    GetTestMap()->Events.Update(TEST_DELAY - 1);
    EXPECT_TRUE(Tester->HasAura(SPELL_DELAYED));

    GetTestMap()->Events.Update(1);
    EXPECT_FALSE(Tester->HasAura(SPELL_DELAYED));
}

TEST_F(SmartEventScriptTest, InvokerIsTheBaseObjectWithoutATarget)
{
    AddRow(0, 0, SPELL_AT_ONCE);

    GetTestMap()->TriggerEvent(TEST_EVENT, Tester, nullptr);
    EXPECT_FALSE(Tester->HasAura(SPELL_AT_ONCE));
}

TEST_F(SmartEventScriptTest, PlayerOwnerCastsTheSpell)
{
    SmartScriptHolder row = CreateRow(0, 0);
    row.action.type = SMART_ACTION_CAST;
    row.action.cast.spell = SPELL_FROM_PLAYER;
    row.action.cast.castFlags = SMARTCAST_TRIGGERED;
    row.target.type = SMART_TARGET_SELF;
    sSmartScriptMgr->AddScriptForTest(row);

    GetTestMap()->TriggerEvent(TEST_EVENT, Tester, nullptr);
    ASSERT_TRUE(Tester->HasAura(SPELL_FROM_PLAYER));
    EXPECT_EQ(Tester->GetAura(SPELL_FROM_PLAYER)->GetCasterGUID(), Tester->GetGUID());
}

// Buildings damaged by a script fire events nobody caused
TEST_F(SmartEventScriptTest, TargetIsTheBaseObjectWithoutAnInvoker)
{
    AddRow(0, 0, SPELL_AT_ONCE, SMART_TARGET_SELF);
    AddRow(1, TEST_DELAY, SPELL_DELAYED, SMART_TARGET_SELF);

    GetTestMap()->TriggerEvent(TEST_EVENT, nullptr, Tester);
    EXPECT_FALSE(Tester->HasAura(SPELL_AT_ONCE));

    GetTestMap()->Events.Update(TEST_DELAY);
    EXPECT_FALSE(Tester->HasAura(SPELL_DELAYED));
}

// The event's rows run, not those of the creature it happened to
TEST_F(SmartEventScriptTest, CreatureTargetRunsTheRowsOfTheEvent)
{
    AddRow(0, 0, SPELL_AT_ONCE);
    TestCreature* target = CreateTestCreature(9822, TEST_CREATURE_ENTRY, TEST_FACTION_HOSTILE_TO_ALL);

    GetTestMap()->TriggerEvent(TEST_EVENT, Tester, target);
    EXPECT_FALSE(Tester->HasAura(SPELL_AT_ONCE));
}

// The test creature is not in the object store of the map, so the delayed run finds it gone
TEST_F(SmartEventScriptTest, InvokerDoesNotReplaceATargetThatIsGone)
{
    AddRow(0, TEST_DELAY, SPELL_AT_ONCE, SMART_TARGET_SELF);
    AddRow(1, TEST_DELAY, SPELL_DELAYED);
    TestCreature* target = CreateTestCreature(9823, TEST_CREATURE_ENTRY, TEST_FACTION_HOSTILE_TO_ALL);

    GetTestMap()->TriggerEvent(TEST_EVENT, Tester, target);
    GetTestMap()->Events.Update(TEST_DELAY);
    EXPECT_TRUE(Tester->HasAura(SPELL_AT_ONCE));
    EXPECT_FALSE(Tester->HasAura(SPELL_DELAYED));
}

TEST_F(SmartEventScriptTest, PhasesWorkOnceTheTargetIsGone)
{
    SmartScriptHolder phaseRow = CreateRow(0, TEST_DELAY);
    phaseRow.action.type = SMART_ACTION_SET_EVENT_PHASE;
    phaseRow.action.setEventPhase.phase = SMART_EVENT_PHASE_1;
    sSmartScriptMgr->AddScriptForTest(phaseRow);
    AddRow(1, TEST_DELAY, SPELL_DELAYED, SMART_TARGET_ACTION_INVOKER, SMART_EVENT_PHASE_1_BIT);

    TestCreature* target = CreateTestCreature(9824, TEST_CREATURE_ENTRY, TEST_FACTION_HOSTILE_TO_ALL);
    GetTestMap()->TriggerEvent(TEST_EVENT, Tester, target);
    GetTestMap()->Events.Update(TEST_DELAY);
    EXPECT_FALSE(Tester->HasAura(SPELL_DELAYED));
}

TEST_F(SmartEventScriptTest, DelayedRowIsSkippedOnceNobodyIsLeft)
{
    AddRow(0, TEST_DELAY, SPELL_DELAYED);

    GetTestMap()->TriggerEvent(TEST_EVENT, Tester, Tester);
    ObjectAccessor::RemoveObject<Player>(Tester);

    GetTestMap()->Events.Update(TEST_DELAY);
    EXPECT_TRUE(Tester->HasAura(SPELL_DELAYED));
}
