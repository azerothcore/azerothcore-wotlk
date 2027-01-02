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

#ifndef GRID_TERRAIN_DATA_H
#define GRID_TERRAIN_DATA_H

#include "Common.h"
#include "Optional.h"
#include <array>
#include <cstddef>
#include <cstdio>
#include <memory>
#include <vector>

#define MAX_HEIGHT            100000.0f                     // can be use for find ground height at surface
#define INVALID_HEIGHT       -100000.0f                     // for check, must be equal to VMAP_INVALID_HEIGHT, real value for unknown height is VMAP_INVALID_HEIGHT_VALUE
#define MAX_FALL_DISTANCE     250000.0f                     // "unlimited fall" to find VMap ground if it is available, just larger than MAX_HEIGHT - INVALID_HEIGHT
#define MIN_HEIGHT           -500.0f

#define MAP_LIQUID_STATUS_SWIMMING (LIQUID_MAP_IN_WATER | LIQUID_MAP_UNDER_WATER)
#define MAP_LIQUID_STATUS_IN_CONTACT (MAP_LIQUID_STATUS_SWIMMING | LIQUID_MAP_WATER_WALK)

#define MAP_LIQUID_TYPE_NO_WATER    0x00
#define MAP_LIQUID_TYPE_WATER       0x01
#define MAP_LIQUID_TYPE_OCEAN       0x02
#define MAP_LIQUID_TYPE_MAGMA       0x04
#define MAP_LIQUID_TYPE_SLIME       0x08

#define MAP_ALL_LIQUIDS   (MAP_LIQUID_TYPE_WATER | MAP_LIQUID_TYPE_OCEAN | MAP_LIQUID_TYPE_MAGMA | MAP_LIQUID_TYPE_SLIME)

#define MAP_LIQUID_TYPE_DARK_WATER  0x10

// ******************************************
// Map file format defines
// ******************************************
union u_map_magic
{
    char asChar[4];
    uint32 asUInt;
};

const u_map_magic MapMagic        = { {'M', 'A', 'P', 'S'} };
const uint32 MapVersionMagic      = 10;
const u_map_magic MapAreaMagic    = { {'A', 'R', 'E', 'A'} };
const u_map_magic MapHeightMagic  = { {'M', 'H', 'G', 'T'} };
const u_map_magic MapLiquidMagic  = { {'M', 'L', 'I', 'Q'} };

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

#define MAP_AREA_NO_AREA      0x0001

struct map_areaHeader
{
    uint32 fourcc;
    uint16 flags;
    uint16 gridArea;
};

#define MAP_HEIGHT_NO_HEIGHT            0x0001
#define MAP_HEIGHT_AS_INT16             0x0002
#define MAP_HEIGHT_AS_INT8              0x0004
#define MAP_HEIGHT_HAS_FLIGHT_BOUNDS    0x0008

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

// ******************************************
// Loaded map data structures
// ******************************************

enum LiquidStatus : uint32
{
    LIQUID_MAP_NO_WATER     = 0x00000000,
    LIQUID_MAP_ABOVE_WATER  = 0x00000001,
    LIQUID_MAP_WATER_WALK   = 0x00000002,
    LIQUID_MAP_IN_WATER     = 0x00000004,
    LIQUID_MAP_UNDER_WATER  = 0x00000008
};

struct LiquidData
{
    LiquidData() = default;

    uint32 Entry{ 0 };
    uint32 Flags{ 0 };
    float  Level{ INVALID_HEIGHT };
    float  DepthLevel{ INVALID_HEIGHT };
    LiquidStatus Status{ LIQUID_MAP_NO_WATER };
    bool   IsFishable{ false };
};

enum class TerrainMapDataReadResult
{
    Success,
    NotFound,
    ReadError,
    InvalidMagic,
    InvalidAreaData,
    InvalidHeightData,
    InvalidLiquidData,
    InvalidHoleData,
    InvalidImpassableData
};

class GridTerrainData
{
    using AreaMapType = std::array<uint16, 16 * 16>;
    using HolesType = std::array<uint16, 16 * 16>;
    using ImpassableType = std::array<uint64, 4>;
    using ImpassableBottomsType = std::array<float, 16 * 16>;

    static constexpr std::size_t V9_COUNT = 129 * 129;
    static constexpr std::size_t V8_COUNT = 128 * 128;
    static constexpr std::size_t HEIGHT_TOTAL_COUNT = V9_COUNT + V8_COUNT;

    struct FlightBounds
    {
        std::array<int16, 9> maxHeights;
        std::array<int16, 9> minHeights;
    };

    struct LiquidLayer
    {
        uint64 existsMask{ 0 };
        float  liquidLevel{ INVALID_HEIGHT };
        uint16 liquidEntry{ 0 };
        uint8  liquidFlags{ 0 };
        uint8  offsetX{ 0 };
        uint8  offsetY{ 0 };
        uint8  width{ 0 };
        uint8  height{ 0 };
        std::vector<float> heights;
    };

    struct LiquidChunk
    {
        uint64 deepMask{ 0 };
        uint64 fishableMask{ 0 };
        std::vector<LiquidLayer> layers;
    };

    using LiquidChunksType = std::array<std::unique_ptr<LiquidChunk>, 16 * 16>;

    enum class HeightDataType : uint8
    {
        None,
        Flat,
        Uint16,
        Uint8,
        Float
    };

    bool LoadAreaData(FILE* file, uint32 const offset);
    bool LoadHeightData(FILE* file, uint32 const offset);
    bool LoadLiquidData(FILE* file, uint32 const offset, uint32 const size);
    bool LoadHolesData(FILE* file, uint32 const offset);
    bool LoadImpassableData(FILE* file, uint32 const offset);

    bool isHole(int row, int col) const;
    float getChunkMinHeight(uint32 chunkRow, uint32 chunkCol) const;
    float getFlightBoundsHeight(float x, float y, std::array<int16, 9> const& heights) const;
    static float SampleLayerHeight(LiquidLayer const& layer, uint32 rx, uint32 ry, float fracCol, float fracRow);

    float getHeightFromFlat(float x, float y) const;
    float getHeightFromFloat(float x, float y) const;
    float getHeightFromUint16(float x, float y) const;
    float getHeightFromUint8(float x, float y) const;

    // Inline scalar metadata (avoids extra wrapper heap allocations and pointer chases on hot queries)
    float _gridHeight{INVALID_HEIGHT};
    float _gridIntHeightMultiplier{0.0f};
    uint16 _gridArea{0};
    HeightDataType _heightType{HeightDataType::None};
    bool _hasAreaData{false};

    // Contiguous V9 followed immediately by V8 in a single allocation
    std::unique_ptr<std::byte[]> _heightBuffer;
    std::unique_ptr<FlightBounds> _flightBounds;
    std::unique_ptr<AreaMapType> _areaMap;
    std::unique_ptr<LiquidChunksType> _liquidChunks;
    std::unique_ptr<HolesType> _holes;
    std::unique_ptr<ImpassableBottomsType> _impassableBottoms; // lowest terrain height of each flagged chunk

public:
    GridTerrainData() = default;
    ~GridTerrainData() = default;
    GridTerrainData(GridTerrainData&&) noexcept = default;
    GridTerrainData& operator=(GridTerrainData&&) noexcept = default;
    TerrainMapDataReadResult Load(std::string const& mapFileName);

    uint16 getArea(float x, float y) const;
    inline float getHeight(float x, float y) const
    {
        if (_heightType == HeightDataType::Uint16) [[likely]]
            return getHeightFromUint16(x, y);

        switch (_heightType)
        {
            case HeightDataType::Flat:
                return _holes ? getHeightFromFlat(x, y) : _gridHeight;
            case HeightDataType::Uint8:
                return getHeightFromUint8(x, y);
            case HeightDataType::Float:
                return getHeightFromFloat(x, y);
            default:
                return INVALID_HEIGHT;
        }
    }
    float getMinHeight(float x, float y) const;
    float getMaxHeight(float x, float y) const;
    float getLiquidLevel(float x, float y) const;
    LiquidData const GetLiquidData(float x, float y, float z, float collisionHeight, Optional<uint8> ReqLiquidType) const;
    // True at or above the lowest terrain height of a flagged chunk; caves below it stay open
    bool isImpassable(float x, float y, float z) const;
};

#endif
