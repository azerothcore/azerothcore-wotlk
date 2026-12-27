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

#include "VisibleAuraStorage.h"
#include <algorithm>
#include <bit>
#include <memory>
#include <utility>

namespace
{
constexpr uint64 HighWord2FullMask = (uint64(1) << (MAX_AURAS - 192u)) - 1u;
}

void VisibleAuraStorage::Grow(uint8 minCapacity)
{
    uint16 newCapacity = _capacity ? static_cast<uint16>(_capacity) : 4u;
    while (newCapacity < minCapacity)
        newCapacity *= 2u;

    if (newCapacity > MAX_AURAS)
        newCapacity = MAX_AURAS;

    auto newSlots = std::make_unique<AuraApplication*[]>(newCapacity);
    if (_slots && _capacity > 0)
        std::copy_n(_slots.get(), _capacity, newSlots.get());

    _slots = std::move(newSlots);
    _capacity = static_cast<uint8>(newCapacity);
}

void VisibleAuraStorage::SetHigh(uint8 slot, bool isDirty)
{
    if (!_high)
        _high = std::make_unique<HighMasks>();

    uint8 const word = static_cast<uint8>((slot - 64u) >> 6u);
    uint64 const bit = uint64(1) << ((slot - 64u) & 63u);

    if ((_high->Occupied[word] & bit) == 0)
    {
        _high->Occupied[word] |= bit;
        ++_highCount;
    }

    if (isDirty)
    {
        _high->Dirty[word] |= bit;
        _highDirty = 1;
    }
    else
    {
        _high->Dirty[word] &= ~bit;
        RefreshHighDirty();
    }
}

void VisibleAuraStorage::RemoveHigh(uint8 slot)
{
    uint8 const word = static_cast<uint8>((slot - 64u) >> 6u);
    uint64 const bit = uint64(1) << ((slot - 64u) & 63u);

    if ((_high->Occupied[word] & bit) == 0)
        return;

    _high->Occupied[word] &= ~bit;
    --_highCount;
    _high->Dirty[word] &= ~bit;
    RefreshHighDirty();
    _slots[slot] = nullptr;
}

void VisibleAuraStorage::MarkDirtyHigh(uint8 slot)
{
    uint8 const word = static_cast<uint8>((slot - 64u) >> 6u);
    uint64 const bit = uint64(1) << ((slot - 64u) & 63u);

    if (_high->Occupied[word] & bit)
    {
        _high->Dirty[word] |= bit;
        _highDirty = 1;
    }
}

void VisibleAuraStorage::ClearDirtyHigh(uint8 slot)
{
    uint8 const word = static_cast<uint8>((slot - 64u) >> 6u);
    uint64 const bit = uint64(1) << ((slot - 64u) & 63u);

    _high->Dirty[word] &= ~bit;
    RefreshHighDirty();
}

void VisibleAuraStorage::RefreshHighDirty()
{
    _highDirty = ((_high->Dirty[0] | _high->Dirty[1] | _high->Dirty[2]) != 0) ? 1 : 0;
}

uint8 VisibleAuraStorage::FindFreeHighSlot() const
{
    if (!_high)
        return 64u;

    for (uint8 word = 0; word < 2u; ++word)
    {
        if (_high->Occupied[word] != ~uint64(0))
            return static_cast<uint8>(64u + word * 64u + std::countr_one(_high->Occupied[word]));
    }

    if (_high->Occupied[2] != HighWord2FullMask)
        return static_cast<uint8>(192u + std::countr_one(_high->Occupied[2]));

    return MAX_AURAS;
}

VisibleAuraStorage::const_iterator VisibleAuraStorage::BeginHigh() const
{
    if (!_high)
        return end();

    for (uint8 word = 0; word < 3u; ++word)
    {
        if (_high->Occupied[word] != 0)
            return const_iterator(this, static_cast<uint8>(word + 1u), _high->Occupied[word]);
    }

    return end();
}

VisibleAuraStorage::const_iterator VisibleAuraStorage::FindHigh(uint8 slot) const
{
    if (slot >= MAX_AURAS || !_high)
        return end();

    uint8 const word = static_cast<uint8>((slot - 64u) >> 6u);
    uint8 const bitIndex = static_cast<uint8>((slot - 64u) & 63u);
    uint64 const bit = uint64(1) << bitIndex;

    if ((_high->Occupied[word] & bit) == 0)
        return end();

    return const_iterator(this, static_cast<uint8>(word + 1u), _high->Occupied[word] & (~uint64(0) << bitIndex));
}
