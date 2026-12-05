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

#include "AddonMgr.h"
#include "ByteBuffer.h"
#include "gtest/gtest.h"
#include <list>
#include <string>
#include <vector>
#include <zlib.h>

namespace
{
ByteBuffer BuildUncompressedAddons(uint32 count, std::string const& prefix = "Blizzard_Addon_",
    uint32 crc = STANDARD_ADDON_CRC, uint32 timestamp = 123456)
{
    ByteBuffer raw;
    raw << count;

    for (uint32 i = 0; i < count; ++i)
    {
        raw << (prefix + std::to_string(i));
        raw << uint8(1);
        raw << crc;
        raw << uint32(0);
    }

    raw << timestamp;
    return raw;
}

ByteBuffer CompressAddonsPayload(ByteBuffer const& uncompressed, uint32 claimedSize)
{
    uLongf destLen = compressBound(static_cast<uLong>(uncompressed.size()));
    std::vector<uint8> compressed(destLen);
    int zres = compress(compressed.data(), &destLen, uncompressed.contents(), static_cast<uLong>(uncompressed.size()));
    EXPECT_EQ(zres, Z_OK);

    ByteBuffer payload;
    payload << claimedSize;
    payload.append(compressed.data(), destLen);
    return payload;
}

ByteBuffer CompressAddonsPayload(ByteBuffer const& uncompressed)
{
    return CompressAddonsPayload(uncompressed, static_cast<uint32>(uncompressed.size()));
}
}

TEST(AddonsInfoTest, EmptyAddonBlobSucceeds)
{
    ByteBuffer payload;
    payload << uint32(0);

    std::list<AddonInfo> addons;
    EXPECT_TRUE(AddonMgr::ParseAddonsInfo(payload, addons));
    EXPECT_TRUE(addons.empty());
}

TEST(AddonsInfoTest, TruncatedHeaderIsRejected)
{
    ByteBuffer payload;
    payload << uint16(0);

    std::list<AddonInfo> addons;
    EXPECT_FALSE(AddonMgr::ParseAddonsInfo(payload, addons));
    EXPECT_TRUE(addons.empty());
}

TEST(AddonsInfoTest, MissingCompressedDataIsRejected)
{
    ByteBuffer payload;
    payload << uint32(16);

    std::list<AddonInfo> addons;
    EXPECT_FALSE(AddonMgr::ParseAddonsInfo(payload, addons));
    EXPECT_TRUE(addons.empty());
}

TEST(AddonsInfoTest, CorruptCompressedDataIsRejected)
{
    ByteBuffer payload;
    payload << uint32(16);
    payload << uint32(0xDEADBEEF);

    std::list<AddonInfo> addons;
    EXPECT_FALSE(AddonMgr::ParseAddonsInfo(payload, addons));
    EXPECT_TRUE(addons.empty());
}

TEST(AddonsInfoTest, ClaimedSizeAboveLimitIsRejected)
{
    ByteBuffer payload;
    payload << uint32(AddonMgr::MaxAddonsUncompressedSize + 1);
    payload << uint8(0);

    std::list<AddonInfo> addons;
    EXPECT_FALSE(AddonMgr::ParseAddonsInfo(payload, addons));
    EXPECT_TRUE(addons.empty());
}

TEST(AddonsInfoTest, ClaimedSizeLargerThanDecompressedIsRejected)
{
    ByteBuffer raw = BuildUncompressedAddons(1);
    ByteBuffer payload = CompressAddonsPayload(raw, static_cast<uint32>(raw.size()) + 64);

    std::list<AddonInfo> addons;
    EXPECT_FALSE(AddonMgr::ParseAddonsInfo(payload, addons));
    EXPECT_TRUE(addons.empty());
}

TEST(AddonsInfoTest, ThirtyAddonsParseFully)
{
    ByteBuffer raw = BuildUncompressedAddons(30, "Blizzard_UI_", STANDARD_ADDON_CRC);
    ByteBuffer payload = CompressAddonsPayload(raw);

    std::list<AddonInfo> addons;
    ASSERT_TRUE(AddonMgr::ParseAddonsInfo(payload, addons));
    ASSERT_EQ(addons.size(), 30u);

    uint32 index = 0;
    for (AddonInfo const& addon : addons)
    {
        EXPECT_EQ(addon.Name, "Blizzard_UI_" + std::to_string(index));
        EXPECT_EQ(addon.Enabled, 1u);
        EXPECT_EQ(addon.CRC, STANDARD_ADDON_CRC);
        EXPECT_EQ(addon.State, 2u);
        EXPECT_TRUE(addon.UsePublicKeyOrCRC);
        ++index;
    }
}

TEST(AddonsInfoTest, MaxAddonsCountBoundaryParses)
{
    ByteBuffer raw = BuildUncompressedAddons(AddonMgr::MaxAddonsCount);
    ByteBuffer payload = CompressAddonsPayload(raw);

    std::list<AddonInfo> addons;
    EXPECT_TRUE(AddonMgr::ParseAddonsInfo(payload, addons));
    EXPECT_EQ(addons.size(), AddonMgr::MaxAddonsCount);
}

TEST(AddonsInfoTest, AddonsCountAboveLimitIsRejected)
{
    ByteBuffer raw = BuildUncompressedAddons(AddonMgr::MaxAddonsCount + 1);
    ByteBuffer payload = CompressAddonsPayload(raw);

    std::list<AddonInfo> addons;
    EXPECT_FALSE(AddonMgr::ParseAddonsInfo(payload, addons));
    EXPECT_TRUE(addons.empty());
}

TEST(AddonsInfoTest, MaxAddonNameLengthBoundaryParses)
{
    ByteBuffer raw;
    raw << uint32(1);
    raw << std::string(AddonMgr::MaxAddonNameLength, 'A');
    raw << uint8(1) << uint32(STANDARD_ADDON_CRC) << uint32(0);
    raw << uint32(123456);

    ByteBuffer payload = CompressAddonsPayload(raw);

    std::list<AddonInfo> addons;
    ASSERT_TRUE(AddonMgr::ParseAddonsInfo(payload, addons));
    ASSERT_EQ(addons.size(), 1u);
    EXPECT_EQ(addons.front().Name.size(), AddonMgr::MaxAddonNameLength);
}

TEST(AddonsInfoTest, AddonNameAboveLimitIsRejected)
{
    ByteBuffer raw;
    raw << uint32(1);
    raw << std::string(AddonMgr::MaxAddonNameLength + 1, 'A');
    raw << uint8(1) << uint32(STANDARD_ADDON_CRC) << uint32(0);
    raw << uint32(123456);

    ByteBuffer payload = CompressAddonsPayload(raw);

    std::list<AddonInfo> addons;
    EXPECT_FALSE(AddonMgr::ParseAddonsInfo(payload, addons));
    EXPECT_TRUE(addons.empty());
}

TEST(AddonsInfoTest, EmptyAddonNameIsRejected)
{
    ByteBuffer raw;
    raw << uint32(1);
    raw << std::string();
    raw << uint8(1) << uint32(STANDARD_ADDON_CRC) << uint32(0);
    raw << uint32(123456);

    ByteBuffer payload = CompressAddonsPayload(raw);

    std::list<AddonInfo> addons;
    EXPECT_FALSE(AddonMgr::ParseAddonsInfo(payload, addons));
    EXPECT_TRUE(addons.empty());
}

TEST(AddonsInfoTest, TruncatedEntryIsRejected)
{
    ByteBuffer raw;
    raw << uint32(2);
    raw << std::string("Blizzard_One");
    raw << uint8(1) << uint32(STANDARD_ADDON_CRC) << uint32(0);

    ByteBuffer payload = CompressAddonsPayload(raw);

    std::list<AddonInfo> addons;
    EXPECT_FALSE(AddonMgr::ParseAddonsInfo(payload, addons));
    EXPECT_TRUE(addons.empty());
}

TEST(AddonsInfoTest, MissingTimestampIsRejected)
{
    ByteBuffer raw;
    raw << uint32(1);
    raw << std::string("Blizzard_One");
    raw << uint8(1) << uint32(STANDARD_ADDON_CRC) << uint32(0);

    ByteBuffer payload = CompressAddonsPayload(raw);

    std::list<AddonInfo> addons;
    EXPECT_FALSE(AddonMgr::ParseAddonsInfo(payload, addons));
    EXPECT_TRUE(addons.empty());
}

TEST(AddonsInfoTest, WriteAddonsInfoSerializesStandardAndCustomCrc)
{
    std::list<AddonInfo> addons;
    addons.emplace_back("Blizzard_Standard", 1, STANDARD_ADDON_CRC, 2, true);
    addons.emplace_back("Blizzard_Custom", 1, 0x12345678, 2, true);

    ByteBuffer out;
    AddonMgr::WriteAddonsInfo(out, addons);

    // Entry 1 (standard CRC): state(1) + crcpub(1) + usepk(1) + unk(4) + url(1) = 8 bytes
    // Entry 2 (non-standard CRC): state(1) + crcpub(1) + usepk(1) + pubkey(256) + unk(4) + url(1) = 264 bytes
    // Banned count (empty in unit tests): 4 bytes
    EXPECT_EQ(out.size(), 8u + 264u + 4u);

    uint8 state = 0;
    uint8 crcpub = 0;
    uint8 usepk = 0;
    uint32 unk = 1;
    uint8 url = 1;

    out >> state >> crcpub >> usepk >> unk >> url;
    EXPECT_EQ(state, 2u);
    EXPECT_EQ(crcpub, 1u);
    EXPECT_EQ(usepk, 0u);
    EXPECT_EQ(unk, 0u);
    EXPECT_EQ(url, 0u);

    out >> state >> crcpub >> usepk;
    EXPECT_EQ(state, 2u);
    EXPECT_EQ(crcpub, 1u);
    EXPECT_EQ(usepk, 1u);
    out.read_skip(256);
    out >> unk >> url;
    EXPECT_EQ(unk, 0u);
    EXPECT_EQ(url, 0u);

    uint32 bannedCount = 1;
    out >> bannedCount;
    EXPECT_EQ(bannedCount, 0u);
    EXPECT_EQ(out.rpos(), out.size());
}

TEST(AddonsInfoTest, WriteAddonsInfoCapsOutputEntries)
{
    std::list<AddonInfo> addons;
    for (uint32 i = 0; i < AddonMgr::MaxAddonsCount + 10; ++i)
        addons.emplace_back("Addon_" + std::to_string(i), 1, 0x12345678, 2, true);

    ByteBuffer out;
    AddonMgr::WriteAddonsInfo(out, addons);

    // At most MaxAddonsCount entries (264 bytes each with pubkey) + 4-byte banned count
    EXPECT_EQ(out.size(), AddonMgr::MaxAddonsCount * 264u + 4u);
}
