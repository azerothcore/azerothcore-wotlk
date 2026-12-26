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

#include "ModAuraStorage.h"
#include "Errors.h"
#include <cstddef>
#include <memory>
#include <vector>

ModAuraStorage::AuraEffectList const ModAuraStorage::_emptyList;

ModAuraStorage::AuraEffectList const& ModAuraStorage::GetNonEmpty(AuraType type) const
{
    if (!_map)
        return _emptyList;

    auto const itr = _map->find(type);
    if (itr == _map->end())
        return _emptyList;

    return itr->second;
}

void ModAuraStorage::Add(AuraType type, AuraEffect* aurEff)
{
    ASSERT(static_cast<std::size_t>(type) < TOTAL_AURAS);

    if (!_map)
        _map = std::make_unique<MapType>();

    (*_map)[type].push_back(aurEff);
    _mask.set(static_cast<std::size_t>(type));
}

void ModAuraStorage::Remove(AuraType type, AuraEffect* aurEff)
{
    ASSERT(static_cast<std::size_t>(type) < TOTAL_AURAS);

    if (!_map)
        return;

    auto const itr = _map->find(type);
    if (itr == _map->end())
        return;

    auto& list = itr->second;
    std::erase(list, aurEff);
    if (list.empty())
    {
        _mask.reset(static_cast<std::size_t>(type));
        _mask.set(EmptySlotBit);
    }
}

void ModAuraStorage::PruneEmptySlow()
{
    _mask.reset(EmptySlotBit);

    if (!_map)
        return;

    for (auto itr = _map->begin(); itr != _map->end();)
    {
        if (itr->second.empty())
            itr = _map->erase(itr);
        else
            ++itr;
    }

    if (_map->empty())
        _map.reset();
}
