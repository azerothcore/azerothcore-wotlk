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

#include "SpellPackets.h"

WorldPacket const* WorldPackets::Spells::MirrorImageData::Write()
{
    _worldPacket << UnitGUID;
    _worldPacket << uint32(DisplayID);
    _worldPacket << uint8(RaceID);

    if (RaceID)
    {
        _worldPacket << uint8(Gender);
        _worldPacket << uint8(ClassID);
        _worldPacket << uint8(SkinColor);
        _worldPacket << uint8(Face);
        _worldPacket << uint8(HairStyle);
        _worldPacket << uint8(HairColor);
        _worldPacket << uint8(FacialHair);
        _worldPacket << uint32(GuildID);

        for (uint32 itemDisplayId : ItemDisplayIDs)
            _worldPacket << itemDisplayId;
    }

    return &_worldPacket;
}

WorldPacket const* WorldPackets::Spells::NotifyDestLocSpellCast::Write()
{
    _worldPacket << Caster;
    _worldPacket << DestTransport;
    _worldPacket << SpellID;
    _worldPacket << Start.PositionXYZStream();
    _worldPacket << Dest.PositionXYZStream();
    _worldPacket << Elevation;
    _worldPacket << MissileSpeed;
    _worldPacket << Delay;
    _worldPacket << CastCount;
    _worldPacket << MissileCastCount;
    _worldPacket << uint16(0);
    _worldPacket << uint32(0);

    return &_worldPacket;
}

WorldPacket const* WorldPackets::Spells::ResumeCastBar::Write()
{
    _worldPacket << Caster.WriteAsPacked();
    _worldPacket << Target.WriteAsPacked();
    _worldPacket << SpellID;
    _worldPacket << TimeLeft;
    _worldPacket << TotalTime;

    return &_worldPacket;
}
