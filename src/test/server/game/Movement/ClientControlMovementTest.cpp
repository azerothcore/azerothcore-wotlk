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
#include "DBCStores.h"
#include "MovementGenerator.h"
#include "MoveSpline.h"
#include "MoveSplineInit.h"
#include "ObjectAccessor.h"
#include "Opcodes.h"
#include "ScriptDefines/MovementHandlerScript.h"
#include "ScriptMgr.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include "gtest/gtest.h"
#include <optional>
#include <vector>

/*
 * A client that loses control of a player stops it: it clears the moving and turning flags and keeps the others. It
 * tells the server only with CMSG_MOVE_NOT_ACTIVE_MOVER, and only for its own player when no spline moves it.
 */

namespace
{
    constexpr uint32 TEST_DISPLAY_ID = 90150;
    constexpr uint32 TEST_MODEL_ID = 90150;

    Position const StartPos(10.0f, 20.0f, 30.0f, 1.0f);

    class CapturePlayer : public TestPlayer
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

        // The movement flags in the last movement packet other players got for this player
        std::optional<uint32> LastFlagsSeenByOthers() const
        {
            for (auto itr = _sent.rbegin(); itr != _sent.rend(); ++itr)
            {
                switch (itr->GetOpcode())
                {
                    case MSG_MOVE_START_STRAFE_LEFT:
                    case MSG_MOVE_HEARTBEAT:
                    case MSG_MOVE_SET_RUN_SPEED:
                    {
                        WorldPacket copy(*itr);
                        ObjectGuid guid;
                        copy >> guid.ReadAsPacked();
                        return copy.read<uint32>();
                    }
                    default:
                        break;
                }
            }

            return std::nullopt;
        }

    private:
        mutable std::vector<WorldPacket> _sent;
    };

    // Keeps what the other players get about it
    class CaptureVehicle : public TestCreature
    {
    public:
        using TestCreature::SendMessageToSet;

        void SendMessageToSet(WorldPacket const* data, bool /*self*/) const override { Sent.push_back(*data); }

        mutable std::vector<WorldPacket> Sent;
    };

    class ClientControlMovementTest : public IntegrationTestFixture
    {
    protected:
        static void SetUpTestSuite()
        {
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

            _player = CreateCapturePlayer(9881, "Charmed");
            _priest = CreateCapturePlayer(9882, "Priest");
            _creature = CreateTestCreature(9883, 90151, TEST_FACTION_HOSTILE_TO_ALL);
            _creature->Relocate(StartPos);
            GetTestMap()->GetObjectsStore().Insert<Creature>(_creature->GetGUID(), _creature);
        }

        void TearDown() override
        {
            _player->RemoveCharmedBy(nullptr);
            _player->SetMover(_player);
            _priest->SetMover(_priest);
            for (Player* player : { _player, _priest })
                ObjectAccessor::RemoveObject<Player>(player);

            GetTestMap()->GetObjectsStore().Remove<Creature>(_creature->GetGUID());
            IntegrationTestFixture::TearDown();
        }

        CapturePlayer* CreateCapturePlayer(ObjectGuid::LowType guidLow, std::string const& name)
        {
            auto* session = new WorldSession(guidLow, std::string(name), 0, nullptr, SEC_PLAYER,
                EXPANSION_WRATH_OF_THE_LICH_KING, 0, LOCALE_enUS, 0, false, false, 0);
            session->InitRBACDataForTest();
            session->IncrementOrderCounter(); // initial order counter starts above _mapChangeOrderCounter (0)

            auto* player = new CapturePlayer(session);
            player->ForceInitValues(guidLow);
            player->SetUInt32Value(UNIT_FIELD_DISPLAYID, TEST_DISPLAY_ID);
            player->SetUInt32Value(UNIT_FIELD_NATIVEDISPLAYID, TEST_DISPLAY_ID);
            player->SetUnitFlag(UNIT_FLAG_PLAYER_CONTROLLED);
            session->SetPlayer(player);
            player->SetSession(session);
            player->SetMap(GetTestMap());
            player->SetMaxHealth(10000);
            player->SetHealth(10000);
            player->setDeathState(DeathState::Alive);
            player->Relocate(StartPos);
            player->AddToWorld();
            ObjectAccessor::AddObject<Player>(player);
            return player;
        }

        MovementInfo MakeMovementInfo(uint32 flags) const
        {
            MovementInfo mi;
            mi.guid = _player->GetGUID();
            mi.flags = flags;
            mi.time = 1000;
            mi.pos.Relocate(StartPos);
            return mi;
        }

        // The client that moves the player starts to strafe left
        void Strafe(Player* controller)
        {
            MovementInfo mi = MakeMovementInfo(MOVEMENTFLAG_STRAFE_LEFT);
            WorldPacket packet(MSG_MOVE_START_STRAFE_LEFT, 64);
            controller->GetSession()->WriteMovementInfo(&packet, &mi);
            controller->GetSession()->HandleMovementOpcodes(packet);
            ASSERT_TRUE(_player->HasUnitMovementFlag(MOVEMENTFLAG_STRAFE_LEFT));
        }

        void SendRunSpeedAck(uint32 flags)
        {
            WorldPacket packet(CMSG_FORCE_RUN_SPEED_CHANGE_ACK, 64);
            packet << _player->GetGUID().WriteAsPacked();
            packet << _player->GetSession()->GetOrderCounter();
            packet << flags;
            packet << uint16(0);
            packet << uint32(1000);
            packet << StartPos.GetPositionX() << StartPos.GetPositionY() << StartPos.GetPositionZ();
            packet << StartPos.GetOrientation();
            packet << uint32(0); // fallTime
            packet << _player->GetSpeed(MOVE_RUN);
            _player->GetSession()->HandleForceSpeedChangeAck(packet);
        }

        void SendNotActiveMover()
        {
            MovementInfo mi = MakeMovementInfo(MOVEMENTFLAG_NONE);
            WorldPacket packet(CMSG_MOVE_NOT_ACTIVE_MOVER, 64);
            _player->GetSession()->WriteMovementInfo(&packet, &mi);
            _player->GetSession()->HandleMoveNotActiveMover(packet);
        }

        CapturePlayer* _player = nullptr;
        CapturePlayer* _priest = nullptr;
        TestCreature* _creature = nullptr;
    };
}

// While the charm lasts the player's movement packets are dropped: a strafe flag left behind would keep it "moving",
// and every spell with a cast time would fail, until its first movement packet after the charm.
// cppcheck-suppress syntaxError
TEST_F(ClientControlMovementTest, CharmStopsStrafingPlayer)
{
    Strafe(_player);

    ASSERT_TRUE(_player->SetCharmedBy(_creature, CHARM_TYPE_CHARM));

    EXPECT_FALSE(_player->isMoving());
    EXPECT_EQ(_player->LastFlagsSeenByOthers(), uint32(MOVEMENTFLAG_NONE));
}

// Only what the client clears too: how the player moves (swimming, flying, rooted, ...) stays.
// cppcheck-suppress syntaxError
TEST_F(ClientControlMovementTest, CharmKeepsTheOtherMovementFlags)
{
    std::vector<uint32> const kept =
    {
        MOVEMENTFLAG_WATERWALKING | MOVEMENTFLAG_FALLING_SLOW,
        MOVEMENTFLAG_SWIMMING | MOVEMENTFLAG_HOVER,
        MOVEMENTFLAG_CAN_FLY | MOVEMENTFLAG_FLYING,
        MOVEMENTFLAG_ROOT
    };

    for (uint32 flags : kept)
    {
        _player->SetUnitMovementFlags(flags | MOVEMENTFLAG_MASK_MOVING_OR_TURN);

        ASSERT_TRUE(_player->SetCharmedBy(_creature, CHARM_TYPE_CHARM));
        EXPECT_EQ(_player->GetUnitMovementFlags(), flags);
        _player->RemoveCharmedBy(_creature);
    }
}

// Fear and confuse start their movement first: the forward flag belongs to that spline, the strafe flag doesn't.
// cppcheck-suppress syntaxError
TEST_F(ClientControlMovementTest, SplineKeepsItsForwardFlag)
{
    Strafe(_player);

    Movement::MoveSplineInit init(_player);
    init.MoveTo(StartPos.GetPositionX() + 20.0f, StartPos.GetPositionY(), StartPos.GetPositionZ());
    init.Launch();
    ASSERT_FALSE(_player->movespline->Finalized());

    _player->SetClientControl(_player, false);

    EXPECT_FALSE(_player->HasUnitMovementFlag(MOVEMENTFLAG_STRAFE_LEFT));
    EXPECT_TRUE(_player->HasUnitMovementFlag(MOVEMENTFLAG_FORWARD));
}

// The charmer's client moves the player during Mind Control and stops it, without any packet, when that ends.
// cppcheck-suppress syntaxError
TEST_F(ClientControlMovementTest, EndOfPossessionStopsThePlayer)
{
    ASSERT_TRUE(_player->SetCharmedBy(_priest, CHARM_TYPE_POSSESS));
    Strafe(_priest);

    // a late packet of the charmed player's own client doesn't stop what the charmer does
    SendNotActiveMover();
    EXPECT_TRUE(_player->HasUnitMovementFlag(MOVEMENTFLAG_STRAFE_LEFT));

    _player->RemoveCharmedBy(_priest);

    EXPECT_FALSE(_player->isMoving());
    EXPECT_EQ(_player->LastFlagsSeenByOthers(), uint32(MOVEMENTFLAG_NONE));
}

// The client of a driver who is ejected or killed with a turn key held stops the vehicle without any packet.
// cppcheck-suppress syntaxError
TEST_F(ClientControlMovementTest, VehicleStopsTurningWhenItsDriverLeaves)
{
    CaptureVehicle cannon;
    cannon.SetupForCombatTest(GetTestMap(), 9884, 90152);
    cannon.SetUnitMovementFlags(MOVEMENTFLAG_ROOT | MOVEMENTFLAG_LEFT | MOVEMENTFLAG_PITCH_UP);
    _player->SetMover(&cannon);
    cannon.Sent.clear();

    _player->SetClientControl(&cannon, false);
    _player->SetMover(_player);
    cannon.CleanupCombatState();

    EXPECT_EQ(cannon.GetUnitMovementFlags(), uint32(MOVEMENTFLAG_ROOT));
    ASSERT_FALSE(cannon.Sent.empty());
    WorldPacket packet = cannon.Sent.back();
    EXPECT_EQ(packet.GetOpcode(), MSG_MOVE_HEARTBEAT);
    ObjectGuid guid;
    packet >> guid.ReadAsPacked();
    EXPECT_EQ(guid, cannon.GetGUID());
    EXPECT_EQ(packet.read<uint32>(), uint32(MOVEMENTFLAG_ROOT));
}

// A speed change right before the charm: the client acks it before it stops, still with its strafe flag.
// cppcheck-suppress syntaxError
TEST_F(ClientControlMovementTest, AckSentBeforeTheStopDoesNotKeepThePlayerMoving)
{
    Strafe(_player);
    ASSERT_TRUE(_player->SetCharmedBy(_creature, CHARM_TYPE_CHARM));

    SendRunSpeedAck(MOVEMENTFLAG_STRAFE_LEFT);
    SendNotActiveMover();

    EXPECT_FALSE(_player->isMoving());
    EXPECT_EQ(_player->LastFlagsSeenByOthers(), uint32(MOVEMENTFLAG_NONE));
}
