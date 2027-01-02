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

#include "MMapMgr.h"
#include "Config.h"
#include "DetourAlloc.h"
#include "DetourNavMesh.h"
#include "Errors.h"
#include "Log.h"
#include "MapDefines.h"
#include "StringFormat.h"
#include <cstdio>
#include <cstring>
#include <string>

namespace MMAP
{
    namespace
    {
        std::string NormalizeDataDir(std::string_view dataPath)
        {
            std::string dir = dataPath.empty()
                ? sConfigMgr->GetOption<std::string>("DataDir", ".")
                : std::string(dataPath);

            while (dir.size() > 1 && (dir.back() == '/' || dir.back() == '\\'))
                dir.pop_back();

            return dir;
        }

        bool ReadValidatedTileHeader(FILE* file, uint32 mapId, int32 x, int32 y, MmapTileHeader& outHeader)
        {
            MmapTileHeader fileHeader;
            if (fread(&fileHeader, sizeof(MmapTileHeader), 1, file) != 1 || fileHeader.mmapMagic != MMAP_MAGIC)
            {
                LOG_ERROR("maps", "MMAP:loadMap: Bad header in mmap {:03}{:02}{:02}.mmtile", mapId, x, y);
                return false;
            }

            if (fileHeader.mmapVersion != MMAP_VERSION)
            {
                LOG_ERROR("maps", "MMAP:loadMap: {:03}{:02}{:02}.mmtile was built with generator v{}, expected v{}",
                          mapId, x, y, fileHeader.mmapVersion, MMAP_VERSION);
                return false;
            }

            outHeader = fileHeader;
            return true;
        }
    }

    // ######################## MMapMgr ########################
    bool MMapMgr::HasPerInstanceNavMesh(uint32 mapId)
    {
        switch (mapId)
        {
            case 604: // Gundrak
                return true;
            default:
                return false;
        }
    }

    std::shared_ptr<dtNavMesh> MMapMgr::LoadNavMesh(uint32 mapId, std::string_view dataPath)
    {
        // load and init dtNavMesh - read parameters from file
        std::string fileName = Acore::StringFormat(MAP_FILE_NAME_FORMAT, NormalizeDataDir(dataPath), mapId);

        FILE* file = fopen(fileName.c_str(), "rb");
        if (!file)
        {
            LOG_DEBUG("maps", "MMAP:loadMapData: Error: Could not open mmap file '{}'", fileName);
            return nullptr;
        }

        dtNavMeshParams params;
        uint32 count = uint32(fread(&params, sizeof(dtNavMeshParams), 1, file));
        fclose(file);
        if (count != 1)
        {
            LOG_DEBUG("maps", "MMAP:loadMapData: Error: Could not read params from file '{}'", fileName);
            return nullptr;
        }

        dtNavMesh* mesh = dtAllocNavMesh();
        ASSERT(mesh);
        if (DT_SUCCESS != mesh->init(&params))
        {
            dtFreeNavMesh(mesh);
            LOG_ERROR("maps", "MMAP:loadMapData: Failed to initialize dtNavMesh for mmap {:03} from file {}", mapId, fileName);
            return nullptr;
        }

        LOG_DEBUG("maps", "MMAP:loadMapData: Loaded {:03}.mmap", mapId);

        std::shared_ptr<dtNavMesh> navMesh = std::shared_ptr<dtNavMesh>(mesh, NavMeshDeleter());
        return navMesh;
    }

    uint32 MMapMgr::packTileID(int32 x, int32 y)
    {
        return uint32(x << 16 | y);
    }

    bool MMapMgr::ReadTileHeader(uint32 mapId, int32 x, int32 y, MmapTileHeader& header, std::string_view dataPath)
    {
        std::string fileName = Acore::StringFormat(TILE_FILE_NAME_FORMAT, NormalizeDataDir(dataPath), mapId, x, y);
        FILE* file = fopen(fileName.c_str(), "rb");
        if (!file)
        {
            LOG_DEBUG("maps", "MMAP:ReadTileHeader: Could not open mmtile file '{}'", fileName);
            return false;
        }

        bool const ok = ReadValidatedTileHeader(file, mapId, x, y, header);
        fclose(file);
        return ok;
    }

    bool MMapMgr::LoadTile(dtNavMesh* navMesh, uint32 mapId, int32 x, int32 y, std::string_view dataPath)
    {
        // load this tile :: mmaps/MMMXXYY.mmtile
        std::string fileName = Acore::StringFormat(TILE_FILE_NAME_FORMAT, NormalizeDataDir(dataPath), mapId, x, y);
        FILE* file = fopen(fileName.c_str(), "rb");
        if (!file)
        {
            LOG_DEBUG("maps", "MMAP:loadMap: Could not open mmtile file '{}'", fileName);
            return false;
        }

        // read header
        MmapTileHeader fileHeader;
        if (!ReadValidatedTileHeader(file, mapId, x, y, fileHeader))
        {
            fclose(file);
            return false;
        }

        unsigned char* data = (unsigned char*)dtAlloc(fileHeader.size, DT_ALLOC_PERM);
        ASSERT(data);

        std::size_t result = fread(data, fileHeader.size, 1, file);
        if (!result)
        {
            LOG_ERROR("maps", "MMAP:loadMap: Bad header or data in mmap {:03}{:02}{:02}.mmtile", mapId, x, y);
            fclose(file);
            return false;
        }

        fclose(file);

        dtTileRef tileRef = 0;

        // memory allocated for data is now managed by detour, and will be deallocated when the tile is removed
        if (dtStatusSucceed(navMesh->addTile(data, fileHeader.size, DT_TILE_FREE_DATA, 0, &tileRef)))
        {
            dtMeshHeader* header = (dtMeshHeader*)data;
            LOG_DEBUG("maps", "MMAP:loadMap: Loaded mmtile {:03}[{:02},{:02}] into {:03}[{:02},{:02}]", mapId, x, y, mapId, header->x, header->y);
            return true;
        }

        LOG_ERROR("maps", "MMAP:loadMap: Could not load {:03}{:02}{:02}.mmtile into navmesh", mapId, x, y);
        dtFree(data);
        return false;
    }

    bool MMapMgr::SwapTile(dtNavMesh* navMesh, unsigned char const* data, int dataSize)
    {
        if (!navMesh || !data || dataSize < static_cast<int>(sizeof(dtMeshHeader)))
            return false;

        dtMeshHeader const* header = reinterpret_cast<dtMeshHeader const*>(data);
        if (header->magic != DT_NAVMESH_MAGIC || header->version != DT_NAVMESH_VERSION)
            return false;

        dtTileRef const oldRef = navMesh->getTileRefAt(header->x, header->y, header->layer);
        if (!oldRef)
            return false;

        unsigned char* copy = static_cast<unsigned char*>(dtAlloc(static_cast<std::size_t>(dataSize), DT_ALLOC_PERM));
        if (!copy)
            return false;

        std::memcpy(copy, data, static_cast<std::size_t>(dataSize));

        if (dtStatusFailed(navMesh->removeTile(oldRef, nullptr, nullptr)))
        {
            dtFree(copy);
            return false;
        }

        // Keep lastRef = 0 so the incremented tile salt stays and old polygon refs become invalid
        if (dtStatusFailed(navMesh->addTile(copy, dataSize, DT_TILE_FREE_DATA, 0, nullptr)))
        {
            dtFree(copy);
            return false;
        }

        return true;
    }

    ManagedNavMeshQuery MMapMgr::CreateNavMeshQuery(dtNavMesh* navMesh)
    {
        // allocate mesh query
        dtNavMeshQuery* query = dtAllocNavMeshQuery();
        ASSERT(query);

        if (dtStatusFailed(query->init(navMesh, 1024)))
        {
            dtFreeNavMeshQuery(query);
            return nullptr;
        }

        ManagedNavMeshQuery navMeshQuery = ManagedNavMeshQuery(query);
        return navMeshQuery;
    }
}
