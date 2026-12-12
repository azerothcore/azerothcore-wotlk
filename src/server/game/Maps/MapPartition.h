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

#ifndef ACORE_MAP_PARTITION_H
#define ACORE_MAP_PARTITION_H

#include "Define.h"
#include <vector>

// Logical partition layout for continent maps.
//
// This is layout and diagnostics only on purpose: it groups the 64x64
// grids of a continent into NxN partitions and counts entities per
// partition so high-population areas show up in logs and metrics.
// Entity updates stay single-threaded, so combat and movement behave
// exactly as before. Parallel execution is deferred until cross-partition
// interaction has a safe deferred-action design (see issue discussion).
class MapPartitionLayout
{
public:
    MapPartitionLayout() = default;

    void Initialize(uint32 gridsPerPartition);
    void ResetCounts();
    void AddEntityToPartition(uint32 partitionId);

    [[nodiscard]] bool IsEnabled() const { return _enabled; }
    [[nodiscard]] uint32 GetPartitionCount() const { return _partitionCount; }
    [[nodiscard]] uint32 GetPartitionsPerAxis() const { return _partitionsPerAxis; }
    [[nodiscard]] uint32 GetGridsPerPartition() const { return _gridsPerPartition; }

    [[nodiscard]] uint32 GetPartitionForGrid(uint32 gridX, uint32 gridY) const;
    [[nodiscard]] uint32 GetCountForPartition(uint32 partitionId) const;
    [[nodiscard]] std::vector<uint32> const& GetPartitionCounts() const { return _counts; }

private:
    bool _enabled{false};
    uint32 _gridsPerPartition{0};
    uint32 _partitionsPerAxis{0};
    uint32 _partitionCount{0};
    std::vector<uint32> _counts;
};

#endif
