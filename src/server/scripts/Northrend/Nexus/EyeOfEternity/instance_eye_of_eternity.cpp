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

#include "eye_of_eternity.h"
#include "GameObject.h"
#include "InstanceMapScript.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "Vehicle.h"
#include "World.h"
#include "WorldConfig.h"

ObjectData const creatureData[] =
{
    { NPC_MALYGOS, DATA_MALYGOS },
    { NPC_ALEXSTRASZA_INVISIBLE, DATA_ALEXSTRASZA_INVISIBLE },
    { 0, 0 }
};

// Power Sparks are summoned by the portals, Nexus Lords by their disks
ObjectData const summonData[] =
{
    { NPC_POWER_SPARK, DATA_MALYGOS },
    { NPC_NEXUS_LORD, DATA_MALYGOS },
    { 0, 0 }
};

ObjectData const gameobjectData[] =
{
    { GO_IRIS_N,         DATA_IRIS           },
    { GO_IRIS_H,         DATA_IRIS           },
    { GO_EXIT_PORTAL,    DATA_EXIT_PORTAL    },
    { GO_NEXUS_PLATFORM, DATA_NEXUS_PLATFORM },
    { 0, 0 }
};

struct instance_eye_of_eternity : public InstanceScript
{
    instance_eye_of_eternity(Map* pMap) : InstanceScript(pMap)
    {
        SetHeaders(DataHeader);
        SetBossNumber(EncounterCount);
        LoadObjectData(creatureData, gameobjectData);
        LoadSummonData(summonData);
        Initialize();
        _pokeAchievementValid = false;
        _lowerExitPortalSummoned = false;
    }

    bool _pokeAchievementValid = false;
    bool _lowerExitPortalSummoned = false;
    GuidVector _vortexTriggers;

    void OnCreatureCreate(Creature* creature) override
    {
        InstanceScript::OnCreatureCreate(creature);

        if (creature->GetEntry() == NPC_VORTEX)
            _vortexTriggers.push_back(creature->GetGUID());

        if (sWorld->getBoolConfig(CONFIG_ALLOW_TWO_SIDE_INTERACTION_GROUP))
            if (creature->GetEntry() == NPC_WYRMREST_SKYTALON)
                creature->SetFaction(FACTION_FRIENDLY);
    }

    ObjectGuid GetGuidData(uint32 data) const override
    {
        if (data == DATA_VORTEX_TRIGGER)
            return !_vortexTriggers.empty() ? _vortexTriggers.front() : ObjectGuid::Empty;

        return InstanceScript::GetGuidData(data);
    }

    void SummonLowerExitPortal()
    {
        if (_lowerExitPortalSummoned)
            return;

        _lowerExitPortalSummoned = true;
        instance->SummonGameObject(GO_EXIT_PORTAL, LowerExitPortalPos, 0.0f, 0.0f, -0.544639f, 0.838671f, 0);
    }

    void OnPlayerEnter(Player* player) override
    {
        if (!player || !IsBossDone(DATA_MALYGOS))
            return;

        SummonLowerExitPortal();

        if (player->IsAlive())
        {
            player->CastSpell(player, SPELL_SUMMON_RED_DRAGON_BUDDY, true);
            return;
        }

        // A player who died at the kill is resurrected only after entering, and the platform is gone
        uint32 instanceId = instance->GetInstanceId();
        player->m_Events.AddEventAtOffset([playerGUID = player->GetGUID(), instanceId]
        {
            Player* player = ObjectAccessor::FindPlayer(playerGUID);
            if (!player || !player->IsAlive() || player->GetInstanceId() != instanceId)
                return;

            if (InstanceScript* instance = player->GetInstanceScript())
                if (instance->IsBossDone(DATA_MALYGOS))
                    player->CastSpell(player, SPELL_SUMMON_RED_DRAGON_BUDDY, true);
        }, 0ms);
    }

    void OnGameObjectCreate(GameObject* gameobject) override
    {
        InstanceScript::OnGameObjectCreate(gameobject);

        uint32 entry = gameobject->GetEntry();

        if (IsBossDone(DATA_MALYGOS))
        {
            if (entry == GO_IRIS_N || entry == GO_IRIS_H || (entry == GO_EXIT_PORTAL && gameobject->GetSpawnId()))
                gameobject->SetPhaseMask(2, true);
            else if (entry == GO_NEXUS_PLATFORM)
            {
                gameobject->SetDestructibleState(GO_DESTRUCTIBLE_DESTROYED, nullptr, true);
                gameobject->EnableCollision(false);
            }
        }
    }

    void SetData(uint32 type, uint32 /*data*/) override
    {
        switch (type)
        {
            case DATA_SET_IRIS_INACTIVE:
            {
                if (GameObject* iris = GetGameObject(DATA_IRIS))
                {
                    HandleGameObject(ObjectGuid::Empty, true, iris);
                    if (Creature* trigger = iris->SummonCreature(NPC_WORLD_TRIGGER_LAOI, *iris, TEMPSUMMON_TIMED_DESPAWN, 10000))
                        trigger->CastSpell(trigger, SPELL_IRIS_ACTIVATED, true);
                }
                // The exit portal goes as the fight starts, the Iris later
                if (GameObject* portal = GetGameObject(DATA_EXIT_PORTAL))
                    portal->SetPhaseMask(2, true);
                break;
            }
            case DATA_HIDE_IRIS:
                if (GameObject* iris = GetGameObject(DATA_IRIS))
                    iris->SetPhaseMask(2, true);
                break;
        }
    }

    bool SetBossState(uint32 type, EncounterState state) override
    {
        if (!InstanceScript::SetBossState(type, state))
            return false;

        if (type != DATA_MALYGOS)
            return true;

        switch (state)
        {
            case NOT_STARTED:
                _pokeAchievementValid = false;
                if (GameObject* iris = GetGameObject(DATA_IRIS))
                {
                    iris->SetPhaseMask(1, true);
                    HandleGameObject(iris->GetGUID(), false, iris);
                }
                if (GameObject* portal = GetGameObject(DATA_EXIT_PORTAL))
                    portal->SetPhaseMask(1, true);
                if (GameObject* platform = GetGameObject(DATA_NEXUS_PLATFORM))
                {
                    platform->SetDestructibleState(GO_DESTRUCTIBLE_REBUILDING, nullptr, true);
                    platform->EnableCollision(true);
                }
                break;
            case IN_PROGRESS:
                _pokeAchievementValid = (instance->GetPlayersCountExceptGMs() < (instance->GetSpawnMode() == 0 ? (uint32)9 : (uint32)21));
                break;
            case DONE:
                _pokeAchievementValid = false;
                scheduler.Schedule(3700ms, [this](TaskContext)
                {
                    instance->SummonCreature(NPC_ALEXSTRASZA, AlexstraszaSpawnPos);
                });
                // Together with Alexstrasza's gift
                scheduler.Schedule(11800ms, [this](TaskContext)
                {
                    SummonLowerExitPortal();
                });
                break;
            default:
                break;
        }

        return true;
    }

    void ProcessEvent(WorldObject* /*unit*/, uint32 eventId) override
    {
        if (eventId == EVENT_IRIS_ACTIVATED)
        {
            if (Creature* malygos = GetCreature(DATA_MALYGOS))
                if (Player* player = malygos->SelectNearestPlayer(250.0f))
                    malygos->AI()->AttackStart(player);
        }
        else if (eventId == EVENT_DESTROY_PLATFORM)
        {
            if (GameObject* platform = GetGameObject(DATA_NEXUS_PLATFORM))
            {
                platform->SetDestructibleState(GO_DESTRUCTIBLE_DESTROYED, nullptr, true);
                platform->EnableCollision(false);
            }
        }
    }

    bool CheckAchievementCriteriaMeet(uint32 criteria_id, Player const* source, Unit const*  /*target*/, uint32  /*miscvalue1*/) override
    {
        switch (criteria_id)
        {
            case ACHIEV_CRITERIA_A_POKE_IN_THE_EYE_10:
            case ACHIEV_CRITERIA_A_POKE_IN_THE_EYE_25:
                return _pokeAchievementValid;
            case ACHIEV_CRITERIA_DENYIN_THE_SCION_10:
            case ACHIEV_CRITERIA_DENYIN_THE_SCION_25:
                return source && source->GetVehicle() && source->GetVehicle()->GetVehicleInfo()->m_ID == 224;
        }
        return false;
    }
};

void AddSC_instance_eye_of_eternity()
{
    RegisterInstanceScript(instance_eye_of_eternity, MAP_THE_EYE_OF_ETERNITY);
}
