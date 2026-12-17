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

#ifndef ACORE_FORMATIONMOVEMENTGENERATOR_H
#define ACORE_FORMATIONMOVEMENTGENERATOR_H

#include "AbstractFollower.h"
#include "G3D/Vector3.h"
#include "MovementGenerator.h"
#include "Position.h"
#include "Timer.h"
#include <vector>

class Creature;

class FormationMovementGenerator : public MovementGeneratorMedium<Creature, FormationMovementGenerator>, public AbstractFollower
{
public:
    explicit FormationMovementGenerator(Unit* leader, float range, float angle, uint32 point1, uint32 point2);

    MovementGeneratorType GetMovementGeneratorType() { return FORMATION_MOTION_TYPE; }

    void DoInitialize(Creature*);
    void DoFinalize(Creature*);
    void DoReset(Creature*);
    bool DoUpdate(Creature*, uint32);

private:
    void MovementInform(Creature* owner);
    void LaunchMovement(Creature* owner, Unit* target);
    void PredictAlongWaypoints(Unit* target, float distance, G3D::Vector3& position, G3D::Vector3& direction);
    bool IsExpectedLeaderSpline(Unit* target);
    void SetCatchUpRun(Creature* owner, bool run);

    static constexpr uint32 FORMATION_MOVEMENT_INTERVAL = 1600;
    // How far ahead along the leader's path the follower aims, and the time it paces each move to take
    static constexpr int32 FORMATION_PREDICTION_TIME = 2050;
    // How many of a waypoint leader's next nodes the prediction may run over
    static constexpr uint32 FORMATION_PREDICTION_NODES = 8;
    // A follower that can't keep up at one and a half times the leader's speed runs, once it needs this share of
    // the leader's run speed, at up to the second share of it
    static constexpr float FORMATION_RUN_THRESHOLD = 0.9f;
    static constexpr float FORMATION_RUN_SPEED_CAP = 1.3f;

    float const _range;
    float _angle;
    uint32 const _point1;
    uint32 const _point2;
    uint32 _lastLeaderSplineID;
    bool _hasPredictedDestination;
    bool _isMoving;
    bool _interrupted;
    bool _isRunningToCatchUp;
    bool _wasWalking;
    // The leader's next nodes the last move looked past; a new leader spline to one of them is no surprise
    std::vector<G3D::Vector3> _expectedLeaderNodes;

    Position _lastLeaderPosition;
    TimeTracker _nextMoveTimer;
};

#endif
