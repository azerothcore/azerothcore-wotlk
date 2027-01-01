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

#include "Define.h"
#include "DynamicTree.h"
#include "GameObjectModel.h"
#include "ModelIgnoreFlags.h"
#include "RegularGrid.h"
#include "VMapDefinitions.h"
#include "WorldModel.h"
#include "gtest/gtest.h"
#include <G3D/AABox.h>
#include <G3D/Ray.h>
#include <G3D/Vector3.h>
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <memory>
#include <string>
#include <system_error>
#include <utility>
#include <vector>

namespace
{
    constexpr uint32 TEST_GO_DISPLAY_WALL = 900201;

    class StaticWallOwner final : public GameObjectModelOwnerBase
    {
    public:
        StaticWallOwner(uint32 displayId, G3D::Vector3 const& pos)
            : _displayId(displayId), _pos(pos) { }

        bool IsSpawned() const override { return true; }
        uint32 GetDisplayId() const override { return _displayId; }
        uint32 GetPhaseMask() const override { return 1; }
        G3D::Vector3 GetPosition() const override { return _pos; }
        float GetOrientation() const override { return 0.0f; }
        float GetScale() const override { return 1.0f; }
        void DebugVisualizeCorner(G3D::Vector3 const& /*corner*/) const override { }

    private:
        uint32 _displayId;
        G3D::Vector3 _pos;
    };

    void WriteCrossWallVmo(std::filesystem::path const& path)
    {
        G3D::AABox const bound(G3D::Vector3(-1.0f, -1.0f, -5.0f), G3D::Vector3(1.0f, 1.0f, 5.0f));
        VMAP::GroupModel group(0x08, 900, bound);

        std::vector<G3D::Vector3> verts;
        // YZ plane at x = 0
        verts.emplace_back(0.0f, -1.0f, -5.0f);
        verts.emplace_back(0.0f, 1.0f, -5.0f);
        verts.emplace_back(0.0f, 1.0f, 5.0f);
        verts.emplace_back(0.0f, -1.0f, 5.0f);
        // XZ plane at y = 0
        verts.emplace_back(-1.0f, 0.0f, -5.0f);
        verts.emplace_back(1.0f, 0.0f, -5.0f);
        verts.emplace_back(1.0f, 0.0f, 5.0f);
        verts.emplace_back(-1.0f, 0.0f, 5.0f);

        std::vector<VMAP::MeshTriangle> tris;
        tris.emplace_back(0, 1, 2);
        tris.emplace_back(0, 2, 3);
        tris.emplace_back(4, 5, 6);
        tris.emplace_back(4, 6, 7);
        group.setMeshData(verts, tris);

        std::vector<VMAP::GroupModel> groups;
        groups.push_back(group);

        VMAP::WorldModel model;
        model.setRootWmoID(950);
        model.setGroupModels(groups);
        ASSERT_TRUE(model.writeFile(path.string()));
    }

    struct DummyGridItem
    {
        G3D::AABox GetBounds() const { return G3D::AABox::zero(); }
    };

    struct RecordingGridNode
    {
        int cellX;
        int cellY;

        RecordingGridNode(int x, int y) : cellX(x), cellY(y) { }

        void insert(DummyGridItem const&) { }
        void remove(DummyGridItem const&) { }
        void balance() { }

        template<typename RayCallback>
        void intersectRay(G3D::Ray const& /*ray*/, RayCallback& callback, float& maxDist, bool /*stopAtFirstHit*/)
        {
            callback(cellX, cellY, maxDist);
        }
    };

    struct RecordingGridNodeCreator
    {
        static RecordingGridNode* makeNode(int x, int y) { return new RecordingGridNode(x, y); }
    };

    using RecordingGrid = RegularGrid2D<DummyGridItem, RecordingGridNode, RecordingGridNodeCreator>;

    void PopulateAllCells(RecordingGrid& grid)
    {
        for (int x = 0; x < RecordingGrid::CELL_NUMBER; ++x)
            for (int y = 0; y < RecordingGrid::CELL_NUMBER; ++y)
                grid.getGrid(x, y);
    }

    std::vector<std::pair<int, int>> TraceVisitedCells(
        RecordingGrid& grid,
        G3D::Vector3 const& start,
        G3D::Vector3 const& end)
    {
        std::vector<std::pair<int, int>> visited;
        float maxDist = (end - start).magnitude();
        G3D::Ray const ray(start, (end - start) / maxDist);
        auto cb = [&visited](int x, int y, float& /*dist*/)
        {
            visited.emplace_back(x, y);
        };
        grid.intersectRay(ray, cb, maxDist, end, false);
        return visited;
    }

    bool ContainsCell(std::vector<std::pair<int, int>> const& cells, int x, int y)
    {
        return std::find(cells.begin(), cells.end(), std::make_pair(x, y)) != cells.end();
    }
}

class RegularGridRayTest : public ::testing::Test
{
protected:
    static std::filesystem::path TempRoot;

    static void SetUpTestSuite()
    {
        TempRoot = std::filesystem::temp_directory_path() / "ac_test_regular_grid_ray";
        std::filesystem::create_directories(TempRoot / "vmaps");

        std::string const modelName = "test_collision_wall";
        WriteCrossWallVmo(TempRoot / "vmaps" / (modelName + ".vmo"));

        std::ofstream listFile(TempRoot / "vmaps" / VMAP::GAMEOBJECT_MODELS, std::ios::binary | std::ios::trunc);
        ASSERT_TRUE(listFile.is_open());
        listFile.write(VMAP::VMAP_MAGIC, 8);

        uint8 const isWmo = 1;
        uint32 const nameLen = static_cast<uint32>(modelName.size());
        G3D::Vector3 const low(-1.0f, -1.0f, -5.0f);
        G3D::Vector3 const high(1.0f, 1.0f, 5.0f);
        listFile.write(reinterpret_cast<char const*>(&TEST_GO_DISPLAY_WALL), sizeof(TEST_GO_DISPLAY_WALL));
        listFile.write(reinterpret_cast<char const*>(&isWmo), sizeof(isWmo));
        listFile.write(reinterpret_cast<char const*>(&nameLen), sizeof(nameLen));
        listFile.write(modelName.data(), nameLen);
        listFile.write(reinterpret_cast<char const*>(&low), sizeof(low));
        listFile.write(reinterpret_cast<char const*>(&high), sizeof(high));
        listFile.close();

        LoadGameObjectModelList(TempRoot.string() + "/");
    }

    static void TearDownTestSuite()
    {
        std::error_code ec;
        std::filesystem::remove_all(TempRoot, ec);
    }

    std::unique_ptr<GameObjectModel> CreateWall(G3D::Vector3 const& pos) const
    {
        return std::unique_ptr<GameObjectModel>(GameObjectModel::Create(
            std::make_unique<StaticWallOwner>(TEST_GO_DISPLAY_WALL, pos),
            TempRoot.string() + "/"));
    }
};

std::filesystem::path RegularGridRayTest::TempRoot;

TEST_F(RegularGridRayTest, CrossBorderHitsInAllFourDiagonalDirections)
{
    std::unique_ptr<GameObjectModel> wallNE = CreateWall(G3D::Vector3(2.0f, 30.0f, 0.0f));
    std::unique_ptr<GameObjectModel> wallSE = CreateWall(G3D::Vector3(5.0f, 6.25f, 0.0f));
    std::unique_ptr<GameObjectModel> wallNW = CreateWall(G3D::Vector3(26.25f, 5.0f, 0.0f));
    std::unique_ptr<GameObjectModel> wallSW = CreateWall(G3D::Vector3(46.66667f, -5.0f, 0.0f));
    ASSERT_NE(wallNE, nullptr);
    ASSERT_NE(wallSE, nullptr);
    ASSERT_NE(wallNW, nullptr);
    ASSERT_NE(wallSW, nullptr);

    DynamicMapTree tree;
    tree.insert(*wallNE);
    tree.insert(*wallSE);
    tree.insert(*wallNW);
    tree.insert(*wallSW);
    tree.balance();

    // NE (+X, +Y) crossing x = 0 from (31, 32) into (32, 32)
    EXPECT_FALSE(tree.isInLineOfSight(-1.0f, 10.0f, 0.0f, 3.5f, 40.0f, 0.0f, 1, VMAP::ModelIgnoreFlags::Nothing));

    // SE (+X, -Y) crossing x = 0 from (31, 32) into (32, 32)
    EXPECT_FALSE(tree.isInLineOfSight(-10.0f, 10.0f, 0.0f, 10.0f, 5.0f, 0.0f, 1, VMAP::ModelIgnoreFlags::Nothing));
    G3D::Vector3 hitPos;
    ASSERT_TRUE(tree.GetObjectHitPos(
        1, G3D::Vector3(-10.0f, 10.0f, 0.0f), G3D::Vector3(10.0f, 5.0f, 0.0f), hitPos, 0.0f));
    EXPECT_NEAR(hitPos.x, 5.0f, 0.1f);
    EXPECT_NEAR(hitPos.y, 6.25f, 0.1f);

    // NW (-X, +Y) crossing y = 0 from (32, 31) into (32, 32)
    EXPECT_FALSE(tree.isInLineOfSight(30.0f, -10.0f, 0.0f, 25.0f, 10.0f, 0.0f, 1, VMAP::ModelIgnoreFlags::Nothing));

    // SW (-X, -Y) crossing y = 0 from (32, 32) into (32, 31)
    EXPECT_FALSE(tree.isInLineOfSight(50.0f, 5.0f, 0.0f, 45.0f, -10.0f, 0.0f, 1, VMAP::ModelIgnoreFlags::Nothing));
}

TEST_F(RegularGridRayTest, CrossBorderHitsInAllFourCardinalDirections)
{
    std::unique_ptr<GameObjectModel> wallE = CreateWall(G3D::Vector3(5.0f, 10.0f, 0.0f));
    std::unique_ptr<GameObjectModel> wallW = CreateWall(G3D::Vector3(-5.0f, 30.0f, 0.0f));
    std::unique_ptr<GameObjectModel> wallN = CreateWall(G3D::Vector3(25.0f, 5.0f, 0.0f));
    std::unique_ptr<GameObjectModel> wallS = CreateWall(G3D::Vector3(45.0f, -5.0f, 0.0f));
    ASSERT_NE(wallE, nullptr);
    ASSERT_NE(wallW, nullptr);
    ASSERT_NE(wallN, nullptr);
    ASSERT_NE(wallS, nullptr);

    DynamicMapTree tree;
    tree.insert(*wallE);
    tree.insert(*wallW);
    tree.insert(*wallN);
    tree.insert(*wallS);
    tree.balance();

    // East (+X) with -0.0f on Y
    {
        G3D::Ray const ray(G3D::Vector3(-10.0f, 10.0f, 0.0f), G3D::Vector3(1.0f, -0.0f, 0.0f));
        float maxDist = 20.0f;
        ASSERT_TRUE(tree.GetIntersectionTime(1, ray, G3D::Vector3(10.0f, 10.0f, 0.0f), maxDist));
        EXPECT_NEAR(maxDist, 15.0f, 0.1f);
    }

    // West (-X) with -0.0f on Y
    {
        G3D::Ray const ray(G3D::Vector3(10.0f, 30.0f, 0.0f), G3D::Vector3(-1.0f, -0.0f, 0.0f));
        float maxDist = 20.0f;
        ASSERT_TRUE(tree.GetIntersectionTime(1, ray, G3D::Vector3(-10.0f, 30.0f, 0.0f), maxDist));
        EXPECT_NEAR(maxDist, 15.0f, 0.1f);
    }

    // North (+Y) with -0.0f on X
    {
        G3D::Ray const ray(G3D::Vector3(25.0f, -10.0f, 0.0f), G3D::Vector3(-0.0f, 1.0f, 0.0f));
        float maxDist = 20.0f;
        ASSERT_TRUE(tree.GetIntersectionTime(1, ray, G3D::Vector3(25.0f, 10.0f, 0.0f), maxDist));
        EXPECT_NEAR(maxDist, 15.0f, 0.1f);
    }

    // South (-Y) with -0.0f on X
    {
        G3D::Ray const ray(G3D::Vector3(45.0f, 10.0f, 0.0f), G3D::Vector3(-0.0f, -1.0f, 0.0f));
        float maxDist = 20.0f;
        ASSERT_TRUE(tree.GetIntersectionTime(1, ray, G3D::Vector3(45.0f, -10.0f, 0.0f), maxDist));
        EXPECT_NEAR(maxDist, 15.0f, 0.1f);
    }
}

TEST_F(RegularGridRayTest, RayStartingExactlyOnGridBorderHitsDestinationCell)
{
    std::unique_ptr<GameObjectModel> wallW = CreateWall(G3D::Vector3(-5.0f, 10.0f, 0.0f));
    std::unique_ptr<GameObjectModel> wallSW = CreateWall(G3D::Vector3(-5.0f, -2.5f, 0.0f));
    ASSERT_NE(wallW, nullptr);
    ASSERT_NE(wallSW, nullptr);

    DynamicMapTree tree;
    tree.insert(*wallW);
    tree.insert(*wallSW);
    tree.balance();

    // West: starts on x = 0 in cell (32, 32) and crosses immediately into (31, 32).
    {
        G3D::Ray const ray(G3D::Vector3(0.0f, 10.0f, 0.0f), G3D::Vector3(-1.0f, -0.0f, 0.0f));
        float maxDist = 10.0f;
        ASSERT_TRUE(tree.GetIntersectionTime(1, ray, G3D::Vector3(-10.0f, 10.0f, 0.0f), maxDist));
        EXPECT_NEAR(maxDist, 5.0f, 0.1f);
    }

    // South-west: starts on (0, 0) in cell (32, 32) and crosses into (31, 31).
    EXPECT_FALSE(tree.isInLineOfSight(0.0f, 0.0f, 0.0f, -10.0f, -5.0f, 0.0f, 1, VMAP::ModelIgnoreFlags::Nothing));
}

TEST(RegularGridTraversalTest, RayEndingJustBehindBorderVisitsLastCell)
{
    RecordingGrid grid;
    PopulateAllCells(grid);

    // Ends 0.001 yards past x = 0 in cell (32, 32).
    std::vector<std::pair<int, int>> const visitedCross = TraceVisitedCells(
        grid, G3D::Vector3(-10.0f, 10.0f, 0.0f), G3D::Vector3(0.001f, 5.0f, 0.0f));
    EXPECT_TRUE(ContainsCell(visitedCross, 32, 32));
    EXPECT_EQ(visitedCross.size(), 2u);

    // Starts and ends just below x = 0 in cell 31 while crossing y = 533.33 into cell (31, 33).
    std::vector<std::pair<int, int>> const visitedNearZero = TraceVisitedCells(
        grid, G3D::Vector3(-0.0004f, 0.0f, 0.0f), G3D::Vector3(-0.00045f, 600.0f, 0.0f));
    EXPECT_TRUE(ContainsCell(visitedNearZero, 31, 33));
    EXPECT_EQ(visitedNearZero.size(), 2u);

    // Tiny X step overflows invDirection().x to +inf across x = 0 into cell (32, 32).
    std::vector<std::pair<int, int>> const visitedTinyDir = TraceVisitedCells(
        grid, G3D::Vector3(-2e-38f, 0.0f, 0.0f), G3D::Vector3(0.0f, 10.0f, 0.0f));
    EXPECT_TRUE(ContainsCell(visitedTinyDir, 31, 32));
    EXPECT_TRUE(ContainsCell(visitedTinyDir, 32, 32));
    EXPECT_EQ(visitedTinyDir.size(), 2u);
}

TEST(RegularGridTraversalTest, LongDiagonalRayEndingNearBorderVisitsLastCell)
{
    RecordingGrid grid;
    PopulateAllCells(grid);

    // Ends 0.01 yards past x = 17 * 533.33333 in cell (49, 58) after crossing 47 cell borders.
    std::vector<std::pair<int, int>> const visited = TraceVisitedCells(
        grid, G3D::Vector3(-13845.847f, 12198.755f, 0.0f), G3D::Vector3(9066.676f, 14128.808f, 0.0f));
    ASSERT_EQ(visited.size(), 48u);
    EXPECT_EQ(visited.front(), std::make_pair(6, 54));
    EXPECT_TRUE(ContainsCell(visited, 7, 55));
    EXPECT_TRUE(ContainsCell(visited, 19, 56));
    EXPECT_TRUE(ContainsCell(visited, 31, 57));
    EXPECT_TRUE(ContainsCell(visited, 43, 58));
    EXPECT_EQ(visited.back(), std::make_pair(49, 58));
}

TEST(RegularGridTraversalTest, ShortenedMaxDistStopsBeforeFurtherCells)
{
    RecordingGrid grid;
    PopulateAllCells(grid);

    G3D::Vector3 const start(-10.0f, 0.0f, 0.0f);
    G3D::Vector3 const end(1500.0f, 0.0f, 0.0f);
    G3D::Ray const ray(start, G3D::Vector3(1.0f, 0.0f, 0.0f));

    // Hit in starting cell (31, 32) at distance 5 (before x = 0 border at distance 10).
    {
        std::vector<std::pair<int, int>> visited;
        float maxDist = 1510.0f;
        auto cb = [&visited](int x, int y, float& dist)
        {
            visited.emplace_back(x, y);
            if (x == 31 && y == 32)
                dist = 5.0f;
        };
        grid.intersectRay(ray, cb, maxDist, end, false);
        EXPECT_EQ(visited.size(), 1u);
        EXPECT_TRUE(ContainsCell(visited, 31, 32));
    }

    // Hit in second cell (32, 32) at distance 20 (before x = 533.33 border at distance 543.33).
    {
        std::vector<std::pair<int, int>> visited;
        float maxDist = 1510.0f;
        auto cb = [&visited](int x, int y, float& dist)
        {
            visited.emplace_back(x, y);
            if (x == 32 && y == 32)
                dist = 20.0f;
        };
        grid.intersectRay(ray, cb, maxDist, end, false);
        EXPECT_EQ(visited.size(), 2u);
        EXPECT_TRUE(ContainsCell(visited, 31, 32));
        EXPECT_TRUE(ContainsCell(visited, 32, 32));
    }

    // Straddling hit in (31, 32) at distance 20 (> border at 10) still visits (32, 32) for a closer hit.
    {
        std::vector<std::pair<int, int>> visited;
        float maxDist = 1510.0f;
        auto cb = [&visited](int x, int y, float& dist)
        {
            visited.emplace_back(x, y);
            if (x == 31 && y == 32)
                dist = 20.0f;
            else if (x == 32 && y == 32)
                dist = 15.0f;
        };
        grid.intersectRay(ray, cb, maxDist, end, false);
        EXPECT_EQ(visited.size(), 2u);
        EXPECT_TRUE(ContainsCell(visited, 31, 32));
        EXPECT_TRUE(ContainsCell(visited, 32, 32));
        EXPECT_FLOAT_EQ(maxDist, 15.0f);
    }

    // With stopAtFirstHit, any hit stops before further cells even past the next border.
    {
        std::vector<std::pair<int, int>> visited;
        float maxDist = 1510.0f;
        auto cb = [&visited](int x, int y, float& dist)
        {
            visited.emplace_back(x, y);
            if (x == 31 && y == 32)
                dist = 20.0f;
        };
        grid.intersectRay(ray, cb, maxDist, end, true);
        EXPECT_EQ(visited.size(), 1u);
        EXPECT_TRUE(ContainsCell(visited, 31, 32));
    }
}
