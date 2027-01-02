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

#ifndef ACORE_MMAP_TILE_BUILDER_H
#define ACORE_MMAP_TILE_BUILDER_H

#include "Define.h"
#include "DetourNavMesh.h"
#include "MapDefines.h"
#include "Recast.h"
#include "TerrainBuilder.h"
#include <memory>

namespace MMAP
{
    struct AC_COMMON_API DetourDataDeleter
    {
        void operator()(unsigned char* data) const noexcept;
    };

    using DetourDataPtr = std::unique_ptr<unsigned char, DetourDataDeleter>;

    struct TileResult
    {
        DetourDataPtr data;
        int size{0};
    };

    class AC_COMMON_API TileBuilder
    {
    public:
        TileBuilder() : _rcContext(false) { }
        TileBuilder(TileBuilder const&) = delete;
        TileBuilder(TileBuilder&&) = delete;
        TileBuilder& operator=(TileBuilder const&) = delete;
        TileBuilder& operator=(TileBuilder&&) = delete;
        ~TileBuilder() = default;

        TileResult BuildMoveMapTile(uint32 mapID,
                                    uint32 tileX,
                                    uint32 tileY,
                                    MeshData& meshData,
                                    float bmin[3],
                                    float bmax[3],
                                    MmapTileRecastConfig const& cfg,
                                    dtNavMeshParams const* navMeshParams,
                                    rcPolyMesh** outPolyMesh = nullptr,
                                    rcPolyMeshDetail** outPolyMeshDetail = nullptr);

        static void GetTileBounds(uint32 tileX, uint32 tileY,
                                  float const* verts, int vertCount,
                                  float* bmin, float* bmax);

        static rcConfig GetRecastConfig(MmapTileRecastConfig const& cfg,
                                        float const bmin[3],
                                        float const bmax[3]);

    private:
        rcContext _rcContext;
    };
}

#endif // ACORE_MMAP_TILE_BUILDER_H
