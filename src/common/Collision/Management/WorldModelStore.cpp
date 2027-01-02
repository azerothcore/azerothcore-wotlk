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

#include "WorldModelStore.h"
#include "Log.h"
#include <mutex>

std::shared_ptr<VMAP::WorldModel> WorldModelStore::AcquireModelInstance(std::string const& basepath, std::string const& filename, uint32 flags/* Only used when creating the model */)
{
    {
        std::shared_lock<std::shared_mutex> lock(_lock);
        if (auto itr = _loadedModels.find(filename); itr != _loadedModels.end())
            return itr->second;
    }

    // Load outside the lock so concurrent map preload threads can read distinct .vmo files in parallel
    std::shared_ptr<VMAP::WorldModel> worldmodel = std::make_shared<VMAP::WorldModel>();
    LOG_DEBUG("maps", "WorldModelStore: loading file '{}{}'", basepath, filename);
    if (!worldmodel->readFile(basepath + filename + ".vmo"))
    {
        LOG_ERROR("maps", "WorldModelStore: could not load '{}{}.vmo'", basepath, filename);
        return nullptr;
    }

    worldmodel->Flags = flags;

    std::unique_lock<std::shared_mutex> lock(_lock);
    auto [itr, inserted] = _loadedModels.try_emplace(filename, std::move(worldmodel));
    return itr->second;
}
