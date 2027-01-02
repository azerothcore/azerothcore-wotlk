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

#include "InstancePackets.h"

WorldPacket const* WorldPackets::Instance::InstanceReset::Write()
{
    _worldPacket << MapId;

    return &_worldPacket;
}

WorldPacket const* WorldPackets::Instance::InstanceResetFailed::Write()
{
    _worldPacket << Reason;
    _worldPacket << MapId;

    return &_worldPacket;
}

WorldPacket const* WorldPackets::Instance::SetDungeonDifficulty::Write()
{
    _worldPacket << Difficulty;
    _worldPacket << Unk;
    _worldPacket << IsInGroup;

    return &_worldPacket;
}

void WorldPackets::Instance::SetDungeonDifficultyClient::Read()
{
    _worldPacket >> Mode;
}

WorldPacket const* WorldPackets::Instance::ResetFailedNotify::Write()
{
    _worldPacket << MapId;

    return &_worldPacket;
}

WorldPacket const* WorldPackets::Instance::SetRaidDifficulty::Write()
{
    _worldPacket << Difficulty;
    _worldPacket << Unk;
    _worldPacket << IsInGroup;

    return &_worldPacket;
}

void WorldPackets::Instance::SetRaidDifficultyClient::Read()
{
    _worldPacket >> Mode;
}

void WorldPackets::Instance::InstanceLockResponse::Read()
{
    _worldPacket >> Accept;
}

void WorldPackets::Instance::ChangePlayerDifficulty::Read()
{
    _worldPacket >> Difficulty;
}

WorldPacket const* WorldPackets::Instance::ChangePlayerDifficultyResult::Write()
{
    _worldPacket << Result;

    switch (Result)
    {
        case DIFFICULTY_CHANGE_RESULT_SET_HEROIC:
            _worldPacket << Heroic;
            break;
        case DIFFICULTY_CHANGE_RESULT_COOLDOWN:
        case DIFFICULTY_CHANGE_RESULT_START:
            _worldPacket << Cooldown;
            break;
        case DIFFICULTY_CHANGE_RESULT_MAP_DIFFICULTY:
            _worldPacket << MapDifficultyId;
            break;
        default:
            break;
    }

    return &_worldPacket;
}
