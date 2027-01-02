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
#include "DBCEnums.h"
#include "DBCStores.h"
#include "DBCStructure.h"
#include "Define.h"
#include "DetourAlloc.h"
#include "DetourNavMesh.h"
#include "DetourNavMeshBuilder.h"
#include "DetourNavMeshQuery.h"
#include "DetourStatus.h"
#include "GridDefines.h"
#include "GridTerrainLoader.h"
#include "MMapMgr.h"
#include "Map.h"
#include "MapCollisionData.h"
#include "MapDefines.h"
#include "PathGenerator.h"
#include "Random.h"
#include "SharedDefines.h"
#include "StringFormat.h"
#include "TestCreature.h"
#include "TestMap.h"
#include "World.h"
#include "WorldConfig.h"
#include "WorldMock.h"
#include "IntegrationTestFixture.h"
#include "gtest/gtest.h"
#include <array>
#include <filesystem>
#include <fstream>
#include <memory>
#include <optional>
#include <string>
#include <system_error>
#include <vector>

namespace
{
    constexpr uint32 TEST_MODEL_DISPLAY_ID = 99241;
    constexpr uint32 SHARED_INSTANCE_MAP_ID = MAP_UTGARDE_KEEP;

    void EnsureTestModelData()
    {
        if (sCreatureModelDataStore.LookupEntry(TEST_MODEL_DISPLAY_ID))
            return;

        auto* model = new CreatureModelDataEntry{};
        model->Id = TEST_MODEL_DISPLAY_ID;
        model->Scale = 1.0f;
        model->CollisionWidth = 1.0f;
        model->CollisionHeight = 2.0f;
        sCreatureModelDataStore.SetEntry(TEST_MODEL_DISPLAY_ID, model);

        auto* display = new CreatureDisplayInfoEntry{};
        display->Displayid = TEST_MODEL_DISPLAY_ID;
        display->ModelId = TEST_MODEL_DISPLAY_ID;
        display->scale = 1.0f;
        sCreatureDisplayInfoStore.SetEntry(TEST_MODEL_DISPLAY_ID, display);
    }

    struct DetourBufferDeleter
    {
        void operator()(unsigned char* ptr) const noexcept { dtFree(ptr); }
    };

    struct BuiltTile
    {
        std::unique_ptr<unsigned char, DetourBufferDeleter> Data;
        int Size{0};
    };

    // Builds a synthetic tile at Detour (0, tileY) covering WoW X=[tileY*100, (tileY+1)*100], Y=[0, 20], Z=0.
    // When withMiddleGap is true, local X=[20, 60] has no polygons so the two ends are disconnected.
    BuiltTile BuildCorridorTile(bool withMiddleGap, int tileY = 0, bool linkPrev = false, bool linkNext = false)
    {
        constexpr int NVP = 4;
        constexpr unsigned short MESH_NULL_IDX = 0xffff;
        constexpr unsigned short PORTAL_Z_POS = 0x8001;
        constexpr unsigned short PORTAL_Z_NEG = 0x8003;

        std::vector<unsigned short> verts;
        std::vector<unsigned short> polys;
        std::vector<unsigned short> polyFlags;
        std::vector<unsigned char> polyAreas;

        auto appendSegment = [&](int startStep, int stepCount, bool segLinkPrev, bool segLinkNext)
        {
            int const vertBase = static_cast<int>(verts.size() / 3);
            int const polyBase = static_cast<int>(polyFlags.size());
            for (int i = 0; i <= stepCount; ++i)
            {
                unsigned short const dz = static_cast<unsigned short>((startStep + i) * 10);
                verts.push_back(0);
                verts.push_back(5);
                verts.push_back(dz);
                verts.push_back(20);
                verts.push_back(5);
                verts.push_back(dz);
            }

            for (int p = 0; p < stepCount; ++p)
            {
                unsigned short const v0 = static_cast<unsigned short>(vertBase + p * 2);
                unsigned short const v1 = static_cast<unsigned short>(vertBase + p * 2 + 2);
                unsigned short const v2 = static_cast<unsigned short>(vertBase + p * 2 + 3);
                unsigned short const v3 = static_cast<unsigned short>(vertBase + p * 2 + 1);
                unsigned short const next = (p + 1 < stepCount)
                    ? static_cast<unsigned short>(polyBase + p + 1)
                    : (segLinkNext ? PORTAL_Z_POS : MESH_NULL_IDX);
                unsigned short const prev = (p > 0)
                    ? static_cast<unsigned short>(polyBase + p - 1)
                    : (segLinkPrev ? PORTAL_Z_NEG : MESH_NULL_IDX);

                polys.insert(polys.end(), { v0, v1, v2, v3, MESH_NULL_IDX, next, MESH_NULL_IDX, prev });
                polyFlags.push_back(NAV_GROUND);
                polyAreas.push_back(1);
            }
        };

        if (withMiddleGap)
        {
            appendSegment(0, 2, linkPrev, false); // local WoW X=[0, 20]
            appendSegment(6, 4, false, linkNext); // local WoW X=[60, 100]
        }
        else
            appendSegment(0, 10, linkPrev, linkNext); // local WoW X=[0, 100]

        dtNavMeshCreateParams params{};
        params.verts = verts.data();
        params.vertCount = static_cast<int>(verts.size() / 3);
        params.polys = polys.data();
        params.polyFlags = polyFlags.data();
        params.polyAreas = polyAreas.data();
        params.polyCount = static_cast<int>(polyFlags.size());
        params.nvp = NVP;
        params.tileX = 0;
        params.tileY = tileY;
        params.tileLayer = 0;
        params.bmin[0] = 0.0f;
        params.bmin[1] = -5.0f;
        params.bmin[2] = static_cast<float>(tileY) * 100.0f;
        params.bmax[0] = 100.0f;
        params.bmax[1] = 10.0f;
        params.bmax[2] = static_cast<float>(tileY + 1) * 100.0f;
        params.walkableHeight = 2.0f;
        params.walkableRadius = 0.5f;
        params.walkableClimb = 1.0f;
        params.cs = 1.0f;
        params.ch = 1.0f;
        params.buildBvTree = true;

        BuiltTile built;
        unsigned char* navData = nullptr;
        int navDataSize = 0;
        if (dtCreateNavMeshData(&params, &navData, &navDataSize))
        {
            built.Data.reset(navData);
            built.Size = navDataSize;
        }

        return built;
    }

    bool WriteTileFile(std::filesystem::path const& root, uint32 mapId, int tileX, int tileY, BuiltTile const& tile,
                       MmapTileHeader const* customHeader = nullptr)
    {
        MmapTileHeader header = customHeader ? *customHeader : MmapTileHeader{};
        header.size = static_cast<uint32>(tile.Size);

        std::ofstream tileFile(
            root / "mmaps" / Acore::StringFormat("{:03}{:02}{:02}.mmtile", mapId, tileX, tileY),
            std::ios::binary);
        if (!tileFile)
            return false;

        tileFile.write(reinterpret_cast<char const*>(&header), sizeof(header));
        tileFile.write(reinterpret_cast<char const*>(tile.Data.get()), tile.Size);
        return tileFile.good();
    }

    bool WriteMapAndTileFiles(std::filesystem::path const& root, uint32 mapId, BuiltTile const& tile,
                              MmapTileHeader const* customHeader = nullptr)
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

        std::ofstream mapFile(root / "mmaps" / Acore::StringFormat("{:03}.mmap", mapId), std::ios::binary);
        if (!mapFile)
            return false;

        mapFile.write(reinterpret_cast<char const*>(&navParams), sizeof(navParams));
        mapFile.close();

        return WriteTileFile(root, mapId, 0, 0, tile, customHeader);
    }

    class InstanceNavMeshTest : public ::testing::Test
    {
    protected:
        void SetUp() override
        {
            TestMap::EnsureDBC();
            EnsureTestModelData();

            SaveAndInstallMapEntry(MAP_GUNDRAK, MAP_INSTANCE, _savedGundrak);
            SaveAndInstallMapEntry(SHARED_INSTANCE_MAP_ID, MAP_INSTANCE, _savedShared);

            _dataDir = std::filesystem::temp_directory_path() /
                ("ac_instance_navmesh_" + std::to_string(rand32()));
            std::filesystem::create_directories(_dataDir / "mmaps");
            _dataPathStr = _dataDir.generic_string() + "/";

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
            GridTerrainLoader::ResetTileCache();

            if (_worldMock)
            {
                IWorld* currentWorld = sWorld.release();
                delete currentWorld;
                _worldMock = nullptr;
                sWorld.reset(_originalWorld);
                _originalWorld = nullptr;
            }

            RestoreMapEntry(SHARED_INSTANCE_MAP_ID, _savedShared);
            RestoreMapEntry(MAP_GUNDRAK, _savedGundrak);

            std::error_code ec;
            std::filesystem::remove_all(_dataDir, ec);
        }

        void VerifyMiddleTileSwapInvalidatesCachedCorridor(bool useStraightPath)
        {
            BuiltTile const tile0 = BuildCorridorTile(false, 0, false, true);
            BuiltTile const tile1 = BuildCorridorTile(false, 1, true, true);
            BuiltTile const tile2 = BuildCorridorTile(false, 2, true, false);
            BuiltTile const tile1Gap = BuildCorridorTile(true, 1, true, true);
            ASSERT_NE(tile0.Data, nullptr);
            ASSERT_NE(tile1.Data, nullptr);
            ASSERT_NE(tile2.Data, nullptr);
            ASSERT_NE(tile1Gap.Data, nullptr);

            ASSERT_TRUE(WriteMapAndTileFiles(_dataDir, 0, tile0));
            ASSERT_TRUE(WriteTileFile(_dataDir, 0, 0, 1, tile1));
            ASSERT_TRUE(WriteTileFile(_dataDir, 0, 0, 2, tile2));

            auto map = std::make_unique<TestMap>();
            ASSERT_EQ(map->GetMapCollisionData().LoadMMapTile(0, 0), MMAP::MMAP_LOAD_RESULT_OK);
            ASSERT_EQ(map->GetMapCollisionData().LoadMMapTile(0, 1), MMAP::MMAP_LOAD_RESULT_OK);
            ASSERT_EQ(map->GetMapCollisionData().LoadMMapTile(0, 2), MMAP::MMAP_LOAD_RESULT_OK);

            dtNavMesh const* navMesh = map->GetMapCollisionData().GetMMapData().GetNavMesh();
            dtNavMeshQuery const* navQuery = map->GetMapCollisionData().GetMMapData().GetNavMeshQuery();
            ASSERT_NE(navMesh, nullptr);
            ASSERT_NE(navQuery, nullptr);

            float const startDetour[3] = { 10.0f, 0.0f, 87.8f };
            float const midDetour[3] = { 10.0f, 0.0f, 155.0f };
            float const endDetour[3] = { 10.0f, 0.0f, 265.0f };
            float const extents[3] = { 3.0f, 5.0f, 3.0f };
            dtQueryFilter filter;
            dtPolyRef startRef = 0;
            dtPolyRef midRef = 0;
            dtPolyRef endRef = 0;
            float pt[3] = {};
            ASSERT_TRUE(dtStatusSucceed(navQuery->findNearestPoly(startDetour, extents, &filter, &startRef, pt)));
            ASSERT_TRUE(dtStatusSucceed(navQuery->findNearestPoly(midDetour, extents, &filter, &midRef, pt)));
            ASSERT_TRUE(dtStatusSucceed(navQuery->findNearestPoly(endDetour, extents, &filter, &endRef, pt)));
            ASSERT_TRUE(navMesh->isValidPolyRef(startRef));
            ASSERT_TRUE(navMesh->isValidPolyRef(midRef));
            ASSERT_TRUE(navMesh->isValidPolyRef(endRef));

            auto unit = std::make_unique<TestCreature>();
            unit->ForceInitValues(20, 12349);
            unit->SetTestMap(map.get());
            unit->SetInWorld(true);
            unit->SetAlive(true);
            unit->SetPhase(1);
            unit->SetNativeDisplayId(TEST_MODEL_DISPLAY_ID);
            unit->Relocate(87.8f, 10.0f, 0.0f, 0.0f);

            // Cache a 3-tile corridor spanning tile 0 -> tile 1 -> tile 2 (19 polygons total).
            // Start at X=87.8 so 4y smooth steps stop at X=99.8, within SMOOTH_PATH_SLOP of the
            // tile border at X=100, instead of overshooting into the fallback path recompute.
            PathGenerator path(unit.get());
            if (useStraightPath)
                path.SetUseStraightPath(true);

            ASSERT_TRUE(path.CalculatePath(265.0f, 10.0f, 0.0f));
            EXPECT_EQ(path.GetPathType(), PATHFIND_NORMAL);
            EXPECT_NEAR(path.GetActualEndPosition().x, 265.0f, 1.0f);

            // Exchange only the middle tile; start and end polygons stay valid
            ASSERT_TRUE(map->GetMapCollisionData().SwapMMapTile(tile1.Data.get(), tile1.Size));
            EXPECT_TRUE(navMesh->isValidPolyRef(startRef));
            EXPECT_FALSE(navMesh->isValidPolyRef(midRef));
            EXPECT_TRUE(navMesh->isValidPolyRef(endRef));

            // Exact subpath reuse must reject the stale middle polygons and recompute across the new tile
            ASSERT_TRUE(path.CalculatePath(265.0f, 10.0f, 0.0f));
            EXPECT_EQ(path.GetPathType(), PATHFIND_NORMAL);
            EXPECT_NEAR(path.GetActualEndPosition().x, 265.0f, 1.0f);

            // Exchange the middle tile again and move destination 10y further on tile 2 so prefix reuse
            // would otherwise end on a still-valid tile 2 polygon while keeping stale tile 1 polygons
            ASSERT_TRUE(map->GetMapCollisionData().SwapMMapTile(tile1.Data.get(), tile1.Size));
            EXPECT_TRUE(navMesh->isValidPolyRef(startRef));
            EXPECT_TRUE(navMesh->isValidPolyRef(endRef));

            ASSERT_TRUE(path.CalculatePath(275.0f, 10.0f, 0.0f));
            EXPECT_EQ(path.GetPathType(), PATHFIND_NORMAL);
            EXPECT_NEAR(path.GetActualEndPosition().x, 275.0f, 1.0f);

            // Exchange the middle tile with a disconnected gap; cached corridor must not hide the break
            ASSERT_TRUE(map->GetMapCollisionData().SwapMMapTile(tile1Gap.Data.get(), tile1Gap.Size));
            ASSERT_TRUE(path.CalculatePath(275.0f, 10.0f, 0.0f));
            EXPECT_EQ(path.GetPathType(), PATHFIND_INCOMPLETE);
            EXPECT_LT(path.GetActualEndPosition().x, 125.0f);

            unit->RemoveFromWorld();
        }

        std::filesystem::path _dataDir;
        std::string _dataPathStr;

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

        IWorld* _originalWorld = nullptr;
        NiceMock<WorldMock>* _worldMock = nullptr;
        std::optional<MapEntry> _savedGundrak;
        std::optional<MapEntry> _savedShared;
    };
}

TEST_F(InstanceNavMeshTest, SwapTileInvalidatesOldPolyRefAndPathGeneratorRecovers)
{
    BuiltTile const gapTile = BuildCorridorTile(true);
    BuiltTile const bridgedTile = BuildCorridorTile(false);
    ASSERT_NE(gapTile.Data, nullptr);
    ASSERT_NE(bridgedTile.Data, nullptr);
    ASSERT_TRUE(WriteMapAndTileFiles(_dataDir, 0, gapTile));

    auto map = std::make_unique<TestMap>();
    ASSERT_EQ(map->GetMapCollisionData().LoadMMapTile(0, 0), MMAP::MMAP_LOAD_RESULT_OK);

    dtNavMesh const* navMesh = map->GetMapCollisionData().GetMMapData().GetNavMesh();
    dtNavMeshQuery const* navQuery = map->GetMapCollisionData().GetMMapData().GetNavMeshQuery();
    ASSERT_NE(navMesh, nullptr);
    ASSERT_NE(navQuery, nullptr);

    // Locate a polygon reference in the initial tile (WoW (5, 10, 0) -> Detour (10, 0, 5))
    float const startDetour[3] = { 10.0f, 0.0f, 5.0f };
    float const extents[3] = { 3.0f, 5.0f, 3.0f };
    dtQueryFilter filter;
    dtPolyRef oldPolyRef = 0;
    float nearestPt[3] = {};
    ASSERT_TRUE(dtStatusSucceed(navQuery->findNearestPoly(startDetour, extents, &filter, &oldPolyRef, nearestPt)));
    ASSERT_NE(oldPolyRef, 0u);
    ASSERT_TRUE(navMesh->isValidPolyRef(oldPolyRef));

    auto unit = std::make_unique<TestCreature>();
    unit->ForceInitValues(20, 12348);
    unit->SetTestMap(map.get());
    unit->SetInWorld(true);
    unit->SetAlive(true);
    unit->SetPhase(1);
    unit->SetNativeDisplayId(TEST_MODEL_DISPLAY_ID);
    unit->Relocate(5.0f, 10.0f, 0.0f, 0.0f);

    // Populate PathGenerator's cached polygon corridor from the initial tile
    PathGenerator path(unit.get());
    ASSERT_TRUE(path.CalculatePath(15.0f, 10.0f, 0.0f));
    EXPECT_EQ(path.GetPathType(), PATHFIND_NORMAL);

    // Before the swap, X=75 is separated by the gap at X=[20, 60]
    PathGenerator beforeSwapPath(unit.get());
    ASSERT_TRUE(beforeSwapPath.CalculatePath(75.0f, 10.0f, 0.0f));
    EXPECT_LT(beforeSwapPath.GetActualEndPosition().x, 25.0f);

    // Reject invalid buffers without disturbing the loaded tile
    EXPECT_FALSE(map->GetMapCollisionData().SwapMMapTile(nullptr, 0));
    std::array<unsigned char, sizeof(dtMeshHeader)> badMagic{};
    EXPECT_FALSE(map->GetMapCollisionData().SwapMMapTile(badMagic.data(), static_cast<int>(badMagic.size())));
    EXPECT_TRUE(navMesh->isValidPolyRef(oldPolyRef));

    // Swap in the continuous bridge tile
    ASSERT_TRUE(map->GetMapCollisionData().SwapMMapTile(bridgedTile.Data.get(), bridgedTile.Size));

    // The old polygon reference must now be refused (salt incremented via lastRef = 0)
    EXPECT_FALSE(navMesh->isValidPolyRef(oldPolyRef));
    float closest[3] = {};
    bool posOverPoly = false;
    EXPECT_TRUE(dtStatusFailed(navQuery->closestPointOnPoly(oldPolyRef, startDetour, closest, &posOverPoly)));

    // Same PathGenerator holding stale refs recovers: GetPolyByLocation skips the stale cache and
    // falls back to findNearestPoly, the new startPoly misses the old corridor so BuildPolyPath
    // clears it for a fresh findPath (even within prefix-reuse range), then crosses the new bridge
    ASSERT_TRUE(path.CalculatePath(18.0f, 10.0f, 0.0f));
    EXPECT_EQ(path.GetPathType(), PATHFIND_NORMAL);
    EXPECT_NEAR(path.GetActualEndPosition().x, 18.0f, 1.0f);

    ASSERT_TRUE(path.CalculatePath(75.0f, 10.0f, 0.0f));
    EXPECT_EQ(path.GetPathType(), PATHFIND_NORMAL);
    EXPECT_NEAR(path.GetActualEndPosition().x, 75.0f, 1.0f);

    unit->RemoveFromWorld();
}

TEST_F(InstanceNavMeshTest, MiddleTileSwapInvalidatesCachedCorridor)
{
    VerifyMiddleTileSwapInvalidatesCachedCorridor(false);
}

TEST_F(InstanceNavMeshTest, MiddleTileSwapInvalidatesCachedCorridorStraightPath)
{
    VerifyMiddleTileSwapInvalidatesCachedCorridor(true);
}

TEST_F(InstanceNavMeshTest, GundrakInstancesOwnSeparateNavMeshesWhileOtherMapsShare)
{
    BuiltTile const gapTile = BuildCorridorTile(true);
    BuiltTile const bridgedTile = BuildCorridorTile(false);
    ASSERT_NE(gapTile.Data, nullptr);
    ASSERT_NE(bridgedTile.Data, nullptr);
    ASSERT_TRUE(WriteMapAndTileFiles(_dataDir, MAP_GUNDRAK, gapTile));
    ASSERT_TRUE(WriteMapAndTileFiles(_dataDir, SHARED_INSTANCE_MAP_ID, gapTile));

    // Gundrak (map 604): parent container owns no navmesh; each instance owns its own
    Map gundrakParent(MAP_GUNDRAK, 0, DUNGEON_DIFFICULTY_NORMAL, nullptr);
    Map gundrakA(MAP_GUNDRAK, 1, DUNGEON_DIFFICULTY_NORMAL, &gundrakParent);
    Map gundrakB(MAP_GUNDRAK, 2, DUNGEON_DIFFICULTY_NORMAL, &gundrakParent);

    EXPECT_EQ(gundrakParent.GetMapCollisionData().GetMMapData().GetNavMesh(), nullptr);
    EXPECT_FALSE(gundrakParent.GetMapCollisionData().SwapMMapTile(bridgedTile.Data.get(), bridgedTile.Size));
    dtNavMesh const* meshA = gundrakA.GetMapCollisionData().GetMMapData().GetNavMesh();
    dtNavMesh const* meshB = gundrakB.GetMapCollisionData().GetMMapData().GetNavMesh();
    ASSERT_NE(meshA, nullptr);
    ASSERT_NE(meshB, nullptr);
    EXPECT_NE(meshA, meshB);

    // Loading a grid loads the tile independently into each Gundrak instance's own navmesh
    gundrakA.EnsureGridCreated(GridCoord(0, 0));
    gundrakB.EnsureGridCreated(GridCoord(0, 0));
    ASSERT_NE(meshA->getTileAt(0, 0, 0), nullptr);
    ASSERT_NE(meshB->getTileAt(0, 0, 0), nullptr);

    float const probe[3] = { 10.0f, 0.0f, 5.0f };
    float const extents[3] = { 3.0f, 5.0f, 3.0f };
    dtQueryFilter filter;
    dtPolyRef refA = 0;
    dtPolyRef refB = 0;
    float pt[3] = {};
    dtNavMeshQuery const* queryA = gundrakA.GetMapCollisionData().GetMMapData().GetNavMeshQuery();
    dtNavMeshQuery const* queryB = gundrakB.GetMapCollisionData().GetMMapData().GetNavMeshQuery();
    ASSERT_NE(queryA, nullptr);
    ASSERT_NE(queryB, nullptr);
    ASSERT_TRUE(dtStatusSucceed(queryA->findNearestPoly(probe, extents, &filter, &refA, pt)));
    ASSERT_TRUE(dtStatusSucceed(queryB->findNearestPoly(probe, extents, &filter, &refB, pt)));

    // Swapping a tile in instance A affects only A, leaving instance B untouched
    ASSERT_TRUE(gundrakA.GetMapCollisionData().SwapMMapTile(bridgedTile.Data.get(), bridgedTile.Size));
    EXPECT_FALSE(meshA->isValidPolyRef(refA));
    EXPECT_TRUE(meshB->isValidPolyRef(refB));

    // Another instanced map shares a single navmesh across parent and all instances
    Map sharedParent(SHARED_INSTANCE_MAP_ID, 0, DUNGEON_DIFFICULTY_NORMAL, nullptr);
    Map sharedA(SHARED_INSTANCE_MAP_ID, 1, DUNGEON_DIFFICULTY_NORMAL, &sharedParent);
    Map sharedB(SHARED_INSTANCE_MAP_ID, 2, DUNGEON_DIFFICULTY_NORMAL, &sharedParent);

    dtNavMesh const* sharedMesh = sharedParent.GetMapCollisionData().GetMMapData().GetNavMesh();
    ASSERT_NE(sharedMesh, nullptr);
    EXPECT_EQ(sharedA.GetMapCollisionData().GetMMapData().GetNavMesh(), sharedMesh);
    EXPECT_EQ(sharedB.GetMapCollisionData().GetMMapData().GetNavMesh(), sharedMesh);

    sharedA.EnsureGridCreated(GridCoord(0, 0));
    EXPECT_NE(sharedB.GetMapCollisionData().GetMMapData().GetNavMesh()->getTileAt(0, 0, 0), nullptr);
    EXPECT_FALSE(sharedParent.GetMapCollisionData().SwapMMapTile(bridgedTile.Data.get(), bridgedTile.Size));
    EXPECT_FALSE(sharedA.GetMapCollisionData().SwapMMapTile(bridgedTile.Data.get(), bridgedTile.Size));
}

TEST_F(InstanceNavMeshTest, ReadTileHeaderReadsConfigAndLiquids)
{
    BuiltTile const tile = BuildCorridorTile(false);
    ASSERT_NE(tile.Data, nullptr);

    MmapTileHeader expected{};
    expected.usesLiquids = 0;
    expected.recastConfig.walkableSlopeAngle = 55.0f;
    expected.recastConfig.walkableRadius = 3;
    expected.recastConfig.walkableHeight = 7;
    expected.recastConfig.walkableClimb = 5;
    expected.recastConfig.vertexPerMapEdge = 1600;
    expected.recastConfig.vertexPerTileEdge = 64;
    expected.recastConfig.tilesPerMapEdge = 25;
    expected.recastConfig.baseUnitDim = 0.333f;
    expected.recastConfig.cellSizeHorizontal = 0.333f;
    expected.recastConfig.cellSizeVertical = 0.25f;
    expected.recastConfig.maxSimplificationError = 1.5f;

    ASSERT_TRUE(WriteMapAndTileFiles(_dataDir, 0, tile, &expected));

    MmapTileHeader actual{};
    ASSERT_TRUE(MMAP::MMapMgr::ReadTileHeader(0, 0, 0, actual, _dataPathStr));
    EXPECT_EQ(actual.usesLiquids, 0);
    EXPECT_EQ(actual.recastConfig, expected.recastConfig);

    EXPECT_FALSE(MMAP::MMapMgr::ReadTileHeader(0, 1, 1, actual, _dataPathStr));

    MmapTileHeader badVersion = expected;
    badVersion.mmapVersion = MMAP_VERSION + 1;
    ASSERT_TRUE(WriteMapAndTileFiles(_dataDir, 1, tile, &badVersion));
    MmapTileHeader untouched = expected;
    EXPECT_FALSE(MMAP::MMapMgr::ReadTileHeader(1, 0, 0, untouched, _dataPathStr));
    EXPECT_EQ(untouched.mmapVersion, expected.mmapVersion);

    MmapTileHeader badMagic = expected;
    badMagic.mmapMagic = 0x12345678u;
    ASSERT_TRUE(WriteMapAndTileFiles(_dataDir, 2, tile, &badMagic));
    EXPECT_FALSE(MMAP::MMapMgr::ReadTileHeader(2, 0, 0, untouched, _dataPathStr));
    EXPECT_EQ(untouched.mmapMagic, expected.mmapMagic);
}
