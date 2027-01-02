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

#include "World.h"
#include "WorldConfig.h"
#include "WorldMock.h"
#include "WorldSocket.h"
#include "gmock/gmock.h"
#include "gtest/gtest.h"
#include <cstddef>
#include <memory>
#include <thread>
#include <vector>
#include <zlib.h>

namespace
{
using ::testing::NiceMock;
using ::testing::ReturnPointee;

using Bytes = std::vector<uint8>;

// Repetitive like an update packet
Bytes CompressibleData(std::size_t size, uint32 seed)
{
    Bytes data(size);
    for (std::size_t i = 0; i < size; ++i)
        data[i] = static_cast<uint8>((i % 17 == 0) ? (i / 17 + seed) : (i % 5));

    return data;
}

Bytes IncompressibleData(std::size_t size, uint32 seed)
{
    Bytes data(size);
    for (uint8& byte : data)
    {
        seed = seed * 1103515245 + 12345;
        byte = static_cast<uint8>(seed >> 16);
    }

    return data;
}

// The reference output: a zlib stream of its own for every packet
Bytes CompressWithNewStream(Bytes input, int level)
{
    z_stream stream{};
    EXPECT_EQ(deflateInit(&stream, level), Z_OK);

    Bytes output(compressBound(static_cast<uLong>(input.size())));
    stream.next_out = output.data();
    stream.avail_out = static_cast<uInt>(output.size());
    stream.next_in = input.data();
    stream.avail_in = static_cast<uInt>(input.size());
    EXPECT_EQ(deflate(&stream, Z_NO_FLUSH), Z_OK);
    EXPECT_EQ(deflate(&stream, Z_FINISH), Z_STREAM_END);
    output.resize(stream.total_out);
    EXPECT_EQ(deflateEnd(&stream), Z_OK);
    return output;
}

Bytes Compress(Bytes input, std::size_t capacity)
{
    Bytes output(capacity + 1);
    uint32 size = static_cast<uint32>(capacity);
    compressBuff(output.data(), &size, input.data(), static_cast<int>(input.size()));
    output.resize(size);
    return output;
}

Bytes Compress(Bytes const& input)
{
    return Compress(input, compressBound(static_cast<uLong>(input.size())));
}

Bytes Decompress(Bytes const& compressed, std::size_t size)
{
    Bytes output(size);
    uLongf length = static_cast<uLongf>(size);
    EXPECT_EQ(uncompress(output.data(), &length, compressed.data(), static_cast<uLong>(compressed.size())), Z_OK);
    output.resize(length);
    return output;
}

class PacketCompressionTest : public ::testing::Test
{
protected:
    void SetUp() override
    {
        _originalWorld = sWorld.release();
        NiceMock<WorldMock>* worldMock = new NiceMock<WorldMock>();
        ON_CALL(*worldMock, getIntConfig(CONFIG_COMPRESSION)).WillByDefault(ReturnPointee(&_level));
        sWorld.reset(worldMock);
    }

    void TearDown() override
    {
        IWorld* currentWorld = sWorld.release();
        delete currentWorld;
        sWorld.reset(_originalWorld);
    }

    void ExpectSameAsNewStream(Bytes const& input)
    {
        SCOPED_TRACE(::testing::Message() << "level " << _level << ", size " << input.size());
        Bytes const compressed = Compress(input);
        EXPECT_EQ(compressed, CompressWithNewStream(input, _level));
        EXPECT_EQ(Decompress(compressed, input.size()), input);
    }

    IWorld* _originalWorld = nullptr;
    uint32 _level = 1;
};
}

TEST_F(PacketCompressionTest, ConsecutivePacketsMatchANewStreamAtEveryLevel)
{
    // Falling then rising sizes leave older data behind the end of the next packet, the large ones slide the window
    std::size_t const sizes[] = { 200000, 70000, 65536, 32768, 4096, 1000, 101, 1, 101, 1000, 32506, 65537, 140000 };

    for (_level = 1; _level <= 9; ++_level)
    {
        uint32 seed = 0;
        for (std::size_t size : sizes)
        {
            ExpectSameAsNewStream(CompressibleData(size, ++seed));
            ExpectSameAsNewStream(IncompressibleData(size, ++seed));
        }
    }
}

TEST_F(PacketCompressionTest, PrefixOfThePreviousPacketMatchesANewStream)
{
    Bytes const data = CompressibleData(4096, 0);

    for (_level = 1; _level <= 9; ++_level)
    {
        ExpectSameAsNewStream(data);
        for (std::size_t size = 400; size > 100; --size)
            ExpectSameAsNewStream(Bytes(data.begin(), data.begin() + size));
    }
}

TEST_F(PacketCompressionTest, LevelChangeAppliesToTheNextPacket)
{
    Bytes const data = CompressibleData(20000, 0);
    ASSERT_NE(CompressWithNewStream(data, 1), CompressWithNewStream(data, 9));

    for (uint32 level : { 1, 9, 9, 1, 6 })
    {
        _level = level;
        ExpectSameAsNewStream(data);
    }
}

TEST_F(PacketCompressionTest, PacketAfterAFailedOneMatchesANewStream)
{
    Bytes const small = CompressibleData(1000, 1);
    Bytes const large = IncompressibleData(100000, 2);
    Bytes const next = CompressibleData(5000, 3);

    EXPECT_TRUE(Compress(small, 0).empty());
    ExpectSameAsNewStream(next);

    EXPECT_TRUE(Compress(large, 8).empty());
    ExpectSameAsNewStream(next);

    EXPECT_TRUE(Compress(small, CompressWithNewStream(small, _level).size() - 1).empty());
    ExpectSameAsNewStream(next);
}

TEST_F(PacketCompressionTest, ThreadsCompressIndependently)
{
    std::vector<Bytes> inputs;
    std::vector<Bytes> expected;
    for (uint32 seed = 0; seed < 4; ++seed)
    {
        inputs.push_back(CompressibleData(60000, seed));
        expected.push_back(CompressWithNewStream(inputs.back(), _level));
    }

    std::vector<uint32> mismatches(inputs.size(), 0);
    std::vector<std::thread> threads;
    for (std::size_t i = 0; i < inputs.size(); ++i)
        threads.emplace_back([&, i]
        {
            for (uint32 packet = 0; packet < 200; ++packet)
                if (Compress(inputs[i]) != expected[i])
                    ++mismatches[i];
        });

    for (std::thread& thread : threads)
        thread.join();

    EXPECT_THAT(mismatches, ::testing::Each(0u));
}
