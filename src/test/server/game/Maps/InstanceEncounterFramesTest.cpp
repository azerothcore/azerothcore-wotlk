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

#include "DBCStructure.h"
#include "gtest/gtest.h"
#include "InstanceScript.h"
#include "Map.h"
#include "ObjectGuid.h"
#include "Opcodes.h"
#include "ScriptDefines/AllMapScript.h"
#include "ScriptDefines/ServerScript.h"
#include "SocialMgr.h"
#include "TestCreature.h"
#include "TestPlayer.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h" // last: it has a using namespace testing
#include <vector>

namespace
{
struct EncounterFramePacket { uint32 Type; ObjectGuid Guid; uint8 Priority; bool UnitKnown; };

class EncounterPacketCapture : public ServerScript
{
public:
    EncounterPacketCapture() : ServerScript("EncounterPacketCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (session != Session || packet.GetOpcode() != SMSG_UPDATE_INSTANCE_ENCOUNTER_UNIT)
            return;

        WorldPacket copy(packet);
        uint32 type = 0;
        ObjectGuid guid;
        uint8 priority = 0;
        copy >> type;
        if (type == ENCOUNTER_FRAME_ENGAGE || type == ENCOUNTER_FRAME_DISENGAGE ||
            type == ENCOUNTER_FRAME_UPDATE_PRIORITY)
        {
            copy >> guid.ReadAsPacked();
            copy >> priority;
        }
        Packets.push_back({ type, guid, priority, session->GetPlayer()->HaveAtClient(guid) });
    }

    static void Reset(WorldSession* session)
    {
        if (session && !Instance)
            Instance = new EncounterPacketCapture();

        Session = session;
        Packets.clear();
    }

    inline static EncounterPacketCapture* Instance = nullptr;
    inline static WorldSession* Session = nullptr;
    inline static std::vector<EncounterFramePacket> Packets;
};

class TestInstanceScriptHook : public AllMapScript
{
public:
    TestInstanceScriptHook()
        : AllMapScript("TestInstanceScriptHook", { ALLMAPHOOK_ON_BEFORE_CREATE_INSTANCE_SCRIPT }) { }

    void OnBeforeCreateInstanceScript(InstanceMap* instanceMap, InstanceScript** instanceData,
        bool /*load*/, std::string /*data*/, uint32 /*completedEncounterMask*/) override
    {
        if (instanceMap == TargetMap)
            InstanceDataSlot = instanceData;
    }

    static void SetTarget(InstanceMap* map)
    {
        if (map && !Instance)
            Instance = new TestInstanceScriptHook();

        TargetMap = map;
        InstanceDataSlot = nullptr;
    }

    inline static TestInstanceScriptHook* Instance = nullptr;
    inline static InstanceMap* TargetMap = nullptr;
    inline static InstanceScript** InstanceDataSlot = nullptr;
};

class TestInstanceMap : public InstanceMap
{
public:
    explicit TestInstanceMap(Map* parent) : InstanceMap(0, 1, REGULAR_DIFFICULTY, parent), _fakeMapEntry{}
    {
        _fakeMapEntry.map_type = MAP_COMMON;
        const_cast<MapEntry const*&>(i_mapEntry) = &_fakeMapEntry;
    }

    void SetIsRaid(bool isRaid) { _fakeMapEntry.map_type = isRaid ? MAP_RAID : MAP_COMMON; }

private:
    MapEntry _fakeMapEntry;
};

class InstanceEncounterFramesTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        RaidMap = new TestInstanceMap(GetTestMap());
        TestInstanceScriptHook::SetTarget(RaidMap);
        RaidMap->CreateInstanceScript(false, "", 0);
        ASSERT_NE(TestInstanceScriptHook::InstanceDataSlot, nullptr);
        *TestInstanceScriptHook::InstanceDataSlot = new InstanceScript(RaidMap);
        TestInstanceScriptHook::SetTarget(nullptr);
        Script = RaidMap->GetInstanceScript();
    }

    void TearDown() override
    {
        EncounterPacketCapture::Reset(nullptr);
        TestInstanceScriptHook::SetTarget(nullptr);
        for (TestCreature* boss : _mapCreatures)
        {
            RaidMap->GetObjectsStore().Remove<Creature>(boss->GetGUID());
            boss->SetInWorld(false);
            boss->ResetMap();
            boss->SetTestMap(GetTestMap());
        }
        _mapCreatures.clear();

        for (TestPlayer* player : _mapPlayers)
        {
            player->SetSocialForTest(nullptr);
            player->GetObjectVisibilityContainer().CleanVisibilityReferences();
            if (player->IsInWorld())
                player->RemoveFromWorld();

            if (player->IsInGrid())
                player->RemoveFromGrid();

            player->ResetMap();
            player->SetMap(GetTestMap());
        }
        _mapPlayers.clear();

        delete RaidMap;
        RaidMap = nullptr;
        Script = nullptr;
        IntegrationTestFixture::TearDown();
    }

    TestCreature* SpawnBoss(ObjectGuid::LowType guidLow, uint32 entry)
    {
        TestCreature* boss = CreateTestCreature(guidLow, entry, TEST_FACTION_HOSTILE_TO_ALL);
        boss->SetInWorld(false);
        boss->ResetMap();
        boss->SetTestMap(RaidMap);
        boss->SetInWorld(true);
        RaidMap->GetObjectsStore().Insert<Creature>(boss->GetGUID(), boss);
        _mapCreatures.push_back(boss);
        return boss;
    }

    TestPlayer* PreparePlayer(ObjectGuid::LowType guidLow, std::string const& name)
    {
        TestPlayer* player = CreateTestPlayer(guidLow, name);
        player->SetSocialForTest(&_social);
        if (player->IsInWorld())
            player->RemoveFromWorld();

        player->ResetMap();
        player->SetMap(RaidMap);
        player->AddToWorld();
        _mapPlayers.push_back(player);
        return player;
    }

    TestInstanceMap* RaidMap = nullptr;
    InstanceScript* Script = nullptr;

private:
    PlayerSocial _social;
    std::vector<TestCreature*> _mapCreatures;
    std::vector<TestPlayer*> _mapPlayers;
};
}

TEST_F(InstanceEncounterFramesTest, EngagedBossFramesReplayOnMapEnter)
{
    TestCreature* bossA = SpawnBoss(100, 37970);
    TestCreature* bossB = SpawnBoss(101, 37972);
    TestCreature* bossC = SpawnBoss(102, 37973);
    TestCreature* despawnedBoss = SpawnBoss(103, 40142);

    Script->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, bossA, 1);
    Script->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, bossB, 2);
    Script->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, bossC, 3);
    Script->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, despawnedBoss, 4);
    Script->SendEncounterUnit(ENCOUNTER_FRAME_UPDATE_PRIORITY, bossA, 5);
    Script->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, bossB);

    RaidMap->GetObjectsStore().Remove<Creature>(despawnedBoss->GetGUID());
    despawnedBoss->SetInWorld(false);

    RaidMap->SetIsRaid(true);
    TestPlayer* entering = PreparePlayer(1, "Entering");
    EncounterPacketCapture::Reset(entering->GetSession());
    entering->SendInitialPacketsAfterAddToMap();

    ASSERT_EQ(EncounterPacketCapture::Packets.size(), 2u);
    EXPECT_EQ(EncounterPacketCapture::Packets[0].Type, uint32(ENCOUNTER_FRAME_ENGAGE));
    EXPECT_EQ(EncounterPacketCapture::Packets[0].Guid, bossA->GetGUID());
    EXPECT_EQ(EncounterPacketCapture::Packets[0].Priority, 5u);
    EXPECT_TRUE(EncounterPacketCapture::Packets[0].UnitKnown);
    EXPECT_EQ(EncounterPacketCapture::Packets[1].Type, uint32(ENCOUNTER_FRAME_ENGAGE));
    EXPECT_EQ(EncounterPacketCapture::Packets[1].Guid, bossC->GetGUID());
    EXPECT_EQ(EncounterPacketCapture::Packets[1].Priority, 3u);
    EXPECT_TRUE(EncounterPacketCapture::Packets[1].UnitKnown);
}

TEST_F(InstanceEncounterFramesTest, EngagedBossFramesReplayOnReconnect)
{
    TestCreature* bossA = SpawnBoss(200, 39863);
    TestCreature* bossB = SpawnBoss(201, 40142);

    Script->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, bossA, 1);
    Script->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, bossB, 2);
    Script->SendEncounterUnit(ENCOUNTER_FRAME_UPDATE_PRIORITY, bossB, 4);
    Script->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, bossA);

    RaidMap->SetIsRaid(true);
    TestPlayer* reconnecting = PreparePlayer(2, "Reconnecting");
    EncounterPacketCapture::Reset(reconnecting->GetSession());
    reconnecting->GetSession()->HandlePlayerLoginToCharInWorld(reconnecting);

    ASSERT_EQ(EncounterPacketCapture::Packets.size(), 1u);
    EXPECT_EQ(EncounterPacketCapture::Packets[0].Type, uint32(ENCOUNTER_FRAME_ENGAGE));
    EXPECT_EQ(EncounterPacketCapture::Packets[0].Guid, bossB->GetGUID());
    EXPECT_EQ(EncounterPacketCapture::Packets[0].Priority, 4u);
    EXPECT_TRUE(EncounterPacketCapture::Packets[0].UnitKnown);
}
