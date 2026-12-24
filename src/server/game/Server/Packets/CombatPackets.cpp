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

#include "CombatPackets.h"

void WorldPackets::Combat::SetSheathed::Read()
{
    _worldPacket >> CurrentSheathState;
}

WorldPacket const* WorldPackets::Combat::SAttackStop::Write()
{
    // Packed in place because ObjectGuid::WriteAsPacked() returns a PackedGuid by value, and each one
    // heap-allocates its buffer. Use it again once TC's non-owning PackedGuidWriter is ported.
    _worldPacket.appendPackGUID(Attacker.GetRawValue());
    _worldPacket.appendPackGUID(Victim.GetRawValue());
    _worldPacket << uint32(NowDead);

    return &_worldPacket;
}

WorldPacket const* WorldPackets::Combat::ResetRangedCombatTimer::Write()
{
    _worldPacket << uint32(Timer);

    return &_worldPacket;
}
