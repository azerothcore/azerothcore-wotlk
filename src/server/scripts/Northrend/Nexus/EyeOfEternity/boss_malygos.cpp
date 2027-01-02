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

#include "CombatAI.h"
#include "Containers.h"
#include "CreatureScript.h"
#include "GameObjectAI.h"
#include "GameObjectScript.h"
#include "MoveSplineInit.h"
#include "PassiveAI.h"
#include "Player.h"
#include "Random.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "Spell.h"
#include "SpellInfo.h"
#include "SpellScript.h"
#include "SpellScriptLoader.h"
#include "Vehicle.h"
#include "eye_of_eternity.h"
#include <algorithm>
#include <array>

enum MovementInformPoints
{
    MI_POINT_INTRO_PORTAL,
    MI_POINT_INTRO_CENTER_AIR,
    MI_POINT_INTRO_LAND,
    MI_POINT_VORTEX_TAKEOFF,
    MI_POINT_VORTEX_CENTER,
    MI_POINT_VORTEX_LAND,

    MI_POINT_RISE_PH_2,
    MI_POINT_CENTER_AIR_PH_2,
    MI_POINT_CIRCLE_OUTSIDE_PH_2,
    MI_POINT_APPROACH_PLAYER_PH_2,
    MI_POINT_SURGE_OF_POWER_CENTER,

    MI_POINT_START_PH_3,
    MI_POINT_PH_3_FIGHT_POSITION,
};

enum MalygosSpells
{
    SPELL_BERSERK                       = 64238,
    SPELL_ARCANE_BREATH                 = 56272,
    SPELL_ARCANE_STORM                  = 61693,
    SPELL_PH3_ARCANE_STORM              = 57459,
    SPELL_SUMMON_POWER_SPARK            = 56140,

    SPELL_VORTEX_1                      = 56237,
    SPELL_VORTEX_VISUAL                 = 55873,
    SPELL_VORTEX_DUMMY                  = 56105,
    SPELL_VORTEX_TELEPORT               = 73040,
    SPELL_VORTEX_CONTROL_VEHICLE_10_1   = 55853,
    SPELL_VORTEX_CONTROL_VEHICLE_10_2   = 56263,
    SPELL_VORTEX_CONTROL_VEHICLE_25_1   = 61071,
    SPELL_VORTEX_CONTROL_VEHICLE_25_2   = 61072,
    SPELL_VORTEX_CONTROL_VEHICLE_25_3   = 61073,
    SPELL_VORTEX_CONTROL_VEHICLE_25_4   = 61074,
    SPELL_VORTEX_CONTROL_VEHICLE_25_5   = 61075,

    SPELL_ARCANE_OVERLOAD               = 56430,
    SPELL_ARCANE_OVERLOAD_SUMMON        = 56429,
    SPELL_ARCANE_OVERLOAD_AURA          = 56432,
    SPELL_ARCANE_OVERLOAD_DMG           = 56431,
    SPELL_ARCANE_OVERLOAD_SIZE          = 56435,
    SPELL_ARCANE_OVERLOAD_PROTECTION    = 56438,

    SPELL_SURGE_OF_POWER                = 56505,
    SPELL_SURGE_OF_POWER_DMG            = 56548,

    SPELL_DESTROY_PLATFORM_CHANNEL      = 58842,
    SPELL_DESTROY_PLATFORM_EFFECT       = 59099,
    SPELL_DESTROY_PLATFORM_VISUAL       = 59084,

    SPELL_CLEAR_ALL_DEBUFFS             = 34098,
    SPELL_IMMUNE_CURSES                 = 64515,

    SPELL_ARCANE_PULSE                  = 57432,
    SPELL_PH3_SURGE_OF_POWER            = 57407,
    SPELL_PH3_SURGE_OF_POWER_25         = 60936,
    SPELL_SURGE_OF_POWER_WARN_SELECTOR_25 = 60939,

    SPELL_RIDE_RED_DRAGON_BUDDY         = 56071,
    SPELL_SKYTALON_FLIGHT               = 60534,
    SPELL_GEAR_SCALING                  = 66668,

    SPELL_STATIC_FIELD_MAIN             = 57430,
    SPELL_STATIC_FIELD_SUMMON           = 57431,
    SPELL_STATIC_FIELD_AURA             = 57428,
    SPELL_STATIC_FIELD_DAMAGE           = 57429,
};

enum MalygosEvents
{
    EVENT_INTRO_MOVE_CENTER = 1,
    EVENT_INTRO_LAND,
    EVENT_START_FIGHT,
    EVENT_HIDE_IRIS,
    EVENT_BERSERK,

    // Phase 1:
    EVENT_SPELL_ARCANE_BREATH,
    EVENT_SPELL_ARCANE_STORM,
    EVENT_SUMMON_POWER_SPARK,
    EVENT_START_VORTEX_0,
    EVENT_VORTEX_FLY_TO_CENTER,
    EVENT_START_VORTEX_REAL,
    EVENT_VORTEX_SEAT_PLAYERS,
    EVENT_VORTEX_DROP_PLAYERS,
    EVENT_VORTEX_LAND_0,
    EVENT_VORTEX_LAND_1,
    EVENT_VORTEX_UNLOCK_HEALTH_CHECK,
    EVENT_VORTEX_RESUME_POWER_SPARKS,

    // Phase 2:
    EVENT_START_PHASE_2,
    EVENT_START_PHASE_2_FLY_TO_CENTER,
    EVENT_START_PHASE_2_MOVE_TO_SIDE,
    EVENT_PHASE_2_NOT_SELECTABLE,
    EVENT_PHASE_2_APPROACH_PLAYER,
    EVENT_CHECK_TRASH_DEAD,
    EVENT_END_PHASE_2,
    EVENT_CLEAR_TARGET,

    EVENT_SPELL_ARCANE_OVERLOAD,
    //EVENT_SPELL_ARCANE_STORM,
    EVENT_RESUME_FLYING_CIRCLES_PH_2,
    EVENT_MOVE_TO_SURGE_OF_POWER,
    EVENT_SPELL_SURGE_OF_POWER,

    // Phase 3:
    EVENT_DESTROY_PLATFORM_0,
    EVENT_MOVE_TO_PHASE_3_POSITION,
    EVENT_ROOT_PHASE_3,
    EVENT_START_PHASE_3,
    EVENT_SPELL_ARCANE_PULSE,
    EVENT_SPELL_STATIC_FIELD,
    EVENT_SPELL_PH3_SURGE_OF_POWER,

    // Trash:
    EVENT_TELEPORT_VISUAL,
    EVENT_SCION_OF_ETERNITY_ARCANE_BARRAGE,
    EVENT_NEXUS_LORD_ARCANE_SHOCK,
    EVENT_NEXUS_LORD_HASTE,
    EVENT_DISK_SCION_LOOP,
    EVENT_DISK_NEXUS_LORD_DESCEND,
    EVENT_DISK_NEXUS_LORD_ARRIVED,
};

enum Texts
{
    SAY_INTRO = 0,
    SAY_PHASE_1,
    SAY_DEEP_BREATH,
    SAY_SLAY_P1,
    SAY_END_P1,
    SAY_PHASE_2, // unused, he never says it
    SAY_ANTIMAGIC_SHELL,
    SAY_MAGIC_BLAST,
    SAY_SLAY_P2,
    SAY_END_P2,
    SAY_INTRO_PHASE_3,
    SAY_PHASE_3,
    EMOTE_SURGE_OF_POWER_WARNING_P2,
    SAY_SURGE_OF_POWER, // unused, he never says it
    SAY_BUFFED_BY_SPARK,
    SAY_SLAY_P3,
    SAY_SPELL_CASTING_P3,
    SAY_DEATH,
    EMOTE_SURGE_OF_POWER_WARNING_P3,
    EMOTE_BERSERK,

    EMOTE_POWER_SPARK     = 0,

    SAY_ALEXSTRASZA_ONE   = 0,
    SAY_ALEXSTRASZA_TWO   = 1,
    SAY_ALEXSTRASZA_THREE = 2,
    SAY_ALEXSTRASZA_FOUR  = 3,
};

enum MalygosData
{
    DATA_FIRST_SURGE_TARGET_GUID = 14,
    NUM_MAX_SURGE_TARGETS        = 3,
    NUM_VORTEX_SEATS             = 5,
    DATA_NEXUS_LORD_DISK_PATH    = 15,
    DATA_SCION_DISK_PATH         = 16,
};

enum Phases
{
    PHASE_NONE = 0,
    PHASE_ONE,
    PHASE_TWO,
    PHASE_THREE
};

// Each spell seats its caster on one Vortex (conditions bind it to the spawn); five seats per Vortex
std::array<uint32, 2> const VortexControlVehicleSpells10 =
{
    SPELL_VORTEX_CONTROL_VEHICLE_10_1, SPELL_VORTEX_CONTROL_VEHICLE_10_2
};

std::array<uint32, 5> const VortexControlVehicleSpells25 =
{
    SPELL_VORTEX_CONTROL_VEHICLE_25_1, SPELL_VORTEX_CONTROL_VEHICLE_25_2, SPELL_VORTEX_CONTROL_VEHICLE_25_3,
    SPELL_VORTEX_CONTROL_VEHICLE_25_4, SPELL_VORTEX_CONTROL_VEHICLE_25_5
};

#define MAX_NEXUS_LORDS                 DUNGEON_MODE(2, 4)
#define MAX_SCIONS_OF_ETERNITY          DUNGEON_MODE(4, 8)

enum MalygosLightOverrides
{
    LIGHT_GET_DEFAULT_FOR_MAP        = 0,
    LIGHT_OBSCURE_SPACE              = 1822,
    LIGHT_CHANGE_DIMENSIONS          = 1823,
    LIGHT_ARCANE_RUNES               = 1824,
    LIGHT_OBSCURE_ARCANE_RUNES       = 1825,
};

// As sniffed, the raw value of every light change in the fight
constexpr Milliseconds LightFadeInTime = 5ms;

// SpellVisualKit.dbc: plays FlyDeathLoop (470), a dragon falling dead
constexpr uint32 VisualKitFallingDragon = 11265;

struct boss_malygos : public BossAI
{
    boss_malygos(Creature* creature) : BossAI(creature, DATA_MALYGOS)
    {
        // before the fight he yells, and ends his Portal Beam, while he channels it
        scheduler.ClearValidator();
    }

    ObjectGuid _introPortalGUID;
    bool bLockHealthCheck;
    bool _executingVortex;
    bool _sparkAfterVortex;
    bool _playersInVortex;
    bool _addsDead;
    bool _slayYellOnCooldown;
    ObjectGuid _surgeTargetGUID[NUM_MAX_SURGE_TARGETS];

    void Reset() override
    {
        _Reset();

        _introPortalGUID.Clear();
        bLockHealthCheck = false;
        _executingVortex = false;
        _sparkAfterVortex = false;
        _playersInVortex = false;
        _addsDead = false;
        _slayYellOnCooldown = false;
        for (uint8 i = 0; i < NUM_MAX_SURGE_TARGETS; ++i)
            _surgeTargetGUID[i].Clear();

        SetInvincibility(true);
        me->SetUInt32Value(UNIT_NPC_EMOTESTATE, EMOTE_ONESHOT_NONE);
        me->RemoveUnitFlag(UNIT_FLAG_NOT_SELECTABLE);
        me->SetUnitFlag(UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_PACIFIED);
        me->SetControlled(false, UNIT_STATE_ROOT);
        me->SetDisableGravity(true);
        me->SetAnimTier(AnimTier::Fly);

        instance->DoStopTimedAchievement(ACHIEVEMENT_TIMED_TYPE_EVENT, ACHIEV_YOU_DONT_HAVE_AN_ENTERNITY_EVENT);

        // Until the Iris is used: fly from portal to portal, and yell now and then
        scheduler.Schedule(0s, [this](TaskContext)
        {
            DoCastSelf(SPELL_RANDOM_PORTAL);
        });
        scheduler.Schedule(60s, 120s, [this](TaskContext context)
        {
            Talk(SAY_INTRO);
            context.Repeat(60s, 120s);
        });
    }

    void SetGUID(ObjectGuid const& guid, int32 id) override
    {
        if (id >= DATA_FIRST_SURGE_TARGET_GUID && id < DATA_FIRST_SURGE_TARGET_GUID + NUM_MAX_SURGE_TARGETS)
            _surgeTargetGUID[id - DATA_FIRST_SURGE_TARGET_GUID] = guid;
    }

    ObjectGuid GetGUID(int32 id) const override
    {
        if (id >= DATA_FIRST_SURGE_TARGET_GUID && id < DATA_FIRST_SURGE_TARGET_GUID + NUM_MAX_SURGE_TARGETS)
            return _surgeTargetGUID[id - DATA_FIRST_SURGE_TARGET_GUID];
        return ObjectGuid::Empty;
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type != POINT_MOTION_TYPE && type != EFFECT_MOTION_TYPE)
            return;

        switch (id)
        {
        case MI_POINT_INTRO_PORTAL:
            if (me->IsInCombat())
                break;

            if (Creature* portal = ObjectAccessor::GetCreature(*me, _introPortalGUID))
            {
                me->SetFacingToObject(portal);
                DoCast(portal, SPELL_PORTAL_BEAM);
            }

            scheduler.Schedule(10930ms, [this](TaskContext context)
            {
                me->InterruptSpell(CURRENT_CHANNELED_SPELL);
                context.Schedule(2430ms, [this](TaskContext)
                {
                    DoCastSelf(SPELL_RANDOM_PORTAL);
                });
            });
            break;

        case MI_POINT_INTRO_CENTER_AIR:
            events.RescheduleEvent(EVENT_INTRO_LAND, 0ms, 1);
            break;
        case MI_POINT_VORTEX_CENTER:
            me->GetMotionMaster()->MoveIdle();
            events.RescheduleEvent(EVENT_START_VORTEX_REAL, 3300ms, 1);
            break;
        case MI_POINT_RISE_PH_2:
            events.RescheduleEvent(EVENT_START_PHASE_2_FLY_TO_CENTER, 400ms, 1);
            break;
        case MI_POINT_CIRCLE_OUTSIDE_PH_2:
            events.RescheduleEvent(EVENT_PHASE_2_APPROACH_PLAYER, 1400ms, 2200ms, 1);
            break;
        case MI_POINT_SURGE_OF_POWER_CENTER:
            events.RescheduleEvent(EVENT_SPELL_SURGE_OF_POWER, 500ms, 1);
            break;
        case MI_POINT_INTRO_LAND:
            me->SetDisableGravity(false);
            // just in case at reset some players already left the instance
            instance->DoStopTimedAchievement(ACHIEVEMENT_TIMED_TYPE_EVENT, ACHIEV_YOU_DONT_HAVE_AN_ENTERNITY_EVENT);
            instance->DoStartTimedAchievement(ACHIEVEMENT_TIMED_TYPE_EVENT, ACHIEV_YOU_DONT_HAVE_AN_ENTERNITY_EVENT);
            // Sniffed: he stands still for a moment before he attacks
            events.RescheduleEvent(EVENT_START_FIGHT, 2400ms, 1);
            break;
        case MI_POINT_VORTEX_TAKEOFF:
            events.RescheduleEvent(EVENT_VORTEX_FLY_TO_CENTER, 0ms, 1);
            break;
        case MI_POINT_VORTEX_LAND:
            me->SetDisableGravity(false);
            events.RescheduleEvent(EVENT_VORTEX_LAND_1, 450ms, 1);
            break;
        case MI_POINT_CENTER_AIR_PH_2:
            me->GetMap()->SetZoneOverrideLight(AREA_EYE_OF_ETERNITY, LIGHT_ARCANE_RUNES, LightFadeInTime);
            break;
        case MI_POINT_START_PH_3:
            me->GetMap()->SetZoneOverrideLight(AREA_EYE_OF_ETERNITY, LIGHT_OBSCURE_SPACE, LightFadeInTime);
            events.RescheduleEvent(EVENT_DESTROY_PLATFORM_0, 4400ms, 1);
            break;
        }
    }

    void SpellHitTarget(Unit* target, SpellInfo const* spell) override
    {
        if (spell->Id != SPELL_RANDOM_PORTAL || me->IsInCombat())
            return;

        // Stop short of the portal, on the line from where Malygos is (above it on the flight from his spawn)
        _introPortalGUID = target->GetGUID();
        float ratio = IntroPortalDistance / std::max(target->GetExactDist(me), IntroPortalDistance);
        Position dest(target->GetPositionX() + (me->GetPositionX() - target->GetPositionX()) * ratio,
                      target->GetPositionY() + (me->GetPositionY() - target->GetPositionY()) * ratio,
                      target->GetPositionZ() + (me->GetPositionZ() - target->GetPositionZ()) * ratio);
        scheduler.Schedule(400ms, [this, dest](TaskContext)
        {
            me->GetMotionMaster()->MovePoint(MI_POINT_INTRO_PORTAL, dest, FORCED_MOVEMENT_RUN);
        });
    }

    void SpellHit(Unit* /*caster*/, SpellInfo const* spell) override
    {
        if (spell->Id != SPELL_POWER_SPARK_MALYGOS_BUFF)
            return;

        if (!bLockHealthCheck)
            Talk(SAY_BUFFED_BY_SPARK);
    }

    void JustEngagedWith(Unit* who) override
    {
        _JustEngagedWith(who);
        scheduler.CancelAll();
        // the events below wait out any cast, and the Portal Beam never ends by itself
        me->InterruptNonMeleeSpells(true);
        events.Reset();
        // Attackable from the pull on. He stays pacified, and does not chase, until shortly after he has landed
        me->RemoveUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
        bLockHealthCheck = true;
        Talk(SAY_PHASE_1);
        events.RescheduleEvent(EVENT_INTRO_MOVE_CENTER, 0ms, 1);
        // The Iris goes on its own timer, not with the landing
        events.RescheduleEvent(EVENT_HIDE_IRIS, 7s);
        // The first spark comes 30 s after the aggro yell, however long the landing takes
        events.RescheduleEvent(EVENT_SUMMON_POWER_SPARK, 30s, 1);
    }

    void AttackStart(Unit* victim) override
    {
        if (!victim)
            return;

        if (me->GetVictim() && me->GetVictim()->GetGUID() == victim->GetGUID() && !me->HasUnitFlag(UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_PACIFIED))
        {
            if (!me->GetGuidValue(UNIT_FIELD_TARGET))
                me->SetTarget(victim->GetGUID());
        }
        else if (me->Attack(victim, true))
        {
            if (!me->HasUnitFlag(UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_PACIFIED))
                me->GetMotionMaster()->MoveChase(victim);
            else
                me->SetTarget();
        }
    }

    void DamageTaken(Unit* attacker, uint32& damage, DamageEffectType damagetype, SpellSchoolMask damageSchoolMask) override
    {
        BossAI::DamageTaken(attacker, damage, damagetype, damageSchoolMask);

        if (!bLockHealthCheck && me->HealthBelowPctDamaged(50, damage))
        {
            bLockHealthCheck = true;
            events.RescheduleEvent(EVENT_START_PHASE_2, 0ms, 1);
        }
    }

    void UpdateAI(uint32 diff) override
    {
        scheduler.Update(diff);

        if (!UpdateVictim())
            return;

        events.Update(diff);

        // In phase 3 his other spells go off during a Surge of Power
        if (me->HasUnitState(UNIT_STATE_CASTING) && !events.IsInPhase(PHASE_THREE))
            return;

        switch (events.ExecuteEvent())
        {
        case 0:
            break;
        case EVENT_BERSERK:
            me->CastSpell(me, SPELL_BERSERK, true);
            Talk(EMOTE_BERSERK);
            break;
        case EVENT_INTRO_MOVE_CENTER:
        {
            instance->SetData(DATA_SET_IRIS_INACTIVE, 0);
            summons.DespawnAll();
            me->InterruptNonMeleeSpells(true);
            me->RemoveAllAuras();
            me->RemoveUnitMovementFlag(MOVEMENTFLAG_WALKING);

            float dist = me->GetExactDist(&IntroApproachPos);
            if (dist <= IntroApproachDistance)
            {
                me->GetMotionMaster()->MoveIdle();
                me->StopMoving();
                events.RescheduleEvent(EVENT_INTRO_LAND, 1s, 1);
                break;
            }

            float ratio = IntroApproachDistance / dist;
            float x = IntroApproachPos.GetPositionX() + (me->GetPositionX() - IntroApproachPos.GetPositionX()) * ratio;
            float y = IntroApproachPos.GetPositionY() + (me->GetPositionY() - IntroApproachPos.GetPositionY()) * ratio;
            float z = IntroApproachPos.GetPositionZ() + (me->GetPositionZ() - IntroApproachPos.GetPositionZ()) * ratio;
            me->GetMotionMaster()->MovePoint(MI_POINT_INTRO_CENTER_AIR, x, y, z);
            break;
        }
        case EVENT_INTRO_LAND:
            me->GetMotionMaster()->MovePoint(MI_POINT_INTRO_LAND, me->GetPositionX(), me->GetPositionY(),
                CenterPos.GetPositionZ(), FORCED_MOVEMENT_RUN, TakeoffLandSpeed, 0.f, true, true, MOTION_SLOT_ACTIVE,
                AnimTier::Ground);
            break;
        case EVENT_HIDE_IRIS:
            instance->SetData(DATA_HIDE_IRIS, 0);
            break;
        case EVENT_START_FIGHT:
        {
            me->RemoveUnitFlag(UNIT_FLAG_PACIFIED);
            bLockHealthCheck = false;
            if (Unit* target = me->SelectNearestTarget(250.0f))
            {
                AttackStart(target);
                me->GetMotionMaster()->MoveChase(target);
            }

            events.SetPhase(PHASE_ONE);
            events.RescheduleEvent(EVENT_BERSERK, 10min, 0);
            events.RescheduleEvent(EVENT_SPELL_ARCANE_BREATH, 6600ms, 11600ms, 1);
            events.RescheduleEvent(EVENT_SPELL_ARCANE_STORM, 1200ms, 3600ms, 1);
            events.RescheduleEvent(EVENT_START_VORTEX_0, 26600ms, 31600ms, 1);
            break;
        }
        case EVENT_SPELL_ARCANE_BREATH:
            if (_executingVortex)
            {
                events.Repeat(12s, 15s);
                break;
            }
            me->CastSpell(me->GetVictim(), SPELL_ARCANE_BREATH, false);
            events.Repeat(17s, 22s);
            break;
        case EVENT_SPELL_ARCANE_STORM:
            if (_executingVortex)
            {
                events.Repeat(10s, 15s);
                break;
            }
            me->CastCustomSpell(events.IsInPhase(PHASE_THREE) ? SPELL_PH3_ARCANE_STORM : SPELL_ARCANE_STORM,
                SPELLVALUE_MAX_TARGETS, DUNGEON_MODE(4, 10), me, true);
            if (events.IsInPhase(PHASE_ONE))
                events.Repeat(10500ms, 12s);
            else if (events.IsInPhase(PHASE_THREE))
                events.Repeat(6s, 11s);
            else
                events.Repeat(10s, 15s);
            break;
        case EVENT_SUMMON_POWER_SPARK:
            // A spark due during a Vortex comes right after the landing
            if (_executingVortex)
            {
                _sparkAfterVortex = true;
                break;
            }

            // A random portal opens (61236) and summons the spark (56142)
            DoCastSelf(SPELL_SUMMON_POWER_SPARK);
            events.Repeat(30s);
            break;
        case EVENT_START_VORTEX_0:
        {
            // Phase 2 came due during the same cast: a Vortex now would push it back
            if (events.HasTimeUntilEvent(EVENT_START_PHASE_2))
                break;

            _executingVortex = true;
            bLockHealthCheck = true;
            Talk(SAY_MAGIC_BLAST);
            EntryCheckPredicate pred(NPC_POWER_SPARK);
            summons.DoAction(ACTION_POWER_SPARK_STOP, pred);
            me->SetUnitFlag(UNIT_FLAG_PACIFIED);

            me->SendMeleeAttackStop(me->GetVictim());
            me->SetTarget();

            me->GetMotionMaster()->MoveIdle();
            me->StopMoving();
            me->SetDisableGravity(true);
            me->GetMotionMaster()->MovePoint(MI_POINT_VORTEX_TAKEOFF, me->GetPositionX(), me->GetPositionY(),
                CenterPos.GetPositionZ() + 20.0f, FORCED_MOVEMENT_RUN, TakeoffLandSpeed, 0.f, true, true,
                MOTION_SLOT_ACTIVE, AnimTier::Fly);

            // The spark timer keeps running through the Vortex
            Milliseconds sparkIn = events.GetTimeUntilEvent(EVENT_SUMMON_POWER_SPARK);
            events.DelayEvents(25s, 1); // don't delay berserk (group 0)
            if (sparkIn != Milliseconds::max())
                events.RescheduleEvent(EVENT_SUMMON_POWER_SPARK, sparkIn, 1);
            events.RescheduleEvent(EVENT_VORTEX_RESUME_POWER_SPARKS, 16s, 1);
        }
        break;
        case EVENT_VORTEX_FLY_TO_CENTER:
            me->SetReactState(REACT_PASSIVE);
            me->AttackStop();
            me->GetMotionMaster()->MovePoint(MI_POINT_VORTEX_CENTER, VortexPos);
            break;
        case EVENT_START_VORTEX_REAL:
        {
            me->SendMeleeAttackStop(me->GetVictim());

            // 56237 gives him his pose until he starts down
            // Not fully triggered: the client hides triggered casts from the combat log
            me->CastSpell(me, SPELL_VORTEX_1, TRIGGERED_IGNORE_CAST_IN_PROGRESS);
            // The visual comes from a trigger on the platform, not from him
            if (Creature* trigger = me->FindNearestCreature(NPC_WORLD_TRIGGER_LAOI, 50.0f))
                trigger->CastSpell(trigger, SPELL_VORTEX_VISUAL, true);
            events.RescheduleEvent(EVENT_VORTEX_SEAT_PLAYERS, 1200ms, 1);
            break;
        }
        case EVENT_VORTEX_SEAT_PLAYERS:
            _playersInVortex = true;
            me->CastSpell(me, SPELL_VORTEX_DUMMY, TRIGGERED_IGNORE_CAST_IN_PROGRESS);
            events.RescheduleEvent(EVENT_VORTEX_DROP_PLAYERS, 10050ms, 1);
            break;
        case EVENT_VORTEX_DROP_PLAYERS:
            DropVortexPlayers();
            events.RescheduleEvent(EVENT_VORTEX_LAND_0, 3300ms, 1);
            break;
        case EVENT_VORTEX_LAND_0:
            me->RemoveAura(SPELL_VORTEX_1);
            me->GetMotionMaster()->MoveLand(MI_POINT_VORTEX_LAND, VortexLandPos, TakeoffLandSpeed);
            break;
        case EVENT_VORTEX_LAND_1:
        {
            _executingVortex = false;
            events.RescheduleEvent(EVENT_VORTEX_UNLOCK_HEALTH_CHECK, 1200ms, 1);
            me->RemoveUnitFlag(UNIT_FLAG_PACIFIED);
            me->SetReactState(REACT_AGGRESSIVE);
            me->ResumeChasingVictim();
            // His timers start over with each landing
            events.RescheduleEvent(EVENT_START_VORTEX_0, 43s, 45s, 1);
            events.RescheduleEvent(EVENT_SPELL_ARCANE_STORM, 7300ms, 8600ms, 1);
            events.RescheduleEvent(EVENT_SPELL_ARCANE_BREATH, 7300ms, 9700ms, 1);
            if (_sparkAfterVortex)
            {
                _sparkAfterVortex = false;
                events.RescheduleEvent(EVENT_SUMMON_POWER_SPARK, 0ms, 1);
            }
            break;
        }
        case EVENT_VORTEX_UNLOCK_HEALTH_CHECK:
            bLockHealthCheck = false;
            break;
        case EVENT_VORTEX_RESUME_POWER_SPARKS:
        {
            EntryCheckPredicate pred(NPC_POWER_SPARK);
            summons.DoAction(ACTION_POWER_SPARK_FOLLOW, pred);
            break;
        }
        case EVENT_START_PHASE_2:
            events.SetPhase(PHASE_TWO);
            Talk(SAY_END_P1);
            me->SetUnitFlag(UNIT_FLAG_PACIFIED);
            me->SendMeleeAttackStop(me->GetVictim());
            me->SetTarget();
            events.CancelEventGroup(1); // don't cancel berserk (group 0)
            // He rises where he stands, and only then flies to the center
            me->GetMotionMaster()->MoveIdle();
            me->StopMoving();
            me->SetDisableGravity(true);
            me->GetMotionMaster()->MovePoint(MI_POINT_RISE_PH_2, me->GetPositionX(), me->GetPositionY(),
                CenterPos.GetPositionZ() + 20.0f, FORCED_MOVEMENT_RUN, TakeoffLandSpeed, 0.f, true, true,
                MOTION_SLOT_ACTIVE, AnimTier::Fly);
            events.RescheduleEvent(EVENT_START_PHASE_2_MOVE_TO_SIDE, 20600ms, 1);
            break;
        case EVENT_START_PHASE_2_FLY_TO_CENTER:
            me->GetMotionMaster()->MovePoint(MI_POINT_CENTER_AIR_PH_2, CenterPos.GetPositionX(),
                CenterPos.GetPositionY(), Phase2SidePos.GetPositionZ());
            break;
        case EVENT_START_PHASE_2_MOVE_TO_SIDE:
            me->GetMotionMaster()->MovePoint(MI_POINT_CIRCLE_OUTSIDE_PH_2, Phase2SidePos);
            // Sniffed: he can be attacked until his first Arcane Overload, 6.4-7.3 s after the adds spawn, and circles
            // from then on. Both are timed again when he starts to approach a player
            events.RescheduleEvent(EVENT_PHASE_2_NOT_SELECTABLE, 7200ms);
            events.RescheduleEvent(EVENT_SPELL_ARCANE_OVERLOAD, 7200ms, 1);
            events.RescheduleEvent(EVENT_MOVE_TO_SURGE_OF_POWER, 66500ms, 1);
            events.RescheduleEvent(EVENT_CHECK_TRASH_DEAD, 3s, 1);

            // The disk seats its Nexus Lord itself (vehicle accessory)
            for (uint8 i = 0; i < MAX_NEXUS_LORDS; ++i)
                if (Creature* disk = me->SummonCreature(NPC_HOVER_DISK_NEXUS_LORD, NexusLordDiskPos[i]))
                    disk->AI()->SetData(DATA_NEXUS_LORD_DISK_PATH, i);
            for (uint8 i = 0; i < MAX_SCIONS_OF_ETERNITY; ++i)
                if (Creature* disk = me->SummonCreature(NPC_HOVER_DISK, ScionDiskPos[i], TEMPSUMMON_MANUAL_DESPAWN, 0))
                    if (Creature* scion = me->SummonCreature(NPC_SCION_OF_ETERNITY, *disk, TEMPSUMMON_MANUAL_DESPAWN, 0))
                    {
                        scion->EnterVehicle(disk, 0);
                        disk->AI()->SetData(DATA_SCION_DISK_PATH, i);
                    }

            break;
        case EVENT_PHASE_2_NOT_SELECTABLE:
            me->SetUnitFlag(UNIT_FLAG_NOT_SELECTABLE);
            break;
        case EVENT_PHASE_2_APPROACH_PLAYER:
            // The first Arcane Overload stops him on the way, after 1.2 s
            events.RescheduleEvent(EVENT_PHASE_2_NOT_SELECTABLE, 1200ms);
            events.RescheduleEvent(EVENT_SPELL_ARCANE_OVERLOAD, 1200ms, 1);
            if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 200.0f, true))
                me->GetMotionMaster()->MovePoint(MI_POINT_APPROACH_PLAYER_PH_2, target->GetPositionX(),
                    target->GetPositionY(), target->GetPositionZ() + 8.0f);
            break;
        case EVENT_SPELL_ARCANE_OVERLOAD:
        {
            me->GetMotionMaster()->MoveIdle();
            me->StopMoving();
            float dist = urand(5, 30);
            float angle = rand_norm() * 2 * M_PI;
            float posx = CenterPos.GetPositionX() + cos(angle) * dist;
            float posy = CenterPos.GetPositionY() + std::sin(angle) * dist;
            me->SetFacingTo(me->GetAngle(posx, posy));
            me->CastSpell(posx, posy, CenterPos.GetPositionZ() + 1.5f, SPELL_ARCANE_OVERLOAD, true);
            events.Repeat(15800ms);
            events.RescheduleEvent(EVENT_RESUME_FLYING_CIRCLES_PH_2, 1200ms, 1);
        }
        break;
        case EVENT_RESUME_FLYING_CIRCLES_PH_2:
            StartPhase2Circle();
            break;
        case EVENT_MOVE_TO_SURGE_OF_POWER:
        {
            Talk(SAY_DEEP_BREATH);
            float angle = CenterPos.GetAngle(me);
            me->GetMotionMaster()->MoveIdle();
            me->StopMoving();
            me->GetMotionMaster()->MovePoint(MI_POINT_SURGE_OF_POWER_CENTER,
                CenterPos.GetPositionX() + cos(angle) * 10.0f, CenterPos.GetPositionY() + std::sin(angle) * 10.0f,
                Phase2SurgeZ);
            events.CancelEventGroup(1); // everything beside berserk
        }
        break;
        case EVENT_SPELL_SURGE_OF_POWER:
            // The warning goes out with the start of the 3 s cast; the 5 s channel follows
            Talk(EMOTE_SURGE_OF_POWER_WARNING_P2);
            if (Creature* surge = me->SummonCreature(NPC_SURGE_OF_POWER, CenterPos, TEMPSUMMON_TIMED_DESPAWN, 10000))
                me->CastSpell(surge, SPELL_SURGE_OF_POWER, false);
            events.RescheduleEvent(EVENT_CLEAR_TARGET, 8500ms, 1);
            events.RescheduleEvent(EVENT_RESUME_FLYING_CIRCLES_PH_2, 8500ms, 1);
            events.RescheduleEvent(EVENT_SPELL_ARCANE_OVERLOAD, 9700ms, 1);
            events.RescheduleEvent(EVENT_MOVE_TO_SURGE_OF_POWER, 56800ms, 1);
            events.RescheduleEvent(EVENT_CHECK_TRASH_DEAD, 3s, 1);
            break;
        case EVENT_CLEAR_TARGET:
            me->SendMeleeAttackStop();
            me->SetTarget();
            break;
        case EVENT_CHECK_TRASH_DEAD:
            // The deaths of the adds end the phase, this is only for adds that go without dying
            events.Repeat(3s);
            CheckAddsDead();
            break;
        case EVENT_END_PHASE_2:
            // Waits out a Surge of Power, unlike the yell. He may have reached a phase 2 point since the yell
            events.CancelEventGroup(1);
            me->SendMeleeAttackStop();
            me->SetTarget();
            me->GetMotionMaster()->Clear();
            me->GetMotionMaster()->MoveIdle();
            me->StopMoving();
            me->GetMotionMaster()->MovePoint(MI_POINT_START_PH_3, Phase3TransitionPos);
            break;
        case EVENT_DESTROY_PLATFORM_0:
            DoCastSelf(SPELL_DESTROY_PLATFORM_CHANNEL);

            // Timed from the cast above, which is a 6 s aura and not a channel
            me->m_Events.AddEventAtOffset([this]
            {
                // Cast by an invisible Alexstrasza at the platform center
                if (Creature* alexstrasza = instance->GetCreature(DATA_ALEXSTRASZA_INVISIBLE))
                {
                    alexstrasza->CastSpell(alexstrasza, SPELL_DESTROY_PLATFORM_VISUAL, true);
                    alexstrasza->CastSpell(alexstrasza, SPELL_DESTROY_PLATFORM_EFFECT, false);
                }
            }, 3650ms);

            // The Arcane Overloads go 4 s after that cast
            me->m_Events.AddEventAtOffset([this]
            {
                summons.DespawnEntry(NPC_ARCANE_OVERLOAD);
            }, 4s);

            me->m_Events.AddEventAtOffset([this]
            {
                // players on vehicle are unattackable -> leads to EnterEvadeMode() because target is not acceptable!
                me->GetThreatMgr().ClearAllThreat();

                me->GetMap()->DoForAllPlayers([&](Player* player)
                {
                    if (player->IsAlive() && !player->IsGameMaster())
                    {
                        sScriptMgr->AnticheatSetUnderACKmount(player);
                        player->CastSpell(player, SPELL_SUMMON_RED_DRAGON_BUDDY, true);
                    }
                });

                DoZoneInCombat();
            }, 5260ms);

            events.RescheduleEvent(EVENT_MOVE_TO_PHASE_3_POSITION, 10930ms, 1);
            break;
        case EVENT_MOVE_TO_PHASE_3_POSITION:
        {
            me->SendMeleeAttackStop(me->GetVictim());
            Talk(SAY_INTRO_PHASE_3);

            float angle = frand(0.0f, 2 * M_PI);
            float x = Phase3TransitionPos.GetPositionX() + std::cos(angle) * Phase3DescentOffset;
            float y = Phase3TransitionPos.GetPositionY() + std::sin(angle) * Phase3DescentOffset;
            me->GetMotionMaster()->MovePoint(MI_POINT_PH_3_FIGHT_POSITION, x, y, Phase3FightZ, FORCED_MOVEMENT_RUN,
                0.f, 0.f, true, true, MOTION_SLOT_ACTIVE, AnimTier::Fly);

            events.RescheduleEvent(EVENT_ROOT_PHASE_3, 6080ms, 1);
        }
        break;
        case EVENT_ROOT_PHASE_3:
            me->SetControlled(true, UNIT_STATE_ROOT);
            events.RescheduleEvent(EVENT_START_PHASE_3, 6080ms, 1);
            break;
        case EVENT_START_PHASE_3:
            events.SetPhase(PHASE_THREE);
            SetInvincibility(false);
            DoCastSelf(SPELL_CLEAR_ALL_DEBUFFS, true);
            DoCastSelf(SPELL_IMMUNE_CURSES, true);
            me->GetMap()->SetZoneOverrideLight(AREA_EYE_OF_ETERNITY, LIGHT_OBSCURE_ARCANE_RUNES, LightFadeInTime);
            me->RemoveUnitFlag(UNIT_FLAG_NOT_SELECTABLE);
            me->SetUnitFlag(UNIT_FLAG_PACIFIED);
            if (Unit* target = me->GetVictim())
                AttackStart(target);
            events.RescheduleEvent(EVENT_SPELL_ARCANE_PULSE, 2400ms, 1);
            events.RescheduleEvent(EVENT_SPELL_STATIC_FIELD, DUNGEON_MODE(15800ms, 10900ms),
                DUNGEON_MODE(22000ms, 17000ms), 1);
            events.RescheduleEvent(EVENT_SPELL_PH3_SURGE_OF_POWER, 2400ms, 1);
            events.RescheduleEvent(EVENT_SPELL_ARCANE_STORM, 6s, 11s, 1);
            break;
        case EVENT_SPELL_ARCANE_PULSE:
        {
            // Only while a player is within the spell's 30 yd
            bool playerNear = false;
            me->GetMap()->DoForAllPlayers([&](Player* player)
            {
                if (player->IsAlive() && !player->IsGameMaster() && me->GetExactDist(player) <= 30.0f)
                    playerNear = true;
            });
            if (playerNear)
                DoCastSelf(SPELL_ARCANE_PULSE, true);
            events.Repeat(2400ms);
            break;
        }
        case EVENT_SPELL_STATIC_FIELD:
            if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 200.0f, false))
                me->CastSpell(target, SPELL_STATIC_FIELD_MAIN, TRIGGERED_IGNORE_CAST_IN_PROGRESS);
            events.Repeat(DUNGEON_MODE(15800ms, 10900ms), DUNGEON_MODE(22000ms, 17000ms));
            break;
        case EVENT_SPELL_PH3_SURGE_OF_POWER:
        {
            if (me->HasUnitState(UNIT_STATE_CASTING))
            {
                events.Repeat(500ms);
                break;
            }

            if (Is25ManRaid())
            {
                for (uint8 i = 0; i < NUM_MAX_SURGE_TARGETS; ++i)
                    _surgeTargetGUID[i].Clear();

                DoCastAOE(SPELL_SURGE_OF_POWER_WARN_SELECTOR_25, true);
                // Sniffed: he turns for a Surge of Power, and for nothing else in this phase
                if (Creature* target = ObjectAccessor::GetCreature(*me, _surgeTargetGUID[0]))
                    me->SetFacingToObject(target);
                DoCastAOE(SPELL_PH3_SURGE_OF_POWER_25);
            }
            else
            {
                for (uint8 i = 0; i < NUM_MAX_SURGE_TARGETS; ++i)
                    _surgeTargetGUID[i].Clear();

                if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 0.0f, false, true, SPELL_RIDE_RED_DRAGON_BUDDY))
                {
                    if (Vehicle* vehicle = target->GetVehicleKit())
                        if (Unit* passenger = vehicle->GetPassenger(0))
                            if (Player* player = passenger->ToPlayer())
                                Talk(EMOTE_SURGE_OF_POWER_WARNING_P3, player);

                    SetGUID(target->GetGUID(), DATA_FIRST_SURGE_TARGET_GUID);
                    me->SetFacingToObject(target);
                    DoCastAOE(SPELL_PH3_SURGE_OF_POWER);
                }
            }
            events.Repeat(7300ms, 9700ms);
            break;
        }
        }

        DoMeleeAttackIfReady();
    }

    void JustDied(Unit* /*killer*/) override
    {
        _JustDied();
        Talk(SAY_DEATH);

        Map* map = me->GetMap();
        if (GameObject* heart = map->SummonGameObject(HEART_OF_MAGIC, HeartOfMagicPos, 0.0f, 0.0f, 0.0f, 0.0f, 0))
            heart->SetLootRecipient(map);

        // As sniffed: unrooted, then gravity back on
        me->SetControlled(false, UNIT_STATE_ROOT);
        me->SetDisableGravity(false);
        // Not sniffed: the 3.3.5 client does not drop the corpse by itself, and shows a corpse that is moved as if it
        // lay on the ground. So the animation of a dragon falling dead is played on him as he goes down
        me->m_Events.AddEventAtOffset([this]
        {
            Movement::MoveSplineInit init(me);
            init.MoveTo(me->GetPositionX(), me->GetPositionY(), me->GetPositionZ() - 160.0f);
            init.SetFly();
            init.SetVelocity(40.0f);
            init.Launch();
        }, 500ms);
        // Played once, it ends on the ground pose, so it starts again until he is gone. It is 1334 ms long
        for (Milliseconds delay = 500ms; delay < 4s; delay += 1300ms)
            me->m_Events.AddEventAtOffset([this]
            {
                me->SendPlaySpellImpact(me->GetGUID(), VisualKitFallingDragon);
            }, delay);
        me->DespawnOrUnsummon(4s);
    }

    void KilledUnit(Unit* victim) override
    {
        if (_slayYellOnCooldown || !victim || victim->GetGUID() == me->GetGUID())
            return;

        // Sniffed: never less than 3 s between two of these lines, 10 s in phase 3
        Milliseconds cooldown = 3s;
        if (events.IsInPhase(PHASE_ONE) || events.IsInPhase(PHASE_TWO))
        {
            if (!victim->IsPlayer())
                return;

            Talk(events.IsInPhase(PHASE_ONE) ? SAY_SLAY_P1 : SAY_SLAY_P2);
        }
        else
        {
            Talk(SAY_SLAY_P3);
            cooldown = 10s;
        }

        _slayYellOnCooldown = true;
        me->m_Events.AddEventAtOffset([this] { _slayYellOnCooldown = false; }, cooldown);
    }

    void DoAction(int32 param) override
    {
        // Not at once: the add that reports its death may still be leaving its disk, which goes too
        if (param == ACTION_CHECK_ADDS_DEAD)
            me->m_Events.AddEventAtOffset([this] { CheckAddsDead(); }, 1ms);
    }

    void CheckAddsDead()
    {
        if (_addsDead || !events.IsInPhase(PHASE_TWO))
            return;

        if (me->FindNearestCreature(NPC_SCION_OF_ETERNITY, 250.0f, true) ||
            me->FindNearestCreature(NPC_NEXUS_LORD, 250.0f, true))
            return;

        _addsDead = true;
        events.CancelEventGroup(1);
        // Only the disks go now: the corpses keep their own timers, the Arcane Overloads go with the platform
        summons.DespawnEntry(NPC_HOVER_DISK);
        summons.DespawnEntry(NPC_HOVER_DISK_NEXUS_LORD);
        Talk(SAY_END_P2);
        me->GetMap()->SetZoneOverrideLight(AREA_EYE_OF_ETERNITY, LIGHT_CHANGE_DIMENSIONS, LightFadeInTime);
        events.RescheduleEvent(EVENT_END_PHASE_2, 100ms, 1);
    }

    void JustSummoned(Creature* summon) override
    {
        if (!summon)
            return;
        summons.Summon(summon);
        switch (summon->GetEntry())
        {
        case NPC_ARCANE_OVERLOAD:
            summon->CastSpell(summon, SPELL_ARCANE_OVERLOAD_DMG, true);
            summon->DespawnOrUnsummon(45s);
            break;
        case NPC_STATIC_FIELD:
            summon->DespawnOrUnsummon(30s);
            break;
        }
    }

    void MoveInLineOfSight(Unit*  /*who*/) override {}

    void StartPhase2Circle()
    {
        // Joins the loop at the nearest point that is still ahead of him
        uint8 nearest = 0;
        for (uint8 i = 1; i < NUM_PHASE_2_CIRCLE_POINTS; ++i)
            if (me->GetExactDist2d(&Phase2CirclePath[i]) < me->GetExactDist2d(&Phase2CirclePath[nearest]))
                nearest = i;

        Position const& point = Phase2CirclePath[nearest];
        Position const& next = Phase2CirclePath[(nearest + 1) % NUM_PHASE_2_CIRCLE_POINTS];
        bool const ahead = (point.GetPositionX() - me->GetPositionX()) * (next.GetPositionX() - point.GetPositionX()) +
            (point.GetPositionY() - me->GetPositionY()) * (next.GetPositionY() - point.GetPositionY()) > 0.0f;
        uint8 const first = ahead ? nearest : nearest + 1;

        Movement::PointsArray path;
        path.emplace_back(me->GetPositionX(), me->GetPositionY(), me->GetPositionZ());
        for (uint8 i = 0; i < NUM_PHASE_2_CIRCLE_POINTS; ++i)
        {
            Position const& pathPoint = Phase2CirclePath[(first + i) % NUM_PHASE_2_CIRCLE_POINTS];
            path.emplace_back(pathPoint.GetPositionX(), pathPoint.GetPositionY(), pathPoint.GetPositionZ());
        }

        Movement::MoveSplineInit init(me);
        init.MovebyPath(path);
        init.SetFly();
        init.SetSmooth();
        init.SetCyclic();
        init.SetVelocity(Phase2CircleSpeed);
        init.Launch();
    }

    void DropVortexPlayers()
    {
        if (!_playersInVortex)
            return;

        _playersInVortex = false;
        if (Creature* trigger = ObjectAccessor::GetCreature(*me, instance->GetGuidData(DATA_VORTEX_TRIGGER)))
        {
            me->GetMap()->DoForAllPlayers([&](Player* player)
            {
                if (player->IsAlive() && !player->IsGameMaster())
                    trigger->CastSpell(player, SPELL_VORTEX_TELEPORT, true);
            });
        }
    }

    void EnterEvadeMode(EvadeReason why) override
    {
        DropVortexPlayers();
        me->SetDisableGravity(true);
        me->GetMap()->SetZoneOverrideLight(AREA_EYE_OF_ETERNITY, LIGHT_GET_DEFAULT_FOR_MAP, 1ms);

        me->SetControlled(false, UNIT_STATE_ROOT);
        ScriptedAI::EnterEvadeMode(why);
    }
};

struct npc_power_spark : public NullCreatureAI
{
    npc_power_spark(Creature* creature) : NullCreatureAI(creature)
    {
        _instance = me->GetInstanceScript();
        _checkTimer = 250;
        _moveTimer = 0;
        _stopped = false;
        _arrived = false;
    }

    InstanceScript* _instance;
    uint16 _checkTimer;
    uint16 _moveTimer;
    bool _stopped;
    bool _arrived;

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        // It hangs at the portal, drops 20 yd, and only then heads for Malygos
        scheduler.Schedule(2500ms, [this](TaskContext /*context*/)
        {
            me->GetMotionMaster()->MovePoint(0, me->GetPositionX(), me->GetPositionY(),
                me->GetPositionZ() - 20.0f, FORCED_MOVEMENT_NONE, 12.0f);
        });
        _moveTimer = 4600;
        Talk(EMOTE_POWER_SPARK);
    }

    void DoAction(int32 param) override
    {
        switch (param)
        {
        case ACTION_POWER_SPARK_FOLLOW:
            _stopped = false;
            scheduler.CancelAll();
            _moveTimer = 1;
            break;
        case ACTION_POWER_SPARK_STOP:
            _stopped = true;
            me->GetMotionMaster()->Clear();
            me->StopMoving();
            break;
        }
    }

    void DamageTaken(Unit*, uint32& damage, DamageEffectType, SpellSchoolMask) override
    {
        if (damage < me->GetHealth())
            return;

        damage = 0;
        if (_arrived || me->HasUnitFlag(UNIT_FLAG_NON_ATTACKABLE))
            return;

        _moveTimer = 0;
        me->GetMotionMaster()->MoveIdle();
        me->DisableSpline();
        me->GetMotionMaster()->MovePoint(0, me->GetPositionX(), me->GetPositionY(), CenterPos.GetPositionZ(), FORCED_MOVEMENT_NONE, 100.0f);
        me->ReplaceAllUnitFlags(UNIT_FLAG_NOT_SELECTABLE | UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_DISABLE_MOVE);
        me->RemoveAura(SPELL_POWER_SPARK_VISUAL);
        me->CastSpell(me, SPELL_POWER_SPARK_GROUND_BUFF, true);
        me->DespawnOrUnsummon(60s);
    }

    void UpdateAI(uint32 diff) override
    {
        if (_arrived || me->HasUnitFlag(UNIT_FLAG_NON_ATTACKABLE))
            return;

        if (_checkTimer <= diff)
        {
            if (_instance)
            {
                if (Creature* malygos = _instance->GetCreature(DATA_MALYGOS))
                {
                    // Sniffed: it stops 10 yd from him, and is removed 1.2-1.7 s after the buff
                    if (me->IsWithinDist3d(malygos, 10.5f))
                    {
                        _arrived = true;
                        me->GetMotionMaster()->Clear();
                        me->StopMoving();
                        me->CastSpell(malygos, SPELL_POWER_SPARK_MALYGOS_BUFF, true);
                        me->DespawnOrUnsummon(1300ms);
                        return;
                    }
                }
            }
            _checkTimer = 250;
        }
        else
            _checkTimer -= diff;

        if (_stopped)
            return;

        scheduler.Update(diff);

        if (_moveTimer <= diff)
        {
            if (_instance)
                if (Creature* malygos = _instance->GetCreature(DATA_MALYGOS))
                    me->GetMotionMaster()->MovePoint(0, *malygos);
            _moveTimer = 2000;
        }
        else
            _moveTimer -= diff;
    }
};

// The adds report to Malygos: he comments on their kills, and their deaths end phase 2
static CreatureAI* GetMalygosAI(Creature* add)
{
    if (InstanceScript* instance = add->GetInstanceScript())
        if (Creature* malygos = instance->GetCreature(DATA_MALYGOS))
            return malygos->AI();

    return nullptr;
}

struct npc_nexus_lord : public ScriptedAI
{
    npc_nexus_lord(Creature* creature) : ScriptedAI(creature)
    {
        me->SetReactState(REACT_PASSIVE);
        timer = 0;
        // A spell due during a Dummy Nuke waits for its end
        scheduler.SetValidator([this]
        {
            return !me->HasUnitState(UNIT_STATE_CASTING);
        });
        // The Lord is in combat, with a threat table, from its spawn
        ScheduleUniqueTimedEvent(0s, [&]
        {
            DoCastSelf(SPELL_TELEPORT_VISUAL, true);
            DoZoneInCombat();
        }, EVENT_TELEPORT_VISUAL);
    }

    uint16 timer;

    void JustEngagedWith(Unit*  /*who*/) override
    {
        DoZoneInCombat();

        // Every 1.2 s: Align Disk Aggro on its disk, and Dummy Nuke (no damage) on its target while it cannot melee
        scheduler.Schedule(1500ms, [this](TaskContext context)
        {
            if (Unit* disk = me->GetVehicleBase())
                DoCast(disk, SPELL_ALIGN_DISK_AGGRO, true);

            Unit* target = me->GetVictim();
            if (!target)
                target = SelectTarget(SelectTargetMethod::MaxThreat, 0, 0.0f, true);
            if (target && !me->IsWithinMeleeRange(target))
                DoCast(target, SPELL_DUMMY_NUKE);

            context.Repeat(1210ms);
        });

        // Timed from the spawn; Arcane Shock waits for its target in melee range
        scheduler.Schedule(11s, 20s, [this](TaskContext context)
        {
            Unit* victim = me->GetVictim();
            if (!victim || !me->IsWithinMeleeRange(victim))
            {
                context.Repeat(1210ms);
                return;
            }

            DoCastVictim(SPELL_ARCANE_SHOCK);
            context.Repeat(7s, 12s);
        });
        scheduler.Schedule(12s, 23s, [this](TaskContext context)
        {
            DoCastSelf(SPELL_HASTE);
            DoCastSelf(SPELL_HASTE_DISK, true);
            context.Repeat(33s, 39s);
        });
    }

    void AttackStart(Unit* victim) override
    {
        if (victim && me->Attack(victim, true))
            me->GetMotionMaster()->MoveIdle();
    }

    void UpdateAI(uint32 diff) override
    {
        if (UpdateVictim())
            if (Unit* victim = me->GetVictim())
            {
                if (timer <= diff)
                {
                    if (!victim->IsWithinMeleeRange(me))
                    {
                        float x, y, z;
                        victim->GetClosePoint(x, y, z, 0.0f, 1.5f, me->GetAngle(victim));
                        if (Unit* v = me->GetVehicleBase())
                            v->GetMotionMaster()->MovePoint(0, x, y, NexusLordDiskZ);
                    }
                    timer = 1000;
                }
                else
                    timer -= diff;
            }

        scheduler.Update(diff);

        DoMeleeAttackIfReady();
    }

    void JustDied(Unit* /*killer*/) override
    {
        if (Vehicle* vehicle = me->GetVehicle())
            vehicle->RemoveAllPassengers();

        // Creature::setDeathState skips the fall while the corpse still rides the disk
        me->GetMotionMaster()->MoveFall(0, true);

        if (CreatureAI* malygosAI = GetMalygosAI(me))
            malygosAI->DoAction(ACTION_CHECK_ADDS_DEAD);
    }

    void KilledUnit(Unit* victim) override
    {
        if (victim->IsPlayer())
            if (CreatureAI* malygosAI = GetMalygosAI(me))
                malygosAI->KilledUnit(victim);
    }
};

struct npc_scion_of_eternity : public ScriptedAI
{
    npc_scion_of_eternity(Creature* creature) : ScriptedAI(creature)
    {
        me->SetReactState(REACT_PASSIVE);
        ScheduleUniqueTimedEvent(0s, [&]
        {
            DoCastSelf(SPELL_TELEPORT_VISUAL, true);
        }, EVENT_TELEPORT_VISUAL);

        // Every 1.2 s from 2.4 s after the spawn: Align Disk Aggro on its disk. Arcane Barrage comes on a tick: at the
        // tenth tick at the earliest, then with a 30% chance on each tick from the third after the last one
        _ticksUntilBarrage = 10;
        scheduler.Schedule(2400ms, [this](TaskContext context)
        {
            context.Repeat(1210ms);

            if (Unit* disk = me->GetVehicleBase())
                DoCast(disk, SPELL_ALIGN_DISK_AGGRO, true);

            if (_ticksUntilBarrage > 1)
            {
                --_ticksUntilBarrage;
                return;
            }

            if (!roll_chance_i(30))
                return;

            // A random target, never a player who drives a disk
            GuidVector guids;
            me->GetMap()->DoForAllPlayers([&](Player* player)
            {
                if (player->IsAlive() && !player->GetVehicle())
                    guids.push_back(player->GetGUID());
            });
            if (guids.empty())
                return;

            if (Player* player = ObjectAccessor::GetPlayer(*me, Acore::Containers::SelectRandomContainerElement(guids)))
            {
                DoCast(player, SPELL_SCION_ARCANE_BARRAGE);
                _ticksUntilBarrage = 3;
            }
        });
    }

    uint8 _ticksUntilBarrage;

    void UpdateAI(uint32 diff) override
    {
        scheduler.Update(diff);
    }

    void JustDied(Unit* killer) override
    {
        if (Vehicle* vehicle = me->GetVehicle())
            vehicle->RemoveAllPassengers();

        // Creature::setDeathState skips the fall while the corpse still rides the disk
        me->GetMotionMaster()->MoveFall(0, true);
        me->DespawnOrUnsummon(5800ms);

        if (CreatureAI* malygosAI = GetMalygosAI(me))
            malygosAI->DoAction(ACTION_CHECK_ADDS_DEAD);

        if (killer)
            if (Player* player = killer->GetCharmerOrOwnerPlayerOrPlayerItself())
                player->UpdateAchievementCriteria(ACHIEVEMENT_CRITERIA_TYPE_GET_KILLING_BLOWS, 1, 0, me);
    }

    void KilledUnit(Unit* victim) override
    {
        if (victim->IsPlayer())
            if (CreatureAI* malygosAI = GetMalygosAI(me))
                malygosAI->KilledUnit(victim);
    }

    void MoveInLineOfSight(Unit*  /*who*/) override {}
    void AttackStart(Unit*  /*who*/) override {}
};

struct npc_hover_disk : public VehicleAI
{
    npc_hover_disk(Creature* creature) : VehicleAI(creature), _path(0)
    {
        events.Reset();
        me->SetAnimTier(AnimTier::Fly);
    }

    EventMap events;
    uint8 _path;

    void PassengerBoarded(Unit* who, int8  /*seat*/, bool apply) override
    {
        events.Reset();
        if (!who)
            return;

        if (apply)
        {
            if (who->IsPlayer())
            {
                who->ApplySpellImmune(0, IMMUNITY_ID, SPELL_ARCANE_OVERLOAD_DMG, true);
                who->ApplySpellImmune(0, IMMUNITY_ID, SPELL_SURGE_OF_POWER_DMG, true);
                me->SetSpeed(MOVE_RUN, 1.5f);
                me->SetSpeed(MOVE_FLIGHT, 1.5f);
                me->SetCanFly(true);
                me->SetDisableGravity(true);
            }
            else if (who->GetEntry() == NPC_NEXUS_LORD)
            {
                // The disk keeps its template speed (7 yd/s)
                who->CastSpell(who, SPELL_TELEPORT_VISUAL);
                me->SetCanFly(true);
            }
            else
            {
                who->CastSpell(who, SPELL_TELEPORT_VISUAL);
                me->SetSpeed(MOVE_RUN, 0.6f);
                me->SetSpeed(MOVE_FLIGHT, 0.6f);
                me->SetCanFly(true);
            }
        }
        else
        {
            me->StopMoving();
            me->SetDisableGravity(false);
            me->SetCanFly(false);
            // As sniffed: falls to the floor below it, which is not level
            me->GetMotionMaster()->MoveFall();
            me->SetImmuneToNPC(true);
            me->RemoveUnitFlag(UNIT_FLAG_NOT_SELECTABLE);
            me->SetFaction(FACTION_FRIENDLY);

            if (who->IsPlayer())
            {
                who->ApplySpellImmune(0, IMMUNITY_ID, SPELL_ARCANE_OVERLOAD_DMG, false);
                who->ApplySpellImmune(0, IMMUNITY_ID, SPELL_SURGE_OF_POWER_DMG, false);
            }
        }
    }

    void SetData(uint32 type, uint32 value) override
    {
        if (type == DATA_NEXUS_LORD_DISK_PATH && value < NUM_NEXUS_LORD_DISKS)
        {
            _path = value;
            events.ScheduleEvent(EVENT_DISK_NEXUS_LORD_DESCEND, 2800ms);
        }
        else if (type == DATA_SCION_DISK_PATH && value < NUM_SCION_DISKS)
        {
            _path = value;
            events.ScheduleEvent(EVENT_DISK_SCION_LOOP, 2400ms);
        }
    }

    // One endless loop, the same for each spawn in every capture; the spawn point is the leg into it
    void StartScionLoop()
    {
        Movement::PointsArray path;
        path.emplace_back(me->GetPositionX(), me->GetPositionY(), me->GetPositionZ());
        for (Position const& point : ScionDiskPath[_path])
            path.emplace_back(point.GetPositionX(), point.GetPositionY(), point.GetPositionZ());

        Movement::MoveSplineInit init(me);
        init.MovebyPath(path);
        init.SetFly();
        init.SetSmooth();
        init.SetCyclic();
        init.SetVelocity(ScionDiskSpeed[_path]);
        init.Launch();
    }

    // The same 4-point descent to the platform in every capture
    void DescendToPlatform()
    {
        Movement::PointsArray path;
        path.emplace_back(me->GetPositionX(), me->GetPositionY(), me->GetPositionZ());
        for (Position const& point : NexusLordDiskPath[_path])
            path.emplace_back(point.GetPositionX(), point.GetPositionY(), point.GetPositionZ());

        Movement::MoveSplineInit init(me);
        init.MovebyPath(path);
        init.SetFly();
        init.SetSmooth();
        events.ScheduleEvent(EVENT_DISK_NEXUS_LORD_ARRIVED, Milliseconds(init.Launch()));
    }

    void StartNexusLordAttack()
    {
        // The descent ends lower than they fight; the first move after it always goes up to this height
        me->GetMotionMaster()->MovePoint(0, me->GetPositionX(), me->GetPositionY(), NexusLordDiskZ);

        if (Vehicle* vehicle = me->GetVehicleKit())
            if (Unit* passenger = vehicle->GetPassenger(0))
                if (Creature* creature = passenger->ToCreature())
                {
                    // Its target is the top of its threat table
                    creature->SetReactState(REACT_AGGRESSIVE);
                    Unit* target = creature->AI()->SelectTarget(SelectTargetMethod::MaxThreat, 0, 0.0f, true);
                    if (!target)
                        target = creature->SelectNearestPlayer(100.0f);
                    if (target)
                        creature->AI()->AttackStart(target);
                }
    }

    void UpdateAI(uint32 diff) override
    {
        events.Update(diff);

        switch (events.ExecuteEvent())
        {
        case EVENT_DISK_SCION_LOOP:
            StartScionLoop();
            break;
        case EVENT_DISK_NEXUS_LORD_DESCEND:
            DescendToPlatform();
            break;
        case EVENT_DISK_NEXUS_LORD_ARRIVED:
            StartNexusLordAttack();
            break;
        default:
            break;
        }
    }

    void MoveInLineOfSight(Unit*  /*who*/) override {}
    void AttackStart(Unit*  /*who*/) override {}
};

struct npc_alexstrasza : public ScriptedAI
{
    npc_alexstrasza(Creature* creature) : ScriptedAI(creature)
    {
        me->SetCanFly(true);
        me->SetDisableGravity(true);

        me->m_Events.AddEventAtOffset([this]
        {
            me->GetMotionMaster()->MovePoint(0, AlexstraszaGiftCastPos, FORCED_MOVEMENT_NONE, 20.0f);
        }, 2040ms);

        ScheduleUniqueTimedEvent(8100ms, [&]
        {
            me->SetFacingTo(me->GetAngle(&AlexstraszaGiftPos));
            // The beam goes to the gift's own trigger, which lights up the chest
            if (Creature* gift = me->SummonCreature(NPC_ALEXSTRASZA_GIFT, AlexstraszaGiftPos))
            {
                gift->CastSpell(gift, SPELL_ALEXSTRASZA_GIFT_VISUAL, true);
                DoCast(gift, SPELL_ALEXSTRASZA_GIFT, true);
            }
            if (GameObject* chest = me->SummonGameObject(ALEXSTRASZA_GIFT, AlexstraszaGiftPos.GetPositionX(), AlexstraszaGiftPos.GetPositionY(), AlexstraszaGiftPos.GetPositionZ(), 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0))
                chest->SetLootRecipient(me->GetMap());

            ScheduleUniqueTimedEvent(5s, [&]
            {
                Talk(SAY_ALEXSTRASZA_ONE);
                ScheduleUniqueTimedEvent(6s, [&]
                {
                    Talk(SAY_ALEXSTRASZA_TWO);
                    ScheduleUniqueTimedEvent(5s, [&]
                    {
                        Talk(SAY_ALEXSTRASZA_THREE);
                        ScheduleUniqueTimedEvent(23s, [&]
                        {
                            Talk(SAY_ALEXSTRASZA_FOUR);
                        }, EVENT_ALEXSTRASZA_SAY_FOUR);
                    }, EVENT_ALEXSTRASZA_SAY_THREE);
                }, EVENT_ALEXSTRASZA_SAY_TWO);
            }, EVENT_ALEXSTRASZA_SAY_ONE);
        }, EVENT_ALEXSTRASZA_GIFT);
    }

    void UpdateAI(uint32 diff) override
    {
        scheduler.Update(diff);
    }

    void MoveInLineOfSight(Unit*  /*who*/) override {}
    void AttackStart(Unit*  /*who*/) override {}
};

struct npc_eoe_wyrmrest_skytalon : public VehicleAI
{
    npc_eoe_wyrmrest_skytalon(Creature* creature) : VehicleAI(creature), _energyTimer(0)
    {
        me->SetAnimTier(AnimTier::Fly);
        // Without the flying flag the rider's client shows the drake standing in the air until it ascends
        me->AddUnitMovementFlag(MOVEMENTFLAG_CAN_FLY | MOVEMENTFLAG_FLYING | MOVEMENTFLAG_DISABLE_GRAVITY);
        // Energy comes back smoothly, 10 per second as sniffed, not in the creature's 2 s steps
        me->SetRegeneratingPower(false);
    }

    void UpdateAI(uint32 diff) override
    {
        _energyTimer += diff;
        if (uint32 const gain = _energyTimer / 100)
        {
            _energyTimer %= 100;
            // Like player regeneration, and as sniffed: a values update, no power packet each time
            uint32 const energy = me->GetPower(POWER_ENERGY);
            if (energy < me->GetMaxPower(POWER_ENERGY))
                me->SetPower(POWER_ENERGY, energy + gain, false, true);
        }

        VehicleAI::UpdateAI(diff);
    }

    void IsSummonedBy(WorldObject* summoner) override
    {
        if (!summoner || !summoner->IsPlayer())
            return;

        ObjectGuid summonerGUID = summoner->GetGUID();
        me->m_Events.AddEventAtOffset([summonerGUID, this] {
            if (Player* rider = ObjectAccessor::GetPlayer(*me, summonerGUID))
                DoCast(rider, SPELL_RIDE_RED_DRAGON, true);
        }, 1200ms);
    }

    void PassengerBoarded(Unit* pass, int8  /*seat*/, bool apply) override
    {
        if (apply)
        {
            // As sniffed: the drake's Flight (triple flight speed) and the rider's Gear Scaling
            DoCastSelf(SPELL_SKYTALON_FLIGHT, true);
            if (pass && pass->IsPlayer())
                pass->CastSpell(me, SPELL_GEAR_SCALING, true);

            // Tells the rider's client, too, that the drake is flying already
            me->AddUnitMovementFlag(MOVEMENTFLAG_FLYING);
            me->SendMovementFlagUpdate(true);
        }
        else if (pass && pass->IsPlayer() && me->IsAlive())
        {
            // Left alone, it flies 30 yd forward and up after 0.4 s and is removed 2 s after its rider left
            me->SetDisableGravity(true);
            me->SendMovementFlagUpdate();
            me->m_Events.AddEventAtOffset([this]
            {
                float const dist = 21.21f;
                Movement::MoveSplineInit init(me);
                init.MoveTo(me->GetPositionX() + std::cos(me->GetOrientation()) * dist,
                    me->GetPositionY() + std::sin(me->GetOrientation()) * dist, me->GetPositionZ() + dist);
                init.SetFly();
                init.SetVelocity(30.0f);
                init.Launch();
            }, 400ms);
            me->DespawnOrUnsummon(2s);
        }
    }

    void JustDied(Unit* /*killer*/) override
    {
        me->SetDisplayId(11686); // prevents nasty falling animation at despawn
        me->DespawnOrUnsummon(1ms);
    }

private:
    uint32 _energyTimer;
};

// 56046 - Portal Beam
// 61236 - Portal Opened Visual
class spell_eoe_portal_open_visual : public AuraScript
{
    PrepareAuraScript(spell_eoe_portal_open_visual);

    bool Validate(SpellInfo const* /*spell*/) override
    {
        return ValidateSpellInfo({ SPELL_PORTAL_VISUAL_CLOSED });
    }

    void HandleApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        GetTarget()->RemoveAurasDueToSpell(SPELL_PORTAL_VISUAL_CLOSED);
    }

    void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        Unit* target = GetTarget();
        if (target->IsInWorld() && target->IsAlive())
            target->CastSpell(target, SPELL_PORTAL_VISUAL_CLOSED, true);
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_eoe_portal_open_visual::HandleApply, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_eoe_portal_open_visual::HandleRemove, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 56105 - Vortex
class spell_malygos_vortex_dummy : public SpellScript
{
    PrepareSpellScript(spell_malygos_vortex_dummy);

    bool Load() override
    {
        return GetCaster()->IsCreature();
    }

    bool Validate(SpellInfo const* /*spell*/) override
    {
        return ValidateSpellInfo({ SPELL_VORTEX_CONTROL_VEHICLE_10_1, SPELL_VORTEX_CONTROL_VEHICLE_10_2,
            SPELL_VORTEX_CONTROL_VEHICLE_25_1, SPELL_VORTEX_CONTROL_VEHICLE_25_2, SPELL_VORTEX_CONTROL_VEHICLE_25_3,
            SPELL_VORTEX_CONTROL_VEHICLE_25_4, SPELL_VORTEX_CONTROL_VEHICLE_25_5 });
    }

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        // Only players are swept up; they board in GUID order, five to a Vortex
        targets.remove_if([](WorldObject* target) { return !target->IsPlayer(); });
        targets.sort([](WorldObject const* a, WorldObject const* b) { return a->GetGUID() < b->GetGUID(); });

        for (WorldObject* target : targets)
            _players.push_back(target->GetGUID());
    }

    void HandleScript(SpellEffIndex /*effIndex*/)
    {
        Player* player = GetHitPlayer();
        if (!player)
            return;

        auto itr = std::find(_players.begin(), _players.end(), player->GetGUID());
        if (itr == _players.end())
            return;

        std::size_t vortex = std::distance(_players.begin(), itr) / NUM_VORTEX_SEATS;
        if (GetCaster()->GetMap()->Is25ManRaid())
        {
            if (vortex < VortexControlVehicleSpells25.size())
                player->CastSpell(player, VortexControlVehicleSpells25[vortex], true);
        }
        else if (vortex < VortexControlVehicleSpells10.size())
            player->CastSpell(player, VortexControlVehicleSpells10[vortex], true);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_malygos_vortex_dummy::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_malygos_vortex_dummy::HandleScript, EFFECT_0, SPELL_EFFECT_DUMMY);
    }

private:
    GuidVector _players;
};

// 57407 - Surge of Power (Phase 3 - 10-man)
class spell_eoe_ph3_surge_of_power : public SpellScript
{
    PrepareSpellScript(spell_eoe_ph3_surge_of_power);

    bool Load() override
    {
        return GetCaster()->IsCreature();
    }

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        // The spell targets an area, but only the drake that received the fixate warning
        // should be hit. The boss AI stores that drake's GUID; keep only that target.
        Creature* caster = GetCaster()->ToCreature();
        ObjectGuid targetGuid = caster->AI()->GetGUID(DATA_FIRST_SURGE_TARGET_GUID);

        targets.remove_if([targetGuid](WorldObject* target)
        {
            return target->GetGUID() != targetGuid;
        });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_eoe_ph3_surge_of_power::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
    }
};

// 60939 - Surge of Power (Warning Selector - 25-man)
class spell_malygos_surge_of_power_warning_selector_25 : public SpellScript
{
    PrepareSpellScript(spell_malygos_surge_of_power_warning_selector_25);

    bool Load() override
    {
        return GetCaster()->IsCreature();
    }

    bool Validate(SpellInfo const* /*spell*/) override
    {
        return ValidateSpellInfo({ SPELL_PH3_SURGE_OF_POWER_25 });
    }

    void SendThreeTargets(std::list<WorldObject*>& targets)
    {
        Creature* caster = GetCaster()->ToCreature();

        // Keep only creatures with vehicle kits (drakes)
        targets.remove_if([](WorldObject* target)
        {
            Creature* creature = target->ToCreature();
            return !creature || !creature->GetVehicleKit();
        });

        if (targets.empty())
            return;

        Acore::Containers::RandomResize(targets, NUM_MAX_SURGE_TARGETS);

        uint8 guidDataSlot = DATA_FIRST_SURGE_TARGET_GUID;
        for (WorldObject* obj : targets)
        {
            Creature* target = obj->ToCreature();
            caster->AI()->SetGUID(target->GetGUID(), guidDataSlot++);

            if (Vehicle* vehicle = target->GetVehicleKit())
                if (Unit* passenger = vehicle->GetPassenger(0))
                    if (Player* player = passenger->ToPlayer())
                        caster->AI()->Talk(EMOTE_SURGE_OF_POWER_WARNING_P3, player);
        }
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_malygos_surge_of_power_warning_selector_25::SendThreeTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
    }
};

// 60936 - Surge of Power (Phase 3 - 25-man)
class spell_malygos_surge_of_power_25 : public SpellScript
{
    PrepareSpellScript(spell_malygos_surge_of_power_25);

    bool Load() override
    {
        return GetCaster()->IsCreature();
    }

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        Creature* caster = GetCaster()->ToCreature();

        for (auto itr = targets.begin(); itr != targets.end();)
        {
            bool found = false;

            for (uint8 i = DATA_FIRST_SURGE_TARGET_GUID;
                i < DATA_FIRST_SURGE_TARGET_GUID + NUM_MAX_SURGE_TARGETS; ++i)
            {
                if ((*itr)->GetGUID() == caster->AI()->GetGUID(i))
                {
                    found = true;
                    break;
                }
            }

            if (!found)
                targets.erase(itr++);
            else
                ++itr;
        }
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_malygos_surge_of_power_25::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
    }
};

// 56070 - Summon Red Dragon Buddy
class spell_wyrmrest_skytalon_summon_red_dragon_buddy : public SpellScript
{
    PrepareSpellScript(spell_wyrmrest_skytalon_summon_red_dragon_buddy);

    bool Load() override
    {
        return GetCaster()->IsPlayer();
    }

    void SetDest(SpellDestination& dest)
    {
        dest.Relocate(GetCaster()->GetPosition());
        // Adjust effect summon position to lower Z
        Position const offset = { 0.0f, 0.0f, -80.0f, 0.0f };
        dest.RelocateOffset(offset);
    }

    void Register() override
    {
        OnDestinationTargetSelect += SpellDestinationTargetSelectFn(spell_wyrmrest_skytalon_summon_red_dragon_buddy::SetDest, EFFECT_0, TARGET_DEST_CASTER_RADIUS);
    }
};

// 56072 - Ride Red Dragon Buddy
class spell_wyrmrest_skytalon_ride_red_dragon_buddy_trigger : public SpellScript
{
    PrepareSpellScript(spell_wyrmrest_skytalon_ride_red_dragon_buddy_trigger);

    void HandleScript(SpellEffIndex /*effIndex*/)
    {
        if (Unit* target = GetHitUnit())
            target->CastSpell(GetCaster(), GetEffectValue(), true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_wyrmrest_skytalon_ride_red_dragon_buddy_trigger::HandleScript, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

void AddSC_boss_malygos()
{
    RegisterEoECreatureAI(boss_malygos);
    RegisterEoECreatureAI(npc_power_spark);
    RegisterEoECreatureAI(npc_alexstrasza);
    RegisterEoECreatureAI(npc_nexus_lord);
    RegisterEoECreatureAI(npc_scion_of_eternity);
    RegisterEoECreatureAI(npc_hover_disk);
    RegisterEoECreatureAI(npc_eoe_wyrmrest_skytalon);
    RegisterSpellScript(spell_wyrmrest_skytalon_summon_red_dragon_buddy);
    RegisterSpellScript(spell_wyrmrest_skytalon_ride_red_dragon_buddy_trigger);

    RegisterSpellScript(spell_eoe_ph3_surge_of_power);
    RegisterSpellScript(spell_malygos_surge_of_power_warning_selector_25);
    RegisterSpellScript(spell_malygos_surge_of_power_25);
    RegisterSpellScript(spell_eoe_portal_open_visual);
    RegisterSpellScript(spell_malygos_vortex_dummy);
}
