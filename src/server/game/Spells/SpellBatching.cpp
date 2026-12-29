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
#include "EventProcessor.h"
#include "GameTime.h"
#include "SpellInfo.h"
#include "Unit.h"
#include "World.h"
#include "WorldConfig.h"
#include <algorithm>

uint32 SpellBatching::GetDelayToNextBatch(uint64 nowMs, uint32 window)
{
    if (!window)
        return 0;

    // the boundary is shared by every unit, so two casts in the same window resolve together
    return window - uint32(nowMs % window);
}

uint32 SpellBatching::GetDelayToNextBatch()
{
    return GetDelayToNextBatch(GameTime::GetGameTimeMS().count(), GetWindow());
}

bool SpellBatching::IsEnabled()
{
    return GetWindow() != 0;
}

uint32 SpellBatching::GetWindow()
{
    if (!sWorld->getBoolConfig(CONFIG_SPELL_BATCHING_ENABLED))
        return 0;

    return sWorld->getIntConfig(CONFIG_SPELL_BATCHING_WINDOW);
}

uint64 SpellBatching::CalculateEventTime(EventProcessor const& events, uint32 queueDelay)
{
    if (uint32 delay = GetDelayToNextBatch())
        return events.CalculateTime(delay);

    return events.CalculateQueueTime(queueDelay);
}

bool SpellBatching::IsAbsorbedBySanctuary(uint64 launchTime, uint64 lastSanctuaryTime)
{
    return IsAbsorbedBySanctuary(launchTime, lastSanctuaryTime, GetWindow());
}

bool SpellBatching::IsAbsorbedBySanctuary(uint64 launchTime, uint64 lastSanctuaryTime, uint32 window)
{
    if (!lastSanctuaryTime)
        return false;

    uint64 const batchStart = window ? launchTime / window * window : launchTime;
    return lastSanctuaryTime >= batchStart;
}

namespace
{
    // whether the spell's own data (and its `spell_batching` flags) make its hit wait for the batch
    bool CanBeDelayed(SpellInfo const* spellInfo, uint8 flags, bool targetIsPlayerControlled)
    {
        if ((flags & SPELL_BATCHING_FLAG_NEVER) ||
            (!targetIsPlayerControlled && (flags & SPELL_BATCHING_FLAG_NEVER_VS_CREATURE)))
            return false;

        if (flags & (SPELL_BATCHING_FLAG_ALWAYS | SPELL_BATCHING_FLAG_ALWAYS_ANY))
            return true;

        // the target is gone or changes hands; a late hit would act on the wrong state
        if (spellInfo->HasEffect(SPELL_EFFECT_INSTAKILL) || spellInfo->HasAura(SPELL_AURA_MOD_POSSESS) ||
            spellInfo->HasAura(SPELL_AURA_MOD_POSSESS_PET) || spellInfo->HasAura(SPELL_AURA_MOD_CHARM) ||
            spellInfo->HasAura(SPELL_AURA_AOE_CHARM) || spellInfo->HasAura(SPELL_AURA_CLONE_CASTER))
            return false;

        for (SpellEffectInfo const& effect : spellInfo->GetEffects())
        {
            switch (effect.Effect)
            {
                // the summon would wait with the other effects (Force of Nature)
                case SPELL_EFFECT_SUMMON:
                // movement and rune effects run at launch: delaying the hit would split the spell in two
                case SPELL_EFFECT_CHARGE:
                case SPELL_EFFECT_CHARGE_DEST:
                case SPELL_EFFECT_JUMP:
                case SPELL_EFFECT_JUMP_DEST:
                case SPELL_EFFECT_LEAP_BACK:
                case SPELL_EFFECT_ACTIVATE_RUNE:
                    return false;
                // a spell triggering one on its caster (Shadowstep); other triggered spells follow their batched parent
                case SPELL_EFFECT_TRIGGER_SPELL:
                    if (effect.TargetA.GetTarget() == TARGET_UNIT_CASTER)
                        return false;

                    break;
                default:
                    break;
            }
        }

        for (uint8 i = 0; i < MAX_SPELL_EFFECTS; ++i)
        {
            SpellEffectInfo const& effect = spellInfo->Effects[i];
            if (!effect.IsEffect())
                continue;

            switch (effect.ApplyAuraName)
            {
                case SPELL_AURA_MOD_CONFUSE:
                case SPELL_AURA_MOD_FEAR:
                case SPELL_AURA_MOD_STUN:
                case SPELL_AURA_MOD_ROOT:
                case SPELL_AURA_TRANSFORM:
                case SPELL_AURA_MOD_DISARM:
                    if (!spellInfo->IsPositiveEffect(i))
                        return true;

                    break;
                default:
                    break;
            }

            switch (effect.Effect)
            {
                case SPELL_EFFECT_SCHOOL_DAMAGE:
                case SPELL_EFFECT_WEAPON_DAMAGE:
                case SPELL_EFFECT_WEAPON_DAMAGE_NOSCHOOL:
                case SPELL_EFFECT_NORMALIZED_WEAPON_DMG:
                case SPELL_EFFECT_WEAPON_PERCENT_DAMAGE:
                case SPELL_EFFECT_HEALTH_LEECH:
                    if (!spellInfo->IsPositiveEffect(i))
                        return true;

                    break;
                case SPELL_EFFECT_HEAL:
                case SPELL_EFFECT_DISPEL:
                case SPELL_EFFECT_DISPEL_MECHANIC:
                case SPELL_EFFECT_STEAL_BENEFICIAL_BUFF:
                    return true;
                case SPELL_EFFECT_APPLY_AURA:
                    if (effect.TargetA.GetTarget() != TARGET_UNIT_CASTER)
                        return true;

                    break;
                default:
                    break;
            }
        }

        return false;
    }
}

uint64 SpellBatching::GetPvPCombatEnd(uint64 now, uint32 window, uint32 timeout, uint64 const* nextRegenTick)
{
    constexpr uint64 REGEN_TICK = 2 * IN_MILLISECONDS;

    // a batched hit runs in the first update after its boundary: that boundary is the batch it belongs to
    uint64 const end = now / window * window + timeout;
    if (!nextRegenTick)
        return end;

    auto const boundaryOf = [window](uint64 time) { return (time + window - 1) / window * window; };

    // skip the ticks that are too early (also a stale tick: regen stops while dead), then take the first one whose
    // boundary is past the end
    uint64 tick = *nextRegenTick;
    if (tick < end)
        tick += (end - tick) / REGEN_TICK * REGEN_TICK;

    while (boundaryOf(tick) <= end)
        tick += REGEN_TICK;

    return boundaryOf(tick);
}

SpellBatchCaster SpellBatching::GetCasterType(Unit const* caster)
{
    if (!caster)
        return SpellBatchCaster::Other;

    if (caster->IsPlayer())
        return SpellBatchCaster::PlayerOrPet;

    if (!caster->IsCharmedOwnedByPlayerOrPlayer())
        return SpellBatchCaster::Other;

    // the player's own pet or guardian, also while its owner possesses it (Eyes of the Beast)
    ObjectGuid const charmerGuid = caster->GetCharmerGUID();
    if (caster->IsGuardian() && !caster->IsVehicle() && (!charmerGuid || charmerGuid == caster->GetOwnerGUID()))
        return SpellBatchCaster::PlayerOrPet;

    return SpellBatchCaster::PlayerDriven;
}

bool SpellBatching::IsBatchedHit(SpellInfo const* spellInfo, SpellBatchContext const& context)
{
    // these already resolve on their own timing: travel time, channel ticks, auto shot
    if (spellInfo->Speed > 0.0f || spellInfo->IsChanneled() || context.AutoRepeat ||
        spellInfo->IsAutoRepeatRangedSpell())
        return false;

    if ((context.Flags & SPELL_BATCHING_FLAG_NEVER) || context.Caster == SpellBatchCaster::PlayerDriven)
        return false;

    // checked before the caster and target rules: effects on the caster (enrage procs) and creature spells
    if (context.Flags & SPELL_BATCHING_FLAG_ALWAYS_ANY)
        return true;

    // effects on the caster itself land at once
    if (context.TargetIsCaster)
        return false;

    // only players and their pets, except drains (a creature's Drain Life waits for the batch too)
    if (context.Caster == SpellBatchCaster::Other && !spellInfo->HasEffect(SPELL_EFFECT_HEALTH_LEECH))
        return false;

    if (context.Flags & SPELL_BATCHING_FLAG_ALWAYS)
        return true;

    // an override wins over the triggered-spell rules below
    if ((context.Flags & SPELL_BATCHING_FLAG_NEVER_VS_CREATURE) && !context.TargetIsPlayerControlled)
        return false;

    if (context.Triggered)
    {
        // ticks and explosions on the ground (Blizzard, traps, Living Bomb); Shadowfury itself waits like other casts
        if (context.TriggeredByInstantProcAura || context.HasDestination)
            return false;

        if (spellInfo->HasAttribute(SPELL_ATTR0_CU_DIRECT_DAMAGE))
            return true;

        if (context.TriggeredByAura && spellInfo->ProcCharges && spellInfo->ProcFlags && !spellInfo->IsPositive())
            return true;

        // otherwise a triggered spell follows the spell that triggers it
        return context.Parent && CanBeDelayed(context.Parent, context.ParentFlags, context.TargetIsPlayerControlled);
    }

    return CanBeDelayed(spellInfo, context.Flags, context.TargetIsPlayerControlled);
}
