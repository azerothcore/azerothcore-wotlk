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

// Game headers first: IntegrationTestFixture.h has using namespace testing, whose Field and Optional clash with them
#include "AreaDefines.h"
#include "CellImpl.h"
#include "Corpse.h"
#include "DatabaseEnv.h"
#include "DBCStores.h"
#include "DBCStructure.h"
#include "Define.h"
#include "GridDefines.h"
#include "GridReference.h"
#include "GridRefMgr.h"
#include "MapMgr.h"
#include "MovementGenerator.h"
#include "ObjectGuid.h"
#include "ObjectMgr.h"
#include "Opcodes.h"
#include "Position.h"
#include "ScriptDefines/ServerScript.h"
#include "SharedDefines.h"
#include "Unit.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include "TestMap.h"
#include "TestPlayer.h"
#include "gtest/gtest.h"
#include <cstddef>
#include <utility>
#include <vector>

namespace
{
constexpr uint32 TEST_MODEL_ID          = 98011;
constexpr uint32 TEST_DUNGEON_MAP_ID    = 9801;
constexpr uint32 TEST_ENTRANCE_MAP_ID   = 9802;
constexpr uint32 TRIGGER_NEAR_EXIT      = 980101;
constexpr uint32 TRIGGER_FAR_EXIT       = 980102;
constexpr uint32 TRIGGER_NEAR_ENTRANCE  = 980103;

constexpr float ENTRANCE_X              = 5689.49f;
constexpr float ENTRANCE_Y              = 498.05f;
constexpr float NEAR_EXIT_Z             = 652.42f;
constexpr float FAR_EXIT_Z              = 108.45f;
constexpr float NEAR_ENTRANCE_Z         = 153.85f;

struct SentPacket
{
    WorldSession* Session = nullptr;
    WorldPacket Packet;
};

class CorpseLocationPacketCapture : public ServerScript
{
public:
    CorpseLocationPacketCapture() : ServerScript("CorpseLocationPacketCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (Active && (packet.GetOpcode() == SMSG_PLAYER_SKINNED || packet.GetOpcode() == MSG_CORPSE_QUERY))
            Packets.push_back({ session, packet });
    }

    inline static bool Active = false;
    inline static std::vector<SentPacket> Packets;
};

struct BonesCollector
{
    std::vector<Corpse*> Bones;

    void Visit(CorpseMapType& corpses)
    {
        for (GridReference<Corpse>& ref : corpses)
            Bones.push_back(ref.GetSource());
    }

    template<class T>
    void Visit(GridRefMgr<T>&) { }
};

class CorpseLocationTest : public IntegrationTestFixture
{
protected:
    static void SetUpTestSuite()
    {
        if (!sMovementGeneratorRegistry->HasItem(IDLE_MOTION_TYPE))
            (new IdleMovementFactory())->RegisterSelf();

        static bool registered = false;
        if (!std::exchange(registered, true))
            new CorpseLocationPacketCapture();

        auto* modelData = new CreatureModelDataEntry{};
        modelData->Id = TEST_MODEL_ID;
        modelData->CollisionHeight = 2.0f;
        sCreatureModelDataStore.SetEntry(TEST_MODEL_ID, modelData);

        auto* displayInfo = new CreatureDisplayInfoEntry{};
        displayInfo->Displayid = TEST_MODEL_ID;
        displayInfo->ModelId = TEST_MODEL_ID;
        displayInfo->scale = 1.0f;
        sCreatureDisplayInfoStore.SetEntry(TEST_MODEL_ID, displayInfo);

        auto* entranceMap = new MapEntry{};
        entranceMap->MapID = TEST_ENTRANCE_MAP_ID;
        entranceMap->map_type = MAP_BATTLEGROUND;
        entranceMap->entrance_map = -1;
        sMapStore.SetEntry(TEST_ENTRANCE_MAP_ID, entranceMap);

        auto* dungeonMap = new MapEntry{};
        dungeonMap->MapID = TEST_DUNGEON_MAP_ID;
        dungeonMap->map_type = MAP_INSTANCE;
        dungeonMap->entrance_map = static_cast<int32>(TEST_ENTRANCE_MAP_ID);
        dungeonMap->entrance_x = ENTRANCE_X;
        dungeonMap->entrance_y = ENTRANCE_Y;
        sMapStore.SetEntry(TEST_DUNGEON_MAP_ID, dungeonMap);
    }

    static void TearDownTestSuite()
    {
        sMapStore.SetEntry(TEST_DUNGEON_MAP_ID, nullptr);
        sMapStore.SetEntry(TEST_ENTRANCE_MAP_ID, nullptr);
        sCreatureDisplayInfoStore.SetEntry(TEST_MODEL_ID, nullptr);
        sCreatureModelDataStore.SetEntry(TEST_MODEL_ID, nullptr);
    }

    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        CharacterDatabase.InitPreparedStatementSizesForTest(MAX_CHARACTERDATABASE_STATEMENTS, 32);
        GetTestMap()->SetMapType(MAP_BATTLEGROUND);

        Victim = CreatePlayer(9801, "CorpseVictim", TEAM_ALLIANCE, RACE_HUMAN);
        Looter = CreatePlayer(9802, "CorpseLooter", TEAM_HORDE, RACE_ORC);

        CorpseLocationPacketCapture::Packets.clear();
        CorpseLocationPacketCapture::Active = true;
    }

    void TearDown() override
    {
        CorpseLocationPacketCapture::Active = false;
        CorpseLocationPacketCapture::Packets.clear();

        RemoveRegisteredTriggers();
        CleanupCorpses();
        DrainDbQueue();
        sMapMgr->UnloadAll();

        IntegrationTestFixture::TearDown();
    }

    TestPlayer* CreatePlayer(ObjectGuid::LowType guidLow, char const* name, TeamId teamId, uint8 race)
    {
        TestPlayer* player = CreateTestPlayer(guidLow, name);
        player->SetRaceForTest(race);
        player->setTeamId(teamId);
        player->SetDisplayId(TEST_MODEL_ID);
        player->SetNativeDisplayId(TEST_MODEL_ID);
        player->SetMaxHealth(1000);
        player->SetHealth(1000);
        player->SetLevel(80);
        player->Relocate(100.0f, 100.0f, 0.0f, 0.0f);
        player->SetZoneAndAreaForTest(AREA_WINTERGRASP, AREA_WINTERGRASP);
        return player;
    }

    void RegisterTrigger(uint32 id, uint32 atMap, float atX, float atY, float atZ,
        uint32 targetMap, float targetX, float targetY, float targetZ)
    {
        AreaTrigger at{};
        at.entry = id;
        at.map = atMap;
        at.x = atX;
        at.y = atY;
        at.z = atZ;

        AreaTriggerTeleport tp{};
        tp.target_mapId = targetMap;
        tp.target_X = targetX;
        tp.target_Y = targetY;
        tp.target_Z = targetZ;
        tp.target_Orientation = 0.0f;

        sObjectMgr->AddAreaTriggerTeleportForTest(id, at, tp);
        _registeredTriggers.push_back(id);
    }

    void RemoveRegisteredTriggers()
    {
        for (uint32 id : _registeredTriggers)
            sObjectMgr->RemoveAreaTriggerTeleportForTest(id);

        _registeredTriggers.clear();
    }

    void CleanupCorpses()
    {
        if (Looter)
            Looter->SetLootGUID(ObjectGuid::Empty);

        if (Corpse* corpse = Victim->GetCorpse())
        {
            GetTestMap()->RemoveCorpse(corpse);
            delete corpse;
        }

        BonesCollector collector;
        Cell::VisitObjects(Victim, collector, 20.0f);
        for (Corpse* bones : collector.Bones)
        {
            GetTestMap()->RemoveCorpse(bones);
            delete bones;
        }
    }

    static void DrainDbQueue()
    {
        while (SQLOperation* op = CharacterDatabase.PopQueuedOperationForTest())
            delete op;
    }

    static std::vector<WorldPacket> PacketsFor(WorldSession* session, uint16 opcode)
    {
        std::vector<WorldPacket> out;
        for (SentPacket const& sent : CorpseLocationPacketCapture::Packets)
            if (sent.Session == session && sent.Packet.GetOpcode() == opcode)
                out.push_back(sent.Packet);

        return out;
    }

    void PlaceCorpseInDungeonAndQuery()
    {
        Victim->WorldRelocate(WorldLocation(TEST_DUNGEON_MAP_ID, *Victim));
        ASSERT_NE(Victim->CreateCorpse(), nullptr);
        Victim->WorldRelocate(WorldLocation(TEST_ENTRANCE_MAP_ID, *Victim));

        CorpseLocationPacketCapture::Packets.clear();
        WorldPacket recvData(MSG_CORPSE_QUERY, 0);
        Victim->GetSession()->HandleCorpseQueryOpcode(recvData);
    }

    TestPlayer* Victim = nullptr;
    TestPlayer* Looter = nullptr;

private:
    std::vector<uint32> _registeredTriggers;
};
}

TEST_F(CorpseLocationTest, RemovingInsigniaFromReleasedGhostSendsCorpseNotFoundAfterSkinned)
{
    GetTestMap()->LoadGrid(Victim->GetPositionX(), Victim->GetPositionY());
    Victim->SetHealth(0);
    Victim->setDeathState(DeathState::JustDied);
    Victim->KillPlayer();
    Victim->SetDeathTimerForTest(0);
    ASSERT_NE(Victim->CreateCorpse(), nullptr);
    Victim->SetZoneAndAreaForTest(AREA_WINTERGRASP, AREA_WINTERGRASP);

    CorpseLocationPacketCapture::Packets.clear();
    Victim->RemovedInsignia(Looter);

    std::size_t skinnedIdx = CorpseLocationPacketCapture::Packets.size();
    std::size_t queryIdx = CorpseLocationPacketCapture::Packets.size();
    uint32 skinnedCount = 0;
    uint32 queryCount = 0;

    for (std::size_t i = 0; i < CorpseLocationPacketCapture::Packets.size(); ++i)
    {
        SentPacket const& sent = CorpseLocationPacketCapture::Packets[i];
        if (sent.Session != Victim->GetSession())
            continue;

        if (sent.Packet.GetOpcode() == SMSG_PLAYER_SKINNED)
        {
            skinnedIdx = i;
            ++skinnedCount;
            WorldPacket copy = sent.Packet;
            uint8 freeSpirit = 1;
            copy >> freeSpirit;
            EXPECT_EQ(freeSpirit, 0u);
        }
        else if (sent.Packet.GetOpcode() == MSG_CORPSE_QUERY)
        {
            queryIdx = i;
            ++queryCount;
            WorldPacket copy = sent.Packet;
            ASSERT_EQ(copy.size(), 1u);
            uint8 found = 1;
            copy >> found;
            EXPECT_EQ(found, 0u);
        }
    }

    EXPECT_EQ(skinnedCount, 1u);
    EXPECT_EQ(queryCount, 1u);
    EXPECT_LT(skinnedIdx, queryIdx);

    // When the player has not released spirit yet, only SMSG_PLAYER_SKINNED(true) is sent here.
    CleanupCorpses();
    DrainDbQueue();
    Victim->KillPlayer();

    CorpseLocationPacketCapture::Packets.clear();
    Victim->RemovedInsignia(Looter);

    std::vector<WorldPacket> skinnedPackets = PacketsFor(Victim->GetSession(), SMSG_PLAYER_SKINNED);
    ASSERT_EQ(skinnedPackets.size(), 1u);
    uint8 freeSpirit = 0;
    skinnedPackets[0] >> freeSpirit;
    EXPECT_EQ(freeSpirit, 1u);
    EXPECT_TRUE(PacketsFor(Victim->GetSession(), MSG_CORPSE_QUERY).empty());
}

TEST_F(CorpseLocationTest, DungeonEntranceCorpseQueryUsesNearestExitHeight)
{
    RegisterTrigger(TRIGGER_FAR_EXIT, TEST_DUNGEON_MAP_ID, 0.0f, 0.0f, 0.0f,
        TEST_ENTRANCE_MAP_ID, ENTRANCE_X + 210.0f, ENTRANCE_Y, FAR_EXIT_Z);
    RegisterTrigger(TRIGGER_NEAR_EXIT, TEST_DUNGEON_MAP_ID, 0.0f, 0.0f, 0.0f,
        TEST_ENTRANCE_MAP_ID, ENTRANCE_X - 12.0f, ENTRANCE_Y - 6.0f, NEAR_EXIT_Z);
    RegisterTrigger(TRIGGER_NEAR_ENTRANCE, TEST_ENTRANCE_MAP_ID, ENTRANCE_X - 14.0f, ENTRANCE_Y - 17.0f,
        NEAR_ENTRANCE_Z, TEST_DUNGEON_MAP_ID, 0.0f, 0.0f, 0.0f);

    PlaceCorpseInDungeonAndQuery();

    std::vector<WorldPacket> replies = PacketsFor(Victim->GetSession(), MSG_CORPSE_QUERY);
    ASSERT_EQ(replies.size(), 1u);

    uint8 found = 0;
    int32 mapId = -1;
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
    int32 corpseMapId = -1;
    uint32 transport = 1;
    replies[0] >> found >> mapId >> x >> y >> z >> corpseMapId >> transport;

    EXPECT_EQ(found, 1u);
    EXPECT_EQ(mapId, static_cast<int32>(TEST_ENTRANCE_MAP_ID));
    EXPECT_FLOAT_EQ(x, ENTRANCE_X);
    EXPECT_FLOAT_EQ(y, ENTRANCE_Y);
    EXPECT_FLOAT_EQ(z, NEAR_EXIT_Z);
    EXPECT_EQ(corpseMapId, static_cast<int32>(TEST_DUNGEON_MAP_ID));
    EXPECT_EQ(transport, 0u);
}

TEST_F(CorpseLocationTest, DungeonEntranceCorpseQueryFallsBackToNearestEntranceTrigger)
{
    RegisterTrigger(TRIGGER_FAR_EXIT, TEST_DUNGEON_MAP_ID, 0.0f, 0.0f, 0.0f,
        TEST_ENTRANCE_MAP_ID, ENTRANCE_X + 690.0f, ENTRANCE_Y, FAR_EXIT_Z);
    RegisterTrigger(TRIGGER_NEAR_ENTRANCE, TEST_ENTRANCE_MAP_ID, ENTRANCE_X + 0.3f, ENTRANCE_Y - 0.1f,
        NEAR_ENTRANCE_Z, TEST_DUNGEON_MAP_ID, 0.0f, 0.0f, 0.0f);

    PlaceCorpseInDungeonAndQuery();

    std::vector<WorldPacket> replies = PacketsFor(Victim->GetSession(), MSG_CORPSE_QUERY);
    ASSERT_EQ(replies.size(), 1u);

    uint8 found = 0;
    int32 mapId = -1;
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
    int32 corpseMapId = -1;
    replies[0] >> found >> mapId >> x >> y >> z >> corpseMapId;

    EXPECT_EQ(found, 1u);
    EXPECT_EQ(mapId, static_cast<int32>(TEST_ENTRANCE_MAP_ID));
    EXPECT_FLOAT_EQ(z, NEAR_ENTRANCE_Z);
    EXPECT_EQ(corpseMapId, static_cast<int32>(TEST_DUNGEON_MAP_ID));
}
