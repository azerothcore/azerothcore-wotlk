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

#include "ARC4.h"
#include "Errors.h"
#include <utility>

void Acore::Crypto::ARC4::Init(uint8 const* seed, std::size_t len)
{
    ASSERT(seed != nullptr && len > 0);

    for (std::size_t idx = 0; idx < _state.size(); ++idx)
        _state[idx] = static_cast<uint8>(idx);

    _i = 0;
    _j = 0;

    uint8 j = 0;
    for (std::size_t idx = 0; idx < _state.size(); ++idx)
    {
        j = static_cast<uint8>(j + _state[idx] + seed[idx % len]);
        std::swap(_state[idx], _state[j]);
    }
}

void Acore::Crypto::ARC4::UpdateData(uint8* data, std::size_t len)
{
    ASSERT(len == 0 || data != nullptr);

    uint8 i = _i;
    uint8 j = _j;

    for (std::size_t k = 0; k < len; ++k)
    {
        i = static_cast<uint8>(i + 1);
        uint8 const si = _state[i];
        j = static_cast<uint8>(j + si);
        uint8 const sj = _state[j];
        _state[i] = sj;
        _state[j] = si;
        data[k] ^= _state[static_cast<uint8>(si + sj)];
    }

    _i = i;
    _j = j;
}
