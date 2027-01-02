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

#include "GridDefines.h"
#include "GridTerrainData.h"
#include "gtest/gtest.h"
#include <array>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

namespace
{
    struct TempMapFile
    {
        std::filesystem::path Path;

        explicit TempMapFile(std::string const& name)
        {
            Path = std::filesystem::temp_directory_path() / name;
        }

        ~TempMapFile()
        {
            std::error_code ec;
            std::filesystem::remove(Path, ec);
        }
    };

    struct SyntheticLiquidLayer
    {
        map_liquidLayerHeader Header{};
        float FlatHeight{ 0.0f };
        std::vector<float> Heights;
    };

    struct SyntheticLiquidChunk
    {
        uint16 ChunkIndex{ 0 };
        uint64 DeepMask{ 0 };
        uint64 FishableMask{ 0xFFFFFFFFFFFFFFFFuLL };
        std::vector<SyntheticLiquidLayer> Layers;
    };

    // World coordinates inside grid (31, 31) where world X, Y lie in (0, 533.3333].
    // Chunk (chunkRow, chunkCol) in [0..15]x[0..15], sub-tile (subRow, subCol) in [0..8)x[0..8).
    void ChunkTileToWorld(int chunkRow, int chunkCol, float subRow, float subCol, float& outX, float& outY)
    {
        float const tileSize = SIZE_OF_GRIDS / static_cast<float>(MAP_RESOLUTION);
        outX = SIZE_OF_GRIDS - (static_cast<float>(chunkRow * 8) + subRow) * tileSize;
        outY = SIZE_OF_GRIDS - (static_cast<float>(chunkCol * 8) + subCol) * tileSize;
    }

    void WriteSyntheticMapV10(
        std::filesystem::path const& path,
        float gridHeight,
        std::array<uint16, 16 * 16> const* holes,
        std::vector<SyntheticLiquidChunk> const* liquidChunks = nullptr,
        std::array<int16, 9> const* maxHeights = nullptr,
        std::array<int16, 9> const* minHeights = nullptr,
        std::array<uint64, 4> const* impassable = nullptr)
    {
        map_fileheader header{};
        header.mapMagic = MapMagic.asUInt;
        header.versionMagic = MapVersionMagic;
        header.buildMagic = 12340;

        map_areaHeader areaHeader{};
        areaHeader.fourcc = MapAreaMagic.asUInt;
        areaHeader.flags = MAP_AREA_NO_AREA;
        areaHeader.gridArea = 42;

        map_heightHeader heightHeader{};
        heightHeader.fourcc = MapHeightMagic.asUInt;
        heightHeader.flags = MAP_HEIGHT_NO_HEIGHT;
        heightHeader.gridHeight = gridHeight;
        heightHeader.gridMaxHeight = gridHeight;
        if (maxHeights && minHeights)
            heightHeader.flags |= MAP_HEIGHT_HAS_FLIGHT_BOUNDS;

        header.areaMapOffset = sizeof(map_fileheader);
        header.areaMapSize = sizeof(map_areaHeader);
        header.heightMapOffset = header.areaMapOffset + header.areaMapSize;
        header.heightMapSize = sizeof(map_heightHeader) + ((maxHeights && minHeights) ? 36u : 0u);

        uint32 nextOffset = header.heightMapOffset + header.heightMapSize;

        map_liquidHeader liquidHeader{};
        if (liquidChunks && !liquidChunks->empty())
        {
            uint32 liqSize = sizeof(map_liquidHeader);
            for (SyntheticLiquidChunk const& chunk : *liquidChunks)
            {
                liqSize += sizeof(map_liquidChunkHeader);
                for (SyntheticLiquidLayer const& layer : chunk.Layers)
                {
                    liqSize += sizeof(map_liquidLayerHeader);
                    if (layer.Header.flags & MAP_LIQUID_LAYER_FLAT_HEIGHT)
                        liqSize += sizeof(float);
                    else
                        liqSize += static_cast<uint32>(layer.Heights.size() * sizeof(float));
                }
            }

            liquidHeader.fourcc = MapLiquidMagic.asUInt;
            liquidHeader.chunkCount = static_cast<uint16>(liquidChunks->size());
            liquidHeader.reserved = 0;

            header.liquidMapOffset = nextOffset;
            header.liquidMapSize = liqSize;
            nextOffset += liqSize;
        }

        if (holes)
        {
            header.holesOffset = nextOffset;
            header.holesSize = static_cast<uint32>(sizeof(*holes));
            nextOffset += header.holesSize;
        }

        if (impassable)
        {
            header.impassableOffset = nextOffset;
            header.impassableSize = static_cast<uint32>(sizeof(*impassable));
        }

        std::ofstream out(path, std::ios::binary | std::ios::trunc);
        ASSERT_TRUE(out.is_open());
        out.write(reinterpret_cast<char const*>(&header), sizeof(header));
        out.write(reinterpret_cast<char const*>(&areaHeader), sizeof(areaHeader));
        out.write(reinterpret_cast<char const*>(&heightHeader), sizeof(heightHeader));
        if (maxHeights && minHeights)
        {
            out.write(reinterpret_cast<char const*>(maxHeights->data()), sizeof(*maxHeights));
            out.write(reinterpret_cast<char const*>(minHeights->data()), sizeof(*minHeights));
        }

        if (liquidChunks && !liquidChunks->empty())
        {
            out.write(reinterpret_cast<char const*>(&liquidHeader), sizeof(liquidHeader));
            for (SyntheticLiquidChunk const& chunk : *liquidChunks)
            {
                map_liquidChunkHeader ch{};
                ch.deepMask = chunk.DeepMask;
                ch.fishableMask = chunk.FishableMask;
                ch.chunkIndex = chunk.ChunkIndex;
                ch.layerCount = static_cast<uint16>(chunk.Layers.size());
                ch.reserved = 0;
                out.write(reinterpret_cast<char const*>(&ch), sizeof(ch));

                for (SyntheticLiquidLayer const& layer : chunk.Layers)
                {
                    out.write(reinterpret_cast<char const*>(&layer.Header), sizeof(layer.Header));
                    if (layer.Header.flags & MAP_LIQUID_LAYER_FLAT_HEIGHT)
                        out.write(reinterpret_cast<char const*>(&layer.FlatHeight), sizeof(float));
                    else
                    {
                        out.write(
                            reinterpret_cast<char const*>(layer.Heights.data()),
                            layer.Heights.size() * sizeof(float));
                    }
                }
            }
        }

        if (holes)
            out.write(reinterpret_cast<char const*>(holes->data()), sizeof(*holes));

        if (impassable)
            out.write(reinterpret_cast<char const*>(impassable->data()), sizeof(*impassable));
    }

    SyntheticLiquidLayer MakeFlatLayer(uint16 entry, uint8 liqFlag, uint8 ox, uint8 oy,
        uint8 w, uint8 h, uint64 existsMask, float level)
    {
        SyntheticLiquidLayer layer;
        layer.Header.existsMask = existsMask;
        layer.Header.liquidEntry = entry;
        layer.Header.liquidFlags = liqFlag;
        layer.Header.flags = MAP_LIQUID_LAYER_FLAT_HEIGHT;
        layer.Header.offsetX = ox;
        layer.Header.offsetY = oy;
        layer.Header.width = w;
        layer.Header.height = h;
        layer.FlatHeight = level;
        return layer;
    }
}

TEST(GridTerrainDataTest, FlatTileHonorsTerrainHoles)
{
    TempMapFile tmp("ac_test_flat_holes.map");
    std::array<uint16, 16 * 16> holes{};
    holes[0] = 0xFFFF; // chunk (0, 0): all holes
    holes[1] = 0x0000; // chunk (0, 1): no holes
    holes[2] = 0x0001; // chunk (0, 2): top-left 2x2 sub-tile hole

    WriteSyntheticMapV10(tmp.Path, 400.0f, &holes);

    GridTerrainData terrain;
    ASSERT_EQ(terrain.Load(tmp.Path.string()), TerrainMapDataReadResult::Success);

    float wx = 0.0f;
    float wy = 0.0f;
    ChunkTileToWorld(0, 0, 3.5f, 3.5f, wx, wy);
    EXPECT_FLOAT_EQ(terrain.getHeight(wx, wy), INVALID_HEIGHT);

    ChunkTileToWorld(0, 1, 3.5f, 3.5f, wx, wy);
    EXPECT_FLOAT_EQ(terrain.getHeight(wx, wy), 400.0f);

    ChunkTileToWorld(0, 2, 0.5f, 0.5f, wx, wy);
    EXPECT_FLOAT_EQ(terrain.getHeight(wx, wy), INVALID_HEIGHT);

    ChunkTileToWorld(0, 2, 4.5f, 4.5f, wx, wy);
    EXPECT_FLOAT_EQ(terrain.getHeight(wx, wy), 400.0f);
}

TEST(GridTerrainDataTest, FlatTileWithoutHolesReturnsGridHeight)
{
    TempMapFile tmp("ac_test_flat_noholes.map");
    WriteSyntheticMapV10(tmp.Path, 77.73f, nullptr);

    GridTerrainData terrain;
    ASSERT_EQ(terrain.Load(tmp.Path.string()), TerrainMapDataReadResult::Success);

    float wx = 0.0f;
    float wy = 0.0f;
    ChunkTileToWorld(5, 7, 2.5f, 6.5f, wx, wy);
    EXPECT_FLOAT_EQ(terrain.getHeight(wx, wy), 77.73f);
    EXPECT_FLOAT_EQ(terrain.getMinHeight(wx, wy), MIN_HEIGHT);
    EXPECT_FLOAT_EQ(terrain.getMaxHeight(wx, wy), MAX_HEIGHT);
    EXPECT_FALSE(terrain.isImpassable(wx, wy, 10.0f));
}

TEST(GridTerrainDataTest, FlightBoundsMaxAndMinAcrossAllEightTriangles)
{
    TempMapFile tmp("ac_test_mfbo.map");
    std::array<int16, 9> const maxH = { 1000, 1100, 1200, 1300, 1400, 1500, 1600, 1700, 1800 };
    std::array<int16, 9> const minH = { -100, -200, -300, -400, -500, -600, -700, -800, -900 };
    WriteSyntheticMapV10(tmp.Path, 0.0f, nullptr, nullptr, &maxH, &minH);

    GridTerrainData terrain;
    ASSERT_EQ(terrain.Load(tmp.Path.string()), TerrainMapDataReadResult::Success);

    static uint32 constexpr indices[8][3] =
    {
        { 3, 0, 4 },
        { 0, 1, 4 },
        { 1, 2, 4 },
        { 2, 5, 4 },
        { 5, 8, 4 },
        { 8, 7, 4 },
        { 7, 6, 4 },
        { 6, 3, 4 }
    };
    static float constexpr coords[9][2] =
    {
        { 0.0f, 0.0f },
        { 0.0f, -266.66666f },
        { 0.0f, -533.33331f },
        { -266.66666f, 0.0f },
        { -266.66666f, -266.66666f },
        { -266.66666f, -533.33331f },
        { -533.33331f, 0.0f },
        { -533.33331f, -266.66666f },
        { -533.33331f, -533.33331f }
    };

    for (uint32 tri = 0; tri < 8; ++tri)
    {
        uint32 const i0 = indices[tri][0];
        uint32 const i1 = indices[tri][1];
        uint32 const i2 = indices[tri][2];
        float const gx = (coords[i0][0] + coords[i1][0] + coords[i2][0]) / 3.0f;
        float const gy = (coords[i0][1] + coords[i1][1] + coords[i2][1]) / 3.0f;
        float const wx = SIZE_OF_GRIDS + gx;
        float const wy = SIZE_OF_GRIDS + gy;

        float const expectedMax = (static_cast<float>(maxH[i0]) + static_cast<float>(maxH[i1]) +
            static_cast<float>(maxH[i2])) / 3.0f;
        float const expectedMin = (static_cast<float>(minH[i0]) + static_cast<float>(minH[i1]) +
            static_cast<float>(minH[i2])) / 3.0f;

        EXPECT_NEAR(terrain.getMaxHeight(wx, wy), expectedMax, 1e-2f) << "tri=" << tri;
        EXPECT_NEAR(terrain.getMinHeight(wx, wy), expectedMin, 1e-2f) << "tri=" << tri;
    }
}

TEST(GridTerrainDataTest, V10MultiLayerStackedAndLayer2Only)
{
    TempMapFile tmp("ac_test_v10_multilayer.map");
    SyntheticLiquidChunk chunk;
    chunk.ChunkIndex = 0; // chunk (0, 0)
    // Layer 0: Ocean at z=10 covering only sub-tiles x=0..3, y=0..3
    chunk.Layers.push_back(MakeFlatLayer(2, MAP_LIQUID_TYPE_OCEAN, 0, 0, 4, 4, 0xFFFFuLL, 10.0f));
    // Layer 1: Wintergrasp Water (81) at z=353.2 covering sub-tiles x=2..5, y=0..3
    chunk.Layers.push_back(MakeFlatLayer(81, MAP_LIQUID_TYPE_WATER, 2, 0, 4, 4, 0xFFFFuLL, 353.2f));

    std::vector<SyntheticLiquidChunk> chunks;
    chunks.push_back(chunk);
    WriteSyntheticMapV10(tmp.Path, 0.0f, nullptr, &chunks);

    GridTerrainData terrain;
    ASSERT_EQ(terrain.Load(tmp.Path.string()), TerrainMapDataReadResult::Success);

    float wx = 0.0f;
    float wy = 0.0f;

    // Layer-2-only tile (subRow=1, subCol=4): layer 0 does not cover col 4, layer 1 does.
    ChunkTileToWorld(0, 0, 1.5f, 4.5f, wx, wy);
    LiquidData const layer2Only = terrain.GetLiquidData(wx, wy, 352.0f, 2.0f, {});
    EXPECT_EQ(layer2Only.Status, LIQUID_MAP_IN_WATER);
    EXPECT_EQ(layer2Only.Entry, 81u);
    EXPECT_NEAR(layer2Only.Level, 353.2f, 1e-3f);

    // Stacked tile (subRow=1, subCol=2): covered by both layer 0 (z=10) and layer 1 (z=353.2).
    ChunkTileToWorld(0, 0, 1.5f, 2.5f, wx, wy);

    // Below both layers (z=5): first layer above z (layer 0) wins.
    LiquidData const belowBoth = terrain.GetLiquidData(wx, wy, 5.0f, 2.0f, {});
    EXPECT_EQ(belowBoth.Status, LIQUID_MAP_UNDER_WATER);
    EXPECT_EQ(belowBoth.Entry, 2u);
    EXPECT_NEAR(belowBoth.Level, 10.0f, 1e-3f);

    // Between layer 0 (10) and layer 1 (353.2): z=352 is above layer 0 and below layer 1 -> layer 1 wins.
    LiquidData const between = terrain.GetLiquidData(wx, wy, 352.0f, 2.0f, {});
    EXPECT_EQ(between.Status, LIQUID_MAP_IN_WATER);
    EXPECT_EQ(between.Entry, 81u);
    EXPECT_NEAR(between.Level, 353.2f, 1e-3f);

    // Above both layers (z=400): highest surface below z (layer 1 at 353.2) wins as ABOVE_WATER.
    LiquidData const aboveBoth = terrain.GetLiquidData(wx, wy, 400.0f, 2.0f, {});
    EXPECT_EQ(aboveBoth.Status, LIQUID_MAP_ABOVE_WATER);
    EXPECT_EQ(aboveBoth.Entry, 81u);
    EXPECT_NEAR(aboveBoth.Level, 353.2f, 1e-3f);
}

TEST(GridTerrainDataTest, V10BilinearInterpolationAndCrossChunkSeamIsolation)
{
    TempMapFile tmp("ac_test_v10_bilinear_seam.map");

    // Chunk (0, 0): 1x1 sloped border tile at (ox=7, oy=0) with corners (100, 110, 120, 130)
    // Exact bilinear at (fracRow=0.25, fracCol=0.75):
    // top = 100 + 10*0.75 = 107.5; bottom = 120 + 10*0.75 = 127.5; h = 107.5 + 20*0.25 = 112.5
    SyntheticLiquidChunk chunk0;
    chunk0.ChunkIndex = 0; // (0, 0)
    SyntheticLiquidLayer sloped;
    sloped.Header.existsMask = 1uLL;
    sloped.Header.liquidEntry = 5;
    sloped.Header.liquidFlags = MAP_LIQUID_TYPE_WATER;
    sloped.Header.flags = 0;
    sloped.Header.offsetX = 7;
    sloped.Header.offsetY = 0;
    sloped.Header.width = 1;
    sloped.Header.height = 1;
    sloped.Heights = { 100.0f, 110.0f, 120.0f, 130.0f };
    chunk0.Layers.push_back(sloped);

    // Adjacent chunk (0, 1) sharing the col=8 seam has completely different liquid height (350.0).
    SyntheticLiquidChunk chunk1;
    chunk1.ChunkIndex = 1; // (0, 1)
    chunk1.Layers.push_back(MakeFlatLayer(1, MAP_LIQUID_TYPE_WATER, 0, 0, 1, 1, 1uLL, 350.0f));

    std::vector<SyntheticLiquidChunk> chunks;
    chunks.push_back(chunk0);
    chunks.push_back(chunk1);
    WriteSyntheticMapV10(tmp.Path, 0.0f, nullptr, &chunks);

    GridTerrainData terrain;
    ASSERT_EQ(terrain.Load(tmp.Path.string()), TerrainMapDataReadResult::Success);

    float wx = 0.0f;
    float wy = 0.0f;
    ChunkTileToWorld(0, 0, 0.25f, 7.75f, wx, wy);
    EXPECT_NEAR(terrain.getLiquidLevel(wx, wy), 112.5f, 1e-3f);
    LiquidData const ld0 = terrain.GetLiquidData(wx, wy, 111.0f, 2.0f, {});
    EXPECT_EQ(ld0.Status, LIQUID_MAP_IN_WATER);
    EXPECT_NEAR(ld0.Level, 112.5f, 1e-3f);

    // Adjacent chunk (0, 1) border tile keeps its own 350.0 height intact.
    ChunkTileToWorld(0, 1, 0.25f, 0.25f, wx, wy);
    EXPECT_NEAR(terrain.getLiquidLevel(wx, wy), 350.0f, 1e-3f);
}

TEST(GridTerrainDataTest, V10DryTerrainHoleInLiquidChunkReturnsNoWater)
{
    TempMapFile tmp("ac_test_v10_dry_hole.map");
    std::array<uint16, 16 * 16> holes{};
    holes[0] = 0xFFFF; // chunk (0, 0) is a terrain hole (getHeight == INVALID_HEIGHT)

    // Liquid exists ONLY on tile (0, 0) (bit 0); tile (4, 4) is dry (existsMask bit is 0).
    SyntheticLiquidChunk chunk;
    chunk.ChunkIndex = 0;
    chunk.Layers.push_back(MakeFlatLayer(5, MAP_LIQUID_TYPE_WATER, 0, 0, 8, 8, 1uLL, 50.0f));

    std::vector<SyntheticLiquidChunk> chunks;
    chunks.push_back(chunk);
    WriteSyntheticMapV10(tmp.Path, 100.0f, &holes, &chunks);

    GridTerrainData terrain;
    ASSERT_EQ(terrain.Load(tmp.Path.string()), TerrainMapDataReadResult::Success);

    float wx = 0.0f;
    float wy = 0.0f;
    // Dry hole tile (4, 4): must NOT return phantom -500 water.
    ChunkTileToWorld(0, 0, 4.5f, 4.5f, wx, wy);
    LiquidData const dry = terrain.GetLiquidData(wx, wy, 50.0f, 2.0f, {});
    EXPECT_EQ(dry.Status, LIQUID_MAP_NO_WATER);
    EXPECT_FLOAT_EQ(terrain.getLiquidLevel(wx, wy), INVALID_HEIGHT);

    // Wet tile (0, 0) over hole: real water at 50.0 still works.
    ChunkTileToWorld(0, 0, 0.5f, 0.5f, wx, wy);
    LiquidData const wet = terrain.GetLiquidData(wx, wy, 49.0f, 2.0f, {});
    EXPECT_EQ(wet.Status, LIQUID_MAP_IN_WATER);
    EXPECT_NEAR(wet.Level, 50.0f, 1e-3f);
}

TEST(GridTerrainDataTest, V10PerTileDeepAndFishableMasks)
{
    TempMapFile tmp("ac_test_v10_deep_fishable.map");

    // Chunk (0, 0): Ocean with only tile (0, 1) (bit 1) marked deep, and only tile (0, 0) (bit 0) fishable.
    SyntheticLiquidChunk oceanChunk;
    oceanChunk.ChunkIndex = 0;
    oceanChunk.DeepMask = (1uLL << 1);
    oceanChunk.FishableMask = (1uLL << 0);
    oceanChunk.Layers.push_back(MakeFlatLayer(2, MAP_LIQUID_TYPE_OCEAN, 0, 0, 8, 8, 0xFFFFFFFFFFFFFFFFuLL, 0.0f));

    // Chunk (0, 1): River (non-ocean) with default all-ones DeepMask (~0) must NOT set DARK_WATER.
    SyntheticLiquidChunk riverChunk;
    riverChunk.ChunkIndex = 1;
    riverChunk.DeepMask = 0xFFFFFFFFFFFFFFFFuLL;
    riverChunk.FishableMask = 0xFFFFFFFFFFFFFFFFuLL;
    riverChunk.Layers.push_back(MakeFlatLayer(1, MAP_LIQUID_TYPE_WATER, 0, 0, 8, 8, 0xFFFFFFFFFFFFFFFFuLL, 0.0f));

    std::vector<SyntheticLiquidChunk> chunks;
    chunks.push_back(oceanChunk);
    chunks.push_back(riverChunk);
    WriteSyntheticMapV10(tmp.Path, -50.0f, nullptr, &chunks);

    GridTerrainData terrain;
    ASSERT_EQ(terrain.Load(tmp.Path.string()), TerrainMapDataReadResult::Success);

    float wx = 0.0f;
    float wy = 0.0f;

    // Ocean tile (0, 0): shallow (no DARK_WATER), fishable.
    ChunkTileToWorld(0, 0, 0.5f, 0.5f, wx, wy);
    LiquidData const shallow = terrain.GetLiquidData(wx, wy, -1.0f, 2.0f, {});
    EXPECT_EQ(shallow.Status, LIQUID_MAP_IN_WATER);
    EXPECT_EQ(shallow.Flags & MAP_LIQUID_TYPE_DARK_WATER, 0u);
    EXPECT_TRUE(shallow.IsFishable);

    // Adjacent ocean tile (0, 1): deep (DARK_WATER set), non-fishable.
    ChunkTileToWorld(0, 0, 0.5f, 1.5f, wx, wy);
    LiquidData const deep = terrain.GetLiquidData(wx, wy, -1.0f, 2.0f, {});
    EXPECT_EQ(deep.Status, LIQUID_MAP_IN_WATER);
    EXPECT_NE(deep.Flags & MAP_LIQUID_TYPE_DARK_WATER, 0u);
    EXPECT_FALSE(deep.IsFishable);

    // River tile in chunk (0, 1): non-ocean must never get DARK_WATER even with deepMask == ~0.
    ChunkTileToWorld(0, 1, 0.5f, 0.5f, wx, wy);
    LiquidData const river = terrain.GetLiquidData(wx, wy, -1.0f, 2.0f, {});
    EXPECT_EQ(river.Status, LIQUID_MAP_IN_WATER);
    EXPECT_EQ(river.Flags & MAP_LIQUID_TYPE_DARK_WATER, 0u);
    EXPECT_TRUE(river.IsFishable);
}

TEST(GridTerrainDataTest, V10ImpassableChunkBitmask)
{
    TempMapFile tmp("ac_test_v10_impassable.map");
    std::array<uint64, 4> impassable{};
    // Flag chunk (3, 0) -> idx = 3*16 + 0 = 48, and chunk (12, 5) -> idx = 12*16 + 5 = 197
    impassable[48 >> 6] |= (1uLL << (48 & 63));
    impassable[197 >> 6] |= (1uLL << (197 & 63));

    WriteSyntheticMapV10(tmp.Path, 10.0f, nullptr, nullptr, nullptr, nullptr, &impassable);

    GridTerrainData terrain;
    ASSERT_EQ(terrain.Load(tmp.Path.string()), TerrainMapDataReadResult::Success);

    float wx = 0.0f;
    float wy = 0.0f;
    ChunkTileToWorld(3, 0, 4.0f, 4.0f, wx, wy);
    EXPECT_TRUE(terrain.isImpassable(wx, wy, 10.0f));

    ChunkTileToWorld(3, 1, 4.0f, 4.0f, wx, wy);
    EXPECT_FALSE(terrain.isImpassable(wx, wy, 10.0f));

    ChunkTileToWorld(12, 5, 1.0f, 7.0f, wx, wy);
    EXPECT_TRUE(terrain.isImpassable(wx, wy, 10.0f));

    ChunkTileToWorld(12, 4, 1.0f, 7.0f, wx, wy);
    EXPECT_FALSE(terrain.isImpassable(wx, wy, 10.0f));
}

TEST(GridTerrainDataTest, ImpassableChunkStartsAtItsLowestTerrainHeight)
{
    constexpr uint32 V9_SIDE = 129;
    constexpr uint32 V8_SIDE = 128;
    constexpr uint32 FLAGGED_ROW = 3;
    constexpr uint32 FLAGGED_COL = 4;

    // Terrain at 100, a dip to 60 in the middle of the flagged chunk and one to 20 in its neighbor
    auto const buildHeights = [](auto base, auto dip, auto neighborDip)
    {
        std::vector<decltype(base)> heights(V9_SIDE * V9_SIDE + V8_SIDE * V8_SIDE, base);
        heights[V9_SIDE * V9_SIDE + (FLAGGED_ROW * 8 + 5) * V8_SIDE + FLAGGED_COL * 8 + 2] = dip;
        heights[(FLAGGED_ROW * 8 + 4) * V9_SIDE + (FLAGGED_COL + 1) * 8 + 4] = neighborDip;
        return heights;
    };

    auto const check = [](uint32 heightFlags, auto const& heights)
    {
        TempMapFile tmp("ac_test_impassable_bottom.map");
        uint32 const heightBytes = static_cast<uint32>(heights.size() * sizeof(heights[0]));

        std::array<uint64, 4> impassable{};
        uint32 const idx = FLAGGED_ROW * 16 + FLAGGED_COL;
        impassable[idx >> 6] |= uint64(1) << (idx & 63);

        map_fileheader header{};
        header.mapMagic = MapMagic.asUInt;
        header.versionMagic = MapVersionMagic;
        header.heightMapOffset = sizeof(map_fileheader);
        header.heightMapSize = sizeof(map_heightHeader) + heightBytes;
        header.impassableOffset = header.heightMapOffset + header.heightMapSize;
        header.impassableSize = sizeof(impassable);

        map_heightHeader heightHeader{};
        heightHeader.fourcc = MapHeightMagic.asUInt;
        heightHeader.flags = heightFlags;
        heightHeader.gridHeight = 20.0f;
        heightHeader.gridMaxHeight = 100.0f;

        {
            std::ofstream out(tmp.Path, std::ios::binary | std::ios::trunc);
            ASSERT_TRUE(out.is_open());
            out.write(reinterpret_cast<char const*>(&header), sizeof(header));
            out.write(reinterpret_cast<char const*>(&heightHeader), sizeof(heightHeader));
            out.write(reinterpret_cast<char const*>(heights.data()), heightBytes);
            out.write(reinterpret_cast<char const*>(impassable.data()), sizeof(impassable));
        }

        GridTerrainData terrain;
        ASSERT_EQ(terrain.Load(tmp.Path.string()), TerrainMapDataReadResult::Success);

        float wx = 0.0f;
        float wy = 0.0f;
        ChunkTileToWorld(FLAGGED_ROW, FLAGGED_COL, 1.5f, 1.5f, wx, wy);
        EXPECT_TRUE(terrain.isImpassable(wx, wy, 100.0f));
        EXPECT_TRUE(terrain.isImpassable(wx, wy, 60.0f));
        EXPECT_FALSE(terrain.isImpassable(wx, wy, 59.0f));

        ChunkTileToWorld(FLAGGED_ROW, FLAGGED_COL + 1, 1.5f, 1.5f, wx, wy);
        EXPECT_FALSE(terrain.isImpassable(wx, wy, 100.0f));
    };

    check(MAP_HEIGHT_AS_INT16, buildHeights(uint16(65535), uint16(32768), uint16(0)));
    check(MAP_HEIGHT_AS_INT8, buildHeights(uint8(255), uint8(127), uint8(0)));
    check(0, buildHeights(100.0f, 60.0f, 20.0f));
}

TEST(GridTerrainDataTest, RejectsMalformedImpassableAndTruncatedLiquidSize)
{
    // Nonempty impassable section with offset 0 must be rejected.
    TempMapFile badImp("ac_test_bad_impassable_off0.map");
    WriteSyntheticMapV10(badImp.Path, 10.0f, nullptr);
    {
        std::fstream fs(badImp.Path, std::ios::binary | std::ios::in | std::ios::out);
        ASSERT_TRUE(fs.is_open());
        map_fileheader hdr{};
        fs.read(reinterpret_cast<char*>(&hdr), sizeof(hdr));
        hdr.impassableOffset = 0;
        hdr.impassableSize = sizeof(std::array<uint64, 4>);
        fs.seekp(0);
        fs.write(reinterpret_cast<char const*>(&hdr), sizeof(hdr));
    }
    GridTerrainData tBadImp;
    EXPECT_EQ(tBadImp.Load(badImp.Path.string()), TerrainMapDataReadResult::InvalidImpassableData);

    // Liquid section whose declared liquidMapSize is smaller than its encoded chunks/layers must fail.
    TempMapFile badLiq("ac_test_truncated_liquid_size.map");
    std::vector<SyntheticLiquidChunk> chunks;
    SyntheticLiquidChunk c;
    c.ChunkIndex = 0;
    c.Layers.push_back(MakeFlatLayer(1, MAP_LIQUID_TYPE_WATER, 0, 0, 8, 8, 0xFFFFFFFFFFFFFFFFuLL, 20.0f));
    chunks.push_back(c);
    std::array<uint16, 16 * 16> holes{};
    WriteSyntheticMapV10(badLiq.Path, 10.0f, &holes, &chunks);
    {
        std::fstream fs(badLiq.Path, std::ios::binary | std::ios::in | std::ios::out);
        ASSERT_TRUE(fs.is_open());
        map_fileheader hdr{};
        fs.read(reinterpret_cast<char*>(&hdr), sizeof(hdr));
        hdr.liquidMapSize = sizeof(map_liquidHeader) + sizeof(map_liquidChunkHeader);
        fs.seekp(0);
        fs.write(reinterpret_cast<char const*>(&hdr), sizeof(hdr));
    }
    GridTerrainData tBadLiq;
    EXPECT_EQ(tBadLiq.Load(badLiq.Path.string()), TerrainMapDataReadResult::InvalidLiquidData);
}
