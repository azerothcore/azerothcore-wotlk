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

#ifndef ACORE_WAYPOINTMANAGER_H
#define ACORE_WAYPOINTMANAGER_H

#include "WaypointDefines.h"
#include <memory>
#include <unordered_map>

class WaypointMgr
{
public:
    static WaypointMgr* instance();

    // Attempts to reload a single path from database
    void ReloadPath(uint32 id);

    // Loads all paths from database, replacing the loaded ones. If the query returns nothing, keeps them and returns false
    bool Load();

    // Loads additional path data for waypoints from database, for all paths or only for the given id.
    // Adds to what the paths already have, so it should only be called right after loading them
    void LoadWaypointAddons(uint32 id = 0);

    // Returns the path from a given id. A reload frees it: use GetSharedPath to keep it for later
    WaypointPath const* GetPath(uint32 id) const
    {
        auto itr = _waypointStore.find(id);
        if (itr != _waypointStore.end())
            return itr->second.get();

        return nullptr;
    }

    // Returns the path from a given id, which stays valid and unchanged after a reload
    std::shared_ptr<WaypointPath const> GetSharedPath(uint32 id) const
    {
        auto itr = _waypointStore.find(id);
        if (itr != _waypointStore.end())
            return itr->second;

        return nullptr;
    }

private:
    WaypointMgr() { }

    std::unordered_map<uint32, std::shared_ptr<WaypointPath>> _waypointStore;
};

#define sWaypointMgr WaypointMgr::instance()

#endif
