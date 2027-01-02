/*
 * This file is part of the AzerothCore Project. See AUTHORS file for Copyright information
 *
 * This program is free software; you can redistribute it and/or modify it under
 * the terms of the GNU General Public License as published by the Free Software
 * Foundation; either version 2 of the License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS
 * FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License along with
 * this program. If not, see <http://www.gnu.org/licenses/>.
 */

#include "GameObjectModel.h"
#include "MapTree.h"
#include "ModelIgnoreFlags.h"
#include "VMapDefinitions.h"
#include "WorldModel.h"
#include "gtest/gtest.h"
#include <G3D/AABox.h>
#include <G3D/Matrix3.h>
#include <G3D/Quat.h>
#include <G3D/Ray.h>
#include <G3D/Vector3.h>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <memory>
#include <string>
#include <vector>

namespace
{
    constexpr uint32 DECK_DISPLAY_ID = 4000000101u;
    constexpr uint32 LIQUID_WMO_DISPLAY_ID = 4000000102u;

    template<typename T>
    void WriteBinary(std::ofstream& file, T const& value)
    {
        file.write(reinterpret_cast<char const*>(&value), sizeof(value));
    }

    struct MutableModelState
    {
        uint32 DisplayId = DECK_DISPLAY_ID;
        uint32 PhaseMask = 1;
        G3D::Vector3 Position = G3D::Vector3::zero();
        float Orientation = 0.0f;
        G3D::Quat Rotation = G3D::Quat();
        float Scale = 1.0f;
    };

    class TestModelOwner : public GameObjectModelOwnerBase
    {
    public:
        explicit TestModelOwner(MutableModelState* state) : _state(state) { }

        bool IsSpawned() const override { return true; }
        uint32 GetDisplayId() const override { return _state->DisplayId; }
        uint32 GetPhaseMask() const override { return _state->PhaseMask; }
        G3D::Vector3 GetPosition() const override { return _state->Position; }
        float GetOrientation() const override { return _state->Orientation; }
        G3D::Quat GetRotation() const override { return _state->Rotation; }
        float GetScale() const override { return _state->Scale; }
        void DebugVisualizeCorner(G3D::Vector3 const& /*corner*/) const override { }

    private:
        MutableModelState* _state;
    };

    class GameObjectModelTest : public ::testing::Test
    {
    protected:
        void SetUp() override
        {
            std::string const testName = ::testing::UnitTest::GetInstance()->current_test_info()->name();
            _dataDir = std::filesystem::temp_directory_path() / ("ac_go_model_test_" + testName);
            _dataPath = _dataDir.generic_string() + "/";
            std::filesystem::create_directories(_dataDir / "vmaps");

            WriteTestModels();
            LoadGameObjectModelList(_dataPath);
        }

        void TearDown() override
        {
            std::filesystem::remove_all(_dataDir);
        }

        std::string const& DataPath() const { return _dataPath; }

    private:
        void WriteTestModels()
        {
            // Horizontal deck extending along +Y from 0 to 10 at z = 0
            std::vector<G3D::Vector3> deckVerts = {
                G3D::Vector3(-1.0f, 0.0f, 0.0f),
                G3D::Vector3(1.0f, 0.0f, 0.0f),
                G3D::Vector3(1.0f, 10.0f, 0.0f),
                G3D::Vector3(-1.0f, 10.0f, 0.0f)
            };
            std::vector<VMAP::MeshTriangle> deckTris = {
                VMAP::MeshTriangle(0, 1, 2),
                VMAP::MeshTriangle(0, 2, 3)
            };
            G3D::AABox const deckBound(G3D::Vector3(-1.0f, 0.0f, -0.1f), G3D::Vector3(1.0f, 10.0f, 0.1f));
            std::vector<VMAP::GroupModel> deckGroups = { VMAP::GroupModel(0, 0, deckBound) };
            deckGroups.front().setMeshData(deckVerts, deckTris);
            VMAP::WorldModel deckModel;
            deckModel.setGroupModels(deckGroups);
            ASSERT_TRUE(deckModel.writeFile(_dataPath + "vmaps/test_go_rot_deck.vmo"));

            // WMO with floor at z = -2, back wall up to z = 2 (for meshTree Z bounds), and flat liquid at z = 0
            std::vector<G3D::Vector3> wmoVerts = {
                G3D::Vector3(0.0f, 0.0f, -2.0f),
                G3D::Vector3(LIQUID_TILE_SIZE, 0.0f, -2.0f),
                G3D::Vector3(LIQUID_TILE_SIZE, LIQUID_TILE_SIZE, -2.0f),
                G3D::Vector3(0.0f, LIQUID_TILE_SIZE, -2.0f),
                G3D::Vector3(LIQUID_TILE_SIZE, LIQUID_TILE_SIZE, 2.0f),
                G3D::Vector3(0.0f, LIQUID_TILE_SIZE, 2.0f)
            };
            std::vector<VMAP::MeshTriangle> wmoTris = {
                VMAP::MeshTriangle(0, 1, 2),
                VMAP::MeshTriangle(0, 2, 3),
                VMAP::MeshTriangle(3, 2, 4),
                VMAP::MeshTriangle(3, 4, 5)
            };
            G3D::AABox const wmoBound(
                G3D::Vector3(0.0f, 0.0f, -2.0f),
                G3D::Vector3(LIQUID_TILE_SIZE, LIQUID_TILE_SIZE, 2.0f));
            std::vector<VMAP::GroupModel> wmoGroups = { VMAP::GroupModel(0x8, 1, wmoBound) };
            wmoGroups.front().setMeshData(wmoVerts, wmoTris);
            VMAP::WmoLiquid* liquid = new VMAP::WmoLiquid(1, 1, G3D::Vector3(0.0f, 0.0f, 0.0f), 1);
            float* heights = liquid->GetHeightStorage();
            for (int i = 0; i < 4; ++i)
                heights[i] = 0.0f;

            liquid->GetFlagsStorage()[0] = 0x00;
            wmoGroups.front().setLiquidData(liquid);
            VMAP::WorldModel wmoModel;
            wmoModel.setGroupModels(wmoGroups);
            ASSERT_TRUE(wmoModel.writeFile(_dataPath + "vmaps/test_go_rot_wmo.vmo"));

            std::ofstream list(_dataPath + "vmaps/" + VMAP::GAMEOBJECT_MODELS, std::ios::binary);
            list.write(VMAP::VMAP_MAGIC, 8);

            std::string const deckName = "test_go_rot_deck";
            WriteBinary(list, DECK_DISPLAY_ID);
            WriteBinary(list, uint8(0));
            WriteBinary(list, uint32(deckName.size()));
            list << deckName;
            WriteBinary(list, deckBound.low());
            WriteBinary(list, deckBound.high());

            std::string const wmoName = "test_go_rot_wmo";
            WriteBinary(list, LIQUID_WMO_DISPLAY_ID);
            WriteBinary(list, uint8(1));
            WriteBinary(list, uint32(wmoName.size()));
            list << wmoName;
            WriteBinary(list, wmoBound.low());
            WriteBinary(list, wmoBound.high());
        }

        std::filesystem::path _dataDir;
        std::string _dataPath;
    };
}

TEST_F(GameObjectModelTest, PitchedRotationMovesBoundsAndRaycast)
{
    // Rotate +Y up to +Z (90 degrees around X) while orientation stays 0
    MutableModelState state;
    state.Orientation = 0.0f;
    state.Rotation = G3D::Quat::fromAxisAngleRotation(G3D::Vector3::unitX(), static_cast<float>(G3D::pi()) * 0.5f);

    std::unique_ptr<GameObjectModel> model(
        GameObjectModel::Create(std::make_unique<TestModelOwner>(&state), DataPath()));
    ASSERT_NE(model, nullptr);

    EXPECT_NEAR(model->GetBounds().high().z, 10.0f, 1e-3f);

    float maxDist = 20.0f;
    G3D::Ray horizontalRay(G3D::Vector3(0.0f, -5.0f, 5.0f), G3D::Vector3(0.0f, 1.0f, 0.0f));
    EXPECT_TRUE(model->intersectRay(horizontalRay, maxDist, false, 1, VMAP::ModelIgnoreFlags::Nothing));
    EXPECT_NEAR(maxDist, 5.0f, 1e-3f);

    maxDist = 20.0f;
    G3D::Ray oldFlatRay(G3D::Vector3(0.0f, 5.0f, 2.0f), G3D::Vector3(0.0f, 0.0f, -1.0f));
    EXPECT_FALSE(model->intersectRay(oldFlatRay, maxDist, false, 1, VMAP::ModelIgnoreFlags::Nothing));
}

TEST_F(GameObjectModelTest, UpdatePositionRefreshesScaleAndRotation)
{
    MutableModelState state;
    state.Scale = 1.0f;
    state.Rotation = G3D::Quat();

    std::unique_ptr<GameObjectModel> model(
        GameObjectModel::Create(std::make_unique<TestModelOwner>(&state), DataPath()));
    ASSERT_NE(model, nullptr);

    // Double scale and pitch +Y up to +Z, so the deck now spans z in [0, 20]
    state.Scale = 2.0f;
    state.Rotation = G3D::Quat::fromAxisAngleRotation(G3D::Vector3::unitX(), static_cast<float>(G3D::pi()) * 0.5f);
    ASSERT_TRUE(model->UpdatePosition());

    EXPECT_NEAR(model->GetBounds().high().z, 20.0f, 1e-3f);

    float maxDist = 20.0f;
    G3D::Ray highRay(G3D::Vector3(0.0f, -5.0f, 15.0f), G3D::Vector3(0.0f, 1.0f, 0.0f));
    EXPECT_TRUE(model->intersectRay(highRay, maxDist, false, 1, VMAP::ModelIgnoreFlags::Nothing));
    EXPECT_NEAR(maxDist, 5.0f, 1e-3f);
}

TEST_F(GameObjectModelTest, TiltedWmoLiquidLevelUsesFullRotation)
{
    // Pitch -30 degrees around Y so model +X rises by sin(30 deg) = 0.5 per yard
    float const angle = -static_cast<float>(G3D::pi()) / 6.0f;
    MutableModelState state;
    state.DisplayId = LIQUID_WMO_DISPLAY_ID;
    state.Rotation = G3D::Quat::fromAxisAngleRotation(G3D::Vector3::unitY(), angle);

    std::unique_ptr<GameObjectModel> model(
        GameObjectModel::Create(std::make_unique<TestModelOwner>(&state), DataPath()));
    ASSERT_NE(model, nullptr);

    // Pick a point slightly above model (2, 1, 0) in tilted world space
    G3D::Matrix3 rot = state.Rotation.toRotationMatrix();
    G3D::Vector3 worldPoint = rot * G3D::Vector3(2.0f, 1.0f, 0.5f);

    VMAP::LocationInfo info;
    ASSERT_TRUE(model->GetLocationInfo(worldPoint, info, 1));
    ASSERT_NE(info.hitModel, nullptr);

    float liqHeight = 0.0f;
    ASSERT_TRUE(model->GetLiquidLevel(worldPoint, info, liqHeight));
    // The surface rises by tan(30 deg) for each yard along world X
    float const expected = worldPoint.x * std::tan(-angle);
    EXPECT_NEAR(liqHeight, expected, 1e-3f);

    // The height belongs to world X/Y: a higher point gives the same surface
    ASSERT_TRUE(model->GetLiquidLevel(worldPoint + G3D::Vector3(0.0f, 0.0f, 0.1f), info, liqHeight));
    EXPECT_NEAR(liqHeight, expected, 1e-3f);
}

TEST_F(GameObjectModelTest, CreateRejectsNonPositiveScale)
{
    MutableModelState state;
    state.Scale = 0.0f;
    std::unique_ptr<GameObjectModel> zeroModel(
        GameObjectModel::Create(std::make_unique<TestModelOwner>(&state), DataPath()));
    EXPECT_EQ(zeroModel, nullptr);

    state.Scale = -1.0f;
    std::unique_ptr<GameObjectModel> negModel(
        GameObjectModel::Create(std::make_unique<TestModelOwner>(&state), DataPath()));
    EXPECT_EQ(negModel, nullptr);
}

TEST_F(GameObjectModelTest, UpdatePositionIgnoresNonPositiveScale)
{
    MutableModelState state;
    state.Scale = 1.0f;
    state.Rotation = G3D::Quat();

    std::unique_ptr<GameObjectModel> model(
        GameObjectModel::Create(std::make_unique<TestModelOwner>(&state), DataPath()));
    ASSERT_NE(model, nullptr);

    state.Scale = 2.0f;
    ASSERT_TRUE(model->UpdatePosition());
    EXPECT_NEAR(model->GetBounds().high().y, 20.0f, 1e-3f);

    // Zero or negative scale at runtime must keep the last good scale
    state.Scale = 0.0f;
    ASSERT_TRUE(model->UpdatePosition());
    EXPECT_NEAR(model->GetBounds().high().y, 20.0f, 1e-3f);

    state.Scale = -1.0f;
    ASSERT_TRUE(model->UpdatePosition());
    EXPECT_NEAR(model->GetBounds().high().y, 20.0f, 1e-3f);

    float maxDist = 10.0f;
    G3D::Ray downRay(G3D::Vector3(0.0f, 15.0f, 2.0f), G3D::Vector3(0.0f, 0.0f, -1.0f));
    EXPECT_TRUE(model->intersectRay(downRay, maxDist, false, 1, VMAP::ModelIgnoreFlags::Nothing));
    EXPECT_NEAR(maxDist, 2.0f, 1e-3f);
}
