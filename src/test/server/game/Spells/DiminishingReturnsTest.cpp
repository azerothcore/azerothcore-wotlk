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
#include "GameTime.h"
#include "Spell.h"
#include "SpellAuras.h"
#include "IntegrationTestFixture.h"
#include "SpellInfoTestHelper.h"
#include "gtest/gtest.h"
#include <memory>
#include <vector>

/*
 * Diminishing returns: the durations go 100%, 50%, 25%, then the target is immune. The immune cast misses and must not
 * touch an aura that is still active on the target.
 */

namespace
{
    constexpr uint32 POLYMORPH_ID = 118;
    constexpr uint32 TAUNT_ID     = 355;
    constexpr uint32 INTERCEPT_ID = 20253;

    class TestSpell : public Spell
    {
    public:
        using Spell::Spell;
        using Spell::DoSpellHitOnUnit;
    };

    class DiminishingReturnsTest : public IntegrationTestFixture
    {
    protected:
        void SetUp() override
        {
            IntegrationTestFixture::SetUp();

            // Game time 0 means "never hit" to the diminishing returns
            while (GameTime::GetGameTimeMS() == 0ms)
                GameTime::UpdateGameTimers();

            // Dummy auras: the diminishing group comes from the mechanic
            _polymorph = Build(POLYMORPH_ID, SPELL_AURA_DUMMY, MECHANIC_POLYMORPH);
            _taunt = Build(TAUNT_ID, SPELL_AURA_MOD_TAUNT, MECHANIC_NONE, SPELL_EFFECT_ATTACK_ME);
            _intercept = Build(INTERCEPT_ID, SPELL_AURA_DUMMY, MECHANIC_STUN, SPELL_EFFECT_SCHOOL_DAMAGE);

            _caster = CreateTestPlayer(90811, "Drcaster");
            _target = CreateTestPlayer(90812, "Drtarget");
        }

        void TearDown() override
        {
            for (Unit* unit : _targets)
                unit->RemoveAllAuras();
            _target->RemoveAllAuras();

            IntegrationTestFixture::TearDown();
        }

        std::unique_ptr<SpellInfo> Build(uint32 id, uint32 auraType, uint32 mechanic,
            uint32 secondEffect = 0)
        {
            std::unique_ptr<SpellInfo> info = SpellInfoBuilder()
                .WithId(id)
                .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, auraType)
                .WithEffect(EFFECT_1, secondEffect)
                .BuildUnique();
            info->Mechanic = mechanic;
            info->AttributesCu |= SPELL_ATTR0_CU_NEGATIVE_EFF0;
            info->DurationEntry = &_duration;
            return info;
        }

        SpellMissInfo Hit(Unit* caster, Unit* target, SpellInfo const* info)
        {
            uint32 effectMask = 1 << EFFECT_0;
            if (info->Effects[EFFECT_1].Effect)
                effectMask |= 1 << EFFECT_1;

            TestSpell spell(caster, info, TRIGGERED_NONE);
            return spell.DoSpellHitOnUnit(target, effectMask, false);
        }

        // Hits the target until the next hit is immune, then lets the last aura run down to 1 second
        Aura* HitUntilImmune(Unit* target, SpellInfo const* info, uint32 hits)
        {
            for (uint32 i = 0; i < hits; ++i)
                EXPECT_EQ(Hit(_caster, target, info), SPELL_MISS_NONE);

            Aura* aura = target->GetAura(info->Id, _caster->GetGUID());
            if (aura)
                aura->SetDuration(IN_MILLISECONDS);
            return aura;
        }

        SpellDurationEntry _duration{ 1, { 8000, 0, 8000 } };
        std::unique_ptr<SpellInfo> _polymorph;
        std::unique_ptr<SpellInfo> _taunt;
        std::unique_ptr<SpellInfo> _intercept;
        TestPlayer* _caster = nullptr;
        TestPlayer* _target = nullptr;
        std::vector<Unit*> _targets;
    };
}

// cppcheck-suppress syntaxError
TEST_F(DiminishingReturnsTest, ImmuneCastKeepsTheActiveAura)
{
    Aura* aura = HitUntilImmune(_target, _polymorph.get(), 3);
    ASSERT_NE(aura, nullptr);
    ASSERT_EQ(aura->GetMaxDuration(), 2000);

    EXPECT_EQ(Hit(_caster, _target, _polymorph.get()), SPELL_MISS_IMMUNE);

    ASSERT_EQ(_target->GetAura(POLYMORPH_ID, _caster->GetGUID()), aura);
    EXPECT_EQ(aura->GetMaxDuration(), 2000);
    EXPECT_EQ(aura->GetDuration(), IN_MILLISECONDS);
}

TEST_F(DiminishingReturnsTest, ImmuneCastKeepsAnotherCastersAura)
{
    TestPlayer* secondCaster = CreateTestPlayer(90813, "Drsecond");
    Aura* aura = HitUntilImmune(_target, _polymorph.get(), 3);
    ASSERT_NE(aura, nullptr);

    EXPECT_EQ(Hit(secondCaster, _target, _polymorph.get()), SPELL_MISS_IMMUNE);

    ASSERT_EQ(_target->GetAura(POLYMORPH_ID, _caster->GetGUID()), aura);
    EXPECT_EQ(aura->GetDuration(), IN_MILLISECONDS);
}

// A creature becomes immune to the fifth taunt
TEST_F(DiminishingReturnsTest, ImmuneTauntKeepsTheActiveTaunt)
{
    TestCreature* creature = CreateTestCreature(90814, 90814, TEST_FACTION_HOSTILE_TO_ALL);
    const_cast<CreatureTemplate*>(creature->GetCreatureTemplate())->flags_extra
        |= CREATURE_FLAG_EXTRA_OBEYS_TAUNT_DIMINISHING_RETURNS;
    _targets.push_back(creature);

    Aura* aura = HitUntilImmune(creature, _taunt.get(), 4);
    ASSERT_NE(aura, nullptr);
    int32 const maxDuration = aura->GetMaxDuration();

    EXPECT_EQ(Hit(_caster, creature, _taunt.get()), SPELL_MISS_IMMUNE);

    ASSERT_EQ(creature->GetAura(TAUNT_ID, _caster->GetGUID()), aura);
    EXPECT_EQ(aura->GetMaxDuration(), maxDuration);
    EXPECT_EQ(aura->GetDuration(), IN_MILLISECONDS);
}

// The damage of Intercept still hits, only the stun is immune
TEST_F(DiminishingReturnsTest, ImmuneStunWithDamageKeepsTheActiveStun)
{
    Aura* aura = HitUntilImmune(_target, _intercept.get(), 3);
    ASSERT_NE(aura, nullptr);

    EXPECT_EQ(Hit(_caster, _target, _intercept.get()), SPELL_MISS_NONE);

    ASSERT_EQ(_target->GetAura(INTERCEPT_ID, _caster->GetGUID()), aura);
    EXPECT_EQ(aura->GetMaxDuration(), 2000);
    EXPECT_EQ(aura->GetDuration(), IN_MILLISECONDS);
}
