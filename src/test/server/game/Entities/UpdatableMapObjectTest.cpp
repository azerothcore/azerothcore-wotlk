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

#include "Corpse.h"
#include "Creature.h"
#include "DynamicObject.h"
#include "GameObject.h"
#include "IntegrationTestFixture.h"
#include "Object.h"
#include "Pet.h"
#include "TemporarySummon.h"
#include "Totem.h"
#include "Transport.h"
#include "gtest/gtest.h"

namespace
{

class UpdatableMapObjectTest : public IntegrationTestFixture { };

// The map update list used to find this base with a dynamic_cast
void ExpectUpdatable(WorldObject& object)
{
    UpdatableMapObject* expected = dynamic_cast<UpdatableMapObject*>(&object);

    EXPECT_NE(expected, nullptr);
    EXPECT_EQ(object.ToUpdatableMapObject(), expected);
    EXPECT_TRUE(object.CanBeAddedToMapUpdateList());
}

void ExpectNotUpdatable(WorldObject& object)
{
    EXPECT_EQ(dynamic_cast<UpdatableMapObject*>(&object), nullptr);
    EXPECT_EQ(object.ToUpdatableMapObject(), nullptr);
    EXPECT_FALSE(object.CanBeAddedToMapUpdateList());
}
} // namespace

TEST_F(UpdatableMapObjectTest, CreaturesAndTheirSubclassesMatchTheCast)
{
    TestPlayer* owner = CreateTestPlayer();

    Creature creature;
    TempSummon summon(nullptr, ObjectGuid::Empty);
    Guardian guardian(nullptr, owner->GetGUID());
    Totem totem(nullptr, owner->GetGUID());
    Pet pet(owner, HUNTER_PET);

    ExpectUpdatable(creature);
    ExpectUpdatable(summon);
    ExpectUpdatable(guardian);
    ExpectUpdatable(totem);
    ExpectUpdatable(pet);
}

TEST_F(UpdatableMapObjectTest, GameObjectsAndTransportsMatchTheCast)
{
    GameObject gameObject;
    // MotionTransport has a private constructor; it derives from Transport in the same way
    StaticTransport staticTransport;

    ExpectUpdatable(gameObject);
    ExpectUpdatable(staticTransport);
}

TEST_F(UpdatableMapObjectTest, DynamicObjectsMatchTheCast)
{
    DynamicObject dynamicObject;

    ExpectUpdatable(dynamicObject);
}

TEST_F(UpdatableMapObjectTest, PlayersAndCorpsesHaveNoUpdatableBase)
{
    TestPlayer* player = CreateTestPlayer();
    Corpse corpse;

    ExpectNotUpdatable(*player);
    ExpectNotUpdatable(corpse);
}
