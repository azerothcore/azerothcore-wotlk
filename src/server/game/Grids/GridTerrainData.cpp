#include "GridTerrainData.h"
#include "DBCStores.h"
#include "GridDefines.h"
#include "Log.h"
#include "MapDefines.h"
#include <G3D/Ray.h>
#include <cerrno>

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
    if (header.liquidMapOffset && !loaded.LoadLiquidData(file.get(), header.liquidMapOffset))
        return TerrainMapDataReadResult::InvalidLiquidData;

    // Load hole data
    if (header.holesSize && !loaded.LoadHolesData(file.get(), header.holesOffset))
        return TerrainMapDataReadResult::InvalidHoleData;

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

    std::unique_ptr<HeightPlanesType> minHeightPlanes;
    if (header.flags & MAP_HEIGHT_HAS_FLIGHT_BOUNDS)
    {
        std::array<int16, 9> maxHeights;
        std::array<int16, 9> minHeights;
        if (std::fread(maxHeights.data(), sizeof(maxHeights), 1, file) != 1
            || std::fread(minHeights.data(), sizeof(minHeights), 1, file) != 1)
            return false;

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

        minHeightPlanes = std::make_unique<HeightPlanesType>();
        for (uint32 quarterIndex = 0; quarterIndex < minHeightPlanes->size(); ++quarterIndex)
            (*minHeightPlanes)[quarterIndex] = G3D::Plane(
                G3D::Vector3(boundGridCoords[indices[quarterIndex][0]][0], boundGridCoords[indices[quarterIndex][0]][1], minHeights[indices[quarterIndex][0]]),
                G3D::Vector3(boundGridCoords[indices[quarterIndex][1]][0], boundGridCoords[indices[quarterIndex][1]][1], minHeights[indices[quarterIndex][1]]),
                G3D::Vector3(boundGridCoords[indices[quarterIndex][2]][0], boundGridCoords[indices[quarterIndex][2]][1], minHeights[indices[quarterIndex][2]])
            );
    }

    _gridHeight = header.gridHeight;
    _gridIntHeightMultiplier = multiplier;
    _heightBuffer = std::move(heightBuffer);
    _minHeightPlanes = std::move(minHeightPlanes);
    _heightType = heightType;
    return true;
}

bool GridTerrainData::LoadLiquidData(FILE* file, uint32 const offset)
{
    if (std::fseek(file, static_cast<long>(offset), SEEK_SET) != 0)
        return false;

    map_liquidHeader header;
    if (std::fread(&header, sizeof(header), 1, file) != 1 || header.fourcc != MapLiquidMagic.asUInt)
        return false;

    std::unique_ptr<LiquidCellTypes> cellTypes;
    if (!(header.flags & MAP_LIQUID_NO_TYPE))
    {
        cellTypes = std::make_unique<LiquidCellTypes>();
        if (std::fread(cellTypes->entry.data(), sizeof(cellTypes->entry), 1, file) != 1)
            return false;

        if (std::fread(cellTypes->flags.data(), sizeof(cellTypes->flags), 1, file) != 1)
            return false;
    }

    bool const hasLiquidMap = !(header.flags & MAP_LIQUID_NO_HEIGHT);
    std::unique_ptr<float[]> liquidMap;
    if (hasLiquidMap)
    {
        std::size_t const count = static_cast<std::size_t>(header.width) * header.height;
        if (count > 0)
        {
            liquidMap = std::make_unique<float[]>(count);
            if (std::fread(liquidMap.get(), count * sizeof(float), 1, file) != 1)
                return false;
        }
    }

    _liquidGlobalEntry = header.liquidType;
    _liquidGlobalFlags = header.liquidFlags;
    _liquidOffX = header.offsetX;
    _liquidOffY = header.offsetY;
    _liquidWidth = header.width;
    _liquidHeight = header.height;
    _liquidLevel = header.liquidLevel;
    _liquidCellTypes = std::move(cellTypes);
    _liquidMap = std::move(liquidMap);
    _hasLiquidMap = hasLiquidMap;
    _hasLiquidData = true;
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

float GridTerrainData::getMinHeight(float x, float y) const
{
    if (!_minHeightPlanes)
        return MIN_HEIGHT;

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

    G3D::Ray ray = G3D::Ray::fromOriginAndDirection(G3D::Vector3(gx, gy, 0.0f), G3D::Vector3::unitZ());
    return ray.intersection((*_minHeightPlanes)[quarterIndex]).z;
}

float GridTerrainData::getLiquidLevel(float x, float y) const
{
    if (!_hasLiquidData)
        return INVALID_HEIGHT;

    if (!_hasLiquidMap)
        return _liquidLevel;

    x = MAP_RESOLUTION * (32 - x / SIZE_OF_GRIDS);
    y = MAP_RESOLUTION * (32 - y / SIZE_OF_GRIDS);

    int cx_int = ((int)x & (MAP_RESOLUTION - 1)) - _liquidOffY;
    int cy_int = ((int)y & (MAP_RESOLUTION - 1)) - _liquidOffX;

    if (cx_int < 0 || cx_int >= _liquidHeight)
        return INVALID_HEIGHT;

    if (cy_int < 0 || cy_int >= _liquidWidth)
        return INVALID_HEIGHT;

    return _liquidMap ? _liquidMap[cx_int * _liquidWidth + cy_int] : INVALID_HEIGHT;
}

// Get water state on map
LiquidData const GridTerrainData::GetLiquidData(float x, float y, float z, float collisionHeight, Optional<uint8> ReqLiquidType) const
{
    LiquidData liquidData;
    liquidData.Status = LIQUID_MAP_NO_WATER;

    if (!_hasLiquidData)
        return liquidData;

    // Check water type (if no water return)
    if (_liquidGlobalFlags || _liquidCellTypes)
    {
        // Get cell
        float cx = MAP_RESOLUTION * (32 - x / SIZE_OF_GRIDS);
        float cy = MAP_RESOLUTION * (32 - y / SIZE_OF_GRIDS);

        int x_int = (int)cx & (MAP_RESOLUTION - 1);
        int y_int = (int)cy & (MAP_RESOLUTION - 1);

        // Check water type in cell
        int idx = (x_int >> 3) * 16 + (y_int >> 3);
        uint8 type = _liquidCellTypes ? _liquidCellTypes->flags[idx] : _liquidGlobalFlags;
        uint32 entry = _liquidCellTypes ? _liquidCellTypes->entry[idx] : _liquidGlobalEntry;
        if (LiquidTypeEntry const* liquidEntry = sLiquidTypeStore.LookupEntry(entry))
        {
            type &= MAP_LIQUID_TYPE_DARK_WATER;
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

            type |= 1 << liqTypeIdx;
        }

        // Check req liquid type mask
        if (type != 0 && (!ReqLiquidType || (*ReqLiquidType & type) != 0))
        {
            // Check water level:
            // Check water height map
            int lx_int = x_int - _liquidOffY;
            int ly_int = y_int - _liquidOffX;
            if (lx_int >= 0 && lx_int < _liquidHeight && ly_int >= 0 && ly_int < _liquidWidth)
            {
                // Get water level
                float liquid_level = _liquidMap ? _liquidMap[lx_int * _liquidWidth + ly_int] : _liquidLevel;
                // Get ground level
                float ground_level = getHeight(x, y);

                // Check water level and ground level (sub 0.2 for fix some errors)
                if (liquid_level >= ground_level && z >= ground_level - 0.2f)
                {
                    // All ok in water -> store data
                    liquidData.Entry = entry;
                    liquidData.Flags = type;
                    liquidData.Level = liquid_level;
                    liquidData.DepthLevel = ground_level;

                    // For speed check as int values
                    float delta = liquid_level - z;

                    if (delta > collisionHeight)
                        liquidData.Status = LIQUID_MAP_UNDER_WATER;
                    else if (delta > 0.0f)
                        liquidData.Status = LIQUID_MAP_IN_WATER;
                    else if (delta > -0.1f)
                        liquidData.Status = LIQUID_MAP_WATER_WALK;
                    else
                        liquidData.Status = LIQUID_MAP_ABOVE_WATER;
                }
            }
        }
    }

    return liquidData;
}
