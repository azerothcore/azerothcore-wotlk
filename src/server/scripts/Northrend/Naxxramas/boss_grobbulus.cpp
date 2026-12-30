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
#include "SpellAuraEffects.h"
#include "SpellAuras.h"
#include "SpellScript.h"
#include "SpellScriptLoader.h"
#include "naxxramas.h"

enum Spells
{
    SPELL_POISON_CLOUD                      = 28240,
    SPELL_MUTATING_INJECTION                = 28169,
    SPELL_MUTATING_EXPLOSION                = 28206,
    SPELL_SLIME_SPRAY                       = 28157,
    SPELL_POISON_CLOUD_DAMAGE_AURA          = 28158,
    SPELL_BERSERK                           = 26662,
    SPELL_BOMBARD_SLIME                     = 28280
};

enum Emotes
{
    EMOTE_SLIME                             = 0,
    EMOTE_INJECTION                         = 1
};

enum Events
{
    EVENT_BERSERK                           = 1,
    EVENT_POISON_CLOUD                      = 2,
    EVENT_SLIME_SPRAY                       = 3,
    EVENT_MUTATING_INJECTION                = 4,
    EVENT_RESTART_TIMERS                    = 5
};

enum Misc
{
    NPC_GROBBULUS_CLOUD                     = 16363,
    NPC_FALLOUT_SLIME                       = 16290,
    NPC_STICHED_GIANT                       = 16025,

    // Point of his patrol (path 1277810) above the pipe
    POINT_PIPE                              = 20
};

static float const PoisonCloudGrowthPerSecond = 0.33f;
static uint32 const PoisonCloudLifetime = 61 * IN_MILLISECONDS;

class boss_grobbulus : public CreatureScript
{
public:
    boss_grobbulus() : CreatureScript("boss_grobbulus") { }

    CreatureAI* GetAI(Creature* pCreature) const override
    {
        return GetNaxxramasAI<boss_grobbulusAI>(pCreature);
    }

    struct boss_grobbulusAI : public BossAI
    {
        explicit boss_grobbulusAI(Creature* c) : BossAI(c, BOSS_GROBBULUS)
        {}

        bool _timersRestarted{};

        void Reset() override
        {
            BossAI::Reset();
            _timersRestarted = false;
        }

        void EnterEvadeMode(EvadeReason why) override
        {
            DespawnClouds();
            BossAI::EnterEvadeMode(why);
        }

        void MovementInform(uint32 type, uint32 pointId) override
        {
            if (type != WAYPOINT_MOTION_TYPE || pointId != POINT_PIPE)
                return;

            // He throws the slimes shortly before he walks on
            scheduler.Schedule(47300ms, [this](TaskContext /*context*/)
            {
                CastBombardSlime(Is25ManRaid() ? 3 : 1);
            });
        }

        // Clouds of injected players are not his summons
        void DespawnClouds()
        {
            std::list<Creature*> clouds;
            me->GetCreatureListWithEntryInGrid(clouds, NPC_GROBBULUS_CLOUD, 300.0f);
            for (Creature* cloud : clouds)
                cloud->DespawnOrUnsummon();
        }

        void ScheduleSpells(Milliseconds cloudMin, Milliseconds cloudMax)
        {
            events.RescheduleEvent(EVENT_POISON_CLOUD, cloudMin, cloudMax);
            events.RescheduleEvent(EVENT_MUTATING_INJECTION, 10300ms, 16300ms);
            events.RescheduleEvent(EVENT_SLIME_SPRAY, 26s, 30s);
        }

        // Sniffed: 3 slimes in 25-man, 1 in 10-man, cast 1.2s apart at the spell's DB target.
        void CastBombardSlime(uint8 castsLeft)
        {
            if (!castsLeft || me->IsInCombat())
                return;

            DoCastSelf(SPELL_BOMBARD_SLIME);
            scheduler.Schedule(1200ms, [this, castsLeft](TaskContext /*context*/)
            {
                CastBombardSlime(castsLeft - 1);
            });
        }

        void PullChamberAdds(Unit* target)
        {
            if (!target)
                return;
            std::list<Creature*> StichedGiants;
            me->GetCreaturesWithEntryInRange(StichedGiants, 300.0f, NPC_STICHED_GIANT);
            for (std::list<Creature*>::const_iterator itr = StichedGiants.begin(); itr != StichedGiants.end(); ++itr)
            {
                (*itr)->ToCreature()->AI()->AttackStart(target);
            }
        }

        void JustEngagedWith(Unit* who) override
        {
            BossAI::JustEngagedWith(who);
            PullChamberAdds(who);
            me->SetInCombatWithZone();
            ScheduleSpells(2300ms, 14900ms);
            events.ScheduleEvent(EVENT_RESTART_TIMERS, 90s);
            events.ScheduleEvent(EVENT_BERSERK, RAID_MODE(720s, 540s));
        }

        void JustSummoned(Creature* cr) override
        {
            if (cr->GetEntry() == NPC_FALLOUT_SLIME)
            {
                cr->SetReactState(REACT_PASSIVE);
                cr->m_Events.AddEventAtOffset([cr]()
                {
                    if (!cr->IsAlive())
                        return;

                    cr->SetReactState(REACT_AGGRESSIVE);
                    cr->SetInCombatWithZone();
                }, 2s, 2400ms);
            }
            summons.Summon(cr);
        }

        void JustDied(Unit* killer) override
        {
            // Fallout Slimes fight on, and in 25-man the clouds run out their time
            summons.RemoveIf([](ObjectGuid const& guid)
            {
                return guid.GetEntry() == NPC_FALLOUT_SLIME || guid.GetEntry() == NPC_GROBBULUS_CLOUD;
            });
            if (!Is25ManRaid())
                DespawnClouds();

            BossAI::JustDied(killer);
        }

        void KilledUnit(Unit* who) override
        {
            if (who->IsPlayer())
                instance->StorePersistentData(PERSISTENT_DATA_IMMORTAL_FAIL, 1);
        }

        void UpdateAI(uint32 diff) override
        {
            scheduler.Update(diff);

            if (!UpdateVictim())
                return;

            events.Update(diff);
            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;

            switch (events.ExecuteEvent())
            {
                case EVENT_POISON_CLOUD:
                    me->CastSpell(me, SPELL_POISON_CLOUD, true);
                    events.Repeat(14500ms, 17s);
                    break;
                case EVENT_RESTART_TIMERS:
                    _timersRestarted = true;
                    ScheduleSpells(6s, 17s);
                    break;
                case EVENT_BERSERK:
                    me->CastSpell(me, SPELL_BERSERK, true);
                    break;
                case EVENT_SLIME_SPRAY:
                    Talk(EMOTE_SLIME);
                    me->CastSpell(me->GetVictim(), SPELL_SLIME_SPRAY, false);
                    events.Repeat(31s, 37s);
                    break;
                case EVENT_MUTATING_INJECTION:
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 100.0f, true, false, -SPELL_MUTATING_INJECTION))
                    {
                        me->CastSpell(target, SPELL_MUTATING_INJECTION, false);
                        Talk(EMOTE_INJECTION, target);
                    }
                    if (_timersRestarted)
                        events.Repeat(9700ms);
                    else
                        events.Repeat(RAID_MODE(10100ms, 10900ms), 13300ms);
                    break;
            }
            DoMeleeAttackIfReady();
        }
    };
};

class boss_grobbulus_poison_cloud : public CreatureScript
{
public:
    boss_grobbulus_poison_cloud() : CreatureScript("boss_grobbulus_poison_cloud") { }

    CreatureAI* GetAI(Creature* pCreature) const override
    {
        return GetNaxxramasAI<boss_grobbulus_poison_cloudAI>(pCreature);
    }

    struct boss_grobbulus_poison_cloudAI : public NullCreatureAI
    {
        explicit boss_grobbulus_poison_cloudAI(Creature* pCreature) : NullCreatureAI(pCreature) { }

        uint32 sizeTimer{};
        bool auraCast{};

        void Reset() override
        {
            sizeTimer = 0;
            auraCast = false;
            me->SetFloatValue(UNIT_FIELD_COMBATREACH, 0.0f);
            me->SetFaction(FACTION_BOOTY_BAY);
        }

        void KilledUnit(Unit* who) override
        {
            if (who->IsPlayer() && me->GetInstanceScript()->GetBossState(BOSS_GROBBULUS) == IN_PROGRESS)
                me->GetInstanceScript()->StorePersistentData(PERSISTENT_DATA_IMMORTAL_FAIL, 1);
        }

        void UpdateAI(uint32 diff) override
        {
            if (!auraCast) // not in Reset, it has to come after the spawn to be visible
            {
                DoCastSelf(SPELL_POISON_CLOUD_DAMAGE_AURA, true);
                auraCast = true;
            }

            sizeTimer += diff;
            if (sizeTimer >= PoisonCloudLifetime)
            {
                me->DespawnOrUnsummon();
                return;
            }

            // The combat reach holds the radius, which grows from 0 to 20 yd
            me->SetFloatValue(UNIT_FIELD_COMBATREACH, PoisonCloudGrowthPerSecond * sizeTimer / IN_MILLISECONDS);
        }
    };
};

class spell_grobbulus_poison : public SpellScript
{
    PrepareSpellScript(spell_grobbulus_poison);

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        Unit* cloud = GetCaster();
        targets.remove_if([cloud](WorldObject* target)
        {
            return cloud->GetExactDist(target) > cloud->GetCombatReach();
        });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_grobbulus_poison::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
    }
};

class spell_grobbulus_mutating_injection_aura : public AuraScript
{
    PrepareAuraScript(spell_grobbulus_mutating_injection_aura);

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MUTATING_EXPLOSION });
    }

    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        switch (GetTargetApplication()->GetRemoveMode())
        {
            case AURA_REMOVE_BY_ENEMY_SPELL:
            case AURA_REMOVE_BY_EXPIRE:
                if (auto caster = GetCaster())
                {
                    caster->CastSpell(GetTarget(), SPELL_MUTATING_EXPLOSION, true);
                }
                break;
            default:
                return;
        }
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_grobbulus_mutating_injection_aura::HandleRemove, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

class spell_grobbulus_slime_spray : public SpellScript
{
    PrepareSpellScript(spell_grobbulus_slime_spray);

    void HandleHit()
    {
        if (Unit* target = GetHitUnit())
            GetCaster()->SummonCreature(NPC_FALLOUT_SLIME, target->GetPositionX(), target->GetPositionY(), target->GetPositionZ());
    }

    void Register() override
    {
        OnHit += SpellHitFn(spell_grobbulus_slime_spray::HandleHit);
    }
};

void AddSC_boss_grobbulus()
{
    new boss_grobbulus();
    new boss_grobbulus_poison_cloud();
    RegisterSpellScript(spell_grobbulus_mutating_injection_aura);
    RegisterSpellScript(spell_grobbulus_poison);
    RegisterSpellScript(spell_grobbulus_slime_spray);
}
