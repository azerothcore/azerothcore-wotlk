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

#ifndef DEF_DIRE_MAUL_H
#define DEF_DIRE_MAUL_H

#include "CreatureAIImpl.h"

#define DataHeader "DML"

constexpr auto DMScriptName = "instance_dire_maul";

// TYPE_* values are the instance's persistent data slots; their order is the save format
enum DataTypes
{
    TYPE_EAST_WING_PROGRESS         = 0,
    TYPE_WEST_WING_PROGRESS         = 1,
    TYPE_PYLONS_STATE               = 2,
    TYPE_NORTH_WING_PROGRESS        = 3,
    TYPE_NORTH_WING_BOSSES          = 4,
    TYPE_DREADSTEED                 = 5,
    DATA_IMMOLTHAR                  = 6,
    DATA_ISALIEN                    = 32
};

enum GoIds
{
    GO_DIRE_MAUL_FORCE_FIELD        = 179503,
    GO_GORDOK_TRIBUTE               = 179564,
    GO_WARLOCK_RITUAL_CIRCLE        = 179668,
    GO_MOUNT_QUEST_SYMBOL_1         = 179669,
    GO_MOUNT_QUEST_SYMBOL_2         = 179670,
    GO_MOUNT_QUEST_SYMBOL_3         = 179671,
    GO_WHEEL_OF_THE_BLACK_MARCH     = 179672,
    GO_DOOMSDAY_CANDLE              = 179673,
    GO_BELL_OF_DETHMOORA            = 179674,
    GO_DREADSTEED_PORTAL            = 179681
};

enum NpcIds
{
    NPC_IMMOL_THAR                  = 11496,
    NPC_HIGHBORNE_SUMMONER          = 11466,
    NPC_JEEVEE                      = 14500,
    NPC_WARLOCK_MOUNT_RITUAL        = 14501,
    NPC_XOROTHIAN_DREADSTEED        = 14502
};

template <class AI, class T>
inline AI* GetDireMaulAI(T* obj)
{
    return GetInstanceAI<AI>(obj, DMScriptName);
}

#define RegisterDireMaulCreatureAI(ai_name) RegisterCreatureAIWithFactory(ai_name, GetDireMaulAI)

#endif
