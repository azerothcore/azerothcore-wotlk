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
#include "DatabaseEnv.h"
#include "Define.h"
#include "GameTime.h"
#include "gtest/gtest.h"
#include "Guild.h"
#include "GuildMgr.h"
#include "ObjectAccessor.h"
#include "ObjectGuid.h"
#include "Opcodes.h"
#include "Player.h"
#include "ScriptDefines/ServerScript.h"
#include "SQLOperation.h"
#include "TestPlayer.h"
#include "UpdateFields.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include <ctime>
#include <memory>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

namespace
{
struct CapturedStatusPacket
{
    WorldSession* Session;
    WorldPacket Packet;
};

class CalendarStatusAlertCapture : public ServerScript
{
public:
    CalendarStatusAlertCapture() : ServerScript("CalendarStatusAlertCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (!Capturing)
            return;

        switch (packet.GetOpcode())
        {
            case SMSG_CALENDAR_EVENT_STATUS:
            case SMSG_CALENDAR_EVENT_INVITE_STATUS_ALERT:
                Sent.push_back(CapturedStatusPacket{ session, packet });
                break;
            default:
                break;
        }
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new CalendarStatusAlertCapture();
    }

    inline static CalendarStatusAlertCapture* Instance = nullptr;
    inline static bool Capturing = false;
    inline static std::vector<CapturedStatusPacket> Sent;
};

class CalendarStatusTestGuild : public Guild
{
public:
    explicit CalendarStatusTestGuild(uint32 guildId)
    {
        m_id = guildId;
        m_ranks.emplace_back(m_id, GR_GUILDMASTER, "Guild Master", GR_RIGHT_EMPTY, 0);
        m_ranks.emplace_back(m_id, GR_OFFICER, "Member", GR_RIGHT_EMPTY, 0);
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

uint32 PackTime(time_t t)
{
    ByteBuffer buf;
    buf.AppendPackedTime(t);
    uint32 packed = 0;
    buf >> packed;
    return packed;
}

WorldPacket BuildEventStatusPacket(ObjectGuid invitee, uint64 eventId, uint64 inviteId, uint32 status)
{
    WorldPacket pkt(CMSG_CALENDAR_EVENT_STATUS, 36);
    pkt << invitee.WriteAsPacked();
    pkt << uint64(eventId);
    pkt << uint64(inviteId);
    pkt << uint64(0);
    pkt << uint32(status);
    return pkt;
}

class CalendarStatusAlertTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        CalendarStatusAlertCapture::EnsureRegistered();
        CalendarStatusAlertCapture::Sent.clear();
        CalendarStatusAlertCapture::Capturing = true;

        CharacterDatabase.InitPreparedStatementSizesForTest(MAX_CHARACTERDATABASE_STATEMENTS, 32);
        DrainQueuedCharacterOperations();

        Creator = CreatePlayerInAccessor(8401, "Calstatusa");
        MemberB = CreatePlayerInAccessor(8402, "Calstatusb");
        MemberC = CreatePlayerInAccessor(8403, "Calstatusc");
    }

    void TearDown() override
    {
        CalendarStatusAlertCapture::Capturing = false;
        CalendarStatusAlertCapture::Sent.clear();

        for (uint64 eventId : CreatedEvents)
            if (sCalendarMgr->GetEvent(eventId))
                sCalendarMgr->RemoveEvent(eventId, ObjectGuid::Empty);

        CreatedEvents.clear();

        for (auto const& guild : OwnedGuilds)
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

    CalendarStatusTestGuild* CreateGuild(uint32 guildId)
    {
        auto guild = std::make_unique<CalendarStatusTestGuild>(guildId);
        CalendarStatusTestGuild* ptr = guild.get();
        sGuildMgr->AddGuild(ptr);
        OwnedGuilds.push_back(std::move(guild));
        return ptr;
    }

    CalendarEvent* CreateEvent(TestPlayer* creator, uint32 flags, uint32 guildId = 0)
    {
        uint64 eventId = sCalendarMgr->GetFreeEventId();
        time_t future = GameTime::GetGameTime().count() + 86400;
        CalendarEvent* ev = new CalendarEvent(eventId, creator->GetGUID(), guildId, CALENDAR_TYPE_RAID, -1, future,
            flags, future, "Status Alert Event", "");
        sCalendarMgr->AddEvent(ev, CALENDAR_SENDTYPE_ADD);
        CreatedEvents.push_back(eventId);
        return ev;
    }

    CalendarInvite* AddInvite(CalendarEvent* ev, TestPlayer* invitee, TestPlayer* sender,
        CalendarInviteStatus status, CalendarModerationRank rank)
    {
        uint64 inviteId = sCalendarMgr->GetFreeInviteId();
        CalendarInvite* inv = new CalendarInvite(inviteId, ev->GetEventId(), invitee->GetGUID(), sender->GetGUID(),
            0, status, rank, "");
        sCalendarMgr->AddInvite(ev, inv);
        return inv;
    }

    std::vector<WorldPacket> PacketsFor(TestPlayer* player, uint16 opcode) const
    {
        std::vector<WorldPacket> matches;
        for (CapturedStatusPacket const& entry : CalendarStatusAlertCapture::Sent)
            if (entry.Session == player->GetSession() && entry.Packet.GetOpcode() == opcode)
                matches.push_back(entry.Packet);

        return matches;
    }

    void ExpectStatusAlertOnlyFor(TestPlayer* target, CalendarEvent const* ev, CalendarInviteStatus status) const
    {
        std::vector<WorldPacket> alerts = PacketsFor(target, SMSG_CALENDAR_EVENT_INVITE_STATUS_ALERT);
        ASSERT_EQ(alerts.size(), 1u);
        EXPECT_EQ(alerts[0].size(), 17u);

        ByteBuffer copy(alerts[0]);
        uint64 eventId = 0;
        uint32 eventTime = 0;
        uint32 flags = 0;
        uint8 alertStatus = 0;
        copy >> eventId >> eventTime >> flags >> alertStatus;
        EXPECT_EQ(copy.rpos(), copy.size());
        EXPECT_EQ(eventId, ev->GetEventId());
        EXPECT_EQ(eventTime, PackTime(ev->GetEventTime()));
        EXPECT_EQ(flags, ev->GetFlags());
        EXPECT_EQ(alertStatus, uint8(status));

        for (TestPlayer* player : AddedPlayers)
            if (player != target)
            {
                EXPECT_TRUE(PacketsFor(player, SMSG_CALENDAR_EVENT_INVITE_STATUS_ALERT).empty());
            }
    }

    TestPlayer* Creator = nullptr;
    TestPlayer* MemberB = nullptr;
    TestPlayer* MemberC = nullptr;
    std::vector<uint64> CreatedEvents;
    std::vector<std::unique_ptr<CalendarStatusTestGuild>> OwnedGuilds;
    std::vector<TestPlayer*> AddedPlayers;
};
} // namespace

TEST_F(CalendarStatusAlertTest, ModeratorStatusChangeAlertsOnlyInvitee)
{
    CalendarEvent* ev = CreateEvent(Creator, CALENDAR_FLAG_ALL_ALLOWED);
    CalendarInvite* invCreator = AddInvite(ev, Creator, Creator, CALENDAR_STATUS_CONFIRMED, CALENDAR_RANK_OWNER);
    CalendarInvite* invB = AddInvite(ev, MemberB, Creator, CALENDAR_STATUS_INVITED, CALENDAR_RANK_PLAYER);
    AddInvite(ev, MemberC, Creator, CALENDAR_STATUS_ACCEPTED, CALENDAR_RANK_PLAYER);

    // Changing own status does not send a status alert
    CalendarStatusAlertCapture::Sent.clear();
    WorldPacket selfPkt = BuildEventStatusPacket(Creator->GetGUID(), ev->GetEventId(), invCreator->GetInviteId(),
        CALENDAR_STATUS_OUT);
    Creator->GetSession()->HandleCalendarEventStatus(selfPkt);
    EXPECT_TRUE(PacketsFor(Creator, SMSG_CALENDAR_EVENT_INVITE_STATUS_ALERT).empty());
    EXPECT_EQ(PacketsFor(Creator, SMSG_CALENDAR_EVENT_STATUS).size(), 1u);

    // Changing another invitee's status sends the alert only to that invitee
    CalendarStatusAlertCapture::Sent.clear();
    WorldPacket pkt = BuildEventStatusPacket(MemberB->GetGUID(), ev->GetEventId(), invB->GetInviteId(),
        CALENDAR_STATUS_CONFIRMED);
    Creator->GetSession()->HandleCalendarEventStatus(pkt);

    ExpectStatusAlertOnlyFor(MemberB, ev, CALENDAR_STATUS_CONFIRMED);
    EXPECT_EQ(PacketsFor(MemberB, SMSG_CALENDAR_EVENT_STATUS).size(), 1u);
}

TEST_F(CalendarStatusAlertTest, ModeratorStatusChangeTargetsStoredInviteeNotPacketGuid)
{
    CalendarEvent* ev = CreateEvent(Creator, CALENDAR_FLAG_ALL_ALLOWED);
    AddInvite(ev, Creator, Creator, CALENDAR_STATUS_CONFIRMED, CALENDAR_RANK_OWNER);
    CalendarInvite* invB = AddInvite(ev, MemberB, Creator, CALENDAR_STATUS_INVITED, CALENDAR_RANK_PLAYER);
    AddInvite(ev, MemberC, Creator, CALENDAR_STATUS_ACCEPTED, CALENDAR_RANK_PLAYER);

    CalendarStatusAlertCapture::Sent.clear();
    WorldPacket pkt = BuildEventStatusPacket(Creator->GetGUID(), ev->GetEventId(), invB->GetInviteId(),
        CALENDAR_STATUS_DECLINED);
    Creator->GetSession()->HandleCalendarEventStatus(pkt);

    ExpectStatusAlertOnlyFor(MemberB, ev, CALENDAR_STATUS_DECLINED);
}

TEST_F(CalendarStatusAlertTest, GuildEventStatusChangeAlertsOnlyInviteeWithGuildFlags)
{
    CalendarStatusTestGuild* guild = CreateGuild(508);
    guild->AddMemberForTest(Creator->GetGUID(), GR_GUILDMASTER);
    guild->AddMemberForTest(MemberB->GetGUID(), GR_OFFICER);
    guild->AddMemberForTest(MemberC->GetGUID(), GR_OFFICER);

    Creator->SetUInt32Value(PLAYER_GUILDID, guild->GetId());
    MemberB->SetUInt32Value(PLAYER_GUILDID, guild->GetId());
    MemberC->SetUInt32Value(PLAYER_GUILDID, guild->GetId());

    CalendarEvent* ev = CreateEvent(Creator, CALENDAR_FLAG_GUILD_EVENT, guild->GetId());
    AddInvite(ev, Creator, Creator, CALENDAR_STATUS_CONFIRMED, CALENDAR_RANK_OWNER);
    CalendarInvite* invB = AddInvite(ev, MemberB, MemberB, CALENDAR_STATUS_SIGNED_UP, CALENDAR_RANK_PLAYER);

    CalendarStatusAlertCapture::Sent.clear();
    WorldPacket pkt = BuildEventStatusPacket(MemberB->GetGUID(), ev->GetEventId(), invB->GetInviteId(),
        CALENDAR_STATUS_STANDBY);
    Creator->GetSession()->HandleCalendarEventStatus(pkt);

    ExpectStatusAlertOnlyFor(MemberB, ev, CALENDAR_STATUS_STANDBY);
    EXPECT_EQ(PacketsFor(MemberC, SMSG_CALENDAR_EVENT_STATUS).size(), 1u);
}
