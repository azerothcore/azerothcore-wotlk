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

#include "ByteBuffer.h"
#include "Define.h"
#include "UpdateFields.h"
#include "UpdateMask.h"
#include "gtest/gtest.h"
#include <algorithm>
#include <array>
#include <cstddef>
#include <cstring>
#include <utility>
#include <vector>

namespace
{
// Reference implementation of the legacy byte-per-bit AppendToPacket wire encoding.
void ReferenceAppendToPacket(uint32 fieldCount, std::vector<uint8> const& bits, ByteBuffer& out)
{
    uint32 const blockCount = fieldCount ? ((fieldCount - 1) / 32u) + 1u : 0u;
    for (uint32 i = 0; i < blockCount; ++i)
    {
        uint32 maskPart = 0;
        for (uint32 j = 0; j < 32u; ++j)
        {
            uint32 const idx = 32u * i + j;
            if (idx < fieldCount && bits[idx])
                maskPart |= (uint32(1) << j);
        }

        out << maskPart;
    }
}

void ExpectWireParity(UpdateMask const& mask, std::vector<uint8> const& referenceBits)
{
    ASSERT_EQ(mask.GetCount(), static_cast<uint32>(referenceBits.size()));
    uint32 const expectedBlocks = mask.GetCount() ? ((mask.GetCount() - 1) / 32u) + 1u : 0u;
    EXPECT_EQ(mask.GetBlockCount(), expectedBlocks);

    ByteBuffer expected(expectedBlocks * sizeof(uint32));
    ReferenceAppendToPacket(mask.GetCount(), referenceBits, expected);

    ByteBuffer actual(expectedBlocks * sizeof(uint32));
    mask.AppendToPacket(&actual);

    ASSERT_EQ(actual.size(), expected.size());
    if (!expected.empty())
    {
        EXPECT_EQ(std::memcmp(actual.contents(), expected.contents(), expected.size()), 0);
    }
}

UpdateMask MakePatternMask(uint32 fieldCount, uint32 stride, uint32 offset)
{
    UpdateMask mask;
    mask.SetCount(fieldCount);
    for (uint32 i = offset; i < fieldCount; i += stride)
        mask.SetBit(i);

    return mask;
}
}

TEST(UpdateMaskTest, SizeAndDefaultState)
{
    static_assert(sizeof(UpdateMask) == 32);
    EXPECT_EQ(sizeof(UpdateMask), 32u);

    UpdateMask mask;
    EXPECT_EQ(mask.GetCount(), 0u);
    EXPECT_EQ(mask.GetBlockCount(), 0u);

    mask.Clear();
    EXPECT_EQ(mask.GetCount(), 0u);

    ByteBuffer buf(16);
    mask.AppendToPacket(&buf);
    EXPECT_TRUE(buf.empty());

    UpdateMask const other;
    EXPECT_TRUE(mask == other);
    EXPECT_FALSE(mask != other);
}

TEST(UpdateMaskTest, BitOpsAcrossBlockAndStorageBoundaries)
{
    std::array<uint32, 14> const boundaryIndices =
    {
        0u, 1u, 31u, 32u, 63u, 64u, 127u, 128u, 129u, 191u, 192u, 193u,
        static_cast<uint32>(UNIT_END - 1),
        static_cast<uint32>(PLAYER_END - 1)
    };

    UpdateMask mask;
    mask.SetCount(PLAYER_END);
    EXPECT_EQ(mask.GetCount(), static_cast<uint32>(PLAYER_END));
    EXPECT_EQ(mask.GetBlockCount(), (static_cast<uint32>(PLAYER_END) + 31u) / 32u);

    std::vector<uint8> expected(PLAYER_END, 0);

    for (uint32 idx : boundaryIndices)
    {
        EXPECT_FALSE(mask.GetBit(idx));
        mask.SetBit(idx);
        expected[idx] = 1;
        EXPECT_TRUE(mask.GetBit(idx));

        // Verify setting one bit never disturbs its immediate neighbors.
        if (idx > 0 && !expected[idx - 1])
        {
            EXPECT_FALSE(mask.GetBit(idx - 1));
        }

        if (idx + 1 < static_cast<uint32>(PLAYER_END) && !expected[idx + 1])
        {
            EXPECT_FALSE(mask.GetBit(idx + 1));
        }
    }

    ExpectWireParity(mask, expected);

    // Unset every other boundary bit and verify parity again.
    for (std::size_t i = 0; i < boundaryIndices.size(); i += 2)
    {
        uint32 const idx = boundaryIndices[i];
        mask.UnsetBit(idx);
        expected[idx] = 0;
        EXPECT_FALSE(mask.GetBit(idx));
    }

    ExpectWireParity(mask, expected);

    // Clear resets every bit to 0 while keeping count and block count intact.
    mask.Clear();
    std::fill(expected.begin(), expected.end(), 0);
    for (uint32 i = 0; i < static_cast<uint32>(PLAYER_END); ++i)
        EXPECT_FALSE(mask.GetBit(i));

    ExpectWireParity(mask, expected);
}

TEST(UpdateMaskTest, AppendToPacketWireParityAllEntitySizes)
{
    std::array<uint32, 11> const fieldCounts =
    {
        1u,
        static_cast<uint32>(OBJECT_END),
        static_cast<uint32>(DYNAMICOBJECT_END),
        static_cast<uint32>(GAMEOBJECT_END),
        static_cast<uint32>(CORPSE_END),
        static_cast<uint32>(ITEM_END),
        static_cast<uint32>(CONTAINER_END),
        static_cast<uint32>(UNIT_END),
        192u,
        193u,
        static_cast<uint32>(PLAYER_END)
    };

    for (uint32 count : fieldCounts)
    {
        UpdateMask mask;
        mask.SetCount(count);
        std::vector<uint8> expected(count, 0);

        // Set first bit, last bit, every bit 31 in full blocks, and a deterministic pattern.
        mask.SetBit(0);
        expected[0] = 1;
        mask.SetBit(count - 1);
        expected[count - 1] = 1;

        for (uint32 bit = 31; bit < count; bit += 32)
        {
            mask.SetBit(bit);
            expected[bit] = 1;
        }

        for (uint32 bit = 0; bit < count; bit += 7)
        {
            mask.SetBit(bit);
            expected[bit] = 1;
        }

        ExpectWireParity(mask, expected);

        // Trailing bits beyond fieldCount in the final uint32 word must always serialize as 0.
        uint32 const rem = count % 32u;
        if (rem != 0)
        {
            ByteBuffer packet(mask.GetBlockCount() * sizeof(uint32));
            mask.AppendToPacket(&packet);
            uint32 const lastWord = packet.read<uint32>((mask.GetBlockCount() - 1) * sizeof(uint32));
            uint32 const trailingMask = ~((uint32(1) << rem) - 1u);
            EXPECT_EQ(lastWord & trailingMask, 0u) << "count=" << count;
        }
    }
}

TEST(UpdateMaskTest, SetCountTransitionsInlineHeapAndZero)
{
    UpdateMask mask;

    // 0 -> inline
    mask.SetCount(ITEM_END);
    mask.SetBit(0);
    mask.SetBit(ITEM_END - 1);
    EXPECT_TRUE(mask.GetBit(ITEM_END - 1));

    // inline -> inline (same size must zero all bits)
    mask.SetCount(ITEM_END);
    EXPECT_FALSE(mask.GetBit(0));
    EXPECT_FALSE(mask.GetBit(ITEM_END - 1));

    // inline -> inline (grow to max inline boundary 192)
    mask.SetCount(192);
    EXPECT_EQ(mask.GetBlockCount(), 6u);
    mask.SetBit(191);
    EXPECT_TRUE(mask.GetBit(191));

    // inline -> heap (193 = 7 blocks)
    mask.SetCount(193);
    EXPECT_EQ(mask.GetBlockCount(), 7u);
    EXPECT_FALSE(mask.GetBit(191));
    mask.SetBit(192);
    EXPECT_TRUE(mask.GetBit(192));

    // heap -> heap (same block count reuse: 193 -> 200 -> 195)
    mask.SetCount(200);
    EXPECT_EQ(mask.GetBlockCount(), 7u);
    EXPECT_FALSE(mask.GetBit(192));
    mask.SetBit(199);

    mask.SetCount(195);
    EXPECT_EQ(mask.GetCount(), 195u);
    EXPECT_EQ(mask.GetBlockCount(), 7u);
    ExpectWireParity(mask, std::vector<uint8>(195, 0));
    mask.SetBit(194);
    EXPECT_TRUE(mask.GetBit(194));

    // heap -> heap (grow to PLAYER_END)
    mask.SetCount(PLAYER_END);
    EXPECT_EQ(mask.GetCount(), static_cast<uint32>(PLAYER_END));
    EXPECT_FALSE(mask.GetBit(194));
    EXPECT_FALSE(mask.GetBit(199));
    mask.SetBit(PLAYER_END - 1);
    EXPECT_TRUE(mask.GetBit(PLAYER_END - 1));

    // heap -> heap (shrink to 256)
    mask.SetCount(256);
    EXPECT_EQ(mask.GetBlockCount(), 8u);
    EXPECT_FALSE(mask.GetBit(255));
    mask.SetBit(255);

    // heap -> inline (UNIT_END = 148, 5 blocks)
    mask.SetCount(UNIT_END);
    EXPECT_EQ(mask.GetBlockCount(), 5u);
    EXPECT_FALSE(mask.GetBit(0));
    mask.SetBit(UNIT_END - 1);
    EXPECT_TRUE(mask.GetBit(UNIT_END - 1));

    // inline -> 0
    mask.SetCount(0);
    EXPECT_EQ(mask.GetCount(), 0u);
    EXPECT_EQ(mask.GetBlockCount(), 0u);

    // 0 -> heap -> 0
    mask.SetCount(PLAYER_END);
    mask.SetBit(1000);
    EXPECT_TRUE(mask.GetBit(1000));

    mask.SetCount(0);
    EXPECT_EQ(mask.GetCount(), 0u);
    EXPECT_EQ(mask.GetBlockCount(), 0u);
}

TEST(UpdateMaskTest, CopyMoveAndSelfAssignmentAcrossStorageModes)
{
    UpdateMask const inlineSrc = MakePatternMask(UNIT_END, 5, 1);
    UpdateMask const heapSrc = MakePatternMask(PLAYER_END, 11, 3);
    UpdateMask const emptySrc;

    // Copy construction (inline, heap, empty)
    UpdateMask inlineCopy(inlineSrc);
    EXPECT_TRUE(inlineCopy == inlineSrc);
    inlineCopy.UnsetBit(1);
    EXPECT_FALSE(inlineCopy == inlineSrc);
    EXPECT_TRUE(inlineSrc.GetBit(1));

    UpdateMask heapCopy(heapSrc);
    EXPECT_TRUE(heapCopy == heapSrc);
    heapCopy.UnsetBit(3);
    EXPECT_FALSE(heapCopy == heapSrc);
    EXPECT_TRUE(heapSrc.GetBit(3));

    UpdateMask emptyCopy(emptySrc);
    EXPECT_TRUE(emptyCopy == emptySrc);

    // Copy assignment across all storage transitions: inline->heap, heap->heap (same/diff), heap->inline, inline->empty
    UpdateMask target;
    target = inlineSrc;
    EXPECT_TRUE(target == inlineSrc);

    target = heapSrc;
    EXPECT_TRUE(target == heapSrc);

    UpdateMask const heapAlt = MakePatternMask(PLAYER_END, 13, 2);
    target = heapAlt;
    EXPECT_TRUE(target == heapAlt);

    UpdateMask const heapSmaller = MakePatternMask(256, 7, 0);
    target = heapSmaller;
    EXPECT_TRUE(target == heapSmaller);

    target = inlineSrc;
    EXPECT_TRUE(target == inlineSrc);

    target = emptySrc;
    EXPECT_TRUE(target == emptySrc);

    // Self copy-assignment on both inline and heap
    UpdateMask& inlineRef = inlineCopy;
    inlineCopy = inlineSrc;
    inlineCopy = inlineRef;
    EXPECT_TRUE(inlineCopy == inlineSrc);

    UpdateMask& heapRef = heapCopy;
    heapCopy = heapSrc;
    heapCopy = heapRef;
    EXPECT_TRUE(heapCopy == heapSrc);

    // Move construction (inline and heap)
    UpdateMask moveInlineFrom(inlineSrc);
    UpdateMask movedInline(std::move(moveInlineFrom));
    EXPECT_TRUE(movedInline == inlineSrc);
    EXPECT_EQ(moveInlineFrom.GetCount(), 0u);
    EXPECT_EQ(moveInlineFrom.GetBlockCount(), 0u);

    UpdateMask moveHeapFrom(heapSrc);
    UpdateMask movedHeap(std::move(moveHeapFrom));
    EXPECT_TRUE(movedHeap == heapSrc);
    EXPECT_EQ(moveHeapFrom.GetCount(), 0u);
    EXPECT_EQ(moveHeapFrom.GetBlockCount(), 0u);

    // Moved-from mask remains reusable
    moveHeapFrom.SetCount(PLAYER_END);
    moveHeapFrom.SetBit(42);
    EXPECT_TRUE(moveHeapFrom.GetBit(42));

    // Move assignment across transitions (heap <- inline, inline <- heap, heap <- heap, self-move)
    UpdateMask moveTarget(heapSrc);
    UpdateMask inlineDonor(inlineSrc);
    moveTarget = std::move(inlineDonor);
    EXPECT_TRUE(moveTarget == inlineSrc);
    EXPECT_EQ(inlineDonor.GetCount(), 0u);

    UpdateMask heapDonor(heapSrc);
    moveTarget = std::move(heapDonor);
    EXPECT_TRUE(moveTarget == heapSrc);
    EXPECT_EQ(heapDonor.GetCount(), 0u);

    UpdateMask heapDonor2(heapAlt);
    moveTarget = std::move(heapDonor2);
    EXPECT_TRUE(moveTarget == heapAlt);
    EXPECT_EQ(heapDonor2.GetCount(), 0u);

    UpdateMask& selfMoveRef = moveTarget;
    moveTarget = std::move(selfMoveRef);
    EXPECT_TRUE(moveTarget == heapAlt);
}

TEST(UpdateMaskTest, BitwiseOperatorsAndEquality)
{
    // Same-size heap bitwise OR, AND, and operator|
    UpdateMask const a = MakePatternMask(PLAYER_END, 2, 0);
    UpdateMask const b = MakePatternMask(PLAYER_END, 3, 0);

    UpdateMask orResult = a | b;
    UpdateMask andResult(a);
    andResult &= b;

    for (uint32 i = 0; i < static_cast<uint32>(PLAYER_END); ++i)
    {
        bool const expectOr = (i % 2 == 0) || (i % 3 == 0);
        bool const expectAnd = (i % 2 == 0) && (i % 3 == 0);
        EXPECT_EQ(orResult.GetBit(i), expectOr) << "bit=" << i;
        EXPECT_EQ(andResult.GetBit(i), expectAnd) << "bit=" << i;
    }

    // Different-size |= (heap lhs with inline rhs): upper bits beyond rhs must stay untouched
    UpdateMask wideOr(a);
    UpdateMask narrow(MakePatternMask(UNIT_END, 5, 1));
    wideOr |= narrow;

    for (uint32 i = 0; i < static_cast<uint32>(PLAYER_END); ++i)
    {
        bool const inNarrow = (i < static_cast<uint32>(UNIT_END)) && (i % 5 == 1);
        bool const expect = (i % 2 == 0) || inNarrow;
        EXPECT_EQ(wideOr.GetBit(i), expect) << "bit=" << i;
    }

    // Different-size &= (heap lhs with inline rhs): bits >= rhs.GetCount() must be cleared
    UpdateMask wideAnd(a);
    wideAnd &= narrow;

    for (uint32 i = 0; i < static_cast<uint32>(PLAYER_END); ++i)
    {
        bool const inNarrow = (i < static_cast<uint32>(UNIT_END)) && (i % 5 == 1);
        bool const expect = (i % 2 == 0) && inNarrow;
        EXPECT_EQ(wideAnd.GetBit(i), expect) << "bit=" << i;
    }

    // &= with empty rhs clears every bit in lhs
    UpdateMask clearViaAnd(a);
    UpdateMask const empty;
    clearViaAnd &= empty;

    UpdateMask zeroPlayer;
    zeroPlayer.SetCount(PLAYER_END);
    EXPECT_TRUE(clearViaAnd == zeroPlayer);

    // Equality distinguishes different field counts even when blockCount matches
    UpdateMask m10;
    m10.SetCount(10);
    UpdateMask m12;
    m12.SetCount(12);
    EXPECT_EQ(m10.GetBlockCount(), m12.GetBlockCount());
    EXPECT_FALSE(m10 == m12);
    EXPECT_TRUE(m10 != m12);

    // Setting and unsetting a bit restores equality with a fresh mask
    UpdateMask m10Copy(m10);
    m10Copy.SetBit(9);
    EXPECT_TRUE(m10 != m10Copy);
    m10Copy.UnsetBit(9);
    EXPECT_TRUE(m10 == m10Copy);
}
