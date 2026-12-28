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
#include "GameObjectModel.h"
#include "MoveSpline.h"
#include "Random.h"
#include "TargetedMovementGenerator.h"
#include "VMapDefinitions.h"
#include "WorldConfig.h"
#include "WorldModel.h"
#include "IntegrationTestFixture.h"
#include "gtest/gtest.h"
#include <filesystem>
#include <fstream>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace
{
    constexpr uint32 TEST_DISPLAY_ID = 99201;
    constexpr uint32 DOOR_DISPLAY_ID = 99202;

    // A door across the straight line between chaser and target; line of sight is blocked while it is closed.
    class DoorOwner : public GameObjectModelOwnerBase
    {
    public:
        explicit DoorOwner(bool const& closed) : _closed(closed) { }

        bool IsSpawned() const override { return _closed; }
        uint32 GetDisplayId() const override { return DOOR_DISPLAY_ID; }
        uint32 GetPhaseMask() const override { return 1; }
        G3D::Vector3 GetPosition() const override { return { 10.0f, 0.0f, 0.0f }; }
        float GetOrientation() const override { return 0.0f; }
        float GetScale() const override { return 1.0f; }
        void DebugVisualizeCorner(G3D::Vector3 const& /*corner*/) const override { }

    private:
        bool const& _closed;
    };

    template <typename T>
    void Write(std::ofstream& file, T const& value)
    {
        file.write(reinterpret_cast<char const*>(&value), sizeof(value));
    }

    GameObjectModel* CreateDoorModel(bool const& closed)
    {
        std::filesystem::path const dataPath = std::filesystem::temp_directory_path() /
            ("ac_chase_los_" + std::to_string(rand32()));
        std::filesystem::create_directories(dataPath / "vmaps");

        G3D::AABox const bound(G3D::Vector3(-0.1f, -20.0f, -10.0f), G3D::Vector3(0.1f, 20.0f, 20.0f));
        std::vector<G3D::Vector3> vertices = { { 0.0f, -20.0f, -10.0f }, { 0.0f, 20.0f, -10.0f },
            { 0.0f, 20.0f, 20.0f }, { 0.0f, -20.0f, 20.0f } };
        std::vector<VMAP::MeshTriangle> triangles = { { 0, 1, 2 }, { 0, 2, 3 } };
        std::vector<VMAP::GroupModel> groups;
        groups.emplace_back(0, 0, bound);
        groups.back().setMeshData(vertices, triangles);
        VMAP::WorldModel world;
        world.setGroupModels(groups);
        world.writeFile((dataPath / "vmaps" / "door.wmo.vmo").string());

        std::string const name = "door.wmo";
        uint32 const nameLength = name.size();
        uint8 const isWmo = 1;
        std::ofstream list(dataPath / "vmaps" / VMAP::GAMEOBJECT_MODELS, std::ios::binary);
        list.write(VMAP::VMAP_MAGIC, 8);
        Write(list, DOOR_DISPLAY_ID);
        Write(list, isWmo);
        Write(list, nameLength);
        list.write(name.data(), nameLength);
        Write(list, bound.low());
        Write(list, bound.high());
        list.close();

        std::string const root = dataPath.string() + "/";
        LoadGameObjectModelList(root);
        GameObjectModel* model = GameObjectModel::Create(std::make_unique<DoorOwner>(closed), root);
        std::filesystem::remove_all(dataPath);
        return model;
    }

    class ChaseLineOfSightTest : public IntegrationTestFixture
    {
    protected:
        void SetUp() override
        {
            IntegrationTestFixture::SetUp();
            ON_CALL(*GetWorldMock(), getBoolConfig(CONFIG_CHECK_GOBJECT_LOS)).WillByDefault(Return(true));

            if (!sCreatureModelDataStore.LookupEntry(TEST_DISPLAY_ID))
            {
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

            _chaser = CreateTestCreature(1, 12345, TEST_FACTION_HOSTILE_TO_ALL);
            _target = CreateTestCreature(2, 12346, TEST_FACTION_HOSTILE_TO_MONSTERS);
            for (TestCreature* creature : { _chaser, _target })
            {
                creature->SetNativeDisplayId(TEST_DISPLAY_ID);
                creature->SetIsCombatDisallowed(false);
                GetTestMap()->GetObjectsStore().Insert<Creature>(creature->GetGUID(), creature);
            }
            _chaser->Relocate(0.0f, 0.0f, 0.0f);
            _target->Relocate(20.0f, 0.0f, 0.0f);
            _chaser->Attack(_target, false);
            ASSERT_EQ(_chaser->GetVictim(), _target);

            _door.reset(CreateDoorModel(_doorClosed));
            ASSERT_TRUE(_door);
            GetTestMap()->InsertGameObjectModel(*_door);
        }

        void TearDown() override
        {
            _chase.reset();
            _chaser->AttackStop();
            if (_door)
                GetTestMap()->RemoveGameObjectModel(*_door);

            GetTestMap()->GetObjectsStore().Remove<Creature>(_chaser->GetGUID());
            GetTestMap()->GetObjectsStore().Remove<Creature>(_target->GetGUID());
            IntegrationTestFixture::TearDown();
        }

        void StartChase(std::optional<ChaseRange> range = {})
        {
            _chase = std::make_unique<ChaseMovementGenerator<Creature>>(_target, range);
            _chase->DoInitialize(_chaser);
        }

        void Update(uint32 diff) { ASSERT_TRUE(_chase->DoUpdate(_chaser, diff)); }

        uint32 SplineId() const { return _chaser->movespline->GetId(); }
        bool IsRunning() const { return !_chaser->movespline->Finalized(); }

        bool _doorClosed = true;
        TestCreature* _chaser = nullptr;
        TestCreature* _target = nullptr;
        std::unique_ptr<GameObjectModel> _door;
        std::unique_ptr<ChaseMovementGenerator<Creature>> _chase;
    };
}

TEST_F(ChaseLineOfSightTest, RunningChaserKeepsItsSplineWhileTargetStandsStillOutOfSight)
{
    ASSERT_FALSE(_chaser->IsWithinLOSInMap(_target));
    StartChase();
    Update(100);
    ASSERT_TRUE(IsRunning());
    uint32 const launched = SplineId();

    for (uint32 i = 0; i < 20; ++i)
        Update(100);

    EXPECT_EQ(SplineId(), launched);
}

TEST_F(ChaseLineOfSightTest, TargetMovingOutOfSightRelaunchesAtOnce)
{
    StartChase();
    Update(100);
    uint32 const launched = SplineId();

    _target->Relocate(20.0f, 5.0f, 0.0f);
    Update(10);

    EXPECT_NE(SplineId(), launched);
}

TEST_F(ChaseLineOfSightTest, SpeedChangeOutOfSightRelaunchesAtOnce)
{
    StartChase();
    Update(100);
    uint32 const launched = SplineId();

    _chase->unitSpeedChanged();
    Update(10);

    EXPECT_NE(SplineId(), launched);
}

TEST_F(ChaseLineOfSightTest, SplineEndingOutOfSightIsRelaunchedByTheNextRecheck)
{
    StartChase();
    Update(100);
    uint32 const launched = SplineId();
    _chaser->movespline->updateState(60000);
    ASSERT_FALSE(IsRunning());

    Update(100);
    EXPECT_FALSE(_chaser->HasUnitState(UNIT_STATE_CHASE_MOVE));
    EXPECT_EQ(SplineId(), launched);

    Update(300);
    EXPECT_NE(SplineId(), launched);
    EXPECT_TRUE(IsRunning());
}

TEST_F(ChaseLineOfSightTest, DoorClosingOnAStoppedRangedChaserIsSeenByTheNextRecheck)
{
    _doorClosed = false;
    StartChase(ChaseRange(0.0f, 30.0f));
    Update(100);
    Update(100);
    ASSERT_FALSE(IsRunning());

    _doorClosed = true;
    Update(100);
    EXPECT_FALSE(IsRunning());

    Update(200);
    EXPECT_TRUE(IsRunning());

    // Sight regained: the range check ends the kept spline
    _doorClosed = false;
    Update(400);
    EXPECT_FALSE(IsRunning());
    EXPECT_FALSE(_chaser->HasUnitState(UNIT_STATE_CHASE_MOVE));
}
