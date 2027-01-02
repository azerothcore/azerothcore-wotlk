/*
 * This file is part of the AzerothCore Project. See AUTHORS file for Copyright information
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by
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
#include "Creature.h"
#include "CreatureAI.h"
#include "DBCStores.h"
#include "DBCStructure.h"
#include "Define.h"
#include "DetourAlloc.h"
#include "DetourNavMesh.h"
#include "DetourNavMeshBuilder.h"
#include "IWorld.h"
#include "MapCollisionData.h"
#include "MapDefines.h"
#include "MotionMaster.h"
#include "MovementGenerator.h"
#include "MoveSpline.h"
#include "MoveSplineFlag.h"
#include "MoveSplineInit.h"
#include "MoveSplineInitArgs.h"
#include "Opcodes.h"
#include "PathGenerator.h"
#include "Random.h"
#include "SharedDefines.h"
#include "Unit.h"
#include "UnitDefines.h"
#include "World.h"
#include "WorldConfig.h"
#include "WorldPacket.h"
#include "IntegrationTestFixture.h"
#include "TestCreature.h"
#include "TestMap.h"
#include "WorldMock.h"
#include "gtest/gtest.h"
#include <G3D/Vector3.h>
#include <array>
#include <cstddef>
#include <filesystem>
#include <fstream>
#include <memory>
#include <string>
#include <system_error>
#include <utility>
#include <vector>

namespace
{
    constexpr uint32 TEST_DISPLAY_ID = 99630;
    constexpr uint32 TEST_MODEL_ID = 99630;

    class ChargeCaptureCreature : public TestCreature
    {
    public:
        using TestCreature::SendMessageToSet;

        void SendMessageToSet(WorldPacket const* data, bool /*self*/) const override { _sent.push_back(*data); }

        std::vector<WorldPacket> SentWithOpcode(uint16 opcode) const
        {
            std::vector<WorldPacket> packets;
            for (WorldPacket const& packet : _sent)
                if (packet.GetOpcode() == opcode)
                    packets.push_back(packet);

            return packets;
        }

        void ClearSent() { _sent.clear(); }

    private:
        mutable std::vector<WorldPacket> _sent;
    };

    class MovementInformSpyAI : public CreatureAI
    {
    public:
        MovementInformSpyAI(Creature* creature, std::vector<std::pair<uint32, uint32>>& informs)
            : CreatureAI(creature), _informs(informs) { }

        void MovementInform(uint32 type, uint32 id) override { _informs.emplace_back(type, id); }
        void UpdateAI(uint32 /*diff*/) override { }

    private:
        std::vector<std::pair<uint32, uint32>>& _informs;
    };

    G3D::Vector3 ReadVector3(ByteBuffer& data)
    {
        G3D::Vector3 v;
        data >> v.x >> v.y >> v.z;
        return v;
    }

    int32 SignExtend(uint32 value, uint32 bits)
    {
        uint32 const signBit = 1u << (bits - 1);
        return (value & signBit) ? static_cast<int32>(value | ~(signBit - 1)) : static_cast<int32>(value);
    }

    struct DecodedMonsterMove
    {
        G3D::Vector3 start;
        uint8 moveType = 0;
        uint32 flags = 0;
        int32 duration = 0;
        std::vector<G3D::Vector3> nodes;
        bool readToEnd = false;
    };

    DecodedMonsterMove DecodeMonsterMove(WorldPacket packet)
    {
        DecodedMonsterMove move;
        uint64 guid = 0;
        packet.readPackGUID(guid);
        packet.read_skip<uint8>();
        move.start = ReadVector3(packet);
        packet.read_skip<uint32>();
        packet >> move.moveType;
        if (move.moveType == 1)
        {
            move.readToEnd = packet.rpos() == packet.size();
            return move;
        }

        if (move.moveType == 2)
            packet.read_skip<float[3]>();
        else if (move.moveType == 3)
            packet.read_skip<uint64>();
        else if (move.moveType == 4)
            packet.read_skip<float>();

        packet >> move.flags;
        if (move.flags & Movement::MoveSplineFlag::Animation)
        {
            packet.read_skip<uint8>();
            packet.read_skip<int32>();
        }

        packet >> move.duration;
        if (move.flags & Movement::MoveSplineFlag::Parabolic)
        {
            packet.read_skip<float>();
            packet.read_skip<int32>();
        }

        uint32 const count = packet.read<uint32>();
        if (move.flags & Movement::MoveSplineFlag::Mask_CatmullRom)
        {
            for (uint32 i = 0; i < count && packet.rpos() + 12 <= packet.size(); ++i)
                move.nodes.push_back(ReadVector3(packet));
        }
        else if (count > 0 && packet.rpos() + 12 <= packet.size())
        {
            G3D::Vector3 const end = ReadVector3(packet);
            G3D::Vector3 const middle = (move.start + end) * 0.5f;
            for (uint32 i = 1; i < count && packet.rpos() + 4 <= packet.size(); ++i)
            {
                uint32 const packed = packet.read<uint32>();
                float const dx = static_cast<float>(SignExtend(packed & 0x7FFu, 11)) * 0.25f;
                float const dy = static_cast<float>(SignExtend((packed >> 11) & 0x7FFu, 11)) * 0.25f;
                float const dz = static_cast<float>(SignExtend(packed >> 22, 10)) * 0.25f;
                move.nodes.emplace_back(middle.x - dx, middle.y - dy, middle.z - dz);
            }

            move.nodes.push_back(end);
        }

        move.readToEnd = packet.rpos() == packet.size();
        return move;
    }

    // 8-polygon corridor covering WoW X=[0, 80], Y=[0, 20], Z=0 (Detour X=WoW Y, Detour Y=WoW Z, Detour Z=WoW X).
    bool WriteCorridorMMap(std::filesystem::path const& root)
    {
        std::filesystem::create_directories(root / "mmaps");

        dtNavMeshParams navParams{};
        navParams.orig[0] = 0.0f;
        navParams.orig[1] = -5.0f;
        navParams.orig[2] = 0.0f;
        navParams.tileWidth = 100.0f;
        navParams.tileHeight = 100.0f;
        navParams.maxTiles = 4;
        navParams.maxPolys = 64;

        std::ofstream mapFile(root / "mmaps" / "000.mmap", std::ios::binary);
        if (!mapFile)
            return false;

        mapFile.write(reinterpret_cast<char const*>(&navParams), sizeof(navParams));
        mapFile.close();

        constexpr int POLY_COUNT = 8;
        constexpr int VERT_COUNT = (POLY_COUNT + 1) * 2;
        constexpr int NVP = 4;
        constexpr unsigned short MESH_NULL_IDX = 0xffff;

        std::array<unsigned short, VERT_COUNT * 3> verts{};
        for (int i = 0; i <= POLY_COUNT; ++i)
        {
            unsigned short const dz = static_cast<unsigned short>(i * 10);
            verts[(i * 2) * 3 + 0] = 0;
            verts[(i * 2) * 3 + 1] = 5;
            verts[(i * 2) * 3 + 2] = dz;
            verts[(i * 2 + 1) * 3 + 0] = 20;
            verts[(i * 2 + 1) * 3 + 1] = 5;
            verts[(i * 2 + 1) * 3 + 2] = dz;
        }

        std::array<unsigned short, POLY_COUNT * 2 * NVP> polys{};
        std::array<unsigned short, POLY_COUNT> polyFlags{};
        std::array<unsigned char, POLY_COUNT> polyAreas{};
        for (int p = 0; p < POLY_COUNT; ++p)
        {
            unsigned short* poly = polys.data() + static_cast<std::size_t>(p) * 2 * NVP;
            unsigned short const v0 = static_cast<unsigned short>(p * 2);
            unsigned short const v1 = static_cast<unsigned short>(p * 2 + 2);
            unsigned short const v2 = static_cast<unsigned short>(p * 2 + 3);
            unsigned short const v3 = static_cast<unsigned short>(p * 2 + 1);
            poly[0] = v0;
            poly[1] = v1;
            poly[2] = v2;
            poly[3] = v3;
            poly[4] = MESH_NULL_IDX;
            poly[5] = (p + 1 < POLY_COUNT) ? static_cast<unsigned short>(p + 1) : MESH_NULL_IDX;
            poly[6] = MESH_NULL_IDX;
            poly[7] = (p > 0) ? static_cast<unsigned short>(p - 1) : MESH_NULL_IDX;
            polyFlags[p] = NAV_GROUND;
            polyAreas[p] = 1;
        }

        dtNavMeshCreateParams params{};
        params.verts = verts.data();
        params.vertCount = VERT_COUNT;
        params.polys = polys.data();
        params.polyFlags = polyFlags.data();
        params.polyAreas = polyAreas.data();
        params.polyCount = POLY_COUNT;
        params.nvp = NVP;
        params.tileX = 0;
        params.tileY = 0;
        params.tileLayer = 0;
        params.bmin[0] = 0.0f;
        params.bmin[1] = -5.0f;
        params.bmin[2] = 0.0f;
        params.bmax[0] = 100.0f;
        params.bmax[1] = 10.0f;
        params.bmax[2] = 100.0f;
        params.walkableHeight = 2.0f;
        params.walkableRadius = 0.5f;
        params.walkableClimb = 1.0f;
        params.cs = 1.0f;
        params.ch = 1.0f;
        params.buildBvTree = true;

        unsigned char* navData = nullptr;
        int navDataSize = 0;
        if (!dtCreateNavMeshData(&params, &navData, &navDataSize))
            return false;

        MmapTileHeader header{};
        header.size = static_cast<uint32>(navDataSize);

        std::ofstream tileFile(root / "mmaps" / "0000000.mmtile", std::ios::binary);
        if (!tileFile)
        {
            dtFree(navData);
            return false;
        }

        tileFile.write(reinterpret_cast<char const*>(&header), sizeof(header));
        tileFile.write(reinterpret_cast<char const*>(navData), navDataSize);
        tileFile.close();
        dtFree(navData);
        return true;
    }

    class PrePathedChargeTest : public ::testing::Test
    {
    protected:
        static void SetUpTestSuite()
        {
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
            TestMap::EnsureDBC();

            if (!sMovementGeneratorRegistry->HasItem(IDLE_MOTION_TYPE))
                (new IdleMovementFactory())->RegisterSelf();

            _dataDir = std::filesystem::temp_directory_path() /
                ("ac_prepathed_charge_" + std::to_string(rand32()));
            ASSERT_TRUE(WriteCorridorMMap(_dataDir));
            _dataPathStr = _dataDir.string() + "/";

            _originalWorld = sWorld.release();
            _worldMock = new NiceMock<WorldMock>();
            sWorld.reset(_worldMock);

            static std::string emptyString;
            ON_CALL(*_worldMock, GetDataPath()).WillByDefault(ReturnRef(_dataPathStr));
            ON_CALL(*_worldMock, GetRealmName()).WillByDefault(ReturnRef(emptyString));
            ON_CALL(*_worldMock, GetDefaultDbcLocale()).WillByDefault(Return(LOCALE_enUS));
            ON_CALL(*_worldMock, getBoolConfig(_)).WillByDefault(Return(false));
            ON_CALL(*_worldMock, getBoolConfig(CONFIG_ENABLE_MMAPS)).WillByDefault(Return(true));
            ON_CALL(*_worldMock, getIntConfig(_)).WillByDefault(Return(0));
            ON_CALL(*_worldMock, getFloatConfig(_)).WillByDefault(Return(0.0f));
            ON_CALL(*_worldMock, getFloatConfig(AnyRate())).WillByDefault(Return(1.0f));
            ON_CALL(*_worldMock, GetPlayerSecurityLimit()).WillByDefault(Return(SEC_PLAYER));

            _map = std::make_unique<TestMap>();
            ASSERT_NE(_map->GetMapCollisionData().GetMMapData().GetNavMesh(), nullptr);
            ASSERT_EQ(_map->GetMapCollisionData().LoadMMapTile(0, 0), MMAP::MMAP_LOAD_RESULT_OK);

            _creature = std::make_unique<ChargeCaptureCreature>();
            _creature->ForceInitValues(9860, 18582);
            _creature->SetTestMap(_map.get());
            _creature->SetInWorld(true);
            _creature->SetAlive(true);
            _creature->SetPhase(1);
            _creature->SetNativeDisplayId(TEST_DISPLAY_ID);
            _creature->Relocate(5.0f, 10.0f, 0.0f, 0.0f);
            _creature->AIM_Initialize(new MovementInformSpyAI(_creature.get(), _informs));
            _creature->GetMotionMaster()->MoveIdle();
            _creature->ClearSent();
        }

        void TearDown() override
        {
            if (_creature)
                _creature->SetInWorld(false);

            _creature.reset();
            _map.reset();

            if (_worldMock)
            {
                IWorld* currentWorld = sWorld.release();
                delete currentWorld;
                _worldMock = nullptr;
                sWorld.reset(_originalWorld);
                _originalWorld = nullptr;
            }

            std::error_code ec;
            std::filesystem::remove_all(_dataDir, ec);
        }

        std::filesystem::path _dataDir;
        std::string _dataPathStr;
        IWorld* _originalWorld = nullptr;
        NiceMock<WorldMock>* _worldMock = nullptr;
        std::unique_ptr<TestMap> _map;
        std::unique_ptr<ChargeCaptureCreature> _creature;
        std::vector<std::pair<uint32, uint32>> _informs;
    };
}

TEST_F(PrePathedChargeTest, PrePathedChargeSendsSingleMonsterMoveWithGeneratedWaypoints)
{
    PathGenerator path(_creature.get());
    ASSERT_TRUE(path.CalculatePath(45.0f, 10.0f, 0.0f));
    ASSERT_EQ(path.GetPathType(), PATHFIND_NORMAL);
    ASSERT_GT(path.GetPath().size(), 2u);

    _creature->GetMotionMaster()->MoveCharge(path, SPEED_CHARGE);

    std::vector<WorldPacket> const sent = _creature->SentWithOpcode(SMSG_MONSTER_MOVE);
    ASSERT_EQ(sent.size(), 1u);
    EXPECT_TRUE(_creature->HasUnitState(UNIT_STATE_CHARGING));

    DecodedMonsterMove const move = DecodeMonsterMove(sent.front());
    EXPECT_TRUE(move.readToEnd);
    EXPECT_EQ(move.moveType, 0u);

    Movement::PointsArray const& generated = path.GetPath();
    ASSERT_EQ(move.nodes.size(), generated.size() - 1);
    EXPECT_FLOAT_EQ(move.nodes.back().x, path.GetActualEndPosition().x);
    EXPECT_FLOAT_EQ(move.nodes.back().y, path.GetActualEndPosition().y);
    EXPECT_FLOAT_EQ(move.nodes.back().z, path.GetActualEndPosition().z);
    for (std::size_t i = 0; i + 1 < move.nodes.size(); ++i)
    {
        EXPECT_NEAR(move.nodes[i].x, generated[i + 1].x, 0.25f) << "waypoint " << i;
        EXPECT_NEAR(move.nodes[i].y, generated[i + 1].y, 0.25f) << "waypoint " << i;
        EXPECT_NEAR(move.nodes[i].z, generated[i + 1].z, 0.25f) << "waypoint " << i;
    }

    // Speed changes during a pre-pathed charge must not relaunch a second spline.
    _creature->GetMotionMaster()->propagateSpeedChange();
    _creature->Unit::Update(50);
    EXPECT_EQ(_creature->SentWithOpcode(SMSG_MONSTER_MOVE).size(), 1u);

    // Finishing the spline clears UNIT_STATE_CHARGING and fires MovementInform once with EVENT_CHARGE_PREPATH.
    int32 const remaining = _creature->movespline->Duration() + 100;
    _creature->Unit::Update(static_cast<uint32>(remaining));

    EXPECT_TRUE(_creature->movespline->Finalized());
    EXPECT_FALSE(_creature->HasUnitState(UNIT_STATE_CHARGING));
    ASSERT_EQ(_informs.size(), 1u);
    EXPECT_EQ(_informs.front().first, uint32(POINT_MOTION_TYPE));
    EXPECT_EQ(_informs.front().second, uint32(EVENT_CHARGE_PREPATH));
}

TEST_F(PrePathedChargeTest, PrePathedChargeWhileMovingSendsSingleMonsterMove)
{
    auto chaseTarget = std::make_unique<TestCreature>();
    chaseTarget->ForceInitValues(9861, 18583);
    chaseTarget->SetTestMap(_map.get());
    chaseTarget->SetInWorld(true);
    chaseTarget->SetAlive(true);
    chaseTarget->SetPhase(1);
    chaseTarget->SetNativeDisplayId(TEST_DISPLAY_ID);
    chaseTarget->Relocate(5.0f, 18.0f, 0.0f, 0.0f);

    _creature->GetMotionMaster()->MoveChase(chaseTarget.get());

    Movement::MoveSplineInit runInit(_creature.get());
    runInit.MoveTo(5.0f, 18.0f, 0.0f, false);
    runInit.SetVelocity(7.0f);
    ASSERT_GT(runInit.Launch(), 0);
    _creature->AddUnitState(UNIT_STATE_CHASE_MOVE);
    _creature->ClearSent();

    PathGenerator path(_creature.get());
    ASSERT_TRUE(path.CalculatePath(45.0f, 10.0f, 0.0f));
    ASSERT_GT(path.GetPath().size(), 2u);

    _creature->GetMotionMaster()->MoveCharge(path, SPEED_CHARGE);

    std::vector<WorldPacket> const sent = _creature->SentWithOpcode(SMSG_MONSTER_MOVE);
    ASSERT_EQ(sent.size(), 1u);
    EXPECT_FALSE(_creature->HasUnitState(UNIT_STATE_CHASE_MOVE));

    DecodedMonsterMove const move = DecodeMonsterMove(sent.front());
    EXPECT_TRUE(move.readToEnd);
    EXPECT_EQ(move.moveType, 0u);
    ASSERT_FALSE(move.nodes.empty());
    EXPECT_FLOAT_EQ(move.nodes.back().x, path.GetActualEndPosition().x);
    EXPECT_FLOAT_EQ(move.nodes.back().y, path.GetActualEndPosition().y);
    EXPECT_FLOAT_EQ(move.nodes.back().z, path.GetActualEndPosition().z);

    int32 const remaining = _creature->movespline->Duration() + 100;
    _creature->Unit::Update(static_cast<uint32>(remaining));

    EXPECT_TRUE(_creature->movespline->Finalized());
    EXPECT_FALSE(_creature->HasUnitState(UNIT_STATE_CHARGING));
    EXPECT_FALSE(_creature->HasUnitState(UNIT_STATE_CHASE_MOVE));

    _creature->GetMotionMaster()->Clear();
}

TEST_F(PrePathedChargeTest, RootedPrePathedChargeStillChargesAndKeepsChargingState)
{
    _creature->AddUnitState(UNIT_STATE_ROOT);
    PathGenerator path(_creature.get());
    ASSERT_TRUE(path.CalculatePath(45.0f, 10.0f, 0.0f));

    _creature->GetMotionMaster()->MoveCharge(path, SPEED_CHARGE);

    EXPECT_EQ(_creature->SentWithOpcode(SMSG_MONSTER_MOVE).size(), 1u);
    EXPECT_TRUE(_creature->HasUnitState(UNIT_STATE_CHARGING));
    EXPECT_FALSE(_creature->movespline->Finalized());

    // While UNIT_STATE_CHARGING is active, DoUpdate must not stop the spline because of UNIT_STATE_ROOT.
    _creature->GetMotionMaster()->UpdateMotion(50);

    EXPECT_FALSE(_creature->movespline->Finalized());
    EXPECT_EQ(_creature->SentWithOpcode(SMSG_MONSTER_MOVE).size(), 1u);

    // Once the spline ends, the charge must finish even while still rooted.
    int32 const remaining = _creature->movespline->Duration() + 100;
    _creature->Unit::Update(static_cast<uint32>(remaining));

    EXPECT_TRUE(_creature->movespline->Finalized());
    EXPECT_TRUE(_creature->HasUnitState(UNIT_STATE_ROOT));
    EXPECT_FALSE(_creature->HasUnitState(UNIT_STATE_CHARGING));
    EXPECT_FALSE(_creature->HasUnitState(UNIT_STATE_ROAMING | UNIT_STATE_ROAMING_MOVE));
    EXPECT_EQ(_creature->SentWithOpcode(SMSG_MONSTER_MOVE).size(), 1u);
    ASSERT_EQ(_informs.size(), 1u);
    EXPECT_EQ(_informs.front().first, uint32(POINT_MOTION_TYPE));
    EXPECT_EQ(_informs.front().second, uint32(EVENT_CHARGE_PREPATH));
}
