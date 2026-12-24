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

#ifndef ACORE_SPELL_BATCHING_H
#define ACORE_SPELL_BATCHING_H

#include "Define.h"

class EventProcessor;
class SpellInfo;
class Unit;

// `spell_batching`.`Flags`
enum SpellBatchingFlags : uint8
{
    SPELL_BATCHING_FLAG_ALWAYS            = 0x01, // batch a player's cast on another unit the rules would not (procs)
    SPELL_BATCHING_FLAG_NEVER             = 0x02, // never batch
    SPELL_BATCHING_FLAG_NEVER_VS_CREATURE = 0x04, // never batch on a target no player controls
    SPELL_BATCHING_FLAG_ALWAYS_ANY        = 0x08, // batch on any unit, for creatures too (enrage on self)

    SPELL_BATCHING_FLAG_ALL               = SPELL_BATCHING_FLAG_ALWAYS | SPELL_BATCHING_FLAG_NEVER |
                                            SPELL_BATCHING_FLAG_NEVER_VS_CREATURE | SPELL_BATCHING_FLAG_ALWAYS_ANY
};

// Whose cast it is, for the batching rules
enum class SpellBatchCaster : uint8
{
    Other,          // creatures and gameobjects: only drains and SPELL_BATCHING_FLAG_ALWAYS_ANY spells wait
    PlayerOrPet,    // a player, or a player's own pet or guardian: the rules apply
    PlayerDriven    // anything else a player controls (vehicle, charmed or possessed creature, totem, quest summon):
                    // never waits, whatever the flags, as control, faction and kill credit can be gone by the boundary
};

// What the batching rules need to know about one cast on one target.
struct SpellBatchContext
{
    SpellBatchCaster Caster = SpellBatchCaster::Other;
    bool TargetIsCaster = false;
    bool TargetIsPlayerControlled = false;
    bool Triggered = false;
    bool TriggeredByAura = false;               // cast by an aura's proc
    bool TriggeredByInstantProcAura = false;    // ... whose aura has SPELL_ATTR3_INSTANT_TARGET_PROCS
    bool HasDestination = false;                // has a target location (Shadowfury, Howling Blast)
    bool AutoRepeat = false;
    uint8 Flags = 0;                            // SpellBatchingFlags from `spell_batching`
    SpellInfo const* Parent = nullptr;          // the spell that triggers this one (SpellMgr::GetSpellBatchingParent)
    uint8 ParentFlags = 0;                      // the parent's SpellBatchingFlags
};

namespace SpellBatching
{
    // Milliseconds from now until the next shared batch boundary; 0 when window is 0.
    AC_GAME_API uint32 GetDelayToNextBatch(uint64 nowMs, uint32 window);

    // Same, from game time and the configured window; 0 when batching is off.
    AC_GAME_API uint32 GetDelayToNextBatch();

    // Whether batching is on (SpellBatching.Enabled and a window above 0).
    AC_GAME_API bool IsEnabled();

    // Configured window in milliseconds, 0 when batching is off.
    AC_GAME_API uint32 GetWindow();

    // Event time of the next batch boundary on this processor; without batching, the end of its current queueDelay
    // step (EventProcessor::CalculateQueueTime). For work that runs after the current spell: DoT munching, spell
    // magnet charges.
    AC_GAME_API uint64 CalculateEventTime(EventProcessor const& events, uint32 queueDelay);

    // With batching: whether a hostile hit launched at launchTime (game time, ms) is absorbed by the target's
    // Sanctuary (Vanish). It is when the Sanctuary came during the batch the hit was launched in, or later.
    AC_GAME_API bool IsAbsorbedBySanctuary(uint64 launchTime, uint64 lastSanctuaryTime);
    AC_GAME_API bool IsAbsorbedBySanctuary(uint64 launchTime, uint64 lastSanctuaryTime, uint32 window);

    // Game time (ms) a unit's PvP combat refreshed at now ends: on its 2 s regen tick (nextRegenTick: game time of
    // the next one), the first one more than timeout after the batch the refresh belongs to, seen on its batch
    // boundary. With 400 ms batches and a 5 s timeout combat lasts 5.2 to 6.8 s. Without a regen tick: that
    // batch + timeout.
    AC_GAME_API uint64 GetPvPCombatEnd(uint64 now, uint32 window, uint32 timeout, uint64 const* nextRegenTick);

    AC_GAME_API SpellBatchCaster GetCasterType(Unit const* caster);

    // Whether this spell's hit on one target waits for the next batch.
    AC_GAME_API bool IsBatchedHit(SpellInfo const* spellInfo, SpellBatchContext const& context);
}

#endif
