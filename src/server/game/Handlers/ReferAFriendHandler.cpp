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
#include "Log.h"
#include "ObjectAccessor.h"
#include "Opcodes.h"
#include "Player.h"
#include "WorldSession.h"

void WorldSession::HandleGrantLevel(WorldPacket& recvData)
{
    LOG_DEBUG("network", "WORLD: CMSG_GRANT_LEVEL");

    ObjectGuid guid;
    recvData >> guid.ReadAsPacked();

    Player* target = ObjectAccessor::GetPlayer(*_player, guid);
    ReferAFriendError error = _player->GetLevelGrantError(target);
    if (error != ERR_REFER_A_FRIEND_NONE)
    {
        WorldPacket data(SMSG_REFER_A_FRIEND_FAILURE, 24);
        data << uint32(error);
        if (error == ERR_REFER_A_FRIEND_NOT_IN_GROUP)
            data << target->GetName();

        SendPacket(&data);
        return;
    }

    target->SetPendingLevelGrant(_player->GetGUID());

    WorldPacket data2(SMSG_PROPOSE_LEVEL_GRANT, 8);
    data2 << _player->GetPackGUID();
    target->SendDirectMessage(&data2);
}

void WorldSession::HandleAcceptGrantLevel(WorldPacket& recvData)
{
    LOG_DEBUG("network", "WORLD: CMSG_ACCEPT_LEVEL_GRANT");

    ObjectGuid guid;
    recvData >> guid.ReadAsPacked();

    if (!_player->ConsumePendingLevelGrant(guid))
        return;

    Player* other = ObjectAccessor::GetPlayer(*_player, guid);
    if (!other || other->GetLevelGrantError(_player) != ERR_REFER_A_FRIEND_NONE)
        return;

    other->SetGrantableLevels(other->GetGrantableLevels() - 1);
    _player->GiveLevel(_player->GetLevel() + 1);
    sBattlegroundMgr->RemovePlayerFromAllQueues(_player, PVP_QUEUE_REMOVAL_GRANT_LEVEL);
}
