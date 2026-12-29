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
#include "DBCEnums.h"
#include "DBCStores.h"
#include "DBCStructure.h"
#include "Define.h"
#include "Player.h"
#include "SharedDefines.h"
#include "TestPlayer.h"
#include "IntegrationTestFixture.h"
#include <ctime>
#include <gmock/gmock.h>
#include <gtest/gtest.h>

namespace
{
constexpr uint32 TEST_ZONE_HORDE     = 5221;
constexpr uint32 TEST_AREA_CONTESTED = 5222;
constexpr uint32 TEST_CAPITAL_ALLY   = 5225;
constexpr uint32 TEST_CAPITAL_HORDE  = 5228;

constexpr uint32 RACE_TEAM_ID_HORDE    = 1;
constexpr uint32 RACE_TEAM_ID_ALLIANCE = 7;

AreaTableEntry* MakeAreaEntry(uint32 id, uint32 zone, uint32 team, uint32 flags)
{
    AreaTableEntry* entry = new AreaTableEntry();
    entry->ID = id;
    entry->zone = zone;
    entry->team = team;
    entry->flags = flags;
    return entry;
}

ChrRacesEntry* MakeRaceEntry(uint32 raceId, uint32 teamId)
{
    auto* entry = new ChrRacesEntry{};
    entry->RaceID = raceId;
    entry->TeamID = teamId;
    return entry;
}

class AreaPvPAndRestStateTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        sChrRacesStore.SetEntry(RACE_HUMAN, MakeRaceEntry(RACE_HUMAN, RACE_TEAM_ID_ALLIANCE));
        sChrRacesStore.SetEntry(RACE_ORC, MakeRaceEntry(RACE_ORC, RACE_TEAM_ID_HORDE));

        sAreaTableStore.SetEntry(TEST_ZONE_HORDE, MakeAreaEntry(TEST_ZONE_HORDE, 0, AREATEAM_HORDE, 0));
        sAreaTableStore.SetEntry(TEST_AREA_CONTESTED,
            MakeAreaEntry(TEST_AREA_CONTESTED, TEST_ZONE_HORDE, AREATEAM_NONE, AREA_FLAG_CONTESTED_AREA));
        sAreaTableStore.SetEntry(TEST_CAPITAL_ALLY,
            MakeAreaEntry(TEST_CAPITAL_ALLY, 0, AREATEAM_ALLY, AREA_FLAG_CAPITAL));
        sAreaTableStore.SetEntry(TEST_CAPITAL_HORDE,
            MakeAreaEntry(TEST_CAPITAL_HORDE, 0, AREATEAM_HORDE, AREA_FLAG_CAPITAL));

        Alliance = CreateTestPlayer(1, "AllyTester");
        Alliance->SetRaceForTest(RACE_HUMAN);

        Horde = CreateTestPlayer(2, "HordeTester");
        Horde->SetRaceForTest(RACE_ORC);
    }

    void TearDown() override
    {
        for (uint32 id : { TEST_ZONE_HORDE, TEST_AREA_CONTESTED, TEST_CAPITAL_ALLY, TEST_CAPITAL_HORDE })
            sAreaTableStore.SetEntry(id, nullptr);

        sChrRacesStore.SetEntry(RACE_HUMAN, nullptr);
        sChrRacesStore.SetEntry(RACE_ORC, nullptr);

        IntegrationTestFixture::TearDown();
    }

    TestPlayer* Alliance = nullptr;
    TestPlayer* Horde = nullptr;
};
}

// cppcheck-suppress syntaxError
TEST_F(AreaPvPAndRestStateTest, ContestedAreaFlagsFriendlyFactionOnPvPRealmOnly)
{
    // On a PvE realm, entering a contested area inside a friendly zone does not flag for PvP.
    ON_CALL(*GetWorldMock(), IsPvPRealm()).WillByDefault(Return(false));
    Horde->UpdateZone(TEST_ZONE_HORDE, TEST_ZONE_HORDE);
    ASSERT_FALSE(Horde->IsPvP());

    Horde->UpdateArea(TEST_AREA_CONTESTED);
    EXPECT_FALSE(Horde->pvpInfo.IsInHostileArea);
    EXPECT_FALSE(Horde->pvpInfo.IsHostile);
    EXPECT_FALSE(Horde->IsPvP());

    Horde->UpdateArea(TEST_ZONE_HORDE);
    EXPECT_FALSE(Horde->IsPvP());

    // On a PvP realm, walking into the contested area flags for PvP and walking back starts the 5-minute timer.
    ON_CALL(*GetWorldMock(), IsPvPRealm()).WillByDefault(Return(true));
    Horde->UpdateZone(TEST_ZONE_HORDE, TEST_ZONE_HORDE);
    ASSERT_FALSE(Horde->IsPvP());

    Horde->UpdateArea(TEST_AREA_CONTESTED);
    EXPECT_TRUE(Horde->pvpInfo.IsInHostileArea);
    EXPECT_TRUE(Horde->pvpInfo.IsHostile);
    EXPECT_TRUE(Horde->IsPvP());
    EXPECT_EQ(Horde->pvpInfo.EndTimer, 0);

    Horde->UpdateArea(TEST_ZONE_HORDE);
    EXPECT_FALSE(Horde->pvpInfo.IsInHostileArea);
    EXPECT_FALSE(Horde->pvpInfo.IsHostile);
    EXPECT_TRUE(Horde->IsPvP());
    EXPECT_NE(Horde->pvpInfo.EndTimer, 0);

    time_t const start = Horde->pvpInfo.EndTimer;
    Horde->UpdatePvPFlag(start + 304);
    EXPECT_TRUE(Horde->IsPvP());

    Horde->UpdatePvPFlag(start + 305);
    EXPECT_FALSE(Horde->IsPvP());

    // Entering the zone directly inside the contested area also flags for PvP immediately.
    Horde->UpdateZone(TEST_ZONE_HORDE, TEST_AREA_CONTESTED);
    EXPECT_TRUE(Horde->pvpInfo.IsInHostileArea);
    EXPECT_TRUE(Horde->pvpInfo.IsHostile);
    EXPECT_TRUE(Horde->IsPvP());
}

TEST_F(AreaPvPAndRestStateTest, FriendlyToHostileCapitalRemovesCityRestFlag)
{
    ON_CALL(*GetWorldMock(), IsPvPRealm()).WillByDefault(Return(false));

    Alliance->UpdateZone(TEST_CAPITAL_ALLY, TEST_CAPITAL_ALLY);
    ASSERT_TRUE(Alliance->HasRestFlag(REST_FLAG_IN_CITY));
    ASSERT_TRUE(Alliance->HasPlayerFlag(PLAYER_FLAGS_RESTING));

    Alliance->UpdateZone(TEST_CAPITAL_HORDE, TEST_CAPITAL_HORDE);
    EXPECT_TRUE(Alliance->pvpInfo.IsHostile);
    EXPECT_FALSE(Alliance->HasRestFlag(REST_FLAG_IN_CITY));
    EXPECT_FALSE(Alliance->HasPlayerFlag(PLAYER_FLAGS_RESTING));
}
