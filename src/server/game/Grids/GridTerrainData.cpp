#include "GridTerrainData.h"
#include "DBCStores.h"
#include "GridDefines.h"
#include "Log.h"
#include "MapDefines.h"
#include <G3D/Plane.h>
#include <G3D/Ray.h>
#include <filesystem>

uint16 const holetab_h[4] = { 0x1111, 0x2222, 0x4444, 0x8888 };
uint16 const holetab_v[4] = { 0x000F, 0x00F0, 0x0F00, 0xF000 };

GridTerrainData::GridTerrainData()
{
    _gridGetHeight = &GridTerrainData::getHeightFromFlat;
}

TerrainMapDataReadResult GridTerrainData::Load(std::string const& mapFileName)
{
    // Check if file exists, we do this first as we need to
    // differentiate between file existing and any other file errors
    if (!std::filesystem::exists(mapFileName))
        return TerrainMapDataReadResult::NotFound;

    // Start the input stream and check for any errors
    std::ifstream fileStream(mapFileName, std::ios::binary);
    if (fileStream.fail())
        return TerrainMapDataReadResult::ReadError;

    // Read the map header
    map_fileheader header;
    if (!fileStream.read(reinterpret_cast<char*>(&header), sizeof(header)))
        return TerrainMapDataReadResult::ReadError;

    // Check for valid map and version magics
    if (header.mapMagic != MapMagic.asUInt || header.versionMagic != MapVersionMagic)
        return TerrainMapDataReadResult::InvalidMagic;

    // Load area data
    if (header.areaMapOffset && !LoadAreaData(fileStream, header.areaMapOffset))
        return TerrainMapDataReadResult::InvalidAreaData;

    // Load height data
    if (header.heightMapOffset && !LoadHeightData(fileStream, header.heightMapOffset))
        return TerrainMapDataReadResult::InvalidHeightData;

    // Load liquid data
    if (header.liquidMapOffset || header.liquidMapSize)
    {
        if (header.liquidMapOffset < sizeof(map_fileheader) ||
            !LoadLiquidData(fileStream, header.liquidMapOffset, header.liquidMapSize))
            return TerrainMapDataReadResult::InvalidLiquidData;
    }

    // Load hole data
    if (header.holesSize && !LoadHolesData(fileStream, header.holesOffset))
        return TerrainMapDataReadResult::InvalidHoleData;

    // Load impassable chunk bitmask
    if (header.impassableSize || header.impassableOffset)
    {
        if (header.impassableSize != sizeof(std::array<uint64, 4>) ||
            header.impassableOffset < sizeof(map_fileheader) ||
            !LoadImpassableData(fileStream, header.impassableOffset))
            return TerrainMapDataReadResult::InvalidImpassableData;
    }

    return TerrainMapDataReadResult::Success;
}

bool GridTerrainData::LoadAreaData(std::ifstream& fileStream, uint32 const offset)
{
    fileStream.seekg(offset);

    map_areaHeader header;
    if (!fileStream.read(reinterpret_cast<char*>(&header), sizeof(header)) || header.fourcc != MapAreaMagic.asUInt)
        return false;

    _loadedAreaData = std::make_unique<LoadedAreaData>();
    _loadedAreaData->gridArea = header.gridArea;
    if (!(header.flags & MAP_AREA_NO_AREA))
    {
        _loadedAreaData->areaMap = std::make_unique<LoadedAreaData::AreaMapType>();
        if (!fileStream.read(reinterpret_cast<char*>(_loadedAreaData->areaMap.get()), sizeof(LoadedAreaData::AreaMapType)))
            return false;
    }
    return true;
}

bool GridTerrainData::LoadHeightData(std::ifstream& fileStream, uint32 const offset)
{
    fileStream.seekg(offset);

    map_heightHeader header;
    if (!fileStream.read(reinterpret_cast<char*>(&header), sizeof(header)) || header.fourcc != MapHeightMagic.asUInt)
        return false;

    _loadedHeightData = std::make_unique<LoadedHeightData>();
    _loadedHeightData->gridHeight = header.gridHeight;
    if (!(header.flags & MAP_HEIGHT_NO_HEIGHT))
    {
        if ((header.flags & MAP_HEIGHT_AS_INT16))
        {
            _loadedHeightData->uint16HeightData = std::make_unique<LoadedHeightData::Uint16HeightData>();
            if (!fileStream.read(reinterpret_cast<char*>(&_loadedHeightData->uint16HeightData->v9), sizeof(_loadedHeightData->uint16HeightData->v9))
                || !fileStream.read(reinterpret_cast<char*>(&_loadedHeightData->uint16HeightData->v8), sizeof(_loadedHeightData->uint16HeightData->v8)))
                return false;

            _loadedHeightData->uint16HeightData->gridIntHeightMultiplier = (header.gridMaxHeight - header.gridHeight) / 65535;
            _gridGetHeight = &GridTerrainData::getHeightFromUint16;
        }
        else if ((header.flags & MAP_HEIGHT_AS_INT8))
        {
            _loadedHeightData->uint8HeightData = std::make_unique<LoadedHeightData::Uint8HeightData>();
            if (!fileStream.read(reinterpret_cast<char*>(&_loadedHeightData->uint8HeightData->v9), sizeof(_loadedHeightData->uint8HeightData->v9))
                || !fileStream.read(reinterpret_cast<char*>(&_loadedHeightData->uint8HeightData->v8), sizeof(_loadedHeightData->uint8HeightData->v8)))
                return false;

            _loadedHeightData->uint8HeightData->gridIntHeightMultiplier = (header.gridMaxHeight - header.gridHeight) / 255;
            _gridGetHeight = &GridTerrainData::getHeightFromUint8;
        }
        else
        {
            _loadedHeightData->floatHeightData = std::make_unique<LoadedHeightData::FloatHeightData>();
            if (!fileStream.read(reinterpret_cast<char*>(&_loadedHeightData->floatHeightData->v9), sizeof(_loadedHeightData->floatHeightData->v9))
                || !fileStream.read(reinterpret_cast<char*>(&_loadedHeightData->floatHeightData->v8), sizeof(_loadedHeightData->floatHeightData->v8)))
                return false;

            _gridGetHeight = &GridTerrainData::getHeightFromFloat;
        }
    }
    else
        _gridGetHeight = &GridTerrainData::getHeightFromFlat;

    if (header.flags & MAP_HEIGHT_HAS_FLIGHT_BOUNDS)
    {
        _loadedHeightData->flightBounds = std::make_unique<LoadedHeightData::FlightBounds>();
        auto& maxH = _loadedHeightData->flightBounds->maxHeights;
        auto& minH = _loadedHeightData->flightBounds->minHeights;
        if (!fileStream.read(reinterpret_cast<char*>(maxH.data()), sizeof(maxH)) ||
            !fileStream.read(reinterpret_cast<char*>(minH.data()), sizeof(minH)))
            return false;
    }

    return true;
}

bool GridTerrainData::LoadLiquidData(std::ifstream& fileStream, uint32 const offset, uint32 const size)
{
    uint32 remaining = size;
    if (remaining < sizeof(map_liquidHeader))
        return false;

    fileStream.seekg(offset);

    map_liquidHeader header{};
    if (!fileStream.read(reinterpret_cast<char*>(&header), sizeof(header)) || header.fourcc != MapLiquidMagic.asUInt)
        return false;

    remaining -= sizeof(map_liquidHeader);

    if (header.chunkCount > 16 * 16)
        return false;

    _loadedLiquidData = std::make_unique<LoadedLiquidData>();

    for (uint16 c = 0; c < header.chunkCount; ++c)
    {
        if (remaining < sizeof(map_liquidChunkHeader))
            return false;

        map_liquidChunkHeader chunkHeader{};
        if (!fileStream.read(reinterpret_cast<char*>(&chunkHeader), sizeof(chunkHeader)))
            return false;

        remaining -= sizeof(map_liquidChunkHeader);

        if (chunkHeader.chunkIndex >= 16 * 16 || chunkHeader.layerCount == 0)
            return false;

        auto chunk = std::make_unique<LoadedLiquidChunk>();
        chunk->deepMask = chunkHeader.deepMask;
        chunk->fishableMask = chunkHeader.fishableMask;
        chunk->layers.reserve(chunkHeader.layerCount);

        for (uint16 l = 0; l < chunkHeader.layerCount; ++l)
        {
            if (remaining < sizeof(map_liquidLayerHeader))
                return false;

            map_liquidLayerHeader layerHeader{};
            if (!fileStream.read(reinterpret_cast<char*>(&layerHeader), sizeof(layerHeader)))
                return false;

            remaining -= sizeof(map_liquidLayerHeader);

            if (layerHeader.width == 0 || layerHeader.height == 0 ||
                layerHeader.offsetX + layerHeader.width > 8 ||
                layerHeader.offsetY + layerHeader.height > 8)
                return false;

            LoadedLiquidLayer layer;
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

                if (!fileStream.read(reinterpret_cast<char*>(&layer.liquidLevel), sizeof(float)))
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
                if (!fileStream.read(reinterpret_cast<char*>(layer.heights.data()), payloadBytes))
                    return false;

                remaining -= payloadBytes;
            }

            chunk->layers.push_back(std::move(layer));
        }

        _loadedLiquidData->chunks[chunkHeader.chunkIndex] = std::move(chunk);
    }

    return true;
}

bool GridTerrainData::LoadHolesData(std::ifstream& fileStream, uint32 const offset)
{
    fileStream.seekg(offset);

    _loadedHoleData = std::make_unique<LoadedHoleData>();
    if (!fileStream.read(reinterpret_cast<char*>(&_loadedHoleData->holes), sizeof(_loadedHoleData->holes)))
        return false;

    return true;
}

bool GridTerrainData::LoadImpassableData(std::ifstream& fileStream, uint32 const offset)
{
    fileStream.seekg(offset);

    _loadedImpassableData = std::make_unique<std::array<uint64, 4>>();
    if (!fileStream.read(reinterpret_cast<char*>(_loadedImpassableData->data()), sizeof(*_loadedImpassableData)))
        return false;

    return true;
}

uint16 GridTerrainData::getArea(float x, float y) const
{
    if (!_loadedAreaData)
        return 0;

    if (!_loadedAreaData->areaMap)
        return _loadedAreaData->gridArea;

    x = 16 * (32 - x / SIZE_OF_GRIDS);
    y = 16 * (32 - y / SIZE_OF_GRIDS);
    int lx = (int)x & 15;
    int ly = (int)y & 15;
    return _loadedAreaData->areaMap->at(lx * 16 + ly);
}

float GridTerrainData::getHeightFromFlat(float x, float y) const
{
    if (!_loadedHeightData)
        return INVALID_HEIGHT;

    if (_loadedHoleData)
    {
        x = MAP_RESOLUTION * (32 - x / SIZE_OF_GRIDS);
        y = MAP_RESOLUTION * (32 - y / SIZE_OF_GRIDS);

        int x_int = (int)x & (MAP_RESOLUTION - 1);
        int y_int = (int)y & (MAP_RESOLUTION - 1);

        if (isHole(x_int, y_int))
            return INVALID_HEIGHT;
    }

    return _loadedHeightData->gridHeight;
}

float GridTerrainData::getHeightFromFloat(float x, float y) const
{
    if (!_loadedHeightData || !_loadedHeightData->floatHeightData)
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
    // Select triangle:
    if (x + y < 1)
    {
        if (x > y)
        {
            // 1 triangle (h1, h2, h5 points)
            float h1 = _loadedHeightData->floatHeightData->v9[(x_int) * 129 + y_int];
            float h2 = _loadedHeightData->floatHeightData->v9[(x_int + 1) * 129 + y_int];
            float h5 = 2 * _loadedHeightData->floatHeightData->v8[x_int * 128 + y_int];
            a = h2 - h1;
            b = h5 - h1 - h2;
            c = h1;
        }
        else
        {
            // 2 triangle (h1, h3, h5 points)
            float h1 = _loadedHeightData->floatHeightData->v9[x_int * 129 + y_int];
            float h3 = _loadedHeightData->floatHeightData->v9[x_int * 129 + y_int + 1];
            float h5 = 2 * _loadedHeightData->floatHeightData->v8[x_int * 128 + y_int];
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
            float h2 = _loadedHeightData->floatHeightData->v9[(x_int + 1) * 129 + y_int];
            float h4 = _loadedHeightData->floatHeightData->v9[(x_int + 1) * 129 + y_int + 1];
            float h5 = 2 * _loadedHeightData->floatHeightData->v8[x_int * 128 + y_int];
            a = h2 + h4 - h5;
            b = h4 - h2;
            c = h5 - h4;
        }
        else
        {
            // 4 triangle (h3, h4, h5 points)
            float h3 = _loadedHeightData->floatHeightData->v9[(x_int) * 129 + y_int + 1];
            float h4 = _loadedHeightData->floatHeightData->v9[(x_int + 1) * 129 + y_int + 1];
            float h5 = 2 * _loadedHeightData->floatHeightData->v8[x_int * 128 + y_int];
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
    if (!_loadedHeightData || !_loadedHeightData->uint8HeightData)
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

    int32 a, b, c;
    uint8* V9_h1_ptr = &_loadedHeightData->uint8HeightData->v9[x_int * 128 + x_int + y_int];
    if (x + y < 1)
    {
        if (x > y)
        {
            // 1 triangle (h1, h2, h5 points)
            int32 h1 = V9_h1_ptr[0];
            int32 h2 = V9_h1_ptr[129];
            int32 h5 = 2 * _loadedHeightData->uint8HeightData->v8[x_int * 128 + y_int];
            a = h2 - h1;
            b = h5 - h1 - h2;
            c = h1;
        }
        else
        {
            // 2 triangle (h1, h3, h5 points)
            int32 h1 = V9_h1_ptr[0];
            int32 h3 = V9_h1_ptr[1];
            int32 h5 = 2 * _loadedHeightData->uint8HeightData->v8[x_int * 128 + y_int];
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
            int32 h5 = 2 * _loadedHeightData->uint8HeightData->v8[x_int * 128 + y_int];
            a = h2 + h4 - h5;
            b = h4 - h2;
            c = h5 - h4;
        }
        else
        {
            // 4 triangle (h3, h4, h5 points)
            int32 h3 = V9_h1_ptr[1];
            int32 h4 = V9_h1_ptr[130];
            int32 h5 = 2 * _loadedHeightData->uint8HeightData->v8[x_int * 128 + y_int];
            a = h4 - h3;
            b = h3 + h4 - h5;
            c = h5 - h4;
        }
    }
    // Calculate height
    return (float)((a * x) + (b * y) + c) * _loadedHeightData->uint8HeightData->gridIntHeightMultiplier + _loadedHeightData->gridHeight;
}

float GridTerrainData::getHeightFromUint16(float x, float y) const
{
    if (!_loadedHeightData || !_loadedHeightData->uint16HeightData)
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

    int32 a, b, c;
    uint16* V9_h1_ptr = &_loadedHeightData->uint16HeightData->v9[x_int * 128 + x_int + y_int];
    if (x + y < 1)
    {
        if (x > y)
        {
            // 1 triangle (h1, h2, h5 points)
            int32 h1 = V9_h1_ptr[0];
            int32 h2 = V9_h1_ptr[129];
            int32 h5 = 2 * _loadedHeightData->uint16HeightData->v8[x_int * 128 + y_int];
            a = h2 - h1;
            b = h5 - h1 - h2;
            c = h1;
        }
        else
        {
            // 2 triangle (h1, h3, h5 points)
            int32 h1 = V9_h1_ptr[0];
            int32 h3 = V9_h1_ptr[1];
            int32 h5 = 2 * _loadedHeightData->uint16HeightData->v8[x_int * 128 + y_int];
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
            int32 h5 = 2 * _loadedHeightData->uint16HeightData->v8[x_int * 128 + y_int];
            a = h2 + h4 - h5;
            b = h4 - h2;
            c = h5 - h4;
        }
        else
        {
            // 4 triangle (h3, h4, h5 points)
            int32 h3 = V9_h1_ptr[1];
            int32 h4 = V9_h1_ptr[130];
            int32 h5 = 2 * _loadedHeightData->uint16HeightData->v8[x_int * 128 + y_int];
            a = h4 - h3;
            b = h3 + h4 - h5;
            c = h5 - h4;
        }
    }
    // Calculate height
    return (float)((a * x) + (b * y) + c) * _loadedHeightData->uint16HeightData->gridIntHeightMultiplier + _loadedHeightData->gridHeight;
}

bool GridTerrainData::isHole(int row, int col) const
{
    if (!_loadedHoleData)
        return false;

    int cellRow = row / 8; // 8 squares per cell
    int cellCol = col / 8;
    int holeRow = row % 8 / 2;
    int holeCol = (col - (cellCol * 8)) / 2;

    uint16 hole = _loadedHoleData->holes[cellRow * 16 + cellCol];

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
    if (!_loadedHeightData || !_loadedHeightData->flightBounds)
        return MIN_HEIGHT;

    return getFlightBoundsHeight(x, y, _loadedHeightData->flightBounds->minHeights);
}

float GridTerrainData::getMaxHeight(float x, float y) const
{
    if (!_loadedHeightData || !_loadedHeightData->flightBounds)
        return MAX_HEIGHT;

    return getFlightBoundsHeight(x, y, _loadedHeightData->flightBounds->maxHeights);
}

namespace
{
    float SampleLayerHeight(LoadedLiquidLayer const& layer, uint32 rx, uint32 ry, float fracCol, float fracRow)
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
}

float GridTerrainData::getLiquidLevel(float x, float y) const
{
    if (!_loadedLiquidData)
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
    LoadedLiquidChunk const* chunk = _loadedLiquidData->chunks[chunkIdx].get();
    if (!chunk)
        return INVALID_HEIGHT;

    uint32 const tileRow = static_cast<uint32>(x_int & 7);
    uint32 const tileCol = static_cast<uint32>(y_int & 7);

    for (LoadedLiquidLayer const& layer : chunk->layers)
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

    if (!_loadedLiquidData)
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
    LoadedLiquidChunk const* chunk = _loadedLiquidData->chunks[chunkIdx].get();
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

    for (LoadedLiquidLayer const& layer : chunk->layers)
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

bool GridTerrainData::isImpassable(float x, float y) const
{
    if (!_loadedImpassableData)
        return false;

    int const lx = static_cast<int>(std::floor(16.0f * (32.0f - x / SIZE_OF_GRIDS))) & 15;
    int const ly = static_cast<int>(std::floor(16.0f * (32.0f - y / SIZE_OF_GRIDS))) & 15;
    uint32 const idx = static_cast<uint32>(lx * 16 + ly);
    return ((*_loadedImpassableData)[idx >> 6] & (uint64(1) << (idx & 63))) != 0;
}
