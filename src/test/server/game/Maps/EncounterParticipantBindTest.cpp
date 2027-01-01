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
#include "CharacterCache.h"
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
#include "InstanceSaveMgr.h"
#include "Item.h"
#include "ItemTemplate.h"
#include "LootMgr.h"
#include "LootStore.h"
#include "Map.h"
#include "MotionMaster.h"
#include "MovementGenerator.h"
#include "ObjectAccessor.h"
#include "ObjectGuid.h"
#include "ObjectMgr.h"
#include "Opcodes.h"
#include "Player.h"
#include "ScriptDefines/ServerScript.h"
#include "SharedDefines.h"
#include "SQLOperation.h"
#include "Unit.h"
#include "WorldConfig.h"
#include "WorldPacket.h"
#include "WorldSession.h"

#include "IntegrationTestFixture.h"
#include "TestCreature.h"
#include "TestMap.h"
#include "TestPlayer.h"
#include "gtest/gtest.h"
#include <algorithm>
#include <ctime>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace
{
constexpr uint32 TEST_MAP_ID = MAP_UTGARDE_KEEP;
constexpr uint32 TEST_INSTANCE_ID = 96201;
constexpr uint32 OTHER_INSTANCE_ID = 96202;
constexpr uint32 TEST_BOSS_ENTRY = 96211;
constexpr uint32 TEST_BOSS_LOOT_ID = 96250;
constexpr uint32 TEST_BOP_ITEM_ID = 96251;
constexpr uint32 TEST_ALLIANCE_BOP_ITEM_ID = 96252;
constexpr uint32 TEST_HORDE_BOP_ITEM_ID = 96253;
constexpr uint32 TEST_QUEST_STARTER_ITEM_ID = 96254;
constexpr uint32 TEST_BOP_RECIPE_ITEM_ID = 96255;
constexpr uint32 TEST_HIDDEN_RECIPE_ITEM_ID = 96256;
constexpr uint32 TEST_CURRENCY_TOKEN_ID = 96257;
constexpr uint32 TEST_ITEM_ID_END = 96258;
constexpr ObjectGuid::LowType UNSEEN_OFFLINE_GUID_LOW = 96299;
constexpr ObjectGuid::LowType HORDE_OFFLINE_GUID_LOW = 96298;

class ParticipantBindPacketCapture : public ServerScript
{
public:
    ParticipantBindPacketCapture() : ServerScript("ParticipantBindPacketCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (!Capturing)
            return;

        if (packet.GetOpcode() == SMSG_INSTANCE_SAVE_CREATED)
            SaveCreatedSessions.push_back(session);
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new ParticipantBindPacketCapture();
    }

    static void Clear()
    {
        SaveCreatedSessions.clear();
    }

    inline static ParticipantBindPacketCapture* Instance = nullptr;
    inline static bool Capturing = false;
    inline static std::vector<WorldSession*> SaveCreatedSessions;
};

class TestParticipantGroup : public Group
{
public:
    TestParticipantGroup(ObjectGuid::LowType guidLow, std::vector<Player*> const& members, LootMethod lootMethod = MASTER_LOOT)
    {
        m_guid = ObjectGuid::Create<HighGuid::Group>(guidLow);
        m_leaderGuid = members.front()->GetGUID();
        m_groupType = GROUPTYPE_NORMAL;
        m_lootMethod = lootMethod;
        m_masterLooterGuid = members.front()->GetGUID();
        m_lootThreshold = ITEM_QUALITY_UNCOMMON;

        for (Player* member : members)
        {
            m_memberSlots.push_back({ member->GetGUID(), member->GetName(), 0, 0, 0 });
            member->SetGroup(this, 0);
        }
    }

    void SetTestLootMethod(LootMethod method) { m_lootMethod = method; }

    void AddOfflineMemberSlot(ObjectGuid guid, std::string const& name)
    {
        m_memberSlots.push_back({ guid, name, 0, 0, 0 });
    }

    void RemoveMemberSlot(ObjectGuid guid)
    {
        std::erase_if(m_memberSlots, [guid](MemberSlot const& slot) { return slot.guid == guid; });
    }
};

class TestParticipantBoss : public TestCreature
{
public:
    void SetBossTemplate(CreatureTemplate const* tmpl) { m_creatureInfo = tmpl; }
};

void DrainQueuedCharacterOperations()
{
    while (SQLOperation* op = CharacterDatabase.PopQueuedOperationForTest())
        delete op;
}

ItemTemplate MakeTestBopTemplate(uint32 entry, ItemFlags2 flags2 = ItemFlags2(0))
{
    ItemTemplate tmpl{};
    tmpl.ItemId = entry;
    tmpl.Class = ITEM_CLASS_ARMOR;
    tmpl.SubClass = ITEM_SUBCLASS_ARMOR_CLOTH;
    tmpl.InventoryType = INVTYPE_CHEST;
    tmpl.Quality = ITEM_QUALITY_EPIC;
    tmpl.Bonding = BIND_WHEN_PICKED_UP;
    tmpl.Stackable = 1;
    tmpl.ItemLevel = 200;
    tmpl.Flags2 = flags2;
    return tmpl;
}
} // namespace

class EncounterParticipantBindTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        ON_CALL(*GetWorldMock(), getBoolConfig(CONFIG_SET_BOP_ITEM_TRADEABLE)).WillByDefault(Return(true));
        ON_CALL(*GetWorldMock(), getFloatConfig(RATE_DROP_ITEM_EPIC)).WillByDefault(Return(1.0f));
        ON_CALL(*GetWorldMock(), getFloatConfig(RATE_DROP_ITEM_RARE)).WillByDefault(Return(1.0f));
        ON_CALL(*GetWorldMock(), getFloatConfig(RATE_DROP_ITEM_NORMAL)).WillByDefault(Return(1.0f));
        ON_CALL(*GetWorldMock(), getFloatConfig(RATE_DROP_MONEY)).WillByDefault(Return(1.0f));
        ON_CALL(*GetWorldMock(), getFloatConfig(CONFIG_GROUP_XP_DISTANCE)).WillByDefault(Return(74.0f));

        ParticipantBindPacketCapture::EnsureRegistered();
        ParticipantBindPacketCapture::Clear();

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
        HeroicSave->SetCanReset(true);

        HeroicMap = new InstanceMap(TEST_MAP_ID, TEST_INSTANCE_ID, DUNGEON_DIFFICULTY_HEROIC, GetTestMap());

        Killer = CreateManagedPlayer(96201, "Killer", HeroicMap);
        Leaver = CreateManagedPlayer(96202, "Leaver", HeroicMap);
        OfflineMember = CreateManagedPlayer(96203, "OfflineMember", HeroicMap);
        NeverEntered = CreateManagedPlayer(96204, "NeverEntered", GetTestMap());

        GroupObj = std::make_unique<TestParticipantGroup>(96201, std::vector<Player*>{ Killer, Leaver, OfflineMember, NeverEntered });
        sGroupMgr->AddGroup(GroupObj.get());

        sInstanceSaveMgr->PlayerBindToInstance(Killer->GetGUID(), HeroicSave, false, Killer);
        sInstanceSaveMgr->PlayerBindToInstance(Leaver->GetGUID(), HeroicSave, false, Leaver);
        sInstanceSaveMgr->PlayerBindToInstance(OfflineMember->GetGUID(), HeroicSave, false, OfflineMember);

        BossTemplate = std::make_unique<CreatureTemplate>();
        BossTemplate->Entry = TEST_BOSS_ENTRY;
        BossTemplate->faction = TEST_FACTION_HOSTILE_TO_ALL;
        BossTemplate->minlevel = 80;
        BossTemplate->maxlevel = 80;
        BossTemplate->unit_class = CLASS_WARRIOR;
        BossTemplate->DamageModifier = 1.0f;
        BossTemplate->BaseAttackTime = 2000;
        BossTemplate->RangeAttackTime = 2000;
        BossTemplate->BaseVariance = 1.0f;
        BossTemplate->RangeVariance = 1.0f;
        BossTemplate->ModHealth = 1.0f;
        BossTemplate->mingold = 100;
        BossTemplate->maxgold = 100;
        BossTemplate->type_flags = CREATURE_TYPE_FLAG_BOSS_MOB;
        BossTemplate->flags_extra = CREATURE_FLAG_EXTRA_INSTANCE_BIND;

        Boss = std::make_unique<TestParticipantBoss>();
        Boss->ForceInitValues(96220, TEST_BOSS_ENTRY);
        Boss->SetBossTemplate(BossTemplate.get());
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

        // Pull boss while Killer, Leaver, and OfflineMember are inside and NeverEntered is outside
        Boss->SetLootRecipient(Killer, true);
        Boss->LowerPlayerDamageReq(Boss->GetMaxHealth());

        ParticipantBindPacketCapture::Clear();
        ParticipantBindPacketCapture::Capturing = true;
    }

    void TearDown() override
    {
        ParticipantBindPacketCapture::Capturing = false;
        ParticipantBindPacketCapture::Clear();

        if (Boss)
        {
            Boss->loot.clear();
            Boss->CleanupCombatState();
            HeroicMap->GetObjectsStore().Remove<Creature>(Boss->GetGUID());
            Boss->ResetMap();
            Boss->SetTestMap(GetTestMap());
            Boss.reset();
        }

        RemoveBossLootTemplate();
        RemoveRegisteredItemTemplates();
        RemoveRegisteredCacheEntries();
        RemoveRegisteredRaces();

        BossTemplate.reset();

        for (TestPlayer* player : _managedPlayers)
            player->SetGroup(nullptr);

        if (OtherGroup)
        {
            sGroupMgr->RemoveGroup(OtherGroup.get());
            OtherGroup.reset();
        }

        if (GroupObj)
        {
            sGroupMgr->RemoveGroup(GroupObj.get());
            GroupObj.reset();
        }

        for (ObjectGuid const& guid : ExtraBoundGuids)
            if (sInstanceSaveMgr->PlayerGetBoundInstance(guid, TEST_MAP_ID, DUNGEON_DIFFICULTY_HEROIC))
                sInstanceSaveMgr->PlayerUnbindInstance(guid, TEST_MAP_ID, DUNGEON_DIFFICULTY_HEROIC, false);
        ExtraBoundGuids.clear();

        for (TestPlayer* player : _managedPlayers)
            if (sInstanceSaveMgr->PlayerGetBoundInstance(player->GetGUID(), TEST_MAP_ID, DUNGEON_DIFFICULTY_HEROIC))
                sInstanceSaveMgr->PlayerUnbindInstance(player->GetGUID(), TEST_MAP_ID, DUNGEON_DIFFICULTY_HEROIC, false);

        for (TestPlayer* player : _managedPlayers)
        {
            player->GetCombatManager().EndAllCombat();
            if (ObjectAccessor::FindConnectedPlayer(player->GetGUID()))
                ObjectAccessor::RemoveObject<Player>(player);

            if (player->IsInWorld())
                player->RemoveFromWorld();

            player->ResetMap();
            player->SetMap(GetTestMap());
        }
        _managedPlayers.clear();

        if (OtherMap)
        {
            delete OtherMap;
            OtherMap = nullptr;
            OtherSave = nullptr;
        }
        else if (OtherSave)
        {
            sInstanceSaveMgr->DeleteInstanceSaveIfNeeded(OTHER_INSTANCE_ID, true);
            OtherSave = nullptr;
        }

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

    TestPlayer* CreateManagedPlayer(ObjectGuid::LowType guidLow, std::string const& name, Map* map)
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
        player->SetMap(map);
        player->AddToWorld();
        player->GetMotionMaster()->Initialize();
        ObjectAccessor::AddObject<Player>(player);
        sInstanceSaveMgr->PlayerCreateBoundInstancesMaps(player->GetGUID());
        _managedPlayers.push_back(player);
        return player;
    }

    void MovePlayerToMap(TestPlayer* player, Map* map)
    {
        if (player->IsInWorld())
            player->RemoveFromWorld();

        player->ResetMap();
        player->SetMap(map);
        player->AddToWorld();
    }

    void DisconnectPlayer(TestPlayer* player)
    {
        player->SetGroup(nullptr);
        ObjectAccessor::RemoveObject<Player>(player);
        if (player->IsInWorld())
            player->RemoveFromWorld();

        player->ResetMap();
        player->SetMap(GetTestMap());
    }

    void RegisterItemTemplate(ItemTemplate const& tmpl)
    {
        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        if (!_savedOldTemplateSize)
        {
            _oldTemplateSize = templates->size();
            _savedOldTemplateSize = true;
        }

        if (templates->size() < TEST_ITEM_ID_END)
            templates->resize(TEST_ITEM_ID_END, nullptr);

        _registeredTemplates.push_back(std::make_unique<ItemTemplate>(tmpl));
        (*templates)[tmpl.ItemId] = _registeredTemplates.back().get();
    }

    void RemoveRegisteredItemTemplates()
    {
        if (!_savedOldTemplateSize)
            return;

        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        for (std::unique_ptr<ItemTemplate> const& tmpl : _registeredTemplates)
            (*templates)[tmpl->ItemId] = nullptr;

        _registeredTemplates.clear();
        templates->resize(_oldTemplateSize);
        _savedOldTemplateSize = false;
    }

    void SetBossLootTemplate(std::vector<uint32> const& itemIds)
    {
        RemoveBossLootTemplate();
        auto* lootTemplate = new LootTemplate();
        for (uint32 itemId : itemIds)
            lootTemplate->AddEntry(new LootStoreItem(itemId, 0, 100.0f, false, LOOT_MODE_DEFAULT, 0, 1, 1));

        LootTemplates_Creature.m_LootTemplates[TEST_BOSS_LOOT_ID] = lootTemplate;
        BossTemplate->lootid = TEST_BOSS_LOOT_ID;
    }

    void RemoveBossLootTemplate()
    {
        auto itr = LootTemplates_Creature.m_LootTemplates.find(TEST_BOSS_LOOT_ID);
        if (itr == LootTemplates_Creature.m_LootTemplates.end())
            return;

        delete itr->second;
        LootTemplates_Creature.m_LootTemplates.erase(itr);
    }

    void RegisterRace(uint8 raceId, uint32 teamId)
    {
        if (sChrRacesStore.LookupEntry(raceId))
            return;

        auto* entry = new ChrRacesEntry{};
        entry->RaceID = raceId;
        entry->TeamID = teamId;
        sChrRacesStore.SetEntry(raceId, entry);
        _addedRaces.push_back(raceId);
    }

    void RemoveRegisteredRaces()
    {
        for (uint8 raceId : _addedRaces)
            sChrRacesStore.SetEntry(raceId, nullptr);

        _addedRaces.clear();
    }

    void RegisterCharacterCache(ObjectGuid guid, std::string const& name, uint8 race)
    {
        sCharacterCache->AddCharacterCacheEntry(guid, 1, name, GENDER_MALE, race, CLASS_WARRIOR, 80);
        _addedCacheEntries.emplace_back(guid, name);
    }

    void RemoveRegisteredCacheEntries()
    {
        for (auto const& [guid, name] : _addedCacheEntries)
            sCharacterCache->DeleteCharacterCacheEntry(guid, name);

        _addedCacheEntries.clear();
    }

    static uint32 SaveCreatedCount(Player const* player)
    {
        uint32 count = 0;
        for (WorldSession* session : ParticipantBindPacketCapture::SaveCreatedSessions)
            if (session == player->GetSession())
                ++count;

        return count;
    }

    InstanceSave* HeroicSave = nullptr;
    InstanceSave* OtherSave = nullptr;
    InstanceMap* HeroicMap = nullptr;
    InstanceMap* OtherMap = nullptr;
    TestPlayer* Killer = nullptr;
    TestPlayer* Leaver = nullptr;
    TestPlayer* OfflineMember = nullptr;
    TestPlayer* NeverEntered = nullptr;
    std::unique_ptr<TestParticipantGroup> GroupObj;
    std::unique_ptr<TestParticipantGroup> OtherGroup;
    std::unique_ptr<TestParticipantBoss> Boss;
    std::vector<ObjectGuid> ExtraBoundGuids;
    std::unique_ptr<CreatureTemplate> BossTemplate;

private:
    std::vector<TestPlayer*> _managedPlayers;
    std::vector<uint32> _addedMapDifficulties;
    std::vector<std::unique_ptr<ItemTemplate>> _registeredTemplates;
    std::vector<uint8> _addedRaces;
    std::vector<std::pair<ObjectGuid, std::string>> _addedCacheEntries;
    std::size_t _oldTemplateSize = 0;
    bool _savedOldTemplateSize = false;
};

// cppcheck-suppress syntaxError
TEST_F(EncounterParticipantBindTest, ParticipantsWhoLeftOrDisconnectedMidFightAreBoundOnBossKill)
{
    ASSERT_TRUE(Boss->HasAllowedLooter(Killer->GetGUID()));
    ASSERT_TRUE(Boss->HasAllowedLooter(Leaver->GetGUID()));
    ASSERT_TRUE(Boss->HasAllowedLooter(OfflineMember->GetGUID()));
    ASSERT_FALSE(Boss->HasAllowedLooter(NeverEntered->GetGUID()));

    // Leaver leaves to another map (e.g. released spirit or zoned out); OfflineMember disconnects
    MovePlayerToMap(Leaver, GetTestMap());
    DisconnectPlayer(OfflineMember);

    Unit::Kill(Killer, Boss.get());

    EXPECT_FALSE(HeroicSave->CanReset());

    EXPECT_TRUE(sInstanceSaveMgr->PlayerIsPermBoundToInstance(Killer->GetGUID(), TEST_MAP_ID, DUNGEON_DIFFICULTY_HEROIC));
    EXPECT_EQ(sInstanceSaveMgr->PlayerGetInstanceSave(Killer->GetGUID(), TEST_MAP_ID, DUNGEON_DIFFICULTY_HEROIC), HeroicSave);
    EXPECT_EQ(SaveCreatedCount(Killer), 1u);

    EXPECT_TRUE(sInstanceSaveMgr->PlayerIsPermBoundToInstance(Leaver->GetGUID(), TEST_MAP_ID, DUNGEON_DIFFICULTY_HEROIC));
    EXPECT_EQ(sInstanceSaveMgr->PlayerGetInstanceSave(Leaver->GetGUID(), TEST_MAP_ID, DUNGEON_DIFFICULTY_HEROIC), HeroicSave);
    EXPECT_EQ(SaveCreatedCount(Leaver), 1u);

    EXPECT_TRUE(sInstanceSaveMgr->PlayerIsPermBoundToInstance(OfflineMember->GetGUID(), TEST_MAP_ID, DUNGEON_DIFFICULTY_HEROIC));
    EXPECT_EQ(sInstanceSaveMgr->PlayerGetInstanceSave(OfflineMember->GetGUID(), TEST_MAP_ID, DUNGEON_DIFFICULTY_HEROIC), HeroicSave);
    EXPECT_EQ(SaveCreatedCount(OfflineMember), 0u);

    EXPECT_FALSE(sInstanceSaveMgr->PlayerIsPermBoundToInstance(NeverEntered->GetGUID(), TEST_MAP_ID, DUNGEON_DIFFICULTY_HEROIC));
    EXPECT_EQ(SaveCreatedCount(NeverEntered), 0u);
}

// cppcheck-suppress syntaxError
TEST_F(EncounterParticipantBindTest, InstanceBindFlagBossTracksParticipantsWithoutBossMobFlag)
{
    BossTemplate->type_flags = 0;
    Boss->SetLootRecipient(nullptr);
    Boss->SetLootRecipient(Killer, true);

    ASSERT_TRUE(Boss->HasAllowedLooter(Leaver->GetGUID()));
    ASSERT_FALSE(Boss->HasAllowedLooter(NeverEntered->GetGUID()));

    MovePlayerToMap(Leaver, GetTestMap());
    Unit::Kill(Killer, Boss.get());

    EXPECT_TRUE(sInstanceSaveMgr->PlayerIsPermBoundToInstance(Leaver->GetGUID(), TEST_MAP_ID, DUNGEON_DIFFICULTY_HEROIC));
}

// cppcheck-suppress syntaxError
TEST_F(EncounterParticipantBindTest, OfflineParticipantWithoutExistingBindMapIsBoundSafely)
{
    ObjectGuid const unseenGuid = ObjectGuid::Create<HighGuid::Player>(UNSEEN_OFFLINE_GUID_LOW);
    ExtraBoundGuids.push_back(unseenGuid);

    Boss->AddAllowedLooter(unseenGuid);
    Unit::Kill(Killer, Boss.get());

    EXPECT_TRUE(sInstanceSaveMgr->PlayerIsPermBoundToInstance(unseenGuid, TEST_MAP_ID, DUNGEON_DIFFICULTY_HEROIC));
    EXPECT_EQ(sInstanceSaveMgr->PlayerGetInstanceSave(unseenGuid, TEST_MAP_ID, DUNGEON_DIFFICULTY_HEROIC), HeroicSave);
}

// cppcheck-suppress syntaxError
TEST_F(EncounterParticipantBindTest, ExistingPermanentBindToOtherInstanceIsNotOverwritten)
{
    OtherSave = sInstanceSaveMgr->AddInstanceSave(TEST_MAP_ID, OTHER_INSTANCE_ID, DUNGEON_DIFFICULTY_HEROIC, true);
    ASSERT_NE(OtherSave, nullptr);

    MovePlayerToMap(Leaver, GetTestMap());
    sInstanceSaveMgr->PlayerBindToInstance(Leaver->GetGUID(), OtherSave, true, Leaver);

    ParticipantBindPacketCapture::Clear();
    Unit::Kill(Killer, Boss.get());

    EXPECT_TRUE(sInstanceSaveMgr->PlayerIsPermBoundToInstance(Leaver->GetGUID(), TEST_MAP_ID, DUNGEON_DIFFICULTY_HEROIC));
    EXPECT_EQ(sInstanceSaveMgr->PlayerGetInstanceSave(Leaver->GetGUID(), TEST_MAP_ID, DUNGEON_DIFFICULTY_HEROIC), OtherSave);
    EXPECT_EQ(SaveCreatedCount(Leaver), 0u);
}

// cppcheck-suppress syntaxError
TEST_F(EncounterParticipantBindTest, PendingBindPlayerWhoLeavesMidPullIsNotBoundOrLootEligible)
{
    Boss->SetLootRecipient(nullptr);
    Leaver->SetPendingBind(TEST_INSTANCE_ID, 60000);
    Boss->SetLootRecipient(Killer, true);

    ASSERT_FALSE(Boss->HasAllowedLooter(Leaver->GetGUID()));

    // Leaver declines the lockout and leaves the instance before the boss dies
    Leaver->SetPendingBind(0, 0);
    MovePlayerToMap(Leaver, GetTestMap());

    Unit::Kill(Killer, Boss.get());

    EXPECT_FALSE(sInstanceSaveMgr->PlayerIsPermBoundToInstance(Leaver->GetGUID(), TEST_MAP_ID, DUNGEON_DIFFICULTY_HEROIC));
    EXPECT_FALSE(Boss->HasAllowedLooter(Leaver->GetGUID()));
    EXPECT_EQ(SaveCreatedCount(Leaver), 0u);
}

// cppcheck-suppress syntaxError
TEST_F(EncounterParticipantBindTest, PendingBindPlayerWhoStaysUnderFreeForAllIsBoundAndAllowedToLoot)
{
    GroupObj->SetTestLootMethod(FREE_FOR_ALL);
    Boss->SetLootRecipient(nullptr);
    Leaver->SetPendingBind(TEST_INSTANCE_ID, 60000);
    Boss->SetLootRecipient(Killer, true);

    ASSERT_FALSE(Boss->HasAllowedLooter(Leaver->GetGUID()));

    Unit::Kill(Killer, Boss.get());

    EXPECT_FALSE(Leaver->HasPendingBind());
    EXPECT_TRUE(sInstanceSaveMgr->PlayerIsPermBoundToInstance(Leaver->GetGUID(), TEST_MAP_ID, DUNGEON_DIFFICULTY_HEROIC));
    EXPECT_TRUE(Boss->HasAllowedLooter(Leaver->GetGUID()));
}

// cppcheck-suppress syntaxError
TEST_F(EncounterParticipantBindTest, PendingBindPlayerWhoStaysUnderGroupLootCanBeSelectedAsLooter)
{
    GroupObj->SetTestLootMethod(GROUP_LOOT);
    GroupObj->SetLooterGuid(Leaver->GetGUID());
    Boss->SetLootRecipient(nullptr);
    Leaver->SetPendingBind(TEST_INSTANCE_ID, 60000);
    Boss->SetLootRecipient(Killer, true);

    ASSERT_FALSE(Boss->HasAllowedLooter(Leaver->GetGUID()));

    Unit::Kill(Killer, Boss.get());

    EXPECT_FALSE(Leaver->HasPendingBind());
    EXPECT_TRUE(Boss->HasAllowedLooter(Leaver->GetGUID()));
    EXPECT_EQ(Boss->GetLootRecipientGUID(), Leaver->GetGUID());
}

// cppcheck-suppress syntaxError
TEST_F(EncounterParticipantBindTest, ParticipantWhoJoinedOtherGroupDoesNotLockUnrelatedGroupDifficulty)
{
    MovePlayerToMap(Leaver, GetTestMap());
    Leaver->SetGroup(nullptr);

    OtherGroup = std::make_unique<TestParticipantGroup>(96202, std::vector<Player*>{ Leaver });
    sGroupMgr->AddGroup(OtherGroup.get());

    Unit::Kill(Killer, Boss.get());

    EXPECT_TRUE(sInstanceSaveMgr->PlayerIsPermBoundToInstance(Leaver->GetGUID(), TEST_MAP_ID, DUNGEON_DIFFICULTY_HEROIC));
    EXPECT_GT(GroupObj->GetDifficultyChangePreventionTime(), 0u);
    EXPECT_EQ(OtherGroup->GetDifficultyChangePreventionTime(), 0u);
}

// cppcheck-suppress syntaxError
TEST_F(EncounterParticipantBindTest, ParticipantInDifferentCopyOfSameInstanceBecomesInvalid)
{
    OtherSave = sInstanceSaveMgr->AddInstanceSave(TEST_MAP_ID, OTHER_INSTANCE_ID, DUNGEON_DIFFICULTY_HEROIC, true);
    ASSERT_NE(OtherSave, nullptr);
    OtherMap = new InstanceMap(TEST_MAP_ID, OTHER_INSTANCE_ID, DUNGEON_DIFFICULTY_HEROIC, GetTestMap());

    MovePlayerToMap(Leaver, OtherMap);
    sInstanceSaveMgr->PlayerBindToInstance(Leaver->GetGUID(), OtherSave, false, Leaver);
    sInstanceSaveMgr->PlayerBindToInstance(NeverEntered->GetGUID(), OtherSave, false, NeverEntered);
    Leaver->SetPendingBind(OTHER_INSTANCE_ID, 60000);
    ASSERT_TRUE(Leaver->m_InstanceValid);

    Unit::Kill(Killer, Boss.get());

    EXPECT_TRUE(sInstanceSaveMgr->PlayerIsPermBoundToInstance(Leaver->GetGUID(), TEST_MAP_ID, DUNGEON_DIFFICULTY_HEROIC));
    EXPECT_EQ(sInstanceSaveMgr->PlayerGetInstanceSave(Leaver->GetGUID(), TEST_MAP_ID, DUNGEON_DIFFICULTY_HEROIC), HeroicSave);
    EXPECT_FALSE(Leaver->m_InstanceValid);
    EXPECT_EQ(SaveCreatedCount(Leaver), 1u);

    // Keep OtherSave alive so BindToInstance() reaches its permanent-bind guard instead of returning on null save
    ASSERT_NE(sInstanceSaveMgr->GetInstanceSave(OTHER_INSTANCE_ID), nullptr);
    Leaver->BindToInstance();
    EXPECT_EQ(sInstanceSaveMgr->PlayerGetInstanceSave(Leaver->GetGUID(), TEST_MAP_ID, DUNGEON_DIFFICULTY_HEROIC), HeroicSave);
    EXPECT_EQ(SaveCreatedCount(Leaver), 1u);
}

// cppcheck-suppress syntaxError
TEST_F(EncounterParticipantBindTest, PendingBindBlocksMasterLootCandidateEvenWhenAllowedLooter)
{
    ASSERT_TRUE(Boss->HasAllowedLooter(Leaver->GetGUID()));

    Leaver->SetPendingBind(TEST_INSTANCE_ID, 60000);
    EXPECT_FALSE(GroupObj->IsMasterLootCandidate(Leaver, Boss.get()));

    // A pending bind on another map must not exclude an out-of-instance participant
    MovePlayerToMap(Leaver, GetTestMap());
    Leaver->SetPendingBind(OTHER_INSTANCE_ID, 60000);
    EXPECT_TRUE(GroupObj->IsMasterLootCandidate(Leaver, Boss.get()));

    Leaver->SetPendingBind(0, 0);
    EXPECT_TRUE(GroupObj->IsMasterLootCandidate(Leaver, Boss.get()));
}

// cppcheck-suppress syntaxError
TEST_F(EncounterParticipantBindTest, BossLootIncludesOfflineAndOutOfInstanceParticipantsForBopTrade)
{
    RegisterItemTemplate(MakeTestBopTemplate(TEST_BOP_ITEM_ID));
    SetBossLootTemplate({ TEST_BOP_ITEM_ID });

    // Leaver released/zoned out before boss death; OfflineMember disconnected before boss death
    MovePlayerToMap(Leaver, GetTestMap());
    DisconnectPlayer(OfflineMember);

    Unit::Kill(Killer, Boss.get());

    ASSERT_EQ(Boss->loot.items.size(), 1u);
    AllowedLooterSet looters = Boss->loot.items[0].GetAllowedLooters();
    EXPECT_TRUE(looters.contains(Killer->GetGUID()));
    EXPECT_TRUE(looters.contains(Leaver->GetGUID()));
    EXPECT_TRUE(looters.contains(OfflineMember->GetGUID()));
    EXPECT_FALSE(looters.contains(NeverEntered->GetGUID()));

    // Simulate OfflineMember relogging, winning the BoP item, trading it to Killer, and Killer trading it back
    MovePlayerToMap(OfflineMember, HeroicMap);
    ObjectAccessor::AddObject<Player>(OfflineMember);
    OfflineMember->SetGroup(GroupObj.get(), 0);

    ItemPosCountVec dest;
    ASSERT_EQ(OfflineMember->CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, TEST_BOP_ITEM_ID, 1), EQUIP_ERR_OK);
    Item* wonItem = OfflineMember->StoreNewItem(dest, TEST_BOP_ITEM_ID, true, 0, looters);
    ASSERT_NE(wonItem, nullptr);
    EXPECT_TRUE(wonItem->IsBOPTradable());
    EXPECT_FALSE(wonItem->IsBindedNotWith(Killer));
    EXPECT_FALSE(wonItem->IsBindedNotWith(Leaver));
    EXPECT_TRUE(wonItem->IsBindedNotWith(NeverEntered));

    // After trading to Killer, Killer must be able to trade the item back to OfflineMember
    wonItem->SetOwnerGUID(Killer->GetGUID());
    EXPECT_FALSE(wonItem->IsBindedNotWith(OfflineMember));
    EXPECT_FALSE(wonItem->IsBindedNotWith(Leaver));
    EXPECT_TRUE(wonItem->IsBindedNotWith(NeverEntered));
    wonItem->SetOwnerGUID(OfflineMember->GetGUID());
}

// cppcheck-suppress syntaxError
TEST_F(EncounterParticipantBindTest, TwoPlayerGroupOfflineParticipantStillMakesBopItemTradeable)
{
    RegisterItemTemplate(MakeTestBopTemplate(TEST_BOP_ITEM_ID));
    SetBossLootTemplate({ TEST_BOP_ITEM_ID });

    // Reduce to a 2-player group of Killer and OfflineMember
    GroupObj->RemoveMemberSlot(Leaver->GetGUID());
    GroupObj->RemoveMemberSlot(NeverEntered->GetGUID());
    Leaver->SetGroup(nullptr);
    NeverEntered->SetGroup(nullptr);

    Boss->SetLootRecipient(nullptr);
    Boss->SetLootRecipient(Killer, true);
    ASSERT_TRUE(Boss->HasAllowedLooter(Killer->GetGUID()));
    ASSERT_TRUE(Boss->HasAllowedLooter(OfflineMember->GetGUID()));
    ASSERT_FALSE(Boss->HasAllowedLooter(Leaver->GetGUID()));

    DisconnectPlayer(OfflineMember);

    Unit::Kill(Killer, Boss.get());

    ASSERT_EQ(Boss->loot.items.size(), 1u);
    AllowedLooterSet looters = Boss->loot.items[0].GetAllowedLooters();
    EXPECT_EQ(looters.size(), 2u);
    EXPECT_TRUE(looters.contains(Killer->GetGUID()));
    EXPECT_TRUE(looters.contains(OfflineMember->GetGUID()));

    ItemPosCountVec dest;
    ASSERT_EQ(Killer->CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, TEST_BOP_ITEM_ID, 1), EQUIP_ERR_OK);
    Item* wonItem = Killer->StoreNewItem(dest, TEST_BOP_ITEM_ID, true, 0, looters);
    ASSERT_NE(wonItem, nullptr);
    EXPECT_TRUE(wonItem->IsBOPTradable());
    EXPECT_FALSE(wonItem->IsBindedNotWith(OfflineMember));
}

// cppcheck-suppress syntaxError
TEST_F(EncounterParticipantBindTest, OfflineParticipantWhoLeftGroupIsExcludedFromLootAllowedLooters)
{
    RegisterItemTemplate(MakeTestBopTemplate(TEST_BOP_ITEM_ID));
    SetBossLootTemplate({ TEST_BOP_ITEM_ID });

    DisconnectPlayer(OfflineMember);
    GroupObj->RemoveMemberSlot(OfflineMember->GetGUID());

    Unit::Kill(Killer, Boss.get());

    ASSERT_EQ(Boss->loot.items.size(), 1u);
    AllowedLooterSet const& looters = Boss->loot.items[0].GetAllowedLooters();
    EXPECT_TRUE(looters.contains(Killer->GetGUID()));
    EXPECT_FALSE(looters.contains(OfflineMember->GetGUID()));
}

// cppcheck-suppress syntaxError
TEST_F(EncounterParticipantBindTest, OfflineParticipantFactionAndRestrictedItemsRespectEligibility)
{
    RegisterRace(RACE_HUMAN, 7);
    RegisterRace(RACE_ORC, 1);

    RegisterItemTemplate(MakeTestBopTemplate(TEST_BOP_ITEM_ID));
    RegisterItemTemplate(MakeTestBopTemplate(TEST_ALLIANCE_BOP_ITEM_ID, ITEM_FLAG2_FACTION_ALLIANCE));
    RegisterItemTemplate(MakeTestBopTemplate(TEST_HORDE_BOP_ITEM_ID, ITEM_FLAG2_FACTION_HORDE));

    ItemTemplate questStarter = MakeTestBopTemplate(TEST_QUEST_STARTER_ITEM_ID);
    questStarter.StartQuest = 1;
    RegisterItemTemplate(questStarter);

    ItemTemplate bopRecipe = MakeTestBopTemplate(TEST_BOP_RECIPE_ITEM_ID);
    bopRecipe.Class = ITEM_CLASS_RECIPE;
    bopRecipe.SubClass = ITEM_SUBCLASS_BOOK;
    bopRecipe.InventoryType = INVTYPE_NON_EQUIP;
    bopRecipe.Spells[1].SpellId = 12345;
    RegisterItemTemplate(bopRecipe);

    ItemTemplate hiddenRecipe = MakeTestBopTemplate(TEST_HIDDEN_RECIPE_ITEM_ID);
    hiddenRecipe.Flags = ITEM_FLAG_HIDE_UNUSABLE_RECIPE;
    RegisterItemTemplate(hiddenRecipe);

    SetBossLootTemplate({ TEST_BOP_ITEM_ID, TEST_ALLIANCE_BOP_ITEM_ID, TEST_HORDE_BOP_ITEM_ID,
                          TEST_QUEST_STARTER_ITEM_ID, TEST_BOP_RECIPE_ITEM_ID, TEST_HIDDEN_RECIPE_ITEM_ID });

    ObjectGuid const hordeOfflineGuid = ObjectGuid::Create<HighGuid::Player>(HORDE_OFFLINE_GUID_LOW);
    ObjectGuid const missingCacheGuid = ObjectGuid::Create<HighGuid::Player>(UNSEEN_OFFLINE_GUID_LOW);
    ExtraBoundGuids.push_back(hordeOfflineGuid);
    ExtraBoundGuids.push_back(missingCacheGuid);

    RegisterCharacterCache(OfflineMember->GetGUID(), "OfflineAlliance", RACE_HUMAN);
    RegisterCharacterCache(hordeOfflineGuid, "OfflineHorde", RACE_ORC);

    GroupObj->AddOfflineMemberSlot(hordeOfflineGuid, "OfflineHorde");
    GroupObj->AddOfflineMemberSlot(missingCacheGuid, "OfflineNoCache");
    Boss->AddAllowedLooter(hordeOfflineGuid);
    Boss->AddAllowedLooter(missingCacheGuid);

    DisconnectPlayer(OfflineMember);

    Unit::Kill(Killer, Boss.get());

    auto findItem = [&](uint32 itemId) -> LootItem const*
    {
        auto itr = std::ranges::find_if(Boss->loot.items, [itemId](LootItem const& item) { return item.itemid == itemId; });
        return itr != Boss->loot.items.end() ? &(*itr) : nullptr;
    };

    LootItem const* normalItem = findItem(TEST_BOP_ITEM_ID);
    ASSERT_NE(normalItem, nullptr);
    EXPECT_TRUE(normalItem->GetAllowedLooters().contains(OfflineMember->GetGUID()));
    EXPECT_TRUE(normalItem->GetAllowedLooters().contains(hordeOfflineGuid));
    EXPECT_TRUE(normalItem->GetAllowedLooters().contains(missingCacheGuid));

    LootItem const* allianceItem = findItem(TEST_ALLIANCE_BOP_ITEM_ID);
    ASSERT_NE(allianceItem, nullptr);
    EXPECT_TRUE(allianceItem->GetAllowedLooters().contains(OfflineMember->GetGUID()));
    EXPECT_FALSE(allianceItem->GetAllowedLooters().contains(hordeOfflineGuid));
    EXPECT_FALSE(allianceItem->GetAllowedLooters().contains(missingCacheGuid));

    LootItem const* hordeItem = findItem(TEST_HORDE_BOP_ITEM_ID);
    ASSERT_NE(hordeItem, nullptr);
    EXPECT_FALSE(hordeItem->GetAllowedLooters().contains(OfflineMember->GetGUID()));
    EXPECT_TRUE(hordeItem->GetAllowedLooters().contains(hordeOfflineGuid));
    EXPECT_FALSE(hordeItem->GetAllowedLooters().contains(missingCacheGuid));

    for (uint32 restrictedId : { TEST_QUEST_STARTER_ITEM_ID, TEST_BOP_RECIPE_ITEM_ID, TEST_HIDDEN_RECIPE_ITEM_ID })
    {
        LootItem const* restricted = findItem(restrictedId);
        ASSERT_NE(restricted, nullptr);
        EXPECT_FALSE(restricted->GetAllowedLooters().contains(OfflineMember->GetGUID()));
        EXPECT_FALSE(restricted->GetAllowedLooters().contains(hordeOfflineGuid));
        EXPECT_FALSE(restricted->GetAllowedLooters().contains(missingCacheGuid));
    }
}

// cppcheck-suppress syntaxError
TEST_F(EncounterParticipantBindTest, OnlinePendingBindParticipantIsExcludedFromFillLootEvenWhenAllowedLooter)
{
    RegisterItemTemplate(MakeTestBopTemplate(TEST_BOP_ITEM_ID));
    SetBossLootTemplate({ TEST_BOP_ITEM_ID });

    // Same-map pending bind excludes Leaver even if already listed in allowedLooters
    Leaver->SetPendingBind(TEST_INSTANCE_ID, 60000);
    ASSERT_TRUE(Boss->HasAllowedLooter(Leaver->GetGUID()));

    Boss->loot.clear();
    ASSERT_TRUE(Boss->loot.FillLoot(TEST_BOSS_LOOT_ID, LootTemplates_Creature, Killer, false, false, LOOT_MODE_DEFAULT, Boss.get()));

    ASSERT_EQ(Boss->loot.items.size(), 1u);
    AllowedLooterSet const& sameMapLooters = Boss->loot.items[0].GetAllowedLooters();
    EXPECT_TRUE(sameMapLooters.contains(Killer->GetGUID()));
    EXPECT_FALSE(sameMapLooters.contains(Leaver->GetGUID()));

    // A pending bind on a different map/instance must not exclude an out-of-instance participant
    MovePlayerToMap(Leaver, GetTestMap());
    Leaver->SetPendingBind(OTHER_INSTANCE_ID, 60000);

    Boss->loot.clear();
    ASSERT_TRUE(Boss->loot.FillLoot(TEST_BOSS_LOOT_ID, LootTemplates_Creature, Killer, false, false, LOOT_MODE_DEFAULT, Boss.get()));

    ASSERT_EQ(Boss->loot.items.size(), 1u);
    AllowedLooterSet const& otherMapLooters = Boss->loot.items[0].GetAllowedLooters();
    EXPECT_TRUE(otherMapLooters.contains(Killer->GetGUID()));
    EXPECT_TRUE(otherMapLooters.contains(Leaver->GetGUID()));
}

// cppcheck-suppress syntaxError
TEST_F(EncounterParticipantBindTest, NonBossCreatureWithoutAllowedLootersDoesNotAddOutOfMapMember)
{
    RegisterItemTemplate(MakeTestBopTemplate(TEST_BOP_ITEM_ID));
    SetBossLootTemplate({ TEST_BOP_ITEM_ID });

    Boss->ResetAllowedLooters();
    MovePlayerToMap(Leaver, GetTestMap());

    Boss->loot.clear();
    ASSERT_TRUE(Boss->loot.FillLoot(TEST_BOSS_LOOT_ID, LootTemplates_Creature, Killer, false, false, LOOT_MODE_DEFAULT, Boss.get()));

    ASSERT_EQ(Boss->loot.items.size(), 1u);
    AllowedLooterSet const& looters = Boss->loot.items[0].GetAllowedLooters();
    EXPECT_TRUE(looters.contains(Killer->GetGUID()));
    EXPECT_FALSE(looters.contains(Leaver->GetGUID()));
}

// cppcheck-suppress syntaxError
TEST_F(EncounterParticipantBindTest, OutOfInstanceParticipantGetsBopTradeWithoutCrossMapCurrencyAutoLoot)
{
    RegisterItemTemplate(MakeTestBopTemplate(TEST_BOP_ITEM_ID));

    ItemTemplate token{};
    token.ItemId = TEST_CURRENCY_TOKEN_ID;
    token.Class = ITEM_CLASS_MISC;
    token.SubClass = ITEM_SUBCLASS_JUNK;
    token.InventoryType = INVTYPE_NON_EQUIP;
    token.Quality = ITEM_QUALITY_EPIC;
    token.Bonding = BIND_WHEN_PICKED_UP;
    token.Stackable = 200;
    token.Flags = ITEM_FLAG_MULTI_DROP;
    token.BagFamily = BAG_FAMILY_MASK_CURRENCY_TOKENS;
    RegisterItemTemplate(token);

    SetBossLootTemplate({ TEST_BOP_ITEM_ID, TEST_CURRENCY_TOKEN_ID });
    MovePlayerToMap(Leaver, GetTestMap());

    Unit::Kill(Killer, Boss.get());

    auto bopIt = std::ranges::find_if(Boss->loot.items, [](LootItem const& item) { return item.itemid == TEST_BOP_ITEM_ID; });
    ASSERT_NE(bopIt, Boss->loot.items.end());
    EXPECT_TRUE(bopIt->GetAllowedLooters().contains(Killer->GetGUID()));
    EXPECT_TRUE(bopIt->GetAllowedLooters().contains(Leaver->GetGUID()));

    EXPECT_EQ(Killer->GetItemCount(TEST_CURRENCY_TOKEN_ID), 1u);
    EXPECT_EQ(Leaver->GetItemCount(TEST_CURRENCY_TOKEN_ID), 0u);
}

// cppcheck-suppress syntaxError
TEST_F(EncounterParticipantBindTest, OnlineParticipantUnlinkedFromActiveGroupStillGetsBopTradeEligibility)
{
    RegisterItemTemplate(MakeTestBopTemplate(TEST_BOP_ITEM_ID));
    SetBossLootTemplate({ TEST_BOP_ITEM_ID });

    // Simulate a raid member temporarily in a BG/WG raid: still in GroupObj->IsMember(), unlinked from m_memberMgr
    MovePlayerToMap(Leaver, GetTestMap());
    Leaver->SetGroup(nullptr);
    ASSERT_TRUE(GroupObj->IsMember(Leaver->GetGUID()));

    Unit::Kill(Killer, Boss.get());

    ASSERT_EQ(Boss->loot.items.size(), 1u);
    AllowedLooterSet const& looters = Boss->loot.items[0].GetAllowedLooters();
    EXPECT_TRUE(looters.contains(Killer->GetGUID()));
    EXPECT_TRUE(looters.contains(Leaver->GetGUID()));
}
