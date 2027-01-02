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

// Game headers first: IntegrationTestFixture.h has using namespace testing, whose Field and Optional clash with them
#include "ByteBuffer.h"
#include "CalendarMgr.h"
#include "CharacterCache.h"
#include "DatabaseEnv.h"
#include "Define.h"
#include "GameTime.h"
#include "gmock/gmock.h"
#include "gtest/gtest.h"
#include "Guild.h"
#include "GuildMgr.h"
#include "ObjectAccessor.h"
#include "ObjectGuid.h"
#include "Opcodes.h"
#include "Player.h"
#include "ScriptDefines/GuildScript.h"
#include "ScriptDefines/ServerScript.h"
#include "ScriptMgr.h"
#include "SharedDefines.h"
#include "SQLOperation.h"
#include "TestPlayer.h"
#include "UpdateFields.h"
#include "WorldConfig.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include <algorithm>
#include <cstddef>
#include <ctime>
#include <memory>
#include <string>
#include <string_view>
#include <tuple>
#include <utility>
#include <vector>

namespace
{
struct CapturedPacket
{
    WorldSession* Session;
    WorldPacket Packet;
};

struct ParsedInviteAlert
{
    uint64 EventId = 0;
    std::string Title;
    uint32 EventTime = 0;
    uint32 Flags = 0;
    uint32 Type = 0;
    int32 DungeonId = 0;
    uint64 InviteId = 0;
    uint8 Status = 0;
    uint8 Rank = 0;
    ObjectGuid Creator;
    ObjectGuid Sender;
};

struct ParsedAlertStatus
{
    uint64 EventId = 0;
    uint32 EventTime = 0;
    uint32 Flags = 0;
    uint8 Status = 0;
};

struct ParsedInviteRemoved
{
    ObjectGuid Invitee;
    uint64 EventId = 0;
    uint32 Flags = 0;
    uint8 ClearPending = 0;
};

struct ParsedSendCalendarInvite
{
    uint64 EventId = 0;
    uint64 InviteId = 0;
    uint8 Status = 0;
    uint8 Rank = 0;
    uint8 InviteType = 0;
    ObjectGuid Sender;
};

class CalendarPendingPacketCapture : public ServerScript
{
public:
    CalendarPendingPacketCapture() : ServerScript("CalendarPendingPacketCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (!Capturing)
            return;

        switch (packet.GetOpcode())
        {
            case SMSG_CALENDAR_SEND_CALENDAR:
            case SMSG_CALENDAR_SEND_EVENT:
            case SMSG_CALENDAR_EVENT_INVITE_REMOVED:
            case SMSG_CALENDAR_EVENT_INVITE_ALERT:
            case SMSG_CALENDAR_EVENT_INVITE_REMOVED_ALERT:
            case SMSG_CALENDAR_EVENT_INVITE_STATUS_ALERT:
            case SMSG_CALENDAR_CLEAR_PENDING_ACTION:
                Sent.push_back(CapturedPacket{ session, packet });
                break;
            default:
                break;
        }
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new CalendarPendingPacketCapture();
    }

    inline static CalendarPendingPacketCapture* Instance = nullptr;
    inline static bool Capturing = false;
    inline static std::vector<CapturedPacket> Sent;
};

class CalendarPendingTestGuild : public Guild
{
public:
    explicit CalendarPendingTestGuild(uint32 guildId)
    {
        m_id = guildId;
        m_name = "CalendarPendingGuild";
        m_motd = "Welcome";
        m_bankMoney = 0;
    }

    void AddRankForTest(uint8 rankId, std::string_view name, uint32 rights)
    {
        ASSERT_EQ(m_ranks.size(), rankId);
        m_ranks.emplace_back(m_id, rankId, name, rights, 0);
    }

    void AddMemberForTest(Player* player, uint8 rankId)
    {
        ObjectGuid const guid = player->GetGUID();
        auto itr = m_members.emplace(std::piecewise_construct, std::forward_as_tuple(guid.GetCounter()),
            std::forward_as_tuple(m_id, guid, rankId)).first;
        itr->second.SetStats(player);
        itr->second.UpdateLogoutTime();

        if (rankId == GR_GUILDMASTER)
            m_leaderGuid = guid;
    }
};

void DrainQueuedCharacterOperations()
{
    while (SQLOperation* op = CharacterDatabase.PopQueuedOperationForTest())
        delete op;
}

ParsedInviteAlert ParseInviteAlert(WorldPacket const& pkt)
{
    ByteBuffer copy(pkt);
    ParsedInviteAlert parsed;
    copy >> parsed.EventId;
    copy >> parsed.Title;
    copy >> parsed.EventTime;
    copy >> parsed.Flags;
    copy >> parsed.Type;
    copy >> parsed.DungeonId;
    copy >> parsed.InviteId;
    copy >> parsed.Status;
    copy >> parsed.Rank;
    copy >> parsed.Creator.ReadAsPacked();
    copy >> parsed.Sender.ReadAsPacked();
    EXPECT_EQ(copy.rpos(), copy.size());
    return parsed;
}

ParsedAlertStatus ParseAlertStatus(WorldPacket const& pkt)
{
    ByteBuffer copy(pkt);
    ParsedAlertStatus parsed;
    copy >> parsed.EventId;
    copy >> parsed.EventTime;
    copy >> parsed.Flags;
    copy >> parsed.Status;
    EXPECT_EQ(copy.rpos(), copy.size());
    return parsed;
}

ParsedInviteRemoved ParseInviteRemoved(WorldPacket const& pkt)
{
    ByteBuffer copy(pkt);
    ParsedInviteRemoved parsed;
    copy >> parsed.Invitee.ReadAsPacked();
    copy >> parsed.EventId;
    copy >> parsed.Flags;
    copy >> parsed.ClearPending;
    EXPECT_EQ(copy.rpos(), copy.size());
    return parsed;
}

uint64 ParseSendEventId(WorldPacket const& pkt)
{
    ByteBuffer copy(pkt);
    copy.read_skip<uint8>(); // sendType
    ObjectGuid creator;
    copy >> creator.ReadAsPacked();
    uint64 eventId = 0;
    copy >> eventId;
    return eventId;
}

std::vector<ParsedSendCalendarInvite> ParseSendCalendarInvites(WorldPacket const& pkt)
{
    ByteBuffer copy(pkt);
    uint32 count = 0;
    copy >> count;
    std::vector<ParsedSendCalendarInvite> invites;
    invites.reserve(count);
    for (uint32 i = 0; i < count; ++i)
    {
        ParsedSendCalendarInvite entry;
        copy >> entry.EventId;
        copy >> entry.InviteId;
        copy >> entry.Status;
        copy >> entry.Rank;
        copy >> entry.InviteType;
        copy >> entry.Sender.ReadAsPacked();
        invites.push_back(entry);
    }

    return invites;
}

class CalendarPendingInvitesTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        CalendarPendingPacketCapture::EnsureRegistered();
        ScriptRegistry<GuildScript>::InitEnabledHooksIfNeeded(GUILDHOOK_END);
        CalendarPendingPacketCapture::Sent.clear();
        CalendarPendingPacketCapture::Capturing = true;

        CharacterDatabase.InitPreparedStatementSizesForTest(MAX_CHARACTERDATABASE_STATEMENTS, 32);
        DrainQueuedCharacterOperations();

        ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_GUILD_BANK_EVENT_LOG_COUNT))
            .WillByDefault(Return(GUILD_BANKLOG_MAX_RECORDS));
        ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_GUILD_EVENT_LOG_COUNT))
            .WillByDefault(Return(GUILD_EVENTLOG_MAX_RECORDS));

        Leader = CreatePlayerInAccessor(8501, "Calpendlead");
        Officer = CreatePlayerInAccessor(8502, "Calpendoff");
        Member = CreatePlayerInAccessor(8503, "Calpendmem");
        Outsider = CreatePlayerInAccessor(8504, "Calpendout");
    }

    void TearDown() override
    {
        CalendarPendingPacketCapture::Capturing = false;
        CalendarPendingPacketCapture::Sent.clear();

        for (uint64 eventId : CreatedEvents)
            if (sCalendarMgr->GetEvent(eventId))
                sCalendarMgr->RemoveEvent(eventId, ObjectGuid::Empty);

        CreatedEvents.clear();

        for (uint32 guildId : RegisteredGuilds)
            sGuildMgr->RemoveGuild(guildId);

        RegisteredGuilds.clear();
        OwnedGuilds.clear();

        for (TestPlayer* player : AddedPlayers)
        {
            ObjectAccessor::RemoveObject<Player>(player);
            sCharacterCache->DeleteCharacterCacheEntry(player->GetGUID(), player->GetName());
        }

        AddedPlayers.clear();

        DrainQueuedCharacterOperations();
        IntegrationTestFixture::TearDown();
    }

    TestPlayer* CreatePlayerInAccessor(ObjectGuid::LowType guidLow, std::string const& name)
    {
        TestPlayer* player = CreateTestPlayer(guidLow, name);
        player->SetName(name);
        player->SetUInt32Value(UNIT_FIELD_LEVEL, 80);
        ObjectAccessor::AddObject<Player>(player);
        sCharacterCache->AddCharacterCacheEntry(player->GetGUID(), guidLow, name, GENDER_MALE, RACE_HUMAN,
            CLASS_PRIEST, 80);
        AddedPlayers.push_back(player);
        return player;
    }

    CalendarPendingTestGuild* CreateGuild(uint32 guildId, bool includeMember)
    {
        auto guild = std::make_unique<CalendarPendingTestGuild>(guildId);
        CalendarPendingTestGuild* ptr = guild.get();
        ptr->AddRankForTest(GR_GUILDMASTER, "Guild Master", GR_RIGHT_ALL);
        ptr->AddRankForTest(GR_OFFICER, "Officer", GR_RIGHT_EMPTY | GR_RIGHT_CREATE_GUILD_EVENT);
        ptr->AddRankForTest(GR_VETERAN, "Member", GR_RIGHT_EMPTY | GR_RIGHT_GCHATLISTEN);
        ptr->AddMemberForTest(Leader, GR_GUILDMASTER);
        ptr->AddMemberForTest(Officer, GR_OFFICER);
        Leader->SetInGuild(guildId);
        Leader->SetRank(GR_GUILDMASTER);
        Officer->SetInGuild(guildId);
        Officer->SetRank(GR_OFFICER);
        if (includeMember)
        {
            ptr->AddMemberForTest(Member, GR_VETERAN);
            Member->SetInGuild(guildId);
            Member->SetRank(GR_VETERAN);
        }

        sGuildMgr->AddGuild(ptr);
        RegisteredGuilds.push_back(guildId);
        OwnedGuilds.push_back(std::move(guild));
        return ptr;
    }

    CalendarEvent* CreateEvent(TestPlayer* creator, uint32 flags, uint32 guildId, std::string const& title)
    {
        uint64 eventId = sCalendarMgr->GetFreeEventId();
        time_t eventTime = GameTime::GetGameTime().count() + 86400;
        auto* ev = new CalendarEvent(eventId, creator->GetGUID(), guildId, CALENDAR_TYPE_RAID, -1, eventTime,
            flags, eventTime, title, "");
        sCalendarMgr->AddEvent(ev, CALENDAR_SENDTYPE_ADD);
        CreatedEvents.push_back(eventId);
        return ev;
    }

    CalendarInvite* AddInvite(CalendarEvent* ev, TestPlayer* invitee, TestPlayer* sender,
        CalendarInviteStatus status, CalendarModerationRank rank)
    {
        auto* invite = new CalendarInvite(sCalendarMgr->GetFreeInviteId(), ev->GetEventId(),
            invitee->GetGUID(), sender->GetGUID(), GameTime::GetGameTime().count(), status, rank, "");
        sCalendarMgr->AddInvite(ev, invite);
        return invite;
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
        for (CapturedPacket const& entry : CalendarPendingPacketCapture::Sent)
            if (entry.Session == player->GetSession() && entry.Packet.GetOpcode() == opcode)
                matches.push_back(entry.Packet);

        return matches;
    }

    std::size_t FirstPacketIndex(TestPlayer* player, uint16 opcode) const
    {
        for (std::size_t i = 0; i < CalendarPendingPacketCapture::Sent.size(); ++i)
            if (CalendarPendingPacketCapture::Sent[i].Session == player->GetSession() &&
                CalendarPendingPacketCapture::Sent[i].Packet.GetOpcode() == opcode)
                return i;

        return CalendarPendingPacketCapture::Sent.size();
    }

    TestPlayer* Leader = nullptr;
    TestPlayer* Officer = nullptr;
    TestPlayer* Member = nullptr;
    TestPlayer* Outsider = nullptr;
    std::vector<TestPlayer*> AddedPlayers;
    std::vector<uint64> CreatedEvents;
    std::vector<uint32> RegisteredGuilds;
    std::vector<std::unique_ptr<CalendarPendingTestGuild>> OwnedGuilds;
};
} // namespace

TEST_F(CalendarPendingInvitesTest, CopyGuildEventKeepsSignupAlertAndSendsRealStatus)
{
    CalendarPendingTestGuild* guild = CreateGuild(611, true);
    TestPlayer* signedUpMember = CreatePlayerInAccessor(8505, "Calpendsign");
    guild->AddMemberForTest(signedUpMember, GR_VETERAN);
    signedUpMember->SetInGuild(guild->GetId());
    signedUpMember->SetRank(GR_VETERAN);

    CalendarEvent* guildEv = CreateEvent(Leader, CALENDAR_FLAG_GUILD_EVENT, guild->GetId(), "Copy Signup Guild Raid");
    AddInvite(guildEv, Leader, Leader, CALENDAR_STATUS_CONFIRMED, CALENDAR_RANK_OWNER);
    AddInvite(guildEv, Member, Member, CALENDAR_STATUS_TENTATIVE, CALENDAR_RANK_PLAYER);
    AddInvite(guildEv, signedUpMember, signedUpMember, CALENDAR_STATUS_SIGNED_UP, CALENDAR_RANK_PLAYER);
    AddInvite(guildEv, Outsider, Leader, CALENDAR_STATUS_ACCEPTED, CALENDAR_RANK_PLAYER);

    CalendarPendingPacketCapture::Sent.clear();
    WorldPacket copyPkt(CMSG_CALENDAR_COPY_EVENT, 20);
    copyPkt << uint64(guildEv->GetEventId());
    copyPkt << uint64(0);
    copyPkt.AppendPackedTime(GameTime::GetGameTime().count() + 172800);
    Officer->GetSession()->HandleCalendarCopyEvent(copyPkt);
    TrackNewEvents();

    auto copyEvents = PacketsFor(Officer, SMSG_CALENDAR_SEND_EVENT);
    ASSERT_EQ(copyEvents.size(), 1u);
    uint64 copiedEventId = ParseSendEventId(copyEvents[0]);

    auto memberAlerts = PacketsFor(Member, SMSG_CALENDAR_EVENT_INVITE_ALERT);
    ASSERT_EQ(memberAlerts.size(), 1u);
    EXPECT_EQ(ParseInviteAlert(memberAlerts[0]).Status, CALENDAR_STATUS_SIGNED_UP);

    auto memberStatusAlerts = PacketsFor(Member, SMSG_CALENDAR_EVENT_INVITE_STATUS_ALERT);
    ASSERT_EQ(memberStatusAlerts.size(), 1u);
    ParsedAlertStatus memberStatus = ParseAlertStatus(memberStatusAlerts[0]);
    EXPECT_EQ(memberStatus.EventId, copiedEventId);
    EXPECT_EQ(memberStatus.Flags, uint32(CALENDAR_FLAG_GUILD_EVENT));
    EXPECT_EQ(memberStatus.Status, CALENDAR_STATUS_TENTATIVE);
    EXPECT_LT(FirstPacketIndex(Member, SMSG_CALENDAR_EVENT_INVITE_ALERT),
        FirstPacketIndex(Member, SMSG_CALENDAR_EVENT_INVITE_STATUS_ALERT));

    auto leaderAlerts = PacketsFor(Leader, SMSG_CALENDAR_EVENT_INVITE_ALERT);
    ASSERT_EQ(leaderAlerts.size(), 1u);
    EXPECT_EQ(ParseInviteAlert(leaderAlerts[0]).Status, CALENDAR_STATUS_SIGNED_UP);
    auto leaderStatusAlerts = PacketsFor(Leader, SMSG_CALENDAR_EVENT_INVITE_STATUS_ALERT);
    ASSERT_EQ(leaderStatusAlerts.size(), 1u);
    EXPECT_EQ(ParseAlertStatus(leaderStatusAlerts[0]).Status, CALENDAR_STATUS_CONFIRMED);

    auto officerAlerts = PacketsFor(Officer, SMSG_CALENDAR_EVENT_INVITE_ALERT);
    ASSERT_EQ(officerAlerts.size(), 1u);
    EXPECT_EQ(ParseInviteAlert(officerAlerts[0]).Status, CALENDAR_STATUS_SIGNED_UP);
    auto officerStatusAlerts = PacketsFor(Officer, SMSG_CALENDAR_EVENT_INVITE_STATUS_ALERT);
    ASSERT_EQ(officerStatusAlerts.size(), 1u);
    EXPECT_EQ(ParseAlertStatus(officerStatusAlerts[0]).Status, CALENDAR_STATUS_CONFIRMED);

    // Members already in Signed Up and non-guild invitees do not get a follow-up status alert
    auto signedAlerts = PacketsFor(signedUpMember, SMSG_CALENDAR_EVENT_INVITE_ALERT);
    ASSERT_EQ(signedAlerts.size(), 1u);
    EXPECT_EQ(ParseInviteAlert(signedAlerts[0]).Status, CALENDAR_STATUS_SIGNED_UP);
    EXPECT_TRUE(PacketsFor(signedUpMember, SMSG_CALENDAR_EVENT_INVITE_STATUS_ALERT).empty());

    auto outsiderAlerts = PacketsFor(Outsider, SMSG_CALENDAR_EVENT_INVITE_ALERT);
    ASSERT_EQ(outsiderAlerts.size(), 1u);
    EXPECT_EQ(ParseInviteAlert(outsiderAlerts[0]).Status, CALENDAR_STATUS_ACCEPTED);
    EXPECT_TRUE(PacketsFor(Outsider, SMSG_CALENDAR_EVENT_INVITE_STATUS_ALERT).empty());
}

TEST_F(CalendarPendingInvitesTest, JoiningGuildRemovesPendingGuildInvitesAndKeepsAnsweredOnes)
{
    CalendarPendingTestGuild* guild = CreateGuild(612, false);

    CalendarEvent* pendingGuildEv = CreateEvent(Leader, CALENDAR_FLAG_GUILD_EVENT, guild->GetId(),
        "Pending Guild Raid");
    AddInvite(pendingGuildEv, Leader, Leader, CALENDAR_STATUS_CONFIRMED, CALENDAR_RANK_OWNER);
    AddInvite(pendingGuildEv, Outsider, Leader, CALENDAR_STATUS_INVITED, CALENDAR_RANK_PLAYER);

    CalendarEvent* answeredGuildEv = CreateEvent(Leader, CALENDAR_FLAG_GUILD_EVENT, guild->GetId(),
        "Answered Guild Raid");
    AddInvite(answeredGuildEv, Leader, Leader, CALENDAR_STATUS_CONFIRMED, CALENDAR_RANK_OWNER);
    AddInvite(answeredGuildEv, Outsider, Leader, CALENDAR_STATUS_ACCEPTED, CALENDAR_RANK_PLAYER);

    CalendarEvent* personalEv = CreateEvent(Leader, CALENDAR_FLAG_ALL_ALLOWED, 0, "Personal Raid");
    AddInvite(personalEv, Leader, Leader, CALENDAR_STATUS_CONFIRMED, CALENDAR_RANK_OWNER);
    AddInvite(personalEv, Outsider, Leader, CALENDAR_STATUS_INVITED, CALENDAR_RANK_PLAYER);

    ASSERT_EQ(sCalendarMgr->GetPlayerNumPending(Outsider->GetGUID()), 2u);

    CalendarPendingPacketCapture::Sent.clear();
    ASSERT_TRUE(guild->AddMember(Outsider->GetGUID()));

    EXPECT_EQ(sCalendarMgr->GetEventInviteForPlayer(pendingGuildEv->GetEventId(), Outsider->GetGUID()), nullptr);
    EXPECT_NE(sCalendarMgr->GetEventInviteForPlayer(answeredGuildEv->GetEventId(), Outsider->GetGUID()), nullptr);
    EXPECT_NE(sCalendarMgr->GetEventInviteForPlayer(personalEv->GetEventId(), Outsider->GetGUID()), nullptr);
    EXPECT_EQ(sCalendarMgr->GetPlayerNumPending(Outsider->GetGUID()), 1u);

    auto removeAlerts = PacketsFor(Outsider, SMSG_CALENDAR_EVENT_INVITE_REMOVED_ALERT);
    ASSERT_EQ(removeAlerts.size(), 1u);
    ParsedAlertStatus removed = ParseAlertStatus(removeAlerts[0]);
    EXPECT_EQ(removed.EventId, pendingGuildEv->GetEventId());
    EXPECT_EQ(removed.Flags, uint32(CALENDAR_FLAG_GUILD_EVENT));
    EXPECT_EQ(removed.Status, CALENDAR_STATUS_REMOVED);
    EXPECT_TRUE(PacketsFor(Outsider, SMSG_CALENDAR_CLEAR_PENDING_ACTION).empty());

    CalendarPendingPacketCapture::Sent.clear();
    WorldPacket req(CMSG_CALENDAR_GET_CALENDAR, 0);
    Outsider->GetSession()->HandleCalendarGetCalendar(req);

    auto calendars = PacketsFor(Outsider, SMSG_CALENDAR_SEND_CALENDAR);
    ASSERT_EQ(calendars.size(), 1u);
    auto invites = ParseSendCalendarInvites(calendars[0]);
    ASSERT_EQ(invites.size(), 2u);
    for (ParsedSendCalendarInvite const& inv : invites)
        EXPECT_NE(inv.EventId, pendingGuildEv->GetEventId());
}

TEST_F(CalendarPendingInvitesTest, RemovingGuildMembersPendingInviteSendsRemoveAlert)
{
    CalendarPendingTestGuild* guild = CreateGuild(613, true);
    CalendarEvent* guildEv = CreateEvent(Leader, CALENDAR_FLAG_GUILD_EVENT, guild->GetId(), "Guild Pending Remove");
    AddInvite(guildEv, Leader, Leader, CALENDAR_STATUS_CONFIRMED, CALENDAR_RANK_OWNER);
    CalendarInvite* pendingMemberInv = AddInvite(guildEv, Member, Leader, CALENDAR_STATUS_INVITED,
        CALENDAR_RANK_PLAYER);
    CalendarInvite* officerSignup = AddInvite(guildEv, Officer, Officer, CALENDAR_STATUS_SIGNED_UP,
        CALENDAR_RANK_PLAYER);

    CalendarPendingPacketCapture::Sent.clear();
    WorldPacket removePending(CMSG_CALENDAR_EVENT_REMOVE_INVITE, 32);
    removePending << Member->GetGUID().WriteAsPacked();
    removePending << uint64(pendingMemberInv->GetInviteId());
    removePending << uint64(0);
    removePending << uint64(guildEv->GetEventId());
    Member->GetSession()->HandleCalendarEventRemoveInvite(removePending);

    auto memberAlerts = PacketsFor(Member, SMSG_CALENDAR_EVENT_INVITE_REMOVED_ALERT);
    ASSERT_EQ(memberAlerts.size(), 1u);
    ParsedAlertStatus alert = ParseAlertStatus(memberAlerts[0]);
    EXPECT_EQ(alert.EventId, guildEv->GetEventId());
    EXPECT_EQ(alert.Flags, uint32(CALENDAR_FLAG_GUILD_EVENT));
    EXPECT_EQ(alert.Status, CALENDAR_STATUS_REMOVED);

    auto memberRemovals = PacketsFor(Member, SMSG_CALENDAR_EVENT_INVITE_REMOVED);
    ASSERT_EQ(memberRemovals.size(), 1u);
    EXPECT_NE(ParseInviteRemoved(memberRemovals[0]).Flags & CALENDAR_FLAG_GUILD_EVENT, 0u);

    // Removing a normal guild sign-up still does not send a remove alert
    CalendarPendingPacketCapture::Sent.clear();
    WorldPacket removeSignup(CMSG_CALENDAR_EVENT_REMOVE_INVITE, 32);
    removeSignup << Officer->GetGUID().WriteAsPacked();
    removeSignup << uint64(officerSignup->GetInviteId());
    removeSignup << uint64(0);
    removeSignup << uint64(guildEv->GetEventId());
    Officer->GetSession()->HandleCalendarEventRemoveInvite(removeSignup);

    EXPECT_TRUE(PacketsFor(Officer, SMSG_CALENDAR_EVENT_INVITE_REMOVED_ALERT).empty());
    auto officerRemovals = PacketsFor(Officer, SMSG_CALENDAR_EVENT_INVITE_REMOVED);
    ASSERT_EQ(officerRemovals.size(), 1u);
    EXPECT_NE(ParseInviteRemoved(officerRemovals[0]).Flags & CALENDAR_FLAG_GUILD_EVENT, 0u);
}
