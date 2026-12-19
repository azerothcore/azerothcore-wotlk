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

#include "AreaBoundary.h"
#include "CreatureGroups.h"
#include "GameObjectAI.h"
#include "InstanceMapScript.h"
#include "ScriptedCreature.h"
#include "gundrak.h"

DoorData const doorData[] =
{
    { GO_ECK_DOORS,             DATA_MOORABI,           DOOR_TYPE_PASSAGE },
    { GO_ECK_UNDERWATER_GATE,   DATA_ECK_THE_FEROCIOUS, DOOR_TYPE_PASSAGE },
    { GO_GAL_DARAH_DOORS0,      DATA_GAL_DARAH,         DOOR_TYPE_ROOM    },
    { GO_GAL_DARAH_DOORS1,      DATA_GAL_DARAH,         DOOR_TYPE_PASSAGE },
    { GO_GAL_DARAH_DOORS2,      DATA_GAL_DARAH,         DOOR_TYPE_PASSAGE },
    { 0,                        0,                      DOOR_TYPE_ROOM    }
};

// Measured from the bridge model and the navmesh ends of both ramps
static RectangleBoundary const bridgeArea(1753.5f, 1797.0f, 728.5f, 758.5f);
// The bridge plus the level ground at the foot of both ramps
static RectangleBoundary const bridgeLevelArea(1738.0f, 1818.0f, 728.5f, 758.5f);
// The bridge, the stairs on both sides and the landings at their top
static RectangleBoundary const bridgeHallArea(1625.0f, 1935.0f, 722.0f, 769.0f);

static constexpr float BRIDGE_CENTER_X = 1775.16f;
// Below the bridge floor, above the water under it
static constexpr float BRIDGE_MIN_Z = 117.0f;
// Reached on the second leg of the Rhino's path (1272070), so only its last leg, over the bridge, is a straight line
static constexpr float RHINO_PATH_STRAIGHT_X = 1830.0f;

static bool IsInBridgeArea(Position const* position, RectangleBoundary const& area)
{
    return position->GetPositionZ() > BRIDGE_MIN_Z && area.IsWithinBoundary(position);
}

// The navmesh does not connect the bridge, a gameobject, to its ramps: crossing it takes a straight line
static bool ShouldIgnorePathfinding(Creature* creature)
{
    if (IsInBridgeArea(creature, bridgeArea))
        return true;

    MovementGeneratorType const movementType = creature->GetMotionMaster()->GetCurrentMovementGeneratorType();
    if (movementType == WAYPOINT_MOTION_TYPE && creature->GetPositionX() < RHINO_PATH_STRAIGHT_X)
        return true;

    // Farther away, the navmesh still leads to the foot of the ramp
    if (!IsInBridgeArea(creature, bridgeLevelArea))
        return false;

    Position const* destination = creature->GetVictim();
    if (movementType == HOME_MOTION_TYPE)
        destination = &creature->GetHomePosition();

    if (!destination)
        return false;

    if (IsInBridgeArea(destination, bridgeArea))
        return true;

    // The creature is at the foot of a ramp here, so a destination past the center is on the other side of the bridge
    return IsInBridgeArea(destination, bridgeHallArea) &&
        (creature->GetPositionX() < BRIDGE_CENTER_X) != (destination->GetPositionX() < BRIDGE_CENTER_X);
}

class instance_gundrak : public InstanceMapScript
{
public:
    instance_gundrak() : InstanceMapScript("instance_gundrak", MAP_GUNDRAK) { }

    InstanceScript* GetInstanceScript(InstanceMap* pMap) const override
    {
        return new instance_gundrak_InstanceMapScript(pMap);
    }

    struct instance_gundrak_InstanceMapScript : public InstanceScript
    {
        instance_gundrak_InstanceMapScript(Map* map) : InstanceScript(map)
        {
            SetHeaders(DataHeader);
        }

        ObjectGuid _sladRanAltarGUID;
        ObjectGuid _moorabiAltarGUID;
        ObjectGuid _drakkariAltarGUID;
        ObjectGuid _bridgeGUIDs[6];
        GuidUnorderedSet _rhinoGroupGUIDs;
        uint32 _keysInCount;
        uint32 _activateTimer;

        void Initialize() override
        {
            SetBossNumber(MAX_ENCOUNTERS);
            LoadDoorData(doorData);

            _keysInCount = 0;
            _activateTimer = 0;
        }

        void OnCreatureCreate(Creature* creature) override
        {
            InstanceScript::OnCreatureCreate(creature);

            if (creature->EntryEquals(NPC_DRAKKARI_RHINO, NPC_DRAKKARI_RAIDER))
                _rhinoGroupGUIDs.insert(creature->GetGUID());
        }

        void OnCreatureRemove(Creature* creature) override
        {
            InstanceScript::OnCreatureRemove(creature);

            if (creature->EntryEquals(NPC_DRAKKARI_RHINO, NPC_DRAKKARI_RAIDER))
                _rhinoGroupGUIDs.erase(creature->GetGUID());
        }

        void OnGameObjectCreate(GameObject* gameobject) override
        {
            switch (gameobject->GetEntry())
            {
                case GO_ALTAR_OF_SLAD_RAN:
                    _sladRanAltarGUID = gameobject->GetGUID();
                    gameobject->SetGoState(GetBossState(DATA_SLAD_RAN) == DONE ? GO_STATE_ACTIVE : GO_STATE_READY);
                    break;
                case GO_ALTAR_OF_DRAKKARI:
                    _drakkariAltarGUID = gameobject->GetGUID();
                    gameobject->SetGoState(GetBossState(DATA_DRAKKARI_COLOSSUS) == DONE ? GO_STATE_ACTIVE : GO_STATE_READY);
                    break;
                case GO_ALTAR_OF_MOORABI:
                    _moorabiAltarGUID = gameobject->GetGUID();
                    gameobject->SetGoState(GetBossState(DATA_MOORABI) == DONE ? GO_STATE_ACTIVE : GO_STATE_READY);
                    break;
                case GO_STATUE_OF_SLAD_RAN:
                    _bridgeGUIDs[0] = gameobject->GetGUID();
                    gameobject->SetGoState(_keysInCount == 3 ? GO_STATE_ACTIVE_ALTERNATIVE : (GetBossState(DATA_SLAD_RAN) == DONE ? GO_STATE_READY : GO_STATE_ACTIVE));
                    break;
                case GO_STATUE_OF_DRAKKARI:
                    _bridgeGUIDs[1] = gameobject->GetGUID();
                    gameobject->SetGoState(_keysInCount == 3 ? GO_STATE_ACTIVE_ALTERNATIVE : (GetBossState(DATA_DRAKKARI_COLOSSUS) == DONE ? GO_STATE_READY : GO_STATE_ACTIVE));
                    break;
                case GO_STATUE_OF_MOORABI:
                    _bridgeGUIDs[2] = gameobject->GetGUID();
                    gameobject->SetGoState(_keysInCount == 3 ? GO_STATE_ACTIVE_ALTERNATIVE : (GetBossState(DATA_MOORABI) == DONE ? GO_STATE_READY : GO_STATE_ACTIVE));
                    break;
                case GO_STATUE_OF_GAL_DARAH:
                    _bridgeGUIDs[3] = gameobject->GetGUID();
                    gameobject->SetGoState(_keysInCount == 3 ? GO_STATE_ACTIVE_ALTERNATIVE : GO_STATE_READY);
                    break;
                case GO_GUNDRAK_COLLISION:
                    _bridgeGUIDs[4] = gameobject->GetGUID();
                    gameobject->SetGoState(_keysInCount == 3 ? GO_STATE_ACTIVE_ALTERNATIVE : GO_STATE_READY);
                    break;
                case GO_GUNDRAK_BRIDGE:
                    _bridgeGUIDs[5] = gameobject->GetGUID();
                    gameobject->SetGoState(GO_STATE_READY);
                    break;
                case GO_ECK_DOORS:
                case GO_ECK_UNDERWATER_GATE:
                    if (instance->IsHeroic())
                        AddDoor(gameobject);
                    break;
                case GO_GAL_DARAH_DOORS0:
                case GO_GAL_DARAH_DOORS1:
                case GO_GAL_DARAH_DOORS2:
                    AddDoor(gameobject);
                    break;
            }
        }

        void OnGameObjectRemove(GameObject* gameobject) override
        {
            switch (gameobject->GetEntry())
            {
                case GO_ECK_DOORS:
                case GO_ECK_UNDERWATER_GATE:
                    if (instance->IsHeroic())
                        RemoveDoor(gameobject);
                    break;
                case GO_GAL_DARAH_DOORS0:
                case GO_GAL_DARAH_DOORS1:
                case GO_GAL_DARAH_DOORS2:
                    RemoveDoor(gameobject);
                    break;
            }
        }

        void SetData(uint32 type, uint32) override
        {
            switch (type)
            {
                case GO_ALTAR_OF_SLAD_RAN:
                    if (GameObject* statue = instance->GetGameObject(_bridgeGUIDs[0]))
                        statue->SetGoState(GO_STATE_READY);
                    break;
                case GO_ALTAR_OF_DRAKKARI:
                    if (GameObject* statue = instance->GetGameObject(_bridgeGUIDs[1]))
                        statue->SetGoState(GO_STATE_READY);
                    break;
                case GO_ALTAR_OF_MOORABI:
                    if (GameObject* statue = instance->GetGameObject(_bridgeGUIDs[2]))
                        statue->SetGoState(GO_STATE_READY);
                    break;
            }

            if (type >= GO_ALTAR_OF_SLAD_RAN)
            {
                for (uint8 i = 0; i < 3; ++i)
                    if (GameObject* statue = instance->GetGameObject(_bridgeGUIDs[i]))
                        if (statue->GetGoState() != GO_STATE_READY)
                            return;
                _activateTimer = 1;
            }
        }

        bool SetBossState(uint32 type, EncounterState state) override
        {
            if (!InstanceScript::SetBossState(type, state))
            {
                if (state == DONE && (type == DATA_SLAD_RAN || type == DATA_MOORABI || type == DATA_DRAKKARI_COLOSSUS))
                    ++_keysInCount;
                return false;
            }

            if (state != DONE)
                return true;

            switch (type)
            {
                case DATA_SLAD_RAN:
                    if (GameObject* altar = instance->GetGameObject(_sladRanAltarGUID))
                        altar->RemoveGameObjectFlag(GO_FLAG_NOT_SELECTABLE);
                    break;
                case DATA_MOORABI:
                    if (GameObject* altar = instance->GetGameObject(_moorabiAltarGUID))
                        altar->RemoveGameObjectFlag(GO_FLAG_NOT_SELECTABLE);
                    break;
                case DATA_DRAKKARI_COLOSSUS:
                    if (GameObject* altar = instance->GetGameObject(_drakkariAltarGUID))
                        altar->RemoveGameObjectFlag(GO_FLAG_NOT_SELECTABLE);
                    break;
            }
            return true;
        }

        void OnUnitDeath(Unit* unit) override
        {
            if (!instance->IsHeroic() || !unit->EntryEquals(NPC_RUINS_DWELLER) || IsBossDone(DATA_ECK_THE_FEROCIOUS))
                return;

            if (Creature* dweller = unit->ToCreature())
                if (CreatureGroup* formation = dweller->GetFormation())
                {
                    scheduler.CancelAll();
                    scheduler.Schedule(1s, [this, dweller, formation](TaskContext /*context*/)
                    {
                        if (!formation->IsAnyMemberAlive())
                        {
                            if (dweller)
                                dweller->AI()->Talk(EMOTE_SUMMON_ECK);

                            instance->SummonCreature(NPC_ECK_THE_FEROCIOUS, { 1624.70f, 891.43f, 95.08f, 1.2f });
                        }
                    });
                }
        }

        void UpdateRhinoGroupPathing()
        {
            GameObject* collision = instance->GetGameObject(_bridgeGUIDs[4]);
            if (!collision || collision->GetGoState() != GO_STATE_ACTIVE_ALTERNATIVE)
                return;

            for (ObjectGuid const& guid : _rhinoGroupGUIDs)
            {
                Creature* creature = instance->GetCreature(guid);
                if (!creature)
                    continue;

                bool const ignorePathfinding = ShouldIgnorePathfinding(creature);
                if (ignorePathfinding == creature->HasUnitState(UNIT_STATE_IGNORE_PATHFINDING))
                    continue;

                if (ignorePathfinding)
                    creature->AddUnitState(UNIT_STATE_IGNORE_PATHFINDING);
                else
                    creature->ClearUnitState(UNIT_STATE_IGNORE_PATHFINDING);

                // Makes a chase or a return home already under way build a new path
                MotionMaster* motionMaster = creature->GetMotionMaster();
                MovementGeneratorType const movementType = motionMaster->GetCurrentMovementGeneratorType();
                if (movementType == CHASE_MOTION_TYPE || movementType == HOME_MOTION_TYPE)
                    motionMaster->propagateSpeedChange();
            }
        }

        void Update(uint32 diff) override
        {
            scheduler.Update(diff);
            UpdateRhinoGroupPathing();

            if (!_activateTimer)
                return;

            _activateTimer += diff;
            if (_activateTimer >= 5000)
            {
                _activateTimer = 0;
                for (uint8 i = 0; i < 5; ++i)
                    if (GameObject* go = instance->GetGameObject(_bridgeGUIDs[i]))
                        go->SetGoState(GO_STATE_ACTIVE_ALTERNATIVE);
            }
            if (GameObject* collision = instance->GetGameObject(_bridgeGUIDs[4]))
                if (collision->AI())
                    collision->AI()->SetData(0, 1);
        }
    };
};

void AddSC_instance_gundrak()
{
    new instance_gundrak();
}
