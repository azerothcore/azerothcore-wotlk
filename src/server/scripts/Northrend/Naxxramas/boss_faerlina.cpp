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

#include "AreaTriggerScript.h"
#include "CreatureScript.h"
#include "InstanceScript.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "naxxramas.h"
#include <list>

enum Yells
{
    SAY_GREET                           = 0,
    SAY_AGGRO                           = 1,
    SAY_SLAY                            = 2,
    SAY_DEATH                           = 3,
    EMOTE_WIDOWS_EMBRACE                = 4,
    EMOTE_FRENZY                        = 5,
    SAY_FRENZY                          = 6
};

enum Spells
{
    SPELL_POISON_BOLT_VOLLEY            = 28796,
    SPELL_RAIN_OF_FIRE                  = 28794,
    SPELL_FRENZY                        = 28798,
    SPELL_WIDOWS_EMBRACE                = 28732,
};

enum Groups
{
    GROUP_FRENZY                        = 1,
    GROUP_POISON_BOLT_VOLLEY            = 2
};

enum Misc
{
    NPC_NAXXRAMAS_WORSHIPPER            = 16506,
    NPC_NAXXRAMAS_FOLLOWER              = 16505,
    NPC_NAXXRAMAS_CULTIST               = 15980,
    NPC_NAXXRAMAS_ACOLYTE               = 15981
};

class boss_faerlina : public CreatureScript
{
public:
    boss_faerlina() : CreatureScript("boss_faerlina") { }

    CreatureAI* GetAI(Creature* pCreature) const override
    {
        return GetNaxxramasAI<boss_faerlinaAI>(pCreature);
    }

    struct boss_faerlinaAI : public BossAI
    {
        boss_faerlinaAI(Creature* c) : BossAI(c, BOSS_FAERLINA) { }

        bool HasWidowsEmbrace() const
        {
            return me->HasAura(sSpellMgr->GetSpellIdForDifficulty(SPELL_WIDOWS_EMBRACE, me));
        }

        void SummonHelpers()
        {
            me->SummonCreature(NPC_NAXXRAMAS_WORSHIPPER, 3362.66f, -3620.97f, 261.08f, 4.57276f);
            me->SummonCreature(NPC_NAXXRAMAS_WORSHIPPER, 3344.3f, -3618.31f, 261.08f, 4.69494f);
            me->SummonCreature(NPC_NAXXRAMAS_WORSHIPPER, 3356.71f, -3620.05f, 261.08f, 4.57276f);
            me->SummonCreature(NPC_NAXXRAMAS_WORSHIPPER, 3350.26f, -3619.11f, 261.08f, 4.67748f);
            if (Is25ManRaid())
            {
                me->SummonCreature(NPC_NAXXRAMAS_FOLLOWER, 3347.554f, -3616.5378f, 261.08005f, 4.8345618f);
                me->SummonCreature(NPC_NAXXRAMAS_FOLLOWER, 3360.4963f, -3618.1133f, 261.08005f, 4.4331365f);
            }
        }

        void Reset() override
        {
            BossAI::Reset();
            summons.DespawnAll();
            SummonHelpers();
        }

        void JustEngagedWith(Unit* who) override
        {
            BossAI::JustEngagedWith(who);
            Talk(SAY_AGGRO);

            // The cultists and acolytes left alive in front of her join the fight
            std::list<Creature*> cultists;
            me->GetCreatureListWithEntryInGrid(cultists, { NPC_NAXXRAMAS_CULTIST, NPC_NAXXRAMAS_ACOLYTE }, 100.0f);
            for (Creature* cultist : cultists)
                if (cultist->IsAlive() && !cultist->GetVictim() && cultist->IsValidAttackTarget(who))
                    cultist->EngageWithTarget(who);

            scheduler.Schedule(1200ms, [this](TaskContext /*context*/) {
                this->summons.DoZoneInCombat();
            });

            scheduler.Schedule(15s, 22s, GROUP_POISON_BOLT_VOLLEY, [this](TaskContext context) {
                me->CastCustomSpell(SPELL_POISON_BOLT_VOLLEY, SPELLVALUE_MAX_TARGETS, RAID_MODE(3, 10), nullptr, false);
                context.Repeat(7s, 15s);
            });

            ScheduleTimedEvent(RAID_MODE(8s, 7s), RAID_MODE(16s, 12s), [&] {
                DoCastRandomTarget(SPELL_RAIN_OF_FIRE);
            }, 7s, RAID_MODE(18s, 15s));

            scheduler.Schedule(60s, 66s, GROUP_FRENZY, [this](TaskContext context) {
                if (!HasWidowsEmbrace())
                {
                    Talk(SAY_FRENZY);
                    Talk(EMOTE_FRENZY);
                    DoCastSelf(SPELL_FRENZY, true);
                    context.Repeat(60s, 66s);
                }
                else
                    context.Repeat(30s);
            });
        }

        void KilledUnit(Unit* who) override
        {
            if (!who->IsPlayer())
                return;

            if (!urand(0, 3))
                Talk(SAY_SLAY);

            instance->StorePersistentData(PERSISTENT_DATA_IMMORTAL_FAIL, 1);
        }

        void JustDied(Unit*  killer) override
        {
            // Worshippers and Followers keep fighting after her death
            summons.clear();
            BossAI::JustDied(killer);
            Talk(SAY_DEATH);
        }

        void SpellHit(Unit* caster, SpellInfo const* spell) override
        {
            if (spell->Id == sSpellMgr->GetSpellIdForDifficulty(SPELL_WIDOWS_EMBRACE, me))
            {
                Talk(EMOTE_WIDOWS_EMBRACE);
                // It stops Poison Bolt Volley for its full 30 seconds
                scheduler.RescheduleGroup(GROUP_POISON_BOLT_VOLLEY, 30s, 36s);

                // Used before Frenzy, it doesn't delay it
                uint32 const frenzy = sSpellMgr->GetSpellIdForDifficulty(SPELL_FRENZY, me);
                if (me->HasAura(frenzy))
                {
                    me->RemoveAurasDueToSpell(frenzy);
                    scheduler.RescheduleGroup(GROUP_FRENZY, 1min);
                    instance->SetData(DATA_FRENZY_REMOVED, 0);
                }

                if (Is25ManRaid())
                    caster->KillSelf();
            }
        }
    };
};

class at_faerlina_entrance : public OnlyOnceAreaTriggerScript
{
public:
    at_faerlina_entrance() : OnlyOnceAreaTriggerScript("at_faerlina_entrance") { }

    bool _OnTrigger(Player* player, AreaTrigger const* /*trigger*/) override
    {
        InstanceScript* instance = player->GetInstanceScript();
        if (!instance || instance->GetBossState(BOSS_FAERLINA) != NOT_STARTED)
            return true;

        if (Creature* faerlina = instance->GetCreature(DATA_FAERLINA_BOSS))
            faerlina->AI()->Talk(SAY_GREET);

        return true;
    }
};

void AddSC_boss_faerlina()
{
    new boss_faerlina();
    new at_faerlina_entrance();
}
