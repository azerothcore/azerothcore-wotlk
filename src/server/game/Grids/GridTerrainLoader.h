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

#ifndef ACORE_GRID_TERRAIN_LOADER_H
#define ACORE_GRID_TERRAIN_LOADER_H

#include "GridDefines.h"
#include <string>
#include <vector>

class Map;
enum class TerrainMapDataReadResult;

class GridTerrainLoader
{
public:
    GridTerrainLoader(MapGridType& grid, Map* map)
        : _grid(grid), _map(map) { }

    void LoadTerrain();

    // Checks the header of a .map file: Success, NotFound, ReadError (also if it is not a map file) or InvalidMagic
    // (a map file of another version)
    static TerrainMapDataReadResult CheckMap(uint32 mapid, int gx, int gy);
    static bool ExistMap(uint32 mapid, int gx, int gy);
    static bool ExistVMap(uint32 mapid, int gx, int gy);
    // Maps, VMaps and MMaps versions this core can load, printed at startup and by .server debug
    static std::vector<std::string> GetExpectedVersions();

private:
    void LoadMap();
    void LoadVMap();
    void LoadMMap();

    MapGridType& _grid;
    Map* _map;
};

#endif
