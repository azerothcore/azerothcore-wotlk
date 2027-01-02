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
#include "Arena.h"
#include "ArenaTeam.h"
#include "ArenaTeamMgr.h"
#include "BattlegroundMgr.h"
#include "BattlegroundQueue.h"
#include "DatabaseEnv.h"
#include "ObjectAccessor.h"
#include "Opcodes.h"
#include "ScriptDefines/AllBattlegroundScript.h"
#include "ScriptDefines/ArenaScript.h"
#include "ScriptDefines/ArenaTeamScript.h"
#include "ScriptMgr.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include <memory>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace
{
constexpr uint32 TEST_ARENA_TEAM_ID = 907001;
constexpr uint32 GONE_ARENA_TEAM_ID = 907002;
constexpr uint32 OTHER_GONE_ARENA_TEAM_ID = 907003;
constexpr uint32 TEST_ARENA_INSTANCE_ID = 907004;
constexpr uint32 TEST_TEAM_RATING = 1600;

class TestArena : public Arena
{
};

// Opens the protected fields, so the tests can use plain ArenaTeam objects: the disband handler deletes
// them through ArenaTeam, which has no virtual destructor.
struct ArenaTeamAccess : public ArenaTeam
{
    static ArenaTeam* Create(uint32 id, Player* captain)
    {
        ArenaTeam* team = new ArenaTeam();
        team->*(&ArenaTeamAccess::TeamId) = id;
        team->*(&ArenaTeamAccess::Type) = uint8(ARENA_TEAM_2v2);
        team->*(&ArenaTeamAccess::TeamName) = "Test Team";
        team->*(&ArenaTeamAccess::CaptainGuid) = captain->GetGUID();
        (team->*(&ArenaTeamAccess::Stats)).Rating = TEST_TEAM_RATING;
        return team;
    }
};

// Arena team ids of the winner and the loser in each queued arena fight log, other operations are dropped
std::vector<std::pair<uint32, uint32>> DrainArenaFightLogs()
{
    std::vector<std::pair<uint32, uint32>> fights;
    while (SQLOperation* op = CharacterDatabase.PopQueuedOperationForTest())
    {
        std::unique_ptr<SQLOperation> owner(op);
        auto* task = dynamic_cast<TransactionTask*>(op);
        if (!task)
            continue;

        for (SQLElementData const& elem : task->GetTransactionForTest()->GetQueriesForTest())
        {
            if (elem.type != SQL_ELEMENT_PREPARED)
                continue;

            PreparedStatementBase const* stmt = std::get<PreparedStatementBase*>(elem.element);
            if (stmt->GetIndex() != CHAR_INS_ARENA_LOG_FIGHT)
                continue;

            fights.emplace_back(std::get<uint32>(stmt->GetParameters()[3].data),
                std::get<uint32>(stmt->GetParameters()[4].data));
        }
    }

    return fights;
}

class ArenaDisbandedTeamTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        ScriptRegistry<ArenaScript>::InitEnabledHooksIfNeeded(ARENAHOOK_END);
        ScriptRegistry<ArenaTeamScript>::InitEnabledHooksIfNeeded(ARENATEAMHOOK_END);
        ScriptRegistry<BGScript>::InitEnabledHooksIfNeeded(ALLBATTLEGROUNDHOOK_END);

        CharacterDatabase.InitPreparedStatementSizesForTest(MAX_CHARACTERDATABASE_STATEMENTS, 32);
        DrainArenaFightLogs();

        Captain = CreateMemberPlayer(90711, "Captain");
        Member = CreateMemberPlayer(90712, "Member");

        ArenaTeam* team = ArenaTeamAccess::Create(TEST_ARENA_TEAM_ID, Captain);
        AddTestMember(team, Captain);
        AddTestMember(team, Member);
        sArenaTeamMgr->AddArenaTeam(team);
    }

    void TearDown() override
    {
        for (std::unique_ptr<GroupQueueInfo> const& ginfo : _queued)
            for (ObjectGuid const& guid : ginfo->Players)
                ArenaQueue().m_QueuedPlayers.erase(guid);
        _queued.clear();

        if (ArenaTeam* team = GetTeam())
        {
            sArenaTeamMgr->RemoveArenaTeam(TEST_ARENA_TEAM_ID);
            delete team;
        }

        ObjectAccessor::RemoveObject<Player>(Captain);
        ObjectAccessor::RemoveObject<Player>(Member);

        DrainArenaFightLogs();
        IntegrationTestFixture::TearDown();
    }

    static ArenaTeam* GetTeam() { return sArenaTeamMgr->GetArenaTeamById(TEST_ARENA_TEAM_ID); }

    static BattlegroundQueue& ArenaQueue()
    {
        return sBattlegroundMgr->GetBattlegroundQueue(BattlegroundMgr::BGQueueTypeId(BATTLEGROUND_AA, ARENA_TYPE_2v2));
    }

    void AddToArenaQueue(Player* player, uint32 invitedInstanceId)
    {
        auto ginfo = std::make_unique<GroupQueueInfo>();
        ginfo->IsInvitedToBGInstanceGUID = invitedInstanceId;
        ginfo->BgTypeId = BATTLEGROUND_AA;
        ginfo->ArenaType = ARENA_TYPE_2v2;
        ginfo->IsRated = true;
        ginfo->ArenaTeamId = TEST_ARENA_TEAM_ID;
        ginfo->Players.emplace(player->GetGUID());
        ArenaQueue().m_QueuedPlayers[player->GetGUID()] = ginfo.get();
        _queued.push_back(std::move(ginfo));
    }

    // A rated 2v2 that ran for a minute, long enough to count for rating
    static void EndRatedArena(uint32 allianceTeamId, uint32 hordeTeamId, TeamId winner)
    {
        TestArena arena;
        arena.SetBgTypeID(BATTLEGROUND_AA);
        arena.SetArenaorBGType(true);
        arena.SetArenaType(ARENA_TYPE_2v2);
        arena.SetRated(true);
        arena.SetArenaTeamIdForTeam(TEAM_ALLIANCE, allianceTeamId);
        arena.SetArenaTeamIdForTeam(TEAM_HORDE, hordeTeamId);
        arena.SetStatus(STATUS_IN_PROGRESS);
        arena.SetStartTime(MINUTE * IN_MILLISECONDS);

        // Arena keeps its override private
        static_cast<Battleground&>(arena).EndBattleground(winner);

        EXPECT_EQ(arena.GetStatus(), STATUS_WAIT_LEAVE);
    }

    static void ExpectTeamUnrated()
    {
        ArenaTeam* team = GetTeam();
        ASSERT_NE(team, nullptr);
        EXPECT_EQ(team->GetRating(), TEST_TEAM_RATING);
        EXPECT_EQ(team->GetStats().WeekGames, 0u);
        EXPECT_EQ(team->GetStats().SeasonGames, 0u);
        EXPECT_EQ(team->GetPreviousOpponents(), GONE_ARENA_TEAM_ID);
    }

    void RequestDisband()
    {
        WorldPacket packet(CMSG_ARENA_TEAM_DISBAND, 4);
        packet << uint32(TEST_ARENA_TEAM_ID);
        Captain->GetSession()->HandleArenaTeamDisbandOpcode(packet);
    }

    TestPlayer* Captain = nullptr;
    TestPlayer* Member = nullptr;

private:
    TestPlayer* CreateMemberPlayer(ObjectGuid::LowType guidLow, std::string const& name)
    {
        TestPlayer* player = CreateTestPlayer(guidLow, name);
        player->SetName(name);
        ObjectAccessor::AddObject<Player>(player);
        return player;
    }

    static void AddTestMember(ArenaTeam* team, Player* player)
    {
        ArenaTeamMember member{};
        member.Guid = player->GetGUID();
        member.Name = player->GetName();
        team->GetMembers().push_back(member);
    }

    std::vector<std::unique_ptr<GroupQueueInfo>> _queued;
};
}

using ArenaFights = std::vector<std::pair<uint32, uint32>>;

// cppcheck-suppress syntaxError
TEST_F(ArenaDisbandedTeamTest, WinnerStaysUnratedWhenLoserIsGone)
{
    EndRatedArena(TEST_ARENA_TEAM_ID, GONE_ARENA_TEAM_ID, TEAM_ALLIANCE);

    ExpectTeamUnrated();
    EXPECT_EQ(DrainArenaFightLogs(), (ArenaFights{ { TEST_ARENA_TEAM_ID, GONE_ARENA_TEAM_ID } }));
}

TEST_F(ArenaDisbandedTeamTest, LoserStaysUnratedWhenWinnerIsGone)
{
    EndRatedArena(TEST_ARENA_TEAM_ID, GONE_ARENA_TEAM_ID, TEAM_HORDE);

    ExpectTeamUnrated();
    EXPECT_EQ(DrainArenaFightLogs(), (ArenaFights{ { GONE_ARENA_TEAM_ID, TEST_ARENA_TEAM_ID } }));
}

TEST_F(ArenaDisbandedTeamTest, DrawStaysUnratedWhenOneTeamIsGone)
{
    EndRatedArena(TEST_ARENA_TEAM_ID, GONE_ARENA_TEAM_ID, TEAM_NEUTRAL);

    ExpectTeamUnrated();
}

TEST_F(ArenaDisbandedTeamTest, ArenaEndsWhenBothTeamsAreGone)
{
    EndRatedArena(OTHER_GONE_ARENA_TEAM_ID, GONE_ARENA_TEAM_ID, TEAM_ALLIANCE);

    EXPECT_EQ(DrainArenaFightLogs(), (ArenaFights{ { OTHER_GONE_ARENA_TEAM_ID, GONE_ARENA_TEAM_ID } }));
}

TEST_F(ArenaDisbandedTeamTest, CannotDisbandWhileAnotherMemberIsInvited)
{
    AddToArenaQueue(Member, TEST_ARENA_INSTANCE_ID);

    RequestDisband();

    ASSERT_NE(GetTeam(), nullptr);
    EXPECT_EQ(GetTeam()->GetMembersSize(), 2u);
}

TEST_F(ArenaDisbandedTeamTest, CanDisbandWhenNoMemberIsInvited)
{
    AddToArenaQueue(Member, 0);

    RequestDisband();

    EXPECT_EQ(GetTeam(), nullptr);
}
