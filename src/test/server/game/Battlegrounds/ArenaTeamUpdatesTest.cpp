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
#include "ArenaTeam.h"
#include "ArenaTeamMgr.h"
#include "BattlegroundMgr.h"
#include "BattlegroundQueue.h"
#include "CharacterCache.h"
#include "DatabaseEnv.h"
#include "Define.h"
#include "Group.h"
#include "ObjectAccessor.h"
#include "ObjectGuid.h"
#include "Opcodes.h"
#include "Player.h"
#include "ScriptDefines/ArenaTeamScript.h"
#include "ScriptDefines/ServerScript.h"
#include "ScriptMgr.h"
#include "SharedDefines.h"
#include "UpdateFields.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include <algorithm>
#include <string>
#include <utility>
#include <vector>

namespace
{
constexpr uint32 TEST_ARENA_TEAM_ID = 908001;
constexpr uint8 OFFLINE_MEMBER_LEVEL = 77;

class ArenaTeamPacketCapture : public ServerScript
{
public:
    ArenaTeamPacketCapture() : ServerScript("ArenaTeamUpdatesPacketCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (Active)
            Packets.emplace_back(session, packet);
    }

    static std::vector<WorldPacket> PacketsFor(WorldSession* session, uint16 opcode)
    {
        std::vector<WorldPacket> out;
        for (auto const& [sentTo, packet] : Packets)
            if (sentTo == session && packet.GetOpcode() == opcode)
                out.push_back(packet);
        return out;
    }

    inline static ArenaTeamPacketCapture* Instance = nullptr;
    inline static bool Active = false;
    inline static std::vector<std::pair<WorldSession*, WorldPacket>> Packets;
};

struct ArenaTeamAccess : public ArenaTeam
{
    static ArenaTeam* Create(uint32 id, Player* captain)
    {
        ArenaTeam* team = new ArenaTeam();
        team->*(&ArenaTeamAccess::TeamId) = id;
        team->*(&ArenaTeamAccess::Type) = uint8(ARENA_TEAM_2v2);
        team->*(&ArenaTeamAccess::TeamName) = "Test Team";
        team->*(&ArenaTeamAccess::CaptainGuid) = captain->GetGUID();
        team->GetMembers().push_back({ captain->GetGUID(), captain->GetName(), CLASS_WARRIOR, 0, 0, 0, 0, 0, 0, 0 });
        captain->SetInArenaTeam(id, team->GetSlot(), team->GetType());
        return team;
    }

    static ArenaTeamStats& MutableStats(ArenaTeam* team) { return team->*(&ArenaTeamAccess::Stats); }
};

class ArenaTeamUpdatesTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        if (!ArenaTeamPacketCapture::Instance)
            ArenaTeamPacketCapture::Instance = new ArenaTeamPacketCapture();

        ScriptRegistry<ArenaTeamScript>::InitEnabledHooksIfNeeded(ARENATEAMHOOK_END);
        CharacterDatabase.InitPreparedStatementSizesForTest(MAX_CHARACTERDATABASE_STATEMENTS, 32);
        while (SQLOperation* op = CharacterDatabase.PopQueuedOperationForTest())
            delete op;

        Captain = CreateMember(90811, "Captain", 80, nullptr);
        ArenaTeam* team = ArenaTeamAccess::Create(TEST_ARENA_TEAM_ID, Captain);
        Member = CreateMember(90812, "Member", OFFLINE_MEMBER_LEVEL, team);
        sArenaTeamMgr->AddArenaTeam(team);
        ArenaTeamPacketCapture::Packets.clear();
        ArenaTeamPacketCapture::Active = true;
    }

    void TearDown() override
    {
        ArenaTeamPacketCapture::Active = false;
        ArenaTeamPacketCapture::Packets.clear();
        if (Queued)
        {
            BattlegroundQueue& queue = sBattlegroundMgr->GetBattlegroundQueue(BATTLEGROUND_QUEUE_2v2);
            auto& groups = queue.m_QueuedGroups[BG_BRACKET_ID_FIRST][BG_QUEUE_NORMAL_ALLIANCE];
            if (auto itr = std::find(groups.begin(), groups.end(), Queued); itr != groups.end())
            {
                for (ObjectGuid const& guid : Queued->Players)
                    queue.m_QueuedPlayers.erase(guid);
                groups.erase(itr);
                delete Queued;
            }
            Queued = nullptr;
        }
        if (ArenaTeam* team = GetTeam())
        {
            sArenaTeamMgr->RemoveArenaTeam(TEST_ARENA_TEAM_ID);
            delete team;
        }
        for (TestPlayer* player : _added)
        {
            if (ObjectAccessor::FindConnectedPlayer(player->GetGUID()))
                ObjectAccessor::RemoveObject<Player>(player);

            sCharacterCache->DeleteCharacterCacheEntry(player->GetGUID(), player->GetName());
        }
        _added.clear();
        while (SQLOperation* op = CharacterDatabase.PopQueuedOperationForTest())
            delete op;
        IntegrationTestFixture::TearDown();
    }

    static ArenaTeam* GetTeam() { return sArenaTeamMgr->GetArenaTeamById(TEST_ARENA_TEAM_ID); }

    TestPlayer* CreateMember(ObjectGuid::LowType guidLow, std::string const& name, uint8 level, ArenaTeam* team)
    {
        TestPlayer* player = CreateTestPlayer(guidLow, name);
        player->SetName(name);
        player->SetUInt32Value(UNIT_FIELD_LEVEL, level);
        ObjectAccessor::AddObject<Player>(player);
        sCharacterCache->AddCharacterCacheEntry(player->GetGUID(), guidLow, name, GENDER_MALE, RACE_HUMAN,
            CLASS_WARRIOR, level);
        _added.push_back(player);
        if (team)
        {
            team->GetMembers().push_back({ player->GetGUID(), name, CLASS_WARRIOR, 0, 0, 0, 0, 0, 0, 0 });
            player->SetInArenaTeam(team->GetId(), team->GetSlot(), team->GetType());
        }
        return player;
    }

    TestPlayer* Captain = nullptr;
    TestPlayer* Member = nullptr;
    GroupQueueInfo* Queued = nullptr;

private:
    std::vector<TestPlayer*> _added;
};
}

// cppcheck-suppress syntaxError
TEST_F(ArenaTeamUpdatesTest, LeaveNotifiesOnceAndDisbandNotifiesMembers)
{
    TestPlayer* teammate = CreateMember(90813, "Teammate", 80, GetTeam());
    WorldPacket leave(CMSG_ARENA_TEAM_LEAVE, 4);
    leave << uint32(TEST_ARENA_TEAM_ID);
    Member->GetSession()->HandleArenaTeamLeaveOpcode(leave);

    auto quit = ArenaTeamPacketCapture::PacketsFor(Member->GetSession(), SMSG_ARENA_TEAM_COMMAND_RESULT);
    EXPECT_EQ(quit.size(), 1u);
    if (!quit.empty())
    {
        uint32 action = 0, error = 0;
        std::string s1, s2;
        quit[0] >> action >> s1 >> s2 >> error;
        EXPECT_EQ(action, uint32(ERR_ARENA_TEAM_QUIT_S));
        EXPECT_EQ(s1, "Test Team");
        EXPECT_EQ(error, 0u);
    }

    ArenaTeamPacketCapture::Packets.clear();
    WorldPacket disband(CMSG_ARENA_TEAM_DISBAND, 4);
    disband << uint32(TEST_ARENA_TEAM_ID);
    Captain->GetSession()->HandleArenaTeamDisbandOpcode(disband);
    EXPECT_EQ(GetTeam(), nullptr);

    TestPlayer* const remaining[] = { Captain, teammate };
    for (TestPlayer* player : remaining)
    {
        auto events = ArenaTeamPacketCapture::PacketsFor(player->GetSession(), SMSG_ARENA_TEAM_EVENT);
        ASSERT_EQ(events.size(), 1u);
        uint8 eventId = 0, strCount = 0;
        std::string s1, s2;
        events[0] >> eventId >> strCount >> s1 >> s2;
        EXPECT_EQ(eventId, uint8(ERR_ARENA_TEAM_DISBANDED_S));
        EXPECT_EQ(strCount, 2u);
        EXPECT_EQ(s1, "Captain");
        EXPECT_EQ(s2, "Test Team");
        EXPECT_EQ(ArenaTeamPacketCapture::PacketsFor(player->GetSession(), SMSG_ARENA_TEAM_COMMAND_RESULT).size(), 1u);
    }
}

TEST_F(ArenaTeamUpdatesTest, DelMemberSendsActualQueueSlotOnDequeue)
{
    Group group;
    Captain->SetGroup(&group, 0);
    Member->SetGroup(&group, 0);
    ASSERT_EQ(Captain->AddBattlegroundQueueId(BATTLEGROUND_QUEUE_WS), 0u);
    ASSERT_EQ(Captain->AddBattlegroundQueueId(BATTLEGROUND_QUEUE_2v2), 1u);
    ASSERT_EQ(Member->AddBattlegroundQueueId(BATTLEGROUND_QUEUE_2v2), 0u);

    Queued = new GroupQueueInfo();
    Queued->BgTypeId = BATTLEGROUND_AA;
    Queued->ArenaType = ARENA_TYPE_2v2;
    Queued->BracketId = BG_BRACKET_ID_FIRST;
    Queued->GroupType = BG_QUEUE_NORMAL_ALLIANCE;
    Queued->IsRated = true;
    Queued->ArenaTeamId = TEST_ARENA_TEAM_ID;
    Queued->Players = { Captain->GetGUID(), Member->GetGUID() };
    BattlegroundQueue& queue = sBattlegroundMgr->GetBattlegroundQueue(BATTLEGROUND_QUEUE_2v2);
    queue.m_QueuedGroups[BG_BRACKET_ID_FIRST][BG_QUEUE_NORMAL_ALLIANCE].push_back(Queued);
    queue.m_QueuedPlayers[Captain->GetGUID()] = Queued;
    queue.m_QueuedPlayers[Member->GetGUID()] = Queued;

    GetTeam()->DelMember(Member->GetGUID(), false);
    Captain->SetGroup(nullptr);
    Member->SetGroup(nullptr);

    std::pair<TestPlayer*, uint32> const expected[] = { { Captain, 1u }, { Member, 0u } };
    for (auto const& [player, expectedSlot] : expected)
    {
        auto status = ArenaTeamPacketCapture::PacketsFor(player->GetSession(), SMSG_BATTLEFIELD_STATUS);
        ASSERT_EQ(status.size(), 1u);
        uint32 queueSlot = 99;
        uint64 bgId = 1;
        status[0] >> queueSlot >> bgId;
        EXPECT_EQ(queueSlot, expectedSlot);
        EXPECT_EQ(bgId, 0u);
    }
}

TEST_F(ArenaTeamUpdatesTest, RosterSendsCachedLevelForOfflineMember)
{
    ObjectAccessor::RemoveObject<Player>(Member);
    GetTeam()->Roster(Captain->GetSession());

    auto packets = ArenaTeamPacketCapture::PacketsFor(Captain->GetSession(), SMSG_ARENA_TEAM_ROSTER);
    ASSERT_EQ(packets.size(), 1u);
    uint32 u32 = 0, count = 0;
    uint8 u8 = 0, online = 0, level = 0, offlineLevel = 0;
    packets[0] >> u32 >> u8 >> count >> u32;
    ASSERT_EQ(count, 2u);
    for (uint32 i = 0; i < count; ++i)
    {
        ObjectGuid guid;
        std::string name;
        packets[0] >> guid >> online >> name >> u32 >> level >> u8 >> u32 >> u32 >> u32 >> u32 >> u32;
        if (guid == Member->GetGUID())
        {
            EXPECT_EQ(online, 0u);
            offlineLevel = level;
        }
    }
    EXPECT_EQ(offlineLevel, OFFLINE_MEMBER_LEVEL);
}

TEST_F(ArenaTeamUpdatesTest, FinishWeekClearsConnectedMemberWeeklyGamesField)
{
    ArenaTeam* team = GetTeam();
    uint8 const slot = team->GetSlot();
    ArenaTeamAccess::MutableStats(team).WeekGames = 10;
    TestPlayer* const players[] = { Captain, Member };
    for (TestPlayer* player : players)
    {
        player->SetArenaTeamInfoField(slot, ARENA_TEAM_GAMES_WEEK, 10);
        player->SetArenaTeamInfoField(slot, ARENA_TEAM_GAMES_SEASON, 15);
    }
    ASSERT_TRUE(team->FinishWeek());
    uint32 const base = PLAYER_FIELD_ARENA_TEAM_INFO_1_1 + (slot * ARENA_TEAM_END);
    for (TestPlayer* player : players)
    {
        EXPECT_EQ(player->GetUInt32Value(base + ARENA_TEAM_GAMES_WEEK), 0u);
        EXPECT_EQ(player->GetUInt32Value(base + ARENA_TEAM_GAMES_SEASON), 15u);
    }
}
