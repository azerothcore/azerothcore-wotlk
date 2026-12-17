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

#include "FormationMovementGenerator.h"
#include "Creature.h"
#include "CreatureAI.h"
#include "CreatureGroups.h"
#include "MoveSpline.h"
#include "MoveSplineInit.h"
#include "WaypointMovementGenerator.h"
#include <algorithm>
#include <cmath>

FormationMovementGenerator::FormationMovementGenerator(Unit* leader, float range, float angle, uint32 point1, uint32 point2)
    : AbstractFollower(leader), _range(range), _angle(angle), _point1(point1), _point2(point2), _lastLeaderSplineID(0),
    _hasPredictedDestination(false), _isMoving(false), _interrupted(false), _isRunningToCatchUp(false),
    _wasWalking(false), _nextMoveTimer(0)
{
}

void FormationMovementGenerator::DoInitialize(Creature* owner)
{
    if (owner->HasUnitState(UNIT_STATE_NOT_MOVE) || owner->IsMovementPreventedByCasting())
    {
        owner->StopMoving();
        return;
    }

    _nextMoveTimer.Reset(0);
}

void FormationMovementGenerator::DoFinalize(Creature* owner)
{
    SetCatchUpRun(owner, false);
    owner->ClearUnitState(UNIT_STATE_FOLLOW_MOVE);
}

void FormationMovementGenerator::DoReset(Creature* owner)
{
    DoInitialize(owner);
}

bool FormationMovementGenerator::DoUpdate(Creature* owner, uint32 diff)
{
    Unit* target = GetTarget();
    if (!owner || !target)
        return false;

    if (owner->HasUnitState(UNIT_STATE_NOT_MOVE) || owner->IsMovementPreventedByCasting())
    {
        // A move cut short must resume once the owner can move, even toward a leader that hasn't moved since.
        if (_isMoving)
            _interrupted = true;

        owner->StopMoving();
        _nextMoveTimer.Reset(0);
        _hasPredictedDestination = false;
        _isMoving = false;
        return true;
    }

    if (target->movespline->Finalized() && target->movespline->GetId() == _lastLeaderSplineID && _hasPredictedDestination)
    {
        owner->StopMoving();
        _nextMoveTimer.Reset(0);
        _hasPredictedDestination = false;
        _isMoving = false;
        return true;
    }

    if (!owner->movespline->Finalized())
        owner->SetHomePosition(owner->GetPosition());

    if (!target->movespline->Finalized() && target->movespline->GetId() != _lastLeaderSplineID)
    {
        float const angle = _angle;
        if (_point1 && target->IsCreature())
        {
            if (CreatureGroup* formation = target->ToCreature()->GetFormation())
            {
                if (Creature* leader = formation->GetLeader())
                {
                    uint32 currentWaypoint = leader->GetCurrentWaypointID() + 1;
                    if (currentWaypoint == _point1 || currentWaypoint == _point2)
                        _angle = Position::NormalizeOrientation(float(2 * M_PI) - _angle);
                }
            }
        }

        _lastLeaderSplineID = target->movespline->GetId();

        // The leader's spline to a node the running move already looked past needs no new move before the next beat.
        if (angle != _angle || owner->movespline->Finalized() || !IsExpectedLeaderSpline(target))
        {
            LaunchMovement(owner, target);
            return true;
        }
    }

    _nextMoveTimer.Update(diff);
    if (_nextMoveTimer.Passed())
    {
        _nextMoveTimer.Reset(FORMATION_MOVEMENT_INTERVAL);

        if (_interrupted || _lastLeaderPosition != target->GetPosition())
        {
            LaunchMovement(owner, target);
            return true;
        }
    }

    if (_isMoving && owner->movespline->Finalized())
    {
        _isMoving = false;
        owner->SetFacingTo(target->GetOrientation());
        MovementInform(owner);
    }

    return true;
}

void FormationMovementGenerator::LaunchMovement(Creature* owner, Unit* target)
{
    Position dest = target->GetPosition();
    float velocity = 0.0f;
    bool run = false;
    _expectedLeaderNodes.clear();

    if (!target->movespline->Finalized())
    {
        Movement::MoveSpline const& leaderSpline = *target->movespline;
        float heading = target->GetOrientation();

        // Aim at where the leader will be along its own path, so a turning leader doesn't send the follower
        // past the turn. Transport splines hold transport-local points, so those keep the leader's position.
        if (!leaderSpline.onTransport)
        {
            // A cyclic spline wraps into its next lap, as the leader does; any other stops at its end.
            int32 const duration = leaderSpline.Duration();
            int32 const lookahead = leaderSpline.timePassed() + FORMATION_PREDICTION_TIME;
            int32 predictedTime = std::min(lookahead, duration);
            if (leaderSpline.isCyclic() && duration > 0)
                predictedTime = lookahead % duration;

            float const progress = duration > 0 ? float(predictedTime) / float(duration) : 1.0f;

            G3D::Vector3 predicted;
            G3D::Vector3 direction;
            leaderSpline._Spline().evaluate_percent(progress, predicted);
            leaderSpline._Spline().evaluate_derivative(progress, direction);

            // A waypoint leader gets one spline per node, so the rest of the prediction runs over its next nodes.
            if (lookahead > duration && !leaderSpline.isCyclic())
            {
                float const distance = leaderSpline.Velocity() * (lookahead - duration) / IN_MILLISECONDS;
                PredictAlongWaypoints(target, distance, predicted, direction);
            }

            dest.Relocate(predicted.x, predicted.y, predicted.z);

            if (direction.x != 0.0f || direction.y != 0.0f)
                heading = std::atan2(direction.y, direction.x);
        }

        // The formation offset turns with the leader's heading there; the call adds the leader's orientation.
        target->MovePositionToFirstCollision(dest, _range, _angle + heading - target->GetOrientation());

        // Pace each move to take the prediction time, at half to one and a half times the leader's speed. A
        // follower too far behind a slower leader for that runs instead.
        velocity = leaderSpline.Velocity();
        float const neededSpeed = owner->GetExactDist(dest) * IN_MILLISECONDS / FORMATION_PREDICTION_TIME;
        float const maxSpeed = velocity * 1.5f;
        float const runSpeed = target->GetSpeed(MOVE_RUN);
        if (neededSpeed > maxSpeed && neededSpeed >= runSpeed * FORMATION_RUN_THRESHOLD &&
            runSpeed * FORMATION_RUN_SPEED_CAP > maxSpeed)
        {
            velocity = std::min(neededSpeed, runSpeed * FORMATION_RUN_SPEED_CAP);
            run = true;
        }
        else
            velocity = std::clamp(neededSpeed, velocity * 0.5f, maxSpeed);

        _hasPredictedDestination = true;
    }
    else
    {
        target->MovePositionToFirstCollision(dest, _range, _angle);
        _hasPredictedDestination = false;
    }

    // Spline validation also rejects near-zero catch-up velocities.
    if (velocity <= 0.01f)
        velocity = target->GetSpeed(MOVE_WALK);

    SetCatchUpRun(owner, run);

    Movement::MoveSplineInit init(owner);
    init.MoveTo(dest.GetPositionX(), dest.GetPositionY(), dest.GetPositionZ());
    init.SetVelocity(velocity);
    init.Launch();

    _lastLeaderPosition.Relocate(target->GetPosition());
    _isMoving = true;
    _interrupted = false;
    owner->AddUnitState(UNIT_STATE_FOLLOW_MOVE);
}

void FormationMovementGenerator::PredictAlongWaypoints(Unit* target, float distance, G3D::Vector3& position,
    G3D::Vector3& direction)
{
    if (!target->IsCreature() || target->GetMotionMaster()->GetCurrentMovementGeneratorType() != WAYPOINT_MOTION_TYPE)
        return;

    auto const* waypoints = static_cast<WaypointMovementGenerator<Creature> const*>(target->GetMotionMaster()->top());
    waypoints->GetUpcomingNodes(_expectedLeaderNodes, FORMATION_PREDICTION_NODES);

    for (G3D::Vector3 const& node : _expectedLeaderNodes)
    {
        G3D::Vector3 const segment = node - position;
        float const length = segment.length();
        if (length <= 0.0f)
            continue;

        direction = segment;
        if (length >= distance)
        {
            position += segment * (distance / length);
            return;
        }

        position = node;
        distance -= length;
    }
}

bool FormationMovementGenerator::IsExpectedLeaderSpline(Unit* target)
{
    G3D::Vector3 const destination = target->movespline->FinalDestination();
    for (auto itr = _expectedLeaderNodes.begin(); itr != _expectedLeaderNodes.end(); ++itr)
    {
        if (std::fabs(itr->x - destination.x) < 0.5f && std::fabs(itr->y - destination.y) < 0.5f)
        {
            _expectedLeaderNodes.erase(_expectedLeaderNodes.begin(), itr + 1);
            return true;
        }
    }

    _expectedLeaderNodes.clear();
    return false;
}

void FormationMovementGenerator::SetCatchUpRun(Creature* owner, bool run)
{
    if (run == _isRunningToCatchUp)
        return;

    // Running is a state of the creature, not of one move: remember how it moved, and give that back afterwards.
    if (run)
    {
        _wasWalking = owner->IsWalking();
        owner->SetWalk(false);
    }
    else if (_wasWalking)
        owner->SetWalk(true);

    _isRunningToCatchUp = run;
}

void FormationMovementGenerator::MovementInform(Creature* owner)
{
    if (owner->AI())
        owner->AI()->MovementInform(FORMATION_MOTION_TYPE, 0);
}
