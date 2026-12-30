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

#include "CharacterPackets.h"
#include "Define.h"
#include "IntegrationTestFixture.h"
#include "Opcodes.h"
#include "ScriptDefines/ServerScript.h"
#include "TestPlayer.h"
#include "Unit.h"
#include "UnitDefines.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include <algorithm>
#include <gtest/gtest.h>
#include <utility>
#include <vector>

namespace
{
class LogoutCancelPacketCapture : public ServerScript
{
public:
    LogoutCancelPacketCapture()
        : ServerScript("LogoutCancelPacketCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (session != _session)
            return;

        _sentOpcodes.push_back(packet.GetOpcode());
    }

    static void Start(WorldSession* session)
    {
        if (!_instance)
            _instance = new LogoutCancelPacketCapture();

        _session = session;
        _sentOpcodes.clear();
    }

    static void Stop()
    {
        _session = nullptr;
        _sentOpcodes.clear();
    }

    static void Clear() { _sentOpcodes.clear(); }

    static bool HasOpcode(uint16 opcode)
    {
        return std::find(_sentOpcodes.begin(), _sentOpcodes.end(), opcode) != _sentOpcodes.end();
    }

private:
    inline static LogoutCancelPacketCapture* _instance = nullptr;
    inline static WorldSession* _session = nullptr;
    inline static std::vector<uint16> _sentOpcodes;
};

class LogoutCancelControlTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        _player = CreateTestPlayer(1, "LogoutTester");
        _player->SetUnitFlag(UNIT_FLAG_PLAYER_CONTROLLED);
        _player->SetStandState(UNIT_STAND_STATE_STAND);
        LogoutCancelPacketCapture::Start(_player->GetSession());
    }

    void TearDown() override
    {
        LogoutCancelPacketCapture::Stop();
        IntegrationTestFixture::TearDown();
    }

    void RequestLogout()
    {
        WorldPacket raw(CMSG_LOGOUT_REQUEST, 0);
        WorldPackets::Character::LogoutRequest packet(std::move(raw));
        _player->GetSession()->HandleLogoutRequestOpcode(packet);
    }

    void CancelLogout()
    {
        WorldPacket raw(CMSG_LOGOUT_CANCEL, 0);
        WorldPackets::Character::LogoutCancel packet(std::move(raw));
        _player->GetSession()->HandleLogoutCancelOpcode(packet);
    }

    TestPlayer* GetPlayer() { return _player; }

private:
    TestPlayer* _player = nullptr;
};
}

TEST_F(LogoutCancelControlTest, CancelWhileRootedClearsLogoutHoldAndKeepsRoot)
{
    RequestLogout();
    ASSERT_TRUE(GetPlayer()->HasUnitState(UNIT_STATE_LOGOUT_TIMER));
    ASSERT_TRUE(GetPlayer()->HasUnitFlag(UNIT_FLAG_STUNNED));
    ASSERT_EQ(GetPlayer()->getStandState(), UNIT_STAND_STATE_SIT);

    GetPlayer()->SetControlled(true, UNIT_STATE_ROOT);
    LogoutCancelPacketCapture::Clear();

    CancelLogout();

    EXPECT_TRUE(LogoutCancelPacketCapture::HasOpcode(SMSG_LOGOUT_CANCEL_ACK));
    EXPECT_FALSE(GetPlayer()->HasUnitState(UNIT_STATE_LOGOUT_TIMER));
    EXPECT_FALSE(GetPlayer()->HasUnitFlag(UNIT_FLAG_STUNNED));
    EXPECT_EQ(GetPlayer()->getStandState(), UNIT_STAND_STATE_STAND);
    EXPECT_TRUE(GetPlayer()->HasUnitState(UNIT_STATE_ROOT));
    EXPECT_FALSE(LogoutCancelPacketCapture::HasOpcode(SMSG_FORCE_MOVE_UNROOT));

    LogoutCancelPacketCapture::Clear();
    GetPlayer()->SetControlled(false, UNIT_STATE_ROOT);

    EXPECT_FALSE(GetPlayer()->HasUnitState(UNIT_STATE_ROOT));
    EXPECT_TRUE(LogoutCancelPacketCapture::HasOpcode(SMSG_FORCE_MOVE_UNROOT));
}

TEST_F(LogoutCancelControlTest, CancelWhileStunnedClearsLogoutTimerAndKeepsStun)
{
    RequestLogout();
    ASSERT_TRUE(GetPlayer()->HasUnitState(UNIT_STATE_LOGOUT_TIMER));

    GetPlayer()->SetControlled(true, UNIT_STATE_STUNNED);
    LogoutCancelPacketCapture::Clear();

    CancelLogout();

    EXPECT_TRUE(LogoutCancelPacketCapture::HasOpcode(SMSG_LOGOUT_CANCEL_ACK));
    EXPECT_FALSE(GetPlayer()->HasUnitState(UNIT_STATE_LOGOUT_TIMER));
    EXPECT_TRUE(GetPlayer()->HasUnitState(UNIT_STATE_STUNNED));
    EXPECT_TRUE(GetPlayer()->HasUnitFlag(UNIT_FLAG_STUNNED));
    EXPECT_FALSE(LogoutCancelPacketCapture::HasOpcode(SMSG_FORCE_MOVE_UNROOT));

    LogoutCancelPacketCapture::Clear();
    GetPlayer()->SetControlled(false, UNIT_STATE_STUNNED);

    EXPECT_FALSE(GetPlayer()->HasUnitState(UNIT_STATE_STUNNED));
    EXPECT_FALSE(GetPlayer()->HasUnitFlag(UNIT_FLAG_STUNNED));
    EXPECT_TRUE(LogoutCancelPacketCapture::HasOpcode(SMSG_FORCE_MOVE_UNROOT));
}

TEST_F(LogoutCancelControlTest, CancelWhileConfusedClearsLogoutHoldAndUnroots)
{
    RequestLogout();
    ASSERT_TRUE(GetPlayer()->HasUnitState(UNIT_STATE_LOGOUT_TIMER));

    GetPlayer()->AddUnitState(UNIT_STATE_CONFUSED);
    GetPlayer()->SetUnitFlag(UNIT_FLAG_CONFUSED);
    GetPlayer()->AddUnitMovementFlag(MOVEMENTFLAG_ROOT);
    LogoutCancelPacketCapture::Clear();

    CancelLogout();

    EXPECT_TRUE(LogoutCancelPacketCapture::HasOpcode(SMSG_LOGOUT_CANCEL_ACK));
    EXPECT_FALSE(GetPlayer()->HasUnitState(UNIT_STATE_LOGOUT_TIMER));
    EXPECT_FALSE(GetPlayer()->HasUnitFlag(UNIT_FLAG_STUNNED));
    EXPECT_EQ(GetPlayer()->getStandState(), UNIT_STAND_STATE_STAND);
    EXPECT_TRUE(GetPlayer()->HasUnitState(UNIT_STATE_CONFUSED));
    EXPECT_TRUE(GetPlayer()->HasUnitFlag(UNIT_FLAG_CONFUSED));
    EXPECT_FALSE(GetPlayer()->HasUnitMovementFlag(MOVEMENTFLAG_ROOT));
    EXPECT_TRUE(LogoutCancelPacketCapture::HasOpcode(SMSG_SPLINE_MOVE_UNROOT));
}

TEST_F(LogoutCancelControlTest, RootEndingDuringLogoutKeepsLogoutRootUntilCancel)
{
    RequestLogout();
    GetPlayer()->SetControlled(true, UNIT_STATE_ROOT);
    LogoutCancelPacketCapture::Clear();

    GetPlayer()->SetControlled(false, UNIT_STATE_ROOT);

    EXPECT_TRUE(GetPlayer()->HasUnitState(UNIT_STATE_LOGOUT_TIMER));
    EXPECT_TRUE(GetPlayer()->IsImmobilizedState());
    EXPECT_TRUE(GetPlayer()->HasUnitFlag(UNIT_FLAG_STUNNED));
    EXPECT_FALSE(LogoutCancelPacketCapture::HasOpcode(SMSG_FORCE_MOVE_UNROOT));

    LogoutCancelPacketCapture::Clear();
    CancelLogout();

    EXPECT_FALSE(GetPlayer()->HasUnitState(UNIT_STATE_LOGOUT_TIMER));
    EXPECT_FALSE(GetPlayer()->IsImmobilizedState());
    EXPECT_FALSE(GetPlayer()->HasUnitFlag(UNIT_FLAG_STUNNED));
    EXPECT_EQ(GetPlayer()->getStandState(), UNIT_STAND_STATE_STAND);
    EXPECT_TRUE(LogoutCancelPacketCapture::HasOpcode(SMSG_FORCE_MOVE_UNROOT));
}

TEST_F(LogoutCancelControlTest, StunEndingDuringLogoutKeepsLogoutHoldUntilCancel)
{
    RequestLogout();
    GetPlayer()->SetControlled(true, UNIT_STATE_STUNNED);
    LogoutCancelPacketCapture::Clear();

    GetPlayer()->SetControlled(false, UNIT_STATE_STUNNED);

    EXPECT_TRUE(GetPlayer()->HasUnitState(UNIT_STATE_LOGOUT_TIMER));
    EXPECT_TRUE(GetPlayer()->IsImmobilizedState());
    EXPECT_TRUE(GetPlayer()->HasUnitFlag(UNIT_FLAG_STUNNED));
    EXPECT_FALSE(LogoutCancelPacketCapture::HasOpcode(SMSG_FORCE_MOVE_UNROOT));

    LogoutCancelPacketCapture::Clear();
    CancelLogout();

    EXPECT_FALSE(GetPlayer()->HasUnitState(UNIT_STATE_LOGOUT_TIMER));
    EXPECT_FALSE(GetPlayer()->IsImmobilizedState());
    EXPECT_FALSE(GetPlayer()->HasUnitFlag(UNIT_FLAG_STUNNED));
    EXPECT_TRUE(LogoutCancelPacketCapture::HasOpcode(SMSG_FORCE_MOVE_UNROOT));
}

TEST_F(LogoutCancelControlTest, CancelAfterControlLossBeforeRequestDoesNotUndoUnsetHold)
{
    GetPlayer()->SetStandState(UNIT_STAND_STATE_SLEEP);
    GetPlayer()->SetControlled(true, UNIT_STATE_ROOT);

    RequestLogout();
    ASSERT_FALSE(GetPlayer()->HasUnitState(UNIT_STATE_LOGOUT_TIMER));
    ASSERT_FALSE(GetPlayer()->HasUnitFlag(UNIT_FLAG_STUNNED));

    GetPlayer()->SetControlled(false, UNIT_STATE_ROOT);
    LogoutCancelPacketCapture::Clear();

    CancelLogout();

    EXPECT_TRUE(LogoutCancelPacketCapture::HasOpcode(SMSG_LOGOUT_CANCEL_ACK));
    EXPECT_FALSE(LogoutCancelPacketCapture::HasOpcode(SMSG_FORCE_MOVE_UNROOT));
    EXPECT_EQ(GetPlayer()->getStandState(), UNIT_STAND_STATE_SLEEP);
}

TEST_F(LogoutCancelControlTest, ResurrectionDuringLogoutKeepsLogoutRootUntilCancel)
{
    GetPlayer()->setDeathState(DeathState::Dead);
    RequestLogout();
    ASSERT_TRUE(GetPlayer()->HasUnitState(UNIT_STATE_LOGOUT_TIMER));
    LogoutCancelPacketCapture::Clear();

    GetPlayer()->ResurrectPlayer(1.0f);

    EXPECT_FALSE(LogoutCancelPacketCapture::HasOpcode(SMSG_FORCE_MOVE_UNROOT));

    CancelLogout();

    EXPECT_FALSE(GetPlayer()->IsImmobilizedState());
    EXPECT_TRUE(LogoutCancelPacketCapture::HasOpcode(SMSG_FORCE_MOVE_UNROOT));
}
