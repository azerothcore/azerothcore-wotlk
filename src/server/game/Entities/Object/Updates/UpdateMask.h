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

#ifndef __UPDATEMASK_H
#define __UPDATEMASK_H

#include "ByteBuffer.h"
#include "Define.h"
#include "Errors.h"
#include <array>
#include <cstring>

class UpdateMask
{
public:
    /// Type representing how client reads update mask
    typedef uint32 ClientUpdateMaskType;

    enum UpdateMaskCount
    {
        CLIENT_UPDATE_MASK_BITS = sizeof(ClientUpdateMaskType) * 8,
    };

    static_assert(CLIENT_UPDATE_MASK_BITS == 32, "UpdateMask bit operations assume 32-bit blocks");

    UpdateMask() = default;

    UpdateMask(UpdateMask const& right) : _fieldCount(right._fieldCount), _blockCount(right._blockCount)
    {
        if (IsHeap())
        {
            _storage.Heap = new ClientUpdateMaskType[_blockCount];
            std::memcpy(_storage.Heap, right._storage.Heap, sizeof(ClientUpdateMaskType) * _blockCount);
        }
        else if (_blockCount)
        {
            std::memcpy(_storage.Inline.data(), right._storage.Inline.data(),
                        sizeof(ClientUpdateMaskType) * _blockCount);
        }
    }

    UpdateMask(UpdateMask&& right) noexcept : _fieldCount(right._fieldCount), _blockCount(right._blockCount)
    {
        if (IsHeap())
        {
            _storage.Heap = right._storage.Heap;
            right._storage.Inline = {};
        }
        else
        {
            _storage.Inline = right._storage.Inline;
            right._storage.Inline = {};
        }

        right._fieldCount = 0;
        right._blockCount = 0;
    }

    ~UpdateMask()
    {
        if (IsHeap())
            delete[] _storage.Heap;
    }

    void SetBit(uint32 index)
    {
        ASSERT_NODEBUGINFO(index < _fieldCount);
        uint32 const block = index >> 5;
        ClientUpdateMaskType const bit = ClientUpdateMaskType(1) << (index & 31);
        if (IsHeap())
            _storage.Heap[block] |= bit;
        else if (block < INLINE_BLOCK_COUNT)
            _storage.Inline[block] |= bit;
    }

    void UnsetBit(uint32 index)
    {
        ASSERT_NODEBUGINFO(index < _fieldCount);
        uint32 const block = index >> 5;
        ClientUpdateMaskType const bit = ClientUpdateMaskType(1) << (index & 31);
        if (IsHeap())
            _storage.Heap[block] &= ~bit;
        else if (block < INLINE_BLOCK_COUNT)
            _storage.Inline[block] &= ~bit;
    }

    [[nodiscard]] bool GetBit(uint32 index) const
    {
        ASSERT_NODEBUGINFO(index < _fieldCount);
        uint32 const block = index >> 5;
        ClientUpdateMaskType const bit = ClientUpdateMaskType(1) << (index & 31);
        if (IsHeap())
            return (_storage.Heap[block] & bit) != 0;

        return block < INLINE_BLOCK_COUNT && (_storage.Inline[block] & bit) != 0;
    }

    void AppendToPacket(ByteBuffer* data) const
    {
        ASSERT(data);
        if (!_blockCount)
            return;

        ClientUpdateMaskType const* blocks = Data();
#if ACORE_ENDIAN == ACORE_BIGENDIAN
        for (uint32 i = 0; i < _blockCount; ++i)
            *data << blocks[i];
#else
        data->append(blocks, _blockCount);
#endif
    }

    [[nodiscard]] uint32 GetBlockCount() const { return _blockCount; }
    [[nodiscard]] uint32 GetCount() const { return _fieldCount; }
    [[nodiscard]] ClientUpdateMaskType const* GetBlocks() const { return Data(); }

    void SetCount(uint32 valuesCount)
    {
        uint32 const newBlockCount = valuesCount ? ((valuesCount - 1) / CLIENT_UPDATE_MASK_BITS) + 1 : 0;
        if (newBlockCount > INLINE_BLOCK_COUNT)
        {
            if (IsHeap() && _blockCount == newBlockCount)
                std::memset(_storage.Heap, 0, sizeof(ClientUpdateMaskType) * newBlockCount);
            else
            {
                auto* newBits = new ClientUpdateMaskType[newBlockCount]();
                if (IsHeap())
                    delete[] _storage.Heap;

                _storage.Heap = newBits;
            }
        }
        else
        {
            if (IsHeap())
                delete[] _storage.Heap;

            _storage.Inline = {};
        }

        _fieldCount = valuesCount;
        _blockCount = newBlockCount;
    }

    void Clear()
    {
        if (_blockCount)
            std::memset(Data(), 0, sizeof(ClientUpdateMaskType) * _blockCount);
    }

    UpdateMask& operator=(UpdateMask const& right)
    {
        if (this == &right)
            return *this;

        uint32 const newBlockCount = right._blockCount;
        if (newBlockCount > INLINE_BLOCK_COUNT)
        {
            if (IsHeap() && _blockCount == newBlockCount)
                std::memcpy(_storage.Heap, right._storage.Heap, sizeof(ClientUpdateMaskType) * newBlockCount);
            else
            {
                auto* newBits = new ClientUpdateMaskType[newBlockCount];
                std::memcpy(newBits, right._storage.Heap, sizeof(ClientUpdateMaskType) * newBlockCount);
                if (IsHeap())
                    delete[] _storage.Heap;

                _storage.Heap = newBits;
            }
        }
        else
        {
            if (IsHeap())
                delete[] _storage.Heap;

            _storage.Inline = {};
            if (newBlockCount)
            {
                std::memcpy(_storage.Inline.data(), right._storage.Inline.data(),
                            sizeof(ClientUpdateMaskType) * newBlockCount);
            }
        }

        _fieldCount = right._fieldCount;
        _blockCount = newBlockCount;
        return *this;
    }

    UpdateMask& operator=(UpdateMask&& right) noexcept
    {
        if (this == &right)
            return *this;

        if (IsHeap())
            delete[] _storage.Heap;

        _fieldCount = right._fieldCount;
        _blockCount = right._blockCount;

        if (IsHeap())
        {
            _storage.Heap = right._storage.Heap;
            right._storage.Inline = {};
        }
        else
        {
            _storage.Inline = right._storage.Inline;
            right._storage.Inline = {};
        }

        right._fieldCount = 0;
        right._blockCount = 0;
        return *this;
    }

    UpdateMask& operator&=(UpdateMask const& right)
    {
        ASSERT(right.GetCount() <= GetCount());
        ClientUpdateMaskType* lhs = Data();
        ClientUpdateMaskType const* rhs = right.Data();
        for (uint32 i = 0; i < right._blockCount; ++i)
            lhs[i] &= rhs[i];

        for (uint32 i = right._blockCount; i < _blockCount; ++i)
            lhs[i] = 0;

        return *this;
    }

    UpdateMask& operator|=(UpdateMask const& right)
    {
        ASSERT(right.GetCount() <= GetCount());
        ClientUpdateMaskType* lhs = Data();
        ClientUpdateMaskType const* rhs = right.Data();
        for (uint32 i = 0; i < right._blockCount; ++i)
            lhs[i] |= rhs[i];

        return *this;
    }

    [[nodiscard]] UpdateMask operator|(UpdateMask const& right) const
    {
        UpdateMask ret(*this);
        ret |= right;
        return ret;
    }

    [[nodiscard]] bool operator==(UpdateMask const& right) const
    {
        if (_fieldCount != right._fieldCount)
            return false;

        if (!_blockCount)
            return true;

        return std::memcmp(Data(), right.Data(), sizeof(ClientUpdateMaskType) * _blockCount) == 0;
    }

    [[nodiscard]] bool operator!=(UpdateMask const& right) const
    {
        return !(*this == right);
    }

private:
    // 6 words (192 bits) covers Object, Item, Container, Unit (148), GameObject, DynamicObject, and Corpse inline.
    static constexpr uint32 INLINE_BLOCK_COUNT = 6;

    [[nodiscard]] bool IsHeap() const { return _blockCount > INLINE_BLOCK_COUNT; }
    [[nodiscard]] ClientUpdateMaskType* Data() { return IsHeap() ? _storage.Heap : _storage.Inline.data(); }
    [[nodiscard]] ClientUpdateMaskType const* Data() const { return IsHeap() ? _storage.Heap : _storage.Inline.data(); }

    uint32 _fieldCount{0};
    uint32 _blockCount{0};
    union Storage
    {
        std::array<ClientUpdateMaskType, INLINE_BLOCK_COUNT> Inline{};
        ClientUpdateMaskType* Heap;
    } _storage{};
};

#endif
