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

#include "Creature.h"
#include "CreatureScript.h"
#include "Duration.h"
#include "EventMap.h"
#include "InstanceScript.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "Random.h"
#include "ScriptedCreature.h"
#include "ScriptedEscortAI.h"
#include "TemporarySummon.h"
#include "halls_of_lightning.h"

enum BjarngrimSpells
{
    // DEFENSIVE STANCE
    SPELL_DEFENSIVE_STANCE              = 53790,
    SPELL_DEFENSIVE_AURA                = 41105,
    SPELL_BJARNGRIM_REFLECTION          = 36096,
    SPELL_KNOCK_AWAY                    = 52029,
    SPELL_IRONFORM                      = 52022,

    // BERSERKER STANCE
    SPELL_BERSERKER_STANCE              = 53791,
    SPELL_BERSERKER_AURA                = 41107,
    SPELL_INTERCEPT                     = 58769,
    SPELL_CLEAVE                        = 15284,
    SPELL_WHIRLWIND                     = 52027,

    // BATTLE STANCE
    SPELL_BATTLE_STANCE                 = 53792,
    SPELL_BATTLE_AURA                   = 41106,
    SPELL_PUMMEL                        = 12555,
    SPELL_MORTAL_STRIKE                 = 16856,
    SPELL_SLAM                          = 52026,

    // OTHER SPELLS
    SPELL_CHARGE_UP                     = 52098,      // only used when starting walk from one platform to the other
    SPELL_TEMPORARY_ELECTRICAL_CHARGE   = 52092,

    // STORMFORGED LIEUTENANT
    SPELL_ARC_WELD                      = 59085,
    SPELL_RENEW_STEEL                   = 52774,
};

enum BjarngrimStances
{
    STANCE_DEFENSIVE                    = 1,
    STANCE_BERSERKER                    = 2,
    STANCE_BATTLE                       = 3,
};

enum BjarngrimNPCs
{
    NPC_STORMFORGED_LIEUTENANT          = 29240,
};

enum BjarngrimEquipment
{
    EQUIP_SWORD                         = 37871,
    EQUIP_SHIELD                        = 35642,
    EQUIP_MACE                          = 43623,
};

enum BjarngrimEvents
{
    EVENT_BJARNGRIM_CHANGE_STANCE       = 1,

    // DEFENSIVE STANCE
    EVENT_BJARNGRIM_REFLECTION          = 11,
    EVENT_BJARNGRIM_KNOCK               = 12,
    EVENT_BJARNGRIM_IRONFORM            = 13,

    // BERSERKER STANCE
    EVENT_BJARNGRIM_INTERCEPT           = 21,
    EVENT_BJARNGRIM_CLEAVE              = 22,
    EVENT_BJARNGRIM_WHIRLWIND           = 23,

    // BATTLE STANCE
    EVENT_BJARNGRIM_PUMMEL              = 31,
    EVENT_BJARNGRIM_MORTAL_STRIKE       = 32,
    EVENT_BJARNGRIM_SLAM                = 33,

    // STORMFORGED LIEUTENANT
    EVENT_ARC_WELD                      = 41,
    EVENT_RENEW_STEEL                   = 42,

    // CHARGE UP
    EVENT_CHARGE_UP                     = 51,
};

enum BjarngrimWaypoints
{
    WAYPOINT_FIRST_CHARGE_UP            = 1,
    WAYPOINT_FIRST_PLATFORM             = 2,
    WAYPOINT_FIRST_DISCHARGE            = 3,
    WAYPOINT_SECOND_CHARGE_UP           = 4,
    WAYPOINT_SECOND_PLATFORM            = 5,
    WAYPOINT_SECOND_DISCHARGE           = 6,
    WAYPOINT_PATH_END                   = 7,
};

enum BjarngrimTexts
{
    SAY_AGGRO                           = 0,
    SAY_DEFENSIVE_STANCE                = 1,
    SAY_BATTLE_STANCE                   = 2,
    SAY_BERSERKER_STANCE                = 3,
    SAY_SLAY                            = 4,
    SAY_DEATH                           = 5,
    EMOTE_DEFENSIVE_STANCE              = 6,
    EMOTE_BATTLE_STANCE                 = 7,
    EMOTE_BERSERKER_STANCE              = 8,
};

struct boss_bjarngrim : public npc_escortAI
{
    boss_bjarngrim(Creature* creature) : npc_escortAI(creature), _instance(creature->GetInstanceScript()), _summons(creature), _stance(STANCE_BATTLE)
    {
        InitializeWaypoints();
        me->SetWalk(true);
        Start(true, ObjectGuid::Empty, nullptr, false, true);
    }

    void InitializeWaypoints()
    {
        AddWaypoint(WAYPOINT_FIRST_CHARGE_UP, 1262.0f, -26.9f, 33.5f, 10000);
        AddWaypoint(WAYPOINT_FIRST_PLATFORM, 1262.18f, 99.3f, 33.5f, 10000);
        AddWaypoint(WAYPOINT_FIRST_DISCHARGE, 1262.0f, -26.9f, 33.5f, 0);
        AddWaypoint(WAYPOINT_SECOND_CHARGE_UP, 1332.0f, -26.6f, 40.18f, 10000);
        AddWaypoint(WAYPOINT_SECOND_PLATFORM, 1395.092f, 36.6425f, 50.038f, 10000);
        AddWaypoint(WAYPOINT_SECOND_DISCHARGE, 1332.0f, -26.6f, 40.18f, 0);
        AddWaypoint(WAYPOINT_PATH_END, 1262.0f, -26.9f, 33.5f, 0);
    }

    void JustRespawned() override
    {
        npc_escortAI::JustRespawned();
        me->SetWalk(true);
        Start(true, ObjectGuid::Empty, nullptr, false, true);
    }

    void Reset() override
    {
        events.Reset();
        _summons.DespawnAll();

        for (uint8 i = 0; i < 2; ++i)
        {
            if (Creature* dwarf = me->SummonCreature(NPC_STORMFORGED_LIEUTENANT, me->GetPositionX() + urand(4, 12), me->GetPositionY() + urand(4, 12), me->GetPositionZ()))
            {
                float angle = i == 0 ? 2.5f : 3.78f;
                // Keep following as the default movement when chase/evade movement ends.
                dwarf->GetMotionMaster()->MoveFollow(me, 3.0f, angle, MOTION_SLOT_IDLE);
                _summons.Summon(dwarf);
            }
        }

        me->RemoveAllAuras();

        _instance->SetBossState(DATA_BJARNGRIM, NOT_STARTED);

        DoCastSelf(SPELL_BATTLE_STANCE, true);
        SetEquipmentSlots(false, EQUIP_SWORD, EQUIP_SHIELD, EQUIP_NO_CHANGE);
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        me->SetInCombatWithZone();
        Talk(SAY_AGGRO);

        RollStance(STANCE_BATTLE);

        events.ScheduleEvent(EVENT_BJARNGRIM_CHANGE_STANCE, 20s);

        // DEFENSIVE STANCE
        events.ScheduleEvent(EVENT_BJARNGRIM_REFLECTION, 8s, STANCE_DEFENSIVE);
        events.ScheduleEvent(EVENT_BJARNGRIM_KNOCK, 16s, STANCE_DEFENSIVE);
        events.ScheduleEvent(EVENT_BJARNGRIM_IRONFORM, 12s, STANCE_DEFENSIVE);

        // BERSERKER STANCE
        events.ScheduleEvent(EVENT_BJARNGRIM_INTERCEPT, 23s, STANCE_BERSERKER);
        events.ScheduleEvent(EVENT_BJARNGRIM_CLEAVE, 25s, STANCE_BERSERKER);
        events.ScheduleEvent(EVENT_BJARNGRIM_WHIRLWIND, 26s, STANCE_BERSERKER);

        // BATTLE STANCE
        events.ScheduleEvent(EVENT_BJARNGRIM_PUMMEL, 5s, STANCE_BATTLE);
        events.ScheduleEvent(EVENT_BJARNGRIM_MORTAL_STRIKE, 24s, STANCE_BATTLE);
        events.ScheduleEvent(EVENT_BJARNGRIM_SLAM, 30s, STANCE_BATTLE);

        _instance->SetBossState(DATA_BJARNGRIM, IN_PROGRESS);
        _instance->SetData(DATA_BJARNGRIM_ACHIEVEMENT, me->HasAura(SPELL_TEMPORARY_ELECTRICAL_CHARGE));
    }

    void KilledUnit(Unit* victim) override
    {
        if (!victim->IsPlayer())
            return;

        Talk(SAY_SLAY);
    }

    void JustDied(Unit* /*killer*/) override
    {
        Talk(SAY_DEATH);
        _instance->SetBossState(DATA_BJARNGRIM, DONE);
    }

    void RemoveStanceAura(uint8 stance)
    {
        switch (stance)
        {
            case STANCE_DEFENSIVE:
                me->RemoveAura(SPELL_DEFENSIVE_STANCE);
                me->RemoveAura(SPELL_DEFENSIVE_AURA);
                break;
            case STANCE_BERSERKER:
                me->RemoveAura(SPELL_BERSERKER_STANCE);
                me->RemoveAura(SPELL_BERSERKER_AURA);
                break;
            case STANCE_BATTLE:
                me->RemoveAura(SPELL_BATTLE_STANCE);
                me->RemoveAura(SPELL_BATTLE_AURA);
                break;
            default:
                break;
        }
    }

    void RollStance(uint8 previousStance)
    {
        // Rolls evenly between the two stances other than the previous one
        uint8 stance = urand(STANCE_DEFENSIVE, STANCE_BERSERKER);
        if (stance >= previousStance)
            ++stance;

        switch (stance)
        {
            case STANCE_DEFENSIVE:
                Talk(SAY_DEFENSIVE_STANCE);

                DoCastSelf(SPELL_DEFENSIVE_STANCE, true);
                DoCastSelf(SPELL_DEFENSIVE_AURA, true);

                events.DelayEvents(20s, STANCE_BERSERKER);
                events.DelayEvents(20s, STANCE_BATTLE);

                SetEquipmentSlots(false, EQUIP_SWORD, EQUIP_SHIELD, EQUIP_NO_CHANGE);
                break;
            case STANCE_BERSERKER:
                Talk(SAY_BERSERKER_STANCE);

                DoCastSelf(SPELL_BERSERKER_STANCE, true);
                DoCastSelf(SPELL_BERSERKER_AURA, true);

                events.DelayEvents(20s, STANCE_DEFENSIVE);
                events.DelayEvents(20s, STANCE_BATTLE);

                SetEquipmentSlots(false, EQUIP_SWORD, EQUIP_SWORD, EQUIP_NO_CHANGE);
                break;
            case STANCE_BATTLE:
                Talk(SAY_BATTLE_STANCE);

                DoCastSelf(SPELL_BATTLE_STANCE, true);
                DoCastSelf(SPELL_BATTLE_AURA, true);

                events.DelayEvents(20s, STANCE_BERSERKER);
                events.DelayEvents(20s, STANCE_DEFENSIVE);

                SetEquipmentSlots(false, EQUIP_MACE, EQUIP_UNEQUIP, EQUIP_NO_CHANGE);
                break;
            default:
                break;
        }

        _stance = stance;
    }

    void ChargeUp()
    {
        DoCastSelf(SPELL_CHARGE_UP, true);
        DoCastSelf(SPELL_TEMPORARY_ELECTRICAL_CHARGE, true);
    }

    using CreatureAI::WaypointReached;
    void WaypointReached(uint32 point) override
    {
        switch (point)
        {
            case WAYPOINT_FIRST_CHARGE_UP:
            case WAYPOINT_SECOND_CHARGE_UP:
                events.RescheduleEvent(EVENT_CHARGE_UP, 2500ms);
                break;
            case WAYPOINT_FIRST_PLATFORM:
            case WAYPOINT_SECOND_PLATFORM:
                events.CancelEvent(EVENT_CHARGE_UP);
                break;
            case WAYPOINT_FIRST_DISCHARGE:
            case WAYPOINT_SECOND_DISCHARGE:
                me->RemoveAura(SPELL_TEMPORARY_ELECTRICAL_CHARGE);
                break;
            default:
                break;
        }
    }

    void UpdateEscortAI(uint32 diff) override
    {
        events.Update(diff);

        if (!me->IsInCombat())
        {
            if (events.ExecuteEvent() == EVENT_CHARGE_UP)
                ChargeUp();

            return;
        }

        if (!UpdateVictim())
        {
            Reset();
            return;
        }

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        switch (events.ExecuteEvent())
        {
            case EVENT_BJARNGRIM_CHANGE_STANCE:
                RemoveStanceAura(_stance);
                RollStance(_stance);
                events.Repeat(20s);
                break;

            case EVENT_CHARGE_UP:
                ChargeUp();
                break;

            // DEFENSIVE STANCE
            case EVENT_BJARNGRIM_REFLECTION:
                DoCastSelf(SPELL_BJARNGRIM_REFLECTION, true);
                events.Repeat(8s, 9s);
                break;
            case EVENT_BJARNGRIM_KNOCK:
                DoCastAOE(SPELL_KNOCK_AWAY);
                events.Repeat(20s, 21s);
                break;
            case EVENT_BJARNGRIM_IRONFORM:
                DoCastSelf(SPELL_IRONFORM, true);
                events.Repeat(18s, 23s);
                break;

            // BERSERKER STANCE
            case EVENT_BJARNGRIM_INTERCEPT:
                DoCastRandomTarget(SPELL_INTERCEPT, 0, 40.0f, false, true);
                events.Repeat(30s);
                break;
            case EVENT_BJARNGRIM_CLEAVE:
                DoCastVictim(SPELL_CLEAVE);
                events.Repeat(25s);
                break;
            case EVENT_BJARNGRIM_WHIRLWIND:
                DoCastSelf(SPELL_WHIRLWIND, true);
                events.Repeat(25s);
                break;

            // BATTLE STANCE
            case EVENT_BJARNGRIM_PUMMEL:
                DoCastVictim(SPELL_PUMMEL);
                events.Repeat(10s, 11s);
                break;
            case EVENT_BJARNGRIM_MORTAL_STRIKE:
                DoCastVictim(SPELL_MORTAL_STRIKE);
                events.Repeat(10s);
                break;
            case EVENT_BJARNGRIM_SLAM:
                DoCastVictim(SPELL_SLAM);
                events.Repeat(10s, 12s);
                break;
            default:
                break;
        }

        DoMeleeAttackIfReady();
    }

private:
    InstanceScript* _instance;
    SummonList _summons;
    uint8 _stance;
};

struct npc_stormforged_lieutenant : public ScriptedAI
{
    npc_stormforged_lieutenant(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        events.Reset();

        if (me->IsSummon())
            _bjarngrimGUID = me->ToTempSummon()->GetSummonerGUID();
        else
            _bjarngrimGUID.Clear();
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        events.ScheduleEvent(EVENT_ARC_WELD, 2s);
        events.ScheduleEvent(EVENT_RENEW_STEEL, 10s, 11s);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        switch (events.ExecuteEvent())
        {
            case EVENT_ARC_WELD:
                DoCastVictim(SPELL_ARC_WELD, true);
                events.Repeat(20s);
                break;
            case EVENT_RENEW_STEEL:
                if (Creature* bjarngrim = ObjectAccessor::GetCreature(*me, _bjarngrimGUID))
                    if (bjarngrim->IsAlive())
                        DoCast(bjarngrim, SPELL_RENEW_STEEL, true);

                events.Repeat(10s, 14s);
                break;
            default:
                break;
        }

        DoMeleeAttackIfReady();
    }

private:
    ObjectGuid _bjarngrimGUID;
};

void AddSC_boss_bjarngrim()
{
    RegisterHallOfLightningCreatureAI(boss_bjarngrim);
    RegisterHallOfLightningCreatureAI(npc_stormforged_lieutenant);
}
