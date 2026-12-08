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

#include "AchievementCriteriaScript.h"
#include "Containers.h"
#include "CreatureScript.h"
#include "GameObjectScript.h"
#include "GameTime.h"
#include "GridNotifiers.h"
#include "MapMgr.h"
#include "ObjectAccessor.h"
#include "PassiveAI.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "SharedDefines.h"
#include "Spell.h"
#include "SpellAuraEffects.h"
#include "SpellScript.h"
#include "SpellScriptLoader.h"
#include "Vehicle.h"
#include "ulduar.h"

enum SpellData
{
    SPELL_BERSERK                                   = 64238,

    // PHASE 1:
    SPELL_NAPALM_SHELL                              = 63666,

    SPELL_PLASMA_BLAST                              = 62997,

    SPELL_SHOCK_BLAST                               = 63631,

    SPELL_PROXIMITY_MINES                           = 63027,
    NPC_PROXIMITY_MINE                              = 34362,
    SPELL_MINE_EXPLOSION                            = 66351,
    SPELL_SUMMON_PROXIMITY_MINE                     = 65347,

    // PHASE 1 -> 2 TRANSITION:
    SPELL_ELEVATOR_KNOCKBACK                        = 65096, // Self-cast by the world trigger; sweeps players off the elevator as it rises

    // PHASE 2:
    SPELL_HEAT_WAVE                                 = 64533,

    SPELL_ROCKET_STRIKE_AURA                        = 64064,
    SPELL_ROCKET_STRIKE_SINGLE                      = 64402, // VX-001 fires one of the two mounted rockets
    SPELL_ROCKET_STRIKE_BOTH                        = 65034, // VX-001 fires both mounted rockets
    SPELL_ROCKET_STRIKE_TARGET                      = 63681, // Cast by a fired rocket; picks the impact target (prefers ranged)
    SPELL_SUMMON_ROCKET_STRIKE                      = 63036, // Summons the ground strike at the chosen target
    SPELL_ROCKET_STRIKE_DAMAGE                      = 63041,
    NPC_ROCKET_VISUAL                               = 34050,
    NPC_ROCKET_STRIKE_N                             = 34047,

    SPELL_RAPID_BURST                               = 63382,
    SPELL_RAPID_BURST_DAMAGE_1                      = 63387,
    SPELL_RAPID_BURST_DAMAGE_2                      = 64019,
    SPELL_SUMMON_BURST_TARGET                       = 64840,
    SPELL_RAPID_BURST_TARGET_ME                     = 64841,
    NPC_BURST_TARGET                                = 34211,

    SPELL_SPINNING_UP                               = 63414,

    // PHASE 3:
    SPELL_PLASMA_BALL_P1                            = 63689,
    SPELL_PLASMA_BALL_P2                            = 65647,

    SPELL_MAGNETIC_CORE                             = 64436,
    SPELL_MAGNETIC_CORE_VISUAL                      = 64438,
    SPELL_MAGNETIC_CORE_SUMMON                      = 64444,

    SPELL_SUMMON_BOMB_BOT                           = 63811,
    SPELL_BB_EXPLODE                                = 63801,

    SPELL_BEAM_GREEN                                = 63295,
    SPELL_BEAM_YELLOW                               = 63292,
    SPELL_BEAM_BLUE                                 = 63294,

    // PHASE 4:
    SPELL_HAND_PULSE_R                              = 64352,
    SPELL_HAND_PULSE_L                              = 64348,

    SPELL_SELF_REPAIR                               = 64383,
    SPELL_SLEEP_VISUAL_1                            = 64393,
    SPELL_SLEEP_VISUAL_2                            = 64394,
};

enum NPCs
{
    //NPC_MIMIRON                                   = 33350,
    NPC_LEVIATHAN_MKII                              = 33432,
    NPC_LEVIATHAN_MKII_CANNON                       = 34071,
    NPC_VX001                                       = 33651,
    NPC_AERIAL_COMMAND_UNIT                         = 33670,
    NPC_COMPUTER                                    = 34143,
    NPC_BOMB_BOT                                    = 33836,
    NPC_BOT_SUMMON_TRIGGER                          = 33856,
    NPC_ASSAULT_BOT                                 = 34057,
    NPC_JUNK_BOT                                    = 33855,
    NPC_MAGNETIC_CORE                               = 34068,
    NPC_WORLD_TRIGGER                               = 21252,
};

enum GOs
{
    //GO_MIMIRON_ELEVATOR                           = 194749,
    GO_DOOR_1                                       = 194776,
    GO_DOOR_2                                       = 194774,
    GO_DOOR_3                                       = 194775,
    GO_BUTTON                                       = 194739,
    // pads: 194740-48
};

enum HardMode
{
    SPELL_EMERGENCY_MODE                            = 64582,
    SPELL_SELF_DESTRUCT                             = 64610,

    SPELL_SUMMON_FLAMES_INITIAL                     = 64563,
    NPC_FLAMES_INITIAL                              = 34363,
    SPELL_SUMMON_FLAMES_SPREAD                      = 64564,
    NPC_FLAMES_SPREAD                               = 34121,
    SPELL_FLAMES_AURA                               = 64561,

    SPELL_VX001_FROST_BOMB                          = 64623,
    SPELL_FROST_BOMB_VISUAL_AURA                    = 64624,
    SPELL_SUMMON_FROST_BOMB                         = 64627,
    NPC_FROST_BOMB                                  = 34149,
    SPELL_FROST_BOMB_EXPLOSION_10                   = 64626,
    SPELL_FROST_BOMB_EXPLOSION_25                   = 65333,

    SPELL_FLAME_SUPPRESSANT_10yd                    = 65192,
    SPELL_FLAME_SUPPRESSANT_50000yd                 = 64570,

    SPELL_WATER_SPRAY                               = 64619,
    SPELL_DEAFENING_SIREN                           = 64616,
    NPC_EMERGENCY_FIRE_BOT                          = 34147,

    SPELL_ENTER_VEHICLE_0                           = 63112,
    SPELL_ENTER_VEHICLE_1                           = 63313,
    SPELL_ENTER_VEHICLE_2                           = 63314,
    SPELL_ENTER_VEHICLE_4                           = 63316,
};

constexpr uint32 MIMIRON_MAX_ACTIVE_FLAMES = 75;

enum EVENTS
{
    // Mimiron:
    EVENT_SIT_LMK2                                  = 1,
    EVENT_SIT_LMK2_INTERVAL                         = 2,
    EVENT_LMK2_RETREAT_INTERVAL                     = 7,
    EVENT_ELEVATOR_INTERVAL_1                       = 8,
    EVENT_ELEVATOR_INTERVAL_2                       = 9,
    EVENT_SITTING_ON_VX001                          = 10,
    EVENT_ENTER_VX001                               = 11,
    EVENT_EMOTE_VX001                               = 12,
    EVENT_VX001_START_FIGHT                         = 13,
    EVENT_ELEVATOR_INTERVAL_0                       = 14,
    EVENT_GET_OUT_VX001                             = 21,
    EVENT_SAY_VX001_DEAD                            = 22,
    EVENT_ENTER_ACU                                 = 23,
    EVENT_SAY_ACU_ACTIVATE                          = 24,
    EVENT_ACU_START_ATTACK                          = 25,
    EVENT_VX001_EMOTESTATE_DEATH                    = 26,
    EVENT_SAY_ACU_DEAD                              = 31,
    EVENT_LEVIATHAN_COME_CLOSER                     = 32,
    EVENT_VX001_EMOTE_JUMP                          = 33,
    EVENT_LEVIATHAN_RIDE_MIDDLE                     = 34,
    EVENT_JOIN_TOGETHER                             = 342,
    EVENT_JOIN_ACU                                  = 35,
    EVENT_START_PHASE4                              = 36,
    EVENT_FINISH                                    = 50,
    EVENT_STAND_UP_FRIENDLY                         = 51,
    EVENT_SAY_VOLTRON_DEAD                          = 52,
    EVENT_DISAPPEAR                                 = 53,
    EVENT_BERSERK                                   = 54,
    EVENT_BERSERK_2                                 = 55,

    // Leviathan:
    EVENT_SPELL_NAPALM_SHELL                        = 3,
    EVENT_SPELL_PLASMA_BLAST                        = 4,
    EVENT_SPELL_SHOCK_BLAST                         = 5,
    EVENT_PROXIMITY_MINES_1                         = 6,

    // VX001:
    EVENT_SPELL_HEAT_WAVE                           = 15,
    EVENT_SPELL_ROCKET_STRIKE                       = 16,
    EVENT_REINSTALL_ROCKETS                         = 17,
    EVENT_SPELL_RAPID_BURST                         = 18,
    EVENT_SPELL_RAPID_BURST_INTERVAL                = 19,
    EVENT_SPELL_SPINNING_UP                         = 20,
    EVENT_HAND_PULSE                                = 37,

    // ACU:
    EVENT_SPELL_PLASMA_BALL                         = 27,
    EVENT_SUMMON_BOMB_BOT                           = 28,
    EVENT_BOMB_BOT_CHASE                            = 29,
    EVENT_BOMB_BOT_RELOCATE                         = 30,
    EVENT_SUMMON_ASSAULT_BOT                        = 40,
    EVENT_SUMMON_JUNK_BOT                           = 41,

    // Hard mode:
    EVENT_COMPUTER_SAY_INITIATED                    = 60,
    EVENT_COMPUTER_SAY_MINUTES                      = 61,
    EVENT_MIMIRON_SAY_HARDMODE                      = 62,
    EVENT_SPAWN_FLAMES_INITIAL                      = 63,
    EVENT_FLAMES_SPREAD                             = 64,
    EVENT_FLAME_SUPPRESSION_50000                   = 65,
    EVENT_FLAME_SUPPRESSION_10                      = 66,
    EVENT_FROST_BOMB                                = 67,
    EVENT_SUMMON_EMERGENCY_FIRE_BOTS                = 68,
    EVENT_EMERGENCY_BOT_CHECK                       = 69,
    EVENT_EMERGENCY_BOT_ATTACK                      = 70,

    // Rocket (Mimiron Visual):
    EVENT_ROCKET_FIRE                               = 71,
};

enum Actions
{
    DO_DISABLE_AERIAL = 1,
    DO_ENABLE_AERIAL,
    DO_DESPAWN_SUMMONS,
};

enum Texts
{
    // Mimiron
    SAY_AGGRO                                       = 0, // Unused
    SAY_HARDMODE_ON                                 = 1,
    SAY_MKII_ACTIVATE                               = 2,
    SAY_MKII_SLAY                                   = 3,
    SAY_MKII_DEATH                                  = 4,
    SAY_VX001_ACTIVATE                              = 5,
    SAY_VX001_SLAY                                  = 6,
    SAY_VX001_DEATH                                 = 7,
    SAY_AERIAL_ACTIVATE                             = 8,
    SAY_AERIAL_SLAY                                 = 9,
    SAY_AERIAL_DEATH                                = 10,
    SAY_V07TRON_ACTIVATE                            = 11,
    SAY_V07TRON_SLAY                                = 12,
    SAY_V07TRON_DEATH                               = 13,
    SAY_BERSERK                                     = 14,

    // MK II
    EMOTE_PLASMA_BLAST                              = 0,

    // Computer (Hardmode countdown)
    TALK_COMPUTER_INITIATED                         = 0,
    TALK_COMPUTER_TERMINATED                        = 1,
    TALK_COMPUTER_TEN                               = 2,
    TALK_COMPUTER_NINE                              = 3,
    TALK_COMPUTER_EIGHT                             = 4,
    TALK_COMPUTER_SEVEN                             = 5,
    TALK_COMPUTER_SIX                               = 6,
    TALK_COMPUTER_FIVE                              = 7,
    TALK_COMPUTER_FOUR                              = 8,
    TALK_COMPUTER_THREE                             = 9,
    TALK_COMPUTER_TWO                               = 10,
    TALK_COMPUTER_ONE                               = 11,
    TALK_COMPUTER_ZERO                              = 12,
};

#define GetMimiron() instance->GetCreature(BOSS_MIMIRON)
#define GetLMK2() instance->GetCreature(DATA_MIMIRON_LEVIATHAN_MKII)
#define GetVX001() instance->GetCreature(DATA_MIMIRON_VX001)
#define GetACU() instance->GetCreature(DATA_MIMIRON_ACU)

// Z is above hover height (15y) so that activating hover does not relocate the ACU upwards
Position const ACUSummonPos = { 2744.650f, 2569.460f, 380.0f, 3.141593f };

struct boss_mimiron : public BossAI
{
    boss_mimiron(Creature* creature) : BossAI(creature, BOSS_MIMIRON)
    {
        if (!me->IsAlive())
            instance->SetBossState(BOSS_MIMIRON, DONE);

        _isEvading = false;
    }

    void Reset() override
    {
        _hardmode = false;
        _berserk = false;
        _achievProximityMine = false;
        _achievBombBot = false;
        _achievRocketStrike = false;
        _allowedFlameSpreadTime = 0;
        _activeFlames.clear();
        _outOfCombatTimer = 0;
        _changeAllowedFlameSpreadTime = false;
        ResetGameObjects();
        me->RemoveUnitFlag(UNIT_FLAG_NOT_SELECTABLE);

        if (!instance->IsBossDone(BOSS_MIMIRON))
            _Reset();
    }

    void RegisterFlame(ObjectGuid guid)
    {
        _activeFlames.push_back(guid);
    }

    void UnregisterFlame(ObjectGuid guid)
    {
        _activeFlames.remove(guid);
    }

    uint32 GetActiveFlameCount() const
    {
        return static_cast<uint32>(_activeFlames.size());
    }

    void AttackStart(Unit* who) override
    {
        if (who)
            me->Attack(who, true); // skip following
    }

    void JustReachedHome() override
    {
        _JustReachedHome();
        me->setActive(false);
    }

    void JustEngagedWith(Unit*  /*who*/) override
    {
        me->setActive(true);
        DoZoneInCombat();
        me->RemoveAllAuras();
        me->SetUnitFlag(UNIT_FLAG_NOT_SELECTABLE);
        events.Reset();

        if (Creature* c = GetLMK2())
        {
            if (c->IsInEvadeMode())
            {
                EnterEvadeMode(EVADE_REASON_OTHER);
                return;
            }
            if (!c->IsAlive())
                c->Respawn();

            me->EnterVehicle(c, 1);
        }
        else
        {
            EnterEvadeMode(EVADE_REASON_OTHER);
            return;
        }
        CloseDoorAndButton();

        if (!_hardmode)
        {
            Talk(SAY_MKII_ACTIVATE);
            events.ScheduleEvent(EVENT_SIT_LMK2, 6s);
            events.ScheduleEvent(EVENT_BERSERK, 15min);
        }
        else
        {
            events.ScheduleEvent(EVENT_MIMIRON_SAY_HARDMODE, 7s);
            events.ScheduleEvent(EVENT_BERSERK, 10min);

            if (Creature* computer = me->SummonCreature(NPC_COMPUTER, 2746.7f, 2569.44f, 410.39f, 0.0f, TEMPSUMMON_TIMED_DESPAWN, 1000))
                computer->AI()->Talk(TALK_COMPUTER_INITIATED);

            events.ScheduleEvent(EVENT_COMPUTER_SAY_MINUTES, 3s);
            _minutesTalkNum = TALK_COMPUTER_TEN;
            for (uint32 i = 0; i < uint32(TALK_COMPUTER_ZERO - _minutesTalkNum - 1); ++i)
                events.ScheduleEvent(EVENT_COMPUTER_SAY_MINUTES, Milliseconds((i + 1) * 60000));
            events.ScheduleEvent(EVENT_COMPUTER_SAY_MINUTES, Milliseconds((TALK_COMPUTER_ZERO - _minutesTalkNum) * 60000));
        }

        // ensure LMK2 is at proper position
        if (Creature* LMK2 = GetLMK2())
        {
            LMK2->UpdatePosition(LMK2->GetHomePosition(), true);
            LMK2->StopMovingOnCurrentPos();
        }

        if (!instance->IsBossDone(BOSS_MIMIRON))
            instance->SetBossState(BOSS_MIMIRON, IN_PROGRESS);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!me->IsInCombat())
        {
            _outOfCombatTimer += diff;
            if (_outOfCombatTimer >= 10000)
            {
                _outOfCombatTimer = 0;
                if (Creature* c = GetLMK2())
                    me->CastSpell(c, RAND(SPELL_ENTER_VEHICLE_0, SPELL_ENTER_VEHICLE_1, SPELL_ENTER_VEHICLE_2, SPELL_ENTER_VEHICLE_4), true);
            }
            return;
        }

        Position p = me->GetHomePosition();
        if (me->GetExactDist(&p) > 80.0f || !SelectTargetFromPlayerList(150.0f))
        {
            EnterEvadeMode(EVADE_REASON_OTHER);
            return;
        }

        events.Update(diff);

        switch (events.ExecuteEvent())
        {
            case 0:
                break;
            case EVENT_COMPUTER_SAY_MINUTES:
                if (Creature* computer = me->SummonCreature(NPC_COMPUTER, 2746.7f, 2569.44f, 410.39f, 0.0f, TEMPSUMMON_TIMED_DESPAWN, 1000))
                    computer->AI()->Talk(_minutesTalkNum++);
                break;
            case EVENT_MIMIRON_SAY_HARDMODE:
                Talk(SAY_HARDMODE_ON);
                events.ScheduleEvent(EVENT_SPAWN_FLAMES_INITIAL, 0ms);
                events.ScheduleEvent(EVENT_SIT_LMK2, 4s);
                break;
            case EVENT_SPAWN_FLAMES_INITIAL:
                {
                    if (_changeAllowedFlameSpreadTime)
                        _allowedFlameSpreadTime = GameTime::GetGameTime().count();

                    std::vector<Player*> pg;
                    Map::PlayerList const& pl = me->GetMap()->GetPlayers();
                    for( Map::PlayerList::const_iterator itr = pl.begin(); itr != pl.end(); ++itr )
                        if (Player* plr = itr->GetSource())
                            if (plr->IsAlive() && plr->GetExactDist2d(me) < 150.0f && !plr->IsGameMaster())
                                pg.push_back(plr);

                    for( uint8 i = 0; i < 3; ++i )
                        if (!pg.empty())
                        {
                            uint8 index = urand(0, pg.size() - 1);
                            Player* player = pg[index];
                            float angle = rand_norm() * 2 * M_PI;
                            float z = 364.35f;
                            if (!player->IsWithinLOS(player->GetPositionX() + cos(angle) * 5.0f, player->GetPositionY() + std::sin(angle) * 5.0f, z))
                            {
                                angle = player->GetAngle(2744.65f, 2569.46f);
                            }
                            me->CastSpell(player->GetPositionX() + cos(angle) * 5.0f, player->GetPositionY() + std::sin(angle) * 5.0f, z, SPELL_SUMMON_FLAMES_INITIAL, true);
                            pg.erase(pg.begin() + index);
                        }

                    events.Repeat(30s);
                }
                break;
            case EVENT_BERSERK:
                _berserk = true;
                Talk(SAY_BERSERK);
                events.ScheduleEvent(EVENT_BERSERK_2, 0ms);
                break;
            case EVENT_BERSERK_2:
                {
                    Creature* VX001 = nullptr;
                    Creature* LMK2 = nullptr;
                    Creature* ACU = nullptr;
                    if ((VX001 = GetVX001()))
                        VX001->CastSpell(VX001, SPELL_BERSERK, true);
                    if ((LMK2 = GetLMK2()))
                        LMK2->CastSpell(LMK2, SPELL_BERSERK, true);
                    if ((ACU = GetACU()))
                        ACU->CastSpell(ACU, SPELL_BERSERK, true);
                    events.Repeat(30s);
                }
                break;
            case EVENT_SIT_LMK2:
                if (Creature* LMK2 = GetLMK2())
                {
                    me->EnterVehicle(LMK2, 6);
                    events.ScheduleEvent(EVENT_SIT_LMK2_INTERVAL, 2s);
                    break;
                }
                EnterEvadeMode(EVADE_REASON_OTHER);
                break;
            case EVENT_SIT_LMK2_INTERVAL:
                if (Creature* LMK2 = GetLMK2())
                {
                    if (_hardmode)
                    {
                        LMK2->CastSpell(LMK2, SPELL_EMERGENCY_MODE, true);
                        if (Vehicle* veh = LMK2->GetVehicleKit())
                            if (Unit* cannon = veh->GetPassenger(3))
                                cannon->CastSpell(cannon, SPELL_EMERGENCY_MODE, true);
                    }
                    LMK2->AI()->SetData(1, 1);
                    break;
                }
                EnterEvadeMode(EVADE_REASON_OTHER);
                break;
            case EVENT_LMK2_RETREAT_INTERVAL:
                if (Creature* LMK2 = GetLMK2())
                {
                    me->EnterVehicle(LMK2, 1);
                    Talk(SAY_MKII_DEATH);
                    LMK2->SetFacingTo(3.58f);
                    events.ScheduleEvent(EVENT_ELEVATOR_INTERVAL_0, 6s);
                    break;
                }
                EnterEvadeMode(EVADE_REASON_OTHER);
                break;
            case EVENT_ELEVATOR_INTERVAL_0:
                if (GameObject* elevator = me->FindNearestGameObject(GO_MIMIRON_ELEVATOR, 100.0f))
                {
                    elevator->SetLootState(GO_READY);
                    elevator->UseDoorOrButton(0, false);
                    elevator->EnableCollision(false);
                    if (Creature* trigger = me->SummonCreature(NPC_WORLD_TRIGGER, elevator->GetPositionX(), elevator->GetPositionY(), elevator->GetPositionZ(), 0.0f, TEMPSUMMON_TIMED_DESPAWN, 5000))
                        trigger->CastSpell(trigger, SPELL_ELEVATOR_KNOCKBACK);
                }
                events.ScheduleEvent(EVENT_ELEVATOR_INTERVAL_1, 6s);
                break;
            case EVENT_ELEVATOR_INTERVAL_1:
                if (me->SummonCreature(NPC_VX001, 2744.65f, 2569.46f, 364.40f, 3.14f, TEMPSUMMON_MANUAL_DESPAWN))
                {
                    if (GameObject* elevator = me->FindNearestGameObject(GO_MIMIRON_ELEVATOR, 100.0f))
                    {
                        elevator->SetLootState(GO_READY);
                        elevator->UseDoorOrButton(0, true);
                        elevator->EnableCollision(false);
                    }
                    events.ScheduleEvent(EVENT_ELEVATOR_INTERVAL_2, 18s);
                    break;
                }
                EnterEvadeMode(EVADE_REASON_OTHER);
                break;
            case EVENT_ELEVATOR_INTERVAL_2:
                if (Creature* VX001 = GetVX001())
                {
                    me->EnterVehicle(VX001, 0);
                    events.ScheduleEvent(EVENT_SITTING_ON_VX001, 4s);
                    break;
                }
                EnterEvadeMode(EVADE_REASON_OTHER);
                break;
            case EVENT_SITTING_ON_VX001:
                Talk(SAY_VX001_ACTIVATE);
                events.ScheduleEvent(EVENT_ENTER_VX001, 5s);
                break;
            case EVENT_ENTER_VX001:
                if (Creature* VX001 = GetVX001())
                {
                    me->EnterVehicle(VX001, 1);
                    events.ScheduleEvent(EVENT_EMOTE_VX001, 2s);
                    break;
                }
                EnterEvadeMode(EVADE_REASON_OTHER);
                break;
            case EVENT_EMOTE_VX001:
                if (Creature* VX001 = GetVX001())
                {
                    VX001->HandleEmoteCommand(EMOTE_ONESHOT_EMERGE);
                    events.ScheduleEvent(EVENT_VX001_START_FIGHT, 1750ms);
                    break;
                }
                EnterEvadeMode(EVADE_REASON_OTHER);
                break;
            case EVENT_VX001_START_FIGHT:
                if (Creature* VX001 = GetVX001())
                {
                    if (_hardmode)
                        VX001->CastSpell(VX001, SPELL_EMERGENCY_MODE, true);
                    VX001->AI()->SetData(1, 2);
                    me->SetInCombatWithZone();
                    break;
                }
                EnterEvadeMode(EVADE_REASON_OTHER);
                break;
            case EVENT_VX001_EMOTESTATE_DEATH:
                if (Creature* VX001 = GetVX001())
                {
                    VX001->HandleEmoteCommand(EMOTE_STATE_DROWNED);
                    VX001->SetUInt32Value(UNIT_NPC_EMOTESTATE, EMOTE_STATE_DROWNED);
                    events.ScheduleEvent(EVENT_GET_OUT_VX001, 2500ms);
                    break;
                }
                EnterEvadeMode(EVADE_REASON_OTHER);
                break;
            case EVENT_GET_OUT_VX001:
                if (Creature* VX001 = GetVX001())
                    if (me->SummonCreature(NPC_AERIAL_COMMAND_UNIT, ACUSummonPos, TEMPSUMMON_MANUAL_DESPAWN))
                    {
                        me->EnterVehicle(VX001, 4);
                        events.ScheduleEvent(EVENT_SAY_VX001_DEAD, 2s);
                        break;
                    }
                EnterEvadeMode(EVADE_REASON_OTHER);
                break;
            case EVENT_SAY_VX001_DEAD:
                _changeAllowedFlameSpreadTime = true;
                Talk(SAY_VX001_DEATH);
                events.ScheduleEvent(EVENT_ENTER_ACU, 7s);
                break;
            case EVENT_ENTER_ACU:
                if (Creature* ACU = GetACU())
                {
                    me->EnterVehicle(ACU, 0);
                    events.ScheduleEvent(EVENT_SAY_ACU_ACTIVATE, 6s);
                    break;
                }
                EnterEvadeMode(EVADE_REASON_OTHER);
                break;
            case EVENT_SAY_ACU_ACTIVATE:
                Talk(SAY_AERIAL_ACTIVATE);
                events.ScheduleEvent(EVENT_ACU_START_ATTACK, 4s);
                break;
            case EVENT_ACU_START_ATTACK:
                if (Creature* ACU = GetACU())
                {
                    if (_hardmode)
                        ACU->CastSpell(ACU, SPELL_EMERGENCY_MODE, true);
                    ACU->AI()->SetData(1, 3);
                    me->SetInCombatWithZone();
                    break;
                }
                EnterEvadeMode(EVADE_REASON_OTHER);
                break;
            case EVENT_SAY_ACU_DEAD:
                Talk(SAY_AERIAL_DEATH);
                events.ScheduleEvent(EVENT_LEVIATHAN_COME_CLOSER, 5s);
                break;
            case EVENT_LEVIATHAN_COME_CLOSER:
                if (Creature* LMK2 = GetLMK2())
                {
                    LMK2->GetMotionMaster()->MoveCharge(2755.77f, 2574.95f, 364.31f, 21.0f);
                    events.ScheduleEvent(EVENT_VX001_EMOTE_JUMP, 4s);
                    break;
                }
                EnterEvadeMode(EVADE_REASON_OTHER);
                break;
            case EVENT_VX001_EMOTE_JUMP:
                {
                    Creature* LMK2 = GetLMK2();
                    Creature* VX001 = GetVX001();
                    if (!VX001 || !LMK2)
                    {
                        EnterEvadeMode(EVADE_REASON_OTHER);
                        return;
                    }

                    VX001->SendMeleeAttackStop();
                    VX001->SetUInt32Value(UNIT_NPC_EMOTESTATE, EMOTE_ONESHOT_CUSTOM_SPELL_02);
                    VX001->HandleEmoteCommand(EMOTE_ONESHOT_CUSTOM_SPELL_02);
                    events.ScheduleEvent(EVENT_LEVIATHAN_RIDE_MIDDLE, 4800ms);
                }
                break;
            case EVENT_LEVIATHAN_RIDE_MIDDLE:
                {
                    Creature* VX001 = GetVX001();
                    Creature* LMK2 = GetLMK2();
                    if (!VX001 || !LMK2)
                    {
                        EnterEvadeMode(EVADE_REASON_OTHER);
                        return;
                    }

                    LMK2->GetMotionMaster()->MoveCharge(2744.65f, 2569.46f, 364.31f, 21.0f);
                    VX001->SetUInt32Value(UNIT_NPC_EMOTESTATE, EMOTE_STATE_CUSTOM_SPELL_01);
                    VX001->HandleEmoteCommand(EMOTE_STATE_CUSTOM_SPELL_01);
                    VX001->EnterVehicle(LMK2, 3);
                    events.ScheduleEvent(EVENT_JOIN_TOGETHER, 3s);
                }
                break;
            case EVENT_JOIN_TOGETHER:
                {
                    Creature* ACU = GetACU();
                    Creature* VX001 = GetVX001();
                    if (!VX001 || !ACU)
                    {
                        EnterEvadeMode(EVADE_REASON_OTHER);
                        return;
                    }

                    ACU->SetDisableGravity(false);
                    ACU->EnterVehicle(VX001, 3);
                    me->EnterVehicle(VX001, 1);
                    Talk(SAY_V07TRON_ACTIVATE);
                    events.ScheduleEvent(EVENT_START_PHASE4, 10s);
                }
                break;
            case EVENT_START_PHASE4:
                {
                    Creature* VX001 = GetVX001();
                    Creature* LMK2 = GetLMK2();
                    Creature* ACU = GetACU();
                    if (!VX001 || !LMK2 || !ACU)
                    {
                        EnterEvadeMode(EVADE_REASON_OTHER);
                        return;
                    }

                    LMK2->AI()->SetData(1, 4);
                    VX001->AI()->SetData(1, 4);
                    ACU->AI()->SetData(1, 4);
                    LMK2->CastSpell(LMK2, SPELL_SELF_REPAIR, true); //LMK2->SetHealth( LMK2->GetMaxHealth()/2 );
                    VX001->CastSpell(VX001, SPELL_SELF_REPAIR, true); //VX001->SetHealth( VX001->GetMaxHealth()/2 );
                    ACU->CastSpell(ACU, SPELL_SELF_REPAIR, true); //ACU->SetHealth( ACU->GetMaxHealth()/2 );
                    if (_hardmode)
                    {
                        LMK2->CastSpell(LMK2, SPELL_EMERGENCY_MODE, true);
                        VX001->CastSpell(VX001, SPELL_EMERGENCY_MODE, true);
                        ACU->CastSpell(ACU, SPELL_EMERGENCY_MODE, true);
                    }
                    me->SetInCombatWithZone();
                }
                break;
            case EVENT_FINISH:
                {
                    Creature* LMK2 = GetLMK2();
                    Creature* VX001 = GetVX001();
                    Creature* ACU = GetACU();

                    if (!VX001 || !LMK2 || !ACU)
                        return;

                    LMK2->GetMotionMaster()->Clear();
                    LMK2->StopMoving();
                    LMK2->InterruptNonMeleeSpells(false);
                    LMK2->AttackStop();
                    LMK2->AI()->SetData(1, 0);
                    LMK2->DespawnOrUnsummon(7s);
                    LMK2->SetReactState(REACT_PASSIVE);
                    VX001->InterruptNonMeleeSpells(false);
                    VX001->AttackStop();
                    VX001->AI()->SetData(1, 0);
                    VX001->DespawnOrUnsummon(7s);
                    VX001->SetReactState(REACT_PASSIVE);
                    ACU->InterruptNonMeleeSpells(false);
                    ACU->AttackStop();
                    ACU->AI()->SetData(1, 0);
                    ACU->DespawnOrUnsummon(7s);
                    ACU->SetReactState(REACT_PASSIVE);

                    Position exitPos = me->GetPosition();
                    me->_ExitVehicle(&exitPos);
                    me->AttackStop();
                    me->GetMotionMaster()->Clear();
                    summons.DoAction(DO_DESPAWN_SUMMONS);
                    summons.DespawnEntry(NPC_FLAMES_INITIAL);

                    me->RemoveUnitFlag(UNIT_FLAG_NOT_SELECTABLE);

                    float angle = VX001->GetOrientation();
                    float v_x = me->GetPositionX() + cos(angle) * 10.0f;
                    float v_y = me->GetPositionY() + std::sin(angle) * 10.0f;
                    me->GetMotionMaster()->MoveJump(v_x, v_y, 364.32f, 7.0f, 7.0f);

                    DoCastSelf(SPELL_SLEEP_VISUAL_1);

                    instance->DoUpdateAchievementCriteria(ACHIEVEMENT_CRITERIA_TYPE_KILL_CREATURE, NPC_LEVIATHAN_MKII, 1, me);

                    if (_hardmode)
                        if (Creature* computer = me->SummonCreature(NPC_COMPUTER, 2746.7f, 2569.44f, 410.39f, 0.0f, TEMPSUMMON_TIMED_DESPAWN, 1000))
                            computer->AI()->Talk(TALK_COMPUTER_TERMINATED);

                    events.Reset();
                    events.ScheduleEvent(EVENT_STAND_UP_FRIENDLY, 6s);
                }
                break;
            case EVENT_STAND_UP_FRIENDLY:
                me->RemoveAurasDueToSpell(SPELL_SLEEP_VISUAL_1);
                DoCastSelf(SPELL_SLEEP_VISUAL_2);
                me->SetFaction(FACTION_FRIENDLY);
                events.ScheduleEvent(EVENT_SAY_VOLTRON_DEAD, 4s);
                break;
            case EVENT_SAY_VOLTRON_DEAD:
                Talk(SAY_V07TRON_DEATH);
                me->HandleEmoteCommand(EMOTE_ONESHOT_TALK);
                instance->SetBossState(BOSS_MIMIRON, DONE);
                // spawn chest
                if (uint32 chestId = (_hardmode ? RAID_MODE(GO_MIMIRON_CHEST_HARD, GO_MIMIRON_CHEST_HERO_HARD) : RAID_MODE(GO_MIMIRON_CHEST, GO_MIMIRON_CHEST_HERO)))
                {
                    // Summoned by the map, not Mimiron, so the chest survives his despawn during the outro.
                    if (GameObject* go = me->GetMap()->SummonGameObject(chestId, 2744.65f, 2569.46f, 364.397f, 0, 0, 0, 0, 0, 0))
                    {
                        go->ReplaceAllGameObjectFlags((GameObjectFlags)0);
                        go->SetLootRecipient(me->GetMap());
                        go->SetRespawnTime(7 * DAY);
                    }
                }
                events.ScheduleEvent(EVENT_DISAPPEAR, 9s);
                break;
            case EVENT_DISAPPEAR:
                DoCastSelf(SPELL_TELEPORT);
                summons.DespawnAll();
                break;
        }
    }

    void SpellHit(Unit* /*caster*/, SpellInfo const* spellInfo) override
    {
        if (spellInfo->Id == SPELL_TELEPORT)
        {
            me->DespawnOrUnsummon();
            instance->SetData(DATA_KEEPER_TELEPORTED, DONE);
        }
    }

    void MoveInLineOfSight(Unit*  /*mover*/) override {}

    void EnterEvadeMode(EvadeReason why) override
    {
        // Once Mimiron turns friendly for the defeat RP, don't reset the encounter.
        if (me->GetFaction() == FACTION_FRIENDLY)
            return;
        if (_isEvading)
            return;
        _isEvading = true;

        if (Creature* c = GetLMK2())
            c->AI()->EnterEvadeMode(why);
        if (Creature* c = GetVX001())
        {
            c->AI()->EnterEvadeMode(why);
            c->DespawnOrUnsummon();
        }
        if (Creature* c = GetACU())
        {
            c->AI()->EnterEvadeMode(why);
            c->DespawnOrUnsummon();
        }

        summons.DoAction(DO_DESPAWN_SUMMONS); // despawn summons of summons

        me->RemoveAllAuras();
        me->ExitVehicle();
        BossAI::EnterEvadeMode(why);

        _isEvading = false;
    }

    void ResetGameObjects()
    {
        if (GameObject* elevator = me->FindNearestGameObject(GO_MIMIRON_ELEVATOR, 200.0f))
        {
            if (elevator->GetGoState() != GO_STATE_ACTIVE )
            {
                elevator->SetLootState(GO_READY);
                elevator->SetByteValue(GAMEOBJECT_BYTES_1, 0, GO_STATE_ACTIVE);
            }
            elevator->EnableCollision(false);
        }

        if (GameObject* button = me->FindNearestGameObject(GO_BUTTON, 200.0f))
            if (button->GetGoState() != GO_STATE_READY )
            {
                button->SetLootState(GO_READY);
                button->UseDoorOrButton(0, false);
                button->RemoveGameObjectFlag(GO_FLAG_IN_USE);
            }
    }

    void CloseDoorAndButton()
    {
        if (GameObject* button = me->FindNearestGameObject(GO_BUTTON, 200.0f))
            if (button->GetGoState() != GO_STATE_ACTIVE)
            {
                button->SetLootState(GO_READY);
                button->UseDoorOrButton(0, false);
            }
    }

    void SetData(uint32  /*id*/, uint32 value) override
    {
        switch (value) // end of phase 1-3, 4-6 for voltron
        {
            case 1:
                events.ScheduleEvent(EVENT_LMK2_RETREAT_INTERVAL, 5s);
                break;
            case 2:
                events.ScheduleEvent(EVENT_VX001_EMOTESTATE_DEATH, 2500ms);
                break;
            case 3:
                events.ScheduleEvent(EVENT_SAY_ACU_DEAD, 5s);
                break;
            case 4:
            case 5:
            case 6:
                {
                    Creature* LMK2 = GetLMK2();
                    Creature* VX001 = GetVX001();
                    Creature* ACU = GetACU();
                    if (!LMK2 || !VX001 || !ACU)
                    {
                        EnterEvadeMode(EVADE_REASON_OTHER);
                        return;
                    }

                    Spell* s1 = LMK2->GetCurrentSpell(CURRENT_GENERIC_SPELL);
                    Spell* s2 = VX001->GetCurrentSpell(CURRENT_GENERIC_SPELL);
                    Spell* s3 = ACU->GetCurrentSpell(CURRENT_GENERIC_SPELL);
                    if (s1 && s2 && s3 && s1->GetSpellInfo()->Id == SPELL_SELF_REPAIR && s2->GetSpellInfo()->Id == SPELL_SELF_REPAIR && s3->GetSpellInfo()->Id == SPELL_SELF_REPAIR)
                        events.ScheduleEvent(EVENT_FINISH, 0ms);
                }
                break;
            case 7:
                _hardmode = true;
                break;
            case 11:
                _achievProximityMine = true;
                break;
            case 12:
                _achievBombBot = true;
                break;
            case 13:
                _achievRocketStrike = true;
                break;
        }
    }

    uint32 GetData(uint32 id) const override
    {
        switch (id)
        {
            case 1:
                return (_hardmode ? 1 : 0);
            case 2:
                return (_berserk ? 1 : 0);
            case 10:
                return _allowedFlameSpreadTime;
            case 11:
                return (_achievProximityMine ? 1 : 0);
            case 12:
                return (_achievBombBot ? 1 : 0);
            case 13:
                return (_achievRocketStrike ? 1 : 0);
        }
        return 0;
    }

private:
    bool _isEvading;
    bool _hardmode;
    bool _berserk;
    bool _achievProximityMine;
    bool _achievBombBot;
    bool _achievRocketStrike;
    uint32 _allowedFlameSpreadTime;
    bool _changeAllowedFlameSpreadTime;
    uint8 _minutesTalkNum;
    uint32 _outOfCombatTimer;
    GuidList _activeFlames;
};

struct npc_ulduar_leviathan_mkii : public ScriptedAI
{
    npc_ulduar_leviathan_mkii(Creature* creature) : ScriptedAI(creature), _summons(me)
    {
        instance = me->GetInstanceScript();
        _isEvading = false;
    }

    void Reset() override
    {
        _phase = 0;
        _summons.DespawnAll();
        if (Unit* c = GetS3())
            c->ExitVehicle(); // this should never happen!
        if (Creature* c = me->SummonCreature(NPC_LEVIATHAN_MKII_CANNON, *me, TEMPSUMMON_MANUAL_DESPAWN))
            c->EnterVehicle(me, 3);
        me->SetUnitFlag(UNIT_FLAG_NOT_SELECTABLE);
        me->RemoveUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
        me->SetReactState(REACT_AGGRESSIVE);
        me->SetUInt32Value(UNIT_NPC_EMOTESTATE, EMOTE_ONESHOT_NONE);
        me->DisableRotate(false); // a wipe can cut a phase 4 Laser Barrage short

        _events.Reset();
    }

    void AttackStart(Unit* who) override
    {
        ScriptedAI::AttackStart(who);
        // Unit::Attack clears the emote state on target switch, which would retract VX-001's arms
        if (_phase == 4)
        {
            me->SetUInt32Value(UNIT_NPC_EMOTESTATE, EMOTE_STATE_CUSTOM_SPELL_01);
            me->HandleEmoteCommand(EMOTE_STATE_CUSTOM_SPELL_01);
        }
    }

    // Mines are summoned by the MK II, not by Mimiron, so they are not in his SummonList.
    void JustSummoned(Creature* summon) override
    {
        if (summon->GetEntry() == NPC_PROXIMITY_MINE)
            _summons.Summon(summon);
    }

    void SummonedCreatureDespawn(Creature* summon) override
    {
        _summons.Despawn(summon);
    }

    void SetData(uint32 id, uint32 value) override
    {
        if (id == 1) // setting phase to start fighting
        {
            switch (value)
            {
                case 0:
                    _phase = 0;
                    _events.Reset();
                    break;
                case 1:
                    _phase = 1;
                    me->RemoveUnitFlag(UNIT_FLAG_NOT_SELECTABLE);
                    if (Unit* target = SelectTargetFromPlayerList(75.0f))
                        AttackStart(target);
                    DoZoneInCombat();
                    _events.Reset();
                    _events.ScheduleEvent(EVENT_SPELL_NAPALM_SHELL, 3s);
                    _events.ScheduleEvent(EVENT_SPELL_PLASMA_BLAST, 10s);
                    _events.ScheduleEvent(EVENT_SPELL_SHOCK_BLAST, 20s);
                    _events.ScheduleEvent(EVENT_PROXIMITY_MINES_1, 6s);
                    if (Creature* c = GetMimiron())
                        if (c->AI()->GetData(1))
                            _events.ScheduleEvent(EVENT_FLAME_SUPPRESSION_50000, 60s);
                    break;
                case 4:
                    me->SetReactState(REACT_AGGRESSIVE);
                    DoResetThreatList();
                    _phase = 4;
                    me->RemoveUnitFlag(UNIT_FLAG_NOT_SELECTABLE);
                    if (Unit* target = SelectTargetFromPlayerList(75.0f))
                        AttackStart(target);
                    DoZoneInCombat();
                    // The assembled V0-L7R-ON animates through its vehicle base; this state keeps VX-001's arms deployed
                    me->SetUInt32Value(UNIT_NPC_EMOTESTATE, EMOTE_STATE_CUSTOM_SPELL_01);
                    _events.Reset();
                    _events.ScheduleEvent(EVENT_SPELL_SHOCK_BLAST, 20s);
                    _events.ScheduleEvent(EVENT_PROXIMITY_MINES_1, 6s);
                    break;
            }
        }
    }

    void DamageTaken(Unit*, uint32& damage, DamageEffectType, SpellSchoolMask) override
    {
        if (damage >= me->GetHealth() || me->GetHealth() < 15000)
        {
            damage = 0;
            if (me->GetReactState() == REACT_PASSIVE)
                return;
            me->SetReactState(REACT_PASSIVE);
            if (_phase == 1)
            {
                if (!me->HasUnitFlag(UNIT_FLAG_NOT_SELECTABLE))
                {
                    me->SetUnitFlag(UNIT_FLAG_NOT_SELECTABLE);
                    me->GetMotionMaster()->Clear();
                    me->AttackStop();
                    me->SetReactState(REACT_PASSIVE);
                    SetData(1, 0);
                    me->InterruptNonMeleeSpells(false);
                    me->RemoveAllAurasExceptType(SPELL_AURA_CONTROL_VEHICLE);
                    if (Unit* cannon = GetS3())
                        cannon->ExitVehicle();
                    me->GetMotionMaster()->MoveCharge(2795.076f, 2598.616f, 364.32f, 21.0f);
                    if (Creature* c = GetMimiron())
                        c->AI()->SetData(0, 1);
                }
            }
            else if (_phase == 4)
            {
                if (!me->HasUnitFlag(UNIT_FLAG_NON_ATTACKABLE))
                {
                    me->SetUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
                    me->InterruptNonMeleeSpells(false);
                    me->RemoveAllAurasExceptType(SPELL_AURA_CONTROL_VEHICLE);
                    me->CastSpell(me, SPELL_SELF_REPAIR, false);
                    if (Creature* c = GetMimiron())
                    {
                        if (c->AI()->GetData(1))
                            me->CastSpell(me, SPELL_EMERGENCY_MODE, true);
                        if (c->AI()->GetData(2))
                            me->CastSpell(me, SPELL_BERSERK, true);
                        c->AI()->SetData(0, 4);
                    }
                }
            }
        }
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        _events.Update(diff);

        if (!me->HasUnitState(UNIT_STATE_CASTING))
        {
            bool wasAttackReady = me->isAttackReady();
            DoMeleeAttackIfReady();
            // Each melee swing knocks the client out of the arms-deployed loop, retracting
            // VX-001's arms. Field updates with an unchanged value are ignored by the client,
            // so replay the state emote via SMSG_EMOTE, which is always applied.
            if (_phase == 4 && wasAttackReady && !me->isAttackReady())
                me->HandleEmoteCommand(EMOTE_STATE_CUSTOM_SPELL_01);
        }

        Unit* cannon = GetS3();
        if (!cannon || cannon->HasUnitState(UNIT_STATE_CASTING) || me->HasUnitState(UNIT_STATE_CASTING) || me->HasSilenceAura())
            return;

        switch (_events.ExecuteEvent())
        {
            case 0:
                break;
            case EVENT_SPELL_NAPALM_SHELL:
                {
                    Player* target = nullptr;
                    std::vector<Player*> playerList;
                    Map::PlayerList const& pl = me->GetMap()->GetPlayers();
                    for( Map::PlayerList::const_iterator itr = pl.begin(); itr != pl.end(); ++itr )
                        if (Player* plr = itr->GetSource())
                            if (plr->IsAlive() && plr->GetDistance2d(me) > 15.0f )
                                playerList.push_back(plr);

                    if (!playerList.empty())
                        target = playerList[urand(0, playerList.size() - 1)];
                    else
                        target = (Player*)SelectTarget(SelectTargetMethod::Random, 0, 100.0f, true);

                    if (target)
                        cannon->CastSpell(target, SPELL_NAPALM_SHELL, false);

                    _events.Repeat(14s);
                }
                break;
            case EVENT_SPELL_PLASMA_BLAST:
                if (Unit* victim = me->GetVictim())
                {
                    Talk(EMOTE_PLASMA_BLAST);
                    cannon->CastSpell(victim, SPELL_PLASMA_BLAST, false);
                }
                _events.Repeat(22s);
                break;
            case EVENT_SPELL_SHOCK_BLAST:
                me->CastSpell(me->GetVictim(), SPELL_SHOCK_BLAST, false);
                _events.Repeat(30s);
                _events.ScheduleEvent(EVENT_PROXIMITY_MINES_1, 8s);
                break;
            case EVENT_PROXIMITY_MINES_1:
                for (uint8 i = 0; i < 10; ++i)
                {
                    me->CastSpell(me, SPELL_SUMMON_PROXIMITY_MINE, true);
                }
                break;
            case EVENT_FLAME_SUPPRESSION_50000:
                me->CastSpell(me, SPELL_FLAME_SUPPRESSANT_50000yd, false);
                break;
        }
    }

    void MoveInLineOfSight(Unit* /*mover*/) override {}

    void KilledUnit(Unit* who) override
    {
        if (who->IsPlayer())
            if (Creature* c = GetMimiron())
            {
                if (_phase == 1)
                {
                    c->AI()->Talk(SAY_MKII_SLAY);
                }
                else
                {
                    c->AI()->Talk(SAY_V07TRON_SLAY);
                }
            }
    }

    void EnterEvadeMode(EvadeReason why) override
    {
        if (_isEvading)
            return;
        _isEvading = true;

        me->RemoveAllAuras();
        me->ExitVehicle();
        ScriptedAI::EnterEvadeMode();

        if (Creature* mimiron = GetMimiron())
            mimiron->AI()->EnterEvadeMode(why);

        _isEvading = false;
    }

    void PassengerBoarded(Unit* p, int8  /*seat*/, bool apply) override
    {
        if (p->GetEntry() == NPC_LEVIATHAN_MKII_CANNON && !apply)
        {
            Unit::Kill(p, p);
            p->ToCreature()->DespawnOrUnsummon(6s);
        }
    }

    Unit* GetS3()
    {
        if (Vehicle* vk = me->GetVehicleKit())
            if (Unit* cannon = vk->GetPassenger(3))
                return cannon;

        return 0;
    }

    void SpellHit(Unit*  /*caster*/, SpellInfo const* spell) override
    {
        if (spell->Id == SPELL_SELF_REPAIR)
        {
            me->RemoveUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
            me->SetReactState(REACT_AGGRESSIVE);
        }
    }

private:
    InstanceScript* instance;
    EventMap _events;
    SummonList _summons;
    bool _isEvading;
    uint8 _phase;
};

// The P3Wx2 Laser Barrage beams track the Mimiron DB Target, which circles the room on a waypoint
// path that runs from instance load and is never restarted, so the arc carries across barrages,
// phase changes and wipes. The beams follow caster facing, so aiming at it is what delivers the
// sweep. Taking the bearing rather than copying an angle also keeps phase 4 right, where VX-001
// rides the chassis up to 30yd off centre and the bearing shifts by as much as 16 degrees.
inline void FaceBarrageArc(Unit* caster)
{
    InstanceScript* instance = caster->GetInstanceScript();
    if (!instance)
        return;

    Creature* dbTarget = instance->GetCreature(DATA_MIMIRON_DB_TARGET);
    if (!dbTarget)
        return;

    float arc = caster->GetAngle(dbTarget);

    // SetFacingTo drops the transport transform for passengers, so phase 4 needs a seat-local angle
    if (Unit* vehicle = caster->GetVehicleBase())
        arc = Position::NormalizeOrientation(arc - vehicle->GetOrientation());

    caster->SetFacingTo(arc);
}

struct npc_ulduar_vx001 : public ScriptedAI
{
    npc_ulduar_vx001(Creature* creature) : ScriptedAI(creature)
    {
        instance = me->GetInstanceScript();
        _isEvading = false;
    }

    void Reset() override
    {
        _phase = 0;
        _fighting = false;
        _leftArm = false;
        me->SetRegeneratingHealth(false);
        _events.Reset();
        scheduler.CancelAll();
    }

    void AttackStart(Unit* /*who*/) override {}

    void SetData(uint32 id, uint32 value) override
    {
        if (id == 1) // setting phase to start fighting
        {
            switch (value)
            {
                case 0:
                    _phase = 0;
                    _fighting = false;
                    me->SetUInt32Value(UNIT_NPC_EMOTESTATE, EMOTE_ONESHOT_NONE);
                    _events.Reset();
                    break;
                case 2:
                    _phase = 2;
                    _fighting = true;
                    me->SetUInt32Value(UNIT_NPC_EMOTESTATE, EMOTE_ONESHOT_SPELL_CAST_OMNI);
                    me->RemoveUnitFlag(UNIT_FLAG_NOT_SELECTABLE);
                    _events.Reset();
                    _events.ScheduleEvent(EVENT_SPELL_HEAT_WAVE, 10s);
                    _events.ScheduleEvent(EVENT_SPELL_ROCKET_STRIKE, 16s);
                    _events.ScheduleEvent(EVENT_SPELL_RAPID_BURST, 0ms);
                    _events.ScheduleEvent(EVENT_SPELL_SPINNING_UP, 30s);
                    _events.ScheduleEvent(EVENT_REINSTALL_ROCKETS, 3s);
                    if (Creature* c = GetMimiron())
                        if (c->AI()->GetData(1))
                        {
                            _events.ScheduleEvent(EVENT_FLAME_SUPPRESSION_10, 7s);
                            _events.ScheduleEvent(EVENT_FROST_BOMB, 1s);
                        }
                    break;
                case 4:
                    _phase = 4;
                    _fighting = true;
                    me->RemoveUnitFlag(UNIT_FLAG_NOT_SELECTABLE);
                    _events.Reset();
                    _events.ScheduleEvent(EVENT_REINSTALL_ROCKETS, 3s);
                    _events.ScheduleEvent(EVENT_SPELL_ROCKET_STRIKE, 16s);
                    _events.ScheduleEvent(EVENT_HAND_PULSE, 1ms);
                    _events.ScheduleEvent(EVENT_SPELL_SPINNING_UP, 30s);
                    if (Creature* c = GetMimiron())
                        if (c->AI()->GetData(1))
                            _events.ScheduleEvent(EVENT_FROST_BOMB, 1s);
                    break;
            }
        }
    }

    void DoAction(int32 action) override
    {
        if (action == DO_DESPAWN_SUMMONS)
            if (Vehicle* vk = me->GetVehicleKit())
                for (uint8 i = 0; i < 2; ++i)
                    if (Unit* r = vk->GetPassenger(5 + i))
                        if (r->IsCreature())
                            r->ToCreature()->DespawnOrUnsummon(1ms);
    }

    void DamageTaken(Unit*, uint32& damage, DamageEffectType, SpellSchoolMask) override
    {
        if (damage >= me->GetHealth() || me->GetHealth() < 15000)
        {
            damage = 0;
            if (me->GetReactState() == REACT_PASSIVE)
                return;
            me->SetReactState(REACT_PASSIVE);
            if (_phase == 2)
            {
                if (!me->HasUnitFlag(UNIT_FLAG_NOT_SELECTABLE))
                {
                    me->SetUnitFlag(UNIT_FLAG_NOT_SELECTABLE);
                    SetData(1, 0);
                    me->InterruptNonMeleeSpells(false);
                    me->RemoveAllAurasExceptType(SPELL_AURA_CONTROL_VEHICLE);
                    me->SendMeleeAttackStop();
                    me->SetUInt32Value(UNIT_NPC_EMOTESTATE, EMOTE_ONESHOT_CUSTOM_SPELL_06);
                    me->HandleEmoteCommand(EMOTE_ONESHOT_CUSTOM_SPELL_06);
                    if (Creature* c = GetMimiron())
                        c->AI()->SetData(0, 2);
                }
            }
            else if (_phase == 4)
            {
                if (!me->HasUnitFlag(UNIT_FLAG_NON_ATTACKABLE))
                {
                    me->SetUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
                    me->InterruptNonMeleeSpells(false);
                    me->RemoveAllAurasExceptType(SPELL_AURA_CONTROL_VEHICLE);
                    // an interrupted Spinning Up never applies the barrage aura that would free the MK II
                    if (Unit* vehicle = me->GetVehicleBase())
                        vehicle->DisableRotate(false);

                    me->CastSpell(me, SPELL_SELF_REPAIR, false);
                    if (Creature* c = GetMimiron())
                    {
                        if (c->AI()->GetData(1))
                            me->CastSpell(me, SPELL_EMERGENCY_MODE, true);
                        if (c->AI()->GetData(2))
                            me->CastSpell(me, SPELL_BERSERK, true);
                        c->AI()->SetData(0, 5);
                    }
                }
            }
        }
    }

    void UpdateAI(uint32 diff) override
    {
        if (!_fighting)
            return;

        _events.Update(diff);
        // before the casting guard: the windup facing task must tick while Spinning Up channels
        scheduler.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        switch (_events.ExecuteEvent())
        {
            case 0:
                break;
            case EVENT_SPELL_HEAT_WAVE:
                me->CastSpell(me, SPELL_HEAT_WAVE, true);
                _events.Repeat(10s);
                break;
            case EVENT_SPELL_ROCKET_STRIKE:
                me->CastSpell(me, _phase == 2 ? SPELL_ROCKET_STRIKE_SINGLE : SPELL_ROCKET_STRIKE_BOTH);
                _events.Repeat(20s);
                _events.ScheduleEvent(EVENT_REINSTALL_ROCKETS, 10s);
                break;
            case EVENT_REINSTALL_ROCKETS:
                if (Vehicle* vk = me->GetVehicleKit())
                {
                    for (uint8 i = 5; i <= 6; ++i)
                        if (Unit* rocket = vk->GetPassenger(i))
                            rocket->SetDisplayId(rocket->GetNativeDisplayId()); // restore the fired rocket's visual
                        else if (TempSummon* accessory = me->SummonCreature(NPC_ROCKET_VISUAL, me->GetPositionX(), me->GetPositionY(), me->GetPositionZ() + 4.0f, me->GetOrientation(), TEMPSUMMON_MANUAL_DESPAWN))
                            if (!me->HandleSpellClick(accessory, i))
                                accessory->UnSummon();
                }
                break;
            case EVENT_SPELL_RAPID_BURST:
                // 64840 parks a Burst Target where the player stands; the channel is aimed at it from SpellHit
                // so the damage cones hold one line instead of following the player around
                if (Player* p = SelectTargetFromPlayerList(80.0f))
                    DoCast(p, SPELL_SUMMON_BURST_TARGET);
                _events.Repeat(3600ms);
                break;
            case EVENT_HAND_PULSE:
                if (Player* p = SelectTargetFromPlayerList(80.0f))
                {
                    me->SetFacingToObject(p);
                    if (Unit* vb = me->GetVehicleBase())
                    {
                        vb->SendMeleeAttackStop();
                        // Keep the arms-deployed state so the model returns to it after the one-shot pulse animation
                        vb->SetUInt32Value(UNIT_NPC_EMOTESTATE, EMOTE_STATE_CUSTOM_SPELL_01);

                        if (!_leftArm)
                        {
                            vb->HandleEmoteCommand(EMOTE_ONESHOT_CUSTOM_SPELL_03);
                            me->CastSpell(p, SPELL_HAND_PULSE_R, false);
                        }
                        else
                        {
                            vb->HandleEmoteCommand(EMOTE_ONESHOT_CUSTOM_SPELL_04);
                            me->CastSpell(p, SPELL_HAND_PULSE_L, false);
                        }
                    }

                    _leftArm = !_leftArm;
                }
                _events.Repeat(1750ms);
                break;
            case EVENT_SPELL_SPINNING_UP:
                _events.Repeat(60s);
                // Sniffed: the target is parked on the DB Target from the cast until the barrage ends
                if (Creature* dbTarget = instance->GetCreature(DATA_MIMIRON_DB_TARGET))
                    me->SetTarget(dbTarget->GetGUID());

                // Phase 4: the beam is sent relative to the MK II, so the client must agree on its facing.
                // Push the current facing (SetInFront may have turned it silently) and keep it from turning
                // until the barrage ends; Spinning Up roots it, and root plus DisableRotate stops SetInFront.
                if (Unit* vehicle = me->GetVehicleBase())
                {
                    vehicle->SetFacingTo(vehicle->GetOrientation());
                    vehicle->DisableRotate(true);
                }
                FaceBarrageArc(me);
                // untargeted: conditions send EFFECT_0 to the DB Target (channel object, barrage
                // chain) and EFFECT_1 to the MK II (self-cast 66490 root+pacify for the barrage)
                me->CastSpell((Unit*)nullptr, SPELL_SPINNING_UP, true);
                // the DB Target moves ~42 degrees during the windup; track it or the barrage opens off the telegraph
                scheduler.Schedule(400ms, [this](TaskContext context)
                {
                    if (me->FindCurrentSpellBySpellId(SPELL_SPINNING_UP))
                    {
                        FaceBarrageArc(me);
                        context.Repeat();
                    }
                });
                if (Unit* vehicle = me->GetVehicleBase())
                {
                    vehicle->SetUInt32Value(UNIT_NPC_EMOTESTATE, EMOTE_STATE_CUSTOM_SPELL_01);
                    vehicle->HandleEmoteCommand(EMOTE_STATE_CUSTOM_SPELL_01);
                }
                _events.RescheduleEvent((_phase == 2 ? EVENT_SPELL_RAPID_BURST : EVENT_HAND_PULSE), 14s + 500ms);
                break;
            case EVENT_FLAME_SUPPRESSION_10:
                me->CastSpell(me, SPELL_FLAME_SUPPRESSANT_10yd, false);
                _events.Repeat(10s);
                break;
            case EVENT_FROST_BOMB:
                me->CastCustomSpell(SPELL_VX001_FROST_BOMB, SPELLVALUE_MAX_TARGETS, 1, (Unit*)nullptr, false);
                _events.Repeat(45s);
                break;
        }
    }

    void MoveInLineOfSight(Unit* /*mover*/) override {}

    void KilledUnit(Unit* who) override
    {
        if (who->IsPlayer())
            if (Creature* c = GetMimiron())
            {
                if (_phase == 2)
                {
                    c->AI()->Talk(SAY_VX001_SLAY);
                }
                else
                {
                    c->AI()->Talk(SAY_V07TRON_SLAY);
                }
            }
    }

    void EnterEvadeMode(EvadeReason why) override
    {
        if (_isEvading)
            return;
        _isEvading = true;

        me->RemoveAllAuras();
        me->ExitVehicle();
        _EnterEvadeMode();
        Reset();
        if (Creature* mimiron = GetMimiron())
            mimiron->AI()->EnterEvadeMode(why);

        _isEvading = false;
    }

    void PassengerBoarded(Unit* p, int8  /*seat*/, bool apply) override
    {
        if (p->GetEntry() == NPC_ROCKET_VISUAL && !apply)
            p->ToCreature()->DespawnOrUnsummon(8s);
    }

    void JustSummoned(Creature* summon) override
    {
        if (summon->GetEntry() == NPC_BURST_TARGET)
        {
            // 64840 has no usable duration, so the aim point is despawned by hand: sniffs put its
            // lifetime near 11s, which keeps three of them alive across a chain of volleys
            summon->DespawnOrUnsummon(11s);
            summon->CastSpell(me, SPELL_RAPID_BURST_TARGET_ME);
        }
    }

    void SpellHit(Unit* caster, SpellInfo const* spell) override
    {
        if (spell->Id == SPELL_SELF_REPAIR)
        {
            me->RemoveUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
            me->SetReactState(REACT_AGGRESSIVE);
        }
        else if (caster && spell->Id == SPELL_RAPID_BURST_TARGET_ME && !me->HasUnitState(UNIT_STATE_CASTING))
        {
            me->SetFacingToObject(caster);
            DoCast(caster, SPELL_RAPID_BURST, true);
        }
    }

private:
    InstanceScript* instance;
    EventMap _events;
    bool _isEvading;
    bool _fighting;
    bool _leftArm;
    uint8 _phase;
};

struct npc_ulduar_aerial_command_unit : public ScriptedAI
{
    npc_ulduar_aerial_command_unit(Creature* creature) : ScriptedAI(creature), _summons(me)
    {
        instance = me->GetInstanceScript();
        _isEvading = false;
        me->SetDisableGravity(true);
    }

    void Reset() override
    {
        _phase = 0;
        _isDefeated = false;
        _events.Reset();
        _summons.DespawnAll();
        me->SetHover(false);
        me->SetDisableGravity(true);
    }

    void AttackStart(Unit* who) override
    {
        if (_phase == 3)
            AttackStartCaster(who, 30.0f);
        else
            ScriptedAI::AttackStart(who);
    }

    void SetData(uint32 id, uint32 value) override
    {
        if (id == 1) // setting phase to start fighting
        {
            switch (value)
            {
                case 0:
                    _phase = 0;
                    _events.Reset();
                    break;
                case 3:
                    _phase = 3;
                    // Hover instead of disabled gravity: chase then keeps the ACU at
                    // HoverHeight above ground instead of dragging it to ground level.
                    me->SetDisableGravity(false);
                    me->SetHover(true);
                    me->RemoveUnitFlag(UNIT_FLAG_NOT_SELECTABLE);
                    me->SetImmuneToPC(false);
                    DoZoneInCombat();
                    _events.Reset();
                    _events.ScheduleEvent(EVENT_SUMMON_BOMB_BOT, 15s);
                    _events.ScheduleEvent(EVENT_SUMMON_ASSAULT_BOT, 1s);
                    _events.ScheduleEvent(EVENT_SUMMON_JUNK_BOT, 10s);
                    if (Creature* c = GetMimiron())
                        if (c->AI()->GetData(1))
                            _events.ScheduleEvent(EVENT_SUMMON_EMERGENCY_FIRE_BOTS, 0ms);
                    break;
                case 4:
                    me->SetReactState(REACT_AGGRESSIVE);
                    DoResetThreatList();
                    _phase = 4;
                    me->RemoveUnitFlag(UNIT_FLAG_NOT_SELECTABLE);
                    if (Unit* target = SelectTargetFromPlayerList(75.0f))
                        AttackStart(target);
                    DoZoneInCombat();
                    _events.Reset();
                    _events.ScheduleEvent(EVENT_SPELL_PLASMA_BALL, 0ms);
            }
        }
    }

    void DoAction(int32 param) override
    {
        switch (param)
        {
            case DO_DISABLE_AERIAL:
                me->CastStop();
                me->AttackStop();
                me->SetReactState(REACT_PASSIVE);
                // Raw flag removal first: MoveFall lands at ground + hover height, which would
                // keep the ACU airborne, and SetHover(false) would relocate it without a spline.
                // SetHover(false) afterwards is relocation-free and tells the client to stop
                // hovering, else it keeps floating the grounded unit back up
                me->RemoveUnitMovementFlag(MOVEMENTFLAG_HOVER);
                me->GetMotionMaster()->MoveFall();
                me->SetHover(false);
                _events.DelayEvents(23s);
                break;
            case DO_ENABLE_AERIAL:
                if (_isDefeated)
                    break;
                me->SetDisableGravity(true);
                // 16y: above hover height (15y) so SetHover does not relocate it further up
                me->GetMotionMaster()->MovePoint(0, me->GetPositionX(), me->GetPositionY(), me->GetPositionZ() + 16.0f);
                me->m_Events.AddEventAtOffset([&] {
                    me->SetDisableGravity(false);
                    me->SetHover(true);
                    me->SetReactState(REACT_AGGRESSIVE);
                }, 2s);
                break;
            case DO_DESPAWN_SUMMONS:
                _summons.DespawnAll();
                break;
        }
    }

    void DamageTaken(Unit*, uint32& damage, DamageEffectType, SpellSchoolMask) override
    {
        if (damage >= me->GetHealth() || me->GetHealth() < 15000)
        {
            damage = 0;
            if (_isDefeated)
                return;
            _isDefeated = true;
            me->SetReactState(REACT_PASSIVE);
            if (_phase == 3)
            {
                if (!me->HasUnitFlag(UNIT_FLAG_NOT_SELECTABLE))
                {
                    me->SetUnitFlag(UNIT_FLAG_NOT_SELECTABLE);
                    me->GetMotionMaster()->Clear();
                    me->StopMoving();
                    me->AttackStop();
                    me->SetReactState(REACT_PASSIVE);
                    SetData(1, 0);
                    me->InterruptNonMeleeSpells(false);
                    me->RemoveAllAurasExceptType(SPELL_AURA_CONTROL_VEHICLE);

                    me->SetDisableGravity(true);
                    me->GetMotionMaster()->MovePoint(0, 2744.65f, 2569.46f, 381.34f);

                    if (Creature* c = GetMimiron())
                        c->AI()->SetData(0, 3);
                }
            }
            else if (_phase == 4)
            {
                if (!me->HasUnitFlag(UNIT_FLAG_NON_ATTACKABLE))
                {
                    me->SetUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
                    me->InterruptNonMeleeSpells(false);
                    me->RemoveAllAurasExceptType(SPELL_AURA_CONTROL_VEHICLE);
                    me->CastSpell(me, SPELL_SELF_REPAIR, false);
                    if (Creature* c = GetMimiron())
                    {
                        if (c->AI()->GetData(1))
                            me->CastSpell(me, SPELL_EMERGENCY_MODE, true);
                        if (c->AI()->GetData(2))
                            me->CastSpell(me, SPELL_BERSERK, true);
                        c->AI()->SetData(0, 6);
                    }
                }
            }
        }
    }

    void UpdateAI(uint32 diff) override
    {
        if (me->HasUnitFlag(UNIT_FLAG_NOT_SELECTABLE))
            return;

        if (!UpdateVictim())
            return;

        _events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        switch (_events.ExecuteEvent())
        {
            case 0:
                break;
            case EVENT_SUMMON_BOMB_BOT:
                me->CastSpell(me, SPELL_SUMMON_BOMB_BOT, false);
                _events.Repeat(15s);
                break;
            case EVENT_SUMMON_ASSAULT_BOT:
                if (GameObject* pad = me->FindNearestGameObject(RAND(194742, 194746, 194745), 200.0f))
                    if (Creature* trigger = me->SummonCreature(NPC_BOT_SUMMON_TRIGGER, *pad, TEMPSUMMON_TIMED_DESPAWN, 15000))
                        trigger->AI()->DoAction(2);
                _events.Repeat(30s);
                break;
            case EVENT_SUMMON_JUNK_BOT:
                if (GameObject* pad = me->FindNearestGameObject(RAND(194741, 194744, 194747), 200.0f))
                    if (Creature* trigger = me->SummonCreature(NPC_BOT_SUMMON_TRIGGER, *pad, TEMPSUMMON_TIMED_DESPAWN, 15000))
                        trigger->AI()->DoAction(1);
                _events.Repeat(10s);
                break;
            case EVENT_SUMMON_EMERGENCY_FIRE_BOTS:
                {
                    uint32 ids[3] = {194740, 194743, 194748};
                    for( uint8 i = 0; i < 3; ++i )
                        if (GameObject* pad = me->FindNearestGameObject(ids[i], 200.0f))
                            if (Creature* trigger = me->SummonCreature(NPC_BOT_SUMMON_TRIGGER, *pad, TEMPSUMMON_MANUAL_DESPAWN))
                                trigger->AI()->DoAction(3);
                    _events.Repeat(45s);
                }
                break;
        }

        if (!me->HasAura(SPELL_MAGNETIC_CORE))
            DoSpellAttackIfReady(_phase == 3 ? SPELL_PLASMA_BALL_P1 : SPELL_PLASMA_BALL_P2);
    }

    void MoveInLineOfSight(Unit* /*mover*/) override {}

    void KilledUnit(Unit* who) override
    {
        if (who->IsPlayer())
            if (Creature* c = GetMimiron())
            {
                if (_phase == 3)
                {
                    c->AI()->Talk(SAY_AERIAL_SLAY);
                }
                else
                {
                    c->AI()->Talk(SAY_V07TRON_SLAY);
                }
            }
    }

    void EnterEvadeMode(EvadeReason why) override
    {
        if (_isEvading)
            return;
        _isEvading = true;

        me->RemoveAllAuras();
        me->ExitVehicle();
        _EnterEvadeMode();
        Reset();
        if (Creature* mimiron = GetMimiron())
            mimiron->AI()->EnterEvadeMode(why);

        _isEvading = false;
    }

    void JustSummoned(Creature* s) override
    {
        _summons.Summon(s);
        if (s->GetEntry() == NPC_BOMB_BOT)
            s->m_positionZ = 364.34f;
    }

    void SummonedCreatureDespawn(Creature* s) override
    {
        _summons.Despawn(s);
    }

    void SpellHit(Unit*  /*caster*/, SpellInfo const* spell) override
    {
        if (spell->Id == SPELL_SELF_REPAIR)
        {
            _isDefeated = false;
            me->RemoveUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
            me->SetReactState(REACT_AGGRESSIVE);
        }
    }

private:
    InstanceScript* instance;
    EventMap _events;
    SummonList _summons;
    bool _isEvading;
    bool _isDefeated;
    uint8 _phase;
};

struct npc_ulduar_proximity_mine : public ScriptedAI
{
    npc_ulduar_proximity_mine(Creature* creature) : ScriptedAI(creature)
    {
        _exploded = false;
        _timer = 2500;
        _timer2 = 35000;
    }

    void AttackStart(Unit* /*who*/) override {}
    void MoveInLineOfSight(Unit* /*who*/) override {}
    bool CanAIAttack(Unit const*  /*target*/) const override { return false; }

    // MoveInLineOfSight is checked every few yards, can't use it
    void UpdateAI(uint32 diff) override
    {
        if (_timer2 <= diff)
        {
            _timer2 = 35000;
            if (!_exploded)
            {
                _exploded = true;
                me->CastSpell(me, SPELL_MINE_EXPLOSION, false);
                me->DespawnOrUnsummon(2s);
            }
        }
        else
            _timer2 -= diff;

        if (_timer <= diff)
        {
            _timer = 500;
            if (!_exploded && SelectTargetFromPlayerList(1.9f))
            {
                _exploded = true;
                me->CastSpell(me, SPELL_MINE_EXPLOSION, false);
                me->DespawnOrUnsummon(2s);
            }
        }
        else
            _timer -= diff;
    }

private:
    bool _exploded;
    uint16 _timer;
    uint16 _timer2;
};

class spell_ulduar_mimiron_mine_explosion : public SpellScript
{
    PrepareSpellScript(spell_ulduar_mimiron_mine_explosion);

    void HandleDamage(SpellEffIndex /*effIndex*/)
    {
        if (GetHitPlayer())
            if (InstanceScript* instance = GetCaster()->GetInstanceScript())
                if (Creature* mimi = instance->GetCreature(BOSS_MIMIRON))
                    mimi->AI()->SetData(0, 11);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_ulduar_mimiron_mine_explosion::HandleDamage, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
    }
};

// 64402, 65034 - Rocket Strike
class spell_mimiron_rocket_strike : public SpellScript
{
    PrepareSpellScript(spell_mimiron_rocket_strike);

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        if (targets.empty())
            return;

        // The single-rocket cast picks just one of the two mounted rockets; the "both" cast keeps both.
        if (GetSpellInfo()->Id == SPELL_ROCKET_STRIKE_SINGLE && GetCaster()->IsVehicle())
            if (Unit* rocket = GetCaster()->GetVehicleKit()->GetPassenger(urand(5, 6)))
            {
                targets.clear();
                targets.push_back(rocket);
            }
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        // The fired rocket resolves its own impact target, keeping VX-001 as the original caster for credit.
        GetHitUnit()->CastSpell((Unit*)nullptr, SPELL_ROCKET_STRIKE_TARGET, TRIGGERED_FULL_MASK, nullptr, nullptr, GetCaster()->GetGUID());
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_mimiron_rocket_strike::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENTRY);
        OnEffectHitTarget += SpellEffectFn(spell_mimiron_rocket_strike::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 63681 - Rocket Strike
class spell_mimiron_rocket_strike_target_select : public SpellScript
{
    PrepareSpellScript(spell_mimiron_rocket_strike_target_select);

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        targets.remove_if([](WorldObject* target) { return !target->IsPlayer(); });
        if (targets.empty())
            return;

        WorldObject* target = Acore::Containers::SelectRandomContainerElement(targets);

        // Prefer players out of melee range; only strike someone within 15y if nobody is further out (patch 3.1.3).
        targets.remove_if(Acore::AllWorldObjectsInRange(GetCaster(), 15.0f));

        if (!targets.empty())
            target = Acore::Containers::SelectRandomContainerElement(targets);

        targets.clear();
        targets.push_back(target);
    }

    void HandleScript(SpellEffIndex /*effIndex*/)
    {
        // Spawn the strike trigger now, so its warning visual and 5s fuse run while the missile is still to come.
        // The rocket fires the missile later, timed to land as the fuse expires (see npc_ulduar_mimiron_rocket).
        if (Creature* rocket = GetCaster()->ToCreature())
            if (Creature* trigger = rocket->SummonCreature(NPC_ROCKET_STRIKE_N, *GetHitUnit(), TEMPSUMMON_TIMED_DESPAWN, 6000))
            {
                rocket->AI()->SetGUID(trigger->GetGUID(), 0);
                rocket->AI()->SetGUID(GetHitUnit()->GetGUID(), 1);
            }
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_mimiron_rocket_strike_target_select::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_mimiron_rocket_strike_target_select::HandleScript, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

struct npc_ulduar_mimiron_rocket : public NullCreatureAI
{
    npc_ulduar_mimiron_rocket(Creature* creature) : NullCreatureAI(creature) {}

    void InitializeAI() override
    {
        if (!me->isDead())
            Reset();
    }

    void Reset() override
    {
        me->SetCanFly(true);
        me->AddUnitMovementFlag(MOVEMENTFLAG_FLYING);
        me->AddUnitState(UNIT_STATE_NO_ENVIRONMENT_UPD);
    }

    void SetGUID(ObjectGuid const& guid, int32 id) override
    {
        if (id == 0)
        {
            _strikeTrigger = guid;
            // Delay the shot so the 63036 missile (7 yd/s client-side) lands as the strike trigger's 5s fuse expires.
            _travelMs = 0;
            if (Creature* trigger = ObjectAccessor::GetCreature(*me, guid))
                _travelMs = uint32(me->GetExactDist(trigger) / 7.0f * 1000.0f);
            _events.RescheduleEvent(EVENT_ROCKET_FIRE, Milliseconds(_travelMs < 5000 ? 5000 - _travelMs : 0));
        }
        else
            _strikeVictim = guid;
    }

    ObjectGuid GetGUID(int32 /*id*/) const override
    {
        return _strikeTrigger;
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);
        if (_events.ExecuteEvent() == EVENT_ROCKET_FIRE)
        {
            if (Unit* victim = ObjectAccessor::GetUnit(*me, _strikeVictim))
                me->CastSpell(victim, SPELL_SUMMON_ROCKET_STRIKE, true);
            if (Creature* trigger = ObjectAccessor::GetCreature(*me, _strikeTrigger))
                trigger->AI()->SetData(0, _travelMs);
            me->SetDisplayId(11686); // hide the spent rocket until it is reloaded
        }
    }

private:
    EventMap _events;
    ObjectGuid _strikeTrigger;
    ObjectGuid _strikeVictim;
    uint32 _travelMs = 0;
};

// 63036 - Summon Rocket Strike
class spell_mimiron_summon_rocket_strike : public SpellScript
{
    PrepareSpellScript(spell_mimiron_summon_rocket_strike);

    void SetDest(SpellDestination& dest)
    {
        // Land on the pre-spawned strike trigger, not on the target's current position.
        if (Creature* rocket = GetCaster()->ToCreature())
            if (Creature* trigger = ObjectAccessor::GetCreature(*rocket, rocket->AI()->GetGUID()))
                dest.Relocate(*trigger);
    }

    void PreventSummon(SpellEffIndex effIndex)
    {
        // The strike trigger is pre-spawned on target selection; this cast only provides the missile visual.
        PreventHitDefaultEffect(effIndex);
    }

    void Register() override
    {
        OnDestinationTargetSelect += SpellDestinationTargetSelectFn(spell_mimiron_summon_rocket_strike::SetDest, EFFECT_0, TARGET_DEST_TARGET_ENEMY);
        OnEffectHit += SpellEffectFn(spell_mimiron_summon_rocket_strike::PreventSummon, EFFECT_0, SPELL_EFFECT_SUMMON);
    }
};

struct npc_ulduar_bot_summon_trigger : public NullCreatureAI
{
    npc_ulduar_bot_summon_trigger(Creature* creature) : NullCreatureAI(creature) { }

    void Reset() override
    {
        _timer = 8000;
        _option = 0;
    }

    void DoAction(int32 param) override
    {
        switch (param)
        {
            case 1:
                me->CastSpell(me, SPELL_BEAM_GREEN, true);
                _option = 1;
                break;
            case 2:
                me->CastSpell(me, SPELL_BEAM_YELLOW, true);
                _option = 2;
                break;
            case 3:
                me->CastSpell(me, SPELL_BEAM_BLUE, true);
                _option = 3;
                break;
        }
    }

    void UpdateAI(uint32 diff) override
    {
        if (_timer <= diff)
        {
            uint32 option_npcid[3] = {NPC_JUNK_BOT, NPC_ASSAULT_BOT, NPC_EMERGENCY_FIRE_BOT};
            InstanceScript* instance = me->GetInstanceScript();
            if (Creature* ACU = GetACU()) // ACU summons for easy removing
                if (Creature* bot = ACU->SummonCreature( option_npcid[_option - 1], *me, TEMPSUMMON_CORPSE_TIMED_DESPAWN, 25000))
                {
                    if (_option < 3)
                        bot->SetInCombatWithZone();
                    if (Creature* m = GetMimiron())
                        if (m->AI()->GetData(1)) // hardmode
                            bot->CastSpell(bot, SPELL_EMERGENCY_MODE, true);
                }

            me->DespawnOrUnsummon(500ms);
            _timer = 99999;
        }
        else
            _timer -= diff;
    }

private:
    uint32 _timer;
    uint8 _option;
};

// 64444 - Magnetic Core Summon
class spell_mimiron_magnetic_core_summon : public SpellScript
{
    PrepareSpellScript(spell_mimiron_magnetic_core_summon);

    void ModDest(SpellDestination& dest)
    {
        dest._position.m_positionZ = GetCaster()->GetMap()->GetHeight(dest._position);
    }

    void Register() override
    {
        OnDestinationTargetSelect += SpellDestinationTargetSelectFn(spell_mimiron_magnetic_core_summon::ModDest, EFFECT_0, TARGET_DEST_NEARBY_ENTRY);
    }
};

// 64436 - Magnetic Core (aura)
class spell_mimiron_magnetic_core_aura : public AuraScript
{
    PrepareAuraScript(spell_mimiron_magnetic_core_aura);

    bool Validate(SpellInfo const* /*spell*/) override
    {
        return ValidateSpellInfo({ SPELL_MAGNETIC_CORE_VISUAL });
    }

    void OnApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (Creature* target = GetTarget()->ToCreature())
        {
            target->AI()->DoAction(DO_DISABLE_AERIAL);
            target->CastSpell(target, SPELL_MAGNETIC_CORE_VISUAL, true);
        }
    }

    void OnRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (Creature* target = GetTarget()->ToCreature())
        {
            target->AI()->DoAction(DO_ENABLE_AERIAL);
            target->RemoveAurasDueToSpell(SPELL_MAGNETIC_CORE_VISUAL);
        }
    }

    void OnRemoveSelf(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (TempSummon* summ = GetTarget()->ToTempSummon())
            summ->DespawnOrUnsummon();
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_mimiron_magnetic_core_aura::OnApply, EFFECT_1, SPELL_AURA_MOD_DAMAGE_PERCENT_TAKEN, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_mimiron_magnetic_core_aura::OnRemove, EFFECT_1, SPELL_AURA_MOD_DAMAGE_PERCENT_TAKEN, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_mimiron_magnetic_core_aura::OnRemoveSelf, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

class spell_mimiron_rapid_burst_aura : public AuraScript
{
    PrepareAuraScript(spell_mimiron_rapid_burst_aura);

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo(
            {
                SPELL_RAPID_BURST_DAMAGE_1,
                SPELL_RAPID_BURST_DAMAGE_2,
            });
    }

    void HandleEffectPeriodic(AuraEffect const* aurEff)
    {
        if (Unit* caster = GetCaster())
        {
            // The first tick of every volley fires 63387; the two barrels alternate from there
            uint32 id = (aurEff->GetTickNumber() % 2) ? SPELL_RAPID_BURST_DAMAGE_1 : SPELL_RAPID_BURST_DAMAGE_2;
            caster->CastSpell((Unit*)nullptr, id, true);
        }
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_mimiron_rapid_burst_aura::HandleEffectPeriodic, EFFECT_1, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// The beams themselves come from the spell chain: effect 2 links 63300, which triggers 63297 and
// 64042 every 100ms on its own. All this script owns is where the caster is pointing.
class spell_mimiron_p3wx2_laser_barrage_aura : public AuraScript
{
    PrepareAuraScript(spell_mimiron_p3wx2_laser_barrage_aura);

    void HandleEffectApply(AuraEffect const*   /*aurEff*/, AuraEffectHandleModes   /*mode*/)
    {
        if (Unit* caster = GetCaster())
            FaceBarrageArc(caster);
    }

    void HandleEffectPeriodic(AuraEffect const*   /*aurEff*/)
    {
        if (Unit* caster = GetCaster())
            FaceBarrageArc(caster);
    }

    void HandleEffectRemove(AuraEffect const*   /*aurEff*/, AuraEffectHandleModes   /*mode*/)
    {
        if (Unit* caster = GetCaster())
        {
            caster->SetTarget(ObjectGuid::Empty);
            if (Unit* vehicle = caster->GetVehicleBase())
                vehicle->DisableRotate(false);
        }
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_mimiron_p3wx2_laser_barrage_aura::HandleEffectApply, EFFECT_1, SPELL_AURA_PERIODIC_TRIGGER_SPELL, AURA_EFFECT_HANDLE_REAL);
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_mimiron_p3wx2_laser_barrage_aura::HandleEffectPeriodic, EFFECT_1, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
        AfterEffectRemove += AuraEffectApplyFn(spell_mimiron_p3wx2_laser_barrage_aura::HandleEffectRemove, EFFECT_1, SPELL_AURA_PERIODIC_TRIGGER_SPELL, AURA_EFFECT_HANDLE_REAL);
    }
};

class go_ulduar_do_not_push_this_button : public GameObjectScript
{
public:
    go_ulduar_do_not_push_this_button() : GameObjectScript("go_ulduar_do_not_push_this_button") { }

    bool OnGossipHello(Player* player, GameObject* go) override
    {
        if (!player || !go)
            return true;

        if (InstanceScript* instance = go->GetInstanceScript())
        {
            if (instance->GetBossState(BOSS_MIMIRON) != NOT_STARTED)
                return false;

            if (Creature* c = instance->GetCreature(BOSS_MIMIRON))
            {
                c->AI()->SetData(0, 7);
                c->AI()->AttackStart(player);
            }
        }

        return false;
    }
};

struct npc_ulduar_flames_initial : public NullCreatureAI
{
    npc_ulduar_flames_initial(Creature* creature) : NullCreatureAI(creature)
    {
        _createTime = GameTime::GetGameTime().count();
        _events.Reset();
        _events.ScheduleEvent(EVENT_FLAMES_SPREAD, 5750ms);
        if (boss_mimiron* mimironAI = GetMimironAI())
            if (mimironAI->GetActiveFlameCount() < MIMIRON_MAX_ACTIVE_FLAMES)
                if (Creature* flame = me->SummonCreature(NPC_FLAMES_SPREAD, me->GetPositionX(), me->GetPositionY(), 364.32f, 0.0f))
                {
                    _flameList.push_back(flame->GetGUID());
                    mimironAI->RegisterFlame(flame->GetGUID());
                    flame->CastSpell(flame, SPELL_FLAMES_AURA, true);
                }
    }

    void DoAction(int32 action) override
    {
        if (action == DO_DESPAWN_SUMMONS)
            RemoveAll();
    }

    void SpreadFlame(float x, float y)
    {
        if (boss_mimiron* mimironAI = GetMimironAI())
            if (mimironAI->GetActiveFlameCount() < MIMIRON_MAX_ACTIVE_FLAMES)
                if (Creature* flame = me->SummonCreature(NPC_FLAMES_SPREAD, x, y, 364.32f, 0.0f))
                {
                    if (Creature* c = me->FindNearestCreature(NPC_FLAMES_SPREAD, 10.0f))
                        if (c->GetExactDist2d(flame->GetPositionX(), flame->GetPositionY()) <= 4.0f)
                        {
                            flame->DespawnOrUnsummon();
                            return;
                        }

                    _flameList.push_back(flame->GetGUID());
                    mimironAI->RegisterFlame(flame->GetGUID());
                    flame->CastSpell(flame, SPELL_FLAMES_AURA, true);
                }
    }

    void RemoveFlame(ObjectGuid guid)
    {
        _flameList.remove(guid);
        if (boss_mimiron* mimironAI = GetMimironAI())
            mimironAI->UnregisterFlame(guid);
    }

    void RemoveAll()
    {
        if (boss_mimiron* mimironAI = GetMimironAI())
            for (ObjectGuid const& guid : _flameList)
                mimironAI->UnregisterFlame(guid);

        for (ObjectGuid const& guid : _flameList)
            if (Creature* c = ObjectAccessor::GetCreature(*me, guid))
                c->DespawnOrUnsummon();
        _flameList.clear();
        me->DespawnOrUnsummon();
    }

    void UpdateAI(uint32 diff) override
    {
        if (InstanceScript* instance = me->GetInstanceScript())
            if (instance->GetBossState(BOSS_MIMIRON) != IN_PROGRESS)
            {
                RemoveAll();
                return;
            }

        _events.Update(diff);

        switch (_events.ExecuteEvent())
        {
            case 0:
                break;
            case EVENT_FLAMES_SPREAD:
                {
                    if (_flameList.empty())
                    {
                        me->DespawnOrUnsummon();
                        return;
                    }

                    if (InstanceScript* instance = me->GetInstanceScript())
                        if (Creature* mimiron = GetMimiron())
                            if (_createTime < mimiron->AI()->GetData(10))
                                break;

                    Creature* last = ObjectAccessor::GetCreature(*me, _flameList.back());
                    if (last)
                    {
                        float prevdist = 100.0f;
                        Player* target = nullptr;

                        Map::PlayerList const& pl = me->GetMap()->GetPlayers();
                        for( Map::PlayerList::const_iterator itr = pl.begin(); itr != pl.end(); ++itr )
                            if (Player* plr = itr->GetSource())
                                if (plr->IsAlive() && plr->GetExactDist2d(last) < prevdist && !plr->IsGameMaster())
                                {
                                    target = plr;
                                    prevdist = plr->GetExactDist2d(last);
                                }

                        if (target && prevdist >= 4.0f) // no need to spread when player is standing in fire, check distance
                        {
                            float angle = last->GetAngle(target->GetPositionX(), target->GetPositionY()) - M_PI / 8 + rand_norm() * 2 * M_PI / 8;
                            SpreadFlame(last->GetPositionX() + 7.0f * cos(angle), last->GetPositionY() + 7.0f * std::sin(angle));
                        }
                    }

                    _events.Repeat(5750ms);
                }
                break;
        }
    }

private:
    boss_mimiron* GetMimironAI() const
    {
        if (InstanceScript* instance = me->GetInstanceScript())
            if (Creature* mimiron = instance->GetCreature(BOSS_MIMIRON))
                return CAST_AI(boss_mimiron, mimiron->AI());
        return nullptr;
    }

    GuidList _flameList;
    EventMap _events;
    uint32 _createTime;
};

struct npc_ulduar_flames_spread : public NullCreatureAI
{
    npc_ulduar_flames_spread(Creature* creature) : NullCreatureAI(creature) {}

    void SpellHit(Unit*  /*caster*/, SpellInfo const* spell) override
    {
        switch (spell->Id)
        {
            case SPELL_FROST_BOMB_EXPLOSION_10:
            case SPELL_FROST_BOMB_EXPLOSION_25:
            case SPELL_FLAME_SUPPRESSANT_10yd:
            case SPELL_FLAME_SUPPRESSANT_50000yd:
            case SPELL_WATER_SPRAY:
                {
                    if (me->IsSummon())
                        if (Unit* summoner = me->ToTempSummon()->GetSummonerUnit())
                            if (Creature* c = summoner->ToCreature())
                                if (c->AI())
                                    CAST_AI(npc_ulduar_flames_initial, c->AI())->RemoveFlame(me->GetGUID());

                    me->RemoveAllAuras();
                    me->DespawnOrUnsummon(2500ms);
                }
                break;
            case SPELL_VX001_FROST_BOMB:
                me->CastSpell(me, SPELL_SUMMON_FROST_BOMB, true);
                break;
        }
    }
};

struct npc_ulduar_emergency_fire_bot : public ScriptedAI
{
    npc_ulduar_emergency_fire_bot(Creature* creature) : ScriptedAI(creature)
    {
        _events.Reset();
        _events.ScheduleEvent(EVENT_EMERGENCY_BOT_CHECK, 1s);
    }

    void MoveInLineOfSight(Unit*) override {}
    void AttackStart(Unit*) override {}

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type == POINT_MOTION_TYPE && id == 1)
            _events.ScheduleEvent(EVENT_EMERGENCY_BOT_ATTACK, 0ms);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);
        switch (_events.ExecuteEvent())
        {
            case 0:
                break;
            case EVENT_EMERGENCY_BOT_CHECK:
                _events.Repeat(15s);
                if (Creature* flame = me->FindNearestCreature(NPC_FLAMES_SPREAD, 150.0f, true))
                {
                    me->SetOrientation(me->GetAngle(flame->GetPositionX(), flame->GetPositionY()));
                    float dist = me->GetExactDist2d(flame);
                    if (dist <= 5.0f)
                        _events.ScheduleEvent(EVENT_EMERGENCY_BOT_ATTACK, 0ms);
                    else
                        me->GetMotionMaster()->MovePoint(1, me->GetPositionX() + (dist - 5.0f)*cos(me->GetOrientation()), me->GetPositionY() + (dist - 5.0f)*sin(me->GetOrientation()), 364.32f);
                }
                break;
            case EVENT_EMERGENCY_BOT_ATTACK:
                me->CastSpell((Unit*)nullptr, SPELL_WATER_SPRAY, false);
                _events.RescheduleEvent(EVENT_EMERGENCY_BOT_CHECK, 5s);
                break;
        }
    }

private:
    EventMap _events;
};

struct npc_ulduar_rocket_strike_trigger : public NullCreatureAI
{
    npc_ulduar_rocket_strike_trigger(Creature* creature) : NullCreatureAI(creature) {}

    void InitializeAI() override
    {
        me->CastSpell(me, SPELL_ROCKET_STRIKE_AURA, true);
        me->DespawnOrUnsummon(6s);
    }

    void SetData(uint32 /*id*/, uint32 value) override
    {
        // Detonate in sync with the incoming missile; the 64064 tick is suppressed (spell_mimiron_rocket_strike_aura).
        _events.ScheduleEvent(1, Milliseconds(value));
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);
        if (_events.ExecuteEvent() == 1)
            me->CastSpell(me, SPELL_ROCKET_STRIKE_DAMAGE, true);
    }

    void SpellHitTarget(Unit* target, SpellInfo const* spell) override
    {
        if (!target || !spell)
            return;
        if (spell->Id == SPELL_ROCKET_STRIKE_DAMAGE)
        {
            if (target->GetEntry() == NPC_ASSAULT_BOT)
                me->CastSpell(me, 65040, true); // achievement Not-So-Friendly Fire
            else if (target->IsPlayer())
                if (InstanceScript* instance = me->GetInstanceScript())
                    if (Creature* c = GetMimiron())
                        c->AI()->SetData(0, 13);
        }
    }

private:
    EventMap _events;
};

// 64064 - Rocket Strike
class spell_mimiron_rocket_strike_aura : public AuraScript
{
    PrepareAuraScript(spell_mimiron_rocket_strike_aura);

    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        // No fuse tick: the strike trigger detonates in sync with the missile impact (npc_ulduar_rocket_strike_trigger).
        PreventDefaultAction();
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_mimiron_rocket_strike_aura::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
    }
};

class achievement_mimiron_firefighter : public AchievementCriteriaScript
{
public:
    achievement_mimiron_firefighter() : AchievementCriteriaScript("achievement_mimiron_firefighter") {}

    bool OnCheck(Player*  /*player*/, Unit* target, uint32 /*criteria_id*/) override
    {
        return target && target->GetEntry() == NPC_MIMIRON && target->IsCreature() && target->ToCreature()->AI()->GetData(1);
    }
};

class achievement_mimiron_set_up_us_the_bomb_11 : public AchievementCriteriaScript
{
public:
    achievement_mimiron_set_up_us_the_bomb_11() : AchievementCriteriaScript("achievement_mimiron_set_up_us_the_bomb_11") {}

    bool OnCheck(Player*  /*player*/, Unit* target, uint32 /*criteria_id*/) override
    {
        return target && target->GetEntry() == NPC_MIMIRON && target->IsCreature() && !target->ToCreature()->AI()->GetData(11);
    }
};

class achievement_mimiron_set_up_us_the_bomb_12 : public AchievementCriteriaScript
{
public:
    achievement_mimiron_set_up_us_the_bomb_12() : AchievementCriteriaScript("achievement_mimiron_set_up_us_the_bomb_12") {}

    bool OnCheck(Player*  /*player*/, Unit* target, uint32 /*criteria_id*/) override
    {
        return target && target->GetEntry() == NPC_MIMIRON && target->IsCreature() && !target->ToCreature()->AI()->GetData(12);
    }
};

class achievement_mimiron_set_up_us_the_bomb_13 : public AchievementCriteriaScript
{
public:
    achievement_mimiron_set_up_us_the_bomb_13() : AchievementCriteriaScript("achievement_mimiron_set_up_us_the_bomb_13") {}

    bool OnCheck(Player*  /*player*/, Unit* target, uint32 /*criteria_id*/) override
    {
        return target && target->GetEntry() == NPC_MIMIRON && target->IsCreature() && !target->ToCreature()->AI()->GetData(13);
    }
};

void AddSC_boss_mimiron()
{
    RegisterUlduarCreatureAI(boss_mimiron);
    RegisterUlduarCreatureAI(npc_ulduar_leviathan_mkii);
    RegisterUlduarCreatureAI(npc_ulduar_vx001);
    RegisterUlduarCreatureAI(npc_ulduar_aerial_command_unit);

    RegisterUlduarCreatureAI(npc_ulduar_proximity_mine);
    RegisterUlduarCreatureAI(npc_ulduar_mimiron_rocket);
    RegisterUlduarCreatureAI(npc_ulduar_bot_summon_trigger);
    RegisterSpellScript(spell_mimiron_magnetic_core_summon);
    RegisterSpellScript(spell_mimiron_magnetic_core_aura);
    RegisterSpellScript(spell_mimiron_rapid_burst_aura);
    RegisterSpellScript(spell_mimiron_p3wx2_laser_barrage_aura);
    RegisterSpellScript(spell_ulduar_mimiron_mine_explosion);
    RegisterSpellScript(spell_mimiron_rocket_strike);
    RegisterSpellScript(spell_mimiron_rocket_strike_target_select);
    RegisterSpellScript(spell_mimiron_summon_rocket_strike);
    RegisterSpellScript(spell_mimiron_rocket_strike_aura);
    new go_ulduar_do_not_push_this_button();
    RegisterUlduarCreatureAI(npc_ulduar_flames_initial);
    RegisterUlduarCreatureAI(npc_ulduar_flames_spread);
    RegisterUlduarCreatureAI(npc_ulduar_emergency_fire_bot);
    RegisterUlduarCreatureAI(npc_ulduar_rocket_strike_trigger);

    new achievement_mimiron_firefighter();
    new achievement_mimiron_set_up_us_the_bomb_11();
    new achievement_mimiron_set_up_us_the_bomb_12();
    new achievement_mimiron_set_up_us_the_bomb_13();
}
