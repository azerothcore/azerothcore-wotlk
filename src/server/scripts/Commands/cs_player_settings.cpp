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

#include "Chat.h"
#include "CommandScript.h"
#include "Language.h"
#include "Optional.h"
#include "Player.h"
#include "PlayerSettings.h"
#include "RBAC.h"
#include "World.h"
#include "WorldConfig.h"
#include <string_view>

using namespace Acore::ChatCommands;

class player_settings_commandscript : public CommandScript
{
public:
    player_settings_commandscript() : CommandScript("player_settings_commandscript") {}

    ChatCommandTable GetCommands() const override
    {
        static ChatCommandTable playerSettingsCommandTable =
        {
            { "announcer", HandleSettingsAnnouncerFlags, rbac::RBAC_PERM_COMMAND_SETTINGS_ANNOUNCER, Console::No },
        };
        static ChatCommandTable commandTable =
        {
            { "settings", playerSettingsCommandTable },
        };
        return commandTable;
    }

    static bool ShowAnnouncerSettings(ChatHandler* handler, std::string_view type)
    {
        struct AnnouncerType
        {
            std::string_view Name;
            uint32 Flag;
            char const* Label;
        };

        static constexpr AnnouncerType announcerTypes[] =
        {
            { "bg",            ANNOUNCER_FLAG_DISABLE_BG_QUEUE,      "battleground queue" },
            { "arena",         ANNOUNCER_FLAG_DISABLE_ARENA_QUEUE,   "arena queue"        },
            { "pvpstart",      ANNOUNCER_FLAG_DISABLE_PVP_START,     "PvP start"          },
            { "autobroadcast", ANNOUNCER_FLAG_DISABLE_AUTOBROADCAST, "autobroadcast"      },
        };

        PlayerSetting const setting = handler->GetPlayer()->GetPlayerSetting(AzerothcorePSSource, SETTING_ANNOUNCER_FLAGS);

        // The flags have no effect while player settings are disabled
        bool const settingsEnabled = sWorld->getBoolConfig(CONFIG_PLAYER_SETTINGS_ENABLED);
        bool found = false;

        for (AnnouncerType const& announcer : announcerTypes)
        {
            // pvpall has no state of its own, so it lists the types it covers
            if (type != announcer.Name && !(type == "pvpall" && (announcer.Flag & ANNOUNCER_FLAG_DISABLE_PVP_ALL)))
                continue;

            bool const disabled = settingsEnabled && setting.HasFlag(announcer.Flag);
            handler->PSendSysMessage(disabled ? LANG_CMD_SETTINGS_ANNOUNCER_IS_OFF : LANG_CMD_SETTINGS_ANNOUNCER_IS_ON, announcer.Label);
            found = true;
        }

        return found;
    }

    static bool HandleSettingsAnnouncerFlags(ChatHandler* handler, std::string type, Optional<bool> enable)
    {
        if (!enable)
            return ShowAnnouncerSettings(handler, type);

        bool const on = *enable;
        Player* player = handler->GetPlayer();

        PlayerSetting setting;
        setting = player->GetPlayerSetting(AzerothcorePSSource, SETTING_ANNOUNCER_FLAGS);

        char const* label = nullptr;

        if (type == "bg")
        {
            on ? setting.RemoveFlag(ANNOUNCER_FLAG_DISABLE_BG_QUEUE) : setting.AddFlag(ANNOUNCER_FLAG_DISABLE_BG_QUEUE);
            player->UpdatePlayerSetting(AzerothcorePSSource, SETTING_ANNOUNCER_FLAGS, setting.value);
            label = "battleground queue";
        }
        else if (type == "arena")
        {
            on ? setting.RemoveFlag(ANNOUNCER_FLAG_DISABLE_ARENA_QUEUE) : setting.AddFlag(ANNOUNCER_FLAG_DISABLE_ARENA_QUEUE);
            player->UpdatePlayerSetting(AzerothcorePSSource, SETTING_ANNOUNCER_FLAGS, setting.value);
            label = "arena queue";
        }
        else if (type == "pvpstart")
        {
            on ? setting.RemoveFlag(ANNOUNCER_FLAG_DISABLE_PVP_START) : setting.AddFlag(ANNOUNCER_FLAG_DISABLE_PVP_START);
            player->UpdatePlayerSetting(AzerothcorePSSource, SETTING_ANNOUNCER_FLAGS, setting.value);
            label = "PvP start";
        }
        else if (type == "pvpall")
        {
            on ? setting.RemoveFlag(ANNOUNCER_FLAG_DISABLE_PVP_ALL) : setting.AddFlag(ANNOUNCER_FLAG_DISABLE_PVP_ALL);
            player->UpdatePlayerSetting(AzerothcorePSSource, SETTING_ANNOUNCER_FLAGS, setting.value);
            label = "PvP";
        }
        else if (type == "autobroadcast")
        {
            if (player->GetLevel() < sWorld->getIntConfig(CONFIG_AUTOBROADCAST_MIN_LEVEL_DISABLE))
            {
                handler->SetSentErrorMessage(true);
                handler->PSendSysMessage(LANG_CMD_AUTOBROADCAST_LVL_ERROR, sWorld->getIntConfig(CONFIG_AUTOBROADCAST_MIN_LEVEL_DISABLE));
            }

            on ? setting.RemoveFlag(ANNOUNCER_FLAG_DISABLE_AUTOBROADCAST) : setting.AddFlag(ANNOUNCER_FLAG_DISABLE_AUTOBROADCAST);
            player->UpdatePlayerSetting(AzerothcorePSSource, SETTING_ANNOUNCER_FLAGS, setting.value);
            label = "autobroadcast";
        }

        handler->SetSentErrorMessage(false);
        handler->PSendSysMessage(on ? LANG_CMD_SETTINGS_ANNOUNCER_ON : LANG_CMD_SETTINGS_ANNOUNCER_OFF, label ? label : type.c_str());
        return true;
    }
};

void AddSC_player_settings_commandscript()
{
    new player_settings_commandscript();
}
