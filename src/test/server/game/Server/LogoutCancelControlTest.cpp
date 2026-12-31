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
#include "DBCStores.h"
#include "Define.h"
#include "IntegrationTestFixture.h"
#include "MotionMaster.h"
#include "MoveSpline.h"
#include "MovementGenerator.h"
#include "Opcodes.h"
#include "Player.h"
#include "ScriptDefines/ServerScript.h"
#include "TestCreature.h"
#include "TestPlayer.h"
#include "Unit.h"
#include "UnitDefines.h"
#include "WorldConfig.h"
#include "WorldMock.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include <algorithm>
#include <cstddef>
#include <gmock/gmock.h>
#include <gtest/gtest.h>
#include <utility>
#include <vector>

namespace
{
constexpr uint32 TEST_DISPLAY_ID = 90741;

// Fear and confusion look for a path, which needs the height of the model, and go back to the idle movement
void EnsureMovementData()
{
    if (!sMovementGeneratorRegistry->HasItem(IDLE_MOTION_TYPE))
        (new IdleMovementFactory())->RegisterSelf();

    if (sCreatureModelDataStore.LookupEntry(TEST_DISPLAY_ID))
        return;

    auto* model = new CreatureModelDataEntry{};
    model->Id = TEST_DISPLAY_ID;
    model->Scale = 1.0f;
    model->CollisionWidth = 1.0f;
    model->CollisionHeight = 2.0f;
    sCreatureModelDataStore.SetEntry(TEST_DISPLAY_ID, model);

    auto* display = new CreatureDisplayInfoEntry{};
    display->Displayid = TEST_DISPLAY_ID;
    display->ModelId = TEST_DISPLAY_ID;
    display->scale = 1.0f;
    sCreatureDisplayInfoStore.SetEntry(TEST_DISPLAY_ID, display);
}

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

    static std::size_t CountOpcode(uint16 opcode)
    {
        return static_cast<std::size_t>(std::count(_sentOpcodes.begin(), _sentOpcodes.end(), opcode));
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
        EnsureMovementData();

        _player = CreateTestPlayer(1, "LogoutTester");
        _player->SetUnitFlag(UNIT_FLAG_PLAYER_CONTROLLED);
        _player->SetStandState(UNIT_STAND_STATE_STAND);
        _player->SetNativeDisplayId(TEST_DISPLAY_ID);
        _player->SetDisplayId(TEST_DISPLAY_ID);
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

TEST_F(LogoutCancelControlTest, LogoutWhileRootedHoldsPlayerUntilCancelAndKeepsStandState)
{
    GetPlayer()->SetStandState(UNIT_STAND_STATE_SLEEP);
    GetPlayer()->SetControlled(true, UNIT_STATE_ROOT);
    LogoutCancelPacketCapture::Clear();

    RequestLogout();
    ASSERT_TRUE(GetPlayer()->HasUnitState(UNIT_STATE_LOGOUT_TIMER));
    ASSERT_TRUE(GetPlayer()->HasUnitFlag(UNIT_FLAG_STUNNED));
    EXPECT_EQ(GetPlayer()->getStandState(), UNIT_STAND_STATE_SLEEP);

    LogoutCancelPacketCapture::Clear();
    GetPlayer()->SetControlled(false, UNIT_STATE_ROOT);

    EXPECT_TRUE(GetPlayer()->HasUnitState(UNIT_STATE_LOGOUT_TIMER));
    EXPECT_TRUE(GetPlayer()->IsImmobilizedState());
    EXPECT_TRUE(GetPlayer()->HasUnitFlag(UNIT_FLAG_STUNNED));
    EXPECT_FALSE(LogoutCancelPacketCapture::HasOpcode(SMSG_FORCE_MOVE_UNROOT));

    LogoutCancelPacketCapture::Clear();
    CancelLogout();

    EXPECT_TRUE(LogoutCancelPacketCapture::HasOpcode(SMSG_LOGOUT_CANCEL_ACK));
    EXPECT_TRUE(LogoutCancelPacketCapture::HasOpcode(SMSG_FORCE_MOVE_UNROOT));
    EXPECT_FALSE(GetPlayer()->HasUnitState(UNIT_STATE_LOGOUT_TIMER));
    EXPECT_FALSE(GetPlayer()->HasUnitFlag(UNIT_FLAG_STUNNED));
    EXPECT_EQ(GetPlayer()->getStandState(), UNIT_STAND_STATE_SLEEP);
}

TEST_F(LogoutCancelControlTest, LogoutWhileStunnedHoldsPlayerAfterStunEndsAndKeepsRealStunOnCancel)
{
    GetPlayer()->SetControlled(true, UNIT_STATE_STUNNED);
    LogoutCancelPacketCapture::Clear();

    RequestLogout();
    ASSERT_TRUE(GetPlayer()->HasUnitState(UNIT_STATE_LOGOUT_TIMER));
    ASSERT_TRUE(GetPlayer()->HasUnitFlag(UNIT_FLAG_STUNNED));
    EXPECT_EQ(GetPlayer()->getStandState(), UNIT_STAND_STATE_STAND);

    LogoutCancelPacketCapture::Clear();
    GetPlayer()->SetControlled(false, UNIT_STATE_STUNNED);

    EXPECT_TRUE(GetPlayer()->HasUnitState(UNIT_STATE_LOGOUT_TIMER));
    EXPECT_TRUE(GetPlayer()->IsImmobilizedState());
    EXPECT_TRUE(GetPlayer()->HasUnitFlag(UNIT_FLAG_STUNNED));
    EXPECT_FALSE(LogoutCancelPacketCapture::HasOpcode(SMSG_FORCE_MOVE_UNROOT));

    LogoutCancelPacketCapture::Clear();
    CancelLogout();

    EXPECT_FALSE(GetPlayer()->HasUnitState(UNIT_STATE_LOGOUT_TIMER));
    EXPECT_FALSE(GetPlayer()->HasUnitFlag(UNIT_FLAG_STUNNED));
    EXPECT_TRUE(LogoutCancelPacketCapture::HasOpcode(SMSG_FORCE_MOVE_UNROOT));

    GetPlayer()->SetControlled(true, UNIT_STATE_STUNNED);
    RequestLogout();
    ASSERT_TRUE(GetPlayer()->HasUnitState(UNIT_STATE_LOGOUT_TIMER));
    LogoutCancelPacketCapture::Clear();

    CancelLogout();

    EXPECT_FALSE(GetPlayer()->HasUnitState(UNIT_STATE_LOGOUT_TIMER));
    EXPECT_TRUE(GetPlayer()->HasUnitState(UNIT_STATE_STUNNED));
    EXPECT_TRUE(GetPlayer()->HasUnitFlag(UNIT_FLAG_STUNNED));
    EXPECT_FALSE(LogoutCancelPacketCapture::HasOpcode(SMSG_FORCE_MOVE_UNROOT));

    LogoutCancelPacketCapture::Clear();
    GetPlayer()->SetControlled(false, UNIT_STATE_STUNNED);

    EXPECT_FALSE(GetPlayer()->HasUnitFlag(UNIT_FLAG_STUNNED));
    EXPECT_TRUE(LogoutCancelPacketCapture::HasOpcode(SMSG_FORCE_MOVE_UNROOT));
}

TEST_F(LogoutCancelControlTest, LogoutWhileConfusedStopsMovementAndResendsForceRootWhenConfuseEnds)
{
    GetPlayer()->SetControlled(true, UNIT_STATE_CONFUSED);
    LogoutCancelPacketCapture::Clear();

    RequestLogout();
    ASSERT_TRUE(GetPlayer()->HasUnitState(UNIT_STATE_LOGOUT_TIMER));
    ASSERT_TRUE(GetPlayer()->HasUnitFlag(UNIT_FLAG_STUNNED));
    EXPECT_TRUE(GetPlayer()->HasUnitMovementFlag(MOVEMENTFLAG_ROOT));
    EXPECT_TRUE(LogoutCancelPacketCapture::HasOpcode(SMSG_SPLINE_MOVE_ROOT));
    EXPECT_EQ(GetPlayer()->getStandState(), UNIT_STAND_STATE_STAND);
    EXPECT_TRUE(GetPlayer()->movespline->Finalized());

    LogoutCancelPacketCapture::Clear();
    GetPlayer()->GetMotionMaster()->UpdateMotion(1);
    GetPlayer()->GetMotionMaster()->UpdateMotion(1500);

    EXPECT_TRUE(GetPlayer()->movespline->Finalized());
    EXPECT_FALSE(LogoutCancelPacketCapture::HasOpcode(SMSG_MONSTER_MOVE));

    LogoutCancelPacketCapture::Clear();
    GetPlayer()->SetControlled(false, UNIT_STATE_CONFUSED);

    EXPECT_FALSE(GetPlayer()->HasUnitState(UNIT_STATE_CONFUSED));
    EXPECT_FALSE(GetPlayer()->HasUnitFlag(UNIT_FLAG_CONFUSED));
    EXPECT_TRUE(GetPlayer()->HasUnitState(UNIT_STATE_LOGOUT_TIMER));
    EXPECT_TRUE(GetPlayer()->HasUnitFlag(UNIT_FLAG_STUNNED));
    EXPECT_FALSE(GetPlayer()->HasUnitMovementFlag(MOVEMENTFLAG_ROOT));
    EXPECT_EQ(LogoutCancelPacketCapture::CountOpcode(SMSG_FORCE_MOVE_ROOT), 1u);
    EXPECT_FALSE(LogoutCancelPacketCapture::HasOpcode(SMSG_FORCE_MOVE_UNROOT));

    LogoutCancelPacketCapture::Clear();
    CancelLogout();

    EXPECT_TRUE(LogoutCancelPacketCapture::HasOpcode(SMSG_LOGOUT_CANCEL_ACK));
    EXPECT_TRUE(LogoutCancelPacketCapture::HasOpcode(SMSG_FORCE_MOVE_UNROOT));
    EXPECT_FALSE(GetPlayer()->HasUnitState(UNIT_STATE_LOGOUT_TIMER));
    EXPECT_FALSE(GetPlayer()->HasUnitFlag(UNIT_FLAG_STUNNED));
    EXPECT_FALSE(GetPlayer()->HasUnitMovementFlag(MOVEMENTFLAG_ROOT));

    // When a real root is already active, ending confuse must not send a second force root.
    GetPlayer()->SetControlled(true, UNIT_STATE_ROOT);
    GetPlayer()->SetControlled(true, UNIT_STATE_CONFUSED);
    RequestLogout();
    ASSERT_TRUE(GetPlayer()->HasUnitState(UNIT_STATE_LOGOUT_TIMER));
    LogoutCancelPacketCapture::Clear();

    GetPlayer()->SetControlled(false, UNIT_STATE_CONFUSED);

    EXPECT_FALSE(GetPlayer()->HasUnitMovementFlag(MOVEMENTFLAG_ROOT));
    EXPECT_EQ(LogoutCancelPacketCapture::CountOpcode(SMSG_FORCE_MOVE_ROOT), 1u);

    CancelLogout();
    GetPlayer()->SetControlled(false, UNIT_STATE_ROOT);
}

TEST_F(LogoutCancelControlTest, CancelLogoutWhileConfusedResumesConfusedMovement)
{
    GetPlayer()->SetControlled(true, UNIT_STATE_CONFUSED);
    LogoutCancelPacketCapture::Clear();

    RequestLogout();
    ASSERT_TRUE(GetPlayer()->HasUnitState(UNIT_STATE_LOGOUT_TIMER));
    ASSERT_TRUE(GetPlayer()->movespline->Finalized());

    LogoutCancelPacketCapture::Clear();
    GetPlayer()->GetMotionMaster()->UpdateMotion(1);
    GetPlayer()->GetMotionMaster()->UpdateMotion(1500);

    EXPECT_TRUE(GetPlayer()->movespline->Finalized());
    EXPECT_FALSE(LogoutCancelPacketCapture::HasOpcode(SMSG_MONSTER_MOVE));

    LogoutCancelPacketCapture::Clear();
    CancelLogout();

    EXPECT_TRUE(LogoutCancelPacketCapture::HasOpcode(SMSG_LOGOUT_CANCEL_ACK));
    EXPECT_TRUE(LogoutCancelPacketCapture::HasOpcode(SMSG_SPLINE_MOVE_UNROOT));
    EXPECT_FALSE(GetPlayer()->HasUnitState(UNIT_STATE_LOGOUT_TIMER));
    EXPECT_FALSE(GetPlayer()->HasUnitFlag(UNIT_FLAG_STUNNED));
    EXPECT_FALSE(GetPlayer()->HasUnitMovementFlag(MOVEMENTFLAG_ROOT));
    EXPECT_TRUE(GetPlayer()->HasUnitState(UNIT_STATE_CONFUSED));
    EXPECT_TRUE(GetPlayer()->HasUnitFlag(UNIT_FLAG_CONFUSED));

    LogoutCancelPacketCapture::Clear();
    GetPlayer()->GetMotionMaster()->UpdateMotion(1);
    GetPlayer()->GetMotionMaster()->UpdateMotion(1500);

    EXPECT_TRUE(LogoutCancelPacketCapture::HasOpcode(SMSG_MONSTER_MOVE));
    EXPECT_FALSE(GetPlayer()->movespline->Finalized());

    GetPlayer()->SetControlled(false, UNIT_STATE_CONFUSED);
}

TEST_F(LogoutCancelControlTest, LogoutWhileFearedStopsMovementAndResendsForceRootWhenFearEnds)
{
    TestCreature* enemy = CreateTestCreature(2, 12345, TEST_FACTION_HOSTILE_TO_ALL);

    RequestLogout();
    ASSERT_TRUE(GetPlayer()->HasUnitState(UNIT_STATE_LOGOUT_TIMER));

    GetPlayer()->SetControlled(true, UNIT_STATE_FLEEING, enemy, true);
    GetPlayer()->GetMotionMaster()->UpdateMotion(500);

    EXPECT_TRUE(GetPlayer()->HasUnitState(UNIT_STATE_FLEEING));
    EXPECT_FALSE(GetPlayer()->HasUnitState(UNIT_STATE_FLEEING_MOVE));

    LogoutCancelPacketCapture::Clear();
    GetPlayer()->SetControlled(false, UNIT_STATE_FLEEING);

    EXPECT_FALSE(GetPlayer()->HasUnitState(UNIT_STATE_FLEEING));
    EXPECT_FALSE(GetPlayer()->HasUnitFlag(UNIT_FLAG_FLEEING));
    EXPECT_TRUE(GetPlayer()->HasUnitState(UNIT_STATE_LOGOUT_TIMER));
    EXPECT_TRUE(GetPlayer()->HasUnitFlag(UNIT_FLAG_STUNNED));
    EXPECT_FALSE(GetPlayer()->HasUnitMovementFlag(MOVEMENTFLAG_ROOT));
    EXPECT_EQ(LogoutCancelPacketCapture::CountOpcode(SMSG_FORCE_MOVE_ROOT), 1u);
    EXPECT_FALSE(LogoutCancelPacketCapture::HasOpcode(SMSG_FORCE_MOVE_UNROOT));

    LogoutCancelPacketCapture::Clear();
    CancelLogout();

    EXPECT_TRUE(LogoutCancelPacketCapture::HasOpcode(SMSG_LOGOUT_CANCEL_ACK));
    EXPECT_TRUE(LogoutCancelPacketCapture::HasOpcode(SMSG_FORCE_MOVE_UNROOT));
    EXPECT_FALSE(GetPlayer()->HasUnitState(UNIT_STATE_LOGOUT_TIMER));
    EXPECT_FALSE(GetPlayer()->HasUnitFlag(UNIT_FLAG_STUNNED));

    GetPlayer()->SetControlled(true, UNIT_STATE_FLEEING, enemy, true);
    LogoutCancelPacketCapture::Clear();

    RequestLogout();
    ASSERT_TRUE(GetPlayer()->HasUnitState(UNIT_STATE_LOGOUT_TIMER));
    ASSERT_TRUE(GetPlayer()->HasUnitFlag(UNIT_FLAG_STUNNED));
    EXPECT_TRUE(GetPlayer()->HasUnitMovementFlag(MOVEMENTFLAG_ROOT));
    EXPECT_TRUE(LogoutCancelPacketCapture::HasOpcode(SMSG_SPLINE_MOVE_ROOT));

    LogoutCancelPacketCapture::Clear();
    GetPlayer()->SetControlled(false, UNIT_STATE_FLEEING);

    EXPECT_TRUE(GetPlayer()->HasUnitState(UNIT_STATE_LOGOUT_TIMER));
    EXPECT_TRUE(GetPlayer()->HasUnitFlag(UNIT_FLAG_STUNNED));
    EXPECT_FALSE(GetPlayer()->HasUnitMovementFlag(MOVEMENTFLAG_ROOT));
    EXPECT_EQ(LogoutCancelPacketCapture::CountOpcode(SMSG_FORCE_MOVE_ROOT), 1u);
    EXPECT_FALSE(LogoutCancelPacketCapture::HasOpcode(SMSG_FORCE_MOVE_UNROOT));

    LogoutCancelPacketCapture::Clear();
    CancelLogout();

    EXPECT_TRUE(LogoutCancelPacketCapture::HasOpcode(SMSG_LOGOUT_CANCEL_ACK));
    EXPECT_TRUE(LogoutCancelPacketCapture::HasOpcode(SMSG_FORCE_MOVE_UNROOT));
    EXPECT_FALSE(GetPlayer()->HasUnitState(UNIT_STATE_LOGOUT_TIMER));
    EXPECT_FALSE(GetPlayer()->HasUnitFlag(UNIT_FLAG_STUNNED));
    EXPECT_FALSE(GetPlayer()->HasUnitMovementFlag(MOVEMENTFLAG_ROOT));
}

TEST_F(LogoutCancelControlTest, SecondRefusedLogoutRequestReleasesLogoutHoldWithoutClearingRealRoot)
{
    RequestLogout();
    ASSERT_TRUE(GetPlayer()->HasUnitState(UNIT_STATE_LOGOUT_TIMER));
    ASSERT_TRUE(GetPlayer()->HasUnitFlag(UNIT_FLAG_STUNNED));
    ASSERT_EQ(GetPlayer()->getStandState(), UNIT_STAND_STATE_SIT);

    GetPlayer()->SetControlled(true, UNIT_STATE_ROOT);
    GetPlayer()->SetUnitFlag(UNIT_FLAG_IN_COMBAT);
    LogoutCancelPacketCapture::Clear();

    RequestLogout();

    EXPECT_TRUE(LogoutCancelPacketCapture::HasOpcode(SMSG_LOGOUT_RESPONSE));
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

TEST_F(LogoutCancelControlTest, SecondAcceptedLogoutRequestDoesNotSendDuplicateRoot)
{
    RequestLogout();
    ASSERT_TRUE(GetPlayer()->HasUnitState(UNIT_STATE_LOGOUT_TIMER));
    LogoutCancelPacketCapture::Clear();

    RequestLogout();

    EXPECT_TRUE(LogoutCancelPacketCapture::HasOpcode(SMSG_LOGOUT_RESPONSE));
    EXPECT_TRUE(GetPlayer()->HasUnitState(UNIT_STATE_LOGOUT_TIMER));
    EXPECT_TRUE(GetPlayer()->HasUnitFlag(UNIT_FLAG_STUNNED));
    EXPECT_EQ(LogoutCancelPacketCapture::CountOpcode(SMSG_FORCE_MOVE_ROOT), 0u);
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

TEST_F(LogoutCancelControlTest, AfkLogoutWithoutAreaEntryDoesNotTreatPositionAsSanctuary)
{
    ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_AFK_PREVENT_LOGOUT)).WillByDefault(Return(1u));
    GetPlayer()->SetZoneAndAreaForTest(0, 0);
    GetPlayer()->SetPlayerFlag(PLAYER_FLAGS_AFK);
    LogoutCancelPacketCapture::Clear();

    RequestLogout();

    EXPECT_TRUE(LogoutCancelPacketCapture::HasOpcode(SMSG_LOGOUT_RESPONSE));
    EXPECT_TRUE(GetPlayer()->HasUnitState(UNIT_STATE_LOGOUT_TIMER));
}
