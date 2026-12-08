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

// Game headers before IntegrationTestFixture.h (which pulls in using namespace testing).
#include "GameTime.h"
#include "Opcodes.h"
#include "ScriptDefines/ServerScript.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include <cstdint>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace
{
struct CapturedReply
{
    uint16 Opcode = 0;
    std::vector<uint8> Data;
};

class SessionThrottlePacketCapture : public ServerScript
{
public:
    SessionThrottlePacketCapture() : ServerScript("SessionThrottlePacketCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (session != Session)
            return;

        uint16 const opcode = packet.GetOpcode();
        if (opcode != SMSG_UPDATE_ACCOUNT_DATA_COMPLETE)
            return;

        CapturedReply cap;
        cap.Opcode = opcode;
        if (!packet.empty())
            cap.Data.assign(packet.contents(), packet.contents() + packet.size());

        Replies.push_back(std::move(cap));
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new SessionThrottlePacketCapture();
    }

    inline static SessionThrottlePacketCapture* Instance = nullptr;
    inline static WorldSession* Session = nullptr;
    inline static std::vector<CapturedReply> Replies;
};

class SessionThrottlesTest : public IntegrationTestFixture
{
protected:
    static void SetUpTestSuite()
    {
        SessionThrottlePacketCapture::EnsureRegistered();
    }

    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        GameTime::UpdateGameTimers();

        Reporter = CreateTestPlayer(9701, "Reporter");
        Session = Reporter->GetSession();

        SessionThrottlePacketCapture::Session = Session;
        SessionThrottlePacketCapture::Replies.clear();
    }

    void TearDown() override
    {
        SessionThrottlePacketCapture::Session = nullptr;
        SessionThrottlePacketCapture::Replies.clear();
        Session = nullptr;
        Reporter = nullptr;

        IntegrationTestFixture::TearDown();
    }

    TestPlayer* Reporter = nullptr;
    WorldSession* Session = nullptr;
};
}

// Rapid consecutive CMSG_UPDATE_ACCOUNT_DATA packets for the same type must be throttled and drained.
// cppcheck-suppress syntaxError
TEST_F(SessionThrottlesTest, RapidAccountDataUploadsForSameTypeAreThrottled)
{
    // Create a fresh session with m_GUIDLow == 0 so per-character SetAccountData skips the DB.
    auto charSelectSession = std::make_unique<WorldSession>(2, "throttletest", 0, nullptr, SEC_PLAYER,
        EXPANSION_WRATH_OF_THE_LICH_KING, 0, LOCALE_enUS, 0, false, false, 0);
    SessionThrottlePacketCapture::Session = charSelectSession.get();

    WorldPacket first(CMSG_UPDATE_ACCOUNT_DATA, 12);
    first << uint32(PER_CHARACTER_CONFIG_CACHE) << uint32(100) << uint32(0);
    charSelectSession->HandleUpdateAccountData(first);

    WorldPacket second(CMSG_UPDATE_ACCOUNT_DATA, 16);
    second << uint32(PER_CHARACTER_CONFIG_CACHE) << uint32(101) << uint32(4) << uint32(0x12345678);
    charSelectSession->HandleUpdateAccountData(second);

    ASSERT_EQ(SessionThrottlePacketCapture::Replies.size(), 1u);
    EXPECT_EQ(SessionThrottlePacketCapture::Replies[0].Opcode, SMSG_UPDATE_ACCOUNT_DATA_COMPLETE);
    EXPECT_EQ(second.rpos(), second.size());

    // A different type in the same window is still accepted.
    WorldPacket otherType(CMSG_UPDATE_ACCOUNT_DATA, 12);
    otherType << uint32(PER_CHARACTER_MACROS_CACHE) << uint32(102) << uint32(0);
    charSelectSession->HandleUpdateAccountData(otherType);

    EXPECT_EQ(SessionThrottlePacketCapture::Replies.size(), 2u);
}

// Account data upload cooldown is tracked independently per type, expires after the interval, and resets on load.
// cppcheck-suppress syntaxError
TEST_F(SessionThrottlesTest, AccountDataUploadThrottlePerTypeExpiryAndLoadReset)
{
    TimePoint const t0 = GameTime::Now();
    TimePoint const justBeforeExpiry = t0 + WorldSession::ACCOUNT_DATA_UPLOAD_INTERVAL - 1ms;
    TimePoint const atExpiry = t0 + WorldSession::ACCOUNT_DATA_UPLOAD_INTERVAL;

    EXPECT_FALSE(Session->IsAccountDataUploadThrottled(GLOBAL_CONFIG_CACHE, t0));
    EXPECT_TRUE(Session->IsAccountDataUploadThrottled(static_cast<AccountDataType>(NUM_ACCOUNT_DATA_TYPES), t0));

    Session->RecordAccountDataUpload(GLOBAL_CONFIG_CACHE, t0);

    EXPECT_TRUE(Session->IsAccountDataUploadThrottled(GLOBAL_CONFIG_CACHE, t0));
    EXPECT_TRUE(Session->IsAccountDataUploadThrottled(GLOBAL_CONFIG_CACHE, justBeforeExpiry));
    EXPECT_FALSE(Session->IsAccountDataUploadThrottled(GLOBAL_CONFIG_CACHE, atExpiry));
    EXPECT_FALSE(Session->IsAccountDataUploadThrottled(PER_CHARACTER_CONFIG_CACHE, t0));

    // Loading per-character account data resets per-character types without clearing global types.
    Session->RecordAccountDataUpload(PER_CHARACTER_CONFIG_CACHE, t0);
    EXPECT_TRUE(Session->IsAccountDataUploadThrottled(PER_CHARACTER_CONFIG_CACHE, t0));

    Session->LoadAccountData(PreparedQueryResult(nullptr), PER_CHARACTER_CACHE_MASK);
    EXPECT_FALSE(Session->IsAccountDataUploadThrottled(PER_CHARACTER_CONFIG_CACHE, t0));
    EXPECT_TRUE(Session->IsAccountDataUploadThrottled(GLOBAL_CONFIG_CACHE, t0));
}

// Unchanged account data (same timestamp and content) returns early without touching the database.
// cppcheck-suppress syntaxError
TEST_F(SessionThrottlesTest, SetAccountDataSkipsUnchangedValues)
{
    AccountData* adata = Session->GetAccountData(GLOBAL_CONFIG_CACHE);
    ASSERT_NE(adata, nullptr);
    adata->Time = 12345;
    adata->Data = "SET foo \"1\"\n";

    // No database is open in unit tests; a DB execute would fail here if not skipped.
    Session->SetAccountData(GLOBAL_CONFIG_CACHE, 12345, "SET foo \"1\"\n");
    EXPECT_EQ(adata->Time, 12345);
    EXPECT_EQ(adata->Data, "SET foo \"1\"\n");
}
