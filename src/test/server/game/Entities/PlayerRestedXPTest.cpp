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
#include "GameTime.h"
#include "MotionMaster.h"
#include "MovementGenerator.h"
#include "Player.h"
#include "WorldConfig.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"

namespace
{
constexpr uint32 NEXT_LEVEL_XP = 1000000;
constexpr time_t EIGHT_HOURS = 8 * HOUR;

class RestingTestPlayer : public TestPlayer
{
public:
    using TestPlayer::TestPlayer;

    void RestSince(time_t restTime)
    {
        SetRestFlag(REST_FLAG_IN_CITY);
        _restTime = restTime;
        m_Last_tick = restTime;
    }
};

class PlayerRestedXPTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        GameTime::UpdateGameTimers();

        if (!sMovementGeneratorRegistry->HasItem(IDLE_MOTION_TYPE))
            (new IdleMovementFactory())->RegisterSelf();

        ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_MAX_PLAYER_LEVEL)).WillByDefault(Return(80));
        ON_CALL(*GetWorldMock(), getFloatConfig(RATE_REST_MAX_BONUS)).WillByDefault(Return(1.5f));

        auto* session = new WorldSession(1, "RestTester", 0, nullptr, SEC_PLAYER,
            EXPANSION_WRATH_OF_THE_LICH_KING, 0, LOCALE_enUS, 0, false, false, 0);
        session->InitRBACDataForTest();

        Rester = new RestingTestPlayer(session);
        Rester->ForceInitValues(1);
        session->SetPlayer(Rester);
        Rester->SetSession(session);
        Rester->SetMap(GetTestMap());
        Rester->AddToWorld();
        Rester->GetMotionMaster()->Initialize();
        Rester->SetLevel(20);
        Rester->SetUInt32Value(PLAYER_NEXT_LEVEL_XP, NEXT_LEVEL_XP);
    }

    void TearDown() override
    {
        Rester->RemoveFromWorld();
        Rester->GetSession()->SetPlayer(nullptr);
        IntegrationTestFixture::TearDown();
    }

    // The session and the player are leaked on purpose, like in the fixture
    RestingTestPlayer* Rester = nullptr;
};
}

// The client doubles the value, so 2.5% is one bubble (5% of the level) in 8 hours
TEST_F(PlayerRestedXPTest, EightHoursOnlineGiveOneBubble)
{
    Rester->RestSince(GameTime::GetGameTime().count() - EIGHT_HOURS);

    Rester->Update(1);

    EXPECT_EQ(Rester->GetUInt32Value(PLAYER_REST_STATE_EXPERIENCE), NEXT_LEVEL_XP / 40);
}
