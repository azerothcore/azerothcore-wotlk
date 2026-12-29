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

#ifndef DEF_EYE_OF_ETERNITY_H
#define DEF_EYE_OF_ETERNITY_H

#include "CreatureAIImpl.h"

#define DataHeader "EOE"
#define EyeOfEternityScriptName "instance_eye_of_eternity"

uint32 const EncounterCount = 1;

enum Objects
{
    GO_NEXUS_PLATFORM           = 193070,
    GO_IRIS_N                   = 193958,
    GO_IRIS_H                   = 193960,
    GO_EXIT_PORTAL              = 193908,
};
#define ALEXSTRASZA_GIFT        DUNGEON_MODE(193905, 193967)
#define HEART_OF_MAGIC          DUNGEON_MODE(194158, 194159)

enum NPCs
{
    NPC_MALYGOS                 = 28859,
    NPC_WORLD_TRIGGER_LAOI      = 22517,
    NPC_POWER_SPARK             = 30084,
    NPC_VORTEX                  = 30090,
    NPC_NEXUS_LORD              = 30245,
    NPC_SCION_OF_ETERNITY       = 30249,
    NPC_HOVER_DISK              = 30248,
    NPC_HOVER_DISK_NEXUS_LORD   = 30234,
    NPC_ARCANE_OVERLOAD         = 30282,
    NPC_SURGE_OF_POWER          = 30334,
    NPC_STATIC_FIELD            = 30592,
    NPC_ALEXSTRASZA             = 32295,
    NPC_WYRMREST_SKYTALON       = 30161,
};

enum Data
{
    DATA_MALYGOS                = 0,
    DATA_IRIS,
    DATA_EXIT_PORTAL,
    DATA_NEXUS_PLATFORM,
    DATA_IRIS_ACTIVATED,
    DATA_SET_IRIS_INACTIVE,
    DATA_HIDE_IRIS_AND_PORTAL,
    DATA_VORTEX_TRIGGER,
};

enum eSpells
{
    SPELL_PORTAL_BEAM                   = 56046,
    SPELL_RANDOM_PORTAL                 = 56047,
    SPELL_PORTAL_VISUAL_CLOSED          = 55949,
    SPELL_IRIS_ACTIVATED                = 61012,
    SPELL_POWER_SPARK_VISUAL            = 55845,
    SPELL_POWER_SPARK_GROUND_BUFF       = 55852,
    SPELL_POWER_SPARK_MALYGOS_BUFF      = 56152,

    SPELL_TELEPORT_VISUAL               = 41232,

    SPELL_SCION_ARCANE_BARRAGE          = 56397,
    SPELL_ARCANE_SHOCK                  = 57058,
    SPELL_HASTE                         = 57060,

    SPELL_ALEXSTRASZA_GIFT              = 61028,
    SPELL_SUMMON_RED_DRAGON_BUDDY       = 56070,
    SPELL_RIDE_RED_DRAGON               = 56072,
};

enum eAchiev
{
    ACHIEV_CRITERIA_DENYIN_THE_SCION_10     = 7573,
    ACHIEV_CRITERIA_DENYIN_THE_SCION_25     = 7574,
    ACHIEV_CRITERIA_A_POKE_IN_THE_EYE_10    = 7174,
    ACHIEV_CRITERIA_A_POKE_IN_THE_EYE_25    = 7175,
    ACHIEV_YOU_DONT_HAVE_AN_ENTERNITY_EVENT = 20387,
};

enum EoEMisc : uint32
{
    AREA_EYE_OF_ETERNITY                    = 4500,
    EVENT_DESTROY_PLATFORM                  = 20158,
    EVENT_IRIS_ACTIVATED                    = 20711,
    PLATFORM_DESTROY_DAMAGE                 = 6500000,
};

enum EoEActions
{
    ACTION_POWER_SPARK_FOLLOW   = 1,
    ACTION_POWER_SPARK_STOP     = 2,
    ACTION_DISK_START_MOVING    = 1,
};

enum AlexstraszaEvents
{
    EVENT_ALEXSTRASZA_GIFT      = 1,
    EVENT_ALEXSTRASZA_SAY_TWO   = 2,
    EVENT_ALEXSTRASZA_SAY_THREE = 3,
    EVENT_ALEXSTRASZA_SAY_FOUR  = 4,
};

/*** POSITIONS/WAYPOINTS BELOW ***/

const Position CenterPos = {754.395f, 1301.27f, 266.10f, 0.0f};
float const NexusLordDiskZ = 267.208f; // platform floor (266.208) + 1

// Nexus Lord disks: spawn, then the descent each one flies; 10 player uses the first two
uint8 const NUM_NEXUS_LORD_DISKS = 4;
uint8 const NUM_NEXUS_LORD_DISK_PATH_POINTS = 4;
const Position NexusLordDiskPos[NUM_NEXUS_LORD_DISKS] =
{
    {754.46173f, 1283.8591f, 285.05225f, 2.8623400f},
    {753.9635f, 1319.0034f, 285.05225f, 1.7104226f},
    {736.4914f, 1301.6832f, 285.05225f, 4.8345618f},
    {771.7864f, 1301.8525f, 285.05225f, 5.3581610f},
};
const Position NexusLordDiskPath[NUM_NEXUS_LORD_DISKS][NUM_NEXUS_LORD_DISK_PATH_POINTS] =
{
    {{766.2931f, 1312.9039f, 277.05505f}, {754.3397f, 1319.759f, 274.0536f}, {742.1018f, 1312.7145f, 270.1367f},
     {735.6851f, 1301.4225f, 266.72083f}},
    {{742.2078f, 1290.5182f, 276.2484f}, {754.5398f, 1284.3f, 273.5815f}, {766.5588f, 1290.3447f, 269.66553f},
     {773.4768f, 1301.4741f, 266.58203f}},
    {{766.1189f, 1290.1967f, 276.94363f}, {771.95074f, 1301.6019f, 273.97122f}, {766.1253f, 1313.4506f, 270.499f},
     {754.5378f, 1319.399f, 266.66528f}},
    {{742.62573f, 1313.4703f, 275.9713f}, {736.8845f, 1301.9208f, 274.02637f}, {742.6632f, 1289.9498f, 269.8603f},
     {754.36816f, 1283.9424f, 266.60983f}},
};
const Position VortexPos = {754.393f, 1301.27f, 292.91f, 0.0f};
const Position VortexLandPos = {754.362f, 1301.61f, 266.17f, 0.0f};

float const IntroCenterAirZ = 288.17f;

const Position Phase2NorthPos = {837.22f, 1301.676f, 296.10f, M_PI};
const Position Phase3TransitionPos = {754.544f, 1301.71f, 320.0f, 0.0f};
float const Phase3DescentOffset = 3.49f; // from Phase3TransitionPos, in a random direction
float const Phase3FightZ = 220.06091f;

const Position AlexstraszaGiftPos = {773.98f, 1285.97f, 266.254f, 0.0f};
const Position HeartOfMagicPos = {773.98f, 1275.97f, 266.254f, 0.0f};

float const IntroPortalDistance = 30.0f; // Malygos stops this far from the portal he flies to

template <class AI, class T>
inline AI* GetEyeOfEternityAI(T* obj)
{
    return GetInstanceAI<AI>(obj, EyeOfEternityScriptName);
}
#define RegisterEoECreatureAI(ai_name) RegisterCreatureAIWithFactory(ai_name, GetEyeOfEternityAI)

#endif
