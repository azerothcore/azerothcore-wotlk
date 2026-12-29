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
#include "ObjectGuid.h"
#include "gtest/gtest.h"
#include <array>
#include <cstring>
#include <ios>
#include <type_traits>

namespace
{
void ExpectMatchesAppendPackGUID(uint64 raw, PackedGuid const& packed)
{
    ByteBuffer expected(PACKED_GUID_MIN_BUFFER_SIZE);
    expected.appendPackGUID(raw);

    ByteBuffer actual(PACKED_GUID_MIN_BUFFER_SIZE);
    actual << packed;

    ASSERT_EQ(packed.size(), expected.size()) << "raw=0x" << std::hex << raw;
    ASSERT_EQ(actual.size(), expected.size()) << "raw=0x" << std::hex << raw;
    EXPECT_EQ(std::memcmp(actual.contents(), expected.contents(), expected.size()), 0)
        << "raw=0x" << std::hex << raw;

    ObjectGuid roundTrip;
    actual >> roundTrip.ReadAsPacked();
    EXPECT_EQ(roundTrip.GetRawValue(), raw);
    EXPECT_EQ(actual.rpos(), actual.size());
}
}

TEST(PackedGuidTest, InlineLayoutAndTraits)
{
    static_assert(sizeof(PackedGuid) == PACKED_GUID_MIN_BUFFER_SIZE + 1);
    static_assert(alignof(PackedGuid) == 1);
    static_assert(std::is_trivially_copyable_v<PackedGuid>);

    EXPECT_EQ(sizeof(PackedGuid), 10u);
}

TEST(PackedGuidTest, DefaultConstructionIsZeroGuid)
{
    PackedGuid const empty;
    EXPECT_EQ(empty.size(), 1u);

    ByteBuffer buf(PACKED_GUID_MIN_BUFFER_SIZE);
    buf << empty;
    ASSERT_EQ(buf.size(), 1u);
    EXPECT_EQ(buf[0], 0x00u);

    ExpectMatchesAppendPackGUID(0, empty);
}

TEST(PackedGuidTest, SingleByteAtEveryPosition)
{
    for (uint8 bytePos = 0; bytePos < 8; ++bytePos)
    {
        uint64 const raw = uint64(0xA5u) << (bytePos * 8);
        PackedGuid const packed(raw);

        EXPECT_EQ(packed.size(), 2u);

        ByteBuffer buf(PACKED_GUID_MIN_BUFFER_SIZE);
        buf << packed;
        ASSERT_EQ(buf.size(), 2u);
        EXPECT_EQ(buf[0], static_cast<uint8>(1u << bytePos));
        EXPECT_EQ(buf[1], 0xA5u);

        ExpectMatchesAppendPackGUID(raw, packed);
    }
}

TEST(PackedGuidTest, PartialFullAndObjectGuidValues)
{
    std::array<uint64, 10> const testValues =
    {
        UI64LIT(0x0000000000000000),
        UI64LIT(0x0000000000000001),
        UI64LIT(0x0000000000001234),
        UI64LIT(0x00000000FFFFFFFF),
        UI64LIT(0x4000000000000042),
        UI64LIT(0xF130001234000567),
        UI64LIT(0x0100020003000405),
        UI64LIT(0x8000000000000001),
        UI64LIT(0x0123456789ABCDEF),
        UI64LIT(0xFFFFFFFFFFFFFFFF)
    };

    for (uint64 raw : testValues)
    {
        PackedGuid const fromRaw(raw);
        ExpectMatchesAppendPackGUID(raw, fromRaw);

        ObjectGuid const objGuid(raw);
        PackedGuid const fromObj(objGuid);
        ExpectMatchesAppendPackGUID(raw, fromObj);

        PackedGuid const fromWrite = objGuid.WriteAsPacked();
        ExpectMatchesAppendPackGUID(raw, fromWrite);
    }
}

TEST(PackedGuidTest, SetOverwritesLongerAndShorterGuids)
{
    PackedGuid packed;
    EXPECT_EQ(packed.size(), 1u);

    // Grow to full 9-byte packed representation.
    uint64 const full = UI64LIT(0xFFFFFFFFFFFFFFFF);
    packed.Set(full);
    EXPECT_EQ(packed.size(), 9u);
    ExpectMatchesAppendPackGUID(full, packed);

    // Shrink to 2-byte representation: mask and size must reset cleanly.
    uint64 const tiny = UI64LIT(0x0000000000000007);
    packed.Set(tiny);
    EXPECT_EQ(packed.size(), 2u);
    ExpectMatchesAppendPackGUID(tiny, packed);

    // Switch to high-byte-only value: old low mask bit must not linger.
    uint64 const highOnly = UI64LIT(0xF100000000000000);
    packed.Set(ObjectGuid(highOnly));
    EXPECT_EQ(packed.size(), 2u);
    ExpectMatchesAppendPackGUID(highOnly, packed);

    // Reset to zero GUID.
    packed.Set(UI64LIT(0));
    EXPECT_EQ(packed.size(), 1u);
    ExpectMatchesAppendPackGUID(0, packed);

    // Grow again after reset.
    ObjectGuid const creature(HighGuid::Unit, 12345u, 67890u);
    packed.Set(creature);
    ExpectMatchesAppendPackGUID(creature.GetRawValue(), packed);
}

TEST(PackedGuidTest, CopyAndAssignmentPreserveWireBytes)
{
    uint64 const raw = UI64LIT(0xF13000004200ABCD);
    PackedGuid const original(raw);

    PackedGuid copyCtor(original);
    ExpectMatchesAppendPackGUID(raw, copyCtor);

    PackedGuid copyAssign;
    copyAssign = original;
    ExpectMatchesAppendPackGUID(raw, copyAssign);

    copyCtor.Set(UI64LIT(0x01));
    ExpectMatchesAppendPackGUID(raw, original);
    ExpectMatchesAppendPackGUID(UI64LIT(0x01), copyCtor);
}
