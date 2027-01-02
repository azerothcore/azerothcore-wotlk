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
#include "DBCStores.h"
#include "GameObjectModel.h"
#include "GridDefines.h"
#include "GridTerrainData.h"
#include "GridTerrainLoader.h"
#include "Map.h"
#include "ModelInstance.h"
#include "MovementGenerator.h"
#include "MoveSpline.h"
#include "MoveSplineInit.h"
#include "Opcodes.h"
#include "ScriptDefines/MovementHandlerScript.h"
#include "ScriptDefines/PlayerScript.h"
#include "ScriptDefines/ServerScript.h"
#include "ScriptMgr.h"
#include "StringFormat.h"
#include "VMapDefinitions.h"
#include "VMapFactory.h"
#include "VMapMgr2.h"
#include "WorldModel.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include "gtest/gtest.h"
#include <algorithm>
#include <atomic>
#include <bit>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace
{
    constexpr uint32 TEST_NATIVE_DISPLAY_A = 99401;
    constexpr uint32 TEST_NATIVE_DISPLAY_B = 99402;
    constexpr uint32 TEST_MORPH_DISPLAY = 99403;
    constexpr uint32 TEST_MOUNT_DISPLAY = 99404;
    constexpr uint32 TEST_CREATURE_ENTRY = 99410;
    constexpr uint16 TEST_AREA_OUTDOOR = 59420;
    constexpr uint32 TEST_LIQUID_BASE_WATER = 1;
    constexpr uint32 TEST_LIQUID_OVERRIDE_SLIME = 4;
    constexpr uint32 TEST_LIQUID_TYPE_WATER = 0;
    constexpr uint32 TEST_LIQUID_TYPE_SLIME = 3;
    constexpr uint32 TEST_FLOOR_GO_DISPLAY = 4000000401u;

    struct SavedTestDbcEntries
    {
        std::vector<std::pair<uint32, std::optional<CreatureModelDataEntry>>> Models;
        std::vector<std::pair<uint32, std::optional<CreatureDisplayInfoEntry>>> Displays;
        std::vector<std::pair<uint32, std::optional<LiquidTypeEntry>>> LiquidTypes;
        std::optional<AreaTableEntry> OutdoorArea;
    };

    SavedTestDbcEntries gSavedDbcEntries;

    void InstallTestDbcEntries()
    {
        gSavedDbcEntries = {};

        auto addModelAndDisplay = [](uint32 id, float modelScale, float colWidth, float colHeight, float mountHeight, float displayScale)
        {
            if (CreatureModelDataEntry const* prev = sCreatureModelDataStore.LookupEntry(id))
                gSavedDbcEntries.Models.emplace_back(id, *prev);
            else
                gSavedDbcEntries.Models.emplace_back(id, std::nullopt);

            auto* model = new CreatureModelDataEntry{};
            model->Id = id;
            model->Scale = modelScale;
            model->CollisionWidth = colWidth;
            model->CollisionHeight = colHeight;
            model->MountHeight = mountHeight;
            sCreatureModelDataStore.SetEntry(id, model);

            if (CreatureDisplayInfoEntry const* prev = sCreatureDisplayInfoStore.LookupEntry(id))
                gSavedDbcEntries.Displays.emplace_back(id, *prev);
            else
                gSavedDbcEntries.Displays.emplace_back(id, std::nullopt);

            auto* display = new CreatureDisplayInfoEntry{};
            display->Displayid = id;
            display->ModelId = id;
            display->scale = displayScale;
            sCreatureDisplayInfoStore.SetEntry(id, display);
        };

        addModelAndDisplay(TEST_NATIVE_DISPLAY_A, 1.0f, 1.2f, 2.0f, 0.0f, 1.0f);
        addModelAndDisplay(TEST_NATIVE_DISPLAY_B, 1.5f, 2.4f, 3.5f, 0.0f, 1.2f);
        addModelAndDisplay(TEST_MORPH_DISPLAY, 0.8f, 0.7f, 1.1f, 0.0f, 0.9f);
        addModelAndDisplay(TEST_MOUNT_DISPLAY, 1.0f, 3.0f, 2.5f, 2.2f, 1.1f);

        auto addLiquidType = [](uint32 id, uint32 type)
        {
            if (LiquidTypeEntry const* prev = sLiquidTypeStore.LookupEntry(id))
                gSavedDbcEntries.LiquidTypes.emplace_back(id, *prev);
            else
                gSavedDbcEntries.LiquidTypes.emplace_back(id, std::nullopt);

            auto* entry = new LiquidTypeEntry{};
            entry->Id = id;
            entry->Type = type;
            sLiquidTypeStore.SetEntry(id, entry);
        };

        addLiquidType(TEST_LIQUID_BASE_WATER, TEST_LIQUID_TYPE_WATER);
        addLiquidType(TEST_LIQUID_OVERRIDE_SLIME, TEST_LIQUID_TYPE_SLIME);

        if (AreaTableEntry const* prev = sAreaTableStore.LookupEntry(TEST_AREA_OUTDOOR))
            gSavedDbcEntries.OutdoorArea = *prev;

        auto* area = new AreaTableEntry{};
        area->ID = TEST_AREA_OUTDOOR;
        area->zone = 0;
        area->flags = AREA_FLAG_OUTSIDE;
        area->LiquidTypeOverride[TEST_LIQUID_TYPE_WATER] = TEST_LIQUID_OVERRIDE_SLIME;
        sAreaTableStore.SetEntry(TEST_AREA_OUTDOOR, area);
    }

    void RestoreTestDbcEntries()
    {
        for (auto const& [id, prev] : gSavedDbcEntries.Displays)
            sCreatureDisplayInfoStore.SetEntry(id, prev ? new CreatureDisplayInfoEntry(*prev) : nullptr);

        for (auto const& [id, prev] : gSavedDbcEntries.Models)
            sCreatureModelDataStore.SetEntry(id, prev ? new CreatureModelDataEntry(*prev) : nullptr);

        for (auto const& [id, prev] : gSavedDbcEntries.LiquidTypes)
            sLiquidTypeStore.SetEntry(id, prev ? new LiquidTypeEntry(*prev) : nullptr);

        sAreaTableStore.SetEntry(TEST_AREA_OUTDOOR,
            gSavedDbcEntries.OutdoorArea ? new AreaTableEntry(*gSavedDbcEntries.OutdoorArea) : nullptr);

        gSavedDbcEntries = {};
    }

    float ComputeExpectedCollisionHeight(Unit const* unit)
    {
        float const scaleMod = unit->IsPlayer() ? std::max(unit->GetObjectScale(), 1.0f) : unit->GetObjectScale();
        CreatureDisplayInfoEntry const* displayInfo = sCreatureDisplayInfoStore.AssertEntry(unit->GetNativeDisplayId());
        CreatureModelDataEntry const* modelData = sCreatureModelDataStore.AssertEntry(displayInfo->ModelId);
        float collisionHeight = modelData->CollisionHeight;

        if (unit->IsMounted())
        {
            if (CreatureDisplayInfoEntry const* mountDisplayInfo = sCreatureDisplayInfoStore.LookupEntry(unit->GetUInt32Value(UNIT_FIELD_MOUNTDISPLAYID)))
                if (CreatureModelDataEntry const* mountModelData = sCreatureModelDataStore.LookupEntry(mountDisplayInfo->ModelId))
                {
                    float const seatHeight = mountModelData->MountHeight * mountDisplayInfo->scale;
                    collisionHeight = std::max(seatHeight + collisionHeight * 0.5f, collisionHeight);
                }
        }

        collisionHeight *= scaleMod * modelData->Scale * displayInfo->scale;
        return collisionHeight == 0.0f ? DEFAULT_COLLISION_HEIGHT * scaleMod : collisionHeight;
    }

    float ComputeExpectedCollisionWidth(Unit const* unit)
    {
        if (unit->IsPlayer())
            return unit->GetObjectSize();

        float const scaleMod = unit->GetObjectScale();
        float const objectSize = unit->GetObjectSize();
        float const defaultSize = DEFAULT_WORLD_OBJECT_SIZE * scaleMod;

        CreatureDisplayInfoEntry const* displayInfo = sCreatureDisplayInfoStore.AssertEntry(unit->GetNativeDisplayId());
        CreatureModelDataEntry const* modelData = sCreatureModelDataStore.AssertEntry(displayInfo->ModelId);

        if (unit->IsMounted())
        {
            if (CreatureDisplayInfoEntry const* mountDisplayInfo = sCreatureDisplayInfoStore.LookupEntry(unit->GetUInt32Value(UNIT_FIELD_MOUNTDISPLAYID)))
                if (CreatureModelDataEntry const* mountModelData = sCreatureModelDataStore.LookupEntry(mountDisplayInfo->ModelId))
                    if (G3D::fuzzyGt(mountModelData->CollisionWidth, modelData->CollisionWidth))
                        modelData = mountModelData;
        }

        float const collisionWidth = scaleMod * modelData->CollisionWidth * modelData->Scale * displayInfo->scale * 2.0f;
        return G3D::fuzzyGt(collisionWidth, 0.0f) && (G3D::fuzzyEq(objectSize, defaultSize) || unit->IsMounted()) ? collisionWidth : objectSize;
    }

    class CountingPlayer : public TestPlayer
    {
    public:
        using TestPlayer::TestPlayer;

        void ProcessPositionDataChanged(PositionFullTerrainStatus const& data) override
        {
            ++PositionDataUpdateCount;
            TestPlayer::ProcessPositionDataChanged(data);
        }

        uint32 PositionDataUpdateCount = 0;
    };

    class CountingCreature : public TestCreature
    {
    public:
        void ProcessPositionDataChanged(PositionFullTerrainStatus const& data) override
        {
            ++PositionDataUpdateCount;
            TestCreature::ProcessPositionDataChanged(data);
        }

        uint32 PositionDataUpdateCount = 0;
    };

    class AreaExploreProbeScript : public PlayerScript
    {
    public:
        AreaExploreProbeScript() : PlayerScript("RelocationVmapTrimAreaExploreProbe", { PLAYERHOOK_CAN_AREA_EXPLORE_AND_OUTDOOR }) { }

        bool OnPlayerCanAreaExploreAndOutdoor(Player* player) override
        {
            if (Target && player == Target)
                ++CallCount;

            return true;
        }

        static void Watch(Player* player)
        {
            if (!Instance)
                Instance = new AreaExploreProbeScript();

            Target = player;
            CallCount = 0;
        }

        static void Clear()
        {
            Target = nullptr;
            CallCount = 0;
        }

        inline static AreaExploreProbeScript* Instance = nullptr;
        inline static Player* Target = nullptr;
        inline static uint32 CallCount = 0;
    };

    class MoveHookProbeScript : public MovementHandlerScript
    {
    public:
        MoveHookProbeScript() : MovementHandlerScript("RelocationVmapTrimMoveHookProbe", { MOVEMENTHOOK_ON_PLAYER_MOVE }) { }

        void OnPlayerMove(Player* player, MovementInfo movementInfo, uint32 opcode) override
        {
            if (!Active || (Target && player != Target))
                return;

            ++CallCount;
            LastOpcode = opcode;
            LastPos = movementInfo.pos;
        }

        static void Watch(Player* player)
        {
            if (!Instance)
                Instance = new MoveHookProbeScript();

            Target = player;
            Active = true;
            CallCount = 0;
            LastOpcode = 0;
        }

        static void Clear()
        {
            Active = false;
            Target = nullptr;
            CallCount = 0;
            LastOpcode = 0;
        }

        inline static MoveHookProbeScript* Instance = nullptr;
        inline static Player* Target = nullptr;
        inline static bool Active = false;
        inline static uint32 CallCount = 0;
        inline static uint32 LastOpcode = 0;
        inline static Position LastPos;
    };

    class PacketCaptureScript : public ServerScript
    {
    public:
        PacketCaptureScript() : ServerScript("RelocationVmapTrimPacketCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

        void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
        {
            if (!WatchedOpcode || packet.GetOpcode() != WatchedOpcode)
                return;

            Receivers.push_back(session->GetPlayer());
        }

        static void Watch(uint16 opcode)
        {
            if (!Instance)
                Instance = new PacketCaptureScript();

            WatchedOpcode = opcode;
            Receivers.clear();
        }

        static void Clear()
        {
            WatchedOpcode = 0;
            Receivers.clear();
        }

        inline static PacketCaptureScript* Instance = nullptr;
        inline static uint16 WatchedOpcode = 0;
        inline static std::vector<Player*> Receivers;
    };

    template <typename T>
    void WritePod(std::ofstream& out, T const& value)
    {
        out.write(reinterpret_cast<char const*>(&value), sizeof(T));
    }

    class TestDynamicWmoOwner : public GameObjectModelOwnerBase
    {
    public:
        TestDynamicWmoOwner(G3D::Vector3 pos, uint32 phaseMask) : _pos(pos), _phaseMask(phaseMask) { }

        bool IsSpawned() const override { return true; }
        uint32 GetDisplayId() const override { return TEST_FLOOR_GO_DISPLAY; }
        uint32 GetPhaseMask() const override { return _phaseMask; }
        G3D::Vector3 GetPosition() const override { return _pos; }
        float GetOrientation() const override { return 0.0f; }
        float GetScale() const override { return 1.0f; }
        void DebugVisualizeCorner(G3D::Vector3 const& /*corner*/) const override { }

    private:
        G3D::Vector3 _pos;
        uint32 _phaseMask;
    };

    class RelocationVmapTrimTest : public IntegrationTestFixture
    {
    protected:
        static void SetUpTestSuite()
        {
            ScriptRegistry<MovementHandlerScript>::InitEnabledHooksIfNeeded(MOVEMENTHOOK_END);
            ScriptRegistry<PlayerScript>::InitEnabledHooksIfNeeded(PLAYERHOOK_END);
            ScriptRegistry<ServerScript>::InitEnabledHooksIfNeeded(SERVERHOOK_END);
            if (!sMovementGeneratorRegistry->HasItem(IDLE_MOTION_TYPE))
                (new IdleMovementFactory())->RegisterSelf();

            InstallTestDbcEntries();
        }

        static void TearDownTestSuite()
        {
            RestoreTestDbcEntries();
        }

        void SetUp() override
        {
            IntegrationTestFixture::SetUp();

            static std::atomic<uint64> nextDataDirId{0};
            _dataDir = std::filesystem::temp_directory_path() /
                Acore::StringFormat("ac_relocation_vmap_trim_{}", ++nextDataDirId);
            std::filesystem::create_directories(_dataDir / "maps");
            std::filesystem::create_directories(_dataDir / "vmaps");
            _dataPath = _dataDir.string() + "/";
            ON_CALL(*GetWorldMock(), GetDataPath()).WillByDefault(ReturnRef(_dataPath));
            GridTerrainLoader::ResetTileCache();
        }

        void TearDown() override
        {
            AreaExploreProbeScript::Clear();
            MoveHookProbeScript::Clear();
            PacketCaptureScript::Clear();

            for (auto* creature : _countingCreatures)
            {
                if (creature->IsInGrid())
                    creature->RemoveFromGrid();

                if (creature->IsInWorld())
                    creature->RemoveFromWorld();

                delete creature;
            }
            _countingCreatures.clear();

            for (auto* player : _countingPlayers)
            {
                player->GetObjectVisibilityContainer().CleanVisibilityReferences();
                if (player->IsInGrid())
                    player->RemoveFromGrid();

                if (player->IsInWorld())
                    player->RemoveFromWorld();
            }
            _countingPlayers.clear();

            if (_dynModel)
            {
                GetTestMap()->RemoveGameObjectModel(*_dynModel);
                _dynModel.reset();
            }

            IntegrationTestFixture::TearDown();
            GridTerrainLoader::ResetTileCache();
            std::error_code ec;
            std::filesystem::remove_all(_dataDir, ec);
        }

        CountingPlayer* CreateCountingPlayer(ObjectGuid::LowType guidLow, std::string const& name, float x, float y, float z, float o)
        {
            auto* session = new WorldSession(guidLow, std::string(name), 0, nullptr, SEC_PLAYER,
                EXPANSION_WRATH_OF_THE_LICH_KING, 0, LOCALE_enUS, 0, false, false, 0);
            session->InitRBACDataForTest();

            auto* player = new CountingPlayer(session);
            player->ForceInitValues(guidLow);
            player->SetNativeDisplayId(TEST_NATIVE_DISPLAY_A);
            player->SetDisplayId(TEST_NATIVE_DISPLAY_A);
            player->SetObjectScale(1.0f);
            player->SetPhaseMask(1, false);
            player->Relocate(x, y, z, o);
            session->SetPlayer(player);
            player->SetSession(session);
            player->SetMap(GetTestMap());
            player->AddToWorld();
            player->GetObjectVisibilityContainer().InitForPlayer();
            player->UpdatePositionData();
            player->PositionDataUpdateCount = 0;
            _countingPlayers.push_back(player);
            return player;
        }

        CountingCreature* CreateCountingCreature(ObjectGuid::LowType guidLow, float x, float y, float z, float o)
        {
            auto* creature = new CountingCreature();
            creature->ForceInitValues(guidLow, TEST_CREATURE_ENTRY);
            creature->SetNativeDisplayId(TEST_NATIVE_DISPLAY_A);
            creature->SetDisplayId(TEST_NATIVE_DISPLAY_A);
            creature->SetObjectScale(1.0f);
            creature->SetFloatValue(UNIT_FIELD_COMBATREACH, DEFAULT_WORLD_OBJECT_SIZE);
            creature->SetTestMap(GetTestMap());
            creature->SetInWorld(false);
            creature->SetAlive(true);
            creature->SetPhase(1);
            creature->SetFaction(TEST_FACTION_HOSTILE_TO_ALL);
            creature->SetLevel(80);
            creature->SetMaxHealth(10000);
            creature->SetHealth(10000);
            creature->InitializeThreatManager();
            creature->Relocate(x, y, z, o);
            GetTestMap()->AddToMap<Creature>(creature);
            creature->SetInWorld(true);
            creature->UpdatePositionData();
            creature->PositionDataUpdateCount = 0;
            _countingCreatures.push_back(creature);
            return creature;
        }

        void WriteFlatTerrain(float x, float y, float groundZ, uint16 areaId, std::optional<float> waterLevel, uint8 liquidFlags = MAP_LIQUID_TYPE_WATER)
        {
            map_fileheader header{};
            header.mapMagic = MapMagic.asUInt;
            header.versionMagic = MapVersionMagic;
            header.areaMapOffset = sizeof(map_fileheader);
            header.areaMapSize = sizeof(map_areaHeader);
            header.heightMapOffset = header.areaMapOffset + header.areaMapSize;
            header.heightMapSize = sizeof(map_heightHeader);
            if (waterLevel)
            {
                header.liquidMapOffset = header.heightMapOffset + header.heightMapSize;
                header.liquidMapSize = sizeof(map_liquidHeader) +
                    256 * (sizeof(map_liquidChunkHeader) + sizeof(map_liquidLayerHeader) + sizeof(float));
            }

            GridCoord const grid = Acore::ComputeGridCoord(x, y);
            std::ofstream file(Acore::StringFormat("{}maps/000{:02}{:02}.map", _dataPath, grid.x_coord, grid.y_coord), std::ios::binary);
            WritePod(file, header);

            map_areaHeader areaHeader{};
            areaHeader.fourcc = MapAreaMagic.asUInt;
            areaHeader.flags = MAP_AREA_NO_AREA;
            areaHeader.gridArea = areaId;
            WritePod(file, areaHeader);

            map_heightHeader heightHeader{ MapHeightMagic.asUInt, MAP_HEIGHT_NO_HEIGHT, groundZ, groundZ };
            WritePod(file, heightHeader);

            if (waterLevel)
            {
                map_liquidHeader liquidHeader{ MapLiquidMagic.asUInt, 256, 0 };
                WritePod(file, liquidHeader);
                for (uint16 chunkIdx = 0; chunkIdx < 256; ++chunkIdx)
                {
                    map_liquidChunkHeader chunkHeader{ 0, 0xFFFFFFFFFFFFFFFFuLL, chunkIdx, 1, 0 };
                    map_liquidLayerHeader layerHeader{ 0xFFFFFFFFFFFFFFFFuLL, 0, liquidFlags,
                        MAP_LIQUID_LAYER_FLAT_HEIGHT, 0, 0, 8, 8 };
                    WritePod(file, chunkHeader);
                    WritePod(file, layerHeader);
                    WritePod(file, *waterLevel);
                }
            }

            file.close();
            GridTerrainLoader::ResetTileCache();
        }

        void InsertDynamicFloor(float x, float y, float floorZ, uint32 phaseMask)
        {
            std::vector<G3D::Vector3> vertices = { { -10, -10, 0 }, { 10, -10, 0 }, { 10, 10, 0 }, { -10, 10, 0 } };
            std::vector<VMAP::MeshTriangle> triangles = { { 0, 1, 2 }, { 0, 2, 3 } };
            G3D::AABox const bound({ -10, -10, -1 }, { 10, 10, 10 });
            std::vector<VMAP::GroupModel> groups = { VMAP::GroupModel(0x2000, 0, bound) };
            groups.front().setMeshData(vertices, triangles);
            VMAP::WorldModel model;
            model.setGroupModels(groups);
            ASSERT_TRUE(model.writeFile(_dataPath + "vmaps/test_reloc_wmo.vmo"));

            std::string const name = "test_reloc_wmo";
            std::ofstream list(_dataPath + "vmaps/" + VMAP::GAMEOBJECT_MODELS, std::ios::binary);
            list.write(VMAP::VMAP_MAGIC, 8);
            WritePod(list, TEST_FLOOR_GO_DISPLAY);
            WritePod(list, uint8(0));
            WritePod(list, uint32(name.size()));
            list << name;
            WritePod(list, bound.low());
            WritePod(list, bound.high());
            list.close();
            LoadGameObjectModelList(_dataPath);

            _dynModel.reset(GameObjectModel::Create(std::make_unique<TestDynamicWmoOwner>(G3D::Vector3(x, y, floorZ), phaseMask), _dataPath));
            ASSERT_TRUE(_dynModel);
            GetTestMap()->InsertGameObjectModel(*_dynModel);
        }

        void WriteStaticWmoWithLiquidFiles(float x, float y, float floorZ, float liquidLevel, uint32 liquidType, uint32 mogpFlags)
        {
            std::vector<G3D::Vector3> vertices = {
                { -10, -10, 0 }, { 10, -10, 0 }, { 10, 10, 0 }, { -10, 10, 0 },
                { -10, -10, 10 }, { 10, -10, 10 }, { 10, 10, 10 }, { -10, 10, 10 }
            };
            std::vector<VMAP::MeshTriangle> triangles = {
                { 0, 1, 2 }, { 0, 2, 3 }, // floor
                { 4, 6, 5 }, { 4, 7, 6 }  // ceiling
            };
            G3D::AABox const localBound({ -10, -10, -1 }, { 10, 10, 10 });
            std::vector<VMAP::GroupModel> groups = { VMAP::GroupModel(mogpFlags, 0, localBound) };
            groups.front().setMeshData(vertices, triangles);

            float const relLiquidLevel = liquidLevel - floorZ;
            auto* wmoLiquid = new VMAP::WmoLiquid(4, 4, G3D::Vector3(-10.0f, -10.0f, relLiquidLevel), liquidType);
            float* heights = wmoLiquid->GetHeightStorage();
            for (uint32 i = 0; i < 5 * 5; ++i)
                heights[i] = relLiquidLevel;

            uint8* flags = wmoLiquid->GetFlagsStorage();
            for (uint32 i = 0; i < 4 * 4; ++i)
                flags[i] = 0;

            groups.front().setLiquidData(wmoLiquid);

            VMAP::WorldModel model;
            model.setRootWmoID(1);
            model.setGroupModels(groups);
            std::string const vmoName = "test_static_liquid_wmo";
            ASSERT_TRUE(model.writeFile(_dataPath + "vmaps/" + vmoName + ".vmo"));

            G3D::Vector3 const internalPos = VMAP::VMapMgr2::convertPositionToInternalRep(x, y, floorZ);
            VMAP::ModelSpawn spawn;
            spawn.flags = VMAP::MOD_HAS_BOUND;
            spawn.adtId = 0;
            spawn.ID = 1;
            spawn.iPos = internalPos;
            spawn.iRot = G3D::Vector3(0.0f, 0.0f, 0.0f);
            spawn.iScale = 1.0f;
            spawn.iBound = G3D::AABox(internalPos + localBound.low(), internalPos + localBound.high());
            spawn.name = vmoName;

            std::vector<VMAP::ModelSpawn> spawns = { spawn };
            auto boundsFunc = [](VMAP::ModelSpawn const& s, G3D::AABox& out) { out = s.iBound; };
            BIH bih;
            bih.build(spawns, boundsFunc);

            std::string const treePath = _dataPath + "vmaps/000.vmtree";
            FILE* wf = std::fopen(treePath.c_str(), "wb");
            ASSERT_NE(wf, nullptr);
            ASSERT_EQ(std::fwrite(VMAP::VMAP_MAGIC, 1, 8, wf), 8u);
            char const tiled = 0;
            ASSERT_EQ(std::fwrite(&tiled, 1, 1, wf), 1u);
            ASSERT_EQ(std::fwrite("NODE", 1, 4, wf), 4u);
            ASSERT_TRUE(bih.writeToFile(wf));
            ASSERT_EQ(std::fwrite("GOBJ", 1, 4, wf), 4u);
            ASSERT_TRUE(VMAP::ModelSpawn::writeToFile(wf, spawn));
            std::fclose(wf);
        }

        static WorldPacket BuildMovementPacket(uint16 opcode, Unit const* mover, Position const& pos, uint32 flags = 0, uint32 timeMs = 1000)
        {
            WorldPacket pkt(opcode, 64);
            pkt << mover->GetPackGUID();
            pkt << uint32(flags);
            pkt << uint16(0);
            pkt << uint32(timeMs);
            pkt << pos.GetPositionX();
            pkt << pos.GetPositionY();
            pkt << pos.GetPositionZ();
            pkt << pos.GetOrientation();
            pkt << uint32(0); // fallTime
            return pkt;
        }

        std::filesystem::path _dataDir;
        std::string _dataPath;
        std::vector<CountingPlayer*> _countingPlayers;
        std::vector<CountingCreature*> _countingCreatures;
        std::unique_ptr<GameObjectModel> _dynModel;
    };
}

TEST_F(RelocationVmapTrimTest, CollisionCacheParityAndInvalidationAcrossAllMutationPaths)
{
    CountingCreature* creature = CreateCountingCreature(100, 100.0f, 100.0f, 0.0f, 0.0f);
    CountingPlayer* player = CreateCountingPlayer(101, "CollisionPlayer", 100.0f, 100.0f, 0.0f, 0.0f);

    auto assertParity = [](Unit* unit)
    {
        float const cachedH1 = unit->GetCollisionHeight();
        float const cachedH2 = unit->GetCollisionHeight();
        float const cachedW1 = unit->GetCollisionWidth();
        float const cachedW2 = unit->GetCollisionWidth();
        EXPECT_FLOAT_EQ(cachedH1, cachedH2);
        EXPECT_FLOAT_EQ(cachedW1, cachedW2);
        EXPECT_FLOAT_EQ(cachedH1, ComputeExpectedCollisionHeight(unit));
        EXPECT_FLOAT_EQ(cachedW1, ComputeExpectedCollisionWidth(unit));

        unit->InvalidateCollisionCache();
        EXPECT_FLOAT_EQ(cachedH1, unit->GetCollisionHeight());
        EXPECT_FLOAT_EQ(cachedW1, unit->GetCollisionWidth());
    };

    assertParity(creature);
    assertParity(player);

    // 1. SetObjectScale (including player < 1.0 clamp and creature arbitrary scale)
    creature->SetObjectScale(1.75f);
    assertParity(creature);
    creature->SetObjectScale(0.5f);
    assertParity(creature);

    player->SetObjectScale(0.6f);
    assertParity(player);
    player->SetObjectScale(1.8f);
    assertParity(player);

    // 2. Direct SetFloatValue on OBJECT_FIELD_SCALE_X and UNIT_FIELD_COMBATREACH (read by GetObjectSize())
    creature->SetFloatValue(OBJECT_FIELD_SCALE_X, 2.25f);
    assertParity(creature);
    float const widthBeforeReach = creature->GetCollisionWidth();
    creature->SetFloatValue(UNIT_FIELD_COMBATREACH, 4.5f);
    EXPECT_FLOAT_EQ(creature->GetCollisionWidth(), 4.5f);
    EXPECT_NE(creature->GetCollisionWidth(), widthBeforeReach);
    assertParity(creature);
    creature->SetFloatValue(UNIT_FIELD_COMBATREACH, DEFAULT_WORLD_OBJECT_SIZE * creature->GetObjectScale());
    assertParity(creature);

    // 2b. Raw integer writes (e.g. .debug setvalue) to OBJECT_FIELD_SCALE_X and UNIT_FIELD_COMBATREACH
    float const heightBeforeRawScale = creature->GetCollisionHeight();
    creature->SetUInt32Value(OBJECT_FIELD_SCALE_X, std::bit_cast<uint32>(1.5f));
    EXPECT_NE(creature->GetCollisionHeight(), heightBeforeRawScale);
    assertParity(creature);
    float const widthBeforeRawReach = creature->GetCollisionWidth();
    creature->SetUInt32Value(UNIT_FIELD_COMBATREACH, std::bit_cast<uint32>(5.25f));
    EXPECT_FLOAT_EQ(creature->GetCollisionWidth(), 5.25f);
    EXPECT_NE(creature->GetCollisionWidth(), widthBeforeRawReach);
    assertParity(creature);
    creature->UpdateUInt32Value(UNIT_FIELD_COMBATREACH, std::bit_cast<uint32>(DEFAULT_WORLD_OBJECT_SIZE * creature->GetObjectScale()));
    assertParity(creature);

    // 3. SetNativeDisplayId and direct SetUInt32Value/SetInt32Value on UNIT_FIELD_NATIVEDISPLAYID
    creature->SetNativeDisplayId(TEST_NATIVE_DISPLAY_B);
    assertParity(creature);
    creature->SetUInt32Value(UNIT_FIELD_NATIVEDISPLAYID, TEST_NATIVE_DISPLAY_A);
    assertParity(creature);
    creature->SetInt32Value(UNIT_FIELD_NATIVEDISPLAYID, static_cast<int32>(TEST_NATIVE_DISPLAY_B));
    assertParity(creature);

    // 4. Mount / dismount via UNIT_FIELD_MOUNTDISPLAYID and UNIT_FLAG_MOUNT (SetFlag/RemoveFlag/SetUInt32Value/UpdateUInt32Value)
    creature->SetNativeDisplayId(TEST_NATIVE_DISPLAY_A);
    creature->SetObjectScale(1.0f);
    creature->SetFloatValue(UNIT_FIELD_COMBATREACH, DEFAULT_WORLD_OBJECT_SIZE);
    float const unmountedCreatureH = creature->GetCollisionHeight();
    float const unmountedCreatureW = creature->GetCollisionWidth();

    creature->SetUInt32Value(UNIT_FIELD_MOUNTDISPLAYID, TEST_MOUNT_DISPLAY);
    assertParity(creature);
    // Toggling UNIT_FLAG_MOUNT alone (without changing mount display ID) must invalidate both caches.
    creature->SetUnitFlag(UNIT_FLAG_MOUNT);
    EXPECT_GT(creature->GetCollisionHeight(), unmountedCreatureH);
    EXPECT_GT(creature->GetCollisionWidth(), unmountedCreatureW);
    assertParity(creature);
    creature->RemoveUnitFlag(UNIT_FLAG_MOUNT);
    EXPECT_FLOAT_EQ(creature->GetCollisionHeight(), unmountedCreatureH);
    EXPECT_FLOAT_EQ(creature->GetCollisionWidth(), unmountedCreatureW);
    assertParity(creature);

    // Toggling UNIT_FLAG_MOUNT via SetUInt32Value / UpdateUInt32Value must also invalidate.
    creature->SetUInt32Value(UNIT_FIELD_FLAGS, UNIT_FLAG_MOUNT);
    EXPECT_GT(creature->GetCollisionHeight(), unmountedCreatureH);
    assertParity(creature);
    creature->UpdateUInt32Value(UNIT_FIELD_FLAGS, 0);
    EXPECT_FLOAT_EQ(creature->GetCollisionHeight(), unmountedCreatureH);
    assertParity(creature);
    creature->UpdateUInt32Value(UNIT_FIELD_MOUNTDISPLAYID, 0);
    assertParity(creature);

    float const unmountedPlayerH = player->GetCollisionHeight();
    player->SetUInt32Value(UNIT_FIELD_MOUNTDISPLAYID, TEST_MOUNT_DISPLAY);
    player->SetUnitFlag(UNIT_FLAG_MOUNT);
    EXPECT_GT(player->GetCollisionHeight(), unmountedPlayerH);
    assertParity(player);
    player->RemoveUnitFlag(UNIT_FLAG_MOUNT);
    player->SetUInt32Value(UNIT_FIELD_MOUNTDISPLAYID, 0);
    EXPECT_FLOAT_EQ(player->GetCollisionHeight(), unmountedPlayerH);
    assertParity(player);

    // 5. Morph / demorph / shapeshift paths (SetDisplayId with displayScale, DeMorph, direct UNIT_FIELD_DISPLAYID)
    creature->SetDisplayId(TEST_MORPH_DISPLAY, 1.35f);
    assertParity(creature);
    creature->SetUInt32Value(UNIT_FIELD_DISPLAYID, TEST_NATIVE_DISPLAY_A);
    assertParity(creature);
    creature->DeMorph();
    assertParity(creature);
}

TEST_F(RelocationVmapTrimTest, PlayerRelocationPureRotationSkipsTerrainAndRefreshesOnXyzOrPhaseChange)
{
    WriteFlatTerrain(100.0f, 100.0f, 0.0f, TEST_AREA_OUTDOOR, std::nullopt);
    CountingPlayer* player = CreateCountingPlayer(201, "RotPlayer", 100.0f, 100.0f, 0.0f, 0.5f);
    AreaExploreProbeScript::Watch(player);

    // Pure rotation via Map::PlayerRelocation skips UpdatePositionData() but updates orientation.
    GetTestMap()->PlayerRelocation(player, 100.0f, 100.0f, 0.0f, 2.1f);
    EXPECT_FLOAT_EQ(player->GetOrientation(), 2.1f);
    EXPECT_EQ(player->PositionDataUpdateCount, 0u);

    // Pure rotation via Player::UpdatePosition skips CheckAreaExploreAndOutdoor().
    EXPECT_TRUE(player->UpdatePosition(100.0f, 100.0f, 0.0f, 3.0f, false));
    EXPECT_FLOAT_EQ(player->GetOrientation(), 3.0f);
    EXPECT_EQ(player->PositionDataUpdateCount, 0u);
    EXPECT_EQ(AreaExploreProbeScript::CallCount, 0u);

    // Phase change must not eagerly force a pending terrain derive during SetPhaseMask,
    // yet a subsequent pure-rotation PlayerRelocation still refreshes terrain data.
    player->SetPhaseMask(2, false);
    EXPECT_FALSE(player->IsPositionDataUpdatePending());
    EXPECT_EQ(player->GetLastPositionDataPhaseMask(), 1u);
    GetTestMap()->PlayerRelocation(player, 100.0f, 100.0f, 0.0f, 1.2f);
    EXPECT_EQ(player->PositionDataUpdateCount, 1u);
    EXPECT_EQ(player->GetLastPositionDataPhaseMask(), 2u);

    // Phase change followed by pure-rotation Player::UpdatePosition refreshes both terrain and exploration.
    player->SetPhaseMask(4, false);
    EXPECT_TRUE(player->UpdatePosition(100.0f, 100.0f, 0.0f, 1.8f, false));
    EXPECT_EQ(player->PositionDataUpdateCount, 2u);
    EXPECT_EQ(player->GetLastPositionDataPhaseMask(), 4u);
    EXPECT_EQ(AreaExploreProbeScript::CallCount, 1u);

    // XYZ translation via PlayerRelocation triggers UpdatePositionData().
    GetTestMap()->PlayerRelocation(player, 101.5f, 100.0f, 0.0f, 1.2f);
    EXPECT_EQ(player->PositionDataUpdateCount, 3u);

    // XYZ translation via Player::UpdatePosition triggers both UpdatePositionData() and CheckAreaExploreAndOutdoor().
    EXPECT_TRUE(player->UpdatePosition(103.0f, 100.0f, 0.0f, 1.2f, false));
    EXPECT_EQ(player->PositionDataUpdateCount, 4u);
    EXPECT_EQ(AreaExploreProbeScript::CallCount, 2u);
}

TEST_F(RelocationVmapTrimTest, HandleMovementOpcodesZeroObserverSkipAndControlledMoverParity)
{
    WriteFlatTerrain(100.0f, 100.0f, 0.0f, TEST_AREA_OUTDOOR, std::nullopt);
    CountingPlayer* mover = CreateCountingPlayer(301, "SoloMover", 100.0f, 100.0f, 0.0f, 0.0f);
    CountingPlayer* observer = CreateCountingPlayer(302, "Observer", 105.0f, 100.0f, 0.0f, 0.0f);
    CountingCreature* charmedMob = CreateCountingCreature(303, 102.0f, 100.0f, 0.0f, 0.0f);

    PacketCaptureScript::Watch(MSG_MOVE_HEARTBEAT);
    MoveHookProbeScript::Watch(mover);

    // 1. Solo mover with zero visible players: movement still applies and hook fires, but 0 broadcast packets are sent.
    WorldPacket pkt1 = BuildMovementPacket(MSG_MOVE_HEARTBEAT, mover, Position(101.0f, 100.0f, 0.0f, 1.0f), 0, 1000);
    mover->GetSession()->HandleMovementOpcodes(pkt1);
    EXPECT_FLOAT_EQ(mover->GetPositionX(), 101.0f);
    EXPECT_EQ(MoveHookProbeScript::CallCount, 1u);
    EXPECT_EQ(MoveHookProbeScript::LastOpcode, static_cast<uint32>(MSG_MOVE_HEARTBEAT));
    EXPECT_TRUE(PacketCaptureScript::Receivers.empty());

    // 2. Observer links visibility to mover: broadcast reaches observer.
    observer->GetObjectVisibilityContainer().LinkWorldObjectVisibility(mover);
    WorldPacket pkt2 = BuildMovementPacket(MSG_MOVE_HEARTBEAT, mover, Position(102.0f, 100.0f, 0.0f, 1.5f), 0, 1100);
    mover->GetSession()->HandleMovementOpcodes(pkt2);
    ASSERT_EQ(PacketCaptureScript::Receivers.size(), 1u);
    EXPECT_EQ(PacketCaptureScript::Receivers[0], observer);

    // 3. Player controlling a creature with only the controller observing: 0 broadcasts sent.
    observer->GetObjectVisibilityContainer().UnlinkWorldObjectVisibility(mover);
    PacketCaptureScript::Receivers.clear();
    mover->m_mover = charmedMob;
    mover->GetObjectVisibilityContainer().LinkWorldObjectVisibility(charmedMob);
    WorldPacket pkt3 = BuildMovementPacket(MSG_MOVE_HEARTBEAT, charmedMob, Position(103.0f, 100.0f, 0.0f, 0.5f), 0, 1200);
    mover->GetSession()->HandleMovementOpcodes(pkt3);
    EXPECT_FLOAT_EQ(charmedMob->GetPositionX(), 103.0f);
    EXPECT_TRUE(PacketCaptureScript::Receivers.empty());

    // Add a second observer to the controlled creature: observer receives broadcast (controller still skipped).
    observer->GetObjectVisibilityContainer().LinkWorldObjectVisibility(charmedMob);
    WorldPacket pkt4 = BuildMovementPacket(MSG_MOVE_HEARTBEAT, charmedMob, Position(104.0f, 100.0f, 0.0f, 0.5f), 0, 1300);
    mover->GetSession()->HandleMovementOpcodes(pkt4);
    ASSERT_EQ(PacketCaptureScript::Receivers.size(), 1u);
    EXPECT_EQ(PacketCaptureScript::Receivers[0], observer);

    mover->GetObjectVisibilityContainer().UnlinkWorldObjectVisibility(charmedMob);
    observer->GetObjectVisibilityContainer().UnlinkWorldObjectVisibility(charmedMob);

    // 4. Mind Control (mover is another Player != _player, 0 third-party observers): victim player MUST receive packet.
    PacketCaptureScript::Receivers.clear();
    mover->m_mover = observer;
    WorldPacket pkt5 = BuildMovementPacket(MSG_MOVE_HEARTBEAT, observer, Position(106.0f, 100.0f, 0.0f, 0.2f), 0, 1400);
    mover->GetSession()->HandleMovementOpcodes(pkt5);
    ASSERT_EQ(PacketCaptureScript::Receivers.size(), 1u);
    EXPECT_EQ(PacketCaptureScript::Receivers[0], observer);

    mover->m_mover = mover;
}

TEST_F(RelocationVmapTrimTest, CreatureRelocationDistanceThrottleVsCellArrivalAndLargeMove)
{
    WriteFlatTerrain(100.0f, 100.0f, 0.0f, TEST_AREA_OUTDOOR, std::nullopt);
    CountingCreature* creature = CreateCountingCreature(401, 100.0f, 100.0f, 0.0f, 0.0f);
    CountingPlayer* enemy = CreateCountingPlayer(402, "Enemy", 110.0f, 100.0f, 0.0f, 0.0f);

    // Put creature into combat and launch an active spline so !movespline->Finalized().
    creature->SetInCombatWith(enemy);
    ASSERT_TRUE(creature->IsInCombat());

    Movement::MoveSplineInit init(creature);
    init.MoveTo(105.0f, 100.0f, 0.0f, false);
    init.Launch();
    ASSERT_FALSE(creature->movespline->Finalized());
    creature->PositionDataUpdateCount = 0;

    // 1. Pure rotation on active spline skips UpdatePositionData() and does not mark pending.
    GetTestMap()->CreatureRelocation(creature, 100.0f, 100.0f, 0.0f, 1.0f);
    EXPECT_EQ(creature->PositionDataUpdateCount, 0u);
    EXPECT_FALSE(creature->IsPositionDataUpdatePending());

    // 2. Sub-1-yard spline step is throttled (deferred) but marks pending so lazy getters remain exact.
    GetTestMap()->CreatureRelocation(creature, 100.4f, 100.0f, 0.0f, 1.0f);
    EXPECT_EQ(creature->PositionDataUpdateCount, 0u);
    EXPECT_TRUE(creature->IsPositionDataUpdatePending());

    GetTestMap()->CreatureRelocation(creature, 100.8f, 100.0f, 0.0f, 1.0f);
    EXPECT_EQ(creature->PositionDataUpdateCount, 0u);
    EXPECT_TRUE(creature->IsPositionDataUpdatePending());

    // 3. Crossing >= 1.0 yd from LastMovementFlagsPos refreshes immediately.
    GetTestMap()->CreatureRelocation(creature, 101.1f, 100.0f, 0.0f, 1.0f);
    EXPECT_EQ(creature->PositionDataUpdateCount, 1u);
    EXPECT_FALSE(creature->IsPositionDataUpdatePending());

    // 4. Lazy getter resolves immediately even while throttled.
    GetTestMap()->CreatureRelocation(creature, 101.5f, 100.0f, 0.0f, 1.0f);
    EXPECT_EQ(creature->PositionDataUpdateCount, 1u);
    EXPECT_TRUE(creature->IsPositionDataUpdatePending());
    (void)creature->GetAreaId();
    EXPECT_EQ(creature->PositionDataUpdateCount, 2u);
    EXPECT_FALSE(creature->IsPositionDataUpdatePending());

    // 5. Cell boundary crossing refreshes immediately even for a tiny step (< 1.0 yd).
    float const cellBoundaryX = SIZE_OF_GRID_CELL;
    GetTestMap()->CreatureRelocation(creature, cellBoundaryX - 0.2f, 100.0f, 0.0f, 1.0f);
    GetTestMap()->MoveAllCreaturesInMoveList();
    creature->UpdatePositionData();
    creature->PositionDataUpdateCount = 0;

    GetTestMap()->CreatureRelocation(creature, cellBoundaryX + 0.2f, 100.0f, 0.0f, 1.0f);
    EXPECT_EQ(creature->PositionDataUpdateCount, 1u);
    EXPECT_FALSE(creature->IsPositionDataUpdatePending());

    // 6. Spline arrival (Finalized() == true) refreshes immediately even for a sub-1-yard step.
    GetTestMap()->MoveAllCreaturesInMoveList();
    creature->DisableSpline();
    ASSERT_TRUE(creature->movespline->Finalized());
    creature->PositionDataUpdateCount = 0;

    GetTestMap()->CreatureRelocation(creature, cellBoundaryX + 0.5f, 100.0f, 0.0f, 1.0f);
    EXPECT_EQ(creature->PositionDataUpdateCount, 1u);
    EXPECT_FALSE(creature->IsPositionDataUpdatePending());

    // 7. Clean up combat state before teardown.
    creature->GetCombatManager().EndAllCombat();
}

TEST_F(RelocationVmapTrimTest, GetLiquidDataAndAreaIdParityOutdoorAndDynamicPhase)
{
    constexpr float X = 100.0f;
    constexpr float Y = 100.0f;
    constexpr float GROUND = 0.0f;
    constexpr float WATER_LEVEL = 6.0f;

    WriteFlatTerrain(X, Y, GROUND, TEST_AREA_OUTDOOR, WATER_LEVEL, MAP_LIQUID_TYPE_WATER);

    // Outdoor terrain area & liquid data parity.
    EXPECT_EQ(GetTestMap()->GetAreaId(1, X, Y, 2.0f), TEST_AREA_OUTDOOR);

    LiquidData const underwater = GetTestMap()->GetLiquidData(1, X, Y, 2.0f, 2.0f, std::nullopt);
    EXPECT_EQ(underwater.Status, LIQUID_MAP_UNDER_WATER);
    EXPECT_FLOAT_EQ(underwater.Level, WATER_LEVEL);
    EXPECT_NE(underwater.Flags & MAP_LIQUID_TYPE_WATER, 0u);

    LiquidData const wading = GetTestMap()->GetLiquidData(1, X, Y, 5.0f, 2.0f, std::nullopt);
    EXPECT_EQ(wading.Status, LIQUID_MAP_IN_WATER);

    LiquidData const above = GetTestMap()->GetLiquidData(1, X, Y, 8.0f, 2.0f, std::nullopt);
    EXPECT_EQ(above.Status, LIQUID_MAP_ABOVE_WATER);

    // Dynamic WMO floor in phase 2: area resolution stays consistent across phases.
    InsertDynamicFloor(X, Y, 10.0f, 2);
    EXPECT_EQ(GetTestMap()->GetAreaId(1, X, Y, 11.0f), TEST_AREA_OUTDOOR);
    EXPECT_EQ(GetTestMap()->GetAreaId(2, X, Y, 11.0f), TEST_AREA_OUTDOOR);
    EXPECT_FLOAT_EQ(GetTestMap()->GetGameObjectFloor(1, X, Y, 12.0f), -G3D::finf());
    EXPECT_FLOAT_EQ(GetTestMap()->GetGameObjectFloor(2, X, Y, 12.0f), 10.0f);
}

TEST_F(RelocationVmapTrimTest, GetLiquidDataStaticWmoReusesVmapAreaInfoForOverride)
{
    constexpr float X = 100.0f;
    constexpr float Y = 100.0f;
    constexpr float GROUND = 0.0f;
    constexpr float WMO_FLOOR = 10.0f;
    constexpr float WMO_LIQUID_LEVEL = 16.0f;

    // Grid has outdoor area with LiquidTypeOverride[WATER] = SLIME, and lower grid water at Z=5.
    WriteFlatTerrain(X, Y, GROUND, TEST_AREA_OUTDOOR, 5.0f, MAP_LIQUID_TYPE_WATER);
    // Write static WMO interior (mogpFlags 0x2000) with base WATER (entry 1) at Z=16 above floor Z=10
    // before constructing a fresh TestMap so MapCollisionData initializes _staticTree from _dataPath.
    WriteStaticWmoWithLiquidFiles(X, Y, WMO_FLOOR, WMO_LIQUID_LEVEL, TEST_LIQUID_BASE_WATER, 0x2000);

    VMAP::IVMapMgr* vmapMgr = VMAP::VMapFactory::createOrGetVMapMgr();
    bool const prevHeightCalc = vmapMgr->isHeightCalcEnabled();
    vmapMgr->setEnableHeightCalc(true);

    TestMap staticMap;
    GridCoord const grid = Acore::ComputeGridCoord(X, Y);
    int const loadResult = staticMap.GetMapCollisionData().LoadVMapTile(grid.x_coord, grid.y_coord);
    vmapMgr->setEnableHeightCalc(prevHeightCalc);
    ASSERT_EQ(loadResult, VMAP::VMAP_LOAD_RESULT_OK);

    // Direct GetAreaId matches what ResolveAreaId computes inside GetLiquidData.
    EXPECT_EQ(staticMap.GetAreaId(1, X, Y, 12.0f), TEST_AREA_OUTDOOR);

    LiquidData const wmoLiq = staticMap.GetLiquidData(1, X, Y, 12.0f, 2.0f, std::nullopt);
    EXPECT_EQ(wmoLiq.Status, LIQUID_MAP_UNDER_WATER);
    EXPECT_FLOAT_EQ(wmoLiq.Level, WMO_LIQUID_LEVEL);
    EXPECT_FLOAT_EQ(wmoLiq.DepthLevel, WMO_FLOOR);
    EXPECT_EQ(wmoLiq.Entry, TEST_LIQUID_OVERRIDE_SLIME);
    EXPECT_EQ(wmoLiq.Flags, 1u << TEST_LIQUID_TYPE_SLIME);
}
