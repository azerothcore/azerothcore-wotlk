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

#include "GameTime.h"
#include "IntegrationTestFixture.h"
#include "WaypointMovementGenerator.h"
#include <array>
#include <cstddef>
#include <gtest/gtest.h>

namespace
{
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

        Tester = CreateTestPlayer();
        Now = GameTime::GetGameTime().count();
    }

    bool IsTimerShown() const { return Tester->HasPlayerFlag(PLAYER_FLAGS_PVP_TIMER); }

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
