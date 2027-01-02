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
#include "CreatureScript.h"
#include "GameObjectAI.h"
#include "GameObjectScript.h"
#include "PassiveAI.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "SpellAuras.h"
#include "SpellInfo.h"
#include "SpellScript.h"
#include "SpellScriptLoader.h"
#include "TaskScheduler.h"
#include "ulduar.h"

enum RazorscaleSpells
{
    // Razorscale
    SPELL_FLAME_BUFFET = 64016,
    SPELL_FLAME_BREATH = 63317,
    SPELL_FLAME_BREATH_25 = 64021,
    SPELL_WING_BUFFET = 62666,
    SPELL_FIREBALL = 63815,
    SPELL_FIREBOLT = 62669,
    SPELL_DEVOURING_FLAME = 63236,
    SPELL_DEVOURING_FLAME_GROUND = 64709,
    SPELL_DEVOURING_FLAME_GROUND_25 = 64734,
    SPELL_FUSE_ARMOR = 64821,
    SPELL_FUSED_ARMOR = 64774,
    SPELL_BERSERK = 47008,
    SPELL_STUN_SELF = 62794,

    // Harpoon Fire State
    SPELL_HARPOON_FIRE_STATE = 62696,

    // Harpoon Shots
    SPELL_HARPOON_SHOT_1 = 63658,
    SPELL_HARPOON_SHOT_2 = 63657,
    SPELL_HARPOON_SHOT_3 = 63659,
    SPELL_HARPOON_SHOT_4 = 63524,
    SPELL_HARPOON_TRIGGER = 62505,

    // Spawner
    SPELL_SUMMON_MOLE_MACHINE = 62899,
    SPELL_SUMMON_IRON_DWARF_GUARDIAN = 62926,
    SPELL_SUMMON_IRON_DWARF_WATCHER = 63135,
    SPELL_TRIGGER_SUMMON_IRON_DWARVES = 63968,
    SPELL_TRIGGER_SUMMON_IRON_DWARVES_2 = 63970,
    SPELL_TRIGGER_SUMMON_IRON_DWARVES_3 = 63969,
    SPELL_TRIGGER_SUMMON_IRON_VRYKUL = 63798,

    // Dark Rune Sentinel
    SPELL_BATTLE_SHOUT = 46763,
    SPELL_WHIRLWIND = 63808,
    SPELL_HEROIC_STRIKE = 45026,

    // Dark Rune Guardian
    SPELL_STORMSTRIKE = 64757,

    // Dark Rune Watcher
    SPELL_LIGHTNING_BOLT = 63809,
    SPELL_LIGHTNING_BOLT_25 = 64696,
    SPELL_CHAIN_LIGHTNING = 64758,
    SPELL_CHAIN_LIGHTNING_25 = 64759,

    // Trapper
    SPELL_SHACKLE = 62646,

    // Defender
    SPELL_THREAT = 65146,
};

enum RazorscaleEvents
{
    EVENT_BERSERK = 1,
    EVENT_FIREBALL_AIR,
    EVENT_DEVOURING_FLAME,
    EVENT_SUMMON_MINIONS,
    EVENT_SUMMON_MINIONS_DELAYED,
    EVENT_FLAME_BREATH_GROUNDED,
    EVENT_WING_BUFFET,
    EVENT_RESUME_AIR,
    EVENT_FLAME_BREATH,
    EVENT_FIREBOLT,
    EVENT_FUSE_ARMOR,
    EVENT_FLAME_BUFFET,
    EVENT_RESUME_CHASE,

    EVENT_START_COMBAT,
    EVENT_HEROIC_STRIKE,
    EVENT_BATTLE_SHOUT,
    EVENT_WHIRLWIND,
    EVENT_LIGHTNING_BOLT,
    EVENT_CHAIN_LIGHTNING,
    EVENT_STORMSTRIKE,
};

enum RazorscaleActions
{
    ACTION_START_FIGHT = 1,
    ACTION_GROUND_PHASE,
    ACTION_START_PERMA_GROUND,
    ACTION_STOP_CONTROLLERS,
    ACTION_ENGINEER_DEAD,
    ACTION_PREPARE_TURRETS,
    ACTION_REBUILD_TURRETS,

    // Harpoon fire state actions
    ACTION_FIRE_STATE_BREAK,
    ACTION_FIRE_STATE_REPAIR,
    ACTION_FIRE_STATE_CLEANUP,
};

enum RazorscalePhases
{
    PHASE_NONE = 0,
    PHASE_AIR,
    PHASE_GROUND,
    PHASE_PERMA_GROUND,
};

enum RazorscaleMisc
{
    DATA_QUICK_SHAVE_ID = 29192921,
    DATA_IRON_DWARF_ID = 29232924,
    GOSSIP_START_ENCOUNTER = 0,
    GROUP_EXPEDITION = 1,
    GROUP_FIRE_STATE_10 = 2,
    GROUP_FIRE_STATE_25 = 3,
    POINT_RAZORSCALE_FLIGHT = 1,
    POINT_RAZORSCALE_LAND = 2,
    POINT_RAZORSCALE_GROUND = 3,
    POINT_RAZORSCALE_TAKEOFF = 4,
    POINT_RAZORSCALE_FLIGHT_2 = 5,
    POINT_DEFENDER_ATTACK = 10,
    POINT_TRAPPER_HOLD = 11,

    WORLD_STATE_RAZORSCALE_MUSIC = 4162,

    DATA_PERMA_GROUND       = 4,

    // Harpoon fire state data
    FIRE_STATE_REPAIR       = 2,
    FIRE_STATE_BURNING      = 3,
    FIRE_STATE_MAX_PROGRESS = 25,

    // Harpoon turret positions, one per NPC_HARPOON_FIRE_STATE
    MAX_TURRETS             = 4
};

enum RazorscaleSays
{
    EMOTE_PERMA_GROUND  = 0,
    EMOTE_BREATH        = 1,
    EMOTE_BERSERK       = 2,
};

enum ExpeditionSays
{
    // Expedition Commander
    SAY_COMMANDER_AGGRO          = 0,
    SAY_COMMANDER_GROUND_PHASE   = 1,
    SAY_COMMANDER_ENGINEERS_DEAD = 2,

    // Expedition Engineer
    SAY_ENGINEER_PREPARE         = 0,
    SAY_ENGINEER_START_REPAIR    = 1,
    SAY_ENGINEER_FIRES_OUT       = 2,
};

static Position const RazorFlightPos = {585.3610f, -173.5592f, 456.8430f, 1.526665f};
static Position const RazorFlightPos2 = {619.1450f, -238.0780f, 475.1800f, 1.423917f};
static Position const RazorLandPos = {585.4010f, -173.5430f, 408.5080f, 1.570796f};
static Position const RazorGroundPos = {585.4010f, -173.5430f, 391.6421f, 1.570796f};

static Position const BrokenHarpoonPos[4] = {
    {571.9465f, -136.0118f, 391.5171f, 2.286379f},
    {589.9233f, -133.6223f, 391.8968f, 3.298687f},
    {559.1199f, -140.5058f, 391.1803f, 4.049168f},
    {606.2297f, -136.7212f, 391.1803f, 5.131269f}
};

static Position const HarpoonPositions[4] = {
    {571.9012f, -136.5541f, 391.5171f, 4.921829f},
    {589.9233f, -133.6223f, 391.8968f, 4.81711f },
    {559.1199f, -140.5058f, 391.1803f, 5.061456f},
    {606.2297f, -136.7212f, 391.1803f, 4.537859f}
};

// the turret position a fire state stands at; the positions are 18+ yd apart
static uint8 TurretIndexAt(Position const& pos)
{
    uint8 index = 0;
    float nearest = std::numeric_limits<float>::max();

    for (uint8 i = 0; i < MAX_TURRETS; ++i)
    {
        float dist = pos.GetExactDist2dSq(BrokenHarpoonPos[i]);
        if (dist < nearest)
        {
            nearest = dist;
            index = i;
        }
    }

    return index;
}

// gun entry per position, by raid size
static uint32 HarpoonEntry(uint8 index, bool is25ManRaid)
{
    if (is25ManRaid)
    {
        switch (index)
        {
            case 0:
                return GO_RAZOR_HARPOON_3;
            case 1:
                return GO_RAZOR_HARPOON_1;
            case 2:
                return GO_RAZOR_HARPOON_2;
            case 3:
                return GO_RAZOR_HARPOON_4;
            default:
                break;
        }
    }

    switch (index)
    {
        case 0:
            return GO_RAZOR_HARPOON_1;
        case 1:
            return GO_RAZOR_HARPOON_2;
        default:
            break;
    }

    return 0;
}

static Position const DefenderPositions[6] = {
    {550.3715f, -193.1024f, 391.5171f, 0.0f},
    {559.5174f, -191.7292f, 391.5171f, 0.0f},
    {578.2309f, -205.2830f, 391.5171f, 0.0f},
    {606.4080f, -185.4931f, 391.5171f, 0.0f},
    {621.3750f, -186.6111f, 391.5171f, 0.0f},
    {637.3646f, -171.4844f, 391.1803f, 0.0f}
};

static Position const TrapperPositions[3] = {
    {602.3543f, -175.3371f, 391.5171f, 0.0f}, // to her right
    {563.4360f, -175.9461f, 391.5553f, 0.0f}, // to her left
    {584.9335f, -192.9295f, 391.6421f, 0.0f}  // behind her
};

static uint32 const DwarfSummonSpells[3] = {SPELL_TRIGGER_SUMMON_IRON_DWARVES, SPELL_TRIGGER_SUMMON_IRON_DWARVES_2, SPELL_TRIGGER_SUMMON_IRON_DWARVES_3};

struct boss_razorscale : public BossAI
{
    explicit boss_razorscale(Creature* creature) : BossAI(creature, BOSS_RAZORSCALE)
    {
        Initialize();
    }

    void Initialize()
    {
        _engineersAlive = 3;
        _defenderCnt = 0;
        _trapperCnt = 0;
        _harpoonHits = 0;
        _flyCount = 0;
        _permaGround = false;
        me->SetDisableGravity(true);
    }

    void Reset() override
    {
        _Reset();
        Initialize();
        events.SetPhase(PHASE_NONE);
        me->SummonCreatureGroup(GROUP_EXPEDITION);
        me->SummonCreatureGroup(GROUP_FIRE_STATE_10);
        if (Is25ManRaid())
            me->SummonCreatureGroup(GROUP_FIRE_STATE_25);
        me->SetImmuneToPC(true);
        me->SetImmuneToNPC(true);
        me->SetCombatMovement(false);
        me->SetAnimTier(AnimTier::Fly);
    }

    void JustEngagedWith(Unit* who) override
    {
        BossAI::JustEngagedWith(who);
        me->SetImmuneToPC(false);
        me->SetImmuneToNPC(false);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me);
        ScheduleAirEvents();
        summons.DoAction(ACTION_START_FIGHT);
        events.ScheduleEvent(EVENT_BERSERK, 10min);
        HandleMusic(true);
    }

    // She fights the raid. An Expedition NPC on her threat list would otherwise still be her victim once the
    // players are gone, and she would go on fighting it instead of resetting.
    bool CanAIAttack(Unit const* target) const override
    {
        return target && (target->IsPlayer() || target->GetCharmerOrOwnerPlayerOrPlayerItself());
    }

    void ScheduleAirEvents()
    {
        events.SetPhase(PHASE_AIR);
        events.ScheduleEvent(EVENT_FIREBALL_AIR, 3s, 0, PHASE_AIR);
        events.ScheduleEvent(EVENT_DEVOURING_FLAME, 9s, 0, PHASE_AIR);
        events.ScheduleEvent(EVENT_SUMMON_MINIONS, 1s, 0, PHASE_AIR);
    }

    void ScheduleGroundEvents()
    {
        events.SetPhase(PHASE_PERMA_GROUND);
        events.CancelEvent(EVENT_FLAME_BREATH);
        events.CancelEvent(EVENT_WING_BUFFET);
        events.CancelEvent(EVENT_RESUME_AIR);
        events.CancelEvent(EVENT_FIREBOLT);
        events.CancelEvent(EVENT_FIREBALL_AIR);
        events.ScheduleEvent(EVENT_FIREBOLT, 3s, 0, PHASE_PERMA_GROUND);
        events.ScheduleEvent(EVENT_FUSE_ARMOR, 15s, 0, PHASE_PERMA_GROUND);
        // First cast ~10s into the permanent ground phase, then every 8s (sniffed)
        events.ScheduleEvent(EVENT_FLAME_BUFFET, 10s, 0, PHASE_PERMA_GROUND);
        events.ScheduleEvent(EVENT_FLAME_BREATH_GROUNDED, 21s, 0, PHASE_PERMA_GROUND);
        events.ScheduleEvent(EVENT_DEVOURING_FLAME, 22s, 0, PHASE_PERMA_GROUND);
    }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_START_FIGHT:
            {
                me->SetImmuneToPC(false);
                me->SetSpeedRate(MOVE_RUN, 3.0f);
                me->StopMoving();
                me->GetMotionMaster()->MovePoint(POINT_RAZORSCALE_FLIGHT, RazorFlightPos, FORCED_MOVEMENT_NONE, 0.0f, false, false, AnimTier::Fly);
                EntryCheckPredicate engineerPred(NPC_EXPEDITION_ENGINEER);
                summons.DoAction(ACTION_PREPARE_TURRETS, engineerPred);
                break;
            }
            case ACTION_GROUND_PHASE:
            {
                if (_permaGround)
                    break;
                me->InterruptNonMeleeSpells(false);
                events.SetPhase(PHASE_GROUND);
                events.CancelEvent(EVENT_SUMMON_MINIONS);
                events.CancelEvent(EVENT_SUMMON_MINIONS_DELAYED);
                _harpoonHits = 0;
                me->SetSpeedRate(MOVE_RUN, 3.0f);
                me->GetMotionMaster()->MovePoint(POINT_RAZORSCALE_LAND, RazorLandPos, FORCED_MOVEMENT_NONE, 40.0f, false, false, AnimTier::Fly);
                EntryCheckPredicate commanderPred(NPC_EXPEDITION_COMMANDER);
                summons.DoAction(ACTION_GROUND_PHASE, commanderPred);
                EntryCheckPredicate trapperPred(NPC_EXPEDITION_TRAPPER);
                summons.DoAction(ACTION_GROUND_PHASE, trapperPred);
                break;
            }
            case ACTION_START_PERMA_GROUND:
                me->SetDisableGravity(false);
                me->RemoveAura(SPELL_STUN_SELF);
                Talk(EMOTE_PERMA_GROUND);
                // A queued take-off means the harpoon phase finale already knocked the raid back
                if (!events.HasTimeUntilEvent(EVENT_RESUME_AIR))
                    DoCastSelf(SPELL_WING_BUFFET);
                {
                    EntryCheckPredicate trapperPred(NPC_EXPEDITION_TRAPPER);
                    summons.DoAction(ACTION_STOP_CONTROLLERS, trapperPred);
                    EntryCheckPredicate commanderPred(NPC_EXPEDITION_COMMANDER);
                    summons.DoAction(ACTION_START_PERMA_GROUND, commanderPred);
                    EntryCheckPredicate engineerPred(NPC_EXPEDITION_ENGINEER);
                    summons.DoAction(ACTION_START_PERMA_GROUND, engineerPred);
                    EntryCheckPredicate fireStatePred(NPC_HARPOON_FIRE_STATE);
                    summons.DoAction(ACTION_START_PERMA_GROUND, fireStatePred);
                }
                events.ScheduleEvent(EVENT_RESUME_CHASE, 1s);
                ScheduleGroundEvents();
                break;
            default:
                break;
        }
    }

    void MovementInform(uint32 type, uint32 pointId) override
    {
        if (type != POINT_MOTION_TYPE && type != EFFECT_MOTION_TYPE)
            return;

        switch (pointId)
        {
            case POINT_RAZORSCALE_FLIGHT:
                me->SetFacingTo(RazorFlightPos.GetOrientation());
                DoZoneInCombat();
                break;
            case POINT_RAZORSCALE_LAND:
                me->SetFacingTo(RazorLandPos.GetOrientation());
                me->GetMotionMaster()->MoveLand(POINT_RAZORSCALE_GROUND, RazorGroundPos, 4.0f);
                break;
            case POINT_RAZORSCALE_GROUND:
                me->SetDisableGravity(false);
                me->SetFacingTo(RazorGroundPos.GetOrientation());
                if (_permaGround)
                {
                    me->SetReactState(REACT_AGGRESSIVE);
                    DoAction(ACTION_START_PERMA_GROUND);
                    break;
                }
                me->SetReactState(REACT_PASSIVE);
                DoCastSelf(SPELL_STUN_SELF, true);
                events.ScheduleEvent(EVENT_FLAME_BREATH, 30800ms, 0, PHASE_GROUND);
                break;
            case POINT_RAZORSCALE_TAKEOFF:
                me->SetSpeedRate(MOVE_RUN, 3.0f);
                me->GetMotionMaster()->MovePoint(POINT_RAZORSCALE_FLIGHT_2, RazorFlightPos2);
                break;
            case POINT_RAZORSCALE_FLIGHT_2:
                me->SetFacingTo(RazorFlightPos2.GetOrientation());
                me->SetReactState(REACT_AGGRESSIVE);
                ScheduleAirEvents();
                ++_flyCount;
                break;
            default:
                break;
        }
    }

    void SpellHit(Unit* /*caster*/, SpellInfo const* spellInfo) override
    {
        if (spellInfo->Id == SPELL_HARPOON_TRIGGER)
        {
            if (_permaGround)
                return;
            _harpoonHits++;
            if (_harpoonHits >= RAID_MODE<uint32>(2, 4))
                DoAction(ACTION_GROUND_PHASE);
        }
    }

    void SummonMinions()
    {
        float x = frand(540.0f, 640.0f);
        float y = frand(-230.0f, -195.0f);
        float z = 391.517f;
        me->SummonCreature(NPC_RAZORSCALE_SPAWNER, x, y, z, 0, TEMPSUMMON_TIMED_DESPAWN, 15000);
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellSchoolMask /*school*/) override
    {
        if (!_permaGround && me->HealthBelowPctDamaged(50, damage) && events.IsInPhase(PHASE_GROUND))
        {
            _permaGround = true;
            me->SetReactState(REACT_AGGRESSIVE);
            // Wing Buffet is a 35 yard sphere measured in 3D, so it misses the floor while she is
            // still descending; the landing point runs the transition in that case
            if (!me->IsFlying())
                DoAction(ACTION_START_PERMA_GROUND);
        }
    }

    void JustSummoned(Creature* summon) override
    {
        BossAI::JustSummoned(summon);
        if (summon->GetEntry() == NPC_EXPEDITION_DEFENDER)
            summon->AI()->SetData(0, _defenderCnt++);
        else if (summon->GetEntry() == NPC_EXPEDITION_TRAPPER)
            summon->AI()->SetData(0, _trapperCnt++);
    }

    void SummonedCreatureDespawn(Creature* summon) override
    {
        // a turret keeps its own parts, so they go with it
        if (summon->GetEntry() == NPC_HARPOON_FIRE_STATE)
            summon->AI()->DoAction(ACTION_FIRE_STATE_CLEANUP);

        BossAI::SummonedCreatureDespawn(summon);
    }

    void SummonedCreatureDies(Creature* summon, Unit* /*killer*/) override
    {
        if (summon->GetEntry() == NPC_EXPEDITION_ENGINEER)
        {
            _engineersAlive--;
            if (_engineersAlive == 0)
            {
                EntryCheckPredicate pred(NPC_EXPEDITION_COMMANDER);
                summons.DoAction(ACTION_ENGINEER_DEAD, pred);
            }
        }
    }

    uint32 GetData(uint32 id) const override
    {
        if (id == DATA_QUICK_SHAVE_ID)
            return _flyCount <= 1 ? 1 : 0;
        if (id == DATA_PERMA_GROUND)
            return _permaGround ? 1 : 0;
        return 0;
    }

    void HandleMusic(bool active)
    {
        instance->DoUpdateWorldState(WORLD_STATE_RAZORSCALE_MUSIC, active ? 1 : 0);
    }

    void EnterEvadeMode(EvadeReason why) override
    {
        if (why == EVADE_REASON_BOUNDARY && !events.IsInPhase(PHASE_PERMA_GROUND))
            return;
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);

        // Despawn dark rune minions summoned by spawner spells (not tracked by BossAI summons)
        for (uint32 entry : {NPC_DARK_RUNE_GUARDIAN, NPC_DARK_RUNE_WATCHER, NPC_DARK_RUNE_SENTINEL})
        {
            std::list<Creature*> minions;
            me->GetCreatureListWithEntryInGrid(minions, entry, 200.0f);
            for (Creature* creature : minions)
                creature->DespawnOrUnsummon();
        }

        summons.DespawnAll();
        // the home flight starts before Reset() restores this, and her home position is in the air,
        // so without the flag the destination gets clamped down to the arena floor
        me->SetDisableGravity(true);
        _EnterEvadeMode();
        HandleMusic(false);
    }

    void JustDied(Unit* /*killer*/) override
    {
        _JustDied();
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        HandleMusic(false);
    }

    void UpdateAI(uint32 diff) override
    {
        // The Defenders and the adds she damages keep her on their threat lists, which stops her own evade check
        // from firing (see Creature::SelectVictim), so the encounter ends here once no player is left to fight her.
        if (me->IsInCombat() && !SelectTarget(SelectTargetMethod::MaxThreat, 0, 0.0f, true))
        {
            EnterEvadeMode(EVADE_REASON_NO_HOSTILES);
            return;
        }

        if (!UpdateVictim())
            return;

        events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_BERSERK:
                    Talk(EMOTE_BERSERK);
                    DoCastSelf(SPELL_BERSERK, true);
                    break;
                case EVENT_FIREBALL_AIR:
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 200.0f, true))
                        DoCast(target, SPELL_FIREBALL);
                    events.Repeat(3s, 4s);
                    break;
                case EVENT_DEVOURING_FLAME:
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 200.0f, true))
                        DoCast(target, SPELL_DEVOURING_FLAME);
                    events.Repeat(_permaGround ? Seconds(10) : Seconds(6), _permaGround ? Seconds(12) : Seconds(12));
                    break;
                case EVENT_SUMMON_MINIONS:
                {
                    uint8 count = RAID_MODE<uint8>(2, urand(2, 4));
                    uint32 delay = 5;
                    for (uint8 i = 0; i < count; ++i)
                    {
                        events.ScheduleEvent(EVENT_SUMMON_MINIONS_DELAYED, Milliseconds(delay * 1000), 0, PHASE_AIR);
                        delay += urand(2, 5);
                    }
                    events.Repeat(48s);
                    break;
                }
                case EVENT_SUMMON_MINIONS_DELAYED:
                    SummonMinions();
                    break;
                case EVENT_FLAME_BREATH:
                    me->SetFacingTo(RazorLandPos.GetOrientation());
                    me->RemoveAura(SPELL_STUN_SELF);
                    Talk(EMOTE_BREATH);
                    DoCastAOE(SPELL_FLAME_BREATH);
                    events.ScheduleEvent(EVENT_WING_BUFFET, 3230ms, 0, PHASE_GROUND);
                    break;
                case EVENT_FLAME_BREATH_GROUNDED:
                    Talk(EMOTE_BREATH);
                    if (Unit* victim = me->GetVictim())
                        DoCast(victim, SPELL_FLAME_BREATH);
                    events.Repeat(21s);
                    break;
                case EVENT_WING_BUFFET:
                    DoCastSelf(SPELL_WING_BUFFET);
                    {
                        EntryCheckPredicate trapperPred(NPC_EXPEDITION_TRAPPER);
                        summons.DoAction(ACTION_STOP_CONTROLLERS, trapperPred);
                        EntryCheckPredicate commanderPred(NPC_EXPEDITION_COMMANDER);
                        summons.DoAction(ACTION_STOP_CONTROLLERS, commanderPred);
                    }
                    events.ScheduleEvent(EVENT_FIREBOLT, 2s, 0, PHASE_GROUND);
                    events.ScheduleEvent(EVENT_RESUME_AIR, 4s, 0, PHASE_GROUND);
                    break;
                case EVENT_RESUME_AIR:
                {
                    // the fire is up, so the turrets break before the engineers go out again
                    EntryCheckPredicate fireStatePred(NPC_HARPOON_FIRE_STATE);
                    summons.DoAction(ACTION_FIRE_STATE_BREAK, fireStatePred);

                    me->SetDisableGravity(true);
                    events.SetPhase(PHASE_AIR);
                    me->SetReactState(REACT_PASSIVE);
                    me->GetMotionMaster()->MovePoint(POINT_RAZORSCALE_FLIGHT_2, RazorFlightPos2, FORCED_MOVEMENT_NONE, 0.0f, false, false, AnimTier::Fly);
                    EntryCheckPredicate pred(NPC_EXPEDITION_ENGINEER);
                    summons.DoAction(ACTION_REBUILD_TURRETS, pred);
                    break;
                }
                case EVENT_FIREBOLT:
                    DoCastSelf(SPELL_FIREBOLT);
                    break;
                case EVENT_FUSE_ARMOR:
                    if (Unit* victim = me->GetVictim())
                        if (!victim->HasAura(SPELL_FUSED_ARMOR))
                            DoCast(victim, SPELL_FUSE_ARMOR);
                    events.Repeat(12s);
                    break;
                case EVENT_FLAME_BUFFET:
                    DoCastSelf(SPELL_FLAME_BUFFET);
                    events.Repeat(8s);
                    break;
                case EVENT_RESUME_CHASE:
                    me->SetCombatMovement(true);
                    if (Unit* victim = me->GetVictim())
                        me->GetMotionMaster()->MoveChase(victim);
                    break;
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }

        if (events.IsInPhase(PHASE_PERMA_GROUND))
            DoMeleeAttackIfReady();
    }

private:
    uint8 _engineersAlive{};
    uint8 _defenderCnt{};
    uint8 _trapperCnt{};
    uint8 _harpoonHits{};
    uint32 _flyCount{};
    bool _permaGround{};
};

struct npc_expedition_commander : public ScriptedAI
{
    explicit npc_expedition_commander(Creature* creature) :
        ScriptedAI(creature),
        _stopCtrl(false)
    { }

    void Reset() override
    {
        me->SetNpcFlag(UNIT_NPC_FLAG_GOSSIP);
    }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_GROUND_PHASE:
                Talk(SAY_COMMANDER_GROUND_PHASE);
                break;
            case ACTION_ENGINEER_DEAD:
                Talk(SAY_COMMANDER_ENGINEERS_DEAD);
                break;
            case ACTION_START_PERMA_GROUND:
                StopControllers();
                break;
            case ACTION_STOP_CONTROLLERS:
                if (_stopCtrl)
                    return;
                _stopCtrl = true;
                StopControllers();
                break;
            default:
                break;
        }
    }

    void StopControllers()
    {
        std::list<Creature*> creatureList;
        me->GetCreatureListWithEntryInGrid(creatureList, NPC_RAZORSCALE_CONTROLLER, 100.0f);
        for (Creature* controller : creatureList)
            controller->InterruptNonMeleeSpells(false);
        _stopCtrl = false;
    }

    void sGossipSelect(Player* player, uint32 /*sender*/, uint32 /*action*/) override
    {
        CloseGossipMenuFor(player);

        InstanceScript* instance = me->GetInstanceScript();
        if (!instance)
            return;

        Creature* razorscale = instance->GetCreature(BOSS_RAZORSCALE);
        if (!razorscale || razorscale->IsInCombat())
            return;

        scheduler.Schedule(2s, [this](TaskContext)
        {
            Talk(SAY_COMMANDER_AGGRO);
        });

        razorscale->SetImmuneToPC(false);
        razorscale->AI()->DoAction(ACTION_START_FIGHT);
        me->RemoveNpcFlag(UNIT_NPC_FLAG_GOSSIP);
    }

    void UpdateAI(uint32 diff) override
    {
        scheduler.Update(diff);
        ScriptedAI::UpdateAI(diff);
    }

private:
    bool _stopCtrl;
};

struct npc_expedition_defender : public ScriptedAI
{
    explicit npc_expedition_defender(Creature* creature) : ScriptedAI(creature), _idx(0)
    {
        me->SetRegeneratingHealth(false);
    }

    // EnterEvadeMode strips auras before it calls this, so a Defender evading between add waves would lose
    // Threat for the rest of the fight. Fresh ones are summoned out of combat and still wait for the pull.
    void Reset() override
    {
        if (InstanceScript* instance = me->GetInstanceScript())
            if (Creature* razorscale = instance->GetCreature(BOSS_RAZORSCALE))
                if (razorscale->IsInCombat())
                    DoCastSelf(SPELL_THREAT);
    }

    bool CanAIAttack(Unit const* target) const override
    {
        return target && target->GetEntry() != NPC_RAZORSCALE_SPAWNER;
    }

    void SetData(uint32 /*type*/, uint32 value) override
    {
        _idx = value;
    }

    void DoAction(int32 action) override
    {
        if (action != ACTION_START_FIGHT)
            return;

        DoCastSelf(SPELL_THREAT);
        me->GetMotionMaster()->MovePoint(POINT_DEFENDER_ATTACK, DefenderPositions[_idx], FORCED_MOVEMENT_NONE, 8.0f);
    }

    void MovementInform(uint32 type, uint32 pointId) override
    {
        if (type == POINT_MOTION_TYPE && pointId == POINT_DEFENDER_ATTACK)
        {
            me->SetHomePosition(DefenderPositions[_idx]);
            me->RemoveUnitFlag(UNIT_FLAG_IMMUNE_TO_NPC);
        }
    }

private:
    uint8 _idx;
};

struct npc_expedition_trapper : public ScriptedAI
{
    explicit npc_expedition_trapper(Creature* creature) : ScriptedAI(creature), _idx(0)
    {
        me->SetCombatMovement(false);
        me->SetReactState(REACT_PASSIVE);
    }

    void SetData(uint32 /*type*/, uint32 value) override
    {
        _idx = value;
    }

    void DoAction(int32 action) override
    {
        if (!me->IsAlive())
            return;

        switch (action)
        {
            case ACTION_GROUND_PHASE:
                me->GetMotionMaster()->MovePoint(POINT_TRAPPER_HOLD, TrapperPositions[_idx], FORCED_MOVEMENT_NONE, 16.0f);
                break;
            case ACTION_START_FIGHT:
                me->RemoveUnitFlag(UNIT_FLAG_IMMUNE_TO_NPC);
                break;
            case ACTION_STOP_CONTROLLERS:
                me->InterruptNonMeleeSpells(false);
                // the boss sends this as it starts the 1.5 s Wing Buffet cast and the push then takes ~3 s
                scheduler.Schedule(4500ms, [this](TaskContext const&) { me->GetMotionMaster()->MoveTargetedHome(); });
                break;
            default:
                break;
        }
    }

    void MovementInform(uint32 type, uint32 pointId) override
    {
        if (type != POINT_MOTION_TYPE || pointId != POINT_TRAPPER_HOLD)
            return;

        DoCastSelf(SPELL_SHACKLE);
    }

    void UpdateAI(uint32 diff) override
    {
        scheduler.Update(diff);
    }

private:
    uint8 _idx;
};

struct npc_expedition_engineer : public NullCreatureAI
{
    explicit npc_expedition_engineer(Creature* creature) : NullCreatureAI(creature), _instance(creature->GetInstanceScript()), _state(0), _timer(0), _harpoonGUID()
    { }

    void Reset() override
    {
        _state = 0;
        _timer = 0;
        _harpoonGUID.Clear();
        scheduler.CancelAll();
        me->SetReactState(REACT_PASSIVE);
    }

    void DoAction(int32 action) override
    {
        if (!me->IsAlive())
            return;

        switch (action)
        {
            case ACTION_PREPARE_TURRETS:
                AnnounceRepairs();
                break;
            case ACTION_START_FIGHT:
                StartRepairing();
                break;
            case ACTION_REBUILD_TURRETS:
                AnnounceRebuild();
                StartRepairing();
                break;
            case ACTION_START_PERMA_GROUND:
                scheduler.CancelAll();
                StopRepairing();
                break;
            default:
                break;
        }
    }

    void AnnounceRepairs()
    {
        if (!IsEast())
            return;

        Talk(SAY_ENGINEER_PREPARE);
        scheduler.Schedule(30s, [this](TaskContext) { Talk(SAY_ENGINEER_START_REPAIR); });
    }

    void AnnounceRebuild()
    {
        if (!IsEast())
            return;

        // the first cycle's two lines are not repeated: later cycles only say this, 30 s after take-off
        scheduler.Schedule(30s, [this](TaskContext) { Talk(SAY_ENGINEER_FIRES_OUT); });
    }

    void StartRepairing()
    {
        _state = 1;
        _timer = 0;
        _harpoonGUID.Clear();
        me->RemoveUnitFlag(UNIT_FLAG_IMMUNE_TO_NPC);
    }

    void StopRepairing()
    {
        _state = 0;
        _harpoonGUID.Clear();
        me->SetUInt32Value(UNIT_NPC_EMOTESTATE, EMOTE_STATE_STAND);
        me->GetMotionMaster()->MoveTargetedHome();
    }

    [[nodiscard]] bool IsEast() const
    {
        return me->GetHomePosition().GetPositionX() > 594.0f;
    }

    void UpdateAI(uint32 diff) override
    {
        scheduler.Update(diff);

        if (_state == 0)
            return;

        if (_timer <= diff)
        {
            _timer = 3000;
            if (_harpoonGUID)
            {
                if (Creature* fireState = ObjectAccessor::GetCreature(*me, _harpoonGUID))
                {
                    // caught fire: let it burn out
                    if (fireState->AI()->GetData(FIRE_STATE_BURNING))
                    {
                        me->SetUInt32Value(UNIT_NPC_EMOTESTATE, EMOTE_STATE_STAND);
                        _harpoonGUID.Clear();
                    }
                    else if (me->GetExactDist2dSq(fireState) <= 25.0f)
                    {
                        if (me->GetUInt32Value(UNIT_NPC_EMOTESTATE) != EMOTE_STATE_WORK)
                            me->SetUInt32Value(UNIT_NPC_EMOTESTATE, EMOTE_STATE_WORK);

                        if (std::fabs(me->GetOrientation() - me->GetAngle(fireState)) > M_PI / 4)
                            me->SetFacingToObject(fireState);

                        fireState->AI()->DoAction(ACTION_FIRE_STATE_REPAIR);
                        if (fireState->AI()->GetData(FIRE_STATE_REPAIR))
                            _harpoonGUID.Clear();
                    }
                }
                else
                    _harpoonGUID.Clear(); // gone, pick another
            }
            if (!_harpoonGUID)
            {
                Creature* razorscale = _instance->GetCreature(BOSS_RAZORSCALE);
                if (!razorscale || !razorscale->IsInCombat() || razorscale->AI()->GetData(DATA_PERMA_GROUND))
                {
                    StopRepairing();
                    return;
                }
                std::list<Creature*> fireStates;
                me->GetCreaturesWithEntryInRange(fireStates, 300.0f, NPC_HARPOON_FIRE_STATE);
                fireStates.sort([](Creature const* first, Creature const* second) { return first->GetPositionX() < second->GetPositionX(); });
                bool burning = false;
                for (Creature* fireState : fireStates)
                {
                    if (fireState->AI()->GetData(FIRE_STATE_REPAIR))
                        continue;

                    // burning yet: keep waiting
                    if (fireState->AI()->GetData(FIRE_STATE_BURNING))
                    {
                        burning = true;
                        continue;
                    }

                    float ang = rand_norm() * M_PI;
                    me->GetMotionMaster()->MovePoint(0, fireState->GetPositionX() + 3.0f * cos(ang), fireState->GetPositionY() + 3.0f * std::sin(ang), fireState->GetPositionZ());
                    _harpoonGUID = fireState->GetGUID();
                    return;
                }
                // all repaired, or all remaining ones burning: retry next tick
                if (!burning)
                    StopRepairing();
            }
        }
        else
            _timer -= diff;
    }

private:
    InstanceScript* _instance;
    uint8 _state;
    uint16 _timer;
    ObjectGuid _harpoonGUID;
};

struct npc_razorscale_spawner : public ScriptedAI
{
    explicit npc_razorscale_spawner(Creature* creature) : ScriptedAI(creature)
    { }

    void Reset() override
    {
        me->setActive(true);
        me->SetReactState(REACT_PASSIVE);
        scheduler.Schedule(1s, [this](TaskContext) { DoCastSelf(SPELL_SUMMON_MOLE_MACHINE); })
            .Schedule(6s, [this](TaskContext)
        {
            // A mole machine either spawns a Sentinel alone (25% chance) or a pack of Dark Rune Dwarves
            if (roll_chance_i(25))
                DoCastSelf(SPELL_TRIGGER_SUMMON_IRON_VRYKUL);
            else
                DoCastSelf(DwarfSummonSpells[urand(0, 2)]);
        });
    }

    void UpdateAI(uint32 diff) override
    {
        scheduler.Update(diff);
    }
};

struct npc_razorscale_harpoon_fire_state : public NullCreatureAI
{
    explicit npc_razorscale_harpoon_fire_state(Creature* creature) : NullCreatureAI(creature), _index(0), _repairProgress(0)
    { }

    void Reset() override
    {
        _index = TurretIndexAt(*me);
        _repairProgress = 0;
        _gunGUID.Clear();
        _propGUID.Clear();

        // a part is an independent GO, not a summon of this NPC
        Position const& pos = BrokenHarpoonPos[_index];
        if (GameObject* prop = me->SummonGameObject(GO_RAZOR_BROKEN_HARPOON, pos.GetPositionX(), pos.GetPositionY(),
                pos.GetPositionZ(), pos.GetOrientation(), 0.0f, 0.0f, -0.8987932f, 0.4383728f, 0, true, GO_SUMMON_TIMED_DESPAWN))
            _propGUID = prop->GetGUID();
    }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_FIRE_STATE_BREAK:
            {
                RemovePart(_gunGUID);
                _repairProgress = 0;

                // the Firebolt usually puts this fire up
                if (!me->HasAura(SPELL_HARPOON_FIRE_STATE))
                    DoCastSelf(SPELL_HARPOON_FIRE_STATE);

                Position const& pos = BrokenHarpoonPos[_index];
                if (GameObject* prop = me->SummonGameObject(GO_RAZOR_BROKEN_HARPOON, pos.GetPositionX(), pos.GetPositionY(),
                        pos.GetPositionZ(), pos.GetOrientation(), 0.0f, 0.0f, -0.8987932f, 0.4383728f, 0, true, GO_SUMMON_TIMED_DESPAWN))
                    _propGUID = prop->GetGUID();
                break;
            }
            case ACTION_FIRE_STATE_REPAIR:
            {
                if (!_gunGUID.IsEmpty() || me->HasAura(SPELL_HARPOON_FIRE_STATE))
                    break;

                if (++_repairProgress < FIRE_STATE_MAX_PROGRESS)
                    break;

                Position const& pos = HarpoonPositions[_index];
                GameObject* gun = me->SummonGameObject(HarpoonEntry(_index, me->GetMap()->Is25ManRaid()), pos.GetPositionX(),
                    pos.GetPositionY(), pos.GetPositionZ(), pos.GetOrientation(), 0.0f, 0.0f, -0.573576f, 0.8191524f, 0, true,
                    GO_SUMMON_TIMED_DESPAWN);
                if (!gun)
                {
                    --_repairProgress;
                    break;
                }

                _gunGUID = gun->GetGUID();
                RemovePart(_propGUID);
                break;
            }
            case ACTION_START_PERMA_GROUND:
                RemovePart(_gunGUID);
                _repairProgress = 0;
                break;
            case ACTION_FIRE_STATE_CLEANUP:
                RemovePart(_gunGUID);
                RemovePart(_propGUID);
                break;
            default:
                break;
        }
    }

    [[nodiscard]] uint32 GetData(uint32 id) const override
    {
        if (id == FIRE_STATE_REPAIR)
            return _gunGUID.IsEmpty() ? 0 : 1;
        if (id == FIRE_STATE_BURNING)
            return me->HasAura(SPELL_HARPOON_FIRE_STATE) ? 1 : 0;
        return 0;
    }

private:
    void RemovePart(ObjectGuid& guid)
    {
        if (GameObject* part = ObjectAccessor::GetGameObject(*me, guid))
            part->RemoveFromWorld();

        guid.Clear();
    }

    uint8 _index;
    uint8 _repairProgress;
    ObjectGuid _gunGUID;
    ObjectGuid _propGUID;
};

struct npc_razorscale_devouring_flame : public NullCreatureAI
{
    explicit npc_razorscale_devouring_flame(Creature* creature) : NullCreatureAI(creature)
    { }

    void Reset() override
    {
        me->SetReactState(REACT_PASSIVE);
        DoCastSelf(SPELL_DEVOURING_FLAME_GROUND, true);
    }

    void EnterEvadeMode(EvadeReason /*why*/) override
    { }
};

struct npc_razorscale_dark_rune_watcher : public ScriptedAI
{
    explicit npc_razorscale_dark_rune_watcher(Creature* creature) : ScriptedAI(creature), _instance(creature->GetInstanceScript())
    { }

    void Reset() override
    {
        _events.Reset();
        me->SetReactState(REACT_PASSIVE);
        _events.ScheduleEvent(EVENT_START_COMBAT, 2s);
        if (Creature* razorscale = _instance->GetCreature(BOSS_RAZORSCALE))
            razorscale->AI()->JustSummoned(me);
    }

    bool CanAIAttack(Unit const* target) const override
    {
        return target && target->GetEntry() != NPC_RAZORSCALE && target->GetEntry() != NPC_RAZORSCALE_SPAWNER;
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _events.ScheduleEvent(EVENT_LIGHTNING_BOLT, 5s);
        _events.ScheduleEvent(EVENT_CHAIN_LIGHTNING, 34s);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
        {
            if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 80.0f, true))
                AttackStart(target);

            return;
        }
        _events.Update(diff);
        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_START_COMBAT:
                    me->SetReactState(REACT_AGGRESSIVE);
                    DoZoneInCombat();
                    break;
                case EVENT_LIGHTNING_BOLT:
                    DoCastVictim(SPELL_LIGHTNING_BOLT);
                    _events.Repeat(3s);
                    break;
                case EVENT_CHAIN_LIGHTNING:
                    DoCastVictim(SPELL_CHAIN_LIGHTNING);
                    _events.Repeat(9s, 15s);
                    break;
                default:
                    break;
            }
            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
        DoMeleeAttackIfReady();
    }

private:
    InstanceScript* _instance;
    EventMap _events;
};

struct npc_razorscale_dark_rune_guardian : public ScriptedAI
{
    explicit npc_razorscale_dark_rune_guardian(Creature* creature) : ScriptedAI(creature), _instance(creature->GetInstanceScript()), _killed(false)
    { }

    void Reset() override
    {
        _events.Reset();
        me->SetReactState(REACT_PASSIVE);
        _events.ScheduleEvent(EVENT_START_COMBAT, 2s);
        if (Creature* razorscale = _instance->GetCreature(BOSS_RAZORSCALE))
            razorscale->AI()->JustSummoned(me);
    }

    bool CanAIAttack(Unit const* target) const override
    {
        return target && target->GetEntry() != NPC_RAZORSCALE && target->GetEntry() != NPC_RAZORSCALE_SPAWNER;
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _events.ScheduleEvent(EVENT_STORMSTRIKE, 23s);
    }

    uint32 GetData(uint32 id) const override
    {
        return (id == DATA_IRON_DWARF_ID && _killed) ? 1 : 0;
    }

    void SetData(uint32 id, uint32 value) override
    {
        if (id == DATA_IRON_DWARF_ID)
            _killed = (value != 0);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
        {
            if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 80.0f, true))
                AttackStart(target);
            return;
        }
        _events.Update(diff);
        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = _events.ExecuteEvent())
        {
            if (eventId == EVENT_START_COMBAT)
            {
                me->SetReactState(REACT_AGGRESSIVE);
                DoZoneInCombat();
            }
            else if (eventId == EVENT_STORMSTRIKE)
            {
                DoCastVictim(SPELL_STORMSTRIKE);
                _events.Repeat(13s, 25s);
            }
            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
        DoMeleeAttackIfReady();
    }

private:
    InstanceScript* _instance;
    EventMap _events;
    bool _killed;
};

struct npc_razorscale_dark_rune_sentinel : public ScriptedAI
{
    explicit npc_razorscale_dark_rune_sentinel(Creature* creature) : ScriptedAI(creature), _instance(creature->GetInstanceScript())
    { }
    void Reset() override
    {
        _events.Reset();
        me->SetReactState(REACT_PASSIVE);
        _events.ScheduleEvent(EVENT_START_COMBAT, 2s);
        if (Creature* razorscale = _instance->GetCreature(BOSS_RAZORSCALE))
            razorscale->AI()->JustSummoned(me);
    }

    bool CanAIAttack(Unit const* target) const override
    {
        return target && target->GetEntry() != NPC_RAZORSCALE && target->GetEntry() != NPC_RAZORSCALE_SPAWNER;
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _events.ScheduleEvent(EVENT_HEROIC_STRIKE, 9s);
        _events.ScheduleEvent(EVENT_BATTLE_SHOUT, 15s);
        _events.ScheduleEvent(EVENT_WHIRLWIND, 17s);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
        {
            if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 80.0f, true))
                AttackStart(target);
            return;
        }
        _events.Update(diff);
        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;
        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_START_COMBAT:
                    me->SetReactState(REACT_AGGRESSIVE);
                    DoZoneInCombat();
                    break;
                case EVENT_HEROIC_STRIKE:
                    DoCastVictim(SPELL_HEROIC_STRIKE);
                    _events.Repeat(5s, 9s);
                    break;
                case EVENT_BATTLE_SHOUT:
                    DoCastSelf(SPELL_BATTLE_SHOUT);
                    _events.Repeat(25s);
                    break;
                case EVENT_WHIRLWIND:
                    DoCastSelf(SPELL_WHIRLWIND);
                    _events.Repeat(10s, 13s);
                    break;
                default:
                    break;
            }
            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
        DoMeleeAttackIfReady();
    }

private:
    InstanceScript* _instance;
    EventMap _events;
};

class go_razorscale_harpoon : public GameObjectScript
{
public:
    explicit go_razorscale_harpoon() : GameObjectScript("go_razorscale_harpoon")
    { }

    bool OnGossipHello(Player* /*player*/, GameObject* go) override
    {
        Creature* controller = go->FindNearestCreature(NPC_RAZORSCALE_CONTROLLER, 10.0f);

        uint32 spell = 0;
        switch (go->GetEntry())
        {
            case GO_RAZOR_HARPOON_1:
                spell = SPELL_HARPOON_SHOT_1;
                break;
            case GO_RAZOR_HARPOON_2:
                spell = SPELL_HARPOON_SHOT_2;
                break;
            case GO_RAZOR_HARPOON_3:
                spell = SPELL_HARPOON_SHOT_3;
                break;
            case GO_RAZOR_HARPOON_4:
                spell = SPELL_HARPOON_SHOT_4;
                break;
        }

        if (!spell || !controller)
            return true;

        // spend it only once it fired
        go->SetGameObjectFlag(GO_FLAG_NOT_SELECTABLE);
        controller->CastSpell(controller, spell, true);
        return true;
    }

    struct go_razorscale_harpoonAI : public GameObjectAI
    {
        explicit go_razorscale_harpoonAI(GameObject* go) : GameObjectAI(go)
        { }

        void Reset() override
        {
            _scheduler.Schedule(1s, [this](TaskContext)
            {
                if (Creature* controller = me->FindNearestCreature(NPC_RAZORSCALE_CONTROLLER, 10.0f))
                    controller->AI()->Talk(0);
            });
        }

        void UpdateAI(uint32 diff) override
        {
            _scheduler.Update(diff);
        }

    private:
        TaskScheduler _scheduler;
    };

    GameObjectAI* GetAI(GameObject* go) const override
    {
        return GetUlduarAI<go_razorscale_harpoonAI>(go);
    }
};

class go_razorscale_mole_machine : public GameObjectScript
{
public:
    go_razorscale_mole_machine() : GameObjectScript("go_razorscale_mole_machine")
    { }

    struct go_razorscale_mole_machineAI : public GameObjectAI
    {
        explicit go_razorscale_mole_machineAI(GameObject* go) : GameObjectAI(go)
        { }

        void Reset() override
        {
            me->SetGameObjectFlag(GO_FLAG_NOT_SELECTABLE);
            _scheduler.Schedule(1s, [this](TaskContext) { me->UseDoorOrButton(); }).Schedule(10s, [this](TaskContext) { me->Delete(); });
        }

        void UpdateAI(uint32 diff) override
        {
            _scheduler.Update(diff);
        }

    private:
        TaskScheduler _scheduler;
    };

    GameObjectAI* GetAI(GameObject* go) const override
    {
        return GetUlduarAI<go_razorscale_mole_machineAI>(go);
    }
};

class spell_razorscale_flame_breath : public SpellScript
{
    PrepareSpellScript(spell_razorscale_flame_breath);

    void HandleHit()
    {
        Creature* target = GetHitCreature();
        if (!target || target->GetEntry() != NPC_DARK_RUNE_GUARDIAN || !target->IsAlive())
            return;

        if (GetHitDamage() >= int32(target->GetHealth()))
            target->AI()->SetData(DATA_IRON_DWARF_ID, 1);
    }

    void Register() override
    {
        OnHit += SpellHitFn(spell_razorscale_flame_breath::HandleHit);
    }
};

class spell_razorscale_summon_iron_dwarves : public SpellScript
{
    PrepareSpellScript(spell_razorscale_summon_iron_dwarves);

    bool Validate(SpellInfo const*) override
    {
        return ValidateSpellInfo({SPELL_SUMMON_IRON_DWARF_GUARDIAN, SPELL_SUMMON_IRON_DWARF_WATCHER});
    }

    void HandleScript(SpellEffIndex)
    {
        Unit* caster = GetCaster();
        switch (GetSpellInfo()->Id)
        {
            case SPELL_TRIGGER_SUMMON_IRON_DWARVES:
                caster->CastSpell(caster, SPELL_SUMMON_IRON_DWARF_GUARDIAN, true);
                caster->CastSpell(caster, SPELL_SUMMON_IRON_DWARF_GUARDIAN, true);
                caster->CastSpell(caster, SPELL_SUMMON_IRON_DWARF_WATCHER, true);
                break;
            case SPELL_TRIGGER_SUMMON_IRON_DWARVES_2:
            case SPELL_TRIGGER_SUMMON_IRON_DWARVES_3:
                caster->CastSpell(caster, SPELL_SUMMON_IRON_DWARF_GUARDIAN, true);
                caster->CastSpell(caster, SPELL_SUMMON_IRON_DWARF_WATCHER, true);
                caster->CastSpell(caster, SPELL_SUMMON_IRON_DWARF_WATCHER, true);
                break;
        }
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_razorscale_summon_iron_dwarves::HandleScript, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

class spell_razorscale_fuse_armor : public AuraScript
{
    PrepareAuraScript(spell_razorscale_fuse_armor);

    bool Validate(SpellInfo const*) override
    {
        return ValidateSpellInfo({SPELL_FUSED_ARMOR});
    }

    void HandleFused(AuraEffect const* /*aurEff*/)
    {
        if (GetStackAmount() != GetSpellInfo()->StackAmount)
            return;
        GetTarget()->CastSpell(GetTarget(), SPELL_FUSED_ARMOR, true);
        Remove();
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_razorscale_fuse_armor::HandleFused, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

class spell_razorscale_firebolt : public SpellScript
{
    PrepareSpellScript(spell_razorscale_firebolt);

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        targets.remove_if([](WorldObject* obj) { return obj->GetEntry() != NPC_HARPOON_FIRE_STATE; });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_razorscale_firebolt::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENTRY);
    }
};

class achievement_quick_shave : public AchievementCriteriaScript
{
public:
    achievement_quick_shave() : AchievementCriteriaScript("achievement_quick_shave")
    { }

    bool OnCheck(Player* /*player*/, Unit* target, uint32) override
    {
        return target && target->IsCreature() && target->ToCreature()->AI()->GetData(DATA_QUICK_SHAVE_ID);
    }
};

class achievement_iron_dwarf_medium_rare : public AchievementCriteriaScript
{
public:
    achievement_iron_dwarf_medium_rare() : AchievementCriteriaScript("achievement_iron_dwarf_medium_rare")
    { }

    bool OnCheck(Player* /*player*/, Unit* target, uint32) override
    {
        return target && target->GetAI() && target->GetAI()->GetData(DATA_IRON_DWARF_ID);
    }
};

void AddSC_boss_razorscale()
{
    RegisterUlduarCreatureAI(boss_razorscale);
    RegisterUlduarCreatureAI(npc_expedition_commander);
    RegisterUlduarCreatureAI(npc_expedition_defender);
    RegisterUlduarCreatureAI(npc_expedition_trapper);
    RegisterUlduarCreatureAI(npc_expedition_engineer);
    RegisterUlduarCreatureAI(npc_razorscale_spawner);
    RegisterUlduarCreatureAI(npc_razorscale_harpoon_fire_state);
    RegisterUlduarCreatureAI(npc_razorscale_devouring_flame);
    RegisterUlduarCreatureAI(npc_razorscale_dark_rune_watcher);
    RegisterUlduarCreatureAI(npc_razorscale_dark_rune_guardian);
    RegisterUlduarCreatureAI(npc_razorscale_dark_rune_sentinel);
    new go_razorscale_harpoon();
    new go_razorscale_mole_machine();
    RegisterSpellScript(spell_razorscale_flame_breath);
    RegisterSpellScript(spell_razorscale_summon_iron_dwarves);
    RegisterSpellAndAuraScriptPair(spell_razorscale_fuse_armor, spell_razorscale_fuse_armor);
    RegisterSpellScript(spell_razorscale_firebolt);
    new achievement_quick_shave();
    new achievement_iron_dwarf_medium_rare();
}
