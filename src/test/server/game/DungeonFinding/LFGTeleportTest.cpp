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

// Game headers first: IntegrationTestFixture.h has using namespace testing, which clashes with Field and Optional.
#include "Define.h"
#include "GameTime.h"
#include "Group.h"
#include "LFGMgr.h"
#include "MotionMaster.h"
#include "MoveSpline.h"
#include "MovementGenerator.h"
#include "Object.h"
#include "ObjectGuid.h"
#include "Opcodes.h"
#include "Player.h"
#include "PlayerMovementMgr.h"
#include "Position.h"
#include "ScriptDefines/ServerScript.h"
#include "SharedDefines.h"
#include "Unit.h"
#include "UnitDefines.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include "TestPlayer.h"
#include <gtest/gtest.h>
#include <memory>
#include <vector>

namespace
{
constexpr uint32 TEST_DUNGEON_ID = 900401;
constexpr float JUMP_START_Z = 60.0f;
constexpr float BELOW_JUMP_Z = 55.0f;
constexpr float DEST_X = 100.0f;
constexpr float DEST_Y = 200.0f;
constexpr float DEST_Z = 50.0f;
constexpr float DEST_O = 1.5f;

class LfgTeleportPacketCapture : public ServerScript
{
public:
    LfgTeleportPacketCapture() : ServerScript("LfgTeleportPacketCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (!Capturing || session != Session || packet.GetOpcode() != SMSG_LFG_TELEPORT_DENIED)
            return;

        WorldPacket copy(packet);
        uint32 reason = 0;
        copy >> reason;
        DeniedReasons.push_back(reason);
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new LfgTeleportPacketCapture();
    }

    inline static LfgTeleportPacketCapture* Instance = nullptr;
    inline static WorldSession* Session = nullptr;
    inline static bool Capturing = false;
    inline static std::vector<uint32> DeniedReasons;
};

struct LfgTeleportTestGroup : Group
{
    LfgTeleportTestGroup(uint32 id, Player* member)
    {
        m_guid = ObjectGuid::Create<HighGuid::Group>(id);
        m_leaderGuid = member->GetGUID();
        m_groupType = GROUPTYPE_LFG;
        m_memberSlots.push_back({ member->GetGUID(), member->GetName(), 0, 0, 0 });
        member->SetGroup(this, 0);
    }
};
}

class LFGTeleportTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        GameTime::UpdateGameTimers();
        LfgTeleportPacketCapture::EnsureRegistered();

        lfg::LFGDungeonData& dungeon = sLFGMgr->LfgDungeonStore[TEST_DUNGEON_ID];
        dungeon.id = TEST_DUNGEON_ID;
        dungeon.type = lfg::LFG_TYPE_DUNGEON;
        dungeon.map = 0;
        dungeon.x = DEST_X;
        dungeon.y = DEST_Y;
        dungeon.z = DEST_Z;
        dungeon.o = DEST_O;

        Traveller = CreateTestPlayer(9501, "LfgTeleport");
        Traveller->setTeamId(TEAM_ALLIANCE);
        Traveller->Relocate(0.0f, 0.0f, JUMP_START_Z, 0.0f);
        Traveller->GetMovementMgr().SetMustDelayTeleport(true);

        LfgGroup = std::make_unique<LfgTeleportTestGroup>(9500, Traveller);
        sLFGMgr->SetDungeon(LfgGroup->GetGUID(), TEST_DUNGEON_ID);

        LfgTeleportPacketCapture::Session = Traveller->GetSession();
        LfgTeleportPacketCapture::DeniedReasons.clear();
        LfgTeleportPacketCapture::Capturing = true;
    }

    void TearDown() override
    {
        LfgTeleportPacketCapture::Capturing = false;
        LfgTeleportPacketCapture::Session = nullptr;
        LfgTeleportPacketCapture::DeniedReasons.clear();

        if (Traveller)
            Traveller->SetGroup(nullptr);

        if (LfgGroup)
            sLFGMgr->GroupsStore.erase(LfgGroup->GetGUID());

        sLFGMgr->LfgDungeonStore.erase(TEST_DUNGEON_ID);
        LfgGroup.reset();
        IntegrationTestFixture::TearDown();
    }

    // Record a jump start at JUMP_START_Z, then switch into swimming or flying below it without landing.
    void JumpThenMoveBelow(uint32 movementFlags, uint16 moveOpcode)
    {
        MovementInfo jumpInfo;
        jumpInfo.guid = Traveller->GetGUID();
        jumpInfo.flags = MOVEMENTFLAG_FALLING;
        jumpInfo.pos.Relocate(0.0f, 0.0f, JUMP_START_Z, 0.0f);
        jumpInfo.fallTime = 0;
        Traveller->GetMovementMgr().UpdateFallInformationIfNeed(jumpInfo, MSG_MOVE_JUMP);

        Traveller->Relocate(0.0f, 0.0f, BELOW_JUMP_Z, 0.0f);
        Traveller->SetUnitMovementFlags(movementFlags);

        MovementInfo moveInfo;
        moveInfo.guid = Traveller->GetGUID();
        moveInfo.flags = movementFlags;
        moveInfo.pos.Relocate(0.0f, 0.0f, BELOW_JUMP_Z, 0.0f);
        moveInfo.fallTime = 500;
        Traveller->GetMovementMgr().UpdateFallInformationIfNeed(moveInfo, moveOpcode);
    }

    TestPlayer* Traveller = nullptr;
    std::unique_ptr<LfgTeleportTestGroup> LfgGroup;
};

// cppcheck-suppress syntaxError
TEST_F(LFGTeleportTest, SwimmingPlayerBelowLastJumpHeightCanTeleport)
{
    JumpThenMoveBelow(MOVEMENTFLAG_SWIMMING, MSG_MOVE_START_SWIM);

    sLFGMgr->TeleportPlayer(Traveller, false);

    EXPECT_TRUE(LfgTeleportPacketCapture::DeniedReasons.empty());
    EXPECT_TRUE(Traveller->GetMovementMgr().IsBeingTeleportedFar());
    WorldLocation const& dest = Traveller->GetMovementMgr().GetTeleportDest();
    EXPECT_EQ(dest.GetMapId(), 0u);
    EXPECT_FLOAT_EQ(dest.GetPositionX(), DEST_X);
    EXPECT_FLOAT_EQ(dest.GetPositionY(), DEST_Y);
    EXPECT_FLOAT_EQ(dest.GetPositionZ(), DEST_Z);
}

// cppcheck-suppress syntaxError
TEST_F(LFGTeleportTest, FlyingPlayerBelowLastJumpHeightCanTeleport)
{
    JumpThenMoveBelow(MOVEMENTFLAG_CAN_FLY | MOVEMENTFLAG_FLYING, CMSG_MOVE_SET_FLY);

    sLFGMgr->TeleportPlayer(Traveller, false);

    EXPECT_TRUE(LfgTeleportPacketCapture::DeniedReasons.empty());
    EXPECT_TRUE(Traveller->GetMovementMgr().IsBeingTeleportedFar());
    WorldLocation const& dest = Traveller->GetMovementMgr().GetTeleportDest();
    EXPECT_EQ(dest.GetMapId(), 0u);
    EXPECT_FLOAT_EQ(dest.GetPositionX(), DEST_X);
    EXPECT_FLOAT_EQ(dest.GetPositionY(), DEST_Y);
    EXPECT_FLOAT_EQ(dest.GetPositionZ(), DEST_Z);
}

// The old height check only saw the second half of a jump
// cppcheck-suppress syntaxError
TEST_F(LFGTeleportTest, JumpingPlayerAboveJumpStartIsRefused)
{
    MovementInfo jumpInfo;
    jumpInfo.guid = Traveller->GetGUID();
    jumpInfo.flags = MOVEMENTFLAG_FALLING;
    jumpInfo.pos.Relocate(0.0f, 0.0f, JUMP_START_Z, 0.0f);
    Traveller->GetMovementMgr().UpdateFallInformationIfNeed(jumpInfo, MSG_MOVE_JUMP);
    Traveller->Relocate(0.0f, 0.0f, JUMP_START_Z + 1.0f, 0.0f);
    Traveller->SetUnitMovementFlags(MOVEMENTFLAG_FALLING);

    sLFGMgr->TeleportPlayer(Traveller, false);

    ASSERT_EQ(LfgTeleportPacketCapture::DeniedReasons.size(), 1u);
    EXPECT_EQ(LfgTeleportPacketCapture::DeniedReasons[0], uint32(lfg::LFG_TELEPORTERROR_FALLING));
    EXPECT_FALSE(Traveller->GetMovementMgr().IsBeingTeleportedFar());
}

// cppcheck-suppress syntaxError
TEST_F(LFGTeleportTest, ServerJumpRefusesTeleportUntilEnded)
{
    if (!sMovementGeneratorRegistry->HasItem(IDLE_MOTION_TYPE))
        (new IdleMovementFactory())->RegisterSelf();

    Traveller->GetMotionMaster()->Initialize();
    Traveller->GetMotionMaster()->MoveJump(10.0f, 0.0f, JUMP_START_Z, 10.0f, 10.0f);
    ASSERT_TRUE(Traveller->IsOnParabolicSpline());

    sLFGMgr->TeleportPlayer(Traveller, false);

    ASSERT_EQ(LfgTeleportPacketCapture::DeniedReasons.size(), 1u);
    EXPECT_EQ(LfgTeleportPacketCapture::DeniedReasons[0], uint32(lfg::LFG_TELEPORTERROR_FALLING));
    EXPECT_FALSE(Traveller->GetMovementMgr().IsBeingTeleportedFar());

    LfgTeleportPacketCapture::DeniedReasons.clear();
    Traveller->movespline->updateState(Traveller->movespline->Duration() + 1);
    Traveller->DisableSpline();
    Traveller->GetMotionMaster()->UpdateMotion(0);
    ASSERT_TRUE(Traveller->movespline->Finalized());
    ASSERT_FALSE(Traveller->IsOnParabolicSpline());

    sLFGMgr->TeleportPlayer(Traveller, false);

    EXPECT_TRUE(LfgTeleportPacketCapture::DeniedReasons.empty());
    EXPECT_TRUE(Traveller->GetMovementMgr().IsBeingTeleportedFar());
    WorldLocation const& dest = Traveller->GetMovementMgr().GetTeleportDest();
    EXPECT_EQ(dest.GetMapId(), 0u);
    EXPECT_FLOAT_EQ(dest.GetPositionX(), DEST_X);
    EXPECT_FLOAT_EQ(dest.GetPositionY(), DEST_Y);
    EXPECT_FLOAT_EQ(dest.GetPositionZ(), DEST_Z);
}
