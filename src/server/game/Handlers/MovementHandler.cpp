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

#include "AreaDefines.h"
#include "ArenaSpectator.h"
#include "Battleground.h"
#include "BattlegroundMgr.h"
#include "CellImpl.h"
#include "Chat.h"
#include "Corpse.h"
#include "DBCStores.h"
#include "GameTime.h"
#include "InstanceSaveMgr.h"
#include "Log.h"
#include "MapMgr.h"
#include "MathUtil.h"
#include "MoveSpline.h"
#include "ObjectGuid.h"
#include "ObjectMgr.h"
#include "Opcodes.h"
#include "Pet.h"
#include "Player.h"
#include "PlayerMovementMgr.h"
#include "ScriptMgr.h"
#include "SpellAuras.h"
#include "Transport.h"
#include "Unit.h"
#include "UnitDefines.h"
#include "UpdateData.h"
#include "Vehicle.h"
#include "WaypointMovementGenerator.h"
#include "WorldConfig.h"
#include "WorldPacket.h"
#include "WorldSession.h"

#define MOVEMENT_PACKET_TIME_DELAY 0

namespace
{
    constexpr float TRANSPORT_BOARD_DEFAULT_RADIUS = 100.0f;
    constexpr float TRANSPORT_BOARD_TOLERANCE = 50.0f;
    constexpr float ROOT_MOVE_TOLERANCE = 0.5f;
    constexpr uint32 ROOT_FORBIDDEN_MOVEMENT_FLAGS = MOVEMENTFLAG_MASK_MOVING &
        ~(MOVEMENTFLAG_PITCH_UP | MOVEMENTFLAG_PITCH_DOWN | MOVEMENTFLAG_FALLING | MOVEMENTFLAG_FALLING_FAR);
    constexpr uint32 FALL_CONTINUING_MOVEMENT_FLAGS = MOVEMENTFLAG_FALLING | MOVEMENTFLAG_SWIMMING |
        MOVEMENTFLAG_FLYING | MOVEMENTFLAG_CAN_FLY | MOVEMENTFLAG_DISABLE_GRAVITY | MOVEMENTFLAG_ONTRANSPORT;

    bool IsWithinTransportBoardingRange(Position const& moverPos, Transport const* transport)
    {
        float radius = TRANSPORT_BOARD_DEFAULT_RADIUS;
        if (GameObjectTemplate const* goInfo = transport->GetGOInfo())
        {
            if (GameObjectDisplayInfoEntry const* displayInfo =
                sGameObjectDisplayInfoStore.LookupEntry(goInfo->displayId))
            {
                if (displayInfo->minX != displayInfo->maxX || displayInfo->minY != displayInfo->maxY ||
                    displayInfo->minZ != displayInfo->maxZ)
                {
                    float const rx = std::max(std::fabs(displayInfo->minX), std::fabs(displayInfo->maxX));
                    float const ry = std::max(std::fabs(displayInfo->minY), std::fabs(displayInfo->maxY));
                    float const rz = std::max(std::fabs(displayInfo->minZ), std::fabs(displayInfo->maxZ));
                    radius = std::sqrt(rx * rx + ry * ry + rz * rz) * transport->GetObjectScale();
                }
            }
        }

        return transport->GetExactDist(&moverPos) <= radius + TRANSPORT_BOARD_TOLERANCE;
    }

    // A player's own speed ack without usable movement data (the player moves a vehicle, or a spline moves the player):
    // nearby players only get the speed the server has set
    void RelayOwnSpeedWithoutMovement(Player* player, UnitMoveType moveType)
    {
        if (!player->HasBroadcastRecipients(player))
            return;

        WorldPacket data(SetSpeed2Opc_table[moveType][static_cast<size_t>(SpeedOpcodeIndex::NPC)], 12);
        data << player->GetPackGUID();
        data << player->GetSpeed(moveType);
        player->SendMessageToSet(&data, player);
    }
}

void WorldSession::HandleMoveWorldportAckOpcode(WorldPacket& /*recvData*/)
{
    LOG_DEBUG("network", "WORLD: got MSG_MOVE_WORLDPORT_ACK.");
    HandleMoveWorldportAck();
}

void WorldSession::HandleMoveWorldportAck()
{
    // ignore unexpected far teleports
    if (!GetPlayer()->GetMovementMgr().IsBeingTeleportedFar())
        return;

    GetPlayer()->GetMovementMgr().SetSemaphoreTeleportFar(0);

    // get the teleport destination
    WorldLocation const& loc = GetPlayer()->GetMovementMgr().GetTeleportDest();

    // possible errors in the coordinate validity check
    if (!MapMgr::IsValidMapCoord(loc))
    {
        KickPlayer("!MapMgr::IsValidMapCoord(loc)");
        return;
    }

    // get the destination map entry, not the current one, this will fix homebind and reset greeting
    MapEntry const* mEntry = sMapStore.LookupEntry(loc.GetMapId());
    InstanceTemplate const* mInstance = sObjectMgr->GetInstanceTemplate(loc.GetMapId());

    Map* oldMap = GetPlayer()->GetMap();
    if (GetPlayer()->IsInWorld())
    {
        LOG_ERROR("network.opcode", "Player (Name {}) is still in world when teleported from map {} to new map {}", GetPlayer()->GetName(), oldMap->GetId(), loc.GetMapId());
        oldMap->RemovePlayerFromMap(GetPlayer(), false);
    }

    // reset instance validity, except if going to an instance inside an instance
    if (!GetPlayer()->m_InstanceValid && !mInstance)
    {
        GetPlayer()->m_InstanceValid = true;
        // pussywizard: m_InstanceValid can be false only by leaving a group in an instance => so remove temp binds that could not be removed because player was still on the map!
        if (!sInstanceSaveMgr->PlayerIsPermBoundToInstance(GetPlayer()->GetGUID(), oldMap->GetId(), oldMap->GetDifficulty()))
            sInstanceSaveMgr->PlayerUnbindInstance(GetPlayer()->GetGUID(), oldMap->GetId(), oldMap->GetDifficulty(), true);
    }

    // A summon pins the dungeon copy it was accepted for: if that copy was reset during the
    // loading screen, the player goes home instead of into a fresh copy.
    uint32 pinnedInstanceId = GetPlayer()->GetMovementMgr().GetTeleportDestInstanceId();
    bool pinnedCopyGone = pinnedInstanceId && mEntry->IsDungeon() && pinnedInstanceId !=
        sInstanceSaveMgr->PlayerGetDestinationInstanceId(GetPlayer(), loc.GetMapId(), GetPlayer()->GetDifficulty(mEntry->IsRaid()));

    // relocate the player to the teleport destination
    Map* newMap = pinnedCopyGone ? nullptr : sMapMgr->CreateMap(loc.GetMapId(), GetPlayer());
    // the CanEnter checks are done in TeleporTo but conditions may change
    // while the player is in transit, for example the map may get full
    if (!newMap || newMap->CannotEnter(GetPlayer(), false))
    {
        if (pinnedCopyGone)
            LOG_DEBUG("maps", "Instance {} of map {} was reset while player {} was loading into it, porting player to homebind", pinnedInstanceId, loc.GetMapId(), GetPlayer()->GetGUID().ToString());
        else
            LOG_ERROR("network.opcode", "Map {} could not be created for player {}, porting player to homebind", loc.GetMapId(), GetPlayer()->GetGUID().ToString());

        // newInstance: off the map, the player still has the old map id, and a near teleport would never add them back to one
        GetPlayer()->GetMovementMgr().TeleportTo(GetPlayer()->m_homebindMapId, GetPlayer()->m_homebindX, GetPlayer()->m_homebindY, GetPlayer()->m_homebindZ, GetPlayer()->GetOrientation(), 0, nullptr, true);
        return;
    }

    float z = loc.GetPositionZ() + GetPlayer()->GetHoverHeight();
    GetPlayer()->Relocate(loc.GetPositionX(), loc.GetPositionY(), z, loc.GetOrientation());

    GetPlayer()->ResetMap();
    GetPlayer()->SetMap(newMap);

    GetPlayer()->UpdatePositionData();

    GetPlayer()->SendInitialPacketsBeforeAddToMap();

    // Clear non-uber commentator mode before CREATE_OBJECT2 unless entering an arena as a spectator.
    bool const enteringSpectatedArena = newMap->IsBattleArena() && ((BattlegroundMap*)newMap)->GetBG()
        && _player->HasPendingSpectatorForBG(((BattlegroundMap*)newMap)->GetInstanceId());
    bool const keepNonUberCommentator = enteringSpectatedArena
        && sWorld->getBoolConfig(CONFIG_ARENA_COMMENTATOR_ENABLE);
    bool const clearedNonUberCommentator = !keepNonUberCommentator && _player->IsCommentator()
        && !_player->IsCommentatorUber();
    if (clearedNonUberCommentator)
        _player->SetCommentator(false);

    if (GetPlayer()->GetMovementMgr().GetPendingFlightChange() <= GetPlayer()->GetMovementMgr().GetMapChangeOrderCounter())
    {
        if (!GetPlayer()->HasIncreaseMountedFlightSpeedAura() && !GetPlayer()->HasFlyAura())
            GetPlayer()->m_movementInfo.RemoveMovementFlag(MOVEMENTFLAG_CAN_FLY);
    }

    if (!GetPlayer()->GetMap()->AddPlayerToMap(GetPlayer()))
    {
        LOG_ERROR("network.opcode", "WORLD: failed to teleport player {} ({}) to map {} because of unknown reason!",
            GetPlayer()->GetName(), GetPlayer()->GetGUID().ToString(), loc.GetMapId());
        GetPlayer()->ResetMap();
        GetPlayer()->SetMap(oldMap);
        GetPlayer()->GetMovementMgr().TeleportTo(GetPlayer()->m_homebindMapId, GetPlayer()->m_homebindX, GetPlayer()->m_homebindY, GetPlayer()->m_homebindZ, GetPlayer()->GetOrientation());
        return;
    }

    oldMap->AfterPlayerUnlinkFromMap();

    // pussywizard: transport teleport couldn't teleport us to the same map (some other teleport pending, reqs not met, etc.), but we still have transport set until player moves! clear it if map differs (crashfix)
    if (Transport* t = _player->GetTransport())
        if (!t->IsInMap(_player))
        {
            // Client was never told to destroy its own transport
            // Destroy it now or it keeps a phantom copy of the transport on the new map
            UpdateData transData;
            t->BuildOutOfRangeUpdateBlock(&transData);
            WorldPacket packet;
            transData.BuildPacket(packet);
            _player->SendDirectMessage(&packet);

            t->RemovePassenger(_player);
            _player->m_transport = nullptr;
            _player->m_movementInfo.transport.Reset();
            _player->m_movementInfo.RemoveMovementFlag(MOVEMENTFLAG_ONTRANSPORT);
        }

    if (_player->GetThreatMgr().IsThreateningAnyone())
        _player->GetThreatMgr().RemoveMeFromThreatLists(); // pussywizard: multithreading crashfix

    CellCoord pair(Acore::ComputeCellCoord(GetPlayer()->GetPositionX(), GetPlayer()->GetPositionY()));
    Cell cell(pair);
    if (!GridCoord(cell.GridX(), cell.GridY()).IsCoordValid())
    {
        KickPlayer("!GridCoord(cell.GridX(), cell.GridY()).IsCoordValid()");
        return;
    }
    newMap->LoadGrid(GetPlayer()->GetPositionX(), GetPlayer()->GetPositionY());

    // pussywizard: player supposed to enter bg map
    if (_player->InBattleground())
    {
        // but landed on another map, cleanup data
        if (!mEntry->IsBattlegroundOrArena())
        {
            // release the unconsumed invite, otherwise the BG never satisfies its empty + uninvited deletion gate
            if (Battleground* bg = _player->GetBattleground(true))
                if (_player->IsInvitedForBattlegroundInstance(bg->GetInstanceID()))
                {
                    BattlegroundTypeId bgTypeId = bg->GetBgTypeID();
                    BattlegroundQueueTypeId queueTypeId = BattlegroundMgr::BGQueueTypeId(bgTypeId, bg->GetArenaType());
                    bg->DecreaseInvitedCount(_player->GetBgTeamId());
                    _player->RemoveBattlegroundQueueId(queueTypeId);

                    if (bg->HasFreeSlots())
                    {
                        bg->AddToBGFreeSlotQueue();
                        if (bg->isBattleground())
                            sBattlegroundMgr->ScheduleQueueUpdate(0, 0, queueTypeId, bgTypeId, bg->GetBracketId());
                    }
                }

            _player->SetBattlegroundId(0, BATTLEGROUND_TYPE_NONE, PLAYER_MAX_BATTLEGROUND_QUEUES, false, false, TEAM_NEUTRAL);
        }
        // everything ok
        else if (Battleground* bg = _player->GetBattleground())
        {
            if (_player->IsInvitedForBattlegroundInstance()) // GMs are not invited, so they are not added to participants
                bg->AddPlayer(_player);
        }
    }

    // pussywizard: arena spectator stuff
    {
        if (enteringSpectatedArena)
        {
            _player->ClearReceivedSpectatorResetFor();
            _player->SetIsSpectator(true);
            ArenaSpectator::SendCommand(_player, "%sENABLE", SPECTATOR_ADDON_PREFIX);
            ((BattlegroundMap*)newMap)->GetBG()->AddSpectator(_player);
            ArenaSpectator::HandleResetCommand(_player);

            // The client switches to the commentator camera on its own; give it the arena and its roster.
            if (sWorld->getBoolConfig(CONFIG_ARENA_COMMENTATOR_ENABLE) && _player->IsCommentator())
            {
                ArenaSpectator::SendCommentatorMapInfo(_player, ((BattlegroundMap*)newMap)->GetBG());
                ArenaSpectator::SendCommentatorPlayerInfo(_player, ((BattlegroundMap*)newMap)->GetBG());
            }
        }
        else
        {
            // Set when the player comes back from the arena it spectated.
            bool const leftSpectatedArena = _player->IsSpectator();
            _player->SetIsSpectator(false);

            // The client kept camera view 6 from the arena; tell it to switch back.
            if (clearedNonUberCommentator && leftSpectatedArena)
                ArenaSpectator::SendCommentatorStateChanged(_player, false);
        }

        GetPlayer()->SetPendingSpectatorForBG(0);

        if (uint32 inviteInstanceId = _player->GetPendingSpectatorInviteInstanceId())
        {
            if (Battleground* tbg = sBattlegroundMgr->GetBattleground(inviteInstanceId, BATTLEGROUND_TYPE_NONE))
                tbg->RemoveToBeTeleported(_player->GetGUID());
            _player->SetPendingSpectatorInviteInstanceId(0);
        }
    }

    // xinef: do this again, player can be teleported inside bg->AddPlayer(_player)!!!!
    CellCoord pair2(Acore::ComputeCellCoord(GetPlayer()->GetPositionX(), GetPlayer()->GetPositionY()));
    Cell cell2(pair2);
    if (!GridCoord(cell2.GridX(), cell2.GridY()).IsCoordValid())
    {
        KickPlayer("!GridCoord(cell2.GridX(), cell2.GridY()).IsCoordValid()");
        return;
    }
    newMap->LoadGrid(GetPlayer()->GetPositionX(), GetPlayer()->GetPositionY());

    // Another copy of the same zone: UpdateZone has to send the world states of the new map
    if (GetPlayer()->m_zoneUpdateId == GetPlayer()->GetZoneId())
        GetPlayer()->m_zoneUpdateId = uint32(-1);

    GetPlayer()->SendInitialPacketsAfterAddToMap();

    // flight fast teleport case
    if (GetPlayer()->IsInFlight())
    {
        if (!GetPlayer()->InBattleground())
        {
            // short preparations to continue flight
            MovementGenerator* movementGenerator = GetPlayer()->GetMotionMaster()->top();
            movementGenerator->Initialize(GetPlayer());
            return;
        }

        // battleground state prepare, stop flight
        GetPlayer()->GetMotionMaster()->MovementExpired();
        GetPlayer()->CleanupAfterTaxiFlight();
    }

    // resurrect character at enter into instance where his corpse exist after add to map
    Corpse* corpse = GetPlayer()->GetMap()->GetCorpseByPlayer(GetPlayer()->GetGUID());
    if (corpse && corpse->GetType() != CORPSE_BONES)
    {
        if (mEntry->IsDungeon())
        {
            GetPlayer()->ResurrectPlayer(0.5f);
            GetPlayer()->SpawnCorpseBones();
        }
    }

    if (!corpse && mEntry->IsDungeon())
    {
        // resurrect character upon entering instance when the corpse is not available anymore
        if (GetPlayer()->GetCorpseLocation().GetMapId() == mEntry->MapID)
        {
            GetPlayer()->ResurrectPlayer(0.5f);
            GetPlayer()->RemoveCorpse();
        }
    }

    bool allowMount = !mEntry->IsDungeon() || mEntry->IsBattlegroundOrArena();
    if (mInstance)
    {
        Difficulty diff = newMap->GetDifficulty();
        if (MapDifficulty const* mapDiff = GetMapDifficultyData(mEntry->MapID, diff))
            if (mapDiff->resetTime)
                if (time_t timeReset = sInstanceSaveMgr->GetResetTimeFor(mEntry->MapID, diff))
                {
                    uint32 timeleft = uint32(timeReset - GameTime::GetGameTime().count());
                    GetPlayer()->SendInstanceResetWarning(mEntry->MapID, diff, timeleft, true);
                }
        allowMount = mInstance->AllowMount;
    }

    // mount allow check
    if (!allowMount)
        _player->RemoveAurasByType(SPELL_AURA_MOUNTED);

    // update zone immediately, otherwise leave channel will cause crash in mtmap
    uint32 newzone, newarea;
    GetPlayer()->GetZoneAndAreaId(newzone, newarea);
    GetPlayer()->UpdateZone(newzone, newarea);

    // honorless target
    if (GetPlayer()->pvpInfo.IsHostile)
        GetPlayer()->CastSpell(GetPlayer(), 2479, true);

    // in a friendly dungeon, anywhere else the timer started by UpdateZone runs out
    else if (mEntry->IsDungeon() && GetPlayer()->IsPvP() && !GetPlayer()->HasPlayerFlag(PLAYER_FLAGS_IN_PVP))
        GetPlayer()->UpdatePvP(false, false);

    // resummon pet
    GetPlayer()->ResummonPetTemporaryUnSummonedIfAny();

    //lets process all delayed operations on successful teleport
    GetPlayer()->ProcessDelayedOperations();
}

void WorldSession::HandleMoveTeleportAck(WorldPacket& recvData)
{
    LOG_DEBUG("network", "MSG_MOVE_TELEPORT_ACK");

    ObjectGuid guid;
    recvData >> guid.ReadAsPacked();

    uint32 counter, time;
    recvData >> counter >> time;
    LOG_DEBUG("network.opcode", "Guid {}", guid.ToString());
    LOG_DEBUG("network.opcode", "Counter {}, time {}", counter, time / IN_MILLISECONDS);

    // The client acks with its own player, even while it moves another unit (possess, vehicle). The ack of an
    // earlier teleport is ignored: the client has yet to apply the latest one
    if (guid != _player->GetGUID() || counter != _player->GetMovementMgr().GetNearTeleportAckCounter())
        return;

    // The server already finished this teleport after the timeout: the client now moves from its destination
    if (_player->GetMovementMgr().IsNearTeleportAckOverdue())
    {
        _player->GetMovementMgr().SetNearTeleportAckOverdue(false);
        return;
    }

    CompleteNearTeleport();
}

void WorldSession::CompleteNearTeleport()
{
    Player* plMover = _player;

    if (!plMover->GetMovementMgr().IsBeingTeleportedNear())
        return;

    plMover->GetMovementMgr().SetSemaphoreTeleportNear(0);

    uint32 old_zone = plMover->GetZoneId();

    WorldLocation const& dest = plMover->GetMovementMgr().GetTeleportDest();
    Position oldPos(*plMover);

    plMover->UpdatePosition(dest, true);

    plMover->GetMovementMgr().SetFallInformation(GameTime::GetGameTime().count(), dest.GetPositionZ());

    // xinef: teleport pets if they are not unsummoned
    if (Pet* pet = plMover->GetPet())
    {
        if (!pet->IsWithinDist3d(plMover, plMover->GetMap()->GetVisibilityRange() - 5.0f))
            pet->NearTeleportTo(plMover->GetPositionX(), plMover->GetPositionY(), plMover->GetPositionZ(), pet->GetOrientation());
    }

    plMover->TeleportControllableGuardiansToSelf();

    if (oldPos.GetExactDist2d(plMover) > 100.0f)
    {
        uint32 newzone, newarea;
        plMover->GetZoneAndAreaId(newzone, newarea);
        plMover->UpdateZone(newzone, newarea);

        // new zone
        if (old_zone != newzone)
        {
            // honorless target
            if (plMover->pvpInfo.IsHostile)
                plMover->CastSpell(plMover, 2479, true);
        }
    }

    // resummon pet
    GetPlayer()->ResummonPetTemporaryUnSummonedIfAny();

    //lets process all delayed operations on successful teleport
    GetPlayer()->ProcessDelayedOperations();

    plMover->GetMotionMaster()->ReinitializeMovement();

    // pussywizard: client forgets about losing control, resend it
    if (plMover->HasUnitState(UNIT_STATE_FLEEING | UNIT_STATE_CONFUSED) || plMover->IsCharmed()) // only in such cases SetClientControl(self, false) is sent
        plMover->SetClientControl(plMover, false, true);
}

void WorldSession::HandleMovementOpcodes(WorldPacket& recvData)
{
    uint16 opcode = recvData.GetOpcode();

    Unit* mover = _player->m_mover;

    ASSERT(mover);                      // there must always be a mover

    Player* plrMover = mover->ToPlayer();

    // ignore, waiting processing in WorldSession::HandleMoveWorldportAckOpcode and WorldSession::HandleMoveTeleportAck
    if (plrMover && plrMover->GetMovementMgr().IsAwaitingTeleportAck())
    {
        recvData.rfinish();                     // prevent warnings spam
        return;
    }

    /* extract packet */
    ObjectGuid guid;
    recvData >> guid.ReadAsPacked();

    // prevent tampered movement data
    if (!guid || guid != mover->GetGUID())
    {
        recvData.rfinish();                     // prevent warnings spam
        return;
    }

    // pussywizard: typical check for incomming movement packets | prevent tampered movement data
    if (!mover || !(mover->IsInWorld()) || mover->IsDuringRemoveFromWorld() || guid != mover->GetGUID())
    {
        recvData.rfinish();                     // prevent warnings spam
        return;
    }

    // Drop movement while the server has revoked client control
    if (mover->HasUnitState(UNIT_STATE_FLEEING | UNIT_STATE_CONFUSED) ||
        (plrMover == _player && _player->IsCharmed()))
    {
        recvData.rfinish();                     // prevent warnings spam
        return;
    }

    MovementInfo movementInfo;
    movementInfo.guid = guid;
    ReadMovementInfo(recvData, &movementInfo);

    if (!ProcessMovementInfo(movementInfo, mover, plrMover, recvData))
    {
        recvData.rfinish();                     // prevent warnings spam
        return;
    }

    if (opcode == CMSG_MOVE_FALL_RESET || opcode == CMSG_MOVE_CHNG_TRANSPORT)
        return;

    /* process position-change */
    if (!mover->HasBroadcastRecipients(_player))
        return;

    // Clients don't handle CMSG_MOVE_SET_FLY from the server: a heartbeat tells them that the mover started or
    // stopped flying
    WorldPacket data(opcode == CMSG_MOVE_SET_FLY ? uint16(MSG_MOVE_HEARTBEAT) : opcode, recvData.size());
    WriteMovementInfo(&data, &movementInfo);
    mover->SendMessageToSet(&data, _player);
}

void WorldSession::SynchronizeMovement(MovementInfo& movementInfo)
{
    int64 movementTime = (int64)movementInfo.time + _timeSyncClockDelta;
    if (_timeSyncClockDelta == 0 || movementTime < 0 || movementTime > 0xFFFFFFFF)
    {
        LOG_INFO("misc", "The computed movement time using clockDelta is erronous. Using fallback instead");
        movementInfo.time = getMSTime();
    }
    else
    {
        movementInfo.time = (uint32)movementTime;
    }
}

void WorldSession::HandleMoverRelocation(MovementInfo& movementInfo, Unit* mover)
{
    SynchronizeMovement(movementInfo);

    Position const oldPos = mover->GetPosition();

    if (movementInfo.HasMovementFlag(MOVEMENTFLAG_ONTRANSPORT))
    {
        // if we boarded a transport, add us to it (generalized for both players and creatures)
        if (!mover->GetTransport())
        {
            if (Transport* transport = mover->GetMap()->GetTransport(movementInfo.transport.guid))
            {
                if (IsWithinTransportBoardingRange(oldPos, transport))
                {
                    mover->SetTransport(transport);
                    transport->AddPassenger(mover);
                }
            }
        }
        else if (mover->GetTransport()->GetGUID() != movementInfo.transport.guid)
        {
            // Switching transports
            bool foundNewTransport = false;
            mover->GetTransport()->RemovePassenger(mover);
            if (Transport* transport = mover->GetMap()->GetTransport(movementInfo.transport.guid))
            {
                if (IsWithinTransportBoardingRange(oldPos, transport))
                {
                    foundNewTransport = true;
                    mover->SetTransport(transport);
                    transport->AddPassenger(mover);
                }
            }

            if (!foundNewTransport)
                mover->SetTransport(nullptr);
        }

        Unit const* vehicleBase = mover->GetVehicleBase();
        if (!mover->GetTransport() && (!vehicleBase || movementInfo.transport.guid != vehicleBase->GetGUID()))
        {
            movementInfo.RemoveMovementFlag(MOVEMENTFLAG_ONTRANSPORT);
            movementInfo.transport.Reset();
        }
    }
    else
    {
        // if we were on a transport, leave (handles both players and creatures)
        if (Transport* transport = mover->GetTransport())
        {
            if (mover->IsPlayer())
                sScriptMgr->AnticheatSetUnderACKmount(mover->ToPlayer()); // just for safe

            transport->RemovePassenger(mover);
            mover->SetTransport(nullptr);
            movementInfo.transport.Reset();
        }
    }

    mover->m_movementInfo = movementInfo;

    mover->UpdatePosition(movementInfo.pos);

    // Some vehicles allow the passenger to turn by himself
    if (Vehicle* vehicle = mover->GetVehicle())
    {
        if (VehicleSeatEntry const* seat = vehicle->GetSeatForPassenger(mover))
        {
            if (seat->m_flags & VEHICLE_SEAT_FLAG_ALLOW_TURNING && movementInfo.pos.GetOrientation() != mover->GetOrientation())
            {
                mover->SetOrientation(movementInfo.pos.GetOrientation());
                mover->RemoveAurasWithInterruptFlags(AURA_INTERRUPT_FLAG_TURNING);
            }
        }
    }

    if (Player* plrMover = mover->ToPlayer()) // nothing is charmed, or player charmed
    {
        if (movementInfo.pos.GetPositionZ() < plrMover->GetMap()->GetMinHeight(movementInfo.pos.GetPositionX(), movementInfo.pos.GetPositionY()))
        {
            if (!plrMover->GetBattleground() || !plrMover->GetBattleground()->HandlePlayerUnderMap(plrMover))
            {
                if (plrMover->IsAlive())
                {
                    // The Oculus under map case is handled by areatrigger (5001) and should not kill the player
                    if (plrMover->GetMapId() == MAP_THE_OCULUS)
                        return;

                    plrMover->SetPlayerFlag(PLAYER_FLAGS_IS_OUT_OF_BOUNDS);
                    plrMover->EnvironmentalDamage(DAMAGE_FALL_TO_VOID, plrMover->GetMaxHealth());
                    // player can be alive if GM
                    if (plrMover->IsAlive())
                        plrMover->KillPlayer();
                }
                // Rescue only released ghosts: teleporting an unreleased body would move the corpse
                // out of instances (e.g. Eye of Eternity platform destruction, issue #25757).
                else if (plrMover->HasPlayerFlag(PLAYER_FLAGS_GHOST) && !plrMover->HasPlayerFlag(PLAYER_FLAGS_IS_OUT_OF_BOUNDS))
                    plrMover->RepopAtGraveyard();
            }
        }
    }
}

bool WorldSession::VerifyMovementPosition(MovementInfo const& movementInfo, Player* plrMover) const
{
    bool valid = movementInfo.pos.IsPositionValid();
    if (valid && movementInfo.HasMovementFlag(MOVEMENTFLAG_ONTRANSPORT))
    {
        // pos is the world position and transport.pos the offset on the transport (the seat offset on a vehicle): a
        // sanity bound keeps their sum on the map
        Position const& offset = movementInfo.transport.pos;
        valid = Acore::IsValidMapCoord(movementInfo.pos.GetPositionX() + offset.GetPositionX(),
            movementInfo.pos.GetPositionY() + offset.GetPositionY(),
            movementInfo.pos.GetPositionZ() + offset.GetPositionZ(),
            movementInfo.pos.GetOrientation() + offset.GetOrientation());
    }

    if (!valid && plrMover)
        sScriptMgr->AnticheatUpdateMovementInfo(plrMover, movementInfo);

    return valid;
}

bool WorldSession::VerifyMovementInfo(MovementInfo const& movementInfo, Player* plrMover, Unit* mover, Opcodes opcode) const
{
    if (!VerifyMovementPosition(movementInfo, plrMover))
        return false;

    // Ignore out-of-map positions sent while controlling another player.
    if (Player const* controlledPlayer = mover->ToPlayer(); controlledPlayer && controlledPlayer != _player)
    {
        Map const* map = controlledPlayer->FindMap();
        if (!map)
            return false;

        if (movementInfo.pos.GetPositionZ() < map->GetMinHeight(movementInfo.pos.GetPositionX(),
                                                                movementInfo.pos.GetPositionY()))
            return false;
    }

    if (!mover->movespline->Finalized())
    {
        if (!mover->movespline->isBoarding() || (opcode != CMSG_FORCE_MOVE_UNROOT_ACK && opcode != CMSG_FORCE_MOVE_ROOT_ACK))
            return false;
    }

    // Xinef: do not allow to move with UNIT_FLAG_DISABLE_MOVE
    if (mover->HasUnitFlag(UNIT_FLAG_DISABLE_MOVE))
    {
        // Xinef: skip moving packets
        if (movementInfo.HasMovementFlag(MOVEMENTFLAG_MASK_CHANGING_POSITION))
        {
            if (plrMover)
            {
                sScriptMgr->AnticheatUpdateMovementInfo(plrMover, movementInfo);
            }
            return false;
        }
    }

    bool jumpopcode = false;
    if (opcode == MSG_MOVE_JUMP)
    {
        jumpopcode = true;
        if (plrMover && !sScriptMgr->AnticheatHandleDoubleJump(plrMover, mover))
        {
            plrMover->GetSession()->KickPlayer();
            return false;
        }
    }

    /* start some hack detection */
    if (plrMover && !sScriptMgr->AnticheatCheckMovementInfo(plrMover, movementInfo, mover, jumpopcode))
    {
        plrMover->GetSession()->KickPlayer();
        return false;
    }

    if (movementInfo.HasMovementFlag(MOVEMENTFLAG_ONTRANSPORT))
    {
        // We were teleported, skip packets that were broadcast before teleport
        if (movementInfo.pos.GetExactDist2d(mover) > SIZE_OF_GRIDS)
        {
            if (plrMover)
            {
                sScriptMgr->AnticheatUpdateMovementInfo(plrMover, movementInfo);
                //LOG_INFO("anticheat", "MovementHandler:: 2 We were teleported, skip packets that were broadcast before teleport");
            }
            return false;
        }
    }

    // rooted mover sent packet without root or moving AND root - ignore, due to client crash possibility
    if (opcode != CMSG_FORCE_MOVE_UNROOT_ACK)
        if (mover->IsRooted() && (!movementInfo.HasMovementFlag(MOVEMENTFLAG_ROOT) ||
            movementInfo.HasMovementFlag(MOVEMENTFLAG_MASK_CHANGING_POSITION)))
            return false;

    if (Player const* playerMover = mover->ToPlayer();
        opcode != CMSG_FORCE_MOVE_ROOT_ACK && playerMover && playerMover->GetMovementMgr().IsRootEnforced())
    {
        if (movementInfo.HasMovementFlag(ROOT_FORBIDDEN_MOVEMENT_FLAGS))
            return false;

        if (!mover->GetVehicle())
        {
            if (Transport const* transport = mover->GetTransport())
            {
                if (movementInfo.HasMovementFlag(MOVEMENTFLAG_ONTRANSPORT) &&
                    movementInfo.transport.guid == transport->GetGUID())
                {
                    if (movementInfo.transport.pos.GetExactDist2d(&mover->m_movementInfo.transport.pos) >
                        ROOT_MOVE_TOLERANCE)
                        return false;
                }
                else if (movementInfo.pos.GetExactDist2d(mover) > ROOT_MOVE_TOLERANCE)
                    return false;
            }
            else if (movementInfo.pos.GetExactDist2d(mover) > ROOT_MOVE_TOLERANCE)
                return false;
        }
    }

    return true;
}

// An ack whose movement ProcessMovementInfo ignored for a pending or unacked near teleport still tells nearby players
// about the change (speed, collision height, flags, root): they learn it from this relay only. It carries the server's
// state for after the teleport: position, the status flags TeleportTo keeps, and the transport the player is on.
// Only ackFlags, the flag a flag ack answers, comes from the client. Like every relay of a player's packet it never
// carries MOVEMENTFLAG_ROOT (ReadMovementInfo strips it): MSG_MOVE_ROOT / MSG_MOVE_UNROOT say it.
void WorldSession::RelayAckDuringTeleport(Player* plrMover, Opcodes relayOpcode, MovementInfo const& ack,
                                          uint32 ackFlags, Optional<float> value)
{
    if (!plrMover || !plrMover->GetMovementMgr().IsAwaitingTeleportAck() || plrMover->GetMovementMgr().IsBeingTeleportedFar())
        return;

    if (!plrMover->HasBroadcastRecipients(_player))
        return;

    MovementInfo relay;
    relay.guid = plrMover->GetGUID();
    relay.flags = plrMover->GetUnitMovementFlags() & MOVEMENTFLAG_MASK_HAS_PLAYER_STATUS_OPCODE & ~MOVEMENTFLAG_ROOT;
    relay.time = getMSTime();

    if (plrMover->GetMovementMgr().IsBeingTeleportedNear())
        relay.pos.Relocate(plrMover->GetMovementMgr().GetTeleportDest());
    else
        relay.pos.Relocate(plrMover->GetPosition());

    if (Transport* transport = plrMover->GetTransport())
    {
        float x, y, z, o;
        relay.pos.GetPosition(x, y, z, o);
        transport->CalculatePassengerOffset(x, y, z, &o);
        relay.AddMovementFlag(MOVEMENTFLAG_ONTRANSPORT);
        relay.transport.guid = transport->GetGUID();
        relay.transport.pos.Relocate(x, y, z, o);
    }

    relay.RemoveMovementFlag(ackFlags);
    relay.AddMovementFlag(ack.GetMovementFlags() & ackFlags);

    WorldPacket data(relayOpcode, 64);
    WriteMovementInfo(&data, &relay);
    if (value)
        data << *value;

    plrMover->SendMessageToSet(&data, _player);
}

bool WorldSession::ProcessMovementInfo(MovementInfo& movementInfo, Unit* mover, Player* plrMover, WorldPacket& recvData)
{
    // Positions sent before the client applied a pending teleport are stale: keep the server one until the ack
    if (plrMover && plrMover->GetMovementMgr().IsAwaitingTeleportAck())
        return false;

    Opcodes opcode = (Opcodes)recvData.GetOpcode();
    if (!VerifyMovementInfo(movementInfo, plrMover, mover, opcode))
        return false;

    // A rooted creature stays where the server has it. The unroot ack comes while the root flag is still set.
    // So does a controlled unit that is feared or confused: the server moves it
    bool const movedByServer = mover != _player && mover->HasUnitState(UNIT_STATE_FLEEING | UNIT_STATE_CONFUSED);
    if (movedByServer || mover->HasUnitFlag(UNIT_FLAG_DISABLE_MOVE) || (mover->IsCreature() &&
        (mover->IsImmobilizedState() || (mover->IsRooted() && opcode != CMSG_FORCE_MOVE_UNROOT_ACK))))
    {
        movementInfo.pos.Relocate(mover->GetPositionX(), mover->GetPositionY(), mover->GetPositionZ());

        if (movedByServer)
        {
            movementInfo.pos.SetOrientation(mover->GetOrientation());
            movementInfo.RemoveMovementFlag(MOVEMENTFLAG_MASK_MOVING_OR_TURN);
        }

        if (mover->IsCreature())
        {
            bool const hasTransportData = movementInfo.HasMovementFlag(MOVEMENTFLAG_ONTRANSPORT);

            movementInfo.transport.guid = mover->m_movementInfo.transport.guid;
            movementInfo.transport.pos.Relocate(mover->m_movementInfo.transport.pos.GetPositionX(), mover->m_movementInfo.transport.pos.GetPositionY(), mover->m_movementInfo.transport.pos.GetPositionZ());
            movementInfo.transport.seat = mover->m_movementInfo.transport.seat;

            // The original client always sends the transport data of a seat. A custom client may leave it out: the
            // seat-relative orientation is then zero, and the next relocation of the vehicle would turn the seat. Keep
            // the one it has, or take the new facing if the seat can turn
            if (!hasTransportData)
            {
                movementInfo.transport.pos.SetOrientation(mover->m_movementInfo.transport.pos.GetOrientation());

                if (Vehicle* vehicle = mover->GetVehicle())
                    if (VehicleSeatEntry const* seat = vehicle->GetSeatForPassenger(mover))
                        if (seat->m_flags & VEHICLE_SEAT_FLAG_ALLOW_TURNING)
                            movementInfo.transport.pos.SetOrientation(Position::NormalizeOrientation(
                                movementInfo.pos.GetOrientation() - vehicle->GetBase()->GetOrientation()));
            }

            // Keep the transport flag too: without it, every client that loads a seat riding on a vehicle later
            // shows it detached from that vehicle
            if (mover->m_movementInfo.HasMovementFlag(MOVEMENTFLAG_ONTRANSPORT))
                movementInfo.AddMovementFlag(MOVEMENTFLAG_ONTRANSPORT);
            else
                movementInfo.RemoveMovementFlag(MOVEMENTFLAG_ONTRANSPORT);
        }
    }
    else if (opcode != CMSG_FORCE_MOVE_ROOT_ACK && plrMover && plrMover->GetMovementMgr().IsRootEnforced() && !mover->GetVehicle())
    {
        if (Transport const* transport = mover->GetTransport();
            transport && movementInfo.HasMovementFlag(MOVEMENTFLAG_ONTRANSPORT) &&
            movementInfo.transport.guid == transport->GetGUID())
        {
            movementInfo.transport.pos.Relocate(mover->m_movementInfo.transport.pos.GetPositionX(),
                mover->m_movementInfo.transport.pos.GetPositionY());

            float x, y, z, o;
            movementInfo.transport.pos.GetPosition(x, y, z, o);
            transport->CalculatePassengerPosition(x, y, z, &o);
            if (Acore::IsValidMapCoord(x, y, z))
                movementInfo.pos.Relocate(x, y, z, o);
            else
                movementInfo.pos.Relocate(mover->GetPositionX(), mover->GetPositionY());
        }
        else
        {
            movementInfo.pos.Relocate(mover->GetPositionX(), mover->GetPositionY());

            if (movementInfo.HasMovementFlag(MOVEMENTFLAG_ONTRANSPORT))
            {
                if (Transport const* targetTransport = mover->GetMap()->GetTransport(movementInfo.transport.guid))
                {
                    float x, y, z;
                    movementInfo.pos.GetPosition(x, y, z);
                    targetTransport->CalculatePassengerOffset(x, y, z);
                    movementInfo.transport.pos.Relocate(x, y, z);
                }
            }
        }
    }

    // fall damage generation (ignore in flight case that can be triggered also at lags in moment teleportation to another map).
    // A fall the client ends without MSG_MOVE_FALL_LAND counts too, unless it ends in water, in the air or on a
    // transport
    bool const fallEnded = opcode == MSG_MOVE_FALL_LAND || (plrMover && opcode != MSG_MOVE_START_SWIM &&
        plrMover->GetMovementMgr().IsFallingByClient() && !movementInfo.HasMovementFlag(FALL_CONTINUING_MOVEMENT_FLAGS));
    if (fallEnded && plrMover && !plrMover->IsInFlight())
    {
        plrMover->GetMovementMgr().HandleFall(movementInfo);

        sScriptMgr->AnticheatSetJumpingbyOpcode(plrMover, false);
    }

    // interrupt parachutes upon falling or landing in water
    if (fallEnded || opcode == MSG_MOVE_START_SWIM)
    {
        mover->RemoveAurasWithInterruptFlags(AURA_INTERRUPT_FLAG_LANDING); // Parachutes

        if (plrMover)
        {
            sScriptMgr->AnticheatSetJumpingbyOpcode(plrMover, false);
        }
    }

    if (plrMover)
    {
        bool const inWater = plrMover->IsInWater();
        bool const onTransport = !movementInfo.transport.guid.IsEmpty();
        bool swimming = movementInfo.HasMovementFlag(MOVEMENTFLAG_SWIMMING);
        if (!swimming && !onTransport && (inWater || movementInfo.HasMovementFlag(MOVEMENTFLAG_FALLING)))
        {
            LiquidData const liquidData = plrMover->GetMap()->GetLiquidData(plrMover->GetPhaseMask(),
                movementInfo.pos.GetPositionX(), movementInfo.pos.GetPositionY(), movementInfo.pos.GetPositionZ(),
                plrMover->GetCollisionHeight(), {});
            swimming = plrMover->IsSwimmingInClientState(movementInfo, liquidData, movementInfo.pos.GetPositionZ(),
                onTransport, opcode != MSG_MOVE_STOP_SWIM);
        }

        if (swimming != inWater)
            plrMover->SetInWater(swimming);
    }

    if (plrMover)//Hook for OnPlayerMove
    {
        sScriptMgr->OnPlayerMove(plrMover, movementInfo, opcode);
    }

    if (movementInfo.GetMovementFlags() & MOVEMENTFLAG_MASK_MOVING_OR_TURN)
    {
        if (mover->IsStandUpOnMovementState())
            mover->SetStandState(UNIT_STAND_STATE_STAND);

        mover->ClearEmoteState();
    }

    HandleMoverRelocation(movementInfo, mover);

    if (plrMover)
    {
        if (fallEnded || opcode == MSG_MOVE_START_SWIM)
            plrMover->GetMovementMgr().OnMoveLanding();

        plrMover->GetMovementMgr().UpdateFallInformationIfNeed(movementInfo, opcode);
    }

    return true;
}

void WorldSession::HandleForceSpeedChangeAck(WorldPacket& recvData)
{
    uint32 opcode = recvData.GetOpcode();
    LOG_DEBUG("network", "WORLD: Recvd {} ({}, 0x{:X}) opcode", GetOpcodeNameForLogging(static_cast<OpcodeClient>(opcode)), opcode, opcode);

    /* extract packet */
    ObjectGuid guid;
    uint32 counter;
    MovementInfo movementInfo;
    float  newspeed;

    recvData >> guid.ReadAsPacked();
    recvData >> counter;                                   // counter or moveEvent
    movementInfo.guid = guid;
    ReadMovementInfo(recvData, &movementInfo);
    recvData >> newspeed;

    // old map - async processing, ignore
    if (counter <= _player->GetMovementMgr().GetMapChangeOrderCounter())
        return;

    Unit* mover = _player->m_mover;
    bool const isMoverValid = mover && mover->IsInWorld() && !mover->IsDuringRemoveFromWorld() &&
        guid == mover->GetGUID();

    if (opcode == CMSG_MOVE_SET_COLLISION_HGT_ACK)
    {
        if (!isMoverValid)
        {
            recvData.rfinish(); // prevent warnings spam
            return;
        }

        Player* plrMover = mover->ToPlayer();
        if (!ProcessMovementInfo(movementInfo, mover, plrMover, recvData))
        {
            recvData.rfinish();                     // prevent warnings spam
            RelayAckDuringTeleport(plrMover, MSG_MOVE_SET_COLLISION_HGT, movementInfo, 0, mover->GetCollisionHeight());
            return;
        }

        if (mover->HasBroadcastRecipients(_player))
        {
            WorldPacket data(MSG_MOVE_SET_COLLISION_HGT, 18);
            WriteMovementInfo(&data, &movementInfo);
            data << mover->GetCollisionHeight(); // the height the server set, not the client's echo
            mover->SendMessageToSet(&data, _player);
        }

        return;
    }

    // client ACK send one packet for mounted/run case and need skip all except last from its
    // in other cases anti-cheat check can be fail in false case
    UnitMoveType move_type;
    UnitMoveType force_move_type;

    static char const* move_type_name[MAX_MOVE_TYPE] = {  "Walk", "Run", "RunBack", "Swim", "SwimBack", "TurnRate", "Flight", "FlightBack", "PitchRate" };

    switch (opcode)
    {
        case CMSG_FORCE_WALK_SPEED_CHANGE_ACK:          move_type = MOVE_WALK;          force_move_type = MOVE_WALK;        break;
        case CMSG_FORCE_RUN_SPEED_CHANGE_ACK:           move_type = MOVE_RUN;           force_move_type = MOVE_RUN;         break;
        case CMSG_FORCE_RUN_BACK_SPEED_CHANGE_ACK:      move_type = MOVE_RUN_BACK;      force_move_type = MOVE_RUN_BACK;    break;
        case CMSG_FORCE_SWIM_SPEED_CHANGE_ACK:          move_type = MOVE_SWIM;          force_move_type = MOVE_SWIM;        break;
        case CMSG_FORCE_SWIM_BACK_SPEED_CHANGE_ACK:     move_type = MOVE_SWIM_BACK;     force_move_type = MOVE_SWIM_BACK;   break;
        case CMSG_FORCE_TURN_RATE_CHANGE_ACK:           move_type = MOVE_TURN_RATE;     force_move_type = MOVE_TURN_RATE;   break;
        case CMSG_FORCE_FLIGHT_SPEED_CHANGE_ACK:        move_type = MOVE_FLIGHT;        force_move_type = MOVE_FLIGHT;      break;
        case CMSG_FORCE_FLIGHT_BACK_SPEED_CHANGE_ACK:   move_type = MOVE_FLIGHT_BACK;   force_move_type = MOVE_FLIGHT_BACK; break;
        case CMSG_FORCE_PITCH_RATE_CHANGE_ACK:          move_type = MOVE_PITCH_RATE;    force_move_type = MOVE_PITCH_RATE;  break;
        default:
            LOG_ERROR("network.opcode", "WorldSession::HandleForceSpeedChangeAck: Unknown move type opcode: {}", opcode);
            return;
    }

    bool const isSelf = guid == _player->GetGUID();

    // skip all forced speed changes except last and unexpected
    // in run/mounted case used one ACK and it must be skipped.m_forced_speed_changes[MOVE_RUN} store both.
    // Counted before the mover/movement checks: an ack for the player's own change still answers it
    // after switching movers
    bool skipSpeedCheck = false;
    bool const speedChangePending = isSelf && _player->m_forced_speed_changes[force_move_type] > 0;
    if (speedChangePending)
    {
        --_player->m_forced_speed_changes[force_move_type];
        skipSpeedCheck = _player->m_forced_speed_changes[force_move_type] > 0;
    }

    if (!isMoverValid)
    {
        recvData.rfinish(); // prevent warnings spam

        if (speedChangePending)
            RelayOwnSpeedWithoutMovement(_player, move_type);

        return;
    }

    SpeedOpcodePair const& speedOpcodes = SetSpeed2Opc_table[move_type];
    Player* plrMover = mover->ToPlayer();

    if (!ProcessMovementInfo(movementInfo, mover, plrMover, recvData))
    {
        recvData.rfinish();                     // prevent warnings spam

        // The speed check below does not run for an ignored ack: relay the speed the server set, not the echo
        if (!isSelf || speedChangePending)
        {
            if (plrMover && plrMover->GetMovementMgr().IsAwaitingTeleportAck())
                RelayAckDuringTeleport(plrMover, speedOpcodes[static_cast<size_t>(SpeedOpcodeIndex::ACK_RESPONSE)],
                    movementInfo, 0, mover->GetSpeed(move_type));
            else if (speedChangePending)
                RelayOwnSpeedWithoutMovement(_player, move_type);
        }

        return;
    }

    if (isSelf)
        sScriptMgr->AnticheatSetUnderACKmount(_player);

    if (mover->HasBroadcastRecipients(_player))
    {
        WorldPacket data(speedOpcodes[static_cast<size_t>(SpeedOpcodeIndex::ACK_RESPONSE)], 18);
        WriteMovementInfo(&data, &movementInfo);
        data << (isSelf ? newspeed : mover->GetSpeed(move_type));
        mover->SendMessageToSet(&data, _player);
    }

    if (!isSelf || skipSpeedCheck)
        return;

    if (!_player->GetTransport() && std::fabs(_player->GetSpeed(move_type) - newspeed) > 0.01f)
    {
        if (_player->GetSpeed(move_type) > newspeed)         // must be greater - just correct
        {
            LOG_ERROR("network.opcode", "{}SpeedChange player {} is NOT correct (must be {} instead {}), force set to correct value",
                           move_type_name[move_type], _player->GetName(), _player->GetSpeed(move_type), newspeed);
            _player->SetSpeed(move_type, _player->GetSpeedRate(move_type), true);
        }
        else                                                // must be lesser - cheating
        {
            LOG_INFO("network.opcode", "Player {} from account id {} kicked for incorrect speed (must be {} instead {})",
                           _player->GetName(), GetAccountId(), _player->GetSpeed(move_type), newspeed);
            KickPlayer("Incorrect speed");
        }
    }
}

void WorldSession::HandleSetActiveMoverOpcode(WorldPacket& recvData)
{
    LOG_DEBUG("network", "WORLD: Recvd CMSG_SET_ACTIVE_MOVER");

    ObjectGuid guid;
    recvData >> guid;

    if (GetPlayer()->IsInWorld() && _player->m_mover && _player->m_mover->IsInWorld())
    {
        if (_player->m_mover->GetGUID() != guid)
            LOG_ERROR("network.opcode", "HandleSetActiveMoverOpcode: incorrect mover guid: mover is {} and should be {}",
                guid.ToString(), _player->m_mover->GetGUID().ToString());
    }
}

void WorldSession::HandleMoveNotActiveMover(WorldPacket& recvData)
{
    LOG_DEBUG("network", "WORLD: Recvd CMSG_MOVE_NOT_ACTIVE_MOVER");

    // The client stopped its own character and sends its state. The server doesn't take the state from the client, it
    // stops the player itself. SetClientControl did that already, but a movement packet or an ack that the client sent
    // before it stopped can have set the moving flags again.
    recvData.rfinish();

    // Another player may move this one by now (Mind Control): its movement packets set the flags then
    if (!_player->m_movedByPlayer || _player->m_movedByPlayer == _player)
        _player->StopClientMovement();
}

void WorldSession::HandleMountSpecialAnimOpcode(WorldPacket& /*recvData*/)
{
    WorldPacket data(SMSG_MOUNTSPECIAL_ANIM, 8);
    data << GetPlayer()->GetGUID();

    GetPlayer()->SendMessageToSet(&data, false);
}

void WorldSession::HandleMoveKnockBackAck(WorldPacket& recvData)
{
    LOG_DEBUG("network", "CMSG_MOVE_KNOCK_BACK_ACK");

    Unit* mover = _player->m_mover;

    ObjectGuid guid;
    recvData >> guid.ReadAsPacked();

    // pussywizard: typical check for incomming movement packets
    if (!mover || !mover->IsInWorld() || mover->IsDuringRemoveFromWorld() || guid != mover->GetGUID())
    {
        recvData.rfinish(); // prevent warnings spam
        return;
    }

    uint32 counter;
    recvData >> counter;

    // Only the ack of the last knockback the server sent is relayed; old map - async processing, ignore
    if (!_player->GetMovementMgr().MatchesPendingKnockback(counter) || counter <= _player->GetMovementMgr().GetMapChangeOrderCounter())
    {
        recvData.rfinish(); // prevent warnings spam
        return;
    }

    _player->GetMovementMgr().SetPendingKnockback(std::nullopt);

    MovementInfo movementInfo;
    movementInfo.guid = guid;
    ReadMovementInfo(recvData, &movementInfo);

    // Relocate the mover to the acknowledged position. Otherwise the server (and the
    // MSG_MOVE_KNOCK_BACK broadcast below) keeps using the pre-knockback position until
    // the next regular movement packet arrives, desyncing the unit for nearby clients
    Player* plrMover = mover->ToPlayer();
    if (!ProcessMovementInfo(movementInfo, mover, plrMover, recvData))
    {
        recvData.rfinish(); // prevent warnings spam
        return;
    }

    if (plrMover)
        plrMover->GetMovementMgr().SetCanTeleport(true);

    if (mover->HasBroadcastRecipients(_player))
    {
        WorldPacket data(MSG_MOVE_KNOCK_BACK, 66);
        WriteMovementInfo(&data, &movementInfo);
        // knockback specific info
        data << movementInfo.jump.sinAngle;
        data << movementInfo.jump.cosAngle;
        data << movementInfo.jump.xyspeed;
        data << movementInfo.jump.zspeed;

        mover->SendMessageToSet(&data, _player);
    }

    // The client can't fly any more after a knockback until the server allows it again
    if (mover->HasFlyAura() || mover->HasIncreaseMountedFlightSpeedAura() || (!plrMover && mover->IsFlightEnabled()))
        mover->SetCanFly(true);
}

void WorldSession::HandleSummonResponseOpcode(WorldPacket& recvData)
{
    ObjectGuid summoner_guid;
    bool agree;
    recvData >> summoner_guid;
    recvData >> agree;

    // The client only accepts a summon while alive, out of combat and not stunned, fleeing or confused; the summon
    // stays pending. It can always be declined.
    if (agree && (!_player->IsAlive() || _player->IsInCombat() ||
        _player->HasUnitFlag(UNIT_FLAG_STUNNED | UNIT_FLAG_FLEEING | UNIT_FLAG_CONFUSED)))
        return;

    if (agree && _player->GetMovementMgr().IsSummonAsSpectator())
    {
        ChatHandler chc(this);
        if (Player* summoner = ObjectAccessor::FindPlayer(summoner_guid))
            ArenaSpectator::HandleSpectatorSpectateCommand(&chc, summoner->GetName().c_str());
        else
            chc.PSendSysMessage("Requested player not found.");

        agree = false;
    }
    _player->GetMovementMgr().SetSummonAsSpectator(false);
    _player->GetMovementMgr().SummonIfPossible(agree, summoner_guid);
}

void WorldSession::HandleMoveTimeSkippedOpcode(WorldPacket& recvData)
{
    LOG_DEBUG("network", "WORLD: Recvd CMSG_MOVE_TIME_SKIPPED");

    ObjectGuid guid;
    uint32 timeSkipped;
    recvData >> guid.ReadAsPacked();
    recvData >> timeSkipped;

    Unit* mover = GetPlayer()->m_mover;

    if (!mover)
    {
        LOG_ERROR("network.opcode", "WorldSession::HandleMoveTimeSkippedOpcode wrong mover state from the unit moved by the player [{}]", GetPlayer()->GetGUID().ToString());
        return;
    }

    // prevent tampered movement data
    if (guid != mover->GetGUID())
    {
        LOG_ERROR("network.opcode", "WorldSession::HandleMoveTimeSkippedOpcode wrong guid from the unit moved by the player [{}]", GetPlayer()->GetGUID().ToString());
        return;
    }

    mover->m_movementInfo.time += timeSkipped;

    if (mover->HasBroadcastRecipients(_player))
    {
        WorldPacket data(MSG_MOVE_TIME_SKIPPED, recvData.size());
        data << guid.WriteAsPacked();
        data << timeSkipped;
        mover->SendMessageToSet(&data, _player);
    }
}

void WorldSession::HandleTimeSyncResp(WorldPacket& recvData)
{
    LOG_DEBUG("network", "CMSG_TIME_SYNC_RESP");

    uint32 counter, clientTimestamp;
    recvData >> counter >> clientTimestamp;

    if (_pendingTimeSyncRequests.count(counter) == 0)
        return;

    uint32 serverTimeAtSent = _pendingTimeSyncRequests.at(counter);
    _pendingTimeSyncRequests.erase(counter);

    // time it took for the request to travel to the client, for the client to process it and reply and for response to travel back to the server.
    // we are going to make 2 assumptions:
    // 1) we assume that the request processing time equals 0.
    // 2) we assume that the packet took as much time to travel from server to client than it took to travel from client to server.
    uint32 roundTripDuration = getMSTimeDiff(serverTimeAtSent, recvData.GetReceivedTime());
    uint32 lagDelay = roundTripDuration / 2;

    // clockDelta = serverTime - clientTime
    // where
    // serverTime: time that was displayed on the clock of the SERVER at the moment when the client processed the SMSG_TIME_SYNC_REQUEST packet.
    // clientTime:  time that was displayed on the clock of the CLIENT at the moment when the client processed the SMSG_TIME_SYNC_REQUEST packet.

    // Once clockDelta has been computed, we can compute the time of an event on server clock when we know the time of that same event on the client clock,
    // using the following relation:
    // serverTime = clockDelta + clientTime

    int64 clockDelta = (int64)serverTimeAtSent + (int64)lagDelay - (int64)clientTimestamp;
    _timeSyncClockDeltaQueue.put(std::pair<int64, uint32>(clockDelta, roundTripDuration));
    ComputeNewClockDelta();
}

void WorldSession::ComputeNewClockDelta()
{
    // implementation of the technique described here: https://web.archive.org/web/20180430214420/http://www.mine-control.com/zack/timesync/timesync.html
    // to reduce the skew induced by dropped TCP packets that get resent.

    std::vector<uint32> latencies;
    std::vector<int64> clockDeltasAfterFiltering;

    for (auto& pair : _timeSyncClockDeltaQueue.content())
        latencies.push_back(pair.second);

    uint32 latencyMedian = median(latencies);
    uint32 latencyStandardDeviation = standard_deviation(latencies);

    uint32 sampleSizeAfterFiltering = 0;
    for (auto& pair : _timeSyncClockDeltaQueue.content())
    {
        if (pair.second <= latencyMedian + latencyStandardDeviation)
        {
            clockDeltasAfterFiltering.push_back(pair.first);
            sampleSizeAfterFiltering++;
        }
    }

    if (sampleSizeAfterFiltering != 0)
    {
        int64 meanClockDelta = static_cast<int64>(mean(clockDeltasAfterFiltering));
        if (std::abs(meanClockDelta - _timeSyncClockDelta) > 25)
            _timeSyncClockDelta = meanClockDelta;
    }
    else if (_timeSyncClockDelta == 0)
    {
        std::pair<int64, uint32> back = _timeSyncClockDeltaQueue.peak_back();
        _timeSyncClockDelta = back.first;
    }
}

void WorldSession::HandleMoveRootAck(WorldPacket& recvData)
{
    Opcodes opcode = (Opcodes)recvData.GetOpcode();
    LOG_DEBUG("network", "WORLD: {}", GetOpcodeNameForLogging(opcode));

    ObjectGuid guid;
    uint32 counter;
    MovementInfo movementInfo;
    recvData >> guid.ReadAsPacked();
    recvData >> counter;
    movementInfo.guid = guid;
    ReadMovementInfo(recvData, &movementInfo);

    Unit* mover = _player->m_mover;

    if (!mover || mover->GetGUID() != guid)
        return;

    Player* plrMover = mover->ToPlayer();

    if (opcode == CMSG_FORCE_MOVE_UNROOT_ACK) // unroot case
    {
        if (plrMover)
        {
            if (plrMover->IsImmobilizedState() || !plrMover->GetMovementMgr().MatchesPendingUnroot(counter))
                return;
        }
        else if (mover->IsImmobilizedState() ||
                 !_player->GetMovementMgr().MatchesPendingControlledRoot(guid, counter, false))
            return;
    }
    else // root case
    {
        if (plrMover)
        {
            if (!plrMover->GetMovementMgr().MatchesPendingRoot(counter))
                return;
        }
        else if (!_player->GetMovementMgr().MatchesPendingControlledRoot(guid, counter, true))
            return;
    }

    // old map - async processing, ignore
    if (counter <= _player->GetMovementMgr().GetMapChangeOrderCounter())
        return;

    // Before the movement is processed: an ack whose movement is ignored still answers its root or unroot
    if (plrMover)
    {
        if (opcode == CMSG_FORCE_MOVE_UNROOT_ACK)
            plrMover->GetMovementMgr().ClearPendingUnroot();
        else
            plrMover->GetMovementMgr().OnMoveRootAcked(movementInfo.HasMovementFlag(MOVEMENTFLAG_FALLING | MOVEMENTFLAG_PENDING_ROOT));
    }
    else
    {
        _player->GetMovementMgr().ClearPendingControlledRoot();
        if (opcode == CMSG_FORCE_MOVE_UNROOT_ACK)
            movementInfo.RemoveMovementFlag(MOVEMENTFLAG_ROOT); // the unit is free now
        else if (mover->m_movementInfo.HasMovementFlag(MOVEMENTFLAG_ROOT))
            return;
    }

    Opcodes const response = opcode == CMSG_FORCE_MOVE_UNROOT_ACK ? MSG_MOVE_UNROOT : MSG_MOVE_ROOT;
    bool const expectingChangeTransport = plrMover == _player && _player->GetMovementMgr().IsExpectingChangeTransport();

    if (!ProcessMovementInfo(movementInfo, mover, plrMover, recvData))
    {
        if (plrMover && plrMover->GetMovementMgr().IsAwaitingTeleportAck())
        {
            if (!expectingChangeTransport)
                RelayAckDuringTeleport(plrMover, response, movementInfo, 0);
        }
        else if (plrMover != _player && (opcode == CMSG_FORCE_MOVE_UNROOT_ACK || mover->IsImmobilizedState()))
        {
            if (!plrMover)
            {
                if (opcode == CMSG_FORCE_MOVE_UNROOT_ACK)
                    mover->RemoveUnitMovementFlag(MOVEMENTFLAG_ROOT);
                else
                {
                    mover->RemoveUnitMovementFlag(MOVEMENTFLAG_MASK_MOVING | MOVEMENTFLAG_MASK_MOVING_FLY);
                    mover->AddUnitMovementFlag(MOVEMENTFLAG_ROOT);
                }
            }

            if (mover->HasBroadcastRecipients(_player))
            {
                WorldPacket data(opcode == CMSG_FORCE_MOVE_UNROOT_ACK ? SMSG_SPLINE_MOVE_UNROOT : SMSG_SPLINE_MOVE_ROOT,
                    mover->GetPackGUID().size());
                data << mover->GetPackGUID();
                mover->SendMessageToSet(&data, _player);
            }
        }

        return;
    }

    if (expectingChangeTransport)
        return;

    if (!mover->HasBroadcastRecipients(_player))
        return;

    WorldPacket data(response);
    WriteMovementInfo(&data, &movementInfo);
    mover->SendMessageToSet(&data, _player);
}
