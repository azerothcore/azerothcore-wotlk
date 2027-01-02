/*
 * This file is part of the AzerothCore Project. See AUTHORS file for Copyright information
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program. If not, see <http://www.gnu.org/licenses/>.
 */

// Game headers before IntegrationTestFixture.h (which pulls in using namespace testing).
#include "DBCStores.h"
#include "GameTime.h"
#include "Opcodes.h"
#include "Player.h"
#include "PlayerMovementMgr.h"
#include "WaypointMovementGenerator.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include <array>
#include <cstddef>
#include <ctime>
#include <gtest/gtest.h>

namespace
{
constexpr uint32 TEST_ZONE_FRIENDLY = 5211;
constexpr uint32 TEST_ZONE_OLD      = 5212;
constexpr uint32 TEST_DISPLAY       = 99621;
constexpr uint32 TEST_MODEL         = 99622;

class TestFlightPath : public FlightPathMovementGenerator
{
public:
    TestFlightPath()
    {
        for (std::size_t i = 0; i < _nodes.size(); ++i)
        {
            _nodes[i].x = 100.0f * i;
            _nodes[i].z = 50.0f;
            i_path.push_back(&_nodes[i]);
        }
    }

private:
    std::array<TaxiPathNodeEntry, 4> _nodes{};
};

class PlayerPvPTimerTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        for (uint32 zoneId : { TEST_ZONE_FRIENDLY, TEST_ZONE_OLD })
        {
            AreaTableEntry* zone = new AreaTableEntry();
            zone->ID = zoneId;
            zone->team = AREATEAM_ANY; // never forces the PvP flag
            sAreaTableStore.SetEntry(zoneId, zone);
        }

        CreatureModelDataEntry* model = new CreatureModelDataEntry();
        model->Id = TEST_MODEL;
        sCreatureModelDataStore.SetEntry(TEST_MODEL, model);
        CreatureDisplayInfoEntry* display = new CreatureDisplayInfoEntry();
        display->Displayid = TEST_DISPLAY;
        display->ModelId = TEST_MODEL;
        sCreatureDisplayInfoStore.SetEntry(TEST_DISPLAY, display);

        Tester = CreateTestPlayer();
        Tester->SetNativeDisplayId(TEST_DISPLAY);
        Now = GameTime::GetGameTime().count();
    }

    void TearDown() override
    {
        sAreaTableStore.SetEntry(TEST_ZONE_FRIENDLY, nullptr);
        sAreaTableStore.SetEntry(TEST_ZONE_OLD, nullptr);
        sCreatureDisplayInfoStore.SetEntry(TEST_DISPLAY, nullptr);
        sCreatureModelDataStore.SetEntry(TEST_MODEL, nullptr);
        IntegrationTestFixture::TearDown();
    }

    bool IsTimerShown() const { return Tester->HasPlayerFlag(PLAYER_FLAGS_PVP_TIMER); }

    void SendTogglePvP()
    {
        WorldPacket pkt(CMSG_TOGGLE_PVP, 0);
        Tester->GetSession()->HandleTogglePvP(pkt);
    }

    void SendSetPvP(bool enable)
    {
        WorldPacket pkt(CMSG_TOGGLE_PVP, 1);
        pkt << enable;
        Tester->GetSession()->HandleTogglePvP(pkt);
    }

    TestPlayer* Tester = nullptr;
    time_t Now = 0;
};
}

// cppcheck-suppress syntaxError
TEST_F(PlayerPvPTimerTest, NoTimerWhilePvPIsTurnedOn)
{
    Tester->SetPlayerFlag(PLAYER_FLAGS_IN_PVP);
    Tester->UpdatePvP(true, true); // what /pvp does
    Tester->UpdatePvP(true);       // attacks or helps a flagged player

    Tester->UpdatePvPFlag(Now + 10);
    EXPECT_FALSE(IsTimerShown());

    Tester->UpdatePvPFlag(Now + 1000);
    EXPECT_FALSE(IsTimerShown());
    EXPECT_TRUE(Tester->IsPvP());
}

TEST_F(PlayerPvPTimerTest, FlightKeepsPvPThatIsTurnedOn)
{
    Tester->SetPlayerFlag(PLAYER_FLAGS_IN_PVP);
    Tester->UpdatePvP(true, true);
    Tester->UpdatePvP(true);

    TestFlightPath flight;
    flight.DoReset(Tester);
    ASSERT_TRUE(Tester->HasUnitFlag(UNIT_FLAG_TAXI_FLIGHT));
    EXPECT_TRUE(Tester->IsPvP());
}

TEST_F(PlayerPvPTimerTest, OldFightIsForgottenWhilePvPIsTurnedOn)
{
    Tester->SetPlayerFlag(PLAYER_FLAGS_IN_PVP);
    Tester->UpdatePvP(true, true);
    Tester->UpdatePvP(true);

    Tester->UpdatePvPFlag(Now + 304);
    EXPECT_NE(Tester->pvpInfo.EndTimer, 0);

    Tester->UpdatePvPFlag(Now + 305);
    EXPECT_EQ(Tester->pvpInfo.EndTimer, 0);
    EXPECT_TRUE(Tester->IsPvP());
}

TEST_F(PlayerPvPTimerTest, FullTimerAfterLeavingAHostileArea)
{
    Tester->pvpInfo.IsHostile = true;
    Tester->UpdatePvPState();
    Tester->UpdatePvP(true); // the last fight, ten minutes before leaving
    Tester->UpdatePvPFlag(Now + 600);

    Tester->pvpInfo.IsHostile = false;
    Tester->UpdatePvPState();

    Tester->UpdatePvPFlag(Now + 601);
    EXPECT_TRUE(Tester->IsPvP());
    EXPECT_FALSE(IsTimerShown());

    Tester->UpdatePvPFlag(Now + 605);
    EXPECT_TRUE(IsTimerShown());

    Tester->UpdatePvPFlag(Now + 904);
    EXPECT_TRUE(Tester->IsPvP());

    Tester->UpdatePvPFlag(Now + 905);
    EXPECT_FALSE(Tester->IsPvP());
    EXPECT_FALSE(IsTimerShown());
}

TEST_F(PlayerPvPTimerTest, FullTimerAfterALoadingScreen)
{
    Tester->pvpInfo.IsHostile = true;
    Tester->UpdatePvP(true);
    Tester->pvpInfo.EndTimer = Now - 60; // the last update before the loading screen

    Tester->UpdateZone(TEST_ZONE_FRIENDLY, TEST_ZONE_FRIENDLY);
    ASSERT_FALSE(Tester->pvpInfo.IsHostile);
    EXPECT_GE(Tester->pvpInfo.EndTimer, Now);
}

TEST_F(PlayerPvPTimerTest, NoTimerInAHostileArea)
{
    Tester->UpdatePvP(true);
    Tester->UpdatePvPFlag(Now + 5);
    ASSERT_TRUE(IsTimerShown());

    Tester->pvpInfo.IsHostile = true; // on a flight, UpdatePvPState changes nothing
    Tester->UpdatePvPFlag(Now + 6);
    EXPECT_FALSE(IsTimerShown());
    EXPECT_TRUE(Tester->IsPvP());
}

TEST_F(PlayerPvPTimerTest, TeleportToAFriendlyZoneKeepsPvPForTheTimer)
{
    const_cast<MapEntry*>(GetTestMap()->GetEntry())->linked_zone = TEST_ZONE_FRIENDLY;
    Tester->SetZoneAndAreaForTest(TEST_ZONE_OLD, TEST_ZONE_OLD);
    Tester->UpdatePvP(true, true);

    GridRefMgr<Player> oldCell;
    Tester->AddToGrid(oldCell);

    Tester->GetMovementMgr().GetTeleportDest() = WorldLocation(0, 500.0f, 0.0f, 0.0f, 0.0f);
    Tester->GetMovementMgr().SetSemaphoreTeleportNear(Now);

    WorldPacket ack(MSG_MOVE_TELEPORT_ACK);
    ack << Tester->GetPackGUID() << uint32(0) << uint32(0);
    Tester->GetSession()->HandleMoveTeleportAck(ack);
    Tester->RemoveFromGrid();

    ASSERT_EQ(Tester->GetZoneId(), TEST_ZONE_FRIENDLY);
    EXPECT_TRUE(Tester->IsPvP());
    EXPECT_NE(Tester->pvpInfo.EndTimer, 0);
}

TEST_F(PlayerPvPTimerTest, DisableWhileAlreadyDisabledKeepsTimerRunning)
{
    SendSetPvP(true);
    SendTogglePvP();

    time_t const startedAt = Now - 60;
    Tester->pvpInfo.EndTimer = startedAt;
    Tester->UpdatePvPFlag(Now);
    ASSERT_TRUE(Tester->IsPvP());
    ASSERT_FALSE(Tester->HasPlayerFlag(PLAYER_FLAGS_IN_PVP));
    ASSERT_TRUE(IsTimerShown());

    SendSetPvP(false);
    EXPECT_FALSE(Tester->HasPlayerFlag(PLAYER_FLAGS_IN_PVP));
    EXPECT_TRUE(Tester->IsPvP());
    EXPECT_EQ(Tester->pvpInfo.EndTimer, startedAt);
    EXPECT_TRUE(IsTimerShown());

    Tester->UpdatePvPFlag(startedAt + 305);
    EXPECT_FALSE(Tester->IsPvP());
}

TEST_F(PlayerPvPTimerTest, DisableAfterPvPCombatKeepsTimerRunning)
{
    Tester->UpdatePvP(true);

    time_t const startedAt = Now - 60;
    Tester->pvpInfo.EndTimer = startedAt;
    Tester->UpdatePvPFlag(Now);
    ASSERT_TRUE(Tester->IsPvP());
    ASSERT_FALSE(Tester->HasPlayerFlag(PLAYER_FLAGS_IN_PVP));
    ASSERT_TRUE(IsTimerShown());

    SendSetPvP(false);
    EXPECT_EQ(Tester->pvpInfo.EndTimer, startedAt);
    EXPECT_TRUE(IsTimerShown());

    SendTogglePvP();
    EXPECT_TRUE(Tester->HasPlayerFlag(PLAYER_FLAGS_IN_PVP));
    EXPECT_TRUE(Tester->IsPvP());
    EXPECT_FALSE(IsTimerShown());
    EXPECT_EQ(Tester->pvpInfo.EndTimer, 0);
}

TEST_F(PlayerPvPTimerTest, EnableWhileAlreadyEnabledKeepsRecentCombatTimer)
{
    SendSetPvP(true);
    Tester->UpdatePvP(true);

    time_t const combatAt = Tester->pvpInfo.EndTimer;
    ASSERT_NE(combatAt, 0);
    ASSERT_TRUE(Tester->HasPlayerFlag(PLAYER_FLAGS_IN_PVP));

    SendSetPvP(true);
    EXPECT_TRUE(Tester->HasPlayerFlag(PLAYER_FLAGS_IN_PVP));
    EXPECT_TRUE(Tester->IsPvP());
    EXPECT_EQ(Tester->pvpInfo.EndTimer, combatAt);

    SendSetPvP(false);
    EXPECT_FALSE(Tester->HasPlayerFlag(PLAYER_FLAGS_IN_PVP));
    EXPECT_TRUE(Tester->IsPvP());
    EXPECT_GE(Tester->pvpInfo.EndTimer, combatAt);
}
