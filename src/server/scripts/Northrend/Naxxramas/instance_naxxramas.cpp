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
#include "InstanceMapScript.h"
#include "InstanceScript.h"
#include "ObjectAccessor.h"
#include "PassiveAI.h"
#include "Player.h"
#include "SpellMgr.h"
#include "naxxramas.h"
#include <algorithm>
#include <array>
#include <set>

BossBoundaryData const boundaries =
{
    /* Arachnid Quarter */
    { BOSS_ANUB,      new CircleBoundary(Position(3273.376709f, -3475.876709f), Position(3195.668213f, -3475.930176f)) },
    { BOSS_FAERLINA,  new RectangleBoundary(3315.0f, 3402.0f, -3727.0f, -3590.0f) },
    { BOSS_FAERLINA,  new CircleBoundary(Position(3372.68f, -3648.2f), Position(3316.0f, -3704.26f)) },
    { BOSS_MAEXXNA,   new CircleBoundary(Position(3502.2587f, -3892.1697f), Position(3418.7422f, -3840.271f)) },

    /* Plague Quarter */
    { BOSS_NOTH,      new RectangleBoundary(2618.0f, 2754.0f, -3557.43f, -3450.0f) },
    { BOSS_HEIGAN,    new CircleBoundary(Position(2772.57f, -3685.28f), 56.0f) },
    { BOSS_HEIGAN,    new RectangleBoundary(2723.0f, 2826.0f, -3736.0f, -3641.0f) },
    { BOSS_LOATHEB,   new CircleBoundary(Position(2909.0f, -3997.41f), 57.0f) },

    /* Military Quarter */
    { BOSS_RAZUVIOUS, new ZRangeBoundary(260.0f, 287.0f) }, // will not chase onto the upper floor
    { BOSS_GOTHIK,    new RectangleBoundary(2627.0f, 2764.0f, -3440.0f, -3275.0f) },
    { BOSS_HORSEMAN,  new ParallelogramBoundary(Position(2646.0f, -2959.0f), Position(2529.0f, -3075.0f), Position(2506.0f, -2854.0f)) },

    /* Construct Quarter */
    { BOSS_PATCHWERK, new CircleBoundary(Position(3204.0f, -3241.4f), 240.0f) },
    { BOSS_PATCHWERK, new CircleBoundary(Position(3130.8576f, -3210.36f), Position(3085.37f, -3219.85f), true) }, // entrance slime circle blocker
    { BOSS_GROBBULUS, new CircleBoundary(Position(3204.0f, -3241.4f), 240.0f) },
    { BOSS_GROBBULUS, new RectangleBoundary(3295.0f, 3340.0f, -3254.2f, -3230.18f, true) }, // entrance door blocker
    { BOSS_GLUTH,     new CircleBoundary(Position(3293.0f, -3142.0f), 80.0f) },
    { BOSS_GLUTH,     new ParallelogramBoundary(Position(3401.0f, -3149.0f), Position(3261.0f, -3028.0f), Position(3320.0f, -3267.0f)) },
    { BOSS_GLUTH,     new ZRangeBoundary(285.0f, 310.0f) },
    { BOSS_THADDIUS,  new ParallelogramBoundary(Position(3478.3f, -3070.0f), Position(3370.0f, -2961.5f), Position(3580.0f, -2961.5f)) },

    /* Frostwyrm Lair */
    { BOSS_SAPPHIRON, new CircleBoundary(Position(3517.627f, -5255.5f), 110.0f) },
    { BOSS_KELTHUZAD, new CircleBoundary(Position(3716.0f, -5107.0f), 85.0f) }
};

struct LivingPoisonData
{
    Position Start {};
    Position End {};
    uint32 DespawnTime {};
};

static LivingPoisonData const LivingPoisonDataList[]
{
    { Position { 3128.59f, -3118.81f, 293.346f, 4.76754f }, Position { 3130.322f, -3156.51f,  293.324f }, 15200 },
    { Position { 3154.25f, -3125.7f,  293.43f,  4.47694f }, Position { 3144.779f, -3158.416f, 293.324f }, 14800 },
    { Position { 3175.42f, -3134.86f, 293.34f,  4.284f   }, Position { 3158.778f, -3164.201f, 293.312f }, 14800 }
};

static float const LivingPoisonExplodeRadius = 1.5f;

// Only Bile Retchers and Sludge Belchers beyond this Y stand inside Patchwerk's room, not in the corridor before it
static float const PatchwerkRoomMinY = -3258.0f;

struct HeiganFissureRange
{
    uint32 FirstEntry;
    uint32 LastEntry;
    uint8 Section;
};

static HeiganFissureRange const HeiganFissures[]
{
    { 181510, 181511, 3 },
    { 181512, 181516, 2 },
    { 181517, 181524, 3 },
    { 181525, 181525, 2 },
    { 181526, 181526, 3 },
    { 181527, 181531, 2 },
    { 181532, 181536, 1 },
    { 181537, 181539, 0 },
    { 181540, 181544, 1 },
    { 181545, 181552, 0 }
};

// Border between two floor sections, a straight line that starts next to Heigan's platform.
// At any X it lies at StartY + Slope * (HeiganBorderStartX - X)
struct HeiganSectionBorder
{
    float StartY;
    float Slope;
};

static float const HeiganBorderStartX = 2796.0f;

static HeiganSectionBorder const HeiganSectionBorders[HeiganEruptSectionCount - 1]
{
    { -3713.0f, 0.27f },
    { -3708.0f, 0.82f },
    { -3698.0f, 1.73f }
};

static Position const HeiganRoomCenter = { 2772.57f, -3685.28f, 273.6f };
static float const HeiganRoomRadius = 60.0f;
// The entry door stands diagonally: X - Y is higher on its outer side
static float const HeiganEntryDoorDiagonal = 6508.5f;
static float const HeiganExitDoorY = -3737.3f;

// Players on the platform or its ramp are safe
static Position const HeiganPlatformCenter = { 2794.61f, -3707.68f, 276.55f };
static float const HeiganPlatformRadius = 20.0f;
static float const HeiganPlatformMinFloorZ = 274.0f;

static constexpr std::array<uint32, HorsemanCount> HorsemanDataGroup
{
    DATA_BARON_RIVENDARE_BOSS,
    DATA_SIR_ZELIEK_BOSS,
    DATA_LADY_BLAUMEUX_BOSS,
    DATA_THANE_KORTHAZZ_BOSS
};

static WorldLocation const SapphironTeleportPos
{
    MAP_NAXXRAMAS, 3498.300049f, -5349.490234f, 144.968002f, 1.3698910f
};

static DoorData const doorData[]
{
    { GO_PATCHWERK_GATE,         BOSS_PATCHWERK,  DOOR_TYPE_PASSAGE },
    { GO_PATCHWERK_GATE,         BOSS_GROBBULUS,  DOOR_TYPE_ROOM    },
    { GO_GLUTH_GATE,             BOSS_GLUTH,      DOOR_TYPE_PASSAGE },
    { GO_THADDIUS_GATE,          BOSS_GLUTH,      DOOR_TYPE_PASSAGE },
    { GO_NOTH_ENTRY_GATE,        BOSS_NOTH,       DOOR_TYPE_ROOM    },
    { GO_NOTH_EXIT_GATE,         BOSS_NOTH,       DOOR_TYPE_PASSAGE },
    { GO_HEIGAN_ENTRY_GATE,      BOSS_NOTH,       DOOR_TYPE_PASSAGE },
    { GO_HEIGAN_ENTRY_GATE,      BOSS_HEIGAN,     DOOR_TYPE_ROOM    },
    { GO_HEIGAN_EXIT_GATE,       BOSS_HEIGAN,     DOOR_TYPE_PASSAGE },
    { GO_LOATHEB_GATE,           BOSS_HEIGAN,     DOOR_TYPE_PASSAGE },
    { GO_LOATHEB_GATE,           BOSS_LOATHEB,    DOOR_TYPE_ROOM    },
    { GO_PLAGUE_EYE_PORTAL,      BOSS_LOATHEB,    DOOR_TYPE_PASSAGE },
    { GO_PLAG_EYE_RAMP_BOSS,     BOSS_LOATHEB,    DOOR_TYPE_PASSAGE },
    { GO_ANUB_GATE,              BOSS_ANUB,       DOOR_TYPE_ROOM    },
    { GO_ANUB_NEXT_GATE,         BOSS_ANUB,       DOOR_TYPE_PASSAGE },
    { GO_FAERLINA_WEB,           BOSS_FAERLINA,   DOOR_TYPE_ROOM    },
    { GO_FAERLINA_GATE,          BOSS_FAERLINA,   DOOR_TYPE_PASSAGE },
    { GO_MAEXXNA_GATE,           BOSS_FAERLINA,   DOOR_TYPE_PASSAGE },
    { GO_MAEXXNA_GATE,           BOSS_MAEXXNA,    DOOR_TYPE_ROOM    },
    { GO_SPIDER_EYE_PORTAL,      BOSS_MAEXXNA,    DOOR_TYPE_PASSAGE },
    { GO_ARAC_EYE_RAMP_BOSS,     BOSS_MAEXXNA,    DOOR_TYPE_PASSAGE },
    { GO_THADDIUS_GATE,          BOSS_THADDIUS,   DOOR_TYPE_ROOM    },
    { GO_ABOM_EYE_PORTAL,        BOSS_THADDIUS,   DOOR_TYPE_PASSAGE },
    { GO_CONS_EYE_RAMP_BOSS,     BOSS_THADDIUS,   DOOR_TYPE_PASSAGE },
    { GO_GOTHIK_ENTER_GATE,      BOSS_GOTHIK,     DOOR_TYPE_ROOM    },
    { GO_GOTHIK_INNER_GATE,      BOSS_GOTHIK,     DOOR_TYPE_ROOM    },
    { GO_GOTHIK_EXIT_GATE,       BOSS_GOTHIK,     DOOR_TYPE_PASSAGE },
    { GO_HORSEMEN_GATE,          BOSS_GOTHIK,     DOOR_TYPE_PASSAGE },
    { GO_HORSEMEN_GATE,          BOSS_HORSEMAN,   DOOR_TYPE_ROOM    },
    { GO_DEATHKNIGHT_EYE_PORTAL, BOSS_HORSEMAN,   DOOR_TYPE_PASSAGE },
    { GO_MILI_EYE_RAMP_BOSS,     BOSS_HORSEMAN,   DOOR_TYPE_PASSAGE },
    { GO_KELTHUZAD_GATE,         BOSS_KELTHUZAD,  DOOR_TYPE_ROOM    },
    { 0,                         0,               DOOR_TYPE_ROOM    }
};

static ObjectData const creatureData[]
{
    { NPC_PATCHWERK,       DATA_PATCHWERK_BOSS       },
    { NPC_STALAGG,         DATA_STALAGG_BOSS         },
    { NPC_FEUGEN,          DATA_FEUGEN_BOSS          },
    { NPC_THADDIUS,        DATA_THADDIUS_BOSS        },
    { NPC_RAZUVIOUS,       DATA_RAZUVIOUS_BOSS       },
    { NPC_GOTHIK,          DATA_GOTHIK_BOSS          },
    { NPC_HEIGAN,          DATA_HEIGAN_BOSS          },
    { NPC_BARON_RIVENDARE, DATA_BARON_RIVENDARE_BOSS },
    { NPC_SIR_ZELIEK,      DATA_SIR_ZELIEK_BOSS      },
    { NPC_LADY_BLAUMEUX,   DATA_LADY_BLAUMEUX_BOSS   },
    { NPC_THANE_KORTHAZZ,  DATA_THANE_KORTHAZZ_BOSS  },
    { NPC_SAPPHIRON,       DATA_SAPPHIRON_BOSS       },
    { NPC_KELTHUZAD,       DATA_KELTHUZAD_BOSS       },
    { NPC_LICH_KING,       DATA_LICH_KING_BOSS       },
    { NPC_ANUBREKHAN,      DATA_ANUBREKHAN_BOSS      },
    { NPC_FAERLINA,        DATA_FAERLINA_BOSS        },
    { 0,                   0                         }
};

static ObjectData const gameObjectData[]
{
    { GO_GOTHIK_INNER_GATE,  DATA_GOTHIK_INNER_GATE  },
    { GO_LOATHEB_PORTAL,     DATA_LOATHEB_PORTAL     },
    { GO_MAEXXNA_PORTAL,     DATA_MAEXXNA_PORTAL     },
    { GO_THADDIUS_PORTAL,    DATA_THADDIUS_PORTAL    },
    { GO_HORSEMAN_PORTAL,    DATA_HORSEMAN_PORTAL    },
    { GO_SAPPHIRON_GATE,     DATA_SAPPHIRON_GATE     },
    { GO_KELTHUZAD_FLOOR,    DATA_KELTHUZAD_FLOOR    },
    { GO_KELTHUZAD_GATE,     DATA_KELTHUZAD_GATE     },
    { GO_KELTHUZAD_PORTAL_1, DATA_KELTHUZAD_PORTAL_1 },
    { GO_KELTHUZAD_PORTAL_2, DATA_KELTHUZAD_PORTAL_2 },
    { GO_KELTHUZAD_PORTAL_3, DATA_KELTHUZAD_PORTAL_3 },
    { GO_KELTHUZAD_PORTAL_4, DATA_KELTHUZAD_PORTAL_4 },
    { 0,                     0                       }
};

class instance_naxxramas : public InstanceScript
{
public:
    instance_naxxramas(Map* map) : InstanceScript(map)
    {
        SetHeaders(DataHeader);
        SetBossNumber(MAX_ENCOUNTERS);
        SetPersistentDataCount(PERSISTENT_DATA_COUNT);
        LoadDoorData(doorData);
        LoadObjectData(creatureData, gameObjectData);
        LoadBossBoundaries(boundaries);

        // Controls
        _currentWingTaunt = SAY_FIRST_WING_TAUNT;
        _horsemanLoaded = 0;
        _thaddiusScreamsScheduled = false;

        // Achievements
        _abominationsKilled = 0;
        _faerlinaAchievement = true;
        _thaddiusAchievement = true;
        _loathebAchievement = true;
        _heiganAchievement = true;
        _sapphironAchievement = true;
        _horsemanAchievement = true;
    }

    void CreatureTalk(uint32 dataCreature, uint8 dialog)
    {
        if (Creature* creature = GetCreature(dataCreature))
            creature->AI()->Talk(dialog);
    }

    void SetGoState(uint32 dataGameObject, GOState state)
    {
        if (GameObject* go = GetGameObject(dataGameObject))
            go->SetGoState(state);
    }

    void ActivateWingPortal(GameObject* go, EncounterState state)
    {
        if (!go || state != DONE)
            return;

        go->SetGoState(GO_STATE_ACTIVE);
        go->RemoveGameObjectFlag(GO_FLAG_NOT_SELECTABLE);
    }

    void ActivateWingPortal(uint32 wingPortal)
    {
        ActivateWingPortal(GetGameObject(wingPortal), DONE);
        _events.RescheduleEvent(EVENT_KELTHUZAD_WING_TAUNT, 6s);
    }

    std::set<GameObject*>* GetHeiganFissures(uint32 entry)
    {
        for (HeiganFissureRange const& range : HeiganFissures)
            if (entry >= range.FirstEntry && entry <= range.LastEntry)
                return &_heiganEruption[range.Section];

        return nullptr;
    }

    static bool IsOnHeiganFloor(Player const* player)
    {
        if (player->GetExactDist(HeiganRoomCenter) > HeiganRoomRadius)
            return false;

        if (player->GetPositionX() - player->GetPositionY() > HeiganEntryDoorDiagonal ||
            player->GetPositionY() < HeiganExitDoorY)
            return false;

        // The height of the floor, so that a jump doesn't help
        return player->GetExactDist2d(HeiganPlatformCenter) > HeiganPlatformRadius ||
            player->GetFloorZ() < HeiganPlatformMinFloorZ;
    }

    static uint8 GetHeiganSection(Position const* position)
    {
        uint8 section = 0;
        for (HeiganSectionBorder const& border : HeiganSectionBorders)
        {
            if (position->GetPositionY() < border.StartY + border.Slope * (HeiganBorderStartX - position->GetPositionX()))
                break;

            ++section;
        }

        return section;
    }

    // The fissures only play the animation: Heigan casts Eruption on every player whose section erupts
    void HeiganEruptSections(uint32 safeSection)
    {
        for (uint8 i = 0; i < HeiganEruptSectionCount; ++i)
            if (i != safeSection)
                for (GameObject* fissure : _heiganEruption[i])
                    fissure->SendCustomAnim(fissure->GetGoAnimProgress());

        Creature* heigan = GetCreature(DATA_HEIGAN_BOSS);
        if (!heigan)
            return;

        SpellInfo const* eruption = sSpellMgr->GetSpellInfo(SPELL_ERUPTION);
        instance->DoForAllPlayers([&](Player* player)
        {
            if (heigan->IsValidAttackTarget(player, eruption) && IsOnHeiganFloor(player) &&
                GetHeiganSection(player) != safeSection)
                heigan->CastSpell(player, SPELL_ERUPTION, true);
        });
    }

    void OnPlayerEnter(Player* player) override
    {
        InstanceScript::OnPlayerEnter(player);

        if (!_thaddiusScreamsScheduled)
        {
            _thaddiusScreamsScheduled = true;
            _events.ScheduleEvent(EVENT_THADDIUS_SCREAMS, 2min, 2min + 30s);
        }
    }

    void OnCreatureCreate(Creature* creature) override
    {
        switch (creature->GetEntry())
        {
            case NPC_LIVING_MONSTROSITY:
            case NPC_MAD_SCIENTIST:
            case NPC_PATCHWORK_GOLEM:
            case NPC_SURGICAL_ASSIST:
                _patchwerkRoomTrash.push_back(creature->GetGUID());
                return;
            case NPC_BILE_RETCHER:
            case NPC_SLUDGE_BELCHER:
                if (creature->GetPositionY() > PatchwerkRoomMinY)
                    _patchwerkRoomTrash.push_back(creature->GetGUID());

                return;
            case NPC_BARON_RIVENDARE:
            case NPC_SIR_ZELIEK:
            case NPC_LADY_BLAUMEUX:
            case NPC_THANE_KORTHAZZ:
                if (++_horsemanLoaded == HorsemanCount)
                    SetBossState(BOSS_HORSEMAN, GetBossState(BOSS_HORSEMAN));

                break;
            case NPC_EYE_STALK:
                if (_eyeStalksSeen.insert(creature->GetSpawnId()).second)
                    creature->AI()->DoAction(ACTION_EYE_STALK_FIRST_CYCLE);

                break;
            default:
                break;
        }

        InstanceScript::OnCreatureCreate(creature);
    }

    void OnGameObjectCreate(GameObject* go) override
    {
        if (std::set<GameObject*>* fissures = GetHeiganFissures(go->GetEntry()))
            fissures->insert(go);

        switch (go->GetEntry())
        {
            case GO_SAPPHIRON_GATE:
                if (GetBossState(BOSS_SAPPHIRON) == DONE)
                    go->SetGoState(GO_STATE_ACTIVE);

                break;
            case GO_LOATHEB_PORTAL:
                ActivateWingPortal(go, GetBossState(BOSS_LOATHEB));
                break;
            case GO_THADDIUS_PORTAL:
                ActivateWingPortal(go, GetBossState(BOSS_THADDIUS));
                break;
            case GO_MAEXXNA_PORTAL:
                ActivateWingPortal(go, GetBossState(BOSS_MAEXXNA));
                break;
            case GO_HORSEMAN_PORTAL:
                ActivateWingPortal(go, GetBossState(BOSS_HORSEMAN));
                break;
            default:
                break;
        }

        InstanceScript::OnGameObjectCreate(go);
    }

    void OnGameObjectRemove(GameObject* go) override
    {
        if (std::set<GameObject*>* fissures = GetHeiganFissures(go->GetEntry()))
            fissures->erase(go);

        switch (go->GetEntry())
        {
            case GO_SAPPHIRON_BIRTH:
                if (Creature* sapphiron = GetCreature(DATA_SAPPHIRON_BOSS))
                    sapphiron->AI()->DoAction(ACTION_SAPPHIRON_BIRTH);

                break;
            default:
                break;
        }

        InstanceScript::OnGameObjectRemove(go);
    }

    bool CheckAchievementCriteriaMeet(uint32 criteriaId, Player const* /*source*/, Unit const* /*target*/, uint32 /*miscvalue1*/) override
    {
        switch (criteriaId)
        {
            case ACHIEV_CRITERIA_AND_THEY_WOULD_ALL_GO_DOWN_TOGETHER_10_PLAYER:
            case ACHIEV_CRITERIA_AND_THEY_WOULD_ALL_GO_DOWN_TOGETHER_25_PLAYER:
                return _horsemanAchievement;
            case ACHIEV_CRITERIA_JUST_CANT_GET_ENOUGH_10_PLAYER:
            case ACHIEV_CRITERIA_JUST_CANT_GET_ENOUGH_25_PLAYER:
                return _abominationsKilled >= AbominationKillCountReq;
            case ACHIEV_CRITERIA_MOMMA_SAID_KNOCK_YOU_OUT_10_PLAYER:
            case ACHIEV_CRITERIA_MOMMA_SAID_KNOCK_YOU_OUT_25_PLAYER:
                return _faerlinaAchievement;
            case ACHIEV_CRITERIA_SHOCKING_10_PLAYER:
            case ACHIEV_CRITERIA_SHOCKING_25_PLAYER:
                return _thaddiusAchievement;
            case ACHIEV_CRITERIA_SPORE_LOSER_10_PLAYER:
            case ACHIEV_CRITERIA_SPORE_LOSER_25_PLAYER:
                return _loathebAchievement;
            case ACHIEV_CRITERIA_THE_SAFETY_DANCE_10_PLAYER:
            case ACHIEV_CRITERIA_THE_SAFETY_DANCE_25_PLAYER:
                return _heiganAchievement;
            case ACHIEV_CRITERIA_SUBTRACTION_10_PLAYER:
            case ACHIEV_CRITERIA_THE_DEDICATED_FEW_KELTHUZAD_10_PLAYER:
            case ACHIEV_CRITERIA_THE_DEDICATED_FEW_GOTHIK_10_PLAYER:
            case ACHIEV_CRITERIA_THE_DEDICATED_FEW_ANUB_10_PLAYER:
            case ACHIEV_CRITERIA_THE_DEDICATED_FEW_GROBBULUS_10_PLAYER:
            case ACHIEV_CRITERIA_THE_DEDICATED_FEW_HEIGAN_10_PLAYER:
            case ACHIEV_CRITERIA_THE_DEDICATED_FEW_FAERLINA_10_PLAYER:
            case ACHIEV_CRITERIA_THE_DEDICATED_FEW_MAEXXNA_10_PLAYER:
            case ACHIEV_CRITERIA_THE_DEDICATED_FEW_SAPPHIRON_10_PLAYER:
            case ACHIEV_CRITERIA_THE_DEDICATED_FEW_LOATHEB_10_PLAYER:
            case ACHIEV_CRITERIA_THE_DEDICATED_FEW_GLUTH_10_PLAYER:
            case ACHIEV_CRITERIA_THE_DEDICATED_FEW_THADDIUS_10_PLAYER:
            case ACHIEV_CRITERIA_THE_DEDICATED_FEW_PATCHWERK_10_PLAYER:
            case ACHIEV_CRITERIA_THE_DEDICATED_FEW_RAZUVIOUS_10_PLAYER:
            case ACHIEV_CRITERIA_THE_DEDICATED_FEW_NOTH_10_PLAYER:
                return instance->GetPlayersCountExceptGMs() < TheDedicatedFew10PlayerReq;
            case ACHIEV_CRITERIA_SUBTRACTION_25_PLAYER:
            case ACHIEV_CRITERIA_THE_DEDICATED_FEW_ANUB_25_PLAYER:
            case ACHIEV_CRITERIA_THE_DEDICATED_FEW_FAERLINA_25_PLAYER:
            case ACHIEV_CRITERIA_THE_DEDICATED_FEW_MAEXXNA_25_PLAYER:
            case ACHIEV_CRITERIA_THE_DEDICATED_FEW_PATCHWERK_25_PLAYER:
            case ACHIEV_CRITERIA_THE_DEDICATED_FEW_GROBBULUS_25_PLAYER:
            case ACHIEV_CRITERIA_THE_DEDICATED_FEW_GLUTH_25_PLAYER:
            case ACHIEV_CRITERIA_THE_DEDICATED_FEW_THADDIUS_25_PLAYER:
            case ACHIEV_CRITERIA_THE_DEDICATED_FEW_NOTH_25_PLAYER:
            case ACHIEV_CRITERIA_THE_DEDICATED_FEW_HEIGAN_25_PLAYER:
            case ACHIEV_CRITERIA_THE_DEDICATED_FEW_LOATHEB_25_PLAYER:
            case ACHIEV_CRITERIA_THE_DEDICATED_FEW_RAZUVIOUS_25_PLAYER:
            case ACHIEV_CRITERIA_THE_DEDICATED_FEW_GOTHIK_25_PLAYER:
            case ACHIEV_CRITERIA_THE_DEDICATED_FEW_SAPPHIRON_25_PLAYER:
            case ACHIEV_CRITERIA_THE_DEDICATED_FEW_KELTHUZAD_25_PLAYER:
                return instance->GetPlayersCountExceptGMs() < TheDedicatedFew25PlayerReq;
            case ACHIEV_CRITERIA_THE_HUNDRED_CLUB_10_PLAYER:
            case ACHIEV_CRITERIA_THE_HUNDRED_CLUB_25_PLAYER:
                return _sapphironAchievement;
            case ACHIEV_CRITERIA_THE_UNDYING_KELTHUZAD:
            case ACHIEV_CRITERIA_THE_IMMORTAL_KELTHUZAD:
            case ACHIEV_CRITERIA_THE_UNDYING_THE_FOUR_HORSEMEN:
            case ACHIEV_CRITERIA_THE_IMMORTAL_THE_FOUR_HORSEMEN:
            case ACHIEV_CRITERIA_THE_UNDYING_MAEXXNA:
            case ACHIEV_CRITERIA_THE_IMMORTAL_MAEXXNA:
            case ACHIEV_CRITERIA_THE_UNDYING_LOATHEB:
            case ACHIEV_CRITERIA_THE_IMMORTAL_LOATHEB:
            case ACHIEV_CRITERIA_THE_UNDYING_THADDIUS:
            case ACHIEV_CRITERIA_THE_IMMORTAL_THADDIUS:
            {
                uint32 currentBoss;
                switch (criteriaId)
                {
                    case ACHIEV_CRITERIA_THE_UNDYING_KELTHUZAD:
                    case ACHIEV_CRITERIA_THE_IMMORTAL_KELTHUZAD:
                        currentBoss = BOSS_KELTHUZAD;
                        break;
                    case ACHIEV_CRITERIA_THE_UNDYING_THE_FOUR_HORSEMEN:
                    case ACHIEV_CRITERIA_THE_IMMORTAL_THE_FOUR_HORSEMEN:
                        currentBoss = BOSS_HORSEMAN;
                        break;
                    case ACHIEV_CRITERIA_THE_UNDYING_MAEXXNA:
                    case ACHIEV_CRITERIA_THE_IMMORTAL_MAEXXNA:
                        currentBoss = BOSS_MAEXXNA;
                        break;
                    case ACHIEV_CRITERIA_THE_UNDYING_LOATHEB:
                    case ACHIEV_CRITERIA_THE_IMMORTAL_LOATHEB:
                        currentBoss = BOSS_LOATHEB;
                        break;
                    case ACHIEV_CRITERIA_THE_UNDYING_THADDIUS:
                    case ACHIEV_CRITERIA_THE_IMMORTAL_THADDIUS:
                        currentBoss = BOSS_THADDIUS;
                        break;
                    default:
                        return false;
                }

                for (uint32 i = 0; i < MAX_ENCOUNTERS; ++i)
                {
                    if (i != currentBoss && GetBossState(i) != DONE)
                        return false;
                }

                return !GetPersistentData(PERSISTENT_DATA_IMMORTAL_FAIL);
            }
            default:
                return false;
        }
    }

    void SetData(uint32 id, uint32 data) override
    {
        switch (id)
        {
            case DATA_ABOMINATION_KILLED:
                ++_abominationsKilled;
                return;
            case DATA_FRENZY_REMOVED:
                _faerlinaAchievement = false;
                return;
            case DATA_CHARGES_CROSSED:
                _thaddiusAchievement = false;
                return;
            case DATA_SPORE_KILLED:
                _loathebAchievement = false;
                return;
            case DATA_HUNDRED_CLUB:
                _sapphironAchievement = false;
                return;
            case DATA_DANCE_FAIL:
                _heiganAchievement = false;
                return;
            case DATA_HEIGAN_ERUPTION:
                HeiganEruptSections(data);
                return;
            default:
                return;
        }
    }

    bool SetBossState(uint32 bossId, EncounterState state) override
    {
        switch (bossId)
        {
            case BOSS_PATCHWERK:
            {
                if (state != IN_PROGRESS)
                    break;

                // pull all the trash if not killed
                if (Creature* patchwerk = GetCreature(DATA_PATCHWERK_BOSS))
                {
                    if (Unit* target = patchwerk->GetThreatMgr().GetCurrentVictim())
                    {
                        for (ObjectGuid const& guid : _patchwerkRoomTrash)
                        {
                            Creature* trash = ObjectAccessor::GetCreature(*patchwerk, guid);
                            if (trash && trash->IsAlive() && !trash->IsInCombat())
                                trash->AI()->AttackStart(target);
                        }
                    }
                }

                break;
            }
            case BOSS_HEIGAN:
            {
                if (state == NOT_STARTED)
                    _heiganAchievement = true;

                break;
            }
            case BOSS_LOATHEB:
            {
                switch (state)
                {
                    case NOT_STARTED:
                        _loathebAchievement = true;
                        break;
                    case DONE:
                        ActivateWingPortal(DATA_LOATHEB_PORTAL);
                        break;
                    default:
                        break;
                }

                break;
            }
            case BOSS_FAERLINA:
            {
                if (state == NOT_STARTED)
                    _faerlinaAchievement = true;

                break;
            }
            case BOSS_MAEXXNA:
            {
                if (state == DONE)
                    ActivateWingPortal(DATA_MAEXXNA_PORTAL);

                break;
            }
            case BOSS_THADDIUS:
            {
                switch (state)
                {
                    case NOT_STARTED:
                        _thaddiusAchievement = true;
                        break;
                    case DONE:
                        ActivateWingPortal(DATA_THADDIUS_PORTAL);
                        break;
                    default:
                        break;
                }

                break;
            }
            case BOSS_HORSEMAN:
            {
                uint32 horsemanKilled = std::count_if(HorsemanDataGroup.begin(), HorsemanDataGroup.end(), [this](uint32 data)
                {
                    Creature* horseman = GetCreature(data);
                    return horseman && !horseman->IsAlive();
                });

                switch (state)
                {
                    case NOT_STARTED:
                    {
                        _horsemanAchievement = true;
                        _events.CancelEvent(EVENT_AND_THEY_WOULD_ALL_GO_DOWN_TOGETHER);

                        if (!horsemanKilled)
                            break;

                        for (uint32 data : HorsemanDataGroup)
                        {
                            if (Creature* horseman = GetCreature(data))
                            {
                                horseman->SetPosition(horseman->GetHomePosition());
                                horseman->Respawn();
                            }
                        }

                        break;
                    }
                    case IN_PROGRESS:
                    {
                        for (uint32 data : HorsemanDataGroup)
                        {
                            if (Creature* horseman = GetCreature(data))
                                horseman->SetInCombatWithZone();
                        }

                        break;
                    }
                    case DONE:
                    {
                        if (!horsemanKilled) // if no horsemen are found, assume wing is cleared
                        {
                            ActivateWingPortal(DATA_HORSEMAN_PORTAL);
                            break;
                        }

                        _events.RescheduleEvent(EVENT_AND_THEY_WOULD_ALL_GO_DOWN_TOGETHER, 15s);

                        if (horsemanKilled != HorsemanCount)
                            return false;

                        if (Creature* baron = GetCreature(DATA_BARON_RIVENDARE_BOSS))
                            baron->CastSpell(baron, SPELL_THE_FOUR_HORSEMAN_CREDIT, true);

                        ActivateWingPortal(DATA_HORSEMAN_PORTAL);
                        break;
                    }
                    default:
                        break;
                }

                break;
            }
            case BOSS_SAPPHIRON:
            {
                switch (state)
                {
                    case NOT_STARTED:
                        _sapphironAchievement = true;
                        break;
                    case DONE:
                    {
                        if (GetPersistentData(PERSISTENT_DATA_KELTHUZAD_DIALOG))
                            break;

                        StorePersistentData(PERSISTENT_DATA_KELTHUZAD_DIALOG, 1);
                        SetGoState(DATA_KELTHUZAD_GATE, GO_STATE_READY);
                        _events.ScheduleEvent(EVENT_FROSTWYRM_WATERFALL_DOOR, 5s);
                        break;
                    }
                    default:
                        break;
                }

                break;
            }
            case BOSS_KELTHUZAD:
            {
                if (state == NOT_STARTED)
                    _abominationsKilled = 0;

                break;
            }
            default:
                break;
        }

        return InstanceScript::SetBossState(bossId, state);
    }

    void Update(uint32 diff) override
    {
        _events.Update(diff);

        switch (_events.ExecuteEvent())
        {
            case EVENT_THADDIUS_SCREAMS:
            {
                if (GetBossState(BOSS_THADDIUS) == DONE)
                    break;

                instance->PlayDirectSoundToMap(SOUND_SCREAM + urand(0, ThaddiusScreamSoundCount - 1));
                return _events.ScheduleEvent(EVENT_THADDIUS_SCREAMS, 5min, 10min);
            }
            case EVENT_AND_THEY_WOULD_ALL_GO_DOWN_TOGETHER:
                _horsemanAchievement = false;
                break;
            case EVENT_KELTHUZAD_WING_TAUNT:
                return CreatureTalk(DATA_KELTHUZAD_BOSS, _currentWingTaunt++);
            case EVENT_HORSEMEN_INTRO1:
                CreatureTalk(DATA_THANE_KORTHAZZ_BOSS, SAY_HORSEMEN_DIALOG1);
                return _events.ScheduleEvent(EVENT_HORSEMEN_INTRO2, 4500ms);
            case EVENT_HORSEMEN_INTRO2:
                CreatureTalk(DATA_SIR_ZELIEK_BOSS, SAY_HORSEMEN_DIALOG1);
                return _events.ScheduleEvent(EVENT_HORSEMEN_INTRO3, 6500ms);
            case EVENT_HORSEMEN_INTRO3:
                CreatureTalk(DATA_LADY_BLAUMEUX_BOSS, SAY_HORSEMEN_DIALOG1);
                return _events.ScheduleEvent(EVENT_HORSEMEN_INTRO4, 6500ms);
            case EVENT_HORSEMEN_INTRO4:
                CreatureTalk(DATA_BARON_RIVENDARE_BOSS, SAY_HORSEMEN_DIALOG1);
                return _events.ScheduleEvent(EVENT_HORSEMEN_INTRO5, 6500ms);
            case EVENT_HORSEMEN_INTRO5:
                CreatureTalk(DATA_LADY_BLAUMEUX_BOSS, SAY_HORSEMEN_DIALOG2);
                return _events.ScheduleEvent(EVENT_HORSEMEN_INTRO6, 6500ms);
            case EVENT_HORSEMEN_INTRO6:
                CreatureTalk(DATA_SIR_ZELIEK_BOSS, SAY_HORSEMEN_DIALOG2);
                return _events.ScheduleEvent(EVENT_HORSEMEN_INTRO7, 6500ms);
            case EVENT_HORSEMEN_INTRO7:
                CreatureTalk(DATA_THANE_KORTHAZZ_BOSS, SAY_HORSEMEN_DIALOG2);
                return _events.ScheduleEvent(EVENT_HORSEMEN_INTRO8, 6500ms);
            case EVENT_HORSEMEN_INTRO8:
                return CreatureTalk(DATA_BARON_RIVENDARE_BOSS, SAY_HORSEMEN_DIALOG2);
            case EVENT_FROSTWYRM_WATERFALL_DOOR:
                SetGoState(DATA_SAPPHIRON_GATE, GO_STATE_ACTIVE);
                if (GetBossState(BOSS_KELTHUZAD) != DONE)
                    _events.ScheduleEvent(EVENT_KELTHUZAD_LICH_KING_TALK1, 5s);

                break;
            case EVENT_KELTHUZAD_LICH_KING_TALK1:
                CreatureTalk(DATA_KELTHUZAD_BOSS, SAY_SAPP_DIALOG1);
                return _events.ScheduleEvent(EVENT_KELTHUZAD_LICH_KING_TALK2, 10s);
            case EVENT_KELTHUZAD_LICH_KING_TALK2:
                CreatureTalk(DATA_LICH_KING_BOSS, SAY_SAPP_DIALOG2_LICH);
                return _events.ScheduleEvent(EVENT_KELTHUZAD_LICH_KING_TALK3, 14s);
            case EVENT_KELTHUZAD_LICH_KING_TALK3:
                CreatureTalk(DATA_KELTHUZAD_BOSS, SAY_SAPP_DIALOG3);
                return _events.ScheduleEvent(EVENT_KELTHUZAD_LICH_KING_TALK4, 10s);
            case EVENT_KELTHUZAD_LICH_KING_TALK4:
                CreatureTalk(DATA_LICH_KING_BOSS, SAY_SAPP_DIALOG4_LICH);
                return _events.ScheduleEvent(EVENT_KELTHUZAD_LICH_KING_TALK5, 12s);
            case EVENT_KELTHUZAD_LICH_KING_TALK5:
                CreatureTalk(DATA_KELTHUZAD_BOSS, SAY_SAPP_DIALOG5);
                return _events.ScheduleEvent(EVENT_KELTHUZAD_LICH_KING_TALK6, 5s);
            case EVENT_KELTHUZAD_LICH_KING_TALK6:
                CreatureTalk(DATA_KELTHUZAD_BOSS, SAY_SAPP_DIALOG6);
                return SetGoState(DATA_KELTHUZAD_GATE, GO_STATE_ACTIVE);
            default:
                break;
        }
    }

private:
    // Controls
    EventMap _events;
    uint8 _currentWingTaunt;
    uint8 _horsemanLoaded;
    bool _thaddiusScreamsScheduled;

    // GameObjects
    std::set<GameObject*> _heiganEruption[HeiganEruptSectionCount];

    // NPCs
    GuidList _patchwerkRoomTrash;
    std::set<ObjectGuid::LowType> _eyeStalksSeen;

    // Achievements
    uint8 _abominationsKilled;
    bool _faerlinaAchievement;
    bool _thaddiusAchievement;
    bool _loathebAchievement;
    bool _sapphironAchievement;
    bool _heiganAchievement;
    bool _horsemanAchievement;
};

class npc_mr_bigglesworth : public CritterAI
{
public:
    npc_mr_bigglesworth(Creature* creature) : CritterAI(creature) { }

    void JustDied(Unit* /*killer*/) override
    {
        InstanceScript* instance = me->GetInstanceScript();
        if (!instance)
            return;

        Creature* kelThuzad = instance->GetCreature(DATA_KELTHUZAD_BOSS);
        if (!kelThuzad)
            return;

        kelThuzad->AI()->Talk(SAY_CAT_DIED);
    }
};

class npc_living_poison : public NullCreatureAI
{
public:
    npc_living_poison(Creature* creature) : NullCreatureAI(creature) { }

    void UpdateAI(uint32 /*diff*/) override
    {
        if (me->SelectNearestTarget(LivingPoisonExplodeRadius, true))
            me->CastSpell(me, SPELL_EXPLODE, true);
    }
};

class npc_naxxramas_trigger : public NullCreatureAI
{
public:
    npc_naxxramas_trigger(Creature* creature) : NullCreatureAI(creature) { }

    void Reset() override
    {
        _events.Reset();
        _events.ScheduleEvent(EVENT_SUMMON_LIVING_POISON, 5s);
    }

    void UpdateAI(uint32 diff) override
    {
        _events.Update(diff);
        switch (_events.ExecuteEvent())
        {
            case EVENT_SUMMON_LIVING_POISON:
            {
                for (LivingPoisonData const& entry : LivingPoisonDataList)
                {
                    if (Creature* poison = me->SummonCreature(NPC_LIVING_POISON, entry.Start, TEMPSUMMON_TIMED_DESPAWN, entry.DespawnTime))
                    {
                        poison->AddUnitMovementFlag(MOVEMENTFLAG_WALKING);
                        poison->GetMotionMaster()->MovePoint(0, entry.End, FORCED_MOVEMENT_NONE, 0.0f, false);
                    }
                }

                _events.Repeat(5s);
                break;
            }
            default:
                break;
        }
    }

private:
    EventMap _events;
};

class at_naxxramas_hub_portal : public AreaTriggerScript
{
public:
    at_naxxramas_hub_portal() : AreaTriggerScript("at_naxxramas_hub_portal") { }

    bool OnTrigger(Player* player, AreaTrigger const* /*trigger*/) override
    {
        if (!player->IsAlive() || player->IsInCombat())
            return false;

        InstanceScript* instance = player->GetInstanceScript();
        if (!instance)
            return false;

        if ((instance->GetBossState(BOSS_MAEXXNA)  != DONE) ||
            (instance->GetBossState(BOSS_LOATHEB)  != DONE) ||
            (instance->GetBossState(BOSS_THADDIUS) != DONE) ||
            (instance->GetBossState(BOSS_HORSEMAN) != DONE))
            return false;

        player->TeleportTo(SapphironTeleportPos);
        return true;
    }
};

void AddSC_instance_naxxramas()
{
    RegisterInstanceScript(instance_naxxramas, MAP_NAXXRAMAS);
    RegisterNaxxramasCreatureAI(npc_mr_bigglesworth);
    RegisterNaxxramasCreatureAI(npc_living_poison);
    RegisterNaxxramasCreatureAI(npc_naxxramas_trigger);
    new at_naxxramas_hub_portal();
}
