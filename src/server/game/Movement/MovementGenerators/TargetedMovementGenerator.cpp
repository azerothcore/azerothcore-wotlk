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

#include "TargetedMovementGenerator.h"
#include "CombatManager.h"
#include "Creature.h"
#include "CreatureAI.h"
#include "MoveSpline.h"
#include "MoveSplineInit.h"
#include "Pet.h"
#include "Player.h"
#include "Spell.h"
#include "ThreatManager.h"
#include "Transport.h"
#include <G3D/Vector3.h>

static bool IsMutualChase(Unit* owner, Unit* target)
{
    if (target->GetMotionMaster()->GetCurrentMovementGeneratorType() != CHASE_MOTION_TYPE)
        return false;

    return target->GetVictim() == owner;
}

inline float GetChaseRange(Unit const* owner, Unit const* target)
{
    float hitboxSum = owner->GetCombatReach() + target->GetCombatReach();

    float hoverDelta = owner->GetHoverHeight() - target->GetHoverHeight();
    if (hoverDelta != 0.0f)
        return std::sqrt(std::max(hitboxSum * hitboxSum - hoverDelta * hoverDelta, 0.0f));

    return hitboxSum;
}

template<class T>
bool ChaseMovementGenerator<T>::PositionOkay(T* owner, Unit* target, Optional<float> maxDistance, Optional<ChaseAngle> angle)
{
    Optional<bool> withinLOS;
    return PositionOkay(owner, target, maxDistance, angle, withinLOS);
}

template<class T>
bool ChaseMovementGenerator<T>::PositionOkay(T* owner, Unit* target, Optional<float> maxDistance,
    Optional<ChaseAngle> angle, Optional<bool>& withinLOS)
{
    float const distSq = owner->GetExactDistSq(target);

    // Distance between owner(chaser) and target is greater than the allowed distance.
    if (maxDistance && distSq > G3D::square(*maxDistance))
        return false;

    // owner's relative angle to its target is not within boundaries
    if (angle && !angle->IsAngleOkay(target->GetRelativeAngle(owner)))
        return false;

    // owner cannot see its target
    if (!withinLOS)
        withinLOS = owner->IsWithinLOSInMap(target);

    return *withinLOS;
}

template<class T>
void ChaseMovementGenerator<T>::SetOffsetAndAngle(std::optional<ChaseRange> dist, std::optional<ChaseAngle> angle)
{
    _range = dist;
    _angle = angle;
    _fallbackPositioning = false;
    _lastTargetPosition.reset();
    if (i_path)
        i_path->Clear();
}

template<class T>
void ChaseMovementGenerator<T>::SetNewTarget(Unit* target)
{
    if (target != GetTarget())
        _firstPath = true;

    SetTarget(target);
    _fallbackPositioning = false;
    _lastTargetPosition.reset();
    if (i_path)
        i_path->Clear();
}

template<class T>
void ChaseMovementGenerator<T>::DistanceYourself(T* owner, float distance)
{
    // make a new path if we have to...
    if (!i_path)
        i_path = std::make_unique<PathGenerator>(owner);
    else
        i_path->Clear();

    float x, y, z;
    GetTarget()->GetNearPoint(owner, x, y, z, owner->GetBoundaryRadius(), distance, GetTarget()->GetAngle(owner));
    if (DispatchSplineToPosition(owner, x, y, z, false, false, 0.f, false, false))
    {
        m_currentMode = CHASE_MODE_DISTANCING;
        if constexpr (!std::is_same_v<T, Player>)
        {
            owner->AI()->DistancingStarted();
        }
    }
}

// Whether the owner could attack its target while standing at the given position
template<class T>
bool ChaseMovementGenerator<T>::IsTargetInReachFrom(Creature const* owner, G3D::Vector3 const& pos) const
{
    Unit const* target = GetTarget();
    float const meleeRange = owner->GetMeleeRange(target);

    if (!IsMeleeChase())
    {
        float const maxRange = std::max(_range->MaxRange + GetChaseRange(owner, target), meleeRange);
        return target->GetExactDistSq(pos.x, pos.y, pos.z) <= G3D::square(maxRange);
    }

    // fliers are not bound to the height their path ends at
    if (owner->CanFly())
        return target->GetExactDist2dSq(pos.x, pos.y) <= G3D::square(meleeRange);

    return target->GetExactDistSq(pos.x, pos.y, pos.z) <= G3D::square(meleeRange);
}

// Whether the given position is right below or above the target and still out of reach
template<class T>
bool ChaseMovementGenerator<T>::IsDeadEnd(Creature const* owner, G3D::Vector3 const& pos) const
{
    return GetTarget()->GetExactDist2dSq(pos.x, pos.y) <= G3D::square(owner->GetMeleeRange(GetTarget()))
        && !IsTargetInReachFrom(owner, pos);
}

template<class T>
void ChaseMovementGenerator<T>::SetTargetUnreachable(Creature* owner)
{
    Unit* target = GetTarget();

    // the evade timer of a previous target does not count for this one
    if (owner->GetCannotReachTarget() != target->GetGUID())
        owner->SetCannotReachTarget();

    owner->SetCannotReachTarget(target->GetGUID());

    // ranged units also chase into melee for a while (e.g. silenced or without line of sight)
    bool const isMeleeUnit = IsMeleeChase() && !(owner->AI() && owner->AI()->IsRangedUnit());

    // a melee creature with nobody else to fight does not wait for a flying target to come down
    if (!NeedsOnlyPath(owner) && isMeleeUnit && target->IsFlying() && !owner->IsWithinMeleeRange(target)
        && owner->GetThreatMgr().GetThreatListSize() <= 1)
        owner->GetCombatManager().ExpireEvadeTimer();
}

// Whether the target only counts as unreachable when no path is found
template<class T>
bool ChaseMovementGenerator<T>::NeedsOnlyPath(Creature const* owner) const
{
    if (owner->IsPet() || owner->IsControlledByPlayer())
        return true;

    // fights between NPCs may be staged out of reach
    Unit const* target = GetTarget();
    if (!target->IsCharmedOwnedByPlayerOrPlayer())
        return true;

    // vehicles driven by players fight from the air, out of reach of their attackers (e.g. Oculus drakes)
    return target->IsCreature() && target->IsVehicle();
}

template<class T>
void ChaseMovementGenerator<T>::UpdateReachabilityOnArrival(Creature* owner)
{
    if (NeedsOnlyPath(owner) || IsTargetInReachFrom(owner, owner->GetPosition()))
        owner->SetCannotReachTarget();
    // jumps and knockbacks end soon
    else if (!GetTarget()->IsFalling() && !GetTarget()->IsOnParabolicSpline())
        SetTargetUnreachable(owner);
}

template<class T>
bool ChaseMovementGenerator<T>::DispatchSplineToPosition(T* owner, float x, float y, float z, bool walk, bool cutPath, float maxTarget, bool forceDest, bool target)
{
    Creature* cOwner = owner->ToCreature();
    G3D::Vector3 const targetPos = GetTarget()->GetPosition();

    if (owner->IsHovering())
        owner->UpdateAllowedPositionZ(x, y, z);

    auto isPathUsable = [&]()
    {
        uint32 pathType = i_path->GetPathType();
        if (pathType & PATHFIND_NOPATH)
            return false;

        // For pets, treat incomplete paths as failures to avoid clipping through geometry
        // Players and Player-controlled units have more erratic movement, skip failure
        if (cOwner && (cOwner->IsPet() || cOwner->IsControlledByPlayer())
            && !GetTarget()->IsCharmedOwnedByPlayerOrPlayer())
            if (pathType & PATHFIND_INCOMPLETE)
                return false;

        return true;
    };

    bool pathFailed = !i_path->CalculatePath(x, y, z, forceDest) || !isPathUsable();
    bool usedFallback = false;

    // Targets with an oversized combat reach can stand entirely over unwalkable space
    // (e.g. Kologarn) so pathing to their center or to an angled near point (pets chase
    // to behind the target, which may hang over the void) fails even though the melee
    // ring covers the navmesh. Retry against the nearest point on the ring, ignoring the
    // chase angle, via GetNearPoint2D: GetNearPoint's LoS repositioning must be avoided
    // here, it can rotate the point to the far side of the target.
    if (pathFailed && IsMeleeChase()
        && !GetTarget()->IsCharmedOwnedByPlayerOrPlayer() && GetTarget()->GetCombatReach() > NOMINAL_MELEE_RANGE)
    {
        GetTarget()->GetNearPoint2D(owner, x, y, 0.0f, GetTarget()->GetAngle(owner));
        z = targetPos.z;
        owner->UpdateAllowedPositionZ(x, y, z);
        if (std::abs(z - targetPos.z) < maxTarget)
        {
            i_path->Clear();
            pathFailed = !i_path->CalculatePath(x, y, z, forceDest) || !isPathUsable();
            // the destination already lies on the melee ring, nothing to cut
            cutPath = false;

            if (!pathFailed)
                usedFallback = true;
        }

        if (pathFailed)
        {
            // If the nearest point on the melee ring is also unpathable (e.g. Brain of Yogg-Saron
            // where the 30yd combat reach extends beyond the room's walls into geometry, but the
            // floor directly underneath the target is walkable), fall back to pathing directly
            // toward the target's ground position and cut the path once within combat range.
            float groundZ = targetPos.z;
            owner->UpdateAllowedPositionZ(targetPos.x, targetPos.y, groundZ);
            if (std::abs(groundZ - targetPos.z) < maxTarget)
            {
                x = targetPos.x;
                y = targetPos.y;
                z = groundZ;
                i_path->Clear();
                pathFailed = !i_path->CalculatePath(x, y, z, forceDest) || !isPathUsable();
                cutPath = true;
                if (!pathFailed)
                    usedFallback = true;
            }
        }
    }

    if (pathFailed)
    {
        _fallbackPositioning = false;
        if (cOwner)
        {
            SetTargetUnreachable(cOwner);

            if (cOwner->IsPet() || cOwner->IsControlledByPlayer())
                cOwner->AttackStop();
        }

        owner->StopMoving();
        return false;
    }

    _fallbackPositioning = usedFallback;

    if (cutPath)
        i_path->ShortenPathUntilDist(targetPos, maxTarget);

    if (cOwner)
    {
        // the fallback destinations were already checked against the target's reach
        if (!target || usedFallback || NeedsOnlyPath(cOwner)
            || IsTargetInReachFrom(cOwner, i_path->GetPath().back()))
            cOwner->SetCannotReachTarget();
        // only the first path may lead below or above a target out of reach, jumps and knockbacks end soon
        else if (!_firstPath && !GetTarget()->IsFalling() && !GetTarget()->IsOnParabolicSpline()
            && IsDeadEnd(cOwner, i_path->GetPath().back()))
        {
            // a movement already under way is finished first
            if (!owner->HasUnitState(UNIT_STATE_CHASE_MOVE))
                UpdateReachabilityOnArrival(cOwner);

            return false;
        }
        else if (cOwner->GetCannotReachTarget() != GetTarget()->GetGUID())
            cOwner->SetCannotReachTarget();
    }

    if (target)
        _firstPath = false;

    owner->AddUnitState(UNIT_STATE_CHASE_MOVE);
    i_recalculateTravel = true;

    Movement::MoveSplineInit init(owner);
    init.MovebyPath(i_path->GetPath());
    if (target)
        init.SetFacing(GetTarget());
    init.SetWalk(walk);
    init.Launch();

    return true;
}

template<class T>
bool ChaseMovementGenerator<T>::DoUpdate(T* owner, uint32 time_diff)
{
    if (!GetTarget() || !GetTarget()->IsInWorld() || !owner->IsInMap(GetTarget()))
        return false;

    if (!owner || !owner->IsAlive())
        return false;

    Creature* cOwner = owner->ToCreature();

    if (owner->HasUnitState(UNIT_STATE_NO_COMBAT_MOVEMENT)) // script paused combat movement
    {
        owner->StopMoving();
        _lastTargetPosition.reset();
        if (i_path)
            i_path->Clear();

        if (cOwner)
            cOwner->SetCannotReachTarget();

        return true;
    }

    bool isStoppedBecauseOfCasting = cOwner && cOwner->IsMovementPreventedByCasting();

    bool const isPaused = owner->HasUnitState(UNIT_STATE_NOT_MOVE) || HasLostTarget(owner) || isStoppedBecauseOfCasting;

    // splines cannot launch at this speed (see MoveSplineInitArgs::Validate), e.g. Hardened Bark (62663) at 20 stacks
    // distancing only ends with its movement, so it is not paused
    bool const isSlowedToStop = !isPaused && m_currentMode != CHASE_MODE_DISTANCING && owner->GetSpeed(MOVE_RUN) <= 0.01f;

    // the owner might be unable to move (rooted, casting or slowed to a stop), or we have lost the target, pause movement
    if (isPaused || isSlowedToStop)
    {
        // Every time a caster mob stops to cast a spell, the leash timer ticks down. Once the timer expires, the mob evades and walks home.
        owner->StopMoving();
        _lastTargetPosition.reset();
        if (i_path)
            i_path->Clear();

        if (cOwner)
            cOwner->SetCannotReachTarget();

        // it can still turn towards its target
        if (isSlowedToStop)
            owner->SetInFront(GetTarget());

        return true;
    }

    bool forceDest =
        //(cOwner && (cOwner->isWorldBoss() || cOwner->IsDungeonBoss())) || // force for all bosses, even not in instances
        (GetTarget()->IsPlayer() && GetTarget()->ToPlayer()->IsGameMaster()) || // for .npc follow
        (owner->CanFly())
        ; // closes "bool forceDest", that way it is more appropriate, so we can comment out crap whenever we need to

    Unit* target = GetTarget();

    bool mutualChase = IsMutualChase(owner, target);
    bool const mutualTarget = target->GetVictim() == owner;
    float const chaseRange = GetChaseRange(owner, target);
    float const meleeRange = owner->GetMeleeRange(target);
    float const minTarget = (_range ? _range->MinTolerance : 0.0f) + chaseRange;
    float const maxRange = _range ? _range->MaxRange + chaseRange : meleeRange; // melee range already includes hitboxes
    float const maxTarget = _range ? _range->MaxTolerance + chaseRange : CONTACT_DISTANCE + chaseRange;

    Optional<ChaseAngle> angle = (mutualChase || _fallbackPositioning) ? Optional<ChaseAngle>() : _angle;

    // Prevent almost infinite spinning of mutual targets.
    if (angle && !mutualChase && _mutualChase && mutualTarget && chaseRange < meleeRange)
    {
        angle = Optional<ChaseAngle>();
        mutualChase = true;
    }

    // Prevent almost infinite spinning for pets with mutualTarget
    // _mutualChase is false for previous check
    if (angle && !mutualChase && !_mutualChase && mutualTarget && chaseRange < meleeRange && cOwner && cOwner->IsPet())
    {
        angle = Optional<ChaseAngle>();
        mutualChase = true;
    }

    // periodically check if we're already in the expected range...
    i_recheckDistance.Update(time_diff);
    bool const recheck = i_recheckDistance.Passed();
    Optional<bool> withinLOS;
    if (recheck)
    {
        i_recheckDistance.Reset(400); // Sniffed value

        if (m_currentMode != CHASE_MODE_DISTANCING)
        {
            if (i_recalculateTravel && PositionOkay(owner, target, maxTarget, angle, withinLOS))
            {
                if ((owner->HasUnitState(UNIT_STATE_CHASE_MOVE) && !target->isMoving() && !mutualChase) || _range)
                {
                    i_recalculateTravel = false;
                    i_path = nullptr;
                    if (cOwner)
                        cOwner->SetCannotReachTarget();
                    owner->StopMoving();
                    owner->SetInFront(target);
                    MovementInform(owner);
                    return true;
                }
            }
        }
    }

    // ignore orientation-only changes when no chase angle is enforced
    auto hasTargetMoved = [&]()
    {
        constexpr float CHASE_TARGET_MOVED_DIST_SQ = 0.04f; // 0.2 yd
        return !_lastTargetPosition
            || target->GetExactDistSq(_lastTargetPosition.value()) > CHASE_TARGET_MOVED_DIST_SQ
            || (angle && !G3D::fuzzyEq(target->GetOrientation(), _lastTargetPosition->GetOrientation()));
    };

    // if we're done moving, we want to clean up
    if (owner->HasUnitState(UNIT_STATE_CHASE_MOVE) && owner->movespline->Finalized())
    {
        i_recalculateTravel = false;
        i_path = nullptr;
        owner->ClearUnitState(UNIT_STATE_CHASE_MOVE);
        owner->SetInFront(target);

        if (cOwner)
        {
            if (m_currentMode == CHASE_MODE_DISTANCING || _fallbackPositioning)
                cOwner->SetCannotReachTarget();
            // a target that moved meanwhile gets a new path below
            else if (!hasTargetMoved())
                UpdateReachabilityOnArrival(cOwner);
        }

        MovementInform(owner);
    }

    if (cOwner)
    {
        if (i_recalculateTravel)
            i_leashExtensionTimer.Reset(cOwner->GetAttackTime(BASE_ATTACK));
    }

    if (m_currentMode == CHASE_MODE_DISTANCING)
        return true;

    // if the target moved, we have to consider whether to adjust
    // lost sight alone only matters once stopped
    bool const targetMoved = hasTargetMoved();
    bool stoppedLostLOS = false;
    if (!targetMoved && mutualChase == _mutualChase && recheck && !owner->HasUnitState(UNIT_STATE_CHASE_MOVE))
    {
        if (!withinLOS)
            withinLOS = owner->IsWithinLOSInMap(target);

        stoppedLostLOS = !*withinLOS;
    }

    if (targetMoved || mutualChase != _mutualChase || stoppedLostLOS)
    {
        _lastTargetPosition = target->GetPosition();
        _mutualChase = mutualChase;
        _fallbackPositioning = false;
        angle = mutualChase ? Optional<ChaseAngle>() : _angle;
        if (owner->HasUnitState(UNIT_STATE_CHASE_MOVE) || stoppedLostLOS
            || !PositionOkay(owner, target, maxTarget, angle, withinLOS))
        {
            // can we get to the target?
            if (cOwner && !target->isInAccessiblePlaceFor(cOwner))
            {
                SetTargetUnreachable(cOwner);
                cOwner->StopMoving();
                i_path = nullptr;
                return true;
            }

            // figure out which way we want to move
            float x, y, z;
            target->GetPosition(x, y, z);
            bool withinRange = owner->IsInDist(target, maxRange);
            bool moveToward = true;
            if (withinRange)
            {
                if (!withinLOS)
                    withinLOS = owner->IsWithinLOSInMap(target);

                moveToward = !*withinLOS;
            }

            // keep existing PathGenerator across same-target repaths to reuse Detour poly corridor
            if (!i_path)
                i_path = std::make_unique<PathGenerator>(owner);
            else if (moveToward != _movingTowards)
                i_path->Clear();

            _movingTowards = moveToward;

            // Predict chase destination to keep up with chase target
            float additionalRange = 0;
            bool predictDestination = !mutualChase && target->isMoving();
            if (predictDestination)
            {
                UnitMoveType moveType = MOVE_RUN;
                if (target->CanFly())
                    moveType = target->HasUnitMovementFlag(MOVEMENTFLAG_BACKWARD) ? MOVE_FLIGHT_BACK : MOVE_FLIGHT;
                else
                {
                    if (target->IsWalking())
                        moveType = MOVE_WALK;
                    else
                        moveType = target->HasUnitMovementFlag(MOVEMENTFLAG_BACKWARD) ? MOVE_RUN_BACK : MOVE_RUN;
                }
                float speed = target->GetSpeed(moveType) * 0.5f;
                additionalRange = owner->GetExactDistSq(target) < G3D::square(speed) ? 0 : speed;
            }

            bool shortenPath;

            // if we want to move toward the target and there's no fixed angle...
            if (moveToward && !angle)
            {
                // ...we'll pathfind to the center, then shorten the path
                shortenPath = true;
            }
            else
            {
                // otherwise, we fall back to nearpoint finding
                target->GetNearPoint(owner, x, y, z, (moveToward ? maxTarget : minTarget) - chaseRange - additionalRange, 0, angle ? target->ToAbsoluteAngle(angle->RelativeAngle) : target->GetAngle(owner));
                shortenPath = false;
            }

            bool walk = false;
            if (cOwner && !cOwner->IsPet())
            {
                switch (cOwner->GetMovementTemplate().GetChase())
                {
                    case CreatureChaseMovementType::CanWalk:
                        walk = owner->IsWalking();
                        break;
                    case CreatureChaseMovementType::AlwaysWalk:
                        walk = true;
                        break;
                    default:
                        break;
                }
            }

            DispatchSplineToPosition(owner, x, y, z, walk, shortenPath, maxTarget, forceDest, true);
        }
        else if (cOwner)
            cOwner->SetCannotReachTarget();
    }

    return true;
}

//-----------------------------------------------//
template<>
void ChaseMovementGenerator<Player>::DoInitialize(Player* owner)
{
    i_path = nullptr;
    _lastTargetPosition.reset();
    _movingTowards = true;
    _fallbackPositioning = false;
    _firstPath = true;
    owner->StopMoving();
    owner->AddUnitState(UNIT_STATE_CHASE);
}

template<>
void ChaseMovementGenerator<Creature>::DoInitialize(Creature* owner)
{
    i_path = nullptr;
    _lastTargetPosition.reset();
    _movingTowards = true;
    _fallbackPositioning = false;
    _firstPath = true;
    i_recheckDistance.Reset(0);
    i_leashExtensionTimer.Reset(owner->GetAttackTime(BASE_ATTACK));
    owner->AddUnitState(UNIT_STATE_CHASE);
}

template<class T>
void ChaseMovementGenerator<T>::DoFinalize(T* owner)
{
    owner->ClearUnitState(UNIT_STATE_CHASE | UNIT_STATE_CHASE_MOVE);
    if (Creature* cOwner = owner->ToCreature())
    {
        cOwner->SetCannotReachTarget();
    }
}

template<class T>
void ChaseMovementGenerator<T>::DoReset(T* owner)
{
    DoInitialize(owner);
}

template<class T>
void ChaseMovementGenerator<T>::MovementInform(T* owner)
{
    if (!owner->IsCreature())
        return;

    switch (m_currentMode)
    {
        default:
        {
            // Pass back the GUIDLow of the target. If it is pet's owner then PetAI will handle
            if (CreatureAI* AI = owner->ToCreature()->AI())
                AI->MovementInform(CHASE_MOTION_TYPE, GetTarget()->GetGUID().GetCounter());
            break;
        }
        case CHASE_MODE_DISTANCING:
        {
            if (CreatureAI* AI = owner->ToCreature()->AI())
                AI->DistancingEnded();
            break;
        }
    }

    m_currentMode = CHASE_MODE_NORMAL;
}

//-----------------------------------------------//

// Sniffed: a pet catching up to its owner tops out at 2.6x the owner's current run speed.
constexpr float FOLLOW_CATCHUP_MAX_MULTIPLIER = 2.6f;

static float GetTargetSpeedInMotion(Unit* target)
{
    if (!target->movespline->Finalized())
        return target->movespline->Velocity();

    return target->GetSpeed(target->m_movementInfo.GetSpeedType());
}

static Optional<float> GetVelocity(Unit* owner, Unit* target, G3D::Vector3 const& dest, bool playerPet)
{
    Optional<float> speed = {};
    if (owner->IsInCombat() || owner->IsVehicle() || owner->HasUnitFlag(UNIT_FLAG_POSSESSED))
        return speed;

    // Guardians without a pet bar (Mirror Image, Shaman Elementals, ...) keep their own run speed.
    if (owner->IsGuardian() && !owner->IsControllableGuardian())
        return speed;

    bool isPetLike = owner->IsPet() || owner->IsGuardian() || owner->GetGUID() == target->GetCritterGUID() || owner->GetCharmerOrOwnerGUID() == target->GetGUID();

    // For pets/guardians/critters: sync with target's speed
    if (isPetLike)
    {
        speed = GetTargetSpeedInMotion(target);

        if (playerPet)
        {
            float distance = owner->GetDistance2d(dest.x, dest.y) - target->GetObjectSize() - (*speed / 2.f);
            if (distance > 0.f)
            {
                float const multiplier = std::min(1.f + (distance / 10.f), FOLLOW_CATCHUP_MAX_MULTIPLIER);
                *speed *= multiplier;
            }
        }
    }
    // Creature following another creature: keep the leader's pace only while it moves. A standing leader
    // would hand out its walk or run speed, so the follower closes in at its own speed instead.
    else if (owner->IsCreature() && target->IsCreature() && !target->movespline->Finalized())
        speed = target->movespline->Velocity();

    return speed;
}

static Position const PredictPosition(Unit* target)
{
    Position pos = target->GetPosition();
    // 0.5 - it's time (0.5 sec) between starting movement opcode (e.g. MSG_MOVE_START_FORWARD) and MSG_MOVE_HEARTBEAT sent by client
    float speed = target->GetSpeed(target->m_movementInfo.GetSpeedType()) * 0.5f;
    float orientation = target->GetOrientation();

    if (target->m_movementInfo.HasMovementFlag(MOVEMENTFLAG_FORWARD))
    {
        pos.m_positionX += cos(orientation) * speed;
        pos.m_positionY += std::sin(orientation) * speed;
    }
    else if (target->m_movementInfo.HasMovementFlag(MOVEMENTFLAG_BACKWARD))
    {
        pos.m_positionX -= cos(orientation) * speed;
        pos.m_positionY -= std::sin(orientation) * speed;
    }

    if (target->m_movementInfo.HasMovementFlag(MOVEMENTFLAG_STRAFE_LEFT))
    {
        pos.m_positionX += cos(orientation + M_PI / 2.f) * speed;
        pos.m_positionY += std::sin(orientation + M_PI / 2.f) * speed;
    }
    else if (target->m_movementInfo.HasMovementFlag(MOVEMENTFLAG_STRAFE_RIGHT))
    {
        pos.m_positionX += cos(orientation - M_PI / 2.f) * speed;
        pos.m_positionY += std::sin(orientation - M_PI / 2.f) * speed;
    }

    return pos;
}

static bool IsValidPredictedPosition(Unit* target, Position const& predicted)
{
    Position current = target->GetPosition();

    if (current.GetExactDist2d(&predicted) > 15.0f)
        return false;

    // Check line of sight from current to predicted to avoid clipping through geometry
    if (!target->IsWithinLOS(predicted.GetPositionX(), predicted.GetPositionY(), predicted.GetPositionZ()))
        return false;

    return true;
}

template<class T>
bool FollowMovementGenerator<T>::PositionOkay(Unit* target, bool isPlayerPet, bool& targetIsMoving, uint32 diff)
{
    if (!_lastTargetPosition)
        return false;

    float exactDistSq = target->GetExactDistSq(_lastTargetPosition->GetPositionX(), _lastTargetPosition->GetPositionY(), _lastTargetPosition->GetPositionZ());
    float distanceTolerance = 0.25f;
    // For creatures, increase tolerance
    if (target->IsCreature())
    {
        distanceTolerance += _range + _range;
    }

    if (isPlayerPet)
    {
        targetIsMoving = target->m_movementInfo.HasMovementFlag(MOVEMENTFLAG_FORWARD | MOVEMENTFLAG_BACKWARD | MOVEMENTFLAG_STRAFE_LEFT | MOVEMENTFLAG_STRAFE_RIGHT);
    }

    if (exactDistSq > distanceTolerance)
        return false;

    if (isPlayerPet)
    {
        if (!targetIsMoving)
        {
            if (i_recheckPredictedDistanceTimer.GetExpiry())
            {
                i_recheckPredictedDistanceTimer.Update(diff);
                if (i_recheckPredictedDistanceTimer.Passed())
                {
                    i_recheckPredictedDistanceTimer = 0;
                    return false;
                }
            }

            return true;
        }

        return false;
    }

    return true;
}

template<class T>
bool FollowMovementGenerator<T>::DoUpdate(T* owner, uint32 time_diff)
{
    if (!GetTarget() || !GetTarget()->IsInWorld() || !owner->IsInMap(GetTarget()))
        return false;

    if (!owner || !owner->IsAlive())
        return false;

    Creature* cOwner = owner->ToCreature();
    Unit* target = GetTarget();

    // the owner might be unable to move (rooted or casting), or we have lost the target, pause movement
    if (owner->HasUnitState(UNIT_STATE_NOT_MOVE) || (cOwner && owner->ToCreature()->IsMovementPreventedByCasting()))
    {
        i_path = nullptr;
        owner->StopMoving();
        _lastTargetPosition.reset();
        return true;
    }

    bool followingMaster = false;
    Pet* oPet = owner->ToPet();
    if (oPet)
    {
        if (target->GetGUID() == oPet->GetOwnerGUID())
            followingMaster = true;
    }

    bool forceDest =
        (followingMaster) || // allow pets following their master to cheat while generating paths
        (GetTarget()->IsPlayer() && GetTarget()->ToPlayer()->IsGameMaster()) // for .npc follow
        ; // closes "bool forceDest", that way it is more appropriate, so we can comment out crap whenever we need to

    bool targetIsMoving = false;
    bool isPlayerPet = owner->IsGuardian() && target->IsPlayer();
    bool isFollowingPlayer = target->IsPlayer();

    if (!_repathCooldown.Passed())
        _repathCooldown.Update(time_diff);

    if (PositionOkay(target, isPlayerPet, targetIsMoving, time_diff))
    {
        if (owner->HasUnitState(UNIT_STATE_FOLLOW_MOVE) && owner->movespline->Finalized())
        {
            owner->ClearUnitState(UNIT_STATE_FOLLOW_MOVE);
            i_path = nullptr;
            MovementInform(owner);

            if (i_recheckPredictedDistance)
            {
                i_recheckPredictedDistanceTimer.Reset(1000);
            }

            owner->SetFacingTo(target->GetOrientation());
        }
    }
    else
    {
        // Throttle repaths while actively following a moving target unless it teleported or stopped
        constexpr float FOLLOW_TELEPORT_DIST_SQ = 100.0f; // 10 yd
        bool const leaderMoving = isPlayerPet ? targetIsMoving : target->isMoving();
        if (_lastTargetPosition && !_repathCooldown.Passed()
            && owner->HasUnitState(UNIT_STATE_FOLLOW_MOVE) && !owner->movespline->Finalized()
            && leaderMoving
            && target->GetExactDistSq(*_lastTargetPosition) < FOLLOW_TELEPORT_DIST_SQ)
            return true;

        Position targetPosition = target->GetPosition();
        _lastTargetPosition = targetPosition;

        // If player is moving and their position is not updated, we need to predict position
        if (targetIsMoving)
        {
            Position predictedPosition = PredictPosition(target);
            if (_lastPredictedPosition && _lastPredictedPosition->GetExactDistSq(&predictedPosition) < 0.25f)
                return true;

            if (IsValidPredictedPosition(target, predictedPosition))
            {
                _lastPredictedPosition = predictedPosition;
                targetPosition = predictedPosition;
                i_recheckPredictedDistance = true;
            }
            else
            {
                _lastPredictedPosition.reset();
                i_recheckPredictedDistance = false;
            }
        }
        else
        {
            i_recheckPredictedDistance = false;
            i_recheckPredictedDistanceTimer.Reset(0);
            _lastPredictedPosition.reset();
        }

        if (!i_path)
            i_path = std::make_unique<PathGenerator>(owner);

        target->MovePositionToFirstCollision(targetPosition, owner->GetCombatReach() + _range, target->ToAbsoluteAngle(_angle.RelativeAngle) - target->GetOrientation());

        float x, y, z;
        targetPosition.GetPosition(x, y, z);

        if (owner->IsHovering())
            owner->UpdateAllowedPositionZ(x, y, z);

        bool success = i_path->CalculatePath(x, y, z, forceDest);
        if (!success || (i_path->GetPathType() & PATHFIND_NOPATH && !followingMaster))
        {
            if (!owner->IsStopped())
                owner->StopMoving();

            // Teleport if stuck and too far away
            if (cOwner && isFollowingPlayer)
            {
                float const distance = owner->GetDistance2d(target);
                if (distance > 20.f)
                {
                    float teleX;
                    float teleY;
                    float teleZ;

                    target->GetClosePoint(teleX, teleY, teleZ, owner->GetCombatReach());
                    teleZ = owner->GetMapHeight(teleX, teleY, teleZ);
                    i_path.reset();
                    _lastTargetPosition.reset();
                    _lastPredictedPosition.reset();
                    owner->NearTeleportTo(teleX, teleY, teleZ, target->GetOrientation());
                    return true;
                }
            }
            return true;
        }

        _repathCooldown.Reset(200);
        owner->AddUnitState(UNIT_STATE_FOLLOW_MOVE);

        Movement::MoveSplineInit init(owner);
        init.MovebyPath(i_path->GetPath());
        if (_inheritWalkState)
            init.SetWalk(target->IsWalking());

        if (_inheritSpeed)
            if (Optional<float> velocity = GetVelocity(owner, target, i_path->GetActualEndPosition(), owner->IsGuardian()))
                init.SetVelocity(*velocity);
        init.Launch();
    }

    return true;
}

template<class T>
void FollowMovementGenerator<T>::DoInitialize(T* owner)
{
    i_path = nullptr;
    _repathCooldown.Reset(0);
    _lastTargetPosition.reset();
    owner->AddUnitState(UNIT_STATE_FOLLOW);
}

template<class T>
void FollowMovementGenerator<T>::DoFinalize(T* owner)
{
    owner->ClearUnitState(UNIT_STATE_FOLLOW | UNIT_STATE_FOLLOW_MOVE);
}

template<class T>
void FollowMovementGenerator<T>::DoReset(T* owner)
{
    DoInitialize(owner);
}

template<class T>
void FollowMovementGenerator<T>::MovementInform(T* owner)
{
    if (!owner->IsCreature())
        return;

    // Pass back the GUIDLow of the target. If it is pet's owner then PetAI will handle
    if (CreatureAI* AI = owner->ToCreature()->AI())
        AI->MovementInform(FOLLOW_MOTION_TYPE, GetTarget()->GetGUID().GetCounter());
}

//-----------------------------------------------//

template void ChaseMovementGenerator<Player>::DoFinalize(Player*);
template void ChaseMovementGenerator<Creature>::DoFinalize(Creature*);
template void ChaseMovementGenerator<Player>::DoReset(Player*);
template void ChaseMovementGenerator<Creature>::DoReset(Creature*);
template bool ChaseMovementGenerator<Player>::DoUpdate(Player*, uint32);
template bool ChaseMovementGenerator<Creature>::DoUpdate(Creature*, uint32);
template void ChaseMovementGenerator<Unit>::MovementInform(Unit*);

template bool ChaseMovementGenerator<Creature>::PositionOkay(Creature*, Unit*, Optional<float>, Optional<ChaseAngle>);
template void ChaseMovementGenerator<Creature>::SetOffsetAndAngle(std::optional<ChaseRange>, std::optional<ChaseAngle>);
template void ChaseMovementGenerator<Creature>::SetNewTarget(Unit*);
template void ChaseMovementGenerator<Creature>::DistanceYourself(Creature*, float);
template bool ChaseMovementGenerator<Player>::PositionOkay(Player*, Unit*, Optional<float>, Optional<ChaseAngle>);
template void ChaseMovementGenerator<Player>::SetOffsetAndAngle(std::optional<ChaseRange>, std::optional<ChaseAngle>);
template void ChaseMovementGenerator<Player>::SetNewTarget(Unit*);
template void ChaseMovementGenerator<Player>::DistanceYourself(Player*, float);

template void FollowMovementGenerator<Player>::DoInitialize(Player*);
template void FollowMovementGenerator<Creature>::DoInitialize(Creature*);
template void FollowMovementGenerator<Player>::DoFinalize(Player*);
template void FollowMovementGenerator<Creature>::DoFinalize(Creature*);
template void FollowMovementGenerator<Player>::DoReset(Player*);
template void FollowMovementGenerator<Creature>::DoReset(Creature*);
template bool FollowMovementGenerator<Player>::DoUpdate(Player*, uint32);
template bool FollowMovementGenerator<Creature>::DoUpdate(Creature*, uint32);
