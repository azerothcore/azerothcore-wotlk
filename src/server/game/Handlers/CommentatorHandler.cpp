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

#include "ArenaSpectator.h"
#include "Battleground.h"
#include "Chat.h"
#include "CommentatorPackets.h"
#include "Map.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "PlayerMovementMgr.h"
#include "World.h"
#include "WorldConfig.h"
#include "WorldSession.h"

void WorldSession::HandleCommentatorEnableOpcode(WorldPackets::Commentator::CommentatorEnable& packet)
{
    Player* player = GetPlayer();
    bool enable = false;
    switch (packet.Action)
    {
        case WorldPackets::Commentator::CommentatorEnable::ACTION_DISABLE:
            enable = false;
            break;
        case WorldPackets::Commentator::CommentatorEnable::ACTION_ENABLE:
            enable = true;
            break;
        case WorldPackets::Commentator::CommentatorEnable::ACTION_TOGGLE:
            enable = !player->IsCommentator();
            break;
        default:
            return;
    }

    if (!sWorld->getBoolConfig(CONFIG_ARENA_COMMENTATOR_ENABLE))
    {
        // Still let a non-uber player leave commentator mode after a live config reload disables it.
        if (enable || !player->IsCommentator() || player->IsCommentatorUber())
            return;
    }

    if (enable == player->IsCommentator())
        return;

    // A participant would get the commentator camera over its own match.
    Map* map = player->FindMap();
    if (enable && map && map->IsBattlegroundOrArena() && !player->IsSpectator())
        return;

    ArenaSpectator::SetCommentatorMode(player, enable);
}

void WorldSession::HandleCommentatorGetMapInfoOpcode(WorldPackets::Commentator::CommentatorGetMapInfo& packet)
{
    if (!sWorld->getBoolConfig(CONFIG_ARENA_COMMENTATOR_ENABLE))
        return;

    Player* player = GetPlayer();
    if (!player->IsCommentator())
        return;

    Battleground const* current = nullptr;
    if (!packet.PlayerName.empty())
    {
        if (Player* target = ObjectAccessor::FindPlayerByName(packet.PlayerName))
            if (!target->IsSpectator())
                current = target->GetBattleground();
    }
    else if (player->IsSpectator())
        current = player->GetBattleground();

    ArenaSpectator::SendCommentatorMapInfo(player, current);
}

void WorldSession::HandleCommentatorGetPlayerInfoOpcode(WorldPackets::Commentator::CommentatorGetPlayerInfo& packet)
{
    if (!sWorld->getBoolConfig(CONFIG_ARENA_COMMENTATOR_ENABLE))
        return;

    Player* player = GetPlayer();
    if (!player->IsCommentator())
        return;

    if (Battleground* bg = ArenaSpectator::FindCommentatorArena(packet.MapID, packet.Key))
        ArenaSpectator::SendCommentatorPlayerInfo(player, bg);
}

void WorldSession::HandleCommentatorEnterInstanceOpcode(WorldPackets::Commentator::CommentatorEnterInstance& packet)
{
    if (!sWorld->getBoolConfig(CONFIG_ARENA_COMMENTATOR_ENABLE))
        return;

    Player* player = GetPlayer();
    if (!player->IsCommentator() || player->IsSpectator())
        return;

    Battleground* bg = ArenaSpectator::FindCommentatorArena(packet.MapID, packet.Key);
    if (!bg || packet.InstanceGuid != bg->GetInstanceID())
        return;

    // Join next to a participant, like .spect spectate does.
    for (auto const& [guid, member] : bg->GetPlayers())
    {
        if (!member || !member->IsInWorld() || member->GetMovementMgr().IsBeingTeleported())
            continue;

        ChatHandler handler(this);
        ArenaSpectator::SpectatePlayer(&handler, member);
        return;
    }
}

void WorldSession::HandleCommentatorExitInstanceOpcode(WorldPackets::Commentator::CommentatorExitInstance& /*packet*/)
{
    if (!sWorld->getBoolConfig(CONFIG_ARENA_COMMENTATOR_ENABLE))
        return;

    Player* player = GetPlayer();
    if (!player->IsSpectator() || !player->FindMap() || !player->FindMap()->IsBattleArena())
        return;

    player->GetMovementMgr().TeleportToEntryPoint();
}
