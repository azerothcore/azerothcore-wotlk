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
#include <algorithm>
#include <cmath>

FormationMovementGenerator::FormationMovementGenerator(Unit* leader, float range, float angle, uint32 point1, uint32 point2)
    : AbstractFollower(leader), _range(range), _angle(angle), _point1(point1), _point2(point2), _lastLeaderSplineID(0),
    _hasPredictedDestination(false), _isMoving(false), _interrupted(false), _nextMoveTimer(0)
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

        LaunchMovement(owner, target);
        _lastLeaderSplineID = target->movespline->GetId();
        return true;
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

    if (!target->movespline->Finalized())
    {
        Movement::MoveSpline const& leaderSpline = *target->movespline;
        float heading = target->GetOrientation();
        int32 leadTime = FORMATION_PREDICTION_TIME;

        // Aim at where the leader will be along its own spline, so a turning leader doesn't send the follower
        // past the turn. Transport splines hold transport-local points, so those keep the leader's position.
        if (!leaderSpline.onTransport)
        {
            // A cyclic spline wraps into its next lap, as the leader does; any other stops at its end, which
            // the leader reaches sooner.
            int32 const duration = leaderSpline.Duration();
            int32 const lookahead = leaderSpline.timePassed() + FORMATION_PREDICTION_TIME;
            int32 predictedTime = std::min(lookahead, duration);
            if (leaderSpline.isCyclic() && duration > 0)
                predictedTime = lookahead % duration;
            else
                leadTime = predictedTime - leaderSpline.timePassed();

            float const progress = duration > 0 ? float(predictedTime) / float(duration) : 1.0f;

            G3D::Vector3 predicted;
            G3D::Vector3 direction;
            leaderSpline._Spline().evaluate_percent(progress, predicted);
            leaderSpline._Spline().evaluate_derivative(progress, direction);
            dest.Relocate(predicted.x, predicted.y, predicted.z);

            if (direction.x != 0.0f || direction.y != 0.0f)
                heading = std::atan2(direction.y, direction.x);
        }

        // The formation offset turns with the leader's heading there; the call adds the leader's orientation.
        target->MovePositionToFirstCollision(dest, _range, _angle + heading - target->GetOrientation());

        // Pace each move to arrive when the leader reaches the aim point, at half to one and a half times the
        // leader's speed. A fixed prediction time would leave the follower behind a leader on short splines.
        velocity = leaderSpline.Velocity();
        float const distance = owner->GetExactDist(dest);
        float const maxSpeed = velocity * 1.5f;
        if (leadTime > 0)
            velocity = std::clamp(distance * IN_MILLISECONDS / leadTime, velocity * 0.5f, maxSpeed);

        // A follower that the capped speed leaves too far behind moves at up to 1.3 times the leader's run
        // speed instead. Only the speed changes: it does not leave walk mode.
        // The full prediction time decides it, so a leader about to end its spline doesn't trigger a sprint.
        float const catchUpSpeed = distance * IN_MILLISECONDS / FORMATION_PREDICTION_TIME;
        float const runSpeed = target->GetSpeed(MOVE_RUN);
        if (catchUpSpeed > maxSpeed && catchUpSpeed >= runSpeed * FORMATION_RUN_THRESHOLD &&
            runSpeed * FORMATION_RUN_SPEED_CAP > maxSpeed)
            velocity = std::min(catchUpSpeed, runSpeed * FORMATION_RUN_SPEED_CAP);

        _hasPredictedDestination = true;
    }
    else
    {
        target->MovePositionToFirstCollision(dest, _range, _angle);
        _hasPredictedDestination = false;
    }

    // A standing leader gives no speed to pace by, and spline validation rejects a near-zero velocity.
    if (velocity <= 0.01f)
        velocity = target->GetSpeed(MOVE_WALK);

    Movement::MoveSplineInit init(owner);
    init.MoveTo(dest.GetPositionX(), dest.GetPositionY(), dest.GetPositionZ());
    init.SetVelocity(velocity);
    init.Launch();

    _lastLeaderPosition.Relocate(target->GetPosition());
    _isMoving = true;
    _interrupted = false;
    owner->AddUnitState(UNIT_STATE_FOLLOW_MOVE);
}

void FormationMovementGenerator::MovementInform(Creature* owner)
{
    if (owner->AI())
        owner->AI()->MovementInform(FORMATION_MOTION_TYPE, 0);
}
