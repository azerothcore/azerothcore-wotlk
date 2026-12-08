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

#include "CalendarMgr.h"
#include "DatabaseEnv.h"
#include "GameTime.h"
#include "Guild.h"
#include "GuildMgr.h"
#include "IntegrationTestFixture.h"
#include "ObjectAccessor.h"
#include "Opcodes.h"
#include "ScriptDefines/ServerScript.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include <memory>
#include <string_view>
#include <vector>

namespace
{
class CalendarPacketCapture : public ServerScript
{
public:
    CalendarPacketCapture() : ServerScript("CalendarPacketCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (!Capturing || session != TargetSession)
            return;

        if (packet.GetOpcode() != SMSG_CALENDAR_COMMAND_RESULT)
            return;

        // Wire layout: u32(0) + u8(0) + cstring(param) + u32(err)
        if (packet.size() < 9)
            return;

        ByteBuffer copy(packet);
        copy.read_skip<uint32>();
        copy.read_skip<uint8>();
        std::string param;
        copy >> param;
        uint32 err = 0;
        copy >> err;
        Errors.push_back(CalendarError(err));
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new CalendarPacketCapture();
    }

    inline static CalendarPacketCapture* Instance = nullptr;
    inline static WorldSession* TargetSession = nullptr;
    inline static bool Capturing = false;
    inline static std::vector<CalendarError> Errors;
};

class CalendarTestGuild : public Guild
{
public:
    explicit CalendarTestGuild(uint32 guildId)
    {
        m_id = guildId;
        m_name = "CalendarTestGuild";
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
    }
};

void DrainQueuedCharacterOperations()
{
    while (SQLOperation* op = CharacterDatabase.PopQueuedOperationForTest())
        delete op;
}

class CalendarPermissionsTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        CalendarPacketCapture::EnsureRegistered();
        CalendarPacketCapture::Errors.clear();
        CalendarPacketCapture::TargetSession = nullptr;
        CalendarPacketCapture::Capturing = true;

        CharacterDatabase.InitPreparedStatementSizesForTest(MAX_CHARACTERDATABASE_STATEMENTS, 32);
        DrainQueuedCharacterOperations();

        Creator = CreatePlayerInAccessor(8101, "CalCreator");
        MemberB = CreatePlayerInAccessor(8102, "CalMemberB");
        MemberC = CreatePlayerInAccessor(8103, "CalMemberC");
        Outsider = CreatePlayerInAccessor(8104, "CalOutsider");
    }

    void TearDown() override
    {
        CalendarPacketCapture::Capturing = false;
        CalendarPacketCapture::TargetSession = nullptr;
        CalendarPacketCapture::Errors.clear();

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
        ObjectAccessor::AddObject<Player>(player);
        AddedPlayers.push_back(player);
        return player;
    }

    void CaptureFor(TestPlayer* player)
    {
        CalendarPacketCapture::Errors.clear();
        CalendarPacketCapture::TargetSession = player->GetSession();
    }

    CalendarTestGuild* CreateGuild(uint32 guildId)
    {
        auto guild = std::make_unique<CalendarTestGuild>(guildId);
        CalendarTestGuild* ptr = guild.get();
        sGuildMgr->AddGuild(ptr);
        RegisteredGuilds.push_back(guildId);
        OwnedGuilds.push_back(std::move(guild));
        return ptr;
    }

    CalendarEvent* CreateEvent(TestPlayer* creator, uint32 flags = CALENDAR_FLAG_ALL_ALLOWED, uint32 guildId = 0,
        std::string const& title = "Raid Night")
    {
        uint64 eventId = sCalendarMgr->GetFreeEventId();
        time_t eventTime = GameTime::GetGameTime().count() + 86400;
        auto* ev = new CalendarEvent(eventId, creator->GetGUID(), guildId, CALENDAR_TYPE_RAID, -1, eventTime,
            flags, eventTime, title, "Initial description");
        sCalendarMgr->AddEvent(ev, CALENDAR_SENDTYPE_ADD);
        CreatedEvents.push_back(eventId);
        return ev;
    }

    CalendarInvite* AddInvite(CalendarEvent* ev, TestPlayer* invitee, TestPlayer* sender,
        CalendarInviteStatus status = CALENDAR_STATUS_INVITED,
        CalendarModerationRank rank = CALENDAR_RANK_PLAYER)
    {
        auto* invite = new CalendarInvite(sCalendarMgr->GetFreeInviteId(), ev->GetEventId(),
            invitee->GetGUID(), sender->GetGUID(), GameTime::GetGameTime().count(), status, rank, "");
        sCalendarMgr->AddInvite(ev, invite);
        return invite;
    }

    WorldPacket BuildRemoveEventPacket(uint64 eventId, uint64 moderatorInviteId = 0, uint32 flags = 0)
    {
        WorldPacket pkt(CMSG_CALENDAR_REMOVE_EVENT, 8 + 8 + 4);
        pkt << uint64(eventId);
        pkt << uint64(moderatorInviteId);
        pkt << uint32(flags);
        return pkt;
    }

    WorldPacket BuildUpdateEventPacket(uint64 eventId, std::string const& title,
        uint32 flags = CALENDAR_FLAG_ALL_ALLOWED)
    {
        WorldPacket pkt(CMSG_CALENDAR_UPDATE_EVENT, 64);
        pkt << uint64(eventId);
        pkt << uint64(0);
        pkt << title;
        pkt << std::string("Updated description");
        pkt << uint8(CALENDAR_TYPE_RAID);
        pkt << uint8(CALENDAR_REPEAT_NEVER);
        pkt << uint32(CALENDAR_MAX_INVITES);
        pkt << int32(-1);
        time_t future = GameTime::GetGameTime().count() + 172800;
        pkt.AppendPackedTime(future);
        pkt.AppendPackedTime(future);
        pkt << uint32(flags);
        return pkt;
    }

    WorldPacket BuildEventStatusPacket(ObjectGuid invitee, uint64 eventId, uint64 inviteId,
        uint32 status, uint64 moderatorInviteId = 0)
    {
        WorldPacket pkt(CMSG_CALENDAR_EVENT_STATUS, 36);
        pkt << invitee.WriteAsPacked();
        pkt << uint64(eventId);
        pkt << uint64(inviteId);
        pkt << uint64(moderatorInviteId);
        pkt << uint32(status);
        return pkt;
    }

    WorldPacket BuildModeratorStatusPacket(ObjectGuid invitee, uint64 eventId, uint64 inviteId,
        uint32 rank, uint64 moderatorInviteId = 0)
    {
        WorldPacket pkt(CMSG_CALENDAR_EVENT_MODERATOR_STATUS, 36);
        pkt << invitee.WriteAsPacked();
        pkt << uint64(eventId);
        pkt << uint64(inviteId);
        pkt << uint64(moderatorInviteId);
        pkt << uint32(rank);
        return pkt;
    }

    WorldPacket BuildRemoveInvitePacket(ObjectGuid packetInvitee, uint64 inviteId, uint64 eventId,
        uint64 moderatorInviteId = 0)
    {
        WorldPacket pkt(CMSG_CALENDAR_EVENT_REMOVE_INVITE, 32);
        pkt << packetInvitee.WriteAsPacked();
        pkt << uint64(inviteId);
        pkt << uint64(moderatorInviteId);
        pkt << uint64(eventId);
        return pkt;
    }

    WorldPacket BuildRsvpPacket(uint64 eventId, uint64 inviteId, uint32 status)
    {
        WorldPacket pkt(CMSG_CALENDAR_EVENT_RSVP, 20);
        pkt << uint64(eventId);
        pkt << uint64(inviteId);
        pkt << uint32(status);
        return pkt;
    }

    TestPlayer* Creator = nullptr;
    TestPlayer* MemberB = nullptr;
    TestPlayer* MemberC = nullptr;
    TestPlayer* Outsider = nullptr;
    std::vector<TestPlayer*> AddedPlayers;
    std::vector<uint64> CreatedEvents;
    std::vector<uint32> RegisteredGuilds;
    std::vector<std::unique_ptr<CalendarTestGuild>> OwnedGuilds;
};
} // namespace

TEST_F(CalendarPermissionsTest, UnrelatedPlayerCannotRemovePrivateEvent)
{
    CalendarEvent* ev = CreateEvent(Creator);
    AddInvite(ev, Creator, Creator, CALENDAR_STATUS_CONFIRMED, CALENDAR_RANK_OWNER);
    AddInvite(ev, MemberC, Creator, CALENDAR_STATUS_INVITED, CALENDAR_RANK_PLAYER);

    CaptureFor(Outsider);
    WorldPacket pkt = BuildRemoveEventPacket(ev->GetEventId());
    Outsider->GetSession()->HandleCalendarRemoveEvent(pkt);

    EXPECT_NE(sCalendarMgr->GetEvent(ev->GetEventId()), nullptr);
    EXPECT_EQ(CalendarPacketCapture::Errors, (std::vector<CalendarError>{ CALENDAR_ERROR_PERMISSIONS }));
}

TEST_F(CalendarPermissionsTest, RegularInviteeCannotRemovePrivateEvent)
{
    CalendarEvent* ev = CreateEvent(Creator);
    AddInvite(ev, Creator, Creator, CALENDAR_STATUS_CONFIRMED, CALENDAR_RANK_OWNER);
    AddInvite(ev, MemberB, Creator, CALENDAR_STATUS_ACCEPTED, CALENDAR_RANK_PLAYER);

    CaptureFor(MemberB);
    WorldPacket pkt = BuildRemoveEventPacket(ev->GetEventId());
    MemberB->GetSession()->HandleCalendarRemoveEvent(pkt);

    EXPECT_NE(sCalendarMgr->GetEvent(ev->GetEventId()), nullptr);
    EXPECT_EQ(CalendarPacketCapture::Errors, (std::vector<CalendarError>{ CALENDAR_ERROR_PERMISSIONS }));
}

TEST_F(CalendarPermissionsTest, CreatorAndModeratorCanRemovePrivateEvent)
{
    CalendarEvent* ev1 = CreateEvent(Creator);
    AddInvite(ev1, Creator, Creator, CALENDAR_STATUS_CONFIRMED, CALENDAR_RANK_OWNER);
    uint64 ev1Id = ev1->GetEventId();

    CaptureFor(Creator);
    WorldPacket pkt1 = BuildRemoveEventPacket(ev1Id);
    Creator->GetSession()->HandleCalendarRemoveEvent(pkt1);
    EXPECT_EQ(sCalendarMgr->GetEvent(ev1Id), nullptr);
    EXPECT_TRUE(CalendarPacketCapture::Errors.empty());

    CalendarEvent* ev2 = CreateEvent(Creator);
    AddInvite(ev2, Creator, Creator, CALENDAR_STATUS_CONFIRMED, CALENDAR_RANK_OWNER);
    AddInvite(ev2, MemberB, Creator, CALENDAR_STATUS_CONFIRMED, CALENDAR_RANK_MODERATOR);
    uint64 ev2Id = ev2->GetEventId();

    CaptureFor(MemberB);
    WorldPacket pkt2 = BuildRemoveEventPacket(ev2Id);
    MemberB->GetSession()->HandleCalendarRemoveEvent(pkt2);
    EXPECT_EQ(sCalendarMgr->GetEvent(ev2Id), nullptr);
    EXPECT_TRUE(CalendarPacketCapture::Errors.empty());
}

TEST_F(CalendarPermissionsTest, GuildEventRemovalRequiresGuildEventRight)
{
    CalendarTestGuild* guild = CreateGuild(501);
    guild->AddRankForTest(GR_GUILDMASTER, "Guild Master", GR_RIGHT_EMPTY);
    guild->AddRankForTest(GR_OFFICER, "Event Officer", GR_RIGHT_EMPTY | GR_RIGHT_CREATE_GUILD_EVENT);
    guild->AddRankForTest(GR_VETERAN, "Member", GR_RIGHT_EMPTY | GR_RIGHT_GCHATLISTEN);
    guild->AddMemberForTest(Creator->GetGUID(), GR_GUILDMASTER);
    guild->AddMemberForTest(MemberB->GetGUID(), GR_OFFICER);
    guild->AddMemberForTest(MemberC->GetGUID(), GR_VETERAN);

    Creator->SetUInt32Value(PLAYER_GUILDID, guild->GetId());
    MemberB->SetUInt32Value(PLAYER_GUILDID, guild->GetId());
    MemberC->SetUInt32Value(PLAYER_GUILDID, guild->GetId());

    CalendarTestGuild* otherGuild = CreateGuild(502);
    otherGuild->AddRankForTest(GR_GUILDMASTER, "Other GM", GR_RIGHT_ALL);
    otherGuild->AddMemberForTest(Outsider->GetGUID(), GR_GUILDMASTER);
    Outsider->SetUInt32Value(PLAYER_GUILDID, otherGuild->GetId());

    CalendarEvent* ev = CreateEvent(Creator, CALENDAR_FLAG_GUILD_EVENT, guild->GetId(), "Guild Raid");
    uint64 evId = ev->GetEventId();

    // Guild member without GR_RIGHT_CREATE_GUILD_EVENT is refused
    CaptureFor(MemberC);
    WorldPacket pktMember = BuildRemoveEventPacket(evId);
    MemberC->GetSession()->HandleCalendarRemoveEvent(pktMember);
    EXPECT_NE(sCalendarMgr->GetEvent(evId), nullptr);
    EXPECT_EQ(CalendarPacketCapture::Errors, (std::vector<CalendarError>{ CALENDAR_ERROR_PERMISSIONS }));

    // Officer from another guild is refused
    CaptureFor(Outsider);
    WorldPacket pktOther = BuildRemoveEventPacket(evId);
    Outsider->GetSession()->HandleCalendarRemoveEvent(pktOther);
    EXPECT_NE(sCalendarMgr->GetEvent(evId), nullptr);
    EXPECT_EQ(CalendarPacketCapture::Errors, (std::vector<CalendarError>{ CALENDAR_ERROR_PERMISSIONS }));

    // Officer in the event's guild with GR_RIGHT_CREATE_GUILD_EVENT succeeds
    CaptureFor(MemberB);
    WorldPacket pktOfficer = BuildRemoveEventPacket(evId);
    MemberB->GetSession()->HandleCalendarRemoveEvent(pktOfficer);
    EXPECT_EQ(sCalendarMgr->GetEvent(evId), nullptr);
    EXPECT_TRUE(CalendarPacketCapture::Errors.empty());

    // Guild announcement follows the same right check
    CalendarEvent* ann = CreateEvent(MemberB, CALENDAR_FLAG_WITHOUT_INVITES, guild->GetId(), "Guild News");
    uint64 annId = ann->GetEventId();

    CaptureFor(MemberC);
    WorldPacket pktAnnMember = BuildRemoveEventPacket(annId);
    MemberC->GetSession()->HandleCalendarRemoveEvent(pktAnnMember);
    EXPECT_NE(sCalendarMgr->GetEvent(annId), nullptr);
    EXPECT_EQ(CalendarPacketCapture::Errors, (std::vector<CalendarError>{ CALENDAR_ERROR_PERMISSIONS }));

    // Guild master succeeds even if rank rights mask omits GR_RIGHT_CREATE_GUILD_EVENT
    CaptureFor(Creator);
    WorldPacket pktAnnGm = BuildRemoveEventPacket(annId);
    Creator->GetSession()->HandleCalendarRemoveEvent(pktAnnGm);
    EXPECT_EQ(sCalendarMgr->GetEvent(annId), nullptr);
    EXPECT_TRUE(CalendarPacketCapture::Errors.empty());
}

TEST_F(CalendarPermissionsTest, UpdateEventChecksPermissions)
{
    CalendarEvent* ev = CreateEvent(Creator, CALENDAR_FLAG_ALL_ALLOWED, 0, "Original Title");
    AddInvite(ev, Creator, Creator, CALENDAR_STATUS_CONFIRMED, CALENDAR_RANK_OWNER);
    AddInvite(ev, MemberB, Creator, CALENDAR_STATUS_ACCEPTED, CALENDAR_RANK_PLAYER);
    AddInvite(ev, MemberC, Creator, CALENDAR_STATUS_CONFIRMED, CALENDAR_RANK_MODERATOR);

    CaptureFor(MemberB);
    WorldPacket pktDenied = BuildUpdateEventPacket(ev->GetEventId(), "Hijacked Title");
    MemberB->GetSession()->HandleCalendarUpdateEvent(pktDenied);
    EXPECT_EQ(ev->GetTitle(), "Original Title");
    EXPECT_EQ(CalendarPacketCapture::Errors, (std::vector<CalendarError>{ CALENDAR_ERROR_PERMISSIONS }));

    CaptureFor(MemberC);
    WorldPacket pktMod = BuildUpdateEventPacket(ev->GetEventId(), "Moderator Title");
    MemberC->GetSession()->HandleCalendarUpdateEvent(pktMod);
    EXPECT_EQ(ev->GetTitle(), "Moderator Title");
    EXPECT_TRUE(CalendarPacketCapture::Errors.empty());
}

TEST_F(CalendarPermissionsTest, EventStatusChecksPermissionsEventAndWidth)
{
    CalendarEvent* ev1 = CreateEvent(Creator, CALENDAR_FLAG_ALL_ALLOWED, 0, "Event 1");
    AddInvite(ev1, Creator, Creator, CALENDAR_STATUS_CONFIRMED, CALENDAR_RANK_OWNER);
    CalendarInvite* invB = AddInvite(ev1, MemberB, Creator, CALENDAR_STATUS_INVITED, CALENDAR_RANK_PLAYER);

    CalendarEvent* ev2 = CreateEvent(MemberC, CALENDAR_FLAG_ALL_ALLOWED, 0, "Event 2");
    CalendarInvite* invOtherEvent = AddInvite(ev2, MemberC, MemberC, CALENDAR_STATUS_INVITED, CALENDAR_RANK_OWNER);

    // Regular invitee cannot change invite status
    CaptureFor(MemberB);
    WorldPacket pktDenied = BuildEventStatusPacket(MemberB->GetGUID(), ev1->GetEventId(), invB->GetInviteId(),
        CALENDAR_STATUS_CONFIRMED);
    MemberB->GetSession()->HandleCalendarEventStatus(pktDenied);
    EXPECT_EQ(invB->GetStatus(), CALENDAR_STATUS_INVITED);
    EXPECT_EQ(CalendarPacketCapture::Errors, (std::vector<CalendarError>{ CALENDAR_ERROR_PERMISSIONS }));

    // Creator cannot modify an invite belonging to another event
    CaptureFor(Creator);
    WorldPacket pktCross = BuildEventStatusPacket(MemberC->GetGUID(), ev1->GetEventId(), invOtherEvent->GetInviteId(),
        CALENDAR_STATUS_CONFIRMED);
    Creator->GetSession()->HandleCalendarEventStatus(pktCross);
    EXPECT_EQ(invOtherEvent->GetStatus(), CALENDAR_STATUS_INVITED);
    EXPECT_EQ(CalendarPacketCapture::Errors, (std::vector<CalendarError>{ CALENDAR_ERROR_NO_INVITE }));

    // Out-of-range u32 value whose low byte matches a valid status (0x103) must be rejected and fully read
    CaptureFor(Creator);
    WorldPacket pktWide = BuildEventStatusPacket(MemberB->GetGUID(), ev1->GetEventId(), invB->GetInviteId(), 0x103);
    Creator->GetSession()->HandleCalendarEventStatus(pktWide);
    EXPECT_EQ(pktWide.rpos(), pktWide.size());
    EXPECT_EQ(invB->GetStatus(), CALENDAR_STATUS_INVITED);
    EXPECT_EQ(CalendarPacketCapture::Errors, (std::vector<CalendarError>{ CALENDAR_ERROR_INTERNAL }));

    // Valid status from creator succeeds and consumes all 4 bytes
    CaptureFor(Creator);
    WorldPacket pktValid = BuildEventStatusPacket(MemberB->GetGUID(), ev1->GetEventId(), invB->GetInviteId(),
        CALENDAR_STATUS_CONFIRMED);
    Creator->GetSession()->HandleCalendarEventStatus(pktValid);
    EXPECT_EQ(pktValid.rpos(), pktValid.size());
    EXPECT_EQ(invB->GetStatus(), CALENDAR_STATUS_CONFIRMED);
    EXPECT_TRUE(CalendarPacketCapture::Errors.empty());
}

TEST_F(CalendarPermissionsTest, ModeratorStatusChecksPermissionsRankAndWidth)
{
    CalendarEvent* ev1 = CreateEvent(Creator, CALENDAR_FLAG_ALL_ALLOWED, 0, "Event 1");
    CalendarInvite* invCreator = AddInvite(ev1, Creator, Creator, CALENDAR_STATUS_CONFIRMED, CALENDAR_RANK_OWNER);
    CalendarInvite* invB = AddInvite(ev1, MemberB, Creator, CALENDAR_STATUS_ACCEPTED, CALENDAR_RANK_PLAYER);
    AddInvite(ev1, MemberC, Creator, CALENDAR_STATUS_CONFIRMED, CALENDAR_RANK_MODERATOR);

    CalendarEvent* ev2 = CreateEvent(Outsider, CALENDAR_FLAG_ALL_ALLOWED, 0, "Event 2");
    CalendarInvite* invOtherEvent = AddInvite(ev2, MemberB, Outsider, CALENDAR_STATUS_INVITED, CALENDAR_RANK_PLAYER);

    // Regular invitee cannot promote self to owner or moderator
    CaptureFor(MemberB);
    WorldPacket pktSelfOwner = BuildModeratorStatusPacket(MemberB->GetGUID(), ev1->GetEventId(), invB->GetInviteId(),
        CALENDAR_RANK_OWNER);
    MemberB->GetSession()->HandleCalendarEventModeratorStatus(pktSelfOwner);
    EXPECT_EQ(pktSelfOwner.rpos(), pktSelfOwner.size());
    EXPECT_EQ(invB->GetRank(), CALENDAR_RANK_PLAYER);
    EXPECT_EQ(CalendarPacketCapture::Errors, (std::vector<CalendarError>{ CALENDAR_ERROR_PERMISSIONS }));

    // Moderator cannot demote creator/owner invite
    CaptureFor(MemberC);
    WorldPacket pktDemoteCreator = BuildModeratorStatusPacket(Creator->GetGUID(), ev1->GetEventId(),
        invCreator->GetInviteId(), CALENDAR_RANK_PLAYER);
    MemberC->GetSession()->HandleCalendarEventModeratorStatus(pktDemoteCreator);
    EXPECT_EQ(invCreator->GetRank(), CALENDAR_RANK_OWNER);
    EXPECT_EQ(CalendarPacketCapture::Errors, (std::vector<CalendarError>{ CALENDAR_ERROR_PERMISSIONS }));

    // Creator cannot assign CALENDAR_RANK_OWNER via moderator status
    CaptureFor(Creator);
    WorldPacket pktSetOwner = BuildModeratorStatusPacket(MemberB->GetGUID(), ev1->GetEventId(), invB->GetInviteId(),
        CALENDAR_RANK_OWNER);
    Creator->GetSession()->HandleCalendarEventModeratorStatus(pktSetOwner);
    EXPECT_EQ(invB->GetRank(), CALENDAR_RANK_PLAYER);
    EXPECT_EQ(CalendarPacketCapture::Errors, (std::vector<CalendarError>{ CALENDAR_ERROR_PERMISSIONS }));

    // Out-of-range u32 rank whose low byte is 1 (0x101) must be rejected and fully read
    CaptureFor(Creator);
    WorldPacket pktWideRank = BuildModeratorStatusPacket(MemberB->GetGUID(), ev1->GetEventId(), invB->GetInviteId(),
        0x101);
    Creator->GetSession()->HandleCalendarEventModeratorStatus(pktWideRank);
    EXPECT_EQ(pktWideRank.rpos(), pktWideRank.size());
    EXPECT_EQ(invB->GetRank(), CALENDAR_RANK_PLAYER);
    EXPECT_EQ(CalendarPacketCapture::Errors, (std::vector<CalendarError>{ CALENDAR_ERROR_INTERNAL }));

    // Cross-event invite id rejected
    CaptureFor(Creator);
    WorldPacket pktCross = BuildModeratorStatusPacket(MemberB->GetGUID(), ev1->GetEventId(),
        invOtherEvent->GetInviteId(), CALENDAR_RANK_MODERATOR);
    Creator->GetSession()->HandleCalendarEventModeratorStatus(pktCross);
    EXPECT_EQ(invOtherEvent->GetRank(), CALENDAR_RANK_PLAYER);
    EXPECT_EQ(CalendarPacketCapture::Errors, (std::vector<CalendarError>{ CALENDAR_ERROR_NO_INVITE }));

    // Creator can promote regular invitee to moderator and demote back to player
    CaptureFor(Creator);
    WorldPacket pktPromote = BuildModeratorStatusPacket(MemberB->GetGUID(), ev1->GetEventId(), invB->GetInviteId(),
        CALENDAR_RANK_MODERATOR);
    Creator->GetSession()->HandleCalendarEventModeratorStatus(pktPromote);
    EXPECT_EQ(pktPromote.rpos(), pktPromote.size());
    EXPECT_EQ(invB->GetRank(), CALENDAR_RANK_MODERATOR);
    EXPECT_TRUE(CalendarPacketCapture::Errors.empty());

    CaptureFor(Creator);
    WorldPacket pktDemote = BuildModeratorStatusPacket(MemberB->GetGUID(), ev1->GetEventId(), invB->GetInviteId(),
        CALENDAR_RANK_PLAYER);
    Creator->GetSession()->HandleCalendarEventModeratorStatus(pktDemote);
    EXPECT_EQ(invB->GetRank(), CALENDAR_RANK_PLAYER);
    EXPECT_TRUE(CalendarPacketCapture::Errors.empty());
}

TEST_F(CalendarPermissionsTest, RemoveInviteChecksStoredInviteeAndPermissions)
{
    CalendarEvent* ev = CreateEvent(Creator);
    CalendarInvite* invCreator = AddInvite(ev, Creator, Creator, CALENDAR_STATUS_CONFIRMED, CALENDAR_RANK_OWNER);
    CalendarInvite* invB = AddInvite(ev, MemberB, Creator, CALENDAR_STATUS_INVITED, CALENDAR_RANK_PLAYER);
    CalendarInvite* invC = AddInvite(ev, MemberC, Creator, CALENDAR_STATUS_INVITED, CALENDAR_RANK_PLAYER);

    uint64 creatorInvId = invCreator->GetInviteId();
    uint64 bInvId = invB->GetInviteId();
    uint64 cInvId = invC->GetInviteId();

    // Regular invitee B sending own guid in packet with C's inviteId is refused with PERMISSIONS
    CaptureFor(MemberB);
    WorldPacket pktRemoveC = BuildRemoveInvitePacket(MemberB->GetGUID(), cInvId, ev->GetEventId());
    MemberB->GetSession()->HandleCalendarEventRemoveInvite(pktRemoveC);
    EXPECT_NE(sCalendarMgr->GetInvite(cInvId), nullptr);
    EXPECT_EQ(CalendarPacketCapture::Errors, (std::vector<CalendarError>{ CALENDAR_ERROR_PERMISSIONS }));

    // Regular invitee B sending own guid in packet with creator's inviteId is refused with DELETE_CREATOR_FAILED
    CaptureFor(MemberB);
    WorldPacket pktRemoveCreator = BuildRemoveInvitePacket(MemberB->GetGUID(), creatorInvId, ev->GetEventId());
    MemberB->GetSession()->HandleCalendarEventRemoveInvite(pktRemoveCreator);
    EXPECT_NE(sCalendarMgr->GetInvite(creatorInvId), nullptr);
    EXPECT_EQ(CalendarPacketCapture::Errors, (std::vector<CalendarError>{ CALENDAR_ERROR_DELETE_CREATOR_FAILED }));

    // B can remove its own invite
    CaptureFor(MemberB);
    WorldPacket pktRemoveSelf = BuildRemoveInvitePacket(MemberB->GetGUID(), bInvId, ev->GetEventId());
    MemberB->GetSession()->HandleCalendarEventRemoveInvite(pktRemoveSelf);
    EXPECT_EQ(sCalendarMgr->GetInvite(bInvId), nullptr);
    EXPECT_TRUE(CalendarPacketCapture::Errors.empty());

    // Creator can remove C's invite
    CaptureFor(Creator);
    WorldPacket pktCreatorRemovesC = BuildRemoveInvitePacket(MemberC->GetGUID(), cInvId, ev->GetEventId());
    Creator->GetSession()->HandleCalendarEventRemoveInvite(pktCreatorRemovesC);
    EXPECT_EQ(sCalendarMgr->GetInvite(cInvId), nullptr);
    EXPECT_TRUE(CalendarPacketCapture::Errors.empty());
}

TEST_F(CalendarPermissionsTest, RsvpValidatesOwnershipEventStatusAndLock)
{
    CalendarEvent* unlocked = CreateEvent(Creator, CALENDAR_FLAG_ALL_ALLOWED, 0, "Unlocked Event");
    AddInvite(unlocked, Creator, Creator, CALENDAR_STATUS_CONFIRMED, CALENDAR_RANK_OWNER);
    CalendarInvite* invB = AddInvite(unlocked, MemberB, Creator, CALENDAR_STATUS_INVITED, CALENDAR_RANK_PLAYER);
    CalendarInvite* invC = AddInvite(unlocked, MemberC, Creator, CALENDAR_STATUS_INVITED, CALENDAR_RANK_PLAYER);

    CalendarEvent* locked = CreateEvent(Creator, CALENDAR_FLAG_ALL_ALLOWED | CALENDAR_FLAG_INVITES_LOCKED, 0,
        "Locked Event");
    CalendarInvite* invBLocked = AddInvite(locked, MemberB, Creator, CALENDAR_STATUS_INVITED, CALENDAR_RANK_PLAYER);

    // B cannot RSVP for C's invite
    CaptureFor(MemberB);
    WorldPacket pktOther = BuildRsvpPacket(unlocked->GetEventId(), invC->GetInviteId(), CALENDAR_STATUS_DECLINED);
    MemberB->GetSession()->HandleCalendarEventRsvp(pktOther);
    EXPECT_EQ(invC->GetStatus(), CALENDAR_STATUS_INVITED);
    EXPECT_EQ(CalendarPacketCapture::Errors, (std::vector<CalendarError>{ CALENDAR_ERROR_NO_INVITE }));

    // B cannot bypass lock check by passing unlocked eventId with locked event's inviteId
    CaptureFor(MemberB);
    WorldPacket pktCrossLock = BuildRsvpPacket(unlocked->GetEventId(), invBLocked->GetInviteId(),
        CALENDAR_STATUS_ACCEPTED);
    MemberB->GetSession()->HandleCalendarEventRsvp(pktCrossLock);
    EXPECT_EQ(invBLocked->GetStatus(), CALENDAR_STATUS_INVITED);
    EXPECT_EQ(CalendarPacketCapture::Errors, (std::vector<CalendarError>{ CALENDAR_ERROR_NO_INVITE }));

    // B cannot set moderator-only or out-of-range status via RSVP
    for (uint32 badStatus : { uint32(CALENDAR_STATUS_CONFIRMED), uint32(CALENDAR_STATUS_STANDBY),
        uint32(CALENDAR_STATUS_REMOVED), uint32(0x101) })
    {
        CaptureFor(MemberB);
        WorldPacket pktBad = BuildRsvpPacket(unlocked->GetEventId(), invB->GetInviteId(), badStatus);
        MemberB->GetSession()->HandleCalendarEventRsvp(pktBad);
        EXPECT_EQ(invB->GetStatus(), CALENDAR_STATUS_INVITED);
        EXPECT_EQ(CalendarPacketCapture::Errors, (std::vector<CalendarError>{ CALENDAR_ERROR_INTERNAL }));
    }

    // Locked event refuses valid RSVP
    CaptureFor(MemberB);
    WorldPacket pktLocked = BuildRsvpPacket(locked->GetEventId(), invBLocked->GetInviteId(), CALENDAR_STATUS_ACCEPTED);
    MemberB->GetSession()->HandleCalendarEventRsvp(pktLocked);
    EXPECT_EQ(invBLocked->GetStatus(), CALENDAR_STATUS_INVITED);
    EXPECT_EQ(CalendarPacketCapture::Errors, (std::vector<CalendarError>{ CALENDAR_ERROR_EVENT_LOCKED }));

    // Valid player RSVP statuses succeed on unlocked event
    for (CalendarInviteStatus goodStatus : { CALENDAR_STATUS_ACCEPTED, CALENDAR_STATUS_DECLINED,
        CALENDAR_STATUS_TENTATIVE })
    {
        CaptureFor(MemberB);
        WorldPacket pktGood = BuildRsvpPacket(unlocked->GetEventId(), invB->GetInviteId(), goodStatus);
        MemberB->GetSession()->HandleCalendarEventRsvp(pktGood);
        EXPECT_EQ(invB->GetStatus(), goodStatus);
        EXPECT_TRUE(CalendarPacketCapture::Errors.empty());
    }
}

TEST_F(CalendarPermissionsTest, CanEditEventChecksCreatorModeratorAndGuildRight)
{
    CalendarEvent* priv = CreateEvent(Creator);
    AddInvite(priv, Creator, Creator, CALENDAR_STATUS_CONFIRMED, CALENDAR_RANK_OWNER);
    AddInvite(priv, MemberB, Creator, CALENDAR_STATUS_ACCEPTED, CALENDAR_RANK_MODERATOR);
    AddInvite(priv, MemberC, Creator, CALENDAR_STATUS_ACCEPTED, CALENDAR_RANK_PLAYER);

    EXPECT_FALSE(sCalendarMgr->CanEditEvent(*priv, nullptr));
    EXPECT_TRUE(sCalendarMgr->CanEditEvent(*priv, Creator));
    EXPECT_TRUE(sCalendarMgr->CanEditEvent(*priv, MemberB));
    EXPECT_FALSE(sCalendarMgr->CanEditEvent(*priv, MemberC));
    EXPECT_FALSE(sCalendarMgr->CanEditEvent(*priv, Outsider));

    CalendarTestGuild* guild = CreateGuild(503);
    guild->AddRankForTest(GR_GUILDMASTER, "Guild Master", GR_RIGHT_EMPTY);
    guild->AddRankForTest(GR_OFFICER, "Event Officer", GR_RIGHT_EMPTY | GR_RIGHT_CREATE_GUILD_EVENT);
    guild->AddRankForTest(GR_VETERAN, "Member", GR_RIGHT_EMPTY | GR_RIGHT_GCHATLISTEN);
    guild->AddMemberForTest(Creator->GetGUID(), GR_GUILDMASTER);
    guild->AddMemberForTest(MemberB->GetGUID(), GR_OFFICER);
    guild->AddMemberForTest(MemberC->GetGUID(), GR_VETERAN);

    Creator->SetUInt32Value(PLAYER_GUILDID, guild->GetId());
    MemberB->SetUInt32Value(PLAYER_GUILDID, guild->GetId());
    MemberC->SetUInt32Value(PLAYER_GUILDID, guild->GetId());

    CalendarEvent* guildEv = CreateEvent(Creator, CALENDAR_FLAG_GUILD_EVENT, guild->GetId(), "Guild Event");
    EXPECT_TRUE(sCalendarMgr->CanEditEvent(*guildEv, Creator));
    EXPECT_TRUE(sCalendarMgr->CanEditEvent(*guildEv, MemberB));
    EXPECT_FALSE(sCalendarMgr->CanEditEvent(*guildEv, MemberC));
    EXPECT_FALSE(sCalendarMgr->CanEditEvent(*guildEv, Outsider));

    AddInvite(guildEv, MemberC, Creator, CALENDAR_STATUS_ACCEPTED, CALENDAR_RANK_MODERATOR);
    EXPECT_TRUE(sCalendarMgr->CanEditEvent(*guildEv, MemberC));

    // A kicked former guild member loses edit access even as creator or moderator
    Creator->SetUInt32Value(PLAYER_GUILDID, 0);
    MemberC->SetUInt32Value(PLAYER_GUILDID, 0);
    EXPECT_FALSE(sCalendarMgr->CanEditEvent(*guildEv, Creator));
    EXPECT_FALSE(sCalendarMgr->CanEditEvent(*guildEv, MemberC));

    // A guild announcement requires GR_RIGHT_CREATE_GUILD_EVENT (or GM), not just creator status
    Creator->SetUInt32Value(PLAYER_GUILDID, guild->GetId());
    MemberC->SetUInt32Value(PLAYER_GUILDID, guild->GetId());
    CalendarEvent* guildAnn = CreateEvent(MemberC, CALENDAR_FLAG_WITHOUT_INVITES, guild->GetId(), "Guild Ann");
    EXPECT_TRUE(sCalendarMgr->CanEditEvent(*guildAnn, Creator));
    EXPECT_TRUE(sCalendarMgr->CanEditEvent(*guildAnn, MemberB));
    EXPECT_FALSE(sCalendarMgr->CanEditEvent(*guildAnn, MemberC));

    // A kicked former member cannot edit a guild announcement either
    MemberB->SetUInt32Value(PLAYER_GUILDID, 0);
    EXPECT_FALSE(sCalendarMgr->CanEditEvent(*guildAnn, MemberB));
}
