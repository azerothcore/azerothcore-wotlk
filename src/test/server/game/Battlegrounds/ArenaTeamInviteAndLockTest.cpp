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
#include "DatabaseEnv.h"
#include "ObjectAccessor.h"
#include "Opcodes.h"
#include "Player.h"
#include "ScriptDefines/AllBattlegroundScript.h"
#include "ScriptDefines/ArenaScript.h"
#include "ScriptDefines/ArenaTeamScript.h"
#include "ScriptDefines/ServerScript.h"
#include "ScriptMgr.h"
#include "WorldConfig.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include <string>
#include <utility>
#include <vector>

namespace
{
constexpr uint32 TEST_ARENA_TEAM_ID = 912001;
constexpr uint32 DISBANDED_ARENA_TEAM_ID = 912002;
constexpr uint32 OTHER_ARENA_TEAM_ID = 912003;
constexpr uint32 TEST_ARENA_INSTANCE_ID = 912004;

struct ArenaCommandResult
{
    uint32 Action = 0;
    std::string Team;
    std::string Player;
    uint32 Error = 0;
};

class ArenaInvitePacketCapture : public ServerScript
{
public:
    ArenaInvitePacketCapture() : ServerScript("ArenaTeamInviteAndLockCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (!Active || packet.GetOpcode() != SMSG_ARENA_TEAM_COMMAND_RESULT)
            return;

        WorldPacket copy(packet);
        ArenaCommandResult result;
        copy >> result.Action >> result.Team >> result.Player >> result.Error;
        Results.emplace_back(session, result);
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new ArenaInvitePacketCapture();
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

    inline static ArenaInvitePacketCapture* Instance = nullptr;
    inline static bool Active = false;
    inline static std::vector<std::pair<WorldSession*, ArenaCommandResult>> Results;
};

void DrainQueuedCharacterOperations()
{
    while (SQLOperation* op = CharacterDatabase.PopQueuedOperationForTest())
        delete op;
}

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

class ArenaTeamInviteAndLockTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        ArenaInvitePacketCapture::EnsureRegistered();
        ScriptRegistry<ArenaScript>::InitEnabledHooksIfNeeded(ARENAHOOK_END);
        ScriptRegistry<ArenaTeamScript>::InitEnabledHooksIfNeeded(ARENATEAMHOOK_END);
        ScriptRegistry<BGScript>::InitEnabledHooksIfNeeded(ALLBATTLEGROUNDHOOK_END);

        CharacterDatabase.InitPreparedStatementSizesForTest(MAX_CHARACTERDATABASE_STATEMENTS, 32);
        DrainQueuedCharacterOperations();

        ON_CALL(*GetWorldMock(), getBoolConfig(CONFIG_ALLOW_TWO_SIDE_INTERACTION_ARENA)).WillByDefault(Return(false));

        Captain = CreateNamedPlayer(91211, "Arenacap", RACE_HUMAN, TEAM_ALLIANCE);
        Member = CreateNamedPlayer(91212, "Arenamem", RACE_HUMAN, TEAM_ALLIANCE);
        Invitee = CreateNamedPlayer(91213, "Arenainv", RACE_HUMAN, TEAM_ALLIANCE);

        Team = ArenaTeamAccess::Create(TEST_ARENA_TEAM_ID, Captain);
        ArenaTeamAccess::AddTestMember(Team, Member);
        sArenaTeamMgr->AddArenaTeam(Team);

        ArenaInvitePacketCapture::Results.clear();
        ArenaInvitePacketCapture::Active = true;
    }

    void TearDown() override
    {
        ArenaInvitePacketCapture::Active = false;
        ArenaInvitePacketCapture::Results.clear();

        BattlegroundQueue& queue = ArenaQueue();
        for (GroupQueueInfo* ginfo : _queued)
        {
            for (ObjectGuid const& guid : ginfo->Players)
                queue.m_QueuedPlayers.erase(guid);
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

    TestPlayer* CreateNamedPlayer(ObjectGuid::LowType guidLow, std::string const& name, uint8 race, TeamId teamId)
    {
        TestPlayer* player = CreateTestPlayer(guidLow, name);
        player->SetName(name);
        player->SetRaceForTest(race);
        player->setTeamId(teamId);
        ObjectAccessor::AddObject<Player>(player);
        sCharacterCache->AddCharacterCacheEntry(player->GetGUID(), guidLow, name, GENDER_MALE, race, CLASS_WARRIOR, 80);
        _added.push_back(player);
        return player;
    }

    static BattlegroundQueue& ArenaQueue()
    {
        return sBattlegroundMgr->GetBattlegroundQueue(BattlegroundMgr::BGQueueTypeId(BATTLEGROUND_AA, ARENA_TYPE_2v2));
    }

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

    static void AcceptInvite(TestPlayer* player)
    {
        WorldPacket packet(CMSG_ARENA_TEAM_ACCEPT, 0);
        player->GetSession()->HandleArenaTeamAcceptOpcode(packet);
    }

    TestPlayer* Captain = nullptr;
    TestPlayer* Member = nullptr;
    TestPlayer* Invitee = nullptr;
    ArenaTeam* Team = nullptr;

private:
    std::vector<TestPlayer*> _added;
    std::vector<GroupQueueInfo*> _queued;
};
}

// cppcheck-suppress syntaxError
TEST_F(ArenaTeamInviteAndLockTest, AcceptDisbandedTeamClearsInvite)
{
    Invitee->SetArenaTeamIdInvited(DISBANDED_ARENA_TEAM_ID);

    AcceptInvite(Invitee);

    EXPECT_EQ(Invitee->GetArenaTeamIdInvited(), 0u);
    EXPECT_TRUE(ArenaInvitePacketCapture::ResultsFor(Invitee->GetSession()).empty());
}

TEST_F(ArenaTeamInviteAndLockTest, AcceptWhenAlreadyInTeamOfSameSizeClearsInvite)
{
    Invitee->SetInArenaTeam(OTHER_ARENA_TEAM_ID, Team->GetSlot(), ARENA_TEAM_2v2);
    Invitee->SetArenaTeamIdInvited(TEST_ARENA_TEAM_ID);

    AcceptInvite(Invitee);

    EXPECT_EQ(Invitee->GetArenaTeamIdInvited(), 0u);
    auto const results = ArenaInvitePacketCapture::ResultsFor(Invitee->GetSession());
    ASSERT_EQ(results.size(), 1u);
    EXPECT_EQ(results[0].Action, uint32(ERR_ARENA_TEAM_CREATE_S));
    EXPECT_EQ(results[0].Error, uint32(ERR_ALREADY_IN_ARENA_TEAM));
}

TEST_F(ArenaTeamInviteAndLockTest, AcceptFromOpposingFactionClearsInvite)
{
    TestPlayer* hordeInvitee = CreateNamedPlayer(91214, "Hordeinv", RACE_ORC, TEAM_HORDE);
    hordeInvitee->SetArenaTeamIdInvited(TEST_ARENA_TEAM_ID);

    AcceptInvite(hordeInvitee);

    EXPECT_EQ(hordeInvitee->GetArenaTeamIdInvited(), 0u);
    auto const results = ArenaInvitePacketCapture::ResultsFor(hordeInvitee->GetSession());
    ASSERT_EQ(results.size(), 1u);
    EXPECT_EQ(results[0].Action, uint32(ERR_ARENA_TEAM_CREATE_S));
    EXPECT_EQ(results[0].Error, uint32(ERR_ARENA_TEAM_NOT_ALLIED));
}

TEST_F(ArenaTeamInviteAndLockTest, AcceptFullTeamClearsInviteAndSendsFullError)
{
    ArenaTeamAccess::AddTestMember(Team, CreateNamedPlayer(91215, "Arenathree", RACE_HUMAN, TEAM_ALLIANCE));
    ArenaTeamAccess::AddTestMember(Team, CreateNamedPlayer(91216, "Arenafour", RACE_HUMAN, TEAM_ALLIANCE));
    Invitee->SetArenaTeamIdInvited(TEST_ARENA_TEAM_ID);

    AcceptInvite(Invitee);

    EXPECT_EQ(Invitee->GetArenaTeamIdInvited(), 0u);
    auto const results = ArenaInvitePacketCapture::ResultsFor(Invitee->GetSession());
    ASSERT_EQ(results.size(), 1u);
    EXPECT_EQ(results[0].Action, uint32(ERR_ARENA_TEAM_CREATE_S));
    EXPECT_EQ(results[0].Team, Team->GetName());
    EXPECT_EQ(results[0].Player, "");
    EXPECT_EQ(results[0].Error, uint32(ERR_ARENA_TEAM_TOO_MANY_MEMBERS_S));
}

TEST_F(ArenaTeamInviteAndLockTest, AcceptFailedAddMemberClearsInvite)
{
    sCharacterCache->UpdateCharacterArenaTeamId(Invitee->GetGUID(), Team->GetSlot(), OTHER_ARENA_TEAM_ID);
    Invitee->SetArenaTeamIdInvited(TEST_ARENA_TEAM_ID);

    AcceptInvite(Invitee);

    EXPECT_EQ(Invitee->GetArenaTeamIdInvited(), 0u);
    auto const results = ArenaInvitePacketCapture::ResultsFor(Invitee->GetSession());
    ASSERT_EQ(results.size(), 1u);
    EXPECT_EQ(results[0].Action, uint32(ERR_ARENA_TEAM_CREATE_S));
    EXPECT_EQ(results[0].Error, uint32(ERR_ARENA_TEAM_INTERNAL));
}

TEST_F(ArenaTeamInviteAndLockTest, DisbandWhileMemberInvitedSendsLockedError)
{
    AddInvitedToArenaQueue(Member);

    WorldPacket packet(CMSG_ARENA_TEAM_DISBAND, 4);
    packet << uint32(TEST_ARENA_TEAM_ID);
    Captain->GetSession()->HandleArenaTeamDisbandOpcode(packet);

    EXPECT_NE(sArenaTeamMgr->GetArenaTeamById(TEST_ARENA_TEAM_ID), nullptr);
    auto const results = ArenaInvitePacketCapture::ResultsFor(Captain->GetSession());
    ASSERT_EQ(results.size(), 1u);
    EXPECT_EQ(results[0].Action, uint32(ERR_ARENA_TEAM_QUIT_S));
    EXPECT_EQ(results[0].Error, uint32(ERR_ARENA_TEAMS_LOCKED));
}

TEST_F(ArenaTeamInviteAndLockTest, DisbandWhileFightingSendsLockedError)
{
    Battleground arena;
    arena.SetBgTypeID(BATTLEGROUND_AA);
    arena.SetInstanceID(TEST_ARENA_INSTANCE_ID);
    arena.SetArenaorBGType(true);
    sBattlegroundMgr->AddBattleground(&arena);
    Member->SetBattlegroundId(TEST_ARENA_INSTANCE_ID, BATTLEGROUND_AA, 0, true, false, TEAM_ALLIANCE);

    WorldPacket packet(CMSG_ARENA_TEAM_DISBAND, 4);
    packet << uint32(TEST_ARENA_TEAM_ID);
    Captain->GetSession()->HandleArenaTeamDisbandOpcode(packet);

    EXPECT_NE(sArenaTeamMgr->GetArenaTeamById(TEST_ARENA_TEAM_ID), nullptr);
    auto const results = ArenaInvitePacketCapture::ResultsFor(Captain->GetSession());
    ASSERT_EQ(results.size(), 1u);
    EXPECT_EQ(results[0].Action, uint32(ERR_ARENA_TEAM_QUIT_S));
    EXPECT_EQ(results[0].Error, uint32(ERR_ARENA_TEAMS_LOCKED));

    Member->SetBattlegroundId(0, BATTLEGROUND_TYPE_NONE, PLAYER_MAX_BATTLEGROUND_QUEUES, false, false, TEAM_NEUTRAL);
}

TEST_F(ArenaTeamInviteAndLockTest, RemoveWhileFightingSendsLockedError)
{
    Battleground arena;
    arena.SetBgTypeID(BATTLEGROUND_AA);
    arena.SetInstanceID(TEST_ARENA_INSTANCE_ID);
    arena.SetArenaorBGType(true);
    sBattlegroundMgr->AddBattleground(&arena);
    Member->SetBattlegroundId(TEST_ARENA_INSTANCE_ID, BATTLEGROUND_AA, 0, true, false, TEAM_ALLIANCE);

    WorldPacket packet(CMSG_ARENA_TEAM_REMOVE, 4 + Member->GetName().size() + 1);
    packet << uint32(TEST_ARENA_TEAM_ID);
    packet << Member->GetName();
    Captain->GetSession()->HandleArenaTeamRemoveOpcode(packet);

    EXPECT_NE(Team->GetMember(Member->GetGUID()), nullptr);
    auto const results = ArenaInvitePacketCapture::ResultsFor(Captain->GetSession());
    ASSERT_EQ(results.size(), 1u);
    EXPECT_EQ(results[0].Action, uint32(ERR_ARENA_TEAM_QUIT_S));
    EXPECT_EQ(results[0].Error, uint32(ERR_ARENA_TEAMS_LOCKED));

    Member->SetBattlegroundId(0, BATTLEGROUND_TYPE_NONE, PLAYER_MAX_BATTLEGROUND_QUEUES, false, false, TEAM_NEUTRAL);
}
