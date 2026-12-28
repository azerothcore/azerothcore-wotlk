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

#include "Corpse.h"
#include "Creature.h"
#include "DataMap.h"
#include "GameObject.h"
#include "GameTime.h"
#include "Item.h"
#include "LootMgr.h"
#include "MotionMaster.h"
#include "MovementGenerator.h"
#include "Object.h"
#include "Opcodes.h"
#include "Player.h"
// before IntegrationTestFixture: its `using namespace testing` makes Optional ambiguous in SpellHistory.h
#include "SpellHistory.h"
#include "SpellImmuneStorage.h"
#include "ThreatManager.h"
#include "Unit.h"
#include "WorldPacket.h"
#include "IntegrationTestFixture.h"
#include "gtest/gtest.h"
#include <algorithm>
#include <chrono>
#include <vector>

using namespace std::chrono_literals;

namespace
{
class LazyEntityColdFieldsIntegrationTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        if (!sMovementGeneratorRegistry->HasItem(IDLE_MOTION_TYPE))
            (new IdleMovementFactory())->RegisterSelf();

        GameTime::UpdateGameTimers();
    }

    TestCreature* CreateIdleCreature(uint32 guidLow, uint32 entry, uint32 faction)
    {
        TestCreature* creature = CreateTestCreature(guidLow, entry, faction);
        creature->GetMotionMaster()->MoveIdle();
        return creature;
    }
};
} // namespace

TEST(LazyEntityColdFieldsSizeTest, EntitySizesStayWithinTargetJemallocBins)
{
    EXPECT_EQ(MODIFIER_TYPE_FLAT_END, 2);

    EXPECT_LE(sizeof(DataMap), 8u);
    EXPECT_LE(sizeof(SpellImmuneStorage), 16u);
    EXPECT_LE(sizeof(ThreatManager), 96u);
    EXPECT_LE(sizeof(Loot), 128u);

#if defined(__GLIBCXX__) && defined(NDEBUG)
    EXPECT_LE(sizeof(Object), 96u);
    EXPECT_LE(sizeof(Item), 384u);
    EXPECT_LE(sizeof(Corpse), 896u);
    EXPECT_LE(sizeof(GameObject), 1280u);
    EXPECT_LE(sizeof(Unit), 3072u);
    EXPECT_LE(sizeof(Creature), 3584u);
    EXPECT_LE(sizeof(Player), 10240u);
#endif
}

TEST(SpellImmuneStorageTest, DefaultEmptyDoesNotAllocate)
{
    SpellImmuneStorage storage;

    EXPECT_FALSE(storage.IsAllocated());
    EXPECT_TRUE(storage.Empty());
    EXPECT_EQ(storage.TotalSize(), 0u);

    for (uint32 op = 0; op < MAX_SPELL_IMMUNITY; ++op)
    {
        EXPECT_FALSE(storage.HasAny(op));
        EXPECT_TRUE(storage.IsEmpty(op));
        EXPECT_TRUE(storage[op].empty());
        EXPECT_EQ(storage[op].size(), 0u);
        EXPECT_EQ(storage[op].count(1), 0u);
        EXPECT_FALSE(storage[op].contains(1));
        EXPECT_EQ(storage[op].begin(), storage[op].end());
    }

    // Out-of-bounds op is safely ignored.
    EXPECT_FALSE(storage.HasAny(MAX_SPELL_IMMUNITY));
    EXPECT_TRUE(storage[MAX_SPELL_IMMUNITY].empty());
    storage.Apply(MAX_SPELL_IMMUNITY, 1, 100);
    storage.Remove(MAX_SPELL_IMMUNITY, 1, 100);
    storage.Clear(MAX_SPELL_IMMUNITY);
    EXPECT_FALSE(storage.IsAllocated());
}

TEST(SpellImmuneStorageTest, ApplyDeduplicatesZeroSpellIdAndKeepsDuplicateNonZeroSpellIds)
{
    SpellImmuneStorage storage;

    // Script immunities (spellId == 0) exist at most once per (op, type).
    storage.Apply(IMMUNITY_STATE, SPELL_AURA_MOD_TAUNT, 0);
    storage.Apply(IMMUNITY_STATE, SPELL_AURA_MOD_TAUNT, 0);
    EXPECT_TRUE(storage.IsAllocated());
    EXPECT_EQ(storage[IMMUNITY_STATE].count(SPELL_AURA_MOD_TAUNT), 1u);
    EXPECT_EQ(storage.TotalSize(), 1u);

    // Non-zero spellId duplicates (e.g. stacked channels from multiple casters) are preserved individually.
    storage.Apply(IMMUNITY_SCHOOL, SPELL_SCHOOL_MASK_MAGIC, 38112);
    storage.Apply(IMMUNITY_SCHOOL, SPELL_SCHOOL_MASK_MAGIC, 38112);
    storage.Apply(IMMUNITY_SCHOOL, SPELL_SCHOOL_MASK_MAGIC, 642);
    EXPECT_EQ(storage[IMMUNITY_SCHOOL].count(SPELL_SCHOOL_MASK_MAGIC), 3u);
    EXPECT_EQ(storage[IMMUNITY_SCHOOL].size(), 3u);

    // Removing one channel leaves the second copy intact.
    storage.Remove(IMMUNITY_SCHOOL, SPELL_SCHOOL_MASK_MAGIC, 38112);
    EXPECT_EQ(storage[IMMUNITY_SCHOOL].count(SPELL_SCHOOL_MASK_MAGIC), 2u);
    EXPECT_TRUE(storage.HasAny(IMMUNITY_SCHOOL));

    storage.Remove(IMMUNITY_SCHOOL, SPELL_SCHOOL_MASK_MAGIC, 38112);
    storage.Remove(IMMUNITY_SCHOOL, SPELL_SCHOOL_MASK_MAGIC, 642);
    EXPECT_FALSE(storage.HasAny(IMMUNITY_SCHOOL));
    EXPECT_TRUE(storage[IMMUNITY_SCHOOL].empty());

    // IMMUNITY_STATE entry is untouched.
    EXPECT_TRUE(storage.Has(IMMUNITY_STATE, SPELL_AURA_MOD_TAUNT));

    // Removing the final entry frees the heap buffer.
    storage.Remove(IMMUNITY_STATE, SPELL_AURA_MOD_TAUNT, 0);
    EXPECT_TRUE(storage.Empty());
    EXPECT_FALSE(storage.IsAllocated());
}

TEST(SpellImmuneStorageTest, GrowthMultipleSlotsClearAndIterationParity)
{
    SpellImmuneStorage storage;

    for (uint32 i = 0; i < 20; ++i)
        storage.Apply(IMMUNITY_MECHANIC, i + 1, 1000 + i);

    storage.Apply(IMMUNITY_EFFECT, SPELL_EFFECT_INTERRUPT_CAST, 0);
    storage.Apply(IMMUNITY_DISPEL, DISPEL_MAGIC, 555);
    storage.Apply(IMMUNITY_ID, 12345, 555);

    EXPECT_EQ(storage.TotalSize(), 23u);
    EXPECT_EQ(storage[IMMUNITY_MECHANIC].size(), 20u);
    EXPECT_EQ(storage[IMMUNITY_EFFECT].count(SPELL_EFFECT_INTERRUPT_CAST), 1u);
    EXPECT_EQ(storage[IMMUNITY_DISPEL].count(DISPEL_MAGIC), 1u);
    EXPECT_EQ(storage[IMMUNITY_ID].count(12345), 1u);

    // Verify std::ranges compatibility on const SlotView.
    SpellImmuneStorage const& constStorage = storage;
    bool const foundMechanic15 = std::ranges::any_of(constStorage[IMMUNITY_MECHANIC], [](auto const& entry)
    {
        return entry.first == 15 && entry.second == 1014;
    });
    EXPECT_TRUE(foundMechanic15);

    // Clear one slot and confirm all other slots remain intact.
    storage[IMMUNITY_MECHANIC].clear();
    EXPECT_TRUE(storage[IMMUNITY_MECHANIC].empty());
    EXPECT_FALSE(storage.HasAny(IMMUNITY_MECHANIC));
    EXPECT_EQ(storage.TotalSize(), 3u);
    EXPECT_TRUE(storage.Has(IMMUNITY_EFFECT, SPELL_EFFECT_INTERRUPT_CAST));
    EXPECT_TRUE(storage.Has(IMMUNITY_DISPEL, DISPEL_MAGIC));
    EXPECT_TRUE(storage.Has(IMMUNITY_ID, 12345));

    // Erase via iterator across remaining slot entries, plus safe null-iterator erase and SlotView conversion.
    SpellImmuneStorage::SlotView const viewFromRef = storage[IMMUNITY_DISPEL];
    EXPECT_EQ(viewFromRef.size(), 1u);
    EXPECT_EQ(storage[IMMUNITY_DISPEL].erase(SpellImmuneStorage::ConstIterator()), storage[IMMUNITY_DISPEL].end());

    storage[IMMUNITY_DISPEL].emplace(DISPEL_CURSE, 777);
    auto slot = storage[IMMUNITY_DISPEL];
    for (auto it = slot.begin(); it != slot.end();)
        it = slot.erase(it);

    EXPECT_TRUE(storage[IMMUNITY_DISPEL].empty());
    EXPECT_EQ(storage.TotalSize(), 2u);

    storage.ClearAll();
    EXPECT_TRUE(storage.Empty());
    EXPECT_FALSE(storage.IsAllocated());
}

TEST_F(LazyEntityColdFieldsIntegrationTest, SpellHistoryRemainsUnallocatedOnIdleQueriesAndUpdate)
{
    TestCreature* creature = CreateIdleCreature(1, 1, TEST_FACTION_HOSTILE_TO_ALL);
    EXPECT_FALSE(creature->HasSpellHistory());

    // Const queries use shared empty history without allocating.
    Unit const* constUnit = creature;
    EXPECT_FALSE(constUnit->GetSpellHistory()->HasCooldown(133));
    EXPECT_FALSE(constUnit->GetSpellHistory()->IsSchoolLocked(SPELL_SCHOOL_MASK_FIRE));
    EXPECT_EQ(constUnit->GetSpellHistory()->GetRemainingCooldown(133), 0u);
    EXPECT_EQ(constUnit->GetSpellHistory()->GetCooldownsSizeForPacket(), 0u);
    EXPECT_TRUE(constUnit->GetSpellHistory()->GetSpellCooldowns().empty());

    WorldPacket petPkt(SMSG_PET_SPELLS, 4);
    constUnit->GetSpellHistory()->WritePacket<Pet>(petPkt);
    ASSERT_EQ(petPkt.size(), 1u);
    uint8 petCount = 0xFF;
    petPkt >> petCount;
    EXPECT_EQ(petCount, 0u);

    WorldPacket playerPkt(SMSG_INITIAL_SPELLS, 4);
    constUnit->GetSpellHistory()->WritePacket<Player>(playerPkt);
    ASSERT_EQ(playerPkt.size(), 2u);
    uint16 playerCount = 0xFFFF;
    playerPkt >> playerCount;
    EXPECT_EQ(playerCount, 0u);

    // Idle Unit::Update must not allocate SpellHistory.
    creature->Unit::Update(50);
    EXPECT_FALSE(creature->HasSpellHistory());
    EXPECT_FALSE(creature->SpellHistoryNeedsUpdate());

    // First write allocates lazily and works identically.
    creature->GetSpellHistory()->AddCooldown(99401, 0, 5s);
    EXPECT_TRUE(creature->HasSpellHistory());
    EXPECT_TRUE(creature->SpellHistoryNeedsUpdate());
    EXPECT_TRUE(constUnit->GetSpellHistory()->HasCooldown(99401));

    creature->GetSpellHistory()->ResetAllCooldowns();
    EXPECT_FALSE(constUnit->GetSpellHistory()->HasCooldown(99401));
}

TEST_F(LazyEntityColdFieldsIntegrationTest, ThreatManagerStaysUnallocatedOOCAndReleasesAfterCombat)
{
    TestCreature* mob = CreateIdleCreature(10, 1, TEST_FACTION_HOSTILE_TO_ALL);
    TestCreature* targetA = CreateIdleCreature(11, 2, TEST_FACTION_HOSTILE_TO_MONSTERS);
    TestCreature* targetB = CreateIdleCreature(12, 3, TEST_FACTION_HOSTILE_TO_MONSTERS);

    ThreatManager& mgr = mob->GetThreatMgr();
    EXPECT_FALSE(mgr.HasAllocatedState());
    EXPECT_FALSE(targetA->GetThreatMgr().HasAllocatedState());

    // Read-only and no-op calls on an idle OOC creature must not allocate.
    EXPECT_TRUE(mgr.IsThreatListEmpty());
    EXPECT_TRUE(mgr.IsThreatListEmpty(true));
    EXPECT_EQ(mgr.GetThreatListSize(), 0u);
    EXPECT_EQ(mgr.GetThreatListPlayerCount(), 0u);
    EXPECT_EQ(mgr.GetAnyTarget(), nullptr);
    EXPECT_EQ(mgr.GetLastVictim(), nullptr);
    EXPECT_FALSE(mgr.IsThreatenedBy(targetA));
    EXPECT_FLOAT_EQ(mgr.GetThreat(targetA), 0.0f);
    EXPECT_FALSE(mgr.IsThreateningAnyone());
    EXPECT_FALSE(mgr.IsThreateningTo(targetA));
    EXPECT_TRUE(mgr.GetThreatenedByMeList().empty());
    EXPECT_FALSE(mgr.HasRedirects());
    EXPECT_TRUE(mgr.GetModifiableThreatList().empty());

    uint32 unsortedCount = 0;
    auto emptyUnsorted = mgr.GetUnsortedThreatList();
    for (ThreatReference const* ref : emptyUnsorted)
    {
        (void)ref;
        ++unsortedCount;
    }
    EXPECT_EQ(unsortedCount, 0u);
    auto emptyUnsortedIt = emptyUnsorted.begin();
    EXPECT_EQ(emptyUnsortedIt, nullptr);
    ++emptyUnsortedIt;
    EXPECT_EQ(emptyUnsortedIt, nullptr);

    uint32 sortedCount = 0;
    auto emptySorted = mgr.GetSortedThreatList();
    for (ThreatReference const* ref : emptySorted)
    {
        (void)ref;
        ++sortedCount;
    }
    EXPECT_EQ(sortedCount, 0u);
    auto emptySortedIt = emptySorted.begin();
    EXPECT_EQ(emptySortedIt, nullptr);
    ++emptySortedIt;
    EXPECT_EQ(emptySortedIt, nullptr);

    mgr.ResetAllThreat();
    mgr.ClearAllThreat();
    mgr.EvaluateSuppressed(true);
    mgr.RemoveMeFromThreatLists();
    mgr.UpdateMyTempModifiers();
    mgr.UpdateMySpellSchoolModifiers();
    mgr.UnregisterRedirectThreat(34477);
    mgr.ResetAllRedirects();
    EXPECT_FALSE(mgr.HasAllocatedState());

    // Redirect registration allocates lazily and releases on unregister.
    targetA->GetThreatMgr().RegisterRedirectThreat(34477, targetB->GetGUID(), 100);
    EXPECT_TRUE(targetA->GetThreatMgr().HasRedirects());
    EXPECT_TRUE(targetA->GetThreatMgr().HasAllocatedState());
    targetA->GetThreatMgr().UnregisterRedirectThreat(34477);
    EXPECT_FALSE(targetA->GetThreatMgr().HasRedirects());
    EXPECT_FALSE(targetA->GetThreatMgr().HasAllocatedState());

    // Entering combat allocates threat list + threatened-by-me state and maintains sorted order.
    mgr.AddThreat(targetA, 100.0f);
    mgr.AddThreat(targetB, 250.0f);
    EXPECT_TRUE(mgr.HasAllocatedState());
    EXPECT_TRUE(targetA->GetThreatMgr().HasAllocatedState());
    EXPECT_EQ(mgr.GetThreatListSize(), 2u);
    EXPECT_FLOAT_EQ(mgr.GetThreat(targetA), 100.0f);
    EXPECT_FLOAT_EQ(mgr.GetThreat(targetB), 250.0f);

    std::vector<Unit*> sortedVictims;
    for (ThreatReference const* ref : mgr.GetSortedThreatList())
        sortedVictims.push_back(ref->GetVictim());

    ASSERT_EQ(sortedVictims.size(), 2u);
    EXPECT_EQ(sortedVictims[0], targetB);
    EXPECT_EQ(sortedVictims[1], targetA);

    // Taunt overrides highest threat.
    mgr.SetTauntStateForTesting(targetA, ThreatReference::TAUNT_STATE_TAUNT);
    mgr.UpdateVictimForTesting();
    EXPECT_EQ(mgr.GetCurrentVictim(), targetA);

    // Clearing all threat releases both owner and victim cold allocations back to OOC state.
    mgr.ClearAllThreat();
    mob->GetCombatManager().EndAllCombat();
    EXPECT_TRUE(mgr.IsThreatListEmpty(true));
    EXPECT_FALSE(mgr.HasAllocatedState());
    EXPECT_FALSE(targetA->GetThreatMgr().HasAllocatedState());
    EXPECT_FALSE(targetB->GetThreatMgr().HasAllocatedState());
}
