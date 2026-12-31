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
#include "Map.h"
#include "MotionMaster.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "SharedDefines.h"
#include "SpellAuraDefines.h"
#include "SpellAuras.h"
#include "SpellInfo.h"
#include "SpellScript.h"
#include "SpellScriptLoader.h"
#include "TemporarySummon.h"
#include "ThreatManager.h"
#include "Unit.h"
#include "halls_of_lightning.h"

enum IonarSpells
{
    SPELL_BALL_LIGHTNING            = 52780,
    SPELL_STATIC_OVERLOAD           = 52658,
    SPELL_STATIC_OVERLOAD_KNOCK     = 53337,

    SPELL_DISPERSE                  = 52770,
    SPELL_SUMMON_SPARK              = 52746,
    SPELL_SPARK_DESPAWN             = 52776,

    // Spark of Ionar
    SPELL_SPARK_VISUAL_TRIGGER      = 52667,
    SPELL_RANDOM_LIGHTNING          = 52663,
};

enum IonarNPCs
{
    NPC_SPARK_OF_IONAR              = 28926,
};

enum IonarActions
{
    ACTION_CALLBACK                 = 1,
    ACTION_SPARK_DESPAWN            = 2,
};

enum IonarTexts
{
    SAY_AGGRO                       = 0,
    SAY_SPLIT                       = 1,
    SAY_SLAY                        = 2,
    SAY_DEATH                       = 3,
};

enum IonarEvents
{
    EVENT_BALL_LIGHTNING            = 1,
    EVENT_STATIC_OVERLOAD           = 2,
    EVENT_CALL_SPARKS               = 3,
    EVENT_RESTORE                   = 4,

    // Spark of Ionar
    EVENT_CHANGE_TARGET             = 5,
};

enum IonarPhases
{
    PHASE_NORMAL                    = 1,
    PHASE_DISPERSED                 = 2,
};

struct boss_ionar : public BossAI
{
    boss_ionar(Creature* creature) : BossAI(creature, DATA_IONAR) { }

    void Reset() override
    {
        _Reset();
        me->SetVisible(true);
        me->SetControlled(false, UNIT_STATE_STUNNED);

        ScheduleHealthCheckEvent(50, [&] {
            DoCastSelf(SPELL_DISPERSE);
        }, false);
    }

    void ScheduleEvents()
    {
        events.SetPhase(PHASE_NORMAL);
        events.RescheduleEvent(EVENT_BALL_LIGHTNING, 7s, 11s, 0, PHASE_NORMAL);
        events.RescheduleEvent(EVENT_STATIC_OVERLOAD, 6s, 12s, 0, PHASE_NORMAL);
    }

    void JustEngagedWith(Unit* who) override
    {
        _JustEngagedWith(who);
        Talk(SAY_AGGRO);
        ScheduleEvents();
    }

    void JustDied(Unit* /*killer*/) override
    {
        _JustDied();
        Talk(SAY_DEATH);
    }

    void KilledUnit(Unit* victim) override
    {
        if (!victim->IsPlayer())
            return;

        Talk(SAY_SLAY);
    }

    void SpellHit(Unit* /*caster*/, SpellInfo const* spell) override
    {
        if (spell->Id == SPELL_DISPERSE)
            Split();
    }

    void Split()
    {
        Talk(SAY_SPLIT);

        for (uint8 i = 0; i < 5; ++i)
        {
            if (Creature* spark = me->SummonCreature(NPC_SPARK_OF_IONAR, me->GetPosition(), TEMPSUMMON_TIMED_DESPAWN, 20000))
            {
                spark->CastSpell(spark, SPELL_SPARK_VISUAL_TRIGGER, true);
                spark->CastSpell(spark, SPELL_RANDOM_LIGHTNING, true);
                spark->SetUnitFlag(UNIT_FLAG_PACIFIED | UNIT_FLAG_NOT_SELECTABLE | UNIT_FLAG_NON_ATTACKABLE);
                spark->SetHomePosition(me->GetPosition());

                if (Player* target = SelectTargetFromPlayerList(100.0f))
                    spark->GetMotionMaster()->MoveFollow(target, 0.0f, 0.0f, MOTION_SLOT_CONTROLLED);
            }
        }

        me->SetVisible(false);
        me->SetControlled(true, UNIT_STATE_STUNNED);

        events.SetPhase(PHASE_DISPERSED);
        events.ScheduleEvent(EVENT_CALL_SPARKS, 20s, 0, PHASE_DISPERSED);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        events.Update(diff);
        scheduler.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        switch (events.ExecuteEvent())
        {
            case EVENT_BALL_LIGHTNING:
                DoCastRandomTarget(SPELL_BALL_LIGHTNING, 1, 0.0f, false);
                events.Repeat(8s, 18s);
                break;
            case EVENT_STATIC_OVERLOAD:
                DoCastRandomTarget(SPELL_STATIC_OVERLOAD);
                events.Repeat(9s, 14s);
                break;
            case EVENT_CALL_SPARKS:
            {
                EntryCheckPredicate pred(NPC_SPARK_OF_IONAR);
                summons.DoAction(ACTION_CALLBACK, pred);
                events.ScheduleEvent(EVENT_RESTORE, 5s, 0, PHASE_DISPERSED);
                return;
            }
            case EVENT_RESTORE:
            {
                EntryCheckPredicate pred(NPC_SPARK_OF_IONAR);
                summons.DoAction(ACTION_SPARK_DESPAWN, pred);

                me->SetVisible(true);
                me->SetControlled(false, UNIT_STATE_STUNNED);
                ScheduleEvents();
                return;
            }
            default:
                break;
        }

        DoMeleeAttackIfReady();
    }
};

struct npc_spark_of_ionar : public ScriptedAI
{
    npc_spark_of_ionar(Creature* creature) : ScriptedAI(creature), _isReturning(false) { }

    void MoveInLineOfSight(Unit* /*who*/) override { }
    void AttackStart(Unit* /*who*/) override { }

    void Reset() override
    {
        _isReturning = false;
        events.ScheduleEvent(EVENT_CHANGE_TARGET, 3s);
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damagetype*/, SpellSchoolMask /*damageSchoolMask*/) override
    {
        damage = 0;
    }

    void UpdateAI(uint32 diff) override
    {
        if (_isReturning)
            return;

        events.Update(diff);

        while (uint32 eventId = events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_CHANGE_TARGET:
                    if (Player* target = SelectTargetFromPlayerList(100.0f))
                    {
                        me->GetMotionMaster()->Clear();
                        me->GetMotionMaster()->MoveFollow(target, 0.0f, 0.0f, MOTION_SLOT_CONTROLLED);
                    }

                    events.Repeat(3s);
                    break;
                default:
                    break;
            }
        }
    }

    void DoAction(int32 param) override
    {
        if (param == ACTION_CALLBACK)
        {
            events.Reset();
            me->SetSpeed(MOVE_RUN, 2.5f);
            me->GetThreatMgr().ClearAllThreat();
            me->CombatStop(true);
            me->GetMotionMaster()->MoveTargetedHome();
            _isReturning = true;
        }
        else if (param == ACTION_SPARK_DESPAWN)
        {
            me->GetMotionMaster()->MoveIdle();

            me->RemoveAllAuras();
            DoCastSelf(SPELL_SPARK_DESPAWN, true);
            me->DespawnOrUnsummon(1s);
        }
    }

private:
    bool _isReturning;
};

// 52658, 59795 - Static Overload
class spell_ionar_static_overload : public AuraScript
{
    PrepareAuraScript(spell_ionar_static_overload);

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_STATIC_OVERLOAD_KNOCK });
    }

    void OnRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (GetTargetApplication()->GetRemoveMode() != AURA_REMOVE_BY_EXPIRE)
            return;

        Unit* target = GetTarget();
        if (!target->GetMap()->IsHeroic())
            target->CastSpell(target, SPELL_STATIC_OVERLOAD_KNOCK, true);
    }

    void Register() override
    {
        OnEffectRemove += AuraEffectRemoveFn(spell_ionar_static_overload::OnRemove, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL, AURA_EFFECT_HANDLE_REAL);
    }
};

void AddSC_boss_ionar()
{
    RegisterHallOfLightningCreatureAI(boss_ionar);
    RegisterHallOfLightningCreatureAI(npc_spark_of_ionar);
    RegisterSpellScript(spell_ionar_static_overload);
}
