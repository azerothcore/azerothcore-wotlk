/*
 * This file is part of the AzerothCore Project. See AUTHORS file for Copyright information
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the
 * Free Software Foundation; either version 2 of the License, or (at your
 * option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for
 * more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program. If not, see <http://www.gnu.org/licenses/>.
 */

#ifndef ACORE_DYNAMIC_MMAP_TILE_BUILDER_H
#define ACORE_DYNAMIC_MMAP_TILE_BUILDER_H

#include "Define.h"
#include <memory>
#include <utility>
#include <vector>

class Map;

namespace MMAP
{
    struct AsyncTileResult;

    class DynamicTileBuilder
    {
    public:
        explicit DynamicTileBuilder(Map* map);
        DynamicTileBuilder(DynamicTileBuilder const&) = delete;
        DynamicTileBuilder(DynamicTileBuilder&&) = delete;
        DynamicTileBuilder& operator=(DynamicTileBuilder const&) = delete;
        DynamicTileBuilder& operator=(DynamicTileBuilder&&) = delete;
        ~DynamicTileBuilder();

        void AddTile(uint32 gridX, uint32 gridY);
        void Update();

        static void Shutdown();

    private:
        struct TileCoord
        {
            uint32 GridX{0};
            uint32 GridY{0};

            bool operator==(TileCoord const& other) const = default;
        };

        void QueueTileBuild(uint32 gridX, uint32 gridY);

        Map* _map;
        std::vector<TileCoord> _tilesToRebuild;
        std::vector<std::pair<uint32, std::shared_ptr<AsyncTileResult>>> _pendingSwaps;
    };
}

#endif // ACORE_DYNAMIC_MMAP_TILE_BUILDER_H
