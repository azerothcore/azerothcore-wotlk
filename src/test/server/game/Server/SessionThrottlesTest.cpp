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
#include "CalendarPackets.h"
#include "DatabaseEnv.h"
#include "GameTime.h"
#include "MiscPackets.h"
#include "ObjectGuid.h"
#include "Opcodes.h"
#include "ScriptDefines/ServerScript.h"
#include "WorldConfig.h"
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
        if (opcode != SMSG_UPDATE_ACCOUNT_DATA_COMPLETE && opcode != SMSG_UPDATE_ACCOUNT_DATA &&
            opcode != SMSG_COMPLAIN_RESULT)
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

    // Send decompressedSize = 0 with trailing bytes so an unthrottled handler would both reply and leave unread tail.
    WorldPacket second(CMSG_UPDATE_ACCOUNT_DATA, 16);
    second << uint32(PER_CHARACTER_CONFIG_CACHE) << uint32(101) << uint32(0) << uint32(0x12345678);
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

// Complaint deduplication keys on (spamType, spammerGuid), rejects self/empty guids, and caps per-session count.
// cppcheck-suppress syntaxError
TEST_F(SessionThrottlesTest, TryRecordComplaintDeduplicatesRejectsSelfAndCapsSession)
{
    ObjectGuid const spammerB(HighGuid::Player, 200u);
    ObjectGuid const spammerC(HighGuid::Player, 300u);

    EXPECT_FALSE(Session->TryRecordComplaint(1, ObjectGuid::Empty));
    EXPECT_FALSE(Session->TryRecordComplaint(1, ObjectGuid(HighGuid::Unit, 123u, 200u)));
    EXPECT_FALSE(Session->TryRecordComplaint(1, ObjectGuid(uint64(1) << 32)));
    EXPECT_FALSE(Session->TryRecordComplaint(1, Reporter->GetGUID()));
    EXPECT_FALSE(Session->TryRecordComplaint(1, ObjectGuid((uint64(1) << 32) | Reporter->GetGUID().GetCounter())));
    EXPECT_FALSE(Session->TryRecordComplaint(2, Reporter->GetGUID()));

    // First chat complaint for B is recorded; duplicate (even with modified upper bits) is skipped.
    EXPECT_TRUE(Session->TryRecordComplaint(1, spammerB));
    EXPECT_FALSE(Session->TryRecordComplaint(1, spammerB));
    EXPECT_FALSE(Session->TryRecordComplaint(1, ObjectGuid((uint64(1) << 32) | spammerB.GetCounter())));

    // Different complaint types (mail=0, calendar=2) for B and a third player C are still recorded.
    EXPECT_TRUE(Session->TryRecordComplaint(0, spammerB));
    EXPECT_FALSE(Session->TryRecordComplaint(0, spammerB));
    EXPECT_TRUE(Session->TryRecordComplaint(2, spammerB));
    EXPECT_FALSE(Session->TryRecordComplaint(2, spammerB));
    EXPECT_TRUE(Session->TryRecordComplaint(1, spammerC));

    // Fill up to the per-session cap (4 entries already stored above).
    for (uint32 i = 4; i < WorldSession::MAX_SESSION_COMPLAINTS; ++i)
        EXPECT_TRUE(Session->TryRecordComplaint(1, ObjectGuid(HighGuid::Player, 1000u + i)));

    EXPECT_FALSE(Session->TryRecordComplaint(1, ObjectGuid(HighGuid::Player, 9999u)));
}

// Complaint description truncation caps stored length and preserves UTF-8 character boundaries.
// cppcheck-suppress syntaxError
TEST_F(SessionThrottlesTest, TruncateComplaintDescriptionRespectsCapAndUtf8)
{
    std::string const shortText = "spam message";
    EXPECT_EQ(WorldSession::TruncateComplaintDescription(shortText), shortText);

    std::string const longAscii(5000, 'a');
    std::string const cutAscii = WorldSession::TruncateComplaintDescription(longAscii);
    EXPECT_EQ(cutAscii.size(), WorldSession::MAX_COMPLAINT_DESCRIPTION_LENGTH);

    // 3-byte UTF-8 sequence (U+20AC, E2 82 AC) straddling byte 512: bytes 510, 511, 512.
    std::string straddling(WorldSession::MAX_COMPLAINT_DESCRIPTION_LENGTH - 2, 'x');
    straddling += "\xE2\x82\xAC";
    straddling += "tail";
    std::string const cutStraddling = WorldSession::TruncateComplaintDescription(straddling);
    EXPECT_EQ(cutStraddling.size(), WorldSession::MAX_COMPLAINT_DESCRIPTION_LENGTH - 2);

    // 3-byte UTF-8 sequence ending cleanly at byte 512: bytes 509, 510, 511.
    std::string exactFit(WorldSession::MAX_COMPLAINT_DESCRIPTION_LENGTH - 3, 'y');
    exactFit += "\xE2\x82\xAC";
    exactFit += "tail";
    std::string const cutExact = WorldSession::TruncateComplaintDescription(exactFit);
    EXPECT_EQ(cutExact.size(), WorldSession::MAX_COMPLAINT_DESCRIPTION_LENGTH);
    EXPECT_EQ(cutExact.substr(cutExact.size() - 3), "\xE2\x82\xAC");
}

// Both complaint handlers always send SMSG_COMPLAIN_RESULT even when the DB insert is skipped.
// cppcheck-suppress syntaxError
TEST_F(SessionThrottlesTest, ComplainHandlersAlwaysSendResultWhenInsertSkipped)
{
    ON_CALL(*GetWorldMock(), getBoolConfig(CONFIG_LOGSPAMREPORTS)).WillByDefault(Return(true));

    // Self-report on CMSG_COMPLAIN: skipped DB insert, still sends chat/mail result (0).
    WorldPacket chatPkt(CMSG_COMPLAIN, 32);
    chatPkt << uint8(1) << Reporter->GetGUID() << uint32(0) << uint32(0) << uint32(0) << uint32(0) << "self";
    WorldPackets::Misc::Complain complain(std::move(chatPkt));
    complain.Read();
    Session->HandleComplainOpcode(complain);

    // Unknown SpamType on CMSG_COMPLAIN: skipped DB insert, still sends result.
    WorldPacket invalidTypePkt(CMSG_COMPLAIN, 9);
    invalidTypePkt << uint8(99) << ObjectGuid(HighGuid::Player, 400u);
    WorldPackets::Misc::Complain invalidComplain(std::move(invalidTypePkt));
    invalidComplain.Read();
    Session->HandleComplainOpcode(invalidComplain);

    // Self-report on CMSG_CALENDAR_COMPLAIN: skipped DB insert, still sends calendar result (0x0C).
    WorldPacket calPkt(CMSG_CALENDAR_COMPLAIN, 24);
    calPkt << Reporter->GetGUID() << uint64(10) << uint64(20);
    WorldPackets::Calendar::CalendarComplain calComplain(std::move(calPkt));
    calComplain.Read();
    Session->HandleCalendarComplain(calComplain);

    ASSERT_EQ(SessionThrottlePacketCapture::Replies.size(), 3u);
    EXPECT_EQ(SessionThrottlePacketCapture::Replies[0].Opcode, SMSG_COMPLAIN_RESULT);
    ASSERT_EQ(SessionThrottlePacketCapture::Replies[0].Data.size(), 2u);
    EXPECT_EQ(SessionThrottlePacketCapture::Replies[0].Data[1], WorldPackets::Misc::COMPLAIN_RESULT_CHAT);

    EXPECT_EQ(SessionThrottlePacketCapture::Replies[1].Opcode, SMSG_COMPLAIN_RESULT);

    EXPECT_EQ(SessionThrottlePacketCapture::Replies[2].Opcode, SMSG_COMPLAIN_RESULT);
    ASSERT_EQ(SessionThrottlePacketCapture::Replies[2].Data.size(), 2u);
    EXPECT_EQ(SessionThrottlePacketCapture::Replies[2].Data[1], WorldPackets::Misc::COMPLAIN_RESULT_CALENDAR);
}

// Rejected-packet error log limiter allows the burst budget per minute, suppresses the rest, and reports the summary.
// cppcheck-suppress syntaxError
TEST(RejectedPacketLogLimiterTest, AllowsBurstSuppressesAndSummarizesAcrossWindows)
{
    WorldSession::RejectedPacketLogLimiter limiter;
    TimePoint const t0 = GameTime::Now();

    for (uint32 i = 0; i < WorldSession::RejectedPacketLogLimiter::MAX_LOGS_PER_WINDOW; ++i)
    {
        WorldSession::RejectedPacketLogLimiter::Result const res = limiter.Record(t0 + Milliseconds(i));
        EXPECT_TRUE(res.ShouldLogDetail);
        EXPECT_EQ(res.SuppressedToSummarize, 0u);
    }

    for (uint32 i = 0; i < 995; ++i)
    {
        WorldSession::RejectedPacketLogLimiter::Result const res = limiter.Record(t0 + 1s);
        EXPECT_FALSE(res.ShouldLogDetail);
        EXPECT_EQ(res.SuppressedToSummarize, 0u);
    }

    // Before the window elapses, FlushIfElapsed returns 0.
    EXPECT_EQ(limiter.FlushIfElapsed(t0 + WorldSession::RejectedPacketLogLimiter::WINDOW - 1ms), 0u);

    // First event in the next window reports the suppressed count and starts a fresh budget.
    TimePoint const t1 = t0 + WorldSession::RejectedPacketLogLimiter::WINDOW;
    WorldSession::RejectedPacketLogLimiter::Result const rolled = limiter.Record(t1);
    EXPECT_TRUE(rolled.ShouldLogDetail);
    EXPECT_EQ(rolled.SuppressedToSummarize, 995u);

    for (uint32 i = 1; i < WorldSession::RejectedPacketLogLimiter::MAX_LOGS_PER_WINDOW; ++i)
    {
        WorldSession::RejectedPacketLogLimiter::Result const res = limiter.Record(t1 + 1s);
        EXPECT_TRUE(res.ShouldLogDetail);
        EXPECT_EQ(res.SuppressedToSummarize, 0u);
    }

    WorldSession::RejectedPacketLogLimiter::Result const over = limiter.Record(t1 + 2s);
    EXPECT_FALSE(over.ShouldLogDetail);
    EXPECT_EQ(over.SuppressedToSummarize, 0u);
}

// FlushIfElapsed emits the summary once a window expires without new packets; FlushAll flushes immediately on close.
// cppcheck-suppress syntaxError
TEST(RejectedPacketLogLimiterTest, FlushIfElapsedAndFlushAllEmitPendingSummary)
{
    WorldSession::RejectedPacketLogLimiter limiter;
    TimePoint const t0 = GameTime::Now();

    // No events -> nothing to flush.
    EXPECT_EQ(limiter.FlushIfElapsed(t0 + WorldSession::RejectedPacketLogLimiter::WINDOW), 0u);
    EXPECT_EQ(limiter.FlushAll(), 0u);

    // Within budget -> nothing suppressed.
    for (uint32 i = 0; i < WorldSession::RejectedPacketLogLimiter::MAX_LOGS_PER_WINDOW; ++i)
        limiter.Record(t0);

    EXPECT_EQ(limiter.FlushIfElapsed(t0 + WorldSession::RejectedPacketLogLimiter::WINDOW), 0u);

    // Exceed budget -> FlushIfElapsed emits suppressed count once window ends and resets state.
    TimePoint const t1 = t0 + 120s;
    for (uint32 i = 0; i < WorldSession::RejectedPacketLogLimiter::MAX_LOGS_PER_WINDOW + 10; ++i)
        limiter.Record(t1);

    EXPECT_EQ(limiter.FlushIfElapsed(t1 + WorldSession::RejectedPacketLogLimiter::WINDOW - 1s), 0u);
    EXPECT_EQ(limiter.FlushIfElapsed(t1 + WorldSession::RejectedPacketLogLimiter::WINDOW), 10u);
    EXPECT_EQ(limiter.FlushIfElapsed(t1 + WorldSession::RejectedPacketLogLimiter::WINDOW + 60s), 0u);

    // Exceed budget again -> FlushAll emits immediately (session destructor path) and resets state.
    TimePoint const t2 = t1 + 200s;
    for (uint32 i = 0; i < WorldSession::RejectedPacketLogLimiter::MAX_LOGS_PER_WINDOW + 7; ++i)
        limiter.Record(t2);

    EXPECT_EQ(limiter.FlushAll(), 7u);
    EXPECT_EQ(limiter.FlushAll(), 0u);
}

// The client compares the time with that of its own copy, so data that was cleared needs its time too
TEST_F(SessionThrottlesTest, ClearedAccountDataKeepsItsTime)
{
    CharacterDatabase.InitPreparedStatementSizesForTest(MAX_CHARACTERDATABASE_STATEMENTS);

    WorldPacket clear(CMSG_UPDATE_ACCOUNT_DATA, 12);
    clear << uint32(GLOBAL_MACROS_CACHE) << uint32(100) << uint32(0);
    Session->HandleUpdateAccountData(clear);
    while (SQLOperation* op = CharacterDatabase.PopQueuedOperationForTest())
        delete op;

    EXPECT_EQ(Session->GetAccountData(GLOBAL_MACROS_CACHE)->Time, 100);

    SessionThrottlePacketCapture::Replies.clear();
    WorldPacket request(CMSG_REQUEST_ACCOUNT_DATA, 4);
    request << uint32(GLOBAL_MACROS_CACHE);
    Session->HandleRequestAccountData(request);

    // guid, type, time and size, and no data
    ASSERT_EQ(SessionThrottlePacketCapture::Replies.size(), 1u);
    EXPECT_EQ(SessionThrottlePacketCapture::Replies[0].Data.size(), 20u);
}
