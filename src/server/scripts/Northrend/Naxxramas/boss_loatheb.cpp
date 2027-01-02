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
#include "Random.h"
#include "ScriptedCreature.h"
#include "SpellAuraEffects.h"
#include "SpellScript.h"
#include "SpellScriptLoader.h"
#include "naxxramas.h"
#include <algorithm>
#include <vector>

enum Spells
{
    SPELL_NECROTIC_AURA                         = 55593,
    SPELL_NECROTIC_AURA_WARNING                 = 59481,
    SPELL_NECROTIC_AURA_PRE_WARNING             = 60929,
    SPELL_SUMMON_SPORE                          = 29234,
    SPELL_DEATHBLOOM                            = 29865,
    SPELL_INEVITABLE_DOOM                       = 29204,
    SPELL_BERSERK                               = 26662,

    // Eye Stalk
    SPELL_BIRTH                                 = 26586,
    SPELL_SUBMERGE_VISUAL                       = 28819,
    SPELL_MIND_FLAY                             = 29407
};

enum Events
{
    EVENT_NECROTIC_AURA                         = 1,
    EVENT_DEATHBLOOM                            = 2,
    EVENT_INEVITABLE_DOOM                       = 3,
    EVENT_BERSERK                               = 4,
    EVENT_SUMMON_SPORE                          = 5,
    EVENT_FAST_DOOM                             = 6,

    // Eye Stalk
    EVENT_MIND_FLAY                             = 7
};

enum Texts
{
    SAY_NECROTIC_AURA_APPLIED                   = 0,
    SAY_NECROTIC_AURA_REMOVED                   = 1,
    SAY_NECROTIC_AURA_FADING                    = 2
};

class boss_loatheb : public CreatureScript
{
public:
    boss_loatheb() : CreatureScript("boss_loatheb") { }

    CreatureAI* GetAI(Creature* pCreature) const override
    {
        return GetNaxxramasAI<boss_loathebAI>(pCreature);
    }

    struct boss_loathebAI : public BossAI
    {
        explicit boss_loathebAI(Creature* c) : BossAI(c, BOSS_LOATHEB)
        {
            me->SetHomePosition(me->GetPositionX(), me->GetPositionY(), me->GetPositionZ(), me->GetOrientation());
        }

        bool fastDoom;

        void Reset() override
        {
            BossAI::Reset();
            fastDoom = false;
        }

        void JustSummoned(Creature* cr) override
        {
            summons.Summon(cr);

            // Spores start crawling shortly after they appear
            cr->m_Events.AddEventAtOffset([cr]
            {
                if (cr->IsAlive())
                    cr->SetInCombatWithZone();
            }, 1200ms);
        }

        void SummonedCreatureDies(Creature* cr, Unit*) override
        {
            instance->SetData(DATA_SPORE_KILLED, 0);
            cr->DespawnOrUnsummon(3700ms);
        }

        void KilledUnit(Unit* who) override
        {
            if (who->IsPlayer())
                instance->StorePersistentData(PERSISTENT_DATA_IMMORTAL_FAIL, 1);
        }

        void JustEngagedWith(Unit* who) override
        {
            BossAI::JustEngagedWith(who);
            me->SetInCombatWithZone();

            // The first spore comes together with the first aura
            Milliseconds const firstAura = randtime(10000ms, 11300ms);
            events.ScheduleEvent(EVENT_NECROTIC_AURA, firstAura);
            events.ScheduleEvent(EVENT_SUMMON_SPORE, firstAura);
            events.ScheduleEvent(EVENT_DEATHBLOOM, 5000ms, 6500ms);
            events.ScheduleEvent(EVENT_INEVITABLE_DOOM, RAID_MODE(120s, 90s));
            events.ScheduleEvent(EVENT_FAST_DOOM, 5min);
            events.ScheduleEvent(EVENT_BERSERK, 12min);
        }

        void JustDied(Unit* killer) override
        {
            // Spores keep fighting after his death
            summons.clear();
            BossAI::JustDied(killer);
        }

        void UpdateAI(uint32 diff) override
        {
            if (!UpdateVictim() || !IsInRoom())
                return;

            events.Update(diff);
            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;

            switch (events.ExecuteEvent())
            {
                case EVENT_SUMMON_SPORE:
                    DoCastSelf(SPELL_SUMMON_SPORE, true);
                    events.Repeat(RAID_MODE(35600ms, 15800ms));
                    break;
                case EVENT_NECROTIC_AURA:
                    DoCastSelf(SPELL_NECROTIC_AURA, true);
                    DoCastSelf(SPELL_NECROTIC_AURA_WARNING, true);
                    DoCastSelf(SPELL_NECROTIC_AURA_PRE_WARNING, true);
                    Talk(SAY_NECROTIC_AURA_APPLIED);
                    events.Repeat(20200ms, 21500ms);
                    break;
                case EVENT_DEATHBLOOM:
                    me->CastSpell(me, SPELL_DEATHBLOOM, false);
                    events.Repeat(30s, 31s);
                    break;
                case EVENT_INEVITABLE_DOOM:
                    me->CastSpell(me, SPELL_INEVITABLE_DOOM, false);
                    if (fastDoom)
                        events.Repeat(15s);
                    else
                        events.Repeat(29s, 32s);

                    break;
                case EVENT_FAST_DOOM:
                    fastDoom = true;
                    break;
                case EVENT_BERSERK:
                    me->CastSpell(me, SPELL_BERSERK, true);
                    break;
            }
            DoMeleeAttackIfReady();
        }

        bool IsInRoom()
        {
            // Calculate the distance between his home position to the gate
            if (me->GetExactDist(me->GetHomePosition().GetPositionX(),
                                 me->GetHomePosition().GetPositionY(),
                                 me->GetHomePosition().GetPositionZ()) > 50.0f)
            {
                EnterEvadeMode(EVADE_REASON_BOUNDARY);
                return false;
            }
            return true;
        }
    };
};

// A player farther away than this is dropped from an Eye Stalk's fight
static float const EyeStalkCombatRange = 100.0f;

// 16236 - Eye Stalk
struct npc_naxxramas_eye_stalk : public ScriptedAI
{
    npc_naxxramas_eye_stalk(Creature* creature) : ScriptedAI(creature)
    {
        me->SetCombatMovement(false);
    }

    void Reset() override
    {
        // The scheduler holds the time it stays up, which runs on through a fight
        events.Reset();
    }

    void DoAction(int32 action) override
    {
        if (action == ACTION_EYE_STALK_FIRST_CYCLE)
            _firstCycle = true;
    }

    void JustRespawned() override
    {
        ScriptedAI::JustRespawned();
        scheduler.CancelAll();
        _submerged = false;
        // The core only updates it while a player is near, but respawns it at any time. Without this, all of them would
        // wait above ground for a player and then submerge together.
        me->setActive(true);
        me->SetStandState(UNIT_STAND_STATE_STAND);

        // A killed one is back as fast as one that submerged
        me->SetReactState(REACT_AGGRESSIVE);
        me->SetCorpseDelay(20);
        me->SetRespawnDelay(28);

        Milliseconds upTime = randtime(20600ms, 31200ms);
        if (_firstCycle)
        {
            // They all load at the same moment: start each one somewhere in its cycle of about 75 seconds
            _firstCycle = false;
            Milliseconds const elapsed = randtime(0ms, 75000ms);
            if (elapsed >= upTime)
            {
                Submerge(1ms, Seconds(std::max<int64>(2, (75000 - elapsed.count()) / IN_MILLISECONDS)));
                return;
            }

            upTime -= elapsed;
        }
        else
            DoCastSelf(SPELL_BIRTH, true);

        scheduler.Schedule(1s, [this](TaskContext context)
        {
            DropDistantEnemies();
            context.Repeat(1s);
        });

        scheduler.Schedule(upTime, [this](TaskContext context)
        {
            // Never submerges in a fight
            if (me->IsInCombat())
            {
                context.Repeat(1s);
                return;
            }

            DoCastSelf(SPELL_SUBMERGE_VISUAL, true);
            me->SetStandState(UNIT_STAND_STATE_SUBMERGED);
            Submerge(400ms, randtime(46s, 52s));
        });
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        events.ScheduleEvent(EVENT_MIND_FLAY, 0ms);
    }

    void UpdateAI(uint32 diff) override
    {
        if (_submerged)
            return;

        scheduler.Update(diff);
        if (_submerged || !UpdateVictim())
            return;

        events.Update(diff);
        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        // Casts again as soon as the channel ends, or shortly after a failed cast
        if (events.ExecuteEvent() == EVENT_MIND_FLAY)
        {
            DoCastRandomTarget(SPELL_MIND_FLAY, 0, RAID_MODE(45.0f, 35.0f));
            events.Repeat(500ms);
        }

        DoMeleeAttackIfReady();
    }

private:
    // It can't follow, and in a raid distance alone never ends a fight
    void DropDistantEnemies()
    {
        auto const& combatRefs = me->GetCombatManager().GetPvECombatRefs();

        std::vector<ObjectGuid> distantEnemies;
        for (auto const& [guid, combatRef] : combatRefs)
            if (me->GetExactDist(combatRef->GetOther(me)) > EyeStalkCombatRange)
                distantEnemies.push_back(guid);

        if (distantEnemies.empty())
            return;

        for (ObjectGuid const& guid : distantEnemies)
        {
            auto itr = combatRefs.find(guid);
            if (itr != combatRefs.end())
                itr->second->EndCombat();
        }

        if (!me->IsInCombat())
            EnterEvadeMode(EVADE_REASON_NO_HOSTILES);
    }

    void Submerge(Milliseconds despawnDelay, Seconds respawnDelay)
    {
        _submerged = true;
        me->SetReactState(REACT_PASSIVE);
        me->DespawnOrUnsummon(despawnDelay, respawnDelay);
    }

    bool _firstCycle = false;
    bool _submerged = false;
};

// 59481 - Necrotic Aura Warning, 60929 - Necrotic Aura Pre Warning
class spell_loatheb_necrotic_aura_warning : public AuraScript
{
    PrepareAuraScript(spell_loatheb_necrotic_aura_warning);

    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        AuraRemoveMode const removeMode = GetTargetApplication()->GetRemoveMode();
        if (removeMode != AURA_REMOVE_BY_EXPIRE && removeMode != AURA_REMOVE_BY_DEATH)
            return;

        if (Creature* loatheb = GetTarget()->ToCreature())
        {
            bool const isRemoved = GetId() == SPELL_NECROTIC_AURA_WARNING;
            loatheb->AI()->Talk(isRemoved ? SAY_NECROTIC_AURA_REMOVED : SAY_NECROTIC_AURA_FADING);
        }
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_loatheb_necrotic_aura_warning::HandleRemove,
            EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

void AddSC_boss_loatheb()
{
    new boss_loatheb();
    RegisterNaxxramasCreatureAI(npc_naxxramas_eye_stalk);
    RegisterSpellScript(spell_loatheb_necrotic_aura_warning);
}
