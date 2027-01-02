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
#include "MotionMaster.h"
#include "MovementGenerator.h"
#include "MoveSpline.h"
#include "Opcodes.h"
#include "PlayerMovementMgr.h"
#include "ScriptDefines/MovementHandlerScript.h"
#include "ScriptMgr.h"
#include "SharedDefines.h"
#include "SpellAuras.h"
#include "SpellInfoTestHelper.h"
#include "Transport.h"
#include "UnitDefines.h"
#include "Vehicle.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include "gtest/gtest.h"
#include <chrono>
#include <memory>
#include <thread>
#include <vector>

namespace
{
    constexpr uint32 TEST_DISPLAY_ID = 90026;
    constexpr uint32 TEST_MODEL_ID = 90026;
    constexpr uint32 TEST_ZEPPELIN_DISPLAY_ID = 90101;
    constexpr uint32 TEST_GUNSHIP_DISPLAY_ID = 90102;
    constexpr uint32 TEST_ZEROBOX_DISPLAY_ID = 90103;
    constexpr uint32 TEST_VEHICLE_ID = 90104;
    constexpr uint32 TEST_SEAT_ID = 90105;
    constexpr uint32 TEST_MOVEMENT_FLAG_AURA_SPELL = 90106;
    constexpr uint32 TEST_FLY_AURA_SPELL = 90107;
    constexpr uint32 TEST_CANNON_ENTRY = 90108;
    constexpr uint32 TEST_MAX_HEALTH = 10000;

    Position const StartPos(10.0f, 20.0f, 30.0f, 1.0f);
    Position const NearbyPos(20.0f, 20.0f, 30.0f, 1.0f);
    Position const FarPos(2000.0f, 2000.0f, 30.0f, 1.0f);
    Position const GunshipEdgePos(190.0f, 20.0f, 30.0f, 1.0f);

    class CapturePlayer : public TestPlayer
    {
    public:
        using TestPlayer::SendMessageToSet;
        using TestPlayer::TestPlayer;

        void SendMessageToSet(WorldPacket const* data, bool /*self*/) const override
        {
            _sent.push_back(*data);
            _skipped.push_back(nullptr);
        }

        void SendMessageToSet(WorldPacket const* data, Player const* skipped_rcvr) const override
        {
            _sent.push_back(*data);
            _skipped.push_back(skipped_rcvr);
        }

        bool HasBroadcastRecipients(Player const* /*skipped_rcvr*/) const override { return true; }

        void ClearSentPackets()
        {
            _sent.clear();
            _skipped.clear();
        }

        std::vector<WorldPacket> const& SentPackets() const { return _sent; }
        // The receiver each SendMessageToSet(data, skipped_rcvr) left out, nullptr for the other overload
        std::vector<Player const*> const& SkippedReceivers() const { return _skipped; }

    private:
        mutable std::vector<WorldPacket> _sent;
        mutable std::vector<Player const*> _skipped;
    };

    class TestTransport : public StaticTransport
    {
    public:
        void InitForTest(ObjectGuid::LowType guidLow, GameObjectTemplate const* goInfo, Map* map, Position const& pos)
        {
            Object::_Create(guidLow, 0, HighGuid::Mo_Transport);
            m_goInfo = goInfo;
            SetObjectScale(1.0f);
            SetMap(map);
            Relocate(pos);
            Object::AddToWorld();
        }

        void CleanupForTest()
        {
            while (!_passengers.empty())
            {
                WorldObject* passenger = *_passengers.begin();
                RemovePassenger(passenger);
                passenger->SetTransport(nullptr);
            }

            if (IsInWorld())
                Object::RemoveFromWorld();
        }
    };

    class MovementValidationTest : public IntegrationTestFixture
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

            // Zeppelin bounds (transport_zeppelin.wmo)
            auto* zepDisplay = new GameObjectDisplayInfoEntry{};
            zepDisplay->Displayid = TEST_ZEPPELIN_DISPLAY_ID;
            zepDisplay->minX = -46.5f;
            zepDisplay->minY = -26.8f;
            zepDisplay->minZ = -26.6f;
            zepDisplay->maxX = 31.2f;
            zepDisplay->maxY = 11.1f;
            zepDisplay->maxZ = 29.1f;
            sGameObjectDisplayInfoStore.SetEntry(TEST_ZEPPELIN_DISPLAY_ID, zepDisplay);

            // Large gunship bounds (ND_HordeGunship.wmo)
            auto* gunshipDisplay = new GameObjectDisplayInfoEntry{};
            gunshipDisplay->Displayid = TEST_GUNSHIP_DISPLAY_ID;
            gunshipDisplay->minX = -99.0f;
            gunshipDisplay->minY = -82.6f;
            gunshipDisplay->minZ = -0.1f;
            gunshipDisplay->maxX = 82.7f;
            gunshipDisplay->maxY = 82.6f;
            gunshipDisplay->maxZ = 123.7f;
            sGameObjectDisplayInfoStore.SetEntry(TEST_GUNSHIP_DISPLAY_ID, gunshipDisplay);

            // Zero geobox transport (e.g. Night Elf ship display)
            auto* zeroDisplay = new GameObjectDisplayInfoEntry{};
            zeroDisplay->Displayid = TEST_ZEROBOX_DISPLAY_ID;
            sGameObjectDisplayInfoStore.SetEntry(TEST_ZEROBOX_DISPLAY_ID, zeroDisplay);

            auto* seat = new VehicleSeatEntry{};
            seat->m_ID = TEST_SEAT_ID;
            seat->m_flags = VEHICLE_SEAT_FLAG_CAN_ENTER_OR_EXIT;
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
            sGameObjectDisplayInfoStore.SetEntry(TEST_ZEROBOX_DISPLAY_ID, nullptr);
            sGameObjectDisplayInfoStore.SetEntry(TEST_GUNSHIP_DISPLAY_ID, nullptr);
            sGameObjectDisplayInfoStore.SetEntry(TEST_ZEPPELIN_DISPLAY_ID, nullptr);
            sCreatureDisplayInfoStore.SetEntry(TEST_DISPLAY_ID, nullptr);
            sCreatureModelDataStore.SetEntry(TEST_MODEL_ID, nullptr);
        }

        void SetUp() override
        {
            IntegrationTestFixture::SetUp();

            PlayerA = CreateCapturePlayer(9801, "PlayerA");
            PlayerB = CreateCapturePlayer(9802, "PlayerB");

            PlayerA->Relocate(StartPos);
            PlayerB->Relocate(StartPos);
        }

        void TearDown() override
        {
            for (TestTransport* transport : _transports)
            {
                transport->CleanupForTest();
                GetTestMap()->GetObjectsStore().Remove<GameObject>(transport->GetGUID());
                delete transport;
            }
            _transports.clear();

            for (GameObjectTemplate* tmpl : _goTemplates)
                delete tmpl;
            _goTemplates.clear();

            if (PlayerA)
            {
                PlayerA->RemoveAllAuras();
                PlayerA->SetMover(PlayerA);
            }

            if (PlayerB)
            {
                PlayerB->RemoveAllAuras();
                PlayerB->SetMover(PlayerB);
            }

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
            player->SetMaxHealth(TEST_MAX_HEALTH);
            player->SetHealth(TEST_MAX_HEALTH);
            player->setDeathState(DeathState::Alive);
            player->AddToWorld();

            return player;
        }

        TestTransport* SpawnTestTransport(ObjectGuid::LowType guidLow, uint32 displayId, Position const& pos)
        {
            auto* tmpl = new GameObjectTemplate();
            tmpl->entry = guidLow;
            tmpl->type = GAMEOBJECT_TYPE_MO_TRANSPORT;
            tmpl->displayId = displayId;
            tmpl->size = 1.0f;
            _goTemplates.push_back(tmpl);

            auto* transport = new TestTransport();
            transport->InitForTest(guidLow, tmpl, GetTestMap(), pos);
            GetTestMap()->GetObjectsStore().Insert<GameObject>(transport->GetGUID(), transport);
            _transports.push_back(transport);
            return transport;
        }

        MovementInfo MakeMovementInfo(ObjectGuid guid, Position const& pos, uint32 flags = 0)
        {
            MovementInfo mi;
            mi.guid = guid;
            mi.flags = flags;
            mi.flags2 = 0;
            mi.time = 1000;
            mi.pos.Relocate(pos);
            mi.fallTime = 0;
            return mi;
        }

        WorldPacket BuildMovePacket(Opcodes opcode, CapturePlayer* sender, MovementInfo& mi)
        {
            WorldPacket packet(opcode, 96);
            sender->GetSession()->WriteMovementInfo(&packet, &mi);
            return packet;
        }

        WorldPacket BuildRootAckPacket(Opcodes opcode, ObjectGuid guid, uint32 counter, Position const& pos,
            uint32 flags = 0)
        {
            WorldPacket packet(opcode, 64);
            packet << guid.WriteAsPacked();
            packet << counter;
            packet << flags;
            packet << uint16(0);
            packet << uint32(1000);
            packet << pos.GetPositionX() << pos.GetPositionY() << pos.GetPositionZ() << pos.GetOrientation();
            packet << uint32(0); // fallTime
            return packet;
        }

        WorldPacket BuildFlagChangeAckPacket(Opcodes opcode, ObjectGuid guid, uint32 counter, Position const& pos,
            uint32 flags, uint32 isApplied = 1)
        {
            WorldPacket packet(opcode, 64);
            packet << guid.WriteAsPacked();
            packet << counter;
            packet << flags;
            packet << uint16(0);
            packet << uint32(1000);
            packet << pos.GetPositionX() << pos.GetPositionY() << pos.GetPositionZ() << pos.GetOrientation();
            packet << uint32(0); // fallTime
            if (opcode != CMSG_MOVE_GRAVITY_DISABLE_ACK && opcode != CMSG_MOVE_GRAVITY_ENABLE_ACK)
                packet << isApplied;

            return packet;
        }

        WorldPacket BuildTeleportAckPacket(ObjectGuid guid, uint32 counter)
        {
            WorldPacket packet(MSG_MOVE_TELEPORT_ACK, 16);
            packet << guid.WriteAsPacked();
            packet << counter;
            packet << uint32(1000); // time
            return packet;
        }

        WorldPacket BuildKnockBackAckPacket(ObjectGuid guid, uint32 counter, Position const& pos)
        {
            WorldPacket packet = BuildRootAckPacket(CMSG_MOVE_KNOCK_BACK_ACK, guid, counter, pos, MOVEMENTFLAG_FALLING);
            packet << float(-10.0f) << float(0.0f) << float(1.0f) << float(15.0f); // jump zspeed, sin, cos, xyspeed
            return packet;
        }

        void SendFallStatus(Opcodes opcode, CapturePlayer* player, float z, uint32 flags, uint32 fallTime)
        {
            MovementInfo mi = MakeMovementInfo(player->GetGUID(),
                Position(StartPos.GetPositionX(), StartPos.GetPositionY(), z, StartPos.GetOrientation()), flags);
            mi.fallTime = fallTime;
            WorldPacket packet = BuildMovePacket(opcode, player, mi);
            player->GetSession()->HandleMovementOpcodes(packet);
        }

        // Reads a relayed movement message: its movement info, and the trailing value when it has one
        MovementInfo ReadRelay(WorldPacket relayed, float* value = nullptr)
        {
            MovementInfo mi;
            relayed >> mi.guid.ReadAsPacked();
            PlayerA->GetSession()->ReadMovementInfo(relayed, &mi);
            if (value)
                relayed >> *value;

            return mi;
        }

        // Water walk, hover and feather fall on the target, as their auras would set them
        void ApplyMovementFlagAuras(Unit* target)
        {
            if (!_movementFlagAuraInfo)
            {
                _movementFlagAuraInfo = SpellInfoBuilder()
                    .WithId(TEST_MOVEMENT_FLAG_AURA_SPELL)
                    .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_WATER_WALK)
                    .WithEffect(EFFECT_1, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_HOVER)
                    .WithEffect(EFFECT_2, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_FEATHER_FALL)
                    .BuildUnique();
            }

            ApplyAuraEffects(target, _movementFlagAuraInfo.get(), 7);
        }

        // The fly aura of a flying mount
        void ApplyFlyAura(Unit* target)
        {
            if (!_flyAuraInfo)
            {
                _flyAuraInfo = SpellInfoBuilder()
                    .WithId(TEST_FLY_AURA_SPELL)
                    .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_FLY)
                    .BuildUnique();
            }

            ApplyAuraEffects(target, _flyAuraInfo.get(), 1);
        }

        void ApplyAuraEffects(Unit* target, SpellInfo const* spellInfo, uint8 effMask)
        {
            Aura* aura = Aura::TryRefreshStackOrCreate(spellInfo, effMask, target, target);
            ASSERT_NE(aura, nullptr);
            AuraApplication* application = target->_CreateAuraApplication(aura, effMask);
            ASSERT_NE(application, nullptr);
            target->_ApplyAura(application, effMask);
        }

        // A cannon the server rooted before PlayerA got control of it
        TestCreature* TakeRootedCannon(ObjectGuid::LowType guidLow, uint32 unitFlags = 0)
        {
            TestCreature* cannon = CreateTestCreature(guidLow, TEST_CANNON_ENTRY, TEST_FACTION_HOSTILE_TO_MONSTERS);
            cannon->SetUInt32Value(UNIT_FIELD_DISPLAYID, TEST_DISPLAY_ID);
            cannon->SetUInt32Value(UNIT_FIELD_NATIVEDISPLAYID, TEST_DISPLAY_ID);
            cannon->Relocate(StartPos);
            cannon->SetControlled(true, UNIT_STATE_ROOT);
            cannon->SetUnitFlag(UnitFlags(unitFlags));
            PlayerA->SetMover(cannon);
            return cannon;
        }

        // A movement status of the unit PlayerA moves
        void SendMoverStatus(Opcodes opcode, Position const& pos, uint32 flags)
        {
            MovementInfo mi = MakeMovementInfo(PlayerA->m_mover->GetGUID(), pos, flags);
            WorldPacket packet = BuildMovePacket(opcode, PlayerA, mi);
            PlayerA->GetSession()->HandleMovementOpcodes(packet);
        }

        CapturePlayer* PlayerA = nullptr;
        CapturePlayer* PlayerB = nullptr;

    private:
        std::vector<TestTransport*> _transports;
        std::vector<GameObjectTemplate*> _goTemplates;
        std::unique_ptr<SpellInfo> _movementFlagAuraInfo;
        std::unique_ptr<SpellInfo> _flyAuraInfo;
    };
}

// Transport boarding distance and server-set gravity state

// cppcheck-suppress syntaxError
TEST_F(MovementValidationTest, RejectsBoardingFarTransport)
{
    TestTransport* farZeppelin = SpawnTestTransport(50001, TEST_ZEPPELIN_DISPLAY_ID, FarPos);

    MovementInfo mi = MakeMovementInfo(PlayerA->GetGUID(), StartPos, MOVEMENTFLAG_ONTRANSPORT);
    mi.transport.guid = farZeppelin->GetGUID();
    mi.transport.pos.Relocate(0.0f, 0.0f, 0.0f, 0.0f);
    mi.transport.time = 0;
    mi.transport.seat = -1;

    WorldPacket packet = BuildMovePacket(MSG_MOVE_HEARTBEAT, PlayerA, mi);
    PlayerA->GetSession()->HandleMovementOpcodes(packet);

    EXPECT_EQ(PlayerA->GetTransport(), nullptr);
    EXPECT_FALSE(PlayerA->m_movementInfo.HasMovementFlag(MOVEMENTFLAG_ONTRANSPORT));
    EXPECT_TRUE(PlayerA->m_movementInfo.transport.guid.IsEmpty());
    ASSERT_EQ(PlayerA->SentPackets().size(), 1u);

    WorldPacket relayed = PlayerA->SentPackets()[0];
    ObjectGuid relayedGuid;
    uint32 relayedFlags = 0;
    relayed >> relayedGuid.ReadAsPacked() >> relayedFlags;
    EXPECT_EQ(relayedFlags & MOVEMENTFLAG_ONTRANSPORT, 0u);
}

// cppcheck-suppress syntaxError
TEST_F(MovementValidationTest, AcceptsBoardingNearbyTransportAndLargeGunship)
{
    TestTransport* nearZeppelin = SpawnTestTransport(50002, TEST_ZEPPELIN_DISPLAY_ID, NearbyPos);

    MovementInfo mi = MakeMovementInfo(PlayerA->GetGUID(), NearbyPos, MOVEMENTFLAG_ONTRANSPORT);
    mi.transport.guid = nearZeppelin->GetGUID();
    mi.transport.pos.Relocate(1.0f, 0.0f, 2.0f, 0.0f);
    mi.transport.time = 0;
    mi.transport.seat = -1;

    WorldPacket packet = BuildMovePacket(MSG_MOVE_HEARTBEAT, PlayerA, mi);
    PlayerA->GetSession()->HandleMovementOpcodes(packet);

    EXPECT_EQ(PlayerA->GetTransport(), nearZeppelin);
    EXPECT_TRUE(PlayerA->m_movementInfo.HasMovementFlag(MOVEMENTFLAG_ONTRANSPORT));

    // Large gunship beyond the 150 yd fallback threshold (180 yd from origin, within ~228.7 yd display range)
    TestTransport* gunship = SpawnTestTransport(50003, TEST_GUNSHIP_DISPLAY_ID, GunshipEdgePos);
    PlayerB->Relocate(StartPos);

    MovementInfo miGunship = MakeMovementInfo(PlayerB->GetGUID(), StartPos, MOVEMENTFLAG_ONTRANSPORT);
    miGunship.transport.guid = gunship->GetGUID();
    miGunship.transport.pos.Relocate(-90.0f, 0.0f, 20.0f, 0.0f);
    miGunship.transport.time = 0;
    miGunship.transport.seat = -1;

    WorldPacket gunshipPacket = BuildMovePacket(MSG_MOVE_HEARTBEAT, PlayerB, miGunship);
    PlayerB->GetSession()->HandleMovementOpcodes(gunshipPacket);

    EXPECT_EQ(PlayerB->GetTransport(), gunship);

    // Zero geobox transport falls back to default radius: nearby accepted, far rejected
    TestTransport* nearShip = SpawnTestTransport(50006, TEST_ZEROBOX_DISPLAY_ID, NearbyPos);
    PlayerA->SetTransport(nullptr);
    nearZeppelin->RemovePassenger(PlayerA);
    PlayerA->Relocate(StartPos);

    MovementInfo miShip = MakeMovementInfo(PlayerA->GetGUID(), NearbyPos, MOVEMENTFLAG_ONTRANSPORT);
    miShip.transport.guid = nearShip->GetGUID();
    miShip.transport.pos.Relocate(1.0f, 0.0f, 1.0f, 0.0f);
    miShip.transport.time = 0;
    miShip.transport.seat = -1;

    WorldPacket shipPacket = BuildMovePacket(MSG_MOVE_HEARTBEAT, PlayerA, miShip);
    PlayerA->GetSession()->HandleMovementOpcodes(shipPacket);

    EXPECT_EQ(PlayerA->GetTransport(), nearShip);

    TestTransport* farShip = SpawnTestTransport(50008, TEST_ZEROBOX_DISPLAY_ID, FarPos);
    PlayerA->SetTransport(nullptr);
    nearShip->RemovePassenger(PlayerA);
    PlayerA->Relocate(StartPos);

    MovementInfo miFarShip = MakeMovementInfo(PlayerA->GetGUID(), StartPos, MOVEMENTFLAG_ONTRANSPORT);
    miFarShip.transport.guid = farShip->GetGUID();
    miFarShip.transport.pos.Relocate(1.0f, 0.0f, 1.0f, 0.0f);
    miFarShip.transport.time = 0;
    miFarShip.transport.seat = -1;

    WorldPacket farShipPacket = BuildMovePacket(MSG_MOVE_HEARTBEAT, PlayerA, miFarShip);
    PlayerA->GetSession()->HandleMovementOpcodes(farShipPacket);

    EXPECT_EQ(PlayerA->GetTransport(), nullptr);
}

// cppcheck-suppress syntaxError
TEST_F(MovementValidationTest, RejectsSwitchingToFarTransport)
{
    TestTransport* nearZeppelin = SpawnTestTransport(50004, TEST_ZEPPELIN_DISPLAY_ID, NearbyPos);
    TestTransport* farZeppelin = SpawnTestTransport(50005, TEST_ZEPPELIN_DISPLAY_ID, FarPos);

    PlayerA->SetTransport(nearZeppelin);
    nearZeppelin->AddPassenger(PlayerA);

    MovementInfo mi = MakeMovementInfo(PlayerA->GetGUID(), StartPos, MOVEMENTFLAG_ONTRANSPORT);
    mi.transport.guid = farZeppelin->GetGUID();
    mi.transport.pos.Relocate(0.0f, 0.0f, 0.0f, 0.0f);
    mi.transport.time = 0;
    mi.transport.seat = -1;

    WorldPacket packet = BuildMovePacket(MSG_MOVE_HEARTBEAT, PlayerA, mi);
    PlayerA->GetSession()->HandleMovementOpcodes(packet);

    EXPECT_EQ(PlayerA->GetTransport(), nullptr);
    EXPECT_FALSE(PlayerA->m_movementInfo.HasMovementFlag(MOVEMENTFLAG_ONTRANSPORT));
    EXPECT_TRUE(PlayerA->m_movementInfo.transport.guid.IsEmpty());
}

// cppcheck-suppress syntaxError
TEST_F(MovementValidationTest, RejectedTransportSwitchOnVehicleClearsOnTransportWithEmptyGuid)
{
    ASSERT_TRUE(PlayerB->CreateVehicleKit(TEST_VEHICLE_ID, 0));
    PlayerA->EnterVehicleBeforeCreate(PlayerB->GetVehicleKit(), 0);

    TestTransport* nearZeppelin = SpawnTestTransport(50009, TEST_ZEPPELIN_DISPLAY_ID, NearbyPos);
    TestTransport* farZeppelin = SpawnTestTransport(50010, TEST_ZEPPELIN_DISPLAY_ID, FarPos);

    // Rejected boarding of a far transport while on a vehicle with no prior world transport
    MovementInfo farBoardMi = MakeMovementInfo(PlayerA->GetGUID(), StartPos, MOVEMENTFLAG_ONTRANSPORT);
    farBoardMi.transport.guid = farZeppelin->GetGUID();
    farBoardMi.transport.pos.Relocate(0.0f, 0.0f, 0.0f, 0.0f);
    farBoardMi.transport.time = 0;
    farBoardMi.transport.seat = -1;

    WorldPacket farBoardPacket = BuildMovePacket(MSG_MOVE_HEARTBEAT, PlayerA, farBoardMi);
    PlayerA->GetSession()->HandleMovementOpcodes(farBoardPacket);

    EXPECT_EQ(PlayerA->GetTransport(), nullptr);
    EXPECT_FALSE(PlayerA->m_movementInfo.HasMovementFlag(MOVEMENTFLAG_ONTRANSPORT));
    EXPECT_TRUE(PlayerA->m_movementInfo.transport.guid.IsEmpty());

    PlayerA->SetTransport(nearZeppelin);
    nearZeppelin->AddPassenger(PlayerA);

    // Rejected switch to a far transport clears transport GUID and must not leave ONTRANSPORT set
    MovementInfo farMi = MakeMovementInfo(PlayerA->GetGUID(), StartPos, MOVEMENTFLAG_ONTRANSPORT);
    farMi.transport.guid = farZeppelin->GetGUID();
    farMi.transport.pos.Relocate(0.0f, 0.0f, 0.0f, 0.0f);
    farMi.transport.time = 0;
    farMi.transport.seat = -1;

    WorldPacket farPacket = BuildMovePacket(MSG_MOVE_HEARTBEAT, PlayerA, farMi);
    PlayerA->GetSession()->HandleMovementOpcodes(farPacket);

    EXPECT_EQ(PlayerA->GetTransport(), nullptr);
    EXPECT_FALSE(PlayerA->m_movementInfo.HasMovementFlag(MOVEMENTFLAG_ONTRANSPORT));
    EXPECT_TRUE(PlayerA->m_movementInfo.transport.guid.IsEmpty());

    // Switching off a world transport while reporting the vehicle's own GUID keeps ONTRANSPORT and vehicle GUID
    PlayerA->SetTransport(nearZeppelin);
    nearZeppelin->AddPassenger(PlayerA);

    MovementInfo vehMi = MakeMovementInfo(PlayerA->GetGUID(), StartPos, MOVEMENTFLAG_ONTRANSPORT);
    vehMi.transport.guid = PlayerB->GetGUID();
    vehMi.transport.pos.Relocate(0.0f, 0.0f, 1.0f, 0.0f);
    vehMi.transport.time = 0;
    vehMi.transport.seat = 0;

    WorldPacket vehPacket = BuildMovePacket(MSG_MOVE_HEARTBEAT, PlayerA, vehMi);
    PlayerA->GetSession()->HandleMovementOpcodes(vehPacket);

    EXPECT_EQ(PlayerA->GetTransport(), nullptr);
    EXPECT_TRUE(PlayerA->m_movementInfo.HasMovementFlag(MOVEMENTFLAG_ONTRANSPORT));
    EXPECT_EQ(PlayerA->m_movementInfo.transport.guid, PlayerB->GetGUID());

    PlayerA->_ExitVehicle();
    PlayerB->RemoveVehicleKit();
}

// cppcheck-suppress syntaxError
TEST_F(MovementValidationTest, StripsDisableGravityUnlessServerEnabled)
{
    Position const airPos(10.0f, 20.0f, 50.0f, 1.0f);
    MovementInfo mi = MakeMovementInfo(PlayerA->GetGUID(), airPos, MOVEMENTFLAG_DISABLE_GRAVITY);
    WorldPacket packet = BuildMovePacket(MSG_MOVE_HEARTBEAT, PlayerA, mi);

    PlayerA->GetSession()->HandleMovementOpcodes(packet);

    EXPECT_FALSE(PlayerA->IsLevitating());
    EXPECT_FALSE(PlayerA->m_movementInfo.HasMovementFlag(MOVEMENTFLAG_DISABLE_GRAVITY));
    ASSERT_EQ(PlayerA->SentPackets().size(), 1u);

    WorldPacket relayed = PlayerA->SentPackets()[0];
    ObjectGuid relayedGuid;
    uint32 relayedFlags = 0;
    relayed >> relayedGuid.ReadAsPacked() >> relayedFlags;
    EXPECT_EQ(relayedFlags & MOVEMENTFLAG_DISABLE_GRAVITY, 0u);

    // Server enables gravity disable: flag is preserved
    PlayerA->ClearSentPackets();
    PlayerA->SetDisableGravity(true);

    MovementInfo miEnabled = MakeMovementInfo(PlayerA->GetGUID(), airPos, MOVEMENTFLAG_DISABLE_GRAVITY);
    WorldPacket enabledPacket = BuildMovePacket(MSG_MOVE_HEARTBEAT, PlayerA, miEnabled);
    PlayerA->GetSession()->HandleMovementOpcodes(enabledPacket);

    EXPECT_TRUE(PlayerA->IsLevitating());
    EXPECT_TRUE(PlayerA->m_movementInfo.HasMovementFlag(MOVEMENTFLAG_DISABLE_GRAVITY));

    // Server re-enables gravity: flag is stripped again
    PlayerA->SetDisableGravity(false);

    MovementInfo miCleared = MakeMovementInfo(PlayerA->GetGUID(), airPos, MOVEMENTFLAG_DISABLE_GRAVITY);
    WorldPacket clearedPacket = BuildMovePacket(MSG_MOVE_HEARTBEAT, PlayerA, miCleared);
    PlayerA->GetSession()->HandleMovementOpcodes(clearedPacket);

    EXPECT_FALSE(PlayerA->IsLevitating());
}

// Charm/fear/confuse and root/stun movement enforcement

// cppcheck-suppress syntaxError
TEST_F(MovementValidationTest, DropsOwnMovementWhileCharmedAllowsController)
{
    PlayerA->SetGuidValue(UNIT_FIELD_CHARMEDBY, PlayerB->GetGUID());
    PlayerA->AddUnitState(UNIT_STATE_CHARMED);
    PlayerB->SetMover(PlayerA);

    MovementInfo victimMi = MakeMovementInfo(PlayerA->GetGUID(), NearbyPos);
    WorldPacket victimPacket = BuildMovePacket(MSG_MOVE_HEARTBEAT, PlayerA, victimMi);
    PlayerA->GetSession()->HandleMovementOpcodes(victimPacket);

    EXPECT_FLOAT_EQ(PlayerA->GetPositionX(), StartPos.GetPositionX());
    EXPECT_TRUE(PlayerA->SentPackets().empty());

    // Controller moving the charmed victim still works
    MovementInfo ctrlMi = MakeMovementInfo(PlayerA->GetGUID(), NearbyPos);
    WorldPacket ctrlPacket = BuildMovePacket(MSG_MOVE_HEARTBEAT, PlayerB, ctrlMi);
    PlayerB->GetSession()->HandleMovementOpcodes(ctrlPacket);

    EXPECT_FLOAT_EQ(PlayerA->GetPositionX(), NearbyPos.GetPositionX());
    ASSERT_EQ(PlayerA->SentPackets().size(), 1u);

    PlayerA->ClearUnitState(UNIT_STATE_CHARMED);
    PlayerA->SetGuidValue(UNIT_FIELD_CHARMEDBY, ObjectGuid::Empty);
}

// cppcheck-suppress syntaxError
TEST_F(MovementValidationTest, DropsOwnMovementWhileFearedOrConfused)
{
    PlayerA->AddUnitState(UNIT_STATE_FLEEING);
    MovementInfo mi = MakeMovementInfo(PlayerA->GetGUID(), NearbyPos);
    WorldPacket fearPacket = BuildMovePacket(MSG_MOVE_HEARTBEAT, PlayerA, mi);
    PlayerA->GetSession()->HandleMovementOpcodes(fearPacket);

    EXPECT_FLOAT_EQ(PlayerA->GetPositionX(), StartPos.GetPositionX());
    EXPECT_TRUE(PlayerA->SentPackets().empty());

    PlayerA->ClearUnitState(UNIT_STATE_FLEEING);
    PlayerA->AddUnitState(UNIT_STATE_CONFUSED);
    WorldPacket confusePacket = BuildMovePacket(MSG_MOVE_HEARTBEAT, PlayerA, mi);
    PlayerA->GetSession()->HandleMovementOpcodes(confusePacket);

    EXPECT_FLOAT_EQ(PlayerA->GetPositionX(), StartPos.GetPositionX());
    EXPECT_TRUE(PlayerA->SentPackets().empty());

    // After CC ends, movement works again
    PlayerA->ClearUnitState(UNIT_STATE_CONFUSED);
    WorldPacket normalPacket = BuildMovePacket(MSG_MOVE_HEARTBEAT, PlayerA, mi);
    PlayerA->GetSession()->HandleMovementOpcodes(normalPacket);

    EXPECT_FLOAT_EQ(PlayerA->GetPositionX(), NearbyPos.GetPositionX());
    ASSERT_EQ(PlayerA->SentPackets().size(), 1u);
}

// cppcheck-suppress syntaxError
TEST_F(MovementValidationTest, EnforcesRootAfterAckAllowsFacingPitchAndVerticalFall)
{
    PlayerA->SetControlled(true, UNIT_STATE_ROOT);

    // Client acks root at its stopping position (with MOVEMENTFLAG_ROOT, which ReadMovementInfo strips)
    Position const stopPos(11.0f, 20.0f, 30.0f, 1.0f);
    WorldPacket rootAck = BuildRootAckPacket(CMSG_FORCE_MOVE_ROOT_ACK, PlayerA->GetGUID(), 1, stopPos,
        MOVEMENTFLAG_ROOT);
    PlayerA->GetSession()->HandleMoveRootAck(rootAck);

    EXPECT_FALSE(PlayerA->IsRooted());
    EXPECT_FLOAT_EQ(PlayerA->GetPositionX(), stopPos.GetPositionX());
    ASSERT_EQ(PlayerA->SentPackets().size(), 1u);
    EXPECT_EQ(PlayerA->SentPackets()[0].GetOpcode(), MSG_MOVE_ROOT);
    PlayerA->ClearSentPackets();

    // Forward movement rejected
    MovementInfo fwdMi = MakeMovementInfo(PlayerA->GetGUID(), stopPos, MOVEMENTFLAG_FORWARD);
    WorldPacket fwdPacket = BuildMovePacket(MSG_MOVE_START_FORWARD, PlayerA, fwdMi);
    PlayerA->GetSession()->HandleMovementOpcodes(fwdPacket);
    EXPECT_TRUE(PlayerA->SentPackets().empty());

    // Position jump rejected
    MovementInfo jumpMi = MakeMovementInfo(PlayerA->GetGUID(), NearbyPos, 0);
    WorldPacket jumpPacket = BuildMovePacket(MSG_MOVE_HEARTBEAT, PlayerA, jumpMi);
    PlayerA->GetSession()->HandleMovementOpcodes(jumpPacket);
    EXPECT_FLOAT_EQ(PlayerA->GetPositionX(), stopPos.GetPositionX());
    EXPECT_TRUE(PlayerA->SentPackets().empty());

    // Facing change allowed
    Position const turnedPos(11.0f, 20.0f, 30.0f, 2.5f);
    MovementInfo faceMi = MakeMovementInfo(PlayerA->GetGUID(), turnedPos, 0);
    WorldPacket facePacket = BuildMovePacket(MSG_MOVE_SET_FACING, PlayerA, faceMi);
    PlayerA->GetSession()->HandleMovementOpcodes(facePacket);
    EXPECT_FLOAT_EQ(PlayerA->GetOrientation(), 2.5f);
    ASSERT_EQ(PlayerA->SentPackets().size(), 1u);
    PlayerA->ClearSentPackets();

    // Pitch change allowed
    MovementInfo pitchMi = MakeMovementInfo(PlayerA->GetGUID(), turnedPos, MOVEMENTFLAG_PITCH_UP);
    WorldPacket pitchPacket = BuildMovePacket(MSG_MOVE_START_PITCH_UP, PlayerA, pitchMi);
    PlayerA->GetSession()->HandleMovementOpcodes(pitchPacket);
    ASSERT_EQ(PlayerA->SentPackets().size(), 1u);
    PlayerA->ClearSentPackets();

    // Vertical fall allowed
    Position const fallPos(11.0f, 20.0f, 20.0f, 2.5f);
    MovementInfo fallMi = MakeMovementInfo(PlayerA->GetGUID(), fallPos, MOVEMENTFLAG_FALLING);
    WorldPacket fallPacket = BuildMovePacket(MSG_MOVE_HEARTBEAT, PlayerA, fallMi);
    PlayerA->GetSession()->HandleMovementOpcodes(fallPacket);
    EXPECT_FLOAT_EQ(PlayerA->GetPositionZ(), 20.0f);
    ASSERT_EQ(PlayerA->SentPackets().size(), 1u);
    PlayerA->ClearSentPackets();

    // Forged unroot ack while still rooted is ignored
    WorldPacket forgedUnroot = BuildRootAckPacket(CMSG_FORCE_MOVE_UNROOT_ACK, PlayerA->GetGUID(), 2, fallPos);
    PlayerA->GetSession()->HandleMoveRootAck(forgedUnroot);
    EXPECT_TRUE(PlayerA->SentPackets().empty());

    // Unroot restores movement and relays MSG_MOVE_UNROOT
    PlayerA->SetControlled(false, UNIT_STATE_ROOT);
    uint32 const unrootCounter = PlayerA->GetSession()->GetOrderCounter() - 1;
    WorldPacket unrootAck = BuildRootAckPacket(CMSG_FORCE_MOVE_UNROOT_ACK, PlayerA->GetGUID(), unrootCounter, fallPos);
    PlayerA->GetSession()->HandleMoveRootAck(unrootAck);
    ASSERT_EQ(PlayerA->SentPackets().size(), 1u);
    EXPECT_EQ(PlayerA->SentPackets()[0].GetOpcode(), MSG_MOVE_UNROOT);
    PlayerA->ClearSentPackets();

    MovementInfo afterMi = MakeMovementInfo(PlayerA->GetGUID(), NearbyPos, 0);
    WorldPacket afterPacket = BuildMovePacket(MSG_MOVE_HEARTBEAT, PlayerA, afterMi);
    PlayerA->GetSession()->HandleMovementOpcodes(afterPacket);
    EXPECT_FLOAT_EQ(PlayerA->GetPositionX(), NearbyPos.GetPositionX());
}

// cppcheck-suppress syntaxError
TEST_F(MovementValidationTest, EnforcesStunAndGracePeriodWithoutAck)
{
    PlayerA->SetControlled(true, UNIT_STATE_STUNNED);

    WorldPacket rootAck = BuildRootAckPacket(CMSG_FORCE_MOVE_ROOT_ACK, PlayerA->GetGUID(), 1, StartPos);
    PlayerA->GetSession()->HandleMoveRootAck(rootAck);
    PlayerA->ClearSentPackets();

    MovementInfo moveMi = MakeMovementInfo(PlayerA->GetGUID(), NearbyPos, 0);
    WorldPacket movePacket = BuildMovePacket(MSG_MOVE_HEARTBEAT, PlayerA, moveMi);
    PlayerA->GetSession()->HandleMovementOpcodes(movePacket);

    EXPECT_FLOAT_EQ(PlayerA->GetPositionX(), StartPos.GetPositionX());
    EXPECT_TRUE(PlayerA->SentPackets().empty());

    PlayerA->SetControlled(false, UNIT_STATE_STUNNED);

    // Without acking, enforcement still starts after the grace period
    PlayerB->SetControlled(true, UNIT_STATE_ROOT);
    std::this_thread::sleep_for(std::chrono::milliseconds(1100));

    MovementInfo noAckMi = MakeMovementInfo(PlayerB->GetGUID(), NearbyPos, 0);
    WorldPacket noAckPacket = BuildMovePacket(MSG_MOVE_HEARTBEAT, PlayerB, noAckMi);
    PlayerB->GetSession()->HandleMovementOpcodes(noAckPacket);

    EXPECT_FLOAT_EQ(PlayerB->GetPositionX(), StartPos.GetPositionX());
    EXPECT_TRUE(PlayerB->SentPackets().empty());

    PlayerB->SetControlled(false, UNIT_STATE_ROOT);
}

// cppcheck-suppress syntaxError
TEST_F(MovementValidationTest, RootedOnMovingTransportAllowsTransportMotionRejectsDeckWalk)
{
    TestTransport* zeppelin = SpawnTestTransport(50007, TEST_ZEPPELIN_DISPLAY_ID, StartPos);
    PlayerA->SetTransport(zeppelin);
    zeppelin->AddPassenger(PlayerA);
    PlayerA->m_movementInfo.flags = MOVEMENTFLAG_ONTRANSPORT;
    PlayerA->m_movementInfo.transport.guid = zeppelin->GetGUID();
    PlayerA->m_movementInfo.transport.pos.Relocate(2.0f, 0.0f, 1.0f, 0.0f);

    PlayerA->SetControlled(true, UNIT_STATE_ROOT);

    WorldPacket rootAck(CMSG_FORCE_MOVE_ROOT_ACK, 96);
    rootAck << PlayerA->GetGUID().WriteAsPacked();
    rootAck << uint32(1);
    rootAck << uint32(MOVEMENTFLAG_ONTRANSPORT);
    rootAck << uint16(0);
    rootAck << uint32(1000);
    rootAck << StartPos.GetPositionX() << StartPos.GetPositionY() << StartPos.GetPositionZ()
            << StartPos.GetOrientation();
    rootAck << zeppelin->GetGUID().WriteAsPacked();
    rootAck << float(2.0f) << float(0.0f) << float(1.0f) << float(0.0f);
    rootAck << uint32(0);
    rootAck << int8(-1);
    rootAck << uint32(0); // fallTime
    PlayerA->GetSession()->HandleMoveRootAck(rootAck);
    PlayerA->ClearSentPackets();

    // Transport moved 30 yd in world space, player's local transport offset unchanged -> allowed
    Position const movedTransportPos(40.0f, 20.0f, 30.0f, 0.0f);
    zeppelin->Relocate(movedTransportPos);

    Position const movedWorldPos(42.0f, 20.0f, 31.0f, 2.0f);
    MovementInfo rideMi = MakeMovementInfo(PlayerA->GetGUID(), movedWorldPos, MOVEMENTFLAG_ONTRANSPORT);
    rideMi.transport.guid = zeppelin->GetGUID();
    rideMi.transport.pos.Relocate(2.0f, 0.0f, 1.0f, 2.0f);
    rideMi.transport.time = 0;
    rideMi.transport.seat = -1;

    WorldPacket ridePacket = BuildMovePacket(MSG_MOVE_SET_FACING, PlayerA, rideMi);
    PlayerA->GetSession()->HandleMovementOpcodes(ridePacket);
    ASSERT_EQ(PlayerA->SentPackets().size(), 1u);
    EXPECT_FLOAT_EQ(PlayerA->GetPositionX(), 42.0f);
    EXPECT_FLOAT_EQ(PlayerA->GetPositionY(), 20.0f);
    EXPECT_FLOAT_EQ(PlayerA->GetPositionZ(), 31.0f);
    PlayerA->ClearSentPackets();

    // Spoofed world position with unchanged transport offset stays derived from the transport transform
    MovementInfo spoofWorldMi = rideMi;
    spoofWorldMi.pos.Relocate(200.0f, 200.0f, 30.0f, 2.5f);
    spoofWorldMi.transport.pos.Relocate(2.0f, 0.0f, 1.0f, 2.5f);
    WorldPacket spoofWorldPacket = BuildMovePacket(MSG_MOVE_SET_FACING, PlayerA, spoofWorldMi);
    PlayerA->GetSession()->HandleMovementOpcodes(spoofWorldPacket);
    EXPECT_FLOAT_EQ(PlayerA->GetPositionX(), 42.0f);
    EXPECT_FLOAT_EQ(PlayerA->GetPositionY(), 20.0f);
    PlayerA->ClearSentPackets();

    // Small-step creep across the deck within 0.5 yd tolerance does not drift local offset
    MovementInfo deckCreepMi = rideMi;
    deckCreepMi.transport.pos.Relocate(2.4f, 0.0f, 1.0f, 2.2f);
    WorldPacket deckCreepPacket = BuildMovePacket(MSG_MOVE_SET_FACING, PlayerA, deckCreepMi);
    PlayerA->GetSession()->HandleMovementOpcodes(deckCreepPacket);
    EXPECT_FLOAT_EQ(PlayerA->m_movementInfo.transport.pos.GetPositionX(), 2.0f);
    PlayerA->ClearSentPackets();

    // Walking 10 yd across the deck while rooted -> rejected
    MovementInfo deckWalkMi = rideMi;
    deckWalkMi.transport.pos.Relocate(12.0f, 0.0f, 1.0f, 2.0f);
    WorldPacket deckWalkPacket = BuildMovePacket(MSG_MOVE_HEARTBEAT, PlayerA, deckWalkMi);
    PlayerA->GetSession()->HandleMovementOpcodes(deckWalkPacket);
    EXPECT_TRUE(PlayerA->SentPackets().empty());

    PlayerA->SetControlled(false, UNIT_STATE_ROOT);
}

// cppcheck-suppress syntaxError
TEST_F(MovementValidationTest, RootedSmallStepCreepDoesNotMovePlayer)
{
    PlayerA->SetControlled(true, UNIT_STATE_ROOT);

    WorldPacket rootAck = BuildRootAckPacket(CMSG_FORCE_MOVE_ROOT_ACK, PlayerA->GetGUID(), 1, StartPos,
        MOVEMENTFLAG_ROOT);
    PlayerA->GetSession()->HandleMoveRootAck(rootAck);
    PlayerA->ClearSentPackets();

    // Repeated 0.4 yd facing steps stay clamped to the rooted horizontal position
    for (int i = 1; i <= 5; ++i)
    {
        Position const stepPos(StartPos.GetPositionX() + 0.4f * static_cast<float>(i),
            StartPos.GetPositionY(), StartPos.GetPositionZ(), 1.0f + 0.1f * static_cast<float>(i));
        MovementInfo stepMi = MakeMovementInfo(PlayerA->GetGUID(), stepPos, 0);
        WorldPacket stepPacket = BuildMovePacket(MSG_MOVE_SET_FACING, PlayerA, stepMi);
        PlayerA->GetSession()->HandleMovementOpcodes(stepPacket);
    }

    EXPECT_FLOAT_EQ(PlayerA->GetPositionX(), StartPos.GetPositionX());
    EXPECT_FLOAT_EQ(PlayerA->GetPositionY(), StartPos.GetPositionY());
    // Only the first step (0.4 yd <= 0.5 yd) was accepted; steps 2..5 (> 0.5 yd from locked pos) were dropped
    EXPECT_EQ(PlayerA->SentPackets().size(), 1u);

    // Boarding a nearby transport while rooted derives transport.pos from server position (cannot inject huge offset)
    PlayerA->ClearSentPackets();
    TestTransport* nearZeppelin = SpawnTestTransport(50011, TEST_ZEPPELIN_DISPLAY_ID,
        Position(20.0f, 20.0f, 30.0f, 0.0f));
    MovementInfo boardMi = MakeMovementInfo(PlayerA->GetGUID(), StartPos, MOVEMENTFLAG_ONTRANSPORT);
    boardMi.transport.guid = nearZeppelin->GetGUID();
    boardMi.transport.pos.Relocate(500.0f, 500.0f, 100.0f, 1.0f);
    boardMi.transport.time = 0;
    boardMi.transport.seat = -1;

    WorldPacket boardPacket = BuildMovePacket(MSG_MOVE_SET_FACING, PlayerA, boardMi);
    PlayerA->GetSession()->HandleMovementOpcodes(boardPacket);

    EXPECT_EQ(PlayerA->GetTransport(), nearZeppelin);
    EXPECT_FLOAT_EQ(PlayerA->m_movementInfo.transport.pos.GetPositionX(), -10.0f);
    EXPECT_FLOAT_EQ(PlayerA->m_movementInfo.transport.pos.GetPositionY(), 0.0f);
    EXPECT_FLOAT_EQ(PlayerA->m_movementInfo.transport.pos.GetPositionZ(), 0.0f);

    // Next facing packet stays at StartPos instead of jumping to transport + (500, 500)
    MovementInfo nextMi = boardMi;
    nextMi.transport.pos.Relocate(-10.0f, 0.0f, 0.0f, 2.0f);
    WorldPacket nextPacket = BuildMovePacket(MSG_MOVE_SET_FACING, PlayerA, nextMi);
    PlayerA->GetSession()->HandleMovementOpcodes(nextPacket);
    EXPECT_FLOAT_EQ(PlayerA->GetPositionX(), StartPos.GetPositionX());
    EXPECT_FLOAT_EQ(PlayerA->GetPositionY(), StartPos.GetPositionY());

    PlayerA->SetControlled(false, UNIT_STATE_ROOT);
}

// cppcheck-suppress syntaxError
TEST_F(MovementValidationTest, DelayedMidJumpRootAckStillArmsLandingGrace)
{
    PlayerA->SetControlled(true, UNIT_STATE_ROOT);
    std::this_thread::sleep_for(std::chrono::milliseconds(1100));

    // Delayed matching airborne root ACK (> 1000 ms, > 0.5 yd ahead) is still accepted and arms landing grace
    Position const midAirPos(13.0f, 20.0f, 32.0f, 1.0f);
    WorldPacket rootAck(CMSG_FORCE_MOVE_ROOT_ACK, 96);
    rootAck << PlayerA->GetGUID().WriteAsPacked();
    rootAck << uint32(1);
    rootAck << uint32(MOVEMENTFLAG_FALLING | MOVEMENTFLAG_PENDING_ROOT);
    rootAck << uint16(0);
    rootAck << uint32(2100);
    rootAck << midAirPos.GetPositionX() << midAirPos.GetPositionY() << midAirPos.GetPositionZ()
            << midAirPos.GetOrientation();
    rootAck << uint32(200); // fallTime
    rootAck << float(-7.0f) << float(0.0f) << float(1.0f) << float(7.0f); // jump data
    PlayerA->GetSession()->HandleMoveRootAck(rootAck);

    EXPECT_FLOAT_EQ(PlayerA->GetPositionX(), midAirPos.GetPositionX());
    ASSERT_EQ(PlayerA->SentPackets().size(), 1u);
    EXPECT_EQ(PlayerA->SentPackets()[0].GetOpcode(), MSG_MOVE_ROOT);
    PlayerA->ClearSentPackets();

    // Landing 4 yd further ahead is accepted and activates enforcement
    Position const landPos(17.0f, 20.0f, 30.0f, 1.0f);
    MovementInfo landMi = MakeMovementInfo(PlayerA->GetGUID(), landPos, 0);
    WorldPacket landPacket = BuildMovePacket(MSG_MOVE_FALL_LAND, PlayerA, landMi);
    PlayerA->GetSession()->HandleMovementOpcodes(landPacket);

    EXPECT_FLOAT_EQ(PlayerA->GetPositionX(), landPos.GetPositionX());
    ASSERT_EQ(PlayerA->SentPackets().size(), 1u);
    PlayerA->ClearSentPackets();

    // Walking after landing is rejected
    MovementInfo walkMi = MakeMovementInfo(PlayerA->GetGUID(), NearbyPos, 0);
    WorldPacket walkPacket = BuildMovePacket(MSG_MOVE_HEARTBEAT, PlayerA, walkMi);
    PlayerA->GetSession()->HandleMovementOpcodes(walkPacket);

    EXPECT_FLOAT_EQ(PlayerA->GetPositionX(), landPos.GetPositionX());
    EXPECT_TRUE(PlayerA->SentPackets().empty());

    PlayerA->SetControlled(false, UNIT_STATE_ROOT);
}

// cppcheck-suppress syntaxError
TEST_F(MovementValidationTest, RootedMidJumpAllowsLandingAndEnforcesAfterward)
{
    PlayerA->SetControlled(true, UNIT_STATE_ROOT);

    // Mid-jump root ack carries FALLING | PENDING_ROOT
    WorldPacket rootAck(CMSG_FORCE_MOVE_ROOT_ACK, 96);
    rootAck << PlayerA->GetGUID().WriteAsPacked();
    rootAck << uint32(1);
    rootAck << uint32(MOVEMENTFLAG_FALLING | MOVEMENTFLAG_PENDING_ROOT);
    rootAck << uint16(0);
    rootAck << uint32(1000);
    rootAck << StartPos.GetPositionX() << StartPos.GetPositionY() << StartPos.GetPositionZ()
            << StartPos.GetOrientation();
    rootAck << uint32(100); // fallTime
    rootAck << float(-7.0f) << float(0.0f) << float(1.0f) << float(7.0f); // jump data
    PlayerA->GetSession()->HandleMoveRootAck(rootAck);
    PlayerA->ClearSentPackets();

    // Landing 5 yd horizontally ahead is accepted and activates enforcement
    Position const landPos(15.0f, 20.0f, 30.0f, 1.0f);
    MovementInfo landMi = MakeMovementInfo(PlayerA->GetGUID(), landPos, 0);
    WorldPacket landPacket = BuildMovePacket(MSG_MOVE_FALL_LAND, PlayerA, landMi);
    PlayerA->GetSession()->HandleMovementOpcodes(landPacket);
    EXPECT_FLOAT_EQ(PlayerA->GetPositionX(), landPos.GetPositionX());
    ASSERT_EQ(PlayerA->SentPackets().size(), 1u);
    PlayerA->ClearSentPackets();

    // Subsequent horizontal movement while still rooted is rejected
    MovementInfo walkMi = MakeMovementInfo(PlayerA->GetGUID(), NearbyPos, 0);
    WorldPacket walkPacket = BuildMovePacket(MSG_MOVE_HEARTBEAT, PlayerA, walkMi);
    PlayerA->GetSession()->HandleMovementOpcodes(walkPacket);
    EXPECT_FLOAT_EQ(PlayerA->GetPositionX(), landPos.GetPositionX());
    EXPECT_TRUE(PlayerA->SentPackets().empty());

    PlayerA->SetControlled(false, UNIT_STATE_ROOT);
}

// cppcheck-suppress syntaxError
TEST_F(MovementValidationTest, KnockbackWhileRootedAllowsArcAndReenforcesOnLand)
{
    PlayerA->SetControlled(true, UNIT_STATE_ROOT);
    WorldPacket rootAck = BuildRootAckPacket(CMSG_FORCE_MOVE_ROOT_ACK, PlayerA->GetGUID(), 1, StartPos,
        MOVEMENTFLAG_ROOT);
    PlayerA->GetSession()->HandleMoveRootAck(rootAck);
    PlayerA->ClearSentPackets();

    // Server sends knockback while rooted
    PlayerA->KnockbackFrom(StartPos.GetPositionX() - 5.0f, StartPos.GetPositionY(), 15.0f, 10.0f);

    // Client sends CMSG_MOVE_KNOCK_BACK_ACK with FORWARD | FALLING | PENDING_ROOT
    WorldPacket kbAck(CMSG_MOVE_KNOCK_BACK_ACK, 96);
    kbAck << PlayerA->GetGUID().WriteAsPacked();
    kbAck << uint32(PlayerA->GetSession()->GetOrderCounter() - 1);
    kbAck << uint32(MOVEMENTFLAG_FORWARD | MOVEMENTFLAG_FALLING | MOVEMENTFLAG_PENDING_ROOT);
    kbAck << uint16(0);
    kbAck << uint32(1000);
    kbAck << StartPos.GetPositionX() << StartPos.GetPositionY() << StartPos.GetPositionZ()
          << StartPos.GetOrientation();
    kbAck << uint32(0); // fallTime
    kbAck << float(-10.0f) << float(0.0f) << float(1.0f) << float(15.0f);
    PlayerA->GetSession()->HandleMoveKnockBackAck(kbAck);
    ASSERT_EQ(PlayerA->SentPackets().size(), 1u);
    EXPECT_EQ(PlayerA->SentPackets()[0].GetOpcode(), MSG_MOVE_KNOCK_BACK);
    PlayerA->ClearSentPackets();

    // Landing at knockback destination is accepted and re-enforces root
    Position const kbLandPos(25.0f, 20.0f, 30.0f, 1.0f);
    MovementInfo landMi = MakeMovementInfo(PlayerA->GetGUID(), kbLandPos, 0);
    WorldPacket landPacket = BuildMovePacket(MSG_MOVE_FALL_LAND, PlayerA, landMi);
    PlayerA->GetSession()->HandleMovementOpcodes(landPacket);
    EXPECT_FLOAT_EQ(PlayerA->GetPositionX(), kbLandPos.GetPositionX());
    PlayerA->ClearSentPackets();

    // Walking further after landing while still rooted is rejected
    Position const walkPos(35.0f, 20.0f, 30.0f, 1.0f);
    MovementInfo walkMi = MakeMovementInfo(PlayerA->GetGUID(), walkPos, 0);
    WorldPacket walkPacket = BuildMovePacket(MSG_MOVE_HEARTBEAT, PlayerA, walkMi);
    PlayerA->GetSession()->HandleMovementOpcodes(walkPacket);
    EXPECT_FLOAT_EQ(PlayerA->GetPositionX(), kbLandPos.GetPositionX());
    EXPECT_TRUE(PlayerA->SentPackets().empty());

    PlayerA->SetControlled(false, UNIT_STATE_ROOT);
}

// cppcheck-suppress syntaxError
TEST_F(MovementValidationTest, RejectsUnsolicitedRootAckForUnrootedPlayer)
{
    WorldPacket unsolicited = BuildRootAckPacket(CMSG_FORCE_MOVE_ROOT_ACK, PlayerA->GetGUID(), 1, NearbyPos);
    PlayerA->GetSession()->HandleMoveRootAck(unsolicited);

    EXPECT_FLOAT_EQ(PlayerA->GetPositionX(), StartPos.GetPositionX());
    EXPECT_TRUE(PlayerA->SentPackets().empty());
}

// cppcheck-suppress syntaxError
TEST_F(MovementValidationTest, StaleRootCounterAndPreRootFallLandDoNotBlockLatestRootAck)
{
    // Rapid root -> unroot -> root: stale counter from first root must be ignored
    PlayerA->SetControlled(true, UNIT_STATE_ROOT);
    uint32 const firstRootCounter = PlayerA->GetSession()->GetOrderCounter() - 1;
    PlayerA->SetControlled(false, UNIT_STATE_ROOT);
    PlayerA->SetControlled(true, UNIT_STATE_ROOT);
    uint32 const latestRootCounter = PlayerA->GetSession()->GetOrderCounter() - 1;

    // Pre-root in-flight MSG_MOVE_FALL_LAND must not prematurely arm enforcement
    MovementInfo inFlightLandMi = MakeMovementInfo(PlayerA->GetGUID(), StartPos, 0);
    WorldPacket inFlightLand = BuildMovePacket(MSG_MOVE_FALL_LAND, PlayerA, inFlightLandMi);
    PlayerA->GetSession()->HandleMovementOpcodes(inFlightLand);
    PlayerA->ClearSentPackets();

    // Stale counter ack is ignored
    WorldPacket staleAck = BuildRootAckPacket(CMSG_FORCE_MOVE_ROOT_ACK, PlayerA->GetGUID(), firstRootCounter,
        StartPos, MOVEMENTFLAG_ROOT);
    PlayerA->GetSession()->HandleMoveRootAck(staleAck);
    EXPECT_TRUE(PlayerA->SentPackets().empty());

    // Latest counter ack at stopping position (>0.5 yd ahead) is accepted and enforces root
    Position const stopPos(13.0f, 20.0f, 30.0f, 1.0f);
    WorldPacket latestAck = BuildRootAckPacket(CMSG_FORCE_MOVE_ROOT_ACK, PlayerA->GetGUID(), latestRootCounter,
        stopPos, MOVEMENTFLAG_ROOT);
    PlayerA->GetSession()->HandleMoveRootAck(latestAck);
    EXPECT_FLOAT_EQ(PlayerA->GetPositionX(), stopPos.GetPositionX());
    ASSERT_EQ(PlayerA->SentPackets().size(), 1u);
    EXPECT_EQ(PlayerA->SentPackets()[0].GetOpcode(), MSG_MOVE_ROOT);
    PlayerA->ClearSentPackets();

    // Subsequent movement is rejected
    MovementInfo walkMi = MakeMovementInfo(PlayerA->GetGUID(), NearbyPos, 0);
    WorldPacket walkPacket = BuildMovePacket(MSG_MOVE_HEARTBEAT, PlayerA, walkMi);
    PlayerA->GetSession()->HandleMovementOpcodes(walkPacket);
    EXPECT_FLOAT_EQ(PlayerA->GetPositionX(), stopPos.GetPositionX());
    EXPECT_TRUE(PlayerA->SentPackets().empty());

    PlayerA->SetControlled(false, UNIT_STATE_ROOT);
}

// Move-flag-change ack mover GUID check and ordering

// cppcheck-suppress syntaxError
TEST_F(MovementValidationTest, RejectsMoveFlagChangeAckForOtherGuid)
{
    PlayerA->m_movementInfo.flags = MOVEMENTFLAG_WALKING;

    WorldPacket spoofed = BuildFlagChangeAckPacket(CMSG_MOVE_HOVER_ACK, PlayerB->GetGUID(), 5, NearbyPos,
        MOVEMENTFLAG_HOVER, 1);
    PlayerA->GetSession()->HandleMoveFlagChangeOpcode(spoofed);

    EXPECT_TRUE(PlayerA->SentPackets().empty());
    EXPECT_FLOAT_EQ(PlayerA->GetPositionX(), StartPos.GetPositionX());
    EXPECT_EQ(PlayerA->m_movementInfo.flags, MOVEMENTFLAG_WALKING);
}

// cppcheck-suppress syntaxError
TEST_F(MovementValidationTest, MoveFlagChangeAckDoesNotMutateFlagsOnStaleCounter)
{
    PlayerA->GetSession()->IncrementOrderCounter();
    PlayerA->GetMovementMgr().SetMapChangeOrderCounter();
    PlayerA->m_movementInfo.flags = MOVEMENTFLAG_WALKING;

    WorldPacket stale = BuildFlagChangeAckPacket(CMSG_MOVE_WATER_WALK_ACK, PlayerA->GetGUID(), 0, NearbyPos, 0, 0);
    PlayerA->GetSession()->HandleMoveFlagChangeOpcode(stale);

    EXPECT_TRUE(PlayerA->SentPackets().empty());
    EXPECT_FLOAT_EQ(PlayerA->GetPositionX(), StartPos.GetPositionX());
    EXPECT_EQ(PlayerA->m_movementInfo.flags, MOVEMENTFLAG_WALKING);
}

// cppcheck-suppress syntaxError
TEST_F(MovementValidationTest, AcceptsMoveFlagChangeAckForOwnMover)
{
    WorldPacket valid = BuildFlagChangeAckPacket(CMSG_MOVE_WATER_WALK_ACK, PlayerA->GetGUID(), 1, NearbyPos, 0, 1);
    PlayerA->GetSession()->HandleMoveFlagChangeOpcode(valid);

    EXPECT_FLOAT_EQ(PlayerA->GetPositionX(), NearbyPos.GetPositionX());
    ASSERT_EQ(PlayerA->SentPackets().size(), 1u);
    EXPECT_EQ(PlayerA->SentPackets()[0].GetOpcode(), MSG_MOVE_WATER_WALK);

    WorldPacket relayed = PlayerA->SentPackets()[0];
    ObjectGuid relayedGuid;
    relayed >> relayedGuid.ReadAsPacked();
    EXPECT_EQ(relayedGuid, PlayerA->GetGUID());
}

// Fall damage from the server-observed fall

// cppcheck-suppress syntaxError
TEST_F(MovementValidationTest, FallLandWithZeroFallTimeUsesServerFallTime)
{
    SendFallStatus(MSG_MOVE_HEARTBEAT, PlayerA, 60.0f, 0, 0);
    std::this_thread::sleep_for(std::chrono::milliseconds(1200));

    SendFallStatus(MSG_MOVE_FALL_LAND, PlayerA, 30.0f, 0, 0);

    // 1.2 s of falling bounds the 30 yard drop at about 21 yards: some damage, less than the full drop deals
    uint32 const damage = TEST_MAX_HEALTH - PlayerA->GetHealth();
    EXPECT_GT(damage, 1000u);
    EXPECT_LT(damage, 2974u);
}

// cppcheck-suppress syntaxError
TEST_F(MovementValidationTest, FallingStatusesWithZeroFallTimeKeepFallStart)
{
    SendFallStatus(MSG_MOVE_HEARTBEAT, PlayerA, 60.0f, 0, 0);
    SendFallStatus(MSG_MOVE_JUMP, PlayerA, 60.0f, MOVEMENTFLAG_FALLING, 0);
    SendFallStatus(MSG_MOVE_HEARTBEAT, PlayerA, 50.0f, MOVEMENTFLAG_FALLING, 0);
    SendFallStatus(MSG_MOVE_HEARTBEAT, PlayerA, 40.0f, MOVEMENTFLAG_FALLING, 0);

    SendFallStatus(MSG_MOVE_FALL_LAND, PlayerA, 30.0f, 0, 2100);

    // The fall started at 60: 30 yards, (0.018 * 30 - 0.2426) of max health
    EXPECT_NEAR(double(TEST_MAX_HEALTH - PlayerA->GetHealth()), 2974.0, 2.0);
}

// cppcheck-suppress syntaxError
TEST_F(MovementValidationTest, FallEndedWithoutFallLandDealsDamage)
{
    SendFallStatus(MSG_MOVE_HEARTBEAT, PlayerA, 60.0f, 0, 0);
    std::this_thread::sleep_for(std::chrono::milliseconds(1200));
    SendFallStatus(MSG_MOVE_HEARTBEAT, PlayerA, 45.0f, MOVEMENTFLAG_FALLING, 1000);

    SendFallStatus(MSG_MOVE_STOP, PlayerA, 30.0f, 0, 0);

    uint32 const damage = TEST_MAX_HEALTH - PlayerA->GetHealth();
    EXPECT_GT(damage, 1000u);
    EXPECT_LT(damage, 2974u);
}

// cppcheck-suppress syntaxError
TEST_F(MovementValidationTest, FallEndedWithoutFallLandEndsRootLandingGrace)
{
    PlayerA->SetControlled(true, UNIT_STATE_ROOT);

    // Mid-jump root ack carries FALLING | PENDING_ROOT
    WorldPacket rootAck(CMSG_FORCE_MOVE_ROOT_ACK, 96);
    rootAck << PlayerA->GetGUID().WriteAsPacked();
    rootAck << uint32(PlayerA->GetSession()->GetOrderCounter() - 1);
    rootAck << uint32(MOVEMENTFLAG_FALLING | MOVEMENTFLAG_PENDING_ROOT);
    rootAck << uint16(0);
    rootAck << uint32(1000);
    rootAck << StartPos.GetPositionX() << StartPos.GetPositionY() << StartPos.GetPositionZ()
            << StartPos.GetOrientation();
    rootAck << uint32(100); // fallTime
    rootAck << float(-7.0f) << float(0.0f) << float(1.0f) << float(7.0f); // jump data
    PlayerA->GetSession()->HandleMoveRootAck(rootAck);

    // The fall ends with a stop, not MSG_MOVE_FALL_LAND: the landing still ends the grace
    Position const landPos(15.0f, 20.0f, 30.0f, 1.0f);
    MovementInfo stopMi = MakeMovementInfo(PlayerA->GetGUID(), landPos, 0);
    WorldPacket stopPacket = BuildMovePacket(MSG_MOVE_STOP, PlayerA, stopMi);
    PlayerA->GetSession()->HandleMovementOpcodes(stopPacket);
    ASSERT_FLOAT_EQ(PlayerA->GetPositionX(), landPos.GetPositionX());

    MovementInfo walkMi = MakeMovementInfo(PlayerA->GetGUID(), NearbyPos, 0);
    WorldPacket walkPacket = BuildMovePacket(MSG_MOVE_HEARTBEAT, PlayerA, walkMi);
    PlayerA->GetSession()->HandleMovementOpcodes(walkPacket);
    EXPECT_FLOAT_EQ(PlayerA->GetPositionX(), landPos.GetPositionX());

    PlayerA->SetControlled(false, UNIT_STATE_ROOT);
}

// Near teleport acks

// cppcheck-suppress syntaxError
TEST_F(MovementValidationTest, AckMovementIgnoredWhileNearTeleportPending)
{
    ASSERT_TRUE(PlayerA->GetMovementMgr().TeleportTo(0, NearbyPos.GetPositionX(), NearbyPos.GetPositionY(), NearbyPos.GetPositionZ(),
        NearbyPos.GetOrientation()));
    ASSERT_TRUE(PlayerA->GetMovementMgr().IsBeingTeleportedNear());
    PlayerA->ClearSentPackets();

    Position const sidePos(10.0f, 50.0f, 30.0f, 1.0f);
    PlayerA->m_forced_speed_changes[MOVE_RUN] = 1;
    WorldPacket speedAck = BuildRootAckPacket(CMSG_FORCE_RUN_SPEED_CHANGE_ACK, PlayerA->GetGUID(),
        PlayerA->GetSession()->GetOrderCounter(), sidePos);
    speedAck << PlayerA->GetSpeed(MOVE_RUN);
    PlayerA->GetSession()->HandleForceSpeedChangeAck(speedAck);

    EXPECT_FLOAT_EQ(PlayerA->GetPositionY(), StartPos.GetPositionY());
    EXPECT_EQ(PlayerA->m_forced_speed_changes[MOVE_RUN], 0);
    PlayerA->ClearSentPackets();

    PlayerA->KnockbackFrom(StartPos.GetPositionX() - 5.0f, StartPos.GetPositionY(), 15.0f, 10.0f);
    WorldPacket knockBackAck = BuildKnockBackAckPacket(PlayerA->GetGUID(), PlayerA->GetSession()->GetOrderCounter() - 1,
        sidePos);
    PlayerA->GetSession()->HandleMoveKnockBackAck(knockBackAck);

    EXPECT_FLOAT_EQ(PlayerA->GetPositionY(), StartPos.GetPositionY());
    EXPECT_TRUE(PlayerA->SentPackets().empty());
    EXPECT_TRUE(PlayerA->GetMovementMgr().IsBeingTeleportedNear());
}

// cppcheck-suppress syntaxError
TEST_F(MovementValidationTest, SpeedAndCollisionAcksRelayedAtDestinationWhileTeleportPending)
{
    ASSERT_TRUE(PlayerA->GetMovementMgr().TeleportTo(0, NearbyPos.GetPositionX(), NearbyPos.GetPositionY(), NearbyPos.GetPositionZ(),
        NearbyPos.GetOrientation()));
    PlayerA->ClearSentPackets();

    Position const sidePos(10.0f, 50.0f, 30.0f, 1.0f);

    // Without a pending speed change there is nothing to relay
    WorldPacket unrequestedAck = BuildRootAckPacket(CMSG_FORCE_RUN_SPEED_CHANGE_ACK, PlayerA->GetGUID(),
        PlayerA->GetSession()->GetOrderCounter(), sidePos);
    unrequestedAck << float(50.0f);
    PlayerA->GetSession()->HandleForceSpeedChangeAck(unrequestedAck);
    EXPECT_TRUE(PlayerA->SentPackets().empty());
    PlayerA->ClearSentPackets();

    // The client echoes another value than the server sent: nearby players get the server's speed
    PlayerA->m_forced_speed_changes[MOVE_RUN] = 1;
    WorldPacket speedAck = BuildRootAckPacket(CMSG_FORCE_RUN_SPEED_CHANGE_ACK, PlayerA->GetGUID(),
        PlayerA->GetSession()->GetOrderCounter(), sidePos);
    speedAck << float(50.0f);
    PlayerA->GetSession()->HandleForceSpeedChangeAck(speedAck);

    ASSERT_EQ(PlayerA->SentPackets().size(), 1u);
    EXPECT_EQ(PlayerA->SentPackets()[0].GetOpcode(), MSG_MOVE_SET_RUN_SPEED);
    float speed = 0.0f;
    MovementInfo speedRelay = ReadRelay(PlayerA->SentPackets()[0], &speed);
    EXPECT_FLOAT_EQ(speedRelay.pos.GetPositionX(), NearbyPos.GetPositionX());
    EXPECT_FLOAT_EQ(speedRelay.pos.GetPositionY(), NearbyPos.GetPositionY());
    EXPECT_FLOAT_EQ(speed, PlayerA->GetSpeed(MOVE_RUN));
    PlayerA->ClearSentPackets();

    WorldPacket heightAck = BuildRootAckPacket(CMSG_MOVE_SET_COLLISION_HGT_ACK, PlayerA->GetGUID(),
        PlayerA->GetSession()->GetOrderCounter(), sidePos);
    heightAck << float(2.88f);
    PlayerA->GetSession()->HandleForceSpeedChangeAck(heightAck);

    ASSERT_EQ(PlayerA->SentPackets().size(), 1u);
    EXPECT_EQ(PlayerA->SentPackets()[0].GetOpcode(), MSG_MOVE_SET_COLLISION_HGT);
    float height = 0.0f;
    MovementInfo heightRelay = ReadRelay(PlayerA->SentPackets()[0], &height);
    EXPECT_FLOAT_EQ(heightRelay.pos.GetPositionX(), NearbyPos.GetPositionX());
    EXPECT_FLOAT_EQ(height, PlayerA->GetCollisionHeight());
    EXPECT_FLOAT_EQ(PlayerA->GetPositionY(), StartPos.GetPositionY());
}

// cppcheck-suppress syntaxError
TEST_F(MovementValidationTest, AckRelayedDuringTeleportKeepsServerFlagsAndTransport)
{
    TestTransport* ship = SpawnTestTransport(50010, TEST_ZEPPELIN_DISPLAY_ID, StartPos);
    MovementInfo board = MakeMovementInfo(PlayerA->GetGUID(), StartPos, MOVEMENTFLAG_ONTRANSPORT);
    board.transport.guid = ship->GetGUID();
    board.transport.pos.Relocate(0.0f, 0.0f, 0.0f, 0.0f);
    board.transport.time = 0;
    board.transport.seat = -1;
    WorldPacket boardPacket = BuildMovePacket(MSG_MOVE_HEARTBEAT, PlayerA, board);
    PlayerA->GetSession()->HandleMovementOpcodes(boardPacket);
    ASSERT_EQ(PlayerA->GetTransport(), ship);

    // A short teleport on the ship (e.g. Blink) keeps the transport
    ApplyMovementFlagAuras(PlayerA);
    ASSERT_TRUE(PlayerA->GetMovementMgr().TeleportTo(0, NearbyPos.GetPositionX(), NearbyPos.GetPositionY(), NearbyPos.GetPositionZ(),
        NearbyPos.GetOrientation(), TELE_TO_NOT_LEAVE_TRANSPORT));
    ASSERT_TRUE(PlayerA->GetMovementMgr().IsBeingTeleportedNear());
    PlayerA->ClearSentPackets();

    // The ack still carries the client's state from before the teleport: swimming and turning
    WorldPacket walkAck(CMSG_MOVE_WATER_WALK_ACK, 64);
    walkAck << PlayerA->GetGUID().WriteAsPacked();
    walkAck << PlayerA->GetSession()->GetOrderCounter();
    walkAck << uint32(MOVEMENTFLAG_WATERWALKING | MOVEMENTFLAG_SWIMMING | MOVEMENTFLAG_LEFT);
    walkAck << uint16(0);
    walkAck << uint32(1000);
    walkAck << StartPos.GetPositionX() << StartPos.GetPositionY() << StartPos.GetPositionZ()
            << StartPos.GetOrientation();
    walkAck << float(0.0f); // pitch, sent while swimming
    walkAck << uint32(0);   // fallTime
    walkAck << uint32(1);   // applied
    PlayerA->GetSession()->HandleMoveFlagChangeOpcode(walkAck);

    ASSERT_EQ(PlayerA->SentPackets().size(), 1u);
    MovementInfo relay = ReadRelay(PlayerA->SentPackets()[0]);
    EXPECT_TRUE(relay.HasMovementFlag(MOVEMENTFLAG_WATERWALKING));
    EXPECT_FALSE(relay.HasMovementFlag(MOVEMENTFLAG_SWIMMING | MOVEMENTFLAG_LEFT));
    EXPECT_TRUE(relay.HasMovementFlag(MOVEMENTFLAG_ONTRANSPORT));
    EXPECT_EQ(relay.transport.guid, ship->GetGUID());
}

// cppcheck-suppress syntaxError
TEST_F(MovementValidationTest, AckRelayedDuringTeleportIgnoresClientWrittenFlagsAndTransport)
{
    ApplyMovementFlagAuras(PlayerA);
    ASSERT_TRUE(PlayerA->GetMovementMgr().TeleportTo(0, NearbyPos.GetPositionX(), NearbyPos.GetPositionY(), NearbyPos.GetPositionZ(),
        NearbyPos.GetOrientation()));

    // CMSG_MOVE_NOT_ACTIVE_MOVER for the player itself stores the client's flags and transport as they come
    MovementInfo notActive = MakeMovementInfo(PlayerA->GetGUID(), StartPos,
        MOVEMENTFLAG_FORWARD | MOVEMENTFLAG_SWIMMING | MOVEMENTFLAG_LEFT | MOVEMENTFLAG_ONTRANSPORT);
    notActive.transport.guid = ObjectGuid::Create<HighGuid::Mo_Transport>(50099);
    notActive.transport.pos.Relocate(1.0f, 2.0f, 3.0f, 0.0f);
    notActive.transport.time = 0;
    notActive.transport.seat = -1;
    WorldPacket notActivePacket = BuildMovePacket(CMSG_MOVE_NOT_ACTIVE_MOVER, PlayerA, notActive);
    PlayerA->GetSession()->HandleMoveNotActiveMover(notActivePacket);
    PlayerA->ClearSentPackets();

    Position const sidePos(10.0f, 50.0f, 30.0f, 1.0f);
    WorldPacket walkAck = BuildFlagChangeAckPacket(CMSG_MOVE_WATER_WALK_ACK, PlayerA->GetGUID(),
        PlayerA->GetSession()->GetOrderCounter(), sidePos, MOVEMENTFLAG_WATERWALKING, 1);
    PlayerA->GetSession()->HandleMoveFlagChangeOpcode(walkAck);

    ASSERT_EQ(PlayerA->SentPackets().size(), 1u);
    MovementInfo relay = ReadRelay(PlayerA->SentPackets()[0]);
    EXPECT_FLOAT_EQ(relay.pos.GetPositionY(), NearbyPos.GetPositionY());
    EXPECT_TRUE(relay.HasMovementFlag(MOVEMENTFLAG_WATERWALKING));
    EXPECT_FALSE(relay.HasMovementFlag(MOVEMENTFLAG_FORWARD | MOVEMENTFLAG_SWIMMING | MOVEMENTFLAG_LEFT |
        MOVEMENTFLAG_ONTRANSPORT));
    EXPECT_TRUE(relay.transport.guid.IsEmpty());
}

// cppcheck-suppress syntaxError
TEST_F(MovementValidationTest, AckRelayedDuringTeleportSkipsTheControllerOfAControlledPlayer)
{
    // PlayerB controls PlayerA (mind control): B's client sends A's acks, A's own client gets the relay
    PlayerA->SetGuidValue(UNIT_FIELD_CHARMEDBY, PlayerB->GetGUID());
    PlayerA->AddUnitState(UNIT_STATE_CHARMED);
    PlayerB->SetMover(PlayerA);
    ApplyMovementFlagAuras(PlayerA);
    ASSERT_TRUE(PlayerA->GetMovementMgr().TeleportTo(0, NearbyPos.GetPositionX(), NearbyPos.GetPositionY(), NearbyPos.GetPositionZ(),
        NearbyPos.GetOrientation()));
    PlayerA->ClearSentPackets();

    Position const sidePos(10.0f, 50.0f, 30.0f, 1.0f);
    WorldPacket walkAck = BuildFlagChangeAckPacket(CMSG_MOVE_WATER_WALK_ACK, PlayerA->GetGUID(),
        PlayerB->GetSession()->GetOrderCounter(), sidePos, MOVEMENTFLAG_WATERWALKING, 1);
    PlayerB->GetSession()->HandleMoveFlagChangeOpcode(walkAck);

    ASSERT_EQ(PlayerA->SentPackets().size(), 1u);
    EXPECT_FLOAT_EQ(ReadRelay(PlayerA->SentPackets()[0]).pos.GetPositionY(), NearbyPos.GetPositionY());
    EXPECT_EQ(PlayerA->SkippedReceivers()[0], PlayerB);

    PlayerA->ClearUnitState(UNIT_STATE_CHARMED);
    PlayerA->SetGuidValue(UNIT_FIELD_CHARMEDBY, ObjectGuid::Empty);
}

// cppcheck-suppress syntaxError
TEST_F(MovementValidationTest, FlagAndRootAcksRelayedAtServerPositionWhileTeleportAckOverdue)
{
    ApplyMovementFlagAuras(PlayerA);
    PlayerA->SetControlled(true, UNIT_STATE_ROOT);
    uint32 const rootCounter = PlayerA->GetSession()->GetOrderCounter() - 1;
    ASSERT_TRUE(PlayerA->GetMovementMgr().TeleportTo(0, NearbyPos.GetPositionX(), NearbyPos.GetPositionY(), NearbyPos.GetPositionZ(),
        NearbyPos.GetOrientation()));
    PlayerA->GetMovementMgr().SetSemaphoreTeleportNear(PlayerA->GetMovementMgr().GetSemaphoreTeleportNear() - PlayerMovementMgr::NEAR_TELEPORT_ACK_TIMEOUT);
    PlayerA->GetMovementMgr().UpdateNearTeleportTimeout();
    ASSERT_TRUE(PlayerA->GetMovementMgr().IsNearTeleportAckOverdue());
    PlayerA->ClearSentPackets();

    Position const sidePos(10.0f, 50.0f, 30.0f, 1.0f);
    WorldPacket walkAck = BuildFlagChangeAckPacket(CMSG_MOVE_WATER_WALK_ACK, PlayerA->GetGUID(),
        PlayerA->GetSession()->GetOrderCounter(), sidePos, MOVEMENTFLAG_WATERWALKING, 1);
    PlayerA->GetSession()->HandleMoveFlagChangeOpcode(walkAck);

    ASSERT_EQ(PlayerA->SentPackets().size(), 1u);
    EXPECT_EQ(PlayerA->SentPackets()[0].GetOpcode(), MSG_MOVE_WATER_WALK);
    MovementInfo walkRelay = ReadRelay(PlayerA->SentPackets()[0]);
    EXPECT_TRUE(walkRelay.HasMovementFlag(MOVEMENTFLAG_WATERWALKING));
    EXPECT_FLOAT_EQ(walkRelay.pos.GetPositionY(), NearbyPos.GetPositionY());
    PlayerA->ClearSentPackets();

    WorldPacket rootAck = BuildRootAckPacket(CMSG_FORCE_MOVE_ROOT_ACK, PlayerA->GetGUID(), rootCounter, sidePos,
        MOVEMENTFLAG_ROOT);
    PlayerA->GetSession()->HandleMoveRootAck(rootAck);

    ASSERT_EQ(PlayerA->SentPackets().size(), 1u);
    EXPECT_EQ(PlayerA->SentPackets()[0].GetOpcode(), MSG_MOVE_ROOT);
    EXPECT_FLOAT_EQ(ReadRelay(PlayerA->SentPackets()[0]).pos.GetPositionY(), NearbyPos.GetPositionY());
    EXPECT_FLOAT_EQ(PlayerA->GetPositionY(), NearbyPos.GetPositionY());

    PlayerA->SetControlled(false, UNIT_STATE_ROOT);
}

// cppcheck-suppress syntaxError
TEST_F(MovementValidationTest, NearTeleportFinishesOnlyOnItsOwnAck)
{
    Position const secondPos(20.0f, 30.0f, 30.0f, 1.0f);
    ASSERT_TRUE(PlayerA->GetMovementMgr().TeleportTo(0, NearbyPos.GetPositionX(), NearbyPos.GetPositionY(), NearbyPos.GetPositionZ(),
        NearbyPos.GetOrientation()));
    uint32 const firstCounter = PlayerA->GetSession()->GetOrderCounter() - 1;
    ASSERT_TRUE(PlayerA->GetMovementMgr().TeleportTo(0, secondPos.GetPositionX(), secondPos.GetPositionY(), secondPos.GetPositionZ(),
        secondPos.GetOrientation()));
    uint32 const secondCounter = PlayerA->GetSession()->GetOrderCounter() - 1;

    WorldPacket firstAck = BuildTeleportAckPacket(PlayerA->GetGUID(), firstCounter);
    PlayerA->GetSession()->HandleMoveTeleportAck(firstAck);
    EXPECT_TRUE(PlayerA->GetMovementMgr().IsBeingTeleportedNear());

    WorldPacket secondAck = BuildTeleportAckPacket(PlayerA->GetGUID(), secondCounter);
    PlayerA->GetSession()->HandleMoveTeleportAck(secondAck);
    EXPECT_FALSE(PlayerA->GetMovementMgr().IsBeingTeleportedNear());
    EXPECT_FLOAT_EQ(PlayerA->GetPositionY(), secondPos.GetPositionY());
}

// cppcheck-suppress syntaxError
TEST_F(MovementValidationTest, UnackedNearTeleportFinishesAfterTimeout)
{
    ASSERT_TRUE(PlayerA->GetMovementMgr().TeleportTo(0, NearbyPos.GetPositionX(), NearbyPos.GetPositionY(), NearbyPos.GetPositionZ(),
        NearbyPos.GetOrientation()));

    PlayerA->GetMovementMgr().UpdateNearTeleportTimeout();
    EXPECT_TRUE(PlayerA->GetMovementMgr().IsBeingTeleportedNear());
    EXPECT_FLOAT_EQ(PlayerA->GetPositionX(), StartPos.GetPositionX());

    uint32 const teleportCounter = PlayerA->GetMovementMgr().GetNearTeleportAckCounter();
    PlayerA->GetMovementMgr().SetSemaphoreTeleportNear(PlayerA->GetMovementMgr().GetSemaphoreTeleportNear() - PlayerMovementMgr::NEAR_TELEPORT_ACK_TIMEOUT);
    PlayerA->GetMovementMgr().UpdateNearTeleportTimeout();
    EXPECT_FALSE(PlayerA->GetMovementMgr().IsBeingTeleportedNear());
    EXPECT_FLOAT_EQ(PlayerA->GetPositionX(), NearbyPos.GetPositionX());

    // A position the client sent before it applied the teleport does not move the player back
    MovementInfo stale = MakeMovementInfo(PlayerA->GetGUID(), StartPos);
    WorldPacket stalePacket = BuildMovePacket(MSG_MOVE_HEARTBEAT, PlayerA, stale);
    PlayerA->GetSession()->HandleMovementOpcodes(stalePacket);
    EXPECT_FLOAT_EQ(PlayerA->GetPositionX(), NearbyPos.GetPositionX());

    // Once the client acks the teleport, its movement counts again
    WorldPacket ack = BuildTeleportAckPacket(PlayerA->GetGUID(), teleportCounter);
    PlayerA->GetSession()->HandleMoveTeleportAck(ack);
    Position const nextPos(22.0f, 20.0f, 30.0f, 1.0f);
    MovementInfo next = MakeMovementInfo(PlayerA->GetGUID(), nextPos);
    WorldPacket nextPacket = BuildMovePacket(MSG_MOVE_HEARTBEAT, PlayerA, next);
    PlayerA->GetSession()->HandleMovementOpcodes(nextPacket);
    EXPECT_FLOAT_EQ(PlayerA->GetPositionX(), nextPos.GetPositionX());
}

// cppcheck-suppress syntaxError
TEST_F(MovementValidationTest, OverdueTeleportAckClearedWhileMovingAnotherUnit)
{
    ASSERT_TRUE(PlayerA->GetMovementMgr().TeleportTo(0, NearbyPos.GetPositionX(), NearbyPos.GetPositionY(), NearbyPos.GetPositionZ(),
        NearbyPos.GetOrientation()));
    uint32 const teleportCounter = PlayerA->GetMovementMgr().GetNearTeleportAckCounter();
    PlayerA->GetMovementMgr().SetSemaphoreTeleportNear(PlayerA->GetMovementMgr().GetSemaphoreTeleportNear() - PlayerMovementMgr::NEAR_TELEPORT_ACK_TIMEOUT);
    PlayerA->GetMovementMgr().UpdateNearTeleportTimeout();
    ASSERT_TRUE(PlayerA->GetMovementMgr().IsNearTeleportAckOverdue());

    // By the time the ack arrives the player moves another unit (e.g. it boarded a vehicle again)
    PlayerA->SetMover(PlayerB);
    WorldPacket ack = BuildTeleportAckPacket(PlayerA->GetGUID(), teleportCounter);
    PlayerA->GetSession()->HandleMoveTeleportAck(ack);
    EXPECT_FALSE(PlayerA->GetMovementMgr().IsNearTeleportAckOverdue());

    PlayerA->SetMover(PlayerA);
    Position const nextPos(22.0f, 20.0f, 30.0f, 1.0f);
    MovementInfo next = MakeMovementInfo(PlayerA->GetGUID(), nextPos);
    WorldPacket nextPacket = BuildMovePacket(MSG_MOVE_HEARTBEAT, PlayerA, next);
    PlayerA->GetSession()->HandleMovementOpcodes(nextPacket);
    EXPECT_FLOAT_EQ(PlayerA->GetPositionX(), nextPos.GetPositionX());
}

// cppcheck-suppress syntaxError
TEST_F(MovementValidationTest, NearTeleportAckFinishesWhileMovingAnotherUnit)
{
    // The player moves another unit (possess, vehicle) while its own near teleport is sent
    PlayerA->SetMover(PlayerB);
    ASSERT_TRUE(PlayerA->GetMovementMgr().TeleportTo(0, NearbyPos.GetPositionX(), NearbyPos.GetPositionY(), NearbyPos.GetPositionZ(),
        NearbyPos.GetOrientation()));
    ASSERT_TRUE(PlayerA->GetMovementMgr().IsBeingTeleportedNear());

    WorldPacket ack = BuildTeleportAckPacket(PlayerA->GetGUID(), PlayerA->GetMovementMgr().GetNearTeleportAckCounter());
    PlayerA->GetSession()->HandleMoveTeleportAck(ack);

    EXPECT_FALSE(PlayerA->GetMovementMgr().IsBeingTeleportedNear());
    EXPECT_FALSE(PlayerA->GetMovementMgr().IsNearTeleportAckOverdue());
    EXPECT_FLOAT_EQ(PlayerA->GetPositionX(), NearbyPos.GetPositionX());
}

// Knockback and collision height acks

// cppcheck-suppress syntaxError
TEST_F(MovementValidationTest, KnockBackAckWithoutKnockbackIsDropped)
{
    PlayerA->GetMovementMgr().SetCanTeleport(false);
    WorldPacket ack = BuildKnockBackAckPacket(PlayerA->GetGUID(), PlayerA->GetSession()->GetOrderCounter(), NearbyPos);
    PlayerA->GetSession()->HandleMoveKnockBackAck(ack);

    EXPECT_TRUE(PlayerA->SentPackets().empty());
    EXPECT_FALSE(PlayerA->GetMovementMgr().CanTeleport());
    EXPECT_FLOAT_EQ(PlayerA->GetPositionX(), StartPos.GetPositionX());
}

// cppcheck-suppress syntaxError
TEST_F(MovementValidationTest, KnockBackAckAcceptedOnceForItsKnockback)
{
    PlayerA->GetMovementMgr().SetCanTeleport(false);
    PlayerA->KnockbackFrom(StartPos.GetPositionX() - 5.0f, StartPos.GetPositionY(), 15.0f, 10.0f);
    uint32 const counter = PlayerA->GetSession()->GetOrderCounter() - 1;

    WorldPacket ack = BuildKnockBackAckPacket(PlayerA->GetGUID(), counter, NearbyPos);
    PlayerA->GetSession()->HandleMoveKnockBackAck(ack);

    ASSERT_EQ(PlayerA->SentPackets().size(), 1u);
    EXPECT_EQ(PlayerA->SentPackets()[0].GetOpcode(), MSG_MOVE_KNOCK_BACK);
    EXPECT_TRUE(PlayerA->GetMovementMgr().CanTeleport());
    EXPECT_FLOAT_EQ(PlayerA->GetPositionX(), NearbyPos.GetPositionX());

    PlayerA->ClearSentPackets();
    PlayerA->GetMovementMgr().SetCanTeleport(false);
    WorldPacket repeat = BuildKnockBackAckPacket(PlayerA->GetGUID(), counter, NearbyPos);
    PlayerA->GetSession()->HandleMoveKnockBackAck(repeat);

    EXPECT_TRUE(PlayerA->SentPackets().empty());
    EXPECT_FALSE(PlayerA->GetMovementMgr().CanTeleport());
}

// cppcheck-suppress syntaxError
TEST_F(MovementValidationTest, KnockbackStopsChargeAndAcceptsAck)
{
    PlayerA->GetMotionMaster()->Initialize();
    float const chargeDestX = StartPos.GetPositionX() + 20.0f;
    PlayerA->GetMotionMaster()->MoveCharge(chargeDestX, StartPos.GetPositionY(), StartPos.GetPositionZ(),
        SPEED_CHARGE, EVENT_CHARGE);
    ASSERT_EQ(PlayerA->GetMotionMaster()->GetMotionSlotType(MOTION_SLOT_CONTROLLED), POINT_MOTION_TYPE);
    ASSERT_FALSE(PlayerA->movespline->Finalized());
    ASSERT_TRUE(PlayerA->HasUnitState(UNIT_STATE_CHARGING));

    int32 const halfDuration = PlayerA->movespline->Duration() / 2;
    ASSERT_GT(halfDuration, 0);
    PlayerA->movespline->updateState(halfDuration);
    ASSERT_TRUE(PlayerA->movespline->HasStarted());
    ASSERT_FALSE(PlayerA->movespline->Finalized());
    Movement::Location const midPos = PlayerA->movespline->ComputePosition();
    ASSERT_GT(midPos.x, StartPos.GetPositionX());
    ASSERT_LT(midPos.x, chargeDestX);

    PlayerA->ClearSentPackets();
    PlayerA->GetMovementMgr().SetCanTeleport(false);
    PlayerA->KnockbackFrom(StartPos.GetPositionX() - 5.0f, StartPos.GetPositionY(), 15.0f, 10.0f);
    uint32 const counter = PlayerA->GetSession()->GetOrderCounter() - 1;

    EXPECT_TRUE(PlayerA->movespline->Finalized());
    EXPECT_NEAR(PlayerA->GetPositionX(), midPos.x, 0.01f);
    EXPECT_EQ(PlayerA->GetMotionMaster()->GetMotionSlotType(MOTION_SLOT_CONTROLLED), NULL_MOTION_TYPE);
    EXPECT_FALSE(PlayerA->HasUnitState(UNIT_STATE_CHARGING | UNIT_STATE_ROAMING | UNIT_STATE_ROAMING_MOVE));
    EXPECT_FALSE(PlayerA->HasUnitMovementFlag(
        MOVEMENTFLAG_SPLINE_ENABLED | MOVEMENTFLAG_FORWARD | MOVEMENTFLAG_BACKWARD));

    ASSERT_EQ(PlayerA->SentPackets().size(), 1u);
    EXPECT_EQ(PlayerA->SentPackets()[0].GetOpcode(), SMSG_MONSTER_MOVE);

    // A speed change after the knockback must not restart the ended charge
    PlayerA->ClearSentPackets();
    PlayerA->GetMotionMaster()->propagateSpeedChange();
    PlayerA->GetMotionMaster()->UpdateMotion(50);
    EXPECT_TRUE(PlayerA->movespline->Finalized());
    EXPECT_TRUE(PlayerA->SentPackets().empty());

    Position const launchPos(midPos.x + 1.0f, StartPos.GetPositionY(), StartPos.GetPositionZ(),
        StartPos.GetOrientation());
    WorldPacket ack = BuildKnockBackAckPacket(PlayerA->GetGUID(), counter, launchPos);
    PlayerA->GetSession()->HandleMoveKnockBackAck(ack);

    ASSERT_EQ(PlayerA->SentPackets().size(), 1u);
    EXPECT_EQ(PlayerA->SentPackets()[0].GetOpcode(), MSG_MOVE_KNOCK_BACK);
    EXPECT_FLOAT_EQ(PlayerA->GetPositionX(), launchPos.GetPositionX());
    EXPECT_TRUE(PlayerA->GetMovementMgr().CanTeleport());
}

// cppcheck-suppress syntaxError
TEST_F(MovementValidationTest, KnockbackSameTickStopsPrePathedCharge)
{
    PlayerA->GetMotionMaster()->Initialize();
    float const chargeDestX = StartPos.GetPositionX() + 20.0f;
    PlayerA->GetMotionMaster()->MoveCharge(chargeDestX, StartPos.GetPositionY(), StartPos.GetPositionZ(),
        SPEED_CHARGE, EVENT_CHARGE_PREPATH);
    ASSERT_FALSE(PlayerA->movespline->HasStarted());
    ASSERT_FALSE(PlayerA->movespline->Finalized());
    ASSERT_TRUE(PlayerA->HasUnitState(UNIT_STATE_CHARGING));

    PlayerA->ClearSentPackets();
    PlayerA->KnockbackFrom(StartPos.GetPositionX() - 5.0f, StartPos.GetPositionY(), 15.0f, 10.0f);
    uint32 const counter = PlayerA->GetSession()->GetOrderCounter() - 1;

    EXPECT_TRUE(PlayerA->movespline->Finalized());
    EXPECT_FLOAT_EQ(PlayerA->GetPositionX(), StartPos.GetPositionX());
    EXPECT_EQ(PlayerA->GetMotionMaster()->GetMotionSlotType(MOTION_SLOT_CONTROLLED), NULL_MOTION_TYPE);
    EXPECT_FALSE(PlayerA->HasUnitState(UNIT_STATE_CHARGING | UNIT_STATE_ROAMING | UNIT_STATE_ROAMING_MOVE));
    ASSERT_EQ(PlayerA->SentPackets().size(), 1u);
    EXPECT_EQ(PlayerA->SentPackets()[0].GetOpcode(), SMSG_MONSTER_MOVE);

    PlayerA->ClearSentPackets();
    WorldPacket ack = BuildKnockBackAckPacket(PlayerA->GetGUID(), counter, NearbyPos);
    PlayerA->GetSession()->HandleMoveKnockBackAck(ack);

    ASSERT_EQ(PlayerA->SentPackets().size(), 1u);
    EXPECT_EQ(PlayerA->SentPackets()[0].GetOpcode(), MSG_MOVE_KNOCK_BACK);
    EXPECT_FLOAT_EQ(PlayerA->GetPositionX(), NearbyPos.GetPositionX());
}

// cppcheck-suppress syntaxError
TEST_F(MovementValidationTest, CollisionHeightAckRelaysServerHeight)
{
    WorldPacket ack = BuildRootAckPacket(CMSG_MOVE_SET_COLLISION_HGT_ACK, PlayerA->GetGUID(),
        PlayerA->GetSession()->GetOrderCounter(), StartPos);
    ack << float(50.0f);
    PlayerA->GetSession()->HandleForceSpeedChangeAck(ack);

    ASSERT_EQ(PlayerA->SentPackets().size(), 1u);
    WorldPacket relayed = PlayerA->SentPackets()[0];
    EXPECT_EQ(relayed.GetOpcode(), MSG_MOVE_SET_COLLISION_HGT);

    MovementInfo mi;
    relayed >> mi.guid.ReadAsPacked();
    PlayerA->GetSession()->ReadMovementInfo(relayed, &mi);
    float height = 0.0f;
    relayed >> height;
    EXPECT_FLOAT_EQ(height, PlayerA->GetCollisionHeight());
}

// Movement flag auras checked on the mover

// cppcheck-suppress syntaxError
TEST_F(MovementValidationTest, MovementFlagAurasCheckedOnMoverNotController)
{
    uint32 const auraFlags = MOVEMENTFLAG_WATERWALKING | MOVEMENTFLAG_HOVER | MOVEMENTFLAG_FALLING_SLOW;
    PlayerB->SetMover(PlayerA);

    // The controller's own auras don't let the unit it moves walk on water, hover or fall slowly
    ApplyMovementFlagAuras(PlayerB);
    MovementInfo controllerAura = MakeMovementInfo(PlayerA->GetGUID(), StartPos, auraFlags);
    WorldPacket controllerPacket = BuildMovePacket(MSG_MOVE_HEARTBEAT, PlayerB, controllerAura);
    MovementInfo readControllerAura;
    controllerPacket >> readControllerAura.guid.ReadAsPacked();
    PlayerB->GetSession()->ReadMovementInfo(controllerPacket, &readControllerAura);
    EXPECT_FALSE(readControllerAura.HasMovementFlag(MovementFlags(auraFlags)));

    // The moved unit's auras do
    PlayerB->RemoveAllAuras();
    ApplyMovementFlagAuras(PlayerA);
    MovementInfo moverAura = MakeMovementInfo(PlayerA->GetGUID(), StartPos, auraFlags);
    WorldPacket moverPacket = BuildMovePacket(MSG_MOVE_HEARTBEAT, PlayerB, moverAura);
    MovementInfo readMoverAura;
    moverPacket >> readMoverAura.guid.ReadAsPacked();
    PlayerB->GetSession()->ReadMovementInfo(moverPacket, &readMoverAura);
    EXPECT_EQ(readMoverAura.GetMovementFlags() & auraFlags, auraFlags);
}

// Falls of a unit that can fly

// cppcheck-suppress syntaxError
TEST_F(MovementValidationTest, KnockbackOnFlyingMountRelaysFall)
{
    ApplyFlyAura(PlayerA);
    PlayerA->ClearSentPackets();

    // A knockback throws a rider on a flying mount up: until the client starts flying, the rider can fly but falls
    MovementInfo rise = MakeMovementInfo(PlayerA->GetGUID(), Position(14.0f, 23.0f, 35.0f, 1.0f),
        MOVEMENTFLAG_CAN_FLY | MOVEMENTFLAG_FALLING);
    rise.jump.zspeed = -15.0f;
    rise.jump.sinAngle = 0.6f;
    rise.jump.cosAngle = 0.8f;
    rise.jump.xyspeed = 14.0f;
    WorldPacket packet = BuildMovePacket(MSG_MOVE_HEARTBEAT, PlayerA, rise);
    PlayerA->GetSession()->HandleMovementOpcodes(packet);

    ASSERT_EQ(PlayerA->SentPackets().size(), 1u);
    MovementInfo relayed = ReadRelay(PlayerA->SentPackets()[0]);
    EXPECT_EQ(relayed.GetMovementFlags(), rise.GetMovementFlags());
    EXPECT_FLOAT_EQ(relayed.jump.zspeed, -15.0f);
    EXPECT_FLOAT_EQ(relayed.jump.sinAngle, 0.6f);
    EXPECT_FLOAT_EQ(relayed.jump.cosAngle, 0.8f);
    EXPECT_FLOAT_EQ(relayed.jump.xyspeed, 14.0f);
}

// cppcheck-suppress syntaxError
TEST_F(MovementValidationTest, StartOfFlightRelayedAsHeartbeat)
{
    ApplyFlyAura(PlayerA);
    PlayerA->ClearSentPackets();

    MovementInfo flight = MakeMovementInfo(PlayerA->GetGUID(), Position(14.0f, 23.0f, 35.0f, 1.0f),
        MOVEMENTFLAG_CAN_FLY | MOVEMENTFLAG_FLYING);
    WorldPacket packet = BuildMovePacket(CMSG_MOVE_SET_FLY, PlayerA, flight);
    PlayerA->GetSession()->HandleMovementOpcodes(packet);

    ASSERT_EQ(PlayerA->SentPackets().size(), 1u);
    EXPECT_EQ(PlayerA->SentPackets()[0].GetOpcode(), MSG_MOVE_HEARTBEAT);
    EXPECT_EQ(ReadRelay(PlayerA->SentPackets()[0]).GetMovementFlags(), flight.GetMovementFlags());
}

// Turning and aiming a rooted vehicle

// cppcheck-suppress syntaxError
TEST_F(MovementValidationTest, RootedCannonTurnsButStaysInPlace)
{
    TestCreature* cannon = TakeRootedCannon(9851);

    // The client reports another position too: the server keeps its own
    SendMoverStatus(MSG_MOVE_SET_FACING, Position(13.0f, 20.0f, 30.0f, 2.0f), MOVEMENTFLAG_ROOT);
    EXPECT_FLOAT_EQ(cannon->GetOrientation(), 2.0f);
    EXPECT_FLOAT_EQ(cannon->GetPositionX(), StartPos.GetPositionX());
    EXPECT_EQ(cannon->GetUnitMovementFlags(), MOVEMENTFLAG_ROOT);

    SendMoverStatus(MSG_MOVE_START_TURN_LEFT, Position(10.0f, 20.0f, 30.0f, 2.5f),
        MOVEMENTFLAG_ROOT | MOVEMENTFLAG_LEFT);
    EXPECT_FLOAT_EQ(cannon->GetOrientation(), 2.5f);
    EXPECT_EQ(cannon->GetUnitMovementFlags(), MOVEMENTFLAG_ROOT | MOVEMENTFLAG_LEFT);

    // Not without the root, with a flag that changes the position or while hovering
    ApplyMovementFlagAuras(cannon);
    for (uint32 flags : { uint32(MOVEMENTFLAG_NONE), uint32(MOVEMENTFLAG_ROOT | MOVEMENTFLAG_FORWARD),
        uint32(MOVEMENTFLAG_ROOT | MOVEMENTFLAG_FALLING),
        uint32(MOVEMENTFLAG_ROOT | MOVEMENTFLAG_HOVER | MOVEMENTFLAG_LEFT) })
    {
        SendMoverStatus(MSG_MOVE_HEARTBEAT, Position(13.0f, 20.0f, 30.0f, 3.0f), flags);
        EXPECT_FLOAT_EQ(cannon->GetOrientation(), 2.5f) << "flags " << flags;
        EXPECT_FLOAT_EQ(cannon->GetPositionX(), StartPos.GetPositionX()) << "flags " << flags;
    }

    cannon->RemoveAllAuras();
}

// cppcheck-suppress syntaxError
TEST_F(MovementValidationTest, CannonWithOnlyTheRootFlagStaysInPlace)
{
    TestCreature* cannon = TakeRootedCannon(9853);
    cannon->ClearUnitState(UNIT_STATE_ROOT);

    SendMoverStatus(MSG_MOVE_SET_FACING, Position(13.0f, 24.0f, 35.0f, 2.0f), MOVEMENTFLAG_ROOT);
    EXPECT_FLOAT_EQ(cannon->GetOrientation(), 2.0f);
    EXPECT_FLOAT_EQ(cannon->GetPositionX(), StartPos.GetPositionX());
    EXPECT_FLOAT_EQ(cannon->GetPositionY(), StartPos.GetPositionY());
    EXPECT_FLOAT_EQ(cannon->GetPositionZ(), StartPos.GetPositionZ());
}

// cppcheck-suppress syntaxError
TEST_F(MovementValidationTest, RootedCannonPitches)
{
    TestCreature* cannon = TakeRootedCannon(9852, UNIT_FLAG_DISABLE_MOVE);

    SendMoverStatus(MSG_MOVE_START_PITCH_UP, StartPos, MOVEMENTFLAG_ROOT | MOVEMENTFLAG_PITCH_UP);
    EXPECT_EQ(cannon->GetUnitMovementFlags(), MOVEMENTFLAG_ROOT | MOVEMENTFLAG_PITCH_UP);

    SendMoverStatus(MSG_MOVE_STOP_PITCH, StartPos, MOVEMENTFLAG_ROOT);
    EXPECT_EQ(cannon->GetUnitMovementFlags(), MOVEMENTFLAG_ROOT);
}

// Summon accept while stunned, fleeing or confused

// cppcheck-suppress syntaxError
TEST_F(MovementValidationTest, SummonAcceptRefusedWhileStunnedFleeingOrConfused)
{
    PlayerB->Relocate(NearbyPos);
    PlayerA->GetMovementMgr().SetSummonPoint(PlayerB);

    for (UnitFlags flag : { UNIT_FLAG_STUNNED, UNIT_FLAG_FLEEING, UNIT_FLAG_CONFUSED })
    {
        PlayerA->SetUnitFlag(flag);
        WorldPacket accept(CMSG_SUMMON_RESPONSE, 9);
        accept << PlayerB->GetGUID();
        accept << uint8(1);
        PlayerA->GetSession()->HandleSummonResponseOpcode(accept);
        PlayerA->RemoveUnitFlag(flag);

        EXPECT_FALSE(PlayerA->GetMovementMgr().IsBeingTeleportedNear()) << "unit flag " << flag;
        EXPECT_NE(PlayerA->GetMovementMgr().GetSummonExpireTimer(), 0) << "unit flag " << flag;
    }

    WorldPacket accept(CMSG_SUMMON_RESPONSE, 9);
    accept << PlayerB->GetGUID();
    accept << uint8(1);
    PlayerA->GetSession()->HandleSummonResponseOpcode(accept);

    EXPECT_TRUE(PlayerA->GetMovementMgr().IsBeingTeleportedNear());
    EXPECT_EQ(PlayerA->GetMovementMgr().GetSummonExpireTimer(), 0);
}

// cppcheck-suppress syntaxError
TEST_F(MovementValidationTest, DeadOrFightingPlayerCanDeclineASummon)
{
    auto decline = [this]
    {
        PlayerA->GetMovementMgr().SetSummonPoint(PlayerB);
        WorldPacket packet(CMSG_SUMMON_RESPONSE, 9);
        packet << PlayerB->GetGUID();
        packet << uint8(0);
        PlayerA->GetSession()->HandleSummonResponseOpcode(packet);
    };

    PlayerA->setDeathState(DeathState::Corpse);
    decline();
    EXPECT_EQ(PlayerA->GetMovementMgr().GetSummonExpireTimer(), 0);

    PlayerA->setDeathState(DeathState::Alive);
    PlayerA->SetUnitFlag(UNIT_FLAG_IN_COMBAT);
    ASSERT_TRUE(PlayerA->IsInCombat());
    decline();
    EXPECT_EQ(PlayerA->GetMovementMgr().GetSummonExpireTimer(), 0);
    PlayerA->RemoveUnitFlag(UNIT_FLAG_IN_COMBAT);
}
