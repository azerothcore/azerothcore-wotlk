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
#include "Containers.h"
#include "CreatureScript.h"
#include "InstanceScript.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "SpellMgr.h"
#include "naxxramas.h"
#include <vector>

enum Says
{
    SAY_AGGRO                       = 0,
    SAY_GREET                       = 1,
    SAY_SLAY                        = 2,
    EMOTE_LOCUST                    = 3
};

enum GuardSays
{
    EMOTE_SPAWN                     = 1,
    EMOTE_SCARAB                    = 2
};

enum Spells
{
    SPELL_IMPALE                    = 28783,
    SPELL_LOCUST_SWARM              = 28785,
    SPELL_SUMMON_CORPSE_SCARABS_5   = 29105,
    SPELL_SUMMON_CORPSE_SCARABS_10  = 28864,
    SPELL_BERSERK                   = 26662
};

enum Misc
{
    ACHIEV_TIMED_START_EVENT        = 9891
};

Position const cryptguardPositions[] = {
    { 3300.5027f, -3503.5745f, 287.16058f, 2.3212879f },
    { 3299.2830f, -3450.9380f, 287.16058f, 3.8397243f },
    { 3334.4100f, -3476.8400f, 287.15533f, 0.0f }
};

struct boss_anubrekhan : public BossAI
{
    boss_anubrekhan(Creature* creature) : BossAI(creature, BOSS_ANUB) { }

    // The corpse has to stay: Corpse Scarabs burst out of it later in the fight
    void SummonCryptGuard(Position const& position)
    {
        me->SummonCreature(NPC_CRYPT_GUARD, position, TEMPSUMMON_CORPSE_TIMED_DESPAWN, 5 * MINUTE * IN_MILLISECONDS);
    }

    void SummonCryptGuards()
    {
        if (Is25ManRaid())
        {
            SummonCryptGuard(cryptguardPositions[0]);
            SummonCryptGuard(cryptguardPositions[1]);
        }
    }

    bool HasLocustSwarm() const
    {
        return me->HasAura(sSpellMgr->GetSpellIdForDifficulty(SPELL_LOCUST_SWARM, me));
    }

    void CastImpale()
    {
        Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 0.0f, false);
        if (!target || DoCast(target, SPELL_IMPALE) != SPELL_CAST_OK)
            return;

        // The spikes follow his facing. The core turns him back as soon as the cast ends, and not at all for the
        // instant 25-man version, so he targets the unit and stands still until the spikes are gone.
        me->SetTarget(target->GetGUID());
        me->SetControlled(true, UNIT_STATE_ROOT);
        scheduler.Schedule(RAID_MODE(1600ms, 1200ms), [this](TaskContext /*context*/) {
            me->SetControlled(false, UNIT_STATE_ROOT);
            if (Unit* victim = me->GetVictim())
                me->SetTarget(victim->GetGUID());
        });
    }

    void SummonCorpseScarabs()
    {
        std::vector<Creature*> corpses;
        for (ObjectGuid const& guid : summons)
            if (Creature* guard = ObjectAccessor::GetCreature(*me, guid))
                if (guard->GetEntry() == NPC_CRYPT_GUARD && !guard->IsAlive())
                    corpses.push_back(guard);

        if (corpses.empty())
            return;

        Creature* corpse = Acore::Containers::SelectRandomContainerElement(corpses);
        corpse->CastSpell(corpse, RAID_MODE(SPELL_SUMMON_CORPSE_SCARABS_5, SPELL_SUMMON_CORPSE_SCARABS_10), true,
            nullptr, nullptr, me->GetGUID());
        corpse->AI()->Talk(EMOTE_SCARAB);
        corpse->DespawnOrUnsummon(1200ms);
    }

    void Reset() override
    {
        BossAI::Reset();
        SummonCryptGuards();
    }

    void EnterEvadeMode(EvadeReason why) override
    {
        me->SetControlled(false, UNIT_STATE_ROOT);
        BossAI::EnterEvadeMode(why);
    }

    void JustSummoned(Creature* cr) override
    {
        if (me->IsInCombat())
        {
            cr->SetInCombatWithZone();
            if (cr->GetEntry() == NPC_CRYPT_GUARD)
                cr->AI()->Talk(EMOTE_SPAWN, me);
        }
        summons.Summon(cr);
    }

    void JustDied(Unit* killer) override
    {
        // Crypt Guards and Corpse Scarabs keep fighting after his death
        summons.clear();
        BossAI::JustDied(killer);
        instance->DoStartTimedAchievement(ACHIEVEMENT_TIMED_TYPE_EVENT, ACHIEV_TIMED_START_EVENT);
    }

    void KilledUnit(Unit* victim) override
    {
        if (!victim->IsPlayer())
            return;

        Talk(SAY_SLAY);
        victim->CastSpell(victim, SPELL_SUMMON_CORPSE_SCARABS_5, true, nullptr, nullptr, me->GetGUID());
        instance->StorePersistentData(PERSISTENT_DATA_IMMORTAL_FAIL, 1);
    }

    void JustEngagedWith(Unit* who) override
    {
        BossAI::JustEngagedWith(who);
        me->CallForHelp(30.0f);
        Talk(SAY_AGGRO);

        if (!summons.HasEntry(NPC_CRYPT_GUARD))
            SummonCryptGuards();

        if (!Is25ManRaid())
        {
            scheduler.Schedule(16s, [this](TaskContext /*context*/) {
                SummonCryptGuard(cryptguardPositions[2]);
            });
        }

        // Both wait for a Locust Swarm to end
        scheduler.Schedule(11s, RAID_MODE(19s, 23s), [this](TaskContext context) {
            if (HasLocustSwarm())
            {
                context.Repeat(1s);
                return;
            }

            CastImpale();
            context.Repeat(RAID_MODE(14s, 12s), RAID_MODE(27s, 30s));
        });

        scheduler.Schedule(60s, 100s, [this](TaskContext context) {
            if (HasLocustSwarm())
            {
                context.Repeat(1s);
                return;
            }

            SummonCorpseScarabs();
            context.Repeat(60s, 100s);
        });

        ScheduleTimedEvent(80s, 2min, [&] {
            Talk(EMOTE_LOCUST);
            DoCastSelf(SPELL_LOCUST_SWARM);

            scheduler.Schedule(3s, [this](TaskContext /*context*/) {
                SummonCryptGuard(cryptguardPositions[2]);
            });
        }, 90s);

        ScheduleEnrageTimer(SPELL_BERSERK, 10min);
    }
};

class at_anubrekhan_entrance : public OnlyOnceAreaTriggerScript
{
public:
    at_anubrekhan_entrance() : OnlyOnceAreaTriggerScript("at_anubrekhan_entrance") { }

    bool _OnTrigger(Player* player, AreaTrigger const* /*trigger*/) override
    {
        InstanceScript* instance = player->GetInstanceScript();
        if (!instance || instance->GetBossState(BOSS_ANUB) != NOT_STARTED)
            return true;

        if (Creature* anubrekhan = instance->GetCreature(DATA_ANUBREKHAN_BOSS))
            anubrekhan->AI()->Talk(SAY_GREET);

        return true;
    }
};

void AddSC_boss_anubrekhan()
{
    RegisterNaxxramasCreatureAI(boss_anubrekhan);
    new at_anubrekhan_entrance();
}
