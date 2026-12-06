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

#include "BattlegroundMgr.h"
#include "Chat.h"
#include "CommandScript.h"
#include "DatabaseEnv.h"
#include "Language.h"
#include "ObjectMgr.h"
#include "RBAC.h"
#include <cmath>

using namespace Acore::ChatCommands;

class battleground_commandscript : public CommandScript
{
public:
    battleground_commandscript() : CommandScript("battleground_commandscript") { }

    ChatCommandTable GetCommands() const override
    {
        static ChatCommandTable bgTemplateSetCommandTable =
        {
            { "minplayers", HandleBgTemplateSetMinPlayersCommand, rbac::RBAC_PERM_COMMAND_BG_TEMPLATE_SET, Console::Yes },
            { "maxplayers", HandleBgTemplateSetMaxPlayersCommand, rbac::RBAC_PERM_COMMAND_BG_TEMPLATE_SET, Console::Yes },
            { "minlevel",   HandleBgTemplateSetMinLevelCommand,   rbac::RBAC_PERM_COMMAND_BG_TEMPLATE_SET, Console::Yes },
            { "maxlevel",   HandleBgTemplateSetMaxLevelCommand,   rbac::RBAC_PERM_COMMAND_BG_TEMPLATE_SET, Console::Yes },
            { "weight",     HandleBgTemplateSetWeightCommand,     rbac::RBAC_PERM_COMMAND_BG_TEMPLATE_SET, Console::Yes }
        };

        static ChatCommandTable bgTemplateCommandTable =
        {
            { "list", HandleBgTemplateListCommand, rbac::RBAC_PERM_COMMAND_BG_TEMPLATE_LIST, Console::Yes },
            { "show", HandleBgTemplateShowCommand, rbac::RBAC_PERM_COMMAND_BG_TEMPLATE_SHOW, Console::Yes },
            { "set",  bgTemplateSetCommandTable }
        };

        static ChatCommandTable bgCommandTable =
        {
            { "template", bgTemplateCommandTable }
        };

        static ChatCommandTable commandTable =
        {
            { "bg", bgCommandTable }
        };

        return commandTable;
    }

    static BattlegroundTemplate const* FindTemplate(ChatHandler* handler, uint32 bgTypeId)
    {
        BattlegroundTemplate const* bgTemplate = sBattlegroundMgr->GetBattlegroundTemplateByTypeId(BattlegroundTypeId(bgTypeId));
        if (!bgTemplate)
            handler->SendErrorMessage(LANG_BG_TEMPLATE_NOT_FOUND, bgTypeId);

        return bgTemplate;
    }

    static char const* GetTemplateName(ChatHandler* handler, BattlegroundTemplate const* bgTemplate)
    {
        return bgTemplate->BattlemasterEntry->name[handler->GetSessionDbcLocale()];
    }

    // Persists first, then reloads so the template, the template Battleground and the queues all pick up the value
    // through the same path as `.reload battleground_template`.
    template<typename T>
    static bool SaveAndReload(ChatHandler* handler, BattlegroundTemplate const* bgTemplate, WorldDatabaseStatements statement,
        std::string_view field, T value)
    {
        uint32 bgTypeId = bgTemplate->Id;
        std::string name = GetTemplateName(handler, bgTemplate);

        WorldDatabasePreparedStatement* stmt = WorldDatabase.GetPreparedStatement(statement);
        stmt->SetData(0, value);
        stmt->SetData(1, bgTypeId);
        WorldDatabase.DirectExecute(stmt);

        sBattlegroundMgr->LoadBattlegroundTemplates();

        handler->PSendSysMessage(LANG_BG_TEMPLATE_UPDATED, bgTypeId, name, field, value);
        return true;
    }

    static bool HandleBgTemplateListCommand(ChatHandler* handler)
    {
        handler->SendSysMessage(LANG_BG_TEMPLATE_LIST_HEADER);

        for (uint32 bgTypeId = 1; bgTypeId < MAX_BATTLEGROUND_TYPE_ID; ++bgTypeId)
        {
            BattlegroundTemplate const* bgTemplate = sBattlegroundMgr->GetBattlegroundTemplateByTypeId(BattlegroundTypeId(bgTypeId));
            if (!bgTemplate)
                continue;

            // Arena team sizes come from the arena type, not from the template's player counts
            if (bgTemplate->IsArena())
            {
                handler->PSendSysMessage(LANG_BG_TEMPLATE_LIST_ARENA_ENTRY, bgTypeId, GetTemplateName(handler, bgTemplate),
                    bgTemplate->MinLevel, bgTemplate->MaxLevel, bgTemplate->Weight);
                continue;
            }

            handler->PSendSysMessage(LANG_BG_TEMPLATE_LIST_ENTRY, bgTypeId, GetTemplateName(handler, bgTemplate),
                bgTemplate->MinPlayersPerTeam, bgTemplate->MaxPlayersPerTeam, bgTemplate->MinLevel, bgTemplate->MaxLevel,
                bgTemplate->Weight);
        }

        return true;
    }

    static bool HandleBgTemplateShowCommand(ChatHandler* handler, uint32 bgTypeId)
    {
        BattlegroundTemplate const* bgTemplate = FindTemplate(handler, bgTypeId);
        if (!bgTemplate)
            return false;

        handler->PSendSysMessage(LANG_BG_TEMPLATE_SHOW, bgTypeId, GetTemplateName(handler, bgTemplate),
            bgTemplate->MinPlayersPerTeam, bgTemplate->MaxPlayersPerTeam, bgTemplate->MinLevel, bgTemplate->MaxLevel,
            bgTemplate->Weight, std::sqrt(bgTemplate->MaxStartDistSq));

        if (bgTemplate->ScriptId)
            handler->PSendSysMessage(LANG_BG_TEMPLATE_SHOW_SCRIPT, sObjectMgr->GetScriptName(bgTemplate->ScriptId));

        // The loader reads no start positions for these two
        if (bgTemplate->Id == BATTLEGROUND_AA || bgTemplate->Id == BATTLEGROUND_RB)
            return true;

        Position const& alliance = bgTemplate->StartLocation[TEAM_ALLIANCE];
        handler->PSendSysMessage(LANG_BG_TEMPLATE_SHOW_ALLIANCE_START, alliance.GetPositionX(), alliance.GetPositionY(),
            alliance.GetPositionZ(), alliance.GetOrientation());

        Position const& horde = bgTemplate->StartLocation[TEAM_HORDE];
        handler->PSendSysMessage(LANG_BG_TEMPLATE_SHOW_HORDE_START, horde.GetPositionX(), horde.GetPositionY(),
            horde.GetPositionZ(), horde.GetOrientation());
        return true;
    }

    // The checks below mirror LoadBattlegroundTemplates, which drops a template with bad values from the store.
    static bool HandleBgTemplateSetMinPlayersCommand(ChatHandler* handler, uint32 bgTypeId, uint16 value)
    {
        BattlegroundTemplate const* bgTemplate = FindTemplate(handler, bgTypeId);
        if (!bgTemplate)
            return false;

        if (value > bgTemplate->MaxPlayersPerTeam)
        {
            handler->SendErrorMessage(LANG_BG_TEMPLATE_INVALID_PLAYERS, value, bgTemplate->MaxPlayersPerTeam);
            return false;
        }

        return SaveAndReload(handler, bgTemplate, WORLD_UPD_BATTLEGROUND_TEMPLATE_MIN_PLAYERS, "MinPlayersPerTeam", value);
    }

    static bool HandleBgTemplateSetMaxPlayersCommand(ChatHandler* handler, uint32 bgTypeId, uint16 value)
    {
        BattlegroundTemplate const* bgTemplate = FindTemplate(handler, bgTypeId);
        if (!bgTemplate)
            return false;

        if (!value || value < bgTemplate->MinPlayersPerTeam)
        {
            handler->SendErrorMessage(LANG_BG_TEMPLATE_INVALID_PLAYERS, bgTemplate->MinPlayersPerTeam, value);
            return false;
        }

        return SaveAndReload(handler, bgTemplate, WORLD_UPD_BATTLEGROUND_TEMPLATE_MAX_PLAYERS, "MaxPlayersPerTeam", value);
    }

    static bool HandleBgTemplateSetMinLevelCommand(ChatHandler* handler, uint32 bgTypeId, uint8 value)
    {
        BattlegroundTemplate const* bgTemplate = FindTemplate(handler, bgTypeId);
        if (!bgTemplate)
            return false;

        if (!value || value > bgTemplate->MaxLevel)
        {
            handler->SendErrorMessage(LANG_BG_TEMPLATE_INVALID_LEVELS, value, bgTemplate->MaxLevel);
            return false;
        }

        return SaveAndReload(handler, bgTemplate, WORLD_UPD_BATTLEGROUND_TEMPLATE_MIN_LEVEL, "MinLvl", value);
    }

    static bool HandleBgTemplateSetMaxLevelCommand(ChatHandler* handler, uint32 bgTypeId, uint8 value)
    {
        BattlegroundTemplate const* bgTemplate = FindTemplate(handler, bgTypeId);
        if (!bgTemplate)
            return false;

        if (value < bgTemplate->MinLevel)
        {
            handler->SendErrorMessage(LANG_BG_TEMPLATE_INVALID_LEVELS, bgTemplate->MinLevel, value);
            return false;
        }

        return SaveAndReload(handler, bgTemplate, WORLD_UPD_BATTLEGROUND_TEMPLATE_MAX_LEVEL, "MaxLvl", value);
    }

    static bool HandleBgTemplateSetWeightCommand(ChatHandler* handler, uint32 bgTypeId, uint8 value)
    {
        BattlegroundTemplate const* bgTemplate = FindTemplate(handler, bgTypeId);
        if (!bgTemplate)
            return false;

        return SaveAndReload(handler, bgTemplate, WORLD_UPD_BATTLEGROUND_TEMPLATE_WEIGHT, "Weight", value);
    }
};

void AddSC_battleground_commandscript()
{
    new battleground_commandscript();
}
