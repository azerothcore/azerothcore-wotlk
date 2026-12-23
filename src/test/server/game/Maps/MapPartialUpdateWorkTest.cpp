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

#include "IntegrationTestFixture.h"
#include "MapInstanced.h"
#include "TestMap.h"
#include "gtest/gtest.h"

namespace
{
    class MapPartialUpdateWorkTest : public IntegrationTestFixture
    {
    };

    TEST_F(MapPartialUpdateWorkTest, EmptyMapHasNoWork)
    {
        EXPECT_FALSE(GetTestMap()->HasPartialUpdateWork());
    }

    TEST_F(MapPartialUpdateWorkTest, PlayerOnTheMapIsWork)
    {
        CreateTestPlayer();

        EXPECT_TRUE(GetTestMap()->HasPartialUpdateWork());
    }

    TEST_F(MapPartialUpdateWorkTest, PendingEventIsWorkUntilItHasRun)
    {
        GetTestMap()->Events.AddEventAtOffset([] {}, 1s);
        EXPECT_TRUE(GetTestMap()->HasPartialUpdateWork());

        GetTestMap()->Events.Update(1000);
        EXPECT_FALSE(GetTestMap()->HasPartialUpdateWork());
    }

    TEST_F(MapPartialUpdateWorkTest, DelayedVisibilityIsWork)
    {
        GetTestMap()->i_objectsForDelayedVisibility.insert(CreateTestCreature(1, 1, TEST_FACTION_HOSTILE_TO_ALL));

        EXPECT_TRUE(GetTestMap()->HasPartialUpdateWork());
    }

    TEST_F(MapPartialUpdateWorkTest, InstancedMapWithIdleInstancesHasNoWork)
    {
        TestMap instance;
        MapInstanced parent(0);
        parent.GetInstancedMaps()[1] = &instance;

        EXPECT_FALSE(parent.HasPartialUpdateWork());
    }

    TEST_F(MapPartialUpdateWorkTest, InstancedMapHasWorkWhenOneInstanceHas)
    {
        TestMap idleInstance;
        TestMap busyInstance;
        busyInstance.Events.AddEventAtOffset([] {}, 1s);
        MapInstanced parent(0);
        parent.GetInstancedMaps()[1] = &idleInstance;
        parent.GetInstancedMaps()[2] = &busyInstance;

        EXPECT_TRUE(parent.HasPartialUpdateWork());
    }

    TEST_F(MapPartialUpdateWorkTest, InstancedMapHasWorkOfItsOwn)
    {
        MapInstanced parent(0);
        parent.Events.AddEventAtOffset([] {}, 1s);

        EXPECT_TRUE(parent.HasPartialUpdateWork());
    }
}
