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

#include "CreatureAI.h"
#include "IntegrationTestFixture.h"
#include "MotionMaster.h"
#include "MovementGenerator.h"
#include "Spell.h"
#include "SpellInfoTestHelper.h"
#include "gtest/gtest.h"
#include <memory>

namespace
{
constexpr uint32 CAST_SPELL_ID = 99110;

class FocusTestAI : public CreatureAI
{
public:
    explicit FocusTestAI(Creature* creature) : CreatureAI(creature) { }

    void UpdateAI(uint32 /*diff*/) override { }
};

// A creature between its top threat (north) and the target of its spell (south)
class CreatureSpellFocusTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        if (!sMovementGeneratorRegistry->HasItem(IDLE_MOTION_TYPE))
            (new IdleMovementFactory())->RegisterSelf();

        _caster = CreateUnit(1, TEST_FACTION_HOSTILE_TO_ALL, 0.0f, 0.0f);
        _tank = CreateUnit(2, TEST_FACTION_HOSTILE_TO_MONSTERS, 0.0f, 10.0f);
        _healer = CreateUnit(3, TEST_FACTION_HOSTILE_TO_MONSTERS, 0.0f, -10.0f);
        _caster->AIM_Initialize(new FocusTestAI(_caster));

        _caster->GetThreatMgr().AddThreat(_tank, 100.0f, nullptr, true, true);
        _caster->GetThreatMgr().AddThreat(_healer, 1.0f, nullptr, true, true);

        _spellInfo = SpellInfoBuilder().WithId(CAST_SPELL_ID).BuildUnique();
        _spell = std::make_unique<Spell>(_caster, _spellInfo.get(), TRIGGERED_NONE);
    }

    void TearDown() override
    {
        _caster->ReleaseFocus(_spell.get());
        _spell.reset();
        for (TestCreature* creature : { _caster, _tank, _healer })
            GetTestMap()->GetObjectsStore().Remove<Creature>(creature->GetGUID());

        IntegrationTestFixture::TearDown();
    }

    TestCreature* CreateUnit(ObjectGuid::LowType guidLow, uint32 faction, float x, float y)
    {
        TestCreature* creature = CreateTestCreature(guidLow, 12345, faction);
        creature->SetIsCombatDisallowed(false);
        creature->Relocate(x, y, 0.0f);
        GetTestMap()->GetObjectsStore().Insert<Creature>(creature->GetGUID(), creature);
        return creature;
    }

    TestCreature* _caster = nullptr;
    TestCreature* _tank = nullptr;
    TestCreature* _healer = nullptr;
    std::unique_ptr<SpellInfo> _spellInfo;
    std::unique_ptr<Spell> _spell;
};
}

// cppcheck-suppress syntaxError
TEST_F(CreatureSpellFocusTest, FacesTheSpellTargetUntilTheCastEnds)
{
    ASSERT_EQ(_caster->SelectVictim(), _tank);
    ASSERT_FLOAT_EQ(_caster->GetOrientation(), _caster->GetAngle(_tank));

    _caster->FocusTarget(_spell.get(), _healer);
    EXPECT_EQ(_caster->SelectVictim(), _tank);
    EXPECT_FLOAT_EQ(_caster->GetOrientation(), _caster->GetAngle(_healer));

    _caster->ReleaseFocus(_spell.get());
    EXPECT_EQ(_caster->SelectVictim(), _tank);
    EXPECT_FLOAT_EQ(_caster->GetOrientation(), _caster->GetAngle(_tank));
}

TEST_F(CreatureSpellFocusTest, FollowsASpellTargetThatMoves)
{
    _caster->FocusTarget(_spell.get(), _healer);
    _healer->Relocate(10.0f, 0.0f, 0.0f);

    EXPECT_EQ(_caster->SelectVictim(), _tank);
    EXPECT_FLOAT_EQ(_caster->GetOrientation(), _caster->GetAngle(_healer));
}

TEST_F(CreatureSpellFocusTest, KeepsItsFacingDuringACastOnItself)
{
    _caster->SetOrientation(3.0f);
    _caster->FocusTarget(_spell.get(), _caster);

    EXPECT_EQ(_caster->SelectVictim(), _tank);
    EXPECT_FLOAT_EQ(_caster->GetOrientation(), 3.0f);
}

TEST_F(CreatureSpellFocusTest, OnlyTheFocusedSpellHoldsTheFocus)
{
    Spell other(_caster, _spellInfo.get(), TRIGGERED_NONE);

    _caster->FocusTarget(_spell.get(), _healer);
    EXPECT_TRUE(_caster->HasSpellFocus());
    EXPECT_TRUE(_caster->HasSpellFocus(_spell.get()));
    EXPECT_FALSE(_caster->HasSpellFocus(&other));
}
