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

#include "Common.h"
#include "GameTime.h"
#include "ObjectDefines.h"
#include "Player.h"
#include "SharedDefines.h"
#include "TestPlayer.h"
#include "UpdateFields.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include <ctime>
#include <gtest/gtest.h>

namespace
{
class HonorTestPlayer : public TestPlayer
{
public:
    using TestPlayer::TestPlayer;

    void SetLastHonorUpdateTimeForTest(time_t timestamp)
    {
        m_lastHonorUpdateTime = timestamp;
    }
};

class PlayerHonorFieldsTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        GameTime::UpdateGameTimers();

        auto* session = new WorldSession(1, "HonorTester", 0, nullptr, SEC_PLAYER,
            EXPANSION_WRATH_OF_THE_LICH_KING, 0, LOCALE_enUS, 0, false, false, 0);
        session->InitRBACDataForTest();

        HonorPlayer = new HonorTestPlayer(session);
        HonorPlayer->ForceInitValues(1);
        session->SetPlayer(HonorPlayer);
        HonorPlayer->SetSession(session);
        HonorPlayer->SetMap(GetTestMap());
        HonorPlayer->AddToWorld();

        Now = GameTime::GetGameTime().count();
    }

    void TearDown() override
    {
        HonorPlayer->RemoveFromWorld();
        HonorPlayer->GetSession()->SetPlayer(nullptr);
        IntegrationTestFixture::TearDown();
    }

    HonorTestPlayer* HonorPlayer = nullptr;
    time_t Now = 0;
};
}

TEST_F(PlayerHonorFieldsTest, ResetsTodayHonorAfterTwoOrMoreDaysOffline)
{
    HonorPlayer->SetUInt32Value(PLAYER_FIELD_TODAY_CONTRIBUTION, 1234);
    HonorPlayer->SetUInt32Value(PLAYER_FIELD_YESTERDAY_CONTRIBUTION, 77);
    HonorPlayer->SetUInt32Value(PLAYER_FIELD_KILLS, MAKE_PAIR32(5, 2));
    HonorPlayer->SetLastHonorUpdateTimeForTest(Now - 3 * DAY);

    HonorPlayer->UpdateHonorFields();

    EXPECT_EQ(HonorPlayer->GetUInt32Value(PLAYER_FIELD_TODAY_CONTRIBUTION), 0u);
    EXPECT_EQ(HonorPlayer->GetUInt32Value(PLAYER_FIELD_YESTERDAY_CONTRIBUTION), 0u);
    EXPECT_EQ(HonorPlayer->GetUInt32Value(PLAYER_FIELD_KILLS), 0u);
}
