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
#include "Position.h"

namespace WorldPackets
{
    namespace Spells
    {
        class NotifyDestLocSpellCast final : public ServerPacket
        {
        public:
            NotifyDestLocSpellCast() : ServerPacket(SMSG_NOTIFY_DEST_LOC_SPELL_CAST, 64) { }

            WorldPacket const* Write() override;

            ObjectGuid Caster;
            ObjectGuid DestTransport;
            uint32 SpellID = 0;
            Position Start;
            Position Dest;
            float Elevation = 0.0f;
            float MissileSpeed = 0.0f;
            uint32 Delay = 0;
            uint8 CastCount = 0;
            uint8 MissileCastCount = 0;
        };

        class ResumeCastBar final : public ServerPacket
        {
        public:
            ResumeCastBar() : ServerPacket(SMSG_RESUME_CAST_BAR, 9 + 9 + 4 + 4 + 4) { }

            WorldPacket const* Write() override;

            ObjectGuid Caster;
            ObjectGuid Target;
            uint32 SpellID = 0;
            uint32 TimeLeft = 0;
            uint32 TotalTime = 0;
        };
    }
}

#endif // SpellPackets_h__
