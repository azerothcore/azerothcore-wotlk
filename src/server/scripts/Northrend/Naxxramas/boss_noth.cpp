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
#include "naxxramas.h"
#include <initializer_list>

enum Says
{
    SAY_AGGRO                               = 0,
    SAY_SUMMON                              = 1,
    SAY_SLAY                                = 2,
    SAY_DEATH                               = 3,
    EMOTE_SUMMON                            = 4,
    EMOTE_SUMMON_WAVE                       = 5,
    EMOTE_TELEPORT_BALCONY                  = 6,
    EMOTE_TELEPORT_BACK                     = 7,
    EMOTE_BLINK                             = 8
};

enum Spells
{
    SPELL_CURSE_OF_THE_PLAGUEBRINGER        = 29213,
    SPELL_CRIPPLE                           = 29212,
    SPELL_TELEPORT                          = 29216,
    SPELL_TELEPORT_BACK                     = 29231,
    SPELL_BERSERK                           = 68378,
    SPELL_BLINK_FRONT                       = 29208,
    SPELL_BLINK_BACK                        = 29209,
    SPELL_BLINK_RIGHT                       = 29210,
    SPELL_BLINK_LEFT                        = 29211,

    // Each summon spell has its own fixed spot (spell_target_position)
    SPELL_SUMMON_WARRIOR_1                  = 29247,
    SPELL_SUMMON_WARRIOR_2                  = 29248,
    SPELL_SUMMON_WARRIOR_3                  = 29249,
    SPELL_SUMMON_CHAMPION_1                 = 29224,
    SPELL_SUMMON_CHAMPION_2                 = 29225,
    SPELL_SUMMON_CHAMPION_3                 = 29217,
    SPELL_SUMMON_CHAMPION_4                 = 29262,
    SPELL_SUMMON_CHAMPION_5                 = 29227,
    SPELL_SUMMON_CHAMPION_6                 = 29238,
    SPELL_SUMMON_CHAMPION_7                 = 29255,
    SPELL_SUMMON_CHAMPION_8                 = 29257,
    SPELL_SUMMON_GUARDIAN_1                 = 29226,
    SPELL_SUMMON_GUARDIAN_2                 = 29239,
    SPELL_SUMMON_GUARDIAN_3                 = 29256,
    SPELL_SUMMON_GUARDIAN_4                 = 29268
};

enum Events
{
    EVENT_CURSE                             = 1,
    EVENT_CRIPPLE                           = 2,
    EVENT_SUMMON_PLAGUED_WARRIOR_ANNOUNCE   = 3,
    EVENT_BALCONY_PHASE                     = 4,
    EVENT_MOVE_TO_BALCONY                   = 5,
    EVENT_MOVE_TO_GROUND                    = 6,
    EVENT_SUMMON_PLAGUED_WARRIOR_REAL       = 7,
    EVENT_BALCONY_SUMMON_ANNOUNCE           = 8,
    EVENT_BALCONY_SUMMON_REAL               = 9
};

const Position nothPosition = {2685.06f, -3502.37f, 261.315f, 4.7f};

class boss_noth : public CreatureScript
{
public:
    boss_noth() : CreatureScript("boss_noth") { }

    CreatureAI* GetAI(Creature* pCreature) const override
    {
        return GetNaxxramasAI<boss_nothAI>(pCreature);
    }

    struct boss_nothAI : public BossAI
    {
        explicit boss_nothAI(Creature* c) : BossAI(c, BOSS_NOTH)
        {}

        uint8 timesInBalcony;

        void StartGroundPhase()
        {
            me->SetReactState(REACT_AGGRESSIVE);
            me->RemoveUnitFlag(UNIT_FLAG_NOT_SELECTABLE | UNIT_FLAG_DISABLE_MOVE);
            me->SetControlled(false, UNIT_STATE_ROOT);
            events.Reset();
            events.ScheduleEvent(EVENT_BALCONY_PHASE, 90500ms);
            events.ScheduleEvent(EVENT_CURSE, 10s, 15s);
            events.ScheduleEvent(EVENT_CRIPPLE, 30s, 34s);
            events.ScheduleEvent(EVENT_SUMMON_PLAGUED_WARRIOR_ANNOUNCE, 6s, 11s);
        }

        void StartBalconyPhase()
        {
            me->SetReactState(REACT_PASSIVE);
            me->AttackStop();
            me->SetUnitFlag(UNIT_FLAG_NOT_SELECTABLE | UNIT_FLAG_DISABLE_MOVE);
            me->SetControlled(true, UNIT_STATE_ROOT);
            events.Reset();
            events.ScheduleEvent(EVENT_MOVE_TO_BALCONY, RAID_MODE(3400ms, 2500ms));
            // Two waves per balcony
            events.ScheduleEvent(EVENT_BALCONY_SUMMON_ANNOUNCE, RAID_MODE(6700ms, 5000ms));
            events.ScheduleEvent(EVENT_BALCONY_SUMMON_ANNOUNCE, RAID_MODE(37200ms, 35500ms));
            events.ScheduleEvent(EVENT_MOVE_TO_GROUND, RAID_MODE(72800ms, 70400ms));
        }

        void SummonHelper(std::initializer_list<uint32> spells)
        {
            for (uint32 spell : spells)
                DoCastSelf(spell, true);
        }

        void SummonBalconyWave()
        {
            switch (timesInBalcony)
            {
                case 0:
                    SummonHelper({ SPELL_SUMMON_CHAMPION_1, SPELL_SUMMON_CHAMPION_2 });
                    if (Is25ManRaid())
                        SummonHelper({ SPELL_SUMMON_CHAMPION_3, SPELL_SUMMON_CHAMPION_4 });

                    break;
                // Guardians replace half of the Champions from the second balcony on
                case 1:
                    SummonHelper({ SPELL_SUMMON_CHAMPION_5, SPELL_SUMMON_GUARDIAN_1 });
                    if (Is25ManRaid())
                        SummonHelper({ SPELL_SUMMON_CHAMPION_6, SPELL_SUMMON_GUARDIAN_2 });

                    break;
                default:
                    SummonHelper({ SPELL_SUMMON_CHAMPION_7, SPELL_SUMMON_GUARDIAN_3 });
                    if (Is25ManRaid())
                        SummonHelper({ SPELL_SUMMON_CHAMPION_8, SPELL_SUMMON_GUARDIAN_4 });

                    break;
            }
        }

        bool IsInRoom()
        {
            if (me->GetExactDist(2684.8f, -3502.5f, 261.3f) > 80.0f)
            {
                EnterEvadeMode(EVADE_REASON_OTHER);
                return false;
            }
            return true;
        }

        void Reset() override
        {
            BossAI::Reset();
            me->SetControlled(false, UNIT_STATE_ROOT);
            me->SetReactState(REACT_AGGRESSIVE);
            timesInBalcony = 0;
        }

        void EnterEvadeMode(EvadeReason why) override
        {
            me->RemoveUnitFlag(UNIT_FLAG_NOT_SELECTABLE | UNIT_FLAG_DISABLE_MOVE);
            me->SetControlled(false, UNIT_STATE_ROOT);
            // On the balcony he has to come down first, then he runs home
            if (me->GetPositionZ() > 270.27f)
                DoCastSelf(SPELL_TELEPORT_BACK, true);

            BossAI::EnterEvadeMode(why);
        }

        void JustEngagedWith(Unit* who) override
        {
            BossAI::JustEngagedWith(who);
            Talk(SAY_AGGRO);
            StartGroundPhase();
        }

        void JustSummoned(Creature* summon) override
        {
            summons.Summon(summon);

            // They wait at their spot until then, unless a player comes near
            summon->m_Events.AddEventAtOffset([summon]
            {
                if (summon->IsAlive() && !summon->IsEngaged())
                    summon->SetInCombatWithZone();
            }, 6s);
        }

        void JustDied(Unit*  killer) override
        {
            if (me->GetPositionZ() > 270.27f)
            {
                me->RemoveUnitFlag(UNIT_FLAG_NOT_SELECTABLE | UNIT_FLAG_DISABLE_MOVE);
                me->NearTeleportTo(nothPosition.GetPositionX(), nothPosition.GetPositionY(), nothPosition.GetPositionZ(), nothPosition.GetOrientation(), true);
            }
            BossAI::JustDied(killer);
            Talk(SAY_DEATH);
        }

        void KilledUnit(Unit* who) override
        {
            if (!who->IsPlayer())
                return;

            Talk(SAY_SLAY);
            instance->StorePersistentData(PERSISTENT_DATA_IMMORTAL_FAIL, 1);
        }

        void UpdateAI(uint32 diff) override
        {
            if (!IsInRoom())
                return;

            if (!UpdateVictim())
                return;

            events.Update(diff);
            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;

            switch (events.ExecuteEvent())
            {
                // GROUND
                case EVENT_CURSE:
                    me->CastCustomSpell(SPELL_CURSE_OF_THE_PLAGUEBRINGER, SPELLVALUE_MAX_TARGETS, RAID_MODE(3, 8),
                        me, false);
                    events.Repeat(52s, 58s);
                    break;
                case EVENT_CRIPPLE:
                    me->CastCustomSpell(SPELL_CRIPPLE, SPELLVALUE_MAX_TARGETS, RAID_MODE(3, 8), me, false);
                    if (Is25ManRaid())
                    {
                        DoResetThreatList();
                        DoCastSelf(RAND(SPELL_BLINK_FRONT, SPELL_BLINK_BACK, SPELL_BLINK_RIGHT, SPELL_BLINK_LEFT),
                            true);
                        Talk(EMOTE_BLINK);
                    }
                    events.Repeat(36s, 47s);
                    break;
                case EVENT_SUMMON_PLAGUED_WARRIOR_ANNOUNCE:
                    Talk(SAY_SUMMON);
                    Talk(EMOTE_SUMMON);
                    events.Repeat(30s, 33s);
                    events.ScheduleEvent(EVENT_SUMMON_PLAGUED_WARRIOR_REAL, 5s);
                    break;
                case EVENT_SUMMON_PLAGUED_WARRIOR_REAL:
                    SummonHelper({ SPELL_SUMMON_WARRIOR_1, SPELL_SUMMON_WARRIOR_2 });
                    if (Is25ManRaid())
                        SummonHelper({ SPELL_SUMMON_WARRIOR_3 });

                    break;
                case EVENT_BALCONY_PHASE:
                    StartBalconyPhase();
                    if (Is25ManRaid())
                        me->CastCustomSpell(SPELL_CRIPPLE, SPELLVALUE_MAX_TARGETS, 3, me, false);

                    break;
                // BALCONY
                case EVENT_MOVE_TO_BALCONY:
                    Talk(EMOTE_TELEPORT_BALCONY);
                    DoCastSelf(SPELL_TELEPORT, true);
                    break;
                case EVENT_BALCONY_SUMMON_ANNOUNCE:
                    Talk(EMOTE_SUMMON_WAVE);
                    events.ScheduleEvent(EVENT_BALCONY_SUMMON_REAL, 5s);
                    break;
                case EVENT_BALCONY_SUMMON_REAL:
                    SummonBalconyWave();
                    break;
                case EVENT_MOVE_TO_GROUND:
                    Talk(EMOTE_TELEPORT_BACK);
                    DoCastSelf(SPELL_TELEPORT_BACK, true);
                    timesInBalcony++;
                    if (timesInBalcony == 3)
                    {
                        DoCastSelf(SPELL_BERSERK);
                    }
                    StartGroundPhase();
                    break;
            }
            if (me->HasReactState(REACT_AGGRESSIVE))
                DoMeleeAttackIfReady();
        }
    };
};

void AddSC_boss_noth()
{
    new boss_noth();
}
