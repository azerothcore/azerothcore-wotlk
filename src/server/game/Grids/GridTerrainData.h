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
#include <fstream>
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

struct LoadedAreaData
{
    typedef std::array<uint16, 16 * 16> AreaMapType;

    uint16 gridArea;
    std::unique_ptr<AreaMapType> areaMap;
};

struct LoadedHeightData
{
    struct FlightBounds
    {
        std::array<int16, 9> maxHeights;
        std::array<int16, 9> minHeights;
    };

    struct Uint16HeightData
    {
        typedef std::array<uint16, 129 * 129> V9Type;
        typedef std::array<uint16, 128 * 128> V8Type;

        V9Type v9;
        V8Type v8;
        float gridIntHeightMultiplier;
    };

    struct Uint8HeightData
    {
        typedef std::array<uint8, 129 * 129> V9Type;
        typedef std::array<uint8, 128 * 128> V8Type;

        V9Type v9;
        V8Type v8;
        float gridIntHeightMultiplier;
    };

    struct FloatHeightData
    {
        typedef std::array<float, 129 * 129> V9Type;
        typedef std::array<float, 128 * 128> V8Type;

        V9Type v9;
        V8Type v8;
    };

    float gridHeight;
    std::unique_ptr<Uint16HeightData> uint16HeightData;
    std::unique_ptr<Uint8HeightData> uint8HeightData;
    std::unique_ptr<FloatHeightData> floatHeightData;
    std::unique_ptr<FlightBounds> flightBounds;
};

struct LoadedLiquidLayer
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

struct LoadedLiquidChunk
{
    uint64 deepMask{ 0 };
    uint64 fishableMask{ 0 };
    std::vector<LoadedLiquidLayer> layers;
};

struct LoadedLiquidData
{
    std::array<std::unique_ptr<LoadedLiquidChunk>, 16 * 16> chunks;
};

struct LoadedHoleData
{
    typedef std::array<uint16, 16 * 16> HolesType;

    HolesType holes;
};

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
    bool LoadAreaData(std::ifstream& fileStream, uint32 const offset);
    bool LoadHeightData(std::ifstream& fileStream, uint32 const offset);
    bool LoadLiquidData(std::ifstream& fileStream, uint32 const offset, uint32 const size);
    bool LoadHolesData(std::ifstream& fileStream, uint32 const offset);
    bool LoadImpassableData(std::ifstream& fileStream, uint32 const offset);

    std::unique_ptr<LoadedAreaData> _loadedAreaData;
    std::unique_ptr<LoadedHeightData> _loadedHeightData;
    std::unique_ptr<LoadedLiquidData> _loadedLiquidData;
    std::unique_ptr<LoadedHoleData> _loadedHoleData;
    std::unique_ptr<std::array<uint64, 4>> _loadedImpassableData;

    bool isHole(int row, int col) const;
    float getFlightBoundsHeight(float x, float y, std::array<int16, 9> const& heights) const;

    // Get height functions and pointers
    typedef float (GridTerrainData::* GetHeightPtr) (float x, float y) const;
    GetHeightPtr _gridGetHeight;
    float getHeightFromFloat(float x, float y) const;
    float getHeightFromUint16(float x, float y) const;
    float getHeightFromUint8(float x, float y) const;
    float getHeightFromFlat(float x, float y) const;

public:
    GridTerrainData();
    ~GridTerrainData() { };
    TerrainMapDataReadResult Load(std::string const& mapFileName);

    uint16 getArea(float x, float y) const;
    inline float getHeight(float x, float y) const { return (this->*_gridGetHeight)(x, y); }
    float getMinHeight(float x, float y) const;
    float getMaxHeight(float x, float y) const;
    float getLiquidLevel(float x, float y) const;
    LiquidData const GetLiquidData(float x, float y, float z, float collisionHeight, Optional<uint8> ReqLiquidType) const;
    bool isImpassable(float x, float y) const;
};

#endif
