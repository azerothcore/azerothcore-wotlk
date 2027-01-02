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
#include "CalendarPackets.h"
#include "DatabaseEnv.h"
#include "Define.h"
#include "GameTime.h"
#include "gmock/gmock.h"
#include "gtest/gtest.h"
#include "Guild.h"
#include "GuildMgr.h"
#include "MiscPackets.h"
#include "ObjectAccessor.h"
#include "ObjectGuid.h"
#include "Opcodes.h"
#include "Player.h"
#include "ScriptDefines/ServerScript.h"
#include "SQLOperation.h"
#include "TestPlayer.h"
#include "UpdateFields.h"
#include "WorldConfig.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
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

struct ParsedInviteRemovedAlert
{
    uint64 EventId = 0;
    uint32 EventTime = 0;
    uint32 Flags = 0;
    uint8 Status = 0;
};

struct ParsedComplainResult
{
    uint8 Status = 0;
    uint8 Result = 0;
};

class CalendarComplainPacketCapture : public ServerScript
{
public:
    CalendarComplainPacketCapture()
        : ServerScript("CalendarComplainPacketCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (!Capturing)
            return;

        switch (packet.GetOpcode())
        {
            case SMSG_CALENDAR_EVENT_INVITE_REMOVED_ALERT:
            case SMSG_CALENDAR_EVENT_INVITE_REMOVED:
            case SMSG_CALENDAR_CLEAR_PENDING_ACTION:
            case SMSG_COMPLAIN_RESULT:
                Sent.push_back(CapturedPacket{ session, packet });
                break;
            default:
                break;
        }
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new CalendarComplainPacketCapture();
    }

    inline static CalendarComplainPacketCapture* Instance = nullptr;
    inline static bool Capturing = false;
    inline static std::vector<CapturedPacket> Sent;
};

class CalendarComplainTestGuild : public Guild
{
public:
    explicit CalendarComplainTestGuild(uint32 guildId)
    {
        m_id = guildId;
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

ParsedInviteRemovedAlert ParseInviteRemovedAlert(WorldPacket const& pkt)
{
    ByteBuffer copy(pkt);
    ParsedInviteRemovedAlert parsed;
    copy >> parsed.EventId;
    copy >> parsed.EventTime;
    copy >> parsed.Flags;
    copy >> parsed.Status;
    EXPECT_EQ(copy.rpos(), copy.size());
    return parsed;
}

ParsedComplainResult ParseComplainResult(WorldPacket const& pkt)
{
    ByteBuffer copy(pkt);
    ParsedComplainResult parsed;
    copy >> parsed.Status;
    copy >> parsed.Result;
    EXPECT_EQ(copy.rpos(), copy.size());
    return parsed;
}

class CalendarComplainTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        CalendarComplainPacketCapture::EnsureRegistered();
        CalendarComplainPacketCapture::Sent.clear();
        CalendarComplainPacketCapture::Capturing = true;

        CharacterDatabase.InitPreparedStatementSizesForTest(MAX_CHARACTERDATABASE_STATEMENTS, 32);
        DrainQueuedCharacterOperations();

        Creator = CreatePlayerInAccessor(8701, "Calcomplaina");
        Reporter = CreatePlayerInAccessor(8702, "Calcomplainb");
        OtherInvitee = CreatePlayerInAccessor(8703, "Calcomplainc");
    }

    void TearDown() override
    {
        CalendarComplainPacketCapture::Capturing = false;
        CalendarComplainPacketCapture::Sent.clear();

        for (uint64 eventId : CreatedEvents)
            if (sCalendarMgr->GetEvent(eventId))
                sCalendarMgr->RemoveEvent(eventId, ObjectGuid::Empty);
        CreatedEvents.clear();

        for (std::unique_ptr<CalendarComplainTestGuild> const& guild : OwnedGuilds)
            sGuildMgr->RemoveGuild(guild->GetId());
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

    CalendarComplainTestGuild* CreateGuild(uint32 guildId)
    {
        auto guild = std::make_unique<CalendarComplainTestGuild>(guildId);
        CalendarComplainTestGuild* ptr = guild.get();
        ptr->AddRankForTest(GR_GUILDMASTER, "Guild Master", GR_RIGHT_ALL);
        ptr->AddRankForTest(GR_OFFICER, "Member", GR_RIGHT_EMPTY);
        ptr->AddMemberForTest(Creator->GetGUID(), GR_GUILDMASTER);
        ptr->AddMemberForTest(Reporter->GetGUID(), GR_OFFICER);
        sGuildMgr->AddGuild(ptr);
        OwnedGuilds.push_back(std::move(guild));

        Creator->SetUInt32Value(PLAYER_GUILDID, guildId);
        Reporter->SetUInt32Value(PLAYER_GUILDID, guildId);
        return ptr;
    }

    CalendarEvent* CreateEvent(TestPlayer* creator, uint32 flags, uint32 guildId, std::string const& title)
    {
        uint64 eventId = sCalendarMgr->GetFreeEventId();
        time_t eventTime = GameTime::GetGameTime().count() + 86400;
        auto* ev = new CalendarEvent(eventId, creator->GetGUID(), guildId, CALENDAR_TYPE_OTHER, -1, eventTime,
            flags, eventTime, title, "Description");
        sCalendarMgr->AddEvent(ev, CALENDAR_SENDTYPE_ADD);
        CreatedEvents.push_back(eventId);
        return ev;
    }

    CalendarInvite* AddInvite(CalendarEvent* ev, TestPlayer* invitee, TestPlayer* sender,
        CalendarInviteStatus status, CalendarModerationRank rank)
    {
        auto* invite = new CalendarInvite(sCalendarMgr->GetFreeInviteId(), ev->GetEventId(),
            invitee->GetGUID(), sender->GetGUID(), 946684800, status, rank, "");
        sCalendarMgr->AddInvite(ev, invite);
        return invite;
    }

    void SendComplain(TestPlayer* sender, ObjectGuid inviterGuid, uint64 eventId, uint64 inviteId) const
    {
        WorldPacket raw(CMSG_CALENDAR_COMPLAIN, 24);
        raw << inviterGuid << eventId << inviteId;
        WorldPackets::Calendar::CalendarComplain packet(std::move(raw));
        packet.Read();
        sender->GetSession()->HandleCalendarComplain(packet);
    }

    std::vector<WorldPacket> PacketsFor(TestPlayer* player, uint16 opcode) const
    {
        std::vector<WorldPacket> matches;
        for (CapturedPacket const& entry : CalendarComplainPacketCapture::Sent)
            if (entry.Session == player->GetSession() && entry.Packet.GetOpcode() == opcode)
                matches.push_back(entry.Packet);

        return matches;
    }

    void ExpectCalendarComplainResultOnly(TestPlayer* player) const
    {
        EXPECT_TRUE(PacketsFor(player, SMSG_CALENDAR_EVENT_INVITE_REMOVED_ALERT).empty());
        auto results = PacketsFor(player, SMSG_COMPLAIN_RESULT);
        ASSERT_EQ(results.size(), 1u);
        ParsedComplainResult parsed = ParseComplainResult(results[0]);
        EXPECT_EQ(parsed.Status, 0u);
        EXPECT_EQ(parsed.Result, WorldPackets::Misc::COMPLAIN_RESULT_CALENDAR);
    }

    TestPlayer* Creator = nullptr;
    TestPlayer* Reporter = nullptr;
    TestPlayer* OtherInvitee = nullptr;
    std::vector<TestPlayer*> AddedPlayers;
    std::vector<uint64> CreatedEvents;
    std::vector<std::unique_ptr<CalendarComplainTestGuild>> OwnedGuilds;
};
} // namespace

TEST_F(CalendarComplainTest, ComplainRemovesOnlyReportedPersonalInviteAndClearsPending)
{
    CalendarEvent* ev1 = CreateEvent(Creator, CALENDAR_FLAG_ALL_ALLOWED, 0, "Spam Event 1");
    AddInvite(ev1, Creator, Creator, CALENDAR_STATUS_CONFIRMED, CALENDAR_RANK_OWNER);
    CalendarInvite* reporterInv1 = AddInvite(ev1, Reporter, Creator, CALENDAR_STATUS_INVITED, CALENDAR_RANK_PLAYER);
    CalendarInvite* otherInv = AddInvite(ev1, OtherInvitee, Creator, CALENDAR_STATUS_INVITED, CALENDAR_RANK_PLAYER);

    CalendarEvent* ev2 = CreateEvent(Creator, CALENDAR_FLAG_ALL_ALLOWED, 0, "Spam Event 2");
    AddInvite(ev2, Creator, Creator, CALENDAR_STATUS_CONFIRMED, CALENDAR_RANK_OWNER);
    CalendarInvite* reporterInv2 = AddInvite(ev2, Reporter, Creator, CALENDAR_STATUS_INVITED, CALENDAR_RANK_PLAYER);

    uint64 const ev1Id = ev1->GetEventId();
    uint64 const ev2Id = ev2->GetEventId();
    uint64 const reporterInv1Id = reporterInv1->GetInviteId();
    uint64 const otherInvId = otherInv->GetInviteId();
    uint64 const reporterInv2Id = reporterInv2->GetInviteId();

    ASSERT_EQ(sCalendarMgr->GetPlayerNumPending(Reporter->GetGUID()), 2u);

    CalendarComplainPacketCapture::Sent.clear();
    SendComplain(Reporter, Creator->GetGUID(), ev1Id, reporterInv1Id);

    EXPECT_NE(sCalendarMgr->GetEvent(ev1Id), nullptr);
    EXPECT_EQ(sCalendarMgr->GetEventInvite(ev1Id, reporterInv1Id), nullptr);
    EXPECT_NE(sCalendarMgr->GetEventInvite(ev1Id, otherInvId), nullptr);
    EXPECT_NE(sCalendarMgr->GetEventInvite(ev2Id, reporterInv2Id), nullptr);
    EXPECT_EQ(sCalendarMgr->GetPlayerNumPending(Reporter->GetGUID()), 1u);

    auto alerts = PacketsFor(Reporter, SMSG_CALENDAR_EVENT_INVITE_REMOVED_ALERT);
    ASSERT_EQ(alerts.size(), 1u);
    ParsedInviteRemovedAlert alert = ParseInviteRemovedAlert(alerts[0]);
    EXPECT_EQ(alert.EventId, ev1Id);
    EXPECT_EQ(alert.Flags, ev1->GetFlags());
    EXPECT_EQ(alert.Status, CALENDAR_STATUS_REMOVED);

    EXPECT_EQ(PacketsFor(Reporter, SMSG_CALENDAR_EVENT_INVITE_REMOVED).size(), 1u);
    EXPECT_TRUE(PacketsFor(Reporter, SMSG_CALENDAR_CLEAR_PENDING_ACTION).empty());
    EXPECT_EQ(PacketsFor(Creator, SMSG_CALENDAR_EVENT_INVITE_REMOVED).size(), 1u);
    EXPECT_TRUE(PacketsFor(Creator, SMSG_CALENDAR_EVENT_INVITE_REMOVED_ALERT).empty());

    auto results = PacketsFor(Reporter, SMSG_COMPLAIN_RESULT);
    ASSERT_EQ(results.size(), 1u);
    ParsedComplainResult result = ParseComplainResult(results[0]);
    EXPECT_EQ(result.Status, 0u);
    EXPECT_EQ(result.Result, WorldPackets::Misc::COMPLAIN_RESULT_CALENDAR);
}

TEST_F(CalendarComplainTest, ComplainProtectsOthersOwnAndGuildEventsBeforeRemovingOwnPersonalInvite)
{
    ON_CALL(*GetWorldMock(), getBoolConfig(CONFIG_LOGSPAMREPORTS)).WillByDefault(Return(true));

    CalendarComplainTestGuild* guild = CreateGuild(651);

    CalendarEvent* personalEv = CreateEvent(Creator, CALENDAR_FLAG_ALL_ALLOWED, 0, "Personal Event");
    CalendarInvite* creatorInv = AddInvite(personalEv, Creator, Creator, CALENDAR_STATUS_CONFIRMED,
        CALENDAR_RANK_OWNER);
    CalendarInvite* reporterInv = AddInvite(personalEv, Reporter, Creator, CALENDAR_STATUS_INVITED,
        CALENDAR_RANK_MODERATOR);
    CalendarInvite* otherInv = AddInvite(personalEv, OtherInvitee, Creator, CALENDAR_STATUS_INVITED,
        CALENDAR_RANK_PLAYER);

    CalendarEvent* ownEv = CreateEvent(Reporter, CALENDAR_FLAG_ALL_ALLOWED, 0, "Own Event");
    CalendarInvite* ownCreatorInv = AddInvite(ownEv, Reporter, Reporter, CALENDAR_STATUS_CONFIRMED,
        CALENDAR_RANK_OWNER);

    CalendarEvent* guildEv = CreateEvent(Creator, CALENDAR_FLAG_GUILD_EVENT, guild->GetId(), "Guild Event");
    AddInvite(guildEv, Creator, Creator, CALENDAR_STATUS_CONFIRMED, CALENDAR_RANK_OWNER);
    CalendarInvite* guildMemberInv = AddInvite(guildEv, Reporter, Reporter, CALENDAR_STATUS_SIGNED_UP,
        CALENDAR_RANK_PLAYER);

    CalendarEvent* guildAnn = CreateEvent(Creator, CALENDAR_FLAG_WITHOUT_INVITES, guild->GetId(), "Guild Notice");

    uint64 const personalEvId = personalEv->GetEventId();
    uint64 const creatorInvId = creatorInv->GetInviteId();
    uint64 const reporterInvId = reporterInv->GetInviteId();
    uint64 const otherInvId = otherInv->GetInviteId();
    uint64 const ownEvId = ownEv->GetEventId();
    uint64 const ownCreatorInvId = ownCreatorInv->GetInviteId();
    uint64 const guildEvId = guildEv->GetEventId();
    uint64 const guildMemberInvId = guildMemberInv->GetInviteId();
    uint64 const guildAnnId = guildAnn->GetEventId();

    // Reporting another player's invite on the event leaves it intact, even as a moderator
    CalendarComplainPacketCapture::Sent.clear();
    SendComplain(Reporter, Creator->GetGUID(), personalEvId, otherInvId);
    EXPECT_NE(sCalendarMgr->GetEventInvite(personalEvId, otherInvId), nullptr);
    ExpectCalendarComplainResultOnly(Reporter);

    // Reporting the event creator's invite leaves it intact
    CalendarComplainPacketCapture::Sent.clear();
    SendComplain(Reporter, Creator->GetGUID(), personalEvId, creatorInvId);
    EXPECT_NE(sCalendarMgr->GetEventInvite(personalEvId, creatorInvId), nullptr);
    ExpectCalendarComplainResultOnly(Reporter);

    // Mismatched event and invite IDs leave the invite intact
    CalendarComplainPacketCapture::Sent.clear();
    SendComplain(Reporter, Creator->GetGUID(), ownEvId, reporterInvId);
    EXPECT_NE(sCalendarMgr->GetEventInvite(personalEvId, reporterInvId), nullptr);
    ExpectCalendarComplainResultOnly(Reporter);

    // Reporting the player's own event leaves the owner invite intact
    CalendarComplainPacketCapture::Sent.clear();
    SendComplain(Reporter, Reporter->GetGUID(), ownEvId, ownCreatorInvId);
    EXPECT_NE(sCalendarMgr->GetEventInvite(ownEvId, ownCreatorInvId), nullptr);
    ExpectCalendarComplainResultOnly(Reporter);

    // Reporting a guild event or guild announcement of the player's guild leaves it intact
    CalendarComplainPacketCapture::Sent.clear();
    SendComplain(Reporter, Creator->GetGUID(), guildEvId, guildMemberInvId);
    EXPECT_NE(sCalendarMgr->GetEventInvite(guildEvId, guildMemberInvId), nullptr);
    ExpectCalendarComplainResultOnly(Reporter);

    CalendarComplainPacketCapture::Sent.clear();
    SendComplain(Reporter, Creator->GetGUID(), guildAnnId, 0);
    EXPECT_NE(sCalendarMgr->GetEvent(guildAnnId), nullptr);
    ExpectCalendarComplainResultOnly(Reporter);

    // Reporting the player's own invite on the personal event removes it even after earlier complaints
    CalendarComplainPacketCapture::Sent.clear();
    SendComplain(Reporter, Creator->GetGUID(), personalEvId, reporterInvId);
    EXPECT_EQ(sCalendarMgr->GetEventInvite(personalEvId, reporterInvId), nullptr);

    auto alerts = PacketsFor(Reporter, SMSG_CALENDAR_EVENT_INVITE_REMOVED_ALERT);
    ASSERT_EQ(alerts.size(), 1u);
    EXPECT_EQ(ParseInviteRemovedAlert(alerts[0]).EventId, personalEvId);
    EXPECT_EQ(PacketsFor(Reporter, SMSG_COMPLAIN_RESULT).size(), 1u);
}
