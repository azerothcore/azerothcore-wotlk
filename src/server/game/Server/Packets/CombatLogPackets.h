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

#ifndef CombatLogPackets_h__
#define CombatLogPackets_h__

#include "ObjectGuid.h"
#include "Packet.h"
#include "PlayerDefines.h"
#include <vector>

namespace WorldPackets
{
    namespace CombatLog
    {
        class EnvironmentalDamageLog final : public ServerPacket
        {
        public:
            EnvironmentalDamageLog() : ServerPacket(SMSG_ENVIRONMENTAL_DAMAGE_LOG, 21) { }

            WorldPacket const* Write() override;

            ObjectGuid Victim;
            EnviromentalDamage Type = DAMAGE_EXHAUSTED;
            uint32 Amount = 0;
            uint32 Resisted = 0;
            uint32 Absorbed = 0;
        };

        struct BrokenAura
        {
            uint32 SpellId = 0;
            bool IsHarmful = false; // 0 = buff, 1 = debuff
        };

        class SpellBreakLog final : public ServerPacket
        {
        public:
            SpellBreakLog() : ServerPacket(SMSG_SPELLBREAKLOG, 9 + 9 + 4 + 1 + 4 + 5) { }

            WorldPacket const* Write() override;

            ObjectGuid Victim;
            ObjectGuid Caster;
            uint32 BreakingSpellId = 0;
            std::vector<BrokenAura> Auras;
        };

        class DestructibleBuildingDamage final : public ServerPacket
        {
        public:
            DestructibleBuildingDamage() : ServerPacket(SMSG_DESTRUCTIBLE_BUILDING_DAMAGE, 9 + 9 + 9 + 4 + 4) { }

            WorldPacket const* Write() override;

            ObjectGuid Building;
            ObjectGuid Caster;
            ObjectGuid Owner;                               // only this player sees the amount over the building
            int32 Damage = 0;                               // logged as a heal unless it is above 0
            uint32 SpellId = 0;                             // nothing is logged without a valid spell
        };
    }
}

#endif // CombatLogPackets_h__
