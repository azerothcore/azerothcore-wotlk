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
#include "CalendarMgr.h"
#include "CharacterCache.h"
#include "DatabaseEnv.h"
#include "GameTime.h"
#include "Guild.h"
#include "GuildMgr.h"
#include "ObjectAccessor.h"
#include "Opcodes.h"
#include "ScriptDefines/ServerScript.h"
#include "SocialMgr.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include <algorithm>
#include <memory>
#include <string>
#include <string_view>
#include <tuple>
#include <utility>
#include <vector>

namespace
{
struct CapturedCalendarPacket
{
    WorldSession* Session;
    WorldPacket Packet;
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

struct ParsedInvitePacket
{
    ObjectGuid Invitee;
    uint64 EventId = 0;
    uint64 InviteId = 0;
    uint8 Level = 0;
    uint8 Status = 0;
    uint8 InviteType = 0;
    uint32 ResponseTime = 0;
    uint8 ClearPending = 0;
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

struct ParsedInviteRemoved
{
    ObjectGuid Invitee;
    uint64 EventId = 0;
    uint32 Flags = 0;
    uint8 ClearPending = 0;
};

struct ParsedSendEventHeader
{
    uint8 SendType = 0;
    ObjectGuid Creator;
    uint64 EventId = 0;
    uint32 InviteCount = 0;
};

class CalendarGuildPacketCapture : public ServerScript
{
public:
    CalendarGuildPacketCapture() : ServerScript("CalendarGuildPacketCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (!Capturing)
            return;

        switch (packet.GetOpcode())
        {
            case SMSG_CALENDAR_SEND_CALENDAR:
            case SMSG_CALENDAR_SEND_EVENT:
            case SMSG_CALENDAR_EVENT_INVITE:
            case SMSG_CALENDAR_EVENT_INVITE_REMOVED:
            case SMSG_CALENDAR_EVENT_INVITE_ALERT:
            case SMSG_CALENDAR_EVENT_INVITE_REMOVED_ALERT:
            case SMSG_CALENDAR_EVENT_INVITE_STATUS_ALERT:
            case SMSG_CALENDAR_CLEAR_PENDING_ACTION:
            case SMSG_CALENDAR_COMMAND_RESULT:
                Sent.push_back(CapturedCalendarPacket{ session, packet });
                break;
            default:
                break;
        }
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new CalendarGuildPacketCapture();
    }

    inline static CalendarGuildPacketCapture* Instance = nullptr;
    inline static bool Capturing = false;
    inline static std::vector<CapturedCalendarPacket> Sent;
};

class CalendarGuildTestGuild : public Guild
{
public:
    explicit CalendarGuildTestGuild(uint32 guildId)
    {
        m_id = guildId;
        m_name = "CalendarGuildTest";
    }

    void AddRankForTest(uint8 rankId, std::string_view name, uint32 rights)
    {
        ASSERT_EQ(m_ranks.size(), rankId);
        m_ranks.emplace_back(m_id, rankId, name, rights, 0);
    }

    void AddMemberForTest(ObjectGuid guid, uint8 rankId)
    {
        m_members.emplace(std::piecewise_construct, std::forward_as_tuple(guid.GetCounter()),
            std::forward_as_tuple(m_id, guid, rankId));
        if (rankId == GR_GUILDMASTER)
            m_leaderGuid = guid;
    }
};

uint32 DrainQueuedCharacterOperations()
{
    uint32 count = 0;
    while (SQLOperation* op = CharacterDatabase.PopQueuedOperationForTest())
    {
        delete op;
        ++count;
    }

    return count;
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

ParsedInvitePacket ParseInvitePacket(WorldPacket const& pkt)
{
    ByteBuffer copy(pkt);
    ParsedInvitePacket parsed;
    copy >> parsed.Invitee.ReadAsPacked();
    copy >> parsed.EventId;
    copy >> parsed.InviteId;
    copy >> parsed.Level;
    copy >> parsed.Status;
    copy >> parsed.InviteType;
    if (parsed.InviteType == 1)
        copy >> parsed.ResponseTime;

    copy >> parsed.ClearPending;
    EXPECT_EQ(copy.rpos(), copy.size());
    return parsed;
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

ParsedSendEventHeader ParseSendEventHeader(WorldPacket const& pkt)
{
    ByteBuffer copy(pkt);
    ParsedSendEventHeader header;
    std::string title;
    std::string description;
    copy >> header.SendType;
    copy >> header.Creator.ReadAsPacked();
    copy >> header.EventId;
    copy >> title;
    copy >> description;
    copy.read_skip<uint8>();  // type
    copy.read_skip<uint8>();  // repeatable
    copy.read_skip<uint32>(); // maxInvites
    copy.read_skip<int32>();  // dungeonId
    copy.read_skip<uint32>(); // flags
    copy.read_skip<uint32>(); // eventTime
    copy.read_skip<uint32>(); // timeZoneTime
    copy.read_skip<uint32>(); // guildId
    copy >> header.InviteCount;
    return header;
}

uint32 ParseCommandResult(WorldPacket const& pkt)
{
    ByteBuffer copy(pkt);
    copy.read_skip<uint32>();
    copy.read_skip<uint8>();
    std::string param;
    copy >> param;
    uint32 err = 0;
    copy >> err;
    EXPECT_EQ(copy.rpos(), copy.size());
    return err;
}

class CalendarGuildEventsTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        CalendarGuildPacketCapture::EnsureRegistered();
        CalendarGuildPacketCapture::Sent.clear();
        CalendarGuildPacketCapture::Capturing = true;

        CharacterDatabase.InitPreparedStatementSizesForTest(MAX_CHARACTERDATABASE_STATEMENTS, 32);
        DrainQueuedCharacterOperations();

        Leader = CreatePlayerInAccessor(8301, "Calleader");
        Officer = CreatePlayerInAccessor(8302, "Calofficer");
        Member = CreatePlayerInAccessor(8303, "Calmember");
        Outsider = CreatePlayerInAccessor(8304, "Caloutsider");
    }

    void TearDown() override
    {
        CalendarGuildPacketCapture::Capturing = false;
        CalendarGuildPacketCapture::Sent.clear();

        for (uint64 eventId : CreatedEvents)
            if (sCalendarMgr->GetEvent(eventId))
                sCalendarMgr->RemoveEvent(eventId, ObjectGuid::Empty);
        CreatedEvents.clear();

        for (uint32 guildId : RegisteredGuilds)
            sGuildMgr->RemoveGuild(guildId);
        RegisteredGuilds.clear();
        OwnedGuilds.clear();

        for (TestPlayer* player : AddedPlayers)
            ObjectAccessor::RemoveObject<Player>(player);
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
        AddedPlayers.push_back(player);
        return player;
    }

    CalendarGuildTestGuild* CreateStandardGuild(uint32 guildId)
    {
        auto guild = std::make_unique<CalendarGuildTestGuild>(guildId);
        CalendarGuildTestGuild* ptr = guild.get();
        ptr->AddRankForTest(GR_GUILDMASTER, "Guild Master", GR_RIGHT_ALL);
        ptr->AddRankForTest(GR_OFFICER, "Officer", GR_RIGHT_EMPTY | GR_RIGHT_CREATE_GUILD_EVENT);
        ptr->AddRankForTest(GR_VETERAN, "Member", GR_RIGHT_EMPTY | GR_RIGHT_GCHATLISTEN);
        ptr->AddMemberForTest(Leader->GetGUID(), GR_GUILDMASTER);
        ptr->AddMemberForTest(Officer->GetGUID(), GR_OFFICER);
        ptr->AddMemberForTest(Member->GetGUID(), GR_VETERAN);
        sGuildMgr->AddGuild(ptr);
        RegisteredGuilds.push_back(guildId);
        OwnedGuilds.push_back(std::move(guild));

        Leader->SetUInt32Value(PLAYER_GUILDID, guildId);
        Officer->SetUInt32Value(PLAYER_GUILDID, guildId);
        Member->SetUInt32Value(PLAYER_GUILDID, guildId);
        return ptr;
    }

    CalendarEvent* CreateEvent(TestPlayer* creator, uint32 flags, uint32 guildId, std::string const& title)
    {
        uint64 eventId = sCalendarMgr->GetFreeEventId();
        time_t eventTime = GameTime::GetGameTime().count() + 86400;
        auto* ev = new CalendarEvent(eventId, creator->GetGUID(), guildId, CALENDAR_TYPE_RAID, -1, eventTime,
            flags, eventTime, title, "Description");
        sCalendarMgr->AddEvent(ev, CALENDAR_SENDTYPE_ADD);
        CreatedEvents.push_back(eventId);
        return ev;
    }

    CalendarInvite* AddInvite(CalendarEvent* ev, TestPlayer* invitee, TestPlayer* sender,
        CalendarInviteStatus status, CalendarModerationRank rank, time_t statusTime = 946684800)
    {
        auto* invite = new CalendarInvite(sCalendarMgr->GetFreeInviteId(), ev->GetEventId(),
            invitee->GetGUID(), sender->GetGUID(), statusTime, status, rank, "");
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

    std::vector<WorldPacket> PacketsFor(TestPlayer* player, uint16 opcode)
    {
        std::vector<WorldPacket> matches;
        for (CapturedCalendarPacket const& entry : CalendarGuildPacketCapture::Sent)
            if (entry.Session == player->GetSession() && entry.Packet.GetOpcode() == opcode)
                matches.push_back(entry.Packet);

        return matches;
    }

    TestPlayer* Leader = nullptr;
    TestPlayer* Officer = nullptr;
    TestPlayer* Member = nullptr;
    TestPlayer* Outsider = nullptr;
    std::vector<TestPlayer*> AddedPlayers;
    std::vector<uint64> CreatedEvents;
    std::vector<uint32> RegisteredGuilds;
    std::vector<std::unique_ptr<CalendarGuildTestGuild>> OwnedGuilds;
};
} // namespace

TEST_F(CalendarGuildEventsTest, SendCalendarUsesRealInviteSenderAndGuildSignupFlag)
{
    CalendarGuildTestGuild* guild = CreateStandardGuild(601);

    CalendarEvent* priv = CreateEvent(Leader, CALENDAR_FLAG_ALL_ALLOWED, 0, "Private Raid");
    AddInvite(priv, Leader, Leader, CALENDAR_STATUS_CONFIRMED, CALENDAR_RANK_OWNER);
    AddInvite(priv, Officer, Leader, CALENDAR_STATUS_ACCEPTED, CALENDAR_RANK_MODERATOR);
    AddInvite(priv, Outsider, Officer, CALENDAR_STATUS_INVITED, CALENDAR_RANK_PLAYER);

    CalendarEvent* guildEv = CreateEvent(Leader, CALENDAR_FLAG_GUILD_EVENT, guild->GetId(), "Guild Raid");
    AddInvite(guildEv, Leader, Leader, CALENDAR_STATUS_CONFIRMED, CALENDAR_RANK_OWNER);
    AddInvite(guildEv, Outsider, Officer, CALENDAR_STATUS_INVITED, CALENDAR_RANK_PLAYER);

    CalendarGuildPacketCapture::Sent.clear();
    WorldPacket req(CMSG_CALENDAR_GET_CALENDAR, 0);
    Outsider->GetSession()->HandleCalendarGetCalendar(req);

    auto sent = PacketsFor(Outsider, SMSG_CALENDAR_SEND_CALENDAR);
    ASSERT_EQ(sent.size(), 1u);
    auto invites = ParseSendCalendarInvites(sent[0]);
    ASSERT_EQ(invites.size(), 2u);

    bool checkedPriv = false;
    bool checkedGuild = false;
    for (ParsedSendCalendarInvite const& inv : invites)
    {
        if (inv.EventId == priv->GetEventId())
        {
            EXPECT_EQ(inv.InviteType, 0u);
            EXPECT_EQ(inv.Sender, Officer->GetGUID());
            checkedPriv = true;
        }
        else if (inv.EventId == guildEv->GetEventId())
        {
            EXPECT_EQ(inv.InviteType, 0u);
            EXPECT_EQ(inv.Sender, Officer->GetGUID());
            checkedGuild = true;
        }
    }

    EXPECT_TRUE(checkedPriv);
    EXPECT_TRUE(checkedGuild);
}

TEST_F(CalendarGuildEventsTest, PendingCountExcludesIgnoredSenders)
{
    PlayerSocial* social = sSocialMgr->LoadFromDB(nullptr, Outsider->GetGUID());
    Outsider->SetSocialForTest(social);
    social->SetSocialEntryForTest(Leader->GetGUID(), SOCIAL_FLAG_IGNORED, "");

    CalendarEvent* ignoredEv = CreateEvent(Leader, CALENDAR_FLAG_ALL_ALLOWED, 0, "From Ignored");
    AddInvite(ignoredEv, Outsider, Leader, CALENDAR_STATUS_INVITED, CALENDAR_RANK_PLAYER);

    EXPECT_EQ(sCalendarMgr->GetPlayerNumPending(Outsider->GetGUID()), 0u);

    CalendarEvent* openEv = CreateEvent(Officer, CALENDAR_FLAG_ALL_ALLOWED, 0, "From Allowed");
    AddInvite(openEv, Outsider, Officer, CALENDAR_STATUS_INVITED, CALENDAR_RANK_PLAYER);

    EXPECT_EQ(sCalendarMgr->GetPlayerNumPending(Outsider->GetGUID()), 1u);
}

TEST_F(CalendarGuildEventsTest, GuildSignupOnlySetsSignupTypeForSigner)
{
    CalendarGuildTestGuild* guild = CreateStandardGuild(602);
    CalendarEvent* guildEv = CreateEvent(Leader, CALENDAR_FLAG_GUILD_EVENT, guild->GetId(), "Guild Signup");
    AddInvite(guildEv, Leader, Leader, CALENDAR_STATUS_CONFIRMED, CALENDAR_RANK_OWNER);

    CalendarGuildPacketCapture::Sent.clear();
    WorldPacket signupPkt(CMSG_CALENDAR_EVENT_SIGNUP, 9);
    signupPkt << uint64(guildEv->GetEventId());
    signupPkt << uint8(0);
    Officer->GetSession()->HandleCalendarEventSignup(signupPkt);

    auto officerInvites = PacketsFor(Officer, SMSG_CALENDAR_EVENT_INVITE);
    ASSERT_EQ(officerInvites.size(), 1u);
    ParsedInvitePacket signerPkt = ParseInvitePacket(officerInvites[0]);
    EXPECT_EQ(signerPkt.Invitee, Officer->GetGUID());
    EXPECT_EQ(signerPkt.InviteType, 1u);
    EXPECT_EQ(signerPkt.Status, CALENDAR_STATUS_SIGNED_UP);

    auto memberInvites = PacketsFor(Member, SMSG_CALENDAR_EVENT_INVITE);
    ASSERT_EQ(memberInvites.size(), 1u);
    ParsedInvitePacket bystanderPkt = ParseInvitePacket(memberInvites[0]);
    EXPECT_EQ(bystanderPkt.Invitee, Officer->GetGUID());
    EXPECT_EQ(bystanderPkt.InviteType, 0u);
    EXPECT_EQ(bystanderPkt.ClearPending, 0u);
}

TEST_F(CalendarGuildEventsTest, GuildEventCreationAlertMarksOtherMembersNotSignedUp)
{
    CreateStandardGuild(603);
    CalendarGuildPacketCapture::Sent.clear();

    WorldPacket pkt(CMSG_CALENDAR_ADD_EVENT, 96);
    pkt << std::string("New Guild Raid");
    pkt << std::string("Bring flasks");
    pkt << uint8(CALENDAR_TYPE_RAID);
    pkt << uint8(CALENDAR_REPEAT_NEVER);
    pkt << uint32(CALENDAR_MAX_INVITES);
    pkt << int32(-1);
    time_t future = GameTime::GetGameTime().count() + 86400;
    pkt.AppendPackedTime(future);
    pkt.AppendPackedTime(future);
    pkt << uint32(CALENDAR_FLAG_GUILD_EVENT);
    pkt << uint32(1);
    pkt << Leader->GetGUID().WriteAsPacked();
    pkt << uint8(CALENDAR_STATUS_CONFIRMED);
    pkt << uint8(CALENDAR_RANK_OWNER);

    Leader->GetSession()->HandleCalendarAddEvent(pkt);
    TrackNewEvents();

    auto leaderAlerts = PacketsFor(Leader, SMSG_CALENDAR_EVENT_INVITE_ALERT);
    ASSERT_EQ(leaderAlerts.size(), 1u);
    ParsedInviteAlert leaderAlert = ParseInviteAlert(leaderAlerts[0]);
    EXPECT_NE(leaderAlert.InviteId, 0u);
    EXPECT_EQ(leaderAlert.Status, CALENDAR_STATUS_SIGNED_UP);
    EXPECT_EQ(leaderAlert.Rank, CALENDAR_RANK_OWNER);
    EXPECT_EQ(PacketsFor(Leader, SMSG_CALENDAR_EVENT_INVITE_STATUS_ALERT).size(), 1u);

    auto memberAlerts = PacketsFor(Member, SMSG_CALENDAR_EVENT_INVITE_ALERT);
    ASSERT_EQ(memberAlerts.size(), 1u);
    ParsedInviteAlert memberAlert = ParseInviteAlert(memberAlerts[0]);
    EXPECT_EQ(memberAlert.InviteId, 0u);
    EXPECT_EQ(memberAlert.Status, CALENDAR_STATUS_NOT_SIGNED_UP);
    EXPECT_EQ(memberAlert.Rank, CALENDAR_RANK_PLAYER);
}

TEST_F(CalendarGuildEventsTest, GuildEventInviteRemovalClearsOnlyRemovedMemberAndAlertsOutsider)
{
    CalendarGuildTestGuild* guild = CreateStandardGuild(604);
    CalendarEvent* guildEv = CreateEvent(Leader, CALENDAR_FLAG_GUILD_EVENT, guild->GetId(), "Guild Removal");
    AddInvite(guildEv, Leader, Leader, CALENDAR_STATUS_CONFIRMED, CALENDAR_RANK_OWNER);
    CalendarInvite* officerInv = AddInvite(guildEv, Officer, Officer, CALENDAR_STATUS_SIGNED_UP,
        CALENDAR_RANK_PLAYER, GameTime::GetGameTime().count());
    AddInvite(guildEv, Member, Member, CALENDAR_STATUS_SIGNED_UP,
        CALENDAR_RANK_PLAYER, GameTime::GetGameTime().count());

    // Inviting a non-guild player to a guild event sends them a live invite alert
    CalendarGuildPacketCapture::Sent.clear();
    WorldPacket inviteOutsider(CMSG_CALENDAR_EVENT_INVITE, 48);
    inviteOutsider << uint64(guildEv->GetEventId());
    inviteOutsider << uint64(0);
    inviteOutsider << std::string("Caloutsider");
    inviteOutsider << uint8(0);
    inviteOutsider << uint8(1);
    Leader->GetSession()->HandleCalendarEventInvite(inviteOutsider);

    auto outsiderAlerts = PacketsFor(Outsider, SMSG_CALENDAR_EVENT_INVITE_ALERT);
    ASSERT_EQ(outsiderAlerts.size(), 1u);
    ParsedInviteAlert outsiderAlert = ParseInviteAlert(outsiderAlerts[0]);
    EXPECT_EQ(outsiderAlert.EventId, guildEv->GetEventId());
    EXPECT_EQ(outsiderAlert.Status, CALENDAR_STATUS_INVITED);

    CalendarInvite* outsiderInv = sCalendarMgr->GetEventInviteForPlayer(guildEv->GetEventId(), Outsider->GetGUID());
    ASSERT_NE(outsiderInv, nullptr);

    // When a guild member cancels their signup, only they receive the guild-event flag
    CalendarGuildPacketCapture::Sent.clear();
    WorldPacket cancelSelf(CMSG_CALENDAR_EVENT_REMOVE_INVITE, 32);
    cancelSelf << Officer->GetGUID().WriteAsPacked();
    cancelSelf << uint64(officerInv->GetInviteId());
    cancelSelf << uint64(0);
    cancelSelf << uint64(guildEv->GetEventId());
    Officer->GetSession()->HandleCalendarEventRemoveInvite(cancelSelf);

    auto officerRemovals = PacketsFor(Officer, SMSG_CALENDAR_EVENT_INVITE_REMOVED);
    ASSERT_EQ(officerRemovals.size(), 1u);
    ParsedInviteRemoved removedSelf = ParseInviteRemoved(officerRemovals[0]);
    EXPECT_NE(removedSelf.Flags & CALENDAR_FLAG_GUILD_EVENT, 0u);

    auto memberRemovals = PacketsFor(Member, SMSG_CALENDAR_EVENT_INVITE_REMOVED);
    ASSERT_EQ(memberRemovals.size(), 1u);
    ParsedInviteRemoved removedBystander = ParseInviteRemoved(memberRemovals[0]);
    EXPECT_EQ(removedBystander.Flags & CALENDAR_FLAG_GUILD_EVENT, 0u);

    // Removing a non-guild invitee from a guild event sends them SMSG_CALENDAR_EVENT_INVITE_REMOVED_ALERT
    CalendarGuildPacketCapture::Sent.clear();
    WorldPacket removeOutsider(CMSG_CALENDAR_EVENT_REMOVE_INVITE, 32);
    removeOutsider << Outsider->GetGUID().WriteAsPacked();
    removeOutsider << uint64(outsiderInv->GetInviteId());
    removeOutsider << uint64(0);
    removeOutsider << uint64(guildEv->GetEventId());
    Leader->GetSession()->HandleCalendarEventRemoveInvite(removeOutsider);

    auto outsiderRemoveAlerts = PacketsFor(Outsider, SMSG_CALENDAR_EVENT_INVITE_REMOVED_ALERT);
    EXPECT_EQ(outsiderRemoveAlerts.size(), 1u);

    auto memberRemovals2 = PacketsFor(Member, SMSG_CALENDAR_EVENT_INVITE_REMOVED);
    ASSERT_EQ(memberRemovals2.size(), 1u);
    EXPECT_EQ(ParseInviteRemoved(memberRemovals2[0]).Flags & CALENDAR_FLAG_GUILD_EVENT, 0u);
}

TEST_F(CalendarGuildEventsTest, CopyEventSendsCopyToCopierAfterInvitesAndAllowsModerators)
{
    time_t memberStatusTime = GameTime::GetGameTime().count() - 1800;
    CalendarEvent* priv = CreateEvent(Leader, CALENDAR_FLAG_ALL_ALLOWED, 0, "Weekly Run");
    AddInvite(priv, Leader, Leader, CALENDAR_STATUS_CONFIRMED, CALENDAR_RANK_OWNER);
    AddInvite(priv, Officer, Leader, CALENDAR_STATUS_ACCEPTED, CALENDAR_RANK_MODERATOR,
        GameTime::GetGameTime().count() - 3600);
    AddInvite(priv, Member, Leader, CALENDAR_STATUS_DECLINED, CALENDAR_RANK_PLAYER, memberStatusTime);

    CalendarGuildPacketCapture::Sent.clear();
    WorldPacket copyPkt(CMSG_CALENDAR_COPY_EVENT, 20);
    copyPkt << uint64(priv->GetEventId());
    copyPkt << uint64(0);
    copyPkt.AppendPackedTime(GameTime::GetGameTime().count() + 172800);
    Officer->GetSession()->HandleCalendarCopyEvent(copyPkt);
    TrackNewEvents();

    EXPECT_TRUE(PacketsFor(Officer, SMSG_CALENDAR_COMMAND_RESULT).empty());
    EXPECT_TRUE(PacketsFor(Leader, SMSG_CALENDAR_SEND_EVENT).empty());

    auto officerEvents = PacketsFor(Officer, SMSG_CALENDAR_SEND_EVENT);
    ASSERT_EQ(officerEvents.size(), 1u);
    ParsedSendEventHeader header = ParseSendEventHeader(officerEvents[0]);
    EXPECT_EQ(header.SendType, CALENDAR_SENDTYPE_COPY);
    EXPECT_EQ(header.Creator, Officer->GetGUID());
    EXPECT_EQ(header.InviteCount, 3u);

    CalendarInvite* copiedOwner = sCalendarMgr->GetEventInviteForPlayer(header.EventId, Officer->GetGUID());
    ASSERT_NE(copiedOwner, nullptr);
    EXPECT_EQ(copiedOwner->GetStatus(), CALENDAR_STATUS_CONFIRMED);
    EXPECT_EQ(copiedOwner->GetRank(), CALENDAR_RANK_OWNER);

    CalendarInvite* copiedOldCreator = sCalendarMgr->GetEventInviteForPlayer(header.EventId, Leader->GetGUID());
    ASSERT_NE(copiedOldCreator, nullptr);
    EXPECT_EQ(copiedOldCreator->GetRank(), CALENDAR_RANK_PLAYER);
    EXPECT_EQ(copiedOldCreator->GetSenderGUID(), Officer->GetGUID());

    CalendarInvite* copiedMember = sCalendarMgr->GetEventInviteForPlayer(header.EventId, Member->GetGUID());
    ASSERT_NE(copiedMember, nullptr);
    EXPECT_EQ(copiedMember->GetStatus(), CALENDAR_STATUS_DECLINED);
    EXPECT_EQ(copiedMember->GetStatusTime(), memberStatusTime);
    EXPECT_EQ(copiedMember->GetSenderGUID(), Officer->GetGUID());
}

TEST_F(CalendarGuildEventsTest, CopyGuildAnnouncementAndGuildEventAlertGuildAndReplyToCopier)
{
    CalendarGuildTestGuild* guild = CreateStandardGuild(605);
    TestPlayer* unsignedMember = CreatePlayerInAccessor(8305, "Calunsigned");
    guild->AddMemberForTest(unsignedMember->GetGUID(), GR_VETERAN);
    unsignedMember->SetUInt32Value(PLAYER_GUILDID, guild->GetId());

    CalendarEvent* ann = CreateEvent(Leader, CALENDAR_FLAG_WITHOUT_INVITES, guild->GetId(), "Guild Notice");

    CalendarGuildPacketCapture::Sent.clear();
    WorldPacket copyAnn(CMSG_CALENDAR_COPY_EVENT, 20);
    copyAnn << uint64(ann->GetEventId());
    copyAnn << uint64(0);
    copyAnn.AppendPackedTime(GameTime::GetGameTime().count() + 172800);
    Officer->GetSession()->HandleCalendarCopyEvent(copyAnn);
    TrackNewEvents();

    auto officerAnnEvents = PacketsFor(Officer, SMSG_CALENDAR_SEND_EVENT);
    ASSERT_EQ(officerAnnEvents.size(), 1u);
    ParsedSendEventHeader annHeader = ParseSendEventHeader(officerAnnEvents[0]);
    EXPECT_EQ(annHeader.SendType, CALENDAR_SENDTYPE_COPY);
    EXPECT_EQ(annHeader.Creator, Officer->GetGUID());
    EXPECT_TRUE(PacketsFor(Leader, SMSG_CALENDAR_SEND_EVENT).empty());

    auto memberAnnAlerts = PacketsFor(Member, SMSG_CALENDAR_EVENT_INVITE_ALERT);
    ASSERT_EQ(memberAnnAlerts.size(), 1u);
    EXPECT_EQ(ParseInviteAlert(memberAnnAlerts[0]).EventId, annHeader.EventId);

    // Officer who did not sign up for the original guild event copies it
    Officer->GetSession()->SetCalendarEventCreationCooldown(0);
    CalendarEvent* guildEv = CreateEvent(Leader, CALENDAR_FLAG_GUILD_EVENT, guild->GetId(), "Guild Boss");
    AddInvite(guildEv, Leader, Leader, CALENDAR_STATUS_CONFIRMED, CALENDAR_RANK_OWNER);
    AddInvite(guildEv, Member, Member, CALENDAR_STATUS_SIGNED_UP, CALENDAR_RANK_PLAYER);
    AddInvite(guildEv, Outsider, Leader, CALENDAR_STATUS_ACCEPTED, CALENDAR_RANK_PLAYER);

    CalendarGuildPacketCapture::Sent.clear();
    WorldPacket copyGuild(CMSG_CALENDAR_COPY_EVENT, 20);
    copyGuild << uint64(guildEv->GetEventId());
    copyGuild << uint64(0);
    copyGuild.AppendPackedTime(GameTime::GetGameTime().count() + 259200);
    Officer->GetSession()->HandleCalendarCopyEvent(copyGuild);
    TrackNewEvents();

    auto officerGuildEvents = PacketsFor(Officer, SMSG_CALENDAR_SEND_EVENT);
    ASSERT_EQ(officerGuildEvents.size(), 1u);
    ParsedSendEventHeader guildHeader = ParseSendEventHeader(officerGuildEvents[0]);
    EXPECT_EQ(guildHeader.SendType, CALENDAR_SENDTYPE_COPY);
    EXPECT_EQ(guildHeader.Creator, Officer->GetGUID());
    EXPECT_EQ(guildHeader.InviteCount, 4u);

    CalendarInvite* copiedOwner = sCalendarMgr->GetEventInviteForPlayer(guildHeader.EventId, Officer->GetGUID());
    ASSERT_NE(copiedOwner, nullptr);
    EXPECT_EQ(copiedOwner->GetStatus(), CALENDAR_STATUS_CONFIRMED);
    EXPECT_EQ(copiedOwner->GetRank(), CALENDAR_RANK_OWNER);

    CalendarInvite* copiedOldCreator = sCalendarMgr->GetEventInviteForPlayer(guildHeader.EventId, Leader->GetGUID());
    ASSERT_NE(copiedOldCreator, nullptr);
    EXPECT_EQ(copiedOldCreator->GetRank(), CALENDAR_RANK_PLAYER);

    CalendarInvite* copiedMember = sCalendarMgr->GetEventInviteForPlayer(guildHeader.EventId, Member->GetGUID());
    ASSERT_NE(copiedMember, nullptr);
    EXPECT_EQ(copiedMember->GetStatus(), CALENDAR_STATUS_SIGNED_UP);
    EXPECT_EQ(copiedMember->GetSenderGUID(), Member->GetGUID());

    // Signed-up guild members receive their own copied invite; unsigned guild members receive Not Signed Up
    auto memberGuildAlerts = PacketsFor(Member, SMSG_CALENDAR_EVENT_INVITE_ALERT);
    ASSERT_EQ(memberGuildAlerts.size(), 1u);
    ParsedInviteAlert memberAlert = ParseInviteAlert(memberGuildAlerts[0]);
    EXPECT_EQ(memberAlert.InviteId, copiedMember->GetInviteId());
    EXPECT_EQ(memberAlert.Status, CALENDAR_STATUS_SIGNED_UP);
    EXPECT_EQ(memberAlert.Rank, CALENDAR_RANK_PLAYER);
    EXPECT_EQ(memberAlert.Sender, Officer->GetGUID());

    auto leaderGuildAlerts = PacketsFor(Leader, SMSG_CALENDAR_EVENT_INVITE_ALERT);
    ASSERT_EQ(leaderGuildAlerts.size(), 1u);
    ParsedInviteAlert leaderAlert = ParseInviteAlert(leaderGuildAlerts[0]);
    EXPECT_EQ(leaderAlert.InviteId, copiedOldCreator->GetInviteId());
    EXPECT_EQ(leaderAlert.Status, CALENDAR_STATUS_SIGNED_UP);
    EXPECT_EQ(leaderAlert.Rank, CALENDAR_RANK_PLAYER);
    EXPECT_EQ(leaderAlert.Sender, Officer->GetGUID());
    EXPECT_EQ(PacketsFor(Leader, SMSG_CALENDAR_EVENT_INVITE_STATUS_ALERT).size(), 1u);

    auto unsignedAlerts = PacketsFor(unsignedMember, SMSG_CALENDAR_EVENT_INVITE_ALERT);
    ASSERT_EQ(unsignedAlerts.size(), 1u);
    ParsedInviteAlert unsignedAlert = ParseInviteAlert(unsignedAlerts[0]);
    EXPECT_EQ(unsignedAlert.InviteId, 0u);
    EXPECT_EQ(unsignedAlert.Status, CALENDAR_STATUS_NOT_SIGNED_UP);
    EXPECT_EQ(unsignedAlert.Rank, CALENDAR_RANK_PLAYER);

    auto outsiderGuildAlerts = PacketsFor(Outsider, SMSG_CALENDAR_EVENT_INVITE_ALERT);
    ASSERT_EQ(outsiderGuildAlerts.size(), 1u);
    ParsedInviteAlert outsiderAlert = ParseInviteAlert(outsiderGuildAlerts[0]);
    EXPECT_EQ(outsiderAlert.Status, CALENDAR_STATUS_ACCEPTED);
    EXPECT_EQ(outsiderAlert.Sender, Officer->GetGUID());
}

TEST_F(CalendarGuildEventsTest, GuildEventWithMissingGuildDoesNotTreatUnguildedPlayerAsMember)
{
    TestPlayer* unguildedGuest = CreatePlayerInAccessor(8306, "Calnoguild");
    CalendarEvent* orphanGuildEv = CreateEvent(Outsider, CALENDAR_FLAG_GUILD_EVENT, 0, "Orphan Guild Event");
    AddInvite(orphanGuildEv, Outsider, Outsider, CALENDAR_STATUS_CONFIRMED, CALENDAR_RANK_OWNER);

    CalendarGuildPacketCapture::Sent.clear();
    CalendarInvite* guestInv = AddInvite(orphanGuildEv, unguildedGuest, Outsider, CALENDAR_STATUS_INVITED,
        CALENDAR_RANK_PLAYER);

    auto guestAddAlerts = PacketsFor(unguildedGuest, SMSG_CALENDAR_EVENT_INVITE_ALERT);
    ASSERT_EQ(guestAddAlerts.size(), 1u);
    EXPECT_EQ(ParseInviteAlert(guestAddAlerts[0]).EventId, orphanGuildEv->GetEventId());

    CalendarGuildPacketCapture::Sent.clear();
    sCalendarMgr->RemoveInvite(guestInv->GetInviteId(), orphanGuildEv->GetEventId(), Outsider->GetGUID());

    EXPECT_EQ(PacketsFor(unguildedGuest, SMSG_CALENDAR_EVENT_INVITE_REMOVED_ALERT).size(), 1u);
    auto guestRemovals = PacketsFor(unguildedGuest, SMSG_CALENDAR_EVENT_INVITE_REMOVED);
    ASSERT_EQ(guestRemovals.size(), 1u);
    EXPECT_EQ(ParseInviteRemoved(guestRemovals[0]).Flags & CALENDAR_FLAG_GUILD_EVENT, 0u);
}

TEST_F(CalendarGuildEventsTest, RefusedGuildMasterLeaveKeepsGuildCalendarEventsAndSignups)
{
    CalendarGuildTestGuild* guild = CreateStandardGuild(606);
    CalendarEvent* guildEv = CreateEvent(Leader, CALENDAR_FLAG_GUILD_EVENT, guild->GetId(), "GM Raid");
    CalendarInvite* leaderInv = AddInvite(guildEv, Leader, Leader, CALENDAR_STATUS_CONFIRMED, CALENDAR_RANK_OWNER);
    CalendarEvent* guildAnn = CreateEvent(Leader, CALENDAR_FLAG_WITHOUT_INVITES, guild->GetId(), "GM Notice");

    uint64 guildEvId = guildEv->GetEventId();
    uint64 leaderInvId = leaderInv->GetInviteId();
    uint64 guildAnnId = guildAnn->GetEventId();

    guild->HandleLeaveMember(Leader->GetSession());

    EXPECT_NE(sCalendarMgr->GetEvent(guildEvId), nullptr);
    EXPECT_NE(sCalendarMgr->GetEvent(guildAnnId), nullptr);
    EXPECT_NE(sCalendarMgr->GetEventInvite(guildEvId, leaderInvId), nullptr);
}

TEST_F(CalendarGuildEventsTest, SendEventInviteDoesNotMarkFormerGuildMemberAsSignup)
{
    CalendarGuildTestGuild* guild = CreateStandardGuild(607);
    CalendarEvent* guildEv = CreateEvent(Leader, CALENDAR_FLAG_GUILD_EVENT, guild->GetId(), "Former Member Signup");
    AddInvite(guildEv, Leader, Leader, CALENDAR_STATUS_CONFIRMED, CALENDAR_RANK_OWNER);
    CalendarInvite* memberInv = AddInvite(guildEv, Member, Member, CALENDAR_STATUS_SIGNED_UP,
        CALENDAR_RANK_PLAYER, GameTime::GetGameTime().count());

    Member->SetUInt32Value(PLAYER_GUILDID, 0);

    CalendarGuildPacketCapture::Sent.clear();
    sCalendarMgr->SendCalendarEventInvite(*memberInv);

    auto memberInvites = PacketsFor(Member, SMSG_CALENDAR_EVENT_INVITE);
    ASSERT_EQ(memberInvites.size(), 1u);
    ParsedInvitePacket pkt = ParseInvitePacket(memberInvites[0]);
    EXPECT_EQ(pkt.Invitee, Member->GetGUID());
    EXPECT_EQ(pkt.InviteType, 0u);
    EXPECT_EQ(pkt.ClearPending, 1u);

    // In a copy of the event the player is invited by the one who copies it
    Officer->GetSession()->SetCalendarEventCreationCooldown(0);
    WorldPacket copy(CMSG_CALENDAR_COPY_EVENT, 20);
    copy << uint64(guildEv->GetEventId());
    copy << uint64(0);
    copy.AppendPackedTime(GameTime::GetGameTime().count() + 172800);
    Officer->GetSession()->HandleCalendarCopyEvent(copy);
    TrackNewEvents();

    auto copies = PacketsFor(Officer, SMSG_CALENDAR_SEND_EVENT);
    ASSERT_EQ(copies.size(), 1u);
    CalendarInvite* copiedInvite = sCalendarMgr->GetEventInviteForPlayer(ParseSendEventHeader(copies[0]).EventId,
        Member->GetGUID());
    ASSERT_NE(copiedInvite, nullptr);
    EXPECT_EQ(copiedInvite->GetSenderGUID(), Officer->GetGUID());
}

TEST_F(CalendarGuildEventsTest, CopyFullGuildEventRefusesOfficerWithoutInviteBeforeCooldown)
{
    CalendarGuildTestGuild* guild = CreateStandardGuild(608);
    CalendarEvent* fullEv = CreateEvent(Leader, CALENDAR_FLAG_GUILD_EVENT, guild->GetId(), "Full Guild Raid");
    AddInvite(fullEv, Leader, Leader, CALENDAR_STATUS_CONFIRMED, CALENDAR_RANK_OWNER);
    for (uint32 i = 1; i < CALENDAR_MAX_INVITES; ++i)
    {
        ObjectGuid guestGuid = ObjectGuid::Create<HighGuid::Player>(8400 + i);
        auto* invite = new CalendarInvite(sCalendarMgr->GetFreeInviteId(), fullEv->GetEventId(),
            guestGuid, Leader->GetGUID(), 946684800, CALENDAR_STATUS_INVITED, CALENDAR_RANK_PLAYER, "");
        sCalendarMgr->AddInvite(fullEv, invite);
    }

    Officer->GetSession()->SetCalendarEventCreationCooldown(0);
    std::size_t eventCountBefore = sCalendarMgr->GetEvents().size();
    CalendarGuildPacketCapture::Sent.clear();

    WorldPacket copyFull(CMSG_CALENDAR_COPY_EVENT, 20);
    copyFull << uint64(fullEv->GetEventId());
    copyFull << uint64(0);
    copyFull.AppendPackedTime(GameTime::GetGameTime().count() + 172800);
    Officer->GetSession()->HandleCalendarCopyEvent(copyFull);
    TrackNewEvents();

    EXPECT_TRUE(PacketsFor(Officer, SMSG_CALENDAR_SEND_EVENT).empty());
    auto results = PacketsFor(Officer, SMSG_CALENDAR_COMMAND_RESULT);
    ASSERT_EQ(results.size(), 1u);
    EXPECT_EQ(ParseCommandResult(results[0]), uint32(CALENDAR_ERROR_INVITES_EXCEEDED));
    EXPECT_EQ(sCalendarMgr->GetEvents().size(), eventCountBefore);
    EXPECT_EQ(Officer->GetSession()->GetCalendarEventCreationCooldown(), 0);

    // An officer who already has an invite on a full event can still copy it without exceeding the cap
    CalendarEvent* fullWithOfficer = CreateEvent(Leader, CALENDAR_FLAG_GUILD_EVENT, guild->GetId(),
        "Full With Officer");
    AddInvite(fullWithOfficer, Leader, Leader, CALENDAR_STATUS_CONFIRMED, CALENDAR_RANK_OWNER);
    AddInvite(fullWithOfficer, Officer, Officer, CALENDAR_STATUS_SIGNED_UP, CALENDAR_RANK_PLAYER);
    for (uint32 i = 2; i < CALENDAR_MAX_INVITES; ++i)
    {
        ObjectGuid guestGuid = ObjectGuid::Create<HighGuid::Player>(8500 + i);
        auto* invite = new CalendarInvite(sCalendarMgr->GetFreeInviteId(), fullWithOfficer->GetEventId(),
            guestGuid, Leader->GetGUID(), 946684800, CALENDAR_STATUS_INVITED, CALENDAR_RANK_PLAYER, "");
        sCalendarMgr->AddInvite(fullWithOfficer, invite);
    }

    CalendarGuildPacketCapture::Sent.clear();
    WorldPacket copyAllowed(CMSG_CALENDAR_COPY_EVENT, 20);
    copyAllowed << uint64(fullWithOfficer->GetEventId());
    copyAllowed << uint64(0);
    copyAllowed.AppendPackedTime(GameTime::GetGameTime().count() + 259200);
    Officer->GetSession()->HandleCalendarCopyEvent(copyAllowed);
    TrackNewEvents();

    EXPECT_TRUE(PacketsFor(Officer, SMSG_CALENDAR_COMMAND_RESULT).empty());
    auto sent = PacketsFor(Officer, SMSG_CALENDAR_SEND_EVENT);
    ASSERT_EQ(sent.size(), 1u);
    EXPECT_EQ(ParseSendEventHeader(sent[0]).InviteCount, uint32(CALENDAR_MAX_INVITES));
}

TEST_F(CalendarGuildEventsTest, CopyEventPersistsEventAndInvitesInSingleTransaction)
{
    CalendarGuildTestGuild* guild = CreateStandardGuild(609);
    CalendarEvent* guildEv = CreateEvent(Leader, CALENDAR_FLAG_GUILD_EVENT, guild->GetId(), "Single Tx Copy");
    AddInvite(guildEv, Leader, Leader, CALENDAR_STATUS_CONFIRMED, CALENDAR_RANK_OWNER);

    // Exactly one old invite still writes two invites plus the event in one transaction
    Officer->GetSession()->SetCalendarEventCreationCooldown(0);
    DrainQueuedCharacterOperations();

    WorldPacket copyOne(CMSG_CALENDAR_COPY_EVENT, 20);
    copyOne << uint64(guildEv->GetEventId());
    copyOne << uint64(0);
    copyOne.AppendPackedTime(GameTime::GetGameTime().count() + 172800);
    Officer->GetSession()->HandleCalendarCopyEvent(copyOne);
    TrackNewEvents();

    EXPECT_EQ(DrainQueuedCharacterOperations(), 1u);

    // Multiple old invites also write all invites and the event in one transaction
    AddInvite(guildEv, Member, Member, CALENDAR_STATUS_SIGNED_UP, CALENDAR_RANK_PLAYER);
    Officer->GetSession()->SetCalendarEventCreationCooldown(0);
    DrainQueuedCharacterOperations();

    WorldPacket copyMany(CMSG_CALENDAR_COPY_EVENT, 20);
    copyMany << uint64(guildEv->GetEventId());
    copyMany << uint64(0);
    copyMany.AppendPackedTime(GameTime::GetGameTime().count() + 259200);
    Officer->GetSession()->HandleCalendarCopyEvent(copyMany);
    TrackNewEvents();

    EXPECT_EQ(DrainQueuedCharacterOperations(), 1u);
}
