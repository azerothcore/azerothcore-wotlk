#include "GridTerrainData.h"
#include "DBCStores.h"
#include "GridDefines.h"
#include "Log.h"
#include "MapDefines.h"
#include "SharedDefines.h"
#include <G3D/Plane.h>
#include <G3D/Ray.h>
#include <algorithm>
#include <cerrno>
#include <cmath>
#include <limits>

uint16 const holetab_h[4] = { 0x1111, 0x2222, 0x4444, 0x8888 };
uint16 const holetab_v[4] = { 0x000F, 0x00F0, 0x0F00, 0xF000 };

namespace
{
    struct FileCloser
    {
        void operator()(FILE* file) const noexcept
        {
            if (file)
                std::fclose(file);
        }
    };

    using UniqueFile = std::unique_ptr<FILE, FileCloser>;
}

TerrainMapDataReadResult GridTerrainData::Load(std::string const& mapFileName)
{
    UniqueFile file(std::fopen(mapFileName.c_str(), "rb"));
    if (!file)
        return errno == ENOENT ? TerrainMapDataReadResult::NotFound : TerrainMapDataReadResult::ReadError;

    // Read the map header
    map_fileheader header;
    if (std::fread(&header, sizeof(header), 1, file.get()) != 1)
        return TerrainMapDataReadResult::ReadError;

    // Check for valid map and version magics
    if (header.mapMagic != MapMagic.asUInt || header.versionMagic != MapVersionMagic)
        return TerrainMapDataReadResult::InvalidMagic;

    GridTerrainData loaded;

    // Load area data
    if (header.areaMapOffset && !loaded.LoadAreaData(file.get(), header.areaMapOffset))
        return TerrainMapDataReadResult::InvalidAreaData;

    // Load height data
    if (header.heightMapOffset && !loaded.LoadHeightData(file.get(), header.heightMapOffset))
        return TerrainMapDataReadResult::InvalidHeightData;

    // Load liquid data
    if (header.liquidMapOffset || header.liquidMapSize)
    {
        if (header.liquidMapOffset < sizeof(map_fileheader) ||
            !loaded.LoadLiquidData(file.get(), header.liquidMapOffset, header.liquidMapSize))
            return TerrainMapDataReadResult::InvalidLiquidData;
    }

    // Load hole data
    if (header.holesSize && !loaded.LoadHolesData(file.get(), header.holesOffset))
        return TerrainMapDataReadResult::InvalidHoleData;

    // Load impassable chunk bitmask (needs the height data loaded above)
    if (header.impassableSize || header.impassableOffset)
    {
        if (header.impassableSize != sizeof(ImpassableType) ||
            header.impassableOffset < sizeof(map_fileheader) ||
            !loaded.LoadImpassableData(file.get(), header.impassableOffset))
            return TerrainMapDataReadResult::InvalidImpassableData;
    }

    *this = std::move(loaded);
    return TerrainMapDataReadResult::Success;
}

bool GridTerrainData::LoadAreaData(FILE* file, uint32 const offset)
{
    if (std::fseek(file, static_cast<long>(offset), SEEK_SET) != 0)
        return false;

    map_areaHeader header;
    if (std::fread(&header, sizeof(header), 1, file) != 1 || header.fourcc != MapAreaMagic.asUInt)
        return false;

    std::unique_ptr<AreaMapType> areaMap;
    if (!(header.flags & MAP_AREA_NO_AREA))
    {
        areaMap = std::make_unique<AreaMapType>();
        if (std::fread(areaMap->data(), sizeof(AreaMapType), 1, file) != 1)
            return false;
    }

    _gridArea = header.gridArea;
    _areaMap = std::move(areaMap);
    _hasAreaData = true;
    return true;
}

bool GridTerrainData::LoadHeightData(FILE* file, uint32 const offset)
{
    if (std::fseek(file, static_cast<long>(offset), SEEK_SET) != 0)
        return false;

    map_heightHeader header;
    if (std::fread(&header, sizeof(header), 1, file) != 1 || header.fourcc != MapHeightMagic.asUInt)
        return false;

    std::unique_ptr<std::byte[]> heightBuffer;
    float multiplier = 0.0f;
    HeightDataType heightType = HeightDataType::Flat;

    if (!(header.flags & MAP_HEIGHT_NO_HEIGHT))
    {
        if (header.flags & MAP_HEIGHT_AS_INT16)
        {
            std::size_t const bytes = HEIGHT_TOTAL_COUNT * sizeof(uint16);
            heightBuffer = std::make_unique<std::byte[]>(bytes);
            if (std::fread(heightBuffer.get(), bytes, 1, file) != 1)
                return false;

            multiplier = (header.gridMaxHeight - header.gridHeight) / 65535;
            heightType = HeightDataType::Uint16;
        }
        else if (header.flags & MAP_HEIGHT_AS_INT8)
        {
            std::size_t const bytes = HEIGHT_TOTAL_COUNT * sizeof(uint8);
            heightBuffer = std::make_unique<std::byte[]>(bytes);
            if (std::fread(heightBuffer.get(), bytes, 1, file) != 1)
                return false;

            multiplier = (header.gridMaxHeight - header.gridHeight) / 255;
            heightType = HeightDataType::Uint8;
        }
        else
        {
            std::size_t const bytes = HEIGHT_TOTAL_COUNT * sizeof(float);
            heightBuffer = std::make_unique<std::byte[]>(bytes);
            if (std::fread(heightBuffer.get(), bytes, 1, file) != 1)
                return false;

            heightType = HeightDataType::Float;
        }
    }

    std::unique_ptr<FlightBounds> flightBounds;
    if (header.flags & MAP_HEIGHT_HAS_FLIGHT_BOUNDS)
    {
        flightBounds = std::make_unique<FlightBounds>();
        if (std::fread(flightBounds->maxHeights.data(), sizeof(flightBounds->maxHeights), 1, file) != 1
            || std::fread(flightBounds->minHeights.data(), sizeof(flightBounds->minHeights), 1, file) != 1)
            return false;
    }

    _gridHeight = header.gridHeight;
    _gridIntHeightMultiplier = multiplier;
    _heightBuffer = std::move(heightBuffer);
    _flightBounds = std::move(flightBounds);
    _heightType = heightType;
    return true;
}

bool GridTerrainData::LoadLiquidData(FILE* file, uint32 const offset, uint32 const size)
{
    uint32 remaining = size;
    if (remaining < sizeof(map_liquidHeader))
        return false;

    if (std::fseek(file, static_cast<long>(offset), SEEK_SET) != 0)
        return false;

    map_liquidHeader header{};
    if (std::fread(&header, sizeof(header), 1, file) != 1 || header.fourcc != MapLiquidMagic.asUInt)
        return false;

    remaining -= sizeof(map_liquidHeader);

    if (header.chunkCount > 16 * 16)
        return false;

    std::unique_ptr<LiquidChunksType> chunks;
    if (header.chunkCount > 0)
        chunks = std::make_unique<LiquidChunksType>();

    for (uint16 c = 0; c < header.chunkCount; ++c)
    {
        if (remaining < sizeof(map_liquidChunkHeader))
            return false;

        map_liquidChunkHeader chunkHeader{};
        if (std::fread(&chunkHeader, sizeof(chunkHeader), 1, file) != 1)
            return false;

        remaining -= sizeof(map_liquidChunkHeader);

        if (chunkHeader.chunkIndex >= 16 * 16 || chunkHeader.layerCount == 0)
            return false;

        auto chunk = std::make_unique<LiquidChunk>();
        chunk->deepMask = chunkHeader.deepMask;
        chunk->fishableMask = chunkHeader.fishableMask;
        chunk->layers.reserve(chunkHeader.layerCount);

        for (uint16 l = 0; l < chunkHeader.layerCount; ++l)
        {
            if (remaining < sizeof(map_liquidLayerHeader))
                return false;

            map_liquidLayerHeader layerHeader{};
            if (std::fread(&layerHeader, sizeof(layerHeader), 1, file) != 1)
                return false;

            remaining -= sizeof(map_liquidLayerHeader);

            if (layerHeader.width == 0 || layerHeader.height == 0 ||
                layerHeader.offsetX + layerHeader.width > 8 ||
                layerHeader.offsetY + layerHeader.height > 8)
                return false;

            LiquidLayer layer;
            layer.existsMask = layerHeader.existsMask;
            layer.liquidEntry = layerHeader.liquidEntry;
            layer.liquidFlags = layerHeader.liquidFlags;
            layer.offsetX = layerHeader.offsetX;
            layer.offsetY = layerHeader.offsetY;
            layer.width = layerHeader.width;
            layer.height = layerHeader.height;

            if (layerHeader.flags & MAP_LIQUID_LAYER_FLAT_HEIGHT)
            {
                if (remaining < sizeof(float))
                    return false;

                if (std::fread(&layer.liquidLevel, sizeof(float), 1, file) != 1)
                    return false;

                remaining -= sizeof(float);
            }
            else
            {
                uint32 const vertCount = (static_cast<uint32>(layerHeader.width) + 1) *
                    (static_cast<uint32>(layerHeader.height) + 1);
                uint32 const payloadBytes = vertCount * sizeof(float);
                if (remaining < payloadBytes)
                    return false;

                layer.heights.resize(vertCount);
                if (std::fread(layer.heights.data(), payloadBytes, 1, file) != 1)
                    return false;

                remaining -= payloadBytes;
            }

            chunk->layers.push_back(std::move(layer));
        }

        (*chunks)[chunkHeader.chunkIndex] = std::move(chunk);
    }

    _liquidChunks = std::move(chunks);
    return true;
}

bool GridTerrainData::LoadHolesData(FILE* file, uint32 const offset)
{
    if (std::fseek(file, static_cast<long>(offset), SEEK_SET) != 0)
        return false;

    std::unique_ptr<HolesType> holes = std::make_unique<HolesType>();
    if (std::fread(holes->data(), sizeof(HolesType), 1, file) != 1)
        return false;

    _holes = std::move(holes);
    return true;
}

bool GridTerrainData::LoadImpassableData(FILE* file, uint32 const offset)
{
    if (std::fseek(file, static_cast<long>(offset), SEEK_SET) != 0)
        return false;

    ImpassableType impassable{};
    if (std::fread(impassable.data(), sizeof(ImpassableType), 1, file) != 1)
        return false;

    std::unique_ptr<ImpassableBottomsType> bottoms = std::make_unique<ImpassableBottomsType>();
    for (uint32 idx = 0; idx < bottoms->size(); ++idx)
    {
        bool const flagged = (impassable[idx >> 6] & (uint64(1) << (idx & 63))) != 0;
        (*bottoms)[idx] = flagged ? getChunkMinHeight(idx / 16, idx % 16) : std::numeric_limits<float>::max();
    }

    _impassableBottoms = std::move(bottoms);
    return true;
}

float GridTerrainData::getChunkMinHeight(uint32 chunkRow, uint32 chunkCol) const
{
    auto const lowest = [chunkRow, chunkCol](auto const* v9)
    {
        auto const* v8 = v9 + V9_COUNT;
        uint32 const firstRow = chunkRow * 8;
        uint32 const firstCol = chunkCol * 8;
        auto result = v9[firstRow * 129 + firstCol];

        for (uint32 row = firstRow; row <= firstRow + 8; ++row)
            for (uint32 col = firstCol; col <= firstCol + 8; ++col)
                result = std::min(result, v9[row * 129 + col]);

        for (uint32 row = firstRow; row < firstRow + 8; ++row)
            for (uint32 col = firstCol; col < firstCol + 8; ++col)
                result = std::min(result, v8[row * 128 + col]);

        return static_cast<float>(result);
    };

    switch (_heightType)
    {
        case HeightDataType::Uint16:
            return _gridHeight +
                lowest(reinterpret_cast<uint16 const*>(_heightBuffer.get())) * _gridIntHeightMultiplier;
        case HeightDataType::Uint8:
            return _gridHeight +
                lowest(reinterpret_cast<uint8 const*>(_heightBuffer.get())) * _gridIntHeightMultiplier;
        case HeightDataType::Float:
            return lowest(reinterpret_cast<float const*>(_heightBuffer.get()));
        default:
            return _gridHeight;
    }
}

uint16 GridTerrainData::getArea(float x, float y) const
{
    if (!_hasAreaData)
        return 0;

    if (!_areaMap)
        return _gridArea;

    x = 16 * (32 - x / SIZE_OF_GRIDS);
    y = 16 * (32 - y / SIZE_OF_GRIDS);
    int lx = (int)x & 15;
    int ly = (int)y & 15;
    return (*_areaMap)[lx * 16 + ly];
}

float GridTerrainData::getHeightFromFlat(float x, float y) const
{
    if (_holes)
    {
        x = MAP_RESOLUTION * (32 - x / SIZE_OF_GRIDS);
        y = MAP_RESOLUTION * (32 - y / SIZE_OF_GRIDS);

        int x_int = (int)x & (MAP_RESOLUTION - 1);
        int y_int = (int)y & (MAP_RESOLUTION - 1);

        if (isHole(x_int, y_int))
            return INVALID_HEIGHT;
    }

    return _gridHeight;
}

float GridTerrainData::getHeightFromFloat(float x, float y) const
{
    if (!_heightBuffer)
        return INVALID_HEIGHT;

    x = MAP_RESOLUTION * (32 - x / SIZE_OF_GRIDS);
    y = MAP_RESOLUTION * (32 - y / SIZE_OF_GRIDS);

    int x_int = (int)x;
    int y_int = (int)y;
    x -= x_int;
    y -= y_int;
    x_int &= (MAP_RESOLUTION - 1);
    y_int &= (MAP_RESOLUTION - 1);

    if (isHole(x_int, y_int))
        return INVALID_HEIGHT;

    float const* v9 = reinterpret_cast<float const*>(_heightBuffer.get());
    float const* v8 = v9 + V9_COUNT;

    // Height stored as: h5 - its v8 grid, h1-h4 - its v9 grid
    // +--------------> X
    // | h1-------h2     Coordinates is:
    // | | \  1  / |     h1 0, 0
    // | |  \   /  |     h2 0, 1
    // | | 2  h5 3 |     h3 1, 0
    // | |  /   \  |     h4 1, 1
    // | | /  4  \ |     h5 1/2, 1/2
    // | h3-------h4
    // V Y
    // For find height need
    // 1 - detect triangle
    // 2 - solve linear equation from triangle points
    // Calculate coefficients for solve h = a*x + b*y + c

    float a, b, c;
    float const* v9Ptr = v9 + x_int * 129 + y_int;
    float const h5 = 2.0f * v8[x_int * 128 + y_int];
    // Select triangle:
    if (x + y < 1)
    {
        if (x > y)
        {
            // 1 triangle (h1, h2, h5 points)
            float h1 = v9Ptr[0];
            float h2 = v9Ptr[129];
            a = h2 - h1;
            b = h5 - h1 - h2;
            c = h1;
        }
        else
        {
            // 2 triangle (h1, h3, h5 points)
            float h1 = v9Ptr[0];
            float h3 = v9Ptr[1];
            a = h5 - h1 - h3;
            b = h3 - h1;
            c = h1;
        }
    }
    else
    {
        if (x > y)
        {
            // 3 triangle (h2, h4, h5 points)
            float h2 = v9Ptr[129];
            float h4 = v9Ptr[130];
            a = h2 + h4 - h5;
            b = h4 - h2;
            c = h5 - h4;
        }
        else
        {
            // 4 triangle (h3, h4, h5 points)
            float h3 = v9Ptr[1];
            float h4 = v9Ptr[130];
            a = h4 - h3;
            b = h3 + h4 - h5;
            c = h5 - h4;
        }
    }
    // Calculate height
    return a * x + b * y + c;
}

float GridTerrainData::getHeightFromUint8(float x, float y) const
{
    if (!_heightBuffer)
        return INVALID_HEIGHT;

    x = MAP_RESOLUTION * (32 - x / SIZE_OF_GRIDS);
    y = MAP_RESOLUTION * (32 - y / SIZE_OF_GRIDS);

    int x_int = (int)x;
    int y_int = (int)y;
    x -= x_int;
    y -= y_int;
    x_int &= (MAP_RESOLUTION - 1);
    y_int &= (MAP_RESOLUTION - 1);

    if (isHole(x_int, y_int))
        return INVALID_HEIGHT;

    uint8 const* v9 = reinterpret_cast<uint8 const*>(_heightBuffer.get());
    uint8 const* v8 = v9 + V9_COUNT;

    int32 a, b, c;
    uint8 const* V9_h1_ptr = v9 + x_int * 129 + y_int;
    int32 const h5 = 2 * v8[x_int * 128 + y_int];
    if (x + y < 1)
    {
        if (x > y)
        {
            // 1 triangle (h1, h2, h5 points)
            int32 h1 = V9_h1_ptr[0];
            int32 h2 = V9_h1_ptr[129];
            a = h2 - h1;
            b = h5 - h1 - h2;
            c = h1;
        }
        else
        {
            // 2 triangle (h1, h3, h5 points)
            int32 h1 = V9_h1_ptr[0];
            int32 h3 = V9_h1_ptr[1];
            a = h5 - h1 - h3;
            b = h3 - h1;
            c = h1;
        }
    }
    else
    {
        if (x > y)
        {
            // 3 triangle (h2, h4, h5 points)
            int32 h2 = V9_h1_ptr[129];
            int32 h4 = V9_h1_ptr[130];
            a = h2 + h4 - h5;
            b = h4 - h2;
            c = h5 - h4;
        }
        else
        {
            // 4 triangle (h3, h4, h5 points)
            int32 h3 = V9_h1_ptr[1];
            int32 h4 = V9_h1_ptr[130];
            a = h4 - h3;
            b = h3 + h4 - h5;
            c = h5 - h4;
        }
    }
    // Calculate height
    return (float)((a * x) + (b * y) + c) * _gridIntHeightMultiplier + _gridHeight;
}

float GridTerrainData::getHeightFromUint16(float x, float y) const
{
    if (!_heightBuffer)
        return INVALID_HEIGHT;

    x = MAP_RESOLUTION * (32 - x / SIZE_OF_GRIDS);
    y = MAP_RESOLUTION * (32 - y / SIZE_OF_GRIDS);

    int x_int = (int)x;
    int y_int = (int)y;
    x -= x_int;
    y -= y_int;
    x_int &= (MAP_RESOLUTION - 1);
    y_int &= (MAP_RESOLUTION - 1);

    if (isHole(x_int, y_int))
        return INVALID_HEIGHT;

    uint16 const* v9 = reinterpret_cast<uint16 const*>(_heightBuffer.get());
    uint16 const* v8 = v9 + V9_COUNT;

    int32 a, b, c;
    uint16 const* V9_h1_ptr = v9 + x_int * 129 + y_int;
    int32 const h5 = 2 * v8[x_int * 128 + y_int];
    if (x + y < 1)
    {
        if (x > y)
        {
            // 1 triangle (h1, h2, h5 points)
            int32 h1 = V9_h1_ptr[0];
            int32 h2 = V9_h1_ptr[129];
            a = h2 - h1;
            b = h5 - h1 - h2;
            c = h1;
        }
        else
        {
            // 2 triangle (h1, h3, h5 points)
            int32 h1 = V9_h1_ptr[0];
            int32 h3 = V9_h1_ptr[1];
            a = h5 - h1 - h3;
            b = h3 - h1;
            c = h1;
        }
    }
    else
    {
        if (x > y)
        {
            // 3 triangle (h2, h4, h5 points)
            int32 h2 = V9_h1_ptr[129];
            int32 h4 = V9_h1_ptr[130];
            a = h2 + h4 - h5;
            b = h4 - h2;
            c = h5 - h4;
        }
        else
        {
            // 4 triangle (h3, h4, h5 points)
            int32 h3 = V9_h1_ptr[1];
            int32 h4 = V9_h1_ptr[130];
            a = h4 - h3;
            b = h3 + h4 - h5;
            c = h5 - h4;
        }
    }
    // Calculate height
    return (float)((a * x) + (b * y) + c) * _gridIntHeightMultiplier + _gridHeight;
}

bool GridTerrainData::isHole(int row, int col) const
{
    if (!_holes)
        return false;

    int cellRow = row / 8; // 8 squares per cell
    int cellCol = col / 8;
    int holeRow = row % 8 / 2;
    int holeCol = (col - (cellCol * 8)) / 2;

    uint16 hole = (*_holes)[cellRow * 16 + cellCol];

    return (hole & holetab_h[holeCol] & holetab_v[holeRow]) != 0;
}

float GridTerrainData::getFlightBoundsHeight(float x, float y, std::array<int16, 9> const& heights) const
{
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

    static float constexpr boundGridCoords[9][2] =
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

    GridCoord gridCoord = Acore::ComputeGridCoordSimple(x, y);

    int32 doubleGridX = int32(std::floor(-(x - MAP_HALFSIZE) / CENTER_GRID_OFFSET));
    int32 doubleGridY = int32(std::floor(-(y - MAP_HALFSIZE) / CENTER_GRID_OFFSET));

    float gx = x - (int32(gridCoord.x_coord) - CENTER_GRID_ID + 1) * SIZE_OF_GRIDS;
    float gy = y - (int32(gridCoord.y_coord) - CENTER_GRID_ID + 1) * SIZE_OF_GRIDS;

    uint32 quarterIndex = 0;
    if (doubleGridY & 1)
    {
        if (doubleGridX & 1)
            quarterIndex = 4 + (gx <= gy);
        else
            quarterIndex = 2 + ((-SIZE_OF_GRIDS - gx) > gy);
    }
    else if (doubleGridX & 1)
        quarterIndex = 6 + ((-SIZE_OF_GRIDS - gx) <= gy);
    else
        quarterIndex = gx > gy;

    uint32 const i0 = indices[quarterIndex][0];
    uint32 const i1 = indices[quarterIndex][1];
    uint32 const i2 = indices[quarterIndex][2];
    G3D::Plane const plane(
        G3D::Vector3(boundGridCoords[i0][0], boundGridCoords[i0][1], heights[i0]),
        G3D::Vector3(boundGridCoords[i1][0], boundGridCoords[i1][1], heights[i1]),
        G3D::Vector3(boundGridCoords[i2][0], boundGridCoords[i2][1], heights[i2])
    );

    G3D::Ray const ray = G3D::Ray::fromOriginAndDirection(G3D::Vector3(gx, gy, 0.0f), G3D::Vector3::unitZ());
    return ray.intersection(plane).z;
}

float GridTerrainData::getMinHeight(float x, float y) const
{
    if (!_flightBounds)
        return MIN_HEIGHT;

    return getFlightBoundsHeight(x, y, _flightBounds->minHeights);
}

float GridTerrainData::getMaxHeight(float x, float y) const
{
    if (!_flightBounds)
        return MAX_HEIGHT;

    return getFlightBoundsHeight(x, y, _flightBounds->maxHeights);
}

float GridTerrainData::SampleLayerHeight(LiquidLayer const& layer, uint32 rx, uint32 ry, float fracCol, float fracRow)
{
    if (layer.heights.empty())
        return layer.liquidLevel;

    uint32 const stride = static_cast<uint32>(layer.width) + 1;
    uint32 const idx = ry * stride + rx;
    float const h00 = layer.heights[idx];
    float const h01 = layer.heights[idx + 1];
    float const h10 = layer.heights[idx + stride];
    float const h11 = layer.heights[idx + stride + 1];

    float const top = h00 + (h01 - h00) * fracCol;
    float const bottom = h10 + (h11 - h10) * fracCol;
    return top + (bottom - top) * fracRow;
}

float GridTerrainData::getLiquidLevel(float x, float y) const
{
    if (!_liquidChunks)
        return INVALID_HEIGHT;

    float const cx = MAP_RESOLUTION * (32 - x / SIZE_OF_GRIDS);
    float const cy = MAP_RESOLUTION * (32 - y / SIZE_OF_GRIDS);
    int const cxFloor = static_cast<int>(std::floor(cx));
    int const cyFloor = static_cast<int>(std::floor(cy));
    float const fracRow = cx - static_cast<float>(cxFloor);
    float const fracCol = cy - static_cast<float>(cyFloor);
    int const x_int = cxFloor & (MAP_RESOLUTION - 1);
    int const y_int = cyFloor & (MAP_RESOLUTION - 1);

    uint32 const chunkIdx = static_cast<uint32>((x_int >> 3) * 16 + (y_int >> 3));
    LiquidChunk const* chunk = (*_liquidChunks)[chunkIdx].get();
    if (!chunk)
        return INVALID_HEIGHT;

    uint32 const tileRow = static_cast<uint32>(x_int & 7);
    uint32 const tileCol = static_cast<uint32>(y_int & 7);

    for (LiquidLayer const& layer : chunk->layers)
    {
        if (tileCol < layer.offsetX || tileCol >= static_cast<uint32>(layer.offsetX) + layer.width ||
            tileRow < layer.offsetY || tileRow >= static_cast<uint32>(layer.offsetY) + layer.height)
            continue;

        uint32 const rx = tileCol - layer.offsetX;
        uint32 const ry = tileRow - layer.offsetY;
        if (((layer.existsMask >> (ry * layer.width + rx)) & 1uLL) == 0)
            continue;

        return SampleLayerHeight(layer, rx, ry, fracCol, fracRow);
    }

    return INVALID_HEIGHT;
}

// Get water state on map
LiquidData const GridTerrainData::GetLiquidData(float x, float y, float z, float collisionHeight, Optional<uint8> ReqLiquidType) const
{
    LiquidData liquidData;
    liquidData.Status = LIQUID_MAP_NO_WATER;
    liquidData.IsFishable = false;

    if (!_liquidChunks)
        return liquidData;

    float const cx = MAP_RESOLUTION * (32 - x / SIZE_OF_GRIDS);
    float const cy = MAP_RESOLUTION * (32 - y / SIZE_OF_GRIDS);
    int const cxFloor = static_cast<int>(std::floor(cx));
    int const cyFloor = static_cast<int>(std::floor(cy));
    float const fracRow = cx - static_cast<float>(cxFloor);
    float const fracCol = cy - static_cast<float>(cyFloor);
    int const x_int = cxFloor & (MAP_RESOLUTION - 1);
    int const y_int = cyFloor & (MAP_RESOLUTION - 1);

    uint32 const chunkIdx = static_cast<uint32>((x_int >> 3) * 16 + (y_int >> 3));
    LiquidChunk const* chunk = (*_liquidChunks)[chunkIdx].get();
    if (!chunk)
        return liquidData;

    uint32 const tileRow = static_cast<uint32>(x_int & 7);
    uint32 const tileCol = static_cast<uint32>(y_int & 7);
    uint64 const tileBit = uint64(1) << (tileRow * 8 + tileCol);
    bool const isDeepTile = (chunk->deepMask & tileBit) != 0;
    bool const isFishableTile = (chunk->fishableMask & tileBit) != 0;

    bool groundLoaded = false;
    float ground_level = INVALID_HEIGHT;

    bool hasBestBelow = false;
    uint32 bestEntry = 0;
    uint8 bestType = 0;
    float bestLevel = INVALID_HEIGHT;

    for (LiquidLayer const& layer : chunk->layers)
    {
        if (tileCol < layer.offsetX || tileCol >= static_cast<uint32>(layer.offsetX) + layer.width ||
            tileRow < layer.offsetY || tileRow >= static_cast<uint32>(layer.offsetY) + layer.height)
            continue;

        uint32 const rx = tileCol - layer.offsetX;
        uint32 const ry = tileRow - layer.offsetY;
        if (((layer.existsMask >> (ry * layer.width + rx)) & 1uLL) == 0)
            continue;

        uint32 entry = layer.liquidEntry;
        uint8 type = layer.liquidFlags;
        if (LiquidTypeEntry const* liquidEntry = sLiquidTypeStore.LookupEntry(entry))
        {
            uint32 liqTypeIdx = liquidEntry->Type;
            if (entry < 21)
            {
                if (AreaTableEntry const* area = sAreaTableStore.LookupEntry(getArea(x, y)))
                {
                    uint32 overrideLiquid = area->LiquidTypeOverride[liquidEntry->Type];
                    if (!overrideLiquid && area->zone)
                    {
                        area = sAreaTableStore.LookupEntry(area->zone);
                        if (area)
                            overrideLiquid = area->LiquidTypeOverride[liquidEntry->Type];
                    }

                    if (LiquidTypeEntry const* liq = sLiquidTypeStore.LookupEntry(overrideLiquid))
                    {
                        entry = overrideLiquid;
                        liqTypeIdx = liq->Type;
                    }
                }
            }

            type = static_cast<uint8>(1u << liqTypeIdx);
        }

        if ((type & MAP_LIQUID_TYPE_OCEAN) && isDeepTile)
            type |= MAP_LIQUID_TYPE_DARK_WATER;

        if (type == 0 || (ReqLiquidType && (*ReqLiquidType & type) == 0))
            continue;

        if (!groundLoaded)
        {
            ground_level = getHeight(x, y);
            groundLoaded = true;
        }

        if (z < ground_level - 0.2f)
            continue;

        float const liquid_level = SampleLayerHeight(layer, rx, ry, fracCol, fracRow);
        if (liquid_level < ground_level)
            continue;

        // First layer whose surface is above z matches client layer query order.
        if (liquid_level > z)
        {
            bestEntry = entry;
            bestType = type;
            bestLevel = liquid_level;
            hasBestBelow = true;
            break;
        }

        if (!hasBestBelow || liquid_level > bestLevel)
        {
            bestEntry = entry;
            bestType = type;
            bestLevel = liquid_level;
            hasBestBelow = true;
        }
    }

    if (hasBestBelow)
    {
        liquidData.Entry = bestEntry;
        liquidData.Flags = bestType;
        liquidData.Level = bestLevel;
        liquidData.DepthLevel = ground_level;
        liquidData.IsFishable = isFishableTile;

        float const delta = bestLevel - z;
        if (delta > collisionHeight)
            liquidData.Status = LIQUID_MAP_UNDER_WATER;
        else if (delta > 0.0f)
            liquidData.Status = LIQUID_MAP_IN_WATER;
        else if (delta > -0.1f)
            liquidData.Status = LIQUID_MAP_WATER_WALK;
        else
            liquidData.Status = LIQUID_MAP_ABOVE_WATER;
    }

    return liquidData;
}

bool GridTerrainData::isImpassable(float x, float y, float z) const
{
    if (!_impassableBottoms)
        return false;

    int const lx = static_cast<int>(std::floor(16.0f * (32.0f - x / SIZE_OF_GRIDS))) & 15;
    int const ly = static_cast<int>(std::floor(16.0f * (32.0f - y / SIZE_OF_GRIDS))) & 15;
    return z >= (*_impassableBottoms)[lx * 16 + ly] - GROUND_HEIGHT_TOLERANCE;
}
