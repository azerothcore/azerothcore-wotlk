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

// Game headers before IntegrationTestFixture.h (which pulls in using namespace testing).
#include "DBCStores.h"
#include "DetourNavMesh.h"
#include "DetourNavMeshBuilder.h"
#include "MapCollisionData.h"
#include "MapDefines.h"
#include "MoveSpline.h"
#include "PathGenerator.h"
#include "Random.h"
#include "TargetedMovementGenerator.h"
#include "World.h"
#include "WorldConfig.h"
#include "IntegrationTestFixture.h"
#include "gtest/gtest.h"
#include <array>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace
{
    constexpr uint32 TEST_DISPLAY_ID = 99211;

    void EnsureTestModelData()
    {
        if (sCreatureModelDataStore.LookupEntry(TEST_DISPLAY_ID))
            return;

        auto* model = new CreatureModelDataEntry{};
        model->Id = TEST_DISPLAY_ID;
        model->Scale = 1.0f;
        model->CollisionWidth = 1.0f;
        model->CollisionHeight = 2.0f;
        sCreatureModelDataStore.SetEntry(TEST_DISPLAY_ID, model);

        auto* display = new CreatureDisplayInfoEntry{};
        display->Displayid = TEST_DISPLAY_ID;
        display->ModelId = TEST_DISPLAY_ID;
        display->scale = 1.0f;
        sCreatureDisplayInfoStore.SetEntry(TEST_DISPLAY_ID, display);
    }

    // Build an 8-polygon linear corridor tile covering WoW X=[0, 80], Y=[0, 20], Z=0.
    // Remember WoW (x, y, z) maps to Detour (y, z, x).
    bool WriteCorridorMMap(std::filesystem::path const& root)
    {
        std::filesystem::create_directories(root / "mmaps");

        dtNavMeshParams navParams{};
        navParams.orig[0] = 0.0f;
        navParams.orig[1] = -5.0f;
        navParams.orig[2] = 0.0f;
        navParams.tileWidth = 100.0f;
        navParams.tileHeight = 100.0f;
        navParams.maxTiles = 4;
        navParams.maxPolys = 64;

        std::ofstream mapFile(root / "mmaps" / "000.mmap", std::ios::binary);
        if (!mapFile)
            return false;

        mapFile.write(reinterpret_cast<char const*>(&navParams), sizeof(navParams));
        mapFile.close();

        // 9 pairs of vertices along Detour Z (WoW X = 0..80 step 10), Detour X (WoW Y = 0, 20), Detour Y (WoW Z = 0).
        // Cell size = 1.0, cell height = 1.0, bmin = (0, -5, 0) so Detour Y=0 is quantized as 5.
        constexpr int POLY_COUNT = 8;
        constexpr int VERT_COUNT = (POLY_COUNT + 1) * 2;
        constexpr int NVP = 4;

        std::array<unsigned short, VERT_COUNT * 3> verts{};
        for (int i = 0; i <= POLY_COUNT; ++i)
        {
            unsigned short const dz = static_cast<unsigned short>(i * 10);
            // Left vertex (Detour X = 0)
            verts[(i * 2) * 3 + 0] = 0;
            verts[(i * 2) * 3 + 1] = 5;
            verts[(i * 2) * 3 + 2] = dz;
            // Right vertex (Detour X = 20)
            verts[(i * 2 + 1) * 3 + 0] = 20;
            verts[(i * 2 + 1) * 3 + 1] = 5;
            verts[(i * 2 + 1) * 3 + 2] = dz;
        }

        // Counter-clockwise in Detour XZ plane (y up): (0, z0) -> (0, z1) -> (20, z1) -> (20, z0)
        constexpr unsigned short MESH_NULL_IDX = 0xffff;
        std::array<unsigned short, POLY_COUNT * 2 * NVP> polys{};
        std::array<unsigned short, POLY_COUNT> polyFlags{};
        std::array<unsigned char, POLY_COUNT> polyAreas{};
        for (int p = 0; p < POLY_COUNT; ++p)
        {
            unsigned short* poly = polys.data() + static_cast<std::size_t>(p) * 2 * NVP;
            unsigned short const v0 = static_cast<unsigned short>(p * 2);
            unsigned short const v1 = static_cast<unsigned short>(p * 2 + 2);
            unsigned short const v2 = static_cast<unsigned short>(p * 2 + 3);
            unsigned short const v3 = static_cast<unsigned short>(p * 2 + 1);
            poly[0] = v0;
            poly[1] = v1;
            poly[2] = v2;
            poly[3] = v3;
            // Adjacency for edges: (v0-v1), (v1-v2 -> next poly), (v2-v3), (v3-v0 -> prev poly)
            poly[4] = MESH_NULL_IDX;
            poly[5] = (p + 1 < POLY_COUNT) ? static_cast<unsigned short>(p + 1) : MESH_NULL_IDX;
            poly[6] = MESH_NULL_IDX;
            poly[7] = (p > 0) ? static_cast<unsigned short>(p - 1) : MESH_NULL_IDX;

            polyFlags[p] = NAV_GROUND;
            polyAreas[p] = 1;
        }

        dtNavMeshCreateParams params{};
        params.verts = verts.data();
        params.vertCount = VERT_COUNT;
        params.polys = polys.data();
        params.polyFlags = polyFlags.data();
        params.polyAreas = polyAreas.data();
        params.polyCount = POLY_COUNT;
        params.nvp = NVP;
        params.tileX = 0;
        params.tileY = 0;
        params.tileLayer = 0;
        params.bmin[0] = 0.0f;
        params.bmin[1] = -5.0f;
        params.bmin[2] = 0.0f;
        params.bmax[0] = 100.0f;
        params.bmax[1] = 10.0f;
        params.bmax[2] = 100.0f;
        params.walkableHeight = 2.0f;
        params.walkableRadius = 0.5f;
        params.walkableClimb = 1.0f;
        params.cs = 1.0f;
        params.ch = 1.0f;
        params.buildBvTree = true;

        unsigned char* navData = nullptr;
        int navDataSize = 0;
        if (!dtCreateNavMeshData(&params, &navData, &navDataSize))
            return false;

        MmapTileHeader header{};
        header.size = static_cast<uint32>(navDataSize);

        std::ofstream tileFile(root / "mmaps" / "0000000.mmtile", std::ios::binary);
        if (!tileFile)
        {
            dtFree(navData);
            return false;
        }

        tileFile.write(reinterpret_cast<char const*>(&header), sizeof(header));
        tileFile.write(reinterpret_cast<char const*>(navData), navDataSize);
        tileFile.close();
        dtFree(navData);
        return true;
    }

    // Build a 6x6 grid with a 2x2 central pillar hole plus a disconnected 2-poly island.
    bool WritePillarAndIslandMMap(std::filesystem::path const& root)
    {
        std::filesystem::create_directories(root / "mmaps");

        dtNavMeshParams navParams{};
        navParams.orig[0] = 0.0f;
        navParams.orig[1] = -5.0f;
        navParams.orig[2] = 0.0f;
        navParams.tileWidth = 200.0f;
        navParams.tileHeight = 200.0f;
        navParams.maxTiles = 4;
        navParams.maxPolys = 128;

        std::ofstream mapFile(root / "mmaps" / "000.mmap", std::ios::binary);
        if (!mapFile)
            return false;

        mapFile.write(reinterpret_cast<char const*>(&navParams), sizeof(navParams));
        mapFile.close();

        constexpr int GRID_SIZE = 6;
        constexpr int NVP = 4;
        constexpr unsigned short MESH_NULL_IDX = 0xffff;

        std::vector<unsigned short> verts;
        for (int iz = 0; iz <= GRID_SIZE; ++iz)
        {
            for (int ix = 0; ix <= GRID_SIZE; ++ix)
            {
                verts.push_back(static_cast<unsigned short>(ix * 10));
                verts.push_back(5);
                verts.push_back(static_cast<unsigned short>(iz * 10));
            }
        }

        int const islandVertBase = (GRID_SIZE + 1) * (GRID_SIZE + 1);
        for (int i = 0; i <= 2; ++i)
        {
            unsigned short const dz = static_cast<unsigned short>(120 + i * 10);
            verts.push_back(0);
            verts.push_back(5);
            verts.push_back(dz);
            verts.push_back(20);
            verts.push_back(5);
            verts.push_back(dz);
        }

        int cellToPoly[GRID_SIZE][GRID_SIZE];
        int polyCount = 0;
        for (int iz = 0; iz < GRID_SIZE; ++iz)
            for (int ix = 0; ix < GRID_SIZE; ++ix)
                cellToPoly[iz][ix] = (ix >= 2 && ix <= 3 && iz >= 2 && iz <= 3) ? -1 : polyCount++;

        int const islandPolyBase = polyCount;
        polyCount += 2;

        std::vector<unsigned short> polys(static_cast<std::size_t>(polyCount) * 2 * NVP, MESH_NULL_IDX);
        std::vector<unsigned short> polyFlags(static_cast<std::size_t>(polyCount), NAV_GROUND);
        std::vector<unsigned char> polyAreas(static_cast<std::size_t>(polyCount), 1);

        auto vertIdx = [](int ix, int iz) -> unsigned short
        {
            return static_cast<unsigned short>(iz * (GRID_SIZE + 1) + ix);
        };

        auto neighborPoly = [&](int nx, int nz) -> unsigned short
        {
            if (nx < 0 || nx >= GRID_SIZE || nz < 0 || nz >= GRID_SIZE || cellToPoly[nz][nx] < 0)
                return MESH_NULL_IDX;

            return static_cast<unsigned short>(cellToPoly[nz][nx]);
        };

        for (int iz = 0; iz < GRID_SIZE; ++iz)
        {
            for (int ix = 0; ix < GRID_SIZE; ++ix)
            {
                int const p = cellToPoly[iz][ix];
                if (p < 0)
                    continue;

                unsigned short* poly = polys.data() + static_cast<std::size_t>(p) * 2 * NVP;
                poly[0] = vertIdx(ix, iz);
                poly[1] = vertIdx(ix, iz + 1);
                poly[2] = vertIdx(ix + 1, iz + 1);
                poly[3] = vertIdx(ix + 1, iz);
                poly[4] = neighborPoly(ix - 1, iz);
                poly[5] = neighborPoly(ix, iz + 1);
                poly[6] = neighborPoly(ix + 1, iz);
                poly[7] = neighborPoly(ix, iz - 1);
            }
        }

        for (int k = 0; k < 2; ++k)
        {
            unsigned short* poly = polys.data() + static_cast<std::size_t>(islandPolyBase + k) * 2 * NVP;
            poly[0] = static_cast<unsigned short>(islandVertBase + k * 2);
            poly[1] = static_cast<unsigned short>(islandVertBase + k * 2 + 2);
            poly[2] = static_cast<unsigned short>(islandVertBase + k * 2 + 3);
            poly[3] = static_cast<unsigned short>(islandVertBase + k * 2 + 1);
            poly[4] = MESH_NULL_IDX;
            poly[5] = (k == 0) ? static_cast<unsigned short>(islandPolyBase + 1) : MESH_NULL_IDX;
            poly[6] = MESH_NULL_IDX;
            poly[7] = (k == 1) ? static_cast<unsigned short>(islandPolyBase) : MESH_NULL_IDX;
        }

        dtNavMeshCreateParams params{};
        params.verts = verts.data();
        params.vertCount = static_cast<int>(verts.size() / 3);
        params.polys = polys.data();
        params.polyFlags = polyFlags.data();
        params.polyAreas = polyAreas.data();
        params.polyCount = polyCount;
        params.nvp = NVP;
        params.tileX = 0;
        params.tileY = 0;
        params.tileLayer = 0;
        params.bmin[0] = 0.0f;
        params.bmin[1] = -5.0f;
        params.bmin[2] = 0.0f;
        params.bmax[0] = 200.0f;
        params.bmax[1] = 10.0f;
        params.bmax[2] = 200.0f;
        params.walkableHeight = 2.0f;
        params.walkableRadius = 0.5f;
        params.walkableClimb = 1.0f;
        params.cs = 1.0f;
        params.ch = 1.0f;
        params.buildBvTree = true;

        unsigned char* navData = nullptr;
        int navDataSize = 0;
        if (!dtCreateNavMeshData(&params, &navData, &navDataSize))
            return false;

        MmapTileHeader header{};
        header.size = static_cast<uint32>(navDataSize);

        std::ofstream tileFile(root / "mmaps" / "0000000.mmtile", std::ios::binary);
        if (!tileFile)
        {
            dtFree(navData);
            return false;
        }

        tileFile.write(reinterpret_cast<char const*>(&header), sizeof(header));
        tileFile.write(reinterpret_cast<char const*>(navData), navDataSize);
        tileFile.close();
        dtFree(navData);
        return true;
    }

    class ChaseFollowPathingTest : public IntegrationTestFixture
    {
    protected:
        void SetUp() override
        {
            IntegrationTestFixture::SetUp();
            EnsureTestModelData();

            _chaser = CreateTestCreature(10, 12345, TEST_FACTION_HOSTILE_TO_ALL);
            _target = CreateTestCreature(11, 12346, TEST_FACTION_HOSTILE_TO_MONSTERS);
            _altTarget = CreateTestCreature(12, 12347, TEST_FACTION_HOSTILE_TO_MONSTERS);

            for (TestCreature* creature : { _chaser, _target, _altTarget })
            {
                creature->SetNativeDisplayId(TEST_DISPLAY_ID);
                creature->SetIsCombatDisallowed(false);
                GetTestMap()->GetObjectsStore().Insert<Creature>(creature->GetGUID(), creature);
            }

            _chaser->Relocate(0.0f, 0.0f, 0.0f, 0.0f);
            _target->Relocate(20.0f, 0.0f, 0.0f, 0.0f);
            _altTarget->Relocate(-20.0f, 10.0f, 0.0f, 0.0f);
            _chaser->Attack(_target, false);
            ASSERT_EQ(_chaser->GetVictim(), _target);
        }

        void TearDown() override
        {
            _chase.reset();
            _follow.reset();
            _chaser->AttackStop();

            for (TestCreature* creature : { _chaser, _target, _altTarget })
                GetTestMap()->GetObjectsStore().Remove<Creature>(creature->GetGUID());

            IntegrationTestFixture::TearDown();
        }

        void StartChase(std::optional<ChaseRange> range = {}, std::optional<ChaseAngle> angle = {})
        {
            _chase = std::make_unique<ChaseMovementGenerator<Creature>>(_target, range, angle);
            _chase->DoInitialize(_chaser);
        }

        void StartFollow(Unit* target, float range = 2.0f, ChaseAngle angle = ChaseAngle(M_PI))
        {
            _follow = std::make_unique<FollowMovementGenerator<Creature>>(target, range, angle, true, true);
            _follow->DoInitialize(_chaser);
        }

        uint32 SplineId() const { return _chaser->movespline->GetId(); }
        bool IsRunning() const { return !_chaser->movespline->Finalized(); }

        TestCreature* _chaser = nullptr;
        TestCreature* _target = nullptr;
        TestCreature* _altTarget = nullptr;
        std::unique_ptr<ChaseMovementGenerator<Creature>> _chase;
        std::unique_ptr<FollowMovementGenerator<Creature>> _follow;
    };

    class PathGeneratorCorridorTest : public ::testing::Test
    {
    protected:
        virtual bool WriteMMap(std::filesystem::path const& root) { return WriteCorridorMMap(root); }

        void SetUp() override
        {
            TestMap::EnsureDBC();
            EnsureTestModelData();

            _dataDir = std::filesystem::temp_directory_path() /
                ("ac_path_corridor_" + std::to_string(rand32()));
            ASSERT_TRUE(WriteMMap(_dataDir));
            _dataPathStr = _dataDir.string() + "/";

            _originalWorld = sWorld.release();
            _worldMock = new NiceMock<WorldMock>();
            sWorld.reset(_worldMock);

            static std::string emptyString;
            ON_CALL(*_worldMock, GetDataPath()).WillByDefault(ReturnRef(_dataPathStr));
            ON_CALL(*_worldMock, GetRealmName()).WillByDefault(ReturnRef(emptyString));
            ON_CALL(*_worldMock, GetDefaultDbcLocale()).WillByDefault(Return(LOCALE_enUS));
            ON_CALL(*_worldMock, getBoolConfig(_)).WillByDefault(Return(false));
            ON_CALL(*_worldMock, getBoolConfig(CONFIG_ENABLE_MMAPS)).WillByDefault(Return(true));
            ON_CALL(*_worldMock, getIntConfig(_)).WillByDefault(Return(0));
            ON_CALL(*_worldMock, getFloatConfig(_)).WillByDefault(Return(0.0f));
            ON_CALL(*_worldMock, getFloatConfig(AnyRate())).WillByDefault(Return(1.0f));
            ON_CALL(*_worldMock, GetPlayerSecurityLimit()).WillByDefault(Return(SEC_PLAYER));

            _map = std::make_unique<TestMap>();
            ASSERT_NE(_map->GetMapCollisionData().GetMMapData().GetNavMesh(), nullptr);
            ASSERT_EQ(_map->GetMapCollisionData().LoadMMapTile(0, 0), MMAP::MMAP_LOAD_RESULT_OK);

            _unit = std::make_unique<TestCreature>();
            _unit->ForceInitValues(20, 12348);
            _unit->SetTestMap(_map.get());
            _unit->SetInWorld(true);
            _unit->SetAlive(true);
            _unit->SetPhase(1);
            _unit->SetNativeDisplayId(TEST_DISPLAY_ID);
            _unit->Relocate(5.0f, 10.0f, 0.0f, 0.0f);
        }

        void TearDown() override
        {
            if (_unit && _unit->IsInWorld())
                _unit->RemoveFromWorld();

            _unit.reset();
            _map.reset();

            if (_worldMock)
            {
                IWorld* currentWorld = sWorld.release();
                delete currentWorld;
                _worldMock = nullptr;
                sWorld.reset(_originalWorld);
                _originalWorld = nullptr;
            }

            std::error_code ec;
            std::filesystem::remove_all(_dataDir, ec);
        }

        std::filesystem::path _dataDir;
        std::string _dataPathStr;
        IWorld* _originalWorld = nullptr;
        NiceMock<WorldMock>* _worldMock = nullptr;
        std::unique_ptr<TestMap> _map;
        std::unique_ptr<TestCreature> _unit;
    };

    class PathGeneratorPillarCorridorTest : public PathGeneratorCorridorTest
    {
    protected:
        bool WriteMMap(std::filesystem::path const& root) override { return WritePillarAndIslandMMap(root); }
    };
}

TEST_F(ChaseFollowPathingTest, TargetRotationWithoutAngleDoesNotRepath)
{
    StartChase();
    ASSERT_TRUE(_chase->DoUpdate(_chaser, 100));
    ASSERT_TRUE(IsRunning());
    uint32 const launched = SplineId();

    for (int i = 1; i <= 10; ++i)
    {
        _target->SetOrientation(static_cast<float>(i) * 0.5f);
        ASSERT_TRUE(_chase->DoUpdate(_chaser, 50));
        EXPECT_EQ(SplineId(), launched);
    }
}

TEST_F(ChaseFollowPathingTest, TargetRotationWithAngleDoesRepath)
{
    StartChase({}, ChaseAngle(M_PI));
    ASSERT_TRUE(_chase->DoUpdate(_chaser, 100));
    ASSERT_TRUE(IsRunning());
    uint32 const launched = SplineId();

    _target->SetOrientation(1.5f);
    ASSERT_TRUE(_chase->DoUpdate(_chaser, 50));
    EXPECT_NE(SplineId(), launched);
}

TEST_F(ChaseFollowPathingTest, SmallTargetMoveRespectsThresholdAndCumulativeDrift)
{
    StartChase();
    ASSERT_TRUE(_chase->DoUpdate(_chaser, 100));
    ASSERT_TRUE(IsRunning());
    uint32 const launched = SplineId();

    // 0.1 yd move (0.01 sq <= 0.04 sq): keep current spline
    _target->Relocate(20.1f, 0.0f, 0.0f, 0.0f);
    ASSERT_TRUE(_chase->DoUpdate(_chaser, 50));
    EXPECT_EQ(SplineId(), launched);

    // Another 0.15 yd move (cumulative 0.25 yd, 0.0625 sq > 0.04 sq): repath immediately
    _target->Relocate(20.25f, 0.0f, 0.0f, 0.0f);
    ASSERT_TRUE(_chase->DoUpdate(_chaser, 50));
    EXPECT_NE(SplineId(), launched);
}

TEST_F(ChaseFollowPathingTest, SetNewTargetClearsStateAndRelaunches)
{
    StartChase();
    ASSERT_TRUE(_chase->DoUpdate(_chaser, 100));
    ASSERT_TRUE(IsRunning());
    uint32 const launched = SplineId();

    _chaser->AttackStop();
    _chaser->Attack(_altTarget, false);
    ASSERT_EQ(_chaser->GetVictim(), _altTarget);

    _chase->SetNewTarget(_altTarget);
    ASSERT_TRUE(_chase->DoUpdate(_chaser, 50));
    EXPECT_NE(SplineId(), launched);
    EXPECT_TRUE(IsRunning());
}

TEST_F(ChaseFollowPathingTest, ChaseInsideMaxRangeOutsideMaxTargetDoesNotStopOnRecheck)
{
    // Target is at 4.0 yd: inside melee maxRange (~5.0 yd), so moveToward becomes false,
    // but outside maxTarget (CONTACT_DISTANCE + combatReachSum ~3.5 yd).
    // Recheck must still enforce maxTarget and keep the spline running.
    _target->Relocate(4.0f, 0.0f, 0.0f, 0.0f);
    StartChase();
    ASSERT_TRUE(_chase->DoUpdate(_chaser, 100));
    ASSERT_TRUE(IsRunning());
    uint32 const launched = SplineId();

    ASSERT_TRUE(_chase->DoUpdate(_chaser, 400));
    EXPECT_TRUE(IsRunning());
    EXPECT_TRUE(_chaser->HasUnitState(UNIT_STATE_CHASE_MOVE));
    EXPECT_EQ(SplineId(), launched);
}

TEST_F(ChaseFollowPathingTest, StoppedChaserDoesNotRepathForRangeOrAngleWhileInSight)
{
    // Out of range while in sight: once stopped, stationary target must not trigger 400 ms repath loops.
    StartChase();
    ASSERT_TRUE(_chase->DoUpdate(_chaser, 100));
    ASSERT_TRUE(IsRunning());
    uint32 const rangeSpline = SplineId();

    _chaser->movespline->updateState(60000);
    ASSERT_FALSE(IsRunning());
    ASSERT_TRUE(_chase->DoUpdate(_chaser, 50));
    ASSERT_FALSE(_chaser->HasUnitState(UNIT_STATE_CHASE_MOVE));

    for (int i = 0; i < 10; ++i)
    {
        ASSERT_TRUE(_chase->DoUpdate(_chaser, 400));
        EXPECT_FALSE(IsRunning());
        EXPECT_EQ(SplineId(), rangeSpline);
    }

    // Moving the target resumes chasing immediately.
    _target->Relocate(20.0f, 5.0f, 0.0f, 0.0f);
    ASSERT_TRUE(_chase->DoUpdate(_chaser, 50));
    EXPECT_TRUE(IsRunning());
    EXPECT_NE(SplineId(), rangeSpline);

    // Bad angle while in sight (e.g. pet stopped in front of target when behind-angle is blocked):
    // must not repath every 400 ms while target stands still.
    _target->Relocate(0.0f, 0.0f, 0.0f, 0.0f);
    _chaser->Relocate(2.0f, 0.0f, 0.0f, M_PI);
    StartChase({}, ChaseAngle(M_PI));
    ASSERT_TRUE(_chase->DoUpdate(_chaser, 100));
    ASSERT_TRUE(IsRunning());
    uint32 const angleSpline = SplineId();

    _chaser->movespline->updateState(60000);
    ASSERT_FALSE(IsRunning());
    ASSERT_TRUE(_chase->DoUpdate(_chaser, 50));
    ASSERT_FALSE(_chaser->HasUnitState(UNIT_STATE_CHASE_MOVE));

    for (int i = 0; i < 10; ++i)
    {
        ASSERT_TRUE(_chase->DoUpdate(_chaser, 400));
        EXPECT_FALSE(IsRunning());
        EXPECT_EQ(SplineId(), angleSpline);
    }

    // Target rotating with an active ChaseAngle resumes positioning immediately.
    _target->SetOrientation(1.5f);
    ASSERT_TRUE(_chase->DoUpdate(_chaser, 50));
    EXPECT_TRUE(IsRunning());
    EXPECT_NE(SplineId(), angleSpline);
}

TEST_F(ChaseFollowPathingTest, FollowThrottlesSmoothMovesAndAllowsTeleportOrStop)
{
    _chaser->AttackStop();
    _target->Relocate(10.0f, 0.0f, 0.0f, 0.0f);
    _target->AddUnitMovementFlag(MOVEMENTFLAG_FORWARD);
    StartFollow(_target, 2.0f, ChaseAngle(M_PI));

    // Initial move launches immediately
    ASSERT_TRUE(_follow->DoUpdate(_chaser, 50));
    ASSERT_TRUE(IsRunning());
    uint32 const firstSpline = SplineId();

    // Moving leader advances 5 yd within 50 ms (< 200 ms cooldown): throttled while spline is running
    _target->Relocate(15.0f, 0.0f, 0.0f, 0.0f);
    ASSERT_TRUE(_follow->DoUpdate(_chaser, 50));
    EXPECT_EQ(SplineId(), firstSpline);

    // Once cooldown expires (>= 200 ms total), repaths
    ASSERT_TRUE(_follow->DoUpdate(_chaser, 150));
    uint32 const secondSpline = SplineId();
    EXPECT_NE(secondSpline, firstSpline);

    // Large teleport (>= 10 yd) bypasses cooldown immediately
    _target->Relocate(30.0f, 0.0f, 0.0f, 0.0f);
    ASSERT_TRUE(_follow->DoUpdate(_chaser, 50));
    uint32 const thirdSpline = SplineId();
    EXPECT_NE(thirdSpline, secondSpline);

    // Leader stopping bypasses cooldown immediately
    _target->RemoveUnitMovementFlag(MOVEMENTFLAG_FORWARD);
    _target->Relocate(34.0f, 0.0f, 0.0f, 0.0f);
    ASSERT_TRUE(_follow->DoUpdate(_chaser, 50));
    uint32 const fourthSpline = SplineId();
    EXPECT_NE(fourthSpline, thirdSpline);

    // Long idle ticks with an already-expired cooldown must not signed-overflow TimeTrackerSmall
    for (int i = 0; i < 4; ++i)
        ASSERT_TRUE(_follow->DoUpdate(_chaser, 1000000000u));

    _target->AddUnitMovementFlag(MOVEMENTFLAG_FORWARD);
    _target->Relocate(39.0f, 0.0f, 0.0f, 0.0f);
    ASSERT_TRUE(_follow->DoUpdate(_chaser, 50));
    EXPECT_NE(SplineId(), fourthSpline);
}

TEST_F(PathGeneratorCorridorTest, ReusesSubpathAndPrefixAndHandlesEdgeCases)
{
    PathGenerator path(_unit.get());

    // 1. Initial full corridor across polys 0..4
    ASSERT_TRUE(path.CalculatePath(5.0f, 10.0f, 0.0f, 45.0f, 10.0f, 0.0f, false));
    EXPECT_EQ(path.GetPathType(), PATHFIND_NORMAL);
    ASSERT_GE(path.GetPath().size(), 2u);

    // 2. Subpath reuse (startPolyFound && endPolyFound): move start to poly 1, end to poly 3
    ASSERT_TRUE(path.CalculatePath(15.0f, 10.0f, 0.0f, 35.0f, 10.0f, 0.0f, false));
    EXPECT_EQ(path.GetPathType(), PATHFIND_NORMAL);
    EXPECT_NEAR(path.GetActualEndPosition().x, 35.0f, 0.25f);

    // 3. Single-poly path (_polyLength == 1), then move 1.0 yd across poly 0's X=10 edge into poly 1:
    //    verifies posOverPoly prevents snapping back to poly 0 (< sqrt(3) yd) and prefixPolyLength == 1 works.
    ASSERT_TRUE(path.CalculatePath(5.0f, 10.0f, 0.0f, 8.0f, 10.0f, 0.0f, false));
    EXPECT_EQ(path.GetPathType(), PATHFIND_NORMAL);

    ASSERT_TRUE(path.CalculatePath(6.0f, 10.0f, 0.0f, 11.0f, 10.0f, 0.0f, false));
    EXPECT_EQ(path.GetPathType(), PATHFIND_NORMAL);
    EXPECT_NEAR(path.GetActualEndPosition().x, 11.0f, 0.25f);

    // 4. Repeated suffix extensions across 6 distinct new end polys (exceeds MAX_CORRIDOR_PREFIX_REUSES = 4)
    ASSERT_TRUE(path.CalculatePath(5.0f, 10.0f, 0.0f, 15.0f, 10.0f, 0.0f, false));
    EXPECT_EQ(path.GetPathType(), PATHFIND_NORMAL);
    for (int polyIdx = 2; polyIdx <= 7; ++polyIdx)
    {
        float const nextEndX = static_cast<float>(polyIdx * 10) + 1.5f;
        ASSERT_TRUE(path.CalculatePath(5.0f, 10.0f, 0.0f, nextEndX, 10.0f, 0.0f, false));
        EXPECT_EQ(path.GetPathType(), PATHFIND_NORMAL);
        EXPECT_NEAR(path.GetActualEndPosition().x, nextEndX, 0.25f);
    }

    // 5. Target passes chaser onto an earlier poly in the corridor (no forward backtracking detour)
    ASSERT_TRUE(path.CalculatePath(5.0f, 10.0f, 0.0f, 65.0f, 10.0f, 0.0f, false));
    EXPECT_EQ(path.GetPathType(), PATHFIND_NORMAL);
    ASSERT_TRUE(path.CalculatePath(35.0f, 10.0f, 0.0f, 25.0f, 10.0f, 0.0f, false));
    EXPECT_EQ(path.GetPathType(), PATHFIND_NORMAL);
    EXPECT_NEAR(path.GetActualEndPosition().x, 25.0f, 0.25f);
    for (G3D::Vector3 const& pt : path.GetPath())
        EXPECT_LE(pt.x, 35.5f);

    // 6. Large teleport (> 15 yd) bypasses prefix reuse and computes a valid fresh path
    ASSERT_TRUE(path.CalculatePath(75.0f, 10.0f, 0.0f, 5.0f, 10.0f, 0.0f, false));
    EXPECT_EQ(path.GetPathType(), PATHFIND_NORMAL);
    EXPECT_NEAR(path.GetActualEndPosition().x, 5.0f, 0.25f);
}

TEST_F(PathGeneratorCorridorTest, SkipStartNormalizationRecordsEndGroundZ)
{
    PathGenerator path(_unit.get());
    path.SetUseRaycast(true);
    path.SetSkipStartNormalization(true);

    ASSERT_TRUE(path.CalculatePath(5.0f, 10.0f, 0.0f, 25.0f, 10.0f, 0.0f, false));
    EXPECT_TRUE(path.GetEndGroundZ().has_value());
    EXPECT_GE(path.GetPath().size(), 2u);

    path.Clear();
    EXPECT_FALSE(path.GetEndGroundZ().has_value());
}

TEST_F(PathGeneratorPillarCorridorTest, IncompleteCorridorAndSmoothLoopFallBackToFreshPath)
{
    PathGenerator reused(_unit.get());

    // Step 1: temporarily unreachable target on disconnected island produces PATHFIND_INCOMPLETE
    ASSERT_TRUE(reused.CalculatePath(2.455737f, 41.892944f, 0.0f, 127.504f, 8.83858f, 0.0f, false));
    EXPECT_EQ(reused.GetPathType(), PATHFIND_INCOMPLETE);

    // Step 2: target returns onto walkable navmesh around the central pillar
    reused.SetUseStraightPath(true);
    ASSERT_TRUE(reused.CalculatePath(2.455737f, 41.892944f, 0.0f, 59.5f, 8.809196f, 0.0f, false));
    EXPECT_EQ(reused.GetPathType(), PATHFIND_NORMAL);

    // Step 3: smooth repath around the pillar must match a fresh PathGenerator and never fail with NOPATH/SHORT
    reused.SetUseStraightPath(false);
    ASSERT_TRUE(reused.CalculatePath(5.027483f, 40.401417f, 0.0f, 59.5f, 10.117204f, 0.0f, false));

    PathGenerator fresh(_unit.get());
    ASSERT_TRUE(fresh.CalculatePath(5.027483f, 40.401417f, 0.0f, 59.5f, 10.117204f, 0.0f, false));

    EXPECT_EQ(reused.GetPathType(), PATHFIND_NORMAL);
    EXPECT_EQ(reused.GetPathType(), fresh.GetPathType());
    EXPECT_GE(reused.GetPath().size(), 2u);
    EXPECT_NEAR(reused.GetActualEndPosition().x, 59.5f, 0.25f);
    EXPECT_NEAR(reused.GetActualEndPosition().y, 10.117204f, 0.25f);

    // Also verify a purely normal L-bend sequence around the pillar never downgrades to NOPATH/SHORT
    PathGenerator normalL(_unit.get());
    ASSERT_TRUE(normalL.CalculatePath(2.5f, 41.9f, 0.0f, 35.0f, 5.0f, 0.0f, false));
    ASSERT_TRUE(normalL.CalculatePath(3.0f, 41.5f, 0.0f, 45.0f, 5.0f, 0.0f, false));
    ASSERT_TRUE(normalL.CalculatePath(4.0f, 41.0f, 0.0f, 55.0f, 5.0f, 0.0f, false));
    ASSERT_TRUE(normalL.CalculatePath(5.027483f, 40.401417f, 0.0f, 59.5f, 10.117204f, 0.0f, false));
    EXPECT_EQ(normalL.GetPathType(), PATHFIND_NORMAL);
    EXPECT_NEAR(normalL.GetActualEndPosition().x, 59.5f, 0.25f);
    EXPECT_NEAR(normalL.GetActualEndPosition().y, 10.117204f, 0.25f);
}
