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
#include "Battleground.h"
#include "BattlegroundMgr.h"
#include "DBCStores.h"
#include "MovementGenerator.h"
#include "Opcodes.h"
#include "PlayerMovementMgr.h"
#include "ScriptDefines/AllBattlegroundScript.h"
#include "ScriptDefines/MovementHandlerScript.h"
#include "ScriptMgr.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include "gtest/gtest.h"
#include <chrono>
#include <thread>
#include <vector>

namespace
{
    constexpr uint32 CONTROLLER_MAX_HEALTH = 3000;
    constexpr uint32 VICTIM_MAX_HEALTH = 10000;
    constexpr uint32 TEST_BG_INSTANCE_ID = 9401;
    constexpr uint32 TEST_DISPLAY_ID = 90025;
    constexpr uint32 TEST_MODEL_ID = 90025;
    Position const StartPos(10.0f, 20.0f, 30.0f, 1.0f);
    Position const NearbyPos(13.0f, 20.0f, 30.0f, 1.0f);
    Position const UnderMapPos(10.0f, 20.0f, -2000.0f, 1.0f);

    class PacketCapturePlayer : public TestPlayer
    {
    public:
        using TestPlayer::SendMessageToSet;
        using TestPlayer::TestPlayer;

        void SendMessageToSet(WorldPacket const* data, bool /*self*/) const override
        {
            _sent.push_back(*data);
        }

        void SendMessageToSet(WorldPacket const* data, Player const* /*skipped_rcvr*/) const override
        {
            _sent.push_back(*data);
        }

        bool HasBroadcastRecipients(Player const* /*skipped_rcvr*/) const override { return true; }

        void ClearSentPackets() { _sent.clear(); }
        std::vector<WorldPacket> const& SentPackets() const { return _sent; }

    private:
        mutable std::vector<WorldPacket> _sent;
    };

    class UnderMapTrackingBattleground : public Battleground
    {
    public:
        bool HandlePlayerUnderMap(Player* player) override
        {
            HandledPlayer = player;
            return true;
        }

        Player* HandledPlayer = nullptr;
    };

    class ControlledMoverValidationTest : public IntegrationTestFixture
    {
    protected:
        static void SetUpTestSuite()
        {
            ScriptRegistry<AllBattlegroundScript>::InitEnabledHooksIfNeeded(ALLBATTLEGROUNDHOOK_END);
            ScriptRegistry<MovementHandlerScript>::InitEnabledHooksIfNeeded(MOVEMENTHOOK_END);
            if (!sMovementGeneratorRegistry->HasItem(IDLE_MOTION_TYPE))
                (new IdleMovementFactory())->RegisterSelf();

            auto* modelData = new CreatureModelDataEntry{};
            modelData->Id = TEST_MODEL_ID;
            modelData->Scale = 1.0f;
            modelData->CollisionWidth = 1.0f;
            modelData->CollisionHeight = 2.0f;
            sCreatureModelDataStore.SetEntry(TEST_MODEL_ID, modelData);

            auto* displayInfo = new CreatureDisplayInfoEntry{};
            displayInfo->Displayid = TEST_DISPLAY_ID;
            displayInfo->ModelId = TEST_MODEL_ID;
            displayInfo->scale = 1.0f;
            sCreatureDisplayInfoStore.SetEntry(TEST_DISPLAY_ID, displayInfo);
        }

        static void TearDownTestSuite()
        {
            sCreatureDisplayInfoStore.SetEntry(TEST_DISPLAY_ID, nullptr);
            sCreatureModelDataStore.SetEntry(TEST_MODEL_ID, nullptr);
        }

        void SetUp() override
        {
            IntegrationTestFixture::SetUp();

            Controller = CreateCapturePlayer(9701, "Controller", CONTROLLER_MAX_HEALTH);
            Victim = CreateCapturePlayer(9702, "Controlled", VICTIM_MAX_HEALTH);

            Controller->Relocate(StartPos);
            Victim->Relocate(StartPos);
            Controller->SetMover(Victim);
        }

        void TearDown() override
        {
            if (Controller)
                Controller->SetMover(Controller);

            IntegrationTestFixture::TearDown();
        }

        PacketCapturePlayer* CreateCapturePlayer(ObjectGuid::LowType guidLow, std::string const& name, uint32 maxHealth)
        {
            auto* session = new WorldSession(guidLow, std::string(name), 0, nullptr, SEC_PLAYER,
                EXPANSION_WRATH_OF_THE_LICH_KING, 0, LOCALE_enUS, 0, false, false, 0);
            session->InitRBACDataForTest();

            auto* player = new PacketCapturePlayer(session);
            player->ForceInitValues(guidLow);
            player->SetUInt32Value(UNIT_FIELD_DISPLAYID, TEST_DISPLAY_ID);
            player->SetUInt32Value(UNIT_FIELD_NATIVEDISPLAYID, TEST_DISPLAY_ID);
            session->SetPlayer(player);
            player->SetSession(session);
            player->SetMap(GetTestMap());
            player->SetMaxHealth(maxHealth);
            player->SetHealth(maxHealth);
            player->setDeathState(DeathState::Alive);
            player->AddToWorld();

            return player;
        }

        MovementInfo MakeMovementInfo(Unit const* mover, Position const& pos, uint32 fallTime = 0)
        {
            MovementInfo mi;
            mi.guid = mover->GetGUID();
            mi.flags = 0;
            mi.flags2 = 0;
            mi.time = 1000;
            mi.pos.Relocate(pos);
            mi.fallTime = fallTime;
            return mi;
        }

        WorldPacket BuildMovePacket(Opcodes opcode, Unit const* mover, Position const& pos, uint32 fallTime = 0)
        {
            MovementInfo mi = MakeMovementInfo(mover, pos, fallTime);
            WorldPacket packet(opcode, 64);
            Controller->GetSession()->WriteMovementInfo(&packet, &mi);
            return packet;
        }

        WorldPacket BuildAckPacket(Opcodes opcode, Unit const* mover, uint32 counter, Position const& pos)
        {
            MovementInfo mi = MakeMovementInfo(mover, pos);
            WorldPacket packet(opcode, 64);
            packet << mover->GetPackGUID();
            packet << counter;
            packet << mi.flags;
            packet << mi.flags2;
            packet << mi.time;
            packet << mi.pos.GetPositionX() << mi.pos.GetPositionY() << mi.pos.GetPositionZ()
                   << mi.pos.GetOrientation();
            packet << mi.fallTime;
            return packet;
        }

        PacketCapturePlayer* Controller = nullptr;
        PacketCapturePlayer* Victim = nullptr;
    };
}

// cppcheck-suppress syntaxError
TEST_F(ControlledMoverValidationTest, ControlledPlayerUnderMapHeartbeatRejected)
{
    WorldPacket packet = BuildMovePacket(MSG_MOVE_HEARTBEAT, Victim, UnderMapPos);

    Controller->GetSession()->HandleMovementOpcodes(packet);

    EXPECT_TRUE(Victim->IsAlive());
    EXPECT_EQ(Victim->GetHealth(), VICTIM_MAX_HEALTH);
    EXPECT_FALSE(Victim->HasPlayerFlag(PLAYER_FLAGS_IS_OUT_OF_BOUNDS));
    EXPECT_FLOAT_EQ(Victim->GetPositionX(), StartPos.GetPositionX());
    EXPECT_FLOAT_EQ(Victim->GetPositionY(), StartPos.GetPositionY());
    EXPECT_FLOAT_EQ(Victim->GetPositionZ(), StartPos.GetPositionZ());
    EXPECT_TRUE(Victim->SentPackets().empty());
}

// cppcheck-suppress syntaxError
TEST_F(ControlledMoverValidationTest, ControlledPlayerUnderMapFallLandDealsNoFallDamage)
{
    Victim->GetMovementMgr().SetFallInformation(0, StartPos.GetPositionZ());
    WorldPacket packet = BuildMovePacket(MSG_MOVE_FALL_LAND, Victim, UnderMapPos, 10000);

    Controller->GetSession()->HandleMovementOpcodes(packet);

    EXPECT_TRUE(Victim->IsAlive());
    EXPECT_EQ(Victim->GetHealth(), VICTIM_MAX_HEALTH);
    EXPECT_FALSE(Victim->HasPlayerFlag(PLAYER_FLAGS_IS_OUT_OF_BOUNDS));
    EXPECT_FLOAT_EQ(Victim->GetPositionZ(), StartPos.GetPositionZ());
    EXPECT_TRUE(Victim->SentPackets().empty());
}

// cppcheck-suppress syntaxError
TEST_F(ControlledMoverValidationTest, ControlledPlayerUnderMapRootAckRejected)
{
    WorldPacket packet = BuildAckPacket(CMSG_FORCE_MOVE_ROOT_ACK, Victim, 1, UnderMapPos);

    Controller->GetSession()->HandleMoveRootAck(packet);

    EXPECT_TRUE(Victim->IsAlive());
    EXPECT_EQ(Victim->GetHealth(), VICTIM_MAX_HEALTH);
    EXPECT_FALSE(Victim->HasPlayerFlag(PLAYER_FLAGS_IS_OUT_OF_BOUNDS));
    EXPECT_FLOAT_EQ(Victim->GetPositionZ(), StartPos.GetPositionZ());
    EXPECT_TRUE(Victim->SentPackets().empty());
}

// cppcheck-suppress syntaxError
TEST_F(ControlledMoverValidationTest, ControlledPlayerUnderMapKnockBackAckRejected)
{
    WorldPacket packet = BuildAckPacket(CMSG_MOVE_KNOCK_BACK_ACK, Victim, 1, UnderMapPos);

    Controller->GetSession()->HandleMoveKnockBackAck(packet);

    EXPECT_TRUE(Victim->IsAlive());
    EXPECT_EQ(Victim->GetHealth(), VICTIM_MAX_HEALTH);
    EXPECT_FALSE(Victim->HasPlayerFlag(PLAYER_FLAGS_IS_OUT_OF_BOUNDS));
    EXPECT_FLOAT_EQ(Victim->GetPositionZ(), StartPos.GetPositionZ());
    EXPECT_TRUE(Victim->SentPackets().empty());
}

// cppcheck-suppress syntaxError
TEST_F(ControlledMoverValidationTest, ControlledPlayerInBoundsMoveAppliedAndRelayed)
{
    WorldPacket packet = BuildMovePacket(MSG_MOVE_HEARTBEAT, Victim, NearbyPos);

    Controller->GetSession()->HandleMovementOpcodes(packet);

    EXPECT_TRUE(Victim->IsAlive());
    EXPECT_EQ(Victim->GetHealth(), VICTIM_MAX_HEALTH);
    EXPECT_FLOAT_EQ(Victim->GetPositionX(), NearbyPos.GetPositionX());
    EXPECT_FLOAT_EQ(Victim->GetPositionY(), NearbyPos.GetPositionY());
    EXPECT_FLOAT_EQ(Victim->GetPositionZ(), NearbyPos.GetPositionZ());
    ASSERT_EQ(Victim->SentPackets().size(), 1u);
    EXPECT_EQ(Victim->SentPackets()[0].GetOpcode(), MSG_MOVE_HEARTBEAT);
}

// cppcheck-suppress syntaxError
TEST_F(ControlledMoverValidationTest, SelfUnderMapStillKillsPlayer)
{
    Victim->SetMover(Victim);
    WorldPacket packet = BuildMovePacket(MSG_MOVE_HEARTBEAT, Victim, UnderMapPos);

    Victim->GetSession()->HandleMovementOpcodes(packet);

    EXPECT_FALSE(Victim->IsAlive());
    EXPECT_EQ(Victim->GetHealth(), 0u);
    EXPECT_TRUE(Victim->HasPlayerFlag(PLAYER_FLAGS_IS_OUT_OF_BOUNDS));
}

// After a tiny fall the client keeps its fall timer, so the start height stays at the top while the player walks downhill
// cppcheck-suppress syntaxError
TEST_F(ControlledMoverValidationTest, StepDownAfterWalkingDownhillDealsNoFallDamage)
{
    Position top = StartPos;
    top.m_positionZ = 100.0f;
    Position slope = StartPos;
    slope.m_positionZ = 71.0f;
    Position bottom = StartPos;
    bottom.m_positionZ = 70.0f;

    Victim->GetMovementMgr().UpdateFallInformationIfNeed(MakeMovementInfo(Victim, top, 16), MSG_MOVE_HEARTBEAT);
    std::this_thread::sleep_for(std::chrono::milliseconds(1500));   // the walk, long enough for a fall that hurts
    Victim->GetMovementMgr().UpdateFallInformationIfNeed(MakeMovementInfo(Victim, slope, 33), MSG_MOVE_HEARTBEAT);

    Victim->GetMovementMgr().HandleFall(MakeMovementInfo(Victim, bottom, 300));

    EXPECT_EQ(Victim->GetHealth(), VICTIM_MAX_HEALTH);
}

// cppcheck-suppress syntaxError
TEST_F(ControlledMoverValidationTest, UnderMapRelocationPassesMoverToBattleground)
{
    UnderMapTrackingBattleground bg;
    bg.SetBgTypeID(BATTLEGROUND_BE);
    bg.SetInstanceID(TEST_BG_INSTANCE_ID);
    bg.SetBgMap(reinterpret_cast<BattlegroundMap*>(GetTestMap()));
    sBattlegroundMgr->AddBattleground(&bg);

    Victim->SetBattlegroundId(TEST_BG_INSTANCE_ID, BATTLEGROUND_BE, 0, false, false, TEAM_ALLIANCE);

    MovementInfo mi = MakeMovementInfo(Victim, UnderMapPos);
    Controller->GetSession()->HandleMoverRelocation(mi, Victim);

    EXPECT_EQ(bg.HandledPlayer, Victim);

    Victim->SetBattlegroundId(0, BATTLEGROUND_TYPE_NONE, 0, false, false, TEAM_NEUTRAL);
    bg.SetBgMap(nullptr);
    sBattlegroundMgr->RemoveBattleground(BATTLEGROUND_BE, TEST_BG_INSTANCE_ID);
}

// cppcheck-suppress syntaxError
TEST_F(ControlledMoverValidationTest, UnderMapRelocationUsesMoverMaxHealth)
{
    MovementInfo mi = MakeMovementInfo(Victim, UnderMapPos);
    Controller->GetSession()->HandleMoverRelocation(mi, Victim);

    EXPECT_FALSE(Victim->IsAlive());
    EXPECT_EQ(Victim->GetHealth(), 0u);

    uint32 envDamageAmount = 0;
    for (WorldPacket const& pkt : Victim->SentPackets())
    {
        if (pkt.GetOpcode() != SMSG_ENVIRONMENTAL_DAMAGE_LOG)
            continue;

        WorldPacket copy = pkt;
        ObjectGuid victimGuid;
        uint8 type = 0;
        copy >> victimGuid >> type >> envDamageAmount;
    }

    EXPECT_EQ(envDamageAmount, VICTIM_MAX_HEALTH);
}
