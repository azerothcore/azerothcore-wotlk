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

    // map file name
    std::string const mapFileName = Acore::StringFormat("{}maps/{:03}{:02}{:02}.map", sWorld->GetDataPath(), _map->GetId(), _grid.GetX(), _grid.GetY());

    // loading data
    LOG_DEBUG("maps", "Loading map {}", mapFileName);
    std::unique_ptr<GridTerrainData> terrainData = std::make_unique<GridTerrainData>();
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

    sScriptMgr->OnLoadGridMap(_map, _grid.GetTerrainData(), _grid.GetX(), _grid.GetY());
}

void GridTerrainLoader::LoadVMap()
{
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
