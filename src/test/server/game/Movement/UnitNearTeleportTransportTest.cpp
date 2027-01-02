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

// Game headers first: IntegrationTestFixture.h has using namespace testing, whose names clash with them
#include "DBCStores.h"
#include "DBCStructure.h"
#include "Define.h"
#include "GameObjectData.h"
#include "Object.h"
#include "ObjectGuid.h"
#include "ObjectVisibilityContainer.h"
#include "Opcodes.h"
#include "Position.h"
#include "ScriptDefines/ServerScript.h"
#include "SharedDefines.h"
#include "Transport.h"
#include "Unit.h"
#include "UnitDefines.h"
#include "WorldPacket.h"
#include "IntegrationTestFixture.h"
#include "gtest/gtest.h"
#include <vector>

namespace
{
    class TeleportPacketCapture : public ServerScript
    {
    public:
        TeleportPacketCapture() : ServerScript("TeleportPacketCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

        void OnPacketSent(WorldSession* /*session*/, WorldPacket const& packet) override
        {
            if (!Capturing || packet.GetOpcode() != MSG_MOVE_TELEPORT)
                return;

            Packets.push_back(packet);
        }

        static void EnsureRegistered()
        {
            if (!Instance)
                Instance = new TeleportPacketCapture();
        }

        inline static TeleportPacketCapture* Instance = nullptr;
        inline static bool Capturing = false;
        inline static std::vector<WorldPacket> Packets;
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
                RemovePassenger(*_passengers.begin(), true);

            if (IsInWorld())
                Object::RemoveFromWorld();
        }
    };

    constexpr uint32 TEST_DISPLAY_ID = 90202;
    Position const TransportPos(100.0f, 100.0f, 50.0f, 1.0f);
    Position const OldOffset(2.0f, -1.0f, 3.0f, 0.5f);
    Position const NewOffset(8.0f, 4.0f, 5.0f, 2.0f);
    Position const OffTransportPos(120.0f, 120.0f, 40.0f, 0.25f);

    class UnitNearTeleportTransportTest : public IntegrationTestFixture
    {
    protected:
        static void SetUpTestSuite()
        {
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

        static void TearDownTestSuite()
        {
            sCreatureDisplayInfoStore.SetEntry(TEST_DISPLAY_ID, nullptr);
            sCreatureModelDataStore.SetEntry(TEST_DISPLAY_ID, nullptr);
        }

        void SetUp() override
        {
            IntegrationTestFixture::SetUp();
            TeleportPacketCapture::EnsureRegistered();

            GoInfo.entry = 90200;
            GoInfo.type = GAMEOBJECT_TYPE_MO_TRANSPORT;
            GoInfo.size = 1.0f;

            Ship = new TestTransport();
            Ship->InitForTest(50200, &GoInfo, GetTestMap(), TransportPos);

            Owner = CreateTestPlayer(9401, "PetOwner");
            Owner->SetNativeDisplayId(TEST_DISPLAY_ID);
            Owner->SetDisplayId(TEST_DISPLAY_ID);
            Owner->Relocate(TransportPos);

            TeleportPacketCapture::Packets.clear();
            TeleportPacketCapture::Capturing = true;
        }

        void TearDown() override
        {
            TeleportPacketCapture::Capturing = false;
            TeleportPacketCapture::Packets.clear();

            for (TestCreature* creature : LinkedCreatures)
                Owner->GetObjectVisibilityContainer().UnlinkWorldObjectVisibility(creature);

            LinkedCreatures.clear();

            if (Ship)
            {
                Ship->CleanupForTest();
                delete Ship;
                Ship = nullptr;
            }

            IntegrationTestFixture::TearDown();
        }

        Position ToWorldPos(Position const& offset) const
        {
            float x = offset.GetPositionX();
            float y = offset.GetPositionY();
            float z = offset.GetPositionZ();
            float o = offset.GetOrientation();
            Ship->CalculatePassengerPosition(x, y, z, &o);
            return Position(x, y, z, o);
        }

        TestCreature* SpawnPet(ObjectGuid::LowType guidLow)
        {
            TestCreature* creature = CreateTestCreature(guidLow, 90201, TEST_FACTION_HOSTILE_TO_MONSTERS);
            creature->SetNativeDisplayId(TEST_DISPLAY_ID);
            creature->SetDisplayId(TEST_DISPLAY_ID);
            creature->SetOwnerGUID(Owner->GetGUID());
            Position const startPos = ToWorldPos(OldOffset);
            creature->Relocate(startPos);
            Ship->AddPassenger(creature, true);

            Owner->GetObjectVisibilityContainer().LinkWorldObjectVisibility(creature);
            LinkedCreatures.push_back(creature);
            return creature;
        }

        void ExpectTeleportPacket(TestCreature const* creature, Position const& expectedWorld,
            Position const* expectedOffset)
        {
            ASSERT_EQ(TeleportPacketCapture::Packets.size(), 1u);
            WorldPacket packet = TeleportPacketCapture::Packets.front();

            uint64 guid = 0;
            packet.readPackGUID(guid);
            EXPECT_EQ(ObjectGuid(guid), creature->GetGUID());

            uint32 const flags = packet.read<uint32>();
            EXPECT_EQ(flags & MOVEMENTFLAG_ONTRANSPORT, uint32(expectedOffset ? MOVEMENTFLAG_ONTRANSPORT : 0));
            EXPECT_EQ(packet.read<uint16>(), 0u);
            (void)packet.read<uint32>(); // server timestamp

            EXPECT_NEAR(packet.read<float>(), expectedWorld.GetPositionX(), 1e-4f);
            EXPECT_NEAR(packet.read<float>(), expectedWorld.GetPositionY(), 1e-4f);
            EXPECT_NEAR(packet.read<float>(), expectedWorld.GetPositionZ(), 1e-4f);
            EXPECT_NEAR(packet.read<float>(), expectedWorld.GetOrientation(), 1e-4f);

            if (expectedOffset)
            {
                uint64 transGuid = 0;
                packet.readPackGUID(transGuid);
                EXPECT_EQ(ObjectGuid(transGuid), Ship->GetGUID());
                EXPECT_NEAR(packet.read<float>(), expectedOffset->GetPositionX(), 1e-4f);
                EXPECT_NEAR(packet.read<float>(), expectedOffset->GetPositionY(), 1e-4f);
                EXPECT_NEAR(packet.read<float>(), expectedOffset->GetPositionZ(), 1e-4f);
                EXPECT_NEAR(packet.read<float>(), expectedOffset->GetOrientation(), 1e-4f);
                EXPECT_EQ(packet.read<uint32>(), 0u);
                EXPECT_EQ(packet.read<int8>(), -1); // no seat
            }

            EXPECT_EQ(packet.read<uint32>(), 0u); // fall time
            EXPECT_EQ(packet.rpos(), packet.size());
        }

        GameObjectTemplate GoInfo{};
        TestTransport* Ship = nullptr;
        TestPlayer* Owner = nullptr;
        std::vector<TestCreature*> LinkedCreatures;
    };
}

// cppcheck-suppress syntaxError
TEST_F(UnitNearTeleportTransportTest, PetNearTeleportOnTransportUpdatesOffsetAndPacket)
{
    Ship->AddPassenger(Owner, true);
    TestCreature* pet = SpawnPet(9411);
    ASSERT_EQ(pet->GetOwner(), Owner);
    Position const dest = ToWorldPos(NewOffset);

    pet->NearTeleportTo(dest.GetPositionX(), dest.GetPositionY(), dest.GetPositionZ(), dest.GetOrientation());

    EXPECT_EQ(pet->GetTransport(), Ship);
    EXPECT_TRUE(pet->HasUnitMovementFlag(MOVEMENTFLAG_ONTRANSPORT));
    EXPECT_NEAR(pet->GetTransOffsetX(), NewOffset.GetPositionX(), 1e-4f);
    EXPECT_NEAR(pet->GetTransOffsetY(), NewOffset.GetPositionY(), 1e-4f);
    EXPECT_NEAR(pet->GetTransOffsetZ(), NewOffset.GetPositionZ(), 1e-4f);
    EXPECT_NEAR(pet->GetTransOffsetO(), NewOffset.GetOrientation(), 1e-4f);
    ExpectTeleportPacket(pet, dest, &NewOffset);

    // Next transport tick must keep the pet at the new spot instead of snapping it back
    Ship->UpdatePassengerPositions();
    EXPECT_NEAR(pet->GetPositionX(), dest.GetPositionX(), 1e-4f);
    EXPECT_NEAR(pet->GetPositionY(), dest.GetPositionY(), 1e-4f);
    EXPECT_NEAR(pet->GetPositionZ(), dest.GetPositionZ(), 1e-4f);
}

TEST_F(UnitNearTeleportTransportTest, PetNearTeleportWithRemoveTransportDetaches)
{
    Ship->AddPassenger(Owner, true);
    TestCreature* pet = SpawnPet(9412);

    pet->NearTeleportTo(OffTransportPos.GetPositionX(), OffTransportPos.GetPositionY(),
        OffTransportPos.GetPositionZ(), OffTransportPos.GetOrientation(), false, false, false, true);

    EXPECT_EQ(pet->GetTransport(), nullptr);
    EXPECT_FALSE(pet->HasUnitMovementFlag(MOVEMENTFLAG_ONTRANSPORT));
    EXPECT_EQ(Ship->GetPassengers().count(pet), 0u);
    ExpectTeleportPacket(pet, OffTransportPos, nullptr);
}

TEST_F(UnitNearTeleportTransportTest, PetNearTeleportDetachesWhenOwnerLeftTransport)
{
    TestCreature* pet = SpawnPet(9414);
    ASSERT_EQ(pet->GetOwner(), Owner);
    ASSERT_EQ(Owner->GetTransport(), nullptr);

    pet->NearTeleportTo(OffTransportPos.GetPositionX(), OffTransportPos.GetPositionY(),
        OffTransportPos.GetPositionZ(), OffTransportPos.GetOrientation());

    EXPECT_EQ(pet->GetTransport(), nullptr);
    EXPECT_FALSE(pet->HasUnitMovementFlag(MOVEMENTFLAG_ONTRANSPORT));
    EXPECT_TRUE(Ship->GetPassengers().empty());
    ExpectTeleportPacket(pet, OffTransportPos, nullptr);
}
