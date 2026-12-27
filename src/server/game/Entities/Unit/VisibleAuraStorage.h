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

#ifndef ACORE_VISIBLE_AURA_STORAGE_H
#define ACORE_VISIBLE_AURA_STORAGE_H

#include "Define.h"
#include "SpellAuraDefines.h"
#include <array>
#include <bit>
#include <cstddef>
#include <iterator>
#include <memory>
#include <utility>

class AuraApplication;

// Compact bitmask-indexed storage for Unit's visible aura slots [0, MAX_AURAS).
// Keeps the common slots 0..63 in inline 64-bit occupancy and dirty bitmasks with a lazily
// allocated, power-of-two growing slot pointer array (0 heap allocations for units with no
// visible auras) and an on-demand overflow mask block for slots 64..MAX_AURAS-1.
// Provides a std::map<uint8, AuraApplication*>-compatible read/iteration interface in strictly
// ascending slot order so existing core and module callers continue working unchanged.
class VisibleAuraStorage
{
public:
    using key_type = uint8;
    using mapped_type = AuraApplication*;
    using value_type = std::pair<uint8, AuraApplication*>;
    using size_type = std::size_t;

    class const_iterator
    {
    public:
        using iterator_category = std::input_iterator_tag;
        using value_type = std::pair<uint8, AuraApplication*>;
        using difference_type = std::ptrdiff_t;
        using pointer = value_type const*;
        using reference = value_type const&;

        const_iterator() = default;

        [[nodiscard]] reference operator*() const { return _current; }
        [[nodiscard]] pointer operator->() const { return &_current; }

        const_iterator& operator++()
        {
            Advance();
            return *this;
        }

        const_iterator operator++(int)
        {
            const_iterator copy(*this);
            Advance();
            return copy;
        }

        [[nodiscard]] bool operator==(const_iterator const& other) const
        {
            return _wordIndex == other._wordIndex && _wordMask == other._wordMask &&
                   (_wordMask == 0 || _owner == other._owner);
        }

        [[nodiscard]] bool operator!=(const_iterator const& other) const { return !(*this == other); }

    private:
        friend class VisibleAuraStorage;

        static constexpr uint8 EndWordIndex = 4;

        const_iterator(VisibleAuraStorage const* owner, uint8 wordIndex, uint64 wordMask)
            : _owner(owner), _wordMask(wordMask), _wordIndex(wordIndex)
        {
            if (_wordMask != 0)
            {
                uint8 const slot = static_cast<uint8>(_wordIndex * 64u + std::countr_zero(_wordMask));
                _current = { slot, _owner->_slots[slot] };
            }
            else
                _wordIndex = EndWordIndex;
        }

        void Advance()
        {
            if (_wordIndex >= EndWordIndex)
                return;

            _wordMask &= (_wordMask - 1u);
            while (_wordMask == 0)
            {
                ++_wordIndex;
                if (_wordIndex >= EndWordIndex || !_owner->_high)
                {
                    _owner = nullptr;
                    _wordIndex = EndWordIndex;
                    return;
                }

                _wordMask = _owner->_high->Occupied[_wordIndex - 1u];
            }

            uint8 const slot = static_cast<uint8>(_wordIndex * 64u + std::countr_zero(_wordMask));
            _current = { slot, _owner->_slots[slot] };
        }

        VisibleAuraStorage const* _owner = nullptr;
        uint64 _wordMask = 0;
        std::pair<uint8, AuraApplication*> _current{ 0, nullptr };
        uint8 _wordIndex = EndWordIndex;
    };

    using iterator = const_iterator;

    VisibleAuraStorage() = default;
    ~VisibleAuraStorage() = default;

    VisibleAuraStorage(VisibleAuraStorage const&) = delete;
    VisibleAuraStorage& operator=(VisibleAuraStorage const&) = delete;
    VisibleAuraStorage(VisibleAuraStorage&&) = delete;
    VisibleAuraStorage& operator=(VisibleAuraStorage&&) = delete;

    [[nodiscard]] bool empty() const { return (_occupiedLow | _highCount) == 0; }
    [[nodiscard]] size_type size() const { return static_cast<size_type>(std::popcount(_occupiedLow)) + _highCount; }

    [[nodiscard]] const_iterator begin() const
    {
        if (_occupiedLow != 0)
            return const_iterator(this, 0, _occupiedLow);

        if (_highCount == 0)
            return end();

        return BeginHigh();
    }

    [[nodiscard]] const_iterator end() const { return const_iterator(); }
    [[nodiscard]] const_iterator cbegin() const { return begin(); }
    [[nodiscard]] const_iterator cend() const { return end(); }

    [[nodiscard]] const_iterator find(uint8 slot) const
    {
        if (slot < 64u)
        {
            uint64 const bit = uint64(1) << slot;
            if ((_occupiedLow & bit) == 0)
                return end();

            return const_iterator(this, 0, _occupiedLow & (~uint64(0) << slot));
        }

        return FindHigh(slot);
    }

    [[nodiscard]] size_type count(uint8 slot) const { return Get(slot) ? 1u : 0u; }
    [[nodiscard]] bool contains(uint8 slot) const { return Get(slot) != nullptr; }

    [[nodiscard]] AuraApplication* Get(uint8 slot) const
    {
        if (slot < 64u)
            return (_occupiedLow & (uint64(1) << slot)) ? _slots[slot] : nullptr;

        if (slot >= MAX_AURAS || !_high)
            return nullptr;

        uint8 const word = static_cast<uint8>((slot - 64u) >> 6u);
        uint64 const bit = uint64(1) << ((slot - 64u) & 63u);
        return (_high->Occupied[word] & bit) ? _slots[slot] : nullptr;
    }

    void Set(uint8 slot, AuraApplication* aur, bool isDirty)
    {
        if (slot >= MAX_AURAS)
            return;

        if (!aur)
        {
            Remove(slot);
            return;
        }

        if (slot >= _capacity)
            Grow(static_cast<uint8>(slot + 1u));

        _slots[slot] = aur;

        if (slot < 64u)
        {
            uint64 const bit = uint64(1) << slot;
            _occupiedLow |= bit;
            if (isDirty)
                _dirtyLow |= bit;
            else
                _dirtyLow &= ~bit;

            return;
        }

        SetHigh(slot, isDirty);
    }

    void Remove(uint8 slot)
    {
        if (slot < 64u)
        {
            uint64 const bit = uint64(1) << slot;
            if ((_occupiedLow & bit) == 0)
                return;

            _occupiedLow &= ~bit;
            _dirtyLow &= ~bit;
            _slots[slot] = nullptr;
            return;
        }

        if (slot < MAX_AURAS && _high)
            RemoveHigh(slot);
    }

    [[nodiscard]] uint8 FindFreeSlot() const
    {
        if (_occupiedLow != ~uint64(0))
            return static_cast<uint8>(std::countr_one(_occupiedLow));

        return FindFreeHighSlot();
    }

    [[nodiscard]] bool HasDirty() const { return (_dirtyLow | _highDirty) != 0; }

    [[nodiscard]] bool IsDirty(uint8 slot) const
    {
        if (slot < 64u)
            return (_dirtyLow & (uint64(1) << slot)) != 0;

        if (slot >= MAX_AURAS || !_high)
            return false;

        uint8 const word = static_cast<uint8>((slot - 64u) >> 6u);
        uint64 const bit = uint64(1) << ((slot - 64u) & 63u);
        return (_high->Dirty[word] & bit) != 0;
    }

    void MarkDirty(uint8 slot)
    {
        if (slot < 64u)
        {
            uint64 const bit = uint64(1) << slot;
            if (_occupiedLow & bit)
                _dirtyLow |= bit;

            return;
        }

        if (slot < MAX_AURAS && _high)
            MarkDirtyHigh(slot);
    }

    void ClearDirty(uint8 slot)
    {
        if (slot < 64u)
        {
            _dirtyLow &= ~(uint64(1) << slot);
            return;
        }

        if (slot < MAX_AURAS && _high)
            ClearDirtyHigh(slot);
    }

    // Snapshots and clears all pending dirty bits, then invokes fn(uint8 slot) in strictly
    // ascending slot order [0, MAX_AURAS). Re-entrancy safe: any slot marked dirty inside fn
    // remains pending for the next ConsumeDirty call.
    template <typename Fn>
    void ConsumeDirty(Fn&& fn)
    {
        uint64 low = _dirtyLow;
        _dirtyLow = 0;

        bool const hadHigh = (_highDirty != 0);
        std::array<uint64, 3> high{};
        if (hadHigh)
        {
            high = _high->Dirty;
            _high->Dirty = {};
            _highDirty = 0;
        }

        while (low != 0)
        {
            uint8 const slot = static_cast<uint8>(std::countr_zero(low));
            low &= (low - 1u);
            fn(slot);
        }

        if (hadHigh)
        {
            for (uint8 word = 0; word < 3u; ++word)
            {
                uint64 mask = high[word];
                while (mask != 0)
                {
                    uint8 const slot = static_cast<uint8>(64u + word * 64u + std::countr_zero(mask));
                    mask &= (mask - 1u);
                    fn(slot);
                }
            }
        }
    }

    [[nodiscard]] bool IsAllocated() const { return _slots != nullptr; }
    [[nodiscard]] uint8 Capacity() const { return _capacity; }

private:
    static_assert(MAX_AURAS <= 255u, "VisibleAuraStorage supports up to 255 slots (0..254)");

    struct HighMasks
    {
        std::array<uint64, 3> Occupied{}; // slots 64..127, 128..191, 192..254
        std::array<uint64, 3> Dirty{};
    };

    void Grow(uint8 minCapacity);
    void SetHigh(uint8 slot, bool isDirty);
    void RemoveHigh(uint8 slot);
    void MarkDirtyHigh(uint8 slot);
    void ClearDirtyHigh(uint8 slot);
    void RefreshHighDirty();
    [[nodiscard]] uint8 FindFreeHighSlot() const;
    [[nodiscard]] const_iterator BeginHigh() const;
    [[nodiscard]] const_iterator FindHigh(uint8 slot) const;

    // Hot dirty state placed first so HasDirty() sits in the same cache line as adjacent
    // Unit::_UpdateSpells fields.
    uint64 _dirtyLow = 0;
    uint8 _highDirty = 0;
    uint8 _highCount = 0;
    uint8 _capacity = 0;
    uint64 _occupiedLow = 0;
    std::unique_ptr<AuraApplication*[]> _slots;
    std::unique_ptr<HighMasks> _high;
};

#endif
