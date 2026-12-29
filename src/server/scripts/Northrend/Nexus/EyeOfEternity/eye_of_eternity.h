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
    NPC_ALEXSTRASZA_GIFT        = 32448,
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
    NPC_ALEXSTRASZA_INVISIBLE   = 31253, // destroys the platform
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
    DATA_HIDE_IRIS,
    DATA_VORTEX_TRIGGER,
    DATA_ALEXSTRASZA_INVISIBLE,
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
    SPELL_ALIGN_DISK_AGGRO              = 61210,
    SPELL_DUMMY_NUKE                    = 61215,
    SPELL_ARCANE_SHOCK                  = 57058,
    SPELL_HASTE                         = 57060,
    SPELL_HASTE_DISK                    = 63150,

    SPELL_ALEXSTRASZA_GIFT              = 61028,
    SPELL_ALEXSTRASZA_GIFT_VISUAL       = 61023,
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
    ACTION_CHECK_ADDS_DEAD      = 3,
};

enum AlexstraszaEvents
{
    EVENT_ALEXSTRASZA_GIFT      = 1,
    EVENT_ALEXSTRASZA_SAY_ONE   = 2,
    EVENT_ALEXSTRASZA_SAY_TWO   = 3,
    EVENT_ALEXSTRASZA_SAY_THREE = 4,
    EVENT_ALEXSTRASZA_SAY_FOUR  = 5,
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
// Scion disks: spawn, the loop each one flies for good, and the speed that gives its sniffed lap time;
// 10 player uses the first four
uint8 const NUM_SCION_DISKS = 8;
uint8 const NUM_SCION_DISK_PATH_POINTS = 18;
const Position ScionDiskPos[NUM_SCION_DISKS] =
{
    {782.59595f, 1301.6256f, 285.05225f, 5.3756140f},
    {754.3865f, 1273.4402f, 285.05225f, 1.0471976f},
    {726.158f, 1301.7599f, 285.05225f, 1.0821041f},
    {754.2831f, 1329.6288f, 285.05225f, 1.0646509f},
    {773.3994f, 1281.1077f, 285.05225f, 4.8345618f},
    {734.7434f, 1281.2142f, 285.05225f, 3.3161256f},
    {735.69073f, 1322.2805f, 285.05225f, 6.0039325f},
    {773.5685f, 1322.6862f, 285.05225f, 1.8849555f},
};
const Position ScionDiskPath[NUM_SCION_DISKS][NUM_SCION_DISK_PATH_POINTS] =
{
    {{782.9821f, 1296.652f, 282.11142f}, {779.5459f, 1287.2278f, 282.13934f}, {773.0028f, 1279.52f, 282.41644f},
     {764.3626f, 1274.4756f, 282.47314f}, {754.39606f, 1272.6392f, 282.41708f}, {744.4422f, 1274.4116f, 282.22205f},
     {735.57495f, 1279.7422f, 281.96744f}, {729.2788f, 1287.1873f, 281.99432f}, {726.1191f, 1296.6881f, 282.29974f},
     {725.9396f, 1306.5315f, 282.24484f}, {729.3045f, 1316.1224f, 281.91077f}, {735.8322f, 1323.6328f, 282.18872f},
     {744.4616f, 1328.9985f, 281.99484f}, {754.4739f, 1330.6656f, 282.049f}, {764.07404f, 1329.0533f, 281.99493f},
     {772.84094f, 1323.951f, 282.07697f}, {779.5085f, 1316.4122f, 281.91446f}, {782.8365f, 1306.7776f, 282.3035f}},
    {{744.51746f, 1274.396f, 282.34024f}, {735.6585f, 1279.234f, 282.34024f}, {729.2731f, 1287.2798f, 282.34024f},
     {725.7685f, 1296.7487f, 282.34024f}, {725.88556f, 1306.7043f, 282.34024f}, {729.454f, 1316.2848f, 282.34024f},
     {735.731f, 1324.0128f, 282.34024f}, {744.2352f, 1328.9893f, 282.34024f}, {754.02094f, 1330.9102f, 282.34024f},
     {764.0575f, 1328.8776f, 282.34024f}, {772.9502f, 1323.966f, 282.34024f}, {779.76685f, 1315.9598f, 282.34024f},
     {782.9402f, 1306.8932f, 282.34024f}, {783.31213f, 1296.474f, 282.34024f}, {779.5081f, 1287.097f, 282.34024f},
     {773.2267f, 1279.4366f, 282.34024f}, {764.0676f, 1274.2633f, 282.34024f}, {753.9601f, 1272.7191f, 282.34024f}},
    {{725.8506f, 1306.7493f, 282.26978f}, {729.2054f, 1315.9299f, 282.26978f}, {735.7237f, 1323.5831f, 282.26978f},
     {744.6097f, 1328.6045f, 282.26978f}, {754.6004f, 1330.7244f, 282.26978f}, {764.3036f, 1328.9297f, 282.26978f},
     {773.5428f, 1323.0399f, 282.26978f}, {779.74554f, 1315.9299f, 282.26978f}, {782.9742f, 1306.5879f, 282.26978f},
     {782.75024f, 1296.6173f, 282.26978f}, {779.7137f, 1287.2587f, 282.26978f}, {772.99835f, 1279.275f, 282.26978f},
     {764.6963f, 1274.5435f, 282.26978f}, {754.8931f, 1272.567f, 282.26978f}, {743.935f, 1274.9772f, 282.26978f},
     {735.98517f, 1279.8485f, 282.26978f}, {729.59845f, 1286.722f, 282.26978f}, {726.0024f, 1296.2842f, 282.26978f}},
    {{764.3126f, 1328.8698f, 282.30914f}, {773.12506f, 1323.7291f, 282.30914f}, {779.2608f, 1316.0074f, 282.30914f},
     {782.80786f, 1306.6295f, 282.30914f}, {782.7715f, 1296.5756f, 282.30914f}, {779.6597f, 1287.4827f, 282.30914f},
     {773.1716f, 1279.3053f, 282.30914f}, {764.22266f, 1274.6864f, 282.30914f}, {754.52747f, 1273.1207f, 282.30914f},
     {744.8725f, 1274.7417f, 282.30914f}, {734.85504f, 1280.4939f, 282.30914f}, {729.485f, 1287.3098f, 282.30914f},
     {725.8143f, 1296.6387f, 282.30914f}, {726.1688f, 1305.9836f, 282.30914f}, {729.2517f, 1316.0327f, 282.30914f},
     {736.06116f, 1323.7906f, 282.30914f}, {744.2956f, 1328.943f, 282.30914f}, {754.4937f, 1330.8281f, 282.30914f}},
    {{764.3936f, 1274.3713f, 282.601f}, {754.45233f, 1272.8242f, 282.601f}, {744.4388f, 1274.4336f, 282.601f},
     {735.7916f, 1279.5564f, 282.601f}, {729.2504f, 1287.1962f, 282.601f}, {725.66974f, 1296.5408f, 282.601f},
     {725.9059f, 1306.6686f, 282.601f}, {729.2311f, 1316.0521f, 282.601f}, {734.03345f, 1321.8854f, 282.601f},
     {744.1627f, 1328.8209f, 282.601f}, {753.9947f, 1330.3866f, 282.601f}, {764.61066f, 1329.0602f, 282.601f},
     {772.76086f, 1323.9547f, 282.601f}, {778.56366f, 1316.7914f, 282.601f}, {783.3004f, 1306.734f, 282.601f},
     {782.5994f, 1296.8469f, 282.601f}, {779.9008f, 1287.1084f, 282.601f}, {772.8597f, 1279.6655f, 282.601f}},
    {{729.2364f, 1287.3279f, 282.41733f}, {725.89923f, 1296.2389f, 282.41733f}, {726.0731f, 1306.1936f, 282.41733f},
     {729.66376f, 1316.2904f, 282.41733f}, {736.0639f, 1323.9148f, 282.41733f}, {744.982f, 1328.7955f, 282.41733f},
     {754.4126f, 1330.6753f, 282.41733f}, {764.5195f, 1328.5563f, 282.41733f}, {774.2851f, 1322.0721f, 282.41733f},
     {779.6145f, 1315.745f, 282.41733f}, {782.55176f, 1306.986f, 282.41733f}, {782.8059f, 1297.2262f, 282.41733f},
     {779.68695f, 1286.9576f, 282.41733f}, {773.10376f, 1279.4797f, 282.41733f}, {764.4627f, 1274.4497f, 282.41733f},
     {754.6035f, 1272.8549f, 282.41733f}, {744.6771f, 1274.1813f, 282.41733f}, {734.5222f, 1280.9757f, 282.41733f}},
    {{744.4915f, 1328.901f, 282.21115f}, {754.2136f, 1330.4143f, 282.21115f}, {764.2211f, 1328.7722f, 282.21115f},
     {773.0444f, 1323.9186f, 282.21115f}, {779.4107f, 1316.4185f, 282.21115f}, {782.9612f, 1306.3785f, 282.21115f},
     {782.9093f, 1296.9557f, 282.21115f}, {779.47235f, 1287.3069f, 282.21115f}, {772.97473f, 1279.3998f, 282.21115f},
     {764.46387f, 1274.3766f, 282.21115f}, {754.60254f, 1273.0587f, 282.21115f}, {744.6695f, 1274.4911f, 282.21115f},
     {735.789f, 1279.4796f, 282.21115f}, {729.2715f, 1287.1688f, 282.21115f}, {725.71f, 1296.8854f, 282.21115f},
     {725.9768f, 1306.8188f, 282.21115f}, {729.4083f, 1315.6909f, 282.21115f}, {735.8284f, 1323.9811f, 282.21115f}},
    {{779.376f, 1316.1656f, 282.16525f}, {782.96704f, 1306.6936f, 282.16525f}, {782.84125f, 1296.7565f, 282.16525f},
     {779.3328f, 1287.363f, 282.16525f}, {773.17676f, 1280.0271f, 282.16525f}, {764.42474f, 1274.5358f, 282.16525f},
     {754.0444f, 1272.8027f, 282.16525f}, {744.7313f, 1274.9723f, 282.16525f}, {735.61957f, 1279.9343f, 282.16525f},
     {729.4174f, 1287.1892f, 282.16525f}, {726.12665f, 1296.4174f, 282.16525f}, {726.54254f, 1306.1075f, 282.16525f},
     {729.1472f, 1315.7233f, 282.16525f}, {734.9461f, 1323.0016f, 282.16525f}, {744.5223f, 1328.788f, 282.16525f},
     {754.442f, 1330.6407f, 282.16525f}, {764.1949f, 1328.9452f, 282.16525f}, {772.5555f, 1323.7712f, 282.16525f}},
};
float const ScionDiskSpeed[NUM_SCION_DISKS] = {2.574f, 2.503f, 2.580f, 2.506f, 2.491f, 2.507f, 2.493f, 2.527f};
const Position VortexPos = {754.0f, 1302.0f, 286.0f, 0.0f};
const Position VortexLandPos = {754.0f, 1302.0f, 266.20786f, 0.0f};
float const TakeoffLandSpeed = 10.0f; // yd/s, both ways in phase 1

// At the pull he flies toward this point, and lands from where he is 30 yd from it
const Position IntroApproachPos = {754.395f, 1301.27f, 290.0f, 0.0f};
float const IntroApproachDistance = 30.0f;

const Position Phase2SidePos = {828.996f, 1298.84f, 300.0f, 0.0f};
float const Phase2SurgeZ = 316.95f;
// The loop he flies in phase 2, clockwise and the same in every capture
uint8 const NUM_PHASE_2_CIRCLE_POINTS = 16;
float const Phase2CircleSpeed = 20.0f;
const Position Phase2CirclePath[NUM_PHASE_2_CIRCLE_POINTS] =
{
    {839.923f, 1245.245f, 283.276f}, {827.346f, 1221.818f, 283.276f}, {803.273f, 1203.851f, 283.276f},
    {772.937f, 1197.981f, 283.276f}, {732.114f, 1200.647f, 283.276f}, {693.876f, 1217.995f, 283.276f},
    {664.504f, 1256.539f, 283.276f}, {650.150f, 1303.485f, 283.276f}, {662.911f, 1350.291f, 283.276f},
    {677.639f, 1377.607f, 283.276f}, {704.820f, 1401.162f, 283.276f}, {755.264f, 1417.100f, 283.276f},
    {812.730f, 1391.672f, 283.276f}, {848.291f, 1358.610f, 283.276f}, {853.923f, 1307.911f, 283.276f},
    {847.144f, 1265.538f, 283.276f},
};
const Position Phase3TransitionPos = {754.544f, 1301.71f, 320.0f, 0.0f};
float const Phase3DescentOffset = 3.49f; // from Phase3TransitionPos, in a random direction
float const Phase3FightZ = 220.06091f;

// After the kill the exit portal stands where the drakes fight, below the platform
const Position LowerExitPortalPos = {724.66498f, 1332.97f, 220.0f, 5.131269f};

const Position AlexstraszaSpawnPos = {854.548f, 1225.3f, 300.08334f, 2.4783676f};
const Position AlexstraszaGiftCastPos = {788.073f, 1276.091f, 246.906f, 0.0f};
const Position AlexstraszaGiftPos = {754.544f, 1301.71f, 220.0f, 0.0f};
const Position HeartOfMagicPos = {755.351f, 1298.31f, 223.909f, 0.0f};

float const IntroPortalDistance = 30.0f; // Malygos stops this far from the portal he flies to

template <class AI, class T>
inline AI* GetEyeOfEternityAI(T* obj)
{
    return GetInstanceAI<AI>(obj, EyeOfEternityScriptName);
}
#define RegisterEoECreatureAI(ai_name) RegisterCreatureAIWithFactory(ai_name, GetEyeOfEternityAI)

#endif
