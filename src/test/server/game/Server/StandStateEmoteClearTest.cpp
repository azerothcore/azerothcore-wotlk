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
#include "Define.h"
#include "Object.h"
#include "Opcodes.h"
#include "Player.h"
#include "SharedDefines.h"
#include "Unit.h"
#include "UnitDefines.h"
#include "UpdateFields.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include "TestCreature.h"
#include "TestPlayer.h"
#include <gtest/gtest.h>

namespace
{
class StandStateEmoteClearTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        _player = CreateTestPlayer(1, "StandEmoteTester");
    }

    TestPlayer* GetPlayer() { return _player; }

    void SendStandStateChange(uint32 state)
    {
        WorldPacket pkt(CMSG_STANDSTATECHANGE, 4);
        pkt << state;
        _player->GetSession()->HandleStandStateChangeOpcode(pkt);
    }

private:
    TestPlayer* _player = nullptr;
};
} // namespace

TEST_F(StandStateEmoteClearTest, SitAndStandClearsDanceEmoteState)
{
    GetPlayer()->SetEmoteState(EMOTE_STATE_DANCE);
    ASSERT_EQ(GetPlayer()->GetUInt32Value(UNIT_NPC_EMOTESTATE), uint32(EMOTE_STATE_DANCE));

    SendStandStateChange(UNIT_STAND_STATE_SIT);
    EXPECT_EQ(GetPlayer()->getStandState(), UNIT_STAND_STATE_SIT);
    EXPECT_EQ(GetPlayer()->GetUInt32Value(UNIT_NPC_EMOTESTATE), uint32(EMOTE_ONESHOT_NONE));

    SendStandStateChange(UNIT_STAND_STATE_STAND);
    EXPECT_EQ(GetPlayer()->getStandState(), UNIT_STAND_STATE_STAND);
    EXPECT_EQ(GetPlayer()->GetUInt32Value(UNIT_NPC_EMOTESTATE), uint32(EMOTE_ONESHOT_NONE));
}

TEST_F(StandStateEmoteClearTest, SleepKneelAndDirectStandClearLoopingEmotes)
{
    GetPlayer()->SetEmoteState(EMOTE_STATE_DANCE);
    SendStandStateChange(UNIT_STAND_STATE_SLEEP);
    EXPECT_EQ(GetPlayer()->getStandState(), UNIT_STAND_STATE_SLEEP);
    EXPECT_EQ(GetPlayer()->GetUInt32Value(UNIT_NPC_EMOTESTATE), uint32(EMOTE_ONESHOT_NONE));

    GetPlayer()->SetEmoteState(EMOTE_STATE_DANCE);
    SendStandStateChange(UNIT_STAND_STATE_KNEEL);
    EXPECT_EQ(GetPlayer()->getStandState(), UNIT_STAND_STATE_KNEEL);
    EXPECT_EQ(GetPlayer()->GetUInt32Value(UNIT_NPC_EMOTESTATE), uint32(EMOTE_ONESHOT_NONE));

    GetPlayer()->SetStandState(UNIT_STAND_STATE_STAND);
    GetPlayer()->SetEmoteState(EMOTE_STATE_COWER);
    SendStandStateChange(UNIT_STAND_STATE_STAND);
    EXPECT_EQ(GetPlayer()->getStandState(), UNIT_STAND_STATE_STAND);
    EXPECT_EQ(GetPlayer()->GetUInt32Value(UNIT_NPC_EMOTESTATE), uint32(EMOTE_ONESHOT_NONE));

    GetPlayer()->SetStandState(UNIT_STAND_STATE_SIT);
    GetPlayer()->SetEmoteState(EMOTE_STATE_COWER);
    SendStandStateChange(UNIT_STAND_STATE_STAND);
    EXPECT_EQ(GetPlayer()->getStandState(), UNIT_STAND_STATE_STAND);
    EXPECT_EQ(GetPlayer()->GetUInt32Value(UNIT_NPC_EMOTESTATE), uint32(EMOTE_ONESHOT_NONE));
}

TEST_F(StandStateEmoteClearTest, ServerStandStateClearsOnlyThePlayersEmote)
{
    TestCreature* creature = CreateTestCreature(100, 1000, TEST_FACTION_HOSTILE_TO_MONSTERS);
    creature->SetEmoteState(EMOTE_STATE_DANCE);
    creature->SetStandState(UNIT_STAND_STATE_KNEEL);
    EXPECT_EQ(creature->GetUInt32Value(UNIT_NPC_EMOTESTATE), uint32(EMOTE_STATE_DANCE));
    creature->SetStandState(UNIT_STAND_STATE_STAND);
    EXPECT_EQ(creature->GetUInt32Value(UNIT_NPC_EMOTESTATE), uint32(EMOTE_STATE_DANCE));

    GetPlayer()->SetEmoteState(EMOTE_STATE_DANCE);
    SendStandStateChange(UNIT_STAND_STATE_DEAD);
    EXPECT_EQ(GetPlayer()->getStandState(), UNIT_STAND_STATE_STAND);
    EXPECT_EQ(GetPlayer()->GetUInt32Value(UNIT_NPC_EMOTESTATE), uint32(EMOTE_STATE_DANCE));

    GetPlayer()->SetStandState(UNIT_STAND_STATE_SIT);
    EXPECT_EQ(GetPlayer()->getStandState(), UNIT_STAND_STATE_SIT);
    EXPECT_EQ(GetPlayer()->GetUInt32Value(UNIT_NPC_EMOTESTATE), uint32(EMOTE_ONESHOT_NONE));
}
