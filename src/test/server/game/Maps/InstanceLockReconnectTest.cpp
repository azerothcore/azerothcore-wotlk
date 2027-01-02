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

// Game headers first: IntegrationTestFixture.h has using namespace testing, whose Field and Optional clash with them
#include "DBCEnums.h"
#include "DBCStructure.h"
#include "Define.h"
#include "InstanceScript.h"
#include "Map.h"
#include "MotionMaster.h"
#include "MovementGenerator.h"
#include "ObjectGuid.h"
#include "Opcodes.h"
#include "Player.h"
#include "ScriptDefines/AllMapScript.h"
#include "ScriptDefines/ServerScript.h"
#include "SocialMgr.h"
#include "WorldPacket.h"
#include "WorldSession.h"

#include "IntegrationTestFixture.h"
#include "TestPlayer.h"
#include "gtest/gtest.h"
#include <cstddef>
#include <string>
#include <vector>

namespace
{
constexpr uint32 TEST_INSTANCE_ID = 96201;
constexpr uint32 UNSCRIPTED_INSTANCE_ID = 96202;

struct LockQueryRecord
{
    std::size_t Size = 0;
    uint32 TimeMs = 0;
    uint32 CompletedMask = 0;
    uint8 Extending = 0;
    bool AfterInitSelf = false;
    bool AfterInstanceDifficulty = false;
};

class LockQueryPacketCapture : public ServerScript
{
public:
    LockQueryPacketCapture() : ServerScript("LockQueryPacketCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (session != Session)
            return;

        switch (packet.GetOpcode())
        {
            case SMSG_INSTANCE_DIFFICULTY:
                InstanceDifficultySent = true;
                break;
            case SMSG_UPDATE_OBJECT:
            case SMSG_COMPRESSED_UPDATE_OBJECT:
                InitSelfSent = true;
                break;
            case SMSG_INSTANCE_LOCK_WARNING_QUERY:
            {
                WorldPacket copy(packet);
                LockQueryRecord record;
                record.Size = copy.size();
                copy >> record.TimeMs >> record.CompletedMask >> record.Extending;
                record.AfterInitSelf = InitSelfSent;
                record.AfterInstanceDifficulty = InstanceDifficultySent;
                Packets.push_back(record);
                break;
            }
            default:
                break;
        }
    }

    static void Reset(WorldSession* session)
    {
        if (session && !Instance)
            Instance = new LockQueryPacketCapture();

        Session = session;
        InitSelfSent = false;
        InstanceDifficultySent = false;
        Packets.clear();
    }

    inline static LockQueryPacketCapture* Instance = nullptr;
    inline static WorldSession* Session = nullptr;
    inline static bool InitSelfSent = false;
    inline static bool InstanceDifficultySent = false;
    inline static std::vector<LockQueryRecord> Packets;
};

class TestLockInstanceScriptHook : public AllMapScript
{
public:
    TestLockInstanceScriptHook()
        : AllMapScript("TestLockInstanceScriptHook", { ALLMAPHOOK_ON_BEFORE_CREATE_INSTANCE_SCRIPT }) { }

    void OnBeforeCreateInstanceScript(InstanceMap* instanceMap, InstanceScript** instanceData,
        bool /*load*/, std::string /*data*/, uint32 /*completedEncounterMask*/) override
    {
        if (instanceMap == TargetMap)
            InstanceDataSlot = instanceData;
    }

    static void SetTarget(InstanceMap* map)
    {
        if (map && !Instance)
            Instance = new TestLockInstanceScriptHook();

        TargetMap = map;
        InstanceDataSlot = nullptr;
    }

    inline static TestLockInstanceScriptHook* Instance = nullptr;
    inline static InstanceMap* TargetMap = nullptr;
    inline static InstanceScript** InstanceDataSlot = nullptr;
};

class TestLockInstanceMap : public InstanceMap
{
public:
    TestLockInstanceMap(uint32 instanceId, Map* parent)
        : InstanceMap(0, instanceId, RAID_DIFFICULTY_10MAN_NORMAL, parent), _fakeMapEntry{}
    {
        _fakeMapEntry.map_type = MAP_RAID;
        const_cast<MapEntry const*&>(i_mapEntry) = &_fakeMapEntry;
    }

private:
    MapEntry _fakeMapEntry;
};

class InstanceLockReconnectTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        if (!sMovementGeneratorRegistry->HasItem(IDLE_MOTION_TYPE))
            (new IdleMovementFactory())->RegisterSelf();

        RaidMap = new TestLockInstanceMap(TEST_INSTANCE_ID, GetTestMap());
        TestLockInstanceScriptHook::SetTarget(RaidMap);
        RaidMap->CreateInstanceScript(false, "", 0);
        ASSERT_NE(TestLockInstanceScriptHook::InstanceDataSlot, nullptr);
        *TestLockInstanceScriptHook::InstanceDataSlot = new InstanceScript(RaidMap);
        TestLockInstanceScriptHook::SetTarget(nullptr);
        Script = RaidMap->GetInstanceScript();
    }

    void TearDown() override
    {
        LockQueryPacketCapture::Reset(nullptr);
        TestLockInstanceScriptHook::SetTarget(nullptr);

        for (TestPlayer* player : _mapPlayers)
        {
            player->SetPendingBind(0, 0);
            player->SetSocialForTest(nullptr);
            if (player->IsInWorld())
                player->RemoveFromWorld();

            player->ResetMap();
            player->SetMap(GetTestMap());
        }
        _mapPlayers.clear();

        delete UnscriptedMap;
        UnscriptedMap = nullptr;

        delete RaidMap;
        RaidMap = nullptr;
        Script = nullptr;

        IntegrationTestFixture::TearDown();
    }

    TestPlayer* PreparePlayer(ObjectGuid::LowType guidLow, std::string const& name, Map* map)
    {
        TestPlayer* player = CreateTestPlayer(guidLow, name);
        player->SetSocialForTest(&_social);
        player->SetLevel(80);
        player->SetMaxHealth(1000);
        player->SetHealth(1000);
        player->SetZoneAndAreaForTest(0, 0);
        player->Relocate(0.0f, 0.0f, 0.0f, 0.0f);
        if (player->IsInWorld())
            player->RemoveFromWorld();

        player->ResetMap();
        player->SetMap(map);
        player->AddToWorld();
        player->GetMotionMaster()->Initialize();
        _mapPlayers.push_back(player);
        return player;
    }

    TestLockInstanceMap* RaidMap = nullptr;
    TestLockInstanceMap* UnscriptedMap = nullptr;
    InstanceScript* Script = nullptr;

private:
    PlayerSocial _social;
    std::vector<TestPlayer*> _mapPlayers;
};
} // namespace

TEST_F(InstanceLockReconnectTest, ResendsRemainingTimeAndCompletedEncountersAfterEnteringWorld)
{
    Script->SetCompletedEncountersMask(0x5u, false);

    TestPlayer* reconnecting = PreparePlayer(1, "Reconnecting", RaidMap);
    reconnecting->SetPendingBind(TEST_INSTANCE_ID, 60000);
    reconnecting->Update(22500);
    ASSERT_EQ(reconnecting->GetPendingBindTimer(), 37500u);

    LockQueryPacketCapture::Reset(reconnecting->GetSession());
    reconnecting->GetSession()->HandlePlayerLoginToCharInWorld(reconnecting);

    ASSERT_EQ(LockQueryPacketCapture::Packets.size(), 1u);
    EXPECT_EQ(LockQueryPacketCapture::Packets[0].Size, 9u);
    EXPECT_EQ(LockQueryPacketCapture::Packets[0].TimeMs, 37500u);
    EXPECT_EQ(LockQueryPacketCapture::Packets[0].CompletedMask, 0x5u);
    EXPECT_EQ(LockQueryPacketCapture::Packets[0].Extending, 0u);
    EXPECT_TRUE(LockQueryPacketCapture::Packets[0].AfterInstanceDifficulty);
    EXPECT_TRUE(LockQueryPacketCapture::Packets[0].AfterInitSelf);
    EXPECT_EQ(reconnecting->GetPendingBind(), TEST_INSTANCE_ID);
    EXPECT_EQ(reconnecting->GetPendingBindTimer(), 37500u);
}

TEST_F(InstanceLockReconnectTest, ResendsZeroEncounterMaskWithoutInstanceScript)
{
    UnscriptedMap = new TestLockInstanceMap(UNSCRIPTED_INSTANCE_ID, GetTestMap());
    ASSERT_EQ(UnscriptedMap->GetInstanceScript(), nullptr);

    TestPlayer* reconnecting = PreparePlayer(2, "Unscripted", UnscriptedMap);
    reconnecting->SetPendingBind(UNSCRIPTED_INSTANCE_ID, 41000);

    LockQueryPacketCapture::Reset(reconnecting->GetSession());
    reconnecting->GetSession()->HandlePlayerLoginToCharInWorld(reconnecting);

    ASSERT_EQ(LockQueryPacketCapture::Packets.size(), 1u);
    EXPECT_EQ(LockQueryPacketCapture::Packets[0].Size, 9u);
    EXPECT_EQ(LockQueryPacketCapture::Packets[0].TimeMs, 41000u);
    EXPECT_EQ(LockQueryPacketCapture::Packets[0].CompletedMask, 0u);
    EXPECT_EQ(LockQueryPacketCapture::Packets[0].Extending, 0u);
    EXPECT_TRUE(LockQueryPacketCapture::Packets[0].AfterInitSelf);
}

TEST_F(InstanceLockReconnectTest, ResendsOnlyForMatchingInstanceWithPositiveTimer)
{
    Script->SetCompletedEncountersMask(0x3u, false);

    TestPlayer* reconnecting = PreparePlayer(3, "Guarded", RaidMap);

    reconnecting->SetPendingBind(TEST_INSTANCE_ID + 1, 30000);
    LockQueryPacketCapture::Reset(reconnecting->GetSession());
    reconnecting->GetSession()->HandlePlayerLoginToCharInWorld(reconnecting);
    EXPECT_TRUE(LockQueryPacketCapture::Packets.empty());

    reconnecting->SetPendingBind(TEST_INSTANCE_ID, 0);
    LockQueryPacketCapture::Reset(reconnecting->GetSession());
    reconnecting->GetSession()->HandlePlayerLoginToCharInWorld(reconnecting);
    EXPECT_TRUE(LockQueryPacketCapture::Packets.empty());

    reconnecting->SetPendingBind(TEST_INSTANCE_ID, 15000);
    LockQueryPacketCapture::Reset(reconnecting->GetSession());
    reconnecting->GetSession()->HandlePlayerLoginToCharInWorld(reconnecting);

    ASSERT_EQ(LockQueryPacketCapture::Packets.size(), 1u);
    EXPECT_EQ(LockQueryPacketCapture::Packets[0].TimeMs, 15000u);
    EXPECT_EQ(LockQueryPacketCapture::Packets[0].CompletedMask, 0x3u);
    EXPECT_EQ(LockQueryPacketCapture::Packets[0].Extending, 0u);
}
