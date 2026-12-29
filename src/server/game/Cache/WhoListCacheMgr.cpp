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

#include "WhoListCacheMgr.h"
#include "AreaDefines.h"
#include "GameTime.h"
#include "GuildMgr.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "World.h"
#include "WorldSession.h"
#include "WorldSessionMgr.h"
#include <unordered_map>

WhoListCacheMgr* WhoListCacheMgr::instance()
{
    static WhoListCacheMgr instance;
    return &instance;
}

void WhoListCacheMgr::Update()
{
    Update(GameTime::Now());
}

void WhoListCacheMgr::Update(TimePoint now)
{
    _queryRequested.store(false, std::memory_order_relaxed);
    _lastUpdateTime = now;
    _hasUpdated = true;

    // clear current list
    _whoListStorage.clear();
    _whoListStorage.reserve(sWorldSessionMgr->GetPlayerCount() + 1);

    std::unordered_map<uint32, std::pair<std::string, std::wstring>> guildNameCache;

    for (auto const& [guid, player] : ObjectAccessor::GetPlayers())
    {
        if (!player->FindMap() || player->GetSession()->PlayerLoading())
            continue;

        std::string const& playerName = player->GetName();
        std::wstring widePlayerName;

        if (!Utf8toWStr(playerName, widePlayerName))
            continue;

        wstrToLower(widePlayerName);

        std::string guildName;
        std::wstring wideGuildName;
        if (uint32 const guildId = player->GetGuildId())
        {
            auto [itr, inserted] = guildNameCache.try_emplace(guildId);
            if (inserted)
            {
                std::string resolvedGuildName = sGuildMgr->GetGuildNameById(guildId);
                std::wstring resolvedWideGuildName;
                if (!Utf8toWStr(resolvedGuildName, resolvedWideGuildName))
                {
                    guildNameCache.erase(itr);
                    continue;
                }

                wstrToLower(resolvedWideGuildName);
                itr->second.first = std::move(resolvedGuildName);
                itr->second.second = std::move(resolvedWideGuildName);
            }

            guildName = itr->second.first;
            wideGuildName = itr->second.second;
        }

        _whoListStorage.emplace_back(player->GetGUID(), player->GetTeamId(), player->GetSession()->GetSecurity(),
            player->GetLevel(), player->getClass(), player->getRace(),
            (player->IsSpectator() ? AREA_DALARAN : player->GetZoneId()), player->getGender(), player->IsVisible(),
            std::move(widePlayerName), std::move(wideGuildName), playerName, std::move(guildName));
    }
}

bool WhoListCacheMgr::UpdateIfRequested(TimePoint now)
{
    if (!_queryRequested.load(std::memory_order_acquire))
        return false;

    if (!NeedsRefresh(now))
    {
        _queryRequested.store(false, std::memory_order_relaxed);
        return false;
    }

    Update(now);
    return true;
}
