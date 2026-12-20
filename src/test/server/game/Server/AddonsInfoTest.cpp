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
#include "DatabaseEnv.h"
#include "PreparedStatement.h"
#include "gtest/gtest.h"
#include <atomic>
#include <list>
#include <string>
#include <thread>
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

std::size_t DrainCharInsAddonStatements()
{
    std::size_t count = 0;
    while (SQLOperation* op = CharacterDatabase.PopQueuedOperationForTest())
    {
        if (auto* stmtTask = dynamic_cast<PreparedStatementTask*>(op))
        {
            if (PreparedStatementBase const* stmt = stmtTask->GetStatementForTest())
            {
                if (stmt->GetIndex() == CHAR_INS_ADDON)
                    ++count;
            }
        }

        delete op;
    }

    return count;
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

class AddonStoreTest : public ::testing::Test
{
protected:
    void SetUp() override
    {
        CharacterDatabase.InitPreparedStatementSizesForTest(MAX_CHARACTERDATABASE_STATEMENTS, 32);
        AddonMgr::ClearKnownAddonsForTest();
        DrainCharInsAddonStatements();
    }

    void TearDown() override
    {
        AddonMgr::ClearKnownAddonsForTest();
        DrainCharInsAddonStatements();
    }
};

TEST_F(AddonStoreTest, SaveAndLookupValidAddons)
{
    std::string const maxLenName(AddonMgr::MaxAddonNameLength, 'M');
    AddonMgr::SaveAddon(AddonInfo("Blizzard_ArenaUI", 1, STANDARD_ADDON_CRC, 2, true));
    AddonMgr::SaveAddon(AddonInfo(maxLenName, 1, 0x12345678, 2, true));

    SavedAddon const* first = AddonMgr::GetAddonInfo("Blizzard_ArenaUI");
    ASSERT_NE(first, nullptr);
    EXPECT_EQ(first->Name, "Blizzard_ArenaUI");
    EXPECT_EQ(first->CRC, STANDARD_ADDON_CRC);

    SavedAddon const* second = AddonMgr::GetAddonInfo(maxLenName);
    ASSERT_NE(second, nullptr);
    EXPECT_EQ(second->Name, maxLenName);
    EXPECT_EQ(second->CRC, 0x12345678u);

    EXPECT_EQ(AddonMgr::GetAddonInfo("Blizzard_Unknown"), nullptr);
    EXPECT_EQ(DrainCharInsAddonStatements(), 2u);
}

TEST_F(AddonStoreTest, SaveAddonSkipsEmptyAndOverlongNames)
{
    std::string const overlong(AddonMgr::MaxAddonNameLength + 1, 'X');
    AddonMgr::SaveAddon(AddonInfo("", 1, STANDARD_ADDON_CRC, 2, true));
    AddonMgr::SaveAddon(AddonInfo(overlong, 1, STANDARD_ADDON_CRC, 2, true));

    EXPECT_EQ(AddonMgr::GetAddonInfo(""), nullptr);
    EXPECT_EQ(AddonMgr::GetAddonInfo(overlong), nullptr);
    EXPECT_EQ(DrainCharInsAddonStatements(), 0u);
}

TEST_F(AddonStoreTest, SaveAddonDeduplicatesExistingName)
{
    std::string const name = "Blizzard_DedupTest";
    AddonMgr::SaveAddon(AddonInfo(name, 1, STANDARD_ADDON_CRC, 2, true));
    AddonMgr::SaveAddon(AddonInfo(name, 1, 0x12345678, 2, true));

    SavedAddon const* saved = AddonMgr::GetAddonInfo(name);
    ASSERT_NE(saved, nullptr);
    EXPECT_EQ(saved->Name, name);
    EXPECT_EQ(saved->CRC, STANDARD_ADDON_CRC);
    EXPECT_EQ(DrainCharInsAddonStatements(), 1u);
}

TEST_F(AddonStoreTest, SaveAddonEnforcesKnownAddonsCap)
{
    for (std::size_t i = 0; i < AddonMgr::MaxKnownAddons + 10; ++i)
        AddonMgr::SaveAddon(AddonInfo("CapAddon_" + std::to_string(i), 1, static_cast<uint32>(i), 2, true));

    EXPECT_EQ(DrainCharInsAddonStatements(), AddonMgr::MaxKnownAddons);

    SavedAddon const* first = AddonMgr::GetAddonInfo("CapAddon_0");
    ASSERT_NE(first, nullptr);
    EXPECT_EQ(first->CRC, 0u);

    SavedAddon const* last = AddonMgr::GetAddonInfo("CapAddon_" + std::to_string(AddonMgr::MaxKnownAddons - 1));
    ASSERT_NE(last, nullptr);
    EXPECT_EQ(last->CRC, static_cast<uint32>(AddonMgr::MaxKnownAddons - 1));

    EXPECT_EQ(AddonMgr::GetAddonInfo("CapAddon_" + std::to_string(AddonMgr::MaxKnownAddons)), nullptr);
    EXPECT_EQ(AddonMgr::GetAddonInfo("CapAddon_" + std::to_string(AddonMgr::MaxKnownAddons + 9)), nullptr);

    // Re-saving an existing addon when at capacity queues no new insert.
    AddonMgr::SaveAddon(AddonInfo("CapAddon_0", 1, 0xDEADBEEF, 2, true));
    EXPECT_EQ(DrainCharInsAddonStatements(), 0u);
}

TEST_F(AddonStoreTest, ConcurrentSaveAndLookupAreThreadSafe)
{
    constexpr std::size_t writerThreads = 4;
    constexpr std::size_t sharedNames = 200;
    constexpr std::size_t uniquePerWriter = 300;
    constexpr std::size_t expectedUnique = sharedNames + writerThreads * uniquePerWriter;

    std::atomic<bool> writersDone{false};
    std::vector<std::thread> threads;

    for (std::size_t r = 0; r < 4; ++r)
    {
        threads.emplace_back([&writersDone, r]()
        {
            std::size_t iter = 0;
            while (!writersDone.load(std::memory_order_acquire) || iter < 50)
            {
                std::string const name = "Shared_" + std::to_string((iter + r) % sharedNames);
                if (SavedAddon const* saved = AddonMgr::GetAddonInfo(name))
                {
                    EXPECT_EQ(saved->Name, name);
                }

                ++iter;
            }
        });
    }

    std::vector<std::thread> writers;
    for (std::size_t w = 0; w < writerThreads; ++w)
    {
        writers.emplace_back([w]()
        {
            for (std::size_t i = 0; i < sharedNames; ++i)
                AddonMgr::SaveAddon(AddonInfo("Shared_" + std::to_string(i), 1, STANDARD_ADDON_CRC, 2, true));

            for (std::size_t i = 0; i < uniquePerWriter; ++i)
            {
                std::string name = "Writer_" + std::to_string(w) + "_" + std::to_string(i);
                AddonMgr::SaveAddon(AddonInfo(std::move(name), 1, static_cast<uint32>(w * 1000 + i), 2, true));
            }
        });
    }

    for (std::thread& writer : writers)
        writer.join();

    writersDone.store(true, std::memory_order_release);
    for (std::thread& reader : threads)
        reader.join();

    EXPECT_EQ(DrainCharInsAddonStatements(), expectedUnique);

    for (std::size_t i = 0; i < sharedNames; ++i)
    {
        SavedAddon const* saved = AddonMgr::GetAddonInfo("Shared_" + std::to_string(i));
        ASSERT_NE(saved, nullptr);
        EXPECT_EQ(saved->CRC, STANDARD_ADDON_CRC);
    }

    for (std::size_t w = 0; w < writerThreads; ++w)
    {
        for (std::size_t i = 0; i < uniquePerWriter; ++i)
        {
            SavedAddon const* saved = AddonMgr::GetAddonInfo("Writer_" + std::to_string(w) + "_" + std::to_string(i));
            ASSERT_NE(saved, nullptr);
            EXPECT_EQ(saved->CRC, static_cast<uint32>(w * 1000 + i));
        }
    }
}
