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

#include "CellImpl.h"
#include "DynamicTree.h"
#include "GridCell.h"
#include "GridDefines.h"
#include "GridTerrainData.h"
#include "GridTerrainLoader.h"
#include "MapGrid.h"
#include "MapTree.h"
#include "ModelIgnoreFlags.h"
#include "ObjectMgr.h"
#include "ScriptMgr.h"
#include "TestCreature.h"
#include "TestMap.h"
#include "VMapDefinitions.h"
#include "WorldMock.h"
#include "WorldModelStore.h"
#include "gtest/gtest.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <limits>
#include <thread>
#include <vector>

namespace
{
    struct ScopedTempDir
    {
        std::filesystem::path path;

        explicit ScopedTempDir(char const* suffix)
        {
            path = std::filesystem::temp_directory_path() / ("ac_mapgrid_test_" + std::string(suffix));
            std::error_code ec;
            std::filesystem::remove_all(path, ec);
            std::filesystem::create_directories(path, ec);
        }

        ~ScopedTempDir()
        {
            std::error_code ec;
            std::filesystem::remove_all(path, ec);
        }
    };

    template<typename T>
    void AppendPod(std::vector<char>& buf, T const& pod)
    {
        std::size_t const pos = buf.size();
        buf.resize(pos + sizeof(T));
        std::memcpy(buf.data() + pos, &pod, sizeof(T));
    }

    void WriteBytes(std::filesystem::path const& filePath, std::vector<char> const& data)
    {
        std::ofstream out(filePath, std::ios::binary | std::ios::trunc);
        ASSERT_TRUE(out.is_open());
        out.write(data.data(), static_cast<std::streamsize>(data.size()));
        ASSERT_TRUE(out.good());
    }

    struct CountingGridVisitor
    {
        uint32 visits{0};
        template<class T>
        void Visit(GridRefMgr<T>&) { ++visits; }
    };

    struct RightGridLoadingVisitor
    {
        TestMap& map;
        TestCreature& left;
        TestCreature& right;
        float rightX;
        float rowY;
        bool sawLeft{false};
        bool sawRight{false};

        void Visit(CreatureMapType& m)
        {
            for (CreatureMapType::iterator itr = m.begin(); itr != m.end(); ++itr)
            {
                if (itr->GetSource() == &left && !sawLeft)
                {
                    sawLeft = true;
                    // Left-side callback loads the right-side grid on the same row
                    map.LoadGrid(rightX, rowY);
                    for (auto gItr = map.begin(); gItr != map.end(); ++gItr)
                    {
                        MapGridType* g = gItr->GetSource();
                        if (g && g->GetX() == 32 && g->GetY() == 32)
                        {
                            g->AddGridObject(2, 2, static_cast<Creature*>(&right));
                            break;
                        }
                    }
                }
                else if (itr->GetSource() == &right)
                {
                    sawRight = true;
                }
            }
        }

        template<class T>
        void Visit(GridRefMgr<T>&) { }
    };

    // World coords for grid (32, 32) cell offset (x_int + fracX, y_int + fracY)
    float CellToWorldCoord(int cellIdx, float frac)
    {
        return (32.0f - (static_cast<float>(cellIdx) + frac) / MAP_RESOLUTION) * SIZE_OF_GRIDS;
    }
}

TEST(GridTerrainDataTest, UnloadedDefaults)
{
    GridTerrainData terrain;
    EXPECT_FLOAT_EQ(terrain.getHeight(0.0f, 0.0f), INVALID_HEIGHT);
    EXPECT_EQ(terrain.getArea(0.0f, 0.0f), 0u);
    EXPECT_FLOAT_EQ(terrain.getMinHeight(0.0f, 0.0f), MIN_HEIGHT);
    EXPECT_FLOAT_EQ(terrain.getLiquidLevel(0.0f, 0.0f), INVALID_HEIGHT);

    LiquidData const liq = terrain.GetLiquidData(0.0f, 0.0f, 0.0f, 2.0f, {});
    EXPECT_EQ(liq.Status, LIQUID_MAP_NO_WATER);
}

TEST(GridTerrainDataTest, MissingAndInvalidMagic)
{
    ScopedTempDir dir("errors");

    GridTerrainData terrain;
    EXPECT_EQ(terrain.Load((dir.path / "does_not_exist.map").string()), TerrainMapDataReadResult::NotFound);

    map_fileheader badHeader{};
    badHeader.mapMagic = 0xDEADBEEF;
    badHeader.versionMagic = MapVersionMagic;
    std::vector<char> buf;
    AppendPod(buf, badHeader);

    std::filesystem::path badFile = dir.path / "bad.map";
    WriteBytes(badFile, buf);
    EXPECT_EQ(terrain.Load(badFile.string()), TerrainMapDataReadResult::InvalidMagic);

    // Truncated area chunk must fail cleanly without leaving dirty area state
    std::vector<char> truncBuf(sizeof(map_fileheader), 0);
    map_fileheader truncHdr{};
    truncHdr.mapMagic = MapMagic.asUInt;
    truncHdr.versionMagic = MapVersionMagic;
    truncHdr.areaMapOffset = static_cast<uint32>(truncBuf.size());
    map_areaHeader areaHdr{ MapAreaMagic.asUInt, 0, 555 };
    AppendPod(truncBuf, areaHdr);
    truncHdr.areaMapSize = sizeof(areaHdr);
    std::memcpy(truncBuf.data(), &truncHdr, sizeof(truncHdr));

    std::filesystem::path truncFile = dir.path / "truncated_area.map";
    WriteBytes(truncFile, truncBuf);

    GridTerrainData truncTerrain;
    EXPECT_EQ(truncTerrain.Load(truncFile.string()), TerrainMapDataReadResult::InvalidAreaData);
    EXPECT_EQ(truncTerrain.getArea(0.0f, 0.0f), 0u);

    // Valid area chunk followed by truncated height chunk must not leave partial area state
    std::vector<char> partialBuf(sizeof(map_fileheader), 0);
    map_fileheader partialHdr{};
    partialHdr.mapMagic = MapMagic.asUInt;
    partialHdr.versionMagic = MapVersionMagic;
    partialHdr.areaMapOffset = static_cast<uint32>(partialBuf.size());
    map_areaHeader validAreaHdr{ MapAreaMagic.asUInt, MAP_AREA_NO_AREA, 999 };
    AppendPod(partialBuf, validAreaHdr);
    partialHdr.areaMapSize = sizeof(validAreaHdr);
    partialHdr.heightMapOffset = static_cast<uint32>(partialBuf.size());
    map_heightHeader badHeightHdr{ MapHeightMagic.asUInt, MAP_HEIGHT_AS_INT16, 0.0f, 100.0f };
    AppendPod(partialBuf, badHeightHdr); // missing V9/V8 payload
    partialHdr.heightMapSize = sizeof(badHeightHdr);
    std::memcpy(partialBuf.data(), &partialHdr, sizeof(partialHdr));

    std::filesystem::path partialFile = dir.path / "partial_height.map";
    WriteBytes(partialFile, partialBuf);

    GridTerrainData partialTerrain;
    EXPECT_EQ(partialTerrain.Load(partialFile.string()), TerrainMapDataReadResult::InvalidHeightData);
    EXPECT_EQ(partialTerrain.getArea(0.0f, 0.0f), 0u);
}

TEST(GridTerrainDataTest, FlatHeightGlobalAreaAndGlobalLiquid)
{
    ScopedTempDir dir("flat");
    std::vector<char> buf(sizeof(map_fileheader), 0);

    map_fileheader header{};
    header.mapMagic = MapMagic.asUInt;
    header.versionMagic = MapVersionMagic;

    header.areaMapOffset = static_cast<uint32>(buf.size());
    map_areaHeader areaHdr{ MapAreaMagic.asUInt, MAP_AREA_NO_AREA, 1234 };
    AppendPod(buf, areaHdr);
    header.areaMapSize = sizeof(areaHdr);

    header.heightMapOffset = static_cast<uint32>(buf.size());
    map_heightHeader heightHdr{ MapHeightMagic.asUInt, MAP_HEIGHT_NO_HEIGHT, 42.5f, 42.5f };
    AppendPod(buf, heightHdr);
    header.heightMapSize = sizeof(heightHdr);

    header.liquidMapOffset = static_cast<uint32>(buf.size());
    map_liquidHeader liqHdr{ MapLiquidMagic.asUInt, 256, 0 };
    AppendPod(buf, liqHdr);
    for (uint16 chunkIdx = 0; chunkIdx < 256; ++chunkIdx)
    {
        map_liquidChunkHeader chunkHdr{ 0, 0, chunkIdx, 1, 0 };
        map_liquidLayerHeader layerHdr{ ~uint64(0), 1, MAP_LIQUID_TYPE_WATER, MAP_LIQUID_LAYER_FLAT_HEIGHT, 0, 0, 8, 8 };
        float const liquidLevel = 50.0f;
        AppendPod(buf, chunkHdr);
        AppendPod(buf, layerHdr);
        AppendPod(buf, liquidLevel);
    }
    header.liquidMapSize = static_cast<uint32>(buf.size() - header.liquidMapOffset);

    std::memcpy(buf.data(), &header, sizeof(header));
    std::filesystem::path file = dir.path / "flat.map";
    WriteBytes(file, buf);

    GridTerrainData terrain;
    ASSERT_EQ(terrain.Load(file.string()), TerrainMapDataReadResult::Success);
    EXPECT_EQ(terrain.getArea(10.0f, 10.0f), 1234u);
    EXPECT_FLOAT_EQ(terrain.getHeight(10.0f, 10.0f), 42.5f);
    EXPECT_FLOAT_EQ(terrain.getLiquidLevel(10.0f, 10.0f), 50.0f);
}

TEST(GridTerrainDataTest, Uint16HeightInterpolationHolesAreaAndLiquid)
{
    ScopedTempDir dir("uint16");
    std::vector<char> buf(sizeof(map_fileheader), 0);

    map_fileheader header{};
    header.mapMagic = MapMagic.asUInt;
    header.versionMagic = MapVersionMagic;

    // Area map (16x16)
    header.areaMapOffset = static_cast<uint32>(buf.size());
    map_areaHeader areaHdr{ MapAreaMagic.asUInt, 0, 0 };
    AppendPod(buf, areaHdr);
    std::array<uint16, 16 * 16> areaMap{};
    areaMap[0] = 777;
    areaMap[1 * 16 + 2] = 888;
    AppendPod(buf, areaMap);
    header.areaMapSize = sizeof(areaHdr) + sizeof(areaMap);

    // Uint16 height map with linear slope h(ix, iy) = 10 + ix + 2*iy, min=10, max=10+65535 (multiplier=1.0)
    header.heightMapOffset = static_cast<uint32>(buf.size());
    map_heightHeader heightHdr{ MapHeightMagic.asUInt, MAP_HEIGHT_AS_INT16 | MAP_HEIGHT_HAS_FLIGHT_BOUNDS, 10.0f, 10.0f + 65535.0f };
    AppendPod(buf, heightHdr);

    std::array<uint16, 129 * 129> v9{};
    for (int ix = 0; ix < 129; ++ix)
        for (int iy = 0; iy < 129; ++iy)
            v9[ix * 129 + iy] = static_cast<uint16>(ix * 2 + iy * 4);

    std::array<uint16, 128 * 128> v8{};
    for (int ix = 0; ix < 128; ++ix)
        for (int iy = 0; iy < 128; ++iy)
            v8[ix * 128 + iy] = static_cast<uint16>(ix * 2 + iy * 4 + 3); // exact midpoint of linear plane

    AppendPod(buf, v9);
    AppendPod(buf, v8);

    // Flight bounds (flat minHeight = -100)
    std::array<int16, 9> maxHeights{};
    std::array<int16, 9> minHeights{};
    maxHeights.fill(500);
    minHeights.fill(-100);
    AppendPod(buf, maxHeights);
    AppendPod(buf, minHeights);
    header.heightMapSize = sizeof(heightHdr) + sizeof(v9) + sizeof(v8) + sizeof(maxHeights) + sizeof(minHeights);

    // Liquid map (4x4 sub-rect starting at offX=2, offY=2 in chunk 0)
    header.liquidMapOffset = static_cast<uint32>(buf.size());
    map_liquidHeader liqHdr{ MapLiquidMagic.asUInt, 1, 0 };
    map_liquidChunkHeader chunkHdr{ 0, 0, 0, 1, 0 };
    map_liquidLayerHeader layerHdr{ 0xFFFFuLL, 1, MAP_LIQUID_TYPE_WATER, 0, 2, 2, 4, 4 };
    AppendPod(buf, liqHdr);
    AppendPod(buf, chunkHdr);
    AppendPod(buf, layerHdr);
    std::array<float, 5 * 5> liqVerts{};
    liqVerts.fill(100.0f);
    liqVerts[1 * 5 + 2] = 125.5f;
    liqVerts[1 * 5 + 3] = 125.5f;
    liqVerts[2 * 5 + 2] = 125.5f;
    liqVerts[2 * 5 + 3] = 125.5f;
    AppendPod(buf, liqVerts);
    header.liquidMapSize = static_cast<uint32>(buf.size() - header.liquidMapOffset);

    // Hole at cell (0,0), holeRow=0, holeCol=0 => mask 0x0001 (covers x_int in [0,1], y_int in [0,1])
    header.holesOffset = static_cast<uint32>(buf.size());
    std::array<uint16, 16 * 16> holes{};
    holes[0] = 0x0001;
    AppendPod(buf, holes);
    header.holesSize = sizeof(holes);

    std::memcpy(buf.data(), &header, sizeof(header));
    std::filesystem::path file = dir.path / "uint16.map";
    WriteBytes(file, buf);

    GridTerrainData terrain;
    ASSERT_EQ(terrain.Load(file.string()), TerrainMapDataReadResult::Success);

    // Verify hole detection returns INVALID_HEIGHT
    EXPECT_FLOAT_EQ(terrain.getHeight(CellToWorldCoord(0, 0.5f), CellToWorldCoord(0, 0.5f)), INVALID_HEIGHT);

    // Verify all 4 triangles inside cell (10, 20): expected height = 10 + 2*(10+fx) + 4*(20+fy)
    constexpr float samples[4][2] = {
        { 0.4f, 0.2f }, // triangle 1: x+y < 1, x > y
        { 0.2f, 0.4f }, // triangle 2: x+y < 1, x <= y
        { 0.8f, 0.6f }, // triangle 3: x+y >= 1, x > y
        { 0.6f, 0.8f }  // triangle 4: x+y >= 1, x <= y
    };
    for (auto const& s : samples)
    {
        float const expected = 10.0f + 2.0f * (10.0f + s[0]) + 4.0f * (20.0f + s[1]);
        EXPECT_NEAR(terrain.getHeight(CellToWorldCoord(10, s[0]), CellToWorldCoord(20, s[1])), expected, 1e-3f);
    }

    // Verify area lookup
    EXPECT_EQ(terrain.getArea(CellToWorldCoord(0, 0.5f), CellToWorldCoord(0, 0.5f)), 777u);
    EXPECT_EQ(terrain.getArea(CellToWorldCoord(8, 0.5f), CellToWorldCoord(16, 0.5f)), 888u);

    // Verify flight min height
    EXPECT_NEAR(terrain.getMinHeight(-100.0f, -100.0f), -100.0f, 1e-2f);

    // Verify liquid level inside and outside sub-rect
    EXPECT_FLOAT_EQ(terrain.getLiquidLevel(CellToWorldCoord(3, 0.1f), CellToWorldCoord(4, 0.1f)), 125.5f);
    EXPECT_FLOAT_EQ(terrain.getLiquidLevel(CellToWorldCoord(0, 0.1f), CellToWorldCoord(0, 0.1f)), INVALID_HEIGHT);
}

TEST(GridTerrainDataTest, Uint8AndFloatHeights)
{
    ScopedTempDir dir("u8_float");

    // Uint8
    {
        std::vector<char> buf(sizeof(map_fileheader), 0);
        map_fileheader header{};
        header.mapMagic = MapMagic.asUInt;
        header.versionMagic = MapVersionMagic;
        header.heightMapOffset = static_cast<uint32>(buf.size());

        map_heightHeader heightHdr{ MapHeightMagic.asUInt, MAP_HEIGHT_AS_INT8, -50.0f, -50.0f + 255.0f };
        AppendPod(buf, heightHdr);

        std::array<uint8, 129 * 129> v9{};
        v9.fill(100);
        std::array<uint8, 128 * 128> v8{};
        v8.fill(100);
        AppendPod(buf, v9);
        AppendPod(buf, v8);
        header.heightMapSize = sizeof(heightHdr) + sizeof(v9) + sizeof(v8);

        std::memcpy(buf.data(), &header, sizeof(header));
        std::filesystem::path file = dir.path / "u8.map";
        WriteBytes(file, buf);

        GridTerrainData terrain;
        ASSERT_EQ(terrain.Load(file.string()), TerrainMapDataReadResult::Success);
        EXPECT_NEAR(terrain.getHeight(CellToWorldCoord(5, 0.3f), CellToWorldCoord(7, 0.7f)), 50.0f, 1e-3f);
    }

    // Float
    {
        std::vector<char> buf(sizeof(map_fileheader), 0);
        map_fileheader header{};
        header.mapMagic = MapMagic.asUInt;
        header.versionMagic = MapVersionMagic;
        header.heightMapOffset = static_cast<uint32>(buf.size());

        map_heightHeader heightHdr{ MapHeightMagic.asUInt, 0, 0.0f, 0.0f };
        AppendPod(buf, heightHdr);

        std::array<float, 129 * 129> v9{};
        v9.fill(123.75f);
        std::array<float, 128 * 128> v8{};
        v8.fill(123.75f);
        AppendPod(buf, v9);
        AppendPod(buf, v8);
        header.heightMapSize = sizeof(heightHdr) + sizeof(v9) + sizeof(v8);

        std::memcpy(buf.data(), &header, sizeof(header));
        std::filesystem::path file = dir.path / "flt.map";
        WriteBytes(file, buf);

        GridTerrainData terrain;
        ASSERT_EQ(terrain.Load(file.string()), TerrainMapDataReadResult::Success);
        EXPECT_NEAR(terrain.getHeight(CellToWorldCoord(12, 0.6f), CellToWorldCoord(15, 0.2f)), 123.75f, 1e-3f);
    }
}

TEST(GridTerrainLoaderTileCacheTest, ScansMapsVmapsMmapsAndHandlesEmptyMaps)
{
    ScopedTempDir dir("tilecache");
    std::filesystem::create_directories(dir.path / "maps");
    std::filesystem::create_directories(dir.path / "vmaps");
    std::filesystem::create_directories(dir.path / "mmaps");

    auto touch = [](std::filesystem::path const& p)
    {
        std::ofstream f(p, std::ios::binary);
        ASSERT_TRUE(f.is_open());
    };

    // Valid files across maps/, vmaps/ (Y_X order!), mmaps/, plus a 4-digit mapId and junk names
    touch(dir.path / "maps" / "0003248.map");
    touch(dir.path / "maps" / "10001234.map");
    touch(dir.path / "maps" / "not_a_tile.map");
    touch(dir.path / "maps" / "0009999.map"); // out-of-range coords (>= 64)
    touch(dir.path / "vmaps" / "000_48_32.vmtile"); // tileY=48, tileX=32
    touch(dir.path / "vmaps" / "000_10_20.vmtile"); // tileY=10, tileX=20
    touch(dir.path / "vmaps" / "000.vmtree");
    touch(dir.path / "mmaps" / "5302015.mmtile");
    touch(dir.path / "mmaps" / "530.mmap");

    GridTerrainLoader::ResetTileCache();
    std::string const dataPath = dir.path.string();

    EXPECT_TRUE(GridTerrainLoader::HasMapTile(0, 32, 48, dataPath));
    EXPECT_FALSE(GridTerrainLoader::HasMapTile(0, 48, 32, dataPath));
    EXPECT_TRUE(GridTerrainLoader::HasMapTile(1000, 12, 34, dataPath));

    // VMap uses Y_X in filename: 000_10_20.vmtile => gx=20, gy=10
    EXPECT_TRUE(GridTerrainLoader::HasVMapTile(0, 32, 48, dataPath));
    EXPECT_TRUE(GridTerrainLoader::HasVMapTile(0, 20, 10, dataPath));
    EXPECT_FALSE(GridTerrainLoader::HasVMapTile(0, 10, 20, dataPath));

    EXPECT_TRUE(GridTerrainLoader::HasMMapTile(530, 20, 15, dataPath));
    EXPECT_FALSE(GridTerrainLoader::HasMMapTile(530, 15, 20, dataPath));

    GridTerrainLoader::GridTileBitset map0Mask;
    ASSERT_TRUE(GridTerrainLoader::GetAvailableTilesForMap(0, map0Mask, dataPath));
    EXPECT_EQ(map0Mask.count(), 2u);
    EXPECT_TRUE(map0Mask.test(48 * MAX_NUMBER_OF_GRIDS + 32));
    EXPECT_TRUE(map0Mask.test(10 * MAX_NUMBER_OF_GRIDS + 20));

    // Empty map (e.g. map 999 with no files) has 0 tiles in cache
    GridTerrainLoader::GridTileBitset emptyMask;
    ASSERT_TRUE(GridTerrainLoader::GetAvailableTilesForMap(999, emptyMask, dataPath));
    EXPECT_EQ(emptyMask.count(), 0u);
    EXPECT_FALSE(GridTerrainLoader::HasMapTile(999, 32, 32, dataPath));

    // Non-existent DataDir falls back gracefully
    std::string const missingPath = (dir.path / "missing_subdir").string();
    EXPECT_FALSE(GridTerrainLoader::GetAvailableTilesForMap(0, emptyMask, missingPath));
    EXPECT_TRUE(GridTerrainLoader::HasMapTile(0, 32, 32, missingPath));

    // Valid DataDir with only maps/ (no vmaps/ or mmaps/ dirs) still scans cleanly
    ScopedTempDir mapsOnlyDir("tilecache_mapsonly");
    std::filesystem::create_directories(mapsOnlyDir.path / "maps");
    touch(mapsOnlyDir.path / "maps" / "0011213.map");
    GridTerrainLoader::GridTileBitset mapsOnlyMask;
    ASSERT_TRUE(GridTerrainLoader::GetAvailableTilesForMap(1, mapsOnlyMask, mapsOnlyDir.path.string()));
    EXPECT_EQ(mapsOnlyMask.count(), 1u);
    EXPECT_TRUE(mapsOnlyMask.test(13 * MAX_NUMBER_OF_GRIDS + 12));
    EXPECT_FALSE(GridTerrainLoader::HasVMapTile(1, 12, 13, mapsOnlyDir.path.string()));
    EXPECT_FALSE(GridTerrainLoader::HasMMapTile(1, 12, 13, mapsOnlyDir.path.string()));

    GridTerrainLoader::ResetTileCache();
}

TEST(GridTerrainLoaderTileCacheTest, ConcurrentMultiPathSnapshotsStayIsolated)
{
    ScopedTempDir dirA("tilecache_path_a");
    ScopedTempDir dirB("tilecache_path_b");
    std::filesystem::create_directories(dirA.path / "maps");
    std::filesystem::create_directories(dirB.path / "maps");

    auto touch = [](std::filesystem::path const& p)
    {
        std::ofstream f(p, std::ios::binary);
        ASSERT_TRUE(f.is_open());
    };
    touch(dirA.path / "maps" / "0001010.map");
    touch(dirB.path / "maps" / "0002020.map");

    GridTerrainLoader::ResetTileCache();
    std::string const pathA = dirA.path.string();
    std::string const pathB = dirB.path.string();

    constexpr int numThreads = 8;
    std::vector<std::thread> threads;
    threads.reserve(numThreads);
    for (int t = 0; t < numThreads; ++t)
    {
        threads.emplace_back([t, &pathA, &pathB]()
        {
            bool const useA = (t % 2) == 0;
            std::string const& myPath = useA ? pathA : pathB;
            uint16 const myCoord = useA ? 10 : 20;
            uint16 const otherCoord = useA ? 20 : 10;

            for (int iter = 0; iter < 200; ++iter)
            {
                EXPECT_TRUE(GridTerrainLoader::HasMapTile(0, myCoord, myCoord, myPath));
                EXPECT_FALSE(GridTerrainLoader::HasMapTile(0, otherCoord, otherCoord, myPath));

                GridTerrainLoader::GridTileBitset mask;
                ASSERT_TRUE(GridTerrainLoader::GetAvailableTilesForMap(0, mask, myPath));
                EXPECT_EQ(mask.count(), 1u);
                EXPECT_TRUE(mask.test(static_cast<std::size_t>(myCoord) * MAX_NUMBER_OF_GRIDS + myCoord));
            }
        });
    }

    for (auto& th : threads)
        th.join();

    GridTerrainLoader::ResetTileCache();
}

TEST(DynamicMapTreeLazyInitTest, EmptyTreeSafeAndFast)
{
    DynamicMapTree tree;
    EXPECT_EQ(tree.size(), 0);
    EXPECT_TRUE(tree.isInLineOfSight(0.0f, 0.0f, 0.0f, 10.0f, 10.0f, 10.0f, 1, VMAP::ModelIgnoreFlags::Nothing));
    EXPECT_FALSE(tree.isInLineOfSight(0.0f, 0.0f, 0.0f, std::numeric_limits<float>::quiet_NaN(), 0.0f, 0.0f, 1, VMAP::ModelIgnoreFlags::Nothing));
    EXPECT_FALSE(tree.isInLineOfSight(0.0f, 0.0f, 0.0f, std::numeric_limits<float>::infinity(), 0.0f, 0.0f, 1, VMAP::ModelIgnoreFlags::Nothing));
    EXPECT_TRUE(std::isinf(tree.getHeight(0.0f, 0.0f, 10.0f, 50.0f, 1)));
    EXPECT_LT(tree.getHeight(0.0f, 0.0f, 10.0f, 50.0f, 1), 0.0f);

    VMAP::AreaAndLiquidData data;
    EXPECT_FALSE(tree.GetAreaAndLiquidData(0.0f, 0.0f, 0.0f, 1, {}, data));

    tree.balance();
    tree.update(500);
    EXPECT_EQ(tree.size(), 0);
}

TEST(StaticMapTreeBitsetTest, TileFilenameAndBitsetTracking)
{
    EXPECT_EQ(VMAP::StaticMapTree::getTileFileName(0, 32, 48), "000_48_32.vmtile");
    EXPECT_EQ(VMAP::StaticMapTree::getTileFileName(530, 5, 7), "530_07_05.vmtile");

    // Non-tiled StaticMapTree tracks loaded tiles in bitset with O(1) memory
    VMAP::StaticMapTree tree(1, ".");
    EXPECT_EQ(tree.numLoadedTiles(), 0u);

    EXPECT_TRUE(tree.LoadMapTile(32, 48));
    EXPECT_TRUE(tree.LoadMapTile(32, 48)); // duplicate idempotent
    EXPECT_EQ(tree.numLoadedTiles(), 1u);

    EXPECT_TRUE(tree.LoadMapTile(10, 20));
    EXPECT_EQ(tree.numLoadedTiles(), 2u);

    EXPECT_FALSE(tree.LoadMapTile(MAX_NUMBER_OF_GRIDS, 0));
    EXPECT_EQ(tree.numLoadedTiles(), 2u);

    tree.UnloadMapTile(32, 48);
    EXPECT_EQ(tree.numLoadedTiles(), 1u);

    tree.UnloadMap();
    EXPECT_EQ(tree.numLoadedTiles(), 0u);
}

TEST(GridCellAndMapGridTest, LazyFarVisibleAndAtomicLoadedState)
{
    GridCellType cell;
    // Removing from an empty cell with unallocated far-visible container is a safe no-op
    cell.RemoveFarVisibleObject<Creature>(nullptr);
    cell.RemoveFarVisibleObject<GameObject>(nullptr);

    MapGridType grid(32, 48);
    EXPECT_EQ(grid.GetX(), 32u);
    EXPECT_EQ(grid.GetY(), 48u);
    EXPECT_EQ(grid.GetId(), 48u * MAX_NUMBER_OF_GRIDS + 32u);
    EXPECT_FALSE(grid.IsObjectDataLoaded());
    grid.SetObjectDataLoaded();
    EXPECT_TRUE(grid.IsObjectDataLoaded());
}

TEST(ObjectMgrCellGuidSetTest, IteratorStableAcrossReentrantInsert)
{
    CreatureData cData{};
    cData.mapid = 9999;
    cData.posX = 0.0f;
    cData.posY = 0.0f;
    cData.spawnMask = 0x01;

    GridCoord const gridCoord = Acore::ComputeGridCoord(cData.posX, cData.posY);

    std::vector<ObjectGuid::LowType> const initial = { 1000, 1001, 1002, 1003 };
    for (ObjectGuid::LowType guid : initial)
        sObjectMgr->AddCreatureToGrid(guid, &cData);

    // Mirror GridObjectLoader::LoadCreatures range-for iteration while a creature's
    // init script reentrantly inserts new spawns into the same grid GUID container.
    CellGuidSet const& guids = sObjectMgr->GetGridObjectGuids(9999, 0, gridCoord.GetId()).creatures;
    std::vector<ObjectGuid::LowType> visited;
    bool insertedReentrant = false;
    for (ObjectGuid::LowType const& guid : guids)
    {
        visited.push_back(guid);
        if (!insertedReentrant)
        {
            insertedReentrant = true;
            for (ObjectGuid::LowType extra = 2000; extra < 2064; ++extra)
                sObjectMgr->AddCreatureToGrid(extra, &cData);
        }
    }

    for (ObjectGuid::LowType guid : initial)
        EXPECT_NE(std::find(visited.begin(), visited.end(), guid), visited.end());

    // Clean up global ObjectMgr state
    for (ObjectGuid::LowType guid : initial)
        sObjectMgr->RemoveCreatureFromGrid(guid, &cData);
    for (ObjectGuid::LowType extra = 2000; extra < 2064; ++extra)
        sObjectMgr->RemoveCreatureFromGrid(extra, &cData);
    EXPECT_TRUE(sObjectMgr->GetGridObjectGuids(9999, 0, gridCoord.GetId()).creatures.empty());
}

TEST(WorldModelStoreConcurrencyTest, ParallelMissingAcquiresSafe)
{
    constexpr int numThreads = 8;
    std::vector<std::thread> threads;
    threads.reserve(numThreads);

    for (int t = 0; t < numThreads; ++t)
    {
        threads.emplace_back([t]()
        {
            for (int i = 0; i < 20; ++i)
            {
                auto model = sWorldModelStore->AcquireModelInstance(
                    "/nonexistent_vmap_dir/", "missing_model_" + std::to_string((t + i) % 4), 0);
                EXPECT_EQ(model, nullptr);
            }
        });
    }

    for (auto& th : threads)
        th.join();
}

class MapGridIntegrationTest : public ::testing::Test
{
protected:
    void SetUp() override
    {
        TestMap::EnsureDBC();

        _previousWorld = std::move(sWorld);
        _worldMock = new ::testing::NiceMock<WorldMock>();
        ON_CALL(*_worldMock, GetDataPath())
            .WillByDefault(::testing::ReturnRef(_dataPath));
        ON_CALL(*_worldMock, getBoolConfig(::testing::_))
            .WillByDefault(::testing::Return(false));
        ON_CALL(*_worldMock, getIntConfig(::testing::_))
            .WillByDefault(::testing::Return(0));
        ON_CALL(*_worldMock, getFloatConfig(::testing::_))
            .WillByDefault(::testing::Return(DEFAULT_VISIBILITY_DISTANCE));
        sWorld.reset(_worldMock);

        GridTerrainLoader::ResetTileCache();
    }

    void TearDown() override
    {
        GridTerrainLoader::ResetTileCache();
        sWorld = std::move(_previousWorld);
    }

    void SetDataPath(std::filesystem::path const& dir)
    {
        _dataPath = dir.string();
        if (!_dataPath.empty() && _dataPath.back() != '/')
            _dataPath.push_back('/');

        GridTerrainLoader::ResetTileCache();
    }

    std::unique_ptr<IWorld> _previousWorld;
    ::testing::NiceMock<WorldMock>* _worldMock{nullptr};
    std::string _dataPath{"./"};
};

TEST_F(MapGridIntegrationTest, LoadAllGridsSkipsEmptyGridsAndLoadsEmptyGridOnDemand)
{
    ScopedTempDir dir("map_sparse");
    std::filesystem::create_directories(dir.path / "maps");
    std::filesystem::create_directories(dir.path / "vmaps");
    std::filesystem::create_directories(dir.path / "mmaps");

    // Write one valid flat terrain tile for map 0 at grid (32, 32)
    std::vector<char> buf(sizeof(map_fileheader), 0);
    map_fileheader header{};
    header.mapMagic = MapMagic.asUInt;
    header.versionMagic = MapVersionMagic;
    header.heightMapOffset = static_cast<uint32>(buf.size());
    map_heightHeader heightHdr{ MapHeightMagic.asUInt, MAP_HEIGHT_NO_HEIGHT, 77.25f, 77.25f };
    AppendPod(buf, heightHdr);
    header.heightMapSize = sizeof(heightHdr);
    std::memcpy(buf.data(), &header, sizeof(header));
    WriteBytes(dir.path / "maps" / "0003232.map", buf);

    SetDataPath(dir.path);

    TestMap map;
    map.LoadAllGrids();

    // Only the single populated grid (32, 32) should be created & loaded, not all 4,096
    EXPECT_EQ(map.GetCreatedGridsCount(), 1u);
    EXPECT_EQ(map.GetLoadedGridsCount(), 1u);
    EXPECT_TRUE(map.IsGridCreated(GridCoord(32, 32)));
    EXPECT_TRUE(map.IsGridLoaded(GridCoord(32, 32)));
    EXPECT_FALSE(map.IsGridCreated(GridCoord(10, 10)));

    // Populated grid returns the real flat terrain height
    float const centerX = (CENTER_GRID_ID - 32.5f) * SIZE_OF_GRIDS;
    float const centerY = (CENTER_GRID_ID - 32.5f) * SIZE_OF_GRIDS;
    EXPECT_FLOAT_EQ(map.GetGridHeight(centerX, centerY), 77.25f);

    // Simulate player arriving on an empty void grid (10, 10) with radius 0 (single-cell edge case)
    float const emptyX = (CENTER_GRID_ID - 10.5f) * SIZE_OF_GRIDS;
    float const emptyY = (CENTER_GRID_ID - 10.5f) * SIZE_OF_GRIDS;
    map.LoadGridsInRange(Position(emptyX, emptyY, 0.0f), 0.0f);

    EXPECT_TRUE(map.IsGridCreated(GridCoord(10, 10)));
    EXPECT_TRUE(map.IsGridLoaded(GridCoord(10, 10)));
    EXPECT_EQ(map.GetCreatedGridsCount(), 2u);
    EXPECT_EQ(map.GetLoadedGridsCount(), 2u);
    EXPECT_FLOAT_EQ(map.GetGridHeight(emptyX, emptyY), INVALID_HEIGHT);

    // UnloadAll must decrement created/loaded grid counters back to 0
    map.UnloadAll();
    EXPECT_EQ(map.GetCreatedGridsCount(), 0u);
    EXPECT_EQ(map.GetLoadedGridsCount(), 0u);
}

TEST_F(MapGridIntegrationTest, CompletelyEmptyMapLoadsZeroGridsThenSupportsPlayerEntry)
{
    ScopedTempDir dir("map_completely_empty");
    std::filesystem::create_directories(dir.path / "maps");
    std::filesystem::create_directories(dir.path / "vmaps");
    std::filesystem::create_directories(dir.path / "mmaps");
    SetDataPath(dir.path);

    TestMap map;
    map.LoadAllGrids();

    EXPECT_EQ(map.GetCreatedGridsCount(), 0u);
    EXPECT_EQ(map.GetLoadedGridsCount(), 0u);

    // Player enters at origin (0, 0, 0) with normal visibility range -> only surrounding 4 grids load lazily
    map.LoadGridsInRange(Position(0.0f, 0.0f, 0.0f), 100.0f);
    EXPECT_GT(map.GetCreatedGridsCount(), 0u);
    EXPECT_LE(map.GetCreatedGridsCount(), 4u);
    EXPECT_EQ(map.GetLoadedGridsCount(), map.GetCreatedGridsCount());
    EXPECT_TRUE(map.IsGridLoaded(0.0f, 0.0f));

    map.UnloadAll();
    EXPECT_EQ(map.GetCreatedGridsCount(), 0u);
    EXPECT_EQ(map.GetLoadedGridsCount(), 0u);
}

TEST_F(MapGridIntegrationTest, MarkedCellsLazyAllocationAndConcurrentGridCreation)
{
    ScopedTempDir dir("map_concurrent");
    std::filesystem::create_directories(dir.path / "maps");
    std::filesystem::create_directories(dir.path / "vmaps");
    std::filesystem::create_directories(dir.path / "mmaps");
    SetDataPath(dir.path);

    TestMap map;

    // Lazy marked_cells behavior
    EXPECT_FALSE(map.isCellMarked(12345));
    map.resetMarkedCells(); // safe before allocation
    map.markCell(12345);
    EXPECT_TRUE(map.isCellMarked(12345));
    EXPECT_FALSE(map.isCellMarked(12346));
    map.resetMarkedCells();
    EXPECT_FALSE(map.isCellMarked(12345));

    // Concurrent EnsureGridCreated on same grid must create exactly once
    constexpr int numThreads = 8;
    std::vector<std::thread> threads;
    threads.reserve(numThreads);
    for (int i = 0; i < numThreads; ++i)
    {
        threads.emplace_back([&map]()
        {
            for (int iter = 0; iter < 50; ++iter)
            {
                map.EnsureGridCreated(GridCoord(32, 32));
                (void)map.GetGridHeight(0.0f, 0.0f);
            }
        });
    }

    for (auto& th : threads)
        th.join();

    EXPECT_EQ(map.GetCreatedGridsCount(), 1u);
    EXPECT_TRUE(map.IsGridCreated(GridCoord(32, 32)));

    // Exercise Cell::Visit and Cell::VisitCircle across a 2x2 grid boundary
    map.LoadGridsInRange(Position(0.0f, 0.0f, 0.0f), 200.0f);
    CountingGridVisitor visitor;
    Cell::VisitObjects(0.0f, 0.0f, &map, visitor, 200.0f); // > 4 cells -> triggers VisitCircle
    EXPECT_EQ(visitor.visits, 0u); // no cells created inside empty grids, must not crash

    map.UnloadAll();
}

TEST_F(MapGridIntegrationTest, VisitCircleRefreshesRightGridLoadedByLeftCallback)
{
    ScopedTempDir dir("map_visitcircle_refresh");
    std::filesystem::create_directories(dir.path / "maps");
    std::filesystem::create_directories(dir.path / "vmaps");
    std::filesystem::create_directories(dir.path / "mmaps");
    SetDataPath(dir.path);

    TestMap map;

    auto findGrid = [&map](uint16 gx, uint16 gy) -> MapGridType*
    {
        for (auto itr = map.begin(); itr != map.end(); ++itr)
        {
            MapGridType* g = itr->GetSource();
            if (g && g->GetX() == gx && g->GetY() == gy)
                return g;
        }
        return nullptr;
    };

    // For VisitObjects(0, 0, radius=200): begin=(253,253), end=(259,259), x_shift=2,
    // x_start=255, x_end=257. Trapezoid step=1 visits xLeft=254 (grid 31, cell 6) and
    // xRight=258 (grid 32, cell 2) at y=258 (grid 32, cell 2).
    float const leftX = (CENTER_GRID_CELL_ID - 254.5f) * SIZE_OF_GRID_CELL;
    float const rightX = (CENTER_GRID_CELL_ID - 258.5f) * SIZE_OF_GRID_CELL;
    float const rowY = (CENTER_GRID_CELL_ID - 258.5f) * SIZE_OF_GRID_CELL;

    // Load only the left grid (31, 32); keep right grid (32, 32) unloaded initially
    map.LoadGrid(leftX, rowY);
    ASSERT_TRUE(map.IsGridLoaded(GridCoord(31, 32)));
    ASSERT_FALSE(map.IsGridLoaded(GridCoord(32, 32)));

    TestCreature leftCreature;
    leftCreature.ForceInitValues(1, 100);
    TestCreature rightCreature;
    rightCreature.ForceInitValues(2, 101);

    MapGridType* leftGrid = findGrid(31, 32);
    ASSERT_NE(leftGrid, nullptr);
    leftGrid->AddGridObject(6, 2, static_cast<Creature*>(&leftCreature));

    RightGridLoadingVisitor visitor{ map, leftCreature, rightCreature, rightX, rowY };
    Cell::VisitObjects(0.0f, 0.0f, &map, visitor, 200.0f);

    EXPECT_TRUE(visitor.sawLeft);
    EXPECT_TRUE(visitor.sawRight);

    leftCreature.RemoveFromGrid();
    rightCreature.RemoveFromGrid();
    map.UnloadAll();
}
