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

#include "MapPartition.h"
#include "MapDefines.h"
#include <algorithm>

void MapPartitionLayout::Initialize(uint32 gridsPerPartition)
{
    // Only sizes that split the 64x64 grid evenly keep partitions square.
    if (gridsPerPartition != 8 && gridsPerPartition != 16 && gridsPerPartition != 32)
    {
        _enabled = false;
        _gridsPerPartition = 0;
        _partitionsPerAxis = 0;
        _partitionCount = 0;
        _counts.clear();
        return;
    }

    _gridsPerPartition = gridsPerPartition;
    _partitionsPerAxis = MAX_NUMBER_OF_GRIDS / _gridsPerPartition;
    _partitionCount = _partitionsPerAxis * _partitionsPerAxis;
    _counts.assign(_partitionCount, 0);
    _enabled = true;
}

void MapPartitionLayout::ResetCounts()
{
    if (!_enabled)
        return;

    std::fill(_counts.begin(), _counts.end(), 0);
}

void MapPartitionLayout::AddEntityToPartition(uint32 partitionId)
{
    if (!_enabled)
        return;

    if (partitionId >= _counts.size())
        return;

    ++_counts[partitionId];
}

uint32 MapPartitionLayout::GetPartitionForGrid(uint32 gridX, uint32 gridY) const
{
    if (!_enabled)
        return 0;

    if (gridX >= MAX_NUMBER_OF_GRIDS)
        gridX = MAX_NUMBER_OF_GRIDS - 1;

    if (gridY >= MAX_NUMBER_OF_GRIDS)
        gridY = MAX_NUMBER_OF_GRIDS - 1;

    uint32 partX = gridX / _gridsPerPartition;
    uint32 partY = gridY / _gridsPerPartition;

    if (partX >= _partitionsPerAxis)
        partX = _partitionsPerAxis - 1;

    if (partY >= _partitionsPerAxis)
        partY = _partitionsPerAxis - 1;

    return partY * _partitionsPerAxis + partX;
}

uint32 MapPartitionLayout::GetCountForPartition(uint32 partitionId) const
{
    if (partitionId >= _counts.size())
        return 0;

    return _counts[partitionId];
}
