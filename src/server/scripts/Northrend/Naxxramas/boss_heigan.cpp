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

#include "CreatureScript.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "Spell.h"
#include "SpellScript.h"
#include "SpellScriptLoader.h"
#include "naxxramas.h"
#include <list>

enum Says
{
    SAY_AGGRO                       = 0,
    SAY_SLEEP                       = 1,
    EMOTE_DEATH                     = 3,
    EMOTE_DANCE                     = 4,
    EMOTE_DANCE_END                 = 5,
    SAY_DANCE                       = 6
};

enum Spells
{
    SPELL_SPELL_DISRUPTION          = 29310,
    SPELL_DECREPIT_FEVER            = 29998,
    SPELL_PLAGUE_CLOUD              = 29350,
    SPELL_TELEPORT_SELF             = 30211
};

enum Misc
{
    PHASE_SLOW_DANCE                = 0,
    PHASE_FAST_DANCE                = 1
};

float const heiganFastDanceFaceDirection = 2.276258f;

struct boss_heigan : public BossAI
{
    boss_heigan(Creature* creature) : BossAI(creature, BOSS_HEIGAN) { }

    void Reset() override
    {
        BossAI::Reset();
        _currentPhase = 0;
        _currentSection = 3;
        _moveRight = true;
        _eruptionScheduler.CancelAll();
        // He is passive during the dance
        me->SetReactState(REACT_AGGRESSIVE);
    }

    void KilledUnit(Unit* who) override
    {
        if (who->IsPlayer())
            instance->StorePersistentData(PERSISTENT_DATA_IMMORTAL_FAIL, 1);
    }

    void JustDied(Unit*  killer) override
    {
        _eruptionScheduler.CancelAll();
        BossAI::JustDied(killer);
        Talk(EMOTE_DEATH);
    }

    void JustEngagedWith(Unit* who) override
    {
        BossAI::JustEngagedWith(who);
        me->SetInCombatWithZone();
        Talk(SAY_AGGRO);
        StartFightPhase(PHASE_SLOW_DANCE);
    }

    void EruptNextSection()
    {
        instance->SetData(DATA_HEIGAN_ERUPTION, _currentSection);
        if (_currentSection == 3)
            _moveRight = false;
        else if (_currentSection == 0)
            _moveRight = true;

        _moveRight ? _currentSection++ : _currentSection--;
    }

    void StartFightPhase(uint8 phase, bool afterDance = false)
    {
        _currentSection = 3;
        _currentPhase = phase;
        scheduler.CancelAll();
        _eruptionScheduler.CancelAll();
        if (phase == PHASE_SLOW_DANCE)
        {
            me->CastStop();
            me->SetReactState(REACT_AGGRESSIVE);
            DoZoneInCombat();
            ScheduleTimedEvent(afterDance ? 10700ms : 16000ms, afterDance ? 14300ms : 17000ms, [&] {
                DoCastSelf(SPELL_SPELL_DISRUPTION);
            }, 16s);
            ScheduleTimedEvent(afterDance ? 1000ms : 11400ms, afterDance ? 1400ms : 16000ms, [&] {
                DoCastSelf(SPELL_DECREPIT_FEVER);
            }, 21s, 28s);
            ScheduleTimedEvent(afterDance ? 4s : 15s, afterDance ? 12s : 28s, [&] {
                Talk(SAY_SLEEP);
            }, 21s, 66s);
            _eruptionScheduler.Schedule(16s, [this](TaskContext context){
                EruptNextSection();
                context.Repeat(10s);
            }).Schedule(afterDance ? 88400ms : 90700ms, [this](TaskContext /*context*/) {
                StartFightPhase(PHASE_FAST_DANCE);
            });
        }
        else // if (phase == PHASE_FAST_DANCE)
        {
            Talk(EMOTE_DANCE);
            me->AttackStop();
            me->StopMoving();
            me->SetReactState(REACT_PASSIVE);
            DoCastSelf(SPELL_TELEPORT_SELF);
            scheduler.Schedule(RAID_MODE(1600ms, 1200ms), [this](TaskContext /*context*/) {
                me->SetFacingTo(heiganFastDanceFaceDirection);
                DoCastSelf(SPELL_PLAGUE_CLOUD);
                Talk(SAY_DANCE);
            });
            _eruptionScheduler.Schedule(8000ms, 9600ms, [this](TaskContext context){
                EruptNextSection();
                context.Repeat(3500ms);
            }).Schedule(47500ms, [this](TaskContext /*context*/) {
                StartFightPhase(PHASE_SLOW_DANCE, true);
                Talk(EMOTE_DANCE_END); // avoid play the emote on aggro
            });
        }
        ScheduleTimedEvent(5s, [&] {
            CheckSafetyDance();
        }, 5s);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        _eruptionScheduler.Update(diff);

        scheduler.Update(diff);

        DoMeleeAttackIfReady();
    }

    void CheckSafetyDance()
    {
        if (Map* map = me->GetMap())
        {
            map->DoForAllPlayers([&](Player* p)
            {
                if (IsInBoundary(p) && !p->IsAlive())
                {
                    instance->SetData(DATA_DANCE_FAIL, 0);
                    instance->StorePersistentData(PERSISTENT_DATA_IMMORTAL_FAIL, 1);
                    return;
                }
            });
        }
    }
private:
    uint8 _currentPhase{};
    uint8 _currentSection{};
    bool _moveRight{true};
    TaskScheduler _eruptionScheduler;
};

// 29371 - Eruption
class spell_heigan_eruption : public SpellScript
{
    PrepareSpellScript(spell_heigan_eruption);

    // Its area is around the caster, but Heigan casts it once for every player on an erupting section
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        targets.clear();
        if (Unit* target = GetSpell()->GetOriginalTarget())
            targets.push_back(target);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_heigan_eruption::FilterTargets,
            EFFECT_0, TARGET_UNIT_DEST_AREA_ENEMY);
    }
};

void AddSC_boss_heigan()
{
    RegisterNaxxramasCreatureAI(boss_heigan);
    RegisterSpellScript(spell_heigan_eruption);
}
