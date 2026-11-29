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

#include "CreatureGroups.h"
#include "GameTime.h"
#include "InstanceMapScript.h"
#include "InstanceScript.h"
#include "Player.h"
#include "SmartAI.h"
#include "TemporarySummon.h"
#include "blackrock_depths.h"
#include <algorithm>
#include <array>
#include <cctype>
#include <list>
#include <sstream>
#include <vector>

enum PersistentDataSlots
{
    PERSISTENT_RING_OF_LAW,
    PERSISTENT_VAULT,
    PERSISTENT_BAR,
    PERSISTENT_TOMB_OF_SEVEN,
    PERSISTENT_LYCEUM,
    PERSISTENT_IRON_HALL,
    PERSISTENT_PHALANX_ACTIVATED,
    PERSISTENT_LOVE_POTION_EVENT,
    MAX_PERSISTENT_DATA
};

enum EventCounts
{
    TOMB_BOSS_COUNT    = 7,
    RELIC_COFFER_COUNT = 12,
    BAR_ALE_COUNT      = 3
};

enum SchedulerGroups
{
    GROUP_TOMB_OF_SEVEN = 1,
    GROUP_TOMB_RESET
};

enum DarkIronAlePatrons
{
    NPC_GRIM_PATRON     = 9545,
    NPC_GUZZLING_PATRON = 9547,
    NPC_HAMMERED_PATRON = 9554
};

enum DarkIronAleData
{
    DATA_DARK_IRON_ALE         = 1,
    DATA_DARK_IRON_ALE_DRINK   = 4,
    DATA_DARK_IRON_ALE_HOME    = 100,
    DATA_DARK_IRON_ALE_REFORM  = 101,
    DATA_DARK_IRON_ALE_DISBAND = 102,
    DATA_DARK_IRON_ALE_EMOTE   = 103
};

enum Quests
{
    QUEST_THE_PRINCESS_SAVED    = 4004,
    QUEST_THE_PRINCESS_SURPRISE = 4363
};

enum GameObjects
{
    GO_ARENA1               = 161525,
    GO_ARENA2               = 161522,
    GO_ARENA3               = 161524,
    GO_ARENA4               = 161523,
    GO_BAR_KEG_SHOT         = 170607,
    GO_BAR_KEG_TRAP         = 171941,
    GO_BAR_DOOR             = 170571,
    GO_TOMB_ENTER           = 170576,
    GO_TOMB_EXIT            = 170577,
    GO_SF_N                 = 174745, // Shadowforge Brazier North
    GO_SF_S                 = 174744, // Shadowforge Brazier South
    GO_GOLEM_ROOM_N         = 170573, // Magmus door North
    GO_GOLEM_ROOM_S         = 170574, // Magmus door South
    GO_THRONE_ROOM          = 170575, // Throne door
    GO_SPECTRAL_CHALICE     = 164869,
    GO_CHEST_SEVEN          = 169243,
    GO_SECRET_DOOR          = 174553,
    GO_SECRET_SAFE          = 161495,
    GO_DARK_IRON_ALE_MUG    = 165578
};

enum Spells
{
    SPELL_STONED = 10255
};

enum Texts
{
    SAY_MAGMUS_WARNING = 0
};

constexpr float RADIUS_RING_OF_LAW      = 80.0f;
constexpr float DISTANCE_EMPEROR_ROOM   = 125.0f;
constexpr float DISTANCE_DARK_IRON_ALE  = 20.0f;
constexpr float DISTANCE_VAULT_WARDER   = 15.0f;
constexpr float DISTANCE_TOMB_AGGRO     = 130.0f;
constexpr float DISTANCE_ARGELMACH_ADDS = 10.0f;

Position const VaultWarderCenter     = { 813.5f, -348.0f };
Position const DoomgripSpawnPosition = { 821.905f, -338.382f, -50.134f, 3.78736f };
Position const GrimstonePosition     = { 625.559f, -205.618f, -52.735f, 2.609f };
Position const CenterOfRingOfLaw     = { 595.289f, -186.56f };
Position const EmperorSpawnPosition  = { 1380.52f, -831.0f, 115.0f };

ObjectData const creatureData[] =
{
    { NPC_COREN_DIREBREW, DATA_COREN },
    { 0,                  0          }
};

ObjectData const summonData[] =
{
    { NPC_DIREBREW_MINION, DATA_COREN },
    { 0,                   0          }
};

static void PacifySpectator(Creature* spectator)
{
    spectator->SetFaction(FACTION_NEUTRAL);
    spectator->SetReactState(REACT_DEFENSIVE);
}

class RestoreAttack : public BasicEvent
{
public:
    RestoreAttack(Creature* boss) : _boss(boss) { }

    bool Execute(uint64 /*execTime*/, uint32 /*diff*/) override
    {
        _boss->SetReactState(REACT_AGGRESSIVE);
        _boss->AI()->SetData(DATA_GOLEM_LORD_ARGELMACH_INIT, DONE);

        if (Unit* victim = _boss->GetVictim())
        {
            _boss->SetTarget(victim->GetGUID());
            _boss->GetMotionMaster()->MoveChase(victim);
        }

        return true;
    }

private:
    Creature* _boss;
};

struct instance_blackrock_depths : public InstanceScript
{
    instance_blackrock_depths(Map* map) : InstanceScript(map)
    {
        SetHeaders(DataHeader);
        SetPersistentDataCount(MAX_PERSISTENT_DATA);
        LoadObjectData(creatureData, nullptr);
        LoadSummonData(summonData);

        // Rolled once per instance, not per Ring of Law attempt
        ArenaMobsToSpawn = urand(0, 5);
        ArenaBossToSpawn = urand(0, 5);
    }

    ObjectGuid EmperorGUID;
    ObjectGuid PhalanxGUID;
    ObjectGuid MagmusGUID;
    ObjectGuid MoiraGUID;
    ObjectGuid PriestessGUID;
    GuidVector IronhandGUIDs;

    ObjectGuid GoArena1GUID;
    ObjectGuid GoArena2GUID;
    ObjectGuid GoArena3GUID;
    ObjectGuid GoArena4GUID;
    ObjectGuid GoBarKegGUID;
    ObjectGuid GoBarKegTrapGUID;
    ObjectGuid GoBarDoorGUID;
    ObjectGuid GoTombEnterGUID;
    ObjectGuid GoTombExitGUID;
    ObjectGuid GoSFSGUID;
    ObjectGuid GoSFNGUID;
    ObjectGuid GoGolemNGUID;
    ObjectGuid GoGolemSGUID;
    ObjectGuid GoThroneGUID;
    ObjectGuid GoChestGUID;
    ObjectGuid GoSpectralChaliceGUID;

    uint32 BarAleCount = 0;
    uint32 GhostKillCount = 0;
    std::array<ObjectGuid, TOMB_BOSS_COUNT> TombBossGUIDs;
    uint32 TombEventCounter = 0;
    uint32 OpenedCoffers = 0;

    GuidList ArgelmachAdds;
    ObjectGuid ArgelmachGUID;

    // The four Warbringer Constructs in the Relic Coffer room and Watchman Doomgrip
    GuidList VaultWarderGUIDs;
    ObjectGuid GoSecretDoorGUID;
    ObjectGuid GoSecretSafeGUID;

    ObjectGuid GrimstoneGUID;
    time_t TimeRingFail = 0;
    uint8 ArenaMobsToSpawn;
    uint8 ArenaBossToSpawn;

    GuidVector ArenaSpectators;
    GuidVector EmperorSenators;
    GuidSet DeadSenators;

    void OnPlayerEnter(Player* /*player*/) override
    {
        // A player joining mid-run may change whether Moira was saved by everyone
        ReplaceMoiraIfSaved();
    }

    void ReplaceMoiraIfSaved()
    {
        // Moira is only replaced by the Priestess when every player in the instance has saved her
        bool moiraSaved = true;
        instance->DoForAllPlayers([&moiraSaved](Player* player)
        {
            if (player->GetQuestStatus(QUEST_THE_PRINCESS_SAVED) != QUEST_STATUS_REWARDED &&
                player->GetQuestStatus(QUEST_THE_PRINCESS_SURPRISE) != QUEST_STATUS_REWARDED)
                moiraSaved = false;
        });

        ObjectGuid& guidToReplace = moiraSaved ? MoiraGUID : PriestessGUID;
        ObjectGuid& guidToSpawn = moiraSaved ? PriestessGUID : MoiraGUID;
        uint32 const entry = moiraSaved ? NPC_PRIESTESS : NPC_MOIRA;

        if (Creature* creatureToReplace = instance->GetCreature(guidToReplace))
        {
            if (Creature* newSpawn = instance->SummonCreature(entry, creatureToReplace->GetPosition()))
            {
                creatureToReplace->RemoveFromWorld();
                guidToSpawn = newSpawn->GetGUID();
            }
        }
    }

    void OnCreatureCreate(Creature* creature) override
    {
        InstanceScript::OnCreatureCreate(creature);

        switch (creature->GetEntry())
        {
            case NPC_EMPEROR:
                EmperorGUID = creature->GetGUID();
                break;
            case NPC_PHALANX:
                PhalanxGUID = creature->GetGUID();
                break;
            case NPC_MOIRA:
                MoiraGUID = creature->GetGUID();
                break;
            case NPC_ANGERREL:
                TombBossGUIDs[0] = creature->GetGUID();
                break;
            case NPC_SEETHREL:
                TombBossGUIDs[1] = creature->GetGUID();
                break;
            case NPC_DOPEREL:
                TombBossGUIDs[2] = creature->GetGUID();
                break;
            case NPC_GLOOMREL:
                TombBossGUIDs[3] = creature->GetGUID();
                break;
            case NPC_VILEREL:
                TombBossGUIDs[4] = creature->GetGUID();
                break;
            case NPC_HATEREL:
                TombBossGUIDs[5] = creature->GetGUID();
                break;
            case NPC_DOOMREL:
                TombBossGUIDs[6] = creature->GetGUID();
                break;
            case NPC_MAGMUS:
                MagmusGUID = creature->GetGUID();
                if (!creature->IsAlive())
                    HandleGameObject(GoThroneGUID, true);

                break;
            case NPC_WEAPON_TECHNICIAN:
            case NPC_DOOMFORGE_ARCANASMITH:
            case NPC_RAGEREAVER_GOLEM:
            case NPC_WRATH_HAMMER_CONSTRUCT:
                if (creature->IsAlive() && creature->GetPositionZ() < -51.5f && creature->GetPositionZ() > -55.0f)
                    ArgelmachAdds.push_back(creature->GetGUID());

                break;
            case NPC_GOLEM_LORD_ARGELMACH:
                ArgelmachGUID = creature->GetGUID();
                break;
            case NPC_IRONHAND_GUARDIAN:
                IronhandGUIDs.push_back(creature->GetGUID());
                break;
            case NPC_ARENA_SPECTATOR:
            case NPC_SHADOWFORGE_PEASANT:
            case NPC_SHADOWFORCE_CITIZEN:
                if (creature->GetEntry() == NPC_ARENA_SPECTATOR || creature->GetDistance2d(CenterOfRingOfLaw.GetPositionX(), CenterOfRingOfLaw.GetPositionY()) < RADIUS_RING_OF_LAW)
                    ArenaSpectators.push_back(creature->GetGUID());

                if (GetData(TYPE_RING_OF_LAW) == DONE)
                    PacifySpectator(creature);

                break;
            case NPC_SHADOWFORGE_SENATOR:
                // Only senators near the throne room count for the emperor's yells; some spawn at the Ring of Law.
                // Distance is checked against the spawn point because the emperor may not be loaded yet.
                if (creature->GetDistance2d(EmperorSpawnPosition.GetPositionX(), EmperorSpawnPosition.GetPositionY()) >= DISTANCE_EMPEROR_ROOM)
                    break;

                EmperorSenators.push_back(creature->GetGUID());
                // Senators killed before a reload come back dead with their saved respawn time
                if (!creature->IsAlive())
                    DeadSenators.insert(creature->GetGUID());

                break;
            case NPC_WARBRINGER_CONSTRUCT:
                // Only the four constructs in the Relic Coffer room belong to the vault event,
                // the rest of the Black Vault spawns are regular trash
                if (creature->GetDistance2d(VaultWarderCenter.GetPositionX(), VaultWarderCenter.GetPositionY()) > DISTANCE_VAULT_WARDER)
                    break;

                // Dead spawns with a pending respawn are loaded too: a corpse must not be frozen or
                // counted, or the restarted event could not complete until its respawn timer expires
                if (!creature->IsAlive())
                    break;

                // Frozen until all Relic Coffers have been opened. Stoned is cast here instead of via
                // creature_addon because addon auras are re-applied on every evade.
                if (GetData(TYPE_VAULT) == NOT_STARTED)
                {
                    creature->CastSpell(creature, SPELL_STONED, true);
                    creature->SetImmuneToPC(true);
                    creature->SetUnitFlag(UNIT_FLAG_NOT_SELECTABLE);
                    creature->SetReactState(REACT_PASSIVE);
                }
                [[fallthrough]];
            case NPC_WATCHMAN_DOOMGRIP:
                VaultWarderGUIDs.push_back(creature->GetGUID());
                break;
            default:
                break;
        }
    }

    void OnGameObjectCreate(GameObject* go) override
    {
        switch (go->GetEntry())
        {
            case GO_DARK_IRON_ALE_MUG:
            {
                std::list<Creature*> patrons;
                go->GetCreatureListWithEntryInGrid(patrons,
                    { NPC_GRIM_PATRON, NPC_GUZZLING_PATRON, NPC_HAMMERED_PATRON }, DISTANCE_DARK_IRON_ALE);

                Creature* closestPatron = nullptr;
                SmartAI* closestPatronAI = nullptr;
                float closestDistance = DISTANCE_DARK_IRON_ALE;
                for (Creature* patron : patrons)
                {
                    SmartAI* patronAI = CAST_AI(SmartAI, patron->AI());
                    float const distance = go->GetDistance(patron);
                    if (!patronAI || !patron->IsAlive() || patron->IsInCombat() || patronAI->GetData(DATA_DARK_IRON_ALE) == DATA_DARK_IRON_ALE_DRINK || distance >= closestDistance)
                        continue;

                    closestPatron = patron;
                    closestPatronAI = patronAI;
                    closestDistance = distance;
                }

                if (closestPatronAI)
                {
                    closestPatron->SetEmoteState(EMOTE_STATE_NONE);
                    closestPatronAI->SetData(DATA_DARK_IRON_ALE, DATA_DARK_IRON_ALE_DRINK, go);
                }
                break;
            }
            case GO_ARENA1:
                GoArena1GUID = go->GetGUID();
                break;
            case GO_ARENA2:
                GoArena2GUID = go->GetGUID();
                break;
            case GO_ARENA3:
                GoArena3GUID = go->GetGUID();
                break;
            case GO_ARENA4:
                GoArena4GUID = go->GetGUID();
                break;
            case GO_BAR_KEG_SHOT:
                GoBarKegGUID = go->GetGUID();
                break;
            case GO_BAR_KEG_TRAP:
                GoBarKegTrapGUID = go->GetGUID();
                break;
            case GO_BAR_DOOR:
                GoBarDoorGUID = go->GetGUID();
                go->AllowSaveToDB(true);
                if (GetData(DATA_LOVE_POTION_EVENT) == DONE)
                    go->SetGoState(GO_STATE_ACTIVE);
                else if (GetData(TYPE_BAR) == DONE)
                    go->SetGoState(GO_STATE_ACTIVE_ALTERNATIVE);

                break;
            case GO_TOMB_ENTER:
                GoTombEnterGUID = go->GetGUID();
                break;
            case GO_TOMB_EXIT:
                GoTombExitGUID = go->GetGUID();
                HandleGameObject(ObjectGuid::Empty, GhostKillCount >= TOMB_BOSS_COUNT, go);
                break;
            case GO_SF_S:
                GoSFSGUID = go->GetGUID();
                break;
            case GO_SF_N:
                GoSFNGUID = go->GetGUID();
                break;
            case GO_GOLEM_ROOM_N:
                GoGolemNGUID = go->GetGUID();
                break;
            case GO_GOLEM_ROOM_S:
                GoGolemSGUID = go->GetGUID();
                break;
            case GO_THRONE_ROOM:
                GoThroneGUID = go->GetGUID();
                break;
            case GO_CHEST_SEVEN:
                GoChestGUID = go->GetGUID();
                break;
            case GO_SPECTRAL_CHALICE:
                GoSpectralChaliceGUID = go->GetGUID();
                break;
            case GO_SECRET_DOOR:
                GoSecretDoorGUID = go->GetGUID();
                if (GetData(TYPE_VAULT) == DONE)
                    HandleGameObject(ObjectGuid::Empty, true, go);

                break;
            case GO_SECRET_SAFE:
                GoSecretSafeGUID = go->GetGUID();
                // Non-interactable via gameobject_template_addon flags until the vault event is done
                if (GetData(TYPE_VAULT) == DONE)
                    go->RemoveGameObjectFlag(GO_FLAG_NOT_SELECTABLE);

                break;
            default:
                break;
        }
    }

    void OnUnitDeath(Unit* unit) override
    {
        switch (unit->GetEntry())
        {
            case NPC_WEAPON_TECHNICIAN:
            case NPC_DOOMFORGE_ARCANASMITH:
            case NPC_RAGEREAVER_GOLEM:
            case NPC_WRATH_HAMMER_CONSTRUCT:
                ArgelmachAdds.remove(unit->GetGUID());
                break;
            case NPC_MAGMUS:
                SetData(TYPE_IRON_HALL, DONE);
                break;
            case NPC_WARBRINGER_CONSTRUCT:
            case NPC_WATCHMAN_DOOMGRIP:
                if (GetData(TYPE_VAULT) == IN_PROGRESS)
                {
                    // Regular Black Vault trash shares the entry but is not in the list,
                    // remove() is a no-op for it
                    VaultWarderGUIDs.remove(unit->GetGUID());
                    if (VaultWarderGUIDs.empty())
                        SetData(TYPE_VAULT, DONE);
                }
                break;
            case NPC_SHADOWFORGE_SENATOR:
                // Deaths are recorded because a decayed corpse leaves the map and can no longer be looked up
                if (std::find(EmperorSenators.begin(), EmperorSenators.end(), unit->GetGUID()) == EmperorSenators.end())
                    break;

                DeadSenators.insert(unit->GetGUID());
                if (Creature* emperor = instance->GetCreature(EmperorGUID))
                    emperor->AI()->SetData(DATA_PERCENT_DEAD_SENATORS, (100 * DeadSenators.size()) / EmperorSenators.size());

                break;
            case NPC_ANGERREL:
            case NPC_DOPEREL:
            case NPC_HATEREL:
            case NPC_VILEREL:
            case NPC_SEETHREL:
            case NPC_GLOOMREL:
            case NPC_DOOMREL:
                ++GhostKillCount;
                if (GhostKillCount >= TOMB_BOSS_COUNT)
                    SetData(TYPE_TOMB_OF_SEVEN, DONE);

                break;
            default:
                break;
        }
    }

    void SetData(uint32 type, uint32 data) override
    {
        LOG_DEBUG("scripts.ai", "Instance Blackrock Depths: SetData update (Type: {} Data {})", type, data);

        switch (type)
        {
            case TYPE_RING_OF_LAW:
                StorePersistentData(PERSISTENT_RING_OF_LAW, data);
                switch (data)
                {
                    case IN_PROGRESS:
                        if (TempSummon* grimstone = instance->SummonCreature(NPC_GRIMSTONE, GrimstonePosition))
                            GrimstoneGUID = grimstone->GetGUID();

                        break;
                    case FAIL:
                        if (Creature* grimstone = instance->GetCreature(GrimstoneGUID))
                        {
                            grimstone->RemoveFromWorld();
                            TimeRingFail = GameTime::GetGameTime().count();
                        }

                        GrimstoneGUID.Clear();
                        SetData(TYPE_RING_OF_LAW, NOT_STARTED);
                        break;
                    case DONE:
                        for (ObjectGuid const& spectatorGUID : ArenaSpectators)
                        {
                            if (Creature* spectator = instance->GetCreature(spectatorGUID))
                                PacifySpectator(spectator);
                        }
                        break;
                    default:
                        break;
                }
                break;
            case TYPE_VAULT:
                StorePersistentData(PERSISTENT_VAULT, data);
                if (data == DONE)
                {
                    HandleGameObject(GoSecretDoorGUID, true);
                    if (GameObject* safe = instance->GetGameObject(GoSecretSafeGUID))
                        safe->RemoveGameObjectFlag(GO_FLAG_NOT_SELECTABLE);
                }
                break;
            case TYPE_BAR:
                if (data == SPECIAL)
                    ++BarAleCount;
                else
                    StorePersistentData(PERSISTENT_BAR, data);

                break;
            case DATA_LOVE_POTION_EVENT:
                StorePersistentData(PERSISTENT_LOVE_POTION_EVENT, data);
                if (data == DONE)
                    StorePersistentData(PERSISTENT_BAR, DONE);

                break;
            case TYPE_TOMB_OF_SEVEN:
            {
                uint32 const previousState = GetPersistentData(PERSISTENT_TOMB_OF_SEVEN);
                StorePersistentData(PERSISTENT_TOMB_OF_SEVEN, data);
                switch (data)
                {
                    case IN_PROGRESS:
                        HandleGameObject(GoTombExitGUID, false);
                        HandleGameObject(GoTombEnterGUID, false);
                        if (previousState != IN_PROGRESS)
                            ScheduleTombOfSeven();

                        break;
                    case DONE:
                        scheduler.CancelGroupsOf({ GROUP_TOMB_OF_SEVEN, GROUP_TOMB_RESET });
                        DoRespawnGameObject(GoChestGUID, DAY);
                        HandleGameObject(GoTombExitGUID, true);
                        HandleGameObject(GoTombEnterGUID, true);
                        break;
                    default:
                        break;
                }
                break;
            }
            case TYPE_LYCEUM:
                StorePersistentData(PERSISTENT_LYCEUM, data);
                if (data == DONE)
                {
                    HandleGameObject(GetGuidData(DATA_GOLEM_DOOR_N), true);
                    HandleGameObject(GetGuidData(DATA_GOLEM_DOOR_S), true);
                    if (Creature* magmus = instance->GetCreature(MagmusGUID))
                        magmus->AI()->Talk(SAY_MAGMUS_WARNING);

                    // The final boss is only placed now because she has to be spawned first
                    ReplaceMoiraIfSaved();
                }
                break;
            case TYPE_IRON_HALL:
                StorePersistentData(PERSISTENT_IRON_HALL, data);
                switch (data)
                {
                    case NOT_STARTED:
                    case IN_PROGRESS:
                        for (ObjectGuid const& ironhandGUID : IronhandGUIDs)
                        {
                            if (Creature* ironhand = instance->GetCreature(ironhandGUID))
                                ironhand->AI()->SetData(DATA_IRONHAND_FLAMES, data == IN_PROGRESS);
                        }
                        break;
                    case DONE:
                        HandleGameObject(GetGuidData(DATA_THRONE_DOOR), true);
                        break;
                    default:
                        break;
                }
                break;
            case DATA_OPEN_COFFER_DOORS:
                ++OpenedCoffers;
                // The coffer doors reset on every map load while the vault state persists: reopening
                // them after the event has started must not restart it or summon a second Doomgrip
                if (OpenedCoffers == RELIC_COFFER_COUNT && GetData(TYPE_VAULT) == NOT_STARTED)
                {
                    SetData(TYPE_VAULT, IN_PROGRESS);

                    for (ObjectGuid const& warderGUID : VaultWarderGUIDs)
                    {
                        if (Creature* warder = instance->GetCreature(warderGUID))
                        {
                            warder->RemoveAurasDueToSpell(SPELL_STONED);
                            warder->SetImmuneToPC(false);
                            warder->RemoveUnitFlag(UNIT_FLAG_NOT_SELECTABLE);
                            warder->SetReactState(REACT_AGGRESSIVE);
                        }
                    }

                    // Spawns at the room entrance, not amidst the constructs
                    if (TempSummon* summon = instance->SummonCreature(NPC_WATCHMAN_DOOMGRIP, DoomgripSpawnPosition))
                        summon->SetTempSummonType(TEMPSUMMON_MANUAL_DESPAWN);
                }
                break;
            case DATA_GOLEM_LORD_ARGELMACH_INIT:
            {
                Creature* argelmach = instance->GetCreature(ArgelmachGUID);
                if (!argelmach)
                    break;

                GuidList adds = ArgelmachAdds;
                for (GuidList::const_iterator itr = adds.begin(); itr != adds.end();)
                {
                    Creature* argelmachAdd = instance->GetCreature(*itr);
                    if (argelmachAdd && (argelmachAdd->GetEntry() == NPC_WRATH_HAMMER_CONSTRUCT ||
                                         (argelmachAdd->GetEntry() == NPC_RAGEREAVER_GOLEM && argelmachAdd->IsWithinDist2d(argelmach, DISTANCE_ARGELMACH_ADDS))))
                    {
                        argelmachAdd->RemoveAurasDueToSpell(SPELL_STONED);
                        argelmachAdd->AI()->AttackStart(argelmach->GetVictim());
                        itr = adds.erase(itr);
                    }
                    else
                    {
                        ++itr;
                    }
                }

                if (!adds.empty())
                {
                    argelmach->SetReactState(REACT_PASSIVE);
                    argelmach->SetTarget();
                    argelmach->AI()->SetData(DATA_GOLEM_LORD_ARGELMACH_INIT, IN_PROGRESS);
                }
                else
                {
                    argelmach->AI()->SetData(DATA_GOLEM_LORD_ARGELMACH_INIT, DONE);
                }
                break;
            }
            case DATA_GOLEM_LORD_ARGELMACH_ADDS:
            {
                Creature* argelmach = instance->GetCreature(ArgelmachGUID);
                if (!argelmach)
                    break;

                argelmach->HandleEmoteCommand(EMOTE_ONESHOT_SHOUT);
                argelmach->m_Events.AddEventAtOffset(new RestoreAttack(argelmach), 3s);

                for (ObjectGuid const& argelmachAddGUID : ArgelmachAdds)
                {
                    Creature* argelmachAdd = instance->GetCreature(argelmachAddGUID);
                    if (argelmachAdd && !argelmachAdd->IsInCombat())
                    {
                        argelmachAdd->RemoveAurasDueToSpell(SPELL_STONED);
                        argelmachAdd->AI()->AttackStart(argelmach->GetVictim());
                    }
                }
                break;
            }
            case DATA_PHALANX_ACTIVATED:
                StorePersistentData(PERSISTENT_PHALANX_ACTIVATED, data);
                break;
            default:
                break;
        }
    }

    uint32 GetData(uint32 type) const override
    {
        switch (type)
        {
            case TYPE_RING_OF_LAW:
                return GetPersistentData(PERSISTENT_RING_OF_LAW);
            case TYPE_VAULT:
                return GetPersistentData(PERSISTENT_VAULT);
            case TYPE_BAR:
            {
                uint32 const barState = GetPersistentData(PERSISTENT_BAR);
                if (barState == IN_PROGRESS && BarAleCount == BAR_ALE_COUNT)
                    return SPECIAL;

                return barState;
            }
            case TYPE_TOMB_OF_SEVEN:
                return GetPersistentData(PERSISTENT_TOMB_OF_SEVEN);
            case TYPE_LYCEUM:
                return GetPersistentData(PERSISTENT_LYCEUM);
            case TYPE_IRON_HALL:
                return GetPersistentData(PERSISTENT_IRON_HALL);
            case DATA_TIME_RING_FAIL:
                return TimeRingFail;
            case DATA_ARENA_MOBS:
                return ArenaMobsToSpawn;
            case DATA_ARENA_BOSS:
                return ArenaBossToSpawn;
            case DATA_PHALANX_ACTIVATED:
                return GetPersistentData(PERSISTENT_PHALANX_ACTIVATED);
            case DATA_LOVE_POTION_EVENT:
                return GetPersistentData(PERSISTENT_LOVE_POTION_EVENT);
            default:
                break;
        }

        return 0;
    }

    void SetGuidData(uint32 data, ObjectGuid guid) override
    {
        if (data != DATA_DARK_IRON_ALE_HOME && data != DATA_DARK_IRON_ALE_REFORM &&
            data != DATA_DARK_IRON_ALE_DISBAND && data != DATA_DARK_IRON_ALE_EMOTE)
            return;

        if (Creature* patron = instance->GetCreature(guid))
        {
            if (data == DATA_DARK_IRON_ALE_EMOTE)
            {
                if (CreatureAddon const* addon = patron->GetCreatureAddon())
                    patron->SetEmoteState(static_cast<Emote>(addon->emote));

                return;
            }

            if (data == DATA_DARK_IRON_ALE_DISBAND)
            {
                if (CreatureGroup* formation = patron->GetFormation())
                    sFormationMgr->RemoveCreatureFromGroup(formation, patron);

                return;
            }

            if (data == DATA_DARK_IRON_ALE_REFORM)
            {
                if (!patron->GetFormation())
                    patron->SearchFormation();

                return;
            }

            if (patron->IsAlive() && !patron->IsInCombat())
            {
                if (!patron->GetFormation())
                    patron->SearchFormation();

                patron->GetMotionMaster()->MoveTargetedHome(true);
            }
        }
    }

    ObjectGuid GetGuidData(uint32 data) const override
    {
        switch (data)
        {
            case DATA_EMPEROR:
                return EmperorGUID;
            case DATA_PHALANX:
                return PhalanxGUID;
            case DATA_MOIRA:
                return MoiraGUID;
            case DATA_ARENA1:
                return GoArena1GUID;
            case DATA_ARENA2:
                return GoArena2GUID;
            case DATA_ARENA3:
                return GoArena3GUID;
            case DATA_ARENA4:
                return GoArena4GUID;
            case DATA_GO_BAR_KEG:
                return GoBarKegGUID;
            case DATA_GO_BAR_KEG_TRAP:
                return GoBarKegTrapGUID;
            case DATA_GO_BAR_DOOR:
                return GoBarDoorGUID;
            case DATA_SF_BRAZIER_N:
                return GoSFNGUID;
            case DATA_SF_BRAZIER_S:
                return GoSFSGUID;
            case DATA_THRONE_DOOR:
                return GoThroneGUID;
            case DATA_GOLEM_DOOR_N:
                return GoGolemNGUID;
            case DATA_GOLEM_DOOR_S:
                return GoGolemSGUID;
            case DATA_GO_CHALICE:
                return GoSpectralChaliceGUID;
            case DATA_MAGMUS:
                return MagmusGUID;
            default:
                break;
        }

        return InstanceScript::GetGuidData(data);
    }

    void Load(char const* data) override
    {
        if (data && std::isdigit(static_cast<unsigned char>(*data)))
            LoadLegacySaveData(data);
        else
            InstanceScript::Load(data);

        // Events interrupted by an unload restart from scratch
        for (uint32 slot = 0; slot < MAX_PERSISTENT_DATA; ++slot)
            if (GetPersistentData(slot) != DONE)
                StorePersistentData(slot, NOT_STARTED);

        if (GetPersistentData(PERSISTENT_TOMB_OF_SEVEN) == DONE)
            GhostKillCount = TOMB_BOSS_COUNT;
    }

    // Saves without the "BRD" header predate the persistent data slots: the six event states in slot
    // order, the ghost kill count, then the optional Phalanx and Love Potion states
    void LoadLegacySaveData(char const* data)
    {
        std::istringstream loadStream(data);
        for (uint32 slot = PERSISTENT_RING_OF_LAW; slot <= PERSISTENT_IRON_HALL; ++slot)
        {
            uint32 state = NOT_STARTED;
            loadStream >> state;
            StorePersistentData(slot, state);
        }

        uint32 ghostKillCount = 0;
        if (loadStream >> ghostKillCount && ghostKillCount >= TOMB_BOSS_COUNT)
            StorePersistentData(PERSISTENT_TOMB_OF_SEVEN, DONE);

        uint32 phalanxState = NOT_STARTED;
        if (loadStream >> phalanxState)
            StorePersistentData(PERSISTENT_PHALANX_ACTIVATED, phalanxState);

        uint32 lovePotionState = NOT_STARTED;
        if (loadStream >> lovePotionState)
            StorePersistentData(PERSISTENT_LOVE_POTION_EVENT, lovePotionState);
    }

    void ScheduleTombOfSeven()
    {
        scheduler.Schedule(1s, GROUP_TOMB_OF_SEVEN, [this](TaskContext context)
        {
            ReleaseNextTombBoss();
            context.Repeat(30s);
        });

        // The event resets once the released bosses have stayed out of combat for 15 seconds
        scheduler.Schedule(1s, GROUP_TOMB_OF_SEVEN, [this](TaskContext context)
        {
            if (!IsTombOfSevenIdle())
            {
                context.CancelGroup(GROUP_TOMB_RESET);
            }
            else if (!scheduler.IsGroupScheduled(GROUP_TOMB_RESET))
            {
                context.Schedule(15s, GROUP_TOMB_RESET, [this](TaskContext resetContext)
                {
                    if (!IsTombOfSevenIdle())
                        return;

                    resetContext.CancelGroup(GROUP_TOMB_OF_SEVEN);
                    TombOfSevenReset();
                });
            }

            context.Repeat();
        });
    }

    void ReleaseNextTombBoss()
    {
        if (TombEventCounter >= TOMB_BOSS_COUNT)
            return;

        Creature* boss = instance->GetCreature(TombBossGUIDs[TombEventCounter]);
        if (!boss)
            return;

        ++TombEventCounter;
        boss->SetFaction(FACTION_DARK_IRON_DWARVES);
        boss->SetImmuneToPC(false);

        Player* target = boss->SelectNearestPlayer(DISTANCE_TOMB_AGGRO);
        if (target && boss->CanCreatureAttack(target, true))
        {
            boss->AI()->AttackStart(target);
            boss->AI()->DoZoneInCombat();
        }
    }

    // True when at least one released boss is alive and none of them is in combat
    bool IsTombOfSevenIdle() const
    {
        bool anyBossAlive = false;
        for (uint32 i = 0; i < TombEventCounter; ++i)
        {
            Creature* boss = instance->GetCreature(TombBossGUIDs[i]);
            if (!boss || !boss->IsAlive())
                continue;

            if (boss->IsInCombat())
                return false;

            anyBossAlive = true;
        }

        return anyBossAlive;
    }

    void TombOfSevenReset()
    {
        HandleGameObject(GoTombExitGUID, false);
        HandleGameObject(GoTombEnterGUID, true);
        for (ObjectGuid const& bossGUID : TombBossGUIDs)
        {
            Creature* boss = instance->GetCreature(bossGUID);
            if (!boss)
                continue;

            if (!boss->IsAlive())
            {
                // EnterEvadeMode() would loop back into this reset
                boss->Respawn();
                boss->RemoveAllAuras();
                boss->GetThreatMgr().ClearAllThreat();
                boss->CombatStop(true);
                boss->LoadCreaturesAddon(true);
                boss->GetMotionMaster()->MoveTargetedHome();
                boss->SetLootRecipient(nullptr);
            }

            boss->SetFaction(FACTION_FRIENDLY);
            boss->SetImmuneToPC(true);
            // Doomrel holds the event gossip, which only his Reset() restores
            if (boss->GetEntry() == NPC_DOOMREL)
                boss->AI()->Reset();
        }

        GhostKillCount = 0;
        TombEventCounter = 0;
        SetData(TYPE_TOMB_OF_SEVEN, NOT_STARTED);
    }
};

void AddSC_instance_blackrock_depths()
{
    RegisterInstanceScript(instance_blackrock_depths, MAP_BLACKROCK_DEPTHS);
}
