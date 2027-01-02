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

#include "BattlegroundWS.h"
#include "Define.h"
#include "gmock/gmock.h"
#include "gtest/gtest.h"
#include "ScriptDefines/AllBattlegroundScript.h"
#include "ScriptMgr.h"
#include "SharedDefines.h"
#include "World.h"
#include "WorldMock.h"
#include "WorldStateDefines.h"
#include "WorldStatePackets.h"
#include <memory>
#include <utility>

namespace
{
int32 ReadInitialState(BattlegroundWS& bg, int32 id)
{
    WorldPackets::WorldState::InitWorldStates packet;
    bg.FillInitialWorldStates(packet);
    for (auto const& state : packet.Worldstates)
        if (state.VariableID == id)
            return state.Value;

    return -1;
}

class BattlegroundWSWorldStatesTest : public ::testing::Test
{
protected:
    void SetUp() override
    {
        ScriptRegistry<BGScript>::InitEnabledHooksIfNeeded(ALLBATTLEGROUNDHOOK_END);
        _previousWorld = std::move(sWorld);
        sWorld = std::make_unique<::testing::NiceMock<WorldMock>>();
    }
    void TearDown() override { sWorld = std::move(_previousWorld); }

private:
    std::unique_ptr<IWorld> _previousWorld;
};
}

TEST_F(BattlegroundWSWorldStatesTest, InitialFlagStatesMatchLiveUpdates)
{
    BattlegroundWS bg;
    bg.Init();
    bg.UpdateFlagState(TEAM_ALLIANCE, BG_WS_FLAG_STATE_ON_PLAYER);
    EXPECT_EQ(ReadInitialState(bg, WORLD_STATE_BATTLEGROUND_WS_FLAG_STATE_HORDE), BG_WS_FLAG_STATE_ON_PLAYER);
    EXPECT_EQ(ReadInitialState(bg, WORLD_STATE_BATTLEGROUND_WS_FLAG_STATE_ALLIANCE), BG_WS_FLAG_STATE_ON_BASE);
    bg.UpdateFlagState(TEAM_ALLIANCE, BG_WS_FLAG_STATE_ON_BASE);
    bg.UpdateFlagState(TEAM_HORDE, BG_WS_FLAG_STATE_ON_GROUND);
    EXPECT_EQ(ReadInitialState(bg, WORLD_STATE_BATTLEGROUND_WS_FLAG_STATE_HORDE), BG_WS_FLAG_STATE_ON_BASE);
    EXPECT_EQ(ReadInitialState(bg, WORLD_STATE_BATTLEGROUND_WS_FLAG_STATE_ALLIANCE), BG_WS_FLAG_STATE_ON_GROUND);
}
