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

#ifndef PLAYER_MOVEMENT_MGR_H
#define PLAYER_MOVEMENT_MGR_H

#include "Define.h"
#include "ObjectGuid.h"
#include "Optional.h"
#include "Position.h"
#include <ctime>

class Player;
class Unit;
class WorldObject;

struct MovementInfo;

/// Teleports, summon offers, falls and the movement state a player's client still has to acknowledge.
/// Player.h only declares this class, so that a change here does not rebuild every file that includes Player.h.
class AC_GAME_API PlayerMovementMgr
{
public:
    explicit PlayerMovementMgr(Player& player);
    ~PlayerMovementMgr() = default;

    // Teleport
    // options: TeleportToOptions flags
    // instanceId: the dungeon copy the destination must still be in when the client finishes loading (0: any)
    bool TeleportTo(uint32 mapid, float x, float y, float z, float orientation, uint32 options = 0, Unit* target = nullptr, bool newInstance = false, uint32 instanceId = 0);
    bool TeleportTo(WorldLocation const& loc, uint32 options = 0, Unit* target = nullptr, uint32 instanceId = 0);
    bool TeleportToEntryPoint();

    WorldLocation& GetTeleportDest() { return _teleportDest; }
    [[nodiscard]] WorldLocation const& GetTeleportDest() const { return _teleportDest; }
    [[nodiscard]] uint32 GetTeleportDestInstanceId() const { return _teleportDestInstanceId; }
    [[nodiscard]] uint32 GetTeleportOptions() const { return _teleportOptions; }
    [[nodiscard]] bool IsBeingTeleported() const { return _semaphoreTeleportNear != 0 || _semaphoreTeleportFar != 0; }
    [[nodiscard]] bool IsBeingTeleportedNear() const { return _semaphoreTeleportNear != 0; }
    [[nodiscard]] bool IsBeingTeleportedFar() const { return _semaphoreTeleportFar != 0; }
    void SetSemaphoreTeleportNear(time_t tm) { _semaphoreTeleportNear = tm; }
    void SetSemaphoreTeleportFar(time_t tm) { _semaphoreTeleportFar = tm; }
    [[nodiscard]] time_t GetSemaphoreTeleportNear() const { return _semaphoreTeleportNear; }
    [[nodiscard]] time_t GetSemaphoreTeleportFar() const { return _semaphoreTeleportFar; }

    [[nodiscard]] bool MustDelayTeleport() const { return _mustDelayTeleport; } // pussywizard: must delay teleports during player update to the very end
    void SetMustDelayTeleport(bool setting) { _mustDelayTeleport = setting; }
    [[nodiscard]] bool HasDelayedTeleport() const { return _hasDelayedTeleport; }
    void SetHasDelayedTeleport(bool setting) { _hasDelayedTeleport = setting; }

    void SetMapChangeOrderCounter();
    [[nodiscard]] uint32 GetMapChangeOrderCounter() const { return _mapChangeOrderCounter; }
    [[nodiscard]] uint32 GetNearTeleportAckCounter() const { return _nearTeleportAckCounter; }
    static constexpr time_t NEAR_TELEPORT_ACK_TIMEOUT = 10; // seconds
    void UpdateNearTeleportTimeout();
    // A teleport is pending, or the server finished a near teleport the client has not acked yet
    [[nodiscard]] bool IsAwaitingTeleportAck() const { return IsBeingTeleported() || _nearTeleportAckOverdue; }
    [[nodiscard]] bool IsNearTeleportAckOverdue() const { return _nearTeleportAckOverdue; }
    void SetNearTeleportAckOverdue(bool overdue) { _nearTeleportAckOverdue = overdue; }

    // Whether the next position jump or knockback of the client is expected
    [[nodiscard]] bool CanTeleport() const { return _canTeleport; }
    void SetCanTeleport(bool value) { _canTeleport = value; }
    [[nodiscard]] bool CanKnockback() const { return _canKnockback; }
    void SetCanKnockback(bool value) { _canKnockback = value; }

    // Summon offers
    void SetSummonPoint(WorldObject const* summoner, uint32 delay = 0, bool asSpectator = false);
    [[nodiscard]] bool IsSummonAsSpectator() const;
    void SetSummonAsSpectator(bool on) { _summonAsSpectator = on; }
    void SummonIfPossible(bool agree, ObjectGuid summoner_guid);
    void CancelSummonTo(uint32 mapId, uint32 instanceId);
    [[nodiscard]] time_t GetSummonExpireTimer() const { return _summonExpireTime; }

    // Position the .recall command returns to
    void SaveRecallPosition();
    [[nodiscard]] WorldLocation const& GetRecallPosition() const { return _recallPosition; }

    // Falls
    [[nodiscard]] bool IsFalling() const;
    void SetFallInformation(uint32 time, float z);
    void UpdateFallInformationIfNeed(MovementInfo const& minfo, uint16 opcode);
    void HandleFall(MovementInfo const& movementInfo);
    // The client's last movement status was falling, and no server spline has moved the player since
    [[nodiscard]] bool IsFallingByClient() const;

    // Movement changes sent to the client that it has to acknowledge
    [[nodiscard]] bool IsExpectingChangeTransport() const { return _expectingChangeTransport; }
    void SetExpectingChangeTransport(bool state) { _expectingChangeTransport = state; }

    [[nodiscard]] uint32 GetPendingFlightChange() const { return _pendingFlightChangeCounter; }
    void SetPendingFlightChange(uint32 counter) { _pendingFlightChangeCounter = counter; }

    [[nodiscard]] Optional<bool> GetPendingCanFlyResync() const { return _pendingCanFlyResync; }
    void SetPendingCanFlyResync(bool enable) { _pendingCanFlyResync = enable; }
    void ClearPendingCanFlyResync() { _pendingCanFlyResync.reset(); }
    void ResyncCanFlyToClient();
    void ClearStaleMovementFlags();

    static constexpr uint32 ROOT_ACK_GRACE_MS = 1000;
    static constexpr uint32 ROOT_LANDING_GRACE_MS = 5000;
    void OnMoveRootSent(bool apply, Optional<uint32> counter);
    void OnMoveRootAcked(bool pendingLanding);
    void OnKnockbackSent();
    void OnMoveLanding();
    [[nodiscard]] bool MatchesPendingRoot(uint32 counter) const { return _pendingRootCounter == counter; }
    [[nodiscard]] bool MatchesPendingUnroot(uint32 counter) const { return _pendingUnrootCounter == counter; }
    [[nodiscard]] bool HasPendingUnroot() const { return _pendingUnrootCounter.has_value(); }
    void ClearPendingUnroot() { _pendingUnrootCounter.reset(); }
    void SetPendingKnockback(Optional<uint32> counter);
    [[nodiscard]] bool MatchesPendingKnockback(uint32 counter) const { return _pendingKnockbackCounter == counter; }
    [[nodiscard]] bool IsRootEnforced() const;

    void OnControlledMoveRootSent(ObjectGuid guid, bool apply, uint32 counter)
    {
        _pendingControlledRoot = PendingControlledRoot{ guid, counter, apply };
    }
    [[nodiscard]] bool MatchesPendingControlledRoot(ObjectGuid guid, uint32 counter, bool apply) const
    {
        return _pendingControlledRoot && _pendingControlledRoot->Guid == guid &&
            _pendingControlledRoot->Counter == counter && _pendingControlledRoot->Apply == apply;
    }
    bool ClearPendingControlledRoot(ObjectGuid guid = ObjectGuid::Empty)
    {
        bool const matched = _pendingControlledRoot && _pendingControlledRoot->Guid == guid;
        _pendingControlledRoot.reset();
        return matched;
    }

private:
    void SendTeleportAckPacket();

    Player& _player;

    // Current teleport data
    WorldLocation _teleportDest;
    uint32 _teleportOptions = 0;
    uint32 _teleportDestInstanceId = 0;
    time_t _semaphoreTeleportNear = 0;
    time_t _semaphoreTeleportFar = 0;
    bool _mustDelayTeleport = false;
    bool _hasDelayedTeleport = false;
    bool _canTeleport = false;
    bool _canKnockback = false;
    uint32 _mapChangeOrderCounter = 0;
    uint32 _nearTeleportAckCounter = 0;
    bool _nearTeleportAckOverdue = false;

    time_t _summonExpireTime = 0;
    WorldLocation _summonDest;
    uint32 _summonInstanceId = 0;
    bool _summonAsSpectator = false;

    WorldLocation _recallPosition = WorldLocation(0);

    uint32 _lastFallTime = 0;
    float _lastFallZ = 0.0f;
    bool _lastFallFromClient = false;
    uint32 _lastFallServerTime = 0;
    Optional<uint32> _clientFallSplineId;

    bool _expectingChangeTransport = false;
    uint32 _pendingFlightChangeCounter = 0;
    Optional<bool> _pendingCanFlyResync;
    Optional<uint32> _rootAppliedTime;
    Optional<uint32> _rootLandingGraceStartTime;
    Optional<uint32> _pendingRootCounter;
    Optional<uint32> _pendingUnrootCounter;
    bool _rootAcked = false;
    Optional<uint32> _pendingKnockbackCounter;

    struct PendingControlledRoot
    {
        ObjectGuid Guid;
        uint32 Counter = 0;
        bool Apply = false;
    };

    Optional<PendingControlledRoot> _pendingControlledRoot;
};

#endif
