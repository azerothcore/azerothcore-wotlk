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

#ifndef ACORE_MOD_AURA_STORAGE_H
#define ACORE_MOD_AURA_STORAGE_H

#include "SpellAuraDefines.h"
#include <bitset>
#include <cstddef>
#include <map>
#include <memory>
#include <vector>

class AuraEffect;

// Sparse storage for Unit's applied aura effects indexed by AuraType.
// Uses a node-based map so AuraEffectList references stay valid if other AuraType
// keys are inserted during iteration. Emptied lists stay alive until PruneEmpty()
// (invoked from Unit::_DeleteRemovedAuras()) so callers removing the last effect
// of a type while iterating its list do not hit a dangling reference.
class ModAuraStorage
{
public:
    using AuraEffectList = std::vector<AuraEffect*>;

    ModAuraStorage() = default;
    ~ModAuraStorage() = default;

    ModAuraStorage(ModAuraStorage const&) = delete;
    ModAuraStorage& operator=(ModAuraStorage const&) = delete;
    ModAuraStorage(ModAuraStorage&&) = delete;
    ModAuraStorage& operator=(ModAuraStorage&&) = delete;

    [[nodiscard]] bool Has(AuraType type) const
    {
        if (static_cast<std::size_t>(type) >= TOTAL_AURAS)
            return false;

        return _mask[static_cast<std::size_t>(type)];
    }

    [[nodiscard]] AuraEffectList const& Get(AuraType type) const
    {
        if (!Has(type))
            return _emptyList;

        return GetNonEmpty(type);
    }

    void Add(AuraType type, AuraEffect* aurEff);
    void Remove(AuraType type, AuraEffect* aurEff);
    void PruneEmpty()
    {
        if (_mask[EmptySlotBit])
            PruneEmptySlow();
    }

    [[nodiscard]] bool IsAllocated() const { return _map != nullptr; }

private:
    static constexpr std::size_t EmptySlotBit = TOTAL_AURAS;

    [[nodiscard]] AuraEffectList const& GetNonEmpty(AuraType type) const;
    void PruneEmptySlow();

    using MapType = std::map<AuraType, AuraEffectList>;

    static AuraEffectList const _emptyList;

    std::bitset<TOTAL_AURAS + 1> _mask;
    std::unique_ptr<MapType> _map;
};

#endif
