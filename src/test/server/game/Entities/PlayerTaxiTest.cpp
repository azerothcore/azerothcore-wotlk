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

#include "Player.h"
#include "gtest/gtest.h"
#include <algorithm>
#include <cstring>
#include <new>

namespace
{
// Taxi mask words are 32 bits: node ids 1 to 448 fit in TaxiMaskSize words.
constexpr uint32 LAST_MASK_NODE = TaxiMaskSize * 32;

// Places a PlayerTaxi at the start of a buffer filled with a known byte, so that a mask access past the object
// lands in memory the test owns and can inspect.
class GuardedTaxi
{
public:
    explicit GuardedTaxi(uint8 fill)
    {
        std::memset(_storage, fill, sizeof(_storage));
        _taxi = new (_storage) PlayerTaxi();
    }

    ~GuardedTaxi() { _taxi->~PlayerTaxi(); }

    GuardedTaxi(GuardedTaxi const&) = delete;
    GuardedTaxi& operator=(GuardedTaxi const&) = delete;

    PlayerTaxi& Taxi() { return *_taxi; }

    // Whether every byte after the object still holds the fill byte.
    bool TailUnchanged(uint8 fill) const
    {
        return std::all_of(_storage + sizeof(PlayerTaxi), _storage + sizeof(_storage),
            [fill](uint8 byte) { return byte == fill; });
    }

private:
    // Room for the furthest word an unchecked uint8 index can reach (255).
    alignas(PlayerTaxi) uint8 _storage[sizeof(PlayerTaxi) + 256 * sizeof(uint32)];
    PlayerTaxi* _taxi;
};
}

TEST(PlayerTaxiTest, NodesOutsideTheMaskAreNotKnown)
{
    // Every byte around the mask has all bits set: a read past the mask would report the node as known.
    GuardedTaxi guarded(0xFF);

    EXPECT_FALSE(guarded.Taxi().IsTaximaskNodeKnown(0));
    EXPECT_FALSE(guarded.Taxi().IsTaximaskNodeKnown(LAST_MASK_NODE + 1));
    EXPECT_FALSE(guarded.Taxi().IsTaximaskNodeKnown(0xFFFFFFFF));
}

TEST(PlayerTaxiTest, NodesOutsideTheMaskAreNotSet)
{
    GuardedTaxi guarded(0x00);

    EXPECT_FALSE(guarded.Taxi().SetTaximaskNode(0));
    EXPECT_FALSE(guarded.Taxi().SetTaximaskNode(0xFFFFFFFF));
    EXPECT_TRUE(guarded.TailUnchanged(0x00));

    for (uint32 node = 1; node <= LAST_MASK_NODE; ++node)
        EXPECT_FALSE(guarded.Taxi().IsTaximaskNodeKnown(node));
}
