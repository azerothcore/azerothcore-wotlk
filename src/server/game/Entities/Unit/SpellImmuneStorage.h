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

#ifndef ACORE_SPELL_IMMUNE_STORAGE_H
#define ACORE_SPELL_IMMUNE_STORAGE_H

#include "Define.h"
#include "Errors.h"
#include "SharedDefines.h"
#include <algorithm>
#include <cstddef>
#include <functional>
#include <iterator>
#include <limits>
#include <memory>
#include <utility>

// Compact lazy storage for Unit spell immunities across all MAX_SPELL_IMMUNITY slots.
// Empty units occupy 16 B inline with zero heap allocations and answer slot emptiness
// checks with a single bit test on _mask. Non-empty units store entries contiguously in
// a single flat heap buffer so immune creatures/players avoid 8 separate hash tables.
class SpellImmuneStorage
{
public:
    static_assert(MAX_SPELL_IMMUNITY <= 8, "SpellImmuneStorage::_mask requires MAX_SPELL_IMMUNITY <= 8");

    using value_type = std::pair<uint32, uint32>;

    struct Entry
    {
        value_type Value;
        uint8 Op;
    };

    class ConstIterator
    {
    public:
        using iterator_category = std::forward_iterator_tag;
        using value_type = SpellImmuneStorage::value_type;
        using difference_type = std::ptrdiff_t;
        using pointer = value_type const*;
        using reference = value_type const&;

        ConstIterator() = default;

        ConstIterator(Entry const* ptr, Entry const* end, uint8 op) : _ptr(ptr), _end(end), _op(op)
        {
            AdvanceToMatch();
        }

        reference operator*() const { return _ptr->Value; }
        pointer operator->() const { return &_ptr->Value; }

        ConstIterator& operator++()
        {
            ++_ptr;
            AdvanceToMatch();
            return *this;
        }

        ConstIterator operator++(int)
        {
            ConstIterator tmp = *this;
            ++(*this);
            return tmp;
        }

        [[nodiscard]] bool operator==(ConstIterator const& other) const { return _ptr == other._ptr; }
        [[nodiscard]] bool operator!=(ConstIterator const& other) const { return _ptr != other._ptr; }

    private:
        friend class SpellImmuneStorage;

        void AdvanceToMatch()
        {
            while (_ptr != _end && _ptr->Op != _op)
                ++_ptr;
        }

        Entry const* _ptr{nullptr};
        Entry const* _end{nullptr};
        uint8 _op{0};
    };

    class SlotView
    {
    public:
        using const_iterator = ConstIterator;
        using iterator = ConstIterator;
        using value_type = SpellImmuneStorage::value_type;

        SlotView(SpellImmuneStorage const* storage, uint32 op) : _storage(storage), _op(op) { }

        [[nodiscard]] bool empty() const { return !_storage->HasAny(_op); }
        [[nodiscard]] std::size_t size() const { return _storage->CountSlot(_op); }
        [[nodiscard]] std::size_t count(uint32 type) const { return _storage->Count(_op, type); }
        [[nodiscard]] bool contains(uint32 type) const { return _storage->Has(_op, type); }

        [[nodiscard]] const_iterator begin() const { return _storage->BeginSlot(_op); }
        [[nodiscard]] const_iterator end() const { return _storage->EndSlot(_op); }
        [[nodiscard]] const_iterator cbegin() const { return begin(); }
        [[nodiscard]] const_iterator cend() const { return end(); }

    private:
        SpellImmuneStorage const* _storage;
        uint32 _op;
    };

    class SlotRef
    {
    public:
        using const_iterator = ConstIterator;
        using iterator = ConstIterator;
        using value_type = SpellImmuneStorage::value_type;

        SlotRef(SpellImmuneStorage* storage, uint32 op) : _storage(storage), _op(op) { }

        operator SlotView() const { return SlotView(_storage, _op); }

        [[nodiscard]] bool empty() const { return !_storage->HasAny(_op); }
        [[nodiscard]] std::size_t size() const { return _storage->CountSlot(_op); }
        [[nodiscard]] std::size_t count(uint32 type) const { return _storage->Count(_op, type); }
        [[nodiscard]] bool contains(uint32 type) const { return _storage->Has(_op, type); }

        [[nodiscard]] const_iterator begin() const { return _storage->BeginSlot(_op); }
        [[nodiscard]] const_iterator end() const { return _storage->EndSlot(_op); }
        [[nodiscard]] const_iterator cbegin() const { return begin(); }
        [[nodiscard]] const_iterator cend() const { return end(); }

        void clear() { _storage->Clear(_op); }
        void emplace(uint32 type, uint32 spellId) { _storage->Insert(_op, type, spellId); }
        void insert(value_type const& val) { _storage->Insert(_op, val.first, val.second); }
        const_iterator erase(const_iterator it) { return _storage->Erase(_op, it); }

    private:
        SpellImmuneStorage* _storage;
        uint32 _op;
    };

    SpellImmuneStorage() = default;
    ~SpellImmuneStorage() = default;

    SpellImmuneStorage(SpellImmuneStorage const&) = delete;
    SpellImmuneStorage& operator=(SpellImmuneStorage const&) = delete;
    SpellImmuneStorage(SpellImmuneStorage&&) = delete;
    SpellImmuneStorage& operator=(SpellImmuneStorage&&) = delete;

    [[nodiscard]] SlotView operator[](uint32 op) const { return SlotView(this, op); }
    [[nodiscard]] SlotRef operator[](uint32 op) { return SlotRef(this, op); }

    [[nodiscard]] bool HasAny(uint32 op) const { return op < MAX_SPELL_IMMUNITY && (_mask & (uint8(1u) << op)) != 0; }
    [[nodiscard]] bool IsEmpty(uint32 op) const { return !HasAny(op); }
    [[nodiscard]] bool IsAllocated() const { return _data != nullptr; }
    [[nodiscard]] bool Empty() const { return _size == 0; }
    [[nodiscard]] uint16 TotalSize() const { return _size; }

    [[nodiscard]] bool Has(uint32 op, uint32 type) const
    {
        if (!HasAny(op))
            return false;

        uint8 const opByte = static_cast<uint8>(op);
        for (uint16 i = 0; i < _size; ++i)
            if (_data[i].Op == opByte && _data[i].Value.first == type)
                return true;

        return false;
    }

    [[nodiscard]] std::size_t Count(uint32 op, uint32 type) const
    {
        if (!HasAny(op))
            return 0;

        std::size_t result = 0;
        uint8 const opByte = static_cast<uint8>(op);
        for (uint16 i = 0; i < _size; ++i)
            if (_data[i].Op == opByte && _data[i].Value.first == type)
                ++result;

        return result;
    }

    [[nodiscard]] std::size_t CountSlot(uint32 op) const
    {
        if (!HasAny(op))
            return 0;

        std::size_t result = 0;
        uint8 const opByte = static_cast<uint8>(op);
        for (uint16 i = 0; i < _size; ++i)
            if (_data[i].Op == opByte)
                ++result;

        return result;
    }

    void Apply(uint32 op, uint32 type, uint32 spellId)
    {
        if (op >= MAX_SPELL_IMMUNITY)
            return;

        // Immunities with spellId 0 are applied by scripts and are meant to exist only once per type.
        if (!spellId && HasAny(op))
        {
            uint8 const opByte = static_cast<uint8>(op);
            for (uint16 i = 0; i < _size; ++i)
                if (_data[i].Op == opByte && _data[i].Value.first == type && _data[i].Value.second == 0)
                    return;
        }

        Insert(op, type, spellId);
    }

    void Insert(uint32 op, uint32 type, uint32 spellId)
    {
        if (op >= MAX_SPELL_IMMUNITY)
            return;

        ASSERT(_size < std::numeric_limits<uint16>::max());

        if (_size == _capacity)
            Grow();

        _data[_size++] = Entry{ { type, spellId }, static_cast<uint8>(op) };
        _mask |= static_cast<uint8>(1u << op);
    }

    void Remove(uint32 op, uint32 type, uint32 spellId)
    {
        if (!HasAny(op))
            return;

        uint8 const opByte = static_cast<uint8>(op);
        for (uint16 i = 0; i < _size; ++i)
        {
            if (_data[i].Op == opByte && _data[i].Value.first == type && _data[i].Value.second == spellId)
            {
                EraseAt(i, opByte);
                return;
            }
        }
    }

    void Clear(uint32 op)
    {
        if (!HasAny(op))
            return;

        uint8 const opByte = static_cast<uint8>(op);
        uint16 writeIdx = 0;
        for (uint16 readIdx = 0; readIdx < _size; ++readIdx)
        {
            if (_data[readIdx].Op != opByte)
            {
                if (writeIdx != readIdx)
                    _data[writeIdx] = _data[readIdx];

                ++writeIdx;
            }
        }

        _size = writeIdx;
        _mask &= static_cast<uint8>(~(1u << op));

        if (_size == 0)
        {
            _data.reset();
            _capacity = 0;
        }
    }

    void ClearAll()
    {
        _data.reset();
        _size = 0;
        _capacity = 0;
        _mask = 0;
    }

    ConstIterator Erase(uint32 op, ConstIterator it)
    {
        Entry const* base = _data.get();
        std::less<Entry const*> lessPtr;
        if (!HasAny(op) || !base || !it._ptr || lessPtr(it._ptr, base) || !lessPtr(it._ptr, base + _size))
            return EndSlot(op);

        uint16 const index = static_cast<uint16>(it._ptr - base);
        uint8 const opByte = static_cast<uint8>(op);
        if (_data[index].Op != opByte)
            return EndSlot(op);

        EraseAt(index, opByte);

        if (!HasAny(op))
            return EndSlot(op);

        Entry const* updatedBase = _data.get();
        return ConstIterator(updatedBase + index, updatedBase + _size, opByte);
    }

private:
    [[nodiscard]] ConstIterator BeginSlot(uint32 op) const
    {
        if (!HasAny(op))
            return ConstIterator();

        Entry const* base = _data.get();
        return ConstIterator(base, base + _size, static_cast<uint8>(op));
    }

    [[nodiscard]] ConstIterator EndSlot(uint32 op) const
    {
        if (!HasAny(op))
            return ConstIterator();

        Entry const* base = _data.get();
        Entry const* end = base + _size;
        return ConstIterator(end, end, static_cast<uint8>(op));
    }

    void Grow()
    {
        uint16 const newCap = _capacity == 0
            ? 4
            : static_cast<uint16>(std::min<uint32>(uint32(_capacity) * 2, std::numeric_limits<uint16>::max()));
        auto newData = std::make_unique<Entry[]>(newCap);
        if (_size > 0)
            std::copy_n(_data.get(), _size, newData.get());

        _data = std::move(newData);
        _capacity = newCap;
    }

    void EraseAt(uint16 index, uint8 opByte)
    {
        --_size;
        for (uint16 j = index; j < _size; ++j)
            _data[j] = _data[j + 1];

        if (_size == 0)
        {
            _data.reset();
            _capacity = 0;
            _mask = 0;
            return;
        }

        for (uint16 j = 0; j < _size; ++j)
            if (_data[j].Op == opByte)
                return;

        _mask &= static_cast<uint8>(~(1u << opByte));
    }

    std::unique_ptr<Entry[]> _data;
    uint16 _size{0};
    uint16 _capacity{0};
    uint8 _mask{0};
};

#endif // ACORE_SPELL_IMMUNE_STORAGE_H
