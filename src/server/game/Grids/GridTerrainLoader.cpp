#include "GridTerrainLoader.h"
#include "GridTerrainData.h"
#include "IVMapMgr.h"
#include "MMapMgr.h"
#include "Map.h"
#include "MapDefines.h"
#include "ScriptMgr.h"
#include "VMapDefinitions.h"
#include "VMapFactory.h"
#include "VMapMgr2.h"
#include <atomic>
#include <charconv>
#include <filesystem>
#include <fstream>
#include <memory>
#include <mutex>
#include <shared_mutex>
#include <unordered_map>

namespace
{
    // Usually every map is outdated: report the first one, not each grid that gets loaded
    void LogOutdatedMap(std::string const& message)
    {
        static std::atomic<bool> outdatedMapReported = false;
        if (!outdatedMapReported.exchange(true))
            LOG_ERROR("maps", "{} Re-extract your maps with the tools built from this core. "
                "Other outdated maps are only logged at debug level.", message);
        else
            LOG_DEBUG("maps", "{}", message);
    }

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

    struct TileCacheSnapshot
    {
        bool mapDirScanned{false};
        bool vmapDirScanned{false};
        bool mmapDirScanned{false};
        std::unordered_map<uint32, MapTileIndex> tilesByMap;
    };

    class TileAvailabilityCache
    {
    public:
        static TileAvailabilityCache& Instance()
        {
            static TileAvailabilityCache cache;
            return cache;
        }

        std::shared_ptr<TileCacheSnapshot const> GetSnapshot(std::string_view dataPath)
        {
            std::string key(dataPath);
            {
                std::shared_lock<std::shared_mutex> lock(_lock);
                if (auto itr = _snapshotsByPath.find(key); itr != _snapshotsByPath.end())
                    return itr->second;
            }

            std::shared_ptr<TileCacheSnapshot> snapshot = BuildSnapshot(key);

            std::unique_lock<std::shared_mutex> lock(_lock);
            auto [itr, inserted] = _snapshotsByPath.try_emplace(std::move(key), std::move(snapshot));
            return itr->second;
        }

        bool GetAvailableTiles(std::string_view dataPath, uint32 mapId, GridTerrainLoader::GridTileBitset& outMask)
        {
            std::shared_ptr<TileCacheSnapshot const> snapshot = GetSnapshot(dataPath);
            if (!snapshot->mapDirScanned || !snapshot->vmapDirScanned || !snapshot->mmapDirScanned)
                return false;

            auto itr = snapshot->tilesByMap.find(mapId);
            if (itr != snapshot->tilesByMap.end())
                outMask = itr->second.anyTiles;
            else
                outMask.reset();

            return true;
        }

        bool HasMapTile(std::string_view dataPath, uint32 mapId, uint16 gx, uint16 gy)
        {
            if (gx >= MAX_NUMBER_OF_GRIDS || gy >= MAX_NUMBER_OF_GRIDS)
                return false;

            std::shared_ptr<TileCacheSnapshot const> snapshot = GetSnapshot(dataPath);
            if (!snapshot->mapDirScanned)
                return true;

            auto itr = snapshot->tilesByMap.find(mapId);
            return itr != snapshot->tilesByMap.end() && itr->second.mapTiles.test(TileIndex(gx, gy));
        }

        bool HasVMapTile(std::string_view dataPath, uint32 mapId, uint16 gx, uint16 gy)
        {
            if (gx >= MAX_NUMBER_OF_GRIDS || gy >= MAX_NUMBER_OF_GRIDS)
                return false;

            std::shared_ptr<TileCacheSnapshot const> snapshot = GetSnapshot(dataPath);
            if (!snapshot->vmapDirScanned)
                return true;

            auto itr = snapshot->tilesByMap.find(mapId);
            return itr != snapshot->tilesByMap.end() && itr->second.vmapTiles.test(TileIndex(gx, gy));
        }

        bool HasMMapTile(std::string_view dataPath, uint32 mapId, uint16 gx, uint16 gy)
        {
            if (gx >= MAX_NUMBER_OF_GRIDS || gy >= MAX_NUMBER_OF_GRIDS)
                return false;

            std::shared_ptr<TileCacheSnapshot const> snapshot = GetSnapshot(dataPath);
            if (!snapshot->mmapDirScanned)
                return true;

            auto itr = snapshot->tilesByMap.find(mapId);
            return itr != snapshot->tilesByMap.end() && itr->second.mmapTiles.test(TileIndex(gx, gy));
        }

        void Reset()
        {
            std::unique_lock<std::shared_mutex> lock(_lock);
            _snapshotsByPath.clear();
        }

    private:
        static std::shared_ptr<TileCacheSnapshot> BuildSnapshot(std::string const& dataPath)
        {
            std::shared_ptr<TileCacheSnapshot> snapshot = std::make_shared<TileCacheSnapshot>();

            std::filesystem::path base(dataPath);
            std::error_code baseEc;
            if (!std::filesystem::is_directory(base, baseEc) || baseEc)
                return snapshot;

            auto scanDir = [](std::filesystem::path const& dir, auto&& parseAndStore) -> bool
            {
                std::error_code ec;
                bool const exists = std::filesystem::exists(dir, ec);
                if (ec)
                    return false;

                // Optional subdirectory genuinely absent inside a valid DataDir -> 0 tiles
                if (!exists)
                    return true;

                if (!std::filesystem::is_directory(dir, ec) || ec)
                    return false;

                std::filesystem::directory_iterator it(dir, ec);
                if (ec)
                    return false;

                for (; it != std::filesystem::directory_iterator(); it.increment(ec))
                {
                    if (ec)
                        return false;

                    parseAndStore(it->path().filename().string());
                }

                return !ec;
            };

            snapshot->mapDirScanned = scanDir(base / "maps", [&snapshot](std::string const& fname)
            {
                uint32 mapId = 0;
                uint16 gx = 0;
                uint16 gy = 0;
                if (ParsePackedTileFilename(fname, ".map", mapId, gx, gy))
                {
                    std::size_t const idx = TileIndex(gx, gy);
                    MapTileIndex& index = snapshot->tilesByMap[mapId];
                    index.mapTiles.set(idx);
                    index.anyTiles.set(idx);
                }
            });

            snapshot->vmapDirScanned = scanDir(base / "vmaps", [&snapshot](std::string const& fname)
            {
                uint32 mapId = 0;
                uint16 gx = 0;
                uint16 gy = 0;
                if (ParseVMapTileFilename(fname, mapId, gx, gy))
                {
                    std::size_t const idx = TileIndex(gx, gy);
                    MapTileIndex& index = snapshot->tilesByMap[mapId];
                    index.vmapTiles.set(idx);
                    index.anyTiles.set(idx);
                }
            });

            snapshot->mmapDirScanned = scanDir(base / "mmaps", [&snapshot](std::string const& fname)
            {
                uint32 mapId = 0;
                uint16 gx = 0;
                uint16 gy = 0;
                if (ParsePackedTileFilename(fname, ".mmtile", mapId, gx, gy))
                {
                    std::size_t const idx = TileIndex(gx, gy);
                    MapTileIndex& index = snapshot->tilesByMap[mapId];
                    index.mmapTiles.set(idx);
                    index.anyTiles.set(idx);
                }
            });

            return snapshot;
        }

        std::shared_mutex _lock;
        std::unordered_map<std::string, std::shared_ptr<TileCacheSnapshot const>> _snapshotsByPath;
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
                LogOutdatedMap(Acore::StringFormat("Map file '{}' is outdated or corrupt (v{} is expected).",
                    mapFileName, MapVersionMagic));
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

TerrainMapDataReadResult GridTerrainLoader::CheckMap(uint32 mapid, int gx, int gy)
{
    std::string const mapFileName = Acore::StringFormat("{}maps/{:03}{:02}{:02}.map", sWorld->GetDataPath(), mapid, gx, gy);
    std::ifstream fileStream(mapFileName, std::ios::binary);
    if (fileStream.fail())
    {
        LOG_DEBUG("maps", "Map file '{}': error opening file", mapFileName);
        return TerrainMapDataReadResult::NotFound;
    }

    map_fileheader header;
    if (!fileStream.read(reinterpret_cast<char*>(&header), sizeof(header)))
    {
        LOG_DEBUG("maps", "Map file '{}': unable to read header", mapFileName);
        return TerrainMapDataReadResult::ReadError;
    }

    if (header.mapMagic != MapMagic.asUInt)
    {
        LOG_DEBUG("maps", "Map file '{}': not a map file", mapFileName);
        return TerrainMapDataReadResult::ReadError;
    }

    if (header.versionMagic != MapVersionMagic)
    {
        LogOutdatedMap(Acore::StringFormat("Map file '{}' has the wrong format ({} v{}), {} v{} is expected.",
            mapFileName, std::string_view(reinterpret_cast<char const*>(&header.mapMagic), sizeof(header.mapMagic)),
            header.versionMagic, std::string_view(MapMagic.asChar, sizeof(MapMagic.asChar)), MapVersionMagic));
        return TerrainMapDataReadResult::InvalidMagic;
    }

    return TerrainMapDataReadResult::Success;
}

bool GridTerrainLoader::ExistMap(uint32 mapid, int gx, int gy)
{
    return CheckMap(mapid, gx, gy) == TerrainMapDataReadResult::Success;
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
                LOG_ERROR("maps", "VMap file '{}' has the wrong version ({} is expected). "
                    "Re-extract your VMaps with the tools built from this core.",
                    (sWorld->GetDataPath() + "vmaps/" + name), VMAP::VMAP_MAGIC);
                return false;
            }
        }
    }

    return true;
}

std::vector<std::string> GridTerrainLoader::GetExpectedVersions()
{
    return
    {
        "Expected data versions:",
        Acore::StringFormat("> Maps v{}", MapVersionMagic),
        Acore::StringFormat("> VMaps {}", VMAP::VMAP_MAGIC),
        Acore::StringFormat("> MMaps v{}", MMAP_VERSION)
    };
}
