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

#include "SpellBatching.h"
#include "SpellInfoTestHelper.h"
#include "gtest/gtest.h"
#include <utility>
#include <vector>

namespace
{
    // a player hitting another player: the plain batched case
    SpellBatchContext PlayerVsPlayer()
    {
        SpellBatchContext context;
        context.Caster = SpellBatchCaster::PlayerOrPet;
        context.TargetIsPlayerControlled = true;
        return context;
    }

    // the spell loader marks hostile effects; the builder does not
    std::unique_ptr<SpellInfo> Hostile(std::unique_ptr<SpellInfo> spellInfo)
    {
        spellInfo->AttributesCu |= SPELL_ATTR0_CU_NEGATIVE;
        return spellInfo;
    }

    std::unique_ptr<SpellInfo> DamageSpell(uint32 effect = SPELL_EFFECT_SCHOOL_DAMAGE)
    {
        return Hostile(SpellInfoBuilder().WithId(90001).WithEffect(0, effect)
            .WithEffectImplicitTargets(0, TARGET_UNIT_TARGET_ENEMY).BuildUnique());
    }

    // a stun that also casts a spell on its target or on its caster (Pounce, Shadowstep)
    std::unique_ptr<SpellInfo> StunTriggering(uint32 triggerTarget)
    {
        return Hostile(SpellInfoBuilder().WithId(90012).WithEffect(0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_MOD_STUN)
            .WithEffectImplicitTargets(0, TARGET_UNIT_TARGET_ENEMY).WithEffect(1, SPELL_EFFECT_TRIGGER_SPELL)
            .WithEffectImplicitTargets(1, triggerTarget).WithEffectTriggerSpell(1, 90013).BuildUnique());
    }

    std::unique_ptr<SpellInfo> AuraSpell(uint32 auraType, uint32 targetA = TARGET_UNIT_TARGET_ENEMY)
    {
        return Hostile(SpellInfoBuilder().WithId(90002).WithEffect(0, SPELL_EFFECT_APPLY_AURA, auraType)
            .WithEffectImplicitTargets(0, targetA).BuildUnique());
    }
}

TEST(SpellBatchingTest, DelayReachesTheSharedBoundary)
{
    EXPECT_EQ(SpellBatching::GetDelayToNextBatch(0, 400), 400u);
    EXPECT_EQ(SpellBatching::GetDelayToNextBatch(1, 400), 399u);
    EXPECT_EQ(SpellBatching::GetDelayToNextBatch(399, 400), 1u);
    EXPECT_EQ(SpellBatching::GetDelayToNextBatch(400, 400), 400u);
    EXPECT_EQ(SpellBatching::GetDelayToNextBatch(1234567, 400), 233u);
}

TEST(SpellBatchingTest, CastsInOneWindowResolveTogether)
{
    // two casters acting 10 ms and 390 ms into the same window land on the same boundary
    uint64 const first = 800 + 10;
    uint64 const second = 800 + 390;
    EXPECT_EQ(first + SpellBatching::GetDelayToNextBatch(first, 400),
        second + SpellBatching::GetDelayToNextBatch(second, 400));
}

TEST(SpellBatchingTest, NoWindowNoDelay)
{
    EXPECT_EQ(SpellBatching::GetDelayToNextBatch(1234, 0), 0u);
}

TEST(SpellBatchingTest, HostileSpellsAreBatched)
{
    EXPECT_TRUE(SpellBatching::IsBatchedHit(DamageSpell().get(), PlayerVsPlayer()));
    EXPECT_TRUE(SpellBatching::IsBatchedHit(DamageSpell(SPELL_EFFECT_WEAPON_DAMAGE).get(), PlayerVsPlayer()));
    EXPECT_TRUE(SpellBatching::IsBatchedHit(AuraSpell(SPELL_AURA_MOD_STUN).get(), PlayerVsPlayer()));
    EXPECT_TRUE(SpellBatching::IsBatchedHit(AuraSpell(SPELL_AURA_MOD_CONFUSE).get(), PlayerVsPlayer()));
}

TEST(SpellBatchingTest, HealsAndDispelsAreBatched)
{
    auto heal = SpellInfoBuilder().WithId(90003).WithEffect(0, SPELL_EFFECT_HEAL).BuildUnique();
    auto dispel = SpellInfoBuilder().WithId(90004).WithEffect(0, SPELL_EFFECT_DISPEL).BuildUnique();
    EXPECT_TRUE(SpellBatching::IsBatchedHit(heal.get(), PlayerVsPlayer()));
    EXPECT_TRUE(SpellBatching::IsBatchedHit(dispel.get(), PlayerVsPlayer()));
}

TEST(SpellBatchingTest, OnlyTheListedEffectsAreBatched)
{
    // power burn and a positive damage effect are not on the list
    EXPECT_FALSE(SpellBatching::IsBatchedHit(DamageSpell(SPELL_EFFECT_POWER_BURN).get(), PlayerVsPlayer()));
    auto friendlyDamage = SpellInfoBuilder().WithId(90011).WithEffect(0, SPELL_EFFECT_SCHOOL_DAMAGE).BuildUnique();
    EXPECT_FALSE(SpellBatching::IsBatchedHit(friendlyDamage.get(), PlayerVsPlayer()));
}

TEST(SpellBatchingTest, PvEIsBatched)
{
    SpellBatchContext context = PlayerVsPlayer();
    context.TargetIsPlayerControlled = false;
    EXPECT_TRUE(SpellBatching::IsBatchedHit(DamageSpell().get(), context));
}

TEST(SpellBatchingTest, CreatureCastsAreNotBatchedExceptDrains)
{
    SpellBatchContext context = PlayerVsPlayer();
    context.Caster = SpellBatchCaster::Other;
    EXPECT_FALSE(SpellBatching::IsBatchedHit(DamageSpell().get(), context));
    EXPECT_TRUE(SpellBatching::IsBatchedHit(DamageSpell(SPELL_EFFECT_HEALTH_LEECH).get(), context));
}

TEST(SpellBatchingTest, UnitsAPlayerOnlyControlsNeverWait)
{
    // vehicles, charmed creatures, totems: not even for a drain or a spell listed for any unit
    SpellBatchContext context = PlayerVsPlayer();
    context.Caster = SpellBatchCaster::PlayerDriven;
    EXPECT_FALSE(SpellBatching::IsBatchedHit(DamageSpell().get(), context));
    EXPECT_FALSE(SpellBatching::IsBatchedHit(DamageSpell(SPELL_EFFECT_HEALTH_LEECH).get(), context));
    context.Flags = SPELL_BATCHING_FLAG_ALWAYS_ANY;
    EXPECT_FALSE(SpellBatching::IsBatchedHit(DamageSpell().get(), context));
}

TEST(SpellBatchingTest, SpellsWithTheirOwnTimingAreNotBatched)
{
    auto projectile = Hostile(SpellInfoBuilder().WithId(90005).WithEffect(0, SPELL_EFFECT_SCHOOL_DAMAGE)
        .WithSpeed(20.0f).BuildUnique());
    auto channel = Hostile(SpellInfoBuilder().WithId(90006).WithEffect(0, SPELL_EFFECT_SCHOOL_DAMAGE)
        .WithAttributesEx(SPELL_ATTR1_IS_CHANNELED).BuildUnique());
    EXPECT_FALSE(SpellBatching::IsBatchedHit(projectile.get(), PlayerVsPlayer()));
    EXPECT_FALSE(SpellBatching::IsBatchedHit(channel.get(), PlayerVsPlayer()));
}

TEST(SpellBatchingTest, GroundSpellsAreBatchedUnlessTriggered)
{
    // Shadowfury waits, a tick of Blizzard doesn't
    SpellBatchContext context = PlayerVsPlayer();
    context.HasDestination = true;
    EXPECT_TRUE(SpellBatching::IsBatchedHit(DamageSpell().get(), context));
    context.Triggered = true;
    EXPECT_FALSE(SpellBatching::IsBatchedHit(DamageSpell().get(), context));

    // a `spell_batching` row overrides it
    context.Flags = SPELL_BATCHING_FLAG_ALWAYS;
    EXPECT_TRUE(SpellBatching::IsBatchedHit(DamageSpell().get(), context));
}

TEST(SpellBatchingTest, SummonsDoNotWait)
{
    // Force of Nature: treants and an aura on the enemies there
    auto forceOfNature = Hostile(SpellInfoBuilder().WithId(90019)
        .WithEffect(0, SPELL_EFFECT_SUMMON)
        .WithEffect(1, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_PERIODIC_DUMMY).BuildUnique());
    SpellBatchContext context = PlayerVsPlayer();
    context.HasDestination = true;
    EXPECT_FALSE(SpellBatching::IsBatchedHit(forceOfNature.get(), context));
}

TEST(SpellBatchingTest, NextSwingSpellsAreBatchedLikeMelee)
{
    auto heroicStrike = Hostile(SpellInfoBuilder().WithId(90007).WithEffect(0, SPELL_EFFECT_WEAPON_DAMAGE)
        .WithAttributes(SPELL_ATTR0_ON_NEXT_SWING).BuildUnique());
    EXPECT_TRUE(SpellBatching::IsBatchedHit(heroicStrike.get(), PlayerVsPlayer()));
}

TEST(SpellBatchingTest, SelfHitsAreNotBatched)
{
    SpellBatchContext context = PlayerVsPlayer();
    context.TargetIsCaster = true;
    EXPECT_FALSE(SpellBatching::IsBatchedHit(DamageSpell().get(), context));

    // a buff on the caster only
    EXPECT_FALSE(SpellBatching::IsBatchedHit(AuraSpell(SPELL_AURA_MOD_STEALTH, TARGET_UNIT_CASTER).get(),
        PlayerVsPlayer()));
}

TEST(SpellBatchingTest, TriggeredSpells)
{
    SpellBatchContext context = PlayerVsPlayer();
    context.Triggered = true;

    // no parent: instant
    EXPECT_FALSE(SpellBatching::IsBatchedHit(DamageSpell().get(), context));

    // direct damage: batched, unless the proccing aura has SPELL_ATTR3_INSTANT_TARGET_PROCS
    auto direct = DamageSpell();
    direct->AttributesCu |= SPELL_ATTR0_CU_DIRECT_DAMAGE;
    EXPECT_TRUE(SpellBatching::IsBatchedHit(direct.get(), context));
    context.TriggeredByAura = true;
    context.TriggeredByInstantProcAura = true;
    EXPECT_FALSE(SpellBatching::IsBatchedHit(direct.get(), context));

    // otherwise it follows the spell that triggers it (Pounce's bleed follows Pounce)
    context = PlayerVsPlayer();
    context.Triggered = true;
    auto parent = StunTriggering(TARGET_UNIT_TARGET_ENEMY);
    auto selfParent = StunTriggering(TARGET_UNIT_CASTER);
    context.Parent = parent.get();
    EXPECT_TRUE(SpellBatching::IsBatchedHit(DamageSpell().get(), context));
    context.Parent = selfParent.get();
    EXPECT_FALSE(SpellBatching::IsBatchedHit(DamageSpell().get(), context));
    context.ParentFlags = SPELL_BATCHING_FLAG_ALWAYS;
    EXPECT_TRUE(SpellBatching::IsBatchedHit(DamageSpell().get(), context));
}

TEST(SpellBatchingTest, SpellsTriggeringOnTheirTargetAreBatched)
{
    // Pounce: a stun that triggers its bleed on the target; Shadowstep-like: triggers on the caster
    EXPECT_TRUE(SpellBatching::IsBatchedHit(StunTriggering(TARGET_UNIT_TARGET_ENEMY).get(), PlayerVsPlayer()));
    EXPECT_FALSE(SpellBatching::IsBatchedHit(StunTriggering(TARGET_UNIT_CASTER).get(), PlayerVsPlayer()));
}

TEST(SpellBatchingTest, MovementEffectsAndControlChangesAreNotBatched)
{
    auto charge = Hostile(SpellInfoBuilder().WithId(90008).WithEffect(0, SPELL_EFFECT_CHARGE)
        .WithEffect(1, SPELL_EFFECT_SCHOOL_DAMAGE).BuildUnique());
    EXPECT_FALSE(SpellBatching::IsBatchedHit(charge.get(), PlayerVsPlayer()));
    EXPECT_FALSE(SpellBatching::IsBatchedHit(AuraSpell(SPELL_AURA_MOD_CHARM).get(), PlayerVsPlayer()));
    EXPECT_FALSE(SpellBatching::IsBatchedHit(AuraSpell(SPELL_AURA_MOD_POSSESS).get(), PlayerVsPlayer()));
}

TEST(SpellBatchingTest, OverrideFlags)
{
    SpellBatchContext context = PlayerVsPlayer();
    context.Flags = SPELL_BATCHING_FLAG_NEVER;
    EXPECT_FALSE(SpellBatching::IsBatchedHit(DamageSpell().get(), context));

    // ALWAYS batches a player's triggered spell on another unit, but not one on the caster or from a creature
    context = PlayerVsPlayer();
    context.Flags = SPELL_BATCHING_FLAG_ALWAYS;
    context.Triggered = true;
    EXPECT_TRUE(SpellBatching::IsBatchedHit(DamageSpell().get(), context));
    context.TargetIsCaster = true;
    EXPECT_FALSE(SpellBatching::IsBatchedHit(DamageSpell().get(), context));
    context.TargetIsCaster = false;
    context.Caster = SpellBatchCaster::Other;
    EXPECT_FALSE(SpellBatching::IsBatchedHit(DamageSpell().get(), context));

    // ALWAYS_ANY also batches an effect on the caster (enrage procs) and a creature's cast
    context.Flags = SPELL_BATCHING_FLAG_ALWAYS_ANY;
    context.TargetIsCaster = true;
    EXPECT_TRUE(SpellBatching::IsBatchedHit(DamageSpell().get(), context));

    // but not a projectile
    auto projectile = Hostile(SpellInfoBuilder().WithId(90010).WithEffect(0, SPELL_EFFECT_SCHOOL_DAMAGE)
        .WithSpeed(20.0f).BuildUnique());
    EXPECT_FALSE(SpellBatching::IsBatchedHit(projectile.get(), context));

    // NEVER_VS_CREATURE: batched on players only
    context = PlayerVsPlayer();
    context.Flags = SPELL_BATCHING_FLAG_NEVER_VS_CREATURE;
    EXPECT_TRUE(SpellBatching::IsBatchedHit(AuraSpell(SPELL_AURA_MOD_STUN).get(), context));
    context.TargetIsPlayerControlled = false;
    EXPECT_FALSE(SpellBatching::IsBatchedHit(AuraSpell(SPELL_AURA_MOD_STUN).get(), context));

    // also for a triggered direct-damage spell, which batches without an override
    auto direct = DamageSpell();
    direct->AttributesCu |= SPELL_ATTR0_CU_DIRECT_DAMAGE;
    context.Triggered = true;
    EXPECT_FALSE(SpellBatching::IsBatchedHit(direct.get(), context));
    context.TargetIsPlayerControlled = true;
    EXPECT_TRUE(SpellBatching::IsBatchedHit(direct.get(), context));
}

TEST(SpellBatchingTest, PvPCombatEndsOnTheRegenTickAfterFiveSeconds)
{
    // refreshed on a boundary: the five retail lengths, one per regen tick phase (ms until the next tick)
    uint64 const now = 800;
    std::vector<std::pair<uint32, uint64>> const lengths =
        { { 400, 6400 }, { 800, 6800 }, { 1200, 5200 }, { 1600, 5600 }, { 2000, 6000 } };
    for (auto const& [untilTick, length] : lengths)
    {
        uint64 const nextRegenTick = now + untilTick;
        EXPECT_EQ(SpellBatching::GetPvPCombatEnd(now, 400, 5000, &nextRegenTick) - now, length)
            << "tick in " << untilTick;
    }

    // a refresh processed after a boundary belongs to that boundary's batch (800 here, not 1200)
    uint64 nextRegenTick = 2000;
    EXPECT_EQ(SpellBatching::GetPvPCombatEnd(1000, 400, 5000, &nextRegenTick), 6000u);

    // a tick that is already past (regen stopped while dead) still gives a tick of the same phase
    nextRegenTick = 200;
    EXPECT_EQ(SpellBatching::GetPvPCombatEnd(10000, 400, 5000, &nextRegenTick), 16400u);

    // no regen tick (a creature): the batch + 5 s
    EXPECT_EQ(SpellBatching::GetPvPCombatEnd(1000, 400, 5000, nullptr), 5800u);
}

TEST(SpellBatchingTest, PvPCombatEndIsABatchBoundaryForAnyWindow)
{
    // 2 s is not a multiple of 300 ms: ticks at 5000, 7000, 9000; the first past 8000 is seen on boundary 9000
    uint64 const nextRegenTick = 5000;
    EXPECT_EQ(SpellBatching::GetPvPCombatEnd(3000, 300, 5000, &nextRegenTick), 9000u);

    for (uint64 tick = 3000; tick < 5000; tick += 50)
    {
        uint64 const end = SpellBatching::GetPvPCombatEnd(3000, 300, 5000, &tick);
        EXPECT_EQ(end % 300, 0u) << "tick " << tick;
        EXPECT_GT(end, 8000u) << "tick " << tick;
        EXPECT_LE(end, 8000u + 2000u + 300u) << "tick " << tick;
    }
}

TEST(SpellBatchingTest, SanctuaryAbsorbsHitsLaunchedInItsBatchOrBefore)
{
    // a hit launched at 1050 belongs to the batch 800..1200
    EXPECT_TRUE(SpellBatching::IsAbsorbedBySanctuary(1050, 900, 400));   // Vanish earlier in the same batch
    EXPECT_TRUE(SpellBatching::IsAbsorbedBySanctuary(1050, 1100, 400));  // Vanish after the cast, before it lands
    EXPECT_TRUE(SpellBatching::IsAbsorbedBySanctuary(1050, 3000, 400));  // a projectile still in flight
    EXPECT_FALSE(SpellBatching::IsAbsorbedBySanctuary(1050, 700, 400));  // Vanish in the batch before
    EXPECT_FALSE(SpellBatching::IsAbsorbedBySanctuary(1050, 0, 400));    // never vanished

    // past 2^32 ms (49.7 days) of uptime
    uint64 const late = uint64(400) << 24; // a batch boundary
    EXPECT_TRUE(SpellBatching::IsAbsorbedBySanctuary(late + 1050, late + 900, 400));
    EXPECT_FALSE(SpellBatching::IsAbsorbedBySanctuary(late + 1050, late + 700, 400));
}

TEST(SpellBatchingTest, InterruptsAreBatchedOnlyWhenListed)
{
    // an interrupt alone is no batched effect (Kick); listed in spell_batching, it lands with its batch
    auto kick = Hostile(SpellInfoBuilder().WithId(90009).WithEffect(0, SPELL_EFFECT_INTERRUPT_CAST)
        .WithEffectImplicitTargets(0, TARGET_UNIT_TARGET_ENEMY).BuildUnique());
    EXPECT_FALSE(SpellBatching::IsBatchedHit(kick.get(), PlayerVsPlayer()));

    SpellBatchContext context = PlayerVsPlayer();
    context.Flags = SPELL_BATCHING_FLAG_ALWAYS;
    EXPECT_TRUE(SpellBatching::IsBatchedHit(kick.get(), context));
}

TEST(SpellBatchingTest, AParentListedAlwaysAnyPullsItsChildren)
{
    SpellBatchContext context = PlayerVsPlayer();
    context.Triggered = true;
    auto selfParent = StunTriggering(TARGET_UNIT_CASTER);
    context.Parent = selfParent.get();
    context.ParentFlags = SPELL_BATCHING_FLAG_ALWAYS_ANY;
    EXPECT_TRUE(SpellBatching::IsBatchedHit(DamageSpell().get(), context));
}
