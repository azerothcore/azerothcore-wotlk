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

#include "IntegrationTestFixture.h"
#include "MotionMaster.h"
#include "MoveSpline.h"
#include "MoveSplineFlag.h"
#include "MoveSplineInit.h"
#include "MovementPacketBuilder.h"
#include "Opcodes.h"
#include "TestCreature.h"
#include "WorldPacket.h"
#include "gtest/gtest.h"
#include <cmath>
#include <vector>

using Movement::MoveSplineFlag;

namespace
{
    // Keeps the SMSG_MONSTER_MOVE packets a spline launch sends to the creature's viewers.
    class MonsterMoveCaptureCreature : public TestCreature
    {
    public:
        using TestCreature::SendMessageToSet;

        void SendMessageToSet(WorldPacket const* data, bool /*self*/) const override { _sent.push_back(*data); }

        std::vector<WorldPacket> const& Sent() const { return _sent; }

    private:
        mutable std::vector<WorldPacket> _sent;
    };

    // The Black Morass emitter stalkers: summoned 8 yards east of Medivh, then sent round him on a ground circle
    // (MotionMaster::MoveCirclePath, radius 8, 10 steps, smooth). The path is the unit's position, the leg into the
    // cycle, followed by the circle.
    G3D::Vector3 const Center(-2025.3f, 7119.58f, 22.75f);
    G3D::Vector3 const Start(-2017.3f, 7119.58f, 22.75f);
    uint32 const StepCount = 10;
    float const Radius = 8.0f;

    std::vector<G3D::Vector3> CirclePoints()
    {
        std::vector<G3D::Vector3> points;
        for (uint32 i = 0; i < StepCount; ++i)
        {
            float angle = 2 * float(M_PI) / StepCount * i;
            points.emplace_back(Center.x + Radius * std::cos(angle), Center.y + Radius * std::sin(angle), 22.66f);
        }
        return points;
    }

    G3D::Vector3 ReadVector3(ByteBuffer& data)
    {
        G3D::Vector3 v;
        data >> v.x >> v.y >> v.z;
        return v;
    }

    void ExpectSamePoint(G3D::Vector3 const& actual, G3D::Vector3 const& expected, std::size_t index)
    {
        EXPECT_FLOAT_EQ(actual.x, expected.x) << "point " << index;
        EXPECT_FLOAT_EQ(actual.y, expected.y) << "point " << index;
        EXPECT_FLOAT_EQ(actual.z, expected.z) << "point " << index;
    }

    // For points MotionMaster::MoveCirclePath computes with cosf/sinf on an accumulated angle.
    void ExpectNearPoint(G3D::Vector3 const& actual, G3D::Vector3 const& expected, std::size_t index)
    {
        EXPECT_NEAR(actual.x, expected.x, 0.001f) << "point " << index;
        EXPECT_NEAR(actual.y, expected.y, 0.001f) << "point " << index;
        EXPECT_NEAR(actual.z, expected.z, 0.001f) << "point " << index;
    }

    // The client drops the first node when it lies within 1/36 yard of the unit (CGUnit_C::OnMonsterMove).
    float const ClientNodeToleranceSq = 0.00077160494f;

    // SMSG_MONSTER_MOVE as the client reads it, for a Catmull-Rom spline with no facing or parabolic part.
    struct MonsterMove
    {
        G3D::Vector3 start;
        uint32 flags = 0;
        uint8 animation = 0;
        uint32 duration = 0;
        std::vector<G3D::Vector3> nodes;
        bool readToEnd = false;
    };

    MonsterMove ReadMonsterMove(WorldPacket packet)
    {
        MonsterMove move;
        uint64 guid = 0;
        packet.readPackGUID(guid);
        packet.read_skip<uint8>();
        move.start = ReadVector3(packet);
        packet.read_skip<uint32>();                   // spline id
        EXPECT_EQ(packet.read<uint8>(), 0);           // MonsterMoveNormal
        packet >> move.flags;
        if (move.flags & MoveSplineFlag::Animation)
        {
            packet >> move.animation;
            packet.read_skip<int32>();                // effect start time
        }
        packet >> move.duration;
        uint32 count = packet.read<uint32>();
        for (uint32 i = 0; i < count; ++i)
            move.nodes.push_back(ReadVector3(packet));
        move.readToEnd = packet.rpos() == packet.size();
        return move;
    }

    // The loop the client keeps after the first lap. It builds its control points as [behind, position, nodes,
    // nodes[0], nodes[1]], dropping a first node that lies on the unit and closing the loop itself, and on
    // Enter_Cycle drops the leg into the cycle once the first lap is done: point 1 becomes point count-3 and the
    // spline continues from there.
    std::vector<G3D::Vector3> ClientLoopAfterFirstLap(MonsterMove const& move)
    {
        std::vector<G3D::Vector3> nodes = move.nodes;
        if ((nodes.front() - move.start).squaredLength() < ClientNodeToleranceSq)
            nodes.erase(nodes.begin());

        std::vector<G3D::Vector3> points;
        points.push_back(nodes.back());
        points.insert(points.end(), nodes.begin(), nodes.end());
        points.push_back(nodes[0]);
        points.push_back(nodes[1]);
        return points;
    }

    class MonsterMoveCyclicPathTest : public IntegrationTestFixture
    {
    protected:
        void SetUp() override
        {
            IntegrationTestFixture::SetUp();

            _creature = new MonsterMoveCaptureCreature();
            _creature->ForceInitValues(1, 18582);
            _creature->SetTestMap(GetTestMap());
            _creature->SetInWorld(true);
            _creature->SetAlive(true);
            _creature->SetPhase(1);
            _creature->Relocate(Start.x, Start.y, Start.z, 0.0f);
        }

        void TearDown() override
        {
            _creature->SetInWorld(false);
            delete _creature;
            IntegrationTestFixture::TearDown();
        }

        // Launches the circle as a path MotionMaster::MoveCirclePath would build (the unit's position, then the
        // circle) and returns the SMSG_MONSTER_MOVE it sent.
        MonsterMove LaunchCircle(bool flying)
        {
            Movement::MoveSplineInit init(_creature);
            init.Path().push_back(Start);
            for (G3D::Vector3 const& point : CirclePoints())
                init.Path().push_back(point);

            if (flying)
                init.SetFly();
            else
            {
                init.SetWalk(false);
                init.SetSmooth();
            }
            init.SetCyclic();
            init.Launch();
            return SentMonsterMove();
        }

        MonsterMove SentMonsterMove()
        {
            EXPECT_EQ(_creature->Sent().size(), 1u);
            if (_creature->Sent().empty())
                return MonsterMove();

            EXPECT_EQ(_creature->Sent().front().GetOpcode(), SMSG_MONSTER_MOVE);
            return ReadMonsterMove(_creature->Sent().front());
        }

        // The points a create block carries for the creature's spline (what a player arriving later is sent).
        std::vector<G3D::Vector3> CreateBlockPoints(uint32& flags)
        {
            ByteBuffer data;
            Movement::PacketBuilder::WriteCreate(*_creature->movespline, data);
            data >> flags;
            data.read_skip<int32>();                  // time passed
            data.read_skip<uint32>();                 // duration
            data.read_skip<uint32>();                 // spline id
            data.read_skip<float>();                  // duration mod
            data.read_skip<float>();                  // duration mod next
            data.read_skip<float>();                  // vertical acceleration
            data.read_skip<uint32>();                 // effect start time
            std::vector<G3D::Vector3> points(data.read<uint32>());
            for (G3D::Vector3& point : points)
                point = ReadVector3(data);
            return points;
        }

        MonsterMoveCaptureCreature* _creature = nullptr;
    };
}

// A ground cycle used to carry a (0, 0, 0) node after the circle. The client makes every node a control point, so it
// drew the unit leaving the circle for the map origin on each lap. The nodes are the circle alone: the client closes
// the loop itself, and Enter_Cycle tells it to drop the leg into the cycle after the first lap.
TEST_F(MonsterMoveCyclicPathTest, GroundCycleSendsTheCircleWithEnterCycle)
{
    MonsterMove move = LaunchCircle(false);

    EXPECT_TRUE(move.readToEnd);
    EXPECT_TRUE(move.flags & MoveSplineFlag::Cyclic);
    EXPECT_TRUE(move.flags & MoveSplineFlag::Enter_Cycle);
    EXPECT_TRUE(move.flags & MoveSplineFlag::Catmullrom);
    EXPECT_FALSE(move.flags & MoveSplineFlag::Flying);
    ExpectSamePoint(move.start, Start, 0);

    std::vector<G3D::Vector3> const circle = CirclePoints();
    ASSERT_EQ(move.nodes.size(), circle.size());
    for (std::size_t i = 0; i < circle.size(); ++i)
        ExpectSamePoint(move.nodes[i], circle[i], i);
}

// Once the first lap is done the server drops the leg into the cycle too, so the loop it runs from then on (sent to
// players who see the unit later) is the one the client switched to.
TEST_F(MonsterMoveCyclicPathTest, GroundCycleServerLoopMatchesClientLoopAfterFirstLap)
{
    MonsterMove move = LaunchCircle(false);
    ASSERT_EQ(move.nodes.size(), StepCount);

    _creature->movespline->updateState(int32(move.duration) + 1);

    uint32 flags = 0;
    std::vector<G3D::Vector3> serverLoop = CreateBlockPoints(flags);
    EXPECT_TRUE(flags & MoveSplineFlag::Cyclic);
    EXPECT_FALSE(flags & MoveSplineFlag::Enter_Cycle);

    std::vector<G3D::Vector3> clientLoop = ClientLoopAfterFirstLap(move);
    ASSERT_EQ(serverLoop.size(), clientLoop.size());
    for (std::size_t i = 0; i < clientLoop.size(); ++i)
        ExpectSamePoint(serverLoop[i], clientLoop[i], i);
}

// A flying cycle goes through the same path: the circle as nodes, Enter_Cycle set.
TEST_F(MonsterMoveCyclicPathTest, FlyingCycleSendsTheCircleWithEnterCycle)
{
    MonsterMove move = LaunchCircle(true);

    EXPECT_TRUE(move.readToEnd);
    EXPECT_TRUE(move.flags & MoveSplineFlag::Cyclic);
    EXPECT_TRUE(move.flags & MoveSplineFlag::Enter_Cycle);
    EXPECT_TRUE(move.flags & MoveSplineFlag::Flying);

    std::vector<G3D::Vector3> const circle = CirclePoints();
    ASSERT_EQ(move.nodes.size(), circle.size());
    for (std::size_t i = 0; i < circle.size(); ++i)
        ExpectSamePoint(move.nodes[i], circle[i], i);
}

// MotionMaster::MoveCirclePath on a unit standing on its circle (Kil'jaeden's shield orbs). A first node on the unit
// would be dropped by the client, which would then loop one point less than the server, so the circle starts 0.1 yard
// past the unit's bearing. Every lap keeps the first lap's duration, so the leg into the cycle has to stay that short.
TEST_F(MonsterMoveCyclicPathTest, CirclePathStartsJustPastTheUnit)
{
    _creature->GetMotionMaster()->MoveCirclePath(Center.x, Center.y, Start.z, Radius, false, StepCount,
        FORCED_MOVEMENT_FLY);
    MonsterMove move = SentMonsterMove();

    EXPECT_TRUE(move.readToEnd);
    EXPECT_TRUE(move.flags & MoveSplineFlag::Cyclic);
    EXPECT_TRUE(move.flags & MoveSplineFlag::Enter_Cycle);
    EXPECT_TRUE(move.flags & MoveSplineFlag::Flying);
    EXPECT_TRUE(move.flags & MoveSplineFlag::Animation);
    EXPECT_EQ(move.animation, uint8(AnimTier::Fly));
    ExpectSamePoint(move.start, Start, 0);

    ASSERT_EQ(move.nodes.size(), StepCount);
    float const lead = 0.1f / Radius;
    for (uint32 i = 0; i < StepCount; ++i)
    {
        float angle = lead + 2 * float(M_PI) / StepCount * i;
        G3D::Vector3 const expected(Center.x + Radius * std::cos(angle), Center.y + Radius * std::sin(angle), Start.z);
        ExpectNearPoint(move.nodes[i], expected, i);
    }
    EXPECT_GE((move.nodes.front() - move.start).squaredLength(), ClientNodeToleranceSq);
    EXPECT_LT((move.nodes.front() - move.start).length(), 0.11f);
}

TEST_F(MonsterMoveCyclicPathTest, CirclePathServerLoopMatchesClientLoopAfterFirstLap)
{
    _creature->GetMotionMaster()->MoveCirclePath(Center.x, Center.y, Start.z, Radius, false, StepCount,
        FORCED_MOVEMENT_FLY);
    MonsterMove move = SentMonsterMove();
    ASSERT_EQ(move.nodes.size(), StepCount);

    _creature->movespline->updateState(int32(move.duration) + 1);

    uint32 flags = 0;
    std::vector<G3D::Vector3> serverLoop = CreateBlockPoints(flags);
    EXPECT_FALSE(flags & MoveSplineFlag::Enter_Cycle);

    std::vector<G3D::Vector3> clientLoop = ClientLoopAfterFirstLap(move);
    ASSERT_EQ(serverLoop.size(), clientLoop.size());
    for (std::size_t i = 0; i < clientLoop.size(); ++i)
        ExpectSamePoint(serverLoop[i], clientLoop[i], i);
}
