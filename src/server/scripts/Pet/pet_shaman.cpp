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

/*
 * Ordered alphabetically using scriptname.
 * Scriptnames of files in this file should be prefixed with "npc_pet_sha_".
 */

#include "CreatureScript.h"
#include "Player.h"
#include "ScriptedCreature.h"

enum ShamanSpells
{
    SPELL_SHAMAN_ANGEREDEARTH   = 36213,
    SPELL_SHAMAN_FIREBLAST      = 57984,
    SPELL_SHAMAN_FIRENOVA       = 12470
};

enum ShamanEvents
{
    // Earth Elemental
    EVENT_SHAMAN_ANGEREDEARTH   = 1,
    // Fire Elemental
    EVENT_SHAMAN_FIRENOVA       = 1,
    EVENT_SHAMAN_FIREBLAST      = 2
};

enum ShamanTotems
{
    NPC_EARTH_ELEMENTAL_TOTEM   = 15430,
    NPC_FIRE_ELEMENTAL_TOTEM    = 15439
};

static void FollowElementalTotem(Creature* elemental, SummonSlot slot, uint32 totemEntry)
{
    Unit* owner = elemental->GetOwner();
    if (!owner || !elemental->IsAlive())
        return;

    Creature* totem = ObjectAccessor::GetCreature(*elemental, owner->m_SummonSlot[slot]);
    if (!totem || totem->GetEntry() != totemEntry)
        return;

    elemental->GetMotionMaster()->Clear(false);
    elemental->GetMotionMaster()->MoveFollow(totem, PET_FOLLOW_DIST, elemental->GetFollowAngle(), MOTION_SLOT_ACTIVE);
}

struct npc_pet_shaman_earth_elemental : public ScriptedAI
{
    npc_pet_shaman_earth_elemental(Creature* creature) : ScriptedAI(creature), _initAttack(true) { }

    void JustEngagedWith(Unit*) override
    {
        _events.Reset();
        _events.ScheduleEvent(EVENT_SHAMAN_ANGEREDEARTH, 0ms);
    }

    void InitializeAI() override { }

    void EnterEvadeMode(EvadeReason why) override
    {
        ScriptedAI::EnterEvadeMode(why);
        FollowElementalTotem(me, SUMMON_SLOT_TOTEM_EARTH, NPC_EARTH_ELEMENTAL_TOTEM);
    }

    void UpdateAI(uint32 diff) override
    {
        if (_initAttack)
        {
            if (!me->IsInCombat())
                if (Player* owner = me->GetCharmerOrOwnerPlayerOrPlayerItself())
                    if (Unit* target = owner->GetSelectedUnit())
                        if (me->CanCreatureAttack(target))
                            AttackStart(target);
            if (!me->GetVictim())
                FollowElementalTotem(me, SUMMON_SLOT_TOTEM_EARTH, NPC_EARTH_ELEMENTAL_TOTEM);
            _initAttack = false;
        }

        if (!UpdateVictim())
            return;

        _events.Update(diff);

        if (_events.ExecuteEvent() == EVENT_SHAMAN_ANGEREDEARTH)
        {
            DoCastVictim(SPELL_SHAMAN_ANGEREDEARTH);
            _events.ScheduleEvent(EVENT_SHAMAN_ANGEREDEARTH, 5s, 20s);
        }

        DoMeleeAttackIfReady();
    }

private:
    EventMap _events;
    bool _initAttack;
};

struct npc_pet_shaman_fire_elemental : public ScriptedAI
{
    npc_pet_shaman_fire_elemental(Creature* creature) : ScriptedAI(creature), _initAttack(true) { }

    void InitializeAI() override { }

    void JustEngagedWith(Unit*) override
    {
        _events.Reset();
        _events.ScheduleEvent(EVENT_SHAMAN_FIRENOVA, 5s, 20s);
        _events.ScheduleEvent(EVENT_SHAMAN_FIREBLAST, 5s, 20s);
    }

    void EnterEvadeMode(EvadeReason why) override
    {
        ScriptedAI::EnterEvadeMode(why);
        FollowElementalTotem(me, SUMMON_SLOT_TOTEM_FIRE, NPC_FIRE_ELEMENTAL_TOTEM);
    }

    void UpdateAI(uint32 diff) override
    {
        if (_initAttack)
        {
            if (!me->IsInCombat())
                if (Player* owner = me->GetCharmerOrOwnerPlayerOrPlayerItself())
                    if (Unit* target = owner->GetSelectedUnit())
                        if (me->CanCreatureAttack(target))
                            AttackStart(target);
            if (!me->GetVictim())
                FollowElementalTotem(me, SUMMON_SLOT_TOTEM_FIRE, NPC_FIRE_ELEMENTAL_TOTEM);
            _initAttack = false;
        }

        if (!UpdateVictim())
            return;

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        _events.Update(diff);
        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_SHAMAN_FIRENOVA:
                    me->CastSpell(me, SPELL_SHAMAN_FIRENOVA, false);
                    _events.ScheduleEvent(EVENT_SHAMAN_FIRENOVA, 8s, 15s);
                    break;
                case EVENT_SHAMAN_FIREBLAST:
                    me->CastSpell(me->GetVictim(), SPELL_SHAMAN_FIREBLAST, false);
                    _events.ScheduleEvent(EVENT_SHAMAN_FIREBLAST, 4s, 8s);
                    break;
                default:
                    break;
            }
        }

        DoMeleeAttackIfReady();
    }

private:
    EventMap _events;
    bool _initAttack;
};

void AddSC_shaman_pet_scripts()
{
    RegisterCreatureAI(npc_pet_shaman_earth_elemental);
    RegisterCreatureAI(npc_pet_shaman_fire_elemental);
}
