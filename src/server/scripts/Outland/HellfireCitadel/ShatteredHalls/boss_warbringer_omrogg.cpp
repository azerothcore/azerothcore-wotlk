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
#include "PassiveAI.h"
#include "ScriptedCreature.h"
#include "SpellScript.h"
#include "SpellScriptLoader.h"
#include "TaskScheduler.h"
#include "shattered_halls.h"
#include <array>
#include <vector>

enum Spells
{
    SPELL_BLAST_WAVE            = 30600,
    SPELL_FEAR                  = 30584,
    SPELL_THUNDERCLAP           = 30633,
    SPELL_BEATDOWN              = 30618,
    SPELL_BURNING_MAUL          = 30598
};

enum Equip
{
    EQUIP_STANDARD              = 1,
    EQUIP_BURNING_MAUL          = 2
};

enum LeftHeadTexts
{
    SAY_LEFT_AGGRO_1            = 0,
    SAY_LEFT_AGGRO_1_2          = 1,
    SAY_LEFT_AGGRO_2            = 2,
    SAY_LEFT_AGGRO_3            = 3,
    SAY_LEFT_BEATDOWN_1         = 4,
    SAY_LEFT_BEATDOWN_1_2       = 5,
    SAY_LEFT_BEATDOWN_2         = 6,
    SAY_LEFT_BEATDOWN_3         = 7,
    SAY_LEFT_BEATDOWN_3_2       = 8,
    SAY_LEFT_BEATDOWN_4_1       = 9,
    SAY_LEFT_SLAY_2             = 10,
    SAY_LEFT_DEATH              = 11
};

enum RightHeadTexts
{
    SAY_RIGHT_AGGRO_1_1         = 0,
    SAY_RIGHT_AGGRO_2_1         = 1,
    SAY_RIGHT_AGGRO_3_1         = 2,
    SAY_RIGHT_BEATDOWN_1_1      = 3,
    SAY_RIGHT_BEATDOWN_2_1      = 4,
    SAY_RIGHT_BEATDOWN_3_1      = 5,
    SAY_RIGHT_BEATDOWN_4        = 6,
    SAY_RIGHT_BEATDOWN_4_2      = 7,
    SAY_RIGHT_SLAY_1            = 8,
    SAY_RIGHT_SLAY_2_1          = 9,
    SAY_RIGHT_DEATH             = 10
};

enum HeadActions
{
    ACTION_AGGRO_1              = 0,
    ACTION_AGGRO_2,
    ACTION_AGGRO_3,
    ACTION_BEATDOWN_1,
    ACTION_BEATDOWN_2,
    ACTION_BEATDOWN_3,
    ACTION_BEATDOWN_4,
    ACTION_SLAY_1,
    ACTION_SLAY_2,
    ACTION_DEATH,
    MAX_HEAD_CONVERSATIONS
};

struct HeadLine
{
    uint32 Speaker;
    uint8 Text;
    Milliseconds Delay;
};

// Delay is counted from the previous line, or from the triggering action for the first line
static std::array<std::vector<HeadLine>, MAX_HEAD_CONVERSATIONS> const HeadConversationLines =
{{
    { { DATA_OMROGG_LEFT_HEAD, SAY_LEFT_AGGRO_1, 0ms }, { DATA_OMROGG_RIGHT_HEAD, SAY_RIGHT_AGGRO_1_1, 3s }, { DATA_OMROGG_LEFT_HEAD, SAY_LEFT_AGGRO_1_2, 3s } },
    { { DATA_OMROGG_LEFT_HEAD, SAY_LEFT_AGGRO_2, 0ms }, { DATA_OMROGG_RIGHT_HEAD, SAY_RIGHT_AGGRO_2_1, 3s } },
    { { DATA_OMROGG_LEFT_HEAD, SAY_LEFT_AGGRO_3, 0ms }, { DATA_OMROGG_RIGHT_HEAD, SAY_RIGHT_AGGRO_3_1, 3450ms } },
    { { DATA_OMROGG_LEFT_HEAD, SAY_LEFT_BEATDOWN_1, 1200ms }, { DATA_OMROGG_RIGHT_HEAD, SAY_RIGHT_BEATDOWN_1_1, 2600ms }, { DATA_OMROGG_LEFT_HEAD, SAY_LEFT_BEATDOWN_1_2, 2450ms } },
    { { DATA_OMROGG_LEFT_HEAD, SAY_LEFT_BEATDOWN_2, 1200ms }, { DATA_OMROGG_RIGHT_HEAD, SAY_RIGHT_BEATDOWN_2_1, 2600ms } },
    { { DATA_OMROGG_LEFT_HEAD, SAY_LEFT_BEATDOWN_3, 1200ms }, { DATA_OMROGG_RIGHT_HEAD, SAY_RIGHT_BEATDOWN_3_1, 3850ms }, { DATA_OMROGG_LEFT_HEAD, SAY_LEFT_BEATDOWN_3_2, 2450ms } },
    { { DATA_OMROGG_RIGHT_HEAD, SAY_RIGHT_BEATDOWN_4, 1200ms }, { DATA_OMROGG_LEFT_HEAD, SAY_LEFT_BEATDOWN_4_1, 2600ms }, { DATA_OMROGG_RIGHT_HEAD, SAY_RIGHT_BEATDOWN_4_2, 2450ms } },
    { { DATA_OMROGG_RIGHT_HEAD, SAY_RIGHT_SLAY_1, 0ms } },
    { { DATA_OMROGG_LEFT_HEAD, SAY_LEFT_SLAY_2, 0ms }, { DATA_OMROGG_RIGHT_HEAD, SAY_RIGHT_SLAY_2_1, 3s } },
    { { DATA_OMROGG_LEFT_HEAD, SAY_LEFT_DEATH, 0ms }, { DATA_OMROGG_RIGHT_HEAD, SAY_RIGHT_DEATH, 3600ms } }
}};

enum Misc
{
    EMOTE_BURNING_MAUL          = 0,
    DATA_BURNING_MAUL_END       = 1
};

enum Phase
{
    GROUP_NON_BURNING_PHASE     = 0,
    GROUP_BURNING_PHASE         = 1,
    GROUP_FULL_PHASE            = 2
};

struct boss_warbringer_omrogg : public BossAI
{
    boss_warbringer_omrogg(Creature* creature) : BossAI(creature, DATA_OMROGG)
    {    }

    void StartHeadConversation(HeadActions action)
    {
        if (Creature* leftHead = instance->GetCreature(DATA_OMROGG_LEFT_HEAD))
            leftHead->AI()->DoAction(action);
    }

    void SetData(uint32 data, uint32) override
    {
        if (data != DATA_BURNING_MAUL_END)
            return;

        scheduler.CancelGroup(GROUP_BURNING_PHASE);
        ScheduleNonBurningPhase();
        ScheduleBurningPhase();
    }

    void ScheduleNonBurningPhase()
    {
        scheduler.
            Schedule(12100ms, 17300ms, GROUP_NON_BURNING_PHASE, [this](TaskContext context)
                {
                    DoCastAOE(SPELL_THUNDERCLAP);
                    context.Repeat(17200ms, 24200ms);
                })
            .Schedule(20s, 30s, GROUP_NON_BURNING_PHASE, [this](TaskContext context)
                {
                    DoCastSelf(SPELL_BEATDOWN);
                    StartHeadConversation(RAND(ACTION_BEATDOWN_1, ACTION_BEATDOWN_2, ACTION_BEATDOWN_3, ACTION_BEATDOWN_4));
                    me->AttackStop();
                    me->SetReactState(REACT_PASSIVE);
                    context.Schedule(200ms, GROUP_NON_BURNING_PHASE, [this](TaskContext context)
                    {
                        DoResetThreatList();
                        if (Unit* newTarget = SelectTarget(SelectTargetMethod::Random, 0, 0.0f, false, false))
                            me->AddThreat(newTarget, 2250.f);
                        context.Schedule(1200ms, GROUP_NON_BURNING_PHASE, [this](TaskContext /*context*/)
                        {
                            me->SetReactState(REACT_AGGRESSIVE);
                        });
                    });
                    context.Repeat();
                });
    }

    void ScheduleBurningPhase()
    {
        scheduler.
            Schedule(45s, 60s, GROUP_BURNING_PHASE, [this](TaskContext context)
            {
                me->AttackStop();
                me->SetReactState(REACT_PASSIVE);
                context.CancelGroup(GROUP_NON_BURNING_PHASE);
                context.Schedule(1200ms, [this](TaskContext context)
                    {
                        DoCastAOE(SPELL_FEAR);
                        DoCast(SPELL_BURNING_MAUL);
                        context.Schedule(200ms, [this](TaskContext context)
                            {
                                Talk(EMOTE_BURNING_MAUL);
                                context.Schedule(2200ms, [this](TaskContext context)
                                    {
                                        DoResetThreatList();
                                        if (Unit* newTarget = SelectTarget(SelectTargetMethod::Random, 0, 0.0f, false, false))
                                            me->AddThreat(newTarget, 2250.f);
                                        me->SetReactState(REACT_AGGRESSIVE);
                                        context.Schedule(4850ms, 8500ms, GROUP_BURNING_PHASE, [this](TaskContext context)
                                            {
                                                DoCastAOE(SPELL_BLAST_WAVE);
                                                context.Repeat();
                                            });
                                    });
                            });
                    });

            });
    }

    void JustEngagedWith(Unit* who) override
    {
        BossAI::JustEngagedWith(who);
        StartHeadConversation(RAND(ACTION_AGGRO_1, ACTION_AGGRO_2, ACTION_AGGRO_3));

        ScheduleNonBurningPhase();
        ScheduleBurningPhase();
    }

    void KilledUnit(Unit* victim) override
    {
        if (victim && victim->IsPlayer())
            StartHeadConversation(RAND(ACTION_SLAY_1, ACTION_SLAY_2));
    }

    void JustDied(Unit* killer) override
    {
        StartHeadConversation(ACTION_DEATH);
        BossAI::JustDied(killer);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        scheduler.Update(diff, [this]
            {
                DoMeleeAttackIfReady();
            });
    }
};

// 19523 - O'mrogg's Left Head
// 19524 - O'mrogg's Right Head
struct npc_omrogg_heads : public NullCreatureAI
{
    npc_omrogg_heads(Creature* creature) : NullCreatureAI(creature), _instance(creature->GetInstanceScript()) { }

    // The left head runs every conversation so the death lines still play after the boss died
    void DoAction(int32 action) override
    {
        if (action < ACTION_AGGRO_1 || action >= MAX_HEAD_CONVERSATIONS)
            return;

        // A new pull or the boss's death drops whatever the heads were still saying
        if (action <= ACTION_AGGRO_3 || action == ACTION_DEATH)
            _scheduler.CancelAll();

        Milliseconds offset = 0ms;
        for (HeadLine const& line : HeadConversationLines[action])
        {
            offset += line.Delay;
            _scheduler.Schedule(offset, [this, line](TaskContext /*context*/)
            {
                if (Creature* head = _instance->GetCreature(line.Speaker))
                    head->AI()->Talk(line.Text);
            });
        }

        if (action == ACTION_DEATH)
        {
            _scheduler.Schedule(offset, [this](TaskContext /*context*/)
            {
                for (uint32 data : { DATA_OMROGG_LEFT_HEAD, DATA_OMROGG_RIGHT_HEAD })
                    if (Creature* head = _instance->GetCreature(data))
                        head->DespawnOrUnsummon(3600ms);
            });
        }
    }

    void UpdateAI(uint32 diff) override
    {
        _scheduler.Update(diff);
    }

private:
    InstanceScript* _instance;
    TaskScheduler _scheduler;
};

class spell_burning_maul : public AuraScript
{
    PrepareAuraScript(spell_burning_maul);

    void HandleOnRemove(AuraEffect const* /* aurEff */, AuraEffectHandleModes /* mode */)
    {
        if (Unit* caster = GetCaster())
        {
            if (Creature* omrogg = caster->ToCreature())
            {
                omrogg->LoadEquipment(EQUIP_STANDARD);
                omrogg->AI()->SetData(DATA_BURNING_MAUL_END, 0);
            }
        }
    }

    void HandleOnApply(AuraEffect const* /* aurEff */, AuraEffectHandleModes /* mode */)
    {
        if (Unit* caster = GetCaster())
            if (Creature* omrogg = caster->ToCreature())
                omrogg->LoadEquipment(EQUIP_BURNING_MAUL);
    }

    void Register() override
    {
        OnEffectRemove += AuraEffectRemoveFn(spell_burning_maul::HandleOnRemove, EFFECT_1, SPELL_AURA_PERIODIC_TRIGGER_SPELL, AURA_EFFECT_HANDLE_REAL);
        OnEffectApply += AuraEffectApplyFn(spell_burning_maul::HandleOnApply, EFFECT_1, SPELL_AURA_PERIODIC_TRIGGER_SPELL, AURA_EFFECT_HANDLE_REAL);
    }
};

void AddSC_boss_warbringer_omrogg()
{
    RegisterShatteredHallsCreatureAI(boss_warbringer_omrogg);
    RegisterShatteredHallsCreatureAI(npc_omrogg_heads);
    RegisterSpellScript(spell_burning_maul);
}
