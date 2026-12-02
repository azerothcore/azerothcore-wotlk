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

#ifndef SpellPackets_h__
#define SpellPackets_h__

#include "ObjectGuid.h"
#include "Packet.h"
#include <string>

namespace WorldPackets
{
    namespace Spells
    {
        class AC_GAME_API ResurrectRequest final : public ServerPacket
        {
        public:
            ResurrectRequest() : ServerPacket(SMSG_RESURRECT_REQUEST, 8 + 4 + 1 + 1 + 1) { }

            WorldPacket const* Write() override;

            ObjectGuid ResurrectOffererGUID;
            std::string Name;      // empty for a player offerer: the client looks the name up by guid
            bool Sickness = false; // the popup warns about resurrection sickness
            bool UseTimer = true;  // Accept waits for the corpse reclaim delay (SMSG_CORPSE_RECLAIM_DELAY)
        };
    }
}

#endif // SpellPackets_h__
