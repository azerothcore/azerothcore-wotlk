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
#include "MapTree.h"
#include "ModelIgnoreFlags.h"
#include "ModelInstance.h"
#include "Random.h"
#include "TileAssembler.h"
#include "VMapDefinitions.h"
#include "gtest/gtest.h"
#include <G3D/AABox.h>
#include <G3D/Vector3.h>
#include <array>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>
#include <system_error>

namespace
{
    constexpr float GLOBAL_WMO_OFFSET = 533.33333f * 32.0f;

    struct TempDirGuard
    {
        std::filesystem::path Root;
        std::filesystem::path Src;
        std::filesystem::path Dst;

        explicit TempDirGuard(char const* suffix)
        {
            Root = std::filesystem::temp_directory_path() /
                ("ac_static_map_tree_test_" + std::string(suffix) + "_" + std::to_string(rand32()));
            Src = Root / "src";
            Dst = Root / "dst";
            std::filesystem::create_directories(Src);
            std::filesystem::create_directories(Dst);
        }

        ~TempDirGuard()
        {
            std::error_code ec;
            std::filesystem::remove_all(Root, ec);
        }
    };

    template <typename T>
    void WriteValue(std::ofstream& out, T const& value)
    {
        out.write(reinterpret_cast<char const*>(&value), sizeof(T));
    }

    bool WriteRawWallModel(std::filesystem::path const& path)
    {
        std::ofstream out(path, std::ios::binary);
        if (!out)
            return false;

        uint32 const nVectors = 8;
        uint32 const nGroups = 1;
        uint32 const rootWmoId = 0;
        uint32 const mogpFlags = 0;
        uint32 const groupWmoId = 0;
        G3D::Vector3 const boundLow(-0.1f, -2.0f, -2.0f);
        G3D::Vector3 const boundHigh(0.1f, 2.0f, 2.0f);
        uint32 const liquidFlags = 0;

        out.write(VMAP::RAW_VMAP_MAGIC, 8);
        WriteValue(out, nVectors);
        WriteValue(out, nGroups);
        WriteValue(out, rootWmoId);

        WriteValue(out, mogpFlags);
        WriteValue(out, groupWmoId);
        WriteValue(out, boundLow);
        WriteValue(out, boundHigh);
        WriteValue(out, liquidFlags);

        int const grpSize = sizeof(uint32);
        uint32 const branches = 0;
        out.write("GRP ", 4);
        WriteValue(out, grpSize);
        WriteValue(out, branches);

        std::array<uint16, 12> const indices = { 0, 1, 2, 0, 2, 3, 4, 5, 6, 4, 6, 7 };
        int const indxSize = static_cast<int>(sizeof(uint32) + indices.size() * sizeof(uint16));
        uint32 const nIndices = static_cast<uint32>(indices.size());
        out.write("INDX", 4);
        WriteValue(out, indxSize);
        WriteValue(out, nIndices);
        out.write(reinterpret_cast<char const*>(indices.data()),
            static_cast<std::streamsize>(indices.size() * sizeof(uint16)));

        std::array<float, 24> const verts = {
            -0.1f, -2.0f, -2.0f,
            -0.1f,  2.0f, -2.0f,
            -0.1f,  2.0f,  2.0f,
            -0.1f, -2.0f,  2.0f,
             0.1f, -2.0f, -2.0f,
             0.1f,  2.0f, -2.0f,
             0.1f,  2.0f,  2.0f,
             0.1f, -2.0f,  2.0f
        };
        int const vertSize = static_cast<int>(sizeof(uint32) + verts.size() * sizeof(float));
        out.write("VERT", 4);
        WriteValue(out, vertSize);
        WriteValue(out, nVectors);
        out.write(reinterpret_cast<char const*>(verts.data()),
            static_cast<std::streamsize>(verts.size() * sizeof(float)));

        return out.good();
    }

    bool WriteDirBinSpawn(FILE* f, uint32 mapId, uint32 tileX, uint32 tileY, VMAP::ModelSpawn const& spawn)
    {
        if (std::fwrite(&mapId, sizeof(uint32), 1, f) != 1)
            return false;

        if (std::fwrite(&tileX, sizeof(uint32), 1, f) != 1)
            return false;

        if (std::fwrite(&tileY, sizeof(uint32), 1, f) != 1)
            return false;

        return VMAP::ModelSpawn::writeToFile(f, spawn);
    }

    VMAP::ModelSpawn MakeGlobalWmoSpawn(uint32 id, G3D::Vector3 const& pos, std::string const& name)
    {
        VMAP::ModelSpawn spawn;
        spawn.flags = VMAP::MOD_WORLDSPAWN | VMAP::MOD_HAS_BOUND;
        spawn.adtId = 0;
        spawn.ID = id;
        spawn.iPos = pos;
        spawn.iRot = G3D::Vector3::zero();
        spawn.iScale = 1.0f;
        spawn.iBound = G3D::AABox(G3D::Vector3(-0.1f, -2.0f, -2.0f), G3D::Vector3(0.1f, 2.0f, 2.0f));
        spawn.name = name;
        return spawn;
    }

    VMAP::ModelSpawn MakeGlobalDoodadSpawn(uint32 id, G3D::Vector3 const& pos, std::string const& name)
    {
        VMAP::ModelSpawn spawn;
        spawn.flags = VMAP::MOD_M2 | VMAP::MOD_WORLDSPAWN;
        spawn.adtId = 0;
        spawn.ID = id;
        spawn.iPos = pos;
        spawn.iRot = G3D::Vector3::zero();
        spawn.iScale = 1.0f;
        spawn.name = name;
        return spawn;
    }
}

TEST(StaticMapTreeTest, NonTiledMapLoadsAllGlobalSpawns)
{
    TempDirGuard dir("all_global");

    std::string const wmoName = "non_tiled_global_wmo.wmo";
    std::string const doodad1Name = "non_tiled_global_doodad_1.m2";
    std::string const doodad2Name = "non_tiled_global_doodad_2.m2";
    ASSERT_TRUE(WriteRawWallModel(dir.Src / wmoName));
    ASSERT_TRUE(WriteRawWallModel(dir.Src / doodad1Name));
    ASSERT_TRUE(WriteRawWallModel(dir.Src / doodad2Name));

    uint32 const mapId = 998;
    FILE* dirBin = std::fopen((dir.Src / "dir_bin").string().c_str(), "wb");
    ASSERT_NE(dirBin, nullptr);
    ASSERT_TRUE(WriteDirBinSpawn(dirBin, mapId, 65, 65,
        MakeGlobalWmoSpawn(1, G3D::Vector3(GLOBAL_WMO_OFFSET, GLOBAL_WMO_OFFSET, 0.0f), wmoName)));
    ASSERT_TRUE(WriteDirBinSpawn(dirBin, mapId, 65, 65,
        MakeGlobalDoodadSpawn(2, G3D::Vector3(GLOBAL_WMO_OFFSET + 20.0f, GLOBAL_WMO_OFFSET, 0.0f), doodad1Name)));
    ASSERT_TRUE(WriteDirBinSpawn(dirBin, mapId, 65, 65,
        MakeGlobalDoodadSpawn(3, G3D::Vector3(GLOBAL_WMO_OFFSET + 40.0f, GLOBAL_WMO_OFFSET, 0.0f), doodad2Name)));
    std::fclose(dirBin);

    VMAP::TileAssembler assembler(dir.Src.string(), dir.Dst.string());
    ASSERT_TRUE(assembler.convertWorld2());

    VMAP::StaticMapTree tree(mapId, dir.Dst.string());
    ASSERT_TRUE(tree.InitMap("998.vmtree"));
    ASSERT_FALSE(tree.isTiled());

    VMAP::ModelInstance* models = nullptr;
    uint32 count = 0;
    tree.GetModelInstances(models, count);
    ASSERT_EQ(count, 3u);
    ASSERT_NE(models, nullptr);
    for (uint32 i = 0; i < count; ++i)
        EXPECT_NE(models[i].getWorldModel(), nullptr);

    EXPECT_FALSE(tree.isInLineOfSight(
        G3D::Vector3(GLOBAL_WMO_OFFSET - 5.0f, GLOBAL_WMO_OFFSET, 0.0f),
        G3D::Vector3(GLOBAL_WMO_OFFSET + 5.0f, GLOBAL_WMO_OFFSET, 0.0f),
        VMAP::ModelIgnoreFlags::Nothing));
    EXPECT_FALSE(tree.isInLineOfSight(
        G3D::Vector3(GLOBAL_WMO_OFFSET + 15.0f, GLOBAL_WMO_OFFSET, 0.0f),
        G3D::Vector3(GLOBAL_WMO_OFFSET + 25.0f, GLOBAL_WMO_OFFSET, 0.0f),
        VMAP::ModelIgnoreFlags::Nothing));
    EXPECT_FALSE(tree.isInLineOfSight(
        G3D::Vector3(GLOBAL_WMO_OFFSET + 35.0f, GLOBAL_WMO_OFFSET, 0.0f),
        G3D::Vector3(GLOBAL_WMO_OFFSET + 45.0f, GLOBAL_WMO_OFFSET, 0.0f),
        VMAP::ModelIgnoreFlags::Nothing));
    EXPECT_TRUE(tree.isInLineOfSight(
        G3D::Vector3(GLOBAL_WMO_OFFSET + 8.0f, GLOBAL_WMO_OFFSET, 0.0f),
        G3D::Vector3(GLOBAL_WMO_OFFSET + 12.0f, GLOBAL_WMO_OFFSET, 0.0f),
        VMAP::ModelIgnoreFlags::Nothing));
}

TEST(StaticMapTreeTest, NonTiledMapPreservesTreeOrderForUnsortedSpawnIds)
{
    TempDirGuard dir("unsorted_ids");

    std::string const modelA = "non_tiled_unsorted_a.m2";
    std::string const modelB = "non_tiled_unsorted_b.m2";
    ASSERT_TRUE(WriteRawWallModel(dir.Src / modelA));
    ASSERT_TRUE(WriteRawWallModel(dir.Src / modelB));

    uint32 const mapId = 999;
    FILE* dirBin = std::fopen((dir.Src / "dir_bin").string().c_str(), "wb");
    ASSERT_NE(dirBin, nullptr);
    ASSERT_TRUE(WriteDirBinSpawn(dirBin, mapId, 65, 65,
        MakeGlobalDoodadSpawn(20, G3D::Vector3(GLOBAL_WMO_OFFSET + 30.0f, GLOBAL_WMO_OFFSET, 0.0f), modelB)));
    ASSERT_TRUE(WriteDirBinSpawn(dirBin, mapId, 65, 65,
        MakeGlobalDoodadSpawn(10, G3D::Vector3(GLOBAL_WMO_OFFSET, GLOBAL_WMO_OFFSET, 0.0f), modelA)));
    std::fclose(dirBin);

    VMAP::TileAssembler assembler(dir.Src.string(), dir.Dst.string());
    ASSERT_TRUE(assembler.convertWorld2());

    VMAP::StaticMapTree tree(mapId, dir.Dst.string());
    ASSERT_TRUE(tree.InitMap("999.vmtree"));

    VMAP::ModelInstance* models = nullptr;
    uint32 count = 0;
    tree.GetModelInstances(models, count);
    ASSERT_EQ(count, 2u);
    ASSERT_NE(models, nullptr);
    EXPECT_EQ(models[0].ID, 10u);
    EXPECT_EQ(models[1].ID, 20u);

    EXPECT_FALSE(tree.isInLineOfSight(
        G3D::Vector3(GLOBAL_WMO_OFFSET - 5.0f, GLOBAL_WMO_OFFSET, 0.0f),
        G3D::Vector3(GLOBAL_WMO_OFFSET + 5.0f, GLOBAL_WMO_OFFSET, 0.0f),
        VMAP::ModelIgnoreFlags::Nothing));
    EXPECT_FALSE(tree.isInLineOfSight(
        G3D::Vector3(GLOBAL_WMO_OFFSET + 25.0f, GLOBAL_WMO_OFFSET, 0.0f),
        G3D::Vector3(GLOBAL_WMO_OFFSET + 35.0f, GLOBAL_WMO_OFFSET, 0.0f),
        VMAP::ModelIgnoreFlags::Nothing));
}

TEST(StaticMapTreeTest, NonTiledMapLoadsOtherSpawnsWhenDoodadIsMissing)
{
    TempDirGuard dir("missing_doodad");

    std::string const wmoName = "non_tiled_missing_wmo.wmo";
    std::string const missingName = "non_tiled_missing_doodad_1.m2";
    std::string const doodadName = "non_tiled_missing_doodad_2.m2";
    ASSERT_TRUE(WriteRawWallModel(dir.Src / wmoName));
    ASSERT_TRUE(WriteRawWallModel(dir.Src / missingName));
    ASSERT_TRUE(WriteRawWallModel(dir.Src / doodadName));

    uint32 const mapId = 997;
    FILE* dirBin = std::fopen((dir.Src / "dir_bin").string().c_str(), "wb");
    ASSERT_NE(dirBin, nullptr);
    ASSERT_TRUE(WriteDirBinSpawn(dirBin, mapId, 65, 65,
        MakeGlobalWmoSpawn(1, G3D::Vector3(GLOBAL_WMO_OFFSET, GLOBAL_WMO_OFFSET, 0.0f), wmoName)));
    ASSERT_TRUE(WriteDirBinSpawn(dirBin, mapId, 65, 65,
        MakeGlobalDoodadSpawn(2, G3D::Vector3(GLOBAL_WMO_OFFSET + 20.0f, GLOBAL_WMO_OFFSET, 0.0f), missingName)));
    ASSERT_TRUE(WriteDirBinSpawn(dirBin, mapId, 65, 65,
        MakeGlobalDoodadSpawn(3, G3D::Vector3(GLOBAL_WMO_OFFSET + 40.0f, GLOBAL_WMO_OFFSET, 0.0f), doodadName)));
    std::fclose(dirBin);

    VMAP::TileAssembler assembler(dir.Src.string(), dir.Dst.string());
    ASSERT_TRUE(assembler.convertWorld2());
    ASSERT_TRUE(std::filesystem::remove(dir.Dst / (missingName + ".vmo")));

    VMAP::StaticMapTree tree(mapId, dir.Dst.string());
    ASSERT_TRUE(tree.InitMap("997.vmtree"));

    EXPECT_FALSE(tree.isInLineOfSight(
        G3D::Vector3(GLOBAL_WMO_OFFSET + 35.0f, GLOBAL_WMO_OFFSET, 0.0f),
        G3D::Vector3(GLOBAL_WMO_OFFSET + 45.0f, GLOBAL_WMO_OFFSET, 0.0f),
        VMAP::ModelIgnoreFlags::Nothing));
}
