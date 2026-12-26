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

#include "Define.h"
#include "ModAuraStorage.h"
#include "SpellAuraDefines.h"
#include "gtest/gtest.h"
#include <cstdint>
#include <type_traits>
#include <vector>

namespace
{
AuraEffect* MakeDummyEffect(std::uintptr_t id)
{
    return reinterpret_cast<AuraEffect*>(id * 0x100u);
}
}

TEST(ModAuraStorageTest, CompactInlineFootprint)
{
    static_assert(sizeof(ModAuraStorage) <= 64u);
    static_assert(sizeof(ModAuraStorage) < sizeof(ModAuraStorage::AuraEffectList) * TOTAL_AURAS);
    static_assert(!std::is_copy_constructible_v<ModAuraStorage>);
    static_assert(!std::is_move_constructible_v<ModAuraStorage>);

    EXPECT_LE(sizeof(ModAuraStorage), 64u);
}

TEST(ModAuraStorageTest, EmptyStorageDoesNotAllocate)
{
    ModAuraStorage storage;
    EXPECT_FALSE(storage.IsAllocated());

    for (uint32 i = 0; i < TOTAL_AURAS; ++i)
    {
        AuraType const type = static_cast<AuraType>(i);
        EXPECT_FALSE(storage.Has(type));
        EXPECT_TRUE(storage.Get(type).empty());
    }

    EXPECT_FALSE(storage.IsAllocated());

    // Out-of-range queries return false / empty without allocating or crashing
    EXPECT_FALSE(storage.Has(TOTAL_AURAS));
    EXPECT_TRUE(storage.Get(TOTAL_AURAS).empty());
    EXPECT_FALSE(storage.Has(static_cast<AuraType>(TOTAL_AURAS + 50)));
    EXPECT_TRUE(storage.Get(static_cast<AuraType>(TOTAL_AURAS + 50)).empty());

    // Removing from unallocated storage is a safe no-op
    storage.Remove(SPELL_AURA_DUMMY, MakeDummyEffect(1));
    storage.PruneEmpty();
    EXPECT_FALSE(storage.IsAllocated());
}

TEST(ModAuraStorageTest, SingleAndMultipleAuraTypes)
{
    ModAuraStorage storage;
    AuraEffect* const e1 = MakeDummyEffect(1);
    AuraEffect* const e2 = MakeDummyEffect(2);
    AuraEffect* const e3 = MakeDummyEffect(3);

    storage.Add(SPELL_AURA_DUMMY, e1);
    EXPECT_TRUE(storage.IsAllocated());
    EXPECT_TRUE(storage.Has(SPELL_AURA_DUMMY));
    EXPECT_FALSE(storage.Has(SPELL_AURA_MOD_STUN));

    ASSERT_EQ(storage.Get(SPELL_AURA_DUMMY).size(), 1u);
    EXPECT_EQ(storage.Get(SPELL_AURA_DUMMY)[0], e1);

    storage.Add(SPELL_AURA_DUMMY, e2);
    storage.Add(SPELL_AURA_MOD_STUN, e3);

    ASSERT_EQ(storage.Get(SPELL_AURA_DUMMY).size(), 2u);
    EXPECT_EQ(storage.Get(SPELL_AURA_DUMMY)[0], e1);
    EXPECT_EQ(storage.Get(SPELL_AURA_DUMMY)[1], e2);

    ASSERT_EQ(storage.Get(SPELL_AURA_MOD_STUN).size(), 1u);
    EXPECT_EQ(storage.Get(SPELL_AURA_MOD_STUN)[0], e3);

    // Removing a non-present pointer leaves the list untouched
    storage.Remove(SPELL_AURA_DUMMY, e3);
    EXPECT_EQ(storage.Get(SPELL_AURA_DUMMY).size(), 2u);
    EXPECT_TRUE(storage.Has(SPELL_AURA_DUMMY));

    // Removing one of two effects keeps the type active
    storage.Remove(SPELL_AURA_DUMMY, e1);
    EXPECT_TRUE(storage.Has(SPELL_AURA_DUMMY));
    ASSERT_EQ(storage.Get(SPELL_AURA_DUMMY).size(), 1u);
    EXPECT_EQ(storage.Get(SPELL_AURA_DUMMY)[0], e2);

    // Removing the last effect clears the bitmask immediately
    storage.Remove(SPELL_AURA_DUMMY, e2);
    EXPECT_FALSE(storage.Has(SPELL_AURA_DUMMY));
    EXPECT_FALSE(storage.Has(TOTAL_AURAS));
    EXPECT_TRUE(storage.Get(SPELL_AURA_DUMMY).empty());
    EXPECT_TRUE(storage.Has(SPELL_AURA_MOD_STUN));
}

TEST(ModAuraStorageTest, InsertingOtherAuraTypesDuringIterationPreservesReferences)
{
    ModAuraStorage storage;
    AuraEffect* const e1 = MakeDummyEffect(1);
    AuraEffect* const e2 = MakeDummyEffect(2);
    AuraEffect* const e3 = MakeDummyEffect(3);

    storage.Add(SPELL_AURA_MOD_ROOT, e1);
    storage.Add(SPELL_AURA_MOD_ROOT, e2);
    storage.Add(SPELL_AURA_MOD_ROOT, e3);

    ModAuraStorage::AuraEffectList const& list = storage.Get(SPELL_AURA_MOD_ROOT);
    ModAuraStorage::AuraEffectList const* const originalAddr = &list;

    std::vector<AuraEffect*> visited;
    for (auto itr = list.begin(); itr != list.end(); ++itr)
    {
        visited.push_back(*itr);

        // Insert many distinct AuraType keys mid-iteration (both smaller and larger keys)
        for (uint32 i = 0; i < 64; ++i)
        {
            AuraType const other = static_cast<AuraType>(i);
            if (other != SPELL_AURA_MOD_ROOT)
                storage.Add(other, MakeDummyEffect(100 + i));
        }
    }

    EXPECT_EQ(&storage.Get(SPELL_AURA_MOD_ROOT), originalAddr);
    ASSERT_EQ(visited.size(), 3u);
    EXPECT_EQ(visited[0], e1);
    EXPECT_EQ(visited[1], e2);
    EXPECT_EQ(visited[2], e3);
}

TEST(ModAuraStorageTest, RemovingLastEffectDuringIterationIsSafeWithoutDangling)
{
    ModAuraStorage storage;
    AuraEffect* const e1 = MakeDummyEffect(1);
    AuraEffect* const e2 = MakeDummyEffect(2);

    storage.Add(SPELL_AURA_SCHOOL_HEAL_ABSORB, e1);
    storage.Add(SPELL_AURA_SCHOOL_HEAL_ABSORB, e2);

    // Mirrors Unit::RemoveAurasByType / Unit::IsHighestExclusiveAuraEffect / HealAbsorb loop:
    // holds a const& across removals including removal of the final element, resetting itr = list.begin().
    ModAuraStorage::AuraEffectList const& list = storage.Get(SPELL_AURA_SCHOOL_HEAL_ABSORB);
    std::vector<AuraEffect*> removed;

    for (auto itr = list.begin(); itr != list.end();)
    {
        AuraEffect* const eff = *itr;
        ++itr;

        removed.push_back(eff);
        storage.Remove(SPELL_AURA_SCHOOL_HEAL_ABSORB, eff);
        itr = list.begin();
    }

    EXPECT_FALSE(storage.Has(SPELL_AURA_SCHOOL_HEAL_ABSORB));
    EXPECT_TRUE(list.empty());
    ASSERT_EQ(removed.size(), 2u);
    EXPECT_EQ(removed[0], e1);
    EXPECT_EQ(removed[1], e2);

    // Single-element removal with mid-loop insertion of another type and itr reset
    AuraEffect* const e3 = MakeDummyEffect(3);
    AuraEffect* const e4 = MakeDummyEffect(4);
    storage.Add(SPELL_AURA_MOD_FEAR, e3);
    ModAuraStorage::AuraEffectList const& fearList = storage.Get(SPELL_AURA_MOD_FEAR);

    uint32 iterations = 0;
    for (auto itr = fearList.begin(); itr != fearList.end();)
    {
        AuraEffect* const eff = *itr;
        storage.Remove(SPELL_AURA_MOD_FEAR, eff);
        storage.Add(SPELL_AURA_MOD_PACIFY, e4);
        itr = fearList.begin();
        ++iterations;
    }

    EXPECT_EQ(iterations, 1u);
    EXPECT_FALSE(storage.Has(SPELL_AURA_MOD_FEAR));
    EXPECT_TRUE(fearList.empty());
    EXPECT_TRUE(storage.Has(SPELL_AURA_MOD_PACIFY));

    // Safe cleanup at quiescent point frees emptied slot while keeping active slot
    storage.PruneEmpty();
    EXPECT_TRUE(storage.IsAllocated());
    EXPECT_TRUE(storage.Has(SPELL_AURA_MOD_PACIFY));

    storage.Remove(SPELL_AURA_MOD_PACIFY, e4);
    storage.PruneEmpty();
    EXPECT_FALSE(storage.IsAllocated());
}

TEST(ModAuraStorageTest, ReAddingSameTypeBeforeAndAfterPrune)
{
    ModAuraStorage storage;
    AuraEffect* const e1 = MakeDummyEffect(1);
    AuraEffect* const e2 = MakeDummyEffect(2);
    AuraEffect* const e3 = MakeDummyEffect(3);

    storage.Add(SPELL_AURA_MOD_ROOT, e1);
    ModAuraStorage::AuraEffectList const& listRef = storage.Get(SPELL_AURA_MOD_ROOT);

    storage.Remove(SPELL_AURA_MOD_ROOT, e1);
    EXPECT_FALSE(storage.Has(SPELL_AURA_MOD_ROOT));
    EXPECT_TRUE(listRef.empty());

    // Re-adding before PruneEmpty reuses the existing node
    storage.Add(SPELL_AURA_MOD_ROOT, e2);
    EXPECT_TRUE(storage.Has(SPELL_AURA_MOD_ROOT));
    ASSERT_EQ(listRef.size(), 1u);
    EXPECT_EQ(listRef[0], e2);

    // Partial prune keeps active types and drops emptied types
    storage.Add(SPELL_AURA_MOD_SILENCE, e3);
    storage.Remove(SPELL_AURA_MOD_ROOT, e2);
    storage.PruneEmpty();
    EXPECT_TRUE(storage.IsAllocated());
    EXPECT_FALSE(storage.Has(SPELL_AURA_MOD_ROOT));
    EXPECT_TRUE(storage.Has(SPELL_AURA_MOD_SILENCE));

    // Re-adding after PruneEmpty creates a fresh node cleanly
    storage.Add(SPELL_AURA_MOD_ROOT, e1);
    EXPECT_TRUE(storage.Has(SPELL_AURA_MOD_ROOT));
    ASSERT_EQ(storage.Get(SPELL_AURA_MOD_ROOT).size(), 1u);
    EXPECT_EQ(storage.Get(SPELL_AURA_MOD_ROOT)[0], e1);

    // Emptying all types and pruning frees the map back to unallocated
    storage.Remove(SPELL_AURA_MOD_ROOT, e1);
    storage.Remove(SPELL_AURA_MOD_SILENCE, e3);
    storage.PruneEmpty();
    EXPECT_FALSE(storage.IsAllocated());
}

TEST(ModAuraStorageTest, BoundaryAuraTypes)
{
    ModAuraStorage storage;
    AuraEffect* const first = MakeDummyEffect(1);
    AuraEffect* const last = MakeDummyEffect(2);
    AuraType const lastValid = static_cast<AuraType>(TOTAL_AURAS - 1);

    storage.Add(SPELL_AURA_NONE, first);
    storage.Add(lastValid, last);

    EXPECT_TRUE(storage.Has(SPELL_AURA_NONE));
    EXPECT_TRUE(storage.Has(lastValid));
    ASSERT_EQ(storage.Get(SPELL_AURA_NONE).size(), 1u);
    EXPECT_EQ(storage.Get(SPELL_AURA_NONE)[0], first);
    ASSERT_EQ(storage.Get(lastValid).size(), 1u);
    EXPECT_EQ(storage.Get(lastValid)[0], last);

    storage.Remove(SPELL_AURA_NONE, first);
    storage.Remove(lastValid, last);
    EXPECT_FALSE(storage.Has(SPELL_AURA_NONE));
    EXPECT_FALSE(storage.Has(lastValid));

    storage.PruneEmpty();
    EXPECT_FALSE(storage.IsAllocated());
}
