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
#include "DBCfmt.h"
#include "GameObject.h"
#include "TransportMgr.h"
#include "gtest/gtest.h"
#include <cstdlib>
#include <string>
#include <tuple>

namespace
{
    constexpr int32 TOLERANCE_MS = 2;

    constexpr uint32 PATH_MENETHIL_THERAMORE  = 292;
    constexpr uint32 PATH_AUBERDINE_AZUREMYST = 503;
    constexpr uint32 PATH_SISTER_MERCY        = 778;

    // Needs TaxiPathNode.dbc from the client data (AC_DATA_DIR, set in CI)
    class TransportPathTest : public ::testing::Test
    {
    protected:
        void SetUp() override
        {
            _savedPaths = sTaxiPathNodesByPath;

            char const* dataDir = std::getenv("AC_DATA_DIR");
            if (!dataDir)
                GTEST_SKIP() << "AC_DATA_DIR is not set";

            std::string const file = std::string(dataDir) + "/dbc/TaxiPathNode.dbc";
            if (!_nodes.Load(file.c_str()))
                GTEST_SKIP() << "no client data: " << file;

            sTaxiPathNodesByPath.clear();
            for (TaxiPathNodeEntry const* node : _nodes)
            {
                if (sTaxiPathNodesByPath.size() <= node->path)
                    sTaxiPathNodesByPath.resize(node->path + 1);

                TaxiPathNodeList& path = sTaxiPathNodesByPath[node->path];
                if (path.size() <= node->index)
                    path.resize(node->index + 1);

                path[node->index] = node;
            }
        }

        void TearDown() override
        {
            sTaxiPathNodesByPath = _savedPaths;
        }

        void Generate(uint32 pathId, uint32 speed, uint32 acceleration)
        {
            ASSERT_LT(pathId, sTaxiPathNodesByPath.size());
            for (TaxiPathNodeEntry const* node : sTaxiPathNodesByPath[pathId])
            {
                if (!sMapStore.LookupEntry(node->mapid))
                {
                    MapEntry* map = new MapEntry{};
                    map->MapID = node->mapid;
                    map->map_type = MAP_COMMON;
                    map->entrance_map = -1;
                    sMapStore.SetEntry(node->mapid, map);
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
        DBCStorage<TaxiPathNodeEntry> _nodes{ TaxiPathNodeEntryfmt };
        TaxiPathNodesByPath _savedPaths;
    };
}

// The client times the path itself and only takes the period from the server.
// 3.3.5a servers sent the same period for this ship, The Lady Mehley: 230162 ms.
TEST_F(TransportPathTest, PathTimesMatchTheClient)
{
    Generate(PATH_MENETHIL_THERAMORE, 30, 1);

    EXPECT_NEAR(int32(_transport.pathTime), 230162, TOLERANCE_MS);
    ExpectStop(5, 30023, 90023);
    ExpectStop(14, 144275, 204275);
}

// Both legs are timed on their own, so a stop close to the map change doesn't slow the next leg down.
TEST_F(TransportPathTest, MapChangeHappensWhenTheClientLeavesTheLeg)
{
    Generate(PATH_AUBERDINE_AZUREMYST, 30, 1);

    EXPECT_NEAR(int32(Frame(11).ArriveTime), 130111, TOLERANCE_MS);
    EXPECT_NEAR(int32(Frame(14).ArriveTime), 130111, TOLERANCE_MS);
    ExpectStop(17, 153690, 213690);
    EXPECT_NEAR(int32(_transport.pathTime), 238707, TOLERANCE_MS);
}

// The path starts at a stop: the ship doesn't brake for it at the end of the path.
TEST_F(TransportPathTest, TransportDoesNotBrakeForTheEndOfThePath)
{
    Generate(PATH_SISTER_MERCY, 20, 1);

    ExpectStop(1, 0, 10000);
    ExpectStop(2, 33832, 43832);
    ExpectStop(10, 191682, 251682);
    EXPECT_NEAR(int32(_transport.pathTime), 307953, TOLERANCE_MS);
}

// The first and last node of a leg shape the curve next to them, but the transport never reaches them.
TEST_F(TransportPathTest, OuterNodesOfALegAreControlPoints)
{
    Generate(PATH_AUBERDINE_AZUREMYST, 30, 1);

    TaxiPathNodeList const& path = sTaxiPathNodesByPath[PATH_AUBERDINE_AZUREMYST];
    for (auto const& [frameNode, firstNode, lastNode] : { std::tuple(1u, 0u, 12u), std::tuple(14u, 13u, 21u) })
    {
        TransportSpline const* spline = Frame(frameNode).Spline;
        TaxiPathNodeEntry const& first = *path[firstNode];
        TaxiPathNodeEntry const& last = *path[lastNode];
        EXPECT_EQ(spline->getPoint(0), G3D::Vector3(first.x, first.y, first.z));
        EXPECT_EQ(spline->getPoint(spline->getPointCount() - 1), G3D::Vector3(last.x, last.y, last.z));
    }
}
