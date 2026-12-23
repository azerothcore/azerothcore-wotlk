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

#include "DBCStores.h"
#include "GameObject.h"
#include "TransportMgr.h"
#include "gtest/gtest.h"
#include <tuple>
#include <vector>

namespace
{
    constexpr int32 TOLERANCE_MS = 2;

    // Rows of TaxiPathNode.dbc: path, index, map, x, y, z, flags (2 = stop), delay, arrival event, departure event
    // path 292
    std::vector<TaxiPathNodeEntry> const MenethilToTheramore =
    {
        { 292, 0, 0, -4199.18945f, -132.75502f, 0.0f, 0, 0, 0, 0 },
        { 292, 1, 0, -4199.93652f, -372.299469f, 0.0f, 0, 0, 0, 0 },
        { 292, 2, 0, -4150.88818f, -531.288635f, 0.0f, 0, 0, 0, 0 },
        { 292, 3, 0, -4088.89575f, -599.143433f, 0.0f, 0, 0, 0, 0 },
        { 292, 4, 0, -3996.33521f, -611.284058f, 0.0f, 0, 0, 0, 0 },
        { 292, 5, 0, -3905.22485f, -585.808472f, 0.0f, 2, 60, 10301, 0 },
        { 292, 6, 0, -3832.3772f, -521.335754f, 0.0f, 0, 0, 0, 0 },
        { 292, 7, 0, -3801.90796f, -383.616852f, 0.0f, 0, 0, 0, 0 },
        { 292, 8, 0, -3893.85376f, -245.585587f, 0.0f, 0, 0, 0, 0 },
        { 292, 9, 0, -4133.01074f, -33.805439f, 0.0f, 0, 0, 0, 0 },
        { 292, 10, 1, -4399.09082f, -5099.70947f, 0.0f, 0, 0, 0, 0 },
        { 292, 11, 1, -4263.52539f, -4823.31055f, 0.0f, 0, 0, 0, 0 },
        { 292, 12, 1, -4201.20264f, -4718.6582f, 0.0f, 0, 0, 0, 0 },
        { 292, 13, 1, -4100.87549f, -4692.39014f, 0.0f, 0, 0, 0, 0 },
        { 292, 14, 1, -4016.38989f, -4740.58838f, 0.0f, 2, 60, 10302, 0 },
        { 292, 15, 1, -3952.52271f, -4813.74951f, 0.0f, 0, 0, 0, 0 },
        { 292, 16, 1, -3910.82812f, -4899.62939f, 0.0f, 0, 0, 0, 0 },
        { 292, 17, 1, -3885.95264f, -5038.98779f, 0.0f, 0, 0, 0, 0 },
        { 292, 18, 1, -3867.66895f, -5226.77686f, 0.0f, 0, 0, 0, 0 },
    };

    // path 503
    std::vector<TaxiPathNodeEntry> const AuberdineToAzuremyst =
    {
        { 503, 0, 530, -3633.90552f, -10703.5938f, 0.0f, 0, 0, 0, 0 },
        { 503, 1, 530, -3800.21484f, -10932.8096f, 0.0f, 0, 0, 0, 0 },
        { 503, 2, 530, -3966.01221f, -11066.7275f, 0.0f, 0, 0, 0, 0 },
        { 503, 3, 530, -4039.62378f, -11238.7539f, 0.0f, 0, 0, 0, 0 },
        { 503, 4, 530, -4082.75879f, -11289.4785f, 0.0f, 0, 0, 0, 0 },
        { 503, 5, 530, -4166.9165f, -11303.7637f, 0.0f, 0, 0, 0, 0 },
        { 503, 6, 530, -4264.99658f, -11317.2012f, 0.0f, 2, 60, 16402, 0 },
        { 503, 7, 530, -4333.64697f, -11318.6211f, 0.0f, 0, 0, 0, 0 },
        { 503, 8, 530, -4399.40283f, -11311.3926f, 0.0f, 0, 0, 0, 0 },
        { 503, 9, 530, -4466.86816f, -11266.7412f, 0.0f, 0, 0, 0, 0 },
        { 503, 10, 530, -4531.05762f, -11166.2627f, 0.0f, 0, 0, 0, 0 },
        { 503, 11, 530, -4599.41797f, -10966.3535f, 0.0f, 0, 0, 0, 0 },
        { 503, 12, 530, -4633.6123f, -10703.2158f, 0.0f, 0, 0, 0, 0 },
        { 503, 13, 1, 6299.60303f, 1233.18835f, 0.0f, 0, 0, 0, 0 },
        { 503, 14, 1, 6367.07373f, 1134.1571f, 0.0f, 0, 0, 0, 0 },
        { 503, 15, 1, 6433.90283f, 1032.62268f, 0.0f, 0, 0, 0, 0 },
        { 503, 16, 1, 6471.31494f, 976.252258f, 0.0f, 0, 0, 0, 0 },
        { 503, 17, 1, 6550.40479f, 938.192383f, 0.0f, 2, 60, 16401, 0 },
        { 503, 18, 1, 6645.18701f, 925.263916f, 0.0f, 0, 0, 0, 0 },
        { 503, 19, 1, 6756.69385f, 985.496094f, 0.0f, 0, 0, 0, 0 },
        { 503, 20, 1, 6799.08984f, 1059.51135f, 0.0f, 0, 0, 0, 0 },
        { 503, 21, 1, 6752.83691f, 1164.3208f, 0.0f, 0, 0, 0, 0 },
    };

    // path 778
    std::vector<TaxiPathNodeEntry> const SisterMercy =
    {
        { 778, 0, 571, 9.66460514f, -4098.01953f, 11.916811f, 2, 10, 0, 16501 },
        { 778, 1, 571, -6.76486492f, -3973.53735f, 0.230113f, 2, 10, 0, 16502 },
        { 778, 2, 571, 67.8748932f, -3853.94263f, 0.230113f, 2, 10, 0, 16503 },
        { 778, 3, 571, 144.490677f, -3779.43359f, 0.230113f, 2, 10, 0, 16504 },
        { 778, 4, 571, 241.816513f, -3739.677f, 0.230113f, 2, 10, 0, 16510 },
        { 778, 5, 571, 355.038086f, -3698.8855f, 0.230113f, 2, 10, 0, 16511 },
        { 778, 6, 571, 407.889557f, -3633.18823f, 0.230113f, 0, 0, 0, 0 },
        { 778, 7, 571, 380.94986f, -3526.64258f, 0.646779001f, 0, 0, 0, 0 },
        { 778, 8, 571, 257.039276f, -3426.59424f, 0.646779001f, 0, 0, 0, 0 },
        { 778, 9, 571, 125.559357f, -3513.68921f, 0.646779001f, 0, 0, 0, 0 },
        { 778, 10, 571, 81.6195755f, -3673.60156f, 0.646779001f, 2, 60, 16522, 16523 },
        { 778, 11, 571, -3.94943595f, -3699.1145f, 0.646779001f, 0, 0, 0, 0 },
        { 778, 12, 571, -123.083878f, -3773.77515f, 0.646779001f, 0, 0, 0, 0 },
        { 778, 13, 571, -215.771927f, -3952.28784f, 0.646779001f, 0, 0, 0, 0 },
        { 778, 14, 571, -239.198792f, -4077.34106f, 0.646779001f, 0, 0, 0, 0 },
        { 778, 15, 571, -202.409622f, -4166.46289f, 0.646779001f, 0, 0, 0, 0 },
        { 778, 16, 571, -120.966583f, -4169.95312f, 0.646779001f, 0, 0, 0, 0 },
        { 778, 17, 571, -43.5189896f, -4115.84619f, 0.646779001f, 0, 0, 0, 0 },
        { 778, 18, 571, 17.178278f, -4062.19238f, 0.646779001f, 0, 0, 0, 0 },
        { 778, 19, 571, -6.5758462f, -3975.30786f, -0.813853979f, 0, 0, 0, 0 },
    };

    class TransportPathTest : public ::testing::Test
    {
    protected:
        void SetUp() override
        {
            _savedPaths = sTaxiPathNodesByPath;
        }

        void TearDown() override
        {
            sTaxiPathNodesByPath = _savedPaths;
        }

        void Generate(std::vector<TaxiPathNodeEntry> const& nodes, uint32 speed, uint32 acceleration)
        {
            uint32 const pathId = nodes.front().path;
            if (sTaxiPathNodesByPath.size() <= pathId)
                sTaxiPathNodesByPath.resize(pathId + 1);

            TaxiPathNodeList& path = sTaxiPathNodesByPath[pathId];
            path.clear();
            for (TaxiPathNodeEntry const& node : nodes)
            {
                path.push_back(&node);
                if (!sMapStore.LookupEntry(node.mapid))
                {
                    MapEntry* map = new MapEntry{};
                    map->MapID = node.mapid;
                    map->map_type = MAP_COMMON;
                    map->entrance_map = -1;
                    sMapStore.SetEntry(node.mapid, map);
                }
            }

            GameObjectTemplate goInfo{};
            goInfo.type = GAMEOBJECT_TYPE_MO_TRANSPORT;
            goInfo.moTransport.taxiPathId = pathId;
            goInfo.moTransport.moveSpeed = speed;
            goInfo.moTransport.accelRate = acceleration;
            sTransportMgr->GeneratePath(&goInfo, &_transport);
        }

        KeyFrame const& Frame(uint32 nodeIndex) const
        {
            for (KeyFrame const& frame : _transport.keyFrames)
                if (frame.Node->index == nodeIndex)
                    return frame;

            ADD_FAILURE() << "no key frame for node " << nodeIndex;
            return _transport.keyFrames.front();
        }

        void ExpectStop(uint32 nodeIndex, int32 arrive, int32 depart) const
        {
            EXPECT_NEAR(int32(Frame(nodeIndex).ArriveTime), arrive, TOLERANCE_MS) << "node " << nodeIndex;
            EXPECT_NEAR(int32(Frame(nodeIndex).DepartureTime), depart, TOLERANCE_MS) << "node " << nodeIndex;
        }

        TransportTemplate _transport;

    private:
        TaxiPathNodesByPath _savedPaths;
    };
}

// The client times the path itself and only takes the period from the server.
// 3.3.5a servers sent the same period for this ship, The Lady Mehley: 230162 ms.
TEST_F(TransportPathTest, PathTimesMatchTheClient)
{
    Generate(MenethilToTheramore, 30, 1);

    EXPECT_NEAR(int32(_transport.pathTime), 230162, TOLERANCE_MS);
    ExpectStop(5, 30023, 90023);
    ExpectStop(14, 144275, 204275);
}

// Both legs are timed on their own, so a stop close to the map change doesn't slow the next leg down.
TEST_F(TransportPathTest, MapChangeHappensWhenTheClientLeavesTheLeg)
{
    Generate(AuberdineToAzuremyst, 30, 1);

    EXPECT_NEAR(int32(Frame(11).ArriveTime), 130111, TOLERANCE_MS);
    EXPECT_NEAR(int32(Frame(14).ArriveTime), 130111, TOLERANCE_MS);
    ExpectStop(17, 153690, 213690);
    EXPECT_NEAR(int32(_transport.pathTime), 238707, TOLERANCE_MS);
}

// The path starts at a stop: the ship doesn't brake for it at the end of the path.
TEST_F(TransportPathTest, TransportDoesNotBrakeForTheEndOfThePath)
{
    Generate(SisterMercy, 20, 1);

    ExpectStop(1, 0, 10000);
    ExpectStop(2, 33832, 43832);
    ExpectStop(10, 191682, 251682);
    EXPECT_NEAR(int32(_transport.pathTime), 307953, TOLERANCE_MS);
}

// The first and last node of a leg shape the curve next to them, but the transport never reaches them.
TEST_F(TransportPathTest, OuterNodesOfALegAreControlPoints)
{
    Generate(AuberdineToAzuremyst, 30, 1);

    for (auto const& [frameNode, firstNode, lastNode] : { std::tuple(1u, 0u, 12u), std::tuple(14u, 13u, 21u) })
    {
        TransportSpline const* spline = Frame(frameNode).Spline;
        TaxiPathNodeEntry const& first = AuberdineToAzuremyst[firstNode];
        TaxiPathNodeEntry const& last = AuberdineToAzuremyst[lastNode];
        EXPECT_EQ(spline->getPoint(0), G3D::Vector3(first.x, first.y, first.z));
        EXPECT_EQ(spline->getPoint(spline->getPointCount() - 1), G3D::Vector3(last.x, last.y, last.z));
    }
}
