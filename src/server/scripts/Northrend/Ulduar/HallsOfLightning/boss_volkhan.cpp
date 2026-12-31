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
#include "CreatureAI.h"
#include "CreatureScript.h"
#include "Duration.h"
#include "EventMap.h"
#include "InstanceScript.h"
#include "MotionMaster.h"
#include "Position.h"
#include "Random.h"
#include "ScriptedCreature.h"
#include "SharedDefines.h"
#include "SpellInfo.h"
#include "ThreatManager.h"
#include "Unit.h"
#include "UnitAI.h"
#include "UnitDefines.h"
#include "halls_of_lightning.h"
#include <list>

enum VolkhanSpells
{
    // Volkhan
    SPELL_HEAT                          = 52387,
    SPELL_SHATTERING_STOMP              = 52237,
    SPELL_TEMPER                        = 52238,
    SPELL_SUMMON_MOLTEN_GOLEM           = 52405,

    // Molten Golem
    SPELL_BLAST_WAVE                    = 23113,
    SPELL_COOL_DOWN                     = 52443,
    SPELL_IMMOLATION_STRIKE             = 52433,
    SPELL_SHATTER                       = 52429,
};

enum VolkhanNPCs
{
    NPC_MOLTEN_GOLEM                    = 28695,
    NPC_BRITTLE_GOLEM                   = 28681,
    NPC_SLAG                            = 28585,
};

enum VolkhanActions
{
    ACTION_SHATTER                      = 1,
    ACTION_DESTROYED                    = 2,
};

enum VolkhanPoints
{
    POINT_PATH                          = 0,
    POINT_ANVIL                         = 1,
};

enum VolkhanEvents
{
    // Volkhan
    EVENT_HEAT                          = 1,
    EVENT_CHECK_HEALTH                  = 2,
    EVENT_POSITION                      = 3,
    EVENT_MOVE_TO_ANVIL                 = 4,
    EVENT_CONTINUE_TO_ANVIL             = 5,

    // Molten Golem
    EVENT_IMMOLATION_STRIKE             = 11,
    EVENT_CHANGE_TARGET                 = 12,
};

enum VolkhanTexts
{
    SAY_AGGRO                           = 0,
    SAY_FORGE                           = 1,
    SAY_STOMP                           = 2,
    SAY_SLAY                            = 3,
    SAY_DEATH                           = 4,
    EMOTE_TO_ANVIL                      = 5,
    EMOTE_SHATTER                       = 6,
};

Position const AnvilPos         = { 1327.0f, -96.0f,  56.7f };
Position const FarStopNorthPos  = { 1355.0f, -178.0f, 52.5f };
Position const FarStopSouthPos  = { 1308.0f, -178.0f, 52.5f };
Position const MidStopNorthPos  = { 1355.0f, -137.0f, 52.5f };
Position const MidStopSouthPos  = { 1308.0f, -137.0f, 52.5f };
Position const NearStopNorthPos = { 1343.0f, -123.0f, 56.7f };
Position const NearStopSouthPos = { 1320.0f, -123.0f, 56.7f };

struct boss_volkhan : public BossAI
{
    boss_volkhan(Creature* creature) : BossAI(creature, DATA_VOLKHAN), _pointId(POINT_PATH), _shatteredCount(0), _shatteringStompCast(false) { }

    void Reset() override
    {
        _Reset();
        _destination = Position();
        _pointId = POINT_PATH;
        _shatteredCount = 0;
        _shatteringStompCast = false;
        me->SetSpeed(MOVE_RUN, 1.2f, true);
        me->SetReactState(REACT_AGGRESSIVE);
        instance->SetData(DATA_VOLKHAN_ACHIEVEMENT, true);
    }

    void JustEngagedWith(Unit* who) override
    {
        _JustEngagedWith(who);
        Talk(SAY_AGGRO);
        events.ScheduleEvent(EVENT_MOVE_TO_ANVIL, randtime(9s, 14s));
        events.ScheduleEvent(EVENT_HEAT, randtime(18s, 38s));
        events.ScheduleEvent(EVENT_CHECK_HEALTH, 1s);
        events.ScheduleEvent(EVENT_POSITION, 4s);
    }

    void JustDied(Unit* /*killer*/) override
    {
        _JustDied();
        Talk(SAY_DEATH);

        std::list<Creature*> slags;
        GetCreatureListWithEntryInGrid(slags, me, NPC_SLAG, 100.0f);

        for (Creature* slag : slags)
            slag->DespawnOrUnsummon();
    }

    void GetNextPos()
    {
        bool const isNorthSide = me->GetPositionX() > 1330.0f;

        if (me->GetPositionY() < -180.0f)
            _destination = isNorthSide ? FarStopNorthPos : FarStopSouthPos;
        else if (me->GetPositionY() < -145.0f)
            _destination = isNorthSide ? MidStopNorthPos : MidStopSouthPos;
        else if (me->GetPositionY() < -130.0f)
            _destination = isNorthSide ? NearStopNorthPos : NearStopSouthPos;
        else
        {
            _pointId = POINT_ANVIL;
            _destination = AnvilPos;
        }
    }

    void KilledUnit(Unit* victim) override
    {
        if (!victim->IsPlayer())
            return;

        Talk(SAY_SLAY);
    }

    void JustSummoned(Creature* summon) override
    {
        summons.Summon(summon);
        if (summon->GetEntry() == NPC_MOLTEN_GOLEM)
        {
            summon->SetFaction(me->GetFaction());

            if (Unit* target = SelectTarget(SelectTargetMethod::Random))
                summon->AI()->AttackStart(target);
        }
    }

    void DoAction(int32 param) override
    {
        if (param == ACTION_DESTROYED)
        {
            ++_shatteredCount;
            if (_shatteredCount > 4)
                instance->SetData(DATA_VOLKHAN_ACHIEVEMENT, false);
        }
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type != POINT_MOTION_TYPE)
            return;

        // Casting on the way stops him, and that is reported as an arrival too
        if (id == POINT_ANVIL && me->IsInDist2d(&AnvilPos, 5.0f))
        {
            me->SetSpeed(MOVE_RUN, 1.2f, true);
            DoCastSelf(SPELL_TEMPER);
            _pointId = POINT_PATH;

            // update orientation at server
            me->SetOrientation(2.19f);

            // and client
            me->SendMovementFlagUpdate(false);
            me->SetControlled(true, UNIT_STATE_ROOT);
        }
        else
            // A movement started from here is stopped as soon as this returns
            events.ScheduleEvent(EVENT_CONTINUE_TO_ANVIL, 1ms);
    }

    void SpellHitTarget(Unit* /*who*/, SpellInfo const* spellInfo) override
    {
        if (spellInfo->Id == SPELL_TEMPER)
        {
            DoCastSelf(SPELL_SUMMON_MOLTEN_GOLEM, true);
            DoCastSelf(SPELL_SUMMON_MOLTEN_GOLEM, true);
            me->SetControlled(false, UNIT_STATE_ROOT);
            me->SetReactState(REACT_AGGRESSIVE);
            if (me->GetVictim())
                me->GetMotionMaster()->MoveChase(me->GetVictim());

            events.RescheduleEvent(EVENT_HEAT, randtime(9s, 24s));
        }
    }

    void GoToAnvil()
    {
        me->SetSpeed(MOVE_RUN, 4.0f, true);
        me->SetReactState(REACT_PASSIVE);

        Talk(SAY_FORGE);

        if (me->GetMotionMaster()->GetCurrentMovementGeneratorType() == CHASE_MOTION_TYPE)
            me->GetMotionMaster()->MovementExpired();

        GetNextPos();
        me->GetMotionMaster()->MovePoint(_pointId, _destination);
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
            case EVENT_HEAT:
                if (summons.IsAnyCreatureWithEntryAlive(NPC_MOLTEN_GOLEM))
                {
                    DoCastSelf(SPELL_HEAT);
                    events.Repeat(randtime(9s, 24s));
                }
                break;
            case EVENT_CHECK_HEALTH:
                if (!_shatteringStompCast && HealthBelowPct(25))
                {
                    _shatteringStompCast = true;
                    DoCastAOE(SPELL_SHATTERING_STOMP);
                    Talk(SAY_STOMP);
                    summons.DoAction(ACTION_SHATTER);
                }
                events.Repeat(1s);
                return;
            case EVENT_MOVE_TO_ANVIL:
                GoToAnvil();
                events.Repeat(randtime(30s, 36s));
                return;
            case EVENT_CONTINUE_TO_ANVIL:
                GetNextPos();
                me->GetMotionMaster()->MovePoint(_pointId, _destination);
                return;
            case EVENT_POSITION:
                if (me->GetDistance(1331.9f, -106.0f, 56.0f) > 95.0f)
                    EnterEvadeMode();
                else
                    events.Repeat(4s);

                return;
            default:
                break;
        }

        DoMeleeAttackIfReady();
    }

private:
    Position _destination;
    uint8 _pointId;
    uint8 _shatteredCount;
    bool _shatteringStompCast;
};

struct npc_molten_golem : public ScriptedAI
{
    npc_molten_golem(Creature* creature) : ScriptedAI(creature), _instance(creature->GetInstanceScript()) { }

    void Reset() override
    {
        events.Reset();
        events.ScheduleEvent(EVENT_IMMOLATION_STRIKE, 3s);
        events.ScheduleEvent(EVENT_CHANGE_TARGET, 5s);
        DoCastSelf(SPELL_COOL_DOWN, true);
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damagetype*/, SpellSchoolMask /*damageSchoolMask*/) override
    {
        if (me->GetEntry() == NPC_BRITTLE_GOLEM)
        {
            damage = 0;
            return;
        }

        if (damage >= me->GetHealth())
        {
            if (IsHeroic())
                DoCastSelf(SPELL_BLAST_WAVE, true);

            me->UpdateEntry(NPC_BRITTLE_GOLEM, 0, false);
            me->SetUnitFlag(UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_NOT_SELECTABLE | UNIT_FLAG_DISABLE_MOVE);
            me->SetHealth(me->GetMaxHealth());
            me->RemoveAllAuras();
            me->AttackStop();
            damage = 0;

            if (me->IsNonMeleeSpellCast(false))
                me->InterruptNonMeleeSpells(false);

            me->SetControlled(true, UNIT_STATE_STUNNED);
        }
    }

    void DoAction(int32 param) override
    {
        if (me->GetEntry() == NPC_BRITTLE_GOLEM && param == ACTION_SHATTER)
        {
            if (Creature* volkhan = _instance->GetCreature(DATA_VOLKHAN))
                volkhan->AI()->DoAction(ACTION_DESTROYED);

            DoCastSelf(SPELL_SHATTER, true);
            me->DespawnOrUnsummon(500ms);
        }
    }

    void UpdateAI(uint32 diff) override
    {
        // Brittle golems are frozen and don't act
        if (!UpdateVictim() || me->GetEntry() == NPC_BRITTLE_GOLEM)
            return;

        events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        switch (events.ExecuteEvent())
        {
            case EVENT_IMMOLATION_STRIKE:
                if (SelectTarget(SelectTargetMethod::MaxThreat, 0, 0.0f, true, true, -SPELL_IMMOLATION_STRIKE))
                    DoCastVictim(SPELL_IMMOLATION_STRIKE);

                events.Repeat(5s);
                break;
            case EVENT_CHANGE_TARGET:
                if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 0.0f, true))
                {
                    me->GetThreatMgr().ResetAllThreat();
                    me->AddThreat(target, 30000.0f);
                    AttackStart(target);
                }
                break;
            default:
                break;
        }

        DoMeleeAttackIfReady();
    }

private:
    InstanceScript* _instance;
};

void AddSC_boss_volkhan()
{
    RegisterHallOfLightningCreatureAI(boss_volkhan);
    RegisterHallOfLightningCreatureAI(npc_molten_golem);
}
