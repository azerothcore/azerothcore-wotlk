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
#include "CalendarMgr.h"
#include "DatabaseEnv.h"
#include "Define.h"
#include "GameTime.h"
#include "gtest/gtest.h"
#include "ObjectAccessor.h"
#include "ObjectGuid.h"
#include "Opcodes.h"
#include "Player.h"
#include "ScriptDefines/ServerScript.h"
#include "TestPlayer.h"
#include "Timer.h"
#include "UpdateFields.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h" // after game headers: has using namespace testing
#include <algorithm>
#include <cstdlib>
#include <ctime>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace
{
struct ParsedSendEvent
{
    uint8 SendType = 0;
    uint64 EventId = 0;
    uint32 EventTime = 0;
    std::vector<std::pair<ObjectGuid, uint32>> Invites;
};

class CalendarTimesPacketCapture : public ServerScript
{
public:
    CalendarTimesPacketCapture()
        : ServerScript("CalendarTimesPacketCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (!Capturing)
            return;

        switch (packet.GetOpcode())
        {
            case SMSG_CALENDAR_SEND_EVENT:
            case SMSG_CALENDAR_EVENT_INVITE:
            case SMSG_CALENDAR_EVENT_STATUS:
            case SMSG_CALENDAR_EVENT_UPDATED_ALERT:
                Sent.emplace_back(session, packet);
                break;
            default:
                break;
        }
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new CalendarTimesPacketCapture();
    }

    inline static CalendarTimesPacketCapture* Instance = nullptr;
    inline static bool Capturing = false;
    inline static std::vector<std::pair<WorldSession*, WorldPacket>> Sent;
};

class ScopedTimezone
{
public:
    ScopedTimezone()
    {
        if (char const* oldTz = std::getenv("TZ"))
            _oldTz = oldTz;

        // Fixed zone with daylight saving time so results do not depend on the host clock zone
#if AC_PLATFORM == AC_PLATFORM_WINDOWS
        Apply("CST6CDT");
#else
        Apply("CST6CDT,M3.2.0,M11.1.0");
#endif
    }

    ~ScopedTimezone()
    {
        Apply(_oldTz ? _oldTz->c_str() : nullptr);
    }

private:
    static void Apply(char const* tz)
    {
#if AC_PLATFORM == AC_PLATFORM_WINDOWS
        _putenv_s("TZ", tz ? tz : "");
        _tzset();
#else
        if (tz)
            setenv("TZ", tz, 1);
        else
            unsetenv("TZ");

        tzset();
#endif
    }

    std::optional<std::string> _oldTz;
};

uint32 PackLocalDate(int year, int month, int day, int hour, int minute)
{
    return (uint32(year - 2000) << 24) | (uint32(month - 1) << 20) |
        (uint32(day - 1) << 14) | (uint32(hour) << 6) | uint32(minute);
}

uint32 ReadLocalDate(int year, int month, int day, int hour, int minute)
{
    ByteBuffer buf(4);
    buf << PackLocalDate(year, month, day, hour, minute);
    return buf.ReadPackedTime();
}

uint32 PackEpoch(time_t t)
{
    ByteBuffer buf(4);
    buf.AppendPackedTime(t);
    uint32 packed = 0;
    buf >> packed;
    return packed;
}

void ExpectLocalTime(time_t epoch, int year, int month, int day, int hour, int minute)
{
    std::tm t = Acore::Time::TimeBreakdown(epoch);
    EXPECT_EQ(t.tm_year + 1900, year);
    EXPECT_EQ(t.tm_mon + 1, month);
    EXPECT_EQ(t.tm_mday, day);
    EXPECT_EQ(t.tm_hour, hour);
    EXPECT_EQ(t.tm_min, minute);
}

void ExpectEventDate(uint32 packed, time_t stored, int year, int month, int day, int hour, int minute)
{
    EXPECT_EQ(((packed >> 20) & 0xF) + 1, uint32(month));
    EXPECT_EQ(((packed >> 14) & 0x3F) + 1, uint32(day));
    EXPECT_EQ((packed >> 6) & 0x1F, uint32(hour));
    EXPECT_EQ(packed & 0x3F, uint32(minute));
    ExpectLocalTime(stored, year, month, day, hour, minute);
}

ParsedSendEvent ParseSendEvent(WorldPacket const& pkt)
{
    ByteBuffer copy(pkt);
    ParsedSendEvent parsed;
    ObjectGuid creator;

    copy >> parsed.SendType;
    copy >> creator.ReadAsPacked();
    copy >> parsed.EventId;
    copy.read_skip<std::string>();     // title
    copy.read_skip<std::string>();     // description
    copy.read_skip(1 + 1 + 4 + 4 + 4); // type, repeatable, maxInvites, dungeonId, flags
    copy >> parsed.EventTime;
    copy.read_skip(4 + 4);             // timeZoneTime, guildId

    uint32 count = 0;
    copy >> count;
    parsed.Invites.reserve(count);
    for (uint32 i = 0; i < count; ++i)
    {
        ObjectGuid invitee;
        uint32 responseTime = 0;
        copy >> invitee.ReadAsPacked();
        copy.read_skip(1 + 1 + 1 + 1 + 8); // level, status, rank, inviteType, inviteId
        copy >> responseTime;
        copy.read_skip<std::string>();     // text
        parsed.Invites.emplace_back(invitee, responseTime);
    }

    EXPECT_EQ(copy.rpos(), copy.size());
    return parsed;
}

uint32 ParseUpdatedAlertNewTime(WorldPacket const& pkt)
{
    ByteBuffer copy(pkt);
    uint32 newEventTime = 0;

    copy.read_skip(1 + 8 + 4 + 4); // unk, eventId, oldEventTime, flags
    copy >> newEventTime;
    copy.read_skip(1 + 4);         // type, dungeonId
    copy.read_skip<std::string>(); // title
    copy.read_skip<std::string>(); // description
    copy.read_skip(1 + 4 + 4);     // repeatable, maxInvites, unk

    EXPECT_EQ(copy.rpos(), copy.size());
    return newEventTime;
}

std::pair<ObjectGuid, uint32> ParseEventStatus(WorldPacket const& pkt)
{
    ByteBuffer copy(pkt);
    ObjectGuid invitee;
    uint32 responseTime = 0;
    copy >> invitee.ReadAsPacked();
    copy.read_skip(8 + 4 + 4 + 1 + 1); // eventId, eventTime, flags, status, rank
    copy >> responseTime;
    EXPECT_EQ(copy.rpos(), copy.size());
    return std::make_pair(invitee, responseTime);
}

std::pair<uint8, uint32> ParseEventInvite(WorldPacket const& pkt)
{
    ByteBuffer copy(pkt);
    ObjectGuid invitee;
    uint8 inviteType = 0;
    uint32 responseTime = 0;
    copy >> invitee.ReadAsPacked();
    copy.read_skip(8 + 8 + 1 + 1); // eventId, inviteId, level, status
    copy >> inviteType;
    if (inviteType == 1)
        copy >> responseTime;

    copy.read_skip<uint8>(); // clearPending
    EXPECT_EQ(copy.rpos(), copy.size());
    return std::make_pair(inviteType, responseTime);
}

void ExpectInviteResponseTime(ParsedSendEvent const& ev, ObjectGuid guid, uint32 expected)
{
    for (auto const& [invitee, responseTime] : ev.Invites)
    {
        if (invitee == guid)
        {
            EXPECT_EQ(responseTime, expected);
            return;
        }
    }

    ADD_FAILURE() << "Missing invite for " << guid.ToString();
}

class CalendarTimesTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        CalendarTimesPacketCapture::EnsureRegistered();
        CalendarTimesPacketCapture::Sent.clear();
        CalendarTimesPacketCapture::Capturing = true;

        CharacterDatabase.InitPreparedStatementSizesForTest(MAX_CHARACTERDATABASE_STATEMENTS, 32);
        DrainQueuedCharacterOperations();

        PlayerOne = CreatePlayerInAccessor(8701, "Caltimeone");
        PlayerTwo = CreatePlayerInAccessor(8702, "Caltimetwo");
        PlayerThree = CreatePlayerInAccessor(8703, "Caltimethree");
    }

    void TearDown() override
    {
        CalendarTimesPacketCapture::Capturing = false;
        CalendarTimesPacketCapture::Sent.clear();

        for (uint64 eventId : CreatedEvents)
            if (sCalendarMgr->GetEvent(eventId))
                sCalendarMgr->RemoveEvent(eventId, ObjectGuid::Empty);

        CreatedEvents.clear();

        TestPlayer* const players[] = { PlayerOne, PlayerTwo, PlayerThree };
        for (TestPlayer* player : players)
            if (player)
                ObjectAccessor::RemoveObject<Player>(player);

        DrainQueuedCharacterOperations();
        IntegrationTestFixture::TearDown();
    }

    static void DrainQueuedCharacterOperations()
    {
        while (SQLOperation* op = CharacterDatabase.PopQueuedOperationForTest())
            delete op;
    }

    TestPlayer* CreatePlayerInAccessor(ObjectGuid::LowType guidLow, std::string const& name)
    {
        TestPlayer* player = CreateTestPlayer(guidLow, name);
        player->SetName(name);
        player->SetUInt32Value(UNIT_FIELD_LEVEL, 80);
        ObjectAccessor::AddObject<Player>(player);
        return player;
    }

    WorldPacket BuildAddEventPacket(std::string const& title, uint32 packedTime, TestPlayer* invitee = nullptr) const
    {
        WorldPacket pkt(CMSG_CALENDAR_ADD_EVENT, 128);
        pkt << title << std::string("Description") << uint8(CALENDAR_TYPE_RAID) << uint8(CALENDAR_REPEAT_NEVER)
            << uint32(CALENDAR_MAX_INVITES) << int32(-1) << packedTime << packedTime
            << uint32(CALENDAR_FLAG_ALL_ALLOWED) << uint32(invitee ? 2 : 1)
            << PlayerOne->GetGUID().WriteAsPacked() << uint8(CALENDAR_STATUS_CONFIRMED) << uint8(CALENDAR_RANK_OWNER);
        if (invitee)
            pkt << invitee->GetGUID().WriteAsPacked() << uint8(CALENDAR_STATUS_INVITED)
                << uint8(CALENDAR_RANK_PLAYER);

        return pkt;
    }

    CalendarEvent* CreateDirectEvent(uint32 guildId, uint32 flags, time_t eventTime, std::string const& title)
    {
        uint64 eventId = sCalendarMgr->GetFreeEventId();
        auto* ev = new CalendarEvent(eventId, PlayerOne->GetGUID(), guildId, CALENDAR_TYPE_RAID, -1, eventTime,
            flags, eventTime, title, "Description");
        sCalendarMgr->AddEvent(ev, CALENDAR_SENDTYPE_ADD);
        CreatedEvents.push_back(eventId);
        return ev;
    }

    void TrackNewEvents()
    {
        for (CalendarEvent const* ev : sCalendarMgr->GetEvents())
        {
            uint64 id = ev->GetEventId();
            if (std::find(CreatedEvents.begin(), CreatedEvents.end(), id) == CreatedEvents.end())
                CreatedEvents.push_back(id);
        }
    }

    std::vector<WorldPacket> PacketsFor(TestPlayer* player, uint16 opcode) const
    {
        std::vector<WorldPacket> matches;
        for (auto const& [session, pkt] : CalendarTimesPacketCapture::Sent)
            if (session == player->GetSession() && pkt.GetOpcode() == opcode)
                matches.push_back(pkt);

        return matches;
    }

    bool TakeSinglePacket(TestPlayer* player, uint16 opcode, WorldPacket& out) const
    {
        auto matches = PacketsFor(player, opcode);
        EXPECT_EQ(matches.size(), 1u);
        if (matches.size() != 1u)
            return false;

        out = matches[0];
        return true;
    }

    ScopedTimezone TzGuard;
    TestPlayer* PlayerOne = nullptr;
    TestPlayer* PlayerTwo = nullptr;
    TestPlayer* PlayerThree = nullptr;
    std::vector<uint64> CreatedEvents;
};
} // namespace

TEST(CalendarTimesPackedTimeTest, ReadPackedTimeKeepsSummerHourAndHandlesTransitions)
{
    ScopedTimezone tzGuard;

    // Summer date in daylight saving time must keep its local hour instead of shifting +1h
    ExpectLocalTime(time_t(ReadLocalDate(2027, 7, 15, 20, 0)), 2027, 7, 15, 20, 0);

    // Winter date in standard time also keeps its local hour
    ExpectLocalTime(time_t(ReadLocalDate(2027, 1, 15, 20, 0)), 2027, 1, 15, 20, 0);

    // Nonexistent spring-forward hour (2027-03-14 02:30 in CST6CDT) must normalize instead of failing
    uint32 const gapEpoch = ReadLocalDate(2027, 3, 14, 2, 30);
    EXPECT_NE(gapEpoch, uint32(-1));
    std::tm gapTm = Acore::Time::TimeBreakdown(time_t(gapEpoch));
    EXPECT_EQ(gapTm.tm_year + 1900, 2027);
    EXPECT_EQ(gapTm.tm_mon + 1, 3);
    EXPECT_EQ(gapTm.tm_mday, 14);
    EXPECT_EQ(gapTm.tm_hour, 3);
    EXPECT_EQ(gapTm.tm_min, 30);

    // Repeated fall-back hour (2027-11-07 01:30 in CST6CDT) keeps the local clock time
    ExpectLocalTime(time_t(ReadLocalDate(2027, 11, 7, 1, 30)), 2027, 11, 7, 1, 30);
}

TEST_F(CalendarTimesTest, SummerEventKeepsHourOnCreateUpdateAndCopy)
{
    std::tm nowTm = Acore::Time::TimeBreakdown(GameTime::GetGameTime().count());
    int summerYear = (nowTm.tm_mon < 6) ? (nowTm.tm_year + 1900) : (nowTm.tm_year + 1901);

    // Create an event on a summer date at 20:00
    WorldPacket addPkt = BuildAddEventPacket("Summer Raid", PackLocalDate(summerYear, 7, 15, 20, 0));
    PlayerOne->GetSession()->HandleCalendarAddEvent(addPkt);
    TrackNewEvents();

    WorldPacket pkt;
    ASSERT_TRUE(TakeSinglePacket(PlayerOne, SMSG_CALENDAR_SEND_EVENT, pkt));
    ParsedSendEvent created = ParseSendEvent(pkt);
    CalendarEvent* ev = sCalendarMgr->GetEvent(created.EventId);
    ASSERT_NE(ev, nullptr);
    ExpectEventDate(created.EventTime, ev->GetEventTime(), summerYear, 7, 15, 20, 0);

    // Update the event on the summer date to 20:30
    CalendarTimesPacketCapture::Sent.clear();
    uint32 const updatePacked = PackLocalDate(summerYear, 7, 15, 20, 30);
    WorldPacket updatePkt(CMSG_CALENDAR_UPDATE_EVENT, 128);
    updatePkt << uint64(ev->GetEventId()) << uint64(0) << std::string("Summer Raid Edited")
              << std::string("Description") << uint8(CALENDAR_TYPE_RAID) << uint8(CALENDAR_REPEAT_NEVER)
              << uint32(CALENDAR_MAX_INVITES) << int32(-1) << updatePacked << updatePacked
              << uint32(CALENDAR_FLAG_ALL_ALLOWED);
    PlayerOne->GetSession()->HandleCalendarUpdateEvent(updatePkt);

    ASSERT_TRUE(TakeSinglePacket(PlayerOne, SMSG_CALENDAR_EVENT_UPDATED_ALERT, pkt));
    ExpectEventDate(ParseUpdatedAlertNewTime(pkt), ev->GetEventTime(), summerYear, 7, 15, 20, 30);

    // Copy the event onto another summer date at 19:15
    CalendarTimesPacketCapture::Sent.clear();
    PlayerOne->GetSession()->SetCalendarEventCreationCooldown(0);
    WorldPacket copyPkt(CMSG_CALENDAR_COPY_EVENT, 20);
    copyPkt << uint64(ev->GetEventId()) << uint64(0) << PackLocalDate(summerYear, 7, 22, 19, 15);
    PlayerOne->GetSession()->HandleCalendarCopyEvent(copyPkt);
    TrackNewEvents();

    ASSERT_TRUE(TakeSinglePacket(PlayerOne, SMSG_CALENDAR_SEND_EVENT, pkt));
    ParsedSendEvent copied = ParseSendEvent(pkt);
    EXPECT_EQ(copied.SendType, CALENDAR_SENDTYPE_COPY);
    CalendarEvent* copiedEv = sCalendarMgr->GetEvent(copied.EventId);
    ASSERT_NE(copiedEv, nullptr);
    ExpectEventDate(copied.EventTime, copiedEv->GetEventTime(), summerYear, 7, 22, 19, 15);
}

TEST_F(CalendarTimesTest, UnansweredInvitesStoreAndSendZeroResponseTime)
{
    time_t const future = GameTime::GetGameTime().count() + 172800;

    // Creating an event leaves unanswered invites with response time 0
    WorldPacket addPkt = BuildAddEventPacket("Response Test", PackEpoch(future), PlayerTwo);
    PlayerOne->GetSession()->HandleCalendarAddEvent(addPkt);
    TrackNewEvents();

    WorldPacket pkt;
    ASSERT_TRUE(TakeSinglePacket(PlayerOne, SMSG_CALENDAR_SEND_EVENT, pkt));
    ParsedSendEvent created = ParseSendEvent(pkt);
    ASSERT_EQ(created.Invites.size(), 2u);
    ExpectInviteResponseTime(created, PlayerOne->GetGUID(), 0u);
    ExpectInviteResponseTime(created, PlayerTwo->GetGUID(), 0u);

    CalendarEvent* ev = sCalendarMgr->GetEvent(created.EventId);
    ASSERT_NE(ev, nullptr);
    CalendarInvite* inviteTwo = sCalendarMgr->GetEventInviteForPlayer(ev->GetEventId(), PlayerTwo->GetGUID());
    ASSERT_NE(inviteTwo, nullptr);
    EXPECT_EQ(inviteTwo->GetStatusTime(), time_t(0));

    // Inviting another player after creation also starts with response time 0
    CalendarTimesPacketCapture::Sent.clear();
    WorldPacket invitePkt(CMSG_CALENDAR_EVENT_INVITE, 48);
    invitePkt << uint64(ev->GetEventId()) << uint64(0) << std::string("Caltimethree") << uint8(0) << uint8(0);
    PlayerOne->GetSession()->HandleCalendarEventInvite(invitePkt);

    CalendarInvite* inviteThree = sCalendarMgr->GetEventInviteForPlayer(ev->GetEventId(), PlayerThree->GetGUID());
    ASSERT_NE(inviteThree, nullptr);
    EXPECT_EQ(inviteThree->GetStatusTime(), time_t(0));

    // A real RSVP records and sends a non-zero response time while unanswered invites stay 0
    CalendarTimesPacketCapture::Sent.clear();
    WorldPacket rsvpPkt(CMSG_CALENDAR_EVENT_RSVP, 20);
    rsvpPkt << uint64(ev->GetEventId()) << uint64(inviteTwo->GetInviteId()) << uint32(CALENDAR_STATUS_ACCEPTED);
    PlayerTwo->GetSession()->HandleCalendarEventRsvp(rsvpPkt);

    ASSERT_GT(inviteTwo->GetStatusTime(), time_t(0));
    uint32 const expectedPackedAnswer = PackEpoch(inviteTwo->GetStatusTime());
    ASSERT_NE(expectedPackedAnswer, 0u);

    ASSERT_TRUE(TakeSinglePacket(PlayerOne, SMSG_CALENDAR_EVENT_STATUS, pkt));
    auto [statusInvitee, statusResponseTime] = ParseEventStatus(pkt);
    EXPECT_EQ(statusInvitee, PlayerTwo->GetGUID());
    EXPECT_EQ(statusResponseTime, expectedPackedAnswer);

    CalendarTimesPacketCapture::Sent.clear();
    sCalendarMgr->SendCalendarEvent(PlayerOne->GetGUID(), *ev, CALENDAR_SENDTYPE_GET);
    ASSERT_TRUE(TakeSinglePacket(PlayerOne, SMSG_CALENDAR_SEND_EVENT, pkt));
    ParsedSendEvent refreshed = ParseSendEvent(pkt);
    ExpectInviteResponseTime(refreshed, PlayerTwo->GetGUID(), expectedPackedAnswer);
    ExpectInviteResponseTime(refreshed, PlayerThree->GetGUID(), 0u);

    // Copying an event where the copier had no invite creates the owner invite with response time 0
    CalendarEvent* noOwnerEv = CreateDirectEvent(0, CALENDAR_FLAG_ALL_ALLOWED, future, "Copy Without Owner");

    CalendarTimesPacketCapture::Sent.clear();
    PlayerOne->GetSession()->SetCalendarEventCreationCooldown(0);
    WorldPacket copyPkt(CMSG_CALENDAR_COPY_EVENT, 20);
    copyPkt << uint64(noOwnerEv->GetEventId()) << uint64(0);
    copyPkt.AppendPackedTime(future + 86400);
    PlayerOne->GetSession()->HandleCalendarCopyEvent(copyPkt);
    TrackNewEvents();

    ASSERT_TRUE(TakeSinglePacket(PlayerOne, SMSG_CALENDAR_SEND_EVENT, pkt));
    ParsedSendEvent copied = ParseSendEvent(pkt);
    ExpectInviteResponseTime(copied, PlayerOne->GetGUID(), 0u);

    CalendarInvite* storedCopiedOwner = sCalendarMgr->GetEventInviteForPlayer(copied.EventId, PlayerOne->GetGUID());
    ASSERT_NE(storedCopiedOwner, nullptr);
    EXPECT_EQ(storedCopiedOwner->GetStatusTime(), time_t(0));

    // ByteBuffer::AppendPackedTime(0) keeps its current-time behavior for other callers
    EXPECT_NE(PackEpoch(0), 0u);
}

TEST_F(CalendarTimesTest, UnsetAndLegacyResponseTimesSendZeroInEveryPacket)
{
    time_t const now = GameTime::GetGameTime().count();
    time_t const realAnswerTime = now - 3600;
    uint32 const expectedRealPacked = PackEpoch(realAnswerTime);
    ASSERT_NE(expectedRealPacked, 0u);

    // SMSG_CALENDAR_EVENT_INVITE (guild signup) sends 0 for legacy 946684800 and 0, and keeps real times
    constexpr uint32 guildId = 610;
    PlayerTwo->SetUInt32Value(PLAYER_GUILDID, guildId);
    CalendarEvent* guildEv = CreateDirectEvent(guildId, CALENDAR_FLAG_GUILD_EVENT | CALENDAR_FLAG_ALL_ALLOWED,
        now + 86400, "Guild Run");

    std::pair<time_t, uint32> const signupCases[] =
    {
        { 946684800, 0u },
        { 0, 0u },
        { realAnswerTime, expectedRealPacked }
    };

    WorldPacket pkt;
    for (auto const& [statusTime, expectedPacked] : signupCases)
    {
        CalendarTimesPacketCapture::Sent.clear();
        CalendarInvite signup(0, guildEv->GetEventId(), PlayerTwo->GetGUID(), PlayerTwo->GetGUID(),
            statusTime, CALENDAR_STATUS_SIGNED_UP, CALENDAR_RANK_PLAYER, "");
        sCalendarMgr->SendCalendarEventInvite(signup);

        ASSERT_TRUE(TakeSinglePacket(PlayerTwo, SMSG_CALENDAR_EVENT_INVITE, pkt));
        auto [inviteType, responseTime] = ParseEventInvite(pkt);
        EXPECT_EQ(inviteType, 1u);
        EXPECT_EQ(responseTime, expectedPacked);
    }

    // SMSG_CALENDAR_EVENT_STATUS and SMSG_CALENDAR_SEND_EVENT send 0 for legacy 946684800 and 0, and keep real times
    CalendarEvent* ev = CreateDirectEvent(0, CALENDAR_FLAG_ALL_ALLOWED, now + 86400, "Plain Run");
    auto addInvite = [&](TestPlayer* invitee, time_t statusTime, CalendarInviteStatus status,
        CalendarModerationRank rank) -> CalendarInvite*
    {
        auto* inv = new CalendarInvite(sCalendarMgr->GetFreeInviteId(), ev->GetEventId(), invitee->GetGUID(),
            PlayerOne->GetGUID(), statusTime, status, rank, "");
        sCalendarMgr->AddInvite(ev, inv);
        return inv;
    };

    CalendarInvite* answered = addInvite(PlayerOne, realAnswerTime, CALENDAR_STATUS_CONFIRMED, CALENDAR_RANK_OWNER);
    CalendarInvite* legacy = addInvite(PlayerTwo, 946684800, CALENDAR_STATUS_INVITED, CALENDAR_RANK_PLAYER);
    CalendarInvite* zero = addInvite(PlayerThree, 0, CALENDAR_STATUS_INVITED, CALENDAR_RANK_PLAYER);

    CalendarTimesPacketCapture::Sent.clear();
    CalendarInvite const* const statusInvites[] = { legacy, zero, answered };
    for (CalendarInvite const* inv : statusInvites)
        sCalendarMgr->SendCalendarEventStatus(*ev, *inv);

    auto statusPackets = PacketsFor(PlayerOne, SMSG_CALENDAR_EVENT_STATUS);
    ASSERT_EQ(statusPackets.size(), 3u);
    EXPECT_EQ(ParseEventStatus(statusPackets[0]).second, 0u);
    EXPECT_EQ(ParseEventStatus(statusPackets[1]).second, 0u);
    EXPECT_EQ(ParseEventStatus(statusPackets[2]).second, expectedRealPacked);

    CalendarTimesPacketCapture::Sent.clear();
    sCalendarMgr->SendCalendarEvent(PlayerOne->GetGUID(), *ev, CALENDAR_SENDTYPE_GET);

    ASSERT_TRUE(TakeSinglePacket(PlayerOne, SMSG_CALENDAR_SEND_EVENT, pkt));
    ParsedSendEvent sentEvent = ParseSendEvent(pkt);
    ExpectInviteResponseTime(sentEvent, PlayerTwo->GetGUID(), 0u);
    ExpectInviteResponseTime(sentEvent, PlayerThree->GetGUID(), 0u);
    ExpectInviteResponseTime(sentEvent, PlayerOne->GetGUID(), expectedRealPacked);
}
