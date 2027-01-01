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

// Game headers first: IntegrationTestFixture.h has using namespace testing
#include "Define.h"
#include "Duration.h"
#include "SharedDefines.h"
#include "SpellAuraDefines.h"
#include "SpellAuras.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "Unit.h"
#include "IntegrationTestFixture.h"
#include "ProcEventInfoHelper.h"
#include "SpellInfoTestHelper.h"
#include "TestCreature.h"
#include "gtest/gtest.h"
#include <chrono>
#include <memory>
#include <vector>

namespace
{
constexpr uint32 BASE_PROC_TEST_SPELL_ID = 91800;

class ProcIndexTestCreature : public TestCreature
{
public:
    void RunUpdateSpells(uint32 diff) { _UpdateSpells(diff); }
};

class UnitProcIndexTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        Actor = std::make_unique<ProcIndexTestCreature>();
        Actor->SetupForCombatTest(GetTestMap(), 91801, 91801);
        Actor->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);

        Victim = std::make_unique<ProcIndexTestCreature>();
        Victim->SetupForCombatTest(GetTestMap(), 91802, 91802);
        Victim->SetFaction(TEST_FACTION_HOSTILE_TO_ALL);
    }

    void TearDown() override
    {
        auto cleanupUnit = [](std::unique_ptr<ProcIndexTestCreature>& unit)
        {
            if (!unit)
                return;

            unit->RemoveAllAuras();
            unit->RunUpdateSpells(50);
            if (unit->IsInWorld())
                unit->RemoveFromWorld();

            unit.reset();
        };

        cleanupUnit(Actor);
        cleanupUnit(Victim);

        for (uint32 spellId : _registeredSpells)
        {
            sSpellMgr->SetSpellProcEntryForTest(spellId, nullptr);
            sSpellMgr->SetSpellInfoForTest(spellId, nullptr);
        }

        _registeredSpells.clear();
        IntegrationTestFixture::TearDown();
    }

    SpellInfo const* RegisterAuraSpell(uint32 spellId, uint32 attr2 = 0, uint32 procCharges = 0)
    {
        SpellInfoBuilder builder;
        builder.WithId(spellId)
            .WithProcCharges(procCharges)
            .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_DUMMY);

        SpellInfo* raw = builder.Build();
        raw->AttributesEx2 = attr2;
        sSpellMgr->SetSpellInfoForTest(spellId, raw);
        _registeredSpells.push_back(spellId);
        return raw;
    }

    static SpellProcEntry MakeProcEntry(uint32 procFlags, uint32 charges = 0, Milliseconds cooldown = Milliseconds::zero())
    {
        return SpellProcEntryBuilder()
            .WithProcFlags(procFlags)
            .WithSpellTypeMask(PROC_SPELL_TYPE_MASK_ALL)
            .WithSpellPhaseMask(PROC_SPELL_PHASE_HIT)
            .WithHitMask(PROC_HIT_NORMAL)
            .WithChance(100.0f)
            .WithCharges(charges)
            .WithCooldown(cooldown)
            .Build();
    }

    Aura* ApplyAura(ProcIndexTestCreature* target, SpellInfo const* info)
    {
        Aura* aura = target->AddAura(info, 1, target);
        if (aura)
        {
            aura->SetMaxDuration(60000);
            aura->SetDuration(60000);
        }

        return aura;
    }

    std::unique_ptr<ProcIndexTestCreature> Actor;
    std::unique_ptr<ProcIndexTestCreature> Victim;

private:
    std::vector<uint32> _registeredSpells;
};
} // namespace

// cppcheck-suppress syntaxError
TEST_F(UnitProcIndexTest, CachedProcEntryMatchesSpellMgrAcrossAddUpdateDelete)
{
    uint32 const spellId = BASE_PROC_TEST_SPELL_ID + 1;
    SpellInfo const* spellInfo = RegisterAuraSpell(spellId);
    ASSERT_NE(spellInfo, nullptr);

    EXPECT_EQ(spellInfo->GetProcEntry(), nullptr);
    EXPECT_EQ(sSpellMgr->GetSpellProcEntry(spellId), nullptr);

    uint32 const genBefore = sSpellMgr->GetSpellProcGeneration();
    SpellProcEntry const entry1 = MakeProcEntry(PROC_FLAG_DONE_MELEE_AUTO_ATTACK, 3, Milliseconds(1000));
    sSpellMgr->SetSpellProcEntryForTest(spellId, &entry1);

    EXPECT_EQ(sSpellMgr->GetSpellProcGeneration(), genBefore + 1);
    ASSERT_NE(spellInfo->GetProcEntry(), nullptr);
    EXPECT_EQ(spellInfo->GetProcEntry(), sSpellMgr->GetSpellProcEntry(spellId));
    EXPECT_EQ(spellInfo->GetProcEntry()->ProcFlags, uint32(PROC_FLAG_DONE_MELEE_AUTO_ATTACK));
    EXPECT_EQ(spellInfo->GetProcEntry()->Charges, 3u);

    SpellProcEntry const entry2 = MakeProcEntry(PROC_FLAG_DONE_SPELL_MAGIC_DMG_CLASS_NEG, 5, Milliseconds(2500));
    sSpellMgr->SetSpellProcEntryForTest(spellId, &entry2);

    EXPECT_EQ(sSpellMgr->GetSpellProcGeneration(), genBefore + 2);
    ASSERT_NE(spellInfo->GetProcEntry(), nullptr);
    EXPECT_EQ(spellInfo->GetProcEntry(), sSpellMgr->GetSpellProcEntry(spellId));
    EXPECT_EQ(spellInfo->GetProcEntry()->ProcFlags, uint32(PROC_FLAG_DONE_SPELL_MAGIC_DMG_CLASS_NEG));
    EXPECT_EQ(spellInfo->GetProcEntry()->Charges, 5u);

    // Replacing SpellInfo while a proc entry exists keeps _procEntry synchronized
    SpellInfo* replacement = SpellInfoBuilder()
        .WithId(spellId)
        .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_DUMMY)
        .Build();
    sSpellMgr->SetSpellInfoForTest(spellId, replacement);
    ASSERT_NE(replacement->GetProcEntry(), nullptr);
    EXPECT_EQ(replacement->GetProcEntry(), sSpellMgr->GetSpellProcEntry(spellId));
    EXPECT_EQ(replacement->GetProcEntry()->Charges, 5u);

    sSpellMgr->SetSpellProcEntryForTest(spellId, nullptr);
    EXPECT_EQ(sSpellMgr->GetSpellProcGeneration(), genBefore + 3);
    EXPECT_EQ(replacement->GetProcEntry(), nullptr);
    EXPECT_EQ(sSpellMgr->GetSpellProcEntry(spellId), nullptr);
}

TEST_F(UnitProcIndexTest, MaskMissAndHitFilterOutNonProcAndUnmatchedAuras)
{
    for (uint32 i = 0; i < 20; ++i)
    {
        SpellInfo const* nonProc = RegisterAuraSpell(BASE_PROC_TEST_SPELL_ID + 10 + i);
        ASSERT_NE(ApplyAura(Actor.get(), nonProc), nullptr);
    }

    uint32 const meleeId = BASE_PROC_TEST_SPELL_ID + 40;
    uint32 const takenSpellId = BASE_PROC_TEST_SPELL_ID + 41;
    SpellInfo const* meleeSpell = RegisterAuraSpell(meleeId);
    SpellInfo const* takenSpell = RegisterAuraSpell(takenSpellId);

    SpellProcEntry const meleeEntry = MakeProcEntry(PROC_FLAG_DONE_MELEE_AUTO_ATTACK);
    SpellProcEntry const takenEntry = MakeProcEntry(PROC_FLAG_TAKEN_SPELL_MAGIC_DMG_CLASS_NEG);
    sSpellMgr->SetSpellProcEntryForTest(meleeId, &meleeEntry);
    sSpellMgr->SetSpellProcEntryForTest(takenSpellId, &takenEntry);

    Aura* meleeAura = ApplyAura(Actor.get(), meleeSpell);
    Aura* takenAura = ApplyAura(Actor.get(), takenSpell);
    ASSERT_NE(meleeAura, nullptr);
    ASSERT_NE(takenAura, nullptr);

    // Mask miss: periodic event matches neither proc aura
    {
        ProcEventInfo periodicEvent = ProcEventInfoBuilder()
            .WithActor(Actor.get())
            .WithActionTarget(Victim.get())
            .WithProcTarget(Victim.get())
            .WithTypeMask(PROC_FLAG_DONE_PERIODIC)
            .WithSpellTypeMask(PROC_SPELL_TYPE_DAMAGE)
            .WithSpellPhaseMask(PROC_SPELL_PHASE_HIT)
            .WithHitMask(PROC_HIT_NORMAL)
            .Build();
        Unit::AuraApplicationProcContainer triggered;
        Actor->GetProcAurasTriggeredOnEvent(triggered, nullptr, periodicEvent);
        EXPECT_TRUE(triggered.empty());
    }

    // Mask hit: melee auto attack matches only meleeAura
    {
        ProcEventInfo meleeEvent = ProcEventInfoBuilder()
            .WithActor(Actor.get())
            .WithActionTarget(Victim.get())
            .WithProcTarget(Victim.get())
            .WithTypeMask(PROC_FLAG_DONE_MELEE_AUTO_ATTACK)
            .WithSpellTypeMask(PROC_SPELL_TYPE_DAMAGE)
            .WithSpellPhaseMask(PROC_SPELL_PHASE_HIT)
            .WithHitMask(PROC_HIT_NORMAL)
            .Build();
        Unit::AuraApplicationProcContainer triggered;
        Actor->GetProcAurasTriggeredOnEvent(triggered, nullptr, meleeEvent);
        ASSERT_EQ(triggered.size(), 1u);
        EXPECT_EQ(triggered[0].second->GetBase()->GetId(), meleeId);
    }

    // Removing meleeAura updates the mask so melee events fast-miss while taken spell still hits
    Actor->RemoveAura(meleeAura);

    {
        ProcEventInfo meleeEvent = ProcEventInfoBuilder()
            .WithActor(Actor.get())
            .WithActionTarget(Victim.get())
            .WithProcTarget(Victim.get())
            .WithTypeMask(PROC_FLAG_DONE_MELEE_AUTO_ATTACK)
            .WithSpellTypeMask(PROC_SPELL_TYPE_DAMAGE)
            .WithSpellPhaseMask(PROC_SPELL_PHASE_HIT)
            .WithHitMask(PROC_HIT_NORMAL)
            .Build();
        Unit::AuraApplicationProcContainer triggered;
        Actor->GetProcAurasTriggeredOnEvent(triggered, nullptr, meleeEvent);
        EXPECT_TRUE(triggered.empty());
    }

    {
        ProcEventInfo takenEvent = ProcEventInfoBuilder()
            .WithActor(Victim.get())
            .WithActionTarget(Actor.get())
            .WithProcTarget(Victim.get())
            .WithTypeMask(PROC_FLAG_TAKEN_SPELL_MAGIC_DMG_CLASS_NEG)
            .WithSpellTypeMask(PROC_SPELL_TYPE_DAMAGE)
            .WithSpellPhaseMask(PROC_SPELL_PHASE_HIT)
            .WithHitMask(PROC_HIT_NORMAL)
            .Build();
        Unit::AuraApplicationProcContainer triggered;
        Actor->GetProcAurasTriggeredOnEvent(triggered, nullptr, takenEvent);
        ASSERT_EQ(triggered.size(), 1u);
        EXPECT_EQ(triggered[0].second->GetBase()->GetId(), takenSpellId);
    }
}

TEST_F(UnitProcIndexTest, DynamicSpellProcReloadRebuildsIndexForOnlineUnit)
{
    uint32 const spellId = BASE_PROC_TEST_SPELL_ID + 50;
    SpellInfo const* spellInfo = RegisterAuraSpell(spellId);

    // Applied BEFORE any SpellProcEntry exists for this spell
    Aura* aura = ApplyAura(Actor.get(), spellInfo);
    ASSERT_NE(aura, nullptr);

    ProcEventInfo meleeEvent = ProcEventInfoBuilder()
        .WithActor(Actor.get())
        .WithActionTarget(Victim.get())
        .WithProcTarget(Victim.get())
        .WithTypeMask(PROC_FLAG_DONE_MELEE_AUTO_ATTACK)
        .WithSpellTypeMask(PROC_SPELL_TYPE_DAMAGE)
        .WithSpellPhaseMask(PROC_SPELL_PHASE_HIT)
        .WithHitMask(PROC_HIT_NORMAL)
        .Build();

    {
        Unit::AuraApplicationProcContainer triggered;
        Actor->GetProcAurasTriggeredOnEvent(triggered, nullptr, meleeEvent);
        EXPECT_TRUE(triggered.empty());
    }

    // Simulate `.reload spell_proc` adding an entry while the aura is already applied
    SpellProcEntry const addedEntry = MakeProcEntry(PROC_FLAG_DONE_MELEE_AUTO_ATTACK);
    sSpellMgr->SetSpellProcEntryForTest(spellId, &addedEntry);

    {
        Unit::AuraApplicationProcContainer triggered;
        Actor->GetProcAurasTriggeredOnEvent(triggered, nullptr, meleeEvent);
        ASSERT_EQ(triggered.size(), 1u);
        EXPECT_EQ(triggered[0].second->GetBase()->GetId(), spellId);
    }

    // Simulate `.reload spell_proc` removing the entry while the aura is still applied
    sSpellMgr->SetSpellProcEntryForTest(spellId, nullptr);

    {
        Unit::AuraApplicationProcContainer triggered;
        Actor->GetProcAurasTriggeredOnEvent(triggered, nullptr, meleeEvent);
        EXPECT_TRUE(triggered.empty());
    }

    // Removing the aura after reload must not crash or leave stale pointers
    Actor->RemoveAura(aura);
}

TEST_F(UnitProcIndexTest, ProcCooldownOnFailurePreservedOnNonMatchingEvent)
{
    uint32 const spellId = BASE_PROC_TEST_SPELL_ID + 60;
    SpellInfo const* spellInfo = RegisterAuraSpell(spellId, SPELL_ATTR2_PROC_COOLDOWN_ON_FAILURE);
    SpellProcEntry const entry = MakeProcEntry(PROC_FLAG_DONE_MELEE_AUTO_ATTACK, 0, Milliseconds(5000));
    sSpellMgr->SetSpellProcEntryForTest(spellId, &entry);

    Aura* aura = ApplyAura(Actor.get(), spellInfo);
    ASSERT_NE(aura, nullptr);
    EXPECT_FALSE(aura->IsProcOnCooldown(std::chrono::steady_clock::now()));

    ProcEventInfo unrelatedEvent = ProcEventInfoBuilder()
        .WithActor(Actor.get())
        .WithActionTarget(Victim.get())
        .WithProcTarget(Victim.get())
        .WithTypeMask(PROC_FLAG_DONE_PERIODIC)
        .WithSpellTypeMask(PROC_SPELL_TYPE_DAMAGE)
        .WithSpellPhaseMask(PROC_SPELL_PHASE_HIT)
        .WithHitMask(PROC_HIT_NORMAL)
        .Build();

    Unit::AuraApplicationProcContainer triggered;
    Actor->GetProcAurasTriggeredOnEvent(triggered, nullptr, unrelatedEvent);
    EXPECT_TRUE(triggered.empty());
    EXPECT_TRUE(aura->IsProcOnCooldown(std::chrono::steady_clock::now()));
}

TEST_F(UnitProcIndexTest, HeapSnapshotFallbackPreservesSpellIdOrderAbove32ProcAuras)
{
    constexpr uint32 PROC_AURA_COUNT = 40;
    // Apply in reverse spell ID order to verify sorted insertion matches m_appliedAuras order
    for (uint32 i = PROC_AURA_COUNT; i > 0; --i)
    {
        uint32 const spellId = BASE_PROC_TEST_SPELL_ID + 100 + i;
        SpellInfo const* spellInfo = RegisterAuraSpell(spellId);
        SpellProcEntry const entry = MakeProcEntry(PROC_FLAG_DONE_MELEE_AUTO_ATTACK);
        sSpellMgr->SetSpellProcEntryForTest(spellId, &entry);
        ASSERT_NE(ApplyAura(Actor.get(), spellInfo), nullptr);
    }

    ProcEventInfo meleeEvent = ProcEventInfoBuilder()
        .WithActor(Actor.get())
        .WithActionTarget(Victim.get())
        .WithProcTarget(Victim.get())
        .WithTypeMask(PROC_FLAG_DONE_MELEE_AUTO_ATTACK)
        .WithSpellTypeMask(PROC_SPELL_TYPE_DAMAGE)
        .WithSpellPhaseMask(PROC_SPELL_PHASE_HIT)
        .WithHitMask(PROC_HIT_NORMAL)
        .Build();

    Unit::AuraApplicationProcContainer triggered;
    Actor->GetProcAurasTriggeredOnEvent(triggered, nullptr, meleeEvent);
    ASSERT_EQ(triggered.size(), PROC_AURA_COUNT);

    for (uint32 i = 0; i < PROC_AURA_COUNT; ++i)
        EXPECT_EQ(triggered[i].second->GetBase()->GetId(), BASE_PROC_TEST_SPELL_ID + 101 + i);
}

TEST_F(UnitProcIndexTest, TriggerAurasProcOnEventConsumesSingleChargeAndRemovesFromIndex)
{
    uint32 const actorSpellId = BASE_PROC_TEST_SPELL_ID + 200;
    uint32 const victimSpellId = BASE_PROC_TEST_SPELL_ID + 201;

    SpellInfo const* actorSpell = RegisterAuraSpell(actorSpellId, 0, 1);
    SpellInfo const* victimSpell = RegisterAuraSpell(victimSpellId, 0, 2);

    SpellProcEntry const actorEntry = MakeProcEntry(PROC_FLAG_DONE_MELEE_AUTO_ATTACK, 1);
    SpellProcEntry const victimEntry = MakeProcEntry(PROC_FLAG_TAKEN_MELEE_AUTO_ATTACK, 2);
    sSpellMgr->SetSpellProcEntryForTest(actorSpellId, &actorEntry);
    sSpellMgr->SetSpellProcEntryForTest(victimSpellId, &victimEntry);

    Aura* actorAura = ApplyAura(Actor.get(), actorSpell);
    Aura* victimAura = ApplyAura(Victim.get(), victimSpell);
    ASSERT_NE(actorAura, nullptr);
    ASSERT_NE(victimAura, nullptr);
    EXPECT_EQ(actorAura->GetCharges(), 1u);
    EXPECT_EQ(victimAura->GetCharges(), 2u);

    Actor->TriggerAurasProcOnEvent(nullptr, nullptr, Victim.get(),
        PROC_FLAG_DONE_MELEE_AUTO_ATTACK, PROC_FLAG_TAKEN_MELEE_AUTO_ATTACK,
        PROC_SPELL_TYPE_DAMAGE, PROC_SPELL_PHASE_HIT, PROC_HIT_NORMAL,
        nullptr, nullptr, nullptr);

    EXPECT_FALSE(Actor->HasAura(actorSpellId));
    EXPECT_TRUE(Victim->HasAura(victimSpellId));
    EXPECT_EQ(victimAura->GetCharges(), 1u);

    // Second hit consumes Victim's final charge while Actor fast-misses
    Actor->TriggerAurasProcOnEvent(nullptr, nullptr, Victim.get(),
        PROC_FLAG_DONE_MELEE_AUTO_ATTACK, PROC_FLAG_TAKEN_MELEE_AUTO_ATTACK,
        PROC_SPELL_TYPE_DAMAGE, PROC_SPELL_PHASE_HIT, PROC_HIT_NORMAL,
        nullptr, nullptr, nullptr);

    EXPECT_FALSE(Victim->HasAura(victimSpellId));
}
