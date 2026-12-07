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
#include "MovementGenerator.h"
#include "Opcodes.h"
#include "ScriptDefines/MovementHandlerScript.h"
#include "ScriptMgr.h"
#include "Transport.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include "gtest/gtest.h"
#include <chrono>
#include <thread>
#include <vector>

namespace
{
    constexpr uint32 TEST_DISPLAY_ID = 90026;
    constexpr uint32 TEST_MODEL_ID = 90026;
    constexpr uint32 TEST_ZEPPELIN_DISPLAY_ID = 90101;
    constexpr uint32 TEST_GUNSHIP_DISPLAY_ID = 90102;
    constexpr uint32 TEST_ZEROBOX_DISPLAY_ID = 90103;

    Position const StartPos(10.0f, 20.0f, 30.0f, 1.0f);
    Position const NearbyPos(20.0f, 20.0f, 30.0f, 1.0f);
    Position const FarPos(2000.0f, 2000.0f, 30.0f, 1.0f);
    Position const GunshipEdgePos(160.0f, 20.0f, 30.0f, 1.0f);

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

        void ClearSentPackets() { _sent.clear(); }
        std::vector<WorldPacket> const& SentPackets() const { return _sent; }

    private:
        mutable std::vector<WorldPacket> _sent;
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
        }

        static void TearDownTestSuite()
        {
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
                PlayerA->SetMover(PlayerA);

            if (PlayerB)
                PlayerB->SetMover(PlayerB);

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

        CapturePlayer* PlayerA = nullptr;
        CapturePlayer* PlayerB = nullptr;

    private:
        std::vector<TestTransport*> _transports;
        std::vector<GameObjectTemplate*> _goTemplates;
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

    // Large gunship at edge of its deck (~150 yd from origin)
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
