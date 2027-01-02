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

#include "PlayerMovementMgr.h"
#include "AreaDefines.h"
#include "Battleground.h"
#include "DBCEnums.h"
#include "DBCStores.h"
#include "DBCStructure.h"
#include "DisableMgr.h"
#include "GameTime.h"
#include "InstanceSaveMgr.h"
#include "Log.h"
#include "Map.h"
#include "MapMgr.h"
#include "MotionMaster.h"
#include "MovementTypedefs.h"
#include "MoveSpline.h"
#include "Object.h"
#include "ObjectAccessor.h"
#include "Opcodes.h"
#include "Pet.h"
#include "Player.h"
#include "PlayerDefines.h"
#include "RBAC.h"
#include "ScriptMgr.h"
#include "SharedDefines.h"
#include "SpellAuraDefines.h"
#include "SpellDefines.h"
#include "Timer.h"
#include "Transport.h"
#include "Unit.h"
#include "UnitDefines.h"
#include "UpdateFields.h"
#include "World.h"
#include "WorldConfig.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include <algorithm>

static constexpr float   FALL_DMG_EQU_SLOPE         = 0.018f;
static constexpr float   FALL_DMG_EQU_INTERCEPT     = -0.2426f;
static constexpr float   MIN_FALL_DMG_DIST          = 13.48f;       // Minimum fall distance that deals damage
// 13.48 can be calculated by resolving damageperc to 0 in the fall damage equation below, and assuming safe_fall reduction = 0
static constexpr float   FALL_TIME_TOLERANCE        = 0.1f;         // seconds, client frame granularity
static constexpr float   FALL_DIST_TOLERANCE        = 5.0f;         // yards, start height comes from the last packet before the fall

static constexpr uint32  SPELL_GUST_OF_WIND         = 43621;
static constexpr uint32  SPELL_DIVINE_PROTECTION    = 498;

PlayerMovementMgr::PlayerMovementMgr(Player& player) : _player(player) { }

void PlayerMovementMgr::SendTeleportAckPacket()
{
    // A new near teleport replaces one the client has not acked yet: its pending state now holds movement back
    _nearTeleportAckCounter = _player.GetSession()->GetOrderCounter();
    _nearTeleportAckOverdue = false;

    WorldPacket data(MSG_MOVE_TELEPORT_ACK, 41);
    data << _player.GetPackGUID();
    data << _nearTeleportAckCounter; // movement counter
    _player.BuildMovementPacket(&data);
    _player.SendDirectMessage(&data);
    _player.GetSession()->IncrementOrderCounter();
}

bool PlayerMovementMgr::TeleportTo(uint32 mapid, float x, float y, float z, float orientation, uint32 options /*= 0*/, Unit* target /*= nullptr*/, bool newInstance /*= false*/, uint32 instanceId /*= 0*/)
{
    if (!MapMgr::IsValidMapCoord(mapid, x, y, z, orientation))
    {
        LOG_ERROR("entities.player", "TeleportTo: invalid map ({}) or invalid coordinates (X: {}, Y: {}, Z: {}, O: {}) given when teleporting player ({}, name: {}, map: {}, X: {}, Y: {}, Z: {}, O: {}).",
                       mapid, x, y, z, orientation, _player.GetGUID().ToString(), _player.GetName(), _player.GetMapId(), _player.GetPositionX(), _player.GetPositionY(), _player.GetPositionZ(), _player.GetOrientation());
        return false;
    }

    if (!_player.GetSession()->HasPermission(rbac::RBAC_PERM_SKIP_CHECK_DISABLE_MAP) && sDisableMgr->IsDisabledFor(DISABLE_TYPE_MAP, mapid, &_player))
    {
        LOG_ERROR("entities.player", "Player ({}, name: {}) tried to enter a forbidden map {}", _player.GetGUID().ToString(), _player.GetName(), mapid);
        _player.SendTransferAborted(mapid, TRANSFER_ABORT_MAP_NOT_ALLOWED);
        return false;
    }

    // preparing unsummon pet if lost (we must get pet before teleportation or will not find it later)
    Pet* pet = _player.GetPet();

    MapEntry const* mEntry = sMapStore.LookupEntry(mapid);

    // don't let enter battlegrounds without assigned battleground id (for example through areatrigger)...
    if (!_player.InBattleground() && mEntry->IsBattlegroundOrArena())
        return false;

    // pussywizard: arena spectator, prevent teleporting from arena to instance/etc
    if (_player.GetMapId() != mapid && _player.IsSpectator() && mEntry->Instanceable())
    {
        _player.SendTransferAborted(mapid, TRANSFER_ABORT_MAP_NOT_ALLOWED);
        return false;
    }

    // client without expansion support
    if (_player.GetSession()->Expansion() < mEntry->Expansion())
    {
        LOG_DEBUG("maps", "Player {} using client without required expansion tried teleport to non accessible map {}", _player.GetName(), mapid);

        if (_player.GetTransport())
        {
            _player.m_transport->RemovePassenger(&_player);
            _player.m_transport = nullptr;
            _player.m_movementInfo.transport.Reset();
            _player.m_movementInfo.RemoveMovementFlag(MOVEMENTFLAG_ONTRANSPORT);
            _player.RepopAtGraveyard();                     // teleport to near graveyard if on transport, looks blizz like :)
        }

        _player.SendTransferAborted(mapid, TRANSFER_ABORT_INSUF_EXPAN_LVL, mEntry->Expansion());

        return false;                                       // normal client can't teleport to this map...
    }
    else
        LOG_DEBUG("maps", "Player {} is being teleported to map {}", _player.GetName(), mapid);

    // xinef: do this here in case teleport failed in above checks
    if (!(options & TELE_TO_NOT_LEAVE_TAXI) && _player.IsInFlight())
    {
        _player.GetMotionMaster()->MovementExpired();
        _player.CleanupAfterTaxiFlight();
    }

    if (!(options & TELE_TO_NOT_LEAVE_VEHICLE) && _player.m_vehicle)
        _player.ExitVehicle();

    // reset movement flags at teleport, because player will continue move with these flags after teleport
    _player.SetUnitMovementFlags(_player.GetUnitMovementFlags() & MOVEMENTFLAG_MASK_HAS_PLAYER_STATUS_OPCODE);
    _player.DisableSpline();

    // Xinef: Remove all movement imparing effects auras, skip small teleport like blink
    if (mapid != _player.GetMapId() || _player.GetDistance2d(x, y) > 100)
    {
        _player.RemoveAurasByType(SPELL_AURA_MOD_STUN);
        _player.RemoveAurasByType(SPELL_AURA_MOD_FEAR);
        _player.RemoveAurasByType(SPELL_AURA_MOD_CONFUSE);
        _player.RemoveAurasByType(SPELL_AURA_MOD_ROOT);
        // remove auras that should be removed when being teleported
        _player.RemoveAurasWithInterruptFlags(AURA_INTERRUPT_FLAG_TELEPORTED);
    }

    if (_player.m_transport)
    {
        if (options & TELE_TO_NOT_LEAVE_TRANSPORT)
            _player.AddUnitMovementFlag(MOVEMENTFLAG_ONTRANSPORT);
        else
        {
            _player.m_transport->RemovePassenger(&_player);
            _player.m_transport = nullptr;
            _player.m_movementInfo.transport.Reset();
            _player.m_movementInfo.RemoveMovementFlag(MOVEMENTFLAG_ONTRANSPORT);
        }
    }

    // The player was ported to another map and loses the duel immediately.
    // We have to perform this check before the teleport, otherwise the
    // ObjectAccessor won't find the flag.
    if (_player.duel && _player.GetMapId() != mapid && _player.GetMap()->GetGameObject(_player.GetGuidValue(PLAYER_DUEL_ARBITER)))
        _player.DuelComplete(DUEL_FLED);

    if (!sScriptMgr->OnPlayerBeforeTeleport(&_player, mapid, x, y, z, orientation, options, target))
        return false;

    if (_player.GetMapId() == mapid && !newInstance)
    {
        //lets reset far teleport flag if it wasn't reset during chained teleports
        SetSemaphoreTeleportFar(0);

        SetHasDelayedTeleport(false); // pussywizard: current teleport cancels stored one
        //if teleport spell is casted in Unit::Update() func
        //then we need to delay it until update process will be finished
        if (MustDelayTeleport())
        {
            SetHasDelayedTeleport(true);
            SetSemaphoreTeleportNear(GameTime::GetGameTime().count());
            //lets save teleport destination for player
            _teleportDest = WorldLocation(mapid, x, y, z, orientation);
            _teleportDestInstanceId = instanceId;
            _teleportOptions = options;
            return true;
        }

        if (options & TELE_TO_WITH_PET)
            _player.UnsummonPetTemporaryIfAny();

        if (!(options & TELE_TO_NOT_UNSUMMON_PET))
        {
            //same map, only remove pet if out of range for new position
            if (pet && !pet->IsWithinDist3d(x, y, z, _player.GetMap()->GetVisibilityRange()))
                _player.UnsummonPetTemporaryIfAny();
        }

        // a dead player releasing spirit on the same map must not end its killer's pvp timeout (#27967)
        if (!(options & TELE_TO_NOT_LEAVE_COMBAT))
            _player.CombatStop(false, /*mutualPvP*/ true, /*keepPvPForOthers*/ !_player.IsAlive());

        // this will be used instead of the current location in SaveToDB
        _teleportDest = WorldLocation(mapid, x, y, z, orientation);
        _teleportDestInstanceId = instanceId;
        SetFallInformation(GameTime::GetGameTime().count(), z);

        // code for finish transfer called in WorldSession::HandleMovementOpcodes()
        // at client packet MSG_MOVE_TELEPORT_ACK
        SetSemaphoreTeleportNear(GameTime::GetGameTime().count());
        // near teleport, triggering send MSG_MOVE_TELEPORT_ACK from client at landing
        if (!_player.GetSession()->PlayerLogout())
        {
            SetCanTeleport(true);
            Position oldPos = _player.GetPosition();
            _player.Relocate(x, y, z, orientation);

            // Sync the transport offset with the teleport destination, otherwise the
            // transport repositions us from the stale offset on the next tick.
            // Not when the transport itself teleports: it has not moved yet, so the offset
            // we already have is the right one (MotionTransport::TeleportTransport).
            if (_player.m_transport && !(options & TELE_TO_TRANSPORT_TELEPORT))
            {
                float offsetX = x;
                float offsetY = y;
                float offsetZ = z;
                float offsetO = orientation;
                _player.m_transport->CalculatePassengerOffset(offsetX, offsetY, offsetZ, &offsetO);
                _player.m_movementInfo.transport.pos.Relocate(offsetX, offsetY, offsetZ, offsetO);
            }

            SendTeleportAckPacket();
            _player.SendTeleportPacket(oldPos); // this automatically relocates to oldPos in order to broadcast the packet in the right place
        }
    }
    else
    {
        if (_player.IsClass(CLASS_DEATH_KNIGHT, CLASS_CONTEXT_TELEPORT) && _player.GetMapId() == MAP_EBON_HOLD && !_player.IsGameMaster() && !_player.HasSpell(50977))
        {
            _player.SendTransferAborted(mapid, TRANSFER_ABORT_UNIQUE_MESSAGE, 1);
            return false;
        }

        // far teleport to another map
        Map* oldmap = _player.IsInWorld() ? _player.GetMap() : nullptr;
        // check if we can enter before stopping combat / removing pet / totems / interrupting spells

        // Check enter rights before map getting to avoid creating instance copy for player
        // this check not dependent from map instance copy and same for all instance copies of selected map
        if (!(options & TELE_TO_GM_MODE) && sMapMgr->PlayerCannotEnter(mapid, &_player, false))
            return false;

        // if PlayerCannotEnter -> CanEnter: checked above
        {
            //lets reset near teleport flag if it wasn't reset during chained teleports
            SetSemaphoreTeleportNear(0);

            SetHasDelayedTeleport(false); // pussywizard: current teleport cancels stored one
            //if teleport spell is casted in Unit::Update() func
            //then we need to delay it until update process will be finished
            if (MustDelayTeleport())
            {
                SetHasDelayedTeleport(true);
                SetSemaphoreTeleportFar(GameTime::GetGameTime().count());
                //lets save teleport destination for player
                _teleportDest = WorldLocation(mapid, x, y, z, orientation);
                _teleportDestInstanceId = instanceId;
                _teleportOptions = options;
                return true;
            }

            _player.SetSelection(ObjectGuid::Empty);

            _player.CombatStop();

            // remove pet on map change
            if (pet)
                _player.UnsummonPetTemporaryIfAny();

            // remove all dyn objects
            _player.RemoveAllDynObjects();

            // stop spellcasting
            // not attempt interrupt teleportation spell at caster teleport
            if (!(options & TELE_TO_SPELL))
                if (_player.IsNonMeleeSpellCast(true))
                    _player.InterruptNonMeleeSpells(true);

            //remove auras before removing from map...
            _player.RemoveAurasWithInterruptFlags(AURA_INTERRUPT_FLAG_CHANGE_MAP | AURA_INTERRUPT_FLAG_MOVE | AURA_INTERRUPT_FLAG_TURNING);

            SetMapChangeOrderCounter();
            // the map change replaces a near teleport the client has not acked yet
            SetNearTeleportAckOverdue(false);

            if (!_player.GetSession()->PlayerLogout())
            {
                // send transfer packets
                WorldPacket data(SMSG_TRANSFER_PENDING, 4 + 4 + 4);
                data << uint32(mapid);
                if (_player.m_transport)
                    data << _player.m_transport->GetEntry() << _player.GetMapId();

                _player.SendDirectMessage(&data);
            }

            // remove from old map now
            if (oldmap)
                oldmap->RemovePlayerFromMap(&_player, false);

            _teleportDest = WorldLocation(mapid, x, y, z, orientation);
            _teleportDestInstanceId = instanceId;
            SetFallInformation(GameTime::GetGameTime().count(), z);
            // if the player is saved before worldportack (at logout for example)
            // this will be used instead of the current location in SaveToDB

            if (!_player.GetSession()->PlayerLogout())
            {
                SetCanTeleport(true);
                WorldPacket data(SMSG_NEW_WORLD, 4 + 4 + 4 + 4 + 4);
                data << uint32(mapid);
                if (_player.m_transport)
                    data << _player.m_movementInfo.transport.pos.PositionXYZOStream();
                else
                    data << _teleportDest.PositionXYZOStream();

                _player.SendDirectMessage(&data);
                _player.SendSavedInstances();
            }

            // move packet sent by client always after far teleport
            // code for finish transfer to new map called in WorldSession::HandleMoveWorldportAckOpcode at client packet
            SetSemaphoreTeleportFar(GameTime::GetGameTime().count());
        }
    }
    return true;
}

bool PlayerMovementMgr::TeleportTo(WorldLocation const& loc, uint32 options /*= 0*/, Unit* target /*= nullptr*/, uint32 instanceId /*= 0*/)
{
    return TeleportTo(loc.GetMapId(), loc.GetPositionX(), loc.GetPositionY(), loc.GetPositionZ(), loc.GetOrientation(), options, target, false, instanceId);
}

bool PlayerMovementMgr::TeleportToEntryPoint()
{
    _player.ScheduleDelayedOperation(DELAYED_BG_MOUNT_RESTORE);
    _player.ScheduleDelayedOperation(DELAYED_BG_TAXI_RESTORE);
    _player.ScheduleDelayedOperation(DELAYED_BG_GROUP_RESTORE);

    WorldLocation loc = _player.m_entryPointData.joinPos;
    _player.m_entryPointData.joinPos.m_mapId = MAPID_INVALID;

    if (loc.m_mapId == MAPID_INVALID)
    {
        return TeleportTo(_player.m_homebindMapId, _player.m_homebindX, _player.m_homebindY, _player.m_homebindZ, _player.GetOrientation());
    }

    return TeleportTo(loc);
}

void PlayerMovementMgr::SetMapChangeOrderCounter()
{
    _mapChangeOrderCounter = _player.GetSession()->GetOrderCounter();
}

void PlayerMovementMgr::UpdateNearTeleportTimeout()
{
    // Until the client acks a near teleport, the server keeps the old position: finish it as the ack would, and
    // keep ignoring the client's positions until its ack arrives, since they may predate the teleport
    // Set first: a teleport the completion starts (zone update, delayed operations) replaces the wait
    if (IsBeingTeleportedNear() && !HasDelayedTeleport() &&
        GameTime::GetGameTime().count() >= GetSemaphoreTeleportNear() + NEAR_TELEPORT_ACK_TIMEOUT)
    {
        SetNearTeleportAckOverdue(true);
        _player.GetSession()->CompleteNearTeleport();
    }
}

void PlayerMovementMgr::SetSummonPoint(WorldObject const* summoner, uint32 delay /*= 0*/, bool asSpectator /*= false*/)
{
    _summonExpireTime = GameTime::GetGameTime().count() + (delay ? delay : MAX_PLAYER_SUMMON_DELAY);
    _summonDest = WorldLocation(summoner->GetMapId(), summoner->GetPositionX(), summoner->GetPositionY(), summoner->GetPositionZ());
    _summonInstanceId = summoner->GetInstanceId();
    _summonAsSpectator = asSpectator;
}

bool PlayerMovementMgr::IsSummonAsSpectator() const
{
    return _summonAsSpectator && _summonExpireTime >= GameTime::GetGameTime().count();
}

void PlayerMovementMgr::SummonIfPossible(bool agree, ObjectGuid summoner_guid)
{
    if (!agree)
    {
        _summonExpireTime = 0;
        return;
    }

    // expire and auto declined
    if (_summonExpireTime < GameTime::GetGameTime().count())
        return;

    // The summoner's instance may have been reset since the request: don't drop the player at its spot in a fresh copy
    MapEntry const* mapEntry = sMapStore.LookupEntry(_summonDest.GetMapId());
    if (mapEntry && mapEntry->IsDungeon() && _summonInstanceId != sInstanceSaveMgr->PlayerGetDestinationInstanceId(&_player, _summonDest.GetMapId(), _player.GetDifficulty(mapEntry->IsRaid())))
    {
        _summonExpireTime = 0;
        _player.SendTransferAborted(_summonDest.GetMapId(), TRANSFER_ABORT_NOT_FOUND);
        return;
    }

    // drop flag at summon
    // this code can be reached only when GM is summoning player who carries flag, because player should be immune to summoning spells when he carries flag
    if (Battleground* bg = _player.GetBattleground())
        bg->EventPlayerDroppedFlag(&_player);

    _summonExpireTime = 0;

    _player.UpdateAchievementCriteria(ACHIEVEMENT_CRITERIA_TYPE_ACCEPTED_SUMMONINGS, 1);

    TeleportTo(_summonDest.GetMapId(), _summonDest.GetPositionX(), _summonDest.GetPositionY(), _summonDest.GetPositionZ(), _player.GetOrientation(), 0, ObjectAccessor::FindPlayer(summoner_guid), false, _summonInstanceId);
}

void PlayerMovementMgr::CancelSummonTo(uint32 mapId, uint32 instanceId)
{
    if (_summonDest.GetMapId() != mapId || _summonInstanceId != instanceId || _summonExpireTime < GameTime::GetGameTime().count())
        return;

    _summonExpireTime = 0;

    WorldPacket data(SMSG_SUMMON_CANCEL, 0);
    _player.SendDirectMessage(&data);
}

void PlayerMovementMgr::SaveRecallPosition()
{
    _recallPosition = WorldLocation(_player.GetMapId(), _player.GetPositionX(), _player.GetPositionY(), _player.GetPositionZ(), _player.GetOrientation());
}

void PlayerMovementMgr::SetFallInformation(uint32 time, float z)
{
    _lastFallTime = time;
    _lastFallZ = z;
    _lastFallFromClient = false;
    _lastFallServerTime = getMSTime();
    _clientFallSplineId.reset();
}

bool PlayerMovementMgr::IsFalling() const
{
    // Xinef: Added !IsInFlight check
    return _player.GetPositionZ() < _lastFallZ && !_player.IsInFlight();
}

bool PlayerMovementMgr::IsFallingByClient() const
{
    return _clientFallSplineId == _player.movespline->GetId();
}

void PlayerMovementMgr::UpdateFallInformationIfNeed(MovementInfo const& minfo, uint16 opcode)
{
    bool const falling = minfo.HasMovementFlag(MOVEMENTFLAG_FALLING);

    // A knockback restarts the client fall timer but keeps the fall start, so the timer no longer bounds the fall
    if (opcode == CMSG_MOVE_KNOCK_BACK_ACK)
        _lastFallFromClient = false;
    // Once a fall is under way, the client fall timer no longer restarts it: a higher position, a landing or the
    // client's fall reset still do
    else if ((!(falling && IsFallingByClient()) && _lastFallTime >= minfo.fallTime) ||
             _lastFallZ <= minfo.pos.GetPositionZ() || opcode == MSG_MOVE_FALL_LAND ||
             opcode == CMSG_MOVE_FALL_RESET)
    {
        SetFallInformation(minfo.fallTime, minfo.pos.GetPositionZ());
        _lastFallFromClient = true;
    }

    if (falling)
        _clientFallSplineId = _player.movespline->GetId();
    else
    {
        _clientFallSplineId.reset();
        // The start height can be kept from an earlier fall, but the next fall can't have begun before this packet
        _lastFallServerTime = getMSTime();
    }
}

void PlayerMovementMgr::HandleFall(MovementInfo const& movementInfo)
{
    // calculate total z distance of the fall
    float z_diff = _lastFallZ - movementInfo.pos.GetPositionZ();

    // A glitched start height must not count more than the fall time allows: the longer of the client's fall
    // timer and the time since the server received the start. Starts set server side (spline falls, vehicle exits,
    // teleports) and transport falls (moving frame) keep the plain height difference.
    if (_lastFallFromClient && !movementInfo.HasMovementFlag(MOVEMENTFLAG_ONTRANSPORT) &&
        !_player.m_movementInfo.HasMovementFlag(MOVEMENTFLAG_ONTRANSPORT))
    {
        uint32 const fallTime = std::max(movementInfo.fallTime, getMSTimeDiff(_lastFallServerTime, getMSTime()));

        // m_movementInfo is the previous packet here, since relocation runs after HandleFall. zspeed is positive
        // downwards (knockbacks send -speedZ); an upward start is ignored, which can only loosen the bound.
        float startSpeed = 0.0f;
        if (_player.m_movementInfo.HasMovementFlag(MOVEMENTFLAG_FALLING) && _player.m_movementInfo.jump.zspeed > 0.0f)
            startSpeed = _player.m_movementInfo.jump.zspeed;

        float maxFallDist = Movement::computeFallElevation(Movement::MSToSec(fallTime) + FALL_TIME_TOLERANCE,
            false, startSpeed) + FALL_DIST_TOLERANCE;

        if (z_diff > maxFallDist)
        {
            LOG_DEBUG("entities.player", "PlayerMovementMgr::HandleFall: {} fall height {} capped to {} (fallTime {})",
                _player.GetGUID().ToString(), z_diff, maxFallDist, fallTime);
            z_diff = maxFallDist;
        }
    }

    //Players with low fall distance, Feather Fall or physical immunity (charges used) are ignored
    if (z_diff >= MIN_FALL_DMG_DIST && !_player.isDead() && !_player.IsGameMaster() && !_player.GetCommandStatus(CHEAT_GOD) &&
            !_player.HasHoverAura() && !_player.HasFeatherFallAura() &&
            !_player.HasFlyAura())
    {
        //Safe fall, fall height reduction
        int32 safe_fall = _player.GetTotalAuraModifier(SPELL_AURA_SAFE_FALL);

        float damageperc = FALL_DMG_EQU_SLOPE * (z_diff - safe_fall) + FALL_DMG_EQU_INTERCEPT;
        uint32 original_health = _player.GetHealth(), final_damage = 0;

        if (damageperc > 0 && !_player.IsImmunedToDamageOrSchool(SPELL_SCHOOL_MASK_NORMAL))
        {
            uint32 damage = (uint32)(damageperc * _player.GetMaxHealth() * sWorld->getFloatConfig(RATE_DAMAGE_FALL));

            if (damage > 0)
            {
                //Prevent fall damage from being more than the player maximum health
                if (damage > _player.GetMaxHealth())
                    damage = _player.GetMaxHealth();

                if (_player.HasAura(SPELL_GUST_OF_WIND))
                    damage = _player.GetMaxHealth() / 2;

                if (_player.HasAura(SPELL_DIVINE_PROTECTION))
                    damage /= 2;

                final_damage = _player.EnvironmentalDamage(DAMAGE_FALL, damage);
            }

            //Z given by moveinfo, LastZ, FallTime, WaterZ, MapZ, Damage, Safefall reduction
            LOG_DEBUG("entities.player", "FALLDAMAGE mZ={} z={} fallTime={} damage={} SF={}", movementInfo.pos.GetPositionZ(), _player.GetPositionZ(), movementInfo.fallTime, damage, safe_fall);
        }

        // recheck alive, might have died of EnvironmentalDamage, avoid cases when player die in fact like Spirit of Redemption case
        if (_player.IsAlive() && final_damage < original_health)
            _player.UpdateAchievementCriteria(ACHIEVEMENT_CRITERIA_TYPE_FALL_WITHOUT_DYING, uint32(z_diff * 100));
    }
}

void PlayerMovementMgr::OnMoveRootSent(bool apply, Optional<uint32> counter)
{
    if (apply)
    {
        _pendingUnrootCounter.reset();
        if (counter)
        {
            _pendingRootCounter = counter;
            if (!_rootAppliedTime)
            {
                _rootAppliedTime = getMSTime();
                _rootAcked = false;
            }
        }
    }
    else
    {
        _rootAppliedTime.reset();
        _rootLandingGraceStartTime.reset();
        _rootAcked = false;
        _pendingRootCounter.reset();
        _pendingUnrootCounter = counter;
    }
}

void PlayerMovementMgr::OnMoveRootAcked(bool pendingLanding)
{
    _pendingRootCounter.reset();
    if (!_player.IsImmobilizedState())
        return;

    if (pendingLanding)
    {
        if (!_rootLandingGraceStartTime)
            _rootLandingGraceStartTime = _rootAppliedTime ? *_rootAppliedTime : getMSTime();

        _rootAcked = false;
    }
    else
        _rootAcked = true;
}

void PlayerMovementMgr::OnKnockbackSent()
{
    if (_player.IsImmobilizedState())
    {
        _rootLandingGraceStartTime = getMSTime();
        _rootAcked = false;
    }
}

void PlayerMovementMgr::OnMoveLanding()
{
    if (!_rootLandingGraceStartTime)
        return;

    _rootLandingGraceStartTime.reset();
    if (_player.IsImmobilizedState() && !_pendingRootCounter)
        _rootAcked = true;
}

void PlayerMovementMgr::SetPendingKnockback(Optional<uint32> counter)
{
    _pendingKnockbackCounter = counter;
}

bool PlayerMovementMgr::IsRootEnforced() const
{
    if (!_player.IsImmobilizedState())
        return false;

    uint32 const now = getMSTime();
    if (_rootLandingGraceStartTime && getMSTimeDiff(*_rootLandingGraceStartTime, now) < ROOT_LANDING_GRACE_MS)
        return false;

    if (_rootAcked)
        return true;

    return _rootAppliedTime && getMSTimeDiff(*_rootAppliedTime, now) >= ROOT_ACK_GRACE_MS;
}

void PlayerMovementMgr::ResyncCanFlyToClient()
{
    if (!_pendingCanFlyResync || _player.GetClientControlling() != &_player)
        return;

    // a queued fear/confuse keeps the client out of control as well
    if (_player.HasUnitState(UNIT_STATE_FLEEING | UNIT_STATE_CONFUSED))
        return;

    bool const enable = *_pendingCanFlyResync;
    _pendingCanFlyResync.reset();
    _player.SetCanFly(enable);
}

void PlayerMovementMgr::ClearStaleMovementFlags()
{
    if (!_player.HasWaterWalkAura() && !_player.HasGhostAura() && !_player.GetCommandStatus(CHEAT_WATERWALK))
        _player.m_movementInfo.RemoveMovementFlag(MOVEMENTFLAG_WATERWALKING);

    if (!_player.HasFeatherFallAura())
        _player.m_movementInfo.RemoveMovementFlag(MOVEMENTFLAG_FALLING_SLOW);

    if (!_player.HasHoverAura())
        _player.m_movementInfo.RemoveMovementFlag(MOVEMENTFLAG_HOVER);

    if (!_player.IsGravityDisabled())
        _player.m_movementInfo.RemoveMovementFlag(MOVEMENTFLAG_DISABLE_GRAVITY);
}
