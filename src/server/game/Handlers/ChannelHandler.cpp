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

#include "ChannelMgr.h"
#include "DBCStores.h"
#include "Language.h"
#include "ObjectMgr.h"                                      // for normalizePlayerName
#include "Opcodes.h"
#include "Player.h"
#include "World.h"
#include "WorldConfig.h"
#include "WorldSession.h"
#include <cctype>
#include <cstring>
#include <string_view>

namespace
{
constexpr std::size_t MAX_CHANNEL_NAME_BYTES = 127;

void SendChannelNotify(WorldSession* session, uint8 notifyType, std::string_view channelName)
{
    std::size_t len = channelName.size();
    if (len > MAX_CHANNEL_NAME_BYTES)
    {
        len = MAX_CHANNEL_NAME_BYTES;
        if ((static_cast<unsigned char>(channelName[len]) & 0xC0) == 0x80)
        {
            while (len > 0 && (static_cast<unsigned char>(channelName[len - 1]) & 0xC0) == 0x80)
                --len;

            if (len > 0)
                --len;
        }
    }

    std::string name(channelName.substr(0, len));
    WorldPacket data(SMSG_CHANNEL_NOTIFY, 1 + name.size() + 1);
    data << uint8(notifyType);
    data << name;
    session->SendPacket(&data);
}
}

void WorldSession::HandleJoinChannel(WorldPacket& recvPacket)
{
    uint32 channelId;
    uint8 silent, hasVoice;
    std::string channelName, password;

    recvPacket >> channelId >> silent >> hasVoice >> channelName >> password;

    LOG_DEBUG("chat.system", "CMSG_JOIN_CHANNEL {} Channel: {}, silent: {}, hasVoice: {}, channel: {}, password: {}", GetPlayerInfo(), channelId, silent, hasVoice, channelName, password);
    if (channelId)
    {
        ChatChannelsEntry const* channel = sChatChannelsStore.LookupEntry(channelId);
        if (!channel)
        {
            SendChannelNotify(this, CHAT_INVALID_NAME_NOTICE, channelName);
            return;
        }

        AreaTableEntry const* zone = sAreaTableStore.LookupEntry(GetPlayer()->GetZoneId());
        if (!zone || !GetPlayer()->CanJoinConstantChannelInZone(channel, zone))
        {
            bool const lfgRestricted = (channel->flags & CHANNEL_DBC_FLAG_LFG) &&
                sWorld->getBoolConfig(CONFIG_RESTRICTED_LFG_CHANNEL) && !GetPlayer()->IsUsingLfg();
            if (silent && !lfgRestricted)
                GetPlayer()->SetBuiltInChannelJoined(channelId, true);
            else if (!silent)
                SendChannelNotify(this, CHAT_NOT_IN_AREA_NOTICE, channelName);

            return;
        }

        auto const locale = GetSessionDbcLocale();
        char const* pattern = channel->pattern[locale];
        if (!pattern || !*pattern)
        {
            SendChannelNotify(this, CHAT_INVALID_NAME_NOTICE, channelName);
            return;
        }

        if (char const* placeholder = std::strstr(pattern, "%s"))
        {
            std::string const nameExt = (channel->flags & CHANNEL_DBC_FLAG_CITY_ONLY)
                ? sObjectMgr->GetAcoreStringForDBCLocale(LANG_CHANNEL_CITY)
                : zone->area_name[locale];
            if (nameExt.empty())
            {
                SendChannelNotify(this, CHAT_INVALID_NAME_NOTICE, channelName);
                return;
            }

            channelName.assign(pattern, placeholder);
            channelName += nameExt;
            channelName += placeholder + 2;
        }
        else
            channelName = pattern;

        password.clear();
    }
    else if (ChannelMgr::IsBuiltInChannelName(channelName))
    {
        SendChannelNotify(this, CHAT_INVALID_NAME_NOTICE, channelName);
        return;
    }

    if (channelName.empty() || std::isdigit(static_cast<unsigned char>(channelName[0])) ||
        channelName.size() > MAX_CHANNEL_NAME_BYTES || !DisallowHyperlinksAndMaybeKick(channelName))
    {
        SendChannelNotify(this, CHAT_INVALID_NAME_NOTICE, channelName);
        return;
    }

    if (Channel* channel = sChannelMgr.GetOrCreateChannel(GetPlayer()->GetTeamId(), channelName, channelId))
        channel->JoinChannel(GetPlayer(), password);
    else
        SendChannelNotify(this, CHAT_INVALID_NAME_NOTICE, channelName);
}

void WorldSession::HandleLeaveChannel(WorldPacket& recvPacket)
{
    uint32 channelId;
    std::string channelName;
    recvPacket >> channelId >> channelName;

    LOG_DEBUG("chat.system", "CMSG_LEAVE_CHANNEL {} Channel: {}, id: {}",
                   GetPlayerInfo(), channelName, channelId);

    if (channelId)
        GetPlayer()->SetBuiltInChannelJoined(channelId, false);

    if (channelName.empty())
        return;

    if (Channel* channel = sChannelMgr.GetChannel(GetPlayer()->GetTeamId(), channelName))
    {
        if (channel->GetChannelId())
            GetPlayer()->SetBuiltInChannelJoined(channel->GetChannelId(), false);

        channel->LeaveChannel(GetPlayer(), true);
        sChannelMgr.LeftChannel(GetPlayer()->GetTeamId(), channelName);
    }
    else
        ChannelMgr::SendNotOnPacket(GetPlayer(), channelName);
}

void WorldSession::HandleChannelList(WorldPacket& recvPacket)
{
    std::string channelName;
    recvPacket >> channelName;

    bool display = recvPacket.GetOpcode() == CMSG_CHANNEL_DISPLAY_LIST;

    LOG_DEBUG("chat.system", "{} {} Channel: {}",
        display ? "CMSG_CHANNEL_DISPLAY_LIST" : "CMSG_CHANNEL_LIST",
                   GetPlayerInfo(), channelName);

    if (Channel* channel = sChannelMgr.GetChannel(GetPlayer()->GetTeamId(), channelName))
        channel->List(GetPlayer(), display);
    else
        ChannelMgr::SendNotOnPacket(GetPlayer(), channelName);
}

void WorldSession::HandleChannelPassword(WorldPacket& recvPacket)
{
    std::string channelName, password;
    recvPacket >> channelName >> password;

    LOG_DEBUG("chat.system", "CMSG_CHANNEL_PASSWORD {} Channel: {}, Password: {}",
                   GetPlayerInfo(), channelName, password);
    if (password.length() > MAX_CHANNEL_PASS_STR)
        return;

    if (Channel* channel = sChannelMgr.GetChannel(GetPlayer()->GetTeamId(), channelName))
        channel->Password(GetPlayer(), password);
    else
        ChannelMgr::SendNotOnPacket(GetPlayer(), channelName);
}

void WorldSession::HandleChannelSetOwner(WorldPacket& recvPacket)
{
    std::string channelName, targetName;
    recvPacket >> channelName >> targetName;

    LOG_DEBUG("chat.system", "CMSG_CHANNEL_SET_OWNER {} Channel: {}, Target: {}",
                   GetPlayerInfo(), channelName, targetName);
    if (!normalizePlayerName(targetName))
        return;

    if (Channel* channel = sChannelMgr.GetChannel(GetPlayer()->GetTeamId(), channelName))
        channel->SetOwner(GetPlayer(), targetName);
    else
        ChannelMgr::SendNotOnPacket(GetPlayer(), channelName);
}

void WorldSession::HandleChannelOwner(WorldPacket& recvPacket)
{
    std::string channelName;
    recvPacket >> channelName;

    LOG_DEBUG("chat.system", "CMSG_CHANNEL_OWNER {} Channel: {}",
                   GetPlayerInfo(), channelName);

    if (Channel* channel = sChannelMgr.GetChannel(GetPlayer()->GetTeamId(), channelName))
        channel->SendWhoOwner(GetPlayer()->GetGUID());
    else
        ChannelMgr::SendNotOnPacket(GetPlayer(), channelName);
}

void WorldSession::HandleChannelModerator(WorldPacket& recvPacket)
{
    std::string channelName, targetName;
    recvPacket >> channelName >> targetName;

    LOG_DEBUG("chat.system", "CMSG_CHANNEL_MODERATOR {} Channel: {}, Target: {}",
                   GetPlayerInfo(), channelName, targetName);
    if (!normalizePlayerName(targetName))
        return;

    if (Channel* channel = sChannelMgr.GetChannel(GetPlayer()->GetTeamId(), channelName))
        channel->SetModerator(GetPlayer(), targetName);
    else
        ChannelMgr::SendNotOnPacket(GetPlayer(), channelName);
}

void WorldSession::HandleChannelUnmoderator(WorldPacket& recvPacket)
{
    std::string channelName, targetName;
    recvPacket >> channelName >> targetName;

    LOG_DEBUG("chat.system", "CMSG_CHANNEL_UNMODERATOR {} Channel: {}, Target: {}",
                   GetPlayerInfo(), channelName, targetName);
    if (!normalizePlayerName(targetName))
        return;

    if (Channel* channel = sChannelMgr.GetChannel(GetPlayer()->GetTeamId(), channelName))
        channel->UnsetModerator(GetPlayer(), targetName);
    else
        ChannelMgr::SendNotOnPacket(GetPlayer(), channelName);
}

void WorldSession::HandleChannelMute(WorldPacket& recvPacket)
{
    std::string channelName, targetName;
    recvPacket >> channelName >> targetName;

    LOG_DEBUG("chat.system", "CMSG_CHANNEL_MUTE {} Channel: {}, Target: {}",
                   GetPlayerInfo(), channelName, targetName);
    if (!normalizePlayerName(targetName))
        return;

    if (Channel* channel = sChannelMgr.GetChannel(GetPlayer()->GetTeamId(), channelName))
        channel->SetMute(GetPlayer(), targetName);
    else
        ChannelMgr::SendNotOnPacket(GetPlayer(), channelName);
}

void WorldSession::HandleChannelUnmute(WorldPacket& recvPacket)
{
    std::string channelName, targetName;
    recvPacket >> channelName >> targetName;

    LOG_DEBUG("chat.system", "CMSG_CHANNEL_UNMUTE {} Channel: {}, Target: {}",
                   GetPlayerInfo(), channelName, targetName);
    if (!normalizePlayerName(targetName))
        return;

    if (Channel* channel = sChannelMgr.GetChannel(GetPlayer()->GetTeamId(), channelName))
        channel->UnsetMute(GetPlayer(), targetName);
    else
        ChannelMgr::SendNotOnPacket(GetPlayer(), channelName);
}

void WorldSession::HandleChannelInvite(WorldPacket& recvPacket)
{
    std::string channelName, targetName;
    recvPacket >> channelName >> targetName;

    LOG_DEBUG("chat.system", "CMSG_CHANNEL_INVITE {} Channel: {}, Target: {}",
                   GetPlayerInfo(), channelName, targetName);
    if (!normalizePlayerName(targetName))
        return;

    if (Channel* channel = sChannelMgr.GetChannel(GetPlayer()->GetTeamId(), channelName))
        channel->Invite(GetPlayer(), targetName);
    else
        ChannelMgr::SendNotOnPacket(GetPlayer(), channelName);
}

void WorldSession::HandleChannelKick(WorldPacket& recvPacket)
{
    std::string channelName, targetName;
    recvPacket >> channelName >> targetName;

    LOG_DEBUG("chat.system", "CMSG_CHANNEL_KICK {} Channel: {}, Target: {}",
                   GetPlayerInfo(), channelName, targetName);
    if (!normalizePlayerName(targetName))
        return;

    if (Channel* channel = sChannelMgr.GetChannel(GetPlayer()->GetTeamId(), channelName))
    {
        channel->Kick(GetPlayer(), targetName);
        sChannelMgr.LeftChannel(GetPlayer()->GetTeamId(), channelName);
    }
    else
        ChannelMgr::SendNotOnPacket(GetPlayer(), channelName);
}

void WorldSession::HandleChannelBan(WorldPacket& recvPacket)
{
    std::string channelName, targetName;
    recvPacket >> channelName >> targetName;

    LOG_DEBUG("chat.system", "CMSG_CHANNEL_BAN {} Channel: {}, Target: {}",
                   GetPlayerInfo(), channelName, targetName);
    if (!normalizePlayerName(targetName))
        return;

    if (Channel* channel = sChannelMgr.GetChannel(GetPlayer()->GetTeamId(), channelName))
    {
        channel->Ban(GetPlayer(), targetName);
        sChannelMgr.LeftChannel(GetPlayer()->GetTeamId(), channelName);
    }
    else
        ChannelMgr::SendNotOnPacket(GetPlayer(), channelName);
}

void WorldSession::HandleChannelUnban(WorldPacket& recvPacket)
{
    std::string channelName, targetName;
    recvPacket >> channelName >> targetName;

    LOG_DEBUG("chat.system", "CMSG_CHANNEL_UNBAN {} Channel: {}, Target: {}",
                   GetPlayerInfo(), channelName, targetName);
    if (!normalizePlayerName(targetName))
        return;

    if (Channel* channel = sChannelMgr.GetChannel(GetPlayer()->GetTeamId(), channelName))
        channel->UnBan(GetPlayer(), targetName);
    else
        ChannelMgr::SendNotOnPacket(GetPlayer(), channelName);
}

void WorldSession::HandleChannelAnnouncements(WorldPacket& recvPacket)
{
    std::string channelName;
    recvPacket >> channelName;

    LOG_DEBUG("chat.system", "CMSG_CHANNEL_ANNOUNCEMENTS {} Channel: {}",
        GetPlayerInfo(), channelName);

    if (Channel* channel = sChannelMgr.GetChannel(GetPlayer()->GetTeamId(), channelName))
        channel->Announce(GetPlayer());
    else
        ChannelMgr::SendNotOnPacket(GetPlayer(), channelName);
}

void WorldSession::HandleChannelModerateOpcode(WorldPacket& recvPacket)
{
    std::string channelName;
    recvPacket >> channelName;

    LOG_DEBUG("chat.system", "CMSG_CHANNEL_MODERATE {} Channel: {}",
        GetPlayerInfo(), channelName);

    if (Channel* chn = sChannelMgr.GetChannel(GetPlayer()->GetTeamId(), channelName))
        chn->ToggleModeration(GetPlayer());
    else
        ChannelMgr::SendNotOnPacket(GetPlayer(), channelName);
}

void WorldSession::HandleChannelDisplayListQuery(WorldPacket& recvPacket)
{
    // this should be OK because the 2 function _were_ the same
    HandleChannelList(recvPacket);
}

void WorldSession::HandleGetChannelMemberCount(WorldPacket& recvPacket)
{
    std::string channelName;
    recvPacket >> channelName;

    LOG_DEBUG("chat.system", "CMSG_GET_CHANNEL_MEMBER_COUNT {} Channel: {}",
                   GetPlayerInfo(), channelName);

    if (Channel* channel = sChannelMgr.GetChannel(GetPlayer()->GetTeamId(), channelName))
    {
        LOG_DEBUG("chat.system", "SMSG_CHANNEL_MEMBER_COUNT {} Channel: {} Count: {}",
                        GetPlayerInfo(), channelName, channel->GetNumPlayers());

        WorldPacket data(SMSG_CHANNEL_MEMBER_COUNT, channel->GetName().size() + 1 + 1 + 4);
        data << channel->GetName();
        data << uint8(channel->GetFlags());
        data << uint32(channel->GetNumPlayers());
        SendPacket(&data);
    }
    else
        ChannelMgr::SendNotOnPacket(GetPlayer(), channelName);
}

void WorldSession::HandleSetChannelWatch(WorldPacket& recvPacket)
{
    std::string channelName;
    recvPacket >> channelName;

    GetPlayer()->ClearChannelWatch();

    if (channelName.empty())
        return;

    if (Channel* channel = sChannelMgr.GetChannel(GetPlayer()->GetTeamId(), channelName))
        channel->AddWatching(GetPlayer());
}

void WorldSession::HandleClearChannelWatch(WorldPacket& /*recvPacket*/)
{
    // The client sends no channel name: clear the watch in every channel the player is in
    GetPlayer()->ClearChannelWatch();
}
