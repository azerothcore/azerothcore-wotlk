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

#include "AreaDefines.h"
#include "CreatureAI.h"
#include "DBCStores.h"
#include "DBCStructure.h"
#include "MapInstanced.h"
#include "MapMgr.h"
#include "ObjectGuid.h"
#include "Opcodes.h"
#include "PlayerMovementMgr.h"
#include "ScriptDefines/ServerScript.h"
#include "SharedDefines.h"
#include "SocialMgr.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "WorldStateDefines.h"
#include "IntegrationTestFixture.h"
#include "gtest/gtest.h"
#include <map>
#include <memory>
#include <utility>
#include <vector>

namespace
{
constexpr uint32 TEST_WORLDPORT_MAP_ID = 0;
constexpr uint32 TEST_MODEL_ID = 99720;
constexpr uint32 TEST_DISPLAY_ID = 99720;
constexpr uint32 NPC_KING_VARIAN_WRYNN = 32401;
constexpr ObjectGuid::LowType SPAWN_KING_VARIAN_WRYNN = 3109764;

class WorldportWorldStatesCapture : public ServerScript
{
public:
    WorldportWorldStatesCapture() : ServerScript("WorldportWorldStatesCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (session != Session || packet.GetOpcode() != SMSG_INIT_WORLD_STATES)
            return;

        ++PacketCount;
        LastZoneId = packet.read<uint32>(4);
        WorldStates.clear();

        uint16 const count = packet.read<uint16>(12);
        for (uint16 i = 0; i < count; ++i)
            WorldStates[packet.read<uint32>(14 + i * 8)] = packet.read<int32>(18 + i * 8);
    }

    static void Start(WorldSession* session)
    {
        if (!Instance)
            Instance = new WorldportWorldStatesCapture();

        Session = session;
        PacketCount = 0;
        LastZoneId = 0;
        WorldStates.clear();
    }

    inline static WorldportWorldStatesCapture* Instance = nullptr;
    inline static WorldSession* Session = nullptr;
    inline static uint32 PacketCount = 0;
    inline static uint32 LastZoneId = 0;
    inline static std::map<uint32, int32> WorldStates;
};

class ZoneStateLeaderAI : public CreatureAI
{
public:
    ZoneStateLeaderAI(Creature* creature, uint32 manhuntMinutes)
        : CreatureAI(creature), _manhuntMinutes(manhuntMinutes) { }

    void UpdateAI(uint32 /*diff*/) override { }

    uint32 GetData(uint32 worldState) const override
    {
        return worldState == WORLD_STATE_BATTLE_FOR_UNDERCITY_MANHUNT_MINUTES_A ? _manhuntMinutes : 0;
    }

private:
    uint32 _manhuntMinutes;
};

class TestWorldportMap : public TestMap
{
public:
    TestWorldportMap(uint32 zoneId, uint32 areaId) : _zoneId(zoneId), _areaId(areaId) { }

    bool AddPlayerToMap(Player* player) override
    {
        player->SetMap(this);
        player->AddToWorld();
        static_cast<TestPlayer*>(player)->SetZoneAndAreaForTest(_zoneId, _areaId);
        return true;
    }

private:
    uint32 _zoneId;
    uint32 _areaId;
};

class FarTeleportWorldStatesTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        // Instanceable map skips DB loads in CreateBaseMap and routes CreateMap via GetInstancedMaps().
        MapEntry* mapEntry = const_cast<MapEntry*>(sMapStore.LookupEntry(TEST_WORLDPORT_MAP_ID));
        _savedMapType = mapEntry->map_type;
        mapEntry->map_type = MAP_BATTLEGROUND;
        _baseMap = sMapMgr->CreateBaseMap(TEST_WORLDPORT_MAP_ID)->ToMapInstanced();

        auto* modelData = new CreatureModelDataEntry{};
        modelData->Id = TEST_MODEL_ID;
        modelData->Scale = 1.0f;
        modelData->CollisionWidth = 1.0f;
        modelData->CollisionHeight = 2.0f;
        sCreatureModelDataStore.SetEntry(TEST_MODEL_ID, modelData);

        auto* displayInfo = new CreatureDisplayInfoEntry{};
        displayInfo->Displayid = TEST_DISPLAY_ID;
        displayInfo->ModelId = TEST_MODEL_ID;
        displayInfo->scale = 1.0f;
        sCreatureDisplayInfoStore.SetEntry(TEST_DISPLAY_ID, displayInfo);

        Traveler = CreateTestPlayer(9720, "Traveler");
        Traveler->SetDisplayId(TEST_DISPLAY_ID);
        Traveler->SetNativeDisplayId(TEST_DISPLAY_ID);
        Traveler->SetSocialForTest(&Social);
        WorldportWorldStatesCapture::Start(Traveler->GetSession());
    }

    void TearDown() override
    {
        WorldportWorldStatesCapture::Session = nullptr;

        for (auto const& [map, leader] : _leaders)
        {
            map->GetCreatureBySpawnIdStore().clear();
            leader->SetAI(nullptr);
        }
        _leaders.clear();
        _leaderAIs.clear();

        if (Traveler)
        {
            if (Traveler->IsInWorld())
                Traveler->RemoveFromWorld();

            Traveler->SetBattlegroundId(0, BATTLEGROUND_TYPE_NONE, PLAYER_MAX_BATTLEGROUND_QUEUES,
                false, false, TEAM_NEUTRAL);
            Traveler->ResetMap();
            Traveler->SetMap(GetTestMap());
            Traveler->AddToWorld();
            Traveler->SetSocialForTest(nullptr);
        }

        if (_baseMap)
            _baseMap->GetInstancedMaps().clear();

        sMapMgr->UnloadAll();
        _baseMap = nullptr;

        if (MapEntry* mapEntry = const_cast<MapEntry*>(sMapStore.LookupEntry(TEST_WORLDPORT_MAP_ID)))
            mapEntry->map_type = _savedMapType;

        sCreatureDisplayInfoStore.SetEntry(TEST_DISPLAY_ID, nullptr);
        sCreatureModelDataStore.SetEntry(TEST_MODEL_ID, nullptr);

        _maps.clear();
        IntegrationTestFixture::TearDown();
    }

    TestWorldportMap* AddCopy(uint32 instanceId, uint32 zoneId, uint32 manhuntMinutes = 0)
    {
        _maps.push_back(std::make_unique<TestWorldportMap>(zoneId, zoneId));
        TestWorldportMap* map = _maps.back().get();
        _baseMap->GetInstancedMaps()[instanceId] = map;

        if (zoneId == AREA_TIRISFAL_GLADES)
        {
            TestCreature* leader = CreateTestCreature(instanceId, NPC_KING_VARIAN_WRYNN, TEST_FACTION_HOSTILE_TO_ALL);
            auto ai = std::make_unique<ZoneStateLeaderAI>(leader, manhuntMinutes);
            leader->SetAI(ai.get());
            map->GetCreatureBySpawnIdStore().emplace(SPAWN_KING_VARIAN_WRYNN, leader);
            _leaders.emplace_back(map, leader);
            _leaderAIs.push_back(std::move(ai));
        }

        return map;
    }

    void CompleteFarTeleportTo(uint32 instanceId)
    {
        if (Traveler->IsInWorld())
            Traveler->RemoveFromWorld();

        Traveler->SetBattlegroundId(instanceId, BATTLEGROUND_TYPE_NONE, PLAYER_MAX_BATTLEGROUND_QUEUES,
            false, false, TEAM_NEUTRAL);
        Traveler->GetMovementMgr().GetTeleportDest().WorldRelocate(TEST_WORLDPORT_MAP_ID, 0.0f, 0.0f, 0.0f, 0.0f);
        Traveler->GetMovementMgr().SetSemaphoreTeleportFar(1);

        WorldportWorldStatesCapture::Start(Traveler->GetSession());
        Traveler->GetSession()->HandleMoveWorldportAck();
    }

    PlayerSocial Social;
    TestPlayer* Traveler = nullptr;

private:
    uint32 _savedMapType = MAP_COMMON;
    MapInstanced* _baseMap = nullptr;
    std::vector<std::unique_ptr<TestWorldportMap>> _maps;
    std::vector<std::pair<TestWorldportMap*, TestCreature*>> _leaders;
    std::vector<std::unique_ptr<ZoneStateLeaderAI>> _leaderAIs;
};
}

// cppcheck-suppress syntaxError
TEST_F(FarTeleportWorldStatesTest, SameZoneFarTeleportSendsNewMapWorldStatesOnce)
{
    AddCopy(1, AREA_TIRISFAL_GLADES, 5);
    AddCopy(2, AREA_TIRISFAL_GLADES, 0);
    AddCopy(3, AREA_UNDERCITY);

    CompleteFarTeleportTo(1);
    ASSERT_EQ(WorldportWorldStatesCapture::PacketCount, 1u);
    EXPECT_EQ(WorldportWorldStatesCapture::WorldStates[WORLD_STATE_BATTLE_FOR_UNDERCITY_MANHUNT_MINUTES_A], 5);

    // Same-zone far teleport into another copy must resend the new copy's states once
    CompleteFarTeleportTo(2);
    ASSERT_EQ(WorldportWorldStatesCapture::PacketCount, 1u);
    EXPECT_EQ(WorldportWorldStatesCapture::LastZoneId, AREA_TIRISFAL_GLADES);
    EXPECT_EQ(WorldportWorldStatesCapture::WorldStates[WORLD_STATE_BATTLE_FOR_UNDERCITY_MANHUNT_MINUTES_A], 0);

    // Near teleport / same-zone UpdateZone stays silent; cross-zone far teleport sends once
    Traveler->UpdateZone(AREA_TIRISFAL_GLADES, AREA_TIRISFAL_GLADES);
    EXPECT_EQ(WorldportWorldStatesCapture::PacketCount, 1u);

    CompleteFarTeleportTo(3);
    ASSERT_EQ(WorldportWorldStatesCapture::PacketCount, 1u);
    EXPECT_EQ(WorldportWorldStatesCapture::LastZoneId, AREA_UNDERCITY);
}
