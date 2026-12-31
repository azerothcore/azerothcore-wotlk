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
#include "gtest/gtest.h"
#include <algorithm>
#include <array>
#include <cstddef>
#include <cstring>
#include <string>
#include <string_view>
#include <vector>

namespace
{
class InspectableByteBuffer : public ByteBuffer
{
public:
    using ByteBuffer::ByteBuffer;

    [[nodiscard]] std::size_t capacity() const { return _storage.capacity(); }
};

uint8 PatternByte(std::size_t index)
{
    return static_cast<uint8>((index * 31u + 7u) & 0xFFu);
}

std::vector<uint8> MakePattern(std::size_t size, std::size_t startIndex = 0)
{
    std::vector<uint8> data(size);
    for (std::size_t i = 0; i < size; ++i)
        data[i] = PatternByte(startIndex + i);

    return data;
}
}

TEST(ByteBufferTest, GeometricGrowthCheckpointsFromEmpty)
{
    InspectableByteBuffer buf(0);
    EXPECT_EQ(buf.capacity(), 0u);

    auto appendUpTo = [&buf](std::size_t targetSize)
    {
        while (buf.size() < targetSize)
            buf << PatternByte(buf.size());
    };

    appendUpTo(1);
    EXPECT_EQ(buf.capacity(), 64u);

    appendUpTo(64);
    EXPECT_EQ(buf.capacity(), 64u);

    appendUpTo(65);
    EXPECT_EQ(buf.capacity(), 128u);

    appendUpTo(6 * 1024);
    EXPECT_EQ(buf.capacity(), 8192u);

    appendUpTo(7 * 1024);
    EXPECT_EQ(buf.capacity(), 8192u);

    appendUpTo(8 * 1024);
    EXPECT_EQ(buf.capacity(), 8192u);

    appendUpTo(8 * 1024 + 1);
    EXPECT_EQ(buf.capacity(), 16384u);

    appendUpTo(32 * 1024);
    EXPECT_EQ(buf.capacity(), 32768u);

    std::size_t const halfMeg = 500 * 1024;
    appendUpTo(halfMeg);
    EXPECT_EQ(buf.capacity(), 524288u);
    EXPECT_EQ(buf.size(), halfMeg);
    EXPECT_EQ(buf.wpos(), halfMeg);

    uint8 const* const data = buf.contents();
    for (std::size_t i = 0; i < halfMeg; ++i)
        ASSERT_EQ(data[i], PatternByte(i)) << "mismatch at offset " << i;
}

TEST(ByteBufferTest, GrowthFromDefaultAndPacketReservesAvoidsLargeJump)
{
    // Default ByteBuffer starts at DEFAULT_SIZE (4096); crossing 6 KB should double to 8 KB, not jump to 400 KB.
    InspectableByteBuffer defaultBuf;
    EXPECT_EQ(defaultBuf.capacity(), ByteBuffer::DEFAULT_SIZE);

    std::vector<uint8> const payload = MakePattern(7000);
    for (std::size_t offset = 0; offset < payload.size(); offset += 250)
    {
        std::size_t const chunk = std::min<std::size_t>(250, payload.size() - offset);
        defaultBuf.append(payload.data() + offset, chunk);
    }

    EXPECT_EQ(defaultBuf.size(), payload.size());
    EXPECT_EQ(defaultBuf.capacity(), 8192u);
    EXPECT_EQ(std::memcmp(defaultBuf.contents(), payload.data(), payload.size()), 0);

    // Typical WorldPacket default reserve (200 B): 200 -> 400 -> 800 -> 1600 -> 3200 -> 6400 -> 12800.
    InspectableByteBuffer packetBuf(200);
    EXPECT_EQ(packetBuf.capacity(), 200u);

    for (std::size_t offset = 0; offset < payload.size(); offset += 100)
    {
        std::size_t const chunk = std::min<std::size_t>(100, payload.size() - offset);
        packetBuf.append(payload.data() + offset, chunk);
    }

    EXPECT_EQ(packetBuf.size(), payload.size());
    EXPECT_EQ(packetBuf.capacity(), 12800u);
    EXPECT_EQ(std::memcmp(packetBuf.contents(), payload.data(), payload.size()), 0);
}

TEST(ByteBufferTest, LargeSingleAppendAllocatesRequiredSizeThenDoubles)
{
    InspectableByteBuffer buf(0);
    std::vector<uint8> const first = MakePattern(7000);
    buf.append(first.data(), first.size());

    EXPECT_EQ(buf.size(), 7000u);
    EXPECT_EQ(buf.capacity(), 7000u);

    std::vector<uint8> const second = MakePattern(100, 7000);
    buf.append(second.data(), second.size());

    EXPECT_EQ(buf.size(), 7100u);
    EXPECT_EQ(buf.capacity(), 14000u);
    EXPECT_EQ(std::memcmp(buf.contents(), first.data(), first.size()), 0);
    EXPECT_EQ(std::memcmp(buf.contents() + 7000, second.data(), second.size()), 0);

    InspectableByteBuffer big(0);
    std::vector<uint8> const halfMeg = MakePattern(500 * 1024);
    big.append(halfMeg.data(), halfMeg.size());

    EXPECT_EQ(big.size(), halfMeg.size());
    EXPECT_EQ(big.capacity(), halfMeg.size());
    EXPECT_EQ(std::memcmp(big.contents(), halfMeg.data(), halfMeg.size()), 0);
}

TEST(ByteBufferTest, EmptyBufferAndEmptyStringAppends)
{
    InspectableByteBuffer buf(0);
    ByteBuffer const emptyBuf(0);

    buf.append(emptyBuf);
    EXPECT_TRUE(buf.empty());
    EXPECT_EQ(buf.wpos(), 0u);
    EXPECT_EQ(buf.capacity(), 0u);

    buf << std::string_view("");
    buf << "";
    buf << std::string();

    EXPECT_EQ(buf.size(), 3u);
    EXPECT_EQ(buf.wpos(), 3u);
    EXPECT_EQ(buf[0], 0u);
    EXPECT_EQ(buf[1], 0u);
    EXPECT_EQ(buf[2], 0u);
}

TEST(ByteBufferTest, SelfAppendAcrossReallocationAndOverlap)
{
    // Fill to exact capacity (64) so self-append forces reallocation.
    InspectableByteBuffer buf(0);
    std::vector<uint8> const initial = MakePattern(64);
    buf.append(initial.data(), initial.size());
    ASSERT_EQ(buf.size(), 64u);
    ASSERT_EQ(buf.capacity(), 64u);

    buf.append(static_cast<ByteBuffer const&>(buf));
    EXPECT_EQ(buf.size(), 128u);
    EXPECT_EQ(buf.wpos(), 128u);
    EXPECT_EQ(buf.capacity(), 128u);
    EXPECT_EQ(std::memcmp(buf.contents(), initial.data(), 64), 0);
    EXPECT_EQ(std::memcmp(buf.contents() + 64, initial.data(), 64), 0);

    // Sub-slice self-append forcing another reallocation (128 -> 256).
    std::vector<uint8> const expectedSlice(buf.contents() + 16, buf.contents() + 128);
    buf.append(buf.contents() + 16, 112);
    EXPECT_EQ(buf.size(), 240u);
    EXPECT_EQ(buf.capacity(), 256u);
    EXPECT_EQ(std::memcmp(buf.contents() + 128, expectedSlice.data(), 112), 0);

    // Overlapping self-append without reallocation (memmove semantics).
    std::vector<uint8> const originalPrefix(buf.contents(), buf.contents() + 32);
    buf.wpos(4);
    buf.append(buf.contents(), 32);
    EXPECT_EQ(buf.size(), 240u);
    EXPECT_EQ(buf.wpos(), 36u);
    EXPECT_EQ(std::memcmp(buf.contents() + 4, originalPrefix.data(), 32), 0);
}

TEST(ByteBufferTest, RewoundAndSparseWritePosition)
{
    InspectableByteBuffer buf(0);
    std::vector<uint8> const initial = MakePattern(100);
    buf.append(initial.data(), initial.size());

    std::vector<uint8> const patch = MakePattern(20, 500);
    buf.wpos(10);
    buf.append(patch.data(), patch.size());

    EXPECT_EQ(buf.size(), 100u);
    EXPECT_EQ(buf.wpos(), 30u);
    EXPECT_EQ(std::memcmp(buf.contents(), initial.data(), 10), 0);
    EXPECT_EQ(std::memcmp(buf.contents() + 10, patch.data(), 20), 0);
    EXPECT_EQ(std::memcmp(buf.contents() + 30, initial.data() + 30, 70), 0);

    // Writing past current size zero-fills the gap and grows geometrically.
    std::vector<uint8> const tail = MakePattern(16, 900);
    buf.wpos(200);
    buf.append(tail.data(), tail.size());

    EXPECT_EQ(buf.size(), 216u);
    EXPECT_EQ(buf.wpos(), 216u);
    for (std::size_t i = 100; i < 200; ++i)
        EXPECT_EQ(buf[i], 0u) << "non-zero gap byte at " << i;

    EXPECT_EQ(std::memcmp(buf.contents() + 200, tail.data(), 16), 0);
}

TEST(ByteBufferTest, ReadWriteRoundTripAndBoundsChecks)
{
    ByteBuffer buf(0);
    buf << uint64(0x0123456789ABCDEFull) << -42.25;
    buf << uint32(0xDEADBEEFu) << int32(-987654) << 3.5f;
    buf << uint16(0x1234) << int16(-1234) << uint8(0xAB) << true;
    buf << std::string("hello");
    buf.appendPackGUID(0x0100020003000405ull);

    std::array<uint8, 4> const arr = { 1, 2, 3, 4 };
    buf.append(arr);

    uint64 u64 = 0;
    double d = 0.0;
    uint32 u32 = 0;
    int32 i32 = 0;
    float f = 0.0f;
    uint16 u16 = 0;
    int16 i16 = 0;
    uint8 u8 = 0;
    bool b = false;
    std::string s;
    uint64 guid = 0;
    std::array<uint8, 4> readArr = { 0, 0, 0, 0 };

    buf >> u64 >> d >> u32 >> i32 >> f >> u16 >> i16 >> u8 >> b >> s;
    buf.readPackGUID(guid);
    buf.read(readArr);

    EXPECT_EQ(u64, 0x0123456789ABCDEFull);
    EXPECT_DOUBLE_EQ(d, -42.25);
    EXPECT_EQ(u32, 0xDEADBEEFu);
    EXPECT_EQ(i32, -987654);
    EXPECT_FLOAT_EQ(f, 3.5f);
    EXPECT_EQ(u16, 0x1234u);
    EXPECT_EQ(i16, -1234);
    EXPECT_EQ(u8, 0xABu);
    EXPECT_TRUE(b);
    EXPECT_EQ(s, "hello");
    EXPECT_EQ(guid, 0x0100020003000405ull);
    EXPECT_EQ(readArr, arr);
    EXPECT_EQ(buf.rpos(), buf.size());

    EXPECT_THROW(buf.read<uint8>(), ByteBufferPositionException);
    EXPECT_THROW((void)buf[buf.size()], ByteBufferPositionException);

    buf.clear();
    EXPECT_TRUE(buf.empty());
    EXPECT_EQ(buf.rpos(), 0u);
    EXPECT_EQ(buf.wpos(), 0u);
    EXPECT_THROW((void)buf.contents(), ByteBufferException);

    buf.resize(16);
    EXPECT_EQ(buf.size(), 16u);
    EXPECT_EQ(buf.rpos(), 0u);
    EXPECT_EQ(buf.wpos(), 16u);

    buf.put<uint32>(4, 0xCAFEBABEu);
    EXPECT_EQ(buf.read<uint32>(4), 0xCAFEBABEu);
}
