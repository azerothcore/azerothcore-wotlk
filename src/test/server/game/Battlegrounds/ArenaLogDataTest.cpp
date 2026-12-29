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
#include "DatabaseEnv.h"
#include "Opcodes.h"
#include "ScriptDefines/AllBattlegroundScript.h"
#include "ScriptDefines/ArenaScript.h"
#include "ScriptDefines/ArenaTeamScript.h"
#include "ScriptDefines/FormulaScript.h"
#include "ScriptMgr.h"
#include "SharedDefines.h"
#include "WorldConfig.h"
#include "WorldPacket.h"
#include "IntegrationTestFixture.h"
#include <array>
#include <string>
#include <vector>

namespace
{
constexpr uint32 HORDE_TEAM_ID = 909001;
constexpr uint32 ALLIANCE_TEAM_ID = 909002;
constexpr uint32 HORDE_MMR = 1600;
constexpr uint32 ALLIANCE_MMR = 1400;

class TestArena : public Arena
{
public:
    void AddTestParticipant(Player* player)
    {
        m_Players[player->GetGUID()] = player;
    }
};

struct MemberUpdateCall
{
    ArenaTeam* Team = nullptr;
    ObjectGuid PlayerGuid;
    bool IsWinner = false;
    uint32 OpponentMMR = 0;
    int32 MMRChange = 0;
};

class MemberUpdateCaptureScript : public ArenaScript
{
public:
    MemberUpdateCaptureScript()
        : ArenaScript("ArenaLogDataMemberUpdateCapture", { ARENAHOOK_ON_BEFORE_TEAM_MEMBER_UPDATE }) { }

    bool OnBeforeArenaTeamMemberUpdate(ArenaTeam* team, Player* player, bool isWinner,
        uint32 opponentMatchmakerRating, int32 matchmakerChange) override
    {
        if (Active && player)
            Calls.push_back({ team, player->GetGUID(), isWinner, opponentMatchmakerRating, matchmakerChange });

        return true;
    }

    inline static MemberUpdateCaptureScript* Instance = nullptr;
    inline static bool Active = false;
    inline static std::vector<MemberUpdateCall> Calls;
};

struct ArenaTeamAccess : public ArenaTeam
{
    static ArenaTeam* Create(uint32 id, std::string const& name, uint32 rating)
    {
        ArenaTeam* team = new ArenaTeam();
        team->*(&ArenaTeamAccess::TeamId) = id;
        team->*(&ArenaTeamAccess::Type) = uint8(ARENA_TEAM_2v2);
        team->*(&ArenaTeamAccess::TeamName) = name;
        (team->*(&ArenaTeamAccess::Stats)).Rating = rating;
        return team;
    }
};

struct TeamLogInfo
{
    uint32 OldRating = 0;
    uint32 NewRating = 0;
    uint32 MatchmakerRating = 0;
    std::string Name;
};

struct ParsedArenaLog
{
    uint8 IsArena = 0;
    std::array<TeamLogInfo, PVP_TEAMS_COUNT> Teams{};
    uint8 Ended = 0;
    uint8 Winner = 0;
    uint32 ScoreCount = 0;
};

ParsedArenaLog ParsePvPLogData(WorldPacket& packet)
{
    ParsedArenaLog out;
    packet.rpos(0);
    packet >> out.IsArena;
    if (out.IsArena)
    {
        for (uint8 i = 0; i < PVP_TEAMS_COUNT; ++i)
            packet >> out.Teams[i].OldRating >> out.Teams[i].NewRating >> out.Teams[i].MatchmakerRating;

        for (uint8 i = 0; i < PVP_TEAMS_COUNT; ++i)
            packet >> out.Teams[i].Name;
    }

    packet >> out.Ended;
    if (out.Ended)
        packet >> out.Winner;

    packet >> out.ScoreCount;
    return out;
}

class RatingChangeOverrideScript : public FormulaScript
{
public:
    RatingChangeOverrideScript()
        : FormulaScript("ArenaLogDataRatingOverride", { FORMULAHOOK_ON_AFTER_ARENA_RATING_CALCULATION }) { }

    void OnAfterArenaRatingCalculation(Battleground* const /*bg*/, int32& /*winnerMatchmakerChange*/,
        int32& /*loserMatchmakerChange*/, int32& winnerChange, int32& loserChange) override
    {
        if (!Active)
            return;

        winnerChange = OverrideWinnerChange;
        loserChange = OverrideLoserChange;
    }

    inline static RatingChangeOverrideScript* Instance = nullptr;
    inline static bool Active = false;
    inline static int32 OverrideWinnerChange = 0;
    inline static int32 OverrideLoserChange = 0;
};

class ArenaLogDataTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        if (!RatingChangeOverrideScript::Instance)
            RatingChangeOverrideScript::Instance = new RatingChangeOverrideScript();

        if (!MemberUpdateCaptureScript::Instance)
            MemberUpdateCaptureScript::Instance = new MemberUpdateCaptureScript();

        ScriptRegistry<ArenaScript>::InitEnabledHooksIfNeeded(ARENAHOOK_END);
        ScriptRegistry<ArenaTeamScript>::InitEnabledHooksIfNeeded(ARENATEAMHOOK_END);
        ScriptRegistry<BGScript>::InitEnabledHooksIfNeeded(ALLBATTLEGROUNDHOOK_END);
        ScriptRegistry<FormulaScript>::InitEnabledHooksIfNeeded(FORMULAHOOK_END);

        ON_CALL(*GetWorldMock(), getFloatConfig(CONFIG_ARENA_WIN_RATING_MODIFIER_1)).WillByDefault(Return(48.0f));
        ON_CALL(*GetWorldMock(), getFloatConfig(CONFIG_ARENA_WIN_RATING_MODIFIER_2)).WillByDefault(Return(24.0f));
        ON_CALL(*GetWorldMock(), getFloatConfig(CONFIG_ARENA_LOSE_RATING_MODIFIER)).WillByDefault(Return(24.0f));
        ON_CALL(*GetWorldMock(), getFloatConfig(CONFIG_ARENA_MATCHMAKER_RATING_MODIFIER)).WillByDefault(Return(24.0f));

        CharacterDatabase.InitPreparedStatementSizesForTest(MAX_CHARACTERDATABASE_STATEMENTS, 32);
        DrainQueuedSql();
    }

    void TearDown() override
    {
        RatingChangeOverrideScript::Active = false;
        MemberUpdateCaptureScript::Active = false;
        MemberUpdateCaptureScript::Calls.clear();

        RemoveTeam(HORDE_TEAM_ID);
        RemoveTeam(ALLIANCE_TEAM_ID);

        DrainQueuedSql();
        IntegrationTestFixture::TearDown();
    }

    static void DrainQueuedSql()
    {
        while (SQLOperation* op = CharacterDatabase.PopQueuedOperationForTest())
            delete op;
    }

    static void RemoveTeam(uint32 id)
    {
        if (ArenaTeam* team = sArenaTeamMgr->GetArenaTeamById(id))
        {
            sArenaTeamMgr->RemoveArenaTeam(id);
            delete team;
        }
    }

    static ArenaTeam* AddTeam(uint32 id, std::string const& name, uint32 rating)
    {
        ArenaTeam* team = ArenaTeamAccess::Create(id, name, rating);
        sArenaTeamMgr->AddArenaTeam(team);
        return team;
    }

    TestPlayer* AddTeamMember(ArenaTeam* team, ObjectGuid::LowType guidLow, std::string const& name,
        TeamId bgTeam, uint16 personalRating, uint16 mmr)
    {
        TestPlayer* player = CreateTestPlayer(guidLow, name);
        player->SetName(name);
        player->SetBattlegroundId(1, BATTLEGROUND_AA, 0, true, false, bgTeam);
        player->SetInArenaTeam(team->GetId(), team->GetSlot(), team->GetType());
        team->GetMembers().push_back({ player->GetGUID(), name, CLASS_WARRIOR, 0, 0, 0, 0, personalRating, mmr, mmr });
        return player;
    }

    WorldPacket RunRatedMatch(TeamId winner, uint32 hordeMMR, uint32 allianceMMR,
        uint32 startTimeMs = 2 * MINUTE * IN_MILLISECONDS)
    {
        TestArena arena;
        arena.SetBgTypeID(BATTLEGROUND_AA);
        arena.SetArenaorBGType(true);
        arena.SetArenaType(ARENA_TYPE_2v2);
        arena.SetRated(true);
        arena.SetBgMap(reinterpret_cast<BattlegroundMap*>(GetTestMap()));
        arena.SetArenaTeamIdForTeam(TEAM_HORDE, HORDE_TEAM_ID);
        arena.SetArenaTeamIdForTeam(TEAM_ALLIANCE, ALLIANCE_TEAM_ID);
        arena.SetArenaMatchmakerRating(TEAM_HORDE, hordeMMR);
        arena.SetArenaMatchmakerRating(TEAM_ALLIANCE, allianceMMR);
        arena.SetStatus(STATUS_IN_PROGRESS);
        arena.SetStartTime(startTimeMs);

        static_cast<Battleground&>(arena).EndBattleground(winner);

        WorldPacket packet;
        arena.BuildPvPLogDataPacket(packet);
        arena.SetBgMap(nullptr);
        return packet;
    }
};
}

// cppcheck-suppress syntaxError
TEST_F(ArenaLogDataTest, RatedMatchSendsOldAndNewRatings)
{
    ArenaTeam* hordeTeam = AddTeam(HORDE_TEAM_ID, "Green Team", 1450);
    ArenaTeam* allianceTeam = AddTeam(ALLIANCE_TEAM_ID, "Gold Team", 1500);

    WorldPacket packet = RunRatedMatch(TEAM_ALLIANCE, HORDE_MMR, ALLIANCE_MMR);
    ParsedArenaLog log = ParsePvPLogData(packet);

    ASSERT_EQ(packet.GetOpcode(), MSG_PVP_LOG_DATA);
    EXPECT_EQ(log.IsArena, 1u);
    EXPECT_EQ(log.Ended, 1u);
    EXPECT_EQ(log.Winner, uint8(PVP_TEAM_ALLIANCE));

    // Horde team (slot 0) lost
    EXPECT_EQ(log.Teams[PVP_TEAM_HORDE].Name, "Green Team");
    EXPECT_EQ(log.Teams[PVP_TEAM_HORDE].OldRating, 1450u);
    EXPECT_EQ(log.Teams[PVP_TEAM_HORDE].NewRating, hordeTeam->GetRating());
    EXPECT_LT(log.Teams[PVP_TEAM_HORDE].NewRating, 1450u);
    EXPECT_EQ(log.Teams[PVP_TEAM_HORDE].MatchmakerRating, HORDE_MMR);

    // Alliance team (slot 1) won
    EXPECT_EQ(log.Teams[PVP_TEAM_ALLIANCE].Name, "Gold Team");
    EXPECT_EQ(log.Teams[PVP_TEAM_ALLIANCE].OldRating, 1500u);
    EXPECT_EQ(log.Teams[PVP_TEAM_ALLIANCE].NewRating, allianceTeam->GetRating());
    EXPECT_GT(log.Teams[PVP_TEAM_ALLIANCE].NewRating, 1500u);
    EXPECT_EQ(log.Teams[PVP_TEAM_ALLIANCE].MatchmakerRating, ALLIANCE_MMR);
}

TEST_F(ArenaLogDataTest, RatingLossClampsPostMatchRatingAtZero)
{
    ArenaTeam* hordeTeam = AddTeam(HORDE_TEAM_ID, "Low Rating", 5);
    ArenaTeam* allianceTeam = AddTeam(ALLIANCE_TEAM_ID, "Winners", 100);

    WorldPacket packet = RunRatedMatch(TEAM_ALLIANCE, 100, 100);
    ParsedArenaLog log = ParsePvPLogData(packet);

    EXPECT_EQ(hordeTeam->GetRating(), 0u);
    EXPECT_EQ(log.Teams[PVP_TEAM_HORDE].OldRating, 5u);
    EXPECT_EQ(log.Teams[PVP_TEAM_HORDE].NewRating, 0u);
    EXPECT_EQ(log.Teams[PVP_TEAM_ALLIANCE].OldRating, 100u);
    EXPECT_EQ(log.Teams[PVP_TEAM_ALLIANCE].NewRating, allianceTeam->GetRating());
}

TEST_F(ArenaLogDataTest, DrawAssignsTeamsToOwnSlotsAndClampsRatingAtZero)
{
    ArenaTeam* hordeTeam = AddTeam(HORDE_TEAM_ID, "Green Squad", 1500);
    ArenaTeam* allianceTeam = AddTeam(ALLIANCE_TEAM_ID, "Gold Squad", 10);
    TestPlayer* hordePlayer = AddTeamMember(hordeTeam, 909101, "HordePlayer", TEAM_HORDE, 1500, HORDE_MMR);
    TestPlayer* alliancePlayer = AddTeamMember(allianceTeam, 909102, "AlliancePlayer",
        TEAM_ALLIANCE, 1500, ALLIANCE_MMR);

    MemberUpdateCaptureScript::Calls.clear();
    MemberUpdateCaptureScript::Active = true;

    TestArena arena;
    arena.SetBgTypeID(BATTLEGROUND_AA);
    arena.SetArenaorBGType(true);
    arena.SetArenaType(ARENA_TYPE_2v2);
    arena.SetRated(true);
    arena.SetBgMap(reinterpret_cast<BattlegroundMap*>(GetTestMap()));
    arena.SetArenaTeamIdForTeam(TEAM_HORDE, HORDE_TEAM_ID);
    arena.SetArenaTeamIdForTeam(TEAM_ALLIANCE, ALLIANCE_TEAM_ID);
    arena.SetArenaMatchmakerRating(TEAM_HORDE, HORDE_MMR);
    arena.SetArenaMatchmakerRating(TEAM_ALLIANCE, ALLIANCE_MMR);
    arena.SetStatus(STATUS_IN_PROGRESS);
    arena.SetStartTime(46 * MINUTE * IN_MILLISECONDS);
    arena.AddTestParticipant(hordePlayer);
    arena.AddTestParticipant(alliancePlayer);

    arena.Update(BATTLEGROUND_UPDATE_INTERVAL);

    EXPECT_EQ(arena.GetStatus(), STATUS_WAIT_LEAVE);

    WorldPacket packet;
    arena.BuildPvPLogDataPacket(packet);
    arena.SetBgMap(nullptr);

    ParsedArenaLog log = ParsePvPLogData(packet);

    EXPECT_EQ(log.Ended, 1u);
    EXPECT_EQ(log.Winner, uint8(PVP_TEAM_NEUTRAL));

    // Horde team belongs in PVP_TEAM_HORDE (0)
    EXPECT_EQ(log.Teams[PVP_TEAM_HORDE].Name, "Green Squad");
    EXPECT_EQ(log.Teams[PVP_TEAM_HORDE].OldRating, 1500u);
    EXPECT_EQ(log.Teams[PVP_TEAM_HORDE].NewRating, 1484u);
    EXPECT_EQ(hordeTeam->GetRating(), 1484u);
    EXPECT_EQ(log.Teams[PVP_TEAM_HORDE].MatchmakerRating, HORDE_MMR);

    // Alliance team belongs in PVP_TEAM_ALLIANCE (1), clamped at 0 from 10 - 16
    EXPECT_EQ(log.Teams[PVP_TEAM_ALLIANCE].Name, "Gold Squad");
    EXPECT_EQ(log.Teams[PVP_TEAM_ALLIANCE].OldRating, 10u);
    EXPECT_EQ(log.Teams[PVP_TEAM_ALLIANCE].NewRating, 0u);
    EXPECT_EQ(allianceTeam->GetRating(), 0u);
    EXPECT_EQ(log.Teams[PVP_TEAM_ALLIANCE].MatchmakerRating, ALLIANCE_MMR);

    // Each team's participant loses personal rating and counts the match once
    ArenaTeamMember* hordeMember = hordeTeam->GetMember(hordePlayer->GetGUID());
    ArenaTeamMember* allianceMember = allianceTeam->GetMember(alliancePlayer->GetGUID());
    ASSERT_NE(hordeMember, nullptr);
    ASSERT_NE(allianceMember, nullptr);
    EXPECT_LT(hordeMember->PersonalRating, 1500u);
    EXPECT_EQ(hordeMember->WeekGames, 1u);
    EXPECT_EQ(hordeMember->SeasonGames, 1u);
    EXPECT_EQ(hordeMember->WeekWins, 0u);
    EXPECT_LT(allianceMember->PersonalRating, 1500u);
    EXPECT_EQ(allianceMember->WeekGames, 1u);
    EXPECT_EQ(allianceMember->SeasonGames, 1u);
    EXPECT_EQ(allianceMember->WeekWins, 0u);

    // OnBeforeArenaTeamMemberUpdate receives each player's own team and opponent MMR
    ASSERT_EQ(MemberUpdateCaptureScript::Calls.size(), 2u);
    bool sawHorde = false;
    bool sawAlliance = false;
    for (MemberUpdateCall const& call : MemberUpdateCaptureScript::Calls)
    {
        if (call.PlayerGuid == hordePlayer->GetGUID())
        {
            sawHorde = true;
            EXPECT_EQ(call.Team, hordeTeam);
            EXPECT_FALSE(call.IsWinner);
            EXPECT_EQ(call.OpponentMMR, ALLIANCE_MMR);
            EXPECT_EQ(call.MMRChange, 0);
        }
        else if (call.PlayerGuid == alliancePlayer->GetGUID())
        {
            sawAlliance = true;
            EXPECT_EQ(call.Team, allianceTeam);
            EXPECT_FALSE(call.IsWinner);
            EXPECT_EQ(call.OpponentMMR, HORDE_MMR);
            EXPECT_EQ(call.MMRChange, 0);
        }
    }
    EXPECT_TRUE(sawHorde);
    EXPECT_TRUE(sawAlliance);
}

TEST_F(ArenaLogDataTest, DrawRanksTeamsByNewRatings)
{
    ArenaTeam* hordeTeam = AddTeam(HORDE_TEAM_ID, "Green Team", 1500);
    ArenaTeam* allianceTeam = AddTeam(ALLIANCE_TEAM_ID, "Gold Team", 1500);

    RunRatedMatch(TEAM_NEUTRAL, HORDE_MMR, ALLIANCE_MMR);

    EXPECT_EQ(hordeTeam->GetRating(), allianceTeam->GetRating());
    EXPECT_EQ(hordeTeam->GetStats().Rank, 1u);
    EXPECT_EQ(allianceTeam->GetStats().Rank, 1u);
}

TEST_F(ArenaLogDataTest, WinnerRanksAboveBeatenTeam)
{
    ArenaTeam* hordeTeam = AddTeam(HORDE_TEAM_ID, "Green Team", 1520);
    ArenaTeam* allianceTeam = AddTeam(ALLIANCE_TEAM_ID, "Gold Team", 1500);

    RunRatedMatch(TEAM_ALLIANCE, HORDE_MMR, ALLIANCE_MMR);

    ASSERT_GT(allianceTeam->GetRating(), hordeTeam->GetRating());
    EXPECT_EQ(allianceTeam->GetStats().Rank, 1u);
    EXPECT_EQ(hordeTeam->GetStats().Rank, 2u);
}

TEST_F(ArenaLogDataTest, ShortMatchKeepsWinnerRatingUnchanged)
{
    ArenaTeam* hordeTeam = AddTeam(HORDE_TEAM_ID, "Green Team", 1500);
    ArenaTeam* allianceTeam = AddTeam(ALLIANCE_TEAM_ID, "Gold Team", 1500);

    // Below the 15-second valid-match threshold
    WorldPacket packet = RunRatedMatch(TEAM_ALLIANCE, 1500, 1500, 5 * IN_MILLISECONDS);
    ParsedArenaLog log = ParsePvPLogData(packet);

    EXPECT_EQ(allianceTeam->GetRating(), 1500u);
    EXPECT_EQ(allianceTeam->GetStats().Rank, 0u);
    EXPECT_EQ(log.Teams[PVP_TEAM_ALLIANCE].OldRating, 1500u);
    EXPECT_EQ(log.Teams[PVP_TEAM_ALLIANCE].NewRating, 1500u);
    EXPECT_EQ(log.Teams[PVP_TEAM_HORDE].OldRating, 1500u);
    EXPECT_EQ(log.Teams[PVP_TEAM_HORDE].NewRating, hordeTeam->GetRating());
    EXPECT_LT(log.Teams[PVP_TEAM_HORDE].NewRating, 1500u);
}

TEST_F(ArenaLogDataTest, FormulaScriptOverrideReflectsInPostMatchRatings)
{
    AddTeam(HORDE_TEAM_ID, "Green Team", 1450);
    AddTeam(ALLIANCE_TEAM_ID, "Gold Team", 1500);

    RatingChangeOverrideScript::OverrideWinnerChange = 25;
    RatingChangeOverrideScript::OverrideLoserChange = -20;
    RatingChangeOverrideScript::Active = true;

    WorldPacket packet = RunRatedMatch(TEAM_ALLIANCE, 1500, 1500);
    ParsedArenaLog log = ParsePvPLogData(packet);

    EXPECT_EQ(log.Teams[PVP_TEAM_ALLIANCE].OldRating, 1500u);
    EXPECT_EQ(log.Teams[PVP_TEAM_ALLIANCE].NewRating, 1525u);
    EXPECT_EQ(log.Teams[PVP_TEAM_HORDE].OldRating, 1450u);
    EXPECT_EQ(log.Teams[PVP_TEAM_HORDE].NewRating, 1430u);
}
