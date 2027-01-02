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
#include "ObjectAccessor.h"
#include "Opcodes.h"
#include "Player.h"
#include "ScriptDefines/AllBattlegroundScript.h"
#include "ScriptDefines/ArenaTeamScript.h"
#include "ScriptDefines/ServerScript.h"
#include "ScriptMgr.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include <string>
#include <utility>
#include <vector>

namespace
{
constexpr uint32 TEST_ARENA_TEAM_ID = 906001;
constexpr uint32 OTHER_ARENA_TEAM_ID = 906002;
constexpr uint32 TEST_ARENA_INSTANCE_ID = 906003;

struct ArenaCommandResult
{
    uint32 Action = 0;
    std::string Team;
    std::string Player;
    uint32 Error = 0;
};

class ArenaTeamPacketCapture : public ServerScript
{
public:
    ArenaTeamPacketCapture() : ServerScript("ArenaTeamMemberChecksCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (!Active)
            return;

        if (packet.GetOpcode() == SMSG_ARENA_TEAM_COMMAND_RESULT)
        {
            WorldPacket copy(packet);
            ArenaCommandResult result;
            copy >> result.Action >> result.Team >> result.Player >> result.Error;
            Results.emplace_back(session, result);
        }
        else if (packet.GetOpcode() == SMSG_ARENA_TEAM_EVENT)
            Events.push_back(session);
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new ArenaTeamPacketCapture();
    }

    static std::vector<ArenaCommandResult> ResultsFor(WorldSession* session)
    {
        std::vector<ArenaCommandResult> results;
        for (auto const& [sentTo, result] : Results)
        {
            if (sentTo == session)
                results.push_back(result);
        }

        return results;
    }

    inline static ArenaTeamPacketCapture* Instance = nullptr;
    inline static bool Active = false;
    inline static std::vector<std::pair<WorldSession*, ArenaCommandResult>> Results;
    inline static std::vector<WorldSession*> Events;
};

void DrainQueuedCharacterOperations()
{
    while (SQLOperation* op = CharacterDatabase.PopQueuedOperationForTest())
        delete op;
}

class TestArenaTeam : public ArenaTeam
{
public:
    TestArenaTeam(uint32 id, Player* captain)
    {
        TeamId = id;
        Type = ARENA_TEAM_2v2;
        TeamName = "Test Team";
        CaptainGuid = captain->GetGUID();
        AddTestMember(captain);
    }

    void AddTestMember(Player* player)
    {
        ArenaTeamMember member;
        member.Guid = player->GetGUID();
        member.Name = player->GetName();
        member.Class = player->getClass();
        member.WeekGames = 0;
        member.WeekWins = 0;
        member.SeasonGames = 0;
        member.SeasonWins = 0;
        member.PersonalRating = 0;
        member.MatchMakerRating = 1500;
        member.MaxMMR = 1500;
        Members.push_back(member);
        player->SetInArenaTeam(GetId(), GetSlot(), GetType());
    }
};

class ArenaTeamMemberChecksTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        ArenaTeamPacketCapture::EnsureRegistered();
        // The arena team slot lookups fire arena team hooks, the registry must be sized first
        ScriptRegistry<ArenaTeamScript>::InitEnabledHooksIfNeeded(ARENATEAMHOOK_END);
        // So do AddBattleground and ~Battleground for the BG hooks
        ScriptRegistry<BGScript>::InitEnabledHooksIfNeeded(ALLBATTLEGROUNDHOOK_END);

        CharacterDatabase.InitPreparedStatementSizesForTest(MAX_CHARACTERDATABASE_STATEMENTS, 32);
        DrainQueuedCharacterOperations();

        Captain = CreateNamedPlayer(90611, "Captain");
        Member = CreateNamedPlayer(90612, "Member");
        Outsider = CreateNamedPlayer(90613, "Outsider");

        Team = new TestArenaTeam(TEST_ARENA_TEAM_ID, Captain);
        Team->AddTestMember(Member);
        sArenaTeamMgr->AddArenaTeam(Team);

        ArenaTeamPacketCapture::Results.clear();
        ArenaTeamPacketCapture::Events.clear();
        ArenaTeamPacketCapture::Active = true;
    }

    void TearDown() override
    {
        ArenaTeamPacketCapture::Active = false;
        ArenaTeamPacketCapture::Results.clear();
        ArenaTeamPacketCapture::Events.clear();

        BattlegroundQueue& queue = ArenaQueue();
        for (GroupQueueInfo* ginfo : _queued)
        {
            for (ObjectGuid const& guid : ginfo->Players)
                queue.m_QueuedPlayers.erase(guid);
            delete ginfo;
        }
        _queued.clear();

        sArenaTeamMgr->RemoveArenaTeam(TEST_ARENA_TEAM_ID);
        delete Team;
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
        ObjectAccessor::AddObject<Player>(player);
        // The remove request finds the member by name through the character cache
        sCharacterCache->AddCharacterCacheEntry(player->GetGUID(), guidLow, name, GENDER_MALE, RACE_HUMAN,
            CLASS_WARRIOR, 80);
        _added.push_back(player);
        return player;
    }

    static BattlegroundQueue& ArenaQueue()
    {
        return sBattlegroundMgr->GetBattlegroundQueue(BattlegroundMgr::BGQueueTypeId(BATTLEGROUND_AA, ARENA_TYPE_2v2));
    }

    // The player holds an arena invite for the team's bracket
    void AddInvitedToArenaQueue(Player* player)
    {
        auto* ginfo = new GroupQueueInfo();
        ginfo->IsInvitedToBGInstanceGUID = 1;
        ginfo->BgTypeId = BATTLEGROUND_AA;
        ginfo->ArenaType = ARENA_TYPE_2v2;
        ginfo->IsRated = true;
        ginfo->ArenaTeamId = TEST_ARENA_TEAM_ID;
        ginfo->Players.emplace(player->GetGUID());
        ArenaQueue().m_QueuedPlayers[player->GetGUID()] = ginfo;
        _queued.push_back(ginfo);
    }

    TestPlayer* Captain = nullptr;
    TestPlayer* Member = nullptr;
    TestPlayer* Outsider = nullptr;
    TestArenaTeam* Team = nullptr;

private:
    std::vector<TestPlayer*> _added;
    std::vector<GroupQueueInfo*> _queued;
};
}

// A leave request for a team the player is not on changes nothing and tells the player so
// cppcheck-suppress syntaxError
TEST_F(ArenaTeamMemberChecksTest, NonMemberCannotLeaveTeam)
{
    Outsider->SetInArenaTeam(OTHER_ARENA_TEAM_ID, Team->GetSlot(), ARENA_TEAM_2v2);

    WorldPacket packet(CMSG_ARENA_TEAM_LEAVE, 4);
    packet << uint32(TEST_ARENA_TEAM_ID);
    Outsider->GetSession()->HandleArenaTeamLeaveOpcode(packet);

    EXPECT_EQ(Team->GetMembersSize(), 2u);
    EXPECT_EQ(Outsider->GetArenaTeamId(Team->GetSlot()), OTHER_ARENA_TEAM_ID);
    EXPECT_TRUE(ArenaTeamPacketCapture::Events.empty());

    auto const results = ArenaTeamPacketCapture::ResultsFor(Outsider->GetSession());
    ASSERT_EQ(results.size(), 1u);
    EXPECT_EQ(results[0].Action, uint32(ERR_ARENA_TEAM_QUIT_S));
    EXPECT_EQ(results[0].Error, uint32(ERR_ARENA_TEAM_PLAYER_NOT_IN_TEAM));
}

// The captain cannot remove a member who holds an arena invite
// cppcheck-suppress syntaxError
TEST_F(ArenaTeamMemberChecksTest, CaptainCannotRemoveInvitedMember)
{
    AddInvitedToArenaQueue(Member);

    WorldPacket packet(CMSG_ARENA_TEAM_REMOVE, 4 + Member->GetName().size() + 1);
    packet << uint32(TEST_ARENA_TEAM_ID);
    packet << Member->GetName();
    Captain->GetSession()->HandleArenaTeamRemoveOpcode(packet);

    EXPECT_NE(Team->GetMember(Member->GetGUID()), nullptr);
    EXPECT_EQ(Member->GetArenaTeamId(Team->GetSlot()), TEST_ARENA_TEAM_ID);
    EXPECT_TRUE(ArenaTeamPacketCapture::Events.empty());

    auto const results = ArenaTeamPacketCapture::ResultsFor(Captain->GetSession());
    ASSERT_EQ(results.size(), 1u);
    EXPECT_EQ(results[0].Action, uint32(ERR_ARENA_TEAM_QUIT_S));
    EXPECT_EQ(results[0].Error, uint32(ERR_ARENA_TEAMS_LOCKED));
}

// The captain's own arena invite does not stop the removal of a member who is not queued
// cppcheck-suppress syntaxError
TEST_F(ArenaTeamMemberChecksTest, InvitedCaptainCanRemoveMemberNotQueued)
{
    AddInvitedToArenaQueue(Captain);

    WorldPacket packet(CMSG_ARENA_TEAM_REMOVE, 4 + Member->GetName().size() + 1);
    packet << uint32(TEST_ARENA_TEAM_ID);
    packet << Member->GetName();
    Captain->GetSession()->HandleArenaTeamRemoveOpcode(packet);

    EXPECT_EQ(Team->GetMember(Member->GetGUID()), nullptr);
    EXPECT_EQ(Member->GetArenaTeamId(Team->GetSlot()), 0u);
    EXPECT_TRUE(ArenaTeamPacketCapture::ResultsFor(Captain->GetSession()).empty());
}

// The captain cannot remove a member who accepted the arena invite and is still loading into the arena
// cppcheck-suppress syntaxError
TEST_F(ArenaTeamMemberChecksTest, CaptainCannotRemoveMemberLoadingIntoArena)
{
    // ~Battleground deregisters the instance
    Battleground arena;
    arena.SetBgTypeID(BATTLEGROUND_AA);
    arena.SetInstanceID(TEST_ARENA_INSTANCE_ID);
    arena.SetArenaorBGType(true);
    sBattlegroundMgr->AddBattleground(&arena);
    Member->SetBattlegroundId(TEST_ARENA_INSTANCE_ID, BATTLEGROUND_AA, 0, true, false, TEAM_ALLIANCE);
    Member->RemoveFromWorld();
    ASSERT_FALSE(Member->IsInWorld());

    WorldPacket packet(CMSG_ARENA_TEAM_REMOVE, 4 + Member->GetName().size() + 1);
    packet << uint32(TEST_ARENA_TEAM_ID);
    packet << Member->GetName();
    Captain->GetSession()->HandleArenaTeamRemoveOpcode(packet);

    EXPECT_NE(Team->GetMember(Member->GetGUID()), nullptr);
    EXPECT_EQ(Member->GetArenaTeamId(Team->GetSlot()), TEST_ARENA_TEAM_ID);
    EXPECT_TRUE(ArenaTeamPacketCapture::Events.empty());

    Member->SetBattlegroundId(0, BATTLEGROUND_TYPE_NONE, PLAYER_MAX_BATTLEGROUND_QUEUES, false, false, TEAM_NEUTRAL);
}
