/*
 * This file is part of the AzerothCore Project. See AUTHORS file for Copyright information
 *
 * This program is free software; you can redistribute it and/or modify it under the terms of the GNU General Public
 * License as published by the Free Software Foundation; either version 2 of the License, or (at your option) any later
 * version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied
 * warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License along with this program. If not, see
 * <http://www.gnu.org/licenses/>.
 */

// Game headers before IntegrationTestFixture.h (which pulls in using namespace testing).
#include "CharmInfo.h"
#include "Common.h"
#include "Creature.h"
#include "CreatureData.h"
#include "DBCEnums.h"
#include "DBCStores.h"
#include "DBCStructure.h"
#include "GridDefines.h"
#include "GridTerrainData.h"
#include "GridTerrainLoader.h"
#include "Map.h"
#include "MotionMaster.h"
#include "MoveSpline.h"
#include "MoveSplineInit.h"
#include "MoveSplineInitArgs.h"
#include "MovementGenerator.h"
#include "Object.h"
#include "ObjectAccessor.h"
#include "ObjectGuid.h"
#include "ObjectMgr.h"
#include "Opcodes.h"
#include "PassiveAI.h"
#include "Player.h"
#include "Position.h"
#include "ScriptDefines/MovementHandlerScript.h"
#include "ScriptDefines/ServerScript.h"
#include "ScriptMgr.h"
#include "SharedDefines.h"
#include "SpellAuraDefines.h"
#include "SpellInfo.h"
#include "SpellInfoTestHelper.h"
#include "StringFormat.h"
#include "Transport.h"
#include "Unit.h"
#include "UnitDefines.h"
#include "Vehicle.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include "TestMap.h"
#include "WorldMock.h"
#include "gmock/gmock.h"
#include "gtest/gtest.h"
#include <G3D/Vector3.h>
#include <cstddef>
#include <filesystem>
#include <fstream>
#include <memory>
#include <string>
#include <system_error>
#include <vector>

/*
 * When a player loses movement control of a vehicle or possessed creature, viewers must receive a stop monster move
 * and the unit's client movement flags must be cleared, without double-stopping or interrupting server-driven movement.
 */

namespace
{
    constexpr uint32 TEST_DISPLAY_ID = 90280;
    constexpr uint32 TEST_MODEL_ID = 90280;
    constexpr uint32 TEST_CTRL_VEHICLE_ID = 90281;
    constexpr uint32 TEST_DRIVER_SEAT_ID = 90283;
    constexpr uint32 TEST_PASSENGER_SEAT_ID = 90284;
    constexpr uint32 TEST_VEHICLE_ENTRY = 90285;
    constexpr uint32 TEST_RIDE_SPELL_ID = 90286;
    constexpr uint8 MONSTER_MOVE_STOP = 1;
    constexpr uint8 MONSTER_MOVE_FACING_ANGLE = 4;

    Position const StartPos(10.0f, 20.0f, 30.0f, 1.0f);
    Position const MovedPos(15.0f, 20.0f, 30.0f, 1.0f);
    Position const FarPos(50.0f, 60.0f, 30.0f, 1.0f);

    struct CapturedPacket
    {
        Player* Receiver = nullptr;
        uint16 Opcode = 0;
        ObjectGuid UnitGuid;
        uint8 MoveType = 0;
        uint8 AllowMove = 0;
        uint32 MoveFlags = 0;
        Position Pos;
    };

    class TestTransport : public Transport
    {
    public:
        explicit TestTransport(ObjectGuid::LowType guidLow)
        {
            Object::_Create(guidLow, 0, HighGuid::Mo_Transport);
        }

        void AddPassenger(WorldObject* /*passenger*/, bool /*withAll*/ = false) override { }
        void RemovePassenger(WorldObject* /*passenger*/, bool /*withAll*/ = false) override { }
    };

    class ControlledStopPacketCapture : public ServerScript
    {
    public:
        ControlledStopPacketCapture()
            : ServerScript("ControlledStopPacketCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

        void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
        {
            if (!Capturing)
                return;

            uint16 const opcode = packet.GetOpcode();
            if (opcode == SMSG_MONSTER_MOVE || opcode == SMSG_MONSTER_MOVE_TRANSPORT)
            {
                WorldPacket copy(packet);
                ObjectGuid guid;
                copy >> guid.ReadAsPacked();
                if (opcode == SMSG_MONSTER_MOVE_TRANSPORT)
                {
                    ObjectGuid transportGuid;
                    copy >> transportGuid.ReadAsPacked();
                    copy.read_skip<int8>();
                }

                copy.read_skip<uint8>(); // voluntary exit byte
                float x = copy.read<float>();
                float y = copy.read<float>();
                float z = copy.read<float>();
                copy.read_skip<uint32>(); // spline id
                uint8 const moveType = copy.read<uint8>();

                Packets.push_back(CapturedPacket{
                    session->GetPlayer(), opcode, guid, moveType, 0, 0, Position(x, y, z) });
            }
            else if (opcode == MSG_MOVE_HEARTBEAT)
            {
                WorldPacket copy(packet);
                ObjectGuid guid;
                copy >> guid.ReadAsPacked();
                uint32 const moveFlags = copy.read<uint32>();
                Packets.push_back(CapturedPacket{ session->GetPlayer(), opcode, guid, 0, 0, moveFlags, Position() });
            }
            else if (opcode == SMSG_CLIENT_CONTROL_UPDATE)
            {
                WorldPacket copy(packet);
                ObjectGuid guid;
                copy >> guid.ReadAsPacked();
                uint8 const allowMove = copy.read<uint8>();
                Packets.push_back(CapturedPacket{ session->GetPlayer(), opcode, guid, 0, allowMove, 0, Position() });
            }
        }

        static void Start()
        {
            if (!Instance)
                Instance = new ControlledStopPacketCapture();

            Packets.clear();
            Capturing = true;
        }

        static void Clear()
        {
            Packets.clear();
        }

        static void Stop()
        {
            Capturing = false;
            Packets.clear();
        }

        inline static ControlledStopPacketCapture* Instance = nullptr;
        inline static bool Capturing = false;
        inline static std::vector<CapturedPacket> Packets;
    };

    std::vector<CapturedPacket> FilterPackets(Player const* receiver, ObjectGuid unitGuid, uint16 opcode)
    {
        std::vector<CapturedPacket> result;
        for (CapturedPacket const& pkt : ControlledStopPacketCapture::Packets)
            if (pkt.Receiver == receiver && pkt.UnitGuid == unitGuid && pkt.Opcode == opcode)
                result.push_back(pkt);

        return result;
    }

    class ControlledUnitStopTest : public IntegrationTestFixture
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

            auto* driverSeat = new VehicleSeatEntry{};
            driverSeat->m_ID = TEST_DRIVER_SEAT_ID;
            driverSeat->m_flags = VEHICLE_SEAT_FLAG_CAN_ENTER_OR_EXIT | VEHICLE_SEAT_FLAG_CAN_CONTROL |
                VEHICLE_SEAT_FLAG_CAN_SWITCH;
            sVehicleSeatStore.SetEntry(TEST_DRIVER_SEAT_ID, driverSeat);

            auto* passengerSeat = new VehicleSeatEntry{};
            passengerSeat->m_ID = TEST_PASSENGER_SEAT_ID;
            passengerSeat->m_flags = VEHICLE_SEAT_FLAG_CAN_ENTER_OR_EXIT | VEHICLE_SEAT_FLAG_CAN_SWITCH;
            sVehicleSeatStore.SetEntry(TEST_PASSENGER_SEAT_ID, passengerSeat);

            auto* ctrlVehicle = new VehicleEntry{};
            ctrlVehicle->m_ID = TEST_CTRL_VEHICLE_ID;
            ctrlVehicle->m_seatID[0] = TEST_DRIVER_SEAT_ID;
            ctrlVehicle->m_seatID[1] = TEST_PASSENGER_SEAT_ID;
            sVehicleStore.SetEntry(TEST_CTRL_VEHICLE_ID, ctrlVehicle);
        }

        static void TearDownTestSuite()
        {
            sVehicleStore.SetEntry(TEST_CTRL_VEHICLE_ID, nullptr);
            sVehicleSeatStore.SetEntry(TEST_PASSENGER_SEAT_ID, nullptr);
            sVehicleSeatStore.SetEntry(TEST_DRIVER_SEAT_ID, nullptr);
            sCreatureDisplayInfoStore.SetEntry(TEST_DISPLAY_ID, nullptr);
            sCreatureModelDataStore.SetEntry(TEST_MODEL_ID, nullptr);
        }

        void SetUp() override
        {
            IntegrationTestFixture::SetUp();

            CreatureTemplate tmpl{};
            tmpl.Entry = TEST_VEHICLE_ENTRY;
            tmpl.faction = TEST_FACTION_HOSTILE_TO_MONSTERS;
            sObjectMgr->AddCreatureTemplateForTest(tmpl);

            _rideSpell = SpellInfoBuilder()
                .WithId(TEST_RIDE_SPELL_ID)
                .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_CONTROL_VEHICLE)
                .WithEffectBasePoints(EFFECT_0, 0)
                .WithEffectDieSides(EFFECT_0, 1)
                .BuildUnique();
            _durationEntry = {};
            _durationEntry.Duration[0] = -1;
            _durationEntry.Duration[1] = -1;
            _durationEntry.Duration[2] = -1;
            _rideSpell->DurationEntry = &_durationEntry;

            _driver = CreatePlayer(9981, "Driver");
            _observer = CreatePlayer(9982, "Observer");

            _vehicle = CreateVehicle(9983, TEST_CTRL_VEHICLE_ID);
            _observer->GetObjectVisibilityContainer().LinkWorldObjectVisibility(_driver);

            ControlledStopPacketCapture::Start();
        }

        void TearDown() override
        {
            ControlledStopPacketCapture::Stop();

            if (_driver->GetVehicle())
                _driver->ExitVehicle();

            for (TestCreature* creature : _vehicles)
            {
                creature->RemoveAllAuras();
                creature->RemoveCharmedBy(nullptr);
                if (creature->GetVehicleKit())
                    creature->RemoveVehicleKit();
            }

            _driver->SetMover(_driver);
            _driver->GetObjectVisibilityContainer().CleanVisibilityReferences();
            _observer->GetObjectVisibilityContainer().CleanVisibilityReferences();
            for (TestCreature* creature : _vehicles)
            {
                creature->GetObjectVisibilityContainer().CleanVisibilityReferences();
                GetTestMap()->GetObjectsStore().Remove<Creature>(creature->GetGUID());
            }

            ObjectAccessor::RemoveObject<Player>(_driver);
            ObjectAccessor::RemoveObject<Player>(_observer);

            sObjectMgr->RemoveCreatureTemplateForTest(TEST_VEHICLE_ENTRY);
            IntegrationTestFixture::TearDown();

            if (!_terrainDir.empty())
            {
                GridTerrainLoader::ResetTileCache();
                std::error_code ec;
                std::filesystem::remove_all(_terrainDir, ec);
                _terrainDir.clear();
            }
        }

        TestPlayer* CreatePlayer(ObjectGuid::LowType guidLow, std::string const& name)
        {
            TestPlayer* player = CreateTestPlayer(guidLow, name);
            player->GetSession()->IncrementOrderCounter();
            player->SetUnitFlag(UNIT_FLAG_PLAYER_CONTROLLED);
            player->SetDisplayId(TEST_DISPLAY_ID);
            player->SetNativeDisplayId(TEST_DISPLAY_ID);
            player->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
            player->SetMaxHealth(10000);
            player->SetHealth(10000);
            player->setDeathState(DeathState::Alive);
            player->Relocate(StartPos);
            ObjectAccessor::AddObject<Player>(player);
            return player;
        }

        TestCreature* CreateVehicle(ObjectGuid::LowType guidLow, uint32 vehicleId)
        {
            TestCreature* creature = CreateTestCreature(guidLow, TEST_VEHICLE_ENTRY, TEST_FACTION_HOSTILE_TO_MONSTERS);
            creature->SetEntry(TEST_VEHICLE_ENTRY);
            creature->SetDisplayId(TEST_DISPLAY_ID);
            creature->SetNativeDisplayId(TEST_DISPLAY_ID);
            creature->Relocate(StartPos);
            creature->SetHomePosition(StartPos);
            creature->AIM_Initialize(new NullCreatureAI(creature));
            GetTestMap()->GetObjectsStore().Insert<Creature>(creature->GetGUID(), creature);
            if (vehicleId)
            {
                EXPECT_TRUE(creature->CreateVehicleKit(vehicleId, TEST_VEHICLE_ENTRY));
            }

            _observer->GetObjectVisibilityContainer().LinkWorldObjectVisibility(creature);
            _driver->GetObjectVisibilityContainer().LinkWorldObjectVisibility(creature);
            _vehicles.push_back(creature);
            return creature;
        }

        void BoardVehicle(TestCreature* vehicle, TestPlayer* driver = nullptr)
        {
            TestPlayer* target = driver ? driver : _driver;
            ASSERT_NE(target->AddAura(_rideSpell.get(), 0x1, vehicle), nullptr);
            ASSERT_EQ(target->GetVehicleBase(), vehicle);
            ControlledStopPacketCapture::Clear();
        }

        static MovementInfo MakeMovementInfo(ObjectGuid guid, Position const& pos, uint32 flags)
        {
            MovementInfo mi;
            mi.guid = guid;
            mi.flags = flags;
            mi.time = 1000;
            mi.pos.Relocate(pos);
            return mi;
        }

        void InstallFlatTerrain(float x, float y, float groundZ)
        {
            _terrainDir = std::filesystem::temp_directory_path() / "ac_controlled_unit_stop_falling";
            _terrainDataPath = _terrainDir.generic_string() + "/";
            std::filesystem::create_directories(_terrainDir / "maps");

            map_fileheader header{};
            header.mapMagic = MapMagic.asUInt;
            header.versionMagic = MapVersionMagic;
            header.heightMapOffset = sizeof(map_fileheader);
            header.heightMapSize = sizeof(map_heightHeader);

            map_heightHeader height{};
            height.fourcc = MapHeightMagic.asUInt;
            height.flags = MAP_HEIGHT_NO_HEIGHT;
            height.gridHeight = groundZ;
            height.gridMaxHeight = groundZ;

            GridCoord const gc = Acore::ComputeGridCoord(x, y);
            {
                std::ofstream file(
                    Acore::StringFormat("{}maps/000{:02}{:02}.map", _terrainDataPath, gc.x_coord, gc.y_coord),
                    std::ios::binary | std::ios::trunc);
                ASSERT_TRUE(file.is_open());
                file.write(reinterpret_cast<char const*>(&header), sizeof(header));
                file.write(reinterpret_cast<char const*>(&height), sizeof(height));
            }

            GridTerrainLoader::ResetTileCache();
            ON_CALL(*GetWorldMock(), GetDataPath()).WillByDefault(ReturnRef(_terrainDataPath));
            ASSERT_FLOAT_EQ(GetTestMap()->GetHeight(1, x, y, StartPos.GetPositionZ() + Z_OFFSET_FIND_HEIGHT,
                true, MAX_FALL_DISTANCE), groundZ);
        }

        std::unique_ptr<SpellInfo> _rideSpell;
        SpellDurationEntry _durationEntry{};
        TestPlayer* _driver = nullptr;
        TestPlayer* _observer = nullptr;
        TestCreature* _vehicle = nullptr;
        std::vector<TestCreature*> _vehicles;
        std::filesystem::path _terrainDir;
        std::string _terrainDataPath;
    };
}

// Dismissing a moving vehicle stops it for onlookers after revoking control and before the exit move.
// cppcheck-suppress syntaxError
TEST_F(ControlledUnitStopTest, DismissControlledVehicleSendsStopPacketForVehicle)
{
    BoardVehicle(_vehicle);
    _vehicle->SetUnitMovementFlags(MOVEMENTFLAG_FORWARD);

    MovementInfo mi = MakeMovementInfo(_vehicle->GetGUID(), MovedPos, MOVEMENTFLAG_NONE);
    WorldPacket dismiss(CMSG_DISMISS_CONTROLLED_VEHICLE, 64);
    _driver->GetSession()->WriteMovementInfo(&dismiss, &mi);
    _driver->GetSession()->HandleDismissControlledVehicle(dismiss);

    std::vector<CapturedPacket> const moves = FilterPackets(_observer, _vehicle->GetGUID(), SMSG_MONSTER_MOVE);
    ASSERT_EQ(moves.size(), 1u);
    EXPECT_EQ(moves[0].MoveType, MONSTER_MOVE_STOP);
    EXPECT_FLOAT_EQ(moves[0].Pos.GetPositionX(), MovedPos.GetPositionX());
    EXPECT_FLOAT_EQ(moves[0].Pos.GetPositionY(), MovedPos.GetPositionY());
    EXPECT_TRUE(FilterPackets(_observer, _vehicle->GetGUID(), MSG_MOVE_HEARTBEAT).empty());
    EXPECT_FALSE(_vehicle->HasUnitMovementFlag(MOVEMENTFLAG_MASK_MOVING_OR_TURN));

    std::size_t const packetCount = ControlledStopPacketCapture::Packets.size();
    std::size_t revokeIdx = packetCount;
    std::size_t vehicleStopIdx = packetCount;
    std::size_t playerExitIdx = packetCount;
    for (std::size_t i = 0; i < packetCount; ++i)
    {
        CapturedPacket const& pkt = ControlledStopPacketCapture::Packets[i];
        if (pkt.Opcode == SMSG_CLIENT_CONTROL_UPDATE && pkt.Receiver == _driver &&
            pkt.UnitGuid == _vehicle->GetGUID() && pkt.AllowMove == 0)
            revokeIdx = i;
        else if (pkt.Opcode == SMSG_MONSTER_MOVE && pkt.Receiver == _observer &&
                 pkt.UnitGuid == _vehicle->GetGUID() && pkt.MoveType == MONSTER_MOVE_STOP)
            vehicleStopIdx = i;
        else if (pkt.Opcode == SMSG_MONSTER_MOVE && pkt.Receiver == _observer &&
                 pkt.UnitGuid == _driver->GetGUID())
            playerExitIdx = i;
    }

    ASSERT_LT(revokeIdx, packetCount);
    ASSERT_LT(vehicleStopIdx, packetCount);
    ASSERT_LT(playerExitIdx, packetCount);
    EXPECT_LT(revokeIdx, vehicleStopIdx);
    EXPECT_LT(vehicleStopIdx, playerExitIdx);
}

// Requesting vehicle exit carries no movement info; the server must still stop the vehicle and clear moving/turn flags.
// cppcheck-suppress syntaxError
TEST_F(ControlledUnitStopTest, RequestVehicleExitStopsVehicleAndClearsMovementFlags)
{
    BoardVehicle(_vehicle);
    _vehicle->SetUnitMovementFlags(MOVEMENTFLAG_FORWARD | MOVEMENTFLAG_STRAFE_LEFT | MOVEMENTFLAG_LEFT |
        MOVEMENTFLAG_CAN_FLY);

    WorldPacket request(CMSG_REQUEST_VEHICLE_EXIT, 0);
    _driver->GetSession()->HandleRequestVehicleExit(request);

    std::vector<CapturedPacket> const moves = FilterPackets(_observer, _vehicle->GetGUID(), SMSG_MONSTER_MOVE);
    ASSERT_EQ(moves.size(), 1u);
    EXPECT_EQ(moves[0].MoveType, MONSTER_MOVE_STOP);
    EXPECT_TRUE(FilterPackets(_observer, _vehicle->GetGUID(), MSG_MOVE_HEARTBEAT).empty());
    EXPECT_EQ(_vehicle->GetUnitMovementFlags(), uint32(MOVEMENTFLAG_CAN_FLY));
}

// Switching out of the driver seat via CMSG_CHANGE_SEATS_ON_CONTROLLED_VEHICLE must stop the vehicle for onlookers.
// cppcheck-suppress syntaxError
TEST_F(ControlledUnitStopTest, ChangeSeatsOffDriverSeatSendsStopPacketForVehicle)
{
    BoardVehicle(_vehicle);
    _vehicle->SetUnitMovementFlags(MOVEMENTFLAG_STRAFE_LEFT);

    MovementInfo mi = MakeMovementInfo(_vehicle->GetGUID(), MovedPos, MOVEMENTFLAG_NONE);
    WorldPacket packet(CMSG_CHANGE_SEATS_ON_CONTROLLED_VEHICLE, 64);
    _driver->GetSession()->WriteMovementInfo(&packet, &mi);
    packet << _vehicle->GetGUID().WriteAsPacked();
    packet << int8(1);
    _driver->GetSession()->HandleChangeSeatsOnControlledVehicle(packet);

    EXPECT_EQ(_driver->GetVehicleBase(), _vehicle);
    EXPECT_EQ(_driver->GetTransSeat(), int8(1));
    EXPECT_FALSE(_vehicle->IsCharmed());

    std::vector<CapturedPacket> const moves = FilterPackets(_observer, _vehicle->GetGUID(), SMSG_MONSTER_MOVE);
    ASSERT_EQ(moves.size(), 1u);
    EXPECT_EQ(moves[0].MoveType, MONSTER_MOVE_STOP);
    EXPECT_FLOAT_EQ(moves[0].Pos.GetPositionX(), MovedPos.GetPositionX());
    EXPECT_TRUE(FilterPackets(_observer, _vehicle->GetGUID(), MSG_MOVE_HEARTBEAT).empty());
    EXPECT_FALSE(_vehicle->HasUnitMovementFlag(MOVEMENTFLAG_MASK_MOVING_OR_TURN));
}

// Ending possession on a creature (Mind Control, Eyes of the Beast) sends a stop packet and clears moving/turn flags.
// cppcheck-suppress syntaxError
TEST_F(ControlledUnitStopTest, PossessionEndStopsCreatureAndClearsMovementFlags)
{
    TestCreature* creature = CreateVehicle(9984, 0);
    ASSERT_TRUE(creature->SetCharmedBy(_driver, CHARM_TYPE_POSSESS));
    creature->SetUnitMovementFlags(MOVEMENTFLAG_FORWARD | MOVEMENTFLAG_RIGHT | MOVEMENTFLAG_SWIMMING);
    ControlledStopPacketCapture::Clear();

    creature->RemoveCharmedBy(_driver);

    std::vector<CapturedPacket> const moves = FilterPackets(_observer, creature->GetGUID(), SMSG_MONSTER_MOVE);
    ASSERT_EQ(moves.size(), 1u);
    EXPECT_EQ(moves[0].MoveType, MONSTER_MOVE_STOP);
    EXPECT_TRUE(FilterPackets(_observer, creature->GetGUID(), MSG_MOVE_HEARTBEAT).empty());
    EXPECT_EQ(creature->GetUnitMovementFlags(), uint32(MOVEMENTFLAG_SWIMMING));
}

// A stale finalized spline from before possession must not snap the unit back to the old spline destination on stop.
// cppcheck-suppress syntaxError
TEST_F(ControlledUnitStopTest, StopAfterPreviousSplineUsesCurrentPosition)
{
    TestCreature* creature = CreateVehicle(9985, 0);
    {
        Movement::MoveSplineInit init(creature);
        init.MoveTo(StartPos.GetPositionX() + 2.0f, StartPos.GetPositionY(), StartPos.GetPositionZ());
        init.Launch();
    }
    creature->movespline->updateState(100000);
    ASSERT_TRUE(creature->movespline->Finalized());
    ASSERT_TRUE(creature->movespline->HasStarted());

    ASSERT_TRUE(creature->SetCharmedBy(_driver, CHARM_TYPE_POSSESS));
    creature->Relocate(FarPos);
    ControlledStopPacketCapture::Clear();

    creature->RemoveCharmedBy(_driver);

    EXPECT_FLOAT_EQ(creature->GetPositionX(), FarPos.GetPositionX());
    EXPECT_FLOAT_EQ(creature->GetPositionY(), FarPos.GetPositionY());
    std::vector<CapturedPacket> const moves = FilterPackets(_observer, creature->GetGUID(), SMSG_MONSTER_MOVE);
    ASSERT_EQ(moves.size(), 1u);
    EXPECT_EQ(moves[0].MoveType, MONSTER_MOVE_STOP);
    EXPECT_FLOAT_EQ(moves[0].Pos.GetPositionX(), FarPos.GetPositionX());
    EXPECT_FLOAT_EQ(moves[0].Pos.GetPositionY(), FarPos.GetPositionY());
}

// Server-driven controlled motion (fear, charge) must keep running when control ends, while stale player flags clear.
// cppcheck-suppress syntaxError
TEST_F(ControlledUnitStopTest, ControlledMotionIsNotStoppedWhenControlEnds)
{
    TestCreature* creature = CreateVehicle(9987, 0);
    ASSERT_TRUE(creature->SetCharmedBy(_driver, CHARM_TYPE_POSSESS));

    Movement::PointsArray path =
    {
        G3D::Vector3(StartPos.GetPositionX(), StartPos.GetPositionY(), StartPos.GetPositionZ()),
        G3D::Vector3(StartPos.GetPositionX() + 10.0f, StartPos.GetPositionY(), StartPos.GetPositionZ()),
        G3D::Vector3(StartPos.GetPositionX() + 20.0f, StartPos.GetPositionY(), StartPos.GetPositionZ())
    };
    creature->GetMotionMaster()->MoveCharge(StartPos.GetPositionX() + 20.0f, StartPos.GetPositionY(),
        StartPos.GetPositionZ(), SPEED_CHARGE, EVENT_CHARGE, &path, false);
    ASSERT_FALSE(creature->movespline->Finalized());
    creature->AddUnitMovementFlag(MOVEMENTFLAG_STRAFE_LEFT);
    ControlledStopPacketCapture::Clear();

    creature->RemoveCharmedBy(_driver);

    EXPECT_FALSE(creature->movespline->Finalized());
    EXPECT_TRUE(FilterPackets(_observer, creature->GetGUID(), SMSG_MONSTER_MOVE).empty());
    EXPECT_TRUE(FilterPackets(_observer, creature->GetGUID(), MSG_MOVE_HEARTBEAT).empty());
    EXPECT_FALSE(creature->HasUnitMovementFlag(MOVEMENTFLAG_STRAFE_LEFT));
    EXPECT_TRUE(creature->HasUnitMovementFlag(MOVEMENTFLAG_FORWARD));

    Movement::MoveSplineInit(creature).Stop();
}

// A fixed turret with UNIT_FLAG_DISABLE_MOVE already sends SetFacingTo in SetClientControl; do not double-stop it.
// cppcheck-suppress syntaxError
TEST_F(ControlledUnitStopTest, RootedCannonWithDisableMoveDoesNotDoubleStop)
{
    _vehicle->SetUnitFlag(UNIT_FLAG_DISABLE_MOVE);
    BoardVehicle(_vehicle);
    _vehicle->AddUnitMovementFlag(MOVEMENTFLAG_ROOT | MOVEMENTFLAG_LEFT);
    ControlledStopPacketCapture::Clear();

    _driver->ExitVehicle();

    std::vector<CapturedPacket> const moves = FilterPackets(_observer, _vehicle->GetGUID(), SMSG_MONSTER_MOVE);
    ASSERT_EQ(moves.size(), 1u);
    EXPECT_EQ(moves[0].MoveType, MONSTER_MOVE_FACING_ANGLE);
    EXPECT_TRUE(FilterPackets(_observer, _vehicle->GetGUID(), MSG_MOVE_HEARTBEAT).empty());
    EXPECT_EQ(_vehicle->GetUnitMovementFlags(), uint32(MOVEMENTFLAG_ROOT));
}

// A controlled unit riding on a transport sends SMSG_MONSTER_MOVE_TRANSPORT with transport-local coordinates.
// cppcheck-suppress syntaxError
TEST_F(ControlledUnitStopTest, TransportUnitSendsMonsterMoveTransportStop)
{
    TestCreature* turret = CreateVehicle(9989, 0);
    ASSERT_TRUE(turret->SetCharmedBy(_driver, CHARM_TYPE_POSSESS));

    TestTransport transport(1);
    Position const transportOffset(1.5f, -2.0f, 3.5f, 0.5f);
    turret->SetTransport(&transport);
    turret->m_movementInfo.transport.guid = transport.GetGUID();
    turret->m_movementInfo.transport.pos.Relocate(transportOffset);
    turret->m_movementInfo.transport.seat = 2;
    turret->SetUnitMovementFlags(MOVEMENTFLAG_ONTRANSPORT | MOVEMENTFLAG_LEFT);
    ControlledStopPacketCapture::Clear();

    turret->RemoveCharmedBy(_driver);
    turret->SetTransport(nullptr);

    EXPECT_TRUE(FilterPackets(_observer, turret->GetGUID(), SMSG_MONSTER_MOVE).empty());
    std::vector<CapturedPacket> const moves = FilterPackets(_observer, turret->GetGUID(), SMSG_MONSTER_MOVE_TRANSPORT);
    ASSERT_EQ(moves.size(), 1u);
    EXPECT_EQ(moves[0].MoveType, MONSTER_MOVE_STOP);
    EXPECT_FLOAT_EQ(moves[0].Pos.GetPositionX(), transportOffset.GetPositionX());
    EXPECT_FLOAT_EQ(moves[0].Pos.GetPositionY(), transportOffset.GetPositionY());
    EXPECT_FLOAT_EQ(moves[0].Pos.GetPositionZ(), transportOffset.GetPositionZ());
    EXPECT_EQ(turret->GetUnitMovementFlags(), uint32(MOVEMENTFLAG_ONTRANSPORT));
}

// A walking creature released high above the ground while falling keeps its falling flags and gets no stop packet.
// cppcheck-suppress syntaxError
TEST_F(ControlledUnitStopTest, WalkingCreatureReleasedWhileFallingKeepsFallingFlags)
{
    ASSERT_NO_FATAL_FAILURE(InstallFlatTerrain(StartPos.GetPositionX(), StartPos.GetPositionY(), 0.0f));

    TestCreature* creature = CreateVehicle(9990, 0);
    creature->SetWalk(true);
    ASSERT_TRUE(creature->IsWalking());
    ASSERT_TRUE(creature->SetCharmedBy(_driver, CHARM_TYPE_POSSESS));
    ASSERT_FALSE(creature->IsWalking());

    creature->SetUnitMovementFlags(MOVEMENTFLAG_FORWARD | MOVEMENTFLAG_FALLING | MOVEMENTFLAG_FALLING_FAR);
    ControlledStopPacketCapture::Clear();

    creature->RemoveCharmedBy(_driver);

    EXPECT_TRUE(FilterPackets(_observer, creature->GetGUID(), SMSG_MONSTER_MOVE).empty());
    EXPECT_TRUE(creature->IsWalking());
    EXPECT_FALSE(creature->HasUnitMovementFlag(MOVEMENTFLAG_FORWARD));
    EXPECT_TRUE(creature->HasUnitMovementFlag(MOVEMENTFLAG_FALLING));
    EXPECT_TRUE(creature->HasUnitMovementFlag(MOVEMENTFLAG_FALLING_FAR));

    std::vector<CapturedPacket> const heartbeats =
        FilterPackets(_observer, creature->GetGUID(), MSG_MOVE_HEARTBEAT);
    ASSERT_EQ(heartbeats.size(), 1u);
    EXPECT_NE(heartbeats[0].MoveFlags & MOVEMENTFLAG_FALLING, 0u);
    EXPECT_NE(heartbeats[0].MoveFlags & MOVEMENTFLAG_FALLING_FAR, 0u);
}
