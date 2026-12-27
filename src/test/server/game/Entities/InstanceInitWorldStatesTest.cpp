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
#include "ArenaSeasonMgr.h"
#include "DBCStores.h"
#include "DBCStructure.h"
#include "InstanceScript.h"
#include "IntegrationTestFixture.h"
#include "Map.h"
#include "Opcodes.h"
#include "ScriptDefines/AllMapScript.h"
#include "ScriptDefines/ServerScript.h"
#include "SocialMgr.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "WorldStateDefines.h"
#include "WorldStatePackets.h"
#include "gtest/gtest.h"
#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace
{
constexpr uint32 ZONE_THE_BLACK_MORASS = 2366;
constexpr uint32 ZONE_ZUL_AMAN = 3805;
constexpr uint32 ZONE_TRIAL_OF_THE_CRUSADER = 4722;

struct SkipInstanceDbLoad { };

class InitWorldStatesCapture : public ServerScript
{
public:
    InitWorldStatesCapture() : ServerScript("InitWorldStatesCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (session != Session || packet.GetOpcode() != SMSG_INIT_WORLD_STATES)
            return;

        ++PacketCount;
        WorldStates.clear();
        uint16 const count = packet.read<uint16>(12);
        for (uint16 i = 0; i < count; ++i)
            WorldStates[packet.read<uint32>(14 + i * 8)] = packet.read<int32>(18 + i * 8);
    }

    static void Start(WorldSession* session)
    {
        if (!Instance)
            Instance = new InitWorldStatesCapture();

        Session = session;
        PacketCount = 0;
        WorldStates.clear();
    }

    inline static InitWorldStatesCapture* Instance = nullptr;
    inline static WorldSession* Session = nullptr;
    inline static uint32 PacketCount = 0;
    inline static std::map<uint32, int32> WorldStates;
};

class StubInstanceScript : public InstanceScript
{
public:
    StubInstanceScript(Map* map, std::vector<std::pair<uint32, int32>> states)
        : InstanceScript(map), _states(std::move(states)) { }

    void Initialize() override { throw SkipInstanceDbLoad{}; }

    void FillInitialWorldStates(WorldPackets::WorldState::InitWorldStates& packet) override
    {
        for (auto const& [state, value] : _states)
            packet.Worldstates.emplace_back(state, value);
    }

    void OnPlayerEnter(Player* /*player*/) override { ++OnPlayerEnterCalls; }

    uint32 OnPlayerEnterCalls = 0;

private:
    std::vector<std::pair<uint32, int32>> _states;
};

class StubInstanceScriptInjector : public AllMapScript
{
public:
    StubInstanceScriptInjector()
        : AllMapScript("StubInstanceScriptInjector", { ALLMAPHOOK_ON_BEFORE_CREATE_INSTANCE_SCRIPT }) { }

    void OnBeforeCreateInstanceScript(InstanceMap* instanceMap, InstanceScript** instanceData,
        bool /*load*/, std::string /*data*/, uint32 /*completedEncounterMask*/) override
    {
        if (instanceMap != TargetMap)
            return;

        CreatedScript = new StubInstanceScript(instanceMap, PendingStates);
        *instanceData = CreatedScript;
    }

    static void Prepare(InstanceMap* map, std::vector<std::pair<uint32, int32>> states)
    {
        if (!Instance)
            Instance = new StubInstanceScriptInjector();

        TargetMap = map;
        PendingStates = std::move(states);
        CreatedScript = nullptr;
    }

    inline static StubInstanceScriptInjector* Instance = nullptr;
    inline static InstanceMap* TargetMap = nullptr;
    inline static std::vector<std::pair<uint32, int32>> PendingStates;
    inline static StubInstanceScript* CreatedScript = nullptr;
};

class InstanceInitWorldStatesTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        _player = CreateTestPlayer(1, "InstanceTester");
        _player->SetSocialForTest(&_social);
        InitWorldStatesCapture::Start(_player->GetSession());
    }

    void TearDown() override
    {
        InitWorldStatesCapture::Session = nullptr;
        StubInstanceScriptInjector::TargetMap = nullptr;
        StubInstanceScriptInjector::PendingStates.clear();
        StubInstanceScriptInjector::CreatedScript = nullptr;

        if (_player)
        {
            _player->SetSocialForTest(nullptr);
            if (_instanceMap)
                MovePlayerToMap(GetTestMap());
        }

        delete _instanceMap;
        _instanceMap = nullptr;
        for (auto const& [mapId, saved] : _savedMapEntries)
            sMapStore.SetEntry(mapId, saved.has_value() ? new MapEntry(*saved) : nullptr);
        _savedMapEntries.clear();
        IntegrationTestFixture::TearDown();
    }

    void MovePlayerToMap(Map* map)
    {
        if (_player->IsInWorld())
            _player->RemoveFromWorld();

        _player->ResetMap();
        _player->SetMap(map);
        _player->AddToWorld();
    }

    StubInstanceScript* PlacePlayerInInstance(uint32 mapId, uint32 mapType,
        std::vector<std::pair<uint32, int32>> states)
    {
        if (_savedMapEntries.find(mapId) == _savedMapEntries.end())
        {
            MapEntry const* existing = sMapStore.LookupEntry(mapId);
            _savedMapEntries.emplace(mapId, existing ? std::optional<MapEntry>(*existing) : std::nullopt);
        }

        auto* entry = new MapEntry{};
        entry->MapID = mapId;
        entry->map_type = mapType;
        entry->entrance_map = -1;
        sMapStore.SetEntry(mapId, entry);

        uint8 const spawnMode = mapType == MAP_RAID ? RAID_DIFFICULTY_10MAN_NORMAL : DUNGEON_DIFFICULTY_NORMAL;
        _instanceMap = new InstanceMap(mapId, 0, spawnMode, nullptr);

        // CreateInstanceScript queries CharacterDatabase right after Initialize(); skip that in unit tests.
        StubInstanceScriptInjector::Prepare(_instanceMap, std::move(states));
        try { _instanceMap->CreateInstanceScript(false, "", 0); }
        catch (SkipInstanceDbLoad const&) { }
        StubInstanceScriptInjector::TargetMap = nullptr;

        MovePlayerToMap(_instanceMap);
        return StubInstanceScriptInjector::CreatedScript;
    }

    PlayerSocial _social;
    TestPlayer* _player = nullptr;
    InstanceMap* _instanceMap = nullptr;
    std::map<uint32, std::optional<MapEntry>> _savedMapEntries;
};
}

TEST_F(InstanceInitWorldStatesTest, SendInitWorldStatesDispatchesForAnyInstanceMap)
{
    PlacePlayerInInstance(MAP_ZUL_AMAN, MAP_RAID,
        { { WORLD_STATE_ZUL_AMAN_SHOW_TIMER, 1 }, { WORLD_STATE_ZUL_AMAN_TIME_TO_SACRIFICE, 18 } });
    _player->SendInitWorldStates(ZONE_ZUL_AMAN, ZONE_ZUL_AMAN);

    ASSERT_EQ(InitWorldStatesCapture::PacketCount, 1u);
    ASSERT_TRUE(InitWorldStatesCapture::WorldStates.contains(WORLD_STATE_ZUL_AMAN_SHOW_TIMER));
    EXPECT_EQ(InitWorldStatesCapture::WorldStates[WORLD_STATE_ZUL_AMAN_SHOW_TIMER], 1);
    EXPECT_EQ(InitWorldStatesCapture::WorldStates[WORLD_STATE_ZUL_AMAN_TIME_TO_SACRIFICE], 18);
}

TEST_F(InstanceInitWorldStatesTest, ReconnectInWorldSendsInstanceStatesWithoutOnPlayerEnter)
{
    StubInstanceScript* script = PlacePlayerInInstance(MAP_OPENING_OF_THE_DARK_PORTAL, MAP_INSTANCE,
        { { WORLD_STATE_BLACK_MORASS, 1 }, { WORLD_STATE_BLACK_MORASS_SHIELD, 80 },
          { WORLD_STATE_BLACK_MORASS_RIFT, 6 } });
    ASSERT_NE(script, nullptr);
    _player->SetZoneAndAreaForTest(ZONE_THE_BLACK_MORASS, ZONE_THE_BLACK_MORASS);
    _player->UpdateZone(ZONE_THE_BLACK_MORASS, ZONE_THE_BLACK_MORASS);
    InitWorldStatesCapture::Start(_player->GetSession());

    _player->GetSession()->HandlePlayerLoginToCharInWorld(_player);

    ASSERT_EQ(InitWorldStatesCapture::PacketCount, 1u);
    EXPECT_EQ(script->OnPlayerEnterCalls, 0u);
    EXPECT_EQ(InitWorldStatesCapture::WorldStates[WORLD_STATE_BLACK_MORASS], 1);
    EXPECT_EQ(InitWorldStatesCapture::WorldStates[WORLD_STATE_BLACK_MORASS_SHIELD], 80);
    EXPECT_EQ(InitWorldStatesCapture::WorldStates[WORLD_STATE_BLACK_MORASS_RIFT], 6);
}

TEST_F(InstanceInitWorldStatesTest, SendInitWorldStatesDispatchesForRaidOutsideLegacySwitch)
{
    PlacePlayerInInstance(MAP_TRIAL_OF_THE_CRUSADER, MAP_RAID,
        { { WORLD_STATE_TRIAL_OF_THE_CRUSADER_UI_SHOW, 1 }, { WORLD_STATE_TRIAL_OF_THE_CRUSADER_UI_COUNT, 42 } });
    _player->SendInitWorldStates(ZONE_TRIAL_OF_THE_CRUSADER, ZONE_TRIAL_OF_THE_CRUSADER);

    ASSERT_EQ(InitWorldStatesCapture::PacketCount, 1u);
    EXPECT_EQ(InitWorldStatesCapture::WorldStates[WORLD_STATE_TRIAL_OF_THE_CRUSADER_UI_SHOW], 1);
    EXPECT_EQ(InitWorldStatesCapture::WorldStates[WORLD_STATE_TRIAL_OF_THE_CRUSADER_UI_COUNT], 42);
}

TEST_F(InstanceInitWorldStatesTest, ArenaSeasonStatesHoldTheSeasonNumbers)
{
    uint8 const savedSeason = sArenaSeasonMgr->GetCurrentSeason();
    ArenaSeasonState const savedState = sArenaSeasonMgr->GetSeasonState();

    sArenaSeasonMgr->SetSeasonForTest(8, ARENA_SEASON_STATE_IN_PROGRESS);
    _player->SendInitWorldStates(ZONE_ZUL_AMAN, ZONE_ZUL_AMAN);
    EXPECT_EQ(InitWorldStatesCapture::WorldStates[WORLD_STATE_ARENA_CURRENT_SEASON], 8);
    EXPECT_EQ(InitWorldStatesCapture::WorldStates[WORLD_STATE_ARENA_PREVIOUS_SEASON], 7);

    // Season 8 has ended, and season 9 has not started
    sArenaSeasonMgr->SetSeasonForTest(8, ARENA_SEASON_STATE_DISABLED);
    _player->SendInitWorldStates(ZONE_ZUL_AMAN, ZONE_ZUL_AMAN);
    EXPECT_EQ(InitWorldStatesCapture::WorldStates[WORLD_STATE_ARENA_CURRENT_SEASON], 0);
    EXPECT_EQ(InitWorldStatesCapture::WorldStates[WORLD_STATE_ARENA_PREVIOUS_SEASON], 8);

    sArenaSeasonMgr->SetSeasonForTest(savedSeason, savedState);
}
