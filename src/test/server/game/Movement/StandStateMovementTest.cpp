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
#include "DBCStructure.h"
#include "Define.h"
#include "Object.h"
#include "ObjectGuid.h"
#include "Opcodes.h"
#include "Player.h"
#include "Position.h"
#include "ScriptDefines/MovementHandlerScript.h"
#include "ScriptDefines/ServerScript.h"
#include "ScriptMgr.h"
#include "SharedDefines.h"
#include "SpellAuraDefines.h"
#include "SpellDefines.h"
#include "SpellInfo.h"
#include "Unit.h"
#include "UnitDefines.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include "SpellInfoTestHelper.h"
#include "TestCreature.h"
#include "TestPlayer.h"
#include <gtest/gtest.h>
#include <memory>
#include <vector>

namespace
{
constexpr uint32 SPELL_TEST_FOOD = 99825;
Position const StartPos(10.0f, 20.0f, 30.0f, 1.0f);

class StandStatePacketCapture : public ServerScript
{
public:
    StandStatePacketCapture()
        : ServerScript("StandStatePacketCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (session != _session || packet.GetOpcode() != SMSG_STANDSTATE_UPDATE)
            return;

        WorldPacket copy = packet;
        uint8 state = 0;
        copy >> state;
        _states.push_back(state);
    }

    static void Start(WorldSession* session)
    {
        if (!_instance)
            _instance = new StandStatePacketCapture();

        _session = session;
        _states.clear();
    }

    static void Stop()
    {
        _session = nullptr;
        _states.clear();
    }

    static void Clear() { _states.clear(); }

    static std::vector<uint8> const& GetStates() { return _states; }

private:
    inline static StandStatePacketCapture* _instance = nullptr;
    inline static WorldSession* _session = nullptr;
    inline static std::vector<uint8> _states;
};

class StandStateMovementTest : public IntegrationTestFixture
{
protected:
    static void SetUpTestSuite()
    {
        ScriptRegistry<MovementHandlerScript>::InitEnabledHooksIfNeeded(MOVEMENTHOOK_END);
    }

    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        _player = CreateTestPlayer(1, "StandTester");
        _player->Relocate(StartPos);
        StandStatePacketCapture::Start(_player->GetSession());
    }

    void TearDown() override
    {
        if (_player)
            _player->RemoveAllAuras();

        _foodSpell.reset();
        StandStatePacketCapture::Stop();
        IntegrationTestFixture::TearDown();
    }

    TestPlayer* GetPlayer() { return _player; }

    bool ProcessMove(Unit* mover, Player* plrMover, Opcodes opcode, uint32 flags)
    {
        MovementInfo mi;
        mi.guid = mover->GetGUID();
        mi.pos = StartPos;
        mi.flags = flags;
        WorldPacket pkt(opcode, 0);
        return _player->GetSession()->ProcessMovementInfo(mi, mover, plrMover, pkt);
    }

    SpellInfo const* BuildNotSeatedAuraSpell()
    {
        _foodSpell = SpellInfoBuilder()
            .WithId(SPELL_TEST_FOOD)
            .WithEffect(0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_MOD_REGEN)
            .WithEffectBasePoints(0, 50)
            .BuildUnique();
        _foodSpell->AuraInterruptFlags = AURA_INTERRUPT_FLAG_NOT_SEATED;
        return _foodSpell.get();
    }

private:
    TestPlayer* _player = nullptr;
    std::unique_ptr<SpellInfo> _foodSpell;
};
} // namespace

TEST_F(StandStateMovementTest, StandingPlayerMovementSendsNoStandStateUpdate)
{
    ASSERT_EQ(GetPlayer()->getStandState(), UNIT_STAND_STATE_STAND);
    StandStatePacketCapture::Clear();

    ASSERT_TRUE(ProcessMove(GetPlayer(), GetPlayer(), MSG_MOVE_START_FORWARD, MOVEMENTFLAG_FORWARD));
    ASSERT_TRUE(ProcessMove(GetPlayer(), GetPlayer(), MSG_MOVE_START_TURN_LEFT, MOVEMENTFLAG_LEFT));

    EXPECT_TRUE(StandStatePacketCapture::GetStates().empty());
    EXPECT_EQ(GetPlayer()->getStandState(), UNIT_STAND_STATE_STAND);
}

TEST_F(StandStateMovementTest, KneelingAndSleepingPlayerStandUpOnMovement)
{
    GetPlayer()->SetStandState(UNIT_STAND_STATE_KNEEL);
    StandStatePacketCapture::Clear();

    ASSERT_TRUE(ProcessMove(GetPlayer(), GetPlayer(), MSG_MOVE_START_FORWARD, MOVEMENTFLAG_FORWARD));
    EXPECT_EQ(GetPlayer()->getStandState(), UNIT_STAND_STATE_STAND);
    ASSERT_EQ(StandStatePacketCapture::GetStates().size(), 1u);
    EXPECT_EQ(StandStatePacketCapture::GetStates()[0], UNIT_STAND_STATE_STAND);

    GetPlayer()->SetStandState(UNIT_STAND_STATE_SLEEP);
    StandStatePacketCapture::Clear();

    ASSERT_TRUE(ProcessMove(GetPlayer(), GetPlayer(), MSG_MOVE_START_TURN_LEFT, MOVEMENTFLAG_LEFT));
    EXPECT_EQ(GetPlayer()->getStandState(), UNIT_STAND_STATE_STAND);
    ASSERT_EQ(StandStatePacketCapture::GetStates().size(), 1u);
    EXPECT_EQ(StandStatePacketCapture::GetStates()[0], UNIT_STAND_STATE_STAND);
}

TEST_F(StandStateMovementTest, DeadAndSubmergedStandStatesSurviveMovement)
{
    GetPlayer()->SetStandState(UNIT_STAND_STATE_DEAD);
    StandStatePacketCapture::Clear();

    ASSERT_TRUE(ProcessMove(GetPlayer(), GetPlayer(), MSG_MOVE_START_FORWARD, MOVEMENTFLAG_FORWARD));
    EXPECT_EQ(GetPlayer()->getStandState(), UNIT_STAND_STATE_DEAD);
    EXPECT_TRUE(StandStatePacketCapture::GetStates().empty());

    GetPlayer()->SetStandState(UNIT_STAND_STATE_SUBMERGED);
    StandStatePacketCapture::Clear();

    ASSERT_TRUE(ProcessMove(GetPlayer(), GetPlayer(), MSG_MOVE_START_FORWARD, MOVEMENTFLAG_FORWARD));
    EXPECT_EQ(GetPlayer()->getStandState(), UNIT_STAND_STATE_SUBMERGED);
    EXPECT_TRUE(StandStatePacketCapture::GetStates().empty());
}

TEST_F(StandStateMovementTest, CharmedCreatureStandsUpOnMovement)
{
    TestCreature* creature = CreateTestCreature(100, 1000, TEST_FACTION_HOSTILE_TO_MONSTERS);
    creature->Relocate(StartPos);

    for (uint8 state : { uint8(UNIT_STAND_STATE_SIT), uint8(UNIT_STAND_STATE_SLEEP), uint8(UNIT_STAND_STATE_KNEEL) })
    {
        creature->SetStandState(state);
        ASSERT_TRUE(ProcessMove(creature, nullptr, MSG_MOVE_START_FORWARD, MOVEMENTFLAG_FORWARD));
        EXPECT_EQ(creature->getStandState(), UNIT_STAND_STATE_STAND);
    }

    creature->SetStandState(UNIT_STAND_STATE_SUBMERGED);
    ASSERT_TRUE(ProcessMove(creature, nullptr, MSG_MOVE_START_FORWARD, MOVEMENTFLAG_FORWARD));
    EXPECT_EQ(creature->getStandState(), UNIT_STAND_STATE_SUBMERGED);
}

TEST_F(StandStateMovementTest, NotSeatedAuraRemovedWhenMovingFromSitOrKneel)
{
    SpellInfo const* foodSpell = BuildNotSeatedAuraSpell();

    ASSERT_NE(GetPlayer()->AddAura(foodSpell, MAX_EFFECT_MASK, GetPlayer()), nullptr);
    ASSERT_EQ(GetPlayer()->getStandState(), UNIT_STAND_STATE_SIT);
    ASSERT_TRUE(GetPlayer()->HasAura(SPELL_TEST_FOOD));

    ASSERT_TRUE(ProcessMove(GetPlayer(), GetPlayer(), MSG_MOVE_START_FORWARD, MOVEMENTFLAG_FORWARD));
    EXPECT_EQ(GetPlayer()->getStandState(), UNIT_STAND_STATE_STAND);
    EXPECT_FALSE(GetPlayer()->HasAura(SPELL_TEST_FOOD));

    ASSERT_NE(GetPlayer()->AddAura(foodSpell, MAX_EFFECT_MASK, GetPlayer()), nullptr);
    GetPlayer()->SetStandState(UNIT_STAND_STATE_KNEEL);
    ASSERT_TRUE(GetPlayer()->HasAura(SPELL_TEST_FOOD));

    ASSERT_TRUE(ProcessMove(GetPlayer(), GetPlayer(), MSG_MOVE_START_FORWARD, MOVEMENTFLAG_FORWARD));
    EXPECT_EQ(GetPlayer()->getStandState(), UNIT_STAND_STATE_STAND);
    EXPECT_FALSE(GetPlayer()->HasAura(SPELL_TEST_FOOD));
}
