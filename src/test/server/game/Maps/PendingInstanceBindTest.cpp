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
#include "Common.h"
#include "CreatureData.h"
#include "DatabaseEnv.h"
#include "DBCEnums.h"
#include "DBCStores.h"
#include "DBCStructure.h"
#include "Define.h"
#include "GameTime.h"
#include "Group.h"
#include "GroupMgr.h"
#include "InstancePackets.h"
#include "InstanceSaveMgr.h"
#include "LootMgr.h"
#include "Map.h"
#include "MotionMaster.h"
#include "MovementGenerator.h"
#include "ObjectAccessor.h"
#include "ObjectGuid.h"
#include "Opcodes.h"
#include "Player.h"
#include "ScriptDefines/PlayerScript.h"
#include "ScriptDefines/ServerScript.h"
#include "SharedDefines.h"
#include "SQLOperation.h"
#include "Unit.h"
#include "WorldPacket.h"
#include "WorldSession.h"

#include "TestCreature.h"
#include "TestMap.h"
#include "TestPlayer.h"
#include "IntegrationTestFixture.h"
#include "gtest/gtest.h"
#include <ctime>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace
{
constexpr uint32 TEST_MAP_ID = MAP_UTGARDE_KEEP;
constexpr uint32 TEST_INSTANCE_ID = 96101;
constexpr uint32 OTHER_INSTANCE_ID = 96102;
constexpr uint32 TEST_BOSS_ENTRY = 96111;

struct LootResponseRecord
{
    WorldSession* Session = nullptr;
    ObjectGuid LootGuid;
    uint8 LootType = 0;
    uint8 Error = 0;
};

class PendingBindPacketCapture : public ServerScript
{
public:
    PendingBindPacketCapture() : ServerScript("PendingBindPacketCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (!Capturing)
            return;

        switch (packet.GetOpcode())
        {
            case SMSG_INSTANCE_SAVE_CREATED:
                SaveCreatedSessions.push_back(session);
                break;
            case SMSG_LOOT_RESPONSE:
            {
                WorldPacket copy(packet);
                ObjectGuid guid;
                uint8 lootType = 0;
                uint8 error = 0;
                copy >> guid >> lootType;
                if (lootType == LOOT_NONE && copy.rpos() < copy.size())
                    copy >> error;

                LootResponses.push_back({ session, guid, lootType, error });
                break;
            }
            default:
                break;
        }
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new PendingBindPacketCapture();
    }

    static void Clear()
    {
        SaveCreatedSessions.clear();
        LootResponses.clear();
    }

    inline static PendingBindPacketCapture* Instance = nullptr;
    inline static bool Capturing = false;
    inline static std::vector<WorldSession*> SaveCreatedSessions;
    inline static std::vector<LootResponseRecord> LootResponses;
};

class RepopAtGraveyardProbe : public PlayerScript
{
public:
    RepopAtGraveyardProbe() : PlayerScript("RepopAtGraveyardProbe", { PLAYERHOOK_CAN_REPOP_AT_GRAVEYARD }) { }

    [[nodiscard]] bool OnPlayerCanRepopAtGraveyard(Player* /*player*/) override
    {
        if (!Active)
            return true;

        ++Count;
        return false;
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new RepopAtGraveyardProbe();
    }

    inline static RepopAtGraveyardProbe* Instance = nullptr;
    inline static bool Active = false;
    inline static uint32 Count = 0;
};

class TestInstanceGroup : public Group
{
public:
    TestInstanceGroup(ObjectGuid::LowType guidLow, std::vector<Player*> const& members)
    {
        m_guid = ObjectGuid::Create<HighGuid::Group>(guidLow);
        m_leaderGuid = members.front()->GetGUID();
        m_groupType = GROUPTYPE_NORMAL;
        m_lootMethod = GROUP_LOOT;
        m_lootThreshold = ITEM_QUALITY_UNCOMMON;

        for (Player* member : members)
        {
            m_memberSlots.push_back({ member->GetGUID(), member->GetName(), 0, 0, 0 });
            member->SetGroup(this, 0);
        }
    }
};

class TestBossCreature : public TestCreature
{
public:
    void SetBossTemplate(CreatureTemplate const* tmpl) { m_creatureInfo = tmpl; }
};

void DrainQueuedCharacterOperations()
{
    while (SQLOperation* op = CharacterDatabase.PopQueuedOperationForTest())
        delete op;
}

void SendLockResponse(Player* player, bool accept)
{
    WorldPacket data(CMSG_INSTANCE_LOCK_RESPONSE, 1);
    data << uint8(accept ? 1 : 0);
    WorldPackets::Instance::InstanceLockResponse packet(std::move(data));
    packet.Read();
    player->GetSession()->HandleInstanceLockResponse(packet);
}

class PendingInstanceBindTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        PendingBindPacketCapture::EnsureRegistered();
        PendingBindPacketCapture::Clear();
        RepopAtGraveyardProbe::EnsureRegistered();
        RepopAtGraveyardProbe::Count = 0;
        RepopAtGraveyardProbe::Active = true;

        CharacterDatabase.InitPreparedStatementSizesForTest(MAX_CHARACTERDATABASE_STATEMENTS, 32);
        DrainQueuedCharacterOperations();

        if (!sMovementGeneratorRegistry->HasItem(IDLE_MOTION_TYPE))
            (new IdleMovementFactory())->RegisterSelf();

        EnsureHeroicDungeonMap(TEST_MAP_ID);

        time_t const now = GameTime::GetGameTime().count();
        sInstanceSaveMgr->SetResetTimeFor(TEST_MAP_ID, DUNGEON_DIFFICULTY_HEROIC, now + DAY);
        sInstanceSaveMgr->SetExtendedResetTimeFor(TEST_MAP_ID, DUNGEON_DIFFICULTY_HEROIC, now + 2 * DAY);

        HeroicSave = sInstanceSaveMgr->AddInstanceSave(TEST_MAP_ID, TEST_INSTANCE_ID, DUNGEON_DIFFICULTY_HEROIC, true);
        ASSERT_NE(HeroicSave, nullptr);
        HeroicSave->SetCanReset(false);

        HeroicMap = new InstanceMap(TEST_MAP_ID, TEST_INSTANCE_ID, DUNGEON_DIFFICULTY_HEROIC, GetTestMap());

        Killer = CreateInstancePlayer(96101, "Killer");
        Latecomer = CreateInstancePlayer(96102, "Latecomer");
        ThirdMember = CreateInstancePlayer(96103, "ThirdMember");

        GroupObj = std::make_unique<TestInstanceGroup>(96101, std::vector<Player*>{ Killer, Latecomer, ThirdMember });
        sGroupMgr->AddGroup(GroupObj.get());
        GroupObj->SetLooterGuid(Latecomer->GetGUID());

        sInstanceSaveMgr->PlayerBindToInstance(Killer->GetGUID(), HeroicSave, true, Killer);
        sInstanceSaveMgr->PlayerBindToInstance(Latecomer->GetGUID(), HeroicSave, false, Latecomer);
        sInstanceSaveMgr->PlayerBindToInstance(ThirdMember->GetGUID(), HeroicSave, false, ThirdMember);

        _bossTemplate = std::make_unique<CreatureTemplate>();
        _bossTemplate->Entry = TEST_BOSS_ENTRY;
        _bossTemplate->faction = TEST_FACTION_HOSTILE_TO_ALL;
        _bossTemplate->minlevel = 80;
        _bossTemplate->maxlevel = 80;
        _bossTemplate->unit_class = CLASS_WARRIOR;
        _bossTemplate->DamageModifier = 1.0f;
        _bossTemplate->BaseAttackTime = 2000;
        _bossTemplate->RangeAttackTime = 2000;
        _bossTemplate->BaseVariance = 1.0f;
        _bossTemplate->RangeVariance = 1.0f;
        _bossTemplate->ModHealth = 1.0f;
        _bossTemplate->mingold = 100;
        _bossTemplate->maxgold = 100;
        _bossTemplate->flags_extra = CREATURE_FLAG_EXTRA_INSTANCE_BIND;

        Boss = std::make_unique<TestBossCreature>();
        Boss->ForceInitValues(96120, TEST_BOSS_ENTRY);
        Boss->SetBossTemplate(_bossTemplate.get());
        Boss->SetTestMap(HeroicMap);
        Boss->Relocate(0.0f, 0.0f, 0.0f, 0.0f);
        Boss->SetInWorld(true);
        Boss->SetAlive(true);
        Boss->SetPhase(1);
        Boss->SetFaction(TEST_FACTION_HOSTILE_TO_ALL);
        Boss->SetLevel(80);
        Boss->SetMaxHealth(1000);
        Boss->SetHealth(1000);
        Boss->InitializeThreatManager();
        Boss->AddUnitMovementFlag(MOVEMENTFLAG_ROOT);
        HeroicMap->GetObjectsStore().Insert<Creature>(Boss->GetGUID(), Boss.get());

        Boss->SetLootRecipient(Killer, true);
        Boss->AddAllowedLooter(Killer->GetGUID());
        Boss->AddAllowedLooter(Latecomer->GetGUID());
        Boss->AddAllowedLooter(ThirdMember->GetGUID());
        Boss->LowerPlayerDamageReq(Boss->GetMaxHealth());

        PendingBindPacketCapture::Clear();
        PendingBindPacketCapture::Capturing = true;
    }

    void TearDown() override
    {
        PendingBindPacketCapture::Capturing = false;
        PendingBindPacketCapture::Clear();
        RepopAtGraveyardProbe::Active = false;
        RepopAtGraveyardProbe::Count = 0;

        if (Boss)
        {
            Boss->loot.clear();
            Boss->CleanupCombatState();
            HeroicMap->GetObjectsStore().Remove<Creature>(Boss->GetGUID());
            Boss->ResetMap();
            Boss->SetTestMap(GetTestMap());
            Boss.reset();
        }

        _bossTemplate.reset();

        for (TestPlayer* player : _instancePlayers)
            player->SetGroup(nullptr);

        if (GroupObj)
        {
            sGroupMgr->RemoveGroup(GroupObj.get());
            GroupObj.reset();
        }

        for (TestPlayer* player : _instancePlayers)
            sInstanceSaveMgr->PlayerUnbindInstance(player->GetGUID(), TEST_MAP_ID, DUNGEON_DIFFICULTY_HEROIC, false);

        for (TestPlayer* player : _instancePlayers)
        {
            player->GetCombatManager().EndAllCombat();
            ObjectAccessor::RemoveObject<Player>(player);
            if (player->IsInWorld())
                player->RemoveFromWorld();

            player->ResetMap();
            player->SetMap(GetTestMap());
        }
        _instancePlayers.clear();

        delete HeroicMap;
        HeroicMap = nullptr;
        HeroicSave = nullptr;

        for (uint32 key : _addedMapDifficulties)
            sMapDifficultyMap.erase(key);
        _addedMapDifficulties.clear();

        DrainQueuedCharacterOperations();
        IntegrationTestFixture::TearDown();
    }

    void EnsureHeroicDungeonMap(uint32 mapId)
    {
        if (!sMapStore.LookupEntry(mapId))
        {
            MapEntry* map = new MapEntry{};
            map->MapID = mapId;
            map->map_type = MAP_INSTANCE;
            map->entrance_map = -1;
            sMapStore.SetEntry(mapId, map);
        }

        uint32 const heroicKey = MAKE_PAIR32(mapId, DUNGEON_DIFFICULTY_HEROIC);
        if (!sMapDifficultyMap.contains(heroicKey))
        {
            sMapDifficultyMap[heroicKey] = MapDifficulty(DAY, 5, false);
            _addedMapDifficulties.push_back(heroicKey);
        }
    }

    TestPlayer* CreateInstancePlayer(ObjectGuid::LowType guidLow, std::string const& name)
    {
        TestPlayer* player = CreateTestPlayer(guidLow, name);
        player->SetName(name);
        player->SetPhaseMask(1, false);
        player->SetLevel(80);
        player->SetMaxHealth(1000);
        player->SetHealth(1000);
        player->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
        player->SetZoneAndAreaForTest(0, 0);
        player->Relocate(0.0f, 0.0f, 0.0f, 0.0f);
        if (player->IsInWorld())
            player->RemoveFromWorld();

        player->ResetMap();
        player->SetMap(HeroicMap);
        player->AddToWorld();
        player->GetMotionMaster()->Initialize();
        ObjectAccessor::AddObject<Player>(player);
        sInstanceSaveMgr->PlayerCreateBoundInstancesMaps(player->GetGUID());
        _instancePlayers.push_back(player);
        return player;
    }

    static uint32 SaveCreatedCount(Player const* player)
    {
        uint32 count = 0;
        for (WorldSession* session : PendingBindPacketCapture::SaveCreatedSessions)
            if (session == player->GetSession())
                ++count;

        return count;
    }

    static std::vector<LootResponseRecord> LootResponsesFor(Player const* player)
    {
        std::vector<LootResponseRecord> matches;
        for (LootResponseRecord const& record : PendingBindPacketCapture::LootResponses)
            if (record.Session == player->GetSession())
                matches.push_back(record);

        return matches;
    }

    InstanceSave* HeroicSave = nullptr;
    InstanceMap* HeroicMap = nullptr;
    TestPlayer* Killer = nullptr;
    TestPlayer* Latecomer = nullptr;
    TestPlayer* ThirdMember = nullptr;
    std::unique_ptr<TestInstanceGroup> GroupObj;
    std::unique_ptr<TestBossCreature> Boss;

private:
    std::unique_ptr<CreatureTemplate> _bossTemplate;
    std::vector<TestPlayer*> _instancePlayers;
    std::vector<uint32> _addedMapDifficulties;
};
} // namespace

// cppcheck-suppress syntaxError
TEST_F(PendingInstanceBindTest, BossKillEndsPendingBindAllowsLootAndSendsOneSaveNotice)
{
    Latecomer->SetPendingBind(TEST_INSTANCE_ID, 60000);

    Unit::Kill(Killer, Boss.get());

    EXPECT_FALSE(Latecomer->HasPendingBind());
    EXPECT_TRUE(sInstanceSaveMgr->PlayerIsPermBoundToInstance(
        Latecomer->GetGUID(), TEST_MAP_ID, DUNGEON_DIFFICULTY_HEROIC));
    EXPECT_EQ(Boss->GetLootRecipientGUID(), Latecomer->GetGUID());
    EXPECT_TRUE(Latecomer->isAllowedToLoot(Boss.get()));
    EXPECT_TRUE(Latecomer->IsAtLootRewardDistance(Boss.get()));

    Latecomer->SendLoot(Boss->GetGUID(), LOOT_CORPSE);
    EXPECT_EQ(Latecomer->GetLootGUID(), Boss->GetGUID());
    std::vector<LootResponseRecord> responses = LootResponsesFor(Latecomer);
    ASSERT_EQ(responses.size(), 1u);
    EXPECT_EQ(responses[0].LootType, uint8(LOOT_CORPSE));

    EXPECT_EQ(SaveCreatedCount(Latecomer), 1u);

    Latecomer->Update(30000);
    Latecomer->Update(30001);
    EXPECT_EQ(SaveCreatedCount(Latecomer), 1u);
}

// cppcheck-suppress syntaxError
TEST_F(PendingInstanceBindTest, LateLockResponsesAfterBossKillAreIgnored)
{
    Latecomer->SetPendingBind(TEST_INSTANCE_ID, 60000);
    ThirdMember->SetPendingBind(TEST_INSTANCE_ID, 60000);

    Unit::Kill(Killer, Boss.get());

    SendLockResponse(Latecomer, true);
    SendLockResponse(ThirdMember, false);

    EXPECT_EQ(SaveCreatedCount(Latecomer), 1u);
    EXPECT_EQ(SaveCreatedCount(ThirdMember), 1u);
    EXPECT_EQ(RepopAtGraveyardProbe::Count, 0u);
}

// cppcheck-suppress syntaxError
TEST_F(PendingInstanceBindTest, PermanentBindClearsOnlyMatchingInstancePendingBind)
{
    Latecomer->SetPendingBind(TEST_INSTANCE_ID, 60000);
    ThirdMember->SetPendingBind(OTHER_INSTANCE_ID, 60000);

    sInstanceSaveMgr->PlayerBindToInstance(Latecomer->GetGUID(), HeroicSave, true, Latecomer);
    sInstanceSaveMgr->PlayerBindToInstance(ThirdMember->GetGUID(), HeroicSave, true, ThirdMember);

    EXPECT_FALSE(Latecomer->HasPendingBind());
    EXPECT_TRUE(ThirdMember->HasPendingBind());
    EXPECT_EQ(ThirdMember->GetPendingBind(), OTHER_INSTANCE_ID);
}
