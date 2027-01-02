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

#include "Creature.h"
#include "GameObjectModel.h"
#include "GridDefines.h"
#include "GridTerrainData.h"
#include "IntegrationTestFixture.h"
#include "Map.h"
#include "StringFormat.h"
#include "TestCreature.h"
#include "VMapDefinitions.h"
#include "WorldMock.h"
#include "WorldModel.h"
#include <filesystem>
#include <fstream>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace
{
    constexpr float X = 100.0f;
    constexpr float Y = 100.0f;
    constexpr float GROUND = 0.0f;
    constexpr float FLOOR = 10.0f;
    constexpr float HOVER_HEIGHT = 3.0f;
    constexpr uint32 FLOOR_DISPLAY_ID = 4000000000u;

    class SizedCreature : public TestCreature
    {
    public:
        // Every liquid lookup for a unit reads its collision height, so the reads count them
        float GetCollisionHeight() const override
        {
            ++HeightReads;
            return 2.0f;
        }

        float GetCollisionWidth() const override { return 1.0f; }

        mutable uint32 HeightReads = 0;
    };

    class FloorOwner : public GameObjectModelOwnerBase
    {
    public:
        bool IsSpawned() const override { return true; }
        uint32 GetDisplayId() const override { return FLOOR_DISPLAY_ID; }
        uint32 GetPhaseMask() const override { return 1; }
        G3D::Vector3 GetPosition() const override { return { X, Y, FLOOR }; }
        float GetOrientation() const override { return 0.0f; }
        float GetScale() const override { return 1.0f; }
        void DebugVisualizeCorner(G3D::Vector3 const& /*corner*/) const override { }
    };

    template<typename T>
    void Write(std::ofstream& file, T const& value)
    {
        file.write(reinterpret_cast<char const*>(&value), sizeof(value));
    }
}

class AllowedPositionZTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        std::string const testName = UnitTest::GetInstance()->current_test_info()->name();
        _dataDir = std::filesystem::temp_directory_path() / ("ac_allowed_position_z_" + testName);
        _dataPath = _dataDir.generic_string() + "/";
        std::filesystem::create_directories(_dataDir / "maps");
        std::filesystem::create_directories(_dataDir / "vmaps");
        ON_CALL(*GetWorldMock(), GetDataPath()).WillByDefault(ReturnRef(_dataPath));

        TestUnit = std::make_unique<SizedCreature>();
        TestUnit->ForceInitValues(1, 1);
        TestUnit->SetTestMap(GetTestMap());
        TestUnit->SetPhase(1);
    }

    void TearDown() override
    {
        if (_floor)
            GetTestMap()->RemoveGameObjectModel(*_floor);

        _floor.reset();
        TestUnit.reset();
        IntegrationTestFixture::TearDown();
        std::filesystem::remove_all(_dataDir);
    }

    // Flat terrain at GROUND, with water over the whole grid when a level is given
    void WriteTerrain(std::optional<float> waterLevel = {})
    {
        map_fileheader header{};
        header.mapMagic = MapMagic.asUInt;
        header.versionMagic = MapVersionMagic;
        header.heightMapOffset = sizeof(map_fileheader);
        header.heightMapSize = sizeof(map_heightHeader);
        if (waterLevel)
        {
            header.liquidMapOffset = header.heightMapOffset + header.heightMapSize;
            header.liquidMapSize = sizeof(map_liquidHeader) +
                256 * (sizeof(map_liquidChunkHeader) + sizeof(map_liquidLayerHeader) + sizeof(float));
        }

        GridCoord const grid = Acore::ComputeGridCoord(X, Y);
        std::ofstream file(Acore::StringFormat("{}maps/000{:02}{:02}.map", _dataPath, grid.x_coord, grid.y_coord),
            std::ios::binary);
        Write(file, header);
        Write(file, map_heightHeader{ MapHeightMagic.asUInt, MAP_HEIGHT_NO_HEIGHT, GROUND, GROUND });
        if (waterLevel)
        {
            Write(file, map_liquidHeader{ MapLiquidMagic.asUInt, 256, 0 });
            for (uint16 chunkIdx = 0; chunkIdx < 256; ++chunkIdx)
            {
                Write(file, map_liquidChunkHeader{ 0, 0xFFFFFFFFFFFFFFFFuLL, chunkIdx, 1, 0 });
                Write(file, map_liquidLayerHeader{ 0xFFFFFFFFFFFFFFFFuLL, 0, MAP_LIQUID_TYPE_WATER,
                    MAP_LIQUID_LAYER_FLAT_HEIGHT, 0, 0, 8, 8 });
                Write(file, *waterLevel);
            }
        }
    }

    // A bridge deck: a gameobject model at FLOOR, above the terrain
    void AddFloor()
    {
        std::vector<G3D::Vector3> vertices = { { -10, -10, 0 }, { 10, -10, 0 }, { 10, 10, 0 }, { -10, 10, 0 } };
        std::vector<VMAP::MeshTriangle> triangles = { { 0, 1, 2 }, { 0, 2, 3 } };
        G3D::AABox const bound({ -10, -10, -1 }, { 10, 10, 0 });
        std::vector<VMAP::GroupModel> groups = { VMAP::GroupModel(0, 0, bound) };
        groups.front().setMeshData(vertices, triangles);
        VMAP::WorldModel model;
        model.setGroupModels(groups);
        ASSERT_TRUE(model.writeFile(_dataPath + "vmaps/test_floor.vmo"));

        std::string const name = "test_floor";
        std::ofstream list(_dataPath + "vmaps/" + VMAP::GAMEOBJECT_MODELS, std::ios::binary);
        list.write(VMAP::VMAP_MAGIC, 8);
        Write(list, FLOOR_DISPLAY_ID);
        Write(list, uint8(0));
        Write(list, uint32(name.size()));
        list << name;
        Write(list, bound.low());
        Write(list, bound.high());
        list.close();
        LoadGameObjectModelList(_dataPath);

        _floor.reset(GameObjectModel::Create(std::make_unique<FloorOwner>(), _dataPath));
        ASSERT_TRUE(_floor);
        GetTestMap()->InsertGameObjectModel(*_floor);
    }

    void Hover()
    {
        TestUnit->AddUnitMovementFlag(MOVEMENTFLAG_HOVER);
        TestUnit->SetFloatValue(UNIT_FIELD_HOVERHEIGHT, HOVER_HEIGHT);
    }

    float AllowedZ(float z, float* groundZ = nullptr)
    {
        TestUnit->UpdateAllowedPositionZ(X, Y, z, groundZ);
        return z;
    }

    std::unique_ptr<SizedCreature> TestUnit;

private:
    std::filesystem::path _dataDir;
    std::string _dataPath;
    std::unique_ptr<GameObjectModel> _floor;
};

TEST_F(AllowedPositionZTest, DryLandKeepsUnitOnTheGround)
{
    WriteTerrain();
    float groundZ = 0.0f;

    EXPECT_FLOAT_EQ(AllowedZ(5.0f, &groundZ), GROUND);
    EXPECT_FLOAT_EQ(groundZ, GROUND);
    EXPECT_FLOAT_EQ(AllowedZ(-1.0f), GROUND);
}

TEST_F(AllowedPositionZTest, DryLandKeepsHoveringUnitAtItsHoverHeight)
{
    WriteTerrain();
    Hover();
    float groundZ = 0.0f;

    EXPECT_FLOAT_EQ(AllowedZ(10.0f, &groundZ), GROUND + HOVER_HEIGHT);
    EXPECT_FLOAT_EQ(groundZ, GROUND + HOVER_HEIGHT);
    EXPECT_FLOAT_EQ(AllowedZ(GROUND), GROUND + HOVER_HEIGHT);
}

TEST_F(AllowedPositionZTest, DryLandAsksForLiquidOnce)
{
    WriteTerrain();

    AllowedZ(5.0f);

    EXPECT_EQ(TestUnit->HeightReads, 1u);
}

TEST_F(AllowedPositionZTest, WaterKeepsUnitBetweenTheBottomAndSwimDepth)
{
    constexpr float level = 5.0f;
    WriteTerrain(level);
    float const swimZ = level - TestUnit->GetMinHeightInWater();
    float groundZ = 1.0f;

    EXPECT_FLOAT_EQ(AllowedZ(10.0f, &groundZ), swimZ);
    EXPECT_FLOAT_EQ(groundZ, GROUND);
    EXPECT_FLOAT_EQ(AllowedZ(1.0f), 1.0f);
    EXPECT_FLOAT_EQ(AllowedZ(-1.0f), GROUND);
}

TEST_F(AllowedPositionZTest, WaterKeepsHoveringUnitAtSwimDepth)
{
    constexpr float level = 5.0f;
    WriteTerrain(level);
    Hover();

    EXPECT_FLOAT_EQ(AllowedZ(10.0f), level - TestUnit->GetMinHeightInWater());
}

TEST_F(AllowedPositionZTest, FloorAboveWaterKeepsUnitOnTheFloor)
{
    WriteTerrain(FLOOR - 1.0f);
    AddFloor();

    EXPECT_FLOAT_EQ(AllowedZ(15.0f), FLOOR);
}

TEST_F(AllowedPositionZTest, FloorJustAboveWaterKeepsHoveringUnitOnTheFloor)
{
    WriteTerrain(FLOOR - 1.0f);
    AddFloor();
    Hover();
    float groundZ = 0.0f;

    EXPECT_FLOAT_EQ(AllowedZ(15.0f, &groundZ), FLOOR);
    EXPECT_FLOAT_EQ(groundZ, FLOOR);
}

TEST_F(AllowedPositionZTest, WaterBarelyUnderTheFloorDoesNotSinkUnitBelowIt)
{
    // within the 0.1 yard that counts as walking on water, so the water level is below the floor
    WriteTerrain(FLOOR - 0.05f);
    AddFloor();

    EXPECT_FLOAT_EQ(AllowedZ(15.0f), FLOOR);
}
