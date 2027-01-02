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
#include "ScriptedCreature.h"
#include "SpellAuras.h"
#include "SpellInfo.h"
#include "SpellScript.h"
#include "SpellScriptLoader.h"
#include "vault_of_archavon.h"

enum Spells
{
    SPELL_OVERCHARGED               = 64217,
    SPELL_OVERCHARGED_BLAST         = 64219,
    SPELL_OVERCHARGE                = 64218,
    SPELL_BERSERK                   = 26662,

    SPELL_CHAIN_LIGHTNING           = 64213,
    SPELL_LIGHTNING_NOVA            = 64216,
};

enum Events
{
    EVENT_CHAIN_LIGHTNING           = 1,
    EVENT_LIGHTNING_NOVA            = 2,
    EVENT_OVERCHARGE                = 3,
    EVENT_BERSERK                   = 4,
    EVENT_SUMMON_NEXT_MINION        = 5,
};

enum Misc
{
    EMOTE_OVERCHARGE                = 0,
    EMOTE_MINION_RESPAWN            = 1,
    EMOTE_BERSERK                   = 2,

    NPC_TEMPEST_MINION              = 33998,
    MAX_TEMPEST_MINIONS             = 4,
};

// A minion killed mid-fight is replaced next to the boss, not at one of the four start positions
float constexpr MINION_RESPAWN_MIN_DIST = 5.0f;
float constexpr MINION_RESPAWN_MAX_DIST = 10.0f;

struct Position TempestMinions[MAX_TEMPEST_MINIONS] =
{
    {-203.980103f, -281.287720f, 91.650223f, 1.598807f},
    {-233.489410f, -281.139282f, 91.652412f, 1.598807f},
    {-233.267578f, -297.104645f, 91.681915f, 1.598807f},
    {-203.842529f, -297.097015f, 91.745163f, 1.598807f}
};

/*######
##  Emalon the Storm Watcher
######*/
class boss_emalon : public CreatureScript
{
public:
    boss_emalon() : CreatureScript("boss_emalon") { }

    struct boss_emalonAI : public ScriptedAI
    {
        boss_emalonAI(Creature* creature) : ScriptedAI(creature), summons(me)
        {
            pInstance = me->GetInstanceScript();
        }

        InstanceScript* pInstance;
        EventMap events;
        SummonList summons;

        void ResetSummons()
        {
            summons.DespawnAll();
            for (uint8 i = 0; i < MAX_TEMPEST_MINIONS; ++i)
                me->SummonCreature(NPC_TEMPEST_MINION, TempestMinions[i], TEMPSUMMON_CORPSE_DESPAWN, 0);
        }

        void Reset() override
        {
            events.Reset();
            ResetSummons();

            if (pInstance)
            {
                if (pInstance->GetData(DATA_STONED))
                {
                    if (Aura* aur = me->AddAura(SPELL_STONED_AURA, me))
                    {
                        aur->SetMaxDuration(60 * MINUTE * IN_MILLISECONDS);
                        aur->SetDuration(60 * MINUTE * IN_MILLISECONDS);
                    }
                }
                pInstance->SetData(EVENT_EMALON, NOT_STARTED);
            }
        }

        void AttackStart(Unit* who) override
        {
            if (me->HasAura(SPELL_STONED_AURA))
                return;

            ScriptedAI::AttackStart(who);
        }

        void JustSummoned(Creature* summon) override
        {
            summons.Summon(summon);
        }

        void SummonedCreatureDies(Creature* cr, Unit*) override
        {
            summons.Despawn(cr);
            events.ScheduleEvent(EVENT_SUMMON_NEXT_MINION, 4s);
        }

        // Called by Creature::DespawnOnEvade (CREATURE_FLAG_EXTRA_HARD_RESET) after Reset() already
        // summoned a fresh set of minions; without this they outlive the boss and stack up per wipe.
        void SummonedCreatureDespawnAll() override
        {
            summons.DespawnAll();
        }

        void SpellHitTarget(Unit* target, SpellInfo const* spellInfo) override
        {
            // restore minions health
            if (spellInfo->Id == SPELL_OVERCHARGE)
                target->SetFullHealth();
        }

        void JustEngagedWith(Unit*  /*who*/) override
        {
            events.Reset();
            if (summons.size() < 4)
                ResetSummons();

            summons.DoZoneInCombat();

            events.ScheduleEvent(EVENT_CHAIN_LIGHTNING, 5s);
            events.ScheduleEvent(EVENT_LIGHTNING_NOVA, 40s);
            events.ScheduleEvent(EVENT_BERSERK, 6min);
            events.ScheduleEvent(EVENT_OVERCHARGE, 47s);

            if (pInstance)
                pInstance->SetData(EVENT_EMALON, IN_PROGRESS);
        }

        void JustDied(Unit* /*killer*/) override
        {
            summons.DespawnAll();
            events.Reset();
            if (pInstance)
                pInstance->SetData(EVENT_EMALON, DONE);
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
                case EVENT_CHAIN_LIGHTNING:
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0))
                        me->CastSpell(target, SPELL_CHAIN_LIGHTNING, false);
                    events.Repeat(25s);
                    break;
                case EVENT_LIGHTNING_NOVA:
                    me->CastSpell(me, SPELL_LIGHTNING_NOVA, false);
                    events.Repeat(40s);
                    break;
                case EVENT_OVERCHARGE:
                    if (!summons.empty())
                        me->CastCustomSpell(SPELL_OVERCHARGE, SPELLVALUE_MAX_TARGETS, 1, me, true);
                    Talk(EMOTE_OVERCHARGE);
                    events.Repeat(40s);
                    break;
                case EVENT_BERSERK:
                    me->CastSpell(me, SPELL_BERSERK, true);
                    Talk(EMOTE_BERSERK);
                    break;
                case EVENT_SUMMON_NEXT_MINION:
                {
                    float const dist = frand(MINION_RESPAWN_MIN_DIST, MINION_RESPAWN_MAX_DIST);
                    Position const pos = me->GetNearPosition(dist, frand(0.0f, static_cast<float>(2 * M_PI)));
                    // the replacement has to join the fight on its own instead of idling until a
                    // player walks into its aggro range
                    if (Creature* minion = me->SummonCreature(NPC_TEMPEST_MINION, pos, TEMPSUMMON_CORPSE_DESPAWN, 0))
                    {
                        DoZoneInCombat(minion);
                        if (Unit* victim = me->GetVictim())
                            minion->AI()->AttackStart(victim);
                    }
                    Talk(EMOTE_MINION_RESPAWN);
                    break;
                }
                default:
                    break;
            }

            DoMeleeAttackIfReady();
        }
    };

    CreatureAI* GetAI(Creature* creature) const override
    {
        return GetVaultOfArchavonAI<boss_emalonAI>(creature);
    }
};

class spell_voa_overcharge_aura : public AuraScript
{
    PrepareAuraScript(spell_voa_overcharge_aura);

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_OVERCHARGED_BLAST });
    }

    void HandlePeriodicDummy(AuraEffect const*  /*aurEff*/)
    {
        Unit* target = GetTarget();
        if (target->IsCreature() && GetAura()->GetStackAmount() >= 10)
        {
            target->CastSpell(target, SPELL_OVERCHARGED_BLAST, true);
            Unit::Kill(target, target, false);
        }

        PreventDefaultAction();
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_voa_overcharge_aura::HandlePeriodicDummy, EFFECT_2, SPELL_AURA_PERIODIC_DUMMY);
    }
};

class spell_voa_lightning_nova : public SpellScript
{
    PrepareSpellScript(spell_voa_lightning_nova);

    void HandleOnHit()
    {
        int32 damage = 0;
        if (Unit* target = GetHitUnit())
        {
            float dist = target->GetDistance(GetCaster());
            damage = int32(GetHitDamage() * (70.0f - std::min(70.0f, dist)) / 70.0f);
        }

        SetHitDamage(damage);
    }

    void Register() override
    {
        OnHit += SpellHitFn(spell_voa_lightning_nova::HandleOnHit);
    }
};

void AddSC_boss_emalon()
{
    new boss_emalon();

    RegisterSpellScript(spell_voa_overcharge_aura);
    RegisterSpellScript(spell_voa_lightning_nova);
}
