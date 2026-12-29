/*
 * This file is part of the AzerothCore Project. See AUTHORS file for Copyright information
 *
 * This program is free software; you can redistribute it and/or modify it under
 * the terms of the GNU General Public License as published by the Free Software
 * Foundation; either version 2 of the License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS
 * FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License along with
 * this program. If not, see <http://www.gnu.org/licenses/>.
 */

#include "gtest/gtest.h"
#include "MotionMaster.h"
#include "Opcodes.h"
#include "ScriptDefines/ServerScript.h"
#include "SmartScript.h"
#include "SmartScriptMgr.h"
#include "TestCreature.h"
#include "TestPlayer.h"
#include "UnitDefines.h"
#include "UpdateFields.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h" // last: it has a using namespace testing
#include <vector>

namespace
{
class StandStatePacketCapture : public ServerScript
{
public:
    StandStatePacketCapture() : ServerScript("StandStatePacketCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (session != Session || packet.GetOpcode() != SMSG_STANDSTATE_UPDATE)
            return;

        States.push_back(packet.read<uint8>(0));
    }

    static void Start(WorldSession* session)
    {
        if (!Instance)
            Instance = new StandStatePacketCapture();

        Session = session;
        States.clear();
    }

    static void Stop()
    {
        Session = nullptr;
        States.clear();
    }

    inline static StandStatePacketCapture* Instance = nullptr;
    inline static WorldSession* Session = nullptr;
    inline static std::vector<uint8> States;
};

SmartScriptHolder MakeBytes1Action(SMART_ACTION actionType, uint32 value, uint32 byteOffset)
{
    SmartScriptHolder holder;
    holder.event.event_chance = 100;
    holder.action.type = actionType;
    holder.action.setunitByte.byte1 = value;
    holder.action.setunitByte.type = byteOffset;
    holder.target.type = SMART_TARGET_ACTION_INVOKER;
    return holder;
}

class SmartUnitFieldBytes1Test : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        Npc = CreateTestCreature(1, 30523, TEST_FACTION_HOSTILE_TO_ALL);
    }

    void TearDown() override
    {
        StandStatePacketCapture::Stop();
        IntegrationTestFixture::TearDown();
    }

    void RunAction(Unit* target, SMART_ACTION actionType, uint32 value, uint32 byteOffset)
    {
        SmartScript script;
        SmartScriptHolder holder = MakeBytes1Action(actionType, value, byteOffset);
        script.ProcessAction(holder, target);
    }

    TestCreature* Npc = nullptr;
};
}

TEST_F(SmartUnitFieldBytes1Test, SetStandStateReplacesPreviousState)
{
    Npc->SetStandState(UNIT_STAND_STATE_SUBMERGED);
    RunAction(Npc, SMART_ACTION_SET_UNIT_FIELD_BYTES_1, UNIT_STAND_STATE_KNEEL, UNIT_BYTES_1_OFFSET_STAND_STATE);
    EXPECT_EQ(Npc->getStandState(), UNIT_STAND_STATE_KNEEL);

    Npc->SetStandState(UNIT_STAND_STATE_SIT);
    RunAction(Npc, SMART_ACTION_SET_UNIT_FIELD_BYTES_1, UNIT_STAND_STATE_KNEEL, UNIT_BYTES_1_OFFSET_STAND_STATE);
    EXPECT_EQ(Npc->getStandState(), UNIT_STAND_STATE_KNEEL);

    RunAction(Npc, SMART_ACTION_SET_UNIT_FIELD_BYTES_1, UNIT_STAND_STATE_STAND, UNIT_BYTES_1_OFFSET_STAND_STATE);
    EXPECT_EQ(Npc->getStandState(), UNIT_STAND_STATE_STAND);
}

TEST_F(SmartUnitFieldBytes1Test, RemoveStandStateResetsToStand)
{
    TestPlayer* player = CreateTestPlayer(1, "StandTester");
    player->SetStandState(UNIT_STAND_STATE_SIT_HIGH_CHAIR);
    StandStatePacketCapture::Start(player->GetSession());

    RunAction(player, SMART_ACTION_REMOVE_UNIT_FIELD_BYTES_1, 255, UNIT_BYTES_1_OFFSET_STAND_STATE);
    EXPECT_EQ(player->getStandState(), UNIT_STAND_STATE_STAND);
    ASSERT_EQ(StandStatePacketCapture::States.size(), 1u);
    EXPECT_EQ(StandStatePacketCapture::States[0], uint8(UNIT_STAND_STATE_STAND));

    Npc->SetStandState(UNIT_STAND_STATE_SLEEP);
    RunAction(Npc, SMART_ACTION_REMOVE_UNIT_FIELD_BYTES_1, UNIT_STAND_STATE_SIT, UNIT_BYTES_1_OFFSET_STAND_STATE);
    EXPECT_EQ(Npc->getStandState(), UNIT_STAND_STATE_STAND);

    Npc->SetStandState(UNIT_STAND_STATE_SIT_HIGH_CHAIR);
    RunAction(Npc, SMART_ACTION_REMOVE_UNIT_FIELD_BYTES_1, 65536, UNIT_BYTES_1_OFFSET_STAND_STATE);
    EXPECT_EQ(Npc->getStandState(), UNIT_STAND_STATE_STAND);
}

TEST_F(SmartUnitFieldBytes1Test, SetStandStateRejectsOutOfRangeValues)
{
    Npc->SetStandState(UNIT_STAND_STATE_STAND);
    RunAction(Npc, SMART_ACTION_SET_UNIT_FIELD_BYTES_1, 10, UNIT_BYTES_1_OFFSET_STAND_STATE);
    EXPECT_EQ(Npc->getStandState(), UNIT_STAND_STATE_STAND);

    Npc->SetStandState(UNIT_STAND_STATE_KNEEL);
    RunAction(Npc, SMART_ACTION_SET_UNIT_FIELD_BYTES_1, 256, UNIT_BYTES_1_OFFSET_STAND_STATE);
    EXPECT_EQ(Npc->getStandState(), UNIT_STAND_STATE_KNEEL);

    RunAction(Npc, SMART_ACTION_SET_UNIT_FIELD_BYTES_1, 33554432, UNIT_BYTES_1_OFFSET_STAND_STATE);
    EXPECT_EQ(Npc->getStandState(), UNIT_STAND_STATE_KNEEL);
}

TEST_F(SmartUnitFieldBytes1Test, SetAndRemoveAnimTierUseEnumValues)
{
    Npc->SetAnimTier(AnimTier::Hover);
    RunAction(Npc, SMART_ACTION_SET_UNIT_FIELD_BYTES_1, uint32(AnimTier::Fly), UNIT_BYTES_1_OFFSET_ANIM_TIER);
    EXPECT_EQ(Npc->GetByteValue(UNIT_FIELD_BYTES_1, UNIT_BYTES_1_OFFSET_ANIM_TIER), uint8(AnimTier::Fly));

    Npc->SetAnimTier(AnimTier::Submerged);
    RunAction(Npc, SMART_ACTION_SET_UNIT_FIELD_BYTES_1, uint32(AnimTier::Hover), UNIT_BYTES_1_OFFSET_ANIM_TIER);
    EXPECT_EQ(Npc->GetByteValue(UNIT_FIELD_BYTES_1, UNIT_BYTES_1_OFFSET_ANIM_TIER), uint8(AnimTier::Hover));

    Npc->SetAnimTier(AnimTier::Submerged);
    RunAction(Npc, SMART_ACTION_SET_UNIT_FIELD_BYTES_1, uint32(AnimTier::Max), UNIT_BYTES_1_OFFSET_ANIM_TIER);
    EXPECT_EQ(Npc->GetByteValue(UNIT_FIELD_BYTES_1, UNIT_BYTES_1_OFFSET_ANIM_TIER), uint8(AnimTier::Submerged));

    Npc->SetAnimTier(AnimTier::Fly);
    RunAction(Npc, SMART_ACTION_REMOVE_UNIT_FIELD_BYTES_1, uint32(AnimTier::Hover), UNIT_BYTES_1_OFFSET_ANIM_TIER);
    EXPECT_EQ(Npc->GetByteValue(UNIT_FIELD_BYTES_1, UNIT_BYTES_1_OFFSET_ANIM_TIER), uint8(AnimTier::Ground));
}
