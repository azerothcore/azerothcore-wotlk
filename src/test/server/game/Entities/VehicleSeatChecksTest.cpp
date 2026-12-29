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
#include "ByteBuffer.h"
#include "CreatureAI.h"
#include "DBCEnums.h"
#include "DBCStores.h"
#include "DBCStructure.h"
#include "gtest/gtest.h"
#include "MovementGenerator.h"
#include "ObjectAccessor.h"
#include "Opcodes.h"
#include "ScriptDefines/MovementHandlerScript.h"
#include "ScriptDefines/ServerScript.h"
#include "ScriptMgr.h"
#include "SharedDefines.h"
#include "SpellAuras.h"
#include "SpellInfoTestHelper.h"
#include "SpellMgr.h"
#include "UpdateData.h"
#include "Vehicle.h"
#include "VehicleDefines.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include <memory>
#include <vector>

namespace
{
    constexpr uint32 TEST_DISPLAY_ID = 90140;
    constexpr uint32 TEST_MODEL_ID = 90140;
    constexpr uint32 TEST_VEHICLE_ID = 90141;
    constexpr uint32 TEST_NO_EXIT_VEHICLE_ID = 90142;
    constexpr uint32 TEST_SWITCH_SEAT_ID = 90143;
    constexpr uint32 TEST_LOCKED_SEAT_ID = 90144;
    constexpr uint32 TEST_NO_EXIT_SEAT_ID = 90145;
    constexpr uint32 TEST_VEHICLE_ENTRY = 90146;
    constexpr uint32 TEST_CLICK_ENTRY = 90147;
    constexpr uint32 RIDE_SEAT_0_SPELL_ID = 90148;
    constexpr uint32 RIDE_SEAT_1_SPELL_ID = 90149;
    constexpr uint32 TEST_EJECT_SEAT_ID = 90150;
    constexpr uint32 TEST_EJECT_VEHICLE_ID = 90151;
    constexpr uint32 TEST_EJECT_CARRIER_ID = 90152;
    constexpr uint32 TEST_SKIP_VEHICLE_ID = 90155;
    constexpr uint32 TEST_FIXED_TURRET_VEHICLE_ID = 90158;
    constexpr uint32 ALLOW_VEHICLE_SPELL_ID = 90159;
    constexpr uint32 DISALLOWED_VEHICLE_SPELL_ID = 90160;

    Position const VehiclePos(10.0f, 20.0f, 30.0f, 1.0f);

    class VehiclePacketSpy : public ServerScript
    {
    public:
        VehiclePacketSpy() : ServerScript("VehicleSeatChecksPacketSpy", { SERVERHOOK_ON_PACKET_SENT }) { }

        void OnPacketSent(WorldSession* /*session*/, WorldPacket const& packet) override
        {
            if (!Capturing)
                return;

            if (packet.GetOpcode() == SMSG_ON_CANCEL_EXPECTED_RIDE_VEHICLE_AURA)
                ++CancelExpectedRideCount;
            else if (packet.GetOpcode() == SMSG_CAST_FAILED)
                ++CastFailedCount;
        }

        static void Reset(bool capturing)
        {
            Capturing = capturing;
            CancelExpectedRideCount = 0;
            CastFailedCount = 0;
        }

        inline static bool Capturing = false;
        inline static uint32 CancelExpectedRideCount = 0;
        inline static uint32 CastFailedCount = 0;
    };

    class MovementBlockCreature : public TestCreature
    {
    public:
        using Object::BuildMovementUpdate;
        using TestCreature::TestCreature;
    };

    // Counts the spellclicks that reach the creature (Unit::HandleSpellClick asks its AI first) and stops them there.
    class SpellClickSpyAI : public CreatureAI
    {
    public:
        SpellClickSpyAI(Creature* creature, uint32& clicks) : CreatureAI(creature), _clicks(clicks) { }

        void UpdateAI(uint32 /*diff*/) override { }

        bool BeforeSpellClick(Unit* /*clicker*/) override
        {
            ++_clicks;
            return false;
        }

    private:
        uint32& _clicks;
    };

    class VehicleSeatChecksTest : public IntegrationTestFixture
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

            auto* switchSeat = new VehicleSeatEntry{};
            switchSeat->m_ID = TEST_SWITCH_SEAT_ID;
            switchSeat->m_flags = VEHICLE_SEAT_FLAG_CAN_ENTER_OR_EXIT | VEHICLE_SEAT_FLAG_CAN_SWITCH;
            sVehicleSeatStore.SetEntry(TEST_SWITCH_SEAT_ID, switchSeat);

            // A seat the default UI does not offer as a switch target
            auto* lockedSeat = new VehicleSeatEntry{};
            lockedSeat->m_ID = TEST_LOCKED_SEAT_ID;
            lockedSeat->m_flags = VEHICLE_SEAT_FLAG_CAN_ENTER_OR_EXIT;
            sVehicleSeatStore.SetEntry(TEST_LOCKED_SEAT_ID, lockedSeat);

            // A seat the passenger cannot leave on its own
            auto* noExitSeat = new VehicleSeatEntry{};
            noExitSeat->m_ID = TEST_NO_EXIT_SEAT_ID;
            noExitSeat->m_flags = VEHICLE_SEAT_FLAG_CAN_SWITCH;
            sVehicleSeatStore.SetEntry(TEST_NO_EXIT_SEAT_ID, noExitSeat);

            // A seat whose passenger the driver can eject
            auto* ejectSeat = new VehicleSeatEntry{};
            ejectSeat->m_ID = TEST_EJECT_SEAT_ID;
            ejectSeat->m_flags = VEHICLE_SEAT_FLAG_CAN_ENTER_OR_EXIT;
            ejectSeat->m_flagsB = VEHICLE_SEAT_FLAG_B_EJECTABLE;
            sVehicleSeatStore.SetEntry(TEST_EJECT_SEAT_ID, ejectSeat);

            auto* vehicle = new VehicleEntry{};
            vehicle->m_ID = TEST_VEHICLE_ID;
            vehicle->m_seatID[0] = TEST_SWITCH_SEAT_ID;
            vehicle->m_seatID[1] = TEST_SWITCH_SEAT_ID;
            vehicle->m_seatID[2] = TEST_LOCKED_SEAT_ID;
            sVehicleStore.SetEntry(TEST_VEHICLE_ID, vehicle);

            auto* noExitVehicle = new VehicleEntry{};
            noExitVehicle->m_ID = TEST_NO_EXIT_VEHICLE_ID;
            noExitVehicle->m_seatID[0] = TEST_NO_EXIT_SEAT_ID;
            sVehicleStore.SetEntry(TEST_NO_EXIT_VEHICLE_ID, noExitVehicle);

            auto* ejectVehicle = new VehicleEntry{};
            ejectVehicle->m_ID = TEST_EJECT_VEHICLE_ID;
            ejectVehicle->m_seatID[0] = TEST_EJECT_SEAT_ID;
            ejectVehicle->m_seatID[1] = TEST_EJECT_SEAT_ID;
            sVehicleStore.SetEntry(TEST_EJECT_VEHICLE_ID, ejectVehicle);

            // Only the second seat is ejectable
            auto* ejectCarrier = new VehicleEntry{};
            ejectCarrier->m_ID = TEST_EJECT_CARRIER_ID;
            ejectCarrier->m_turnSpeed = 1.309f;
            ejectCarrier->m_pitchSpeed = 1.047f;
            ejectCarrier->m_seatID[0] = TEST_SWITCH_SEAT_ID;
            ejectCarrier->m_seatID[1] = TEST_EJECT_SEAT_ID;
            sVehicleStore.SetEntry(TEST_EJECT_CARRIER_ID, ejectCarrier);

            auto* skipVehicle = new VehicleEntry{};
            skipVehicle->m_ID = TEST_SKIP_VEHICLE_ID;
            skipVehicle->m_seatID[0] = TEST_SWITCH_SEAT_ID;
            skipVehicle->m_seatID[1] = TEST_LOCKED_SEAT_ID;
            skipVehicle->m_seatID[2] = TEST_SWITCH_SEAT_ID;
            sVehicleStore.SetEntry(TEST_SKIP_VEHICLE_ID, skipVehicle);

            auto* fixedTurret = new VehicleEntry{};
            fixedTurret->m_ID = TEST_FIXED_TURRET_VEHICLE_ID;
            fixedTurret->m_flags = VEHICLE_FLAG_FIXED_POSITION;
            fixedTurret->m_seatID[0] = TEST_SWITCH_SEAT_ID;
            sVehicleStore.SetEntry(TEST_FIXED_TURRET_VEHICLE_ID, fixedTurret);
        }

        static void TearDownTestSuite()
        {
            sVehicleStore.SetEntry(TEST_FIXED_TURRET_VEHICLE_ID, nullptr);
            sVehicleStore.SetEntry(TEST_SKIP_VEHICLE_ID, nullptr);
            sVehicleStore.SetEntry(TEST_EJECT_CARRIER_ID, nullptr);
            sVehicleStore.SetEntry(TEST_EJECT_VEHICLE_ID, nullptr);
            sVehicleStore.SetEntry(TEST_NO_EXIT_VEHICLE_ID, nullptr);
            sVehicleStore.SetEntry(TEST_VEHICLE_ID, nullptr);
            sVehicleSeatStore.SetEntry(TEST_EJECT_SEAT_ID, nullptr);
            sVehicleSeatStore.SetEntry(TEST_NO_EXIT_SEAT_ID, nullptr);
            sVehicleSeatStore.SetEntry(TEST_LOCKED_SEAT_ID, nullptr);
            sVehicleSeatStore.SetEntry(TEST_SWITCH_SEAT_ID, nullptr);
            sCreatureDisplayInfoStore.SetEntry(TEST_DISPLAY_ID, nullptr);
            sCreatureModelDataStore.SetEntry(TEST_MODEL_ID, nullptr);
        }

        void SetUp() override
        {
            IntegrationTestFixture::SetUp();

            static VehiclePacketSpy* spy = new VehiclePacketSpy();
            (void)spy;

            SpellInfo* allowedSpell = SpellInfoBuilder()
                .WithId(ALLOW_VEHICLE_SPELL_ID)
                .WithEffect(0, SPELL_EFFECT_DUMMY)
                .Build();
            allowedSpell->AttributesEx6 = SPELL_ATTR6_ALLOW_WHILE_RIDING_VEHICLE;
            sSpellMgr->SetSpellInfoForTest(ALLOW_VEHICLE_SPELL_ID, allowedSpell);
            sSpellMgr->SetSpellInfoForTest(DISALLOWED_VEHICLE_SPELL_ID, SpellInfoBuilder()
                .WithId(DISALLOWED_VEHICLE_SPELL_ID)
                .WithEffect(0, SPELL_EFFECT_DUMMY)
                .Build());

            _durationEntry = {};
            _durationEntry.Duration[0] = -1;
            _durationEntry.Duration[1] = -1;
            _durationEntry.Duration[2] = -1;

            // CONTROL_VEHICLE auras of the passenger on the vehicle: amount 1 = seat 0, amount 2 = seat 1
            _rideSeat0Info = SpellInfoBuilder()
                .WithId(RIDE_SEAT_0_SPELL_ID)
                .WithEffect(0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_CONTROL_VEHICLE)
                .WithEffectBasePoints(0, 0)
                .WithEffectDieSides(0, 1)
                .BuildUnique();
            _rideSeat0Info->DurationEntry = &_durationEntry;

            _rideSeat1Info = SpellInfoBuilder()
                .WithId(RIDE_SEAT_1_SPELL_ID)
                .WithEffect(0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_CONTROL_VEHICLE)
                .WithEffectBasePoints(0, 1)
                .WithEffectDieSides(0, 1)
                .BuildUnique();
            _rideSeat1Info->DurationEntry = &_durationEntry;

            _player = CreateSessionPlayer(9861, "Rider");
            _player->Relocate(VehiclePos);
            uint8 const specMask = uint8(1u << _player->GetActiveSpec());
            _player->GetSpellMap()[ALLOW_VEHICLE_SPELL_ID] = new PlayerSpell{ PLAYERSPELL_UNCHANGED, true, specMask };
            _player->GetSpellMap()[DISALLOWED_VEHICLE_SPELL_ID] =
                new PlayerSpell{ PLAYERSPELL_UNCHANGED, true, specMask };
            VehiclePacketSpy::Reset(true);
        }

        void TearDown() override
        {
            VehiclePacketSpy::Reset(false);
            if (_player && _player->GetVehicle())
                _player->_ExitVehicle();

            for (TestCreature* creature : _spawned)
                if (creature->GetVehicle())
                    creature->_ExitVehicle();

            if (_player)
            {
                _player->SetMover(_player);
                _player->SetGuidValue(UNIT_FIELD_CHARM, ObjectGuid::Empty);
                ObjectAccessor::RemoveObject<Player>(_player);
            }

            for (TestCreature* creature : _spawned)
            {
                if (creature->GetVehicleKit())
                    creature->RemoveVehicleKit();

                GetTestMap()->GetObjectsStore().Remove<Creature>(creature->GetGUID());
            }

            IntegrationTestFixture::TearDown();
            sSpellMgr->SetSpellInfoForTest(ALLOW_VEHICLE_SPELL_ID, nullptr);
            sSpellMgr->SetSpellInfoForTest(DISALLOWED_VEHICLE_SPELL_ID, nullptr);
        }

        TestPlayer* CreateSessionPlayer(ObjectGuid::LowType guidLow, std::string const& name)
        {
            auto* session = new WorldSession(guidLow, std::string(name), 0, nullptr, SEC_PLAYER,
                EXPANSION_WRATH_OF_THE_LICH_KING, 0, LOCALE_enUS, 0, false, false, 0);
            session->InitRBACDataForTest();

            auto* player = new TestPlayer(session);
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

        TestCreature* Spawn(ObjectGuid::LowType guidLow, uint32 entry, Position const& pos)
        {
            TestCreature* creature = CreateTestCreature(guidLow, entry, TEST_FACTION_HOSTILE_TO_MONSTERS);
            creature->SetUInt32Value(UNIT_FIELD_DISPLAYID, TEST_DISPLAY_ID);
            creature->SetUInt32Value(UNIT_FIELD_NATIVEDISPLAYID, TEST_DISPLAY_ID);
            creature->Relocate(pos);
            GetTestMap()->GetObjectsStore().Insert<Creature>(creature->GetGUID(), creature);
            _spawned.push_back(creature);
            return creature;
        }

        TestCreature* SpawnVehicle(ObjectGuid::LowType guidLow, uint32 vehicleId, Position const& pos)
        {
            TestCreature* vehicle = Spawn(guidLow, TEST_VEHICLE_ENTRY, pos);
            EXPECT_TRUE(vehicle->CreateVehicleKit(vehicleId, TEST_VEHICLE_ENTRY));
            return vehicle;
        }

        // A creature with the spellclick npc flag that counts the clicks reaching it
        TestCreature* SpawnClickable(ObjectGuid::LowType guidLow, Position const& pos)
        {
            TestCreature* creature = Spawn(guidLow, TEST_CLICK_ENTRY, pos);
            creature->SetNpcFlag(UNIT_NPC_FLAG_SPELLCLICK);
            creature->AIM_Initialize(new SpellClickSpyAI(creature, _clicks));
            return creature;
        }

        // Seats the unit the way a spellclick does: its CONTROL_VEHICLE aura on the vehicle.
        void Board(Unit* passenger, Unit* vehicle, int8 seatId)
        {
            SpellInfo const* ride = seatId == 0 ? _rideSeat0Info.get() : _rideSeat1Info.get();
            ASSERT_NE(passenger->AddAura(ride, 0x1, vehicle), nullptr);
            ASSERT_EQ(passenger->GetVehicleBase(), vehicle);
            ASSERT_EQ(vehicle->GetVehicleKit()->GetPassenger(seatId), passenger);
        }

        // What a driver seat sets up: the player charms the vehicle and moves it (the charm itself needs creature
        // templates the test map does not have)
        void Drive(Unit* vehicle)
        {
            _player->SetGuidValue(UNIT_FIELD_CHARM, vehicle->GetGUID());
            _player->SetMover(vehicle);
        }

        void SendSpellClick(ObjectGuid guid)
        {
            WorldPacket packet(CMSG_SPELLCLICK, 8);
            packet << guid;
            _player->GetSession()->HandleSpellClick(packet);
        }

        static MovementInfo MakeMovementInfo(Unit const* mover, uint32 flags)
        {
            MovementInfo mi;
            mi.guid = mover->GetGUID();
            mi.flags = flags;
            mi.time = 1000;
            mi.pos.Relocate(mover->GetPosition());
            if (flags & MOVEMENTFLAG_ONTRANSPORT)
            {
                // A transport that does not exist
                mi.transport.guid = ObjectGuid::Create<HighGuid::Mo_Transport>(50199);
                mi.transport.pos.Relocate(1.0f, 2.0f, 3.0f, 0.0f);
                mi.transport.seat = -1;
            }

            return mi;
        }

        void SendChangeSeats(Unit const* vehicle, uint32 moveFlags, ObjectGuid accessory, int8 seatId)
        {
            MovementInfo mi = MakeMovementInfo(vehicle, moveFlags);
            WorldPacket packet(CMSG_CHANGE_SEATS_ON_CONTROLLED_VEHICLE, 64);
            _player->GetSession()->WriteMovementInfo(&packet, &mi);
            packet << accessory.WriteAsPacked();
            packet << seatId;
            _player->GetSession()->HandleChangeSeatsOnControlledVehicle(packet);
        }

        void SendSwitchSeat(ObjectGuid vehicle, int8 seatId)
        {
            WorldPacket packet(CMSG_REQUEST_VEHICLE_SWITCH_SEAT, 16);
            packet << vehicle.WriteAsPacked();
            packet << seatId;
            _player->GetSession()->HandleChangeSeatsOnControlledVehicle(packet);
        }

        void SendDismiss(ObjectGuid guid, Unit const* mover)
        {
            MovementInfo mi = MakeMovementInfo(mover, MOVEMENTFLAG_NONE);
            mi.guid = guid;
            WorldPacket packet(CMSG_DISMISS_CONTROLLED_VEHICLE, 64);
            _player->GetSession()->WriteMovementInfo(&packet, &mi);
            _player->GetSession()->HandleDismissControlledVehicle(packet);
        }

        void SendEject(Unit const* passenger)
        {
            WorldPacket packet(CMSG_CONTROLLER_EJECT_PASSENGER, 8);
            packet << passenger->GetGUID();
            _player->GetSession()->HandleEjectPassenger(packet);
        }

        std::unique_ptr<SpellInfo> _rideSeat0Info;
        std::unique_ptr<SpellInfo> _rideSeat1Info;
        SpellDurationEntry _durationEntry;
        TestPlayer* _player = nullptr;
        std::vector<TestCreature*> _spawned;
        uint32 _clicks = 0;
    };
}

// The client sends a spellclick only within reach of the unit.
// cppcheck-suppress syntaxError
TEST_F(VehicleSeatChecksTest, SpellClickNeedsInteractionRange)
{
    TestCreature* steed = SpawnClickable(9862, Position(VehiclePos.GetPositionX() + 60.0f, VehiclePos.GetPositionY(),
        VehiclePos.GetPositionZ()));

    SendSpellClick(steed->GetGUID());
    EXPECT_EQ(_clicks, 0u);

    steed->Relocate(VehiclePos.GetPositionX() + 2.0f, VehiclePos.GetPositionY(), VehiclePos.GetPositionZ());
    SendSpellClick(steed->GetGUID());
    EXPECT_EQ(_clicks, 1u);
}

// Only a unit with the spellclick npc flag can be clicked; the flag is gone while all its seats are taken.
// cppcheck-suppress syntaxError
TEST_F(VehicleSeatChecksTest, SpellClickNeedsSpellClickNpcFlag)
{
    TestCreature* steed = SpawnClickable(9863, VehiclePos);
    steed->RemoveNpcFlag(UNIT_NPC_FLAG_SPELLCLICK);

    SendSpellClick(steed->GetGUID());
    EXPECT_EQ(_clicks, 0u);

    steed->SetNpcFlag(UNIT_NPC_FLAG_SPELLCLICK);
    SendSpellClick(steed->GetGUID());
    EXPECT_EQ(_clicks, 1u);
}

// Scripts lock a vehicle against clicks with UNIT_FLAG2_PREVENT_SPELL_CLICK.
// cppcheck-suppress syntaxError
TEST_F(VehicleSeatChecksTest, SpellClickIgnoresUnitThatPreventsIt)
{
    TestCreature* drake = SpawnClickable(9864, VehiclePos);
    drake->SetUnitFlag2(UNIT_FLAG2_PREVENT_SPELL_CLICK);

    SendSpellClick(drake->GetGUID());
    EXPECT_EQ(_clicks, 0u);

    drake->RemoveUnitFlag2(UNIT_FLAG2_PREVENT_SPELL_CLICK);
    SendSpellClick(drake->GetGUID());
    EXPECT_EQ(_clicks, 1u);
}

// A unit in another phase is not visible to the player.
// cppcheck-suppress syntaxError
TEST_F(VehicleSeatChecksTest, SpellClickNeedsSamePhase)
{
    TestCreature* steed = SpawnClickable(9865, VehiclePos);
    steed->SetPhase(2);

    SendSpellClick(steed->GetGUID());
    EXPECT_EQ(_clicks, 0u);

    steed->SetPhase(1);
    SendSpellClick(steed->GetGUID());
    EXPECT_EQ(_clicks, 1u);
}

// The driver picks another seat of the vehicle it drives: it needs no spellclick row on that vehicle.
// cppcheck-suppress syntaxError
TEST_F(VehicleSeatChecksTest, DriverSwitchesToSeatOfOwnVehicle)
{
    TestCreature* vehicle = SpawnVehicle(9866, TEST_VEHICLE_ID, VehiclePos);
    Board(_player, vehicle, 0);
    Drive(vehicle);

    SendChangeSeats(vehicle, MOVEMENTFLAG_NONE, vehicle->GetGUID(), 1);

    EXPECT_EQ(vehicle->GetVehicleKit()->GetPassenger(1), _player);
}

// Like the client, a seat switch only targets an empty seat that allows switching to it.
// cppcheck-suppress syntaxError
TEST_F(VehicleSeatChecksTest, SeatSwitchNeedsSwitchableTargetSeat)
{
    TestCreature* vehicle = SpawnVehicle(9867, TEST_VEHICLE_ID, VehiclePos);
    Board(_player, vehicle, 0);

    SendSwitchSeat(vehicle->GetGUID(), 2);
    EXPECT_EQ(vehicle->GetVehicleKit()->GetPassenger(0), _player);
    EXPECT_EQ(vehicle->GetVehicleKit()->GetPassenger(2), nullptr);

    SendSwitchSeat(vehicle->GetGUID(), 1);
    EXPECT_EQ(vehicle->GetVehicleKit()->GetPassenger(1), _player);
}

// A seat switch stays inside the vehicle the player rides: its accessories, not another vehicle on the map.
// cppcheck-suppress syntaxError
TEST_F(VehicleSeatChecksTest, SeatSwitchStaysInOwnVehicleChain)
{
    TestCreature* vehicle = SpawnVehicle(9868, TEST_VEHICLE_ID, VehiclePos);
    Board(_player, vehicle, 0);

    TestCreature* other = SpawnVehicle(9869, TEST_VEHICLE_ID, Position(VehiclePos.GetPositionX() + 100.0f,
        VehiclePos.GetPositionY(), VehiclePos.GetPositionZ()));
    uint32 otherClicks = 0;
    other->AIM_Initialize(new SpellClickSpyAI(other, otherClicks));

    SendSwitchSeat(other->GetGUID(), 0);
    EXPECT_EQ(otherClicks, 0u);

    // A turret riding on the player's vehicle
    TestCreature* accessory = SpawnVehicle(9870, TEST_VEHICLE_ID, VehiclePos);
    accessory->AIM_Initialize(new SpellClickSpyAI(accessory, _clicks));
    Board(accessory, vehicle, 1);

    SendSwitchSeat(accessory->GetGUID(), 0);
    EXPECT_EQ(_clicks, 1u);
}

// CHANGE_SEATS comes from the driver, who moves the vehicle; a passenger's is ignored.
// cppcheck-suppress syntaxError
TEST_F(VehicleSeatChecksTest, ChangeSeatsFromPassengerIsIgnored)
{
    TestCreature* vehicle = SpawnVehicle(9871, TEST_VEHICLE_ID, VehiclePos);
    Board(_player, vehicle, 0);

    SendChangeSeats(vehicle, MOVEMENTFLAG_ONTRANSPORT, ObjectGuid::Empty, 1);

    EXPECT_FALSE(vehicle->m_movementInfo.HasMovementFlag(MOVEMENTFLAG_ONTRANSPORT));
    EXPECT_EQ(vehicle->GetVehicleKit()->GetPassenger(0), _player);
}

// The driver's CHANGE_SEATS movement goes through the same checks as its other movement packets.
// cppcheck-suppress syntaxError
TEST_F(VehicleSeatChecksTest, ChangeSeatsMovementIsChecked)
{
    TestCreature* vehicle = SpawnVehicle(9872, TEST_VEHICLE_ID, VehiclePos);
    Board(_player, vehicle, 0);
    Drive(vehicle);

    SendChangeSeats(vehicle, MOVEMENTFLAG_ONTRANSPORT, ObjectGuid::Empty, 1);

    EXPECT_FALSE(vehicle->m_movementInfo.HasMovementFlag(MOVEMENTFLAG_ONTRANSPORT));
    EXPECT_TRUE(vehicle->m_movementInfo.transport.guid.IsEmpty());
}

// The server keeps its own movement info for the unit the client stopped moving.
// cppcheck-suppress syntaxError
TEST_F(VehicleSeatChecksTest, NotActiveMoverKeepsServerMovementInfo)
{
    MovementInfo mi = MakeMovementInfo(_player, MOVEMENTFLAG_ONTRANSPORT);
    WorldPacket packet(CMSG_MOVE_NOT_ACTIVE_MOVER, 64);
    _player->GetSession()->WriteMovementInfo(&packet, &mi);
    _player->GetSession()->HandleMoveNotActiveMover(packet);

    EXPECT_FALSE(_player->m_movementInfo.HasMovementFlag(MOVEMENTFLAG_ONTRANSPORT));
    EXPECT_TRUE(_player->m_movementInfo.transport.guid.IsEmpty());
}

// The client dismisses the vehicle it moves, with that vehicle's guid.
// cppcheck-suppress syntaxError
TEST_F(VehicleSeatChecksTest, DismissNeedsVehicleGuid)
{
    TestCreature* vehicle = SpawnVehicle(9873, TEST_VEHICLE_ID, VehiclePos);
    Board(_player, vehicle, 0);
    Drive(vehicle);

    SendDismiss(_player->GetGUID(), vehicle);
    EXPECT_EQ(_player->GetVehicleBase(), vehicle);

    SendDismiss(vehicle->GetGUID(), vehicle);
    EXPECT_EQ(_player->GetVehicle(), nullptr);
}

// The driver of a seat it cannot leave stays seated, as with CMSG_REQUEST_VEHICLE_EXIT.
// cppcheck-suppress syntaxError
TEST_F(VehicleSeatChecksTest, DismissKeepsDriverInSeatWithoutExit)
{
    TestCreature* vehicle = SpawnVehicle(9874, TEST_NO_EXIT_VEHICLE_ID, VehiclePos);
    Board(_player, vehicle, 0);
    Drive(vehicle);

    SendDismiss(vehicle->GetGUID(), vehicle);

    EXPECT_EQ(_player->GetVehicleBase(), vehicle);
}

// The driver of a creature vehicle ejects a passenger; only the driver, and only from an ejectable seat.
// cppcheck-suppress syntaxError
TEST_F(VehicleSeatChecksTest, DriverEjectsPassengerFromEjectableSeat)
{
    TestCreature* vehicle = SpawnVehicle(9875, TEST_EJECT_CARRIER_ID, VehiclePos);
    TestCreature* passenger = Spawn(9876, TEST_CLICK_ENTRY, VehiclePos);
    Board(_player, vehicle, 0);
    Board(passenger, vehicle, 1);

    // Seated on the vehicle without moving it
    SendEject(passenger);
    EXPECT_EQ(passenger->GetVehicleBase(), vehicle);

    Drive(vehicle);
    SendEject(_player);
    EXPECT_EQ(_player->GetVehicleBase(), vehicle);

    SendEject(passenger);
    EXPECT_EQ(passenger->GetVehicle(), nullptr);
}

// The passengers of a vehicle that rides on the driven one can be ejected too, those of any other vehicle can't.
// cppcheck-suppress syntaxError
TEST_F(VehicleSeatChecksTest, DriverEjectsPassengerOfAccessory)
{
    TestCreature* vehicle = SpawnVehicle(9877, TEST_VEHICLE_ID, VehiclePos);
    Board(_player, vehicle, 0);
    Drive(vehicle);

    TestCreature* accessory = SpawnVehicle(9878, TEST_EJECT_VEHICLE_ID, VehiclePos);
    TestCreature* passenger = Spawn(9879, TEST_CLICK_ENTRY, VehiclePos);
    Board(passenger, accessory, 0);

    SendEject(passenger);
    EXPECT_EQ(passenger->GetVehicleBase(), accessory);

    Board(accessory, vehicle, 1);
    SendEject(passenger);
    EXPECT_EQ(passenger->GetVehicle(), nullptr);
    EXPECT_EQ(accessory->GetVehicleBase(), vehicle);
}

// The client turns and pitches a creature vehicle at the rates of its Vehicle.dbc row, which it gets from the server.
// cppcheck-suppress syntaxError
TEST_F(VehicleSeatChecksTest, CreatureVehicleHasDbcTurnAndPitchRate)
{
    TestCreature* vehicle = SpawnVehicle(9880, TEST_EJECT_CARRIER_ID, VehiclePos);

    EXPECT_FLOAT_EQ(vehicle->GetSpeed(MOVE_TURN_RATE), 1.309f);
    EXPECT_FLOAT_EQ(vehicle->GetSpeed(MOVE_PITCH_RATE), 1.047f);

    // A player that becomes a vehicle keeps the rates of a player
    float const playerTurnRate = _player->GetSpeed(MOVE_TURN_RATE);
    ASSERT_TRUE(_player->CreateVehicleKit(TEST_EJECT_CARRIER_ID, 0));
    EXPECT_FLOAT_EQ(_player->GetSpeed(MOVE_TURN_RATE), playerTurnRate);
    _player->RemoveVehicleKit();
}

// cppcheck-suppress syntaxError
TEST_F(VehicleSeatChecksTest, DriverCastsAllowedOwnSpellWithoutCanAttackSeat)
{
    TestCreature* vehicle = SpawnVehicle(9881, TEST_VEHICLE_ID, VehiclePos);
    Board(_player, vehicle, 0);
    Drive(vehicle);
    VehiclePacketSpy::Reset(true);

    WorldPacket allowed(CMSG_CAST_SPELL, 10);
    allowed << uint8(1) << ALLOW_VEHICLE_SPELL_ID << uint8(0) << uint32(TARGET_FLAG_NONE);
    _player->GetSession()->HandleCastSpellOpcode(allowed);
    EXPECT_EQ(VehiclePacketSpy::CastFailedCount, 0u);

    WorldPacket blocked(CMSG_CAST_SPELL, 10);
    blocked << uint8(2) << DISALLOWED_VEHICLE_SPELL_ID << uint8(0) << uint32(TARGET_FLAG_NONE);
    _player->GetSession()->HandleCastSpellOpcode(blocked);
    EXPECT_EQ(VehiclePacketSpy::CastFailedCount, 1u);
}

// cppcheck-suppress syntaxError
TEST_F(VehicleSeatChecksTest, NextSeatSkipsSeatsWithoutCanSwitchFlag)
{
    TestCreature* vehicle = SpawnVehicle(9884, TEST_SKIP_VEHICLE_ID, VehiclePos);
    Board(_player, vehicle, 0);
    Drive(vehicle);

    SendChangeSeats(vehicle, MOVEMENTFLAG_NONE, ObjectGuid::Empty, 1);
    EXPECT_EQ(vehicle->GetVehicleKit()->GetPassenger(1), nullptr);
    EXPECT_EQ(vehicle->GetVehicleKit()->GetPassenger(2), _player);
}

// cppcheck-suppress syntaxError
TEST_F(VehicleSeatChecksTest, RefusedDriverRequestsSendCancelExpectedRideAura)
{
    TestCreature* vehicle = SpawnVehicle(9885, TEST_NO_EXIT_VEHICLE_ID, VehiclePos);
    Board(_player, vehicle, 0);
    Drive(vehicle);
    VehiclePacketSpy::Reset(true);

    SendChangeSeats(vehicle, MOVEMENTFLAG_NONE, ObjectGuid::Empty, 1);
    EXPECT_EQ(VehiclePacketSpy::CancelExpectedRideCount, 1u);

    SendChangeSeats(vehicle, MOVEMENTFLAG_NONE, vehicle->GetGUID(), 1);
    EXPECT_EQ(VehiclePacketSpy::CancelExpectedRideCount, 2u);

    SendDismiss(vehicle->GetGUID(), vehicle);
    EXPECT_EQ(VehiclePacketSpy::CancelExpectedRideCount, 3u);
}

// cppcheck-suppress syntaxError
TEST_F(VehicleSeatChecksTest, FixedPositionTurretSendsHomeOrientationInVehicleBlock)
{
    MovementBlockCreature turret;
    turret.ForceInitValues(9886, TEST_VEHICLE_ENTRY);
    turret.SetTestMap(GetTestMap());
    turret.SetUInt32Value(UNIT_FIELD_DISPLAYID, TEST_DISPLAY_ID);
    ASSERT_TRUE(turret.CreateVehicleKit(TEST_FIXED_TURRET_VEHICLE_ID, TEST_VEHICLE_ENTRY));
    turret.SetHomePosition(10.0f, 20.0f, 30.0f, 1.25f);
    turret.SetOrientation(2.40f);

    ByteBuffer worldBuf;
    turret.BuildMovementUpdate(&worldBuf, UPDATEFLAG_VEHICLE);
    uint16 updateFlags = 0;
    uint32 vehicleId = 0;
    float orientation = 0.0f;
    worldBuf >> updateFlags >> vehicleId >> orientation;
    EXPECT_EQ(updateFlags, UPDATEFLAG_VEHICLE);
    EXPECT_EQ(vehicleId, TEST_FIXED_TURRET_VEHICLE_ID);
    EXPECT_FLOAT_EQ(orientation, 1.25f);

    turret.AddUnitMovementFlag(MOVEMENTFLAG_ONTRANSPORT);
    turret.m_movementInfo.transport.guid = ObjectGuid::Create<HighGuid::Mo_Transport>(1);
    turret.SetTransportHomePosition(1.0f, 2.0f, 3.0f, 0.75f);
    turret.m_movementInfo.transport.pos.Relocate(1.0f, 2.0f, 3.0f, 2.10f);

    ByteBuffer transBuf;
    turret.BuildMovementUpdate(&transBuf, UPDATEFLAG_VEHICLE);
    transBuf >> updateFlags >> vehicleId >> orientation;
    EXPECT_FLOAT_EQ(orientation, 0.75f);
    turret.RemoveVehicleKit();
}
