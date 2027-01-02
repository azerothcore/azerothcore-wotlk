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

#include "DBCEnums.h"
#include "DBCStructure.h"
#include "Log.h"
#include "ObjectAccessor.h"
#include "Opcodes.h"
#include "Player.h"
#include "Vehicle.h"
#include "WorldPacket.h"
#include "WorldSession.h"

namespace
{
Unit const* GetVehicleRoot(Unit const* unit)
{
    while (Unit const* base = unit->GetVehicleBase())
        unit = base;

    return unit;
}

// Rides on the vehicle itself or on another vehicle that rides on it
bool IsPassengerOf(Unit const* unit, Unit const* vehicleBase)
{
    while (Unit const* base = unit->GetVehicleBase())
    {
        if (base == vehicleBase)
            return true;

        unit = base;
    }

    return false;
}

// The client offers only the empty seats that allow switching to them, in any vehicle of the chain the player rides in:
// down to a turret on the vehicle and back up from it
bool CanSwitchToSeat(Unit const* vehicleBase, Unit const* target, int8 seatId)
{
    Vehicle const* vehicle = target->GetVehicleKit();
    if (!vehicle || GetVehicleRoot(vehicleBase) != GetVehicleRoot(target))
        return false;

    auto const seat = vehicle->Seats.find(seatId);
    return seat != vehicle->Seats.end() && seat->second.IsEmpty() &&
           (seat->second.SeatInfo->m_flags & VEHICLE_SEAT_FLAG_CAN_SWITCH);
}

int8 GetNextSwitchableEmptySeat(Vehicle const* vehicle, int8 seatId, bool next)
{
    auto seat = vehicle->Seats.find(seatId);
    if (seat == vehicle->Seats.end())
        return -1;

    do
    {
        if (next)
        {
            ++seat;
            if (seat == vehicle->Seats.end())
                seat = vehicle->Seats.begin();
        }
        else
        {
            if (seat == vehicle->Seats.begin())
                seat = vehicle->Seats.end();

            --seat;
        }

        if (seat->first == seatId)
            return -1;
    } while (!seat->second.IsEmpty() || !seat->second.SeatInfo->CanSwitchFromSeat());

    return seat->first;
}
}

void WorldSession::HandleDismissControlledVehicle(WorldPacket& recvData)
{
    LOG_DEBUG("network", "WORLD: Recvd CMSG_DISMISS_CONTROLLED_VEHICLE");

    ObjectGuid vehicleGUID = _player->GetCharmGUID();

    if (!vehicleGUID)                                       // something wrong here...
    {
        recvData.rfinish();                                // prevent warnings spam
        return;
    }

    ObjectGuid guid;
    recvData >> guid.ReadAsPacked();

    // pussywizard: typical check for incomming movement packets
    if (!_player->m_mover || !_player->m_mover->IsInWorld() || _player->m_mover->IsDuringRemoveFromWorld())
    {
        recvData.rfinish(); // prevent warnings spam
        _player->ExitVehicle(nullptr, true);
        return;
    }

    // The client dismisses the vehicle it moves
    if (guid != _player->m_mover->GetGUID())
    {
        recvData.rfinish(); // prevent warnings spam
        _player->SendOnCancelExpectedVehicleRideAura();
        return;
    }

    MovementInfo mi;
    mi.guid = guid;
    ReadMovementInfo(recvData, &mi);

    if (_player->m_mover->IsRooted()) // ReadMovementInfo removes it from a player's packet or a moving one
        mi.AddMovementFlag(MOVEMENTFLAG_ROOT);

    ProcessMovementInfo(mi, _player->m_mover, _player->m_mover->ToPlayer(), recvData);

    Vehicle* vehicle = _player->GetVehicle();
    if (!vehicle)
        return;

    // Same rule as CMSG_REQUEST_VEHICLE_EXIT
    VehicleSeatEntry const* seat = vehicle->GetSeatForPassenger(_player);
    if (!seat || !seat->CanEnterOrExit())
    {
        LOG_ERROR("network.opcode", "Player {} tried to dismiss vehicle {}, but seatflags {} don't permit leaving it.",
            _player->GetGUID().ToString(), vehicle->GetBase()->GetGUID().ToString(), seat ? seat->m_flags : 0);
        _player->SendOnCancelExpectedVehicleRideAura();
        return;
    }

    _player->ExitVehicle(nullptr, true);
}

void WorldSession::HandleChangeSeatsOnControlledVehicle(WorldPacket& recvData)
{
    LOG_DEBUG("network", "WORLD: Recvd CMSG_CHANGE_SEATS_ON_CONTROLLED_VEHICLE");

    Unit* vehicle_base = GetPlayer()->GetVehicleBase();
    if (!vehicle_base)
    {
        recvData.rfinish();                                // prevent warnings spam
        return;
    }

    Vehicle* vehicle = GetPlayer()->GetVehicle();
    VehicleSeatEntry const* seat = vehicle->GetSeatForPassenger(GetPlayer());
    if (!seat->CanSwitchFromSeat())
    {
        recvData.rfinish();                                // prevent warnings spam
        LOG_ERROR("network.opcode", "HandleChangeSeatsOnControlledVehicle, Opcode: {}, Player {} tried to switch seats but current seatflags {} don't permit that.",
                       recvData.GetOpcode(), GetPlayer()->GetGUID().ToString(), seat->m_flags);
        if (recvData.GetOpcode() == CMSG_CHANGE_SEATS_ON_CONTROLLED_VEHICLE)
            GetPlayer()->SendOnCancelExpectedVehicleRideAura();

        return;
    }

    switch (recvData.GetOpcode())
    {
        case CMSG_REQUEST_VEHICLE_PREV_SEAT:
            if (int8 nextSeat = GetNextSwitchableEmptySeat(vehicle, GetPlayer()->GetTransSeat(), false); nextSeat >= 0)
                GetPlayer()->ChangeSeat(nextSeat);

            break;
        case CMSG_REQUEST_VEHICLE_NEXT_SEAT:
            if (int8 nextSeat = GetNextSwitchableEmptySeat(vehicle, GetPlayer()->GetTransSeat(), true); nextSeat >= 0)
                GetPlayer()->ChangeSeat(nextSeat);

            break;
        case CMSG_CHANGE_SEATS_ON_CONTROLLED_VEHICLE:
            {
                ObjectGuid guid;        // current vehicle guid
                recvData >> guid.ReadAsPacked();

                // Sent by the driver, who moves the vehicle
                if (vehicle_base->GetGUID() != guid || vehicle_base != GetPlayer()->m_mover)
                {
                    recvData.rfinish(); // prevent warnings spam
                    GetPlayer()->SendOnCancelExpectedVehicleRideAura();
                    return;
                }

                MovementInfo movementInfo;
                movementInfo.guid = guid;
                ReadMovementInfo(recvData, &movementInfo);
                // The server keeps the movement info of a seat riding on a vehicle; a client may send it without the
                // transport
                if (!vehicle_base->GetVehicle())
                {
                    if (vehicle_base->IsRooted()) // as in CMSG_DISMISS_CONTROLLED_VEHICLE
                        movementInfo.AddMovementFlag(MOVEMENTFLAG_ROOT);

                    ProcessMovementInfo(movementInfo, vehicle_base, vehicle_base->ToPlayer(), recvData);
                }

                ObjectGuid accessory;        //  accessory guid
                recvData >> accessory.ReadAsPacked();

                int8 seatId;
                recvData >> seatId;

                if (!accessory)
                {
                    int8 const nextSeat = GetNextSwitchableEmptySeat(vehicle, GetPlayer()->GetTransSeat(), seatId > 0);
                    if (nextSeat >= 0)
                        GetPlayer()->ChangeSeat(nextSeat);
                    else
                        GetPlayer()->SendOnCancelExpectedVehicleRideAura();
                }
                else if (accessory == vehicle_base->GetGUID())
                {
                    if (CanSwitchToSeat(vehicle_base, vehicle_base, seatId))
                        GetPlayer()->ChangeSeat(seatId);
                    else
                        GetPlayer()->SendOnCancelExpectedVehicleRideAura();
                }
                else
                {
                    Unit* vehUnit = ObjectAccessor::GetUnit(*GetPlayer(), accessory);
                    if (vehUnit && CanSwitchToSeat(vehicle_base, vehUnit, seatId))
                        vehUnit->HandleSpellClick(GetPlayer(), seatId);

                    if (!vehUnit || GetPlayer()->GetVehicleBase() != vehUnit)
                        GetPlayer()->SendOnCancelExpectedVehicleRideAura();
                }
                break;
            }
        case CMSG_REQUEST_VEHICLE_SWITCH_SEAT:
            {
                ObjectGuid guid;        // current vehicle guid
                recvData >> guid.ReadAsPacked();

                int8 seatId;
                recvData >> seatId;

                if (vehicle_base->GetGUID() == guid)
                {
                    if (CanSwitchToSeat(vehicle_base, vehicle_base, seatId))
                        GetPlayer()->ChangeSeat(seatId);
                }
                else if (Unit* vehUnit = ObjectAccessor::GetUnit(*GetPlayer(), guid))
                {
                    if (CanSwitchToSeat(vehicle_base, vehUnit, seatId))
                        vehUnit->HandleSpellClick(GetPlayer(), seatId);
                }
                break;
            }
        default:
            break;
    }
}

void WorldSession::HandleEnterPlayerVehicle(WorldPacket& data)
{
    // Read guid
    ObjectGuid guid;
    data >> guid;

    if (Player* player = ObjectAccessor::GetPlayer(*_player, guid))
    {
        if (player == _player)
            return;

        Vehicle* vehicle = player->GetVehicleKit();
        if (!vehicle || !vehicle->IsBoardableByPlayers() || !vehicle->GetAvailableSeatCount())
            return;

        if (_player->IsInCombat())
            return;

        if (!player->IsInRaidWith(_player))
            return;
        if (!player->IsWithinDistInMap(_player, INTERACTION_DISTANCE))
            return;
        // Xinef:
        if (!_player->FindMap() || _player->FindMap()->IsBattleArena())
            return;

        if (Vehicle* currentVehicle = _player->GetVehicle())
        {
            VehicleSeatEntry const* seat = currentVehicle->GetSeatForPassenger(_player);
            if (!seat || !seat->CanEnterOrExit())
                return;
        }

        _player->EnterVehicle(player);
    }
}

void WorldSession::HandleEjectPassenger(WorldPacket& data)
{
    ObjectGuid guid;
    data >> guid;

    Unit* passenger = ObjectAccessor::GetUnit(*_player, guid);
    if (!passenger)
    {
        LOG_ERROR("network.opcode", "Player {} tried to eject {} from vehicle, but the latter was not found in world!",
            _player->GetGUID().ToString(), guid.ToString());
        return;
    }

    // The client offers the passengers of the unit it moves: the vehicle the player drives, or its own mount
    if (!IsPassengerOf(passenger, _player->m_mover))
    {
        LOG_ERROR("network.opcode", "Player {} tried to eject {}, but the latter does not ride on the player's vehicle",
            _player->GetGUID().ToString(), guid.ToString());
        return;
    }

    VehicleSeatEntry const* seat = passenger->GetVehicle()->GetSeatForPassenger(passenger);
    if (!seat || !seat->IsEjectable())
    {
        LOG_ERROR("network.opcode", "Player {} attempted to eject {} from non-ejectable seat.",
            _player->GetGUID().ToString(), guid.ToString());
        return;
    }

    passenger->ExitVehicle();
}

void WorldSession::HandleRequestVehicleExit(WorldPacket& /*recvData*/)
{
    LOG_DEBUG("network", "WORLD: Recvd CMSG_REQUEST_VEHICLE_EXIT");

    if (Vehicle* vehicle = GetPlayer()->GetVehicle())
    {
        if (VehicleSeatEntry const* seat = vehicle->GetSeatForPassenger(GetPlayer()))
        {
            if (seat->CanEnterOrExit())
                GetPlayer()->ExitVehicle(nullptr, true);
            else
                LOG_ERROR("network.opcode", "Player {} tried to exit vehicle, but seatflags {} (ID: {}) don't permit that.",
                               GetPlayer()->GetGUID().ToString(), seat->m_ID, seat->m_flags);
        }
    }
}
