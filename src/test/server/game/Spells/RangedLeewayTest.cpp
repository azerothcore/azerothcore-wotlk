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

// Game headers first: IntegrationTestFixture.h has using namespace testing, whose Field and Optional clash with them
#include "Spell.h"
#include "IntegrationTestFixture.h"
#include "SpellInfoTestHelper.h"
#include "gtest/gtest.h"
#include <memory>

/*
 * The client lets a ranged spell go 8/3 yd past its maximum range (plus both combat reaches) when the caster and a
 * target player both move and neither walks. Spell::CheckRange has to accept those casts.
 */

namespace
{
    constexpr float COMBAT_REACH = 1.5f;
    constexpr float SPELL_RANGE  = 30.0f;
    constexpr float BASE_LIMIT   = SPELL_RANGE + 2 * COMBAT_REACH;  // 33 yd
    constexpr float LEEWAY_BAND  = BASE_LIMIT + 2.0f;               // 35 yd, out of range without leeway
    constexpr float PAST_LEEWAY  = BASE_LIMIT + 2.8f;

    class RangeTestSpell : public Spell
    {
    public:
        RangeTestSpell(WorldObject* caster, SpellInfo const* info, int32 castTime) : Spell(caster, info, TRIGGERED_NONE)
        {
            m_casttime = castTime;
        }
    };

    class RangedLeewayTest : public IntegrationTestFixture
    {
    protected:
        void SetUp() override
        {
            IntegrationTestFixture::SetUp();

            SetRange(SPELL_RANGE_DEFAULT, 0.0f, SPELL_RANGE);
            _spellInfo = SpellInfoBuilder().WithId(30455).BuildUnique();
            _spellInfo->RangeEntry = &_range;

            _caster = CreateTestPlayer(9601, "Caster");
            _target = CreateTestPlayer(9602, "Target");
            _creature = CreateTestCreature(9603, 99301, TEST_FACTION_HOSTILE_TO_ALL);
            for (Unit* unit : std::initializer_list<Unit*>{ _caster, _target, _creature })
            {
                unit->SetFloatValue(UNIT_FIELD_COMBATREACH, COMBAT_REACH);
                unit->AddUnitMovementFlag(MOVEMENTFLAG_FORWARD);
            }
        }

        void SetRange(uint32 flags, float minRange, float maxRange)
        {
            _range.ID = 90001;
            _range.Flags = flags;
            _range.RangeMin[0] = _range.RangeMin[1] = minRange;
            _range.RangeMax[0] = _range.RangeMax[1] = maxRange;
        }

        SpellCastResult CheckRangeAt(Unit* caster, Unit* target, float distance, bool strict = true, int32 castTime = 0)
        {
            caster->Relocate(0.0f, 0.0f, 0.0f, 0.0f);
            target->Relocate(distance, 0.0f, 0.0f, 0.0f);
            RangeTestSpell spell(caster, _spellInfo.get(), castTime);
            spell.m_targets.SetUnitTarget(target);
            return spell.CheckRange(strict);
        }

        SpellRangeEntry _range{};
        std::unique_ptr<SpellInfo> _spellInfo;
        TestPlayer* _caster = nullptr;
        TestPlayer* _target = nullptr;
        TestCreature* _creature = nullptr;
    };
}

// cppcheck-suppress syntaxError
TEST_F(RangedLeewayTest, MovingPlayersGetLeewayUpToItsLimit)
{
    EXPECT_EQ(CheckRangeAt(_caster, _target, LEEWAY_BAND), SPELL_CAST_OK);
    EXPECT_EQ(CheckRangeAt(_caster, _target, PAST_LEEWAY), SPELL_FAILED_OUT_OF_RANGE);
}

TEST_F(RangedLeewayTest, LeewayNeedsBothPlayersRunning)
{
    EXPECT_EQ(CheckRangeAt(_caster, _target, LEEWAY_BAND), SPELL_CAST_OK);

    _target->AddUnitMovementFlag(MOVEMENTFLAG_WALKING);
    EXPECT_EQ(CheckRangeAt(_caster, _target, LEEWAY_BAND), SPELL_FAILED_OUT_OF_RANGE);

    _target->SetUnitMovementFlags(MOVEMENTFLAG_NONE);
    EXPECT_EQ(CheckRangeAt(_caster, _target, LEEWAY_BAND), SPELL_FAILED_OUT_OF_RANGE);

    _target->SetUnitMovementFlags(MOVEMENTFLAG_STRAFE_LEFT);
    EXPECT_EQ(CheckRangeAt(_caster, _target, LEEWAY_BAND), SPELL_CAST_OK);

    _caster->SetUnitMovementFlags(MOVEMENTFLAG_NONE);
    EXPECT_EQ(CheckRangeAt(_caster, _target, LEEWAY_BAND), SPELL_FAILED_OUT_OF_RANGE);
}

TEST_F(RangedLeewayTest, LeewayNeedsPlayerTarget)
{
    EXPECT_EQ(CheckRangeAt(_caster, _target, LEEWAY_BAND), SPELL_CAST_OK);
    EXPECT_EQ(CheckRangeAt(_caster, _creature, LEEWAY_BAND), SPELL_FAILED_OUT_OF_RANGE);
}

// Units charmed or owned by a player get it; creatures without a player owner keep the base range.
TEST_F(RangedLeewayTest, LeewayNeedsPlayerControlledCaster)
{
    EXPECT_EQ(CheckRangeAt(_creature, _target, LEEWAY_BAND), SPELL_FAILED_OUT_OF_RANGE);

    _creature->SetOwnerGUID(_caster->GetGUID());
    EXPECT_EQ(CheckRangeAt(_creature, _target, LEEWAY_BAND), SPELL_CAST_OK);
}

// Hunter shots: 35 yd with the ranged flag.
TEST_F(RangedLeewayTest, RangedWeaponSpellGetsLeeway)
{
    SetRange(SPELL_RANGE_RANGED, 0.0f, 35.0f);
    EXPECT_EQ(CheckRangeAt(_caster, _target, LEEWAY_BAND + 5.0f), SPELL_CAST_OK);
    EXPECT_EQ(CheckRangeAt(_caster, _target, PAST_LEEWAY + 5.0f), SPELL_FAILED_OUT_OF_RANGE);
}

// The check at the end of a cast adds up to 3 yd; it must not be stricter than the one at the start.
TEST_F(RangedLeewayTest, CastEndKeepsLeeway)
{
    SetRange(SPELL_RANGE_DEFAULT, 0.0f, 20.0f);
    float const limit = 20.0f + 2 * COMBAT_REACH;
    EXPECT_EQ(CheckRangeAt(_caster, _target, limit + 2.5f, true, 1500), SPELL_CAST_OK);
    EXPECT_EQ(CheckRangeAt(_caster, _target, limit + 2.5f, false, 1500), SPELL_CAST_OK);
}
