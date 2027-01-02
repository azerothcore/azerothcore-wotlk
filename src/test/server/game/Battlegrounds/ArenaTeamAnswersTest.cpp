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
#include "Battleground.h"
#include "BattlegroundMgr.h"
#include "BattlegroundQueue.h"
#include "CharacterCache.h"
#include "DBCEnums.h"
#include "DatabaseEnv.h"
#include "Define.h"
#include "Group.h"
#include "ObjectAccessor.h"
#include "ObjectGuid.h"
#include "Opcodes.h"
#include "Player.h"
#include "SQLOperation.h"
#include "ScriptDefines/ArenaTeamScript.h"
#include "ScriptDefines/ServerScript.h"
#include "ScriptMgr.h"
#include "SharedDefines.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include <algorithm>
#include <string>
#include <utility>
#include <vector>

namespace
{
constexpr uint32 TEST_ARENA_TEAM_ID = 918001;
constexpr uint32 MISSING_ARENA_TEAM_ID = 918002;

struct ArenaCommandResult
{
    uint32 Action = 0;
    std::string Team;
    std::string Player;
    uint32 Error = 0;
};

class ArenaAnswersPacketCapture : public ServerScript
{
public:
    ArenaAnswersPacketCapture() : ServerScript("ArenaTeamAnswersCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (Active)
            Packets.emplace_back(session, packet);
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new ArenaAnswersPacketCapture();
    }

    static std::vector<WorldPacket> PacketsFor(WorldSession* session, uint16 opcode)
    {
        std::vector<WorldPacket> out;
        for (auto const& [sentTo, packet] : Packets)
            if (sentTo == session && packet.GetOpcode() == opcode)
                out.push_back(packet);

        return out;
    }

    static std::vector<ArenaCommandResult> CommandResultsFor(WorldSession* session)
    {
        std::vector<ArenaCommandResult> out;
        for (auto const& [sentTo, packet] : Packets)
        {
            if (sentTo != session || packet.GetOpcode() != SMSG_ARENA_TEAM_COMMAND_RESULT)
                continue;

            WorldPacket copy(packet);
            ArenaCommandResult result;
            copy >> result.Action >> result.Team >> result.Player >> result.Error;
            out.push_back(result);
        }

        return out;
    }

    inline static ArenaAnswersPacketCapture* Instance = nullptr;
    inline static bool Active = false;
    inline static std::vector<std::pair<WorldSession*, WorldPacket>> Packets;
};

void DrainQueuedCharacterOperations()
{
    while (SQLOperation* op = CharacterDatabase.PopQueuedOperationForTest())
        delete op;
}

// Opens protected ArenaTeam fields so tests can use plain ArenaTeam instances deleted by Disband.
struct ArenaTeamAccess : public ArenaTeam
{
    static ArenaTeam* Create(uint32 id, Player* captain)
    {
        ArenaTeam* team = new ArenaTeam();
        team->*(&ArenaTeamAccess::TeamId) = id;
        team->*(&ArenaTeamAccess::Type) = uint8(ARENA_TEAM_2v2);
        team->*(&ArenaTeamAccess::TeamName) = "Test Team";
        team->*(&ArenaTeamAccess::CaptainGuid) = captain->GetGUID();
        AddTestMember(team, captain);
        return team;
    }

    static void AddTestMember(ArenaTeam* team, Player* player)
    {
        ArenaTeamMember member{};
        member.Guid = player->GetGUID();
        member.Name = player->GetName();
        member.Class = player->getClass();
        member.MatchMakerRating = 1500;
        member.MaxMMR = 1500;
        (team->*(&ArenaTeamAccess::Members)).push_back(member);
        player->SetInArenaTeam(team->GetId(), team->GetSlot(), team->GetType());
    }
};

class ArenaTeamAnswersTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        ArenaAnswersPacketCapture::EnsureRegistered();
        ScriptRegistry<ArenaTeamScript>::InitEnabledHooksIfNeeded(ARENATEAMHOOK_END);

        CharacterDatabase.InitPreparedStatementSizesForTest(MAX_CHARACTERDATABASE_STATEMENTS, 32);
        DrainQueuedCharacterOperations();

        Captain = CreateNamedPlayer(91811, "Answercap");
        Member = CreateNamedPlayer(91812, "Answermem");
        Outsider = CreateNamedPlayer(91813, "Answerout");

        Team = ArenaTeamAccess::Create(TEST_ARENA_TEAM_ID, Captain);
        ArenaTeamAccess::AddTestMember(Team, Member);
        sArenaTeamMgr->AddArenaTeam(Team);

        ArenaAnswersPacketCapture::Packets.clear();
        ArenaAnswersPacketCapture::Active = true;
    }

    void TearDown() override
    {
        ArenaAnswersPacketCapture::Active = false;
        ArenaAnswersPacketCapture::Packets.clear();

        BattlegroundQueue& queue = ArenaQueue();
        auto& groups = queue.m_QueuedGroups[BG_BRACKET_ID_FIRST][BG_QUEUE_NORMAL_ALLIANCE];
        for (GroupQueueInfo* ginfo : _queued)
        {
            for (ObjectGuid const& guid : ginfo->Players)
                queue.m_QueuedPlayers.erase(guid);

            if (auto itr = std::find(groups.begin(), groups.end(), ginfo); itr != groups.end())
                groups.erase(itr);

            delete ginfo;
        }
        _queued.clear();

        if (sArenaTeamMgr->GetArenaTeamById(TEST_ARENA_TEAM_ID))
        {
            sArenaTeamMgr->RemoveArenaTeam(TEST_ARENA_TEAM_ID);
            delete Team;
        }
        Team = nullptr;

        for (TestPlayer* player : _added)
        {
            ObjectAccessor::RemoveObject<Player>(player);
            sCharacterCache->DeleteCharacterCacheEntry(player->GetGUID(), player->GetName());
        }
        _added.clear();

        DrainQueuedCharacterOperations();
        IntegrationTestFixture::TearDown();
    }

    TestPlayer* CreateNamedPlayer(ObjectGuid::LowType guidLow, std::string const& name)
    {
        TestPlayer* player = CreateTestPlayer(guidLow, name);
        player->SetName(name);
        player->SetRaceForTest(RACE_HUMAN);
        player->setTeamId(TEAM_ALLIANCE);
        ObjectAccessor::AddObject<Player>(player);
        sCharacterCache->AddCharacterCacheEntry(player->GetGUID(), guidLow, name, GENDER_MALE, RACE_HUMAN,
            CLASS_WARRIOR, 80);
        _added.push_back(player);
        return player;
    }

    static BattlegroundQueue& ArenaQueue()
    {
        return sBattlegroundMgr->GetBattlegroundQueue(BATTLEGROUND_QUEUE_2v2);
    }

    GroupQueueInfo* AddSkirmishQueue(std::vector<Player*> const& players, uint32 invitedInstanceId)
    {
        auto* ginfo = new GroupQueueInfo();
        ginfo->BgTypeId = BATTLEGROUND_AA;
        ginfo->ArenaType = ARENA_TYPE_2v2;
        ginfo->BracketId = BG_BRACKET_ID_FIRST;
        ginfo->GroupType = BG_QUEUE_NORMAL_ALLIANCE;
        ginfo->IsRated = false;
        ginfo->ArenaTeamId = 0;
        ginfo->IsInvitedToBGInstanceGUID = invitedInstanceId;

        BattlegroundQueue& queue = ArenaQueue();
        if (!invitedInstanceId)
            queue.m_QueuedGroups[BG_BRACKET_ID_FIRST][BG_QUEUE_NORMAL_ALLIANCE].push_back(ginfo);

        for (Player* player : players)
        {
            ginfo->Players.emplace(player->GetGUID());
            queue.m_QueuedPlayers[player->GetGUID()] = ginfo;
            player->AddBattlegroundQueueId(BATTLEGROUND_QUEUE_2v2);
        }

        _queued.push_back(ginfo);
        return ginfo;
    }

    TestPlayer* Captain = nullptr;
    TestPlayer* Member = nullptr;
    TestPlayer* Outsider = nullptr;
    ArenaTeam* Team = nullptr;

private:
    std::vector<TestPlayer*> _added;
    std::vector<GroupQueueInfo*> _queued;
};
}

// cppcheck-suppress syntaxError
TEST_F(ArenaTeamAnswersTest, DelMemberKeepsUnratedSkirmishQueue)
{
    Group group;
    Member->SetGroup(&group, 0);
    Outsider->SetGroup(&group, 0);
    AddSkirmishQueue({ Member, Outsider }, 0);

    Team->DelMember(Member->GetGUID(), false);
    Member->SetGroup(nullptr);
    Outsider->SetGroup(nullptr);

    GroupQueueInfo ginfo;
    EXPECT_TRUE(ArenaQueue().GetPlayerGroupInfoData(Member->GetGUID(), &ginfo));
    EXPECT_TRUE(ArenaQueue().GetPlayerGroupInfoData(Outsider->GetGUID(), &ginfo));
    EXPECT_TRUE(Member->InBattlegroundQueueForBattlegroundQueueType(BATTLEGROUND_QUEUE_2v2));
    EXPECT_TRUE(ArenaAnswersPacketCapture::PacketsFor(Member->GetSession(), SMSG_BATTLEFIELD_STATUS).empty());
    EXPECT_TRUE(ArenaAnswersPacketCapture::PacketsFor(Outsider->GetSession(), SMSG_BATTLEFIELD_STATUS).empty());
}

TEST_F(ArenaTeamAnswersTest, SkirmishInviteDoesNotLockLeaveDisbandOrRemove)
{
    TestPlayer* extraMember = CreateNamedPlayer(91814, "Answerextra");
    ArenaTeamAccess::AddTestMember(Team, extraMember);

    AddSkirmishQueue({ Member }, 1);
    WorldPacket leave(CMSG_ARENA_TEAM_LEAVE, 4);
    leave << uint32(TEST_ARENA_TEAM_ID);
    Member->GetSession()->HandleArenaTeamLeaveOpcode(leave);

    EXPECT_EQ(Team->GetMember(Member->GetGUID()), nullptr);
    auto const leaveResults = ArenaAnswersPacketCapture::CommandResultsFor(Member->GetSession());
    ASSERT_EQ(leaveResults.size(), 1u);
    EXPECT_EQ(leaveResults[0].Action, uint32(ERR_ARENA_TEAM_QUIT_S));
    EXPECT_EQ(leaveResults[0].Error, 0u);

    ArenaAnswersPacketCapture::Packets.clear();
    AddSkirmishQueue({ extraMember }, 1);
    WorldPacket remove(CMSG_ARENA_TEAM_REMOVE, 4 + extraMember->GetName().size() + 1);
    remove << uint32(TEST_ARENA_TEAM_ID) << extraMember->GetName();
    Captain->GetSession()->HandleArenaTeamRemoveOpcode(remove);

    EXPECT_EQ(Team->GetMember(extraMember->GetGUID()), nullptr);
    EXPECT_TRUE(ArenaAnswersPacketCapture::CommandResultsFor(Captain->GetSession()).empty());

    ArenaAnswersPacketCapture::Packets.clear();
    AddSkirmishQueue({ Captain }, 1);
    WorldPacket disband(CMSG_ARENA_TEAM_DISBAND, 4);
    disband << uint32(TEST_ARENA_TEAM_ID);
    Captain->GetSession()->HandleArenaTeamDisbandOpcode(disband);

    EXPECT_EQ(sArenaTeamMgr->GetArenaTeamById(TEST_ARENA_TEAM_ID), nullptr);
    auto const disbandResults = ArenaAnswersPacketCapture::CommandResultsFor(Captain->GetSession());
    ASSERT_EQ(disbandResults.size(), 1u);
    EXPECT_EQ(disbandResults[0].Action, uint32(ERR_ARENA_TEAM_QUIT_S));
    EXPECT_EQ(disbandResults[0].Error, 0u);
}

TEST_F(ArenaTeamAnswersTest, NonCaptainDisbandSendsPermissionsError)
{
    WorldPacket disband(CMSG_ARENA_TEAM_DISBAND, 4);
    disband << uint32(TEST_ARENA_TEAM_ID);
    Member->GetSession()->HandleArenaTeamDisbandOpcode(disband);

    EXPECT_NE(sArenaTeamMgr->GetArenaTeamById(TEST_ARENA_TEAM_ID), nullptr);
    auto const results = ArenaAnswersPacketCapture::CommandResultsFor(Member->GetSession());
    ASSERT_EQ(results.size(), 1u);
    EXPECT_EQ(results[0].Action, uint32(ERR_ARENA_TEAM_CREATE_S));
    EXPECT_EQ(results[0].Error, uint32(ERR_ARENA_TEAM_PERMISSIONS));
}

TEST_F(ArenaTeamAnswersTest, MissingTeamCommandsSendNotInTeamError)
{
    WorldPacket leave(CMSG_ARENA_TEAM_LEAVE, 4);
    leave << uint32(MISSING_ARENA_TEAM_ID);
    Outsider->GetSession()->HandleArenaTeamLeaveOpcode(leave);

    WorldPacket disband(CMSG_ARENA_TEAM_DISBAND, 4);
    disband << uint32(MISSING_ARENA_TEAM_ID);
    Outsider->GetSession()->HandleArenaTeamDisbandOpcode(disband);

    WorldPacket remove(CMSG_ARENA_TEAM_REMOVE, 4 + Member->GetName().size() + 1);
    remove << uint32(MISSING_ARENA_TEAM_ID) << Member->GetName();
    Outsider->GetSession()->HandleArenaTeamRemoveOpcode(remove);

    WorldPacket leader(CMSG_ARENA_TEAM_LEADER, 4 + Member->GetName().size() + 1);
    leader << uint32(MISSING_ARENA_TEAM_ID) << Member->GetName();
    Outsider->GetSession()->HandleArenaTeamLeaderOpcode(leader);

    auto const results = ArenaAnswersPacketCapture::CommandResultsFor(Outsider->GetSession());
    ASSERT_EQ(results.size(), 4u);
    for (ArenaCommandResult const& result : results)
    {
        EXPECT_EQ(result.Action, uint32(ERR_ARENA_TEAM_CREATE_S));
        EXPECT_EQ(result.Error, uint32(ERR_ARENA_TEAM_PLAYER_NOT_IN_TEAM));
    }
}
