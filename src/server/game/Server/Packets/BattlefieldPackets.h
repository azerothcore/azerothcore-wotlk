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

#ifndef BattlefieldPackets_h__
#define BattlefieldPackets_h__

#include "Packet.h"

namespace WorldPackets
{
    namespace Battlefield
    {
        class BFMgrEjectPending final : public ServerPacket
        {
        public:
            BFMgrEjectPending() : ServerPacket(SMSG_BATTLEFIELD_MGR_EJECT_PENDING, 4 + 1) { }

            WorldPacket const* Write() override;

            uint32 BattleID = 0;
            bool Remote = false;
        };

        class BFMgrQueueInvite final : public ServerPacket
        {
        public:
            BFMgrQueueInvite() : ServerPacket(SMSG_BATTLEFIELD_MGR_QUEUE_INVITE, 4 + 1) { }

            WorldPacket const* Write() override;

            uint32 BattleID = 0;
            bool Warmup = false;        // the battle has not started yet
        };

        class BFMgrQueueRequestResponse final : public ServerPacket
        {
        public:
            BFMgrQueueRequestResponse() : ServerPacket(SMSG_BATTLEFIELD_MGR_QUEUE_REQUEST_RESPONSE, 4 + 4 + 3) { }

            WorldPacket const* Write() override;

            uint32 BattleID = 0;
            uint32 ZoneID = 0;
            bool Accepted = false;
            bool LoggingIn = false;     // restores the queue status without showing the popup
            bool Warmup = false;        // the battle has not started yet
        };
    }
}

#endif // BattlefieldPackets_h__
