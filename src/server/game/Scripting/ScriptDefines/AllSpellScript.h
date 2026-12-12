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

#ifndef SCRIPT_OBJECT_ALL_SPELL_SCRIPT_H_
#define SCRIPT_OBJECT_ALL_SPELL_SCRIPT_H_

#include "ScriptObject.h"
#include <vector>

enum AllSpellHook
{
    ALLSPELLHOOK_ON_CALC_MAX_DURATION,
    ALLSPELLHOOK_ON_SPELL_CHECK_CAST,
    ALLSPELLHOOK_CAN_PREPARE,
    ALLSPELLHOOK_CAN_SCALING_EVERYTHING,
    ALLSPELLHOOK_CAN_SELECT_SPEC_TALENT,
    ALLSPELLHOOK_ON_SCALE_AURA_UNIT_ADD,
    ALLSPELLHOOK_ON_REMOVE_AURA_SCALE_TARGETS,
    ALLSPELLHOOK_ON_BEFORE_AURA_RANK_FOR_LEVEL,
    ALLSPELLHOOK_ON_DUMMY_EFFECT_GAMEOBJECT,
    ALLSPELLHOOK_ON_DUMMY_EFFECT_CREATURE,
    ALLSPELLHOOK_ON_DUMMY_EFFECT_ITEM,
    ALLSPELLHOOK_ON_CAST_CANCEL,
    ALLSPELLHOOK_ON_CAST,
    ALLSPELLHOOK_ON_PREPARE,
    ALLSPELLHOOK_ON_IS_AURA_EXCLUSIVE_BY_SPECIFIC_WITH,
    ALLSPELLHOOK_HASTE_AFFECTS_PERIODIC_DURATION,
    ALLSPELLHOOK_HASTE_AFFECTS_ALL_PERIODIC_TICKS,
    ALLSPELLHOOK_END
};

enum SpellCastResult : uint8;
enum SpellEffIndex : uint8;

class AllSpellScript : public ScriptObject
{
protected:
    AllSpellScript(char const* name, std::vector<uint16> enabledHooks = std::vector<uint16>());

public:
    [[nodiscard]] bool IsDatabaseBound() const override { return false; }

    // Calculate max duration in applying aura
    virtual void OnCalcMaxDuration(Aura const* /*aura*/, int32& /*maxDuration*/) { }

    virtual void OnSpellCheckCast(Spell* /*spell*/, bool /*strict*/, SpellCastResult& /*res*/) { }

    [[nodiscard]] virtual bool CanPrepare(Spell* /*spell*/, SpellCastTargets const* /*targets*/, AuraEffect const* /*triggeredByAura*/) { return true; }

    [[nodiscard]] virtual bool CanScalingEverything(Spell* /*spell*/) { return false; }

    [[nodiscard]] virtual bool CanSelectSpecTalent(Spell* /*spell*/) { return true; }

    /**
     * @brief Chooses how haste scales the total duration of a periodic aura that is
     * already haste-affected (native SPELL_ATTR5_SPELL_HASTE_AFFECTS_PERIODIC attribute
     * or a granted SPELL_AURA_PERIODIC_HASTE aura).
     * @param spellInfo the aura's spell info.
     * @param caster the aura's caster.
     * @return true (default) to keep legacy WotLK behavior: haste scales the aura's
     * total duration proportionally, same as the tick period. false switches to
     * Cata-style behavior instead: duration is rounded to the nearest whole number of
     * (already-hasted) ticks via Unit::CalcHastePeriodicTickAlignedDuration.
     */
    [[nodiscard]] virtual bool HasteAffectsPeriodicDuration(SpellInfo const* /*spellInfo*/, Unit* /*caster*/)
    {
        return true;
    }

    /**
     * @brief Widens haste-affects-periodic handling to spells that don't carry the
     * native SPELL_ATTR5_SPELL_HASTE_AFFECTS_PERIODIC attribute or a granted
     * SPELL_AURA_PERIODIC_HASTE aura.
     * @param spellInfo the aura's spell info.
     * @param caster the aura's caster.
     * @return true to include this spell; default false is a no-op, only the native
     * condition applies. When true, HasteAffectsPeriodicDuration still decides legacy
     * vs. Cata-style math for the now-included spell.
     */
    [[nodiscard]] virtual bool HasteAffectsAllPeriodicTicks(SpellInfo const* /*spellInfo*/, Unit* /*caster*/)
    {
        return false;
    }

    virtual void OnScaleAuraUnitAdd(Spell* /*spell*/, Unit* /*target*/, uint32 /*effectMask*/, bool /*checkIfValid*/, bool /*implicit*/, uint8 /*auraScaleMask*/, TargetInfo& /*targetInfo*/) { }

    virtual void OnRemoveAuraScaleTargets(Spell* /*spell*/, TargetInfo& /*targetInfo*/, uint8 /*auraScaleMask*/, bool& /*needErase*/) { }

    virtual void OnBeforeAuraRankForLevel(SpellInfo const* /*spellInfo*/, SpellInfo const* /*latestSpellInfo*/, uint8 /*level*/) { }

    virtual void OnIsAuraExclusiveBySpecificWith(SpellInfo const* /*spellInfo*/, SpellInfo const* /*otherSpellInfo*/, bool& /*isExclusive*/) { }

    /**
     * @brief This hook called after spell dummy effect
     *
     * @param caster Contains information about the WorldObject
     * @param spellID Contains information about the spell id
     * @param effIndex Contains information about the SpellEffIndex
     * @param gameObjTarget Contains information about the GameObject
     */
    virtual void OnDummyEffect(WorldObject* /*caster*/, uint32 /*spellID*/, SpellEffIndex /*effIndex*/, GameObject* /*gameObjTarget*/) { }

    /**
     * @brief This hook called after spell dummy effect
     *
     * @param caster Contains information about the WorldObject
     * @param spellID Contains information about the spell id
     * @param effIndex Contains information about the SpellEffIndex
     * @param creatureTarget Contains information about the Creature
     */
    virtual void OnDummyEffect(WorldObject* /*caster*/, uint32 /*spellID*/, SpellEffIndex /*effIndex*/, Creature* /*creatureTarget*/) { }

    /**
     * @brief This hook called after spell dummy effect
     *
     * @param caster Contains information about the WorldObject
     * @param spellID Contains information about the spell id
     * @param effIndex Contains information about the SpellEffIndex
     * @param itemTarget Contains information about the Item
     */
    virtual void OnDummyEffect(WorldObject* /*caster*/, uint32 /*spellID*/, SpellEffIndex /*effIndex*/, Item* /*itemTarget*/) { }

    virtual void OnSpellCastCancel(Spell* /*spell*/, Unit* /*caster*/, SpellInfo const* /*spellInfo*/, bool /*bySelf*/) { }

    virtual void OnSpellCast(Spell* /*spell*/, Unit* /*caster*/, SpellInfo const* /*spellInfo*/, bool /*skipCheck*/) { }

    virtual void OnSpellPrepare(Spell* /*spell*/, Unit* /*caster*/, SpellInfo const* /*spellInfo*/) { }
};

// Compatibility for old scripts
using SpellSC = AllSpellScript;

#endif
