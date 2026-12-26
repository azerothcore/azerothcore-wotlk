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
#include "UnitDefines.h"
#include "gtest/gtest.h"

namespace
{
class DisableRotateTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        _caster = CreateTestCreature(9801, 12345, TEST_FACTION_HOSTILE_TO_ALL);
        _caster->Relocate(0.0f, 0.0f, 0.0f, 0.0f);
        GetTestMap()->GetObjectsStore().Insert<Creature>(_caster->GetGUID(), _caster);

        _target = CreateTestCreature(9802, 12345, TEST_FACTION_HOSTILE_TO_MONSTERS);
        _target->Relocate(0.0f, 10.0f, 0.0f, 0.0f);
        GetTestMap()->GetObjectsStore().Insert<Creature>(_target->GetGUID(), _target);
    }

    void TearDown() override
    {
        for (TestCreature* creature : { _caster, _target })
            GetTestMap()->GetObjectsStore().Remove<Creature>(creature->GetGUID());

        IntegrationTestFixture::TearDown();
    }

    TestCreature* GetCaster() const { return _caster; }
    TestCreature* GetTarget() const { return _target; }

private:
    TestCreature* _caster = nullptr;
    TestCreature* _target = nullptr;
};
}

TEST_F(DisableRotateTest, DisableRotateUsesCannotTurnFlagNotPossessed)
{
    ASSERT_FALSE(GetCaster()->HasUnitFlag(UNIT_FLAG_POSSESSED));
    ASSERT_FALSE(GetCaster()->HasUnitFlag2(UNIT_FLAG2_CANNOT_TURN));

    GetCaster()->AddUnitState(UNIT_STATE_ROOT);
    GetCaster()->DisableRotate(true);

    EXPECT_TRUE(GetCaster()->HasUnitFlag2(UNIT_FLAG2_CANNOT_TURN));
    EXPECT_FALSE(GetCaster()->HasUnitFlag(UNIT_FLAG_POSSESSED));

    GetCaster()->SetOrientation(0.0f);
    GetCaster()->SetInFront(GetTarget());
    EXPECT_FLOAT_EQ(GetCaster()->GetOrientation(), 0.0f);

    GetCaster()->DisableRotate(false);
    EXPECT_FALSE(GetCaster()->HasUnitFlag2(UNIT_FLAG2_CANNOT_TURN));
    EXPECT_FALSE(GetCaster()->HasUnitFlag(UNIT_FLAG_POSSESSED));

    GetCaster()->SetInFront(GetTarget());
    EXPECT_FLOAT_EQ(GetCaster()->GetOrientation(), GetCaster()->GetAngle(GetTarget()));
}
