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

#include "DBCStores.h"
#include "GameObjectModel.h"
#include "GridTerrainData.h"
#include "IntegrationTestFixture.h"
#include "MapDefines.h"
#include "PathGenerator.h"
#include "TestCreature.h"
#include "TestMap.h"
#include "VMapDefinitions.h"
#include "VMapFactory.h"
#include "VMapMgr2.h"
#include "WorldModel.h"
#include "WorldModelStore.h"
#include "gtest/gtest.h"
#include <array>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <memory>
#include <string>
#include <vector>

namespace
{
    constexpr uint32 TEST_GO_DISPLAY_POOL = 900101;
    constexpr uint32 TEST_GO_DISPLAY_UNDERFLOOR = 900102;
    constexpr uint32 TEST_GO_DISPLAY_OUTLAND_OCEAN = 900103;
    constexpr uint32 TEST_CREATURE_DISPLAY_ID = 900104;
    constexpr uint32 TEST_CREATURE_MODEL_ID = 900104;

    class StaticOwner final : public GameObjectModelOwnerBase
    {
    public:
        StaticOwner(uint32 displayId, G3D::Vector3 const& pos)
            : _displayId(displayId), _pos(pos) { }

        bool IsSpawned() const override { return true; }
        uint32 GetDisplayId() const override { return _displayId; }
        uint32 GetPhaseMask() const override { return 1; }
        G3D::Vector3 GetPosition() const override { return _pos; }
        float GetOrientation() const override { return 0.0f; }
        float GetScale() const override { return 1.0f; }
        void DebugVisualizeCorner(G3D::Vector3 const& /*corner*/) const override { }

    private:
        uint32 _displayId;
        G3D::Vector3 _pos;
    };

    class TerrainTestMap : public TestMap
    {
    public:
        void SetMapId(uint32 mapId)
        {
            _customEntry = *i_mapEntry;
            _customEntry.MapID = mapId;
            i_mapEntry = &_customEntry;
        }

        void AttachTerrain(float worldX, float worldY, std::shared_ptr<GridTerrainData> terrain)
        {
            GridCoord const gc = Acore::ComputeGridCoord(worldX, worldY);
            _mapGridManager.CreateGrid(gc.x_coord, gc.y_coord);
            MapGridType* grid = _mapGridManager.GetGrid(gc.x_coord, gc.y_coord);
            grid->SetTerrainData(std::move(terrain));
        }

        void InsertDynamicModel(GameObjectModel const& model)
        {
            _mapCollisionData.GetDynamicTree().insert(model);
            _mapCollisionData.GetDynamicTree().balance();
        }

        void RemoveDynamicModel(GameObjectModel const& model)
        {
            _mapCollisionData.GetDynamicTree().remove(model);
            _mapCollisionData.GetDynamicTree().balance();
        }

    private:
        MapEntry _customEntry{};
    };

    void WriteSyntheticWmoFile(
        std::filesystem::path const& path,
        float floorZLocal,
        float liquidZLocal,
        uint32 liquidType,
        uint32 mogpFlags,
        uint32 groupId,
        uint32 rootId)
    {
        G3D::AABox const bound(G3D::Vector3(-10.0f, -10.0f, -2.0f), G3D::Vector3(10.0f, 10.0f, 20.0f));
        VMAP::GroupModel group(mogpFlags, groupId, bound);

        std::vector<G3D::Vector3> verts;
        verts.emplace_back(-10.0f, -10.0f, floorZLocal);
        verts.emplace_back(10.0f, -10.0f, floorZLocal);
        verts.emplace_back(10.0f, 10.0f, floorZLocal);
        verts.emplace_back(-10.0f, 10.0f, floorZLocal);
        verts.emplace_back(10.0f, -10.0f, 18.0f);

        std::vector<VMAP::MeshTriangle> tris;
        tris.emplace_back(0, 1, 2);
        tris.emplace_back(0, 2, 3);
        tris.emplace_back(1, 2, 4);
        group.setMeshData(verts, tris);

        auto* liquid = new VMAP::WmoLiquid(0, 0, G3D::Vector3(-10.0f, -10.0f, liquidZLocal), liquidType);
        liquid->GetHeightStorage()[0] = liquidZLocal;
        group.setLiquidData(liquid);

        std::vector<VMAP::GroupModel> groups;
        groups.push_back(group);

        VMAP::WorldModel model;
        model.setRootWmoID(rootId);
        model.setGroupModels(groups);
        ASSERT_TRUE(model.writeFile(path.string()));
    }

    void WriteFlatLiquidMapV9(
        std::filesystem::path const& path,
        float terrainHeight,
        uint16 liquidEntry,
        uint8 liquidFlags,
        float liquidLevel)
    {
        map_fileheader header{};
        header.mapMagic = MapMagic.asUInt;
        header.versionMagic = MapVersionMagic;
        header.buildMagic = 12340;

        map_areaHeader areaHeader{};
        areaHeader.fourcc = MapAreaMagic.asUInt;
        areaHeader.flags = MAP_AREA_NO_AREA;
        areaHeader.gridArea = 100;

        map_heightHeader heightHeader{};
        heightHeader.fourcc = MapHeightMagic.asUInt;
        heightHeader.flags = MAP_HEIGHT_NO_HEIGHT;
        heightHeader.gridHeight = terrainHeight;
        heightHeader.gridMaxHeight = terrainHeight;

        map_liquidHeader liquidHeader{};
        liquidHeader.fourcc = MapLiquidMagic.asUInt;
        liquidHeader.flags = MAP_LIQUID_NO_TYPE | MAP_LIQUID_NO_HEIGHT;
        liquidHeader.liquidFlags = liquidFlags;
        liquidHeader.liquidType = liquidEntry;
        liquidHeader.offsetX = 0;
        liquidHeader.offsetY = 0;
        liquidHeader.width = 129;
        liquidHeader.height = 129;
        liquidHeader.liquidLevel = liquidLevel;

        header.areaMapOffset = sizeof(map_fileheader);
        header.areaMapSize = sizeof(map_areaHeader);
        header.heightMapOffset = header.areaMapOffset + header.areaMapSize;
        header.heightMapSize = sizeof(map_heightHeader);
        header.liquidMapOffset = header.heightMapOffset + header.heightMapSize;
        header.liquidMapSize = sizeof(map_liquidHeader);

        std::ofstream out(path, std::ios::binary | std::ios::trunc);
        ASSERT_TRUE(out.is_open());
        out.write(reinterpret_cast<char const*>(&header), sizeof(header));
        out.write(reinterpret_cast<char const*>(&areaHeader), sizeof(areaHeader));
        out.write(reinterpret_cast<char const*>(&heightHeader), sizeof(heightHeader));
        out.write(reinterpret_cast<char const*>(&liquidHeader), sizeof(liquidHeader));
    }

    void AppendModelEntry(std::ofstream& out, uint32 displayId, std::string const& name)
    {
        uint8 const isWmo = 1;
        uint32 const nameLen = static_cast<uint32>(name.size());
        G3D::Vector3 const low(-10.0f, -10.0f, -2.0f);
        G3D::Vector3 const high(10.0f, 10.0f, 20.0f);
        out.write(reinterpret_cast<char const*>(&displayId), sizeof(displayId));
        out.write(reinterpret_cast<char const*>(&isWmo), sizeof(isWmo));
        out.write(reinterpret_cast<char const*>(&nameLen), sizeof(nameLen));
        out.write(name.data(), nameLen);
        out.write(reinterpret_cast<char const*>(&low), sizeof(low));
        out.write(reinterpret_cast<char const*>(&high), sizeof(high));
    }
}

class MapTerrainTest : public IntegrationTestFixture
{
protected:
    static std::filesystem::path TempRoot;
    static std::vector<uint32> RegisteredLiquids;

    static void RegisterLiquid(uint32 id, uint32 type)
    {
        if (!sLiquidTypeStore.LookupEntry(id))
        {
            auto* entry = new LiquidTypeEntry{};
            entry->Id = id;
            entry->Type = type;
            sLiquidTypeStore.SetEntry(id, entry);
            RegisteredLiquids.push_back(id);
        }
    }

    static void SetUpTestSuite()
    {
        TestMap::EnsureDBC();
        RegisterLiquid(1, 0);  // Water
        RegisterLiquid(2, 1);  // Ocean
        RegisterLiquid(3, 2);  // Magma
        RegisterLiquid(4, 3);  // Slime
        RegisterLiquid(15, 2); // Green Lava

        TempRoot = std::filesystem::temp_directory_path() / "ac_test_map_terrain";
        std::filesystem::create_directories(TempRoot / "vmaps");

        WriteSyntheticWmoFile(TempRoot / "vmaps" / "test_pool.vmo", 0.0f, 5.0f, 1, 0x08, 701, 801);
        WriteSyntheticWmoFile(TempRoot / "vmaps" / "test_underfloor.vmo", 0.0f, -5.0f, 1, 0x08, 702, 802);
        WriteSyntheticWmoFile(TempRoot / "vmaps" / "test_outland_ocean.vmo", 0.0f, 5.0f, 2, 0x08, 703, 803);

        std::ofstream listFile(TempRoot / "vmaps" / VMAP::GAMEOBJECT_MODELS, std::ios::binary | std::ios::trunc);
        ASSERT_TRUE(listFile.is_open());
        listFile.write(VMAP::VMAP_MAGIC, 8);
        AppendModelEntry(listFile, TEST_GO_DISPLAY_POOL, "test_pool");
        AppendModelEntry(listFile, TEST_GO_DISPLAY_UNDERFLOOR, "test_underfloor");
        AppendModelEntry(listFile, TEST_GO_DISPLAY_OUTLAND_OCEAN, "test_outland_ocean");
        listFile.close();

        LoadGameObjectModelList(TempRoot.string() + "/");

        auto* modelData = new CreatureModelDataEntry{};
        modelData->Id = TEST_CREATURE_MODEL_ID;
        modelData->Scale = 1.0f;
        modelData->CollisionWidth = 1.0f;
        modelData->CollisionHeight = 2.0f;
        sCreatureModelDataStore.SetEntry(TEST_CREATURE_MODEL_ID, modelData);

        auto* displayInfo = new CreatureDisplayInfoEntry{};
        displayInfo->Displayid = TEST_CREATURE_DISPLAY_ID;
        displayInfo->ModelId = TEST_CREATURE_MODEL_ID;
        displayInfo->scale = 1.0f;
        sCreatureDisplayInfoStore.SetEntry(TEST_CREATURE_DISPLAY_ID, displayInfo);
    }

    static void TearDownTestSuite()
    {
        sCreatureDisplayInfoStore.SetEntry(TEST_CREATURE_DISPLAY_ID, nullptr);
        sCreatureModelDataStore.SetEntry(TEST_CREATURE_MODEL_ID, nullptr);

        for (uint32 id : RegisteredLiquids)
            sLiquidTypeStore.SetEntry(id, nullptr);

        RegisteredLiquids.clear();
        std::error_code ec;
        std::filesystem::remove_all(TempRoot, ec);
    }

    static NavTerrain CallGetNavTerrain(PathGenerator const& path, float x, float y, float z)
    {
        return path.GetNavTerrain(x, y, z);
    }
};

std::filesystem::path MapTerrainTest::TempRoot;
std::vector<uint32> MapTerrainTest::RegisteredLiquids;

TEST_F(MapTerrainTest, GetAreaInfoOutputsResolvedWmoFloorZ)
{
    TerrainTestMap map;
    float const wx = 200.0f;
    float const wy = 200.0f;
    std::unique_ptr<GameObjectModel> model(GameObjectModel::Create(
        std::make_unique<StaticOwner>(TEST_GO_DISPLAY_POOL, G3D::Vector3(wx, wy, 10.0f)),
        TempRoot.string() + "/"));
    ASSERT_NE(model, nullptr);
    map.InsertDynamicModel(*model);

    uint32 mogpFlags = 0;
    int32 adtId = 0;
    int32 rootId = 0;
    int32 groupId = 0;
    float floorZ = VMAP_INVALID_HEIGHT;

    ASSERT_TRUE(map.GetAreaInfo(1, wx, wy, 14.0f, mogpFlags, adtId, rootId, groupId, &floorZ));
    EXPECT_NEAR(floorZ, 10.0f, 1e-3f);
    EXPECT_EQ(groupId, 701);
    EXPECT_EQ(rootId, 801);

    map.RemoveDynamicModel(*model);
}

TEST_F(MapTerrainTest, GetLiquidDataUnderFloorGuardAndHigherWmoPrecedence)
{
    TerrainTestMap map;
    float const wx = 200.0f;
    float const wy = 200.0f;

    // 1. Dynamic WMO with liquid BELOW its floor (floorZ=10, liquidLevel=5) must return NO_WATER,
    //    never UNDER_WATER/ABOVE_WATER with Entry=0 and Level=INVALID_HEIGHT.
    std::unique_ptr<GameObjectModel> underFloor(GameObjectModel::Create(
        std::make_unique<StaticOwner>(TEST_GO_DISPLAY_UNDERFLOOR, G3D::Vector3(wx, wy, 10.0f)),
        TempRoot.string() + "/"));
    ASSERT_NE(underFloor, nullptr);
    map.InsertDynamicModel(*underFloor);

    LiquidData const dry = map.GetLiquidData(1, wx, wy, 10.2f, 2.0f, {});
    EXPECT_EQ(dry.Status, LIQUID_MAP_NO_WATER);
    EXPECT_EQ(dry.Entry, 0u);
    map.RemoveDynamicModel(*underFloor);

    // 2. Dynamic WMO with liquid at 15.0 (floorZ=10.0) over terrain liquid at 12.0 (terrain ground=8.0):
    //    GetLiquidData must find dynamic WMO liquid AND not let lower terrain liquid (12.0) overwrite it.
    std::filesystem::path const mapPath = TempRoot / "lower_terrain_liq.map";
    WriteFlatLiquidMapV9(mapPath, 8.0f, 2, MAP_LIQUID_TYPE_OCEAN, 12.0f);
    auto terrain = std::make_shared<GridTerrainData>();
    ASSERT_EQ(terrain->Load(mapPath.string()), TerrainMapDataReadResult::Success);
    map.AttachTerrain(wx, wy, terrain);

    std::unique_ptr<GameObjectModel> pool(GameObjectModel::Create(
        std::make_unique<StaticOwner>(TEST_GO_DISPLAY_POOL, G3D::Vector3(wx, wy, 10.0f)),
        TempRoot.string() + "/"));
    ASSERT_NE(pool, nullptr);
    map.InsertDynamicModel(*pool);

    LiquidData const wmoWins = map.GetLiquidData(1, wx, wy, 12.5f, 2.0f, {});
    EXPECT_EQ(wmoWins.Status, LIQUID_MAP_UNDER_WATER);
    EXPECT_EQ(wmoWins.Entry, 1u);
    EXPECT_NEAR(wmoWins.Level, 15.0f, 1e-3f);
    EXPECT_NEAR(wmoWins.DepthLevel, 10.0f, 1e-3f);

    PositionFullTerrainStatus fullStatus;
    map.GetFullTerrainStatusForPosition(1, wx, wy, 12.5f, 2.0f, fullStatus);
    EXPECT_EQ(fullStatus.liquidInfo.Entry, 1u);
    EXPECT_NEAR(fullStatus.liquidInfo.Level, 15.0f, 1e-3f);

    map.RemoveDynamicModel(*pool);
}

TEST_F(MapTerrainTest, OutlandWmoOceanNotConvertedToGreenLava)
{
    TerrainTestMap map;
    map.SetMapId(MAP_OUTLAND);
    float const wx = 200.0f;
    float const wy = 200.0f;

    std::unique_ptr<GameObjectModel> wmoOcean(GameObjectModel::Create(
        std::make_unique<StaticOwner>(TEST_GO_DISPLAY_OUTLAND_OCEAN, G3D::Vector3(wx, wy, 10.0f)),
        TempRoot.string() + "/"));
    ASSERT_NE(wmoOcean, nullptr);
    map.InsertDynamicModel(*wmoOcean);

    LiquidData const ld = map.GetLiquidData(1, wx, wy, 12.0f, 2.0f, {});
    EXPECT_EQ(ld.Status, LIQUID_MAP_UNDER_WATER);
    EXPECT_EQ(ld.Entry, 2u);
    EXPECT_EQ(ld.Flags, static_cast<uint32>(MAP_LIQUID_TYPE_OCEAN));

    map.RemoveDynamicModel(*wmoOcean);
}

TEST_F(MapTerrainTest, PathGeneratorGetNavTerrainBitmasks)
{
    TerrainTestMap map;
    float const wx = 200.0f;
    float const wy = 200.0f;

    TestCreature creature;
    creature.ForceInitValues(1, 900201);
    creature.SetTestMap(&map);
    creature.SetInWorld(true);
    creature.SetAlive(true);
    creature.SetPhase(1);
    creature.SetNativeDisplayId(TEST_CREATURE_DISPLAY_ID);
    creature.SetDisplayId(TEST_CREATURE_DISPLAY_ID);
    creature.Relocate(wx, wy, 10.0f, 0.0f);
    PathGenerator path(&creature);

    // 1. OCEAN | DARK_WATER (0x12) -> NAV_WATER
    std::filesystem::path const deepOceanPath = TempRoot / "deep_ocean.map";
    WriteFlatLiquidMapV9(deepOceanPath, 0.0f, 2, MAP_LIQUID_TYPE_OCEAN | MAP_LIQUID_TYPE_DARK_WATER, 15.0f);
    auto deepOcean = std::make_shared<GridTerrainData>();
    ASSERT_EQ(deepOcean->Load(deepOceanPath.string()), TerrainMapDataReadResult::Success);
    map.AttachTerrain(wx, wy, deepOcean);
    EXPECT_EQ(CallGetNavTerrain(path, wx, wy, 10.0f), NAV_WATER);

    // 2. SLIME -> NAV_SLIME
    std::filesystem::path const slimePath = TempRoot / "slime.map";
    WriteFlatLiquidMapV9(slimePath, 0.0f, 4, MAP_LIQUID_TYPE_SLIME, 15.0f);
    auto slime = std::make_shared<GridTerrainData>();
    ASSERT_EQ(slime->Load(slimePath.string()), TerrainMapDataReadResult::Success);
    map.AttachTerrain(wx, wy, slime);
    EXPECT_EQ(CallGetNavTerrain(path, wx, wy, 10.0f), NAV_SLIME);

    // 3. MAGMA -> NAV_MAGMA
    std::filesystem::path const magmaPath = TempRoot / "magma.map";
    WriteFlatLiquidMapV9(magmaPath, 0.0f, 3, MAP_LIQUID_TYPE_MAGMA, 15.0f);
    auto magma = std::make_shared<GridTerrainData>();
    ASSERT_EQ(magma->Load(magmaPath.string()), TerrainMapDataReadResult::Success);
    map.AttachTerrain(wx, wy, magma);
    EXPECT_EQ(CallGetNavTerrain(path, wx, wy, 10.0f), NAV_MAGMA);
}
