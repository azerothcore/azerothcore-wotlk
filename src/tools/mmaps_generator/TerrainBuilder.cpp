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

#include "TerrainBuilder.h"
#include "MapBuilder.h"
#include "MapDefines.h"
#include "MapTree.h"
#include "ModelInstance.h"
#include "PathCommon.h"
#include "StringFormat.h"
#include "VMapMgr2.h"
#include <algorithm>
#include <array>
#include <map>
#include <memory>
#include <vector>

// ******************************************
// Map file format defines
// ******************************************
struct map_fileheader
{
    uint32 mapMagic;
    uint32 versionMagic;
    uint32 buildMagic;
    uint32 areaMapOffset;
    uint32 areaMapSize;
    uint32 heightMapOffset;
    uint32 heightMapSize;
    uint32 liquidMapOffset;
    uint32 liquidMapSize;
    uint32 holesOffset;
    uint32 holesSize;
    uint32 impassableOffset;
    uint32 impassableSize;
};

#define MAP_HEIGHT_NO_HEIGHT  0x0001
#define MAP_HEIGHT_AS_INT16   0x0002
#define MAP_HEIGHT_AS_INT8    0x0004

struct map_heightHeader
{
    uint32 fourcc;
    uint32 flags;
    float  gridHeight;
    float  gridMaxHeight;
};

#define MAP_LIQUID_LAYER_FLAT_HEIGHT 0x01

struct map_liquidHeader
{
    uint32 fourcc;
    uint16 chunkCount;
    uint16 reserved;
};
static_assert(sizeof(map_liquidHeader) == 8, "Unexpected map_liquidHeader size");

struct map_liquidChunkHeader
{
    uint64 deepMask;
    uint64 fishableMask;
    uint16 chunkIndex;
    uint16 layerCount;
    uint32 reserved;
};
static_assert(sizeof(map_liquidChunkHeader) == 24, "Unexpected map_liquidChunkHeader size");

struct map_liquidLayerHeader
{
    uint64 existsMask;
    uint16 liquidEntry;
    uint8  liquidFlags;
    uint8  flags;
    uint8  offsetX;
    uint8  offsetY;
    uint8  width;
    uint8  height;
};
static_assert(sizeof(map_liquidLayerHeader) == 16, "Unexpected map_liquidLayerHeader size");

#define MAP_LIQUID_TYPE_NO_WATER    0x00
#define MAP_LIQUID_TYPE_WATER       0x01
#define MAP_LIQUID_TYPE_OCEAN       0x02
#define MAP_LIQUID_TYPE_MAGMA       0x04
#define MAP_LIQUID_TYPE_SLIME       0x08
#define MAP_LIQUID_TYPE_DARK_WATER  0x10

namespace
{
    struct MMapLiquidLayer
    {
        map_liquidLayerHeader header{};
        float flatHeight{ 0.0f };
        std::vector<float> heights;
    };

    struct MMapLiquidChunk
    {
        uint64 deepMask{ 0 };
        std::vector<MMapLiquidLayer> layers;
    };
}

namespace MMAP
{
    static char const* const MAP_FILE_NAME_FORMAT  = "{}/{:03}{:02}{:02}.map";

    uint32 const MAP_VERSION_MAGIC = 10;

    TerrainBuilder::TerrainBuilder(std::string const& dataDirPath, bool skipLiquid) :
                m_skipLiquid (skipLiquid),
                m_mapsPath((std::filesystem::path(dataDirPath) / "maps").string()),
                m_vmapsPath((std::filesystem::path(dataDirPath) / "vmaps").string())
    {
    }

    TerrainBuilder::~TerrainBuilder() = default;

    /**************************************************************************/
    void TerrainBuilder::getLoopVars(Spot portion, int& loopStart, int& loopEnd, int& loopInc)
    {
        switch (portion)
        {
            case ENTIRE:
                loopStart = 0;
                loopEnd = V8_SIZE_SQ;
                loopInc = 1;
                break;
            case TOP:
                loopStart = 0;
                loopEnd = V8_SIZE;
                loopInc = 1;
                break;
            case LEFT:
                loopStart = 0;
                loopEnd = V8_SIZE_SQ - V8_SIZE + 1;
                loopInc = V8_SIZE;
                break;
            case RIGHT:
                loopStart = V8_SIZE - 1;
                loopEnd = V8_SIZE_SQ;
                loopInc = V8_SIZE;
                break;
            case BOTTOM:
                loopStart = V8_SIZE_SQ - V8_SIZE;
                loopEnd = V8_SIZE_SQ;
                loopInc = 1;
                break;
        }
    }

    /**************************************************************************/
    void TerrainBuilder::loadMap(uint32 mapID, uint32 tileX, uint32 tileY, MeshData& meshData)
    {
        if (loadMap(mapID, tileX, tileY, meshData, ENTIRE))
        {
            loadMap(mapID, tileX + 1, tileY, meshData, LEFT);
            loadMap(mapID, tileX - 1, tileY, meshData, RIGHT);
            loadMap(mapID, tileX, tileY + 1, meshData, TOP);
            loadMap(mapID, tileX, tileY - 1, meshData, BOTTOM);
        }
    }

    /**************************************************************************/
    bool TerrainBuilder::loadMap(uint32 mapID, uint32 tileX, uint32 tileY, MeshData& meshData, Spot portion)
    {
        const std::string mapFileName = Acore::StringFormat(
            MAP_FILE_NAME_FORMAT,
            m_mapsPath,
            mapID, tileY, tileX
        );

        FILE* mapFile = fopen(mapFileName.c_str(), "rb");
        if (!mapFile)
            return false;

        map_fileheader fheader;
        if (fread(&fheader, sizeof(map_fileheader), 1, mapFile) != 1 ||
                fheader.versionMagic != MAP_VERSION_MAGIC)
        {
            fclose(mapFile);
            printf("%s is the wrong version, please extract new .map files\n", mapFileName.c_str());
            return false;
        }

        map_heightHeader hheader{};
        fseek(mapFile, fheader.heightMapOffset, SEEK_SET);

        bool haveTerrain = false;
        bool isFlatTerrain = false;
        bool haveLiquid = false;
        if (fread(&hheader, sizeof(map_heightHeader), 1, mapFile) == 1)
        {
            isFlatTerrain = (hheader.flags & MAP_HEIGHT_NO_HEIGHT) != 0;
            // Include walkable flat terrain while skipping deep-ocean -500 floor tiles
            haveTerrain = !isFlatTerrain || hheader.gridHeight > INVALID_MAP_LIQ_HEIGHT;
            haveLiquid = fheader.liquidMapOffset && !m_skipLiquid;
        }

        // no data in this map file
        if (!haveTerrain && !haveLiquid)
        {
            fclose(mapFile);
            return false;
        }

        // hole data
        uint16 holes[16][16];
        memset(holes, 0, sizeof(holes));
        if (fheader.holesSize != 0)
        {
            fseek(mapFile, fheader.holesOffset, SEEK_SET);
            if (fread(holes, sizeof(holes), 1, mapFile) != 1)
                printf("TerrainBuilder::loadMap: Failed to read holes data expected 1, read 0\n");
        }

        if (isFlatTerrain && haveTerrain && fheader.holesSize != 0)
        {
            bool allHoles = true;
            for (int r = 0; r < 16 && allHoles; ++r)
                for (int c = 0; c < 16; ++c)
                    if (holes[r][c] != 0xFFFF)
                    {
                        allHoles = false;
                        break;
                    }

            if (allHoles)
                haveTerrain = false;
        }

        // impassable chunk bitmask
        std::array<uint64, 4> impassable{};
        bool hasImpassable = false;
        if (fheader.impassableSize != 0 || fheader.impassableOffset != 0)
        {
            if (fheader.impassableSize != sizeof(impassable) ||
                fheader.impassableOffset < sizeof(map_fileheader))
            {
                printf("TerrainBuilder::loadMap: Invalid impassable section offset=%u size=%u\n",
                    fheader.impassableOffset, fheader.impassableSize);
                fclose(mapFile);
                return false;
            }

            fseek(mapFile, fheader.impassableOffset, SEEK_SET);
            if (fread(impassable.data(), sizeof(impassable), 1, mapFile) != 1)
            {
                printf("TerrainBuilder::loadMap: Failed to read impassable data expected 1, read 0\n");
                fclose(mapFile);
                return false;
            }

            hasImpassable = true;
        }

        if (!haveTerrain && !haveLiquid)
        {
            fclose(mapFile);
            return false;
        }

        G3D::Array<int> ttriangles;
        float const xoffset = (float(tileX) - 32) * GRID_SIZE;
        float const yoffset = (float(tileY) - 32) * GRID_SIZE;

        // terrain data
        if (haveTerrain)
        {
            float heightMultiplier;
            float V9[V9_SIZE_SQ], V8[V8_SIZE_SQ];
            int expected = V9_SIZE_SQ + V8_SIZE_SQ;

            fseek(mapFile, fheader.heightMapOffset + sizeof(map_heightHeader), SEEK_SET);
            if (isFlatTerrain)
            {
                std::fill_n(V9, V9_SIZE_SQ, hheader.gridHeight);
                std::fill_n(V8, V8_SIZE_SQ, hheader.gridHeight);
            }
            else if (hheader.flags & MAP_HEIGHT_AS_INT8)
            {
                uint8 v9[V9_SIZE_SQ];
                uint8 v8[V8_SIZE_SQ];
                int count = 0;
                count += fread(v9, sizeof(uint8), V9_SIZE_SQ, mapFile);
                count += fread(v8, sizeof(uint8), V8_SIZE_SQ, mapFile);
                if (count != expected)
                    printf("TerrainBuilder::loadMap: Failed to read some data expected %d, read %d\n", expected, count);

                heightMultiplier = (hheader.gridMaxHeight - hheader.gridHeight) / 255;

                for (int i = 0; i < V9_SIZE_SQ; ++i)
                    V9[i] = (float)v9[i] * heightMultiplier + hheader.gridHeight;

                for (int i = 0; i < V8_SIZE_SQ; ++i)
                    V8[i] = (float)v8[i] * heightMultiplier + hheader.gridHeight;
            }
            else if (hheader.flags & MAP_HEIGHT_AS_INT16)
            {
                uint16 v9[V9_SIZE_SQ];
                uint16 v8[V8_SIZE_SQ];
                int count = 0;
                count += fread(v9, sizeof(uint16), V9_SIZE_SQ, mapFile);
                count += fread(v8, sizeof(uint16), V8_SIZE_SQ, mapFile);
                if (count != expected)
                    printf("TerrainBuilder::loadMap: Failed to read some data expected %d, read %d\n", expected, count);

                heightMultiplier = (hheader.gridMaxHeight - hheader.gridHeight) / 65535;

                for (int i = 0; i < V9_SIZE_SQ; ++i)
                    V9[i] = (float)v9[i] * heightMultiplier + hheader.gridHeight;

                for (int i = 0; i < V8_SIZE_SQ; ++i)
                    V8[i] = (float)v8[i] * heightMultiplier + hheader.gridHeight;
            }
            else
            {
                int count = 0;
                count += fread(V9, sizeof(float), V9_SIZE_SQ, mapFile);
                count += fread(V8, sizeof(float), V8_SIZE_SQ, mapFile);
                if (count != expected)
                    printf("TerrainBuilder::loadMap: Failed to read some data expected %d, read %d\n", expected, count);
            }

            int count = meshData.solidVerts.size() / 3;
            float coord[3];

            for (int i = 0; i < V9_SIZE_SQ; ++i)
            {
                getHeightCoord(i, GRID_V9, xoffset, yoffset, coord, V9);
                meshData.solidVerts.append(coord[0]);
                meshData.solidVerts.append(coord[2]);
                meshData.solidVerts.append(coord[1]);
            }

            for (int i = 0; i < V8_SIZE_SQ; ++i)
            {
                getHeightCoord(i, GRID_V8, xoffset, yoffset, coord, V8);
                meshData.solidVerts.append(coord[0]);
                meshData.solidVerts.append(coord[2]);
                meshData.solidVerts.append(coord[1]);
            }

            int indices[] = { 0, 0, 0 };
            int loopStart = 0, loopEnd = 0, loopInc = 0;
            getLoopVars(portion, loopStart, loopEnd, loopInc);
            for (int i = loopStart; i < loopEnd; i += loopInc)
                for (int j = TOP; j <= BOTTOM; j += 1)
                {
                    getHeightTriangle(i, Spot(j), indices);
                    ttriangles.append(indices[2] + count);
                    ttriangles.append(indices[1] + count);
                    ttriangles.append(indices[0] + count);
                }
        }

        // liquid data (v10 per-chunk multi-layer)
        std::array<std::unique_ptr<MMapLiquidChunk>, 16 * 16> liquidChunks;
        if (haveLiquid)
        {
            map_liquidHeader lheader{};
            fseek(mapFile, fheader.liquidMapOffset, SEEK_SET);
            if (fread(&lheader, sizeof(map_liquidHeader), 1, mapFile) != 1 || lheader.chunkCount > 16 * 16)
            {
                printf("TerrainBuilder::loadMap: Failed to read liquid header\n");
                haveLiquid = false;
            }
            else
            {
                for (uint16 c = 0; c < lheader.chunkCount; ++c)
                {
                    map_liquidChunkHeader cheader{};
                    if (fread(&cheader, sizeof(cheader), 1, mapFile) != 1 || cheader.chunkIndex >= 16 * 16)
                    {
                        printf("TerrainBuilder::loadMap: Failed to read liquid chunk header\n");
                        haveLiquid = false;
                        break;
                    }

                    auto chunk = std::make_unique<MMapLiquidChunk>();
                    chunk->deepMask = cheader.deepMask;
                    chunk->layers.reserve(cheader.layerCount);

                    for (uint16 l = 0; l < cheader.layerCount; ++l)
                    {
                        MMapLiquidLayer layer;
                        if (fread(&layer.header, sizeof(layer.header), 1, mapFile) != 1 ||
                            layer.header.width == 0 || layer.header.height == 0 ||
                            layer.header.offsetX + layer.header.width > 8 ||
                            layer.header.offsetY + layer.header.height > 8)
                        {
                            printf("TerrainBuilder::loadMap: Failed to read liquid layer header\n");
                            haveLiquid = false;
                            break;
                        }

                        if (layer.header.flags & MAP_LIQUID_LAYER_FLAT_HEIGHT)
                        {
                            if (fread(&layer.flatHeight, sizeof(float), 1, mapFile) != 1)
                            {
                                haveLiquid = false;
                                break;
                            }
                        }
                        else
                        {
                            uint32 const vertCount = (static_cast<uint32>(layer.header.width) + 1) * (static_cast<uint32>(layer.header.height) + 1);
                            layer.heights.resize(vertCount);
                            if (fread(layer.heights.data(), sizeof(float), vertCount, mapFile) != vertCount)
                            {
                                haveLiquid = false;
                                break;
                            }
                        }

                        chunk->layers.push_back(std::move(layer));
                    }

                    if (!haveLiquid)
                        break;

                    liquidChunks[cheader.chunkIndex] = std::move(chunk);
                }
            }
        }

        fclose(mapFile);

        if (!haveTerrain && !haveLiquid)
            return false;

        int loopStart = 0, loopEnd = 0, loopInc = 0;
        float const* tverts = meshData.solidVerts.getCArray();
        int const* ttris = ttriangles.getCArray();
        bool const hasTerrainTris = ttriangles.size() > 0;

        getLoopVars(portion, loopStart, loopEnd, loopInc);
        for (int square = loopStart; square < loopEnd; square += loopInc)
        {
            int const row = square / V8_SIZE;
            int const col = square % V8_SIZE;
            int const cellRow = row / 8;
            int const cellCol = col / 8;
            uint32 const chunkIdx = static_cast<uint32>(cellRow * 16 + cellCol);

            bool const impassableChunk = hasImpassable && ((impassable[chunkIdx >> 6] & (uint64(1) << (chunkIdx & 63))) != 0);
            if (impassableChunk)
            {
                if (hasTerrainTris)
                    ttris += 12;

                continue;
            }

            bool const hasValidTerrain = hasTerrainTris && (fheader.holesSize == 0 || !isHole(square, holes));
            bool useTerrain = hasValidTerrain;
            float maxTLevel = INVALID_MAP_LIQ_HEIGHT;
            float minTLevel = INVALID_MAP_LIQ_HEIGHT_MAX;
            if (hasValidTerrain)
            {
                for (uint32 k = 0; k < 12; ++k)
                {
                    float const h = tverts[ttris[k] * 3 + 1];
                    if (h > maxTLevel)
                        maxTLevel = h;

                    if (h < minTLevel)
                        minTLevel = h;
                }
            }

            if (haveLiquid)
            {
                if (MMapLiquidChunk const* chunk = liquidChunks[chunkIdx].get())
                {
                    uint32 const tileRow = static_cast<uint32>(row & 7);
                    uint32 const tileCol = static_cast<uint32>(col & 7);
                    uint64 const tileBit = uint64(1) << (tileRow * 8 + tileCol);
                    bool const isDeepTile = (chunk->deepMask & tileBit) != 0;

                    for (MMapLiquidLayer const& layer : chunk->layers)
                    {
                        if (tileCol < layer.header.offsetX || tileCol >= static_cast<uint32>(layer.header.offsetX) + layer.header.width ||
                            tileRow < layer.header.offsetY || tileRow >= static_cast<uint32>(layer.header.offsetY) + layer.header.height)
                            continue;

                        uint32 const rx = tileCol - layer.header.offsetX;
                        uint32 const ry = tileRow - layer.header.offsetY;
                        if (((layer.header.existsMask >> (ry * layer.header.width + rx)) & 1uLL) == 0)
                            continue;

                        uint8 navType = 0;
                        if (layer.header.liquidFlags & (MAP_LIQUID_TYPE_WATER | MAP_LIQUID_TYPE_OCEAN))
                            navType = NAV_WATER;
                        else if (layer.header.liquidFlags & MAP_LIQUID_TYPE_MAGMA)
                            navType = NAV_MAGMA;
                        else if (layer.header.liquidFlags & MAP_LIQUID_TYPE_SLIME)
                            navType = NAV_SLIME;
                        else
                            continue;

                        float h00, h01, h10, h11;
                        if (layer.heights.empty())
                            h00 = h01 = h10 = h11 = layer.flatHeight;
                        else
                        {
                            uint32 const stride = static_cast<uint32>(layer.header.width) + 1;
                            uint32 const idx = ry * stride + rx;
                            h00 = layer.heights[idx];
                            h01 = layer.heights[idx + 1];
                            h10 = layer.heights[idx + stride];
                            h11 = layer.heights[idx + stride + 1];
                        }

                        float const minLLevel = std::min({ h00, h01, h10, h11 });
                        float const maxLLevel = std::max({ h00, h01, h10, h11 });

                        if (hasValidTerrain)
                        {
                            // Liquid completely under terrain (never suppresses coastal land/islands above sea level)
                            if (minTLevel > maxLLevel)
                                continue;

                            // Terrain completely submerged under liquid
                            if (minLLevel > maxTLevel)
                                useTerrain = false;
                        }

                        // Players should not enter deep fatigue ocean tiles, so omit water navmesh on them
                        // (submerged seabed was already suppressed above).
                        if (isDeepTile && (layer.header.liquidFlags & MAP_LIQUID_TYPE_OCEAN) != 0)
                            continue;

                        float const x0 = (xoffset + static_cast<float>(col) * GRID_PART_SIZE) * -1.f;
                        float const x1 = (xoffset + static_cast<float>(col + 1) * GRID_PART_SIZE) * -1.f;
                        float const z0 = (yoffset + static_cast<float>(row) * GRID_PART_SIZE) * -1.f;
                        float const z1 = (yoffset + static_cast<float>(row + 1) * GRID_PART_SIZE) * -1.f;

                        int const base = meshData.liquidVerts.size() / 3;
                        meshData.liquidVerts.append(x0, h00, z0); // base + 0: (row, col)
                        meshData.liquidVerts.append(x1, h01, z0); // base + 1: (row, col + 1)
                        meshData.liquidVerts.append(x0, h10, z1); // base + 2: (row + 1, col)
                        meshData.liquidVerts.append(x1, h11, z1); // base + 3: (row + 1, col + 1)

                        // Two triangles with upward (+Y) normal in Recast space
                        meshData.liquidType.append(navType);
                        meshData.liquidTris.append(base + 3);
                        meshData.liquidTris.append(base + 1);
                        meshData.liquidTris.append(base + 0);

                        meshData.liquidType.append(navType);
                        meshData.liquidTris.append(base + 2);
                        meshData.liquidTris.append(base + 3);
                        meshData.liquidTris.append(base + 0);
                    }
                }
            }

            if (useTerrain)
                for (int k = 0; k < 12; ++k)
                    meshData.solidTris.append(ttris[k]);

            if (hasTerrainTris)
                ttris += 12;
        }

        return meshData.solidTris.size() || meshData.liquidTris.size();
    }

    /**************************************************************************/
    void TerrainBuilder::getHeightCoord(int index, Grid grid, float xOffset, float yOffset, float* coord, float* v)
    {
        // wow coords: x, y, height
        // coord is mirroed about the horizontal axes
        switch (grid)
        {
            case GRID_V9:
                coord[0] = (xOffset + index % (V9_SIZE) * GRID_PART_SIZE) * -1.f;
                coord[1] = (yOffset + (int)(index / (V9_SIZE)) * GRID_PART_SIZE) * -1.f;
                coord[2] = v[index];
                break;
            case GRID_V8:
                coord[0] = (xOffset + index % (V8_SIZE) * GRID_PART_SIZE + GRID_PART_SIZE / 2.f) * -1.f;
                coord[1] = (yOffset + (int)(index / (V8_SIZE)) * GRID_PART_SIZE + GRID_PART_SIZE / 2.f) * -1.f;
                coord[2] = v[index];
                break;
        }
    }

    /**************************************************************************/
    void TerrainBuilder::getHeightTriangle(int square, Spot triangle, int* indices, bool liquid/* = false*/)
    {
        int rowOffset = square / V8_SIZE;
        if (!liquid)
            switch (triangle)
            {
                case TOP:
                    indices[0] = square + rowOffset;                //           0-----1 .... 128
                    indices[1] = square + 1 + rowOffset;            //           |\ T /|
                    indices[2] = (V9_SIZE_SQ) + square;             //           | \ / |
                    break;                                          //           |L 0 R| .. 127
                case LEFT:                                          //           | / \ |
                    indices[0] = square + rowOffset;                //           |/ B \|
                    indices[1] = (V9_SIZE_SQ) + square;             //          129---130 ... 386
                    indices[2] = square + V9_SIZE + rowOffset;      //           |\   /|
                    break;                                          //           | \ / |
                case RIGHT:                                         //           | 128 | .. 255
                    indices[0] = square + 1 + rowOffset;            //           | / \ |
                    indices[1] = square + V9_SIZE + 1 + rowOffset;  //           |/   \|
                    indices[2] = (V9_SIZE_SQ) + square;             //          258---259 ... 515
                    break;
                case BOTTOM:
                    indices[0] = (V9_SIZE_SQ) + square;
                    indices[1] = square + V9_SIZE + 1 + rowOffset;
                    indices[2] = square + V9_SIZE + rowOffset;
                    break;
                default:
                    break;
            }
        else
            switch (triangle)
            {
                case TOP:
                    indices[0] = square + rowOffset;
                    indices[1] = square + 1 + rowOffset;
                    indices[2] = square + V9_SIZE + 1 + rowOffset;
                    break;
                case BOTTOM:
                    indices[0] = square + rowOffset;
                    indices[1] = square + V9_SIZE + 1 + rowOffset;
                    indices[2] = square + V9_SIZE + rowOffset;
                    break;
                default:
                    break;
            }

        /*
            0-----1 .... 128
            |\    |
            | \ T |
            |  \  |
            | B \ |
            |    \|
            129---130 ... 386
            |\    |
            | \   |
            |  \  |
            |   \ |
            |    \|
            258---259 ... 515
        */
    }

    static uint16 holetab_h[4] = {0x1111, 0x2222, 0x4444, 0x8888};
    static uint16 holetab_v[4] = {0x000F, 0x00F0, 0x0F00, 0xF000};

    /**************************************************************************/
    bool TerrainBuilder::isHole(int square, const uint16 holes[16][16])
    {
        int row = square / 128;
        int col = square % 128;
        int cellRow = row / 8;     // 8 squares per cell
        int cellCol = col / 8;
        int holeRow = row % 8 / 2;
        int holeCol = (square - (row * 128 + cellCol * 8)) / 2;

        uint16 hole = holes[cellRow][cellCol];

        return (hole & holetab_h[holeCol] & holetab_v[holeRow]) != 0;
    }

    /**************************************************************************/
    bool TerrainBuilder::loadVMap(uint32 mapID, uint32 tileX, uint32 tileY, MeshData& meshData)
    {
        std::string const mapFileName = VMapMgr2::getMapFileName(mapID);
        std::unique_ptr<StaticMapTree> staticTree = std::make_unique<StaticMapTree>(mapID, m_vmapsPath);
        if (!staticTree->InitMap(mapFileName))
            return false;

        staticTree->LoadMapTile(tileX, tileY);

        bool retval = false;

        do
        {
            ModelInstance* models = nullptr;
            uint32 count = 0;
            staticTree->GetModelInstances(models, count);

            if (!models)
                break;

            for (uint32 i = 0; i < count; ++i)
            {
                ModelInstance instance = models[i];

                // model instances exist in tree even though there are instances of that model in this tile
                WorldModel* worldModel = instance.getWorldModel();
                if (!worldModel)
                    continue;

                // now we have a model to add to the meshdata
                retval = true;

                std::vector<GroupModel> groupModels;
                worldModel->GetGroupModels(groupModels);

                // all M2s need to have triangle indices reversed
                bool isM2 = instance.name.find(".m2") != std::string::npos || instance.name.find(".M2") != std::string::npos;

                // transform data
                float scale = instance.iScale;
                G3D::Matrix3 rotation = G3D::Matrix3::fromEulerAnglesXYZ(G3D::pi() * instance.iRot.z / -180.f, G3D::pi() * instance.iRot.x / -180.f, G3D::pi() * instance.iRot.y / -180.f);
                G3D::Vector3 position = instance.iPos;
                position.x -= 32 * GRID_SIZE;
                position.y -= 32 * GRID_SIZE;

                for (auto & groupModel : groupModels)
                {
                    std::vector<G3D::Vector3> tempVertices;
                    std::vector<G3D::Vector3> transformedVertices;
                    std::vector<MeshTriangle> tempTriangles;
                    WmoLiquid* liquid = nullptr;

                    groupModel.GetMeshData(tempVertices, tempTriangles, liquid);

                    // first handle collision mesh
                    transform(tempVertices, transformedVertices, scale, rotation, position);

                    int offset = meshData.solidVerts.size() / 3;

                    copyVertices(transformedVertices, meshData.solidVerts);
                    copyIndices(tempTriangles, meshData.solidTris, offset, isM2);

                    // now handle liquid data
                    if (liquid && liquid->GetFlagsStorage())
                    {
                        std::vector<G3D::Vector3> liqVerts;
                        std::vector<int> liqTris;
                        uint32 tilesX, tilesY, vertsX, vertsY;
                        G3D::Vector3 corner;
                        liquid->GetPosInfo(tilesX, tilesY, corner);
                        vertsX = tilesX + 1;
                        vertsY = tilesY + 1;
                        uint8* flags = liquid->GetFlagsStorage();
                        float* data = liquid->GetHeightStorage();
                        uint8 type = NAV_EMPTY;

                        switch (liquid->GetType() & 3)
                        {
                            case 0:
                            case 1:
                                type = NAV_WATER;
                                break;
                            case 2:
                                type = NAV_MAGMA;
                                break;
                            case 3:
                                type = NAV_SLIME;
                                break;
                        }

                        // indexing is weird...
                        // after a lot of trial and error, this is what works:
                        // vertex = y*vertsX+x
                        // tile   = x*tilesY+y
                        // flag   = y*tilesY+x

                        G3D::Vector3 vert;
                        for (uint32 x = 0; x < vertsX; ++x)
                        {
                            for (uint32 y = 0; y < vertsY; ++y)
                            {
                                vert = G3D::Vector3(corner.x + x * GRID_PART_SIZE, corner.y + y * GRID_PART_SIZE, data[y * vertsX + x]);
                                vert = vert * rotation * scale + position;
                                vert.x *= -1.f;
                                vert.y *= -1.f;
                                liqVerts.push_back(vert);
                            }
                        }

                        int idx1, idx2, idx3, idx4;
                        uint32 square;
                        for (uint32 x = 0; x < tilesX; ++x)
                        {
                            for (uint32 y = 0; y < tilesY; ++y)
                            {
                                if ((flags[x + y * tilesX] & 0x0f) != 0x0f)
                                {
                                    square = x * tilesY + y;
                                    idx1 = square + x;
                                    idx2 = square + 1 + x;
                                    idx3 = square + tilesY + 1 + 1 + x;
                                    idx4 = square + tilesY + 1 + x;

                                    // top triangle
                                    liqTris.push_back(idx3);
                                    liqTris.push_back(idx2);
                                    liqTris.push_back(idx1);
                                    // bottom triangle
                                    liqTris.push_back(idx4);
                                    liqTris.push_back(idx3);
                                    liqTris.push_back(idx1);
                                }
                            }
                        }

                        uint32 liqOffset = meshData.liquidVerts.size() / 3;
                        for (auto & liqVert : liqVerts)
                        {
                            meshData.liquidVerts.append(liqVert.y, liqVert.z, liqVert.x);
                        }

                        for (uint32 j = 0; j < liqTris.size() / 3; ++j)
                        {
                            meshData.liquidTris.append(liqTris[j * 3 + 1] + liqOffset, liqTris[j * 3 + 2] + liqOffset, liqTris[j * 3] + liqOffset);
                            meshData.liquidType.append(type);
                        }
                    }
                }
            }
        } while (false);

        return retval;
    }

    /**************************************************************************/
    void TerrainBuilder::transform(std::vector<G3D::Vector3>& source, std::vector<G3D::Vector3>& transformedVertices, float scale, G3D::Matrix3& rotation, G3D::Vector3& position)
    {
        for (auto & it : source)
        {
            // apply tranform, then mirror along the horizontal axes
            G3D::Vector3 v(it * rotation * scale + position);
            v.x *= -1.f;
            v.y *= -1.f;
            transformedVertices.push_back(v);
        }
    }

    /**************************************************************************/
    void TerrainBuilder::copyVertices(std::vector<G3D::Vector3>& source, G3D::Array<float>& dest)
    {
        for (auto & it : source)
        {
            dest.push_back(it.y);
            dest.push_back(it.z);
            dest.push_back(it.x);
        }
    }

    /**************************************************************************/
    void TerrainBuilder::copyIndices(std::vector<MeshTriangle>& source, G3D::Array<int>& dest, int offset, bool flip)
    {
        if (flip)
        {
            for (auto & it : source)
            {
                dest.push_back(it.idx2 + offset);
                dest.push_back(it.idx1 + offset);
                dest.push_back(it.idx0 + offset);
            }
        }
        else
        {
            for (auto & it : source)
            {
                dest.push_back(it.idx0 + offset);
                dest.push_back(it.idx1 + offset);
                dest.push_back(it.idx2 + offset);
            }
        }
    }

    /**************************************************************************/
    void TerrainBuilder::copyIndices(G3D::Array<int>& source, G3D::Array<int>& dest, int offset)
    {
        int* src = source.getCArray();
        for (int32 i = 0; i < source.size(); ++i)
            dest.append(src[i] + offset);
    }

    /**************************************************************************/
    void TerrainBuilder::cleanVertices(G3D::Array<float>& verts, G3D::Array<int>& tris)
    {
        std::map<int, int> vertMap;

        int* t = tris.getCArray();
        float* v = verts.getCArray();

        G3D::Array<float> cleanVerts;
        int index, count = 0;
        // collect all the vertex indices from triangle
        for (int i = 0; i < tris.size(); ++i)
        {
            if (vertMap.find(t[i]) != vertMap.end())
                continue;
            std::pair<int, int> val;
            val.first = t[i];

            index = val.first;
            val.second = count;

            vertMap.insert(val);
            cleanVerts.append(v[index * 3], v[index * 3 + 1], v[index * 3 + 2]);
            count++;
        }

        verts.fastClear();
        verts.append(cleanVerts);
        cleanVerts.clear();

        // update triangles to use new indices
        for (int i = 0; i < tris.size(); ++i)
        {
            std::map<int, int>::iterator it;
            if ((it = vertMap.find(t[i])) == vertMap.end())
                continue;

            t[i] = (*it).second;
        }

        vertMap.clear();
    }

    /**************************************************************************/
    void TerrainBuilder::loadOffMeshConnections(uint32 mapID, uint32 tileX, uint32 tileY,
                                                MeshData& meshData,
                                                std::vector<std::string> const& offMeshLines)
    {
        if (offMeshLines.empty())
            return;

        for (std::string const& line : offMeshLines)
        {
            float p0[3], p1[3];
            uint32 mid, tx, ty;
            float size;

            if (sscanf(line.c_str(),
                       "%u %u,%u (%f %f %f) (%f %f %f) %f",
                       &mid, &tx, &ty,
                       &p0[0], &p0[1], &p0[2],
                       &p1[0], &p1[1], &p1[2],
                       &size) != 10)
            {
                printf("Skipped off-mesh connection '%s': invalid format\n", line.c_str());
                continue;
            }

            if (mapID == mid && tileX == tx && tileY == ty)
            {
                meshData.offMeshConnections.append(p0[1]);
                meshData.offMeshConnections.append(p0[2]);
                meshData.offMeshConnections.append(p0[0]);

                meshData.offMeshConnections.append(p1[1]);
                meshData.offMeshConnections.append(p1[2]);
                meshData.offMeshConnections.append(p1[0]);

                meshData.offMeshConnectionDirs.append(1);      // 1 - both direction, 0 - one sided
                meshData.offMeshConnectionRads.append(size);   // agent radius equivalent
                meshData.offMeshConnectionsAreas.append((unsigned char)0xFF);
                meshData.offMeshConnectionsFlags.append((unsigned short)0xFF);
            }
        }
    }
}
