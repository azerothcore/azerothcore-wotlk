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

// Game headers before IntegrationTestFixture.h (which pulls in using namespace testing).
#include "CinematicMgr.h"
#include "DBCStores.h"
#include "DBCStructure.h"
#include "Define.h"
#include "M2Stores.h"
#include "M2Structure.h"
#include "Object.h"
#include "ObjectDefines.h"
#include "ObjectVisibilityContainer.h"
#include "Player.h"
#include "Position.h"
#include "IntegrationTestFixture.h"
#include "TestCreature.h"
#include "TestMap.h"
#include "TestPlayer.h"
#include "gtest/gtest.h"
#include <G3D/Vector3.h>
#include <array>
#include <filesystem>
#include <fstream>
#include <string>
#include <system_error>

namespace
{
    constexpr uint32 TEST_SEQUENCE_ID = 9901;
    constexpr uint32 TEST_CAMERA_ID = 9902;
    constexpr char TEST_CAMERA_MODEL[] = "test_cinematic_sight.mdx";
    constexpr char TEST_CAMERA_M2[] = "test_cinematic_sight.m2";

    constexpr float PLAYER_X = 100.0f;
    constexpr float PLAYER_Y = 200.0f;
    constexpr float PLAYER_Z = 10.0f;

    constexpr float CAMERA_X = -150.0f;
    constexpr float CAMERA_Y = -350.0f;
    constexpr float CAMERA_Z = 15.0f;

    constexpr float FAR_CREATURE_X = 1000.0f;
    constexpr float FAR_CREATURE_Y = 1000.0f;
    constexpr float FAR_CREATURE_Z = 10.0f;

    template<typename T>
    void WriteBinary(std::ofstream& file, T const& value)
    {
        file.write(reinterpret_cast<char const*>(&value), sizeof(value));
    }

    void WriteSyntheticCameraM2(std::filesystem::path const& path)
    {
        uint32 const ofsCamera = static_cast<uint32>(sizeof(M2Header));
        uint32 const ofsPosTsArray = ofsCamera + static_cast<uint32>(sizeof(M2Camera));
        uint32 const ofsPosValArray = ofsPosTsArray + static_cast<uint32>(sizeof(M2Array));
        uint32 const ofsTimestamps = ofsPosValArray + static_cast<uint32>(sizeof(M2Array));
        uint32 const ofsPositions = ofsTimestamps + static_cast<uint32>(sizeof(uint32) * 2);

        M2Header header{};
        header.Magic[0] = 'M';
        header.Magic[1] = 'D';
        header.Magic[2] = '2';
        header.Magic[3] = '0';
        header.nCameras = 1;
        header.ofsCameras = ofsCamera;

        M2Camera camera{};
        camera.positions.timestamps.number = 1;
        camera.positions.timestamps.offset_elements = ofsPosTsArray;
        camera.positions.values.number = 1;
        camera.positions.values.offset_elements = ofsPosValArray;

        M2Array posTsArray{};
        posTsArray.number = 2;
        posTsArray.offset_elements = ofsTimestamps;

        M2Array posValArray{};
        posValArray.number = 2;
        posValArray.offset_elements = ofsPositions;

        std::array<uint32, 2> timestamps = { 0, 60000 };
        std::array<M2SplineKey<G3D::Vector3>, 2> positions{};
        positions[0].p0 = G3D::Vector3(0.0f, 0.0f, 0.0f);
        positions[1].p0 = G3D::Vector3(10.0f, 0.0f, 0.0f);

        std::ofstream file(path, std::ios::binary | std::ios::trunc);
        WriteBinary(file, header);
        WriteBinary(file, camera);
        WriteBinary(file, posTsArray);
        WriteBinary(file, posValArray);
        WriteBinary(file, timestamps);
        WriteBinary(file, positions);
    }

    class CinematicSightTest : public IntegrationTestFixture
    {
    protected:
        void SetUp() override
        {
            IntegrationTestFixture::SetUp();

            GetTestMap()->SetVisibilityRange(DEFAULT_VISIBILITY_DISTANCE);

            TempDir = std::filesystem::temp_directory_path() / "ac_cinematic_sight_test";
            std::filesystem::create_directories(TempDir);
            WriteSyntheticCameraM2(TempDir / TEST_CAMERA_M2);

            auto* camEntry = new CinematicCameraEntry{};
            camEntry->ID = TEST_CAMERA_ID;
            camEntry->Model = TEST_CAMERA_MODEL;
            camEntry->Origin.X = CAMERA_X;
            camEntry->Origin.Y = CAMERA_Y;
            camEntry->Origin.Z = CAMERA_Z;
            camEntry->OriginFacing = 0.0f;
            sCinematicCameraStore.SetEntry(TEST_CAMERA_ID, camEntry);

            auto* seqEntry = new CinematicSequencesEntry{};
            seqEntry->Id = TEST_SEQUENCE_ID;
            seqEntry->cinematicCamera = TEST_CAMERA_ID;
            sCinematicSequencesStore.SetEntry(TEST_SEQUENCE_ID, seqEntry);

            std::string const dataPath = TempDir.string() + "/";
            LoadM2Cameras(dataPath);
            ASSERT_NE(GetFlyByCameras(TEST_CAMERA_ID), nullptr);

            Tester = CreateTestPlayer();
            Tester->Relocate(PLAYER_X, PLAYER_Y, PLAYER_Z);
        }

        void TearDown() override
        {
            GetTestMap()->UnloadAll();

            sCinematicSequencesStore.SetEntry(TEST_SEQUENCE_ID, nullptr);
            sCinematicCameraStore.SetEntry(TEST_CAMERA_ID, nullptr);
            LoadM2Cameras("");

            std::error_code ec;
            std::filesystem::remove_all(TempDir, ec);

            IntegrationTestFixture::TearDown();
        }

        std::filesystem::path TempDir;
        TestPlayer* Tester = nullptr;
    };
}

// cppcheck-suppress syntaxError
TEST_F(CinematicSightTest, LeavingMapEndsActiveCinematicAndRestoresSightPosition)
{
    Tester->GetCinematicMgr().StartCinematic(TEST_SEQUENCE_ID);
    Tester->GetCinematicMgr().StartCinematicCamera();

    ASSERT_TRUE(Tester->GetCinematicMgr().IsOnCinematic());
    ASSERT_EQ(Tester->GetCinematicMgr().GetActiveCinematicCamera(), TEST_CAMERA_ID);
    ASSERT_FLOAT_EQ(Tester->GetSightPosition().GetPositionX(), CAMERA_X);
    ASSERT_FLOAT_EQ(Tester->GetSightPosition().GetPositionY(), CAMERA_Y);
    ASSERT_FLOAT_EQ(Tester->GetSightPosition().GetPositionZ(), CAMERA_Z);

    Tester->Player::RemoveFromWorld();

    EXPECT_FALSE(Tester->GetCinematicMgr().IsOnCinematic());
    EXPECT_EQ(Tester->GetCinematicMgr().GetActiveCinematicCamera(), 0u);
    EXPECT_FLOAT_EQ(Tester->GetSightPosition().GetPositionX(), PLAYER_X);
    EXPECT_FLOAT_EQ(Tester->GetSightPosition().GetPositionY(), PLAYER_Y);
    EXPECT_FLOAT_EQ(Tester->GetSightPosition().GetPositionZ(), PLAYER_Z);
}

TEST_F(CinematicSightTest, LeavingMapBeforeCameraStartsClearsPendingCinematic)
{
    Tester->GetCinematicMgr().StartCinematic(TEST_SEQUENCE_ID);

    ASSERT_EQ(Tester->GetCinematicMgr().GetActiveCinematicCamera(), TEST_CAMERA_ID);
    ASSERT_FALSE(Tester->GetCinematicMgr().IsOnCinematic());

    Tester->Player::RemoveFromWorld();

    EXPECT_EQ(Tester->GetCinematicMgr().GetActiveCinematicCamera(), 0u);

    Tester->AddToWorld();
    Tester->GetCinematicMgr().StartCinematicCamera();

    EXPECT_FALSE(Tester->GetCinematicMgr().IsOnCinematic());
    EXPECT_FLOAT_EQ(Tester->GetSightPosition().GetPositionX(), PLAYER_X);
    EXPECT_FLOAT_EQ(Tester->GetSightPosition().GetPositionY(), PLAYER_Y);
    EXPECT_FLOAT_EQ(Tester->GetSightPosition().GetPositionZ(), PLAYER_Z);
}

TEST_F(CinematicSightTest, EndCinematicOffWorldDoesNotUpdateVisibility)
{
    TestCreature* farCreature = CreateTestCreature(100, 50001, TEST_FACTION_HOSTILE_TO_ALL);
    farCreature->Relocate(FAR_CREATURE_X, FAR_CREATURE_Y, FAR_CREATURE_Z);

    Tester->GetCinematicMgr().StartCinematic(TEST_SEQUENCE_ID);
    Tester->GetCinematicMgr().StartCinematicCamera();
    Tester->GetObjectVisibilityContainer().LinkWorldObjectVisibility(farCreature);

    ASSERT_TRUE(Tester->GetCinematicMgr().IsOnCinematic());
    ASSERT_TRUE(Tester->HaveAtClient(farCreature));

    Tester->Object::RemoveFromWorld();
    ASSERT_FALSE(Tester->IsInWorld());

    Tester->GetCinematicMgr().EndCinematic();

    EXPECT_FALSE(Tester->GetCinematicMgr().IsOnCinematic());
    EXPECT_EQ(Tester->GetCinematicMgr().GetActiveCinematicCamera(), 0u);
    EXPECT_TRUE(Tester->HaveAtClient(farCreature));

    if (Tester->HaveAtClient(farCreature))
        Tester->GetObjectVisibilityContainer().UnlinkWorldObjectVisibility(farCreature);
}
