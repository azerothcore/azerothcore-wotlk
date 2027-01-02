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
#include "ObjectAccessor.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "SpellScript.h"
#include "SpellScriptLoader.h"
#include "naxxramas.h"

enum Spells
{
    SPELL_MORTAL_WOUND                  = 54378,
    SPELL_ENRAGE                        = 28371,
    SPELL_DECIMATE                      = 28374,
    SPELL_DECIMATE_DAMAGE               = 28375,
    SPELL_BERSERK                       = 26662,
    SPELL_INFECTED_WOUND                = 29306,
    SPELL_ZOMBIE_CHOW_SEARCH            = 28239
};

enum Events
{
    EVENT_MORTAL_WOUND                  = 1,
    EVENT_ENRAGE                        = 2,
    EVENT_DECIMATE                      = 3,
    EVENT_BERSERK                       = 4,
    EVENT_SUMMON_ZOMBIE                 = 5,
    EVENT_CAN_EAT_ZOMBIE                = 6,
    EVENT_DECIMATE_AFTERMATH            = 7,
    EVENT_FINISH_MEAL                   = 8
};

enum Misc
{
    NPC_ZOMBIE_CHOW                     = 16360,
    POINT_ZOMBIE                        = 1
};

enum Emotes
{
    EMOTE_SPOTS_ONE                     = 0,
    EMOTE_DECIMATE                      = 1,
    EMOTE_ENRAGE                        = 2,
    EMOTE_DEVOURS_ALL                   = 3,
    EMOTE_BERSERK                       = 4
};

const Position zombiePos[3] =
{
    {3270.132f, -3169.948f, 297.589f, 5.8818f},
    {3255.7075f, -3135.6768f, 297.589f, 1.8675f},
    {3307.298f, -3183.449f, 297.589f, 5.7421f}
};

static float const ZombieEatRange = 17.0f;
static float const ZombieChargeSpeed = 36.0f;

class boss_gluth : public CreatureScript
{
public:
    boss_gluth() : CreatureScript("boss_gluth") { }

    CreatureAI* GetAI(Creature* pCreature) const override
    {
        return GetNaxxramasAI<boss_gluthAI>(pCreature);
    }

    struct boss_gluthAI : public BossAI
    {
        explicit boss_gluthAI(Creature* c) : BossAI(c, BOSS_GLUTH)
        {}

        void Reset() override
        {
            BossAI::Reset();
            me->ApplySpellImmune(SPELL_INFECTED_WOUND, IMMUNITY_ID, SPELL_INFECTED_WOUND, true);
            me->SetReactState(REACT_AGGRESSIVE);
            _zombieGuid.Clear();
        }

        bool CanAIAttack(Unit const* who) const override
        {
            return who->GetEntry() != NPC_ZOMBIE_CHOW;
        }

        void MoveInLineOfSight(Unit* who) override
        {
            if (who->GetEntry() != NPC_ZOMBIE_CHOW)
                ScriptedAI::MoveInLineOfSight(who);
        }

        void MovementInform(uint32 type, uint32 pointId) override
        {
            if (type != POINT_MOTION_TYPE || pointId != POINT_ZOMBIE || !_zombieGuid)
                return;

            Creature* zombie = ObjectAccessor::GetCreature(*me, _zombieGuid);
            if (zombie && zombie->IsAlive())
                DoCast(zombie, SPELL_ZOMBIE_CHOW_SEARCH, true);

            events.RescheduleEvent(EVENT_FINISH_MEAL, 1200ms);
        }

        // Runs to the nearest zombie in range and eats it
        bool ChargeZombie()
        {
            // The search adds his large combat reach, the range is meant from center to center
            Creature* zombie = me->FindNearestCreature(NPC_ZOMBIE_CHOW, ZombieEatRange);
            if (!zombie || me->GetExactDist2d(zombie) > ZombieEatRange)
                return false;

            // Once after each Decimate. It is only an emote, he still eats them one by one
            if (events.HasTimeUntilEvent(EVENT_DECIMATE_AFTERMATH))
            {
                Talk(EMOTE_DEVOURS_ALL);
                events.CancelEvent(EVENT_DECIMATE_AFTERMATH);
            }

            Talk(EMOTE_SPOTS_ONE);
            _zombieGuid = zombie->GetGUID();
            me->AttackStop();
            Position const pos = zombie->GetNearPosition(2.0f, zombie->GetRelativeAngle(me));
            me->GetMotionMaster()->MoveCharge(pos.GetPositionX(), pos.GetPositionY(), pos.GetPositionZ(),
                ZombieChargeSpeed, POINT_ZOMBIE);
            // In case he never arrives
            events.RescheduleEvent(EVENT_FINISH_MEAL, 3s);
            return true;
        }

        void JustEngagedWith(Unit* who) override
        {
            BossAI::JustEngagedWith(who);
            me->SetInCombatWithZone();
            events.ScheduleEvent(EVENT_MORTAL_WOUND, RAID_MODE(11300ms, 10900ms));
            events.ScheduleEvent(EVENT_ENRAGE, RAID_MODE(22600ms, 17000ms));
            events.ScheduleEvent(EVENT_DECIMATE, 118s);
            events.ScheduleEvent(EVENT_BERSERK, 6min);
            events.ScheduleEvent(EVENT_SUMMON_ZOMBIE, 16200ms);
            events.ScheduleEvent(EVENT_CAN_EAT_ZOMBIE, 1s);
        }

        void JustSummoned(Creature* summon) override
        {
            if (summon->GetEntry() == NPC_ZOMBIE_CHOW)
            {
                if (Player* player = summon->SelectNearestPlayer(100.0f))
                    summon->AI()->AttackStart(player);

                summon->SetInCombatWithZone();
            }
            summons.Summon(summon);
        }

        void SummonedCreatureDies(Creature* cr, Unit*) override { summons.Despawn(cr); }

        void KilledUnit(Unit* who) override
        {
            if (me->IsAlive() && who->GetEntry() == NPC_ZOMBIE_CHOW)
                me->ModifyHealth(int32(me->GetMaxHealth() * 0.06f));

            if (who->IsPlayer())
                instance->StorePersistentData(PERSISTENT_DATA_IMMORTAL_FAIL, 1);
        }

        Player* SelectPlayerInRoom() const
        {
            for (auto const& itr : me->GetMap()->GetPlayers())
            {
                Player* player = itr.GetSource();
                if (!player || !player->IsAlive())
                    continue;

                if (player->GetPositionZ() > 300.0f || me->GetExactDist(player) > 50.0f)
                    continue;

                return player;
            }
            return nullptr;
        }

        void UpdateAI(uint32 diff) override
        {
            Player* player = SelectPlayerInRoom();

            if (!player)
            {
                // prevents an issue where Gluth remains stuck in combat with a zombie chow
                if (me->IsEngaged())
                    EnterEvadeMode(EVADE_REASON_NO_HOSTILES);

                return;
            }

            events.Update(diff);
            if (_zombieGuid)
            {
                // Nothing else happens until he has finished his meal
                if (events.GetTimeUntilEvent(EVENT_FINISH_MEAL) > 0ms)
                    return;

                events.CancelEvent(EVENT_FINISH_MEAL);
                _zombieGuid.Clear();
            }

            if (!UpdateVictim())
                AttackStart(player);

            if (!me->GetVictim())
                return;

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;

            switch (events.ExecuteEvent())
            {
                case EVENT_BERSERK:
                    me->CastSpell(me, SPELL_BERSERK, true);
                    break;
                case EVENT_ENRAGE:
                    Talk(EMOTE_ENRAGE);
                    me->CastSpell(me, SPELL_ENRAGE, true);
                    events.Repeat(RAID_MODE(21100ms, 17000ms));
                    break;
                case EVENT_MORTAL_WOUND:
                    me->CastSpell(me->GetVictim(), SPELL_MORTAL_WOUND, false);
                    events.Repeat(RAID_MODE(11300ms, 10900ms));
                    break;
                case EVENT_DECIMATE:
                    Talk(EMOTE_DECIMATE);
                    me->CastSpell(me, SPELL_DECIMATE, false);
                    events.Repeat(118s);
                    events.RescheduleEvent(EVENT_SUMMON_ZOMBIE, 16200ms);
                    events.RescheduleEvent(EVENT_DECIMATE_AFTERMATH, 25s);
                    break;
                case EVENT_SUMMON_ZOMBIE:
                    // \1 |0 /2 pos
                    if (Is25ManRaid())
                    {
                        me->SummonCreature(NPC_ZOMBIE_CHOW, zombiePos[1]);
                        me->SummonCreature(NPC_ZOMBIE_CHOW, zombiePos[2]);
                    }
                    else
                        me->SummonCreature(NPC_ZOMBIE_CHOW, zombiePos[0]);
                    events.Repeat(11330ms);
                    break;
                case EVENT_CAN_EAT_ZOMBIE:
                    // Decimate stuns him
                    if (!me->HasUnitState(UNIT_STATE_STUNNED) && ChargeZombie())
                    {
                        events.Repeat(4800ms, 8600ms);
                        return; // leave it to skip DoMeleeAttackIfReady
                    }

                    events.Repeat(1s);
                    break;
            }
            DoMeleeAttackIfReady();
        }

    private:
        ObjectGuid _zombieGuid;
    };
};

// Players keep 10% of their health in 10-man and 5% in 25-man, zombies 5% in both
static int32 GetDecimateHealth(Unit const* target)
{
    return target->CountPctFromMaxHealth(target->IsPlayer() && !target->GetMap()->Is25ManRaid() ? 10 : 5);
}

class spell_gluth_decimate : public SpellScript
{
    PrepareSpellScript(spell_gluth_decimate);

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DECIMATE_DAMAGE });
    }

    void HandleScriptEffect(SpellEffIndex /*effIndex*/)
    {
        if (Unit* unitTarget = GetHitUnit())
        {
            int32 damage = int32(unitTarget->GetHealth()) - GetDecimateHealth(unitTarget);
            if (damage <= 0)
                return;

            if (Creature* cTarget = unitTarget->ToCreature())
            {
                cTarget->SetWalk(true);
                cTarget->GetMotionMaster()->MoveFollow(GetCaster(), 0.0f, 0.0f, MOTION_SLOT_CONTROLLED);
                cTarget->SetReactState(REACT_PASSIVE);
                cTarget->AttackStop();
                Unit::DealDamage(GetCaster(), cTarget, damage);
                return;
            }

            GetCaster()->CastSpell(unitTarget, SPELL_DECIMATE_DAMAGE, true);
        }
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_gluth_decimate::HandleScriptEffect, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// 28375 - Decimate
class spell_gluth_decimate_damage : public SpellScript
{
    PrepareSpellScript(spell_gluth_decimate_damage)

    void HandleDamage(SpellEffIndex /*effIndex*/)
    {
        Unit* target = GetHitUnit();
        if (!target)
            return;

        int32 targetHealth = int32(target->GetHealth());

        // Damage needed to leave the target at exactly that health
        int32 damage = targetHealth - GetDecimateHealth(target);

        if (damage <= 0)
            damage = 0;

        SetHitDamage(damage);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_gluth_decimate_damage::HandleDamage, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

void AddSC_boss_gluth()
{
    new boss_gluth();
    RegisterSpellScript(spell_gluth_decimate);
    RegisterSpellScript(spell_gluth_decimate_damage);
}
