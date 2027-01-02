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

// Game headers before IntegrationTestFixture.h (which pulls in using namespace testing).
#include "Arena.h"
#include "Battleground.h"
#include "BattlegroundMgr.h"
#include "DBCEnums.h"
#include "DBCStores.h"
#include "DBCStructure.h"
#include "Define.h"
#include "ObjectGuid.h"
#include "Opcodes.h"
#include "Player.h"
#include "ScriptDefines/AllBattlegroundScript.h"
#include "ScriptDefines/ArenaScript.h"
#include "ScriptDefines/PlayerScript.h"
#include "ScriptDefines/ServerScript.h"
#include "ScriptMgr.h"
#include "SharedDefines.h"
#include "TestPlayer.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "WorldStateDefines.h"
#include "IntegrationTestFixture.h"
#include "gtest/gtest.h"
#include <map>
#include <string>
#include <utility>
#include <vector>

namespace
{
constexpr uint32 TEST_ARENA_ZONE = 5262;
constexpr uint32 TEST_ARENA_INSTANCE_ID = 90861;

class ArenaWorldStateCapture : public ServerScript
{
public:
    ArenaWorldStateCapture()
        : ServerScript("ArenaWorldStateCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (!Active || packet.GetOpcode() != SMSG_UPDATE_WORLD_STATE)
            return;

        UpdatesBySession[session].emplace_back(packet.read<uint32>(0), packet.read<uint32>(4));
    }

    static void Start()
    {
        if (!Instance)
            Instance = new ArenaWorldStateCapture();

        UpdatesBySession.clear();
        Active = true;
    }

    static void Stop()
    {
        Active = false;
        UpdatesBySession.clear();
    }

    inline static ArenaWorldStateCapture* Instance = nullptr;
    inline static bool Active = false;
    inline static std::map<WorldSession*, std::vector<std::pair<uint32, uint32>>> UpdatesBySession;
};

class TestArena : public Arena
{
public:
    void InsertPlayerForTest(Player* player, TeamId bgTeamId)
    {
        player->SetBattlegroundId(GetInstanceID(), GetBgTypeID(), 0, false, false, bgTeamId);
        m_Players[player->GetGUID()] = player;
    }

    void ClearPlayersForTest()
    {
        for (auto const& [guid, player] : m_Players)
            player->SetBattlegroundId(0, BATTLEGROUND_TYPE_NONE, 0, false, false, TEAM_NEUTRAL);

        m_Players.clear();
    }
};

class ArenaResurrectWorldStateTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        ScriptRegistry<AllBattlegroundScript>::InitEnabledHooksIfNeeded(ALLBATTLEGROUNDHOOK_END);
        ScriptRegistry<ArenaScript>::InitEnabledHooksIfNeeded(ARENAHOOK_END);
        ScriptRegistry<PlayerScript>::InitEnabledHooksIfNeeded(PLAYERHOOK_END);
        ScriptRegistry<ServerScript>::InitEnabledHooksIfNeeded(SERVERHOOK_END);

        auto* zone = new AreaTableEntry{};
        zone->ID = TEST_ARENA_ZONE;
        zone->zone = 0;
        zone->team = AREATEAM_NONE;
        sAreaTableStore.SetEntry(TEST_ARENA_ZONE, zone);

        Match = new TestArena();
        Match->SetBgTypeID(BATTLEGROUND_NA);
        Match->SetInstanceID(TEST_ARENA_INSTANCE_ID);
        Match->SetArenaorBGType(true);
        Match->SetArenaType(ARENA_TYPE_2v2);
        Match->SetBgMap(reinterpret_cast<BattlegroundMap*>(GetTestMap()));
        sBattlegroundMgr->AddBattleground(Match);

        GoldOne = CreateArenaPlayer(9861, "GoldOne", TEAM_ALLIANCE);
        GoldTwo = CreateArenaPlayer(9862, "GoldTwo", TEAM_ALLIANCE);
        GreenOne = CreateArenaPlayer(9863, "GreenOne", TEAM_HORDE);
        GreenTwo = CreateArenaPlayer(9864, "GreenTwo", TEAM_HORDE);
        Spectator = CreateArenaPlayer(9865, "Spectator", TEAM_ALLIANCE);

        Match->InsertPlayerForTest(GoldOne, TEAM_ALLIANCE);
        Match->InsertPlayerForTest(GoldTwo, TEAM_ALLIANCE);
        Match->InsertPlayerForTest(GreenOne, TEAM_HORDE);
        Match->InsertPlayerForTest(GreenTwo, TEAM_HORDE);
        Match->AddSpectator(Spectator);

        ArenaWorldStateCapture::Start();
    }

    void TearDown() override
    {
        ArenaWorldStateCapture::Stop();

        if (Match)
        {
            Match->RemoveSpectator(Spectator);
            Match->ClearPlayersForTest();
            sBattlegroundMgr->RemoveBattleground(Match->GetBgTypeID(), TEST_ARENA_INSTANCE_ID);
            Match->SetBgMap(nullptr);
            delete Match;
            Match = nullptr;
        }

        sAreaTableStore.SetEntry(TEST_ARENA_ZONE, nullptr);
        IntegrationTestFixture::TearDown();
    }

    TestPlayer* CreateArenaPlayer(ObjectGuid::LowType guidLow, std::string const& name, TeamId teamId)
    {
        TestPlayer* player = CreateTestPlayer(guidLow, name);
        player->setTeamId(teamId);
        player->SetMaxHealth(1000);
        player->SetHealth(1000);
        player->SetZoneAndAreaForTest(TEST_ARENA_ZONE, TEST_ARENA_ZONE);
        player->UpdateZone(TEST_ARENA_ZONE, TEST_ARENA_ZONE);
        return player;
    }

    TestArena* Match = nullptr;
    TestPlayer* GoldOne = nullptr;
    TestPlayer* GoldTwo = nullptr;
    TestPlayer* GreenOne = nullptr;
    TestPlayer* GreenTwo = nullptr;
    TestPlayer* Spectator = nullptr;
};
}

// cppcheck-suppress syntaxError
TEST_F(ArenaResurrectWorldStateTest, ResurrectUpdatesAliveCountUntilTheMatchEnds)
{
    using WorldStateList = std::vector<std::pair<uint32, uint32>>;
    WorldStateList const expected =
    {
        { WORLD_STATE_ARENA_ALIVE_PLAYERS_GREEN, 2u },
        { WORLD_STATE_ARENA_ALIVE_PLAYERS_GOLD, 2u }
    };

    for (BattlegroundStatus status : { STATUS_WAIT_JOIN, STATUS_IN_PROGRESS })
    {
        Match->SetStatus(status);
        GoldOne->setDeathState(DeathState::Corpse);
        GoldOne->SetHealth(0);
        ASSERT_EQ(Match->GetAlivePlayersCountByTeam(TEAM_ALLIANCE), 1u);

        ArenaWorldStateCapture::UpdatesBySession.clear();
        GoldOne->ResurrectPlayer(1.0f, false);

        for (TestPlayer* recipient : { GoldOne, GoldTwo, GreenOne, GreenTwo, Spectator })
            EXPECT_EQ(ArenaWorldStateCapture::UpdatesBySession[recipient->GetSession()], expected);
    }

    // Players who are resurrected after the match do not change the final count
    Match->SetStatus(STATUS_WAIT_LEAVE);
    GoldOne->setDeathState(DeathState::Corpse);
    GoldOne->SetHealth(0);
    ArenaWorldStateCapture::UpdatesBySession.clear();

    GoldOne->ResurrectPlayer(1.0f, false);

    EXPECT_TRUE(ArenaWorldStateCapture::UpdatesBySession.empty());
}
