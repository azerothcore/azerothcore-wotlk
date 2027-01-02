/*
 * This file is part of the AzerothCore Project. See AUTHORS file for Copyright information
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS
 * FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program. If not, see <http://www.gnu.org/licenses/>.
 */

// Game headers before IntegrationTestFixture.h (which pulls in using namespace testing).
#include "Creature.h"
#include "DBCStores.h"
#include "DBCStructure.h"
#include "Group.h"
#include "MovementGenerator.h"
#include "ObjectAccessor.h"
#include "ObjectGuid.h"
#include "Opcodes.h"
#include "Player.h"
#include "Position.h"
#include "ScriptDefines/MovementHandlerScript.h"
#include "ScriptMgr.h"
#include "SharedDefines.h"
#include "SpellAuraDefines.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "UnitDefines.h"
#include "UpdateFields.h"
#include "Vehicle.h"
#include "VehicleDefines.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include "SpellInfoTestHelper.h"
#include "gtest/gtest.h"
#include <optional>
#include <string>
#include <vector>

namespace
{

class VehiclePlayerBoardingTest : public IntegrationTestFixture
{
protected:
    static constexpr uint32 TestVehicleId = 90010;
    static constexpr uint32 TestSeatId = 90011;

    TestPlayer* CreatePlayerWithVehicleKit()
    {
        static bool vehicleInitialized = false;
        if (!vehicleInitialized)
        {
            auto* seat = new VehicleSeatEntry{};
            seat->m_ID = TestSeatId;
            seat->m_flags = VEHICLE_SEAT_FLAG_CAN_ENTER_OR_EXIT;
            sVehicleSeatStore.SetEntry(TestSeatId, seat);

            auto* vehicle = new VehicleEntry{};
            vehicle->m_ID = TestVehicleId;
            vehicle->m_seatID[0] = TestSeatId;
            sVehicleStore.SetEntry(TestVehicleId, vehicle);
            vehicleInitialized = true;
        }

        TestPlayer* player = CreateTestPlayer();
        EXPECT_TRUE(player->CreateVehicleKit(TestVehicleId, 0));
        return player;
    }
};

// cppcheck-suppress syntaxError
TEST_F(VehiclePlayerBoardingTest, NewKitWithFreeSeatIsBoardable)
{
    TestPlayer* player = CreatePlayerWithVehicleKit();
    ASSERT_NE(player->GetVehicleKit(), nullptr);

    EXPECT_TRUE(player->GetVehicleKit()->IsBoardableByPlayers());
    EXPECT_TRUE(player->HasNpcFlag(UNIT_NPC_FLAG_PLAYER_VEHICLE));

    player->RemoveVehicleKit();
}

TEST_F(VehiclePlayerBoardingTest, DisablingBoardingRemovesPlayerVehicleFlag)
{
    TestPlayer* player = CreatePlayerWithVehicleKit();
    ASSERT_NE(player->GetVehicleKit(), nullptr);

    player->GetVehicleKit()->SetBoardableByPlayers(false);

    EXPECT_FALSE(player->GetVehicleKit()->IsBoardableByPlayers());
    EXPECT_FALSE(player->HasNpcFlag(UNIT_NPC_FLAG_PLAYER_VEHICLE));

    player->RemoveVehicleKit();
}

TEST_F(VehiclePlayerBoardingTest, ReenablingBoardingRestoresPlayerVehicleFlag)
{
    TestPlayer* player = CreatePlayerWithVehicleKit();
    ASSERT_NE(player->GetVehicleKit(), nullptr);

    player->GetVehicleKit()->SetBoardableByPlayers(false);
    player->GetVehicleKit()->SetBoardableByPlayers(true);

    EXPECT_TRUE(player->GetVehicleKit()->IsBoardableByPlayers());
    EXPECT_TRUE(player->HasNpcFlag(UNIT_NPC_FLAG_PLAYER_VEHICLE));

    player->RemoveVehicleKit();
}

TEST_F(VehiclePlayerBoardingTest, RemovingDisabledKitLeavesFlagCleared)
{
    TestPlayer* player = CreatePlayerWithVehicleKit();
    ASSERT_NE(player->GetVehicleKit(), nullptr);

    player->GetVehicleKit()->SetBoardableByPlayers(false);
    player->RemoveVehicleKit();

    EXPECT_EQ(player->GetVehicleKit(), nullptr);
    EXPECT_FALSE(player->HasNpcFlag(UNIT_NPC_FLAG_PLAYER_VEHICLE));
}

// B1: detaching the passengers leaves the player a vehicle, kit and flags included.
TEST_F(VehiclePlayerBoardingTest, DetachingAccessoriesKeepsTheKitAndFlags)
{
    TestPlayer* player = CreatePlayerWithVehicleKit();
    ASSERT_NE(player->GetVehicleKit(), nullptr);

    player->GetVehicleKit()->DetachAccessories();

    EXPECT_NE(player->GetVehicleKit(), nullptr);
    EXPECT_TRUE(player->HasUnitTypeMask(UNIT_MASK_VEHICLE));
    EXPECT_TRUE(player->HasNpcFlag(UNIT_NPC_FLAG_PLAYER_VEHICLE));
    EXPECT_TRUE(player->GetVehicleKit()->HasDetachedAccessories());

    player->RemoveVehicleKit();
}

// A1/A2: a restore consumes the record it was given and leaves the kit alone.
TEST_F(VehiclePlayerBoardingTest, RestoringDetachedAccessoriesClearsTheDetachedState)
{
    TestPlayer* player = CreatePlayerWithVehicleKit();
    ASSERT_NE(player->GetVehicleKit(), nullptr);

    player->GetVehicleKit()->DetachAccessories();
    player->GetVehicleKit()->RestoreAccessories();

    EXPECT_FALSE(player->GetVehicleKit()->HasDetachedAccessories());
    EXPECT_NE(player->GetVehicleKit(), nullptr);

    player->RemoveVehicleKit();
}

// The explicit teardown other player paths rely on still clears the kit after a detach.
TEST_F(VehiclePlayerBoardingTest, RemovingADetachedKitStillTearsItDown)
{
    TestPlayer* player = CreatePlayerWithVehicleKit();
    ASSERT_NE(player->GetVehicleKit(), nullptr);

    player->GetVehicleKit()->DetachAccessories();
    player->RemoveVehicleKit();

    EXPECT_EQ(player->GetVehicleKit(), nullptr);
    EXPECT_FALSE(player->HasUnitTypeMask(UNIT_MASK_VEHICLE));
    EXPECT_FALSE(player->HasNpcFlag(UNIT_NPC_FLAG_PLAYER_VEHICLE));
}

constexpr uint32 TEST_BOARD_DISPLAY_ID = 90170;
constexpr uint32 TEST_BOARD_MODEL_ID = 90170;
constexpr uint32 TEST_BOARD_VEHICLE_ID = 90171;
constexpr uint32 TEST_BOARD_SEAT_ID = 90172;
constexpr uint32 TEST_NO_EXIT_BOARD_VEHICLE_ID = 90173;
constexpr uint32 TEST_NO_EXIT_BOARD_SEAT_ID = 90174;
constexpr uint32 TEST_BOARD_CREATURE_ENTRY = 90175;

Position const BoardPos(10.0f, 20.0f, 30.0f, 1.0f);

class VehicleEnterFailureTest : public IntegrationTestFixture
{
protected:
    static void SetUpTestSuite()
    {
        ScriptRegistry<MovementHandlerScript>::InitEnabledHooksIfNeeded(MOVEMENTHOOK_END);
        if (!sMovementGeneratorRegistry->HasItem(IDLE_MOTION_TYPE))
            (new IdleMovementFactory())->RegisterSelf();

        auto* modelData = new CreatureModelDataEntry{};
        modelData->Id = TEST_BOARD_MODEL_ID;
        modelData->Scale = 1.0f;
        modelData->CollisionWidth = 1.0f;
        modelData->CollisionHeight = 2.0f;
        sCreatureModelDataStore.SetEntry(TEST_BOARD_MODEL_ID, modelData);

        auto* displayInfo = new CreatureDisplayInfoEntry{};
        displayInfo->Displayid = TEST_BOARD_DISPLAY_ID;
        displayInfo->ModelId = TEST_BOARD_MODEL_ID;
        displayInfo->scale = 1.0f;
        sCreatureDisplayInfoStore.SetEntry(TEST_BOARD_DISPLAY_ID, displayInfo);

        auto* seat = new VehicleSeatEntry{};
        seat->m_ID = TEST_BOARD_SEAT_ID;
        seat->m_flags = VEHICLE_SEAT_FLAG_CAN_ENTER_OR_EXIT;
        sVehicleSeatStore.SetEntry(TEST_BOARD_SEAT_ID, seat);

        auto* noExitSeat = new VehicleSeatEntry{};
        noExitSeat->m_ID = TEST_NO_EXIT_BOARD_SEAT_ID;
        noExitSeat->m_flags = VEHICLE_SEAT_FLAG_CAN_SWITCH;
        sVehicleSeatStore.SetEntry(TEST_NO_EXIT_BOARD_SEAT_ID, noExitSeat);

        auto* vehicle = new VehicleEntry{};
        vehicle->m_ID = TEST_BOARD_VEHICLE_ID;
        vehicle->m_seatID[0] = TEST_BOARD_SEAT_ID;
        sVehicleStore.SetEntry(TEST_BOARD_VEHICLE_ID, vehicle);

        auto* noExitVehicle = new VehicleEntry{};
        noExitVehicle->m_ID = TEST_NO_EXIT_BOARD_VEHICLE_ID;
        noExitVehicle->m_seatID[0] = TEST_NO_EXIT_BOARD_SEAT_ID;
        sVehicleStore.SetEntry(TEST_NO_EXIT_BOARD_VEHICLE_ID, noExitVehicle);
    }

    static void TearDownTestSuite()
    {
        sVehicleStore.SetEntry(TEST_NO_EXIT_BOARD_VEHICLE_ID, nullptr);
        sVehicleStore.SetEntry(TEST_BOARD_VEHICLE_ID, nullptr);
        sVehicleSeatStore.SetEntry(TEST_NO_EXIT_BOARD_SEAT_ID, nullptr);
        sVehicleSeatStore.SetEntry(TEST_BOARD_SEAT_ID, nullptr);
        sCreatureDisplayInfoStore.SetEntry(TEST_BOARD_DISPLAY_ID, nullptr);
        sCreatureModelDataStore.SetEntry(TEST_BOARD_MODEL_ID, nullptr);
    }

    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        _group.emplace();

        _durationEntry = {};
        _durationEntry.Duration[0] = -1;
        _durationEntry.Duration[1] = -1;
        _durationEntry.Duration[2] = -1;

        _rangeEntry = {};
        _rangeEntry.RangeMax[0] = 100.0f;
        _rangeEntry.RangeMax[1] = 100.0f;

        SpellInfo* rideSpell = SpellInfoBuilder()
            .WithId(VEHICLE_SPELL_RIDE_HARDCODED)
            .WithEffect(0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_CONTROL_VEHICLE)
            .WithEffectImplicitTargets(0, TARGET_UNIT_TARGET_ANY)
            .Build();
        rideSpell->DurationEntry = &_durationEntry;
        rideSpell->RangeEntry = &_rangeEntry;
        rideSpell->_InitializeExplicitTargetMask();
        sSpellMgr->SetSpellInfoForTest(VEHICLE_SPELL_RIDE_HARDCODED, rideSpell);
    }

    void TearDown() override
    {
        for (TestPlayer* player : _players)
            if (player->GetVehicle())
                player->_ExitVehicle();

        for (TestCreature* creature : _creatures)
            if (creature->GetVehicle())
                creature->_ExitVehicle();

        for (TestPlayer* player : _players)
        {
            player->RemoveAllAuras();
            if (player->GetVehicleKit())
                player->RemoveVehicleKit();

            player->SetGroup(nullptr);
        }

        for (TestCreature* creature : _creatures)
        {
            creature->RemoveAllAuras();
            if (creature->GetVehicleKit())
                creature->RemoveVehicleKit();
        }

        for (TestPlayer* player : _players)
            ObjectAccessor::RemoveObject<Player>(player);

        for (TestCreature* creature : _creatures)
            GetTestMap()->GetObjectsStore().Remove<Creature>(creature->GetGUID());

        _players.clear();
        _creatures.clear();
        _group.reset();

        IntegrationTestFixture::TearDown();
        sSpellMgr->SetSpellInfoForTest(VEHICLE_SPELL_RIDE_HARDCODED, nullptr);
    }

    TestPlayer* CreateBoardingPlayer(ObjectGuid::LowType guidLow, std::string const& name)
    {
        TestPlayer* player = CreateTestPlayer(guidLow, name);
        player->SetUInt32Value(UNIT_FIELD_DISPLAYID, TEST_BOARD_DISPLAY_ID);
        player->SetUInt32Value(UNIT_FIELD_NATIVEDISPLAYID, TEST_BOARD_DISPLAY_ID);
        player->SetUnitFlag(UNIT_FLAG_PLAYER_CONTROLLED);
        player->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
        player->SetPhaseMask(1, false);
        player->SetLevel(80);
        player->SetMaxHealth(10000);
        player->SetHealth(10000);
        player->setDeathState(DeathState::Alive);
        player->Relocate(BoardPos);
        ObjectAccessor::AddObject<Player>(player);
        _players.push_back(player);
        return player;
    }

    TestPlayer* CreateMountedOwner(ObjectGuid::LowType guidLow, std::string const& name)
    {
        TestPlayer* owner = CreateBoardingPlayer(guidLow, name);
        EXPECT_TRUE(owner->CreateVehicleKit(TEST_BOARD_VEHICLE_ID, 0));
        return owner;
    }

    TestCreature* SpawnBoardingCreature(ObjectGuid::LowType guidLow, uint32 vehicleId = 0)
    {
        TestCreature* creature = CreateTestCreature(guidLow, TEST_BOARD_CREATURE_ENTRY,
            TEST_FACTION_HOSTILE_TO_MONSTERS);
        creature->SetUInt32Value(UNIT_FIELD_DISPLAYID, TEST_BOARD_DISPLAY_ID);
        creature->SetUInt32Value(UNIT_FIELD_NATIVEDISPLAYID, TEST_BOARD_DISPLAY_ID);
        creature->Relocate(BoardPos);
        GetTestMap()->GetObjectsStore().Insert<Creature>(creature->GetGUID(), creature);
        _creatures.push_back(creature);
        if (vehicleId)
        {
            EXPECT_TRUE(creature->CreateVehicleKit(vehicleId, TEST_BOARD_CREATURE_ENTRY));
        }

        return creature;
    }

    static void SendEnterPlayerVehicle(TestPlayer* clicker, Player const* target)
    {
        WorldPacket packet(CMSG_PLAYER_VEHICLE_ENTER, 8);
        packet << target->GetGUID();
        clicker->GetSession()->HandleEnterPlayerVehicle(packet);
    }

    std::optional<Group> _group;
    SpellDurationEntry _durationEntry{};
    SpellRangeEntry _rangeEntry{};
    std::vector<TestPlayer*> _players;
    std::vector<TestCreature*> _creatures;
};

} // namespace

// Clicking a party member's multi-seat mount in combat must not leave a stale ride aura that blocks later boarding.
// cppcheck-suppress syntaxError
TEST_F(VehicleEnterFailureTest, CombatClickDoesNotLockOutLaterBoarding)
{
    TestPlayer* owner = CreateMountedOwner(9911, "MountOwner");
    TestPlayer* passenger = CreateBoardingPlayer(9912, "CombatRider");
    owner->SetGroup(&*_group, 0);
    passenger->SetGroup(&*_group, 0);
    passenger->SetUnitFlag(UNIT_FLAG_IN_COMBAT);

    SendEnterPlayerVehicle(passenger, owner);
    EXPECT_EQ(passenger->GetVehicle(), nullptr);
    EXPECT_FALSE(owner->HasAura(VEHICLE_SPELL_RIDE_HARDCODED, passenger->GetGUID()));

    passenger->RemoveUnitFlag(UNIT_FLAG_IN_COMBAT);
    SendEnterPlayerVehicle(passenger, owner);
    EXPECT_EQ(passenger->GetVehicleBase(), owner);
    EXPECT_EQ(owner->GetVehicleKit()->GetPassenger(0), passenger);
}

// Direct ride casts into _EnterVehicle also clear the ride aura on combat refusal so later boarding works.
// cppcheck-suppress syntaxError
TEST_F(VehicleEnterFailureTest, EnterVehicleInCombatRemovesRideAuraOnPlayerVehicle)
{
    TestPlayer* owner = CreateMountedOwner(9911, "MountOwner");
    TestPlayer* passenger = CreateBoardingPlayer(9912, "CombatRider");
    passenger->SetUnitFlag(UNIT_FLAG_IN_COMBAT);

    passenger->EnterVehicle(owner);
    EXPECT_EQ(passenger->GetVehicle(), nullptr);
    EXPECT_FALSE(owner->HasAura(VEHICLE_SPELL_RIDE_HARDCODED, passenger->GetGUID()));

    passenger->RemoveUnitFlag(UNIT_FLAG_IN_COMBAT);
    passenger->EnterVehicle(owner);
    EXPECT_EQ(passenger->GetVehicleBase(), owner);
    EXPECT_EQ(owner->GetVehicleKit()->GetPassenger(0), passenger);
}

// When AddPassenger fails because all seats are taken, _EnterVehicle removes the ride aura so later boarding works.
// cppcheck-suppress syntaxError
TEST_F(VehicleEnterFailureTest, FailedAddPassengerRemovesRideAura)
{
    TestPlayer* owner = CreateMountedOwner(9911, "MountOwner");
    TestCreature* blocker = SpawnBoardingCreature(9912);
    TestPlayer* passenger = CreateBoardingPlayer(9913, "WaitingRider");
    blocker->EnterVehicleBeforeCreate(owner->GetVehicleKit(), 0);
    ASSERT_EQ(owner->GetVehicleKit()->GetPassenger(0), blocker);

    passenger->EnterVehicle(owner);
    EXPECT_EQ(passenger->GetVehicle(), nullptr);
    EXPECT_FALSE(owner->HasAura(VEHICLE_SPELL_RIDE_HARDCODED, passenger->GetGUID()));

    blocker->_ExitVehicle();
    passenger->EnterVehicle(owner);
    EXPECT_EQ(passenger->GetVehicleBase(), owner);
    EXPECT_EQ(owner->GetVehicleKit()->GetPassenger(0), passenger);
}

// Clicking a full player mount must not evict the passenger already seated on it.
// cppcheck-suppress syntaxError
TEST_F(VehicleEnterFailureTest, FullPlayerMountClickDoesNotEjectSeatedPassenger)
{
    TestPlayer* owner = CreateMountedOwner(9911, "MountOwner");
    TestPlayer* first = CreateBoardingPlayer(9912, "FirstRider");
    TestPlayer* second = CreateBoardingPlayer(9913, "SecondRider");
    owner->SetGroup(&*_group, 0);
    first->SetGroup(&*_group, 0);
    second->SetGroup(&*_group, 0);

    SendEnterPlayerVehicle(first, owner);
    ASSERT_EQ(first->GetVehicleBase(), owner);

    SendEnterPlayerVehicle(second, owner);
    EXPECT_EQ(first->GetVehicleBase(), owner);
    EXPECT_EQ(second->GetVehicle(), nullptr);
    EXPECT_FALSE(owner->HasAura(VEHICLE_SPELL_RIDE_HARDCODED, second->GetGUID()));
}

// Clicking a player mount in combat while riding another vehicle must not eject the player from the current vehicle.
// cppcheck-suppress syntaxError
TEST_F(VehicleEnterFailureTest, CombatClickDoesNotEjectFromCurrentVehicle)
{
    TestPlayer* owner = CreateMountedOwner(9911, "MountOwner");
    TestPlayer* passenger = CreateBoardingPlayer(9912, "SeatedRider");
    TestCreature* steed = SpawnBoardingCreature(9913, TEST_BOARD_VEHICLE_ID);
    owner->SetGroup(&*_group, 0);
    passenger->SetGroup(&*_group, 0);

    passenger->EnterVehicle(steed);
    ASSERT_EQ(passenger->GetVehicleBase(), steed);

    passenger->SetUnitFlag(UNIT_FLAG_IN_COMBAT);
    SendEnterPlayerVehicle(passenger, owner);
    EXPECT_EQ(passenger->GetVehicleBase(), steed);
    EXPECT_FALSE(owner->HasAura(VEHICLE_SPELL_RIDE_HARDCODED, passenger->GetGUID()));
}

// A player in a seat that does not allow voluntary exit cannot leave it by clicking a player mount.
// cppcheck-suppress syntaxError
TEST_F(VehicleEnterFailureTest, NoExitSeatCannotBoardPlayerVehicle)
{
    TestPlayer* owner = CreateMountedOwner(9911, "MountOwner");
    TestPlayer* passenger = CreateBoardingPlayer(9912, "LockedRider");
    TestCreature* lockedVehicle = SpawnBoardingCreature(9913, TEST_NO_EXIT_BOARD_VEHICLE_ID);
    owner->SetGroup(&*_group, 0);
    passenger->SetGroup(&*_group, 0);

    passenger->EnterVehicle(lockedVehicle, 0);
    ASSERT_EQ(passenger->GetVehicleBase(), lockedVehicle);

    SendEnterPlayerVehicle(passenger, owner);
    EXPECT_EQ(passenger->GetVehicleBase(), lockedVehicle);
    EXPECT_FALSE(owner->HasAura(VEHICLE_SPELL_RIDE_HARDCODED, passenger->GetGUID()));
}

// A dead passenger rejected at the start of _EnterVehicle does not leave a stale ride aura behind.
// cppcheck-suppress syntaxError
TEST_F(VehicleEnterFailureTest, DeadPassengerEnterVehicleRemovesRideAura)
{
    TestPlayer* owner = CreateMountedOwner(9911, "MountOwner");
    TestPlayer* passenger = CreateBoardingPlayer(9912, "DeadRider");
    passenger->setDeathState(DeathState::Dead);

    passenger->AddAura(sSpellMgr->GetSpellInfo(VEHICLE_SPELL_RIDE_HARDCODED), 0x1, owner);
    EXPECT_EQ(passenger->GetVehicle(), nullptr);
    EXPECT_FALSE(owner->HasAura(VEHICLE_SPELL_RIDE_HARDCODED, passenger->GetGUID()));
}
