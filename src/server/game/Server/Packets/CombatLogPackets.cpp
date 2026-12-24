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

#include "CombatLogPackets.h"

WorldPacket const* WorldPackets::CombatLog::EnvironmentalDamageLog::Write()
{
    _worldPacket << Victim;
    _worldPacket << uint8(Type);
    _worldPacket << uint32(Amount);
    _worldPacket << uint32(Absorbed);
    _worldPacket << uint32(Resisted);

    return &_worldPacket;
}

WorldPacket const* WorldPackets::CombatLog::SpellBreakLog::Write()
{
    _worldPacket.appendPackGUID(Victim.GetRawValue());
    _worldPacket.appendPackGUID(Caster.GetRawValue());
    _worldPacket << uint32(BreakingSpellId);
    _worldPacket << uint8(0); // unused
    _worldPacket << uint32(Auras.size());
    for (BrokenAura const& aura : Auras)
    {
        _worldPacket << uint32(aura.SpellId);
        _worldPacket << uint8(aura.IsHarmful ? 1 : 0);
    }

    return &_worldPacket;
}

WorldPacket const* WorldPackets::CombatLog::DestructibleBuildingDamage::Write()
{
    _worldPacket.appendPackGUID(Building.GetRawValue());
    _worldPacket.appendPackGUID(Caster.GetRawValue());
    _worldPacket.appendPackGUID(Owner.GetRawValue());
    _worldPacket << int32(Damage);
    _worldPacket << uint32(SpellId);

    return &_worldPacket;
}
