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

#include "GridTerrainData.h"
#include "GridDefines.h"
#include "gtest/gtest.h"
#include <array>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>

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

    // World coordinates inside grid (31, 31) where world X, Y lie in (0, 533.3333].
    // Chunk (chunkRow, chunkCol) in [0..15]x[0..15], sub-tile (subRow, subCol) in [0..7]x[0..7].
    void ChunkTileToWorld(int chunkRow, int chunkCol, float subRow, float subCol, float& outX, float& outY)
    {
        float const tileSize = SIZE_OF_GRIDS / static_cast<float>(MAP_RESOLUTION);
        outX = SIZE_OF_GRIDS - (static_cast<float>(chunkRow * 8) + subRow) * tileSize;
        outY = SIZE_OF_GRIDS - (static_cast<float>(chunkCol * 8) + subCol) * tileSize;
    }

    void WriteFlatMapV9(
        std::filesystem::path const& path,
        float gridHeight,
        std::array<uint16, 16 * 16> const* holes,
        std::array<int16, 9> const* maxHeights = nullptr,
        std::array<int16, 9> const* minHeights = nullptr)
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
        header.liquidMapOffset = 0;
        header.liquidMapSize = 0;

        if (holes)
        {
            header.holesOffset = header.heightMapOffset + header.heightMapSize;
            header.holesSize = static_cast<uint32>(sizeof(*holes));
        }
        else
        {
            header.holesOffset = 0;
            header.holesSize = 0;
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

        if (holes)
            out.write(reinterpret_cast<char const*>(holes->data()), sizeof(*holes));
    }
}

TEST(GridTerrainDataTest, FlatTileHonorsTerrainHoles)
{
    TempMapFile tmp("ac_test_flat_holes.map");
    std::array<uint16, 16 * 16> holes{};
    holes[0] = 0xFFFF; // chunk (0, 0): all holes
    holes[1] = 0x0000; // chunk (0, 1): no holes
    holes[2] = 0x0001; // chunk (0, 2): only top-left 2x2 sub-tile hole (subRow 0..1, subCol 0..1)

    WriteFlatMapV9(tmp.Path, 400.0f, &holes);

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
    WriteFlatMapV9(tmp.Path, 77.73f, nullptr);

    GridTerrainData terrain;
    ASSERT_EQ(terrain.Load(tmp.Path.string()), TerrainMapDataReadResult::Success);

    float wx = 0.0f;
    float wy = 0.0f;
    ChunkTileToWorld(5, 7, 2.5f, 6.5f, wx, wy);
    EXPECT_FLOAT_EQ(terrain.getHeight(wx, wy), 77.73f);
    EXPECT_FLOAT_EQ(terrain.getMinHeight(wx, wy), MIN_HEIGHT);
    EXPECT_FLOAT_EQ(terrain.getMaxHeight(wx, wy), MAX_HEIGHT);
}

TEST(GridTerrainDataTest, FlightBoundsMaxAndMinAcrossAllEightTriangles)
{
    TempMapFile tmp("ac_test_mfbo.map");
    // Distinct heights at all 9 MFBO vertices (including negative minHeights).
    std::array<int16, 9> const maxH = { 1000, 1100, 1200, 1300, 1400, 1500, 1600, 1700, 1800 };
    std::array<int16, 9> const minH = { -100, -200, -300, -400, -500, -600, -700, -800, -900 };
    WriteFlatMapV9(tmp.Path, 0.0f, nullptr, &maxH, &minH);

    GridTerrainData terrain;
    ASSERT_EQ(terrain.Load(tmp.Path.string()), TerrainMapDataReadResult::Success);

    // For grid (31, 31) with world X, Y in (0, SIZE_OF_GRIDS), local (gx, gy) = (x - SIZE_OF_GRIDS, y - SIZE_OF_GRIDS).
    // Test centroids of all 8 triangles; centroid height must equal the average of its 3 vertex heights.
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

        float const expectedMax = (static_cast<float>(maxH[i0]) + static_cast<float>(maxH[i1]) + static_cast<float>(maxH[i2])) / 3.0f;
        float const expectedMin = (static_cast<float>(minH[i0]) + static_cast<float>(minH[i1]) + static_cast<float>(minH[i2])) / 3.0f;

        EXPECT_NEAR(terrain.getMaxHeight(wx, wy), expectedMax, 1e-2f) << "tri=" << tri;
        EXPECT_NEAR(terrain.getMinHeight(wx, wy), expectedMin, 1e-2f) << "tri=" << tri;
    }
}
