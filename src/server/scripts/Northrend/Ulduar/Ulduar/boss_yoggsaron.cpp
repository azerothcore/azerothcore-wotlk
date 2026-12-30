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
#include "CreatureAI.h"
#include "CreatureScript.h"
#include "DataMap.h"
#include "GameObject.h"
#include "Object.h"
#include "PassiveAI.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "Spell.h"
#include "SpellAuras.h"
#include "SpellHistory.h"
#include "SpellMgr.h"
#include "SpellScript.h"
#include "SpellScriptLoader.h"
#include "ulduar.h"

enum YoggSpells
{
    // KEEPERS
    SPELL_KEEPER_ACTIVE                 = 62647,
    SPELL_MIMIRON_PASSIVE               = 62671,
    SPELL_THORIM_PASSIVE                = 62702,
    SPELL_HODIR_PASSIVE                 = 62650,
    SPELL_FREYA_PASSIVE                 = 62670,

    SPELL_DESTABILIZATION_MATRIX        = 65206,
    SPELL_DESTABILIZATION_MATRIX_ATTACK = 65210,
    SPELL_SANITY_WELL_VISUAL            = 63288,
    SPELL_SANITY_WELL_BUFF              = 64169,
    SPELL_PROTECTIVE_GAZE               = 64174, // COOLDOWN 25 SECS BEFORE NEXT USE
    SPELL_HODIR_FLASH_FREEZE            = 64175,
    SPELL_CONJURE_SANITY_WELL           = 64170,

    SPELL_TITANIC_STORM_PASSIVE         = 64171,
    SPELL_WEAKENED                      = 64162,

    SPELL_TELEPORT_PORTAL_VISUAL        = 64416,

    // GLOBAL
    SPELL_SANITY_BASE                   = 63786,
    SPELL_SANITY                        = 63050,
    SPELL_EXTINGUISH_ALL_LIFE           = 64166,
    SPELL_CLOUD_VISUAL                  = 63084,
    SPELL_SUMMON_GUARDIAN_OF_YS         = 63031,
    SPELL_INSANE1                       = 63120,
    SPELL_INSANE2                       = 64464,
    SPELL_INSANE_PERIODIC               = 64554, // this checks if player dc'ed and insanes him instantly after logging in

    // SARA P1
    SPELL_SARAS_FAVOR                       = 63138,
    SPELL_SARAS_FAVOR_TARGET_SELECTOR       = 63747,
    SPELL_SARAS_BLESSING                    = 63134,
    SPELL_SARAS_BLESSING_TARGET_SELECTOR    = 63745,
    SPELL_SARAS_ANGER                       = 63147,
    SPELL_SARAS_ANGER_TARGET_SELECTOR       = 63744,
    SPELL_SHADOWY_BARRIER                   = 64775,

    // GUARDIANS OF YOGG-SARON
    SPELL_SHADOW_NOVA                   = 62714,
    SPELL_SHADOW_NOVA_SARA              = 65719,
    SPELL_DARK_VOLLEY                   = 63038,

    // SARA P2
    SPELL_RIDE_YOGG_SARON_VEHICLE       = 61791,
    SPELL_SARA_PSYCHOSIS_10             = 63795,
    SPELL_SARA_PSYCHOSIS_25             = 65301,
    SPELL_MALADY_OF_THE_MIND            = 63830,
    SPELL_MALADY_OF_THE_MIND_TRIGGER    = 63881,
    SPELL_BRAIN_LINK                    = 63802,
    SPELL_BRAIN_LINK_DAMAGE             = 63803,
    SPELL_BRAIN_LINK_OK                 = 63804,

    SPELL_DEATH_RAY                     = 63891,
    SPELL_DEATH_RAY_DAMAGE_VISUAL       = 63886,
    SPELL_DEATH_RAY_ORIGIN_VISUAL       = 63893,
    SPELL_DEATH_RAY_WARNING             = 63882,
    SPELL_DEATH_RAY_DAMAGE              = 63883,
    SPELL_DEATH_RAY_DAMAGE_REAL         = 63884,
    SPELL_DEATH_RAY_SUMMON_1            = 63887, // serverside, one per ray
    SPELL_DEATH_RAY_SUMMON_2            = 63888,
    SPELL_DEATH_RAY_SUMMON_3            = 63889,
    SPELL_DEATH_RAY_SUMMON_4            = 63890,

    // YOGG-SARON P2
    SPELL_SHADOW_BARRIER                = 63894,
    SPELL_KNOCK_AWAY                    = 64022,

    // TENTACLES
    SPELL_VOID_ZONE_SMALL               = 64384,
    SPELL_VOID_ZONE_LARGE               = 64017,
    SPELL_TENTACLE_ERUPT                = 64144,

    // CRUSHER TENTACLE
    SPELL_CRUSH                         = 64146,
    SPELL_DIMINISH_POWER                = 64145,
    SPELL_DIMINISH_POWER_PROC           = 64148,
    SPELL_FOCUSED_ANGER                 = 57688,

    // CONSTRICTOR TENTACLE
    SPELL_CONSTRICTOR_TENTACLE          = 64132,
    SPELL_CONSTRICTOR_TENTACLE_SUMMON   = 64133,
    SPELL_LUNGE                         = 64123,
    SPELL_SQUEEZE                       = 64125,

    // CORRUPTOR TENTACLE
    SPELL_APATHY                        = 64156,
    SPELL_BLACK_PLAGUE                  = 64153,
    SPELL_CURSE_OF_DOOM                 = 64157,
    SPELL_DRAINING_POISON               = 64152,

    // MISC
    SPELL_REVEALED_TENTACLE             = 64012,
    SPELL_IN_THE_MAWS_OF_THE_OLD_GOD    = 64184,

    // BRAIN OF YOGG-SARON
    SPELL_SHATTERED_ILLUSION            = 64173,
    SPELL_INDUCE_MADNESS                = 64059,
    SPELL_BRAIN_HURT_VISUAL             = 64361,

    // PORTALS
    SPELL_TELEPORT_TO_CHAMBER           = 63997,
    SPELL_TELEPORT_TO_ICECROWN          = 63998,
    SPELL_TELEPORT_TO_STORMWIND         = 63989,
    SPELL_TELEPORT_BACK                 = 63992,
    SPELL_CANCEL_ILLUSION_AURA          = 63993,

    // LAUGHING SKULL AND INFLUENCE TENTACLE AND OTHERS
    SPELL_LUNATIC_GAZE                  = 64167,
    SPELL_GRIM_REPRISAL                 = 63305,
    SPELL_GRIM_REPRISAL_DAMAGE          = 64039,
    SPELL_DEATHGRASP                    = 63037,

    // YOGG-SARON P3
    SPELL_LUNATIC_GAZE_YS               = 64163,
    SPELL_DEAFENING_ROAR                = 64189,
    SPELL_SHADOW_BEACON                 = 64465,
    SPELL_DEATH_ANIMATION               = 64165,

    // IMMORTAL GUARDIAN
    SPELL_SIMPLE_TELEPORT               = 64195,
    SPELL_EMPOWERED                     = 65294,
    SPELL_EMPOWERED_PASSIVE             = 64161,
    SPELL_DRAIN_LIFE                    = 64159,
    SPELL_RECENTLY_SPAWNED              = 64497,
};

enum YoggEvents
{
    EVENT_SARA_P1_DOORS_CLOSE           = 1,
    EVENT_SARA_P1_SUMMON                = 2,
    EVENT_SARA_P1_SPELLS                = 3,
    EVENT_SARA_P1_BERSERK               = 4,

    EVENT_SARA_P2_START                 = 10,
    EVENT_SARA_P2_SUMMON_T1             = 11,
    EVENT_SARA_P2_SUMMON_T2             = 12,
    EVENT_SARA_P2_SUMMON_T3             = 13,
    EVENT_SARA_P2_BRAIN_LINK            = 14,
    EVENT_SARA_P2_DEATH_RAY             = 15,
    EVENT_SARA_P2_MALADY                = 16,
    EVENT_SARA_P2_PSYCHOSIS             = 17,
    EVENT_SARA_P2_OPEN_PORTALS          = 18,
    EVENT_SARA_P2_REMOVE_STUN           = 19,
    EVENT_SARA_P2_SPAWN_START_TENTACLES = 20,

    EVENT_YS_LUNATIC_GAZE               = 30,
    EVENT_YS_DEAFENING_ROAR             = 31,
    EVENT_YS_SUMMON_GUARDIAN            = 32,
    EVENT_YS_SHADOW_BEACON              = 33,

    EVENT_DEATH_RAY_WARNING             = 35,
    EVENT_DEATH_RAY_ACTIVE              = 36,
    EVENT_DEATH_RAY_MOVE                = 37,

    EVENT_SARA_WIPE_OPEN_DOOR           = 40,
    EVENT_SARA_WIPE_RESPAWN             = 41,

    EVENT_GUARDIAN_SPAWN_VISUAL         = 45,
    EVENT_GUARDIAN_SPAWN_RELEASE        = 46,
    EVENT_GUARDIAN_DRAIN_LIFE           = 47,
};

enum NPCsGOs
{
    // NPCs
    NPC_OMINOUS_CLOUD                   = 33292,
    NPC_GUARDIAN_OF_YS                  = 33136,
    NPC_SANITY_WELL                     = 33991,
    NPC_YOGG_SARON                      = 33288,
    NPC_YOGG_SARON_VISION               = 33552,

    NPC_CRUSHER_TENTACLE                = 33966, // 50 secs ?
    NPC_CONSTRICTOR_TENTACLE            = 33983, // 15-20 secs ?
    NPC_CORRUPTOR_TENTACLE              = 33985, // 30-40 secs ?

    NPC_INFLUENCE_TENTACLE              = 33943,
    NPC_DEATH_RAY                       = 33881,
    NPC_DEATH_ORB                       = 33882,
    NPC_DESCEND_INTO_MADNESS            = 34072,
    NPC_LAUGHING_SKULL                  = 33990,

    NPC_IMMORTAL_GUARDIAN               = 33988,
    NPC_MARKED_IMMORTAL_GUARDIAN        = 36064,

    // CHAMBER ILLUSION
    NPC_CONSORT_FIRST                   = 33716,
    NPC_CONSORT_LAST                    = 33720,
    NPC_ALEXTRASZA                      = 33536,
    NPC_MALYGOS                         = 33535,
    NPC_NELTHARION                      = 33523,
    NPC_YSERA                           = 33495,
    GO_DRAGON_SOUL                      = 194462,

    // ICECROWN ILLUSION
    NPC_DEATHSWORN_ZEALOT               = 33567,
    NPC_LICH_KING                       = 33441,
    NPC_IMMOLATED_CHAMPION              = 33442,

    // STORMWIND ILLUSION
    NPC_SUIT_OF_ARMOR                   = 33433,
    NPC_GARONA                          = 33436,
    NPC_KING_LLANE                      = 33437,

    // GOs
    GO_DOORS                            = 194773,
    GO_FLEE_TO_THE_SURFACE_PORTAL       = 194625,
    GO_CHAMBER_ILLUSION_DOORS           = 194635,
    GO_ICECROWN_ILLUSION_DOORS          = 194636,
    GO_STORMWIND_ILLUSION_DOORS         = 194637,

    // MODELs
    SARA_TRANSFORM_MODEL                = 29182,
};

enum Misc
{
    ACTION_ACTIVATE_KEEPER              = -19,
    ACTION_VOICE_STOP                   = -18,
    ACTION_VOICE_START                  = -17,
    ACTION_UNSUMMON_CLOUDS              = -16,
    ACTION_DESPAWN_ADDS                 = -15,
    ACTION_START_SUMMONING              = -14,
    ACTION_YOGG_SARON_APPEAR            = -13,
    ACTION_YOGG_SARON_DEATH             = -12,
    ACTION_YOGG_SARON_START_YELL        = -11,
    ACTION_YOGG_SARON_OPEN_PORTAL_YELL  = -10,
    ACTION_INFLUENCE_TENTACLE_DIED      = -9,
    ACTION_BRAIN_DAMAGED                = -8,
    ACTION_REMOVE_STUN                  = -7,
    ACTION_YOGG_SARON_START_P3          = -6,
    ACTION_YOGG_SARON_HARD_MODE         = -5,
    ACTION_YOGG_SARON_SHADOW_BEACON     = -4,
    ACTION_THORIM_START_STORM           = -3,
    ACTION_FAILED_DRIVE_ME_CRAZY        = -2,

    ACTION_ILLUSION_DRAGONS             = 1,
    ACTION_ILLUSION_ICECROWN            = 2,
    ACTION_ILLUSION_STORMWIND           = 3,

    // creature_summon_groups for the brain (33890)
    SUMMON_GROUP_CHAMBER_TENTACLES      = 1,
    SUMMON_GROUP_ICECROWN_TENTACLES     = 2,
    SUMMON_GROUP_STORMWIND_TENTACLES    = 3,

    SUMMON_GROUP_CLOUDS                 = 0,

    // ACTION_SARA_UPDATE_SUMMON_KEEPERS = 4, // defined in ulduar.h

    EVENT_PHASE_ONE                     = 1,
    EVENT_PHASE_TWO                     = 2,
    EVENT_PHASE_THREE                   = 3,
    EVENT_PHASE_WIPE_RECOVERY           = 4,

    CRITERIA_NOT_GETTING_OLDER          = 21001,

    // YOGG-SARON (laugh)
    YS_P3_LUNATIC_GAZE                  = 15757,

    DATA_GET_KEEPERS_COUNT              = 1,
    DATA_GET_CURRENT_ILLUSION           = 2,
    DATA_GET_SARA_PHASE                 = 3,
    DATA_GET_DRIVE_ME_CRAZY             = 4,
    DATA_YOGG_SARON_HEALTH              = 5,

    LOOT_MODE_REFORGED_HAMMER = 32
};

struct LocationsXY
{
    float x, y, z;
};

const Position KeepersPos[4] =
{
    {1939.32f,   42.165f, 338.415f, 5.17955f}, // Freya
    {1939.13f, -90.8332f, 338.415f, 1.00123f}, // Hodir
    {2036.81f,  25.6646f, 338.415f, 3.74227f}, // Mimiron
    {2036.59f, -73.8499f, 338.415f, 2.34819f}  // Thorim
};

const uint32 TABLE_KEEPER_ENTRY[4] = {NPC_FREYA_KEEPER, NPC_HODIR_KEEPER, NPC_MIMIRON_KEEPER, NPC_THORIM_KEEPER};

static LocationsXY yoggPortalLoc[] =
{
    {1964.60f, -42.71f, 325.08f},
    {1986.94f, -46.21f, 324.98f},
    {1989.50f,  -6.70f, 325.08f},
    {1965.52f,  -8.09f, 324.95f},
    {2000.84f, -25.40f, 325.19f},
    {1960.22f, -26.14f, 325.01f},
    {1976.30f, -47.83f, 325.11f},
    {1997.69f, -37.46f, 325.04f},
    {1998.07f, -13.36f, 325.17f},
    {1976.99f,  -3.96f, 325.17f}
};

enum Texts
{
    // Sara
    SAY_SARA_ULDUAR_SCREAM_0            = 0, // Unused
    SAY_SARA_ULDUAR_SCREAM_1            = 1, // Unused
    SAY_SARA_AGGRO                      = 2,
    SAY_SARA_FERVOR_HIT                 = 3,
    SAY_SARA_ANGER                      = 4, // Comment in DB is for BLESSING_HIT, but it's wrong.
    SAY_SARA_KILL                       = 5,
    SAY_SARA_TRANSFORM_1                = 6, // "I am the lucid dream."
    SAY_SARA_TRANSFORM_2                = 7, // "The monster in your nightmares."
    SAY_SARA_TRANSFORM_3                = 8, // "The fiend of a thousand faces."
    SAY_SARA_TRANSFORM_4                = 9, // "Cower before my true form."
    SAY_SARA_DEATH_RAY                  = 10,
    SAY_SARA_PSYCHOSIS_HIT              = 11,

    // Voice of Yogg-Saron
    WHISPER_VOICE_PHASE_1_WIPE          = 0,
    WHISPER_VOICE_INSANE                = 1,

    // Brain of Yogg-Saron
    EMOTE_YOGG_SARON_BRAIN_SHATTERED    = 0,

    // Yogg-Saron
    SAY_YOGG_SARON_SPAWN                = 0,
    SAY_YOGG_SARON_MADNESS              = 1, // Open Portals
    EMOTE_YOGG_SARON_MADNESS            = 2,
    SAY_YOGG_SARON_PHASE_3              = 3,
    SAY_YOGG_SARON_DEAFENING_ROAR       = 4,
    EMOTE_YOGG_SARON_DEAFENING_ROAR     = 5,
    SAY_YOGG_SARON_DEATH                = 6,
    EMOTE_YOGG_SARON_EMPOWERING_SHADOWS = 7, // Shadow Beacon
    EMOTE_YOGG_SARON_BERSERK            = 8,

    // Visions - Text is in order of Roleplay
    // The Assassination of King Llane vision
    SAY_GARONA_1                        = 0,
    SAY_GARONA_2                        = 1,
    SAY_GARONA_3                        = 2,
    SAY_YOGG_1                          = 0,
    SAY_YOGG_2                          = 1,
    SAY_LLANE_1                         = 0,
    SAY_GARONA_4                        = 3,
    SAY_YOGG_3                          = 2,

    // The Forging of the Demon Soul vision
    SAY_NEL_1                           = 0,
    SAY_YAS_1                           = 0,
    SAY_NEL_2                           = 1,
    SAY_MAL_1                           = 0,
    SAY_YOGG_4                          = 5,

    // The Tortured Champion vision
    SAY_LK_1                            = 0,
    SAY_IC_1                            = 0,
    SAY_IC_2                            = 1,
    SAY_LK_2                            = 1,
    SAY_YOGG_5                          = 3,
    SAY_YOGG_6                          = 4,
};

const Position Middle = {1980.28f, -25.5868f, 329.397f, M_PI * 1.5f};

struct boss_yoggsaron_sara : public ScriptedAI
{
    boss_yoggsaron_sara(Creature* creature) : ScriptedAI(creature), summons(creature)
    {
        _instance = creature->GetInstanceScript();
    }

    InstanceScript* _instance;
    EventMap events;
    SummonList summons;

    uint32 _initFight;
    uint8 _summonedGuardiansCount;
    uint32 _p2TalkTimer;
    bool _secondPhase = false;
    float _summonSpeed;
    uint8 _currentIllusion;
    bool _isIllusionReversed;
    bool _isWipeRecovering = false;
    bool _deathRayAnnounce = true;

    void AttackStart(Unit*) override { }
    void MoveInLineOfSight(Unit*) override { }

    void JustSummoned(Creature* summon) override
    {
        summons.Summon(summon);

        // Sniffed: the yell accompanies every other Death Ray cast, starting with the first
        if (summon->GetEntry() == NPC_DEATH_ORB)
        {
            if (_deathRayAnnounce)
                Talk(SAY_SARA_DEATH_RAY);
            _deathRayAnnounce = !_deathRayAnnounce;
        }
    }

    void SpawnClouds()
    {
        me->SummonCreatureGroup(SUMMON_GROUP_CLOUDS);
    }

    void EnterEvadeMode(EvadeReason why) override
    {
        if (!_EnterEvadeMode(why))
            return;

        // NearTeleportTo does not dismount creatures from vehicles
        me->ExitVehicle();
        Position pos = me->GetHomePosition();
        me->NearTeleportTo(pos.GetPositionX(), pos.GetPositionY(), pos.GetPositionZ(), pos.GetOrientation());

        HandleWipeRecovery();
    }

    void EnableSara(bool apply)
    {
        if (apply)
        {
            me->RemoveUnitFlag(UNIT_FLAG_DISABLE_MOVE);
            me->DisableRotate(false);
            me->ClearUnitState(UNIT_STATE_ROOT);
        }
        else
        {
            me->SetUnitFlag(UNIT_FLAG_DISABLE_MOVE);
            me->DisableRotate(true);
            me->AddUnitState(UNIT_STATE_ROOT);
        }
    }

    void HandleWipeRecovery()
    {
        _isWipeRecovering = true;
        Reset();
        me->SetVisible(false);

        events.SetPhase(EVENT_PHASE_WIPE_RECOVERY);
        events.ScheduleEvent(EVENT_SARA_WIPE_OPEN_DOOR, 20s, 0, EVENT_PHASE_WIPE_RECOVERY);
        events.ScheduleEvent(EVENT_SARA_WIPE_RESPAWN, 30s, 0, EVENT_PHASE_WIPE_RECOVERY);
        me->setActive(true);
    }

    void Reset() override
    {
        // Whisper only on a real phase 1 wipe, not on the initial reset
        if (!_secondPhase && _instance && _instance->GetBossState(BOSS_YOGGSARON) == IN_PROGRESS)
        {
            if (Creature* voice = _instance->GetCreature(DATA_VOICE_OF_YOGG_SARON))
            {
                me->GetMap()->DoForAllPlayers([&](Player* player)
                {
                    voice->AI()->Talk(WHISPER_VOICE_PHASE_1_WIPE, player);
                });
            }
        }

        summons.DoAction(ACTION_DESPAWN_ADDS);
        events.Reset();
        summons.DespawnAll();

        if (!_isWipeRecovering)
        {
            me->SetVisible(true);
            SpawnClouds();
            UpdateKeeperSpawns();
        }

        me->SetDisplayId(me->GetNativeDisplayId());
        me->SetDisableGravity(true);
        me->SetFaction(FACTION_FRIENDLY);
        me->SetFullHealth();
        me->ClearUnitState(UNIT_STATE_EVADE);
        EnableSara(false);

        _initFight = 1;
        _summonedGuardiansCount = 0;
        _p2TalkTimer = 0;
        _secondPhase = false;
        _deathRayAnnounce = true;
        _summonSpeed = 1.0f;
        _currentIllusion = urand(1, 3);
        _isIllusionReversed = urand(0, 1);

        if (_instance)
        {
            _instance->DoStopTimedAchievement(ACHIEVEMENT_TIMED_TYPE_EVENT, CRITERIA_NOT_GETTING_OLDER);
            _instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_SANITY);
            if (Creature* voice = _instance->GetCreature(DATA_VOICE_OF_YOGG_SARON))
                voice->AI()->DoAction(ACTION_VOICE_STOP);
            if (!_isWipeRecovering)
            {
                _instance->SetBossState(BOSS_YOGGSARON, NOT_STARTED);
                if (GameObject* go = _instance->GetGameObject(DATA_YOGG_SARON_DOORS))
                    go->SetGoState(GO_STATE_ACTIVE);
            }
        }
    }

    void InitFight(Unit* target)
    {
        if (!_instance)
            return;

        _instance->DoStartTimedAchievement(ACHIEVEMENT_TIMED_TYPE_EVENT, CRITERIA_NOT_GETTING_OLDER);
        _instance->SetBossState(BOSS_YOGGSARON, IN_PROGRESS);
        me->SetInCombatWithZone();
        AttackStart(target);

        DespawnGossipKeepers();
        summons.DoZoneInCombat();

        if (Creature* voice = _instance->GetCreature(DATA_VOICE_OF_YOGG_SARON))
            voice->AI()->DoAction(ACTION_VOICE_START);

        // Keepers are friendly to players and never enter combat, activate them directly
        ActivateKeepers();

        events.ScheduleEvent(EVENT_SARA_P1_DOORS_CLOSE, 15s, 0, EVENT_PHASE_ONE);
        events.ScheduleEvent(EVENT_SARA_P1_BERSERK, 15min, 0, 0);
        events.ScheduleEvent(EVENT_SARA_P1_SUMMON, 0ms, 0, EVENT_PHASE_ONE);
        events.SetPhase(EVENT_PHASE_ONE);

        Talk(SAY_SARA_AGGRO);
        me->setActive(true);
    }

    void DespawnGossipKeepers()
    {
        static uint32 const gossipData[] =
        {
            DATA_FREYA_GOSSIP, DATA_HODIR_GOSSIP,
            DATA_MIMIRON_GOSSIP, DATA_THORIM_GOSSIP
        };
        for (uint8 i = KEEPER_FREYA; i <= KEEPER_THORIM; i++)
            if (Creature* keeper = _instance->GetCreature(gossipData[i]))
                keeper->DespawnOrUnsummon();
    }

    void UpdateKeeperSpawns()
    {
        uint32 watchersMask = _instance->GetPersistentData(
            PERSISTENT_DATA_WATCHERS_MASK);
        for (uint8 i = KEEPER_FREYA; i <= KEEPER_THORIM; i++)
        {
            if (watchersMask & (1 << i))
            {
                if (!summons.HasEntry(TABLE_KEEPER_ENTRY[i]))
                    me->SummonCreature(TABLE_KEEPER_ENTRY[i], KeepersPos[i]);
            }
        }
    }

    void ActivateKeepers()
    {
        for (SummonList::const_iterator itr = summons.begin(); itr != summons.end(); ++itr)
        {
            Creature* summon = ObjectAccessor::GetCreature(*me, *itr);
            if (!summon)
                continue;

            for (uint8 i = KEEPER_FREYA; i <= KEEPER_THORIM; i++)
                if (summon->GetEntry() == TABLE_KEEPER_ENTRY[i])
                    summon->AI()->DoAction(ACTION_ACTIVATE_KEEPER);
        }
    }

    void InformCloud()
    {
        Creature* cloud = nullptr;
        for (SummonList::const_iterator itr = summons.begin(); itr != summons.end();)
        {
            Creature* summon = ObjectAccessor::GetCreature(*me, *itr);
            ++itr;
            if (!summon || summon->GetEntry() != NPC_OMINOUS_CLOUD || me->GetDistance(summon) < 20)
                continue;

            if ((!cloud || (urand(0, 1) && !summon->HasAura(SPELL_SUMMON_GUARDIAN_OF_YS))))
                cloud = summon;
        }

        if (cloud)
            cloud->AI()->DoAction(ACTION_START_SUMMONING);
    }

    void SpawnTentacle(uint32 entry)
    {
        uint32 dist = urand(38, 48);
        float o = rand_norm() * M_PI * 2;
        float spawnX = me->GetPositionX() + dist * cos(o);
        float spawnY = me->GetPositionY() + dist * std::sin(o);
        float spawnZ = me->GetMap()->GetHeight(me->GetPhaseMask(), spawnX, spawnY, 330.0f);
        if (Creature* cr = me->SummonCreature(entry, spawnX, spawnY, spawnZ, 0, TEMPSUMMON_CORPSE_TIMED_DESPAWN, 5000))
        {
            cr->CastSpell(cr, SPELL_TENTACLE_ERUPT, true);
            cr->CastSpell(cr, SPELL_VOID_ZONE_SMALL, true);
            cr->HandleEmoteCommand(EMOTE_ONESHOT_EMERGE);
        }
    }

    void AddPortals()
    {
        _summonSpeed -= 0.1f;
        Creature* creature = nullptr;

        // Spawn Portals
        for (uint8 i = 0; i < RAID_MODE(4, 10); ++i)
        {
            if ((creature = me->SummonCreature(NPC_DESCEND_INTO_MADNESS, yoggPortalLoc[i].x, yoggPortalLoc[i].y, yoggPortalLoc[i].z, 0, TEMPSUMMON_TIMED_DESPAWN, 25000)))
            {
                creature->SetArmor(_currentIllusion);
                creature->CastSpell(creature, SPELL_TELEPORT_PORTAL_VISUAL, true);
            }
        }

        EntryCheckPredicate pred(NPC_BRAIN_OF_YOGG_SARON);
        summons.DoAction(_currentIllusion, pred);

        if (_isIllusionReversed)
            _currentIllusion = _currentIllusion == 3 ? 1 : (_currentIllusion + 1);
        else
            _currentIllusion = _currentIllusion == 1 ? 3 : (_currentIllusion - 1);
    }

    void KilledUnit(Unit* who) override
    {
        if (who->IsPlayer())
        {
            Talk(SAY_SARA_KILL);
        }
    }

    uint32 GetData(uint32 param) const override
    {
        if (param == DATA_GET_KEEPERS_COUNT)
        {
            uint8 _count = 0;
            uint32 watchersMask = _instance->GetPersistentData(
                PERSISTENT_DATA_WATCHERS_MASK);
            for (uint8 i = 0; i < 4; ++i)
                if (watchersMask & (1 << i))
                    ++_count;
            return _count;
        }
        else if (param == DATA_GET_SARA_PHASE)
            return _secondPhase;

        return 4; // just to be sure, return max numer of keepers
    }

    void DoAction(int32 param) override
    {
        if (param == ACTION_SARA_UPDATE_SUMMON_KEEPERS)
        {
            UpdateKeeperSpawns();
            return;
        }
        else if (param == ACTION_BRAIN_DAMAGED)
        {
            summons.DoAction(ACTION_REMOVE_STUN);

            EntryCheckPredicate pred2(NPC_YOGG_SARON);
            summons.DoAction(ACTION_YOGG_SARON_START_P3, pred2);

            EntryCheckPredicate pred3(NPC_THORIM_KEEPER);
            summons.DoAction(ACTION_THORIM_START_STORM, pred3);

            // Deafening Roar: 25 man with at least one Keeper down
            if (me->GetMap()->Is25ManRaid() && (GetData(DATA_GET_KEEPERS_COUNT) < 4))
                summons.DoAction(ACTION_YOGG_SARON_HARD_MODE, pred2);

            summons.DespawnEntry(NPC_DEATH_ORB);
            summons.DespawnEntry(NPC_DEATH_RAY);
            events.SetPhase(EVENT_PHASE_THREE);

            me->RemoveAllAuras();
            me->SetVisible(false);
            return;
        }
        else if (param == ACTION_YOGG_SARON_DEATH)
        {
            // Despawn everything but Yogg-Saron's corpse
            summons.DoAction(ACTION_DESPAWN_ADDS);
            summons.DespawnEntry(NPC_CRUSHER_TENTACLE);
            summons.DespawnEntry(NPC_CONSTRICTOR_TENTACLE);
            summons.DespawnEntry(NPC_CORRUPTOR_TENTACLE);
            summons.DespawnEntry(NPC_BRAIN_OF_YOGG_SARON);
            summons.DespawnEntry(NPC_MIMIRON_KEEPER);
            summons.DespawnEntry(NPC_HODIR_KEEPER);
            summons.DespawnEntry(NPC_FREYA_KEEPER);
            summons.DespawnEntry(NPC_THORIM_KEEPER);
            summons.DespawnEntry(NPC_SANITY_WELL);
            if (Creature* voice = _instance ? _instance->GetCreature(DATA_VOICE_OF_YOGG_SARON) : nullptr)
                voice->AI()->DoAction(ACTION_VOICE_STOP);
            me->KillSelf();
            return;
        }

        // Determine shatter duration
        if (param <= 0)
            return;

        // Illusion shatters (param - stun time)
        if (Creature* yoggb = me->GetInstanceScript()->GetCreature(DATA_BRAIN_OF_YOGG_SARON))
        {
            yoggb->AI()->Talk(EMOTE_YOGG_SARON_BRAIN_SHATTERED);
        }

        Milliseconds timer = events.GetTimeUntilEvent(EVENT_SARA_P2_OPEN_PORTALS);
        Milliseconds portalTime = (timer > 0ms ? timer : 0ms);
        events.DelayEvents(Milliseconds(param + 100));
        events.RescheduleEvent(EVENT_SARA_P2_OPEN_PORTALS, portalTime, 0, EVENT_PHASE_TWO);
        events.ScheduleEvent(EVENT_SARA_P2_REMOVE_STUN, Milliseconds(param), 0, EVENT_PHASE_TWO);
        me->CastSpell(me, SPELL_SHATTERED_ILLUSION, true);
    }

    void DamageTaken(Unit* attacker, uint32& damage, DamageEffectType /*damagetype*/, SpellSchoolMask /*damageSchoolMask*/) override
    {
        // Guardians can be spawned by walking into Ominous Clouds even when InitFight
        if (!_instance || _instance->GetBossState(BOSS_YOGGSARON) != IN_PROGRESS || !attacker || attacker->GetEntry() != NPC_GUARDIAN_OF_YS || _secondPhase)
        {
            damage = 0;
            return;
        }

        // START PHASE 2
        if (me->GetHealth() <= damage)
        {
            _secondPhase = true;
            // leave her at 1 health through the transformation dialogue, the client treats 0 health as dead
            damage = me->GetHealth() - 1;

            events.SetPhase(EVENT_PHASE_TWO);
            me->SetInCombatWithZone();
            me->SetFaction(FACTION_MONSTER_2);

            if (Creature* creature = me->SummonCreature(NPC_YOGG_SARON, me->GetPositionX(), me->GetPositionY(), me->GetPositionZ(), M_PI))
                creature->SetVisible(false);

            _p2TalkTimer++;
            Talk(SAY_SARA_TRANSFORM_1);
        }
    }

    // Players who descend into a portal are teleported ~100 yd below to the illusion
    // realms, out of range of the main-chamber scan in SelectTargetFromPlayerList.
    // The fight must keep going while any of them is alive, otherwise the boss resets
    // and traps them underground.
    bool HasAlivePlayerInIllusion() const
    {
        bool found = false;
        me->GetMap()->DoForAllPlayers([&](Player* player)
        {
            if (found || !player->IsAlive() || player->IsGameMaster() || player->HasAura(SPELL_INSANE1))
                return;
            if (player->GetPositionZ() < 300.0f && me->IsWithinDist2d(player, 200.0f))
                found = true;
        });
        return found;
    }

    void UpdateAI(uint32 diff) override
    {
        if (_isWipeRecovering)
        {
            events.Update(diff);
            while (uint32 eventId = events.ExecuteEvent())
            {
                switch (eventId)
                {
                    case EVENT_SARA_WIPE_OPEN_DOOR:
                        if (_instance)
                            if (GameObject* go = _instance->GetGameObject(DATA_YOGG_SARON_DOORS))
                                go->SetGoState(GO_STATE_ACTIVE);
                        break;
                    case EVENT_SARA_WIPE_RESPAWN:
                        if (_instance)
                        {
                            if (GameObject* go = _instance->GetGameObject(DATA_YOGG_SARON_DOORS))
                                go->SetGoState(GO_STATE_ACTIVE);

                            _instance->SetBossState(BOSS_YOGGSARON, NOT_STARTED);
                        }

                        me->SetVisible(true);
                        SpawnClouds();
                        UpdateKeeperSpawns();
                        events.Reset();
                        _isWipeRecovering = false;
                        me->setActive(false);
                        break;
                }
            }
            return;
        }

        if (_initFight)
        {
            _initFight += diff;
            if (_initFight > 5000)
            {
                if (Unit* target = SelectTargetFromPlayerList(90))
                {
                    _initFight = 0;
                    InitFight(target);
                }
                else
                    _initFight = 1;
            }
            return;
        }

        if (!SelectTargetFromPlayerList(90, SPELL_INSANE1) && !HasAlivePlayerInIllusion())
        {
            _instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_INSANE1);
            EnterEvadeMode(EVADE_REASON_OTHER);
            return;
        }

        if (_p2TalkTimer)
        {
            _p2TalkTimer += diff;
            if (_p2TalkTimer >= 4000 && _p2TalkTimer < 20000)
            {
                EntryCheckPredicate pred(NPC_OMINOUS_CLOUD);
                summons.DoAction(ACTION_UNSUMMON_CLOUDS, pred);
                Talk(SAY_SARA_TRANSFORM_2);
                _p2TalkTimer = 20000;
            }
            else if (_p2TalkTimer >= 25000 && _p2TalkTimer < 40000)
            {
                summons.DespawnEntry(NPC_OMINOUS_CLOUD);
                Talk(SAY_SARA_TRANSFORM_3);
                _p2TalkTimer = 40000;
            }
            else if (_p2TalkTimer >= 44500 && _p2TalkTimer < 60000)
            {
                Talk(SAY_SARA_TRANSFORM_4);
                _p2TalkTimer = 60000;
            }
            else if (_p2TalkTimer >= 64000)
            {
                EntryCheckPredicate pred(NPC_YOGG_SARON);
                summons.DoAction(ACTION_YOGG_SARON_START_YELL, pred);
                _p2TalkTimer = 0;
                events.ScheduleEvent(EVENT_SARA_P2_START, 500ms, 0, EVENT_PHASE_TWO);
            }
            return;
        }

        events.Update(diff);
        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        switch (events.ExecuteEvent())
        {
            case EVENT_SARA_P1_DOORS_CLOSE:
                if (_instance)
                    if (GameObject* go = _instance->GetGameObject(DATA_YOGG_SARON_DOORS))
                        go->SetGoState(GO_STATE_READY);

                events.ScheduleEvent(EVENT_SARA_P1_SPELLS, 0ms, 1, EVENT_PHASE_ONE);
                break;
            case EVENT_SARA_P1_SUMMON:
                events.Repeat(Milliseconds(20000 - (std::min(_summonedGuardiansCount, (uint8)5) * 2000)));
                ++_summonedGuardiansCount;
                InformCloud();
                break;
            case EVENT_SARA_P1_SPELLS:
                {
                    uint32 spell = RAND(SPELL_SARAS_ANGER_TARGET_SELECTOR, SPELL_SARAS_BLESSING_TARGET_SELECTOR, SPELL_SARAS_FAVOR_TARGET_SELECTOR);
                    if (urand(0, 2))
                    {
                        if (spell == SPELL_SARAS_ANGER_TARGET_SELECTOR)
                        {
                            Talk(SAY_SARA_ANGER);
                        }
                        else if (spell == SPELL_SARAS_FAVOR_TARGET_SELECTOR)
                        {
                            Talk(SAY_SARA_FERVOR_HIT);
                        }
                    }

                    me->CastCustomSpell(spell, SPELLVALUE_MAX_TARGETS, 1, nullptr, false);
                    // Sniffed: steady ~4.9s start-to-start, the 4s cast plus a ~1s gap
                    events.Repeat(4900ms);
                    break;
                }
            case EVENT_SARA_P2_START:
                {
                    EntryCheckPredicate pred(NPC_YOGG_SARON);
                    summons.DoAction(ACTION_YOGG_SARON_APPEAR, pred);
                    events.RescheduleEvent(EVENT_SARA_P2_SPAWN_START_TENTACLES, 500ms, 0, EVENT_PHASE_TWO);

                    // Spawn Brain!
                    me->SummonCreature(NPC_BRAIN_OF_YOGG_SARON, 1981.3f, -25.43f, 265);
                    break;
                }
            case EVENT_SARA_P2_MALADY:
                me->CastCustomSpell(SPELL_MALADY_OF_THE_MIND, SPELLVALUE_MAX_TARGETS, 1, me, false);
                events.Repeat(20s);
                break;
            case EVENT_SARA_P2_PSYCHOSIS:
                if ((urand(0, 9)) == 0)  // Rarely said (as it's casted every 3.5s)
                {
                    Talk(SAY_SARA_PSYCHOSIS_HIT);
                }
                me->CastCustomSpell(SPELL_SARA_PSYCHOSIS_10, SPELLVALUE_MAX_TARGETS, 1, me, false);
                events.Repeat(3500ms);
                break;
            case EVENT_SARA_P2_DEATH_RAY:
                // Sniffed: the Death Orb is summoned 3 yd above Sara's head
                me->CastSpell(me->GetPositionX(), me->GetPositionY(), me->GetPositionZ() + 3.0f, SPELL_DEATH_RAY, false);
                events.Repeat(22s);
                break;
            case EVENT_SARA_P2_SUMMON_T1: // CRUSHER
                SpawnTentacle(NPC_CRUSHER_TENTACLE);
                events.Repeat(Milliseconds(uint32((50000 + urand(0, 10000)) * _summonSpeed)));
                break;
            case EVENT_SARA_P2_SUMMON_T2: // CONSTRICTOR
                me->CastCustomSpell(SPELL_CONSTRICTOR_TENTACLE, SPELLVALUE_MAX_TARGETS, 1, me, false);
                events.Repeat(Milliseconds(uint32((15000 + urand(0, 5000))* _summonSpeed)));
                break;
            case EVENT_SARA_P2_SUMMON_T3: // CORRUPTOR
                SpawnTentacle(NPC_CORRUPTOR_TENTACLE);
                events.Repeat(Milliseconds(uint32((30000 + urand(0, 10000))* _summonSpeed)));
                break;
            case EVENT_SARA_P2_BRAIN_LINK:
                DoCastSelf(SPELL_BRAIN_LINK);
                events.Repeat(30s);
                break;
            case EVENT_SARA_P2_OPEN_PORTALS:
                {
                    AddPortals();
                    EntryCheckPredicate pred(NPC_YOGG_SARON);
                    summons.DoAction(ACTION_YOGG_SARON_OPEN_PORTAL_YELL, pred);
                    events.Repeat(80s);
                    break;
                }
            case EVENT_SARA_P2_REMOVE_STUN:
                {
                    me->RemoveAura(SPELL_SHATTERED_ILLUSION);
                    summons.DoAction(ACTION_REMOVE_STUN);
                    break;
                }
            case EVENT_SARA_P2_SPAWN_START_TENTACLES:
                {
                    me->SetFullHealth();
                    me->SetOrientation(M_PI);
                    me->SetDisplayId(SARA_TRANSFORM_MODEL);

                    // Sniffed: Sara rides Yogg-Saron's vehicle for the rest of the fight
                    if (Creature* yogg = _instance->GetCreature(BOSS_YOGGSARON))
                        me->CastSpell(yogg, SPELL_RIDE_YOGG_SARON_VEHICLE, true);

                    SpawnTentacle(NPC_CRUSHER_TENTACLE);
                    me->CastCustomSpell(SPELL_CONSTRICTOR_TENTACLE, SPELLVALUE_MAX_TARGETS, 1, me, false);
                    SpawnTentacle(NPC_CORRUPTOR_TENTACLE);

                    // Sniffed: Psychosis opens with the tentacle wave, Malady follows at 12s, Death Ray at 20s.
                    // Brain Link at 18s comes from OG/Classic references (needs two players, absent from solo sniffs)
                    events.ScheduleEvent(EVENT_SARA_P2_MALADY, 12s, 0, EVENT_PHASE_TWO);
                    events.ScheduleEvent(EVENT_SARA_P2_PSYCHOSIS, 0ms, 0, EVENT_PHASE_TWO);
                    events.ScheduleEvent(EVENT_SARA_P2_DEATH_RAY, 20s, 0, EVENT_PHASE_TWO);
                    events.ScheduleEvent(EVENT_SARA_P2_SUMMON_T1, 50s, 60s, 0, EVENT_PHASE_TWO);
                    events.ScheduleEvent(EVENT_SARA_P2_SUMMON_T2, 15s, 20s, 0, EVENT_PHASE_TWO);
                    events.ScheduleEvent(EVENT_SARA_P2_SUMMON_T3, 30s + randtime(0ms, 10s), 0, EVENT_PHASE_TWO);
                    events.ScheduleEvent(EVENT_SARA_P2_BRAIN_LINK, 18s, 0, EVENT_PHASE_TWO);
                    events.ScheduleEvent(EVENT_SARA_P2_OPEN_PORTALS, 60s, 0, EVENT_PHASE_TWO);
                    break;
                }
            case EVENT_SARA_P1_BERSERK:
                if (me->GetInstanceScript())
                {
                    if (Creature* yogg = me->GetInstanceScript()->GetCreature(BOSS_YOGGSARON))
                    {
                        yogg->AI()->Talk(EMOTE_YOGG_SARON_BERSERK);
                    }
                }
                me->CastSpell(me, SPELL_EXTINGUISH_ALL_LIFE, true);
                events.Repeat(5s);
                break;
        }
    }
};

struct boss_yoggsaron_cloud : public PassiveAI
{
    static bool clockwise;

    boss_yoggsaron_cloud(Creature* creature) : PassiveAI(creature)
    {
        Reset();
        MoveCircle();
    }

    uint32 _checkTimer;
    bool _isSummoning;

    void JustSummoned(Creature* cr) override
    {
        cr->ToTempSummon()->SetTempSummonType(TEMPSUMMON_CORPSE_DESPAWN);

        _isSummoning = false;
        if (me->GetInstanceScript())
            if (Creature* sara = me->GetInstanceScript()->GetCreature(DATA_SARA))
                sara->AI()->JustSummoned(cr);
    }

    void Reset() override
    {
        me->CastSpell(me, SPELL_CLOUD_VISUAL, true);
        _checkTimer = 0;
        _isSummoning = false;
    }

    void DoAction(int32 param) override
    {
        if (param == ACTION_UNSUMMON_CLOUDS)
        {
            me->RemoveAllAuras();
        }
        else if (param == ACTION_START_SUMMONING)
        {
            _isSummoning = true;
            me->CastSpell(me, SPELL_SUMMON_GUARDIAN_OF_YS, true);
        }
    }

    void MoveCircle()
    {
        me->GetMotionMaster()->MoveCirclePath(Middle.GetPositionX(), Middle.GetPositionY(), me->GetPositionZ(),
            Middle.GetExactDist2d(me), clockwise, 16);
        clockwise = !clockwise;
    }

    void UpdateAI(uint32 diff) override
    {
        _checkTimer += diff;
        if (_checkTimer >= 500 && !_isSummoning)
        {
            Unit* who = me->SelectNearbyTarget(nullptr, 6.0f);
            if (who && who->IsPlayer() && !me->HasAura(SPELL_SUMMON_GUARDIAN_OF_YS) && !who->HasAura(SPELL_HODIR_FLASH_FREEZE))
            {
                _isSummoning = true;
                Talk(0, who);
                me->CastSpell(me, SPELL_SUMMON_GUARDIAN_OF_YS, true);
            }

            _checkTimer = 0;
        }
    }
};

bool boss_yoggsaron_cloud::clockwise = true;

struct boss_yoggsaron_guardian_of_ys : public ScriptedAI
{
    boss_yoggsaron_guardian_of_ys(Creature* creature) : ScriptedAI(creature) { }

    void Reset() override
    {
        scheduler.CancelAll();
        _dying = false;
        me->SetReactState(REACT_PASSIVE);

        // Plain scheduler task: a unique timed event would stay latched after an evade and never re-arm
        scheduler.Schedule(1s, [this](TaskContext /*context*/)
        {
            me->SetReactState(REACT_AGGRESSIVE);
            me->SetInCombatWithZone();
            if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0))
            {
                // Zone combat gives every player equal threat; lead with the random pick so it keeps the guardian
                me->AddThreat(target, 1.0f);
                AttackStart(target);
            }
        });

        ScheduleTimedEvent(8s, [this]
        {
            if (!_dying && me->GetVictim())
                DoCastSelf(SPELL_DARK_VOLLEY);
        }, 8s);
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damagetype*/, SpellSchoolMask /*damageSchoolMask*/) override
    {
        if (_dying)
        {
            damage = 0;
            return;
        }

        if (damage < me->GetHealth())
            return;

        damage = me->GetHealth() - 1;
        _dying = true;
        me->InterruptNonMeleeSpells(false);
        DoCastAOE(SPELL_SHADOW_NOVA, true);

        ScheduleUniqueTimedEvent(100ms, [this]()
        {
            me->KillSelf();
        }, 1);
    }

    void JustDied(Unit* /*killer*/) override
    {
        DoCastAOE(SPELL_SHADOW_NOVA_SARA, true);
    }

    void UpdateAI(uint32 diff) override
    {
        scheduler.Update(diff);

        if (_dying || !UpdateVictim())
            return;

        DoMeleeAttackIfReady();
    }

private:
    bool _dying = false;
};

struct boss_yoggsaron : public ScriptedAI
{
    boss_yoggsaron(Creature* creature) : ScriptedAI(creature), summons(creature)
    {
        _instance = me->GetInstanceScript();
        _thirdPhase = false;
        _usedInsane = false;
        _defeated = false;
        summons.DespawnAll();
        events.Reset();

        uint8 _count = 4;
        me->SetLootMode(31); // 1 + 2 + 4 + 8 + 16, remove with watchers addition
        if (_instance)
        {
            uint32 watchersMask = _instance->GetPersistentData(
                PERSISTENT_DATA_WATCHERS_MASK);
            for (uint8 i = 0; i < 4; ++i)
                if (watchersMask & (1 << i))
                {
                    me->RemoveLootMode(1 << _count);
                    --_count;
                }
        }
    }

    InstanceScript* _instance;
    EventMap events;
    SummonList summons;
    bool _thirdPhase;
    bool _usedInsane;
    bool _defeated;

    void AttackStart(Unit*) override { }

    void JustSummoned(Creature* cr) override { summons.Summon(cr); }

    void SummonImmortalGuardian()
    {
        uint32 dist = urand(38, 48);
        float o = rand_norm() * M_PI * 2;
        float Zplus = (dist - 38) / 6.5f;
        me->SummonCreature(NPC_IMMORTAL_GUARDIAN, me->GetPositionX() + dist * cos(o), me->GetPositionY() + dist * std::sin(o), 327.2 + Zplus, 0, TEMPSUMMON_CORPSE_TIMED_DESPAWN, 5000);
    }

    // Never dies from damage: once pushed below 1.5% health he is defeated.
    // The remaining sliver is not dealt, the death animation plays and the
    // server kills him half a second later.
    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damagetype*/, SpellSchoolMask /*damageSchoolMask*/) override
    {
        if (_defeated)
        {
            damage = 0;
            return;
        }

        if (damage >= me->GetHealth())
            damage = me->GetHealth() - 1;

        if (me->GetHealth() - damage >= CalculatePct(me->GetMaxHealth(), 1.5f))
            return;

        _defeated = true;
        me->InterruptNonMeleeSpells(true);
        DoCastSelf(SPELL_DEATH_ANIMATION, true);
        me->m_Events.AddEventAtOffset([this]()
        {
            me->KillSelf();
        }, 500ms);

        if (me->HasAura(SPELL_IN_THE_MAWS_OF_THE_OLD_GOD))
            me->AddLootMode(LOOT_MODE_REFORGED_HAMMER);
    }

    void JustDied(Unit*  /*who*/) override
    {
        summons.DespawnAll();
        events.Reset();

        Talk(SAY_YOGG_SARON_DEATH);

        if (_instance)
        {
            _instance->SetBossState(BOSS_YOGGSARON, DONE);
            if (Creature* sara = _instance->GetCreature(DATA_SARA))
                sara->AI()->DoAction(ACTION_YOGG_SARON_DEATH);
            if (GameObject* go = _instance->GetGameObject(DATA_YOGG_SARON_DOORS))
                go->SetGoState(GO_STATE_ACTIVE);
        }

        Map::PlayerList const& playerList = me->GetMap()->GetPlayers();
        for(Map::PlayerList::const_iterator itr = playerList.begin(); itr != playerList.end(); ++itr)
        {
            itr->GetSource()->RemoveAura(SPELL_SANITY);
            itr->GetSource()->RemoveAura(SPELL_INSANE1);
            itr->GetSource()->RemoveAura(SPELL_INSANE2);
        }
    }

    void DoAction(int32 param) override
    {
        if (param == ACTION_DESPAWN_ADDS)
            summons.DespawnAll();
        else if (param == ACTION_YOGG_SARON_APPEAR)
        {
            me->SetVisible(true);
            me->CastSpell(me, SPELL_SHADOW_BARRIER, true);
            me->CastSpell(me, SPELL_KNOCK_AWAY, true);
            me->HandleEmoteCommand(EMOTE_ONESHOT_EMERGE);
            me->SetInCombatWithZone();

            me->SetUnitFlag(UNIT_FLAG_DISABLE_MOVE | UNIT_FLAG_PACIFIED);
        }
        else if (param == ACTION_YOGG_SARON_START_YELL)
        {
            Talk(SAY_YOGG_SARON_SPAWN);
        }
        else if (param == ACTION_YOGG_SARON_OPEN_PORTAL_YELL)
        {
            Talk(SAY_YOGG_SARON_MADNESS);
            Talk(EMOTE_YOGG_SARON_MADNESS);
        }
        else if (param == ACTION_YOGG_SARON_START_P3)
        {
            me->SetHealth(me->GetMaxHealth() * 0.3f);
            me->LowerPlayerDamageReq(me->GetMaxHealth() * 0.7f);

            me->RemoveAura(SPELL_SHADOW_BARRIER);

            events.ScheduleEvent(EVENT_YS_LUNATIC_GAZE, 7s);
            events.ScheduleEvent(EVENT_YS_SHADOW_BEACON, 45s);
            events.ScheduleEvent(EVENT_YS_SUMMON_GUARDIAN, 0ms);
            _thirdPhase = true;

            Talk(SAY_YOGG_SARON_PHASE_3);
        }
        else if (param == ACTION_YOGG_SARON_HARD_MODE)
        {
            events.ScheduleEvent(EVENT_YS_DEAFENING_ROAR, 30s);
        }
        else if (param == ACTION_YOGG_SARON_SHADOW_BEACON)
        {
            events.RescheduleEvent(EVENT_YS_SHADOW_BEACON, 45s);
        }
        else if (param == ACTION_REMOVE_STUN)
        {
            me->RemoveAura(SPELL_SHATTERED_ILLUSION);
            me->SetControlled(true, UNIT_STATE_ROOT);
        }
        else if (param == ACTION_FAILED_DRIVE_ME_CRAZY)
            _usedInsane = true;
    }

    uint32 GetData(uint32 param) const override
    {
        if (param == DATA_GET_DRIVE_ME_CRAZY)
            return !_usedInsane;

        return 0;
    }

    void SetData(uint32 param, uint32 value) override
    {
        if (param == DATA_YOGG_SARON_HEALTH)
            me->SetHealth(me->GetMaxHealth() * value / 100.0f);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!_thirdPhase)
            return;

        events.Update(diff);
        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        switch (events.ExecuteEvent())
        {
            case EVENT_YS_LUNATIC_GAZE:
                me->PlayDirectSound(YS_P3_LUNATIC_GAZE);
                me->CastSpell(me, SPELL_LUNATIC_GAZE_YS, true);
                events.Repeat(13s, 22s);
                break;
            case EVENT_YS_DEAFENING_ROAR:
                Talk(SAY_YOGG_SARON_DEAFENING_ROAR);
                Talk(EMOTE_YOGG_SARON_DEAFENING_ROAR);
                me->CastSpell(me, SPELL_DEAFENING_ROAR, false);
                events.Repeat(1min);
                break;
            case EVENT_YS_SHADOW_BEACON:
                events.Repeat(5s);
                Talk(EMOTE_YOGG_SARON_EMPOWERING_SHADOWS);
                me->CastCustomSpell(SPELL_SHADOW_BEACON, SPELLVALUE_MAX_TARGETS, RAID_MODE(1, 3), me, false);
                break;
            case EVENT_YS_SUMMON_GUARDIAN:
                SummonImmortalGuardian();
                events.Repeat(10s);
                break;
        }
    }
};

struct boss_yoggsaron_brain : public NullCreatureAI
{
    boss_yoggsaron_brain(Creature* creature) : NullCreatureAI(creature), summons(creature)
    {
        me->SetDisableGravity(true);
        _tentacleCount = 0;
        _tentacleTotal = 0;
        _activeIllusion = 0;
        _induceTimer = 0;
        _brainDamaged = false;
        me->SetRegeneratingHealth(false);
    }

    bool _brainDamaged;
    uint8 _tentacleCount;
    uint8 _tentacleTotal;
    uint8 _activeIllusion;
    uint32 _induceTimer;
    SummonList summons;

    void Reset() override { }
    void JustSummoned(Creature* cr) override
    {
        if (cr->GetEntry() == NPC_INFLUENCE_TENTACLE)
        {
            ++_tentacleTotal;

            // Dragons Illusion
            if (cr->GetPositionX() > 2000.0f && cr->GetPositionX() < 2150.0f)
                cr->UpdateEntry(urand(NPC_CONSORT_FIRST, NPC_CONSORT_LAST));
            // Icecrown Illusion
            else if (cr->GetPositionY() > -150.0f && cr->GetPositionY() < -90.0f)
            {
                cr->SetStandState(UNIT_STAND_STATE_KNEEL);
                cr->UpdateEntry(NPC_DEATHSWORN_ZEALOT);
            }
            // Stormwind Illusion
            else
                cr->UpdateEntry(NPC_SUIT_OF_ARMOR);
        }
        else if (cr->GetEntry() == NPC_LICH_KING)
            cr->CastSpell(cr, SPELL_DEATHGRASP, false);

        summons.Summon(cr);
    }

    void PrepareChamberIllusion()
    {
        me->SummonCreatureGroup(SUMMON_GROUP_CHAMBER_TENTACLES);

        // Laughing Skulls
        if (urand(0, 1))
            me->SummonCreature(NPC_LAUGHING_SKULL, 2139.13f, -59.0848f, 239.728f, 2.2974f);
        else
            me->SummonCreature(NPC_LAUGHING_SKULL, 2083, -25.66f, 244, 0);
        if (urand(0, 1))
            me->SummonCreature(NPC_LAUGHING_SKULL, 2066.67f, -59.8984f, 239.72f, 0.718747f);
        else
            me->SummonCreature(NPC_LAUGHING_SKULL, 2126.22f, -25.86f, 244, 0);

        me->SummonCreature(NPC_LAUGHING_SKULL, 2133.09f, 15.341f, 239.72f, 4.0724f);
        me->SummonCreature(NPC_LAUGHING_SKULL, 2065.83f, 12.3772f, 239.792f, 5.49789f);

        // Aspects
        me->SummonCreature(NPC_ALEXTRASZA, 2091.92f, -25.8f, 242.647f, 0);
        me->SummonCreature(NPC_YSERA, 2116, -25.8f, 242.647f, 3.14f);
        me->SummonCreature(NPC_NELTHARION, 2103.6f, -35.8f, 242.64f, 1.5f);
        me->SummonCreature(NPC_MALYGOS, 2103.6f, -15.8f, 242.64f, 4.7f);

        // Yogg Vision
        me->SummonCreature(NPC_YOGG_SARON_VISION, 2109.695f, -25.09549f, 222.3250f, 0);
    }

    void PrepareIceCrownIllusion()
    {
        // Laughing Skulls
        me->SummonCreature(NPC_LAUGHING_SKULL, 1931.12f, -92.702f, 239.991f, 5.2819f);
        if (urand(0, 1))
            me->SummonCreature(NPC_LAUGHING_SKULL, 1969.88f, -147.729f, 239.991f, 2.37593f);
        else
            me->SummonCreature(NPC_LAUGHING_SKULL, 1878, -93.3f, 240, 0);
        if (urand(0, 1))
            me->SummonCreature(NPC_LAUGHING_SKULL, 1950.78f, -167.902f, 239.991f, 2.34844f);
        else
            me->SummonCreature(NPC_LAUGHING_SKULL, 1938.45f, -116.5f, 240, 0);
        if (urand(0, 1))
            me->SummonCreature(NPC_LAUGHING_SKULL, 1896.45f, -141.469f, 239.991f, 6.12227f);
        else
            me->SummonCreature(NPC_LAUGHING_SKULL, 1921, -158, 240, 0);

        // Influence
        me->SummonCreatureGroup(SUMMON_GROUP_ICECROWN_TENTACLES);

        // Others
        me->SummonCreature(NPC_LICH_KING, 1906.98f, -153, 240, 4.2f);
        me->SummonCreature(NPC_IMMOLATED_CHAMPION, 1902.03f, -161.7f, 240, 1.07f);

        // Yogg Vision
        me->SummonCreature(NPC_YOGG_SARON_VISION, 1906.226f, -155.8941f, 223.4727, 0);
    }

    void PrepareStormwindIllusion()
    {
        // Laughing Skulls
        if (urand(0, 1))
            me->SummonCreature(NPC_LAUGHING_SKULL, 1916.36f, 28.05f, 239.666f, 1.30238f);
        else
            me->SummonCreature(NPC_LAUGHING_SKULL, 1966.7f, 57.8f, 239.66f, 0);
        if (urand(0, 1))
            me->SummonCreature(NPC_LAUGHING_SKULL, 1902, 75.1362f, 239.666f, 6.06189f);
        else
            me->SummonCreature(NPC_LAUGHING_SKULL, 1933, 91, 240, 0);
        me->SummonCreature(NPC_LAUGHING_SKULL, 1914.42f, 90.8465f, 239.666f, 5.25294f);
        me->SummonCreature(NPC_LAUGHING_SKULL, 1963.68f, 89.7549f, 239.667f, 3.70571f);

        // Influence
        me->SummonCreatureGroup(SUMMON_GROUP_STORMWIND_TENTACLES);

        // Others
        me->SummonCreature(NPC_GARONA, 1928.58f, 65.64f, 242.37f, 2.1f);
        me->SummonCreature(NPC_KING_LLANE, 1925.14f, 71.74f, 242.37f, 5.17f);

        // Yogg Vision
        me->SummonCreature(NPC_YOGG_SARON_VISION, 1929.160f, 67.75694f, 221.7322f, 0);
    }

    void OnSpellCast(SpellInfo const* spellInfo) override
    {
        if (spellInfo->Id == SPELL_INDUCE_MADNESS)
            if (Creature* yogg = me->GetInstanceScript()->GetCreature(BOSS_YOGGSARON))
                yogg->AI()->SetData(DATA_YOGG_SARON_HEALTH, static_cast<uint32>(me->GetHealthPct()));
    }

    void DoAction(int32 param) override
    {
        if (param == ACTION_DESPAWN_ADDS)
        {
            summons.DespawnAll();
            return;
        }
        else if (param == ACTION_INFLUENCE_TENTACLE_DIED)
        {
            _tentacleCount++;
            if (_tentacleCount >= _tentacleTotal)
            {
                // Stun
                if (me->GetInstanceScript())
                    if (Creature* sara = me->GetInstanceScript()->GetCreature(DATA_SARA))
                        sara->AI()->DoAction(MINUTE * IN_MILLISECONDS - std::min((uint32)MINUTE * IN_MILLISECONDS, _induceTimer));

                _induceTimer = 0;
                summons.DespawnEntry(NPC_LAUGHING_SKULL);
                if (GameObject* go = me->FindNearestGameObject(GO_CHAMBER_ILLUSION_DOORS + _activeIllusion, 150.0f))
                    go->SetGoState(GO_STATE_ACTIVE);
            }
            return;
        }
        else if (param == ACTION_REMOVE_STUN)
            return;

        summons.DespawnAll();
        _tentacleTotal = 0;
        switch (param)
        {
            case ACTION_ILLUSION_STORMWIND:
                PrepareStormwindIllusion();
                break;
            case ACTION_ILLUSION_DRAGONS:
                PrepareChamberIllusion();
                break;
            case ACTION_ILLUSION_ICECROWN:
                PrepareIceCrownIllusion();
                break;
        }

        for (uint32 i = GO_CHAMBER_ILLUSION_DOORS; i <= GO_STORMWIND_ILLUSION_DOORS; ++i)
            if (GameObject* go = me->FindNearestGameObject(i, 150.0f))
                go->SetGoState(GO_STATE_READY);

        _activeIllusion = param - 1;
        _tentacleCount = 0;
        _induceTimer = 1;

        me->CastSpell(me, SPELL_INDUCE_MADNESS, false);
    }

    uint32 GetData(uint32 param) const override
    {
        if (param == DATA_GET_CURRENT_ILLUSION)
            return _activeIllusion + 1;

        return 0;
    }

    void DamageTaken(Unit* who, uint32& damage, DamageEffectType, SpellSchoolMask) override
    {
        if (!_tentacleTotal || _tentacleCount < _tentacleTotal) // if all tentacles aren't killed
        {
            damage = 0;
            if (who)
                Unit::Kill(who, who);
            return;
        }

        if (!_brainDamaged)
        {
            // START PHASE 3
            if (me->HealthBelowPctDamaged(30, damage))
            {
                me->SetRegeneratingHealth(false);
                _EnterEvadeMode();
                _brainDamaged = true;

                me->CastSpell(me, SPELL_BRAIN_HURT_VISUAL, true);
                if (me->GetInstanceScript())
                    if (Creature* sara = me->GetInstanceScript()->GetCreature(DATA_SARA))
                        sara->AI()->DoAction(ACTION_BRAIN_DAMAGED);
            }
        }
    }

    void UpdateAI(uint32 diff) override
    {
        if (_induceTimer)
            _induceTimer += diff;
    }
};

struct boss_yoggsaron_death_orb : public NullCreatureAI
{
    boss_yoggsaron_death_orb(Creature* creature) : NullCreatureAI(creature)
    {
        me->CastSpell(me, SPELL_DEATH_RAY_ORIGIN_VISUAL, true);
    }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        // Sniffed: each ray comes from its own serverside summon spell, falls from the orb
        // to the ground below it, and the orb winks out when their damage phase ends
        for (uint32 spellId = SPELL_DEATH_RAY_SUMMON_1; spellId <= SPELL_DEATH_RAY_SUMMON_4; ++spellId)
            me->CastSpell(me, spellId, true);

        me->DespawnOrUnsummon(18400ms);
    }

    void JustSummoned(Creature* summon) override
    {
        if (InstanceScript* instance = me->GetInstanceScript())
            if (Creature* sara = instance->GetCreature(DATA_SARA))
                sara->AI()->JustSummoned(summon);
    }
};

struct boss_yoggsaron_death_ray : public NullCreatureAI
{
    boss_yoggsaron_death_ray(Creature* creature) : NullCreatureAI(creature) { }

    EventMap events;
    uint8 _movementLegs = 0;

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        me->GetMotionMaster()->MoveFall(0, true);
        events.ScheduleEvent(EVENT_DEATH_RAY_WARNING, 1200ms);
        me->DespawnOrUnsummon(19s);
    }

    void UpdateAI(uint32 diff) override
    {
        events.Update(diff);
        switch (events.ExecuteEvent())
        {
            case EVENT_DEATH_RAY_WARNING:
                me->CastSpell(me, SPELL_DEATH_RAY_WARNING, false);
                events.ScheduleEvent(EVENT_DEATH_RAY_ACTIVE, 5s);
                break;
            case EVENT_DEATH_RAY_ACTIVE:
                me->CastSpell(me, SPELL_DEATH_RAY_DAMAGE, true);
                me->CastSpell((Unit*)nullptr, SPELL_DEATH_RAY_DAMAGE_VISUAL, true);
                events.ScheduleEvent(EVENT_DEATH_RAY_MOVE, 0ms);
                break;
            case EVENT_DEATH_RAY_MOVE:
                {
                    // Sniffed: 8 straight 9 yd legs on random cardinal axes, one every ~1.6s
                    float x = me->GetPositionX();
                    float y = me->GetPositionY();
                    switch (urand(0, 3))
                    {
                        case 0: x += 9.0f; break;
                        case 1: x -= 9.0f; break;
                        case 2: y += 9.0f; break;
                        case 3: y -= 9.0f; break;
                    }
                    float z = me->GetMap()->GetHeight(me->GetPhaseMask(), x, y, me->GetPositionZ() + 5.0f);
                    me->GetMotionMaster()->MovePoint(0, x, y, z);

                    if (++_movementLegs < 8)
                        events.Repeat(1625ms);
                    break;
                }
        }
    }
};

struct boss_yoggsaron_crusher_tentacle : public ScriptedAI
{
    boss_yoggsaron_crusher_tentacle(Creature* creature) : ScriptedAI(creature)
    {
        me->SetCombatMovement(false);
        me->CastSpell(me, SPELL_CRUSH, true);
        me->CastSpell(me, SPELL_FOCUSED_ANGER, true);
        me->CastSpell(me, SPELL_DIMINISH_POWER_PROC, true);

        // Sniffed: the first Diminish Power starts ~6s after the tentacle emerges
        me->m_Events.AddEventAtOffset([this]()
        {
            _diminishReady = true;
        }, 6s);
    }

    bool _diminishReady = false;

    void Reset() override
    {
        me->SetInCombatWithZone();
    }

    void DamageTaken(Unit* who, uint32&, DamageEffectType damagetype, SpellSchoolMask) override
    {
        if (who && damagetype == DIRECT_DAMAGE)
        {
            DoResetThreatList();
            me->AddThreat(who, 100000);
            AttackStart(who);
        }
    }

    void DoAction(int32 param) override
    {
        if (param == ACTION_REMOVE_STUN)
            me->RemoveAura(SPELL_SHATTERED_ILLUSION);
    }

    void UpdateAI(uint32 /*diff*/) override
    {
        if (!UpdateVictim())
            return;

        if (me->IsWithinMeleeRange(me->GetVictim()))
        {
            DoMeleeAttackIfReady();
            return;
        }

        if (!_diminishReady || me->HasUnitState(UNIT_STATE_CASTING))
            return;

        me->CastSpell(me, SPELL_DIMINISH_POWER, false);
        DoResetThreatList();
    }
};

struct boss_yoggsaron_corruptor_tentacle : public ScriptedAI
{
    boss_yoggsaron_corruptor_tentacle(Creature* creature) : ScriptedAI(creature)
    {
        me->SetCombatMovement(false);

        scheduler.SetValidator([this]
        {
            return !me->HasUnitState(UNIT_STATE_CASTING);
        });
    }

    void Reset() override
    {
        scheduler.CancelAll();
    }

    void DoAction(int32 param) override
    {
        if (param == ACTION_REMOVE_STUN)
            me->RemoveAura(SPELL_SHATTERED_ILLUSION);
    }

    Unit* SelectCorruptionTarget()
    {
        Player* target = nullptr;
        Map::PlayerList const& playerList = me->GetMap()->GetPlayers();
        uint8 num = urand(0, playerList.getSize() - 1);
        uint8 count = 0;
        for (Map::PlayerList::const_iterator itr = playerList.begin(); itr != playerList.end(); ++itr, ++count)
        {
            if (me->GetDistance(itr->GetSource()) > 200 || itr->GetSource()->GetPositionZ() < 300 || !itr->GetSource()->IsAlive() || itr->GetSource()->IsGameMaster())
                continue;

            if (count <= num || !target)
                target = itr->GetSource();
            else
                break;
        }

        return target;
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        ScheduleTimedEvent(500ms, [&]
        {
            if (Unit* target = SelectCorruptionTarget())
                DoCast(target, RAND(SPELL_APATHY, SPELL_BLACK_PLAGUE, SPELL_DRAINING_POISON, SPELL_CURSE_OF_DOOM));
        }, 2s);
    }

    void UpdateAI(uint32 diff) override
    {
        scheduler.Update(diff);
    }
};

struct boss_yoggsaron_constrictor_tentacle : public ScriptedAI
{
    boss_yoggsaron_constrictor_tentacle(Creature* creature) : ScriptedAI(creature)
    {
        me->SetCombatMovement(false);
        _playerGUID.Clear();
    }

    ObjectGuid _playerGUID;

    void GrabPlayer(Unit* target)
    {
        target->CastSpell(me, SPELL_LUNGE, true);
        target->CastSpell(target, SPELL_SQUEEZE, true);
        _playerGUID = target->GetGUID();
    }

    void IsSummonedBy(WorldObject* summoner) override
    {
        me->CastSpell(me, SPELL_TENTACLE_ERUPT, true);
        me->CastSpell(me, SPELL_VOID_ZONE_SMALL, true);
        me->HandleEmoteCommand(EMOTE_ONESHOT_EMERGE);
        me->SetInCombatWithZone();

        // The summoner is the marked player (64133 is self-cast); 64132 already
        // picked a valid enemy, so only re-check that they can still be squeezed.
        // Fall back to the nearest valid player otherwise.
        Unit* target = nullptr;
        if (Player* player = summoner ? summoner->ToPlayer() : nullptr)
            if (player->IsAlive() && !player->HasAura(sSpellMgr->GetSpellIdForDifficulty(SPELL_SQUEEZE, me)))
                target = player;

        if (!target)
            target = SelectConstrictTarget();

        if (target)
            GrabPlayer(target);

        // Summoned from a player, so register with Sara to keep the encounter's
        // despawn handling working.
        if (InstanceScript* instance = me->GetInstanceScript())
            if (Creature* sara = instance->GetCreature(DATA_SARA))
                sara->AI()->JustSummoned(me);
    }

    Unit* SelectConstrictTarget()
    {
        Player* target = nullptr;
        Map::PlayerList const& playerList = me->GetMap()->GetPlayers();
        uint8 num = urand(0, playerList.getSize() - 1);
        uint8 count = 0;
        for(Map::PlayerList::const_iterator itr = playerList.begin(); itr != playerList.end(); ++itr, ++count)
        {
            if (me->GetDistance(itr->GetSource()) > 10 || !itr->GetSource()->IsAlive() || itr->GetSource()->IsGameMaster())
                continue;
            if (itr->GetSource()->HasAura(sSpellMgr->GetSpellIdForDifficulty(SPELL_SQUEEZE, me)) || itr->GetSource()->HasAura(SPELL_INSANE1))
                continue;

            if (count <= num || !target)
                target = itr->GetSource();
            else
                break;
        }

        return target;
    }

    void DoAction(int32 param) override
    {
        if (param == ACTION_REMOVE_STUN)
            me->RemoveAura(SPELL_SHATTERED_ILLUSION);
    }

    void PassengerBoarded(Unit* passenger, int8 /*seatId*/, bool apply) override
    {
        if (!apply)
            passenger->RemoveAurasDueToSpell(sSpellMgr->GetSpellIdForDifficulty(SPELL_SQUEEZE, passenger));

        // Prevent players from escaping the tentacle's grasp.
        constexpr uint32 SPELL_BLINK = 1953;
        constexpr uint32 SPELL_DEMONIC_CIRCLE_TELEPORT = 48020;
        passenger->ApplySpellImmune(0, IMMUNITY_ID, SPELL_BLINK, apply);
        passenger->ApplySpellImmune(0, IMMUNITY_ID, SPELL_DEMONIC_CIRCLE_TELEPORT, apply);
    }

    void JustDied(Unit*) override
    {
        if (Unit* player = ObjectAccessor::GetUnit(*me, _playerGUID))
            player->RemoveAura(sSpellMgr->GetSpellIdForDifficulty(SPELL_SQUEEZE, me));

        me->DespawnOrUnsummon(5s);
    }
};

struct boss_yoggsaron_keeper : public NullCreatureAI
{
    boss_yoggsaron_keeper(Creature* creature) : NullCreatureAI(creature), _summons(creature) { }

    void DoAction(int32 param) override
    {
        if (me->GetEntry() == NPC_THORIM_KEEPER && param == ACTION_THORIM_START_STORM)
            me->CastSpell(me, SPELL_TITANIC_STORM_PASSIVE, false);
        else if (param == ACTION_DESPAWN_ADDS)
            _summons.DespawnAll();
        else if (param == ACTION_ACTIVATE_KEEPER)
            Activate();
    }

    void JustSummoned(Creature* summon) override
    {
        _summons.Summon(summon);
    }

    void Activate()
    {
        switch (me->GetEntry())
        {
            case NPC_FREYA_KEEPER:
                me->AddAura(SPELL_FREYA_PASSIVE, me);
                me->CastSpell(me, SPELL_CONJURE_SANITY_WELL, false);
                break;
            case NPC_HODIR_KEEPER:
                me->AddAura(SPELL_HODIR_PASSIVE, me);
                me->AddAura(SPELL_PROTECTIVE_GAZE, me);
                break;
            case NPC_MIMIRON_KEEPER:
                me->AddAura(SPELL_MIMIRON_PASSIVE, me);
                scheduler.Schedule(2s, [this](TaskContext context)
                {
                    if (!me->HasUnitState(UNIT_STATE_CASTING))
                        me->CastSpell(me, SPELL_DESTABILIZATION_MATRIX, false);
                    context.Repeat(2s);
                });
                break;
            case NPC_THORIM_KEEPER:
                me->AddAura(SPELL_THORIM_PASSIVE, me);
                break;
        }
    }

    void UpdateAI(uint32 diff) override
    {
        scheduler.Update(diff);
    }
private:
    SummonList _summons;
};

struct boss_yoggsaron_descend_portal : public PassiveAI
{
    boss_yoggsaron_descend_portal(Creature* creature) : PassiveAI(creature), _instance(creature->GetInstanceScript()) {}

    void OnSpellClick(Unit* clicker, bool& spellClickHandled) override
    {
        if (!spellClickHandled)
            return;

        if (!me->GetNpcFlags())
            return;

        switch (me->GetArmor())
        {
            case ACTION_ILLUSION_DRAGONS:
                clicker->CastSpell(clicker, SPELL_TELEPORT_TO_CHAMBER, true);
                break;
            case ACTION_ILLUSION_ICECROWN:
                clicker->CastSpell(clicker, SPELL_TELEPORT_TO_ICECROWN, true);
                break;
            case ACTION_ILLUSION_STORMWIND:
                clicker->CastSpell(clicker, SPELL_TELEPORT_TO_STORMWIND, true);
                break;
        }

        me->ReplaceAllNpcFlags(UNIT_NPC_FLAG_NONE);
        me->DespawnOrUnsummon(1s);
    }

private:
    InstanceScript* _instance;
};

struct boss_yoggsaron_influence_tentacle : public NullCreatureAI
{
    boss_yoggsaron_influence_tentacle(Creature* creature) : NullCreatureAI(creature)
    {
        me->CastSpell(me, SPELL_GRIM_REPRISAL, true);
    }

    void DamageTaken(Unit*, uint32&, DamageEffectType, SpellSchoolMask) override
    {
        if (me->GetEntry() != NPC_INFLUENCE_TENTACLE)
            me->UpdateEntry(NPC_INFLUENCE_TENTACLE, 0, false);
    }

    void JustDied(Unit*) override
    {
        if (me->IsSummon())
            if (Unit* sara = me->ToTempSummon()->GetSummonerUnit())
                sara->GetAI()->DoAction(ACTION_INFLUENCE_TENTACLE_DIED);
    }
};

static void ApplyEmpoweredStacks(Unit* target)
{
    uint8 stack = std::min(uint8(target->GetHealthPct() / 10), (uint8)9);

    if (!stack)
    {
        target->RemoveAura(SPELL_EMPOWERED);
        target->CastSpell(target, SPELL_WEAKENED, true);
    }
    else if (Aura* aur = target->AddAura(SPELL_EMPOWERED, target))
    {
        aur->SetStackAmount(stack);
        target->RemoveAurasDueToSpell(SPELL_WEAKENED);
    }
}

struct boss_yoggsaron_immortal_guardian : public ScriptedAI
{
    explicit boss_yoggsaron_immortal_guardian(Creature* creature) : ScriptedAI(creature)
    {
        Reset();
    }

    static constexpr Milliseconds SPAWN_VISUAL_DELAY = 100ms;
    static constexpr Milliseconds SPAWN_STASIS_TIME = 4s; // 3.4 sniffs show 800ms, 3.1 footage show 4s
    static constexpr Milliseconds DRAIN_LIFE_HEALTH_CHECK = 2s;
    static constexpr Milliseconds DRAIN_LIFE_INTERVAL = 9500ms;

    void Reset() override
    {
        DoCastSelf(SPELL_RECENTLY_SPAWNED, true);
        if (Aura* aur = me->AddAura(SPELL_EMPOWERED_PASSIVE, me))
            aur->SetStackAmount(9);

        ApplyEmpoweredStacks(me);

        events.Reset();
        events.ScheduleEvent(EVENT_GUARDIAN_SPAWN_VISUAL, SPAWN_VISUAL_DELAY);
        events.ScheduleEvent(EVENT_GUARDIAN_SPAWN_RELEASE, SPAWN_STASIS_TIME);
        events.ScheduleEvent(EVENT_GUARDIAN_DRAIN_LIFE, DRAIN_LIFE_HEALTH_CHECK);
        me->SetControlled(true, UNIT_STATE_ROOT);
        _spawnStasis = true;
    }

    void EngageFromStasis()
    {
        if (!_spawnStasis)
            return;

        _spawnStasis = false;
        events.CancelEvent(EVENT_GUARDIAN_SPAWN_RELEASE);
        me->SetControlled(false, UNIT_STATE_ROOT);
        me->SetInCombatWithZone();
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        EngageFromStasis();
    }

    void MoveInLineOfSight(Unit* who) override
    {
        if (_spawnStasis)
            return;

        CreatureAI::MoveInLineOfSight(who);
    }

    void DamageTaken(Unit*, uint32& damage, DamageEffectType, SpellSchoolMask) override
    {
        if (damage >= me->GetHealth())
            damage = me->GetHealth() - 1;
    }

    void SpellHit(Unit* caster, SpellInfo const* spellInfo) override
    {
        if (spellInfo->Id == SPELL_SHADOW_BEACON)
            caster->GetAI()->DoAction(ACTION_YOGG_SARON_SHADOW_BEACON);
    }

    void UpdateAI(uint32 diff) override
    {
        events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
        {
            events.DelayEvents(Milliseconds(diff));
            return;
        }

        while (uint32 eventId = events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_GUARDIAN_SPAWN_VISUAL:
                    DoCastSelf(SPELL_SIMPLE_TELEPORT, false);
                    break;
                case EVENT_GUARDIAN_SPAWN_RELEASE:
                    EngageFromStasis();
                    break;
                case EVENT_GUARDIAN_DRAIN_LIFE:
                {
                    Unit* target = me->HealthBelowPct(85) ? SelectTargetFromPlayerList(40.0f) : nullptr;
                    if (target)
                    {
                        DoCast(target, SPELL_DRAIN_LIFE, false);
                        events.Repeat(DRAIN_LIFE_INTERVAL);
                    }
                    else
                        events.Repeat(DRAIN_LIFE_HEALTH_CHECK);

                    break;
                }
                default:
                    break;
            }
        }

        if (!UpdateVictim())
            return;

        if (!_spawnStasis)
            DoMeleeAttackIfReady();
    }

private:
    bool _spawnStasis{};
};

struct boss_yoggsaron_lich_king : public NullCreatureAI
{
    boss_yoggsaron_lich_king(Creature* c) : NullCreatureAI(c) { }

    bool _running;
    int32 _checkTimer;
    uint8 _step;

    void Reset() override
    {
        _running = true;
        _checkTimer = 0;
        _step = 0;
    }

    void NextStep(const uint32 time)
    {
        _step++;
        _checkTimer = time;
    }

    void Say(uint8 text, uint32 id)
    {
        Creature* creature = me->FindNearestCreature(id, 50);
        if (!creature)
            return;

        creature->AI()->Talk(text);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!_running)
            return;

        if (_checkTimer != 0)
        {
            _checkTimer -= diff;
            if (_checkTimer < 0)
                _checkTimer = 0;
        }
        else
            switch (_step)
            {
                case 0:
                    NextStep(5000);
                    break;
                case 1:
                    Say(SAY_LK_1, NPC_LICH_KING);
                    NextStep(7000);
                    break;
                case 2:
                    Say(SAY_IC_1, NPC_IMMOLATED_CHAMPION);
                    NextStep(6000);
                    break;
                case 3:
                    Say(SAY_IC_2, NPC_IMMOLATED_CHAMPION);
                    NextStep(6500);
                    break;
                case 4:
                    Say(SAY_LK_2, NPC_LICH_KING);
                    NextStep(7500);
                    break;
                case 5:
                    Say(SAY_YOGG_5, NPC_YOGG_SARON_VISION);
                    NextStep(5000);
                    break;
                case 6:
                    Say(SAY_YOGG_6, NPC_YOGG_SARON_VISION);
                    _running = false;
                    break;
            }
    }
};

struct boss_yoggsaron_llane : public NullCreatureAI
{
    boss_yoggsaron_llane(Creature* c) : NullCreatureAI(c) { }

    bool _running;
    int32 _checkTimer;
    uint8 _step;

    void Reset() override
    {
        _running = true;
        _checkTimer = 0;
        _step = 0;
    }

    void NextStep(const uint32 time)
    {
        _step++;
        _checkTimer = time;
    }

    void Say(uint8 text, uint32 id)
    {
        Creature* creature = me->FindNearestCreature(id, 50);
        if (!creature)
            return;

        creature->AI()->Talk(text);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!_running)
            return;

        if (_checkTimer != 0)
        {
            _checkTimer -= diff;
            if (_checkTimer < 0)
                _checkTimer = 0;
        }
        else
            switch (_step)
            {
                case 0:
                    NextStep(5000);
                    break;
                case 1:
                    Say(SAY_GARONA_1, NPC_GARONA);
                    NextStep(2000);
                    break;
                case 2:
                    Say(SAY_GARONA_2, NPC_GARONA);
                    NextStep(6500);
                    break;
                case 3:
                    Say(SAY_GARONA_3, NPC_GARONA);
                    NextStep(11000);
                    break;
                case 4:
                    Say(SAY_YOGG_1, NPC_YOGG_SARON_VISION);
                    NextStep(2500);
                    break;
                case 5:
                    Say(SAY_YOGG_2, NPC_YOGG_SARON_VISION);
                    NextStep(2500);
                    break;
                case 6:
                    Say(SAY_LLANE_1, NPC_KING_LLANE);
                    NextStep(10000);
                    break;
                case 7:
                    Say(SAY_GARONA_4, NPC_GARONA);
                    NextStep(5000);
                    break;
                case 8:
                    Say(SAY_YOGG_3, NPC_YOGG_SARON_VISION);
                    _running = false;
                    break;
            }
    }
};

struct boss_yoggsaron_neltharion : public ScriptedAI
{
    boss_yoggsaron_neltharion(Creature* c) : ScriptedAI(c) { }

    bool _running;
    int32 _checkTimer;
    uint8 _step;

    void Reset() override
    {
        _running = true;
        _checkTimer = 0;
        _step = 0;
    }

    void NextStep(const uint32 time)
    {
        _step++;
        _checkTimer = time;
    }

    void Say(uint8 text, uint32 id)
    {
        Creature* creature = me->FindNearestCreature(id, 50);
        if (!creature)
            return;

        creature->AI()->Talk(text);
            return;
    }

    void UpdateAI(uint32 diff) override
    {
        if (!_running)
            return;

        if (_checkTimer != 0)
        {
            _checkTimer -= diff;
            if (_checkTimer < 0)
                _checkTimer = 0;
        }
        else
            switch (_step)
            {
                case 0:
                    NextStep(5000);
                    break;
                case 1:
                    Say(SAY_NEL_1, NPC_NELTHARION);
                    NextStep(10000);
                    break;
                case 2:
                    Say(SAY_YAS_1, NPC_YSERA);
                    NextStep(4000);
                    break;
                case 3:
                    Say(SAY_NEL_2, NPC_NELTHARION);
                    NextStep(4000);
                    break;
                case 4:
                    Say(SAY_MAL_1, NPC_MALYGOS);
                    NextStep(8000);
                    break;
                case 5:
                    Say(SAY_YOGG_4, NPC_YOGG_SARON_VISION);
                    _running = false;
                    break;
            }
    }
};

struct boss_yoggsaron_voice : public NullCreatureAI
{
    boss_yoggsaron_voice(Creature* creature) : NullCreatureAI(creature)
    {
        _targets.clear();
        _current = 0;
    }

    EventMap events;
    GuidVector _targets;
    uint32 _current;

    void Reset() override
    {
        events.Reset();
        _targets.clear();
        _current = 0;
        me->RemoveAllAuras();
    }

    void DoAction(int32 param) override
    {
        if (param == ACTION_VOICE_START)
        {
            DoCastSelf(SPELL_INSANE_PERIODIC, true);
            DoCastSelf(SPELL_SANITY_BASE, true);
        }
        else if (param == ACTION_VOICE_STOP)
            Reset();
    }

    void SpellHitTarget(Unit* target, SpellInfo const* spellInfo) override
    {
        if (spellInfo->Id == SPELL_INSANE1)
        {
            // Drive Me Crazy achievement failed
            if (me->GetInstanceScript())
                if (Creature* yogg = me->GetInstanceScript()->GetCreature(BOSS_YOGGSARON))
                    yogg->AI()->DoAction(ACTION_FAILED_DRIVE_ME_CRAZY);

            events.ScheduleEvent(40, 2s);
            _targets.push_back(target->GetGUID());
        }
    }

    void UpdateAI(uint32 diff) override
    {
        events.Update(diff);
        switch (events.ExecuteEvent())
        {
            case 40:
                {
                    ObjectGuid _guid = _targets.at(_current);
                    ++_current;

                    if (Player* player = ObjectAccessor::GetPlayer(*me, _guid))
                    {
                        Talk(WHISPER_VOICE_INSANE, player);
                    }
                    break;
                }
        }
    }
};

// 63830, 63881 - Malady of the Mind
class spell_yogg_saron_malady_of_the_mind_aura : public AuraScript
{
    PrepareAuraScript(spell_yogg_saron_malady_of_the_mind_aura);

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_MALADY_OF_THE_MIND_TRIGGER });
    }

    void OnRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        GetUnitOwner()->CastCustomSpell(SPELL_MALADY_OF_THE_MIND_TRIGGER, SPELLVALUE_MAX_TARGETS, 1, GetUnitOwner(), true);
    }

    void Register() override
    {
        OnEffectRemove += AuraEffectRemoveFn(spell_yogg_saron_malady_of_the_mind_aura::OnRemove, EFFECT_1, SPELL_AURA_MOD_FEAR, AURA_EFFECT_HANDLE_REAL);
    }
};

// 64148 - Diminsh Power
class spell_yogg_saron_diminish_power_aura : public AuraScript
{
    PrepareAuraScript(spell_yogg_saron_diminish_power_aura);

    static bool IsJudgementDamageSpell(SpellInfo const* spellInfo)
    {
        return spellInfo &&
            spellInfo->SpellFamilyName == SPELLFAMILY_PALADIN &&
            (spellInfo->SpellFamilyFlags[0] & 0x800000);
    }

    // Serverside proc (no triggered spell in DBC): taken melee hits and melee
    // abilities break the Diminish Power channel. Sniffed: only the active
    // channel breaks, the initial 1.5s cast is not interruptible by damage
    void HandleProc(AuraEffect const* /*aurEff*/, ProcEventInfo& eventInfo)
    {
        PreventDefaultAction();

        DamageInfo* damageInfo = eventInfo.GetDamageInfo();
        if (!damageInfo || !damageInfo->GetDamage() || IsJudgementDamageSpell(eventInfo.GetSpellInfo()))
            return;

        if (Spell* spell = GetTarget()->GetCurrentSpell(CURRENT_CHANNELED_SPELL))
            if (spell->getState() == SPELL_STATE_CASTING)
                GetTarget()->InterruptSpell(CURRENT_CHANNELED_SPELL);
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_yogg_saron_diminish_power_aura::HandleProc, EFFECT_0, SPELL_AURA_PROC_TRIGGER_SPELL);
    }
};

// 63802 - Brain Link
struct BrainLinkTargets : public DataMap::Base
{
    ObjectGuid first;
    ObjectGuid second;
};

// Stores the two targets selected for a Brain Link cast on the caster.
static char const* const BrainLinkTargetsKey = "spell_yogg_saron_brain_link";

class spell_yogg_saron_brain_link : public SpellScript
{
    PrepareSpellScript(spell_yogg_saron_brain_link);

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        Unit* caster = GetCaster();
        if (!caster)
            return;

        BrainLinkTargets* brainLinkTargets = caster->CustomData.GetDefault<BrainLinkTargets>(BrainLinkTargetsKey);
        brainLinkTargets->first.Clear();
        brainLinkTargets->second.Clear();

        std::list<WorldObject*> filteredTargets;
        for (WorldObject* target : targets)
        {
            Unit* unit = target->ToUnit();
            if (!unit || unit->GetPositionZ() <= 300.0f || unit->HasAura(SPELL_BRAIN_LINK))
                continue;

            filteredTargets.push_back(target);
        }

        targets.swap(filteredTargets);
        if (targets.size() > 2)
            Acore::Containers::RandomResize(targets, 2);

        if (targets.size() != 2)
            return;

        auto itr = targets.begin();
        brainLinkTargets->first = (*itr++)->GetGUID();
        brainLinkTargets->second = (*itr)->GetGUID();
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_yogg_saron_brain_link::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
    }
};

class spell_yogg_saron_brain_link_aura : public AuraScript
{
    PrepareAuraScript(spell_yogg_saron_brain_link_aura);

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_BRAIN_LINK_DAMAGE, SPELL_BRAIN_LINK_OK });
    }

    void HandleOnEffectApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        PreventDefaultAction();
        Unit* owner = GetUnitOwner();
        Unit* caster = GetCaster();
        BrainLinkTargets* brainLinkTargets = caster ? caster->CustomData.Get<BrainLinkTargets>(BrainLinkTargetsKey) : nullptr;

        if (!brainLinkTargets)
        {
            SetDuration(0);
            return;
        }

        if (brainLinkTargets->first == owner->GetGUID())
            _targetGUID = brainLinkTargets->second;
        else if (brainLinkTargets->second == owner->GetGUID())
            _targetGUID = brainLinkTargets->first;
        else
        {
            SetDuration(0);
            return;
        }

        Unit* target = ObjectAccessor::GetUnit(*owner, _targetGUID);
        if (!target || !target->IsAlive())
        {
            _targetGUID = ObjectGuid::Empty;
            SetDuration(0);
        }
    }

    void OnPeriodic(AuraEffect const*  /*aurEff*/)
    {
        Unit* owner = GetUnitOwner();
        if (!owner)
        {
            SetDuration(0);
            return;
        }

        Unit* _target = ObjectAccessor::GetUnit(*owner, _targetGUID);
        if (!_target || !_target->IsAlive() || std::fabs(owner->GetPositionZ() - _target->GetPositionZ()) > 10.0f) // Target or owner underground
        {
            SetDuration(0);
            return;
        }

        if (owner->GetDistance(_target) > 20.0f)
            owner->CastSpell(_target, SPELL_BRAIN_LINK_DAMAGE, true);
        else
            owner->CastSpell(_target, SPELL_BRAIN_LINK_OK, true);
    }

    void Register() override
    {
        OnEffectApply += AuraEffectApplyFn(spell_yogg_saron_brain_link_aura::HandleOnEffectApply, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY, AURA_EFFECT_HANDLE_REAL);
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_yogg_saron_brain_link_aura::OnPeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }

protected:
    ObjectGuid _targetGUID;
};

// 64465 - Shadow Beacon
class spell_yogg_saron_shadow_beacon_aura : public AuraScript
{
    PrepareAuraScript(spell_yogg_saron_shadow_beacon_aura);

        void OnApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
        {
            if (Creature* target = GetTarget()->ToCreature())
            {
                target->SetEntry(NPC_MARKED_IMMORTAL_GUARDIAN);
            }
        }

        void OnRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
        {
            if (Creature* target = GetTarget()->ToCreature())
            {
                target->SetEntry(NPC_IMMORTAL_GUARDIAN);
            }
        }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_yogg_saron_shadow_beacon_aura::OnApply, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL, AURA_EFFECT_HANDLE_REAL);
        AfterEffectRemove += AuraEffectRemoveFn(spell_yogg_saron_shadow_beacon_aura::OnRemove, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL, AURA_EFFECT_HANDLE_REAL);
    }
};

// 65206 - Destabilization Matrix
class spell_yogg_saron_destabilization_matrix : public SpellScript
{
    PrepareSpellScript(spell_yogg_saron_destabilization_matrix);

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DESTABILIZATION_MATRIX_ATTACK });
    }

    void HandleDummyEffect(SpellEffIndex effIndex)
    {
        PreventHitDefaultEffect(effIndex);
        if (Unit* target = GetHitUnit())
            GetCaster()->CastSpell(target, SPELL_DESTABILIZATION_MATRIX_ATTACK, false);
    }

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        WorldObject* target = nullptr;
        for (std::list<WorldObject*>::iterator itr = targets.begin(); itr != targets.end(); ++itr)
            if (!(*itr)->ToUnit()->HasAura(SPELL_DESTABILIZATION_MATRIX_ATTACK))
            {
                target = *itr;
                break;
            }

        targets.clear();
        if (target)
            targets.push_back(target);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_yogg_saron_destabilization_matrix::HandleDummyEffect, EFFECT_0, SPELL_EFFECT_DUMMY);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_yogg_saron_destabilization_matrix::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENTRY);
    }
};

// 64172 - Titanic Storm
class spell_yogg_saron_titanic_storm : public SpellScript
{
    PrepareSpellScript(spell_yogg_saron_titanic_storm);

    void HandleDummyEffect(SpellEffIndex effIndex)
    {
        PreventHitDefaultEffect(effIndex);
        if (Unit* target = GetHitUnit())
            Unit::Kill(GetCaster(), target);
    }

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        WorldObject* target = nullptr;
        for (std::list<WorldObject*>::iterator itr = targets.begin(); itr != targets.end(); ++itr)
            if ((*itr)->ToUnit()->HasAura(SPELL_WEAKENED))
            {
                target = *itr;
                break;
            }

        targets.clear();
        if (target)
            targets.push_back(target);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_yogg_saron_titanic_storm::HandleDummyEffect, EFFECT_0, SPELL_EFFECT_DUMMY);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_yogg_saron_titanic_storm::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENTRY);
    }
};

// 64164, 64168 - Lunatic Gaze
class spell_yogg_saron_lunatic_gaze : public SpellScript
{
    PrepareSpellScript(spell_yogg_saron_lunatic_gaze);

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        Unit* caster = GetCaster();
        // 64168 inherits SPELL_ATTR2_IGNORE_LINE_OF_SIGHT from the aura triggering it, so the illusion room walls have to be checked here
        bool ignoreLos = GetSpellInfo()->HasAttribute(SPELL_ATTR2_IGNORE_LINE_OF_SIGHT);

        targets.remove_if([caster, ignoreLos](WorldObject* target)
        {
            if (!target->HasInArc(M_PI, caster))
                return true;

            return !ignoreLos && !caster->IsWithinLOSInMap(target, VMAP::ModelIgnoreFlags::M2);
        });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_yogg_saron_lunatic_gaze::FilterTargets, EFFECT_ALL, TARGET_UNIT_SRC_AREA_ENEMY);
    }
};

// 64174 - Protective Gaze
class spell_yogg_saron_protective_gaze_aura : public AuraScript
{
    PrepareAuraScript(spell_yogg_saron_protective_gaze_aura);

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_HODIR_FLASH_FREEZE });
    }

    void CalculateAmount(AuraEffect const* /*aurEff*/, int32& amount, bool& /*canBeRecalculated*/)
    {
        // Set absorbtion amount to unlimited
        amount = -1;
    }

    void Absorb(AuraEffect* /*aurEff*/, DamageInfo& dmgInfo, uint32& absorbAmount)
    {
        Unit* target = GetTarget();
        if (dmgInfo.GetDamage() < target->GetHealth() || !GetCaster() || GetCaster()->ToCreature()->GetSpellHistory()->HasCooldown(SPELL_HODIR_FLASH_FREEZE))
            return;

        target->CastSpell(target, SPELL_HODIR_FLASH_FREEZE, true);
        GetCaster()->GetSpellHistory()->StartCooldown(sSpellMgr->AssertSpellInfo(SPELL_HODIR_FLASH_FREEZE), 0);
        absorbAmount = dmgInfo.GetDamage();
    }

    void Register() override
    {
        DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_yogg_saron_protective_gaze_aura::CalculateAmount, EFFECT_0, SPELL_AURA_SCHOOL_ABSORB);
        OnEffectAbsorb += AuraEffectAbsorbFn(spell_yogg_saron_protective_gaze_aura::Absorb, EFFECT_0);
    }
};

// 64161 - Empowered
class spell_yogg_saron_empowered_aura : public AuraScript
{
    PrepareAuraScript(spell_yogg_saron_empowered_aura);

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_EMPOWERED, SPELL_WEAKENED });
    }

    void OnPeriodic(AuraEffect const*  /*aurEff*/)
    {
        ApplyEmpoweredStacks(GetUnitOwner());
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_yogg_saron_empowered_aura::OnPeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 64555 - Insane Periodic
class spell_yogg_saron_insane_periodic_trigger : public SpellScript
{
    PrepareSpellScript(spell_yogg_saron_insane_periodic_trigger);

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_INSANE1, SPELL_INSANE2 });
    }

    void HandleDummyEffect(SpellEffIndex effIndex)
    {
        PreventHitDefaultEffect(effIndex);
        Player* target = GetHitPlayer();
        if (!target)
            return;

        Unit* caster = GetCaster();
        caster->CastSpell(target, SPELL_INSANE1, true);
        target->CastSpell(target, SPELL_INSANE2, true);
    }

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        std::list<WorldObject*> tmplist;
        for (std::list<WorldObject*>::iterator itr = targets.begin(); itr != targets.end(); ++itr)
            if ((*itr)->IsPlayer() && !(*itr)->ToPlayer()->HasAOECharmAura() && !(*itr)->ToPlayer()->HasAura(SPELL_SANITY))
                tmplist.push_back(*itr);

        targets.clear();
        for (std::list<WorldObject*>::iterator itr = tmplist.begin(); itr != tmplist.end(); ++itr)
            targets.push_back(*itr);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_yogg_saron_insane_periodic_trigger::HandleDummyEffect, EFFECT_0, SPELL_EFFECT_DUMMY);
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_yogg_saron_insane_periodic_trigger::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
    }
};

// 63120 - Insane
class spell_yogg_saron_insane_aura : public AuraScript
{
    PrepareAuraScript(spell_yogg_saron_insane_aura);

    void OnRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        Unit::Kill(GetUnitOwner(), GetUnitOwner());
    }

    void Register() override
    {
        OnEffectRemove += AuraEffectRemoveFn(spell_yogg_saron_insane_aura::OnRemove, EFFECT_0, SPELL_AURA_AOE_CHARM, AURA_EFFECT_HANDLE_REAL);
    }
};

// 63050 - Sanity
class spell_yogg_saron_sanity : public SpellScript
{
    PrepareSpellScript(spell_yogg_saron_sanity);

    void ModSanityStacks()
    {
        GetSpell()->SetSpellValue(SPELLVALUE_AURA_STACK, 100);
    }

    void Register() override
    {
        BeforeCast += SpellCastFn(spell_yogg_saron_sanity::ModSanityStacks);
    }
};

// 64169 - Sanity Well
class spell_yogg_saron_sanity_well_aura : public AuraScript
{
    PrepareAuraScript(spell_yogg_saron_sanity_well_aura);

    void HandleEffectCalcPeriodic(AuraEffect const* /*aurEff*/, bool& isPeriodic, int32& amplitude)
    {
        isPeriodic = true;
        amplitude = 2 * IN_MILLISECONDS;
    }

    void HandleEffectPeriodic(AuraEffect const*   /*aurEff*/)
    {
        Unit* target = GetTarget();
        if (!target || !target->IsPlayer())
            return;

        if (Aura* aur = target->GetAura(SPELL_SANITY))
            aur->SetStackAmount(std::min(100, aur->GetStackAmount() + 20));
    }

    void Register() override
    {
        DoEffectCalcPeriodic += AuraEffectCalcPeriodicFn(spell_yogg_saron_sanity_well_aura::HandleEffectCalcPeriodic, EFFECT_0, SPELL_AURA_MOD_DAMAGE_PERCENT_DONE);
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_yogg_saron_sanity_well_aura::HandleEffectPeriodic, EFFECT_0, SPELL_AURA_MOD_DAMAGE_PERCENT_DONE);
    }
};

const Position SanityWellsPos[5] =
{
    {2042.56f,  -40.3667f,  329.274f,  0.0f},
    {1975.89f,   40.0216f,    331.1f,  0.0f},
    {1987.12f,  -91.2702f,  330.186f,  0.0f},
    {1900.48f,  -51.2386f,   332.13f,  0.0f},
    {1899.94f,  0.330621f,  332.296f,  0.0f}
};

// 64170 - Sanity Well
class spell_keeper_freya_summon_sanity_well : public SpellScript
{
    PrepareSpellScript(spell_keeper_freya_summon_sanity_well);

    void OnEffect(SpellEffIndex /*effIndex*/)
    {
        if (Unit* caster = GetCaster())
            for (int i = 0; i < 5; i++)
                caster->SummonCreature(NPC_SANITY_WELL, SanityWellsPos[i]);
    }

    void Register() override
    {
        OnEffectLaunch += SpellEffectFn(spell_keeper_freya_summon_sanity_well::OnEffect, EFFECT_0, SPELL_EFFECT_SEND_EVENT);
    }
};

/* 63881 - Malady of the Mind
   63795 - Psychosis
   63830 - Malady of the Mind
   64164 - Lunatic Gaze
   64059 - Induce Madness
   63803 - Brain Link
   65301 - Psychosis
   64168 - Lunatic Gaze */
enum SanityReduce
{
    SPELL_SANITY_SCREEN_EFFECT    = 63752,
    SPELL_LUNATIC_GAZE_TRIGGER    = 64168,
    SPELL_YS_LUNATIC_GAZE_TRIGGER = 64164
};

class spell_yogg_saron_sanity_reduce : public SpellScript
{
    PrepareSpellScript(spell_yogg_saron_sanity_reduce);

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_CANCEL_ILLUSION_AURA, SPELL_SANITY_SCREEN_EFFECT });
    }

    void HandleScriptEffect(SpellEffIndex effIndex)
    {
        PreventHitDefaultEffect(effIndex);
        Player* target = GetHitPlayer();
        if (!target)
            return;

        uint8 _reduceAmount = 0;
        switch (GetSpellInfo()->Id)
        {
            case SPELL_SARA_PSYCHOSIS_10:
                _reduceAmount = 9;
                break;
            case SPELL_SARA_PSYCHOSIS_25:
                _reduceAmount = 12;
                break;
            case SPELL_MALADY_OF_THE_MIND:
                _reduceAmount = 3;
                break;
            case SPELL_MALADY_OF_THE_MIND_TRIGGER:
                _reduceAmount = 3;
                break;
            case SPELL_BRAIN_LINK_DAMAGE:
                _reduceAmount = 2;
                break;
            case SPELL_LUNATIC_GAZE_TRIGGER:
                _reduceAmount = 2;
                break;
            case SPELL_YS_LUNATIC_GAZE_TRIGGER:
                _reduceAmount = 4;
                break;
            case SPELL_INDUCE_MADNESS:
                // Teleported out of brain
                if (target->GetPositionZ() > 300.0f)
                    return;
                else
                    target->CastSpell(target, SPELL_CANCEL_ILLUSION_AURA, true); // else we are underground, remove illusion aura and teleport outside
                _reduceAmount = 100;
                break;
        }

        if (Aura* aur = target->GetAura(SPELL_SANITY))
        {
            if ((aur->GetStackAmount() - _reduceAmount) <= 20)
                target->CastSpell(target, SPELL_SANITY_SCREEN_EFFECT, true);
            aur->ModStackAmount(-_reduceAmount);
        }
    }

    // Psychosis and Malady of the Mind skip anyone at 40 Sanity or less, so that their random
    // targeting evens out across the raid instead of finishing off the lowest players.
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        targets.remove_if([](WorldObject* target)
        {
            Unit* unit = target->ToUnit();
            if (!unit)
                return true;

            Aura* sanity = unit->GetAura(SPELL_SANITY);
            return !sanity || sanity->GetStackAmount() <= 40;
        });
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_yogg_saron_sanity_reduce::HandleScriptEffect, EFFECT_FIRST_FOUND, SPELL_EFFECT_SCRIPT_EFFECT);

        if (m_scriptSpellId == SPELL_SARA_PSYCHOSIS_10 || m_scriptSpellId == SPELL_SARA_PSYCHOSIS_25 || m_scriptSpellId == SPELL_MALADY_OF_THE_MIND)
            OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_yogg_saron_sanity_reduce::FilterTargets, EFFECT_ALL, TARGET_UNIT_SRC_AREA_ENEMY);
    }
};

// 64467 - Empowering Shadows
enum EmpoweringShadows
{
    SPELL_EMPOWERING_SHADOWS_HEAL_10 = 64468,
    SPELL_EMPOWERING_SHADOWS_HEAL_25 = 64486
};

class spell_yogg_saron_empowering_shadows : public SpellScript
{
    PrepareSpellScript(spell_yogg_saron_empowering_shadows);

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_EMPOWERING_SHADOWS_HEAL_10, SPELL_EMPOWERING_SHADOWS_HEAL_25 });
    }

    void HandleScriptEffect(SpellEffIndex effIndex)
    {
        PreventHitDefaultEffect(effIndex);
        if (Unit* target = GetHitUnit())
            target->CastSpell(target, target->GetMap()->Is25ManRaid() ? SPELL_EMPOWERING_SHADOWS_HEAL_25 : SPELL_EMPOWERING_SHADOWS_HEAL_10, true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_yogg_saron_empowering_shadows::HandleScriptEffect, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
    }
};

// 64184 - In the Maws of the Old God
class spell_yogg_saron_in_the_maws_of_the_old_god : public SpellScript
{
    PrepareSpellScript(spell_yogg_saron_in_the_maws_of_the_old_god);

    SpellCastResult CheckCast()
    {
        if (!GetCaster()->IsPlayer())
            return SPELL_FAILED_BAD_TARGETS;

        Unit* target = GetCaster()->ToPlayer()->GetSelectedUnit();
        if (!target || target->GetEntry() != NPC_YOGG_SARON)
            return SPELL_FAILED_BAD_TARGETS;

        Spell* spell = target->GetCurrentSpell(CURRENT_GENERIC_SPELL);
        if (!spell || spell->GetSpellInfo()->Id != SPELL_DEAFENING_ROAR)
            return SPELL_FAILED_TARGET_AURASTATE;

        return SPELL_CAST_OK;
    }

    void Register() override
    {
        OnCheckCast += SpellCheckCastFn(spell_yogg_saron_in_the_maws_of_the_old_god::CheckCast);
    }
};

/* 63744 - Sara's Anger
   63747 - Sara's Fervor
   63745 - Sara's Blessing */
class spell_yogg_saron_target_selectors : public SpellScript
{
    PrepareSpellScript(spell_yogg_saron_target_selectors);

    void HandleScript(SpellEffIndex /*effIndex*/)
    {
        if (Unit* target = GetHitUnit())
        {
            GetCaster()->SetFacingToObject(target);
            GetCaster()->CastSpell(target, uint32(GetEffectValue()));
        }
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_yogg_saron_target_selectors::HandleScript, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 64132 - Constrictor Tentacle
class spell_yogg_saron_constrictor_tentacle : public SpellScript
{
    PrepareSpellScript(spell_yogg_saron_constrictor_tentacle);

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        // The tentacle erupts at the marked player's feet, so skip players below
        // the platform (illusion realms and brain room).
        targets.remove_if([](WorldObject* target) { return target->GetPositionZ() <= 300.0f; });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_yogg_saron_constrictor_tentacle::FilterTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
    }
};

// 64132 - Constrictor Tentacle
class spell_yogg_saron_constrictor_tentacle_aura : public AuraScript
{
    PrepareAuraScript(spell_yogg_saron_constrictor_tentacle_aura);

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_CONSTRICTOR_TENTACLE_SUMMON });
    }

    void OnApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        // Spawns the tentacle on the marked player so it grabs them on the spot.
        GetTarget()->CastSpell(GetTarget(), SPELL_CONSTRICTOR_TENTACLE_SUMMON, true);
    }

    void Register() override
    {
        AfterEffectApply += AuraEffectApplyFn(spell_yogg_saron_constrictor_tentacle_aura::OnApply, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 64125, 64126 - Squeeze
class spell_yogg_saron_squeeze_aura : public AuraScript
{
    PrepareAuraScript(spell_yogg_saron_squeeze_aura);

    // Immunities (Divine Shield, Ice Block, ...) purge this aura; killing the
    // tentacle on removal is what actually frees the player from the vehicle.
    void OnRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        if (Unit* vehicle = GetTarget()->GetVehicleBase())
            if (vehicle->IsAlive())
                vehicle->KillSelf();
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_yogg_saron_squeeze_aura::OnRemove, EFFECT_0, SPELL_AURA_PERIODIC_DAMAGE, AURA_EFFECT_HANDLE_REAL);
    }
};

// 63305 - Grim Reprisal
class spell_yogg_saron_grim_reprisal_aura : public AuraScript
{
    PrepareAuraScript(spell_yogg_saron_grim_reprisal_aura);

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_GRIM_REPRISAL_DAMAGE });
    }

    void HandleProc(AuraEffect const* aurEff, ProcEventInfo& eventInfo)
    {
        DamageInfo* damageInfo = eventInfo.GetDamageInfo();

        if (!damageInfo || !damageInfo->GetDamage())
            return;

        Unit* attacker = damageInfo->GetAttacker();
        if (!attacker || attacker->IsTotem())
            return;

        int32 damage = CalculatePct(static_cast<int32>(damageInfo->GetDamage()), 60);
        GetTarget()->CastCustomSpell(SPELL_GRIM_REPRISAL_DAMAGE, SPELLVALUE_BASE_POINT0, damage, attacker, true, nullptr, aurEff);
    }

    void Register() override
    {
        OnEffectProc += AuraEffectProcFn(spell_yogg_saron_grim_reprisal_aura::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
    }
};

class achievement_yogg_saron_drive_me_crazy : public AchievementCriteriaScript
{
public:
    achievement_yogg_saron_drive_me_crazy() : AchievementCriteriaScript("achievement_yogg_saron_drive_me_crazy") {}

    bool OnCheck(Player*  /*player*/, Unit* target, uint32 /*criteria_id*/) override
    {
        return target && target->GetAI()->GetData(DATA_GET_DRIVE_ME_CRAZY); // target = Yogg-Saron
    }
};

class achievement_yogg_saron_darkness : public AchievementCriteriaScript
{
public:
    achievement_yogg_saron_darkness(char const* name, uint32 count) : AchievementCriteriaScript(name),
        _keepersCount(count)
    {
    }

    bool OnCheck(Player* player, Unit*  /*target*/ /*Yogg-Saron*/, uint32 /*criteria_id*/) override
    {
        if (player->GetInstanceScript())
            if (Creature* sara = player->GetInstanceScript()->GetCreature(DATA_SARA))
                return sara->GetAI()->GetData(DATA_GET_KEEPERS_COUNT) <= _keepersCount;

        return false;
    }

private:
    uint32 const _keepersCount;
};

class achievement_yogg_saron_he_waits_dreaming : public AchievementCriteriaScript
{
public:
    achievement_yogg_saron_he_waits_dreaming(char const* name, uint8 illusion) : AchievementCriteriaScript(name),
        _requiredIllusion(illusion)
    {
    }

    bool OnCheck(Player* player, Unit*  /*target*/ /*Yogg-Saron*/, uint32 /*criteria_id*/) override
    {
        if (player->GetInstanceScript())
            if (Creature* sara = player->GetInstanceScript()->GetCreature(DATA_BRAIN_OF_YOGG_SARON))
                return sara->GetAI()->GetData(DATA_GET_CURRENT_ILLUSION) == _requiredIllusion;

        return false;
    }

private:
    uint8 const _requiredIllusion;
};

class achievement_yogg_saron_kiss_and_make_up : public AchievementCriteriaScript
{
public:
    achievement_yogg_saron_kiss_and_make_up() : AchievementCriteriaScript("achievement_yogg_saron_kiss_and_make_up") {}

    bool OnCheck(Player*  /*player*/, Unit* target /*Sara*/, uint32 /*criteria_id*/) override
    {
        return target && target->GetEntry() == NPC_SARA && target->GetAI() && target->GetAI()->GetData(DATA_GET_SARA_PHASE);
    }
};

void AddSC_boss_yoggsaron()
{
    RegisterUlduarCreatureAI(boss_yoggsaron);
    RegisterUlduarCreatureAI(boss_yoggsaron_sara);
    RegisterUlduarCreatureAI(boss_yoggsaron_cloud);
    RegisterUlduarCreatureAI(boss_yoggsaron_guardian_of_ys);
    RegisterUlduarCreatureAI(boss_yoggsaron_brain);
    RegisterUlduarCreatureAI(boss_yoggsaron_death_orb);
    RegisterUlduarCreatureAI(boss_yoggsaron_death_ray);
    RegisterUlduarCreatureAI(boss_yoggsaron_crusher_tentacle);
    RegisterUlduarCreatureAI(boss_yoggsaron_corruptor_tentacle);
    RegisterUlduarCreatureAI(boss_yoggsaron_constrictor_tentacle);
    RegisterUlduarCreatureAI(boss_yoggsaron_keeper);
    RegisterUlduarCreatureAI(boss_yoggsaron_descend_portal);
    RegisterUlduarCreatureAI(boss_yoggsaron_influence_tentacle);
    RegisterUlduarCreatureAI(boss_yoggsaron_immortal_guardian);
    RegisterUlduarCreatureAI(boss_yoggsaron_lich_king);
    RegisterUlduarCreatureAI(boss_yoggsaron_llane);
    RegisterUlduarCreatureAI(boss_yoggsaron_neltharion);
    RegisterUlduarCreatureAI(boss_yoggsaron_voice);

    // SPELLS
    RegisterSpellScript(spell_yogg_saron_malady_of_the_mind_aura);
    RegisterSpellScript(spell_yogg_saron_diminish_power_aura);
    RegisterSpellAndAuraScriptPair(spell_yogg_saron_brain_link, spell_yogg_saron_brain_link_aura);
    RegisterSpellScript(spell_yogg_saron_shadow_beacon_aura);
    RegisterSpellScript(spell_yogg_saron_destabilization_matrix);
    RegisterSpellScript(spell_yogg_saron_titanic_storm);
    RegisterSpellScript(spell_yogg_saron_lunatic_gaze);
    RegisterSpellScript(spell_yogg_saron_protective_gaze_aura);
    RegisterSpellScript(spell_yogg_saron_empowered_aura);
    RegisterSpellScript(spell_yogg_saron_insane_periodic_trigger);
    RegisterSpellScript(spell_yogg_saron_insane_aura);
    RegisterSpellScript(spell_yogg_saron_sanity);
    RegisterSpellScript(spell_yogg_saron_sanity_well_aura);
    RegisterSpellScript(spell_keeper_freya_summon_sanity_well);
    RegisterSpellScript(spell_yogg_saron_sanity_reduce);
    RegisterSpellScript(spell_yogg_saron_empowering_shadows);
    RegisterSpellScript(spell_yogg_saron_in_the_maws_of_the_old_god);
    RegisterSpellScript(spell_yogg_saron_target_selectors);
    RegisterSpellAndAuraScriptPair(spell_yogg_saron_constrictor_tentacle, spell_yogg_saron_constrictor_tentacle_aura);
    RegisterSpellScript(spell_yogg_saron_squeeze_aura);
    RegisterSpellScript(spell_yogg_saron_grim_reprisal_aura);

    // ACHIEVEMENTS
    new achievement_yogg_saron_drive_me_crazy();
    new achievement_yogg_saron_darkness("achievement_yogg_saron_three_lights_in_the_darkness", 3);
    new achievement_yogg_saron_darkness("achievement_yogg_saron_two_lights_in_the_darkness", 2);
    new achievement_yogg_saron_darkness("achievement_yogg_saron_one_light_in_the_darkness", 1);
    new achievement_yogg_saron_darkness("achievement_yogg_saron_alone_in_the_darkness", 0);
    new achievement_yogg_saron_he_waits_dreaming("achievement_yogg_saron_he_waits_dreaming_stormwind", ACTION_ILLUSION_STORMWIND);
    new achievement_yogg_saron_he_waits_dreaming("achievement_yogg_saron_he_waits_dreaming_chamber", ACTION_ILLUSION_DRAGONS);
    new achievement_yogg_saron_he_waits_dreaming("achievement_yogg_saron_he_waits_dreaming_icecrown", ACTION_ILLUSION_ICECROWN);
    new achievement_yogg_saron_kiss_and_make_up();
}
