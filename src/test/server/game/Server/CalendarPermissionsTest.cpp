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

#include "ArenaTeam.h"
#include "ArenaTeamMgr.h"
#include "CalendarMgr.h"
#include "CalendarPackets.h"
#include "CharacterCache.h"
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
#include <algorithm>
#include <map>
#include <memory>
#include <string>
#include <string_view>
#include <utility>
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

        uint16 opcode = packet.GetOpcode();
        if (opcode == SMSG_CALENDAR_SEND_EVENT || opcode == SMSG_CALENDAR_FILTER_GUILD ||
            opcode == SMSG_CALENDAR_ARENA_TEAM)
        {
            Packets.emplace_back(packet);
            return;
        }

        if (opcode != SMSG_CALENDAR_COMMAND_RESULT)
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
        ErrorParams.push_back(param);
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
    inline static std::vector<std::string> ErrorParams;
    inline static std::vector<WorldPacket> Packets;
};

class CalendarTestArenaTeam : public ArenaTeam
{
public:
    explicit CalendarTestArenaTeam(uint32 teamId)
    {
        TeamId = teamId;
        Type = ARENA_TEAM_2v2;
        TeamName = "CalendarTestArena";
    }

    void AddMemberForTest(ObjectGuid guid, std::string const& name)
    {
        ArenaTeamMember member{};
        member.Guid = guid;
        member.Name = name;
        Members.push_back(member);
    }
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
        CalendarPacketCapture::ErrorParams.clear();
        CalendarPacketCapture::Packets.clear();
        CalendarPacketCapture::TargetSession = nullptr;
        CalendarPacketCapture::Capturing = true;

        CharacterDatabase.InitPreparedStatementSizesForTest(MAX_CHARACTERDATABASE_STATEMENTS, 32);
        DrainQueuedCharacterOperations();

        Creator = CreatePlayerInAccessor(8101, "Calcreator");
        MemberB = CreatePlayerInAccessor(8102, "Calmemberb");
        MemberC = CreatePlayerInAccessor(8103, "Calmemberc");
        Outsider = CreatePlayerInAccessor(8104, "Caloutsider");
    }

    void TearDown() override
    {
        CalendarPacketCapture::Capturing = false;
        CalendarPacketCapture::TargetSession = nullptr;
        CalendarPacketCapture::Errors.clear();
        CalendarPacketCapture::ErrorParams.clear();
        CalendarPacketCapture::Packets.clear();

        for (uint64 eventId : CreatedEvents)
            if (sCalendarMgr->GetEvent(eventId))
                sCalendarMgr->RemoveEvent(eventId, ObjectGuid::Empty);
        CreatedEvents.clear();

        for (uint32 guildId : RegisteredGuilds)
            sGuildMgr->RemoveGuild(guildId);
        RegisteredGuilds.clear();
        OwnedGuilds.clear();

        for (uint32 teamId : RegisteredArenaTeams)
            sArenaTeamMgr->RemoveArenaTeam(teamId);
        RegisteredArenaTeams.clear();
        OwnedArenaTeams.clear();

        for (auto const& entry : AddedCacheEntries)
            sCharacterCache->DeleteCharacterCacheEntry(entry.first, entry.second);
        AddedCacheEntries.clear();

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

    void CaptureFor(TestPlayer* player)
    {
        CalendarPacketCapture::Errors.clear();
        CalendarPacketCapture::ErrorParams.clear();
        CalendarPacketCapture::Packets.clear();
        CalendarPacketCapture::TargetSession = player->GetSession();
    }

    CalendarTestArenaTeam* CreateArenaTeam(uint32 teamId)
    {
        auto team = std::make_unique<CalendarTestArenaTeam>(teamId);
        CalendarTestArenaTeam* ptr = team.get();
        sArenaTeamMgr->AddArenaTeam(ptr);
        RegisteredArenaTeams.push_back(teamId);
        OwnedArenaTeams.push_back(std::move(team));
        return ptr;
    }

    void AddOfflineCacheEntry(ObjectGuid guid, std::string const& name, uint8 level)
    {
        sCharacterCache->AddCharacterCacheEntry(
            guid, guid.GetCounter(), name, GENDER_MALE, RACE_HUMAN, CLASS_WARRIOR, level);
        AddedCacheEntries.emplace_back(guid, name);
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

    WorldPacket BuildAddEventPacket(std::string const& title, uint32 flags,
        std::vector<ObjectGuid> const& invitees = {})
    {
        WorldPacket pkt(CMSG_CALENDAR_ADD_EVENT, 96);
        pkt << title;
        pkt << std::string("Event description");
        pkt << uint8(CALENDAR_TYPE_RAID);
        pkt << uint8(CALENDAR_REPEAT_NEVER);
        pkt << uint32(CALENDAR_MAX_INVITES);
        pkt << int32(-1);
        time_t future = GameTime::GetGameTime().count() + 86400;
        pkt.AppendPackedTime(future);
        pkt.AppendPackedTime(future);
        pkt << uint32(flags);
        if (!CalendarEvent::IsGuildAnnouncement(flags))
        {
            pkt << uint32(invitees.size());
            for (ObjectGuid const& invitee : invitees)
            {
                pkt << invitee.WriteAsPacked();
                pkt << uint8(CALENDAR_STATUS_INVITED);
                pkt << uint8(CALENDAR_RANK_PLAYER);
            }
        }
        return pkt;
    }

    WorldPacket BuildCopyEventPacket(uint64 eventId, uint64 inviteId = 0)
    {
        WorldPacket pkt(CMSG_CALENDAR_COPY_EVENT, 20);
        pkt << uint64(eventId);
        pkt << uint64(inviteId);
        time_t future = GameTime::GetGameTime().count() + 172800;
        pkt.AppendPackedTime(future);
        return pkt;
    }

    WorldPacket BuildEventInvitePacket(uint64 eventId, std::string const& name,
        bool isPreInvite = false, bool isGuildEvent = false, uint64 inviteId = 0)
    {
        WorldPacket pkt(CMSG_CALENDAR_EVENT_INVITE, 48);
        pkt << uint64(eventId);
        pkt << uint64(inviteId);
        pkt << name;
        pkt << uint8(isPreInvite ? 1 : 0);
        pkt << uint8(isGuildEvent ? 1 : 0);
        return pkt;
    }

    WorldPacket BuildSignupPacket(uint64 eventId, bool tentative = false)
    {
        WorldPacket pkt(CMSG_CALENDAR_EVENT_SIGNUP, 9);
        pkt << uint64(eventId);
        pkt << uint8(tentative ? 1 : 0);
        return pkt;
    }

    std::map<ObjectGuid, uint8> ParseMassInvitePacket(WorldPacket const& pkt)
    {
        ByteBuffer copy(pkt);
        uint32 count = 0;
        copy >> count;
        std::map<ObjectGuid, uint8> result;
        for (uint32 i = 0; i < count; ++i)
        {
            ObjectGuid guid;
            uint8 level = 0;
            copy >> guid.ReadAsPacked();
            copy >> level;
            result[guid] = level;
        }
        EXPECT_EQ(copy.rpos(), copy.size());
        EXPECT_EQ(result.size(), count);
        return result;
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
    std::vector<uint32> RegisteredArenaTeams;
    std::vector<std::unique_ptr<CalendarTestArenaTeam>> OwnedArenaTeams;
    std::vector<std::pair<ObjectGuid, std::string>> AddedCacheEntries;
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

TEST_F(CalendarPermissionsTest, AddAndCopyGuildEventsRequireGuildEventRight)
{
    CalendarTestGuild* guild = CreateGuild(504);
    guild->AddRankForTest(GR_GUILDMASTER, "Guild Master", GR_RIGHT_EMPTY);
    guild->AddRankForTest(GR_OFFICER, "Event Officer", GR_RIGHT_EMPTY | GR_RIGHT_CREATE_GUILD_EVENT);
    guild->AddRankForTest(GR_VETERAN, "Member", GR_RIGHT_EMPTY | GR_RIGHT_GCHATLISTEN);
    guild->AddMemberForTest(Creator->GetGUID(), GR_GUILDMASTER);
    guild->AddMemberForTest(MemberB->GetGUID(), GR_OFFICER);
    guild->AddMemberForTest(MemberC->GetGUID(), GR_VETERAN);

    Creator->SetUInt32Value(PLAYER_GUILDID, guild->GetId());
    MemberB->SetUInt32Value(PLAYER_GUILDID, guild->GetId());
    MemberC->SetUInt32Value(PLAYER_GUILDID, guild->GetId());

    CalendarEvent* guildEv = CreateEvent(Creator, CALENDAR_FLAG_GUILD_EVENT, guild->GetId(), "Guild Raid");
    CalendarEvent* guildAnn = CreateEvent(Creator, CALENDAR_FLAG_WITHOUT_INVITES, guild->GetId(), "Guild News");
    std::size_t baseCount = sCalendarMgr->GetEvents().size();

    // Member without GR_RIGHT_CREATE_GUILD_EVENT cannot create a guild event or announcement, and cooldown is untouched
    CaptureFor(MemberC);
    WorldPacket pktAddGuildEv = BuildAddEventPacket("Member Guild Raid", CALENDAR_FLAG_GUILD_EVENT);
    MemberC->GetSession()->HandleCalendarAddEvent(pktAddGuildEv);
    EXPECT_EQ(sCalendarMgr->GetEvents().size(), baseCount);
    EXPECT_EQ(MemberC->GetSession()->GetCalendarEventCreationCooldown(), 0);
    EXPECT_EQ(CalendarPacketCapture::Errors, (std::vector<CalendarError>{ CALENDAR_ERROR_PERMISSIONS }));

    CaptureFor(MemberC);
    WorldPacket pktAddGuildAnn = BuildAddEventPacket("Member Guild News", CALENDAR_FLAG_WITHOUT_INVITES);
    MemberC->GetSession()->HandleCalendarAddEvent(pktAddGuildAnn);
    EXPECT_EQ(sCalendarMgr->GetEvents().size(), baseCount);
    EXPECT_EQ(MemberC->GetSession()->GetCalendarEventCreationCooldown(), 0);
    EXPECT_EQ(CalendarPacketCapture::Errors, (std::vector<CalendarError>{ CALENDAR_ERROR_PERMISSIONS }));

    // Member without the right cannot copy guild events or announcements either, and cooldown stays unset
    CaptureFor(MemberC);
    WorldPacket pktCopyGuildEv = BuildCopyEventPacket(guildEv->GetEventId());
    MemberC->GetSession()->HandleCalendarCopyEvent(pktCopyGuildEv);
    EXPECT_EQ(sCalendarMgr->GetEvents().size(), baseCount);
    EXPECT_EQ(MemberC->GetSession()->GetCalendarEventCreationCooldown(), 0);
    EXPECT_EQ(CalendarPacketCapture::Errors, (std::vector<CalendarError>{ CALENDAR_ERROR_PERMISSIONS }));

    CaptureFor(MemberC);
    WorldPacket pktCopyGuildAnn = BuildCopyEventPacket(guildAnn->GetEventId());
    MemberC->GetSession()->HandleCalendarCopyEvent(pktCopyGuildAnn);
    EXPECT_EQ(sCalendarMgr->GetEvents().size(), baseCount);
    EXPECT_EQ(MemberC->GetSession()->GetCalendarEventCreationCooldown(), 0);
    EXPECT_EQ(CalendarPacketCapture::Errors, (std::vector<CalendarError>{ CALENDAR_ERROR_PERMISSIONS }));

    // Because cooldown was not consumed by rejected guild attempts, the member can immediately create a private event
    CaptureFor(MemberC);
    WorldPacket pktPrivate = BuildAddEventPacket("Member Private", CALENDAR_FLAG_ALL_ALLOWED, { MemberC->GetGUID() });
    MemberC->GetSession()->HandleCalendarAddEvent(pktPrivate);
    TrackNewEvents();
    EXPECT_EQ(sCalendarMgr->GetEvents().size(), baseCount + 1);
    EXPECT_TRUE(CalendarPacketCapture::Errors.empty());

    // Outsider outside the guild gets NOT_IN_GUILD on add and EVENT_INVALID on copy
    CaptureFor(Outsider);
    WorldPacket pktOutAdd = BuildAddEventPacket("Outsider Guild Raid", CALENDAR_FLAG_GUILD_EVENT);
    Outsider->GetSession()->HandleCalendarAddEvent(pktOutAdd);
    EXPECT_EQ(CalendarPacketCapture::Errors, (std::vector<CalendarError>{ CALENDAR_ERROR_GUILD_PLAYER_NOT_IN_GUILD }));

    CaptureFor(Outsider);
    WorldPacket pktOutCopy = BuildCopyEventPacket(guildEv->GetEventId());
    Outsider->GetSession()->HandleCalendarCopyEvent(pktOutCopy);
    EXPECT_EQ(CalendarPacketCapture::Errors, (std::vector<CalendarError>{ CALENDAR_ERROR_EVENT_INVALID }));

    // Officer with GR_RIGHT_CREATE_GUILD_EVENT can create and copy guild events and announcements
    CaptureFor(MemberB);
    WorldPacket pktOffAddEv = BuildAddEventPacket("Officer Raid", CALENDAR_FLAG_GUILD_EVENT);
    MemberB->GetSession()->HandleCalendarAddEvent(pktOffAddEv);
    TrackNewEvents();
    EXPECT_EQ(sCalendarMgr->GetEvents().size(), baseCount + 2);
    EXPECT_TRUE(CalendarPacketCapture::Errors.empty());

    MemberB->GetSession()->SetCalendarEventCreationCooldown(0);
    CaptureFor(MemberB);
    WorldPacket pktOffAddAnn = BuildAddEventPacket("Officer News", CALENDAR_FLAG_WITHOUT_INVITES);
    MemberB->GetSession()->HandleCalendarAddEvent(pktOffAddAnn);
    TrackNewEvents();
    EXPECT_EQ(sCalendarMgr->GetEvents().size(), baseCount + 3);
    EXPECT_TRUE(CalendarPacketCapture::Errors.empty());

    MemberB->GetSession()->SetCalendarEventCreationCooldown(0);
    CaptureFor(MemberB);
    WorldPacket pktOffCopy = BuildCopyEventPacket(guildEv->GetEventId());
    MemberB->GetSession()->HandleCalendarCopyEvent(pktOffCopy);
    TrackNewEvents();
    EXPECT_EQ(sCalendarMgr->GetEvents().size(), baseCount + 4);
    EXPECT_TRUE(CalendarPacketCapture::Errors.empty());

    // Guild master succeeds even when rank rights omit GR_RIGHT_CREATE_GUILD_EVENT
    CaptureFor(Creator);
    WorldPacket pktGmCopy = BuildCopyEventPacket(guildAnn->GetEventId());
    Creator->GetSession()->HandleCalendarCopyEvent(pktGmCopy);
    TrackNewEvents();
    EXPECT_EQ(sCalendarMgr->GetEvents().size(), baseCount + 5);
    EXPECT_TRUE(CalendarPacketCapture::Errors.empty());
}

TEST_F(CalendarPermissionsTest, GetEventAndSignupCheckVisibilityAndRules)
{
    CalendarEvent* priv = CreateEvent(Creator, CALENDAR_FLAG_ALL_ALLOWED, 0, "Secret Meeting");
    AddInvite(priv, Creator, Creator, CALENDAR_STATUS_CONFIRMED, CALENDAR_RANK_OWNER);
    AddInvite(priv, MemberC, Creator, CALENDAR_STATUS_INVITED, CALENDAR_RANK_PLAYER);

    // Unrelated outsider cannot view or sign up for a private event (same EVENT_INVALID error as unknown id)
    CaptureFor(Outsider);
    WorldPackets::Calendar::GetEvent getOut(WorldPacket(CMSG_CALENDAR_GET_EVENT, 8));
    getOut.EventId = priv->GetEventId();
    Outsider->GetSession()->HandleCalendarGetEvent(getOut);
    EXPECT_TRUE(CalendarPacketCapture::Packets.empty());
    EXPECT_EQ(CalendarPacketCapture::Errors, (std::vector<CalendarError>{ CALENDAR_ERROR_EVENT_INVALID }));

    CaptureFor(Outsider);
    WorldPacket signupOut = BuildSignupPacket(priv->GetEventId());
    Outsider->GetSession()->HandleCalendarEventSignup(signupOut);
    EXPECT_EQ(sCalendarMgr->GetEventInvites(priv->GetEventId()).size(), 2u);
    EXPECT_EQ(CalendarPacketCapture::Errors, (std::vector<CalendarError>{ CALENDAR_ERROR_EVENT_INVALID }));

    // Invited player can view the private event, but cannot sign up for it
    CaptureFor(MemberC);
    WorldPackets::Calendar::GetEvent getInvited(WorldPacket(CMSG_CALENDAR_GET_EVENT, 8));
    getInvited.EventId = priv->GetEventId();
    MemberC->GetSession()->HandleCalendarGetEvent(getInvited);
    ASSERT_EQ(CalendarPacketCapture::Packets.size(), 1u);
    EXPECT_EQ(CalendarPacketCapture::Packets[0].GetOpcode(), SMSG_CALENDAR_SEND_EVENT);
    EXPECT_TRUE(CalendarPacketCapture::Errors.empty());

    CaptureFor(MemberC);
    WorldPacket signupPriv = BuildSignupPacket(priv->GetEventId());
    MemberC->GetSession()->HandleCalendarEventSignup(signupPriv);
    EXPECT_EQ(sCalendarMgr->GetEventInvites(priv->GetEventId()).size(), 2u);
    EXPECT_EQ(CalendarPacketCapture::Errors, (std::vector<CalendarError>{ CALENDAR_ERROR_INVALID_SIGNUP }));

    // Guild events and announcements
    CalendarTestGuild* guild = CreateGuild(505);
    guild->AddRankForTest(GR_GUILDMASTER, "Guild Master", GR_RIGHT_ALL);
    guild->AddRankForTest(GR_OFFICER, "Member", GR_RIGHT_GCHATLISTEN);
    guild->AddMemberForTest(Creator->GetGUID(), GR_GUILDMASTER);
    guild->AddMemberForTest(MemberB->GetGUID(), GR_OFFICER);
    guild->AddMemberForTest(MemberC->GetGUID(), GR_OFFICER);
    Creator->SetUInt32Value(PLAYER_GUILDID, guild->GetId());
    MemberB->SetUInt32Value(PLAYER_GUILDID, guild->GetId());
    MemberC->SetUInt32Value(PLAYER_GUILDID, guild->GetId());

    CalendarEvent* guildEv = CreateEvent(Creator, CALENDAR_FLAG_GUILD_EVENT, guild->GetId(), "Guild Signup");
    CalendarEvent* guildAnn = CreateEvent(Creator, CALENDAR_FLAG_WITHOUT_INVITES, guild->GetId(), "Guild Announcement");
    CalendarEvent* lockedGuildEv = CreateEvent(
        Creator, CALENDAR_FLAG_GUILD_EVENT | CALENDAR_FLAG_INVITES_LOCKED, guild->GetId(), "Locked Guild");

    // Outsider cannot view guild events or announcements without an invite
    CaptureFor(Outsider);
    WorldPackets::Calendar::GetEvent getGuildOut(WorldPacket(CMSG_CALENDAR_GET_EVENT, 8));
    getGuildOut.EventId = guildEv->GetEventId();
    Outsider->GetSession()->HandleCalendarGetEvent(getGuildOut);
    EXPECT_TRUE(CalendarPacketCapture::Packets.empty());
    EXPECT_EQ(CalendarPacketCapture::Errors, (std::vector<CalendarError>{ CALENDAR_ERROR_EVENT_INVALID }));

    // Guild member can view guild announcement, but cannot sign up for it
    CaptureFor(MemberB);
    WorldPackets::Calendar::GetEvent getAnn(WorldPacket(CMSG_CALENDAR_GET_EVENT, 8));
    getAnn.EventId = guildAnn->GetEventId();
    MemberB->GetSession()->HandleCalendarGetEvent(getAnn);
    ASSERT_EQ(CalendarPacketCapture::Packets.size(), 1u);
    EXPECT_EQ(CalendarPacketCapture::Packets[0].GetOpcode(), SMSG_CALENDAR_SEND_EVENT);

    CaptureFor(MemberB);
    WorldPacket signupAnn = BuildSignupPacket(guildAnn->GetEventId());
    MemberB->GetSession()->HandleCalendarEventSignup(signupAnn);
    EXPECT_TRUE(sCalendarMgr->GetEventInvites(guildAnn->GetEventId()).empty());
    EXPECT_EQ(CalendarPacketCapture::Errors, (std::vector<CalendarError>{ CALENDAR_ERROR_INVALID_SIGNUP }));

    // Guild member signs up once (succeeds), second sign-up is refused (no duplicate row)
    CaptureFor(MemberB);
    WorldPacket signup1 = BuildSignupPacket(guildEv->GetEventId(), false);
    MemberB->GetSession()->HandleCalendarEventSignup(signup1);
    ASSERT_EQ(sCalendarMgr->GetEventInvites(guildEv->GetEventId()).size(), 1u);
    EXPECT_EQ(sCalendarMgr->GetEventInvites(guildEv->GetEventId())[0]->GetStatus(), CALENDAR_STATUS_SIGNED_UP);
    EXPECT_TRUE(CalendarPacketCapture::Errors.empty());

    CaptureFor(MemberB);
    WorldPacket signup2 = BuildSignupPacket(guildEv->GetEventId(), true);
    MemberB->GetSession()->HandleCalendarEventSignup(signup2);
    EXPECT_EQ(sCalendarMgr->GetEventInvites(guildEv->GetEventId()).size(), 1u);
    EXPECT_EQ(CalendarPacketCapture::Errors, (std::vector<CalendarError>{ CALENDAR_ERROR_INVALID_SIGNUP }));

    // Locked guild sign-up event refuses sign-up
    CaptureFor(MemberC);
    WorldPacket signupLocked = BuildSignupPacket(lockedGuildEv->GetEventId(), false);
    MemberC->GetSession()->HandleCalendarEventSignup(signupLocked);
    EXPECT_TRUE(sCalendarMgr->GetEventInvites(lockedGuildEv->GetEventId()).empty());
    EXPECT_EQ(CalendarPacketCapture::Errors, (std::vector<CalendarError>{ CALENDAR_ERROR_EVENT_LOCKED }));

    // Invited non-guild guest can view a guild event, but cannot self-sign-up
    AddInvite(guildEv, Outsider, Creator, CALENDAR_STATUS_INVITED, CALENDAR_RANK_PLAYER);
    CaptureFor(Outsider);
    WorldPackets::Calendar::GetEvent getGuest(WorldPacket(CMSG_CALENDAR_GET_EVENT, 8));
    getGuest.EventId = guildEv->GetEventId();
    Outsider->GetSession()->HandleCalendarGetEvent(getGuest);
    ASSERT_EQ(CalendarPacketCapture::Packets.size(), 1u);
    EXPECT_EQ(CalendarPacketCapture::Packets[0].GetOpcode(), SMSG_CALENDAR_SEND_EVENT);

    CaptureFor(Outsider);
    WorldPacket signupGuest = BuildSignupPacket(guildEv->GetEventId(), false);
    Outsider->GetSession()->HandleCalendarEventSignup(signupGuest);
    EXPECT_EQ(sCalendarMgr->GetEventInvites(guildEv->GetEventId()).size(), 2u);
    EXPECT_EQ(CalendarPacketCapture::Errors, (std::vector<CalendarError>{ CALENDAR_ERROR_GUILD_PLAYER_NOT_IN_GUILD }));

    // A kicked former guild creator cannot view the guild announcement or guild event without an invite
    Creator->SetUInt32Value(PLAYER_GUILDID, 0);
    CaptureFor(Creator);
    WorldPackets::Calendar::GetEvent getKickedAnn(WorldPacket(CMSG_CALENDAR_GET_EVENT, 8));
    getKickedAnn.EventId = guildAnn->GetEventId();
    Creator->GetSession()->HandleCalendarGetEvent(getKickedAnn);
    EXPECT_TRUE(CalendarPacketCapture::Packets.empty());
    EXPECT_EQ(CalendarPacketCapture::Errors, (std::vector<CalendarError>{ CALENDAR_ERROR_EVENT_INVALID }));

    CaptureFor(Creator);
    WorldPackets::Calendar::GetEvent getKickedGuild(WorldPacket(CMSG_CALENDAR_GET_EVENT, 8));
    getKickedGuild.EventId = guildEv->GetEventId();
    Creator->GetSession()->HandleCalendarGetEvent(getKickedGuild);
    EXPECT_TRUE(CalendarPacketCapture::Packets.empty());
    EXPECT_EQ(CalendarPacketCapture::Errors, (std::vector<CalendarError>{ CALENDAR_ERROR_EVENT_INVALID }));
}

TEST_F(CalendarPermissionsTest, EventInviteChecksPermissionsAnnouncementDuplicateAndCap)
{
    CalendarEvent* priv = CreateEvent(Creator, CALENDAR_FLAG_ALL_ALLOWED, 0, "Invite Test");
    AddInvite(priv, Creator, Creator, CALENDAR_STATUS_CONFIRMED, CALENDAR_RANK_OWNER);
    CalendarInvite* invB = AddInvite(priv, MemberB, Creator, CALENDAR_STATUS_ACCEPTED, CALENDAR_RANK_PLAYER);

    // Uninvited outsider cannot invite anyone
    CaptureFor(Outsider);
    WorldPacket pktOut = BuildEventInvitePacket(priv->GetEventId(), "Calmemberc");
    Outsider->GetSession()->HandleCalendarEventInvite(pktOut);
    EXPECT_EQ(sCalendarMgr->GetEventInvites(priv->GetEventId()).size(), 2u);
    EXPECT_EQ(CalendarPacketCapture::Errors, (std::vector<CalendarError>{ CALENDAR_ERROR_PERMISSIONS }));

    // Regular invitee (rank player) cannot invite anyone
    CaptureFor(MemberB);
    WorldPacket pktReg = BuildEventInvitePacket(priv->GetEventId(), "Calmemberc");
    MemberB->GetSession()->HandleCalendarEventInvite(pktReg);
    EXPECT_EQ(sCalendarMgr->GetEventInvites(priv->GetEventId()).size(), 2u);
    EXPECT_EQ(CalendarPacketCapture::Errors, (std::vector<CalendarError>{ CALENDAR_ERROR_PERMISSIONS }));

    // Creator invites MemberC once (succeeds)
    CaptureFor(Creator);
    WorldPacket pktCreator = BuildEventInvitePacket(priv->GetEventId(), "Calmemberc");
    Creator->GetSession()->HandleCalendarEventInvite(pktCreator);
    EXPECT_EQ(sCalendarMgr->GetEventInvites(priv->GetEventId()).size(), 3u);
    EXPECT_TRUE(CalendarPacketCapture::Errors.empty());

    // Duplicate invite for MemberC is refused with ALREADY_INVITED_TO_EVENT_S and name
    CaptureFor(Creator);
    WorldPacket pktDup = BuildEventInvitePacket(priv->GetEventId(), "Calmemberc");
    Creator->GetSession()->HandleCalendarEventInvite(pktDup);
    EXPECT_EQ(sCalendarMgr->GetEventInvites(priv->GetEventId()).size(), 3u);
    EXPECT_EQ(CalendarPacketCapture::Errors, (std::vector<CalendarError>{ CALENDAR_ERROR_ALREADY_INVITED_TO_EVENT_S }));
    EXPECT_EQ(CalendarPacketCapture::ErrorParams, (std::vector<std::string>{ "Calmemberc" }));

    // Promoted moderator can invite Outsider
    invB->SetRank(CALENDAR_RANK_MODERATOR);
    CaptureFor(MemberB);
    WorldPacket pktMod = BuildEventInvitePacket(priv->GetEventId(), "Caloutsider");
    MemberB->GetSession()->HandleCalendarEventInvite(pktMod);
    EXPECT_EQ(sCalendarMgr->GetEventInvites(priv->GetEventId()).size(), 4u);
    EXPECT_TRUE(CalendarPacketCapture::Errors.empty());

    // Guild announcement refuses invites even from the guild master
    CalendarTestGuild* guild = CreateGuild(506);
    guild->AddRankForTest(GR_GUILDMASTER, "Guild Master", GR_RIGHT_ALL);
    guild->AddMemberForTest(Creator->GetGUID(), GR_GUILDMASTER);
    Creator->SetUInt32Value(PLAYER_GUILDID, guild->GetId());

    CalendarEvent* guildAnn = CreateEvent(Creator, CALENDAR_FLAG_WITHOUT_INVITES, guild->GetId(), "No Invites");
    CaptureFor(Creator);
    WorldPacket pktAnn = BuildEventInvitePacket(guildAnn->GetEventId(), "Caloutsider");
    Creator->GetSession()->HandleCalendarEventInvite(pktAnn);
    EXPECT_TRUE(sCalendarMgr->GetEventInvites(guildAnn->GetEventId()).empty());
    EXPECT_EQ(CalendarPacketCapture::Errors, (std::vector<CalendarError>{ CALENDAR_ERROR_PERMISSIONS }));

    // 100-invite cap refuses further invites with INVITES_EXCEEDED
    CalendarEvent* fullEv = CreateEvent(Creator, CALENDAR_FLAG_ALL_ALLOWED, 0, "Full Event");
    for (uint32 i = 0; i < CALENDAR_MAX_INVITES; ++i)
    {
        ObjectGuid fakeGuid = ObjectGuid::Create<HighGuid::Player>(90000 + i);
        auto* inv = new CalendarInvite(sCalendarMgr->GetFreeInviteId(), fullEv->GetEventId(),
            fakeGuid, Creator->GetGUID(), GameTime::GetGameTime().count(), CALENDAR_STATUS_INVITED,
            CALENDAR_RANK_PLAYER, "");
        sCalendarMgr->AddInvite(fullEv, inv);
    }
    ASSERT_EQ(sCalendarMgr->GetEventInvites(fullEv->GetEventId()).size(), std::size_t(CALENDAR_MAX_INVITES));

    CaptureFor(Creator);
    WorldPacket pktCap = BuildEventInvitePacket(fullEv->GetEventId(), "Calmemberc");
    Creator->GetSession()->HandleCalendarEventInvite(pktCap);
    EXPECT_EQ(sCalendarMgr->GetEventInvites(fullEv->GetEventId()).size(), std::size_t(CALENDAR_MAX_INVITES));
    EXPECT_EQ(CalendarPacketCapture::Errors, (std::vector<CalendarError>{ CALENDAR_ERROR_INVITES_EXCEEDED }));
}

TEST_F(CalendarPermissionsTest, MassInviteSendsLevelsAndChecksArenaMembership)
{
    Creator->SetUInt32Value(UNIT_FIELD_LEVEL, 80);
    MemberB->SetUInt32Value(UNIT_FIELD_LEVEL, 62);
    MemberC->SetUInt32Value(UNIT_FIELD_LEVEL, 45);
    AddOfflineCacheEntry(MemberB->GetGUID(), "Calmemberb", 62);
    AddOfflineCacheEntry(MemberC->GetGUID(), "Calmemberc", 45);
    ObjectGuid offlineGuid = ObjectGuid::Create<HighGuid::Player>(8901);
    AddOfflineCacheEntry(offlineGuid, "Caloffline", 53);

    CalendarTestGuild* guild = CreateGuild(507);
    guild->AddRankForTest(GR_GUILDMASTER, "Guild Master", GR_RIGHT_ALL);
    guild->AddRankForTest(GR_OFFICER, "Member", GR_RIGHT_GCHATLISTEN);
    guild->AddMemberForTest(Creator->GetGUID(), GR_GUILDMASTER);
    guild->AddMemberForTest(MemberB->GetGUID(), GR_OFFICER);
    guild->AddMemberForTest(MemberC->GetGUID(), GR_OFFICER);
    guild->AddMemberForTest(offlineGuid, GR_OFFICER);
    Creator->SetUInt32Value(PLAYER_GUILDID, guild->GetId());

    // Guild mass invite sends each matched member's real level (both online and offline)
    CaptureFor(Creator);
    WorldPackets::Calendar::GuildFilter filterPkt(WorldPacket(CMSG_CALENDAR_GUILD_FILTER, 12));
    filterPkt.MinimumLevel = 40;
    filterPkt.MaximumLevel = 80;
    filterPkt.MinimumRank = GR_OFFICER;
    Creator->GetSession()->HandleCalendarGuildFilter(filterPkt);

    ASSERT_EQ(CalendarPacketCapture::Packets.size(), 1u);
    EXPECT_EQ(CalendarPacketCapture::Packets[0].GetOpcode(), SMSG_CALENDAR_FILTER_GUILD);
    auto guildInvites = ParseMassInvitePacket(CalendarPacketCapture::Packets[0]);
    EXPECT_EQ(guildInvites.size(), 3u);
    EXPECT_EQ(guildInvites[MemberB->GetGUID()], 62u);
    EXPECT_EQ(guildInvites[MemberC->GetGUID()], 45u);
    EXPECT_EQ(guildInvites[offlineGuid], 53u);

    // Arena team mass invite: non-member receives nothing
    CalendarTestArenaTeam* team = CreateArenaTeam(701);
    team->AddMemberForTest(Creator->GetGUID(), "Calcreator");
    team->AddMemberForTest(MemberB->GetGUID(), "Calmemberb");
    team->AddMemberForTest(offlineGuid, "Caloffline");

    CaptureFor(Outsider);
    WorldPackets::Calendar::ArenaTeam arenaOut(WorldPacket(CMSG_CALENDAR_ARENA_TEAM, 4));
    arenaOut.ArenaTeamId = team->GetId();
    Outsider->GetSession()->HandleCalendarArenaTeam(arenaOut);
    EXPECT_TRUE(CalendarPacketCapture::Packets.empty());

    // Team member receives exact count and real levels (online and offline)
    CaptureFor(Creator);
    WorldPackets::Calendar::ArenaTeam arenaOk(WorldPacket(CMSG_CALENDAR_ARENA_TEAM, 4));
    arenaOk.ArenaTeamId = team->GetId();
    Creator->GetSession()->HandleCalendarArenaTeam(arenaOk);

    ASSERT_EQ(CalendarPacketCapture::Packets.size(), 1u);
    EXPECT_EQ(CalendarPacketCapture::Packets[0].GetOpcode(), SMSG_CALENDAR_ARENA_TEAM);
    auto arenaInvites = ParseMassInvitePacket(CalendarPacketCapture::Packets[0]);
    EXPECT_EQ(arenaInvites.size(), 2u);
    EXPECT_EQ(arenaInvites[MemberB->GetGUID()], 62u);
    EXPECT_EQ(arenaInvites[offlineGuid], 53u);

    // Single-member arena team sends count 0 without underflow
    CalendarTestArenaTeam* soloTeam = CreateArenaTeam(702);
    soloTeam->AddMemberForTest(Creator->GetGUID(), "CalCreator");
    CaptureFor(Creator);
    WorldPackets::Calendar::ArenaTeam arenaSolo(WorldPacket(CMSG_CALENDAR_ARENA_TEAM, 4));
    arenaSolo.ArenaTeamId = soloTeam->GetId();
    Creator->GetSession()->HandleCalendarArenaTeam(arenaSolo);

    ASSERT_EQ(CalendarPacketCapture::Packets.size(), 1u);
    auto soloInvites = ParseMassInvitePacket(CalendarPacketCapture::Packets[0]);
    EXPECT_TRUE(soloInvites.empty());
}
