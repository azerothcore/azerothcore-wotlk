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
#include "GameObject.h"
#include "MoveSplineInit.h"
#include "Player.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "SpellInfo.h"
#include "SpellScript.h"
#include "SpellScriptLoader.h"
#include "naxxramas.h"

enum Says
{
    // Stalagg
    SAY_STAL_AGGRO                      = 0,
    SAY_STAL_SLAY                       = 1,
    SAY_STAL_DEATH                      = 2,
    EMOTE_STAL_DEATH                    = 3,
    EMOTE_STAL_REVIVE                   = 4,

    // Feugen
    SAY_FEUG_AGGRO                      = 0,
    SAY_FEUG_SLAY                       = 1,
    SAY_FEUG_DEATH                      = 2,
    EMOTE_FEUG_DEATH                    = 3,
    EMOTE_FEUG_REVIVE                   = 4,

    // Thaddius
    SAY_GREET                           = 0,
    SAY_AGGRO                           = 1,
    SAY_SLAY                            = 2,
    SAY_ELECT                           = 3,
    SAY_DEATH                           = 4,
    EMOTE_POLARITY_SHIFTED              = 6,

    // Tesla Coil
    EMOTE_TESLA_LINK_BREAKS             = 0,
    EMOTE_TESLA_OVERLOAD                = 1
};

enum Spells
{
    SPELL_MAGNETIC_PULL                 = 54517,
    SPELL_MAGNETIC_PULL_JUMP            = 54485,
    SPELL_TESLA_SHOCK                   = 28099,
    SPELL_SHOCK_VISUAL                  = 28159,

    // Stalagg
    SPELL_POWER_SURGE                   = 54529,
    SPELL_STALAGG_CHAIN                 = 28096,

    // Feugen
    SPELL_STATIC_FIELD                  = 28135,
    SPELL_FEUGEN_CHAIN                  = 28111,

    // Thaddius
    SPELL_POLARITY_SHIFT                = 28089,
    SPELL_BALL_LIGHTNING                = 28299,
    SPELL_CHAIN_LIGHTNING               = 28167,
    SPELL_BERSERK                       = 27680,
    SPELL_THADDIUS_VISUAL_LIGHTNING     = 28136,
    SPELL_THADDIUS_SPAWN_STUN           = 28160,

    SPELL_POSITIVE_CHARGE               = 28062,
    SPELL_POSITIVE_CHARGE_STACK         = 29659,
    SPELL_NEGATIVE_CHARGE               = 28085,
    SPELL_NEGATIVE_CHARGE_STACK         = 29660,
    SPELL_POSITIVE_POLARITY             = 28059,
    SPELL_NEGATIVE_POLARITY             = 28084
};

enum Events
{
    EVENT_MINION_POWER_SURGE            = 1,
    EVENT_MINION_MAGNETIC_PULL          = 2,
    EVENT_MINION_CHECK_DISTANCE         = 3,
    EVENT_MINION_STATIC_FIELD           = 4,

    EVENT_THADDIUS_INIT                 = 5,
    EVENT_THADDIUS_ENTER_COMBAT         = 6,
    EVENT_THADDIUS_CHAIN_LIGHTNING      = 7,
    EVENT_THADDIUS_POLARITY_SHIFT       = 8,
    EVENT_ALLOW_BALL_LIGHTNING          = 9,
    EVENT_THADDIUS_DESPAWN_COILS        = 10,
    EVENT_THADDIUS_FACE_VICTIM          = 11
};

enum Misc
{
    ACTION_STALAGG_DIED                 = 1,
    ACTION_FEUGEN_DIED                  = 2,
    ACTION_RESTORE                      = 3,
    GO_TESLA_COIL_LEFT                  = 181478,
    GO_TESLA_COIL_RIGHT                 = 181477,
    NPC_TESLA_COIL                      = 16218
};

class boss_thaddius : public CreatureScript
{
public:
    boss_thaddius() : CreatureScript("boss_thaddius") { }

    CreatureAI* GetAI(Creature* pCreature) const override
    {
        return GetNaxxramasAI<boss_thaddiusAI>(pCreature);
    }

    struct boss_thaddiusAI : public BossAI
    {
        explicit boss_thaddiusAI(Creature* c) : BossAI(c, BOSS_THADDIUS), ballLightningEnabled(false)
        {}

        uint32 summonTimer{};
        uint32 reviveTimer{};
        uint32 resetTimer{};
        bool ballLightningEnabled;

        bool IsAnyPlayerInMeleeRange() const
        {
            for (auto const* ref : me->GetThreatMgr().GetUnsortedThreatList())
                if (Unit* target = ref->GetVictim())
                    if (target->IsPlayer() && me->IsWithinMeleeRange(target))
                        return true;
            return false;
        }

        void DoAction(int32 param) override
        {
            if (param == ACTION_STALAGG_DIED || param == ACTION_FEUGEN_DIED)
            {
                if (summonTimer)
                {
                    // the overload is timed from Stalagg's fall, also when he fell first
                    reviveTimer = param == ACTION_STALAGG_DIED ? 1 : summonTimer;
                    summonTimer = 0;
                    return;
                }
                summonTimer = 1;
            }
        }

        void Reset() override
        {
            BossAI::Reset();
            events.Reset();
            summons.DespawnAll();
            me->SetUnitFlag(UNIT_FLAG_NOT_SELECTABLE);
            me->SetImmuneToPC(false);
            me->SetReactState(REACT_AGGRESSIVE);
            me->SetControlled(true, UNIT_STATE_ROOT);
            summonTimer = 0;
            reviveTimer = 0;
            resetTimer = 1;
            me->SetPosition(me->GetHomePosition());
            ballLightningEnabled = false;

            me->SummonCreature(NPC_STALAGG, 3450.45f, -2931.42f, 312.091f, 5.49779f);
            me->SummonCreature(NPC_FEUGEN, 3508.14f, -2988.65f, 312.092f, 2.37365f);
            if (Creature* cr = me->SummonCreature(NPC_TESLA_COIL, 3527.34f, -2951.56f, 318.75f, 0.0f))
            {
                cr->RemoveAllAuras();
                cr->InterruptNonMeleeSpells(true);
                cr->CastSpell(cr, SPELL_FEUGEN_CHAIN, false);
                cr->SetDisableGravity(true);
                cr->SetImmuneToPC(false);
                cr->SetControlled(true, UNIT_STATE_ROOT);
            }
            if (Creature* cr = me->SummonCreature(NPC_TESLA_COIL, 3487.04f, -2911.68f, 318.75f, 0.0f))
            {
                cr->RemoveAllAuras();
                cr->InterruptNonMeleeSpells(true);
                cr->CastSpell(cr, SPELL_STALAGG_CHAIN, false);
                cr->SetDisableGravity(true);
                cr->SetImmuneToPC(false);
                cr->SetControlled(true, UNIT_STATE_ROOT);
            }

            if (GameObject* go = me->FindNearestGameObject(GO_TESLA_COIL_LEFT, 100.0f))
                go->SetGoState(GO_STATE_ACTIVE);

            if (GameObject* go = me->FindNearestGameObject(GO_TESLA_COIL_RIGHT, 100.0f))
                go->SetGoState(GO_STATE_ACTIVE);

            instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_POSITIVE_POLARITY);
            instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_POSITIVE_CHARGE_STACK);
            instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_NEGATIVE_POLARITY);
            instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_NEGATIVE_CHARGE_STACK);
        }

        void KilledUnit(Unit* who) override
        {
            if (!who->IsPlayer())
                return;

            Talk(SAY_SLAY);
            instance->StorePersistentData(PERSISTENT_DATA_IMMORTAL_FAIL, 1);
        }

        void JustDied(Unit*  killer) override
        {
            BossAI::JustDied(killer);
            Talk(SAY_DEATH);
            instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_POSITIVE_POLARITY);
            instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_POSITIVE_CHARGE_STACK);
            instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_NEGATIVE_POLARITY);
            instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_NEGATIVE_CHARGE_STACK);
        }

        void JustSummoned(Creature* cr) override
        {
            summons.Summon(cr);
        }

        void JustEngagedWith(Unit* who) override
        {
            BossAI::JustEngagedWith(who);
            me->SetInCombatWithZone();
            summons.DoZoneInCombat(NPC_FEUGEN);
            summons.DoZoneInCombat(NPC_STALAGG);
        }

        void UpdateAI(uint32 diff) override
        {
            if (resetTimer)
            {
                resetTimer += diff;
                if (resetTimer > 1000)
                {
                    resetTimer = 0;
                    DoCastSelf(SPELL_THADDIUS_SPAWN_STUN, true);
                }
                return;
            }
            if (reviveTimer)
            {
                reviveTimer += diff;
                if (reviveTimer >= RAID_MODE<uint32>(11500, 11100))
                {
                    summons.DoForAllSummons([](WorldObject* summon)
                    {
                        if (summon->GetEntry() == NPC_TESLA_COIL)
                            summon->ToCreature()->AI()->Talk(EMOTE_TESLA_OVERLOAD);
                        else // Stalagg and Feugen only feign death; the overload finishes them off
                            summon->ToCreature()->KillSelf();
                    });

                    reviveTimer = 0;
                    events.ScheduleEvent(EVENT_THADDIUS_INIT, 2200ms, 3500ms);
                }
                return;
            }

            if (!UpdateVictim())
                return;

            events.Update(diff);

            if (summonTimer) // Revive
            {
                summonTimer += diff;
                if (summonTimer >= 5000)
                {
                    summons.DoAction(ACTION_RESTORE);
                    summonTimer = 0;
                }
            }

            switch (events.ExecuteEvent())
            {
                case EVENT_THADDIUS_INIT:
                    summons.DoForAllSummons([this](WorldObject* summon)
                    {
                        if (summon->GetEntry() == NPC_TESLA_COIL)
                            summon->ToCreature()->CastSpell(me, SPELL_SHOCK_VISUAL, true);
                    });

                    me->RemoveAllAuras();
                    // stays unselectable until he engages, and immune to players once the stun is gone; passive and
                    // keeping combat so the threat entries this takes offline don't make him evade meanwhile
                    me->SetReactState(REACT_PASSIVE);
                    me->SetImmuneToPC(true, true);
                    DoCastSelf(SPELL_THADDIUS_VISUAL_LIGHTNING, true);
                    events.ScheduleEvent(EVENT_THADDIUS_ENTER_COMBAT, 1600ms);
                    break;
                case EVENT_THADDIUS_ENTER_COMBAT:
                    Talk(SAY_AGGRO);
                    me->SetReactState(REACT_AGGRESSIVE);
                    me->SetControlled(false, UNIT_STATE_STUNNED);
                    me->RemoveUnitFlag(UNIT_FLAG_NOT_SELECTABLE);
                    me->SetImmuneToPC(false);
                    me->SetControlled(false, UNIT_STATE_ROOT);

                    if (GameObject* go = me->FindNearestGameObject(GO_TESLA_COIL_LEFT, 100.0f))
                        go->SetGoState(GO_STATE_READY);

                    if (GameObject* go = me->FindNearestGameObject(GO_TESLA_COIL_RIGHT, 100.0f))
                        go->SetGoState(GO_STATE_READY);

                    events.ScheduleEvent(EVENT_THADDIUS_DESPAWN_COILS, 5200ms);
                    events.ScheduleEvent(EVENT_THADDIUS_CHAIN_LIGHTNING, 3600ms, 8500ms);
                    events.ScheduleEvent(EVENT_THADDIUS_POLARITY_SHIFT, 10900ms);
                    events.ScheduleEvent(EVENT_ALLOW_BALL_LIGHTNING, 5s);
                    ScheduleEnrageTimer(SPELL_BERSERK, 6min);
                    return;
                case EVENT_THADDIUS_DESPAWN_COILS:
                    summons.DespawnEntry(NPC_TESLA_COIL);
                    break;
                case EVENT_THADDIUS_CHAIN_LIGHTNING:
                    if (me->HasUnitState(UNIT_STATE_CASTING))
                    {
                        events.Repeat(1s);
                        ballLightningEnabled = false;
                        return;
                    }

                    if (Unit* target = SelectTarget(SelectTargetMethod::Random))
                    {
                        if (DoCast(target, SPELL_CHAIN_LIGHTNING) == SPELL_CAST_OK)
                        {
                            // the core doesn't show clients a turn for instant casts, so target the unit he hits
                            me->SetTarget(target->GetGUID());
                            events.RescheduleEvent(EVENT_THADDIUS_FACE_VICTIM, RAID_MODE(1600ms, 1200ms));
                        }
                    }

                    events.ScheduleEvent(EVENT_ALLOW_BALL_LIGHTNING, 1s);
                    events.Repeat(3600ms, 10900ms);
                    break;
                case EVENT_THADDIUS_FACE_VICTIM:
                    if (Unit* victim = me->GetVictim())
                        me->SetTarget(victim->GetGUID());
                    break;
                case EVENT_THADDIUS_POLARITY_SHIFT:
                    if (me->HasUnitState(UNIT_STATE_CASTING))
                    {
                        events.Repeat(1s);
                        ballLightningEnabled = false;
                        return;
                    }

                    DoCastAOE(SPELL_POLARITY_SHIFT);
                    events.ScheduleEvent(EVENT_ALLOW_BALL_LIGHTNING, 3s);
                    events.Repeat(29s, 33s);
                    break;
                case EVENT_ALLOW_BALL_LIGHTNING:
                    ballLightningEnabled = true;
                    break;
            }

            if (IsAnyPlayerInMeleeRange())
                DoMeleeAttackIfReady();
            else if (ballLightningEnabled && !IsAnyPlayerInMeleeRange() && !me->HasUnitState(UNIT_STATE_CASTING))
                if (Unit* target = SelectTarget(SelectTargetMethod::MaxThreat))
                    me->CastSpell(target, SPELL_BALL_LIGHTNING, false);
        }
    };
};

class boss_thaddius_summon : public CreatureScript
{
public:
    boss_thaddius_summon() : CreatureScript("boss_thaddius_summon") { }

    CreatureAI* GetAI(Creature* pCreature) const override
    {
        return GetNaxxramasAI<boss_thaddius_summonAI>(pCreature);
    }

    struct boss_thaddius_summonAI : public ScriptedAI
    {
        explicit boss_thaddius_summonAI(Creature* c) : ScriptedAI(c)
        {
            overload = false;
            instance = c->GetInstanceScript();
            SetBoundary(instance->GetBossBoundary(BOSS_THADDIUS));
        }

        InstanceScript* instance;
        EventMap events;
        uint32 visualTimer{};
        bool overload;
        bool isFeignDeath{};
        ObjectGuid myCoil;

        void Reset() override
        {
            visualTimer = 1;
            overload = false;
            isFeignDeath = false;
            events.Reset();
            if (Creature* cr = me->FindNearestCreature(NPC_TESLA_COIL, 150.0f))
            {
                cr->CastSpell(cr, me->GetEntry() == NPC_STALAGG ? SPELL_STALAGG_CHAIN : SPELL_FEUGEN_CHAIN, false);
                cr->SetImmuneToPC(false);
                myCoil = cr->GetGUID();
            }
        }

        void EnterEvadeMode(EvadeReason why) override
        {
            if (why == EVADE_REASON_BOUNDARY)
                if (Creature* thaddius = instance->GetCreature(DATA_THADDIUS_BOSS))
                    thaddius->AI()->EnterEvadeMode(EVADE_REASON_BOUNDARY);

            ScriptedAI::EnterEvadeMode(why);
        }

        void JustEngagedWith(Unit* pWho) override
        {
            me->SetInCombatWithZone();
            if (Creature* cr = me->FindNearestCreature(NPC_TESLA_COIL, 150.f, true))
            {
                myCoil = cr->GetGUID();
            }
            if (me->GetEntry() == NPC_STALAGG)
            {
                events.ScheduleEvent(EVENT_MINION_POWER_SURGE, 10s, 11500ms);
                Talk(SAY_STAL_AGGRO);
            }
            else
            {
                events.ScheduleEvent(EVENT_MINION_STATIC_FIELD, 5s, 6500ms);
                Talk(SAY_FEUG_AGGRO);
            }
            events.ScheduleEvent(EVENT_MINION_CHECK_DISTANCE, 5s);

            if (me->GetEntry() == NPC_STALAGG) // This event needs synchronisation, called for stalagg only
            {
                events.ScheduleEvent(EVENT_MINION_MAGNETIC_PULL, RAID_MODE(21000ms, 20700ms));
            }

            if (Creature* cr = me->GetInstanceScript()->GetCreature(DATA_THADDIUS_BOSS))
            {
                cr->AI()->AttackStart(pWho);
                cr->AddThreat(pWho, 10.0f);
            }
        }

        // The new tank gets the old tank's threat on top of their own, unmodified and never redirected
        static void MoveThreat(Creature* add, Unit* oldTank, Unit* newTank)
        {
            float const threat = add->GetThreatMgr().GetThreat(oldTank);
            add->GetThreatMgr().ModifyThreatByPercent(oldTank, -100);
            add->GetThreatMgr().AddThreat(newTank, threat, nullptr, true, true);
        }

        void DoAction(int32 param) override
        {
            if (param == ACTION_RESTORE)
            {
                if (isFeignDeath)
                {
                    isFeignDeath = false;
                    me->SetFullHealth();
                    me->SetStandState(UNIT_STAND_STATE_STAND);
                    me->SetReactState(REACT_AGGRESSIVE);
                    me->RemoveUnitFlag(UNIT_FLAG_NOT_SELECTABLE);
                    me->SetControlled(false, UNIT_STATE_ROOT);
                    Talk(me->GetEntry() == NPC_STALAGG ? EMOTE_STAL_REVIVE : EMOTE_FEUG_REVIVE);
                    me->SetInCombatWithZone();
                }
                else
                {
                    me->SetHealth(me->GetMaxHealth());
                    me->GetThreatMgr().ResetAllThreat();
                }
            }
        }

        // Fatal damage puts the minion in feign death instead of killing it, so a later
        // ACTION_RESTORE can revive it without respawning (which would wipe AI state).
        void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType, SpellSchoolMask) override
        {
            if (damage < me->GetHealth())
                return;

            if (isFeignDeath) // don't take damage while feigning death
            {
                damage = 0;
                return;
            }

            isFeignDeath = true;
            damage = me->GetHealth() - 1;

            Talk(me->GetEntry() == NPC_STALAGG ? SAY_STAL_DEATH : SAY_FEUG_DEATH);
            Talk(me->GetEntry() == NPC_STALAGG ? EMOTE_STAL_DEATH : EMOTE_FEUG_DEATH);

            ReportDeath();

            me->SetUnitFlag(UNIT_FLAG_NOT_SELECTABLE);
            me->RemoveAllAuras();
            me->SetReactState(REACT_PASSIVE);
            me->AttackStop();
            overload = false;
            me->SetControlled(true, UNIT_STATE_ROOT);
            me->SetStandState(UNIT_STAND_STATE_DEAD);
        }

        void JustDied(Unit* /*killer*/) override
        {
            // covers deaths that bypass DamageTaken (e.g. .die command via Unit::Kill);
            // the overload KillSelf() arrives with isFeignDeath still set, so it can't double-fire
            if (!isFeignDeath)
                ReportDeath();
        }

        void ReportDeath()
        {
            if (Creature* thaddius = instance->GetCreature(DATA_THADDIUS_BOSS))
                thaddius->AI()->DoAction(me->GetEntry() == NPC_STALAGG ? ACTION_STALAGG_DIED : ACTION_FEUGEN_DIED);
        }

        void KilledUnit(Unit* who) override
        {
            if (!who->IsPlayer())
                return;

            if (!urand(0, 2))
                Talk(me->GetEntry() == NPC_STALAGG ? SAY_STAL_SLAY : SAY_FEUG_SLAY);

            me->GetInstanceScript()->StorePersistentData(PERSISTENT_DATA_IMMORTAL_FAIL, 1);
        }

        void UpdateAI(uint32 diff) override
        {
            if (isFeignDeath)
                return;

            if (visualTimer)
            {
                visualTimer += diff;
                if (visualTimer >= 3000)
                {
                    visualTimer = 0;
                    if (Creature* cr = me->FindNearestCreature(NPC_TESLA_COIL, 150.0f))
                    {
                        cr->CastSpell(cr, me->GetEntry() == NPC_STALAGG ? SPELL_STALAGG_CHAIN : SPELL_FEUGEN_CHAIN, false);
                    }
                }
            }

            if (!UpdateVictim())
                return;

            events.Update(diff);
            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;

            switch (events.ExecuteEvent())
            {
                case EVENT_MINION_POWER_SURGE:
                    me->CastSpell(me, SPELL_POWER_SURGE, false);
                    events.Repeat(25500ms, 30800ms);
                    break;
                case EVENT_MINION_STATIC_FIELD:
                    me->CastSpell(me, SPELL_STATIC_FIELD, false);
                    events.Repeat(RAID_MODE(6500ms, 6100ms));
                    break;
                case EVENT_MINION_MAGNETIC_PULL:
                    events.Repeat(RAID_MODE(21000ms, 20600ms));
                    if (Creature* feugen = instance->GetCreature(DATA_FEUGEN_BOSS))
                    {
                        Unit* tankFeugen = feugen->GetVictim();
                        Unit* tankStalagg = me->GetVictim();
                        if (!feugen->IsAlive() || !tankFeugen || !tankStalagg)
                            break;

                        feugen->CastSpell(feugen, SPELL_MAGNETIC_PULL, true);

                        // one player tanking both can only go to one of them
                        if (tankFeugen == tankStalagg)
                        {
                            tankFeugen->CastSpell(feugen, SPELL_MAGNETIC_PULL_JUMP, true);
                            break;
                        }

                        MoveThreat(feugen, tankFeugen, tankStalagg);
                        MoveThreat(me, tankStalagg, tankFeugen);
                        // cast by the tanks, so their own immunities can't stop it
                        tankStalagg->CastSpell(feugen, SPELL_MAGNETIC_PULL_JUMP, true);
                        tankFeugen->CastSpell(me, SPELL_MAGNETIC_PULL_JUMP, true);
                    }
                    break;
                case EVENT_MINION_CHECK_DISTANCE:
                    if (Creature* cr = ObjectAccessor::GetCreature(*me, myCoil))
                    {
                        if (!me->GetHomePosition().IsInDist(me, 28) && me->IsInCombat())
                        {
                            if (!overload)
                            {
                                overload = true;
                                cr->AI()->Talk(EMOTE_TESLA_LINK_BREAKS);
                                me->RemoveAurasDueToSpell(me->GetEntry() == NPC_STALAGG ? SPELL_STALAGG_CHAIN : SPELL_FEUGEN_CHAIN);
                                cr->InterruptNonMeleeSpells(true);
                            }
                            if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 1000.f, true))
                            {
                                cr->CastStop(SPELL_TESLA_SHOCK);
                                cr->CastSpell(target, SPELL_TESLA_SHOCK, true);
                            }
                            events.Repeat(1500ms);
                            break;
                        }
                        else
                        {
                            overload = false;
                            cr->CastSpell(cr, me->GetEntry() == NPC_STALAGG ? SPELL_STALAGG_CHAIN : SPELL_FEUGEN_CHAIN, false);
                        }
                    }
                    events.Repeat(5s);
                    break;
            }
            DoMeleeAttackIfReady();
        }
    };
};

// 54485 - Magnetic Pull Alt
class spell_thaddius_magnetic_pull_jump : public SpellScript
{
    PrepareSpellScript(spell_thaddius_magnetic_pull_jump);

    void HandleJump(SpellEffIndex effIndex)
    {
        Player* player = GetCaster()->ToPlayer();
        Unit* add = GetHitUnit();
        if (!player || !add)
            return;

        PreventHitDefaultEffect(effIndex);

        // Sniffed speed and height. The normal jump is limited to 28 yards per second, a smooth spline is not
        Movement::MoveSplineInit init(player);
        init.MoveTo(add->GetPositionX(), add->GetPositionY(), add->GetPositionZ());
        init.SetParabolic(2.5f, 0.0f);
        init.SetSmooth();
        init.SetVelocity(50.0f);
        init.Launch();
        sScriptMgr->AnticheatSetUnderACKmount(player);
    }

    void Register() override
    {
        OnEffectLaunchTarget += SpellEffectFn(spell_thaddius_magnetic_pull_jump::HandleJump, EFFECT_0, SPELL_EFFECT_JUMP);
    }
};

class spell_thaddius_pos_neg_charge : public SpellScript
{
    PrepareSpellScript(spell_thaddius_pos_neg_charge);

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_POSITIVE_CHARGE, SPELL_POSITIVE_CHARGE_STACK });
    }

    void HandleTargets(std::list<WorldObject*>& targets)
    {
        uint8 count = 0;
        for (auto& ihit : targets)
        {
            if (ihit->GetGUID() != GetCaster()->GetGUID())
            {
                if (Player* target = ihit->ToPlayer())
                {
                    if (target->HasAura(GetTriggeringSpell()->Id))
                    {
                        ++count;
                    }
                }
            }
        }

        if (count)
        {
            uint32 spellId = GetSpellInfo()->Id == SPELL_POSITIVE_CHARGE ? SPELL_POSITIVE_CHARGE_STACK : SPELL_NEGATIVE_CHARGE_STACK;
            GetCaster()->SetAuraStack(spellId, GetCaster(), count);
        }
    }

    void HandleDamage(SpellEffIndex /*effIndex*/)
    {
        if (!GetTriggeringSpell())
            return;

        Unit* target = GetHitUnit();
        if (!target)
            return;

        if (target->HasAura(GetTriggeringSpell()->Id) || !target->IsPlayer())
        {
            SetHitDamage(0);
        }
        else if (InstanceScript* instance = target->GetInstanceScript())
        {
            instance->SetData(DATA_CHARGES_CROSSED, 0);
        }
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_thaddius_pos_neg_charge::HandleDamage, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_thaddius_pos_neg_charge::HandleTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ALLY);
    }
};

class spell_thaddius_polarity_shift : public SpellScript
{
    PrepareSpellScript(spell_thaddius_polarity_shift);

    bool Validate(SpellInfo const* /*spell*/) override
    {
        return ValidateSpellInfo({ SPELL_POSITIVE_POLARITY, SPELL_NEGATIVE_POLARITY });
    }

    void HandleDummy(SpellEffIndex /* effIndex */)
    {
        Unit* caster = GetCaster();
        if (Unit* target = GetHitUnit())
        {
            target->RemoveAurasDueToSpell(SPELL_POSITIVE_CHARGE_STACK);
            target->RemoveAurasDueToSpell(SPELL_NEGATIVE_CHARGE_STACK);
            target->CastSpell(target, roll_chance_i(50) ? SPELL_POSITIVE_POLARITY : SPELL_NEGATIVE_POLARITY, true, nullptr, nullptr, caster->GetGUID());
        }
    }

    void HandleAfterCast()
    {
        if (GetCaster())
        {
            if (Creature* caster = GetCaster()->ToCreature())
            {
                if (caster->GetEntry() == NPC_THADDIUS)
                {
                    caster->AI()->Talk(SAY_ELECT);
                    caster->AI()->Talk(EMOTE_POLARITY_SHIFTED);
                }
            }
        }
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_thaddius_polarity_shift::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
        AfterCast += SpellCastFn(spell_thaddius_polarity_shift::HandleAfterCast);
    }
};

class npc_tesla : public CreatureScript
{
public:
    npc_tesla() : CreatureScript("npc_tesla") { }

    CreatureAI* GetAI(Creature* creature) const override
    {
        return GetNaxxramasAI<npc_teslaAI>(creature);
    }

    struct npc_teslaAI : public ScriptedAI
    {
    public:
        npc_teslaAI(Creature* creature) : ScriptedAI(creature) { }
        void EnterEvadeMode(EvadeReason /*why*/) override { } // never stop casting due to evade
        void UpdateAI(uint32 /*diff*/) override { } // never do anything unless told
        void JustEngagedWith(Unit* /*who*/) override { }
        void DamageTaken(Unit* /*who*/, uint32& damage, DamageEffectType, SpellSchoolMask) override { damage = 0; } // no, you can't kill it
    };
};

class at_thaddius_entrance : public OnlyOnceAreaTriggerScript
{
public:
    at_thaddius_entrance() : OnlyOnceAreaTriggerScript("at_thaddius_entrance") { }

    bool _OnTrigger(Player* player, AreaTrigger const* /*trigger*/) override
    {
        if (InstanceScript* instance = player->GetInstanceScript())
            if (instance->GetBossState(BOSS_THADDIUS) != DONE)
                if (Creature* thaddius = instance->GetCreature(DATA_THADDIUS_BOSS))
                    thaddius->AI()->Talk(SAY_GREET);
        return false;
    }
};

void AddSC_boss_thaddius()
{
    new boss_thaddius();
    new boss_thaddius_summon();
    new npc_tesla();
    RegisterSpellScript(spell_thaddius_magnetic_pull_jump);
    RegisterSpellScript(spell_thaddius_pos_neg_charge);
    RegisterSpellScript(spell_thaddius_polarity_shift);
    new at_thaddius_entrance();
}
