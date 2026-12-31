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
#include "MoveSplineInit.h"
#include "MovementGenerator.h"
#include "ObjectAccessor.h"
#include "Opcodes.h"
#include "ScriptDefines/MovementHandlerScript.h"
#include "ScriptMgr.h"
#include "SpellAuras.h"
#include "Vehicle.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include "SpellInfoTestHelper.h"
#include "gtest/gtest.h"
#include <optional>
#include <vector>

namespace
{
    constexpr uint32 TEST_DISPLAY_ID = 90120;
    constexpr uint32 TEST_MODEL_ID = 90120;
    constexpr uint32 TEST_VEHICLE_ID = 90121;
    constexpr uint32 TEST_SEAT_ID = 90122;
    constexpr uint32 TEST_VEHICLE_ENTRY = 90123;
    constexpr uint32 RIDE_VEHICLE_SPELL_ID = 46598;

    Position const VehiclePos(10.0f, 20.0f, 30.0f, 1.0f);

    // Keeps the packets the passenger sends to its viewers (the exit spline's SMSG_MONSTER_MOVE).
    class CapturePlayer : public TestPlayer
    {
    public:
        using TestPlayer::SendMessageToSet;
        using TestPlayer::TestPlayer;

        void SendMessageToSet(WorldPacket const* data, bool /*self*/) const override { _sent.push_back(*data); }
        void SendMessageToSet(WorldPacket const* data, Player const* /*skipped_rcvr*/) const override { _sent.push_back(*data); }

        void ClearSentPackets() { _sent.clear(); }
        std::vector<WorldPacket> const& SentPackets() const { return _sent; }

    private:
        mutable std::vector<WorldPacket> _sent;
    };

    // The u8 the client reads after the mover guid (and, for SMSG_MONSTER_MOVE_TRANSPORT, the transport guid and
    // seat) of the passenger's last monster move: 1 plays the seat's voluntary exit animations, 0 the forced ones.
    std::optional<uint8> LastMonsterMoveExitByte(CapturePlayer const* player)
    {
        std::optional<uint8> exitByte;
        for (WorldPacket packet : player->SentPackets())
        {
            if (packet.GetOpcode() != SMSG_MONSTER_MOVE && packet.GetOpcode() != SMSG_MONSTER_MOVE_TRANSPORT)
                continue;

            uint64 guid = 0;
            packet.readPackGUID(guid);
            if (packet.GetOpcode() == SMSG_MONSTER_MOVE_TRANSPORT)
            {
                uint64 transport = 0;
                packet.readPackGUID(transport);
                packet.read_skip<int8>();             // seat
            }
            exitByte = packet.read<uint8>();
        }
        return exitByte;
    }

    // The angle the passenger turns to at the end of its last monster move
    std::optional<float> LastMonsterMoveFacing(CapturePlayer const* player)
    {
        std::optional<float> facing;
        for (WorldPacket packet : player->SentPackets())
        {
            if (packet.GetOpcode() != SMSG_MONSTER_MOVE)
                continue;

            uint64 guid = 0;
            packet.readPackGUID(guid);
            packet.read_skip<uint8>();                // voluntary exit
            packet.read_skip(3 * sizeof(float) + sizeof(uint32)); // position, spline id
            if (packet.read<uint8>() == 4)                  // facing angle
                facing = packet.read<float>();
        }
        return facing;
    }

    class VehicleExitVoluntaryTest : public IntegrationTestFixture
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

            // A seat with only the voluntary exit animation, like most siege engine and mount passenger seats
            auto* seat = new VehicleSeatEntry{};
            seat->m_ID = TEST_SEAT_ID;
            seat->m_flags = VEHICLE_SEAT_FLAG_CAN_ENTER_OR_EXIT | VEHICLE_SEAT_FLAG_SHOULD_USE_VEH_SEAT_EXIT_ANIM_ON_VOLUNTARY_EXIT;
            sVehicleSeatStore.SetEntry(TEST_SEAT_ID, seat);

            auto* vehicle = new VehicleEntry{};
            vehicle->m_ID = TEST_VEHICLE_ID;
            vehicle->m_seatID[0] = TEST_SEAT_ID;
            sVehicleStore.SetEntry(TEST_VEHICLE_ID, vehicle);
        }

        static void TearDownTestSuite()
        {
            sVehicleStore.SetEntry(TEST_VEHICLE_ID, nullptr);
            sVehicleSeatStore.SetEntry(TEST_SEAT_ID, nullptr);
            sCreatureDisplayInfoStore.SetEntry(TEST_DISPLAY_ID, nullptr);
            sCreatureModelDataStore.SetEntry(TEST_MODEL_ID, nullptr);
        }

        void SetUp() override
        {
            IntegrationTestFixture::SetUp();

            // Ride Vehicle Hardcoded: the passenger's CONTROL_VEHICLE aura on the vehicle, amount 1 = seat 0
            _rideVehicleInfo = SpellInfoBuilder()
                .WithId(RIDE_VEHICLE_SPELL_ID)
                .WithEffect(0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_CONTROL_VEHICLE)
                .WithEffectBasePoints(0, 0)
                .WithEffectDieSides(0, 1)
                .BuildUnique();
            _durationEntry = {};
            _durationEntry.Duration[0] = -1;
            _durationEntry.Duration[1] = -1;
            _durationEntry.Duration[2] = -1;
            _rideVehicleInfo->DurationEntry = &_durationEntry;

            _passenger = CreateCapturePlayer(9851, "Passenger");
            _passenger->Relocate(VehiclePos);
        }

        void TearDown() override
        {
            if (_passenger)
            {
                if (_passenger->GetVehicle())
                    _passenger->_ExitVehicle();

                _passenger->SetMover(_passenger);
                _passenger->SetGuidValue(UNIT_FIELD_CHARM, ObjectGuid::Empty);
                ObjectAccessor::RemoveObject<Player>(_passenger);
            }

            if (_vehicle)
            {
                if (_vehicle->GetVehicleKit())
                    _vehicle->RemoveVehicleKit();

                GetTestMap()->GetObjectsStore().Remove<Creature>(_vehicle->GetGUID());
            }

            IntegrationTestFixture::TearDown();
        }

        CapturePlayer* CreateCapturePlayer(ObjectGuid::LowType guidLow, std::string const& name)
        {
            auto* session = new WorldSession(guidLow, std::string(name), 0, nullptr, SEC_PLAYER,
                EXPANSION_WRATH_OF_THE_LICH_KING, 0, LOCALE_enUS, 0, false, false, 0);
            session->InitRBACDataForTest();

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
            player->AddToWorld();
            ObjectAccessor::AddObject<Player>(player);
            return player;
        }

        // Seats the passenger the way a spellclick does: its CONTROL_VEHICLE aura on the vehicle.
        void BoardVehicle()
        {
            if (!_vehicle)
            {
                _vehicle = CreateTestCreature(9852, TEST_VEHICLE_ENTRY, TEST_FACTION_HOSTILE_TO_MONSTERS);
                _vehicle->SetUInt32Value(UNIT_FIELD_DISPLAYID, TEST_DISPLAY_ID);
                _vehicle->SetUInt32Value(UNIT_FIELD_NATIVEDISPLAYID, TEST_DISPLAY_ID);
                _vehicle->Relocate(VehiclePos);
                GetTestMap()->GetObjectsStore().Insert<Creature>(_vehicle->GetGUID(), _vehicle);
                ASSERT_TRUE(_vehicle->CreateVehicleKit(TEST_VEHICLE_ID, TEST_VEHICLE_ENTRY));
            }

            ASSERT_NE(_passenger->AddAura(_rideVehicleInfo.get(), 0x1, _vehicle), nullptr);
            ASSERT_EQ(_passenger->GetVehicleBase(), _vehicle);
            _passenger->ClearSentPackets();
        }

        void ExpectExitByte(uint8 expected)
        {
            EXPECT_EQ(_passenger->GetVehicle(), nullptr);
            std::optional<uint8> exitByte = LastMonsterMoveExitByte(_passenger);
            ASSERT_TRUE(exitByte.has_value()) << "no exit spline sent";
            EXPECT_EQ(*exitByte, expected);
        }

        std::unique_ptr<SpellInfo> _rideVehicleInfo;
        SpellDurationEntry _durationEntry;
        CapturePlayer* _passenger = nullptr;
        TestCreature* _vehicle = nullptr;
    };
}

// The passenger pressed Leave (VehicleExit): its exit spline tells the client to play the voluntary exit animations.
// cppcheck-suppress syntaxError
TEST_F(VehicleExitVoluntaryTest, RequestVehicleExitIsVoluntary)
{
    BoardVehicle();

    WorldPacket request(CMSG_REQUEST_VEHICLE_EXIT, 0);
    _passenger->GetSession()->HandleRequestVehicleExit(request);

    ExpectExitByte(1);
}

// The driver dismissed the vehicle it controls (the Leave button of a driver seat).
// cppcheck-suppress syntaxError
TEST_F(VehicleExitVoluntaryTest, DismissControlledVehicleIsVoluntary)
{
    BoardVehicle();
    // What a driver seat sets up: the passenger charms the vehicle and moves it (the charm itself needs creature
    // templates the test map does not have)
    _passenger->SetGuidValue(UNIT_FIELD_CHARM, _vehicle->GetGUID());
    _passenger->SetMover(_vehicle);

    MovementInfo mi;
    mi.guid = _vehicle->GetGUID();
    mi.time = 1000;
    mi.pos.Relocate(VehiclePos);

    WorldPacket dismiss(CMSG_DISMISS_CONTROLLED_VEHICLE, 64);
    _passenger->GetSession()->WriteMovementInfo(&dismiss, &mi);
    _passenger->GetSession()->HandleDismissControlledVehicle(dismiss);

    ExpectExitByte(1);
}

// Exits the passenger did not ask for keep the forced exit animations: a script removing it,
// cppcheck-suppress syntaxError
TEST_F(VehicleExitVoluntaryTest, ScriptedExitIsForced)
{
    BoardVehicle();

    _passenger->ExitVehicle();

    ExpectExitByte(0);
}

// the vehicle dying or despawning (every passenger thrown off),
// cppcheck-suppress syntaxError
TEST_F(VehicleExitVoluntaryTest, VehicleRemovingAllPassengersIsForced)
{
    BoardVehicle();

    _vehicle->GetVehicleKit()->RemoveAllPassengers();

    ExpectExitByte(0);
}

// and a voluntary exit does not carry over to the passenger's next, forced, exit.
// cppcheck-suppress syntaxError
TEST_F(VehicleExitVoluntaryTest, VoluntaryExitDoesNotCarryOver)
{
    BoardVehicle();
    WorldPacket request(CMSG_REQUEST_VEHICLE_EXIT, 0);
    _passenger->GetSession()->HandleRequestVehicleExit(request);
    ExpectExitByte(1);

    BoardVehicle();
    _vehicle->GetVehicleKit()->RemoveAllPassengers();

    ExpectExitByte(0);
}

// The flag belongs to the spline it was set on: the passenger's next spline, or a stop, clears it on the client again.
// cppcheck-suppress syntaxError
TEST_F(VehicleExitVoluntaryTest, OnlyTheSplineMarkedVoluntaryCarriesTheFlag)
{
    {
        Movement::MoveSplineInit init(_passenger);
        init.MoveTo(VehiclePos.GetPositionX() + 5.0f, VehiclePos.GetPositionY(), VehiclePos.GetPositionZ());
        init.SetVehicleExitVoluntary(true);
        init.Launch();
    }
    EXPECT_EQ(LastMonsterMoveExitByte(_passenger), std::optional<uint8>(1));

    {
        Movement::MoveSplineInit init(_passenger);
        init.MoveTo(VehiclePos.GetPositionX() + 10.0f, VehiclePos.GetPositionY(), VehiclePos.GetPositionZ());
        init.Launch();
    }
    EXPECT_EQ(LastMonsterMoveExitByte(_passenger), std::optional<uint8>(0));

    _passenger->ClearSentPackets();
    {
        Movement::MoveSplineInit init(_passenger);
        init.MoveTo(VehiclePos.GetPositionX() + 15.0f, VehiclePos.GetPositionY(), VehiclePos.GetPositionZ());
        init.SetVehicleExitVoluntary(true);
        init.Launch();
    }
    _passenger->ClearSentPackets();
    Movement::MoveSplineInit(_passenger).Stop();
    EXPECT_EQ(LastMonsterMoveExitByte(_passenger), std::optional<uint8>(0));
}

// The exit position has the direction the passenger looks in, not the vehicle.
// cppcheck-suppress syntaxError
TEST_F(VehicleExitVoluntaryTest, PassengerTurnsToTheDirectionOfTheExitPosition)
{
    BoardVehicle();
    Position const exitPos(VehiclePos.GetPositionX() + 5.0f, VehiclePos.GetPositionY(), VehiclePos.GetPositionZ(), 2.5f);
    _passenger->_ExitVehicle(&exitPos);

    std::optional<float> const facing = LastMonsterMoveFacing(_passenger);
    ASSERT_TRUE(facing.has_value()) << "no exit spline with an angle";
    EXPECT_FLOAT_EQ(*facing, 2.5f);
}
