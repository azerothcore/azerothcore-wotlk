/*
 * This file is part of the AzerothCore Project. See AUTHORS file for Copyright information
 *
 * This program is free software; you can redistribute it and/or modify it under
 * the terms of the GNU General Public License as published by the Free Software
 * Foundation; either version 2 of the License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS
 * FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License along with
 * this program. If not, see <http://www.gnu.org/licenses/>.
 */

#include "DynamicObject.h"
#include "IntegrationTestFixture.h"
#include "Opcodes.h"
#include "WorldPacket.h"
#include <vector>

namespace
{
// A ground effect that keeps the opcodes it would send to its surroundings (the test map has no grid).
class TestDynamicObject : public DynamicObject
{
public:
    using DynamicObject::SendMessageToSet;

    TestDynamicObject(Unit* caster, GridRefMgr<DynamicObject>& grid, std::vector<uint16>& sent) : _sent(sent)
    {
        SetMap(caster->GetMap());
        WorldObject::_Create(1, HighGuid::DynamicObject, PHASEMASK_NORMAL);
        SetGuidValue(DYNAMICOBJECT_CASTER, caster->GetGUID());
        SetByteValue(DYNAMICOBJECT_BYTES, 0, DYNAMIC_OBJECT_AREA_SPELL);
        _caster = caster;
        caster->_RegisterDynObject(this);
        AddToGrid(grid);
        Object::AddToWorld();
    }

    void SendMessageToSet(WorldPacket const* data, bool /*self*/) const override
    {
        _sent.push_back(data->GetOpcode());
    }

private:
    std::vector<uint16>& _sent;
};

class DynamicObjectRemovalTest : public IntegrationTestFixture { };
}

// The client removes a ground effect on SMSG_DESTROY_OBJECT and ignores SMSG_GAMEOBJECT_DESPAWN_ANIM for it.
// Retail sends that packet only for game objects.
TEST_F(DynamicObjectRemovalTest, ExpirySendsNoGameObjectDespawnAnim)
{
    TestCreature* caster = CreateTestCreature(1, 1, TEST_FACTION_HOSTILE_TO_ALL);
    GridRefMgr<DynamicObject> grid;
    std::vector<uint16> sent;
    TestDynamicObject* dynObj = new TestDynamicObject(caster, grid, sent);
    dynObj->SetDuration(100);

    dynObj->Update(100);

    EXPECT_FALSE(dynObj->IsInWorld());
    EXPECT_THAT(sent, Not(Contains(SMSG_GAMEOBJECT_DESPAWN_ANIM)));

    GetTestMap()->RemoveAllObjectsInRemoveList();
}
