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

#include "LFGPackets.h"
#include "LFGMgr.h"

void BuildPlayerLockDungeonBlock(ByteBuffer& data, lfg::LfgLockMap const& lock)
{
    data << uint32(lock.size());                           // Size of lock dungeons
    for (lfg::LfgLockMap::const_iterator it = lock.begin(); it != lock.end(); ++it)
    {
        data << uint32(it->first);                         // Dungeon entry (id + type)
        data << uint32(it->second);                        // Lock status
    }
}

void BuildPartyLockDungeonBlock(ByteBuffer& data, lfg::LfgLockPartyMap const& lockMap)
{
    data << uint8(lockMap.size());
    for (lfg::LfgLockPartyMap::const_iterator it = lockMap.begin(); it != lockMap.end(); ++it)
    {
        data << it->first;                                 // Player guid
        BuildPlayerLockDungeonBlock(data, it->second);
    }
}

void WorldPackets::LFG::LFGJoin::Read()
{
    _worldPacket >> Roles;
    _worldPacket >> NoPartialClear;
    _worldPacket >> Achievements;
    Slots.resize(_worldPacket.read<uint8>());
    for (uint32& slot : Slots)
        _worldPacket >> slot;

    _worldPacket.read_skip<uint8>(); // Needs count, hardcoded to 3 in client
    for (uint8& needs : Needs)
        _worldPacket >> needs;

    _worldPacket >> Comment;
}

WorldPacket const* WorldPackets::LFG::LFGJoinResult::Write()
{
    _worldPacket << uint32(Result);
    _worldPacket << uint32(State);

    // The client reads the party lock block only after LFG_JOIN_PARTY_NOT_MEET_REQS, then even with no member locks
    if (Result == lfg::LFG_JOIN_PARTY_NOT_MEET_REQS)
        BuildPartyLockDungeonBlock(_worldPacket, LockMap);

    return &_worldPacket;
}
