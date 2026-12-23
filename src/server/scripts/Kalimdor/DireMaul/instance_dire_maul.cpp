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

#include "CreatureScript.h"
#include "GameObject.h"
#include "InstanceMapScript.h"
#include "InstanceScript.h"
#include "dire_maul.h"

enum Misc
{
    // Immol'thar SmartAI data id
    DATA_PYLONS_OFF                 = 1,

    MAX_PERSISTENT_DATA             = TYPE_DREADSTEED + 1,
    ALL_PYLONS_OFF                  = 0x1F,
    NORTH_WING_GUARD_COUNT          = 5,
    LOOT_MODE_GORDOK_TRIBUTE_ALL    = 0x3F
};

ObjectData const creatureData[] =
{
    { NPC_IMMOL_THAR, DATA_IMMOLTHAR },
    { 0,              0              }
};

class instance_dire_maul : public InstanceMapScript
{
public:
    instance_dire_maul() : InstanceMapScript(DMScriptName, MAP_DIRE_MAUL) { }

    struct instance_dire_maul_InstanceMapScript : public InstanceScript
    {
        instance_dire_maul_InstanceMapScript(Map* map) : InstanceScript(map) { }

        void Initialize() override
        {
            SetHeaders(DataHeader);
            SetPersistentDataCount(MAX_PERSISTENT_DATA);
            LoadObjectData(creatureData, nullptr);
        }

        void OnCreatureCreate(Creature* creature) override
        {
            InstanceScript::OnCreatureCreate(creature);

            switch (creature->GetEntry())
            {
                case NPC_IMMOL_THAR:
                    if (GetPersistentData(TYPE_PYLONS_STATE) == ALL_PYLONS_OFF)
                        creature->RemoveUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
                    else
                        creature->SetUnitFlag(UNIT_FLAG_NON_ATTACKABLE);

                    break;
                case NPC_HIGHBORNE_SUMMONER:
                    if (GetPersistentData(TYPE_PYLONS_STATE) == ALL_PYLONS_OFF)
                        creature->DespawnOrUnsummon(5s);
                    else
                        creature->SetUnitFlag(UNIT_FLAG_NON_ATTACKABLE);

                    _highborneSummoners.push_back(creature->GetGUID());
                    break;
            }
        }

        void OnGameObjectCreate(GameObject* gameobject) override
        {
            switch (gameobject->GetEntry())
            {
                case GO_DIRE_MAUL_FORCE_FIELD:
                    if (GetPersistentData(TYPE_PYLONS_STATE) == ALL_PYLONS_OFF)
                        gameobject->SetGoState(GO_STATE_ACTIVE);

                    break;
                case GO_GORDOK_TRIBUTE:
                    // Each north wing guard killed removes one bonus loot group, down to the base loot
                    gameobject->SetLootMode(LOOT_MODE_GORDOK_TRIBUTE_ALL >> std::min<uint32>(GetPersistentData(TYPE_NORTH_WING_BOSSES), NORTH_WING_GUARD_COUNT));
                    break;
            }
        }

        void SetData(uint32 type, uint32 data) override
        {
            switch (type)
            {
                case TYPE_EAST_WING_PROGRESS:
                case TYPE_WEST_WING_PROGRESS:
                case TYPE_NORTH_WING_PROGRESS:
                case TYPE_DREADSTEED:
                    StorePersistentData(type, data);
                    break;
                case TYPE_NORTH_WING_BOSSES:
                    StorePersistentData(type, GetPersistentData(type) + 1);
                    break;
                case TYPE_PYLONS_STATE:
                {
                    if (GetPersistentData(type) & data)
                        return;

                    uint32 const pylonsState = GetPersistentData(type) | data;
                    StorePersistentData(type, pylonsState);
                    if (pylonsState == ALL_PYLONS_OFF)
                    {
                        if (Creature* immol = GetCreature(DATA_IMMOLTHAR))
                        {
                            immol->setActive(true);
                            immol->GetAI()->SetData(DATA_PYLONS_OFF, 1);
                            immol->RemoveUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
                        }

                        for (ObjectGuid const& guid : _highborneSummoners)
                            if (Creature* summoner = instance->GetCreature(guid))
                                summoner->RemoveUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
                    }
                    break;
                }
            }
        }

        uint32 GetData(uint32 type) const override
        {
            return GetPersistentData(type);
        }

        void ReadSaveDataMore(std::istringstream& /*data*/) override
        {
            // A ritual still running or failed when the instance unloaded can be started again
            uint32 const dreadsteedState = GetPersistentData(TYPE_DREADSTEED);
            if (dreadsteedState != SPECIAL && dreadsteedState != DONE)
                StorePersistentData(TYPE_DREADSTEED, NOT_STARTED);
        }

    private:
        std::vector<ObjectGuid> _highborneSummoners;
    };

    InstanceScript* GetInstanceScript(InstanceMap* map) const override
    {
        return new instance_dire_maul_InstanceMapScript(map);
    }
};

void AddSC_instance_dire_maul()
{
    new instance_dire_maul();
}
