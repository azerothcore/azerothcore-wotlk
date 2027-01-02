/*
 * This file is part of the AzerothCore Project. See AUTHORS file for Copyright information
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the
 * Free Software Foundation; either version 2 of the License, or (at your
 * option) any later version.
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
#include "AreaDefines.h"
#include "BoundingIntervalHierarchy.h"
#include "DBCEnums.h"
#include "DBCStores.h"
#include "DBCStructure.h"
#include "Define.h"
#include "DetourNavMesh.h"
#include "DynamicMMapTileBuilder.h"
#include "GameObject.h"
#include "GameObjectData.h"
#include "GameObjectModel.h"
#include "GridDefines.h"
#include "GridTerrainLoader.h"
#include "Map.h"
#include "MapCollisionData.h"
#include "MapDefines.h"
#include "ModelInstance.h"
#include "Object.h"
#include "ObjectGuid.h"
#include "PathGenerator.h"
#include "Random.h"
#include "SharedDefines.h"
#include "StringFormat.h"
#include "TerrainBuilder.h"
#include "TestCreature.h"
#include "TestMap.h"
#include "TileBuilder.h"
#include "UpdateFields.h"
#include "VMapDefinitions.h"
#include "World.h"
#include "WorldConfig.h"
#include "WorldMock.h"
#include "WorldModel.h"
#include "IntegrationTestFixture.h"
#include "gtest/gtest.h"
#include <G3D/AABox.h>
#include <G3D/Quat.h>
#include <G3D/Vector3.h>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <memory>
#include <optional>
#include <string>
#include <system_error>
#include <thread>
#include <vector>

namespace
{
    constexpr uint32 TEST_CREATURE_DISPLAY_ID = 99242;
    constexpr uint32 BRIDGE_DISPLAY_ID = 4000000501u;
    constexpr uint32 ASYM_BRIDGE_DISPLAY_ID = 4000000503u;
    constexpr uint32 UNLISTED_MAP_ID = MAP_UTGARDE_KEEP;
    constexpr uint32 TEST_GRID_X = 31;
    constexpr uint32 TEST_GRID_Y = 31;

    template<typename T>
    void WriteBinary(std::ofstream& out, T const& value)
    {
        out.write(reinterpret_cast<char const*>(&value), sizeof(value));
    }

    void EnsureTestModelData()
    {
        if (sCreatureModelDataStore.LookupEntry(TEST_CREATURE_DISPLAY_ID))
            return;

        auto* model = new CreatureModelDataEntry{};
        model->Id = TEST_CREATURE_DISPLAY_ID;
        model->Scale = 1.0f;
        model->CollisionWidth = 1.0f;
        model->CollisionHeight = 2.0f;
        sCreatureModelDataStore.SetEntry(TEST_CREATURE_DISPLAY_ID, model);

        auto* display = new CreatureDisplayInfoEntry{};
        display->Displayid = TEST_CREATURE_DISPLAY_ID;
        display->ModelId = TEST_CREATURE_DISPLAY_ID;
        display->scale = 1.0f;
        sCreatureDisplayInfoStore.SetEntry(TEST_CREATURE_DISPLAY_ID, display);
    }

    struct BridgeOwnerState
    {
        uint32 DisplayId{BRIDGE_DISPLAY_ID};
        uint32 PhaseMask{1};
        G3D::Vector3 Position{ 265.0f, 265.0f, 0.0f };
        float Orientation{0.0f};
        G3D::Quat Rotation;
        float Scale{1.0f};
    };

    class TestBridgeOwner : public GameObjectModelOwnerBase
    {
    public:
        explicit TestBridgeOwner(BridgeOwnerState* state) : _state(state) { }

        bool IsSpawned() const override { return true; }
        uint32 GetDisplayId() const override { return _state->DisplayId; }
        uint32 GetPhaseMask() const override { return _state->PhaseMask; }
        G3D::Vector3 GetPosition() const override { return _state->Position; }
        float GetOrientation() const override { return _state->Orientation; }
        G3D::Quat GetRotation() const override { return _state->Rotation; }
        float GetScale() const override { return _state->Scale; }
        void DebugVisualizeCorner(G3D::Vector3 const& /*corner*/) const override { }

    private:
        BridgeOwnerState* _state;
    };

    class TestTrapdoorGameObject : public GameObject
    {
    public:
        ~TestTrapdoorGameObject() override
        {
            if (IsInWorld())
                RemoveFromWorld();
        }

        // Map::Update must not run the object's AI here
        void Update(uint32 /*diff*/) override { }

        void InitTrapdoor(ObjectGuid::LowType guidLow, GameObjectTemplate const* goInfo, Map* map)
        {
            Object::_Create(guidLow, goInfo->entry, HighGuid::GameObject);
            m_goInfo = goInfo;
            Relocate(265.0f, 265.0f, 0.0f, 0.0f);
            SetPhaseMask(1, false);
            SetEntry(goInfo->entry);
            SetGoType(GameobjectTypes(goInfo->type));
            SetGoState(GO_STATE_READY);
            SetWorldRotation(G3D::Quat());
            SetObjectScale(1.0f);
            SetUInt32Value(GAMEOBJECT_DISPLAYID, goInfo->displayId);
            SetMap(map);
            m_model = CreateModel();
        }
    };

    MmapTileRecastConfig MakeFastRecastConfig()
    {
        MmapTileRecastConfig cfg{};
        cfg.walkableSlopeAngle = 60.0f;
        cfg.walkableRadius = 1;
        cfg.walkableHeight = 2;
        cfg.walkableClimb = 2;
        cfg.vertexPerMapEdge = 128;
        cfg.vertexPerTileEdge = 128;
        cfg.tilesPerMapEdge = 1;
        cfg.baseUnitDim = MMAP::GRID_SIZE / 128.0f;
        cfg.cellSizeHorizontal = cfg.baseUnitDim;
        cfg.cellSizeVertical = cfg.baseUnitDim;
        cfg.maxSimplificationError = 1.8f;
        return cfg;
    }

    // Writes two static platforms (WoW X=[20,220] and X=[310,510], Y=[20,510], Z=0)
    // and an M2 bridge model spanning X=[-65,+65], Y=[-145,+145] in local space.
    bool WriteSyntheticWorldData(std::filesystem::path const& root, uint32 mapId)
    {
        std::filesystem::create_directories(root / "vmaps");
        std::filesystem::create_directories(root / "mmaps");
        std::string const vmapsDir = (root / "vmaps").generic_string() + "/";

        // Static platforms (WMO, stored in mirrored coordinates so TerrainBuilder::transform places them in +X/+Y).
        std::vector<G3D::Vector3> platformVerts = {
            G3D::Vector3(-220.0f, -510.0f, 0.0f),
            G3D::Vector3( -20.0f, -510.0f, 0.0f),
            G3D::Vector3( -20.0f,  -20.0f, 0.0f),
            G3D::Vector3(-220.0f,  -20.0f, 0.0f),
            G3D::Vector3(-510.0f, -510.0f, 0.0f),
            G3D::Vector3(-310.0f, -510.0f, 0.0f),
            G3D::Vector3(-310.0f,  -20.0f, 0.0f),
            G3D::Vector3(-510.0f,  -20.0f, 0.0f)
        };
        std::vector<VMAP::MeshTriangle> platformTris = {
            VMAP::MeshTriangle(0, 1, 2),
            VMAP::MeshTriangle(0, 2, 3),
            VMAP::MeshTriangle(4, 5, 6),
            VMAP::MeshTriangle(4, 6, 7)
        };
        G3D::AABox const platformBound(G3D::Vector3(-510.0f, -510.0f, -0.5f), G3D::Vector3(-20.0f, -20.0f, 0.5f));
        std::vector<VMAP::GroupModel> platformGroups = { VMAP::GroupModel(0x8, 1, platformBound) };
        platformGroups.front().setMeshData(platformVerts, platformTris);

        VMAP::WorldModel platformModel;
        platformModel.setGroupModels(platformGroups);
        if (!platformModel.writeFile(vmapsDir + "test_dyn_platforms.vmo"))
            return false;

        // Non-tiled vmtree with the static platforms as a single global spawn.
        VMAP::ModelSpawn spawn;
        spawn.flags = VMAP::MOD_WORLDSPAWN | VMAP::MOD_HAS_BOUND;
        spawn.adtId = 0;
        spawn.ID = 1;
        spawn.iPos = G3D::Vector3(32.0f * MMAP::GRID_SIZE, 32.0f * MMAP::GRID_SIZE, 0.0f);
        spawn.iRot = G3D::Vector3::zero();
        spawn.iScale = 1.0f;
        spawn.iBound = G3D::AABox(spawn.iPos + platformBound.low(), spawn.iPos + platformBound.high());
        spawn.name = "test_dyn_platforms";

        std::vector<VMAP::ModelSpawn> spawns = { spawn };
        auto getSpawnBounds = [](VMAP::ModelSpawn const& s, G3D::AABox& out) { out = s.GetBounds(); };
        BIH tree;
        tree.build(spawns, getSpawnBounds);

        FILE* vmtree = std::fopen((vmapsDir + Acore::StringFormat("{:03}.vmtree", mapId)).c_str(), "wb");
        if (!vmtree)
            return false;

        char const tiled = 0;
        bool ok = std::fwrite(VMAP::VMAP_MAGIC, 1, 8, vmtree) == 8 &&
                  std::fwrite(&tiled, 1, 1, vmtree) == 1 &&
                  std::fwrite("NODE", 1, 4, vmtree) == 4 &&
                  tree.writeToFile(vmtree) &&
                  std::fwrite("GOBJ", 1, 4, vmtree) == 4 &&
                  VMAP::ModelSpawn::writeToFile(vmtree, spawn);
        std::fclose(vmtree);
        if (!ok)
            return false;

        // M2 bridge deck (reversed triangle winding so M2 flip produces upward walkable normals).
        std::vector<G3D::Vector3> bridgeVerts = {
            G3D::Vector3(-65.0f, -145.0f, 0.0f),
            G3D::Vector3( 65.0f, -145.0f, 0.0f),
            G3D::Vector3( 65.0f,  145.0f, 0.0f),
            G3D::Vector3(-65.0f,  145.0f, 0.0f)
        };
        std::vector<VMAP::MeshTriangle> bridgeTris = {
            VMAP::MeshTriangle(0, 2, 1),
            VMAP::MeshTriangle(0, 3, 2)
        };
        G3D::AABox const bridgeBound(G3D::Vector3(-65.0f, -145.0f, -0.5f), G3D::Vector3(65.0f, 145.0f, 0.5f));
        std::vector<VMAP::GroupModel> bridgeGroups = { VMAP::GroupModel(0, 0, bridgeBound) };
        bridgeGroups.front().setMeshData(bridgeVerts, bridgeTris);

        VMAP::WorldModel bridgeModel;
        bridgeModel.setGroupModels(bridgeGroups);
        if (!bridgeModel.writeFile(vmapsDir + "test_dyn_bridge.vmo"))
            return false;

        // Asymmetric M2 bridge deck spanning local X=[-45,+45], Y=[0,+130] (not centered on local origin).
        std::vector<G3D::Vector3> asymVerts = {
            G3D::Vector3(-45.0f,   0.0f, 0.0f),
            G3D::Vector3( 45.0f,   0.0f, 0.0f),
            G3D::Vector3( 45.0f, 130.0f, 0.0f),
            G3D::Vector3(-45.0f, 130.0f, 0.0f)
        };
        std::vector<VMAP::MeshTriangle> asymTris = {
            VMAP::MeshTriangle(0, 2, 1),
            VMAP::MeshTriangle(0, 3, 2)
        };
        G3D::AABox const asymBound(G3D::Vector3(-45.0f, 0.0f, -0.5f), G3D::Vector3(45.0f, 130.0f, 0.5f));
        std::vector<VMAP::GroupModel> asymGroups = { VMAP::GroupModel(0, 0, asymBound) };
        asymGroups.front().setMeshData(asymVerts, asymTris);

        VMAP::WorldModel asymModel;
        asymModel.setGroupModels(asymGroups);
        if (!asymModel.writeFile(vmapsDir + "test_dyn_bridge_asym.vmo"))
            return false;

        std::ofstream dtree(vmapsDir + VMAP::GAMEOBJECT_MODELS, std::ios::binary);
        if (!dtree)
            return false;

        std::string const bridgeName = "test_dyn_bridge";
        dtree.write(VMAP::VMAP_MAGIC, 8);
        WriteBinary(dtree, BRIDGE_DISPLAY_ID);
        WriteBinary(dtree, uint8(0));
        WriteBinary(dtree, uint32(bridgeName.size()));
        dtree << bridgeName;
        WriteBinary(dtree, bridgeBound.low());
        WriteBinary(dtree, bridgeBound.high());

        std::string const asymName = "test_dyn_bridge_asym";
        WriteBinary(dtree, ASYM_BRIDGE_DISPLAY_ID);
        WriteBinary(dtree, uint8(0));
        WriteBinary(dtree, uint32(asymName.size()));
        dtree << asymName;
        WriteBinary(dtree, asymBound.low());
        WriteBinary(dtree, asymBound.high());
        dtree.close();
        if (!dtree)
            return false;

        // Build initial static mmtile (platforms only, no bridge) using the shared TileBuilder.
        dtNavMeshParams navParams{};
        navParams.orig[0] = 0.0f;
        navParams.orig[1] = 0.0f;
        navParams.orig[2] = 0.0f;
        navParams.tileWidth = MMAP::GRID_SIZE;
        navParams.tileHeight = MMAP::GRID_SIZE;
        navParams.maxTiles = 4;
        navParams.maxPolys = 4096;

        std::ofstream mapFile(root / "mmaps" / Acore::StringFormat("{:03}.mmap", mapId), std::ios::binary);
        if (!mapFile)
            return false;

        mapFile.write(reinterpret_cast<char const*>(&navParams), sizeof(navParams));
        mapFile.close();

        MMAP::TerrainBuilder terrainBuilder(root.generic_string(), true);
        MMAP::MeshData meshData;
        if (!terrainBuilder.loadVMap(mapId, TEST_GRID_X, TEST_GRID_Y, meshData))
            return false;

        MMAP::TerrainBuilder::cleanVertices(meshData.solidVerts, meshData.solidTris);

        float bmin[3];
        float bmax[3];
        MMAP::TileBuilder::GetTileBounds(TEST_GRID_Y, TEST_GRID_X,
                                         meshData.solidVerts.getCArray(),
                                         meshData.solidVerts.size() / 3,
                                         bmin, bmax);

        MmapTileRecastConfig const cfg = MakeFastRecastConfig();
        MMAP::TileBuilder tileBuilder;
        MMAP::TileResult const staticTile = tileBuilder.BuildMoveMapTile(
            mapId, TEST_GRID_Y, TEST_GRID_X, meshData, bmin, bmax, cfg, &navParams);
        if (!staticTile.data || staticTile.size <= 0)
            return false;

        MmapTileHeader header{};
        header.usesLiquids = 0;
        header.size = static_cast<uint32>(staticTile.size);
        header.recastConfig = cfg;

        std::ofstream tileFile(
            root / "mmaps" / Acore::StringFormat("{:03}{:02}{:02}.mmtile", mapId, TEST_GRID_X, TEST_GRID_Y),
            std::ios::binary);
        if (!tileFile)
            return false;

        tileFile.write(reinterpret_cast<char const*>(&header), sizeof(header));
        tileFile.write(reinterpret_cast<char const*>(staticTile.data.get()), staticTile.size);
        return tileFile.good();
    }

    bool WaitForTileSwap(Map& map, dtTileRef& trackedRef, uint32 timeoutMs = 60000)
    {
        dtNavMesh const* navMesh = map.GetMapCollisionData().GetMMapData().GetNavMesh();
        if (!navMesh)
            return false;

        auto const deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(timeoutMs);
        while (std::chrono::steady_clock::now() < deadline)
        {
            map.Update(50, 0);
            dtTileRef const currentRef = navMesh->getTileRefAt(0, 0, 0);
            if (currentRef != 0 && currentRef != trackedRef)
            {
                trackedRef = currentRef;
                return true;
            }

            std::this_thread::sleep_for(std::chrono::milliseconds(5));
        }

        return false;
    }

    class DynamicMMapTileBuilderTest : public ::testing::Test
    {
    protected:
        void SetUp() override
        {
            MMAP::DynamicTileBuilder::Shutdown();
            TestMap::EnsureDBC();
            EnsureTestModelData();

            SaveAndInstallMapEntry(MAP_GUNDRAK, MAP_INSTANCE, _savedGundrak);
            SaveAndInstallMapEntry(UNLISTED_MAP_ID, MAP_INSTANCE, _savedUnlisted);

            _dataDir = std::filesystem::temp_directory_path() /
                ("ac_dyn_mmap_test_" + std::to_string(rand32()));
            _dataPathStr = _dataDir.generic_string() + "/";

            ASSERT_TRUE(WriteSyntheticWorldData(_dataDir, MAP_GUNDRAK));
            ASSERT_TRUE(WriteSyntheticWorldData(_dataDir, UNLISTED_MAP_ID));
            LoadGameObjectModelList(_dataPathStr);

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

            GridTerrainLoader::ResetTileCache();
        }

        void TearDown() override
        {
            MMAP::DynamicTileBuilder::Shutdown();
            GridTerrainLoader::ResetTileCache();

            if (_worldMock)
            {
                IWorld* currentWorld = sWorld.release();
                delete currentWorld;
                _worldMock = nullptr;
                sWorld.reset(_originalWorld);
                _originalWorld = nullptr;
            }

            RestoreMapEntry(UNLISTED_MAP_ID, _savedUnlisted);
            RestoreMapEntry(MAP_GUNDRAK, _savedGundrak);

            std::error_code ec;
            std::filesystem::remove_all(_dataDir, ec);
        }

        std::unique_ptr<GameObjectModel> CreateBridgeModel(BridgeOwnerState* state) const
        {
            std::unique_ptr<GameObjectModel> model(
                GameObjectModel::Create(std::make_unique<TestBridgeOwner>(state), _dataPathStr));
            if (model)
                model->IncludeInNavMesh(true);

            return model;
        }

        std::filesystem::path _dataDir;
        std::string _dataPathStr;
        NiceMock<WorldMock>* _worldMock{nullptr};

    private:
        static void SaveAndInstallMapEntry(uint32 mapId, uint32 mapType, std::optional<MapEntry>& saved)
        {
            if (MapEntry const* existing = sMapStore.LookupEntry(mapId))
                saved = *existing;

            auto* entry = new MapEntry{};
            entry->MapID = mapId;
            entry->map_type = mapType;
            entry->entrance_map = -1;
            sMapStore.SetEntry(mapId, entry);
        }

        static void RestoreMapEntry(uint32 mapId, std::optional<MapEntry> const& saved)
        {
            sMapStore.SetEntry(mapId, saved.has_value() ? new MapEntry(*saved) : nullptr);
        }

        IWorld* _originalWorld{nullptr};
        std::optional<MapEntry> _savedGundrak;
        std::optional<MapEntry> _savedUnlisted;
    };
}

TEST_F(DynamicMMapTileBuilderTest, RebuildConnectsAndDisconnectsBridgeOnMapUpdate)
{
    Map parent(MAP_GUNDRAK, 0, DUNGEON_DIFFICULTY_NORMAL, nullptr);
    Map instance(MAP_GUNDRAK, 1, DUNGEON_DIFFICULTY_NORMAL, &parent);
    instance.EnsureGridCreated(GridCoord(TEST_GRID_X, TEST_GRID_Y));

    dtNavMesh const* navMesh = instance.GetMapCollisionData().GetMMapData().GetNavMesh();
    ASSERT_NE(navMesh, nullptr);
    dtTileRef tileRef = navMesh->getTileRefAt(0, 0, 0);
    ASSERT_NE(tileRef, 0u);

    auto unit = std::make_unique<TestCreature>();
    unit->ForceInitValues(20, 12350);
    unit->SetTestMap(&instance);
    unit->SetInWorld(true);
    unit->SetAlive(true);
    unit->SetPhase(1);
    unit->SetNativeDisplayId(TEST_CREATURE_DISPLAY_ID);
    unit->Relocate(160.0f, 265.0f, 0.0f, 0.0f);

    // Keep the crossing under PathGenerator's smooth-path length cap (73 * 4y = 292y).
    // Before bridge is enabled, the east platform at X=370 is unreachable across the gap.
    PathGenerator path(unit.get());
    PathGenerator straightPath(unit.get());
    straightPath.SetUseStraightPath(true);

    ASSERT_TRUE(path.CalculatePath(370.0f, 265.0f, 0.0f));
    EXPECT_EQ(path.GetPathType(), PATHFIND_INCOMPLETE);
    ASSERT_TRUE(straightPath.CalculatePath(370.0f, 265.0f, 0.0f));
    EXPECT_EQ(straightPath.GetPathType(), PATHFIND_INCOMPLETE);
    EXPECT_LT(straightPath.GetActualEndPosition().x, 230.0f);

    // Insert enabled M2 bridge and request rebuild.
    BridgeOwnerState bridgeState;
    std::unique_ptr<GameObjectModel> bridge = CreateBridgeModel(&bridgeState);
    ASSERT_NE(bridge, nullptr);

    instance.InsertGameObjectModel(*bridge);
    instance.RequestRebuildNavMeshOnGameObjectModelChange(*bridge);

    ASSERT_TRUE(WaitForTileSwap(instance, tileRef));

    ASSERT_TRUE(path.CalculatePath(370.0f, 265.0f, 0.0f));
    EXPECT_EQ(path.GetPathType(), PATHFIND_NORMAL);
    EXPECT_NEAR(path.GetActualEndPosition().x, 370.0f, 5.0f);
    ASSERT_TRUE(straightPath.CalculatePath(370.0f, 265.0f, 0.0f));
    EXPECT_EQ(straightPath.GetPathType(), PATHFIND_NORMAL);
    EXPECT_NEAR(straightPath.GetActualEndPosition().x, 370.0f, 5.0f);

    // Disabling collision removes the bridge from the rebuilt tile.
    bridge->disable();
    instance.RequestRebuildNavMeshOnGameObjectModelChange(*bridge);
    ASSERT_TRUE(WaitForTileSwap(instance, tileRef));

    ASSERT_TRUE(path.CalculatePath(370.0f, 265.0f, 0.0f));
    EXPECT_EQ(path.GetPathType(), PATHFIND_INCOMPLETE);
    ASSERT_TRUE(straightPath.CalculatePath(370.0f, 265.0f, 0.0f));
    EXPECT_EQ(straightPath.GetPathType(), PATHFIND_INCOMPLETE);
    EXPECT_LT(straightPath.GetActualEndPosition().x, 230.0f);

    instance.RemoveGameObjectModel(*bridge);
    unit->RemoveFromWorld();
}

TEST_F(DynamicMMapTileBuilderTest, CacheReusesAcrossInstancesAndHandlesDestroyedMap)
{
    Map parent(MAP_GUNDRAK, 0, DUNGEON_DIFFICULTY_NORMAL, nullptr);
    Map instanceA(MAP_GUNDRAK, 1, DUNGEON_DIFFICULTY_NORMAL, &parent);
    instanceA.EnsureGridCreated(GridCoord(TEST_GRID_X, TEST_GRID_Y));

    dtNavMesh const* meshA = instanceA.GetMapCollisionData().GetMMapData().GetNavMesh();
    ASSERT_NE(meshA, nullptr);
    dtTileRef refA = meshA->getTileRefAt(0, 0, 0);
    ASSERT_NE(refA, 0u);

    BridgeOwnerState stateA;
    std::unique_ptr<GameObjectModel> bridgeA = CreateBridgeModel(&stateA);
    ASSERT_NE(bridgeA, nullptr);
    instanceA.InsertGameObjectModel(*bridgeA);

    // Duplicate requests in the same tick coalesce into one tile build.
    for (int i = 0; i < 5; ++i)
        instanceA.RequestRebuildNavMeshOnGameObjectModelChange(*bridgeA);

    ASSERT_TRUE(WaitForTileSwap(instanceA, refA));

    // A second Gundrak instance with the same cached model hits the cache and swaps on the first Update.
    Map instanceB(MAP_GUNDRAK, 2, DUNGEON_DIFFICULTY_NORMAL, &parent);
    instanceB.EnsureGridCreated(GridCoord(TEST_GRID_X, TEST_GRID_Y));

    dtNavMesh const* meshB = instanceB.GetMapCollisionData().GetMMapData().GetNavMesh();
    ASSERT_NE(meshB, nullptr);
    dtTileRef refB = meshB->getTileRefAt(0, 0, 0);
    ASSERT_NE(refB, 0u);

    BridgeOwnerState stateB;
    stateB.Position.z = -0.0f;
    std::unique_ptr<GameObjectModel> bridgeB = CreateBridgeModel(&stateB);
    ASSERT_NE(bridgeB, nullptr);
    instanceB.InsertGameObjectModel(*bridgeB);
    // Changing live owner state without refreshing GameObjectModel must not alter the cache key.
    stateB.DisplayId = BRIDGE_DISPLAY_ID + 1;
    instanceB.RequestRebuildNavMeshOnGameObjectModelChange(*bridgeB);

    instanceB.Update(50, 0);
    EXPECT_NE(meshB->getTileRefAt(0, 0, 0), refB);
    stateB.DisplayId = BRIDGE_DISPLAY_ID;

    // Prepare tempInstance before queuing blocker builds so its build is still queued when destroyed.
    auto tempInstance = std::make_unique<Map>(MAP_GUNDRAK, 3, DUNGEON_DIFFICULTY_NORMAL, &parent);
    tempInstance->EnsureGridCreated(GridCoord(TEST_GRID_X, TEST_GRID_Y));
    dtNavMesh const* tempMesh = tempInstance->GetMapCollisionData().GetMMapData().GetNavMesh();
    ASSERT_NE(tempMesh, nullptr);
    dtTileRef const tempRef = tempMesh->getTileRefAt(0, 0, 0);
    ASSERT_NE(tempRef, 0u);

    BridgeOwnerState tempState;
    tempState.Position.x = 266.0f;
    std::unique_ptr<GameObjectModel> tempBridge = CreateBridgeModel(&tempState);
    ASSERT_NE(tempBridge, nullptr);
    tempInstance->InsertGameObjectModel(*tempBridge);
    tempInstance->RequestRebuildNavMeshOnGameObjectModelChange(*tempBridge);

    instanceA.RemoveGameObjectModel(*bridgeA);
    stateA.Position.x = 268.0f;
    ASSERT_TRUE(bridgeA->UpdatePosition());
    instanceA.InsertGameObjectModel(*bridgeA);
    instanceA.RequestRebuildNavMeshOnGameObjectModelChange(*bridgeA);

    instanceB.RemoveGameObjectModel(*bridgeB);
    stateB.Position.x = 269.0f;
    ASSERT_TRUE(bridgeB->UpdatePosition());
    instanceB.InsertGameObjectModel(*bridgeB);
    instanceB.RequestRebuildNavMeshOnGameObjectModelChange(*bridgeB);

    // Push two uncached builds ahead of tempInstance on the single FIFO worker, then destroy tempInstance.
    instanceA.Update(50, 0);
    instanceB.Update(50, 0);
    tempInstance->Update(50, 0);
    ASSERT_EQ(tempMesh->getTileRefAt(0, 0, 0), tempRef);
    tempInstance->RemoveGameObjectModel(*tempBridge);
    tempInstance.reset();

    // Waiting on a newer uncached build on instanceA proves the FIFO worker finished tempInstance's build cleanly.
    refA = meshA->getTileRefAt(0, 0, 0);
    instanceA.RemoveGameObjectModel(*bridgeA);
    stateA.Position.x = 267.0f;
    ASSERT_TRUE(bridgeA->UpdatePosition());
    instanceA.InsertGameObjectModel(*bridgeA);
    instanceA.RequestRebuildNavMeshOnGameObjectModelChange(*bridgeA);
    ASSERT_TRUE(WaitForTileSwap(instanceA, refA));

    // Requesting tempInstance's state on instanceB hits the shared cache on the first Update.
    refB = meshB->getTileRefAt(0, 0, 0);
    instanceB.RemoveGameObjectModel(*bridgeB);
    stateB.Position.x = 266.0f;
    ASSERT_TRUE(bridgeB->UpdatePosition());
    instanceB.InsertGameObjectModel(*bridgeB);
    instanceB.RequestRebuildNavMeshOnGameObjectModelChange(*bridgeB);
    instanceB.Update(50, 0);
    EXPECT_NE(meshB->getTileRefAt(0, 0, 0), refB);

    instanceA.RemoveGameObjectModel(*bridgeA);
    instanceB.RemoveGameObjectModel(*bridgeB);
}

TEST_F(DynamicMMapTileBuilderTest, UnlistedMapAndDisabledMmapsDoNotRebuild)
{
    GameObjectTemplate trapdoorInfo{};
    trapdoorInfo.entry = 193188;
    trapdoorInfo.type = GAMEOBJECT_TYPE_TRAPDOOR;
    trapdoorInfo.displayId = BRIDGE_DISPLAY_ID;
    trapdoorInfo.size = 1.0f;

    BridgeOwnerState state;
    std::unique_ptr<GameObjectModel> bridge = CreateBridgeModel(&state);
    ASSERT_NE(bridge, nullptr);

    // Listed map opts trapdoors in only on the instance that owns its navmesh, not on the parent map.
    {
        Map gundrakParent(MAP_GUNDRAK, 0, DUNGEON_DIFFICULTY_NORMAL, nullptr);
        Map gundrakInstance(MAP_GUNDRAK, 1, DUNGEON_DIFFICULTY_NORMAL, &gundrakParent);
        EXPECT_FALSE(gundrakParent.HasDynamicNavMesh());
        EXPECT_TRUE(gundrakInstance.HasDynamicNavMesh());

        TestTrapdoorGameObject parentTrapdoor;
        parentTrapdoor.InitTrapdoor(1, &trapdoorInfo, &gundrakParent);
        ASSERT_NE(parentTrapdoor.m_model, nullptr);
        EXPECT_FALSE(parentTrapdoor.m_model->IsIncludedInNavMesh());

        TestTrapdoorGameObject instanceTrapdoor;
        instanceTrapdoor.InitTrapdoor(2, &trapdoorInfo, &gundrakInstance);
        ASSERT_NE(instanceTrapdoor.m_model, nullptr);
        EXPECT_TRUE(instanceTrapdoor.m_model->IsIncludedInNavMesh());
    }

    // Unlisted map with mmaps enabled does not opt trapdoors in or own/rebuild a navmesh.
    {
        Map unlistedParent(UNLISTED_MAP_ID, 0, DUNGEON_DIFFICULTY_NORMAL, nullptr);
        Map unlistedInstance(UNLISTED_MAP_ID, 1, DUNGEON_DIFFICULTY_NORMAL, &unlistedParent);
        unlistedInstance.EnsureGridCreated(GridCoord(TEST_GRID_X, TEST_GRID_Y));
        EXPECT_FALSE(unlistedInstance.GetMapCollisionData().OwnsNavMesh());
        EXPECT_FALSE(unlistedInstance.HasDynamicNavMesh());

        TestTrapdoorGameObject trapdoor;
        trapdoor.InitTrapdoor(2, &trapdoorInfo, &unlistedInstance);
        ASSERT_NE(trapdoor.m_model, nullptr);
        EXPECT_FALSE(trapdoor.m_model->IsIncludedInNavMesh());

        dtNavMesh const* unlistedMesh = unlistedInstance.GetMapCollisionData().GetMMapData().GetNavMesh();
        ASSERT_NE(unlistedMesh, nullptr);
        dtTileRef const unlistedRef = unlistedMesh->getTileRefAt(0, 0, 0);
        ASSERT_NE(unlistedRef, 0u);

        unlistedInstance.InsertGameObjectModel(*bridge);
        unlistedInstance.RequestRebuildNavMeshOnGameObjectModelChange(*bridge);
        unlistedInstance.Update(50, 0);
        EXPECT_EQ(unlistedMesh->getTileRefAt(0, 0, 0), unlistedRef);
        unlistedInstance.RemoveGameObjectModel(*bridge);
    }

    // Listed map with mmaps switched off does not opt trapdoors in or rebuild tiles.
    ON_CALL(*_worldMock, getBoolConfig(CONFIG_ENABLE_MMAPS)).WillByDefault(Return(false));
    {
        Map gundrakParent(MAP_GUNDRAK, 0, DUNGEON_DIFFICULTY_NORMAL, nullptr);
        Map gundrakInstance(MAP_GUNDRAK, 1, DUNGEON_DIFFICULTY_NORMAL, &gundrakParent);
        gundrakInstance.EnsureGridCreated(GridCoord(TEST_GRID_X, TEST_GRID_Y));
        EXPECT_FALSE(gundrakInstance.HasDynamicNavMesh());

        TestTrapdoorGameObject trapdoor;
        trapdoor.InitTrapdoor(3, &trapdoorInfo, &gundrakInstance);
        ASSERT_NE(trapdoor.m_model, nullptr);
        EXPECT_FALSE(trapdoor.m_model->IsIncludedInNavMesh());

        dtNavMesh const* gundrakMesh = gundrakInstance.GetMapCollisionData().GetMMapData().GetNavMesh();
        ASSERT_NE(gundrakMesh, nullptr);
        EXPECT_EQ(gundrakMesh->getTileAt(0, 0, 0), nullptr);

        gundrakInstance.InsertGameObjectModel(*bridge);
        gundrakInstance.RequestRebuildNavMeshOnGameObjectModelChange(*bridge);
        gundrakInstance.Update(50, 0);
        EXPECT_EQ(gundrakMesh->getTileAt(0, 0, 0), nullptr);
        gundrakInstance.RemoveGameObjectModel(*bridge);
    }
}

TEST_F(DynamicMMapTileBuilderTest, GameObjectLifecycleHooksDriveNavMeshRebuilds)
{
    Map parent(MAP_GUNDRAK, 0, DUNGEON_DIFFICULTY_NORMAL, nullptr);
    Map instance(MAP_GUNDRAK, 1, DUNGEON_DIFFICULTY_NORMAL, &parent);
    instance.EnsureGridCreated(GridCoord(TEST_GRID_X, TEST_GRID_Y));
    ASSERT_TRUE(instance.HasDynamicNavMesh());

    dtNavMesh const* navMesh = instance.GetMapCollisionData().GetMMapData().GetNavMesh();
    ASSERT_NE(navMesh, nullptr);
    dtTileRef tileRef = navMesh->getTileRefAt(0, 0, 0);
    ASSERT_NE(tileRef, 0u);

    auto unit = std::make_unique<TestCreature>();
    unit->ForceInitValues(21, 12351);
    unit->SetTestMap(&instance);
    unit->SetInWorld(true);
    unit->SetAlive(true);
    unit->SetPhase(1);
    unit->SetNativeDisplayId(TEST_CREATURE_DISPLAY_ID);
    unit->Relocate(160.0f, 265.0f, 0.0f, 0.0f);

    PathGenerator path(unit.get());
    ASSERT_TRUE(path.CalculatePath(370.0f, 265.0f, 0.0f));
    EXPECT_EQ(path.GetPathType(), PATHFIND_INCOMPLETE);

    GameObjectTemplate trapdoorInfo{};
    trapdoorInfo.entry = 193188;
    trapdoorInfo.type = GAMEOBJECT_TYPE_TRAPDOOR;
    trapdoorInfo.displayId = BRIDGE_DISPLAY_ID;
    trapdoorInfo.size = 1.0f;

    TestTrapdoorGameObject trapdoor;
    trapdoor.InitTrapdoor(10, &trapdoorInfo, &instance);
    ASSERT_NE(trapdoor.m_model, nullptr);
    ASSERT_TRUE(trapdoor.m_model->IsIncludedInNavMesh());

    // AddToWorld inserts and rebuilds the tile under an enabled trapdoor.
    trapdoor.AddToWorld();
    ASSERT_TRUE(WaitForTileSwap(instance, tileRef));
    ASSERT_TRUE(path.CalculatePath(370.0f, 265.0f, 0.0f));
    EXPECT_EQ(path.GetPathType(), PATHFIND_NORMAL);

    // EnableCollision toggles disconnect and reconnect the bridge.
    trapdoor.EnableCollision(false);
    ASSERT_TRUE(WaitForTileSwap(instance, tileRef));
    ASSERT_TRUE(path.CalculatePath(370.0f, 265.0f, 0.0f));
    EXPECT_EQ(path.GetPathType(), PATHFIND_INCOMPLETE);

    trapdoor.EnableCollision(true);
    ASSERT_TRUE(WaitForTileSwap(instance, tileRef));
    ASSERT_TRUE(path.CalculatePath(370.0f, 265.0f, 0.0f));
    EXPECT_EQ(path.GetPathType(), PATHFIND_NORMAL);

    // UpdateModelPosition rebuilds when the bridge moves off the gap and back.
    trapdoor.Relocate(420.0f, 265.0f, 0.0f, 0.0f);
    trapdoor.UpdateModelPosition();
    ASSERT_TRUE(WaitForTileSwap(instance, tileRef));
    ASSERT_TRUE(path.CalculatePath(370.0f, 265.0f, 0.0f));
    EXPECT_EQ(path.GetPathType(), PATHFIND_INCOMPLETE);

    trapdoor.Relocate(265.0f, 265.0f, 0.0f, 0.0f);
    trapdoor.UpdateModelPosition();
    ASSERT_TRUE(WaitForTileSwap(instance, tileRef));
    ASSERT_TRUE(path.CalculatePath(370.0f, 265.0f, 0.0f));
    EXPECT_EQ(path.GetPathType(), PATHFIND_NORMAL);

    // SetDisplayId (UpdateModel) rebuilds when removing and restoring the model.
    trapdoor.SetDisplayId(0);
    ASSERT_TRUE(WaitForTileSwap(instance, tileRef));
    ASSERT_TRUE(path.CalculatePath(370.0f, 265.0f, 0.0f));
    EXPECT_EQ(path.GetPathType(), PATHFIND_INCOMPLETE);

    trapdoor.SetDisplayId(BRIDGE_DISPLAY_ID);
    ASSERT_TRUE(WaitForTileSwap(instance, tileRef));
    ASSERT_TRUE(path.CalculatePath(370.0f, 265.0f, 0.0f));
    EXPECT_EQ(path.GetPathType(), PATHFIND_NORMAL);

    // RemoveFromWorld removes the bridge and rebuilds the tile back to disconnected.
    trapdoor.RemoveFromWorld();
    ASSERT_TRUE(WaitForTileSwap(instance, tileRef));
    ASSERT_TRUE(path.CalculatePath(370.0f, 265.0f, 0.0f));
    EXPECT_EQ(path.GetPathType(), PATHFIND_INCOMPLETE);

    unit->RemoveFromWorld();
}

TEST_F(DynamicMMapTileBuilderTest, RotatedAsymmetricBridgeUsesModelTransform)
{
    Map parent(MAP_GUNDRAK, 0, DUNGEON_DIFFICULTY_NORMAL, nullptr);
    Map instance(MAP_GUNDRAK, 1, DUNGEON_DIFFICULTY_NORMAL, &parent);
    instance.EnsureGridCreated(GridCoord(TEST_GRID_X, TEST_GRID_Y));

    dtNavMesh const* navMesh = instance.GetMapCollisionData().GetMMapData().GetNavMesh();
    ASSERT_NE(navMesh, nullptr);
    dtTileRef tileRef = navMesh->getTileRefAt(0, 0, 0);
    ASSERT_NE(tileRef, 0u);

    auto unit = std::make_unique<TestCreature>();
    unit->ForceInitValues(22, 12352);
    unit->SetTestMap(&instance);
    unit->SetInWorld(true);
    unit->SetAlive(true);
    unit->SetPhase(1);
    unit->SetNativeDisplayId(TEST_CREATURE_DISPLAY_ID);
    unit->Relocate(160.0f, 265.0f, 0.0f, 0.0f);

    // Model extends in local +Y=[0,130], X=[-45,45]. Placed at X=330 and turned +90 deg around Z,
    // it spans world X=[200,330], bridging the gap; a missing mirror or wrong rotation lands elsewhere.
    BridgeOwnerState state;
    state.DisplayId = ASYM_BRIDGE_DISPLAY_ID;
    state.Position = G3D::Vector3(330.0f, 265.0f, 0.0f);
    state.Rotation = G3D::Quat::fromAxisAngleRotation(G3D::Vector3::unitZ(), static_cast<float>(M_PI * 0.5));
    std::unique_ptr<GameObjectModel> bridge = CreateBridgeModel(&state);
    ASSERT_NE(bridge, nullptr);

    instance.InsertGameObjectModel(*bridge);
    instance.RequestRebuildNavMeshOnGameObjectModelChange(*bridge);
    ASSERT_TRUE(WaitForTileSwap(instance, tileRef));

    PathGenerator path(unit.get());
    ASSERT_TRUE(path.CalculatePath(370.0f, 265.0f, 0.0f));
    EXPECT_EQ(path.GetPathType(), PATHFIND_NORMAL);
    EXPECT_NEAR(path.GetActualEndPosition().x, 370.0f, 5.0f);

    instance.RemoveGameObjectModel(*bridge);
    unit->RemoveFromWorld();
}

TEST_F(DynamicMMapTileBuilderTest, DisableMmapsOnRunningInstanceStopsRebuilds)
{
    Map parent(MAP_GUNDRAK, 0, DUNGEON_DIFFICULTY_NORMAL, nullptr);
    Map instance(MAP_GUNDRAK, 1, DUNGEON_DIFFICULTY_NORMAL, &parent);
    instance.EnsureGridCreated(GridCoord(TEST_GRID_X, TEST_GRID_Y));
    ASSERT_TRUE(instance.HasDynamicNavMesh());

    dtNavMesh const* navMesh = instance.GetMapCollisionData().GetMMapData().GetNavMesh();
    ASSERT_NE(navMesh, nullptr);
    dtTileRef tileRef = navMesh->getTileRefAt(0, 0, 0);
    ASSERT_NE(tileRef, 0u);

    BridgeOwnerState state;
    std::unique_ptr<GameObjectModel> bridge = CreateBridgeModel(&state);
    ASSERT_NE(bridge, nullptr);
    instance.InsertGameObjectModel(*bridge);

    // Warm the cache for the enabled bridge state, then return to disabled.
    instance.RequestRebuildNavMeshOnGameObjectModelChange(*bridge);
    ASSERT_TRUE(WaitForTileSwap(instance, tileRef));

    bridge->disable();
    instance.RequestRebuildNavMeshOnGameObjectModelChange(*bridge);
    ASSERT_TRUE(WaitForTileSwap(instance, tileRef));

    // Switch mmaps off on the running instance and request the already-cached enabled state.
    ON_CALL(*_worldMock, getBoolConfig(CONFIG_ENABLE_MMAPS)).WillByDefault(Return(false));
    bridge->enable(1);
    instance.RequestRebuildNavMeshOnGameObjectModelChange(*bridge);
    instance.Update(50, 0);
    EXPECT_EQ(navMesh->getTileRefAt(0, 0, 0), tileRef);

    // Turning mmaps back on without a new request must not replay the dropped rebuild.
    ON_CALL(*_worldMock, getBoolConfig(CONFIG_ENABLE_MMAPS)).WillByDefault(Return(true));
    instance.Update(50, 0);
    EXPECT_EQ(navMesh->getTileRefAt(0, 0, 0), tileRef);

    instance.RemoveGameObjectModel(*bridge);
}
