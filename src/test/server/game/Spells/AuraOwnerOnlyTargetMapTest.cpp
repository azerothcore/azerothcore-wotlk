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

// Game headers first: IntegrationTestFixture.h has using namespace testing
#include "SpellAuraEffects.h"
#include "SpellAuras.h"
#include "SpellInfo.h"
#include "SpellInfoTestHelper.h"
#include "SpellScript.h"
#include "IntegrationTestFixture.h"
#include "gtest/gtest.h"
#include <memory>

namespace
{
constexpr uint32 TEST_AURA_SPELL_ID = 900019;
constexpr uint8 BOTH_EFFECTS = 0x3;
constexpr int32 STRONGER_AMOUNT = 100;
constexpr uint32 LATER_THAN_ANY_INTERVAL = 1000;

class EmptyAuraScript : public AuraScript
{
    void Register() override { }
};

class AuraOwnerOnlyTargetMapTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        TestSpell = SpellInfoBuilder()
            .WithId(TEST_AURA_SPELL_ID)
            .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_MOD_RESISTANCE)
            .WithEffectMiscValue(EFFECT_0, SPELL_SCHOOL_MASK_FIRE)
            .WithEffect(EFFECT_1, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_DUMMY)
            .BuildUnique();
        // SpellMgr fills this at load time
        TestSpell->_spellSpecific = SPELL_SPECIFIC_NORMAL;

        Owner = CreateTestCreature(1, 100, TEST_FACTION_HOSTILE_TO_MONSTERS);
        Other = CreateTestCreature(2, 101, TEST_FACTION_HOSTILE_TO_MONSTERS);
    }

    void TearDown() override
    {
        Owner->RemoveAllAuras();
        Other->RemoveAllAuras();
        IntegrationTestFixture::TearDown();
    }

    Aura* Apply(Unit* caster)
    {
        Aura* aura = Aura::TryCreate(TestSpell.get(), MAX_EFFECT_MASK, Owner, caster);
        aura->ApplyForTargets();
        return aura;
    }

    // the periodic target map update, as the owner's update runs it
    void Poll(Aura* aura) { aura->UpdateOwner(LATER_THAN_ANY_INTERVAL, Owner); }

    static uint8 AppliedMask(Aura const* aura, Unit const* target)
    {
        AuraApplication const* aurApp = aura->GetApplicationOfTarget(target->GetGUID());
        return aurApp ? aurApp->GetEffectMask() : 0;
    }

    // a rebuilt target list no longer holds the owner, so a recompute drops the application
    void StopTargetingOwner()
    {
        for (uint8 i = EFFECT_0; i <= EFFECT_1; ++i)
            TestSpell->Effects[i].Effect = SPELL_EFFECT_DUMMY;
    }

    std::unique_ptr<SpellInfo> TestSpell;
    TestCreature* Owner = nullptr;
    TestCreature* Other = nullptr;
};
}

TEST_F(AuraOwnerOnlyTargetMapTest, CompleteOwnerOnlyAuraIsNotRecomputed)
{
    Aura* aura = Apply(Owner);
    ASSERT_EQ(AppliedMask(aura, Owner), BOTH_EFFECTS);
    StopTargetingOwner();

    Poll(aura);

    EXPECT_EQ(AppliedMask(aura, Owner), BOTH_EFFECTS);
}

TEST_F(AuraOwnerOnlyTargetMapTest, ScriptedAuraIsStillRecomputed)
{
    Aura* aura = Apply(Owner);
    aura->m_loadedScripts.push_back(new EmptyAuraScript());
    StopTargetingOwner();

    Poll(aura);

    EXPECT_FALSE(aura->IsAppliedOnTarget(Owner->GetGUID()));
}

TEST_F(AuraOwnerOnlyTargetMapTest, AreaAuraStillDropsAnOwnerThatBecameImmune)
{
    TestSpell->Effects[EFFECT_0].Effect = SPELL_EFFECT_APPLY_AREA_AURA_PET;
    TestSpell->Effects[EFFECT_1].Effect = 0;
    Aura* aura = Apply(Owner);
    ASSERT_TRUE(aura->IsAppliedOnTarget(Owner->GetGUID()));
    Owner->ApplySpellImmune(1, IMMUNITY_STATE, SPELL_AURA_MOD_RESISTANCE, true);

    Poll(aura);

    EXPECT_FALSE(aura->IsAppliedOnTarget(Owner->GetGUID()));
}

TEST_F(AuraOwnerOnlyTargetMapTest, AuraRefusedByImmunityIsAppliedWhenImmunityEnds)
{
    Owner->ApplySpellImmune(1, IMMUNITY_ID, TEST_AURA_SPELL_ID, true);
    Aura* aura = Apply(Owner);
    Poll(aura);
    ASSERT_FALSE(aura->IsAppliedOnTarget(Owner->GetGUID()));
    Owner->ApplySpellImmune(1, IMMUNITY_ID, TEST_AURA_SPELL_ID, false);

    Poll(aura);

    EXPECT_EQ(AppliedMask(aura, Owner), BOTH_EFFECTS);
}

TEST_F(AuraOwnerOnlyTargetMapTest, EffectRefusedByImmunityIsAppliedWhenImmunityEnds)
{
    Owner->ApplySpellImmune(1, IMMUNITY_STATE, SPELL_AURA_MOD_RESISTANCE, true);
    Aura* aura = Apply(Owner);
    ASSERT_EQ(AppliedMask(aura, Owner), 1 << EFFECT_1);
    Owner->ApplySpellImmune(1, IMMUNITY_STATE, SPELL_AURA_MOD_RESISTANCE, false);

    // the incomplete application is removed by one update and rebuilt by the next
    Poll(aura);
    Poll(aura);

    EXPECT_EQ(AppliedMask(aura, Owner), BOTH_EFFECTS);
}

TEST_F(AuraOwnerOnlyTargetMapTest, ApplicationOnAnotherUnitIsReplacedByTheOwners)
{
    Owner->ApplySpellImmune(1, IMMUNITY_ID, TEST_AURA_SPELL_ID, true);
    Aura* aura = Apply(Owner);
    Other->_CreateAuraApplication(aura, BOTH_EFFECTS);
    Other->_ApplyAura(aura->GetApplicationOfTarget(Other->GetGUID()), BOTH_EFFECTS);
    Owner->ApplySpellImmune(1, IMMUNITY_ID, TEST_AURA_SPELL_ID, false);

    Poll(aura);

    EXPECT_FALSE(aura->IsAppliedOnTarget(Other->GetGUID()));
    EXPECT_EQ(AppliedMask(aura, Owner), BOTH_EFFECTS);
}

TEST_F(AuraOwnerOnlyTargetMapTest, ExtraApplicationOnAnotherUnitIsRemoved)
{
    Aura* aura = Apply(Owner);
    Other->_CreateAuraApplication(aura, BOTH_EFFECTS);

    Poll(aura);

    EXPECT_FALSE(aura->IsAppliedOnTarget(Other->GetGUID()));
    EXPECT_EQ(AppliedMask(aura, Owner), BOTH_EFFECTS);
}

TEST_F(AuraOwnerOnlyTargetMapTest, PaladinAuraStillYieldsToACopyThatGrewStronger)
{
    TestSpell->_spellSpecific = SPELL_SPECIFIC_AURA;
    Aura* own = Apply(Owner);
    Aura* copy = Apply(Other);
    ASSERT_EQ(AppliedMask(own, Owner), BOTH_EFFECTS);
    copy->GetEffect(EFFECT_0)->ChangeAmount(STRONGER_AMOUNT);

    Poll(own);

    EXPECT_EQ(AppliedMask(own, Owner), 0);
}

TEST_F(AuraOwnerOnlyTargetMapTest, SingleTargetAuraFromAnotherStillLeavesAnOwnerOutOfWorld)
{
    TestSpell->AttributesEx5 |= SPELL_ATTR5_LIMIT_N;
    Aura* aura = Apply(Other);
    ASSERT_EQ(AppliedMask(aura, Owner), BOTH_EFFECTS);
    Owner->SetInWorld(false);

    aura->ApplyForTargets();

    EXPECT_FALSE(aura->IsAppliedOnTarget(Owner->GetGUID()));
    Owner->SetInWorld(true);
}
