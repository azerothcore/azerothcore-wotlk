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
#include "gtest/gtest.h"

TEST(MapPartitionLayoutTest, DisabledByDefault)
{
    MapPartitionLayout layout;

    EXPECT_FALSE(layout.IsEnabled());
    EXPECT_EQ(layout.GetPartitionCount(), 0u);
    EXPECT_EQ(layout.GetPartitionForGrid(0, 0), 0u);
}

TEST(MapPartitionLayoutTest, RejectsBadSize)
{
    MapPartitionLayout layout;
    layout.Initialize(7);

    EXPECT_FALSE(layout.IsEnabled());
    EXPECT_EQ(layout.GetPartitionCount(), 0u);
}

TEST(MapPartitionLayoutTest, SplitsIntoSixteenWithDefaultSize)
{
    MapPartitionLayout layout;
    layout.Initialize(16);

    EXPECT_TRUE(layout.IsEnabled());
    EXPECT_EQ(layout.GetPartitionsPerAxis(), 4u);
    EXPECT_EQ(layout.GetPartitionCount(), 16u);
    EXPECT_EQ(layout.GetPartitionForGrid(0, 0), 0u);
    EXPECT_EQ(layout.GetPartitionForGrid(15, 15), 0u);
    EXPECT_EQ(layout.GetPartitionForGrid(16, 0), 1u);
    EXPECT_EQ(layout.GetPartitionForGrid(0, 16), 4u);
    EXPECT_EQ(layout.GetPartitionForGrid(63, 63), 15u);
}

TEST(MapPartitionLayoutTest, ClampsOutOfRangeGrids)
{
    MapPartitionLayout layout;
    layout.Initialize(16);

    EXPECT_EQ(layout.GetPartitionForGrid(64, 64), 15u);
    EXPECT_EQ(layout.GetPartitionForGrid(100, 0), 3u);
}

TEST(MapPartitionLayoutTest, CountsEntitiesPerPartition)
{
    MapPartitionLayout layout;
    layout.Initialize(16);
    layout.ResetCounts();

    layout.AddEntityToPartition(0);
    layout.AddEntityToPartition(0);
    layout.AddEntityToPartition(15);
    layout.AddEntityToPartition(99);

    EXPECT_EQ(layout.GetCountForPartition(0), 2u);
    EXPECT_EQ(layout.GetCountForPartition(15), 1u);
    EXPECT_EQ(layout.GetCountForPartition(99), 0u);
}
