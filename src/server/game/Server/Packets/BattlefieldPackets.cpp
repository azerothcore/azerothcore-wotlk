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

#include "BattlefieldPackets.h"

WorldPacket const* WorldPackets::Battlefield::BFMgrEjectPending::Write()
{
    _worldPacket << uint32(BattleID);
    _worldPacket << uint8(Remote);

    return &_worldPacket;
}

WorldPacket const* WorldPackets::Battlefield::BFMgrQueueInvite::Write()
{
    _worldPacket << uint32(BattleID);
    _worldPacket << uint8(Warmup);

    return &_worldPacket;
}

WorldPacket const* WorldPackets::Battlefield::BFMgrQueueRequestResponse::Write()
{
    _worldPacket << uint32(BattleID);
    _worldPacket << uint32(ZoneID);
    _worldPacket << uint8(Accepted);
    _worldPacket << uint8(LoggingIn);
    _worldPacket << uint8(Warmup);

    return &_worldPacket;
}
