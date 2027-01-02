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

#include "CellImpl.h"
#include "Chat.h"
#include "CommandScript.h"
#include "CreatureAI.h"
#include "CreatureGroups.h"
#include "DatabaseEnv.h"
#include "GameEventMgr.h"
#include "GameTime.h"
#include "GridNotifiers.h"
#include "GridNotifiersImpl.h"
#include "Language.h"
#include "LootMgr.h"
#include "MapMgr.h"
#include "ObjectMgr.h"
#include "Pet.h"
#include "Player.h"
#include "PoolMgr.h"
#include "RBAC.h"
#include "SpawnData.h"
#include "TargetedMovementGenerator.h"                      // for HandleNpcUnFollowCommand
#include "Transport.h"
#include "World.h"
#include "WorldConfig.h"
#include <string>
#include <unordered_set>

using namespace Acore::ChatCommands;

using CreatureSpawnId = Variant<Hyperlink<creature>, ObjectGuid::LowType>;
using CreatureEntry = Variant<Hyperlink<creature_entry>, uint32>;

struct NpcFlagText
{
    uint32 flag;
    int32 text;
};

#define NPCFLAG_COUNT   24

NpcFlagText const npcFlagTexts[NPCFLAG_COUNT] =
{
    { UNIT_NPC_FLAG_AUCTIONEER,         LANG_NPCINFO_AUCTIONEER         },
    { UNIT_NPC_FLAG_BANKER,             LANG_NPCINFO_BANKER             },
    { UNIT_NPC_FLAG_BATTLEMASTER,       LANG_NPCINFO_BATTLEMASTER       },
    { UNIT_NPC_FLAG_FLIGHTMASTER,       LANG_NPCINFO_FLIGHTMASTER       },
    { UNIT_NPC_FLAG_GOSSIP,             LANG_NPCINFO_GOSSIP             },
    { UNIT_NPC_FLAG_GUILD_BANKER,       LANG_NPCINFO_GUILD_BANKER       },
    { UNIT_NPC_FLAG_INNKEEPER,          LANG_NPCINFO_INNKEEPER          },
    { UNIT_NPC_FLAG_PETITIONER,         LANG_NPCINFO_PETITIONER         },
    { UNIT_NPC_FLAG_PLAYER_VEHICLE,     LANG_NPCINFO_PLAYER_VEHICLE     },
    { UNIT_NPC_FLAG_QUESTGIVER,         LANG_NPCINFO_QUESTGIVER         },
    { UNIT_NPC_FLAG_REPAIR,             LANG_NPCINFO_REPAIR             },
    { UNIT_NPC_FLAG_SPELLCLICK,         LANG_NPCINFO_SPELLCLICK         },
    { UNIT_NPC_FLAG_SPIRITGUIDE,        LANG_NPCINFO_SPIRITGUIDE        },
    { UNIT_NPC_FLAG_SPIRITHEALER,       LANG_NPCINFO_SPIRITHEALER       },
    { UNIT_NPC_FLAG_STABLEMASTER,       LANG_NPCINFO_STABLEMASTER       },
    { UNIT_NPC_FLAG_TABARDDESIGNER,     LANG_NPCINFO_TABARDDESIGNER     },
    { UNIT_NPC_FLAG_TRAINER,            LANG_NPCINFO_TRAINER            },
    { UNIT_NPC_FLAG_TRAINER_CLASS,      LANG_NPCINFO_TRAINER_CLASS      },
    { UNIT_NPC_FLAG_TRAINER_PROFESSION, LANG_NPCINFO_TRAINER_PROFESSION },
    { UNIT_NPC_FLAG_VENDOR,             LANG_NPCINFO_VENDOR             },
    { UNIT_NPC_FLAG_VENDOR_AMMO,        LANG_NPCINFO_VENDOR_AMMO        },
    { UNIT_NPC_FLAG_VENDOR_FOOD,        LANG_NPCINFO_VENDOR_FOOD        },
    { UNIT_NPC_FLAG_VENDOR_POISON,      LANG_NPCINFO_VENDOR_POISON      },
    { UNIT_NPC_FLAG_VENDOR_REAGENT,     LANG_NPCINFO_VENDOR_REAGENT     }
};

struct MechanicImmune
{
    uint32 flag;
    char const* text;
};

MechanicImmune const mechanicImmunes[MAX_MECHANIC] =
{
    { MECHANIC_NONE,            "MECHANIC_NONE"               },
    { MECHANIC_CHARM,           "MECHANIC_CHARM"              },
    { MECHANIC_DISORIENTED,     "MECHANIC_DISORIENTED"        },
    { MECHANIC_DISARM,          "MECHANIC_DISARM"             },
    { MECHANIC_DISTRACT,        "MECHANIC_DISTRACT"           },
    { MECHANIC_FEAR,            "MECHANIC_FEAR"               },
    { MECHANIC_GRIP,            "MECHANIC_GRIP"               },
    { MECHANIC_ROOT,            "MECHANIC_ROOT"               },
    { MECHANIC_SLOW_ATTACK,     "MECHANIC_SLOW_ATTACK"        },
    { MECHANIC_SILENCE,         "MECHANIC_SILENCE"            },
    { MECHANIC_SLEEP,           "MECHANIC_SLEEP"              },
    { MECHANIC_SNARE,           "MECHANIC_SNARE"              },
    { MECHANIC_STUN,            "MECHANIC_STUN"               },
    { MECHANIC_FREEZE,          "MECHANIC_FREEZE"             },
    { MECHANIC_KNOCKOUT,        "MECHANIC_KNOCKOUT"           },
    { MECHANIC_BLEED,           "MECHANIC_BLEED"              },
    { MECHANIC_BANDAGE,         "MECHANIC_BANDAGE"            },
    { MECHANIC_POLYMORPH,       "MECHANIC_POLYMORPH"          },
    { MECHANIC_BANISH,          "MECHANIC_BANISH"             },
    { MECHANIC_SHIELD,          "MECHANIC_SHIELD"             },
    { MECHANIC_SHACKLE,         "MECHANIC_SHACKLE"            },
    { MECHANIC_MOUNT,           "MECHANIC_MOUNT"              },
    { MECHANIC_INFECTED,        "MECHANIC_INFECTED"           },
    { MECHANIC_TURN,            "MECHANIC_TURN"               },
    { MECHANIC_HORROR,          "MECHANIC_HORROR"             },
    { MECHANIC_INVULNERABILITY, "MECHANIC_INVULNERABILITY"    },
    { MECHANIC_INTERRUPT,       "MECHANIC_INTERRUPT"          },
    { MECHANIC_DAZE,            "MECHANIC_DAZE"               },
    { MECHANIC_DISCOVERY,       "MECHANIC_DISCOVERY"          },
    { MECHANIC_IMMUNE_SHIELD,   "MECHANIC_IMMUNE_SHIELD"      },
    { MECHANIC_SAPPED,          "MECHANIC_SAPPED"             },
    { MECHANIC_ENRAGED,         "MECHANIC_ENRAGED"            },
};

struct SpellSchoolImmune
{
    uint32 flag;
    char const* text;
};

SpellSchoolImmune const spellSchoolImmunes[MAX_SPELL_SCHOOL] =
{
    { SPELL_SCHOOL_NORMAL, "SPELL_SCHOOL_NORMAL" },
    { SPELL_SCHOOL_HOLY,   "SPELL_SCHOOL_HOLY"   },
    { SPELL_SCHOOL_FIRE,   "SPELL_SCHOOL_FIRE"   },
    { SPELL_SCHOOL_NATURE, "SPELL_SCHOOL_NATURE" },
    { SPELL_SCHOOL_FROST,  "SPELL_SCHOOL_FROST"  },
    { SPELL_SCHOOL_SHADOW, "SPELL_SCHOOL_SHADOW" },
    { SPELL_SCHOOL_ARCANE, "SPELL_SCHOOL_ARCANE" },
};

class npc_commandscript : public CommandScript
{
public:
    npc_commandscript() : CommandScript("npc_commandscript") { }

    ChatCommandTable GetCommands() const override
    {
        static ChatCommandTable npcAddCommandTable =
        {
            { "formation",      HandleNpcAddFormationCommand,      rbac::RBAC_PERM_COMMAND_NPC_ADD_FORMATION, Console::No },
            { "item",           HandleNpcAddVendorItemCommand,     rbac::RBAC_PERM_COMMAND_NPC_ADD_ITEM,      Console::No },
            { "move",           HandleNpcAddMoveCommand,           rbac::RBAC_PERM_COMMAND_NPC_ADD_MOVE,      Console::No },
            { "temp",           HandleNpcAddTempSpawnCommand,      rbac::RBAC_PERM_COMMAND_NPC_ADD_TEMP,      Console::No },
            { "",               HandleNpcAddCommand,               rbac::RBAC_PERM_COMMAND_NPC_ADD,           Console::No }
        };
        static ChatCommandTable npcDeleteCommandTable =
        {
            { "item",           HandleNpcDeleteVendorItemCommand,  rbac::RBAC_PERM_COMMAND_NPC_DELETE_ITEM,   Console::No },
            { "",               HandleNpcDeleteCommand,            rbac::RBAC_PERM_COMMAND_NPC_DELETE,        Console::No }
        };
        static ChatCommandTable npcFollowCommandTable =
        {
            { "stop",           HandleNpcUnFollowCommand,          rbac::RBAC_PERM_COMMAND_NPC_FOLLOW_STOP,   Console::No },
            { "",               HandleNpcFollowCommand,            rbac::RBAC_PERM_COMMAND_NPC_FOLLOW,        Console::No }
        };

        static ChatCommandTable npcFactionCommandTable =
        {
            { "permanent",      HandleNpcSetFactionIdCommand,      rbac::RBAC_PERM_COMMAND_NPC_SET_FACTIONID, Console::No },
            { "temp",           HandleNpcSetFactionTempIdCommand,  rbac::RBAC_PERM_COMMAND_NPC_SET_FACTIONID, Console::No },
            { "original",       HandleNpcSetOriginalFaction,       rbac::RBAC_PERM_COMMAND_NPC_SET_FACTIONID, Console::No }
        };

        static ChatCommandTable npcSetCommandTable =
        {
            { "allowmove",      HandleNpcSetAllowMovementCommand,  rbac::RBAC_PERM_COMMAND_NPC_SET_ALLOWMOVE, Console::No },
            { "entry",          HandleNpcSetEntryCommand,          rbac::RBAC_PERM_COMMAND_NPC_SET_ENTRY,     Console::No },
            { "faction",        npcFactionCommandTable},
            { "flag",           HandleNpcSetFlagCommand,           rbac::RBAC_PERM_COMMAND_NPC_SET_FLAG,      Console::No },
            { "level",          HandleNpcSetLevelCommand,          rbac::RBAC_PERM_COMMAND_NPC_SET_LEVEL,     Console::No },
            { "link",           HandleNpcSetLinkCommand,           rbac::RBAC_PERM_COMMAND_NPC_SET_LINK,      Console::No },
            { "model",          HandleNpcSetModelCommand,          rbac::RBAC_PERM_COMMAND_NPC_SET_MODEL,     Console::No },
            { "movetype",       HandleNpcSetMoveTypeCommand,       rbac::RBAC_PERM_COMMAND_NPC_SET_MOVETYPE,  Console::No },
            { "phase",          HandleNpcSetPhaseCommand,          rbac::RBAC_PERM_COMMAND_NPC_SET_PHASE,     Console::No },
            { "wanderdistance", HandleNpcSetWanderDistanceCommand, rbac::RBAC_PERM_COMMAND_NPC_SET_SPAWNDIST, Console::No },
            { "spawntime",      HandleNpcSetSpawnTimeCommand,      rbac::RBAC_PERM_COMMAND_NPC_SET_SPAWNTIME, Console::No },
            { "data",           HandleNpcSetDataCommand,           rbac::RBAC_PERM_COMMAND_NPC_SET_DATA,      Console::No }
        };
        static ChatCommandTable npcCommandTable =
        {
            { "info",           HandleNpcInfoCommand,              rbac::RBAC_PERM_COMMAND_NPC_INFO,          Console::No },
            { "guid",           HandleNpcGuidCommand,              rbac::RBAC_PERM_COMMAND_NPC_INFO,          Console::No },
            { "near",           HandleNpcNearCommand,              rbac::RBAC_PERM_COMMAND_NPC_NEAR,          Console::No },
            { "move",           HandleNpcMoveCommand,              rbac::RBAC_PERM_COMMAND_NPC_MOVE,          Console::No },
            { "playemote",      HandleNpcPlayEmoteCommand,         rbac::RBAC_PERM_COMMAND_NPC_PLAYEMOTE,     Console::No },
            { "say",            HandleNpcSayCommand,               rbac::RBAC_PERM_COMMAND_NPC_SAY,           Console::No },
            { "textemote",      HandleNpcTextEmoteCommand,         rbac::RBAC_PERM_COMMAND_NPC_TEXTEMOTE,     Console::No },
            { "whisper",        HandleNpcWhisperCommand,           rbac::RBAC_PERM_COMMAND_NPC_WHISPER,       Console::No },
            { "yell",           HandleNpcYellCommand,              rbac::RBAC_PERM_COMMAND_NPC_YELL,          Console::No },
            { "tame",           HandleNpcTameCommand,              rbac::RBAC_PERM_COMMAND_NPC_TAME,          Console::No },
            { "do",             HandleNpcDoActionCommand,          rbac::RBAC_PERM_COMMAND_NPC_EVADE,         Console::No },
            { "add",            npcAddCommandTable },
            { "delete",         npcDeleteCommandTable },
            { "follow",         npcFollowCommandTable },
            { "load",           HandleNpcLoadCommand,              rbac::RBAC_PERM_COMMAND_NPC_LOAD,          Console::Yes },
            { "set",            npcSetCommandTable },
            { "showloot",       HandleNpcShowLootCommand,          rbac::RBAC_PERM_COMMAND_NPC_SHOWLOOT,      Console::No },
            { "spawngroup",     HandleNpcSpawnGroupCommand,        rbac::RBAC_PERM_COMMAND_NPC_SPAWNGROUP,    Console::No },
            { "despawngroup",   HandleNpcDespawnGroupCommand,      rbac::RBAC_PERM_COMMAND_NPC_DESPAWNGROUP,  Console::No }
        };
        static ChatCommandTable commandTable =
        {
            { "npc", npcCommandTable }
        };
        return commandTable;
    }

    //add spawn of creature
    static bool HandleNpcAddCommand(ChatHandler* handler, CreatureEntry id)
    {
        if (!sObjectMgr->GetCreatureTemplate(id))
            return false;

        Player* chr = handler->GetSession()->GetPlayer();
        float x = chr->GetPositionX();
        float y = chr->GetPositionY();
        float z = chr->GetPositionZ();
        float o = chr->GetOrientation();
        Map* map = chr->GetMap();

        if (Transport* tt = chr->GetTransport())
            if (MotionTransport* trans = tt->ToMotionTransport())
            {
                ObjectGuid::LowType guid = sObjectMgr->GenerateCreatureSpawnId();
                CreatureData& data = sObjectMgr->NewOrExistCreatureData(guid);
                data.id = id;
                data.phaseMask = chr->GetPhaseMaskForSpawn();
                data.posX = chr->GetTransOffsetX();
                data.posY = chr->GetTransOffsetY();
                data.posZ = chr->GetTransOffsetZ();
                data.orientation = chr->GetTransOffsetO();

                if (Creature* creature = trans->CreateNPCPassenger(guid, &data))
                {
                    creature->SaveToDB(trans->GetGOInfo()->moTransport.mapID, 1 << map->GetSpawnMode(), chr->GetPhaseMaskForSpawn());
                    sObjectMgr->AddCreatureToGrid(guid, &data);
                }
                return true;
            }

        Creature* creature = new Creature();
        if (!creature->Create(map->GenerateLowGuid<HighGuid::Unit>(), map, chr->GetPhaseMaskForSpawn(), id, 0, x, y, z, o))
        {
            delete creature;
            return false;
        }

        creature->SaveToDB(map->GetId(), (1 << map->GetSpawnMode()), chr->GetPhaseMaskForSpawn());

        ObjectGuid::LowType spawnId = creature->GetSpawnId();

        // To call _LoadGoods(); _LoadQuests(); CreateTrainerSpells()
        // current "creature" variable is deleted and created fresh new, otherwise old values might trigger asserts or cause undefined behavior
        creature->CleanupsBeforeDelete();
        delete creature;
        creature = new Creature();
        if (!creature->LoadCreatureFromDB(spawnId, map, true, true))
        {
            delete creature;
            return false;
        }

        sObjectMgr->AddCreatureToGrid(spawnId, sObjectMgr->GetCreatureData(spawnId));
        return true;
    }

    static bool HandleNpcLoadCommand(ChatHandler* handler, CreatureSpawnId spawnId)
    {
        if (!spawnId)
            return false;

        if (sObjectMgr->GetCreatureData(spawnId))
        {
            handler->SendErrorMessage("Creature spawn {} is already loaded.", uint32(spawnId));
            return false;
        }

        CreatureData const* data = sObjectMgr->LoadCreatureDataFromDB(spawnId);
        if (!data)
        {
            handler->SendErrorMessage("Creature spawn {} not found in the database.", uint32(spawnId));
            return false;
        }

        if (sPoolMgr->IsPartOfAPool<Creature>(spawnId))
        {
            handler->SendErrorMessage("Creature spawn {} is part of a pool and cannot be manually loaded.", uint32(spawnId));
            return false;
        }

        QueryResult eventResult = WorldDatabase.Query("SELECT guid FROM game_event_creature WHERE guid = {}", uint32(spawnId));
        if (eventResult)
        {
            handler->SendErrorMessage("Creature spawn {} is managed by the game event system and cannot be manually loaded.", uint32(spawnId));
            return false;
        }

        Map* map = sMapMgr->FindBaseNonInstanceMap(data->mapid);
        if (!map)
        {
            handler->SendErrorMessage("Creature spawn {} is on a non-continent map (ID: {}). Only continent maps are supported.", uint32(spawnId), data->mapid);
            return false;
        }

        Creature* creature = new Creature();
        if (!creature->LoadCreatureFromDB(spawnId, map, true, true))
        {
            delete creature;
            handler->SendErrorMessage("Failed to load creature spawn {}.", uint32(spawnId));
            return false;
        }

        sObjectMgr->AddCreatureToGrid(spawnId, data);
        handler->PSendSysMessage("Creature spawn {} loaded successfully.", uint32(spawnId));
        return true;
    }

    //add item in vendorlist
    static bool HandleNpcAddVendorItemCommand(ChatHandler* handler, ItemTemplate const* item, Optional<uint32> mc, Optional<uint32> it, Optional<uint32> ec, Optional<bool> addMulti)
    {
        if (!item)
        {
            handler->SendErrorMessage(LANG_COMMAND_NEEDITEMSEND);
            return false;
        }

        Creature* vendor = handler->getSelectedCreature();
        if (!vendor)
        {
            handler->SendErrorMessage(LANG_SELECT_CREATURE);
            return false;
        }

        uint32 itemId = item->ItemId;
        uint32 maxcount = mc.value_or(0);
        uint32 incrtime = it.value_or(0);
        uint32 extendedcost = ec.value_or(0);
        uint32 vendor_entry = addMulti.value_or(false) ? handler->GetSession()->GetCurrentVendor() : vendor->GetEntry();

        if (!sObjectMgr->IsVendorItemValid(vendor_entry, itemId, maxcount, incrtime, extendedcost, handler->GetSession()->GetPlayer()))
        {
            handler->SetSentErrorMessage(true);
            return false;
        }

        sObjectMgr->AddVendorItem(vendor_entry, itemId, maxcount, incrtime, extendedcost);

        handler->PSendSysMessage(LANG_ITEM_ADDED_TO_LIST, itemId, item->Name1, maxcount, incrtime, extendedcost);
        return true;
    }

    //add move for creature
    static bool HandleNpcAddMoveCommand(ChatHandler* handler, CreatureSpawnId lowGuid)
    {
        // attempt check creature existence by DB data
        CreatureData const* data = sObjectMgr->GetCreatureData(lowGuid);
        if (!data)
        {
            handler->SendErrorMessage(LANG_COMMAND_CREATGUIDNOTFOUND, uint32(lowGuid));
            return false;
        }

        // Update movement type
        WorldDatabasePreparedStatement* stmt = WorldDatabase.GetPreparedStatement(WORLD_UPD_CREATURE_MOVEMENT_TYPE);
        stmt->SetData(0, uint8(WAYPOINT_MOTION_TYPE));
        stmt->SetData(1, uint32(lowGuid));
        WorldDatabase.Execute(stmt);

        handler->SendSysMessage(LANG_WAYPOINT_ADDED);

        return true;
    }

    static bool HandleNpcSetAllowMovementCommand(ChatHandler* handler)
    {
        if (sWorld->getAllowMovement())
        {
            sWorld->SetAllowMovement(false);
            handler->SendSysMessage(LANG_CREATURE_MOVE_DISABLED);
        }
        else
        {
            sWorld->SetAllowMovement(true);
            handler->SendSysMessage(LANG_CREATURE_MOVE_ENABLED);
        }
        return true;
    }

    static bool HandleNpcSetEntryCommand(ChatHandler* handler, CreatureEntry newEntryNum)
    {
        if (!newEntryNum)
            return false;

        Unit* unit = handler->getSelectedUnit();
        if (!unit || !unit->IsCreature())
        {
            handler->SendErrorMessage(LANG_SELECT_CREATURE);
            return false;
        }
        Creature* creature = unit->ToCreature();
        if (creature->UpdateEntry(newEntryNum))
            handler->SendSysMessage(LANG_DONE);
        else
            handler->SendSysMessage(LANG_ERROR);
        return true;
    }

    //change level of creature or pet
    static bool HandleNpcSetLevelCommand(ChatHandler* handler, uint8 lvl)
    {
        if (lvl < 1 || lvl > sWorld->getIntConfig(CONFIG_MAX_PLAYER_LEVEL) + 3)
        {
            handler->SendErrorMessage(LANG_BAD_VALUE);
            return false;
        }

        Creature* creature = handler->getSelectedCreature();
        if (!creature || creature->IsPet())
        {
            handler->SendErrorMessage(LANG_SELECT_CREATURE);
            return false;
        }

        creature->SetMaxHealth(100 + 30*lvl);
        creature->SetHealth(100 + 30*lvl);
        creature->SetLevel(lvl);
        creature->SaveToDB();

        return true;
    }

    static bool HandleNpcDeleteCommand(ChatHandler* handler, Optional<ObjectGuid::LowType> lowGuid)
    {
        Creature* creature;
        if (lowGuid.has_value())
            creature = handler->GetCreatureFromPlayerMapByDbGuid(*lowGuid);
        else
            creature = handler->getSelectedCreature();

        if (!creature || creature->IsPet() || creature->IsTotem())
        {
            handler->SendErrorMessage(LANG_SELECT_CREATURE);
            return false;
        }

        // Delete the creature
        creature->CombatStop();
        creature->DeleteFromDB();
        creature->AddObjectToRemoveList();

        handler->SendSysMessage(LANG_COMMAND_DELCREATMESSAGE);

        return true;
    }

    //del item from vendor list
    static bool HandleNpcDeleteVendorItemCommand(ChatHandler* handler, ItemTemplate const* item, Optional<bool> addMulti)
    {
        Creature* vendor = handler->getSelectedCreature();
        if (!vendor || !vendor->IsVendor())
        {
            handler->SendErrorMessage(LANG_COMMAND_VENDORSELECTION);
            return false;
        }

        if (!item)
        {
            handler->SendErrorMessage(LANG_COMMAND_NEEDITEMSEND);
            return false;
        }

        uint32 itemId = item->ItemId;
        if (!sObjectMgr->RemoveVendorItem(addMulti.value_or(false) ? handler->GetSession()->GetCurrentVendor() : vendor->GetEntry(), itemId))
        {
            handler->SendErrorMessage(LANG_ITEM_NOT_IN_LIST, itemId);
            return false;
        }

        handler->PSendSysMessage(LANG_ITEM_DELETED_FROM_LIST, itemId, item->Name1);
        return true;
    }

    //set faction of creature
    static bool HandleNpcSetFactionIdCommand(ChatHandler* handler, uint32 factionId)
    {
        if (!sFactionTemplateStore.LookupEntry(factionId))
        {
            handler->SendErrorMessage(LANG_WRONG_FACTION, factionId);
            return false;
        }

        Creature* creature = handler->getSelectedCreature();

        if (!creature)
        {
            handler->SendErrorMessage(LANG_SELECT_CREATURE);
            return false;
        }

        creature->SetFaction(factionId);

        // Faction is set in creature_template - not inside creature

        // Update in memory..
        if (CreatureTemplate const* cinfo = creature->GetCreatureTemplate())
            const_cast<CreatureTemplate*>(cinfo)->faction = factionId;

        // ..and DB
        WorldDatabasePreparedStatement* stmt = WorldDatabase.GetPreparedStatement(WORLD_UPD_CREATURE_FACTION);

        stmt->SetData(0, uint16(factionId));
        stmt->SetData(1, creature->GetEntry());

        WorldDatabase.Execute(stmt);

        return true;
    }

    //set tempfaction for creature
    static bool HandleNpcSetFactionTempIdCommand(ChatHandler* handler, uint32 tempfaction)
    {
        Player* player = handler->GetSession()->GetPlayer();
        Unit* unit = player->GetSelectedUnit();

        if (!unit)
            return false;

        Creature* creature = unit->ToCreature();

        if (!creature)
            return false;

        creature->SetFaction(tempfaction);

        return true;
    }

    //set orginal faction for npc
    static bool HandleNpcSetOriginalFaction(ChatHandler* handler)
    {
        Player* player = handler->GetSession()->GetPlayer();

        if (!player)
            return false;

        if (!player->GetSelectedUnit())
            return false;

        Creature* creature = player->GetSelectedUnit()->ToCreature();

        if (!creature)
            return false;

        creature->RestoreFaction();

        return true;
    }

    //set npcflag of creature
    static bool HandleNpcSetFlagCommand(ChatHandler* handler, uint32 npcFlags)
    {
        Creature* creature = handler->getSelectedCreature();

        if (!creature)
        {
            handler->SendErrorMessage(LANG_SELECT_CREATURE);
            return false;
        }

        creature->ReplaceAllNpcFlags(NPCFlags(npcFlags));

        WorldDatabasePreparedStatement* stmt = WorldDatabase.GetPreparedStatement(WORLD_UPD_CREATURE_NPCFLAG);

        stmt->SetData(0, NPCFlags(npcFlags));
        stmt->SetData(1, creature->GetEntry());

        WorldDatabase.Execute(stmt);

        handler->SendSysMessage(LANG_VALUE_SAVED_REJOIN);

        return true;
    }

    //set data of creature for testing scripting
    static bool HandleNpcSetDataCommand(ChatHandler* handler, uint32 data_1, uint32 data_2)
    {
        Creature* creature = handler->getSelectedCreature();

        if (!creature)
        {
            handler->SendErrorMessage(LANG_SELECT_CREATURE);
            return false;
        }

        creature->AI()->SetData(data_1, data_2);
        std::string AIorScript = !creature->GetAIName().empty() ? "AI type: " + creature->GetAIName() : (!creature->GetScriptName().empty() ? "Script Name: " + creature->GetScriptName() : "No AI or Script Name Set");
        handler->PSendSysMessage(LANG_NPC_SETDATA, creature->GetGUID().ToString(), creature->GetEntry(), creature->GetName(), data_1, data_2, AIorScript);
        return true;
    }

    //npc follow handling
    static bool HandleNpcFollowCommand(ChatHandler* handler)
    {
        Player* player = handler->GetSession()->GetPlayer();
        Creature* creature = handler->getSelectedCreature();

        if (!creature)
        {
            handler->SendErrorMessage(LANG_SELECT_CREATURE);
            return false;
        }

        // Follow player - Using pet's default dist and angle
        creature->GetMotionMaster()->MoveFollow(player, PET_FOLLOW_DIST, creature->GetFollowAngle());

        handler->PSendSysMessage(LANG_CREATURE_FOLLOW_YOU_NOW, creature->GetName());
        return true;
    }

    static bool HandleNpcInfoCommand(ChatHandler* handler, Optional<CreatureSpawnId> spawnIdArg)
    {
        Creature* target = handler->getSelectedCreature();
        ObjectGuid::LowType lowGuid = 0;

        if (spawnIdArg)
            lowGuid = *spawnIdArg;

        if (!target && lowGuid)
            target = handler->GetCreatureFromPlayerMapByDbGuid(lowGuid);

        if (target)
            return HandleNpcInfoCommandShowCreature(handler, target);

        if (!lowGuid)
        {
            handler->SendErrorMessage(LANG_SELECT_CREATURE);
            return false;
        }

        CreatureData const* cData = sObjectMgr->GetCreatureData(lowGuid);
        if (!cData)
            cData = sObjectMgr->LoadCreatureDataFromDB(lowGuid);
        if (cData)
            return HandleNpcInfoCommandShowFromDB(handler, lowGuid, cData);

        handler->SendErrorMessage(LANG_COMMAND_CREATGUIDNOTFOUND, lowGuid);
        return false;
    }

    // Every entry the spawn point can spawn as, for the "of (...)" part of LANG_NPCINFO_CHAR
    static std::string GetSpawnEntriesString(ObjectGuid::LowType spawnId, CreatureData const* cData,
        uint32 defaultEntry)
    {
        std::string result;
        auto add = [&result](uint32 entry)
        {
            if (!result.empty())
                result += ", ";

            result += std::to_string(entry);
        };

        // A spawn group that sets entries replaces the spawn's own list
        SpawnGroupRollData const* roll =
            cData ? sObjectMgr->GetSpawnGroupRollData(cData->spawnGroupId, SPAWN_TYPE_CREATURE) : nullptr;
        if (roll && !roll->entries.empty())
            for (SpawnGroupEntryLimit const& limit : roll->entries)
                add(limit.entry);
        else if (SpawnEntryList const* entries = sObjectMgr->GetSpawnEntries(SPAWN_TYPE_CREATURE, spawnId))
            for (SpawnEntryChoice const& choice : *entries)
                add(choice.entry);
        else
            add(defaultEntry);

        return result;
    }

    static bool HandleNpcInfoCommandShowCreature(ChatHandler* handler, Creature* target)
    {
        CreatureTemplate const* cInfo = target->GetCreatureTemplate();
        uint32 faction = target->GetFaction();
        uint32 npcflags = target->GetNpcFlags();
        uint64 mechanicImmuneMask = 0;
        uint32 spellSchoolImmuneMask = 0;

        if (CreatureImmunities const* immunities = sSpellMgr->GetCreatureImmunities(cInfo->CreatureImmunitiesId))
        {
            mechanicImmuneMask = immunities->Mechanic.to_ullong();
            for (std::size_t j = 0; j < immunities->School.size(); ++j)
                if (immunities->School[j])
                    spellSchoolImmuneMask |= (1u << j);
        }

        uint32 displayid = target->GetDisplayId();
        uint32 nativeid = target->GetNativeDisplayId();
        uint32 entry = target->GetEntry();
        CreatureData const* cData = target->GetCreatureData();
        std::string spawnEntries = GetSpawnEntriesString(target->GetSpawnId(), cData, cData ? cData->id : entry);

        int64 curRespawnDelay = target->GetRespawnTimeEx() - GameTime::GetGameTime().count();
        if (curRespawnDelay < 0)
            curRespawnDelay = 0;

        std::string curRespawnDelayStr = secsToTimeString(uint64(curRespawnDelay), true);
        std::string defRespawnDelayStr = secsToTimeString(target->GetRespawnDelay(), true);

        handler->PSendSysMessage(LANG_NPCINFO_CHAR, target->GetSpawnId(), target->GetGUID().ToString(), entry,
            spawnEntries, displayid, nativeid, faction, npcflags);
        handler->PSendSysMessage(LANG_NPCINFO_LEVEL, target->GetLevel());
        handler->PSendSysMessage(LANG_NPCINFO_EQUIPMENT, target->GetCurrentEquipmentId(), target->GetOriginalEquipmentId());
        handler->PSendSysMessage(LANG_NPCINFO_HEALTH, target->GetCreateHealth(), target->GetMaxHealth(), target->GetHealth());
        handler->PSendSysMessage(LANG_NPCINFO_FLAGS, target->GetUnitFlags(), target->GetUnitFlags2(), target->GetDynamicFlags(), target->GetFaction());
        handler->PSendSysMessage(LANG_COMMAND_RAWPAWNTIMES, defRespawnDelayStr, curRespawnDelayStr);
        handler->PSendSysMessage(LANG_NPCINFO_LOOT,  cInfo->lootid, cInfo->pickpocketLootId, cInfo->SkinLootId);
        handler->PSendSysMessage(LANG_NPCINFO_DUNGEON_ID, target->GetInstanceId());
        handler->PSendSysMessage(LANG_NPCINFO_PHASEMASK, target->GetPhaseMask());
        handler->PSendSysMessage(LANG_NPCINFO_ARMOR, target->GetArmor());
        handler->PSendSysMessage(LANG_NPCINFO_POSITION, float(target->GetPositionX()), float(target->GetPositionY()), float(target->GetPositionZ()));
        handler->PSendSysMessage(LANG_NPCINFO_AIINFO, target->GetAIName(), target->GetScriptName());

        // Pets have no creature data, and a runtime GUID that can match another creature's spawn id
        if (cData)
            sGameEventMgr->SendSpawnEvents(handler, sGameEventMgr->GetSpawnEvents(SPAWN_TYPE_CREATURE, { target->GetSpawnId() }), false);

        for (auto npcFlagText : npcFlagTexts)
            if (npcflags & npcFlagText.flag)
                handler->PSendSysMessage(npcFlagText.text, npcFlagText.flag);

        handler->PSendSysMessage(LANG_NPCINFO_MECHANIC_IMMUNE, Acore::StringFormat("0x{:X}", mechanicImmuneMask).c_str());
        for (uint8 i = 1; i < MAX_MECHANIC; ++i)
            if (mechanicImmuneMask & (1ULL << i))
                handler->PSendSysMessage(mechanicImmunes[i].text, mechanicImmunes[i].flag);

        handler->PSendSysMessage(LANG_NPCINFO_SPELL_SCHOOL_IMMUNE, spellSchoolImmuneMask);
        for (auto spellSchoolImmune : spellSchoolImmunes)
            if (spellSchoolImmuneMask & (1 << spellSchoolImmune.flag))
                handler->PSendSysMessage(spellSchoolImmune.text, spellSchoolImmune.flag);

        return true;
    }

    static bool HandleNpcInfoCommandShowFromDB(ChatHandler* handler, ObjectGuid::LowType lowGuid, CreatureData const* cData)
    {
        CreatureTemplate const* cInfo = sObjectMgr->GetCreatureTemplate(cData->id);
        if (!cInfo)
        {
            handler->SendErrorMessage(LANG_COMMAND_CREATGUIDNOTFOUND, lowGuid);
            return false;
        }

        handler->PSendSysMessage("(Not in world - showing DB data)");
        uint32 scriptId = cData->ScriptId ? cData->ScriptId : cInfo->ScriptID;
        handler->PSendSysMessage(LANG_NPCINFO_CHAR, lowGuid, ObjectGuid::Create<HighGuid::Unit>(cData->id, lowGuid).ToString(), cData->id,
            GetSpawnEntriesString(lowGuid, cData, cData->id), cData->displayid, cData->displayid, cInfo->faction,
            cData->npcflag);
        handler->PSendSysMessage(LANG_NPCINFO_PHASEMASK, cData->phaseMask);
        handler->PSendSysMessage(LANG_NPCINFO_POSITION, cData->posX, cData->posY, cData->posZ);
        handler->PSendSysMessage("Map: {} Spawn time: {}s", cData->mapid,
            cData->spawntimesecs);
        handler->PSendSysMessage(LANG_NPCINFO_EQUIPMENT, cData->equipmentId, cData->equipmentId);
        handler->PSendSysMessage(LANG_NPCINFO_AIINFO, cInfo->AIName,
            sObjectMgr->GetScriptName(scriptId));
        sGameEventMgr->SendSpawnEvents(handler, sGameEventMgr->GetSpawnEvents(SPAWN_TYPE_CREATURE, { lowGuid }), false);
        return true;
    }

    static bool HandleNpcGuidCommand(ChatHandler* handler)
    {
        Creature* target = handler->getSelectedCreature();

        if (!target)
        {
            handler->SendErrorMessage(LANG_SELECT_CREATURE);
            return false;
        }

        uint32 faction = target->GetFaction();
        uint32 npcflags = target->GetNpcFlags();
        uint32 displayid = target->GetDisplayId();
        uint32 nativeid = target->GetNativeDisplayId();
        uint32 entry = target->GetEntry();
        CreatureData const* cData = target->GetCreatureData();
        std::string spawnEntries = GetSpawnEntriesString(target->GetSpawnId(), cData, cData ? cData->id : entry);

        handler->PSendSysMessage(LANG_NPCINFO_CHAR, target->GetSpawnId(), target->GetGUID().ToString(), entry,
            spawnEntries, displayid, nativeid, faction, npcflags);

        return true;
    }

    static bool HandleNpcNearCommand(ChatHandler* handler, Optional<float> dist)
    {
        float distance = dist.value_or(10.0f);
        uint32 count = 0;

        Player* player = handler->GetSession()->GetPlayer();

        // Grid search - finds all creatures including temporary spawns
        std::list<Creature*> creatures;
        Acore::AllWorldObjectsInRange check(player, distance);
        Acore::CreatureListSearcher<Acore::AllWorldObjectsInRange> searcher(player, creatures, check);
        Cell::VisitObjects(player, searcher, distance);

        std::unordered_set<ObjectGuid::LowType> gridSpawnIds;

        for (Creature* creature : creatures)
        {
            CreatureTemplate const* creatureTemplate = sObjectMgr->GetCreatureTemplate(creature->GetEntry());
            if (!creatureTemplate)
                continue;

            handler->PSendSysMessage(LANG_CREATURE_LIST_CHAT, creature->GetSpawnId(), creature->GetEntry(),
                creature->GetSpawnId(), creatureTemplate->Name,
                creature->GetPositionX(), creature->GetPositionY(), creature->GetPositionZ(),
                creature->GetMapId(), "", "");

            if (creature->GetSpawnId())
                gridSpawnIds.insert(creature->GetSpawnId());
            ++count;
        }

        if (count > 0 && distance <= SIZE_OF_GRIDS)
        {
            handler->PSendSysMessage(LANG_COMMAND_NEAR_NPC_MESSAGE, distance, count);
            return true;
        }

        // Fallback to DB query
        WorldDatabasePreparedStatement* stmt = WorldDatabase.GetPreparedStatement(WORLD_SEL_CREATURE_NEAREST);
        stmt->SetData(0, player->GetPositionX());
        stmt->SetData(1, player->GetPositionY());
        stmt->SetData(2, player->GetPositionZ());
        stmt->SetData(3, player->GetMapId());
        stmt->SetData(4, player->GetPositionX());
        stmt->SetData(5, player->GetPositionY());
        stmt->SetData(6, player->GetPositionZ());
        stmt->SetData(7, distance * distance);
        stmt->SetData(8, player->GetPhaseMask());
        PreparedQueryResult result = WorldDatabase.Query(stmt);

        if (result)
        {
            do
            {
                Field* fields = result->Fetch();
                ObjectGuid::LowType guid = fields[0].Get<uint32>();

                // Skip entries already emitted via grid search
                if (gridSpawnIds.count(guid))
                    continue;

                uint32 entry = fields[1].Get<uint32>();
                float x = fields[2].Get<float>();
                float y = fields[3].Get<float>();
                float z = fields[4].Get<float>();
                uint16 mapId = fields[5].Get<uint16>();

                CreatureTemplate const* creatureTemplate = sObjectMgr->GetCreatureTemplate(entry);
                if (!creatureTemplate)
                    continue;

                handler->PSendSysMessage(LANG_CREATURE_LIST_CHAT, guid, entry, guid, creatureTemplate->Name, x, y, z, mapId, "", "");

                ++count;
            } while (result->NextRow());
        }

        handler->PSendSysMessage(LANG_COMMAND_NEAR_NPC_MESSAGE, distance, count);

        return true;
    }

    //move selected creature
    static bool HandleNpcMoveCommand(ChatHandler* handler, Optional<ObjectGuid::LowType> guid)
    {
        Creature* creature;
        if (guid.has_value())
            creature = handler->GetCreatureFromPlayerMapByDbGuid(*guid);
        else
            creature = handler->getSelectedCreature();

        if (!creature)
            return false;

        ObjectGuid::LowType lowGuid;
        if (guid.has_value())
            lowGuid = *guid;
        else
            lowGuid = creature->GetSpawnId();

        CreatureData const* data = sObjectMgr->GetCreatureData(lowGuid);
        if (!data)
        {
            handler->SendErrorMessage(LANG_COMMAND_CREATGUIDNOTFOUND, lowGuid);
            return false;
        }

        if (handler->GetSession()->GetPlayer()->GetMapId() != data->mapid)
        {
            handler->SendErrorMessage(LANG_COMMAND_CREATUREATSAMEMAP, lowGuid);
            return false;
        }

        float x = handler->GetSession()->GetPlayer()->GetPositionX();
        float y = handler->GetSession()->GetPlayer()->GetPositionY();
        float z = handler->GetSession()->GetPlayer()->GetPositionZ();
        float o = handler->GetSession()->GetPlayer()->GetOrientation();

        if (creature)
        {
            if (CreatureData const* data = sObjectMgr->GetCreatureData(creature->GetSpawnId()))
            {
                const_cast<CreatureData*>(data)->posX = x;
                const_cast<CreatureData*>(data)->posY = y;
                const_cast<CreatureData*>(data)->posZ = z;
                const_cast<CreatureData*>(data)->orientation = o;
            }

            creature->SetPosition(x, y, z, o);
            creature->GetMotionMaster()->Initialize();

            if (creature->IsAlive())                            // dead creature will reset movement generator at respawn
            {
                creature->setDeathState(DeathState::JustDied);
                creature->DestroyForVisiblePlayers(false);
                creature->Respawn();
            }
        }

        WorldDatabasePreparedStatement* stmt = WorldDatabase.GetPreparedStatement(WORLD_UPD_CREATURE_POSITION);
        stmt->SetData(0, x);
        stmt->SetData(1, y);
        stmt->SetData(2, z);
        stmt->SetData(3, o);
        stmt->SetData(4, lowGuid);

        WorldDatabase.Execute(stmt);

        handler->PSendSysMessage(LANG_COMMAND_CREATUREMOVED);
        return true;
    }

    //play npc emote
    static bool HandleNpcPlayEmoteCommand(ChatHandler* handler, uint32 emote)
    {
        Creature* target = handler->getSelectedCreature();
        if (!target)
        {
            handler->SendErrorMessage(LANG_SELECT_CREATURE);
            return false;
        }

        target->SetUInt32Value(UNIT_NPC_EMOTESTATE, emote);

        return true;
    }

    //set model of creature
    static bool HandleNpcSetModelCommand(ChatHandler* handler, uint32 displayId)
    {
        Creature* creature = handler->getSelectedCreature();

        if (!creature || creature->IsPet())
        {
            handler->SendErrorMessage(LANG_SELECT_CREATURE);
            return false;
        }

        if (!sCreatureDisplayInfoStore.LookupEntry(displayId))
        {
            handler->SendErrorMessage(LANG_COMMAND_FACTION_INVPARAM, Acore::ToString(displayId).c_str());
            return false;
        }

        creature->SetDisplayId(displayId);
        creature->SetNativeDisplayId(displayId);
        creature->SaveToDB();

        return true;
    }

    /**HandleNpcSetMoveTypeCommand
    * Set the movement type for an NPC.<br/>
    * <br/>
    * Valid movement types are:
    * <ul>
    * <li> stay - NPC wont move </li>
    * <li> random - NPC will move randomly according to the wander_distance </li>
    * <li> way - NPC will move with given waypoints set </li>
    * </ul>
    * additional parameter: NODEL - so no waypoints are deleted, if you
    *                       change the movement type
    */
    static bool HandleNpcSetMoveTypeCommand(ChatHandler* handler, Optional<CreatureSpawnId> lowGuid, Variant<EXACT_SEQUENCE("stay"), EXACT_SEQUENCE("random"), EXACT_SEQUENCE("way")> type, Optional<EXACT_SEQUENCE("nodel")> nodel)
    {
        // 3 arguments:
        // GUID (optional - you can also select the creature)
        // stay|random|way (determines the kind of movement)
        // NODEL (optional - tells the system NOT to delete any waypoints)
        //        this is very handy if you want to do waypoints, that are
        //        later switched on/off according to special events (like escort
        //        quests, etc)

        bool doNotDelete = nodel.has_value();

        ObjectGuid::LowType lowguid = 0;
        Creature* creature = nullptr;

        if (!lowGuid)                                           // case .setmovetype $move_type (with selected creature)
        {
            creature = handler->getSelectedCreature();
            if (!creature || creature->IsPet())
                return false;
            lowguid = creature->GetSpawnId();
        }
        else                                                    // case .setmovetype #creature_guid $move_type (with selected creature)
        {
            lowguid = *lowGuid;

            if (lowguid)
                creature = handler->GetCreatureFromPlayerMapByDbGuid(lowguid);

            // attempt check creature existence by DB data
            if (!creature)
            {
                CreatureData const* data = sObjectMgr->GetCreatureData(lowguid);
                if (!data)
                {
                    handler->SendErrorMessage(LANG_COMMAND_CREATGUIDNOTFOUND, lowguid);
                    return false;
                }
            }
            else
            {
                lowguid = creature->GetSpawnId();
            }
        }

        // now lowguid is low guid really existed creature
        // and creature point (maybe) to this creature or nullptr

        MovementGeneratorType move_type;
        switch (type.index())
        {
            case 0:
                move_type = IDLE_MOTION_TYPE;
                break;
            case 1:
                move_type = RANDOM_MOTION_TYPE;
                break;
            case 2:
                move_type = WAYPOINT_MOTION_TYPE;
                break;
            default:
                return false;
        }

        // update movement type
        //if (doNotDelete == false)
        //    WaypointMgr.DeletePath(lowguid);

        if (creature)
        {
            // update movement type
            if (!doNotDelete)
                creature->LoadPath(0);

            creature->SetDefaultMovementType(move_type);
            creature->GetMotionMaster()->Initialize();

            if (creature->IsAlive())                            // dead creature will reset movement generator at respawn
            {
                creature->setDeathState(DeathState::JustDied);
                creature->DestroyForVisiblePlayers(false);
                creature->Respawn();
            }

            creature->SaveToDB();
        }

        if (!doNotDelete)
        {
            handler->PSendSysMessage(LANG_MOVE_TYPE_SET, move_type);
        }
        else
        {
            handler->PSendSysMessage(LANG_MOVE_TYPE_SET_NODEL, move_type);
        }

        return true;
    }

    //npc phasemask handling
    //change phasemask of creature or pet
    static bool HandleNpcSetPhaseCommand(ChatHandler* handler, uint32 phasemask)
    {
        if (phasemask == 0)
        {
            handler->SendErrorMessage(LANG_BAD_VALUE);
            return false;
        }

        Creature* creature = handler->getSelectedCreature();
        if (!creature)
        {
            handler->SendErrorMessage(LANG_SELECT_CREATURE);
            return false;
        }

        creature->SetPhaseMask(phasemask, true);

        if (!creature->IsPet())
            creature->SaveToDB();

        return true;
    }

    //set spawn dist of creature
    static bool HandleNpcSetWanderDistanceCommand(ChatHandler* handler, float option)
    {
        if (option < 0.0f)
        {
            handler->SendSysMessage(LANG_BAD_VALUE);
            return false;
        }

        MovementGeneratorType mtype = IDLE_MOTION_TYPE;

        if (option > 0.0f)
            mtype = RANDOM_MOTION_TYPE;

        Creature* creature = handler->getSelectedCreature();
        ObjectGuid::LowType guidLow = 0;

        if (creature)
            guidLow = creature->GetSpawnId();
        else
            return false;

        creature->SetWanderDistance((float)option);
        creature->SetDefaultMovementType(mtype);
        creature->GetMotionMaster()->Initialize();

        if (creature->IsAlive())                                // dead creature will reset movement generator at respawn
        {
            creature->setDeathState(DeathState::JustDied);
            creature->DestroyForVisiblePlayers(false);
            creature->Respawn();
        }

        WorldDatabasePreparedStatement* stmt = WorldDatabase.GetPreparedStatement(WORLD_UPD_CREATURE_WANDER_DISTANCE);

        stmt->SetData(0, option);
        stmt->SetData(1, uint8(mtype));
        stmt->SetData(2, guidLow);

        WorldDatabase.Execute(stmt);

        handler->PSendSysMessage(LANG_COMMAND_WANDER_DISTANCE, option);
        return true;
    }

    //spawn time handling
    static bool HandleNpcSetSpawnTimeCommand(ChatHandler* handler, std::string spawnTimeStr)
    {
        if (spawnTimeStr.empty())
        {
            return false;
        }

        if (Acore::StringTo<int32>(spawnTimeStr).value_or(0) < 0)
        {
            handler->SendErrorMessage(LANG_BAD_VALUE);
            return false;
        }

        Creature* creature = handler->getSelectedCreature();
        if (!creature)
            return false;

        int32 spawnTime = TimeStringToSecs(spawnTimeStr);
        if (spawnTime <= 0)
        {
            spawnTime = Acore::StringTo<int32>(spawnTimeStr).value_or(0);
        }

        if (spawnTime <= 0)
        {
            handler->SendErrorMessage(LANG_BAD_VALUE);
            return false;
        }

        WorldDatabasePreparedStatement* stmt = WorldDatabase.GetPreparedStatement(WORLD_UPD_CREATURE_SPAWN_TIME_SECS);
        stmt->SetData(0, spawnTime);
        stmt->SetData(1, creature->GetSpawnId());
        WorldDatabase.Execute(stmt);

        creature->SetRespawnDelay(spawnTime);
        handler->PSendSysMessage(LANG_COMMAND_SPAWNTIME, secsToTimeString(spawnTime, true));

        return true;
    }

    static bool HandleNpcSayCommand(ChatHandler* handler, Tail text)
    {
        if (text.empty())
            return false;

        Creature* creature = handler->getSelectedCreature();
        if (!creature)
        {
            handler->SendErrorMessage(LANG_SELECT_CREATURE);
            return false;
        }

        creature->Say(text, LANG_UNIVERSAL);

        // make some emotes
        switch (text.back())
        {
            case '?':   creature->HandleEmoteCommand(EMOTE_ONESHOT_QUESTION);      break;
            case '!':   creature->HandleEmoteCommand(EMOTE_ONESHOT_EXCLAMATION);   break;
            default:    creature->HandleEmoteCommand(EMOTE_ONESHOT_TALK);          break;
        }

        return true;
    }

    //show text emote by creature in chat
    static bool HandleNpcTextEmoteCommand(ChatHandler* handler, Tail text)
    {
        if (text.empty())
            return false;

        Creature* creature = handler->getSelectedCreature();

        if (!creature)
        {
            handler->SendErrorMessage(LANG_SELECT_CREATURE);
            return false;
        }

        creature->TextEmote(text);

        return true;
    }

    //npc unfollow handling
    static bool HandleNpcUnFollowCommand(ChatHandler* handler)
    {
        Player* player = handler->GetSession()->GetPlayer();
        Creature* creature = handler->getSelectedCreature();

        if (!creature)
        {
            handler->SendErrorMessage(LANG_SELECT_CREATURE);
            return false;
        }

        if (/*creature->GetMotionMaster()->empty() ||*/
            creature->GetMotionMaster()->GetCurrentMovementGeneratorType() != FOLLOW_MOTION_TYPE)
        {
            handler->SendErrorMessage(LANG_CREATURE_NOT_FOLLOW_YOU, creature->GetName().c_str());
            return false;
        }

        FollowMovementGenerator<Creature> const* mgen = static_cast<FollowMovementGenerator<Creature> const*>((creature->GetMotionMaster()->top()));

        if (mgen->GetTarget() != player)
        {
            handler->SendErrorMessage(LANG_CREATURE_NOT_FOLLOW_YOU, creature->GetName().c_str());
            return false;
        }

        // reset movement
        creature->GetMotionMaster()->MovementExpired(true);

        handler->PSendSysMessage(LANG_CREATURE_NOT_FOLLOW_YOU_NOW, creature->GetName());
        return true;
    }

    // make npc whisper to player
    static bool HandleNpcWhisperCommand(ChatHandler* handler, std::string const& recv, Tail text)
    {
        if (text.empty())
            return false;

        Creature* creature = handler->getSelectedCreature();
        if (!creature)
        {
            handler->SendErrorMessage(LANG_SELECT_CREATURE);
            return false;
        }

        // check online security
        Player* receiver = ObjectAccessor::FindPlayerByName(recv);
        if (handler->HasLowerSecurity(receiver, ObjectGuid::Empty))
            return false;

        creature->Whisper(text, LANG_UNIVERSAL, receiver);
        return true;
    }

    static bool HandleNpcYellCommand(ChatHandler* handler, Tail text)
    {
        if (text.empty())
            return false;

        Creature* creature = handler->getSelectedCreature();
        if (!creature)
        {
            handler->SendErrorMessage(LANG_SELECT_CREATURE);
            return false;
        }

        creature->Yell(text, LANG_UNIVERSAL);

        // make an emote
        creature->HandleEmoteCommand(EMOTE_ONESHOT_SHOUT);

        return true;
    }

    // add creature, temp only
    static bool HandleNpcAddTempSpawnCommand(ChatHandler* handler, CreatureEntry id)
    {
        Player* chr = handler->GetSession()->GetPlayer();

        if (!id)
            return false;

        chr->SummonCreature(id, *chr, TEMPSUMMON_CORPSE_DESPAWN, 120);

        return true;
    }

    //npc tame handling
    static bool HandleNpcTameCommand(ChatHandler* handler)
    {
        Creature* creatureTarget = handler->getSelectedCreature();
        if (!creatureTarget || creatureTarget->IsPet())
        {
            handler->PSendSysMessage(LANG_SELECT_CREATURE);
            handler->SetSentErrorMessage(true);
            return false;
        }

        Player* player = handler->GetSession()->GetPlayer();

        if (player->IsExistPet())
        {
            handler->SendErrorMessage(LANG_YOU_ALREADY_HAVE_PET);
            return false;
        }

        CreatureTemplate const* cInfo = creatureTarget->GetCreatureTemplate();

        if (!cInfo->IsTameable(player->CanTameExoticPets()))
        {
            handler->PSendSysMessage(LANG_CREATURE_NON_TAMEABLE, cInfo->Entry);
            handler->SetSentErrorMessage (true);
            return false;
        }

        if (!player->CreatePet(creatureTarget))
        {
            handler->SendErrorMessage(LANG_CREATURE_NON_TAMEABLE, cInfo->Entry);
            return false;
        }

        return true;
    }

    static bool HandleNpcDoActionCommand(ChatHandler* handler, int32 actionId)
    {
        Creature* creature = handler->getSelectedCreature();
        if (!creature)
        {
            handler->SendErrorMessage(LANG_SELECT_CREATURE);
            return false;
        }

        creature->AI()->DoAction(actionId);
        handler->PSendSysMessage(LANG_NPC_DO_ACTION, creature->GetGUID().ToString(), creature->GetEntry(), creature->GetName(), actionId);
        return true;
    }

    static bool HandleNpcAddFormationCommand(ChatHandler* handler, ObjectGuid::LowType leaderGUID)
    {
        Creature* creature = handler->getSelectedCreature();

        if (!creature || !creature->GetSpawnId())
        {
            handler->SendErrorMessage(LANG_SELECT_CREATURE);
            return false;
        }

        ObjectGuid::LowType lowguid = creature->GetSpawnId();
        if (creature->GetFormation())
        {
            handler->PSendSysMessage("Selected creature is already member of group {}", creature->GetFormation()->GetId());
            return false;
        }

        if (!lowguid)
            return false;

        Player* chr = handler->GetSession()->GetPlayer();
        FormationInfo group_member;
        group_member.follow_angle   = (creature->GetAngle(chr) - chr->GetOrientation()) * 180 / M_PI;
        group_member.follow_dist    = sqrtf(pow(chr->GetPositionX() - creature->GetPositionX(), int(2)) + pow(chr->GetPositionY() - creature->GetPositionY(), int(2)));
        group_member.leaderGUID     = leaderGUID;
        group_member.groupAI        = 0;

        sFormationMgr->CreatureGroupMap[lowguid] = group_member;
        creature->SearchFormation();

        WorldDatabasePreparedStatement* stmt = WorldDatabase.GetPreparedStatement(WORLD_INS_CREATURE_FORMATION);
        stmt->SetData(0, leaderGUID);
        stmt->SetData(1, lowguid);
        stmt->SetData(2, group_member.follow_dist);
        stmt->SetData(3, group_member.follow_angle);
        stmt->SetData(4, uint32(group_member.groupAI));

        WorldDatabase.Execute(stmt);

        handler->PSendSysMessage("Creature {} added to formation with leader {}", lowguid, leaderGUID);

        return true;
    }

    static bool HandleNpcSetLinkCommand(ChatHandler* handler, ObjectGuid::LowType linkguid)
    {
        Creature* creature = handler->getSelectedCreature();

        if (!creature)
        {
            handler->SendErrorMessage(LANG_SELECT_CREATURE);
            return false;
        }

        if (!creature->GetSpawnId())
        {
            handler->SendErrorMessage("Selected creature {} isn't in creature table", creature->GetGUID().ToString());
            return false;
        }

        if (!sObjectMgr->SetCreatureLinkedRespawn(creature->GetSpawnId(), linkguid))
        {
            handler->SendErrorMessage("Selected creature can't link with guid '{}'", linkguid);
            return false;
        }

        handler->PSendSysMessage("LinkGUID '{}' added to creature with DBTableGUID: '{}'", linkguid, creature->GetSpawnId());
        return true;
    }

    static bool HandleNpcSpawnGroupCommand(ChatHandler* handler, uint32 groupId)
    {
        Player* player = handler->GetSession()->GetPlayer();
        if (!player)
            return false;

        SpawnGroupTemplateData const* groupData = sObjectMgr->GetSpawnGroupData(groupId);
        if (!groupData)
        {
            handler->SendErrorMessage(LANG_SPAWNGROUP_NOT_FOUND, groupId);
            return false;
        }

        if (groupData->flags & SPAWNGROUP_FLAG_SYSTEM)
        {
            handler->SendErrorMessage(LANG_SPAWNGROUP_SPAWN_SYSTEM_ERROR, groupId, groupData->name);
            return false;
        }

        if (player->GetMap()->SpawnGroupSpawn(groupId, true, true))
            handler->PSendSysMessage(LANG_SPAWNGROUP_SPAWN_SUCCESS, groupId, groupData->name);
        else
            handler->SendErrorMessage(LANG_SPAWNGROUP_SPAWN_FAILED, groupId, groupData->name);

        return true;
    }

    static bool HandleNpcDespawnGroupCommand(ChatHandler* handler, uint32 groupId)
    {
        Player* player = handler->GetSession()->GetPlayer();
        if (!player)
            return false;

        SpawnGroupTemplateData const* groupData = sObjectMgr->GetSpawnGroupData(groupId);
        if (!groupData)
        {
            handler->SendErrorMessage(LANG_SPAWNGROUP_NOT_FOUND, groupId);
            return false;
        }

        if (groupData->flags & SPAWNGROUP_FLAG_SYSTEM)
        {
            handler->SendErrorMessage(LANG_SPAWNGROUP_DESPAWN_SYSTEM_ERROR, groupId, groupData->name);
            return false;
        }

        if (player->GetMap()->SpawnGroupDespawn(groupId, true))
            handler->PSendSysMessage(LANG_SPAWNGROUP_DESPAWN_SUCCESS, groupId, groupData->name);
        else
            handler->SendErrorMessage(LANG_SPAWNGROUP_DESPAWN_FAILED, groupId, groupData->name);

        return true;
    }

    static void ShowLootEntry(ChatHandler* handler, LootItem const& item)
    {
        ItemTemplate const* itemTemplate = sObjectMgr->GetItemTemplate(item.itemid);
        std::string name = itemTemplate ? itemTemplate->Name1 : "Unknown item";
        if (itemTemplate)
            if (ItemLocale const* il = sObjectMgr->GetItemLocale(item.itemid))
                ObjectMgr::GetLocaleString(il->Name, handler->GetSessionDbLocaleIndex(), name);

        uint32 color = ItemQualityColors[itemTemplate ? itemTemplate->Quality : uint32(ITEM_QUALITY_POOR)];
        handler->PSendSysMessage(LANG_COMMAND_NPC_SHOWLOOT_ENTRY, item.count, color, item.itemid, name, item.itemid);
    }

    static bool HandleNpcShowLootCommand(ChatHandler* handler)
    {
        Creature* creatureTarget = handler->getSelectedCreature();
        if (!creatureTarget || creatureTarget->IsPet())
        {
            handler->SendErrorMessage(LANG_SELECT_CREATURE);
            return false;
        }

        Loot const& loot = creatureTarget->loot;
        if (!creatureTarget->isDead() || (loot.empty() && loot.quest_items.empty()))
        {
            handler->SendErrorMessage(LANG_COMMAND_NOT_DEAD_OR_NO_LOOT, creatureTarget->GetName());
            return false;
        }

        handler->PSendSysMessage(LANG_COMMAND_NPC_SHOWLOOT_HEADER, creatureTarget->GetName(), creatureTarget->GetEntry());
        handler->PSendSysMessage(LANG_COMMAND_NPC_SHOWLOOT_MONEY, loot.gold / GOLD, (loot.gold % GOLD) / SILVER, loot.gold % SILVER);

        handler->PSendSysMessage(LANG_COMMAND_NPC_SHOWLOOT_ITEMS, loot.items.size());
        for (LootItem const& item : loot.items)
            if (!item.is_looted)
                ShowLootEntry(handler, item);

        handler->PSendSysMessage(LANG_COMMAND_NPC_SHOWLOOT_QUEST, loot.quest_items.size());
        for (LootItem const& item : loot.quest_items)
            if (!item.is_looted)
                ShowLootEntry(handler, item);

        return true;
    }
};

void AddSC_npc_commandscript()
{
    new npc_commandscript();
}
