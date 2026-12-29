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
#include "SpellAuraDefines.h"
#include "VisibleAuraStorage.h"
#include "gtest/gtest.h"
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <type_traits>
#include <utility>
#include <vector>

namespace
{
AuraApplication* MakeDummyApp(std::uintptr_t id)
{
    return reinterpret_cast<AuraApplication*>(id * 0x100u);
}
}

TEST(VisibleAuraStorageTest, CompactInlineFootprint)
{
    static_assert(sizeof(VisibleAuraStorage) <= 40u);
    static_assert(!std::is_copy_constructible_v<VisibleAuraStorage>);
    static_assert(!std::is_move_constructible_v<VisibleAuraStorage>);
    static_assert(std::input_iterator<VisibleAuraStorage::const_iterator>);

    EXPECT_LE(sizeof(VisibleAuraStorage), 40u);
}

TEST(VisibleAuraStorageTest, EmptyStorageDoesNotAllocate)
{
    VisibleAuraStorage storage;
    EXPECT_FALSE(storage.IsAllocated());
    EXPECT_EQ(storage.Capacity(), 0u);
    EXPECT_TRUE(storage.empty());
    EXPECT_EQ(storage.size(), 0u);
    EXPECT_FALSE(storage.HasDirty());
    EXPECT_EQ(storage.FindFreeSlot(), 0u);
    EXPECT_EQ(storage.begin(), storage.end());
    EXPECT_EQ(storage.cbegin(), storage.cend());

    for (uint32 slot = 0; slot <= MAX_AURAS; ++slot)
    {
        uint8 const s = static_cast<uint8>(slot);
        EXPECT_EQ(storage.Get(s), nullptr);
        EXPECT_EQ(storage.find(s), storage.end());
        EXPECT_EQ(storage.count(s), 0u);
        EXPECT_FALSE(storage.contains(s));
        EXPECT_FALSE(storage.IsDirty(s));
    }

    // Mutators on empty / out-of-range slots must be safe no-ops without allocating
    storage.Remove(0);
    storage.Remove(64);
    storage.Remove(MAX_AURAS);
    storage.MarkDirty(0);
    storage.MarkDirty(100);
    storage.MarkDirty(MAX_AURAS);
    storage.ClearDirty(0);
    storage.ClearDirty(100);
    storage.ClearDirty(MAX_AURAS);
    storage.Set(MAX_AURAS, MakeDummyApp(1), true);
    storage.Set(0, nullptr, true);

    std::vector<uint8> dirtySlots;
    storage.ConsumeDirty([&dirtySlots](uint8 slot) { dirtySlots.push_back(slot); });
    EXPECT_TRUE(dirtySlots.empty());

    EXPECT_FALSE(storage.IsAllocated());
    EXPECT_EQ(storage.Capacity(), 0u);
    EXPECT_TRUE(storage.empty());
    EXPECT_FALSE(storage.HasDirty());
}

TEST(VisibleAuraStorageTest, TieredGrowthAndLowSlotLifecycle)
{
    VisibleAuraStorage storage;
    AuraApplication* const a0 = MakeDummyApp(1);
    AuraApplication* const a3 = MakeDummyApp(2);
    AuraApplication* const a5 = MakeDummyApp(3);
    AuraApplication* const a63 = MakeDummyApp(4);

    storage.Set(0, a0, true);
    EXPECT_TRUE(storage.IsAllocated());
    EXPECT_EQ(storage.Capacity(), 4u);
    EXPECT_EQ(storage.size(), 1u);
    EXPECT_FALSE(storage.empty());
    EXPECT_EQ(storage.Get(0), a0);
    EXPECT_TRUE(storage.IsDirty(0));
    EXPECT_TRUE(storage.HasDirty());
    EXPECT_EQ(storage.FindFreeSlot(), 1u);

    storage.Set(3, a3, false);
    EXPECT_EQ(storage.Capacity(), 4u);
    EXPECT_EQ(storage.size(), 2u);
    EXPECT_FALSE(storage.IsDirty(3));

    storage.Set(5, a5, true);
    EXPECT_EQ(storage.Capacity(), 8u);
    EXPECT_EQ(storage.size(), 3u);

    storage.Set(63, a63, false);
    EXPECT_EQ(storage.Capacity(), 64u);
    EXPECT_EQ(storage.size(), 4u);
    EXPECT_EQ(storage.Get(63), a63);

    // Overwriting an existing slot updates both pointer and dirty bit
    AuraApplication* const a0New = MakeDummyApp(5);
    storage.Set(0, a0New, false);
    EXPECT_EQ(storage.Get(0), a0New);
    EXPECT_FALSE(storage.IsDirty(0));
    EXPECT_EQ(storage.size(), 4u);

    storage.Set(3, MakeDummyApp(6), true);
    EXPECT_TRUE(storage.IsDirty(3));

    // Setting nullptr removes the slot cleanly
    storage.Set(5, nullptr, true);
    EXPECT_EQ(storage.Get(5), nullptr);
    EXPECT_FALSE(storage.IsDirty(5));
    EXPECT_EQ(storage.size(), 3u);

    // Remove clears occupancy and dirty bit
    storage.Remove(3);
    EXPECT_EQ(storage.Get(3), nullptr);
    EXPECT_FALSE(storage.IsDirty(3));
    EXPECT_FALSE(storage.HasDirty());
    EXPECT_EQ(storage.size(), 2u);

    // Removing again is a safe no-op
    storage.Remove(3);
    EXPECT_EQ(storage.size(), 2u);
}

TEST(VisibleAuraStorageTest, FullLow64AndFull255SlotBoundaries)
{
    VisibleAuraStorage storage;

    // Fill slots 0..63
    for (uint8 slot = 0; slot < 64u; ++slot)
    {
        EXPECT_EQ(storage.FindFreeSlot(), slot);
        storage.Set(slot, MakeDummyApp(slot + 1u), false);
    }

    EXPECT_EQ(storage.size(), 64u);
    EXPECT_EQ(storage.Capacity(), 64u);
    EXPECT_EQ(storage.FindFreeSlot(), 64u);

    // Freeing a middle low slot returns it immediately
    storage.Remove(37);
    EXPECT_EQ(storage.FindFreeSlot(), 37u);
    storage.Set(37, MakeDummyApp(38u), false);
    EXPECT_EQ(storage.FindFreeSlot(), 64u);

    // Fill slots 64..254 (all MAX_AURAS = 255 slots)
    for (uint32 slot = 64u; slot < MAX_AURAS; ++slot)
    {
        uint8 const s = static_cast<uint8>(slot);
        EXPECT_EQ(storage.FindFreeSlot(), s);
        storage.Set(s, MakeDummyApp(slot + 1u), (slot % 17u) == 0u);
    }

    EXPECT_EQ(storage.size(), static_cast<std::size_t>(MAX_AURAS));
    EXPECT_EQ(storage.Capacity(), MAX_AURAS);
    EXPECT_EQ(storage.FindFreeSlot(), MAX_AURAS);

    // Freeing slots across each high 64-bit word returns the lowest free slot
    storage.Remove(254);
    EXPECT_EQ(storage.FindFreeSlot(), 254u);
    storage.Remove(192);
    EXPECT_EQ(storage.FindFreeSlot(), 192u);
    storage.Remove(128);
    EXPECT_EQ(storage.FindFreeSlot(), 128u);
    storage.Remove(64);
    EXPECT_EQ(storage.FindFreeSlot(), 64u);

    // Refill in order and verify full again
    storage.Set(64, MakeDummyApp(65u), false);
    storage.Set(128, MakeDummyApp(129u), false);
    storage.Set(192, MakeDummyApp(193u), false);
    storage.Set(254, MakeDummyApp(255u), false);
    EXPECT_EQ(storage.FindFreeSlot(), MAX_AURAS);
    EXPECT_EQ(storage.size(), static_cast<std::size_t>(MAX_AURAS));
}

TEST(VisibleAuraStorageTest, AscendingIterationAndFindAcrossWordBoundaries)
{
    VisibleAuraStorage storage;
    std::vector<uint8> const slots = { 254, 192, 127, 64, 63, 128, 0, 191, 200, 5 };

    for (uint8 slot : slots)
        storage.Set(slot, MakeDummyApp(slot + 10u), false);

    // Verify strictly ascending order matching std::map via range-for structured bindings
    std::vector<std::pair<uint8, AuraApplication*>> visited;
    for (auto const& [slot, aurApp] : storage)
        visited.emplace_back(slot, aurApp);

    std::vector<uint8> const expected = { 0, 5, 63, 64, 127, 128, 191, 192, 200, 254 };
    ASSERT_EQ(visited.size(), expected.size());
    for (std::size_t i = 0; i < expected.size(); ++i)
    {
        EXPECT_EQ(visited[i].first, expected[i]);
        EXPECT_EQ(visited[i].second, MakeDummyApp(expected[i] + 10u));
    }

    // Verify find() + ++itr traverses across low and all 3 high words accurately
    VisibleAuraStorage::const_iterator itr = storage.find(63);
    ASSERT_NE(itr, storage.end());
    EXPECT_EQ(itr->first, 63u);
    EXPECT_EQ(itr->second, MakeDummyApp(73u));

    VisibleAuraStorage::const_iterator post = itr++;
    EXPECT_EQ(post->first, 63u);
    ASSERT_NE(itr, storage.end());
    EXPECT_EQ(itr->first, 64u);

    std::vector<uint8> tail;
    for (; itr != storage.end(); ++itr)
        tail.push_back((*itr).first);

    std::vector<uint8> const expectedTail = { 64, 127, 128, 191, 192, 200, 254 };
    EXPECT_EQ(tail, expectedTail);

    // Missing slots and sentinel MAX_AURAS return end()
    EXPECT_EQ(storage.find(1), storage.end());
    EXPECT_EQ(storage.find(65), storage.end());
    EXPECT_EQ(storage.find(253), storage.end());
    EXPECT_EQ(storage.find(MAX_AURAS), storage.end());

    // Default-constructed iterator compares equal to end()
    VisibleAuraStorage::const_iterator defaultEnd;
    EXPECT_EQ(defaultEnd, storage.end());

    // Iteration when ONLY high slots are occupied (low mask == 0)
    storage.Remove(0);
    storage.Remove(5);
    storage.Remove(63);
    ASSERT_NE(storage.begin(), storage.end());
    EXPECT_EQ(storage.begin()->first, 64u);
    EXPECT_EQ(storage.size(), 7u);
}

TEST(VisibleAuraStorageTest, DirtyMaskConsumeOrderAndReentrancy)
{
    VisibleAuraStorage storage;
    std::vector<uint8> const occupied = { 2, 15, 63, 64, 130, 254 };
    for (uint8 slot : occupied)
        storage.Set(slot, MakeDummyApp(slot + 1u), false);

    EXPECT_FALSE(storage.HasDirty());

    // Marking unoccupied slots dirty has no effect
    storage.MarkDirty(0);
    storage.MarkDirty(70);
    storage.MarkDirty(MAX_AURAS);
    EXPECT_FALSE(storage.HasDirty());

    // Mark dirty out of order across low and high words
    storage.MarkDirty(254);
    storage.MarkDirty(64);
    storage.MarkDirty(15);
    storage.MarkDirty(2);
    storage.MarkDirty(130);
    EXPECT_TRUE(storage.HasDirty());
    EXPECT_TRUE(storage.IsDirty(254));
    EXPECT_FALSE(storage.IsDirty(63));

    // Clear one dirty bit before consuming
    storage.ClearDirty(64);
    EXPECT_FALSE(storage.IsDirty(64));
    EXPECT_TRUE(storage.HasDirty());

    // ConsumeDirty must deliver strictly ascending slots and handle re-entrant mutations safely:
    // - slot 2 callback removes slot 15 and re-dirties slot 2 (must persist for next ConsumeDirty)
    // - slot 130 callback marks slot 63 dirty (must persist for next ConsumeDirty)
    std::vector<uint8> processed;
    storage.ConsumeDirty([&storage, &processed](uint8 slot)
    {
        if (AuraApplication* app = storage.Get(slot))
        {
            (void)app;
            processed.push_back(slot);
            if (slot == 2u)
            {
                storage.Remove(15u);
                storage.MarkDirty(2u);
            }
            else if (slot == 130u)
                storage.MarkDirty(63u);
        }
    });

    // Slot 15 was removed before its turn so Get(15) returned nullptr; slot 64 was cleared before consume
    std::vector<uint8> const expectedFirstPass = { 2, 130, 254 };
    EXPECT_EQ(processed, expectedFirstPass);

    // Re-dirtied slots 2 and 63 must still be pending for the next tick
    EXPECT_TRUE(storage.HasDirty());
    EXPECT_TRUE(storage.IsDirty(2));
    EXPECT_TRUE(storage.IsDirty(63));
    EXPECT_FALSE(storage.IsDirty(130));
    EXPECT_FALSE(storage.IsDirty(254));

    std::vector<uint8> secondPass;
    storage.ConsumeDirty([&secondPass](uint8 slot) { secondPass.push_back(slot); });
    std::vector<uint8> const expectedSecondPass = { 2, 63 };
    EXPECT_EQ(secondPass, expectedSecondPass);
    EXPECT_FALSE(storage.HasDirty());
}

TEST(VisibleAuraStorageTest, LiveIteratorReflectsMutationsDuringIteration)
{
    VisibleAuraStorage storage;
    AuraApplication* const a2 = MakeDummyApp(2);
    AuraApplication* const a2Replaced = MakeDummyApp(200);
    AuraApplication* const a5 = MakeDummyApp(5);
    AuraApplication* const a10 = MakeDummyApp(10);
    AuraApplication* const a15 = MakeDummyApp(15);
    AuraApplication* const a64 = MakeDummyApp(64);
    AuraApplication* const a130 = MakeDummyApp(130);

    storage.Set(2, a2, false);
    storage.Set(5, a5, false);
    storage.Set(15, a15, false);
    storage.Set(64, a64, false);
    storage.Set(130, a130, false);

    VisibleAuraStorage::const_iterator itr = storage.begin();
    ASSERT_NE(itr, storage.end());
    EXPECT_EQ(itr->first, 2u);
    EXPECT_EQ(itr->second, a2);

    // Replacing the current slot must be reflected immediately on subsequent dereferences
    storage.Set(2, a2Replaced, false);
    EXPECT_EQ(itr->second, a2Replaced);
    EXPECT_EQ((*itr).second, a2Replaced);

    // Removing a later slot in the same 64-bit word (5) and inserting another (10)
    // must skip the removed slot without yielding {5, nullptr} and visit the new slot
    storage.Remove(5);
    storage.Set(10, a10, false);

    // Removing a later high-word slot (64) must also be skipped live
    storage.Remove(64);

    std::vector<std::pair<uint8, AuraApplication*>> remaining;
    for (++itr; itr != storage.end(); ++itr)
    {
        ASSERT_NE(itr->second, nullptr);
        remaining.emplace_back(itr->first, itr->second);
    }

    std::vector<std::pair<uint8, AuraApplication*>> const expectedRemaining =
    {
        { uint8(10), a10 },
        { uint8(15), a15 },
        { uint8(130), a130 }
    };
    EXPECT_EQ(remaining, expectedRemaining);
}
