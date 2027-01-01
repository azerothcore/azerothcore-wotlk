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

#include "utgarde_keep.h"
#include "CreatureScript.h"
#include "GameObjectAI.h"
#include "ScriptedCreature.h"
#include "SpellInfo.h"
#include "SpellScript.h"
#include "SpellScriptLoader.h"
#include "Vehicle.h"

struct npc_dragonflayer_forge_master : public ScriptedAI
{
    npc_dragonflayer_forge_master(Creature* c) : ScriptedAI(c)
    {
        pInstance = c->GetInstanceScript();

        float x = me->GetHomePosition().GetPositionX();
        float y = me->GetHomePosition().GetPositionY();
        if (x > 344.0f && x < 357.0f && y < -35.0f && y > -44.0f)
        {
            dataId = DATA_FORGE_1;
            prevDataId = 0;
        }
        else if (x > 380.0f && x < 389.0f && y < -12.0f && y > -21.0f)
        {
            dataId = DATA_FORGE_2;
            prevDataId = DATA_FORGE_1;
        }
        else
        {
            dataId = DATA_FORGE_3;
            prevDataId = DATA_FORGE_2;
        }
    }

    InstanceScript* pInstance;
    uint32 dataId;
    uint32 prevDataId;

    void Reset() override
    {
        if (pInstance)
            pInstance->SetData(dataId, NOT_STARTED);
    }

    void JustDied(Unit* /*killer*/) override
    {
        if (pInstance)
            pInstance->SetData(dataId, DONE);
        me->SaveRespawnTime();
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        if (pInstance)
        {
            if (prevDataId && !pInstance->GetData(prevDataId))
            {
                EnterEvadeMode();
                return;
            }
            pInstance->SetData(dataId, IN_PROGRESS);
        }
        me->SetUInt32Value(UNIT_NPC_EMOTESTATE, EMOTE_ONESHOT_NONE);
    }
};

enum EnslavedProtoDrake
{
    SPELL_REND              = 43931,
    SPELL_FLAME_BREATH      = 50653,
    SPELL_KNOCK_AWAY        = 49722,

    EVENT_REND              = 1,
    EVENT_FLAME_BREATH      = 2,
    EVENT_KNOCKAWAY         = 3,
    // Special
    EVENT_PRE_LAND          = 4,
    EVENT_LAND              = 5,

    // Special
    TYPE_PROTODRAKE_AT      = 28,
    DATA_PROTODRAKE_MOVE    = 6,
    POINT_TAKE_OFF          = 1,
    POINT_PRE_LAND          = 2,
    POINT_LAND              = 3,
};

const Position protodrakeCheckPos{206.24f, -190.28f, 200.11f, 0.f};
const Position protodrakeTakeOffPos{209.1206f, -187.86578f, 215.00346f};
const Position protodrakePreLandPos{230.80234f, -164.99632f, 196.74878f};
const Position protodrakeLandPos{241.2079f, -163.06265f, 193.47125f};

struct npc_enslaved_proto_drake : public ScriptedAI
{
    explicit npc_enslaved_proto_drake(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        _events.Reset();
        _events.ScheduleEvent(EVENT_REND, 2s, 3s);
        _events.ScheduleEvent(EVENT_FLAME_BREATH, 5500ms, 7s);
        _events.ScheduleEvent(EVENT_KNOCKAWAY, 3500ms, 6s);
        scheduler.CancelAll();
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type == EFFECT_MOTION_TYPE && id == POINT_TAKE_OFF)
        {
            ScheduleUniqueTimedEvent(500ms, [&]
            {
                me->GetMotionMaster()->MovePoint(POINT_PRE_LAND, protodrakePreLandPos);
            }, EVENT_PRE_LAND);
        }

        if (type == POINT_MOTION_TYPE && id == POINT_PRE_LAND)
        {
            ScheduleUniqueTimedEvent(0s, [&]
            {
                me->GetMotionMaster()->MovePoint(POINT_LAND, protodrakeLandPos);
            }, EVENT_LAND);
        }

        if (type == POINT_MOTION_TYPE && id == POINT_LAND)
        {
            me->SetFacingTo(0.25f);
            me->SetHomePosition(me->GetPositionX(), me->GetPositionY(), me->GetPositionZ(), 0.25f);
            if (Vehicle* v = me->GetVehicleKit())
                if (Unit* p = v->GetPassenger(0))
                    if (Creature* rider = p->ToCreature())
                        rider->SetHomePosition(me->GetPositionX(), me->GetPositionY(), me->GetPositionZ(), 0.25f);
        }
    }

    void SetData(uint32 type, uint32 data) override
    {
        if (type == TYPE_PROTODRAKE_AT && data == DATA_PROTODRAKE_MOVE && !_setData && me->IsAlive() && me->GetDistance(protodrakeCheckPos) < 10.0f)
        {
            _setData = true;
            me->GetMotionMaster()->MoveTakeoff(POINT_TAKE_OFF, protodrakeTakeOffPos,  8.0f);
        }
    }

    void UpdateAI(uint32 diff) override
    {
        scheduler.Update(diff);

        if (!UpdateVictim())
            return;

        _events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventid = _events.ExecuteEvent())
        {
            switch (eventid)
            {
            case EVENT_REND:
                DoCast(SPELL_REND);
                _events.ScheduleEvent(EVENT_REND, 15s, 20s);
                break;
            case EVENT_FLAME_BREATH:
                DoCast(SPELL_FLAME_BREATH);
                _events.ScheduleEvent(EVENT_FLAME_BREATH, 11s, 12s);
                break;
            case EVENT_KNOCKAWAY:
                DoCast(SPELL_KNOCK_AWAY);
                _events.ScheduleEvent(EVENT_KNOCKAWAY, 7s, 8500ms);
                break;
            default:
                break;
            }
        }

        DoMeleeAttackIfReady();
    }

private:
    bool _setData{false};
    EventMap _events;
};

enum TickingTimeBomb
{
    SPELL_TICKING_TIME_BOMB_EXPLODE = 59687
};

enum SecondWind
{
    SPELL_SECOND_WIND_TRIGGER = 42771
};

// 42770 - Second Wind
class spell_uk_second_wind : public AuraScript
{
    PrepareAuraScript(spell_uk_second_wind);

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SECOND_WIND_TRIGGER });
    }

    bool CheckProc(ProcEventInfo& eventInfo)
    {
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
        if (!spellInfo)
            return false;

        return (spellInfo->GetAllEffectsMechanicMask() & ((1ULL << MECHANIC_ROOT) | (1ULL << MECHANIC_STUN))) != 0;
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();
        Unit* caster = eventInfo.GetActionTarget();
        caster->CastSpell(caster, SPELL_SECOND_WIND_TRIGGER, true, nullptr, aurEff);
    }

    void Register() override
    {
        DoCheckProc += AuraCheckProcFn(spell_uk_second_wind::CheckProc);
        OnEffectProc += AuraEffectProcFn(spell_uk_second_wind::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

class spell_ticking_time_bomb_aura : public AuraScript
{
    PrepareAuraScript(spell_ticking_time_bomb_aura);

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_TICKING_TIME_BOMB_EXPLODE });
    }

    void HandleOnEffectRemove(AuraEffect const* /* aurEff */, AuraEffectHandleModes /* mode */)
    {
        if (GetCaster() == GetTarget())
        {
            GetTarget()->CastSpell(GetTarget(), SPELL_TICKING_TIME_BOMB_EXPLODE, true);
        }
    }

    void Register() override
    {
        OnEffectRemove += AuraEffectRemoveFn(spell_ticking_time_bomb_aura::HandleOnEffectRemove, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

void AddSC_utgarde_keep()
{
    RegisterUtgardeKeepCreatureAI(npc_dragonflayer_forge_master);
    RegisterUtgardeKeepCreatureAI(npc_enslaved_proto_drake);

    RegisterSpellScript(spell_uk_second_wind);
    RegisterSpellScript(spell_ticking_time_bomb_aura);
}
