#include "GridTerrainLoader.h"
#include "IVMapMgr.h"
#include "MMapMgr.h"
#include "Map.h"
#include "ScriptMgr.h"
#include "VMapFactory.h"
#include "VMapMgr2.h"
#include <charconv>
#include <filesystem>
#include <fstream>
#include <mutex>
#include <shared_mutex>
#include <unordered_map>

namespace
{
    struct MapTileIndex
    {
        GridTerrainLoader::GridTileBitset mapTiles;
        GridTerrainLoader::GridTileBitset vmapTiles;
        GridTerrainLoader::GridTileBitset mmapTiles;
        GridTerrainLoader::GridTileBitset anyTiles;
    };

    constexpr std::size_t TileIndex(uint16 gx, uint16 gy)
    {
        return static_cast<std::size_t>(gy) * MAX_NUMBER_OF_GRIDS + gx;
    }

    bool ParseUnsigned(std::string_view sv, uint32& out)
    {
        if (sv.empty())
            return false;

        auto [ptr, ec] = std::from_chars(sv.data(), sv.data() + sv.size(), out);
        return ec == std::errc() && ptr == sv.data() + sv.size();
    }

    // Parses MMMXXYY<suffix> where XX=gx, YY=gy and MMM has >= 3 digits
    bool ParsePackedTileFilename(std::string_view name, std::string_view suffix, uint32& mapId, uint16& gx, uint16& gy)
    {
        if (name.size() < 7 + suffix.size() || !name.ends_with(suffix))
            return false;

        std::string_view stem = name.substr(0, name.size() - suffix.size());
        uint32 x = 0;
        uint32 y = 0;
        if (!ParseUnsigned(stem.substr(0, stem.size() - 4), mapId)
            || !ParseUnsigned(stem.substr(stem.size() - 4, 2), x)
            || !ParseUnsigned(stem.substr(stem.size() - 2, 2), y))
            return false;

        if (x >= MAX_NUMBER_OF_GRIDS || y >= MAX_NUMBER_OF_GRIDS)
            return false;

        gx = static_cast<uint16>(x);
        gy = static_cast<uint16>(y);
        return true;
    }

    // Parses MMM_YY_XX.vmtile (note StaticMapTree::getTileFileName encodes tileY before tileX)
    bool ParseVMapTileFilename(std::string_view name, uint32& mapId, uint16& gx, uint16& gy)
    {
        static constexpr std::string_view suffix = ".vmtile";
        if (name.size() <= suffix.size() || !name.ends_with(suffix))
            return false;

        std::string_view stem = name.substr(0, name.size() - suffix.size());
        std::size_t firstSep = stem.find('_');
        if (firstSep == std::string_view::npos)
            return false;

        std::size_t secondSep = stem.find('_', firstSep + 1);
        if (secondSep == std::string_view::npos || stem.find('_', secondSep + 1) != std::string_view::npos)
            return false;

        uint32 x = 0;
        uint32 y = 0;
        if (!ParseUnsigned(stem.substr(0, firstSep), mapId)
            || !ParseUnsigned(stem.substr(firstSep + 1, secondSep - firstSep - 1), y)
            || !ParseUnsigned(stem.substr(secondSep + 1), x))
            return false;

        if (x >= MAX_NUMBER_OF_GRIDS || y >= MAX_NUMBER_OF_GRIDS)
            return false;

        gx = static_cast<uint16>(x);
        gy = static_cast<uint16>(y);
        return true;
    }

    class TileAvailabilityCache
    {
    public:
        static TileAvailabilityCache& Instance()
        {
            static TileAvailabilityCache cache;
            return cache;
        }

        void EnsureScanned(std::string_view dataPath)
        {
            {
                std::shared_lock<std::shared_mutex> lock(_lock);
                if (_initialized && _scannedPath == dataPath)
                    return;
            }

            std::unique_lock<std::shared_mutex> lock(_lock);
            if (_initialized && _scannedPath == dataPath)
                return;

            _scannedPath.assign(dataPath);
            _tilesByMap.clear();
            _mapDirScanned = false;
            _vmapDirScanned = false;
            _mmapDirScanned = false;

            std::filesystem::path base(_scannedPath);
            std::error_code ec;

            std::filesystem::path mapsDir = base / "maps";
            if (std::filesystem::is_directory(mapsDir, ec) && !ec)
            {
                _mapDirScanned = true;
                for (auto const& entry : std::filesystem::directory_iterator(mapsDir, ec))
                {
                    if (ec)
                        break;

                    uint32 mapId = 0;
                    uint16 gx = 0;
                    uint16 gy = 0;
                    std::string const fname = entry.path().filename().string();
                    if (ParsePackedTileFilename(fname, ".map", mapId, gx, gy))
                    {
                        std::size_t const idx = TileIndex(gx, gy);
                        MapTileIndex& index = _tilesByMap[mapId];
                        index.mapTiles.set(idx);
                        index.anyTiles.set(idx);
                    }
                }
            }

            ec.clear();
            std::filesystem::path vmapsDir = base / "vmaps";
            if (std::filesystem::is_directory(vmapsDir, ec) && !ec)
            {
                _vmapDirScanned = true;
                for (auto const& entry : std::filesystem::directory_iterator(vmapsDir, ec))
                {
                    if (ec)
                        break;

                    uint32 mapId = 0;
                    uint16 gx = 0;
                    uint16 gy = 0;
                    std::string const fname = entry.path().filename().string();
                    if (ParseVMapTileFilename(fname, mapId, gx, gy))
                    {
                        std::size_t const idx = TileIndex(gx, gy);
                        MapTileIndex& index = _tilesByMap[mapId];
                        index.vmapTiles.set(idx);
                        index.anyTiles.set(idx);
                    }
                }
            }

            ec.clear();
            std::filesystem::path mmapsDir = base / "mmaps";
            if (std::filesystem::is_directory(mmapsDir, ec) && !ec)
            {
                _mmapDirScanned = true;
                for (auto const& entry : std::filesystem::directory_iterator(mmapsDir, ec))
                {
                    if (ec)
                        break;

                    uint32 mapId = 0;
                    uint16 gx = 0;
                    uint16 gy = 0;
                    std::string const fname = entry.path().filename().string();
                    if (ParsePackedTileFilename(fname, ".mmtile", mapId, gx, gy))
                    {
                        std::size_t const idx = TileIndex(gx, gy);
                        MapTileIndex& index = _tilesByMap[mapId];
                        index.mmapTiles.set(idx);
                        index.anyTiles.set(idx);
                    }
                }
            }

            _initialized = true;
        }

        bool GetAvailableTiles(std::string_view dataPath, uint32 mapId, GridTerrainLoader::GridTileBitset& outMask)
        {
            EnsureScanned(dataPath);
            std::shared_lock<std::shared_mutex> lock(_lock);
            if (!_mapDirScanned && !_vmapDirScanned && !_mmapDirScanned)
                return false;

            auto itr = _tilesByMap.find(mapId);
            if (itr != _tilesByMap.end())
                outMask = itr->second.anyTiles;
            else
                outMask.reset();

            return true;
        }

        bool HasMapTile(std::string_view dataPath, uint32 mapId, uint16 gx, uint16 gy)
        {
            if (gx >= MAX_NUMBER_OF_GRIDS || gy >= MAX_NUMBER_OF_GRIDS)
                return false;

            EnsureScanned(dataPath);
            std::shared_lock<std::shared_mutex> lock(_lock);
            if (!_mapDirScanned)
                return true;

            auto itr = _tilesByMap.find(mapId);
            return itr != _tilesByMap.end() && itr->second.mapTiles.test(TileIndex(gx, gy));
        }

        bool HasVMapTile(std::string_view dataPath, uint32 mapId, uint16 gx, uint16 gy)
        {
            if (gx >= MAX_NUMBER_OF_GRIDS || gy >= MAX_NUMBER_OF_GRIDS)
                return false;

            EnsureScanned(dataPath);
            std::shared_lock<std::shared_mutex> lock(_lock);
            if (!_vmapDirScanned)
                return true;

            auto itr = _tilesByMap.find(mapId);
            return itr != _tilesByMap.end() && itr->second.vmapTiles.test(TileIndex(gx, gy));
        }

        bool HasMMapTile(std::string_view dataPath, uint32 mapId, uint16 gx, uint16 gy)
        {
            if (gx >= MAX_NUMBER_OF_GRIDS || gy >= MAX_NUMBER_OF_GRIDS)
                return false;

            EnsureScanned(dataPath);
            std::shared_lock<std::shared_mutex> lock(_lock);
            if (!_mmapDirScanned)
                return true;

            auto itr = _tilesByMap.find(mapId);
            return itr != _tilesByMap.end() && itr->second.mmapTiles.test(TileIndex(gx, gy));
        }

        void Reset()
        {
            std::unique_lock<std::shared_mutex> lock(_lock);
            _initialized = false;
            _scannedPath.clear();
            _tilesByMap.clear();
            _mapDirScanned = false;
            _vmapDirScanned = false;
            _mmapDirScanned = false;
        }

    private:
        std::shared_mutex _lock;
        bool _initialized{false};
        bool _mapDirScanned{false};
        bool _vmapDirScanned{false};
        bool _mmapDirScanned{false};
        std::string _scannedPath;
        std::unordered_map<uint32, MapTileIndex> _tilesByMap;
    };

    std::string_view ResolveDataPath(std::string_view dataPath)
    {
        return dataPath.empty() ? std::string_view(sWorld->GetDataPath()) : dataPath;
    }
}

bool GridTerrainLoader::GetAvailableTilesForMap(uint32 mapId, GridTileBitset& outMask, std::string_view dataPath)
{
    return TileAvailabilityCache::Instance().GetAvailableTiles(ResolveDataPath(dataPath), mapId, outMask);
}

bool GridTerrainLoader::HasMapTile(uint32 mapId, uint16 gx, uint16 gy, std::string_view dataPath)
{
    return TileAvailabilityCache::Instance().HasMapTile(ResolveDataPath(dataPath), mapId, gx, gy);
}

bool GridTerrainLoader::HasVMapTile(uint32 mapId, uint16 gx, uint16 gy, std::string_view dataPath)
{
    return TileAvailabilityCache::Instance().HasVMapTile(ResolveDataPath(dataPath), mapId, gx, gy);
}

bool GridTerrainLoader::HasMMapTile(uint32 mapId, uint16 gx, uint16 gy, std::string_view dataPath)
{
    return TileAvailabilityCache::Instance().HasMMapTile(ResolveDataPath(dataPath), mapId, gx, gy);
}

void GridTerrainLoader::ResetTileCache()
{
    TileAvailabilityCache::Instance().Reset();
}

void GridTerrainLoader::LoadTerrain()
{
    LoadMap();

    if (_map->GetInstanceId() == 0)
    {
        LoadVMap();
        LoadMMap();
    }
}

void GridTerrainLoader::LoadMap()
{
    // Instances will point to the parent maps terrain data, no need to load anything.
    if (_map->GetInstanceId() != 0)
    {
        Map* parentMap = const_cast<Map*>(_map->GetParent());
        _grid.SetTerrainData(parentMap->GetGridTerrainDataSharedPtr(GridCoord(_grid.GetX(), _grid.GetY())));
        return;
    }

    if (HasMapTile(_map->GetId(), _grid.GetX(), _grid.GetY()))
    {
        // map file name
        std::string const mapFileName = Acore::StringFormat("{}maps/{:03}{:02}{:02}.map", sWorld->GetDataPath(), _map->GetId(), _grid.GetX(), _grid.GetY());

        // loading data
        LOG_DEBUG("maps", "Loading map {}", mapFileName);
        std::shared_ptr<GridTerrainData> terrainData = std::make_shared<GridTerrainData>();
        TerrainMapDataReadResult loadResult = terrainData->Load(mapFileName);
        if (loadResult == TerrainMapDataReadResult::Success)
            _grid.SetTerrainData(std::move(terrainData));
        else
        {
            if (loadResult == TerrainMapDataReadResult::InvalidMagic)
                LOG_ERROR("maps", "Map file '{}' is from an incompatible clientversion. Please recreate using the mapextractor.", mapFileName);
            else
                LOG_DEBUG("maps", "Error (result: {}) loading map file: {}", uint32(loadResult), mapFileName);
        }
    }

    sScriptMgr->OnLoadGridMap(_map, _grid.GetTerrainData(), _grid.GetX(), _grid.GetY());
}

void GridTerrainLoader::LoadVMap()
{
    if (!HasVMapTile(_map->GetId(), _grid.GetX(), _grid.GetY()))
        return;

    int const vmapLoadResult = _map->GetMapCollisionData().LoadVMapTile(_grid.GetX(), _grid.GetY());
    switch (vmapLoadResult)
    {
    case VMAP::VMAP_LOAD_RESULT_OK:
        LOG_DEBUG("maps", "VMAP loaded name:{}, id:{}, x:{}, y:{} (vmap rep.: x:{}, y:{})",
            _map->GetMapName(), _map->GetId(), _grid.GetX(), _grid.GetY(), _grid.GetX(), _grid.GetY());
        break;
    case VMAP::VMAP_LOAD_RESULT_ERROR:
        LOG_DEBUG("maps", "Could not load VMAP name:{}, id:{}, x:{}, y:{} (vmap rep.: x:{}, y:{})",
            _map->GetMapName(), _map->GetId(), _grid.GetX(), _grid.GetY(), _grid.GetX(), _grid.GetY());
        break;
    case VMAP::VMAP_LOAD_RESULT_IGNORED:
        LOG_DEBUG("maps", "Ignored VMAP name:{}, id:{}, x:{}, y:{} (vmap rep.: x:{}, y:{})",
            _map->GetMapName(), _map->GetId(), _grid.GetX(), _grid.GetY(), _grid.GetX(), _grid.GetY());
        break;
    default:
        break;
    }
}

void GridTerrainLoader::LoadMMap()
{
    if (!HasMMapTile(_map->GetId(), _grid.GetX(), _grid.GetY()))
        return;

    int const mmapLoadResult = _map->GetMapCollisionData().LoadMMapTile(_grid.GetX(), _grid.GetY());
    switch (mmapLoadResult)
    {
    case MMAP::MMAP_LOAD_RESULT_OK:
        LOG_DEBUG("maps", "MMAP loaded name:{}, id:{}, x:{}, y:{} (vmap rep.: x:{}, y:{})",
            _map->GetMapName(), _map->GetId(), _grid.GetX(), _grid.GetY(), _grid.GetX(), _grid.GetY());
        break;
    case MMAP::MMAP_LOAD_RESULT_ERROR:
        LOG_DEBUG("maps", "Could not load MMAP name:{}, id:{}, x:{}, y:{} (vmap rep.: x:{}, y:{})",
            _map->GetMapName(), _map->GetId(), _grid.GetX(), _grid.GetY(), _grid.GetX(), _grid.GetY());
        break;
    case MMAP::MMAP_LOAD_RESULT_IGNORED:
        LOG_DEBUG("maps", "Ignored MMAP name:{}, id:{}, x:{}, y:{} (vmap rep.: x:{}, y:{})",
            _map->GetMapName(), _map->GetId(), _grid.GetX(), _grid.GetY(), _grid.GetX(), _grid.GetY());
        break;
    default:
        break;
    }
}

bool GridTerrainLoader::ExistMap(uint32 mapid, int gx, int gy)
{
    std::string const mapFileName = Acore::StringFormat("{}maps/{:03}{:02}{:02}.map", sWorld->GetDataPath(), mapid, gx, gy);
    std::ifstream fileStream(mapFileName, std::ios::binary);
    if (fileStream.fail())
    {
        LOG_DEBUG("maps", "Map file '{}': error opening file", mapFileName);
        return false;
    }

    map_fileheader header;
    if (!fileStream.read(reinterpret_cast<char*>(&header), sizeof(header)))
    {
        LOG_DEBUG("maps", "Map file '{}': unable to read header", mapFileName);
        return false;
    }

    if (header.mapMagic != MapMagic.asUInt || header.versionMagic != MapVersionMagic)
    {
        LOG_ERROR("maps", "Map file '{}' is from an incompatible map version ({:.4u} v{}), {:.4s} v{} is expected. Please pull your source, recompile tools and recreate maps using the updated mapextractor, then replace your old map files with new files.",
            mapFileName, 4, header.mapMagic, header.versionMagic, 4, MapMagic.asChar, MapVersionMagic);
        return false;
    }

    return true;
}

bool GridTerrainLoader::ExistVMap(uint32 mapid, int gx, int gy)
{
    if (VMAP::IVMapMgr* vmgr = VMAP::VMapFactory::createOrGetVMapMgr())
    {
        if (vmgr->isMapLoadingEnabled())
        {
            VMAP::LoadResult result = vmgr->existsMap((sWorld->GetDataPath() + "vmaps").c_str(), mapid, gx, gy);
            std::string name = vmgr->getDirFileName(mapid, gx, gy);
            switch (result)
            {
            case VMAP::LoadResult::Success:
                break;
            case VMAP::LoadResult::FileNotFound:
                LOG_DEBUG("maps", "VMap file '{}' does not exist", (sWorld->GetDataPath() + "vmaps/" + name));
                LOG_DEBUG("maps", "Please place VMAP files (*.vmtree and *.vmtile) in the vmap directory ({}), or correct the DataDir setting in your worldserver.conf file.", (sWorld->GetDataPath() + "vmaps/"));
                return false;
            case VMAP::LoadResult::VersionMismatch:
                LOG_ERROR("maps", "VMap file '{}' couldn't be loaded", (sWorld->GetDataPath() + "vmaps/" + name));
                LOG_ERROR("maps", "This is because the version of the VMap file and the version of this module are different, please re-extract the maps with the tools compiled with this module.");
                return false;
            }
        }
    }

    return true;
}
