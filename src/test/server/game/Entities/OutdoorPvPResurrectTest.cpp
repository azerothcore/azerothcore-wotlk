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
#include "DBCEnums.h"
#include "DBCStores.h"
#include "DBCStructure.h"
#include "Define.h"
#include "Opcodes.h"
#include "OutdoorPvP.h"
#include "OutdoorPvPMgr.h"
#include "Player.h"
#include "ScriptDefines/PlayerScript.h"
#include "ScriptDefines/ServerScript.h"
#include "ScriptMgr.h"
#include "SharedDefines.h"
#include "TestPlayer.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include "gtest/gtest.h"
#include <utility>
#include <vector>

namespace
{
constexpr uint32 TEST_OPVP_ZONE = 5261;
constexpr uint32 TEST_OPVP_WORLD_STATE = 2489;

class OutdoorPvPWorldStateCapture : public ServerScript
{
public:
    OutdoorPvPWorldStateCapture()
        : ServerScript("OutdoorPvPWorldStateCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (session != TargetSession || packet.GetOpcode() != SMSG_UPDATE_WORLD_STATE)
            return;

        Updates.emplace_back(packet.read<uint32>(0), packet.read<uint32>(4));
    }

    static void Start(WorldSession* session)
    {
        if (!Instance)
            Instance = new OutdoorPvPWorldStateCapture();

        TargetSession = session;
        Updates.clear();
    }

    static void Stop()
    {
        TargetSession = nullptr;
        Updates.clear();
    }

    inline static OutdoorPvPWorldStateCapture* Instance = nullptr;
    inline static WorldSession* TargetSession = nullptr;
    inline static std::vector<std::pair<uint32, uint32>> Updates;
};

class StubOutdoorPvP : public OutdoorPvP
{
public:
    void HandlePlayerEnterZone(Player* player, uint32 zone) override
    {
        ++EnterCalls;
        OutdoorPvP::HandlePlayerEnterZone(player, zone);
    }

    void HandlePlayerLeaveZone(Player* player, uint32 zone) override
    {
        ++LeaveCalls;
        OutdoorPvP::HandlePlayerLeaveZone(player, zone);
    }

    void HandlePlayerResurrects(Player* player, uint32 zone) override
    {
        ++ResurrectCalls;
        ResurrectZone = zone;
        OutdoorPvP::HandlePlayerResurrects(player, zone);
    }

    void SendRemoveWorldStates(Player* player) override
    {
        ++RemoveWorldStatesCalls;
        player->SendUpdateWorldState(TEST_OPVP_WORLD_STATE, 0);
    }

    void Reset()
    {
        EnterCalls = 0;
        LeaveCalls = 0;
        ResurrectCalls = 0;
        RemoveWorldStatesCalls = 0;
        ResurrectZone = 0;
        _players[TEAM_ALLIANCE].clear();
        _players[TEAM_HORDE].clear();
    }

    uint32 EnterCalls = 0;
    uint32 LeaveCalls = 0;
    uint32 ResurrectCalls = 0;
    uint32 RemoveWorldStatesCalls = 0;
    uint32 ResurrectZone = 0;
};

StubOutdoorPvP& GetStubOutdoorPvP()
{
    static StubOutdoorPvP stub;
    static bool registered = false;
    if (!registered)
    {
        sOutdoorPvPMgr->AddZone(TEST_OPVP_ZONE, &stub);
        registered = true;
    }

    return stub;
}

class OutdoorPvPResurrectTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        ScriptRegistry<PlayerScript>::InitEnabledHooksIfNeeded(PLAYERHOOK_END);
        ScriptRegistry<ServerScript>::InitEnabledHooksIfNeeded(SERVERHOOK_END);

        auto* zone = new AreaTableEntry{};
        zone->ID = TEST_OPVP_ZONE;
        zone->zone = 0;
        zone->team = AREATEAM_NONE;
        sAreaTableStore.SetEntry(TEST_OPVP_ZONE, zone);

        Stub = &GetStubOutdoorPvP();
        Stub->Reset();

        Hero = CreateTestPlayer(9851, "OpvpTester");
        Hero->setTeamId(TEAM_ALLIANCE);
        Hero->SetMaxHealth(1000);
        Hero->SetHealth(1000);
        Hero->SetZoneAndAreaForTest(TEST_OPVP_ZONE, TEST_OPVP_ZONE);

        OutdoorPvPWorldStateCapture::Start(Hero->GetSession());

        Hero->UpdateZone(TEST_OPVP_ZONE, TEST_OPVP_ZONE);
        ASSERT_EQ(Stub->EnterCalls, 1u);
        ASSERT_EQ(Stub->LeaveCalls, 0u);

        Stub->EnterCalls = 0;
        Stub->LeaveCalls = 0;
        Stub->ResurrectCalls = 0;
        Stub->RemoveWorldStatesCalls = 0;
        Stub->ResurrectZone = 0;
        OutdoorPvPWorldStateCapture::Updates.clear();
    }

    void TearDown() override
    {
        OutdoorPvPWorldStateCapture::Stop();
        Stub->Reset();
        sAreaTableStore.SetEntry(TEST_OPVP_ZONE, nullptr);
        IntegrationTestFixture::TearDown();
    }

    StubOutdoorPvP* Stub = nullptr;
    TestPlayer* Hero = nullptr;
};
}

// cppcheck-suppress syntaxError
TEST_F(OutdoorPvPResurrectTest, SameZoneResurrectPreservesWorldStatesAndCallsResurrectHook)
{
    Hero->setDeathState(DeathState::Corpse);
    Hero->SetHealth(0);

    Hero->ResurrectPlayer(1.0f, false);

    EXPECT_EQ(Stub->LeaveCalls, 0u);
    EXPECT_EQ(Stub->EnterCalls, 0u);
    EXPECT_EQ(Stub->RemoveWorldStatesCalls, 0u);
    EXPECT_TRUE(OutdoorPvPWorldStateCapture::Updates.empty());
    EXPECT_EQ(Stub->ResurrectCalls, 1u);
    EXPECT_EQ(Stub->ResurrectZone, TEST_OPVP_ZONE);
}
