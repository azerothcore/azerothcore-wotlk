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

// Game headers before IntegrationTestFixture.h (which pulls in using namespace testing).
#include "DBCEnums.h"
#include "DBCStores.h"
#include "DBCStructure.h"
#include "Define.h"
#include "GridDefines.h"
#include "GridTerrainData.h"
#include "MotionMaster.h"
#include "MoveSpline.h"
#include "MoveSplineFlag.h"
#include "MovementGenerator.h"
#include "ObjectAccessor.h"
#include "ObjectGuid.h"
#include "ObjectVisibilityContainer.h"
#include "Opcodes.h"
#include "Player.h"
#include "ScriptDefines/ServerScript.h"
#include "SharedDefines.h"
#include "StringFormat.h"
#include "Unit.h"
#include "UnitDefines.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include "TestMap.h"
#include "TestPlayer.h"
#include "WorldMock.h"
#include "gmock/gmock.h"
#include "gtest/gtest.h"
#include <cstddef>
#include <filesystem>
#include <fstream>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace
{
    constexpr uint32 TEST_ZONE_ID = 65011;
    constexpr uint32 TEST_MODEL_ID = 98780;
    constexpr float TEST_X = 100.0f;
    constexpr float TEST_Y = 100.0f;
    constexpr float GROUND_Z = 0.0f;
    constexpr float AIR_Z = 50.0f;

    struct SentPacket
    {
        WorldSession* Session = nullptr;
        WorldPacket Packet;
    };

    class DeathFallPacketCapture : public ServerScript
    {
    public:
        DeathFallPacketCapture() : ServerScript("DeathFallPacketCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

        void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
        {
            if (!Active)
                return;

            uint16 const opcode = packet.GetOpcode();
            if (opcode == SMSG_FORCE_MOVE_ROOT || opcode == SMSG_SPLINE_MOVE_ROOT || opcode == SMSG_MONSTER_MOVE)
                Packets.push_back(SentPacket{ session, packet });
        }

        inline static bool Active = false;
        inline static std::vector<SentPacket> Packets;
    };

    template<typename T>
    void WriteBinary(std::ofstream& file, T const& value)
    {
        file.write(reinterpret_cast<char const*>(&value), sizeof(value));
    }

    std::vector<WorldPacket> PacketsFor(Player const* receiver)
    {
        std::vector<WorldPacket> result;
        for (SentPacket const& sent : DeathFallPacketCapture::Packets)
            if (sent.Session == receiver->GetSession())
                result.push_back(sent.Packet);

        return result;
    }

    std::optional<std::size_t> FirstOpcodeIndex(std::vector<WorldPacket> const& packets, uint16 opcode)
    {
        for (std::size_t i = 0; i < packets.size(); ++i)
            if (packets[i].GetOpcode() == opcode)
                return i;

        return std::nullopt;
    }

    std::size_t CountOpcode(std::vector<WorldPacket> const& packets, uint16 opcode)
    {
        std::size_t count = 0;
        for (WorldPacket const& packet : packets)
            if (packet.GetOpcode() == opcode)
                ++count;

        return count;
    }

    // Reads the spline flags of SMSG_MONSTER_MOVE; returns std::nullopt for a stop movement packet.
    std::optional<uint32> ReadMonsterMoveSplineFlags(WorldPacket packet)
    {
        uint64 guid = 0;
        packet.readPackGUID(guid);
        packet.read_skip<uint8>();                              // voluntary vehicle exit flag
        packet.read_skip(3 * sizeof(float) + sizeof(uint32));   // start position and spline id

        uint8 const moveType = packet.read<uint8>();
        if (moveType == 1)
            return std::nullopt;

        if (moveType == 2)
            packet.read_skip(3 * sizeof(float));
        else if (moveType == 3)
            packet.read_skip<uint64>();
        else if (moveType == 4)
            packet.read_skip<float>();

        return packet.read<uint32>();
    }

    class PlayerDeathFallRootTest : public IntegrationTestFixture
    {
    protected:
        static void SetUpTestSuite()
        {
            if (!sMovementGeneratorRegistry->HasItem(IDLE_MOTION_TYPE))
                (new IdleMovementFactory())->RegisterSelf();

            static bool registered = false;
            if (!std::exchange(registered, true))
                new DeathFallPacketCapture();

            auto* modelData = new CreatureModelDataEntry{};
            modelData->Id = TEST_MODEL_ID;
            modelData->Scale = 1.0f;
            modelData->CollisionWidth = 1.0f;
            modelData->CollisionHeight = 2.0f;
            sCreatureModelDataStore.SetEntry(TEST_MODEL_ID, modelData);

            auto* displayInfo = new CreatureDisplayInfoEntry{};
            displayInfo->Displayid = TEST_MODEL_ID;
            displayInfo->ModelId = TEST_MODEL_ID;
            displayInfo->scale = 1.0f;
            sCreatureDisplayInfoStore.SetEntry(TEST_MODEL_ID, displayInfo);
        }

        static void TearDownTestSuite()
        {
            sCreatureDisplayInfoStore.SetEntry(TEST_MODEL_ID, nullptr);
            sCreatureModelDataStore.SetEntry(TEST_MODEL_ID, nullptr);
        }

        void SetUp() override
        {
            IntegrationTestFixture::SetUp();

            std::string const testName = UnitTest::GetInstance()->current_test_info()->name();
            _dataDir = std::filesystem::temp_directory_path() / ("ac_death_fall_root_" + testName);
            _dataPath = _dataDir.generic_string() + "/";
            std::filesystem::create_directories(_dataDir / "maps");
            ON_CALL(*GetWorldMock(), GetDataPath()).WillByDefault(ReturnRef(_dataPath));

            WriteFlatTerrain();

            DeathFallPacketCapture::Packets.clear();
            DeathFallPacketCapture::Active = true;
        }

        void TearDown() override
        {
            DeathFallPacketCapture::Active = false;
            DeathFallPacketCapture::Packets.clear();

            for (TestPlayer* player : _players)
            {
                player->GetObjectVisibilityContainer().CleanVisibilityReferences();
                player->GetObjectVisibilityContainer().GetVisiblePlayersMap().clear();
                ObjectAccessor::RemoveObject<Player>(player);
            }
            _players.clear();

            IntegrationTestFixture::TearDown();
            std::filesystem::remove_all(_dataDir);
        }

        void WriteFlatTerrain()
        {
            map_fileheader header{};
            header.mapMagic = MapMagic.asUInt;
            header.versionMagic = MapVersionMagic;
            header.heightMapOffset = sizeof(map_fileheader);
            header.heightMapSize = sizeof(map_heightHeader);

            GridCoord const grid = Acore::ComputeGridCoord(TEST_X, TEST_Y);
            std::ofstream file(Acore::StringFormat("{}maps/000{:02}{:02}.map", _dataPath, grid.x_coord, grid.y_coord),
                std::ios::binary);
            WriteBinary(file, header);
            WriteBinary(file, map_heightHeader{ MapHeightMagic.asUInt, MAP_HEIGHT_NO_HEIGHT, GROUND_Z, GROUND_Z });
        }

        TestPlayer* SpawnPlayer(ObjectGuid::LowType guidLow, char const* name, float z, bool clientControlled)
        {
            TestPlayer* player = CreateTestPlayer(guidLow, name);
            player->SetRaceForTest(RACE_HUMAN);
            player->setTeamId(TEAM_ALLIANCE);
            player->SetDisplayId(TEST_MODEL_ID);
            player->SetNativeDisplayId(TEST_MODEL_ID);
            player->SetMaxHealth(1000);
            player->SetHealth(1000);
            player->Relocate(TEST_X, TEST_Y, z, 0.0f);
            player->SetZoneAndAreaForTest(TEST_ZONE_ID, TEST_ZONE_ID);

            if (clientControlled)
                player->SetUnitFlag(UNIT_FLAG_PLAYER_CONTROLLED);
            else
                player->RemoveUnitFlag(UNIT_FLAG_PLAYER_CONTROLLED);

            ObjectAccessor::AddObject<Player>(player);
            _players.push_back(player);
            return player;
        }

        static void Kill(TestPlayer* player)
        {
            player->SetHealth(0);
            player->setDeathState(DeathState::JustDied);
            DeathFallPacketCapture::Packets.clear();
            player->KillPlayer();
        }

    private:
        std::filesystem::path _dataDir;
        std::string _dataPath;
        std::vector<TestPlayer*> _players;
    };
}

// cppcheck-suppress syntaxError
TEST_F(PlayerDeathFallRootTest, FlyingPlayerGetsRootBeforeFallAndGroundedGetsNoFall)
{
    TestPlayer* flying = SpawnPlayer(9911, "FlyingActor", AIR_Z, true);
    TestPlayer* viewer = SpawnPlayer(9912, "Viewer", GROUND_Z, true);
    flying->GetObjectVisibilityContainer().GetVisiblePlayersMap()[viewer->GetGUID()] = viewer;
    flying->AddUnitMovementFlag(MOVEMENTFLAG_FLYING);

    Kill(flying);

    std::vector<WorldPacket> const flyingPackets = PacketsFor(flying);
    std::optional<std::size_t> const rootIdx = FirstOpcodeIndex(flyingPackets, SMSG_FORCE_MOVE_ROOT);
    std::optional<std::size_t> const fallIdx = FirstOpcodeIndex(flyingPackets, SMSG_MONSTER_MOVE);
    ASSERT_TRUE(rootIdx.has_value());
    ASSERT_TRUE(fallIdx.has_value());
    EXPECT_LT(*rootIdx, *fallIdx);
    EXPECT_EQ(CountOpcode(flyingPackets, SMSG_MONSTER_MOVE), 1u);

    std::optional<uint32> const splineFlags = ReadMonsterMoveSplineFlags(flyingPackets[*fallIdx]);
    ASSERT_TRUE(splineFlags.has_value());
    EXPECT_NE(*splineFlags & Movement::MoveSplineFlag::Falling, 0u);
    EXPECT_FALSE(flying->movespline->Finalized());
    EXPECT_TRUE(flying->movespline->isFalling());

    std::vector<WorldPacket> const viewerPackets = PacketsFor(viewer);
    EXPECT_EQ(CountOpcode(viewerPackets, SMSG_MONSTER_MOVE), 1u);

    TestPlayer* grounded = SpawnPlayer(9913, "GroundedActor", GROUND_Z, true);
    Kill(grounded);

    std::vector<WorldPacket> const groundedPackets = PacketsFor(grounded);
    EXPECT_EQ(CountOpcode(groundedPackets, SMSG_FORCE_MOVE_ROOT), 1u);
    EXPECT_EQ(CountOpcode(groundedPackets, SMSG_MONSTER_MOVE), 0u);
    EXPECT_TRUE(grounded->movespline->Finalized());
}

// cppcheck-suppress syntaxError
TEST_F(PlayerDeathFallRootTest, ServerControlledFlyingPlayerGetsRootBeforeFallAndKeepsSpline)
{
    TestPlayer* flying = SpawnPlayer(9921, "ServerControlledFlying", AIR_Z, false);
    flying->AddUnitMovementFlag(MOVEMENTFLAG_FLYING);

    Kill(flying);

    std::vector<WorldPacket> const packets = PacketsFor(flying);
    std::optional<std::size_t> const rootIdx = FirstOpcodeIndex(packets, SMSG_SPLINE_MOVE_ROOT);
    std::optional<std::size_t> const fallIdx = FirstOpcodeIndex(packets, SMSG_MONSTER_MOVE);
    ASSERT_TRUE(rootIdx.has_value());
    ASSERT_TRUE(fallIdx.has_value());
    EXPECT_LT(*rootIdx, *fallIdx);
    EXPECT_EQ(CountOpcode(packets, SMSG_MONSTER_MOVE), 1u);

    std::optional<uint32> const splineFlags = ReadMonsterMoveSplineFlags(packets[*fallIdx]);
    ASSERT_TRUE(splineFlags.has_value());
    EXPECT_NE(*splineFlags & Movement::MoveSplineFlag::Falling, 0u);
    EXPECT_FALSE(flying->movespline->Finalized());
    EXPECT_TRUE(flying->movespline->isFalling());
}
