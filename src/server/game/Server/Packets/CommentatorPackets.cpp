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

#include "CommentatorPackets.h"

ByteBuffer& WorldPackets::Commentator::operator<<(ByteBuffer& data, InstanceKey const& key)
{
    data << key.Id;
    data << key.Instance;
    data << key.Kind;
    return data;
}

ByteBuffer& WorldPackets::Commentator::operator>>(ByteBuffer& data, InstanceKey& key)
{
    data >> key.Id;
    data >> key.Instance;
    data >> key.Kind;
    return data;
}

void WorldPackets::Commentator::CommentatorEnable::Read()
{
    _worldPacket >> Action;
}

void WorldPackets::Commentator::CommentatorGetMapInfo::Read()
{
    _worldPacket >> PlayerName;
}

void WorldPackets::Commentator::CommentatorGetPlayerInfo::Read()
{
    _worldPacket >> MapID;
    _worldPacket >> Key;
}

void WorldPackets::Commentator::CommentatorEnterInstance::Read()
{
    _worldPacket >> MapID;
    _worldPacket >> Key;
    _worldPacket >> InstanceGuid;
}

WorldPacket const* WorldPackets::Commentator::CommentatorStateChanged::Write()
{
    _worldPacket << Guid;
    _worldPacket << uint8(Enabled ? 1 : 0);

    return &_worldPacket;
}

WorldPacket const* WorldPackets::Commentator::CommentatorMapInfo::Write()
{
    _worldPacket << uint32(Brackets.size());
    _worldPacket << CurrentInstanceGuid;

    for (Bracket const& bracket : Brackets)
    {
        _worldPacket << bracket.TeamSize;
        _worldPacket << bracket.MinLevel;
        _worldPacket << bracket.MaxLevel;
        _worldPacket << uint32(bracket.Instances.size());

        for (Instance const& instance : bracket.Instances)
        {
            _worldPacket << instance.MapID;
            _worldPacket << instance.Key;
            _worldPacket << instance.InstanceGuid;
            _worldPacket << instance.ElapsedSeconds;
        }
    }

    return &_worldPacket;
}

WorldPacket const* WorldPackets::Commentator::CommentatorPlayerInfo::Write()
{
    _worldPacket << MapID;
    _worldPacket << Key;
    _worldPacket << InstanceGuid;

    std::size_t countPos = _worldPacket.wpos();
    _worldPacket << uint32(0);

    uint32 count = 0;
    std::size_t perTeam[2] = { 0, 0 };
    for (PlayerEntry const& player : Players)
    {
        if (player.Team > 1 || perTeam[player.Team] >= MAX_COMMENTATOR_PLAYERS_PER_TEAM)
            continue;

        ++perTeam[player.Team];
        ++count;

        _worldPacket << player.Guid;
        _worldPacket << player.Name;
        _worldPacket << player.Race;
        _worldPacket << player.Class;
        _worldPacket << player.Gender;
        _worldPacket << uint32(player.Class);
        _worldPacket << uint32(0);
        _worldPacket << uint32(0);
        _worldPacket << uint32(0);
        _worldPacket << player.Team;
        _worldPacket << Key;
        _worldPacket << uint32(0);
        _worldPacket << player.KillingBlows;
        _worldPacket << player.Deaths;
        _worldPacket << player.DamageDone;
        _worldPacket << player.HealingDone;
        _worldPacket << uint8(player.Alive ? 1 : 0);
    }

    _worldPacket.put<uint32>(countPos, count);

    return &_worldPacket;
}
