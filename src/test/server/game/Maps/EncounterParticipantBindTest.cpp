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
#include "ByteBuffer.h"
#include "CharacterCache.h"
#include "Common.h"
#include "CreatureData.h"
#include "DatabaseEnv.h"
#include "DBCEnums.h"
#include "DBCStores.h"
#include "DBCStructure.h"
#include "Define.h"
#include "Field.h"
#include "GameObject.h"
#include "GameObjectAI.h"
#include "GameObjectAIFactory.h"
#include "GameObjectData.h"
#include "GameTime.h"
#include "GridRefMgr.h"
#include "Group.h"
#include "GroupMgr.h"
#include "InstancePackets.h"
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
#include "QuestDef.h"
#include "ScriptDefines/PlayerScript.h"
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
#include <cstddef>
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
constexpr uint32 TEST_CHEST_ENTRY = 96212;
constexpr uint32 TEST_SKIN_LOOT_ID = 96248;
constexpr uint32 TEST_CHEST_LOOT_ID = 96249;
constexpr uint32 TEST_BOSS_LOOT_ID = 96250;
constexpr uint32 TEST_BOP_ITEM_ID = 96251;
constexpr uint32 TEST_ALLIANCE_BOP_ITEM_ID = 96252;
constexpr uint32 TEST_HORDE_BOP_ITEM_ID = 96253;
constexpr uint32 TEST_QUEST_STARTER_ITEM_ID = 96254;
constexpr uint32 TEST_BOP_RECIPE_ITEM_ID = 96255;
constexpr uint32 TEST_HIDDEN_RECIPE_ITEM_ID = 96256;
constexpr uint32 TEST_CURRENCY_TOKEN_ID = 96257;
constexpr uint32 TEST_FFA_QUEST_ITEM_ID = 96258;
constexpr uint32 TEST_SINGLE_QUEST_ITEM_ID = 96259;
constexpr uint32 TEST_ITEM_ID_END = 96260;
constexpr uint32 TEST_FFA_QUEST_ID = 96270;
constexpr uint32 TEST_SINGLE_QUEST_ID = 96271;
constexpr ObjectGuid::LowType UNSEEN_OFFLINE_GUID_LOW = 96299;
constexpr ObjectGuid::LowType HORDE_OFFLINE_GUID_LOW = 96298;
constexpr std::size_t QUEST_TEMPLATE_FIELDS = 104;

class EncounterBindRepopProbe : public PlayerScript
{
public:
    EncounterBindRepopProbe() : PlayerScript("EncounterBindRepopProbe", { PLAYERHOOK_CAN_REPOP_AT_GRAVEYARD }) { }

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
            Instance = new EncounterBindRepopProbe();
    }

    inline static EncounterBindRepopProbe* Instance = nullptr;
    inline static bool Active = false;
    inline static uint32 Count = 0;
};

class TestCollectItemQuest : public Quest
{
public:
    TestCollectItemQuest(uint32 questId, uint32 itemId,
                         std::vector<::Field> fields = std::vector<::Field>(QUEST_TEMPLATE_FIELDS))
        : Quest(fields.data())
    {
        Id = questId;
        RequiredItemId[0] = itemId;
        RequiredItemCount[0] = 1;
    }
};

class TestBossChest : public GameObject
{
public:
    void Init(ObjectGuid::LowType guidLow, GameObjectTemplate const* goInfo, Map* map)
    {
        Object::_Create(guidLow, goInfo->entry, HighGuid::GameObject);
        SetEntry(goInfo->entry);
        m_goInfo = goInfo;
        SetMap(map);
        Relocate(0.0f, 0.0f, 0.0f, 0.0f);
        SetPhaseMask(1, false);
        SetGoType(GameobjectTypes(goInfo->type));
        SetGoState(GO_STATE_READY);
        SetLootMode(LOOT_MODE_DEFAULT);
        AIM_Initialize();
        SetLootState(GO_READY);
        SetSpawnedByDefault(false);
        m_respawnTime = 0;
        m_respawnDelayTime = 0;
        loot.sourceWorldObjectGUID = GetGUID();
        Object::AddToWorld();
    }

    void Cleanup()
    {
        loot.clear();
        if (IsInWorld())
            Object::RemoveFromWorld();

        m_goInfo = nullptr;
        ResetMap();
    }
};

void SendInstanceLockResponse(Player* player, bool accept)
{
    WorldPacket data(CMSG_INSTANCE_LOCK_RESPONSE, 1);
    data << uint8(accept ? 1 : 0);
    WorldPackets::Instance::InstanceLockResponse packet(std::move(data));
    packet.Read();
    player->GetSession()->HandleInstanceLockResponse(packet);
}

ItemTemplate MakeTestCurrencyTokenTemplate(uint32 entry)
{
    ItemTemplate token{};
    token.ItemId = entry;
    token.Class = ITEM_CLASS_MISC;
    token.SubClass = ITEM_SUBCLASS_JUNK;
    token.InventoryType = INVTYPE_NON_EQUIP;
    token.Quality = ITEM_QUALITY_EPIC;
    token.Bonding = BIND_WHEN_PICKED_UP;
    token.Stackable = 200;
    token.Flags = ITEM_FLAG_MULTI_DROP;
    token.BagFamily = BAG_FAMILY_MASK_CURRENCY_TOKENS;
    return token;
}

ItemTemplate MakeTestQuestItemTemplate(uint32 entry, bool multiDrop)
{
    ItemTemplate tmpl{};
    tmpl.ItemId = entry;
    tmpl.Class = ITEM_CLASS_QUEST;
    tmpl.SubClass = ITEM_SUBCLASS_QUEST;
    tmpl.InventoryType = INVTYPE_NON_EQUIP;
    tmpl.Quality = ITEM_QUALITY_NORMAL;
    tmpl.Bonding = BIND_QUEST_ITEM;
    tmpl.Stackable = 1;
    if (multiDrop)
        tmpl.Flags = ITEM_FLAG_MULTI_DROP;

    return tmpl;
}

std::vector<uint32> CollectLootViewItemIds(Loot& loot, Player* viewer, PermissionTypes permission)
{
    ByteBuffer data;
    data << LootView(loot, viewer, permission);

    uint32 gold = 0;
    uint8 count = 0;
    data >> gold >> count;

    std::vector<uint32> itemIds;
    itemIds.reserve(count);
    for (uint8 i = 0; i < count; ++i)
    {
        uint8 slot = 0;
        uint32 itemId = 0;
        uint32 itemCount = 0;
        uint32 displayInfoId = 0;
        uint32 randomSuffix = 0;
        uint32 randomPropertyId = 0;
        uint8 slotType = 0;
        data >> slot >> itemId >> itemCount >> displayInfoId >> randomSuffix >> randomPropertyId >> slotType;
        itemIds.push_back(itemId);
    }

    return itemIds;
}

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
        else if (packet.GetOpcode() == SMSG_CALENDAR_RAID_LOCKOUT_ADDED)
            LockoutAddedSessions.push_back(session);
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new ParticipantBindPacketCapture();
    }

    static void Clear()
    {
        SaveCreatedSessions.clear();
        LockoutAddedSessions.clear();
    }

    inline static ParticipantBindPacketCapture* Instance = nullptr;
    inline static bool Capturing = false;
    inline static std::vector<WorldSession*> SaveCreatedSessions;
    inline static std::vector<WorldSession*> LockoutAddedSessions;
};

class EncounterBindHookProbe : public PlayerScript
{
public:
    EncounterBindHookProbe() : PlayerScript("EncounterBindHookProbe", { PLAYERHOOK_ON_BIND_TO_INSTANCE }) { }

    void OnPlayerBindToInstance(Player* player, Difficulty difficulty, uint32 mapId, bool permanent) override
    {
        if (!Capturing)
            return;

        Calls.push_back({ player->GetGUID(), difficulty, mapId, permanent });
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new EncounterBindHookProbe();
    }

    static void Clear()
    {
        Calls.clear();
    }

    static uint32 CallCount(ObjectGuid guid)
    {
        uint32 count = 0;
        for (BindCall const& call : Calls)
            if (call.Guid == guid)
                ++count;

        return count;
    }

    struct BindCall
    {
        ObjectGuid Guid;
        Difficulty Diff;
        uint32 MapId;
        bool Permanent;
    };

    inline static EncounterBindHookProbe* Instance = nullptr;
    inline static bool Capturing = false;
    inline static std::vector<BindCall> Calls;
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
        EncounterBindHookProbe::EnsureRegistered();
        EncounterBindHookProbe::Clear();
        EncounterBindHookProbe::Capturing = false;
        EncounterBindRepopProbe::EnsureRegistered();
        EncounterBindRepopProbe::Count = 0;
        EncounterBindRepopProbe::Active = false;

        CharacterDatabase.InitPreparedStatementSizesForTest(MAX_CHARACTERDATABASE_STATEMENTS, 32);
        DrainQueuedCharacterOperations();

        if (!sMovementGeneratorRegistry->HasItem(IDLE_MOTION_TYPE))
            (new IdleMovementFactory())->RegisterSelf();

        if (!sGameObjectAIRegistry->HasItem("NullGameObjectAI"))
            (new GameObjectAIFactory<NullGameObjectAI>("NullGameObjectAI"))->RegisterSelf();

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
        Boss->loot.sourceWorldObjectGUID = Boss->GetGUID();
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
        EncounterBindHookProbe::Capturing = false;
        EncounterBindHookProbe::Clear();
        EncounterBindRepopProbe::Active = false;
        EncounterBindRepopProbe::Count = 0;

        for (std::unique_ptr<TestBossChest>& chest : _spawnedChests)
        {
            HeroicMap->GetObjectsStore().Remove<GameObject>(chest->GetGUID());
            chest->Cleanup();
        }
        _spawnedChests.clear();
        _chestTemplates.clear();
        const_cast<GameObjectTemplateContainer*>(sObjectMgr->GetGameObjectTemplates())->erase(TEST_CHEST_ENTRY);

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
        RemoveBossSkinLootTemplate();
        RemoveChestLootTemplate();
        RemoveRegisteredQuests();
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
            player->GetObjectVisibilityContainer().CleanVisibilityReferences();
            if (ObjectAccessor::FindConnectedPlayer(player->GetGUID()))
                ObjectAccessor::RemoveObject<Player>(player);

            if (player->IsInWorld())
                player->RemoveFromWorld();

            if (player->IsInGrid())
                player->RemoveFromGrid();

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

        // Drain any queued permanent binds now that saves and players are torn down
        sInstanceSaveMgr->Update();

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

        if (player->IsInGrid())
            player->RemoveFromGrid();

        player->ResetMap();
        player->SetMap(map);
        player->AddToWorld();
    }

    void LeaveHeroicMap(TestPlayer* player, Map* destMap)
    {
        GridRefMgr<Player> tempCell;
        if (!player->IsInGrid())
            player->AddToGrid(tempCell);

        HeroicMap->RemovePlayerFromMap(player, false);
        player->ResetMap();
        player->SetMap(destMap);
        player->AddToWorld();
    }

    TestBossChest* SpawnBossChest(ObjectGuid::LowType guidLow, uint32 lootId = TEST_CHEST_LOOT_ID)
    {
        auto tmpl = std::make_unique<GameObjectTemplate>();
        tmpl->entry = TEST_CHEST_ENTRY;
        tmpl->type = GAMEOBJECT_TYPE_CHEST;
        tmpl->size = 1.0f;
        tmpl->chest.lootId = lootId;
        tmpl->chest.consumable = 1;
        tmpl->chest.groupLootRules = 1;

        // The AI of the chest is looked up through the object manager
        auto* goTemplates = const_cast<GameObjectTemplateContainer*>(sObjectMgr->GetGameObjectTemplates());
        (*goTemplates)[TEST_CHEST_ENTRY] = *tmpl;

        auto chest = std::make_unique<TestBossChest>();
        chest->Init(guidLow, tmpl.get(), HeroicMap);
        HeroicMap->GetObjectsStore().Insert<GameObject>(chest->GetGUID(), chest.get());

        TestBossChest* raw = chest.get();
        _chestTemplates.push_back(std::move(tmpl));
        _spawnedChests.push_back(std::move(chest));
        return raw;
    }

    void SetChestLootEntries(std::vector<LootStoreItem> const& entries)
    {
        RemoveChestLootTemplate();
        auto* lootTemplate = new LootTemplate();
        for (LootStoreItem const& entry : entries)
            lootTemplate->AddEntry(new LootStoreItem(entry));

        LootTemplates_Gameobject._lootTemplates[TEST_CHEST_LOOT_ID] = lootTemplate;
    }

    void RemoveChestLootTemplate()
    {
        auto itr = LootTemplates_Gameobject._lootTemplates.find(TEST_CHEST_LOOT_ID);
        if (itr == LootTemplates_Gameobject._lootTemplates.end())
            return;

        delete itr->second;
        LootTemplates_Gameobject._lootTemplates.erase(itr);
    }

    void SetBossSkinLootTemplate(uint32 itemId)
    {
        RemoveBossSkinLootTemplate();
        auto* lootTemplate = new LootTemplate();
        lootTemplate->AddEntry(new LootStoreItem(itemId, 0, 100.0f, false, LOOT_MODE_DEFAULT, 0, 1, 1));
        LootTemplates_Skinning._lootTemplates[TEST_SKIN_LOOT_ID] = lootTemplate;
        BossTemplate->SkinLootId = TEST_SKIN_LOOT_ID;
    }

    void RemoveBossSkinLootTemplate()
    {
        auto itr = LootTemplates_Skinning._lootTemplates.find(TEST_SKIN_LOOT_ID);
        if (itr == LootTemplates_Skinning._lootTemplates.end())
            return;

        delete itr->second;
        LootTemplates_Skinning._lootTemplates.erase(itr);
    }

    void RegisterCollectQuest(uint32 questId, uint32 itemId)
    {
        auto quest = std::make_unique<TestCollectItemQuest>(questId, itemId);
        sObjectMgr->AddQuestTemplateForTest(quest.get());
        _registeredQuests.push_back(std::move(quest));
    }

    static void AssignQuestToPlayer(Player* player, uint32 questId, uint16 slot)
    {
        QuestStatusData status;
        status.Status = QUEST_STATUS_INCOMPLETE;
        player->getQuestStatusMap()[questId] = status;
        player->SetQuestSlot(slot, questId);
    }

    void RemoveRegisteredQuests()
    {
        for (std::unique_ptr<TestCollectItemQuest> const& quest : _registeredQuests)
            sObjectMgr->RemoveQuestTemplateForTest(quest->GetQuestId());

        _registeredQuests.clear();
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

        LootTemplates_Creature._lootTemplates[TEST_BOSS_LOOT_ID] = lootTemplate;
        BossTemplate->lootid = TEST_BOSS_LOOT_ID;
    }

    void RemoveBossLootTemplate()
    {
        auto itr = LootTemplates_Creature._lootTemplates.find(TEST_BOSS_LOOT_ID);
        if (itr == LootTemplates_Creature._lootTemplates.end())
            return;

        delete itr->second;
        LootTemplates_Creature._lootTemplates.erase(itr);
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

    static uint32 LockoutAddedCount(Player const* player)
    {
        uint32 count = 0;
        for (WorldSession* session : ParticipantBindPacketCapture::LockoutAddedSessions)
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
    std::vector<std::unique_ptr<GameObjectTemplate>> _chestTemplates;
    std::vector<std::unique_ptr<TestBossChest>> _spawnedChests;
    std::vector<std::unique_ptr<TestCollectItemQuest>> _registeredQuests;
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
    sInstanceSaveMgr->Update();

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
    sInstanceSaveMgr->Update();

    EXPECT_TRUE(sInstanceSaveMgr->PlayerIsPermBoundToInstance(Leaver->GetGUID(), TEST_MAP_ID, DUNGEON_DIFFICULTY_HEROIC));
}

// cppcheck-suppress syntaxError
TEST_F(EncounterParticipantBindTest, OfflineParticipantWithoutExistingBindMapIsBoundSafely)
{
    ObjectGuid const unseenGuid = ObjectGuid::Create<HighGuid::Player>(UNSEEN_OFFLINE_GUID_LOW);
    ExtraBoundGuids.push_back(unseenGuid);

    GroupObj->AddOfflineMemberSlot(unseenGuid, "UnseenOffline");
    Boss->AddAllowedLooter(unseenGuid);
    Unit::Kill(Killer, Boss.get());
    sInstanceSaveMgr->Update();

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
    sInstanceSaveMgr->Update();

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

    ASSERT_TRUE(Boss->HasAllowedLooter(Leaver->GetGUID()));

    // Leaver leaves the instance while the save prompt is still open before the boss dies
    LeaveHeroicMap(Leaver, GetTestMap());

    ASSERT_FALSE(Boss->HasAllowedLooter(Leaver->GetGUID()));

    Unit::Kill(Killer, Boss.get());
    sInstanceSaveMgr->Update();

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

    ASSERT_TRUE(Boss->HasAllowedLooter(Leaver->GetGUID()));
    EXPECT_FALSE(Leaver->IsAtLootRewardDistance(Boss.get()));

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

    ASSERT_TRUE(Boss->HasAllowedLooter(Leaver->GetGUID()));
    EXPECT_FALSE(Leaver->IsAtLootRewardDistance(Boss.get()));

    Unit::Kill(Killer, Boss.get());

    EXPECT_FALSE(Leaver->HasPendingBind());
    EXPECT_TRUE(Boss->HasAllowedLooter(Leaver->GetGUID()));
    EXPECT_EQ(Boss->GetLootRecipientGUID(), Leaver->GetGUID());
}

// cppcheck-suppress syntaxError
TEST_F(EncounterParticipantBindTest, ParticipantWhoJoinedOtherGroupDoesNotLockUnrelatedGroupDifficulty)
{
    MovePlayerToMap(Leaver, GetTestMap());
    GroupObj->RemoveMemberSlot(Leaver->GetGUID());
    Leaver->SetGroup(nullptr);

    OtherGroup = std::make_unique<TestParticipantGroup>(96202, std::vector<Player*>{ Leaver });
    sGroupMgr->AddGroup(OtherGroup.get());

    Unit::Kill(Killer, Boss.get());
    sInstanceSaveMgr->Update();

    EXPECT_FALSE(sInstanceSaveMgr->PlayerIsPermBoundToInstance(Leaver->GetGUID(), TEST_MAP_ID,
                                                               DUNGEON_DIFFICULTY_HEROIC));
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

    EXPECT_FALSE(sInstanceSaveMgr->PlayerIsPermBoundToInstance(Leaver->GetGUID(), TEST_MAP_ID,
                                                               DUNGEON_DIFFICULTY_HEROIC));
    EXPECT_EQ(sInstanceSaveMgr->PlayerGetInstanceSave(Leaver->GetGUID(), TEST_MAP_ID, DUNGEON_DIFFICULTY_HEROIC),
              OtherSave);
    EXPECT_TRUE(Leaver->m_InstanceValid);
    EXPECT_EQ(SaveCreatedCount(Leaver), 0u);

    sInstanceSaveMgr->Update();

    EXPECT_TRUE(sInstanceSaveMgr->PlayerIsPermBoundToInstance(Leaver->GetGUID(), TEST_MAP_ID,
                                                              DUNGEON_DIFFICULTY_HEROIC));
    EXPECT_EQ(sInstanceSaveMgr->PlayerGetInstanceSave(Leaver->GetGUID(), TEST_MAP_ID, DUNGEON_DIFFICULTY_HEROIC),
              HeroicSave);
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
TEST_F(EncounterParticipantBindTest, OnlinePendingBindParticipantDefersAutoLootUntilAcceptedOrRemoved)
{
    RegisterItemTemplate(MakeTestBopTemplate(TEST_BOP_ITEM_ID));
    RegisterItemTemplate(MakeTestCurrencyTokenTemplate(TEST_CURRENCY_TOKEN_ID));
    SetBossLootTemplate({ TEST_BOP_ITEM_ID, TEST_CURRENCY_TOKEN_ID });

    // Same-map pending bind defers currency auto-loot while keeping BoP trade eligibility unless declined
    Leaver->SetPendingBind(TEST_INSTANCE_ID, 60000);
    ASSERT_TRUE(Boss->HasAllowedLooter(Leaver->GetGUID()));

    Boss->loot.clear();
    ASSERT_TRUE(Boss->loot.FillLoot(TEST_BOSS_LOOT_ID, LootTemplates_Creature, Killer, false, false, LOOT_MODE_DEFAULT, Boss.get()));

    EXPECT_EQ(Killer->GetItemCount(TEST_CURRENCY_TOKEN_ID), 1u);
    EXPECT_EQ(Leaver->GetItemCount(TEST_CURRENCY_TOKEN_ID), 0u);

    auto bopIt = std::ranges::find_if(Boss->loot.items, [](LootItem const& item)
    {
        return item.itemid == TEST_BOP_ITEM_ID;
    });
    ASSERT_NE(bopIt, Boss->loot.items.end());
    EXPECT_TRUE(bopIt->GetAllowedLooters().contains(Killer->GetGUID()));
    EXPECT_TRUE(bopIt->GetAllowedLooters().contains(Leaver->GetGUID()));

    // Leaving with the save prompt still open strips BoP trade eligibility as well
    LeaveHeroicMap(Leaver, GetTestMap());
    EXPECT_FALSE(bopIt->GetAllowedLooters().contains(Leaver->GetGUID()));

    // A pending bind on a different map/instance must not exclude an out-of-instance participant
    Boss->AddAllowedLooter(Leaver->GetGUID());
    Leaver->SetPendingBind(OTHER_INSTANCE_ID, 60000);

    Boss->loot.clear();
    ASSERT_TRUE(Boss->loot.FillLoot(TEST_BOSS_LOOT_ID, LootTemplates_Creature, Killer, false, false, LOOT_MODE_DEFAULT, Boss.get()));

    bopIt = std::ranges::find_if(Boss->loot.items, [](LootItem const& item)
    {
        return item.itemid == TEST_BOP_ITEM_ID;
    });
    ASSERT_NE(bopIt, Boss->loot.items.end());
    EXPECT_TRUE(bopIt->GetAllowedLooters().contains(Killer->GetGUID()));
    EXPECT_TRUE(bopIt->GetAllowedLooters().contains(Leaver->GetGUID()));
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

// cppcheck-suppress syntaxError
TEST_F(EncounterParticipantBindTest, PendingBindPlayerWhoAcceptsMidFightCanOpenBossChest)
{
    Boss->SetLootRecipient(nullptr);
    Leaver->SetPendingBind(TEST_INSTANCE_ID, 60000);
    // An encounter that spawns a chest without killing the boss never refreshes SetLootRecipient
    Boss->SetLootRecipient(Killer, true);

    SendInstanceLockResponse(Leaver, true);
    ASSERT_FALSE(Leaver->HasPendingBind());
    ASSERT_TRUE(sInstanceSaveMgr->PlayerIsPermBoundToInstance(Leaver->GetGUID(), TEST_MAP_ID,
                                                              DUNGEON_DIFFICULTY_HEROIC));

    TestBossChest* chest = SpawnBossChest(96231);
    chest->SetLootRecipient(Boss.get());

    EXPECT_TRUE(chest->IsLootAllowedFor(Killer));
    EXPECT_TRUE(chest->IsLootAllowedFor(Leaver));
    EXPECT_FALSE(chest->IsLootAllowedFor(NeverEntered));
}

// cppcheck-suppress syntaxError
TEST_F(EncounterParticipantBindTest, PendingBindPlayerBoPTradeAndJustDiedRollAndEmblem)
{
    RegisterItemTemplate(MakeTestBopTemplate(TEST_BOP_ITEM_ID));
    RegisterItemTemplate(MakeTestCurrencyTokenTemplate(TEST_CURRENCY_TOKEN_ID));
    SetBossLootTemplate({ TEST_BOP_ITEM_ID, TEST_CURRENCY_TOKEN_ID });

    // Bosses that bind in JustDied lack CREATURE_FLAG_EXTRA_INSTANCE_BIND during Unit::Kill
    BossTemplate->flags_extra = 0;
    GroupObj->SetTestLootMethod(GROUP_LOOT);
    Boss->SetLootRecipient(nullptr);
    Leaver->SetPendingBind(TEST_INSTANCE_ID, 60000);
    Boss->SetLootRecipient(Killer, true);

    Unit::Kill(Killer, Boss.get());
    ASSERT_TRUE(Leaver->HasPendingBind());
    EXPECT_EQ(Leaver->GetItemCount(TEST_CURRENCY_TOKEN_ID), 0u);

    // Killer taking the BoP item before Leaver opens the corpse must still allow 2-hour BoP trade to Leaver
    auto bopIt = std::ranges::find_if(Boss->loot.items, [](LootItem const& item)
    {
        return item.itemid == TEST_BOP_ITEM_ID;
    });
    ASSERT_NE(bopIt, Boss->loot.items.end());
    AllowedLooterSet bopLooters = bopIt->GetAllowedLooters();
    EXPECT_TRUE(bopLooters.contains(Leaver->GetGUID()));

    ItemPosCountVec dest;
    ASSERT_EQ(Killer->CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, TEST_BOP_ITEM_ID, 1), EQUIP_ERR_OK);
    Item* wonItem = Killer->StoreNewItem(dest, TEST_BOP_ITEM_ID, true, 0, bopLooters);
    ASSERT_NE(wonItem, nullptr);
    EXPECT_TRUE(wonItem->IsBOPTradable());
    EXPECT_FALSE(wonItem->IsBindedNotWith(Leaver));

    HeroicMap->PermBindAllPlayers(Boss.get());

    EXPECT_FALSE(Leaver->HasPendingBind());
    EXPECT_TRUE(sInstanceSaveMgr->PlayerIsPermBoundToInstance(Leaver->GetGUID(), TEST_MAP_ID,
                                                              DUNGEON_DIFFICULTY_HEROIC));
    EXPECT_TRUE(Boss->HasAllowedLooter(Leaver->GetGUID()));
    EXPECT_TRUE(Leaver->isAllowedToLoot(Boss.get()));

    // Opening the corpse runs deferred fill before GroupLoot rolls and grants the emblem once
    Leaver->SendLoot(Boss->GetGUID(), LOOT_CORPSE);
    EXPECT_EQ(Leaver->GetItemCount(TEST_CURRENCY_TOKEN_ID), 1u);

    std::vector<Roll const*> rolls = GroupObj->GetRolls();
    ASSERT_EQ(rolls.size(), 1u);
    EXPECT_TRUE(rolls[0]->playerVote.contains(Killer->GetGUID()));
    EXPECT_TRUE(rolls[0]->playerVote.contains(Leaver->GetGUID()));

    Leaver->GetSession()->DoLootRelease(Boss->GetGUID());
}

// cppcheck-suppress syntaxError
TEST_F(EncounterParticipantBindTest, PendingBindPlayerWhoAcceptsThenLeavesStaysLootEligible)
{
    RegisterItemTemplate(MakeTestBopTemplate(TEST_BOP_ITEM_ID));
    SetBossLootTemplate({ TEST_BOP_ITEM_ID });

    GroupObj->SetTestLootMethod(GROUP_LOOT);
    Boss->SetLootRecipient(nullptr);
    Leaver->SetPendingBind(TEST_INSTANCE_ID, 60000);
    Boss->SetLootRecipient(Killer, true);

    SendInstanceLockResponse(Leaver, true);
    ASSERT_FALSE(Leaver->HasPendingBind());

    // Leaver releases or zones out after accepting the save, before the boss dies
    LeaveHeroicMap(Leaver, GetTestMap());

    Unit::Kill(Killer, Boss.get());

    EXPECT_TRUE(Boss->HasAllowedLooter(Leaver->GetGUID()));
    EXPECT_TRUE(GroupObj->IsMasterLootCandidate(Leaver, Boss.get()));

    ASSERT_EQ(Boss->loot.items.size(), 1u);
    EXPECT_TRUE(Boss->loot.items[0].GetAllowedLooters().contains(Leaver->GetGUID()));

    GroupObj->GroupLoot(&Boss->loot, Boss.get());
    std::vector<Roll const*> rolls = GroupObj->GetRolls();
    ASSERT_EQ(rolls.size(), 1u);
    EXPECT_TRUE(rolls[0]->playerVote.contains(Leaver->GetGUID()));
}

// cppcheck-suppress syntaxError
TEST_F(EncounterParticipantBindTest, PendingBindPlayerHoldsCorpseAndDeclineReleasesForSkinning)
{
    EncounterBindRepopProbe::Active = true;

    RegisterItemTemplate(MakeTestBopTemplate(TEST_BOP_ITEM_ID));
    RegisterItemTemplate(MakeTestCurrencyTokenTemplate(TEST_CURRENCY_TOKEN_ID));
    SetBossLootTemplate({ TEST_BOP_ITEM_ID, TEST_CURRENCY_TOKEN_ID });
    SetBossSkinLootTemplate(TEST_BOP_ITEM_ID);

    BossTemplate->flags_extra = 0;
    BossTemplate->mingold = 0;
    BossTemplate->maxgold = 0;
    GroupObj->SetTestLootMethod(FREE_FOR_ALL);
    GroupObj->RemoveMemberSlot(OfflineMember->GetGUID());
    OfflineMember->SetGroup(nullptr);

    Boss->SetLootRecipient(nullptr);
    Leaver->SetPendingBind(TEST_INSTANCE_ID, 60000);
    Boss->SetLootRecipient(Killer, true);

    Unit::Kill(Killer, Boss.get());
    ASSERT_TRUE(Leaver->HasPendingBind());

    // Killer takes the normal item and closes the corpse while Leaver still has the save prompt open
    Killer->SendLoot(Boss->GetGUID(), LOOT_CORPSE);
    InventoryResult msg = EQUIP_ERR_OK;
    for (uint32 slot = 0; slot < Boss->loot.GetMaxSlotInLootFor(Killer); ++slot)
        Killer->StoreLootItem(slot, &Boss->loot, msg);

    Killer->GetSession()->DoLootRelease(Boss->GetGUID());

    EXPECT_FALSE(Boss->loot.isLooted());
    EXPECT_TRUE(Boss->HasDynamicFlag(UNIT_DYNFLAG_LOOTABLE));
    EXPECT_FALSE(Boss->HasUnitFlag(UNIT_FLAG_SKINNABLE));

    // Declining removes Leaver and flags the corpse for Creature::Update -> FinishLootAfterRoll
    SendInstanceLockResponse(Leaver, false);
    EXPECT_EQ(EncounterBindRepopProbe::Count, 1u);
    EXPECT_FALSE(Boss->HasAllowedLooter(Leaver->GetGUID()));
    EXPECT_TRUE(Boss->loot.isLooted());
    EXPECT_TRUE(Boss->loot.FinishedByRoll);

    Boss->FinishLootAfterRoll();
    EXPECT_FALSE(Boss->loot.FinishedByRoll);
    EXPECT_FALSE(Boss->HasDynamicFlag(UNIT_DYNFLAG_LOOTABLE));
    EXPECT_TRUE(Boss->HasUnitFlag(UNIT_FLAG_SKINNABLE));
}

// cppcheck-suppress syntaxError
TEST_F(EncounterParticipantBindTest, LastAllowedLooterRemovedFromChestDoesNotOpenItForGroupOrEveryone)
{
    EncounterBindRepopProbe::Active = true;

    // Only Leaver (with pending bind) is inside when the encounter sets its loot recipient
    MovePlayerToMap(Killer, GetTestMap());
    MovePlayerToMap(OfflineMember, GetTestMap());

    Boss->SetLootRecipient(nullptr);
    Leaver->SetPendingBind(TEST_INSTANCE_ID, 60000);
    Boss->SetLootRecipient(Leaver, true);

    TestBossChest* chest = SpawnBossChest(96232);
    chest->SetLootRecipient(Boss.get());

    SendInstanceLockResponse(Leaver, false);
    EXPECT_EQ(EncounterBindRepopProbe::Count, 1u);
    EXPECT_FALSE(Leaver->HasPendingBind());
    EXPECT_FALSE(chest->IsLootAllowedFor(Leaver));
    EXPECT_FALSE(chest->IsLootAllowedFor(Killer));
    EXPECT_FALSE(chest->IsLootAllowedFor(NeverEntered));

    // Solo chest whose sole allowed looter is removed must also stay closed to unrelated players
    TestBossChest* soloChest = SpawnBossChest(96235);
    soloChest->AddAllowedLooter(Leaver->GetGUID());
    soloChest->ClearLootRecipient(Leaver->GetGUID());
    EXPECT_FALSE(soloChest->IsLootAllowedFor(Leaver));
    EXPECT_FALSE(soloChest->IsLootAllowedFor(Killer));

    // Ordinary creature and chest without allowed looters must stay untouched by ClearLootRecipient
    BossTemplate->type_flags = 0;
    BossTemplate->flags_extra = 0;
    Boss->SetLootRecipient(nullptr);
    Boss->SetLootRecipient(Leaver, false);
    TestBossChest* plainChest = SpawnBossChest(96238);
    plainChest->SetLootRecipient(Boss.get());

    Boss->ClearLootRecipient(Leaver->GetGUID());
    plainChest->ClearLootRecipient(Leaver->GetGUID());
    EXPECT_EQ(Boss->GetLootRecipientGUID(), Leaver->GetGUID());
    EXPECT_EQ(plainChest->GetLootRecipientGUID(), Leaver->GetGUID());
    EXPECT_TRUE(plainChest->IsLootAllowedFor(Leaver));
    EXPECT_FALSE(plainChest->IsLootAllowedFor(Killer));
}

// cppcheck-suppress syntaxError
TEST_F(EncounterParticipantBindTest, OnlineOutsideLooterOfChestHoldsFfaAndGetsEmblemOnce)
{
    RegisterItemTemplate(MakeTestBopTemplate(TEST_BOP_ITEM_ID));
    RegisterItemTemplate(MakeTestCurrencyTokenTemplate(TEST_CURRENCY_TOKEN_ID));
    RegisterItemTemplate(MakeTestQuestItemTemplate(TEST_FFA_QUEST_ITEM_ID, true));
    RegisterItemTemplate(MakeTestQuestItemTemplate(TEST_SINGLE_QUEST_ITEM_ID, false));

    RegisterCollectQuest(TEST_FFA_QUEST_ID, TEST_FFA_QUEST_ITEM_ID);
    RegisterCollectQuest(TEST_SINGLE_QUEST_ID, TEST_SINGLE_QUEST_ITEM_ID);
    AssignQuestToPlayer(Killer, TEST_FFA_QUEST_ID, 0);
    AssignQuestToPlayer(Killer, TEST_SINGLE_QUEST_ID, 1);
    AssignQuestToPlayer(Leaver, TEST_FFA_QUEST_ID, 0);
    AssignQuestToPlayer(Leaver, TEST_SINGLE_QUEST_ID, 1);

    SetChestLootEntries({
        LootStoreItem(TEST_BOP_ITEM_ID, 0, 100.0f, false, LOOT_MODE_DEFAULT, 0, 1, 1),
        LootStoreItem(TEST_CURRENCY_TOKEN_ID, 0, 100.0f, false, LOOT_MODE_DEFAULT, 0, 1, 1),
        LootStoreItem(TEST_FFA_QUEST_ITEM_ID, 0, 100.0f, true, LOOT_MODE_DEFAULT, 0, 1, 1),
        LootStoreItem(TEST_SINGLE_QUEST_ITEM_ID, 0, 100.0f, true, LOOT_MODE_DEFAULT, 0, 1, 1),
    });

    GroupObj->SetTestLootMethod(FREE_FOR_ALL);
    GroupObj->RemoveMemberSlot(OfflineMember->GetGUID());
    OfflineMember->SetGroup(nullptr);

    Boss->SetLootRecipient(nullptr);
    Boss->SetLootRecipient(Killer, true);

    TestBossChest* chest = SpawnBossChest(96233);
    chest->SetLootRecipient(Boss.get());

    // Leaver is online outside the instance when Killer opens and empties the chest
    LeaveHeroicMap(Leaver, GetTestMap());

    Killer->SendLoot(chest->GetGUID(), LOOT_CORPSE);
    EXPECT_EQ(Killer->GetItemCount(TEST_CURRENCY_TOKEN_ID), 1u);
    EXPECT_EQ(Leaver->GetItemCount(TEST_CURRENCY_TOKEN_ID), 0u);

    InventoryResult msg = EQUIP_ERR_OK;
    for (uint32 slot = 0; slot < chest->loot.GetMaxSlotInLootFor(Killer); ++slot)
        Killer->StoreLootItem(slot, &chest->loot, msg);

    Killer->GetSession()->DoLootRelease(chest->GetGUID());

    EXPECT_EQ(Killer->GetItemCount(TEST_BOP_ITEM_ID), 1u);
    EXPECT_EQ(Killer->GetItemCount(TEST_FFA_QUEST_ITEM_ID), 1u);
    EXPECT_EQ(Killer->GetItemCount(TEST_SINGLE_QUEST_ITEM_ID), 1u);
    EXPECT_EQ(chest->getLootState(), GO_ACTIVATED);
    EXPECT_FALSE(chest->loot.isLooted());

    // Leaver returns and opens the chest: gets the emblem once and the FFA quest item, not the looted single quest item
    MovePlayerToMap(Leaver, HeroicMap);
    EXPECT_TRUE(chest->IsLootAllowedFor(Leaver));

    Leaver->SendLoot(chest->GetGUID(), LOOT_CORPSE);
    EXPECT_EQ(Leaver->GetItemCount(TEST_CURRENCY_TOKEN_ID), 1u);

    // Reopening before closing must not grant a second emblem
    Leaver->SendLoot(chest->GetGUID(), LOOT_CORPSE);
    EXPECT_EQ(Leaver->GetItemCount(TEST_CURRENCY_TOKEN_ID), 1u);

    for (uint32 slot = 0; slot < chest->loot.GetMaxSlotInLootFor(Leaver); ++slot)
        Leaver->StoreLootItem(slot, &chest->loot, msg);

    Leaver->GetSession()->DoLootRelease(chest->GetGUID());

    EXPECT_EQ(Leaver->GetItemCount(TEST_FFA_QUEST_ITEM_ID), 1u);
    EXPECT_EQ(Leaver->GetItemCount(TEST_SINGLE_QUEST_ITEM_ID), 0u);
    EXPECT_EQ(chest->getLootState(), GO_JUST_DEACTIVATED);
    EXPECT_TRUE(chest->loot.isLooted());

    // A chest with only quest items (no FFA items) is not held open for an online outside looter
    SetChestLootEntries({
        LootStoreItem(TEST_BOP_ITEM_ID, 0, 100.0f, false, LOOT_MODE_DEFAULT, 0, 1, 1),
        LootStoreItem(TEST_FFA_QUEST_ITEM_ID, 0, 100.0f, true, LOOT_MODE_DEFAULT, 0, 1, 1),
    });
    LeaveHeroicMap(Leaver, GetTestMap());

    TestBossChest* questOnlyChest = SpawnBossChest(96237);
    questOnlyChest->SetLootRecipient(Boss.get());

    Killer->SendLoot(questOnlyChest->GetGUID(), LOOT_CORPSE);
    for (uint32 slot = 0; slot < questOnlyChest->loot.GetMaxSlotInLootFor(Killer); ++slot)
        Killer->StoreLootItem(slot, &questOnlyChest->loot, msg);

    Killer->GetSession()->DoLootRelease(questOnlyChest->GetGUID());

    EXPECT_TRUE(questOnlyChest->loot.isLooted());
    EXPECT_EQ(questOnlyChest->getLootState(), GO_JUST_DEACTIVATED);
}

// cppcheck-suppress syntaxError
TEST_F(EncounterParticipantBindTest, OfflineLooterDoesNotHoldCorpseOrChestOpenAndGetsEmblemIfBackInTime)
{
    RegisterItemTemplate(MakeTestBopTemplate(TEST_BOP_ITEM_ID));
    RegisterItemTemplate(MakeTestCurrencyTokenTemplate(TEST_CURRENCY_TOKEN_ID));

    SetBossLootTemplate({ TEST_BOP_ITEM_ID, TEST_CURRENCY_TOKEN_ID });
    SetBossSkinLootTemplate(TEST_BOP_ITEM_ID);
    SetChestLootEntries({
        LootStoreItem(TEST_BOP_ITEM_ID, 0, 100.0f, false, LOOT_MODE_DEFAULT, 0, 1, 1),
        LootStoreItem(TEST_CURRENCY_TOKEN_ID, 0, 100.0f, false, LOOT_MODE_DEFAULT, 0, 1, 1),
    });

    BossTemplate->mingold = 0;
    BossTemplate->maxgold = 0;
    GroupObj->SetTestLootMethod(ROUND_ROBIN);

    // Leaver is online outside, OfflineMember is offline when the boss dies
    LeaveHeroicMap(Leaver, GetTestMap());
    DisconnectPlayer(OfflineMember);

    Unit::Kill(Killer, Boss.get());
    EXPECT_EQ(Killer->GetItemCount(TEST_CURRENCY_TOKEN_ID), 1u);
    EXPECT_EQ(Leaver->GetItemCount(TEST_CURRENCY_TOKEN_ID), 0u);
    EXPECT_EQ(OfflineMember->GetItemCount(TEST_CURRENCY_TOKEN_ID), 0u);

    // OfflineMember returns while the normal item is still on the corpse and receives their emblem once
    MovePlayerToMap(OfflineMember, HeroicMap);
    ObjectAccessor::AddObject<Player>(OfflineMember);
    OfflineMember->SetGroup(GroupObj.get(), 0);
    EXPECT_TRUE(OfflineMember->isAllowedToLoot(Boss.get()));

    OfflineMember->SendLoot(Boss->GetGUID(), LOOT_CORPSE);
    EXPECT_EQ(OfflineMember->GetItemCount(TEST_CURRENCY_TOKEN_ID), 1u);
    OfflineMember->GetSession()->DoLootRelease(Boss->GetGUID());

    OfflineMember->SendLoot(Boss->GetGUID(), LOOT_CORPSE);
    EXPECT_EQ(OfflineMember->GetItemCount(TEST_CURRENCY_TOKEN_ID), 1u);
    OfflineMember->GetSession()->DoLootRelease(Boss->GetGUID());

    // Online outside Leaver does not hold the corpse open: once Killer loots the BoP item,
    // the corpse finishes and becomes skinnable
    Killer->SendLoot(Boss->GetGUID(), LOOT_CORPSE);
    InventoryResult msg = EQUIP_ERR_OK;
    for (uint32 slot = 0; slot < Boss->loot.GetMaxSlotInLootFor(Killer); ++slot)
        Killer->StoreLootItem(slot, &Boss->loot, msg);

    Killer->GetSession()->DoLootRelease(Boss->GetGUID());

    EXPECT_TRUE(Boss->loot.isLooted());
    EXPECT_FALSE(Boss->HasDynamicFlag(UNIT_DYNFLAG_LOOTABLE));
    EXPECT_TRUE(Boss->HasUnitFlag(UNIT_FLAG_SKINNABLE));

    // Offline looter on a chest: gets emblem if back before the chest is emptied,
    // and never holds the chest open if still offline
    GroupObj->SetTestLootMethod(FREE_FOR_ALL);
    MovePlayerToMap(Leaver, HeroicMap);
    DisconnectPlayer(OfflineMember);

    TestBossChest* chestBackInTime = SpawnBossChest(96234);
    chestBackInTime->SetLootRecipient(Boss.get());

    Killer->SendLoot(chestBackInTime->GetGUID(), LOOT_CORPSE);
    Killer->GetSession()->DoLootRelease(chestBackInTime->GetGUID());
    EXPECT_EQ(OfflineMember->GetItemCount(TEST_CURRENCY_TOKEN_ID), 1u);

    MovePlayerToMap(OfflineMember, HeroicMap);
    ObjectAccessor::AddObject<Player>(OfflineMember);
    OfflineMember->SetGroup(GroupObj.get(), 0);

    OfflineMember->SendLoot(chestBackInTime->GetGUID(), LOOT_CORPSE);
    EXPECT_EQ(OfflineMember->GetItemCount(TEST_CURRENCY_TOKEN_ID), 2u);
    OfflineMember->GetSession()->DoLootRelease(chestBackInTime->GetGUID());

    DisconnectPlayer(OfflineMember);
    TestBossChest* chestNeverReturns = SpawnBossChest(96236);
    chestNeverReturns->SetLootRecipient(Boss.get());

    Killer->SendLoot(chestNeverReturns->GetGUID(), LOOT_CORPSE);
    for (uint32 slot = 0; slot < chestNeverReturns->loot.GetMaxSlotInLootFor(Killer); ++slot)
        Killer->StoreLootItem(slot, &chestNeverReturns->loot, msg);

    Killer->GetSession()->DoLootRelease(chestNeverReturns->GetGUID());

    EXPECT_TRUE(chestNeverReturns->loot.isLooted());
    EXPECT_EQ(chestNeverReturns->getLootState(), GO_JUST_DEACTIVATED);
}

// cppcheck-suppress syntaxError
TEST_F(EncounterParticipantBindTest, MasterLooterHidesUncountedQuestItemUntilDeferredLooterOpens)
{
    RegisterItemTemplate(MakeTestBopTemplate(TEST_BOP_ITEM_ID));
    RegisterItemTemplate(MakeTestQuestItemTemplate(TEST_SINGLE_QUEST_ITEM_ID, false));
    RegisterCollectQuest(TEST_SINGLE_QUEST_ID, TEST_SINGLE_QUEST_ITEM_ID);
    AssignQuestToPlayer(Leaver, TEST_SINGLE_QUEST_ID, 0);

    SetChestLootEntries({
        LootStoreItem(TEST_BOP_ITEM_ID, 0, 100.0f, false, LOOT_MODE_DEFAULT, 0, 1, 1),
        LootStoreItem(TEST_SINGLE_QUEST_ITEM_ID, 0, 100.0f, true, LOOT_MODE_DEFAULT, 0, 1, 1),
    });

    LeaveHeroicMap(OfflineMember, GetTestMap());

    TestBossChest* chest = SpawnBossChest(96239);
    chest->SetLootRecipient(Boss.get());

    Killer->SendLoot(chest->GetGUID(), LOOT_CORPSE);
    Killer->GetSession()->DoLootRelease(chest->GetGUID());

    ASSERT_EQ(chest->loot.quest_items.size(), 1u);
    EXPECT_TRUE(chest->loot.quest_items[0].is_counted);
    std::vector<uint32> mlItems = CollectLootViewItemIds(chest->loot, Killer, MASTER_PERMISSION);
    EXPECT_EQ(std::ranges::count(mlItems, TEST_SINGLE_QUEST_ITEM_ID), 1);

    // Leaver already holds the required quest item, so opening uncounts it while OfflineMember is deferred
    ItemPosCountVec dest;
    ASSERT_EQ(Leaver->CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, TEST_SINGLE_QUEST_ITEM_ID, 1), EQUIP_ERR_OK);
    ASSERT_NE(Leaver->StoreNewItem(dest, TEST_SINGLE_QUEST_ITEM_ID, true), nullptr);
    bool showInLoot = true;
    ASSERT_FALSE(Leaver->HasQuestForItem(TEST_SINGLE_QUEST_ITEM_ID, 0, false, &showInLoot));
    ASSERT_FALSE(showInLoot);

    Leaver->SendLoot(chest->GetGUID(), LOOT_CORPSE);
    Leaver->GetSession()->DoLootRelease(chest->GetGUID());

    EXPECT_FALSE(chest->loot.quest_items[0].is_counted);
    EXPECT_FALSE(chest->loot.quest_items[0].is_looted);
    mlItems = CollectLootViewItemIds(chest->loot, Killer, MASTER_PERMISSION);
    EXPECT_EQ(std::ranges::count(mlItems, TEST_SINGLE_QUEST_ITEM_ID), 0);
    EXPECT_EQ(std::ranges::count(mlItems, TEST_BOP_ITEM_ID), 1);

    // Deferred looter without the quest has no personal item; once they have it and open, the master looter sees it
    MovePlayerToMap(OfflineMember, HeroicMap);
    EXPECT_FALSE(chest->loot.hasItemFor(OfflineMember));

    AssignQuestToPlayer(OfflineMember, TEST_SINGLE_QUEST_ID, 0);
    EXPECT_TRUE(chest->loot.hasItemFor(OfflineMember));

    OfflineMember->SendLoot(chest->GetGUID(), LOOT_CORPSE);
    OfflineMember->GetSession()->DoLootRelease(chest->GetGUID());

    EXPECT_TRUE(chest->loot.quest_items[0].is_counted);
    mlItems = CollectLootViewItemIds(chest->loot, Killer, MASTER_PERMISSION);
    EXPECT_EQ(std::ranges::count(mlItems, TEST_SINGLE_QUEST_ITEM_ID), 1);
}

// cppcheck-suppress syntaxError
TEST_F(EncounterParticipantBindTest, QuestItemForPlayerOutsideKeepsMasterLootChestOpen)
{
    RegisterItemTemplate(MakeTestBopTemplate(TEST_BOP_ITEM_ID));
    RegisterItemTemplate(MakeTestQuestItemTemplate(TEST_SINGLE_QUEST_ITEM_ID, false));
    RegisterCollectQuest(TEST_SINGLE_QUEST_ID, TEST_SINGLE_QUEST_ITEM_ID);
    AssignQuestToPlayer(Leaver, TEST_SINGLE_QUEST_ID, 0);

    SetChestLootEntries({
        LootStoreItem(TEST_BOP_ITEM_ID, 0, 100.0f, false, LOOT_MODE_DEFAULT, 0, 1, 1),
        LootStoreItem(TEST_SINGLE_QUEST_ITEM_ID, 0, 100.0f, true, LOOT_MODE_DEFAULT, 0, 1, 1),
    });

    // Below the threshold the first item is not handed out by the master looter
    GroupObj->SetLootThreshold(ITEM_QUALITY_LEGENDARY);
    LeaveHeroicMap(Leaver, GetTestMap());

    TestBossChest* chest = SpawnBossChest(96240);
    chest->SetLootRecipient(Boss.get());

    Killer->SendLoot(chest->GetGUID(), LOOT_CORPSE);
    EXPECT_EQ(chest->loot.unlootedCount, 2u);
    std::vector<uint32> const mlItems = CollectLootViewItemIds(chest->loot, Killer, MASTER_PERMISSION);
    EXPECT_EQ(std::ranges::count(mlItems, TEST_SINGLE_QUEST_ITEM_ID), 1);

    InventoryResult msg = EQUIP_ERR_OK;
    ASSERT_NE(Killer->StoreLootItem(0, &chest->loot, msg), nullptr);
    Killer->GetSession()->DoLootRelease(chest->GetGUID());
    EXPECT_FALSE(chest->loot.isLooted());
    EXPECT_EQ(chest->getLootState(), GO_ACTIVATED);

    // Counted once, also after the player has come back
    MovePlayerToMap(Leaver, HeroicMap);
    Leaver->SendLoot(chest->GetGUID(), LOOT_CORPSE);
    EXPECT_EQ(chest->loot.unlootedCount, 1u);
}

// cppcheck-suppress syntaxError
TEST_F(EncounterParticipantBindTest, MasterLooterWithEnoughQuestItemsSeesItForPlayerOutside)
{
    RegisterItemTemplate(MakeTestBopTemplate(TEST_BOP_ITEM_ID));
    RegisterItemTemplate(MakeTestQuestItemTemplate(TEST_SINGLE_QUEST_ITEM_ID, false));
    RegisterCollectQuest(TEST_SINGLE_QUEST_ID, TEST_SINGLE_QUEST_ITEM_ID);
    AssignQuestToPlayer(Killer, TEST_SINGLE_QUEST_ID, 0);
    AssignQuestToPlayer(Leaver, TEST_SINGLE_QUEST_ID, 0);

    ItemPosCountVec dest;
    ASSERT_EQ(Killer->CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, TEST_SINGLE_QUEST_ITEM_ID, 1), EQUIP_ERR_OK);
    ASSERT_NE(Killer->StoreNewItem(dest, TEST_SINGLE_QUEST_ITEM_ID, true), nullptr);

    SetChestLootEntries({
        LootStoreItem(TEST_BOP_ITEM_ID, 0, 100.0f, false, LOOT_MODE_DEFAULT, 0, 1, 1),
        LootStoreItem(TEST_SINGLE_QUEST_ITEM_ID, 0, 100.0f, true, LOOT_MODE_DEFAULT, 0, 1, 1),
    });

    LeaveHeroicMap(Leaver, GetTestMap());

    TestBossChest* chest = SpawnBossChest(96243);
    chest->SetLootRecipient(Boss.get());

    Killer->SendLoot(chest->GetGUID(), LOOT_CORPSE);
    std::vector<uint32> const mlItems = CollectLootViewItemIds(chest->loot, Killer, MASTER_PERMISSION);
    EXPECT_EQ(std::ranges::count(mlItems, TEST_SINGLE_QUEST_ITEM_ID), 1);
    EXPECT_EQ(chest->loot.unlootedCount, 2u);
}

// cppcheck-suppress syntaxError
TEST_F(EncounterParticipantBindTest, MasterLooterSeesQuestItemOfPlayerWithOpenSaveQuestion)
{
    RegisterItemTemplate(MakeTestBopTemplate(TEST_BOP_ITEM_ID));
    RegisterItemTemplate(MakeTestQuestItemTemplate(TEST_SINGLE_QUEST_ITEM_ID, false));
    RegisterCollectQuest(TEST_SINGLE_QUEST_ID, TEST_SINGLE_QUEST_ITEM_ID);
    AssignQuestToPlayer(Leaver, TEST_SINGLE_QUEST_ID, 0);

    SetChestLootEntries({
        LootStoreItem(TEST_BOP_ITEM_ID, 0, 100.0f, false, LOOT_MODE_DEFAULT, 0, 1, 1),
        LootStoreItem(TEST_SINGLE_QUEST_ITEM_ID, 0, 100.0f, true, LOOT_MODE_DEFAULT, 0, 1, 1),
    });

    Boss->SetLootRecipient(nullptr);
    Leaver->SetPendingBind(TEST_INSTANCE_ID, 60000);
    Boss->SetLootRecipient(Killer, true);

    TestBossChest* chest = SpawnBossChest(96241);
    chest->SetLootRecipient(Boss.get());

    Killer->SendLoot(chest->GetGUID(), LOOT_CORPSE);
    EXPECT_FALSE(GroupObj->IsMasterLootCandidate(Leaver, chest));
    EXPECT_EQ(chest->loot.unlootedCount, 2u);

    SendInstanceLockResponse(Leaver, true);
    EXPECT_TRUE(GroupObj->IsMasterLootCandidate(Leaver, chest));
    std::vector<uint32> const mlItems = CollectLootViewItemIds(chest->loot, Killer, MASTER_PERMISSION);
    EXPECT_EQ(std::ranges::count(mlItems, TEST_SINGLE_QUEST_ITEM_ID), 1);
}

// cppcheck-suppress syntaxError
TEST_F(EncounterParticipantBindTest, EmptyChestClosesWhenPlayerWithOpenSaveQuestionDeclines)
{
    EncounterBindRepopProbe::Active = true;
    RegisterItemTemplate(MakeTestCurrencyTokenTemplate(TEST_CURRENCY_TOKEN_ID));
    SetChestLootEntries({ LootStoreItem(TEST_CURRENCY_TOKEN_ID, 0, 100.0f, false, LOOT_MODE_DEFAULT, 0, 1, 1) });

    GroupObj->SetTestLootMethod(FREE_FOR_ALL);
    GroupObj->RemoveMemberSlot(OfflineMember->GetGUID());
    OfflineMember->SetGroup(nullptr);

    Boss->SetLootRecipient(nullptr);
    Leaver->SetPendingBind(TEST_INSTANCE_ID, 60000);
    Boss->SetLootRecipient(Killer, true);

    TestBossChest* chest = SpawnBossChest(96242);
    chest->SetLootRecipient(Boss.get());

    Killer->SendLoot(chest->GetGUID(), LOOT_CORPSE);
    Killer->GetSession()->DoLootRelease(chest->GetGUID());
    ASSERT_EQ(chest->getLootState(), GO_ACTIVATED);

    SendInstanceLockResponse(Leaver, false);

    EXPECT_EQ(chest->getLootState(), GO_JUST_DEACTIVATED);
}

// cppcheck-suppress syntaxError
TEST_F(EncounterParticipantBindTest, FormerGroupMemberOutsideIsNotBoundWhileRemainingMembersAre)
{
    MovePlayerToMap(NeverEntered, HeroicMap);
    sInstanceSaveMgr->PlayerBindToInstance(NeverEntered->GetGUID(), HeroicSave, false, NeverEntered);
    Boss->SetLootRecipient(nullptr);
    Boss->SetLootRecipient(Killer, true);
    ASSERT_TRUE(Boss->HasAllowedLooter(NeverEntered->GetGUID()));

    // NeverEntered leaves the group and zones out; Leaver stays in the group outside; OfflineMember disconnects
    GroupObj->RemoveMemberSlot(NeverEntered->GetGUID());
    NeverEntered->SetGroup(nullptr);
    MovePlayerToMap(NeverEntered, GetTestMap());
    MovePlayerToMap(Leaver, GetTestMap());
    DisconnectPlayer(OfflineMember);

    ParticipantBindPacketCapture::Clear();
    EncounterBindHookProbe::Clear();
    EncounterBindHookProbe::Capturing = true;

    Unit::Kill(Killer, Boss.get());
    sInstanceSaveMgr->Update();

    EXPECT_FALSE(sInstanceSaveMgr->PlayerIsPermBoundToInstance(NeverEntered->GetGUID(), TEST_MAP_ID,
                                                               DUNGEON_DIFFICULTY_HEROIC));
    EXPECT_EQ(SaveCreatedCount(NeverEntered), 0u);
    EXPECT_EQ(EncounterBindHookProbe::CallCount(NeverEntered->GetGUID()), 0u);

    EXPECT_TRUE(sInstanceSaveMgr->PlayerIsPermBoundToInstance(Leaver->GetGUID(), TEST_MAP_ID,
                                                              DUNGEON_DIFFICULTY_HEROIC));
    EXPECT_EQ(EncounterBindHookProbe::CallCount(Leaver->GetGUID()), 1u);

    EXPECT_TRUE(sInstanceSaveMgr->PlayerIsPermBoundToInstance(OfflineMember->GetGUID(), TEST_MAP_ID,
                                                              DUNGEON_DIFFICULTY_HEROIC));
    EXPECT_EQ(EncounterBindHookProbe::CallCount(OfflineMember->GetGUID()), 0u);
}

// cppcheck-suppress syntaxError
TEST_F(EncounterParticipantBindTest, FormerGroupMemberInsideStillBoundAndDisbandedGroupOnlyBindsLootRecipientOutside)
{
    // Leaver leaves the group while remaining inside; GroupObj then disbands with Killer and OfflineMember outside
    GroupObj->RemoveMemberSlot(Leaver->GetGUID());
    Leaver->SetGroup(nullptr);

    Killer->SetGroup(nullptr);
    OfflineMember->SetGroup(nullptr);
    NeverEntered->SetGroup(nullptr);
    sGroupMgr->RemoveGroup(GroupObj.get());
    GroupObj.reset();

    MovePlayerToMap(Killer, GetTestMap());
    MovePlayerToMap(OfflineMember, GetTestMap());

    ParticipantBindPacketCapture::Clear();
    EncounterBindHookProbe::Clear();
    EncounterBindHookProbe::Capturing = true;

    HeroicMap->PermBindAllPlayers(Boss.get());

    // Inside player is bound immediately even without a group
    EXPECT_TRUE(sInstanceSaveMgr->PlayerIsPermBoundToInstance(Leaver->GetGUID(), TEST_MAP_ID,
                                                              DUNGEON_DIFFICULTY_HEROIC));
    EXPECT_EQ(EncounterBindHookProbe::CallCount(Leaver->GetGUID()), 1u);

    // Without a loot group, only the boss's loot recipient outside is queued for Update
    EXPECT_FALSE(sInstanceSaveMgr->PlayerIsPermBoundToInstance(Killer->GetGUID(), TEST_MAP_ID,
                                                               DUNGEON_DIFFICULTY_HEROIC));
    EXPECT_EQ(EncounterBindHookProbe::CallCount(Killer->GetGUID()), 0u);
    EXPECT_EQ(SaveCreatedCount(Killer), 0u);
    EXPECT_FALSE(sInstanceSaveMgr->PlayerIsPermBoundToInstance(OfflineMember->GetGUID(), TEST_MAP_ID,
                                                               DUNGEON_DIFFICULTY_HEROIC));

    sInstanceSaveMgr->Update();

    EXPECT_TRUE(sInstanceSaveMgr->PlayerIsPermBoundToInstance(Killer->GetGUID(), TEST_MAP_ID,
                                                              DUNGEON_DIFFICULTY_HEROIC));
    EXPECT_EQ(EncounterBindHookProbe::CallCount(Killer->GetGUID()), 1u);
    EXPECT_EQ(SaveCreatedCount(Killer), 1u);
    EXPECT_FALSE(sInstanceSaveMgr->PlayerIsPermBoundToInstance(OfflineMember->GetGUID(), TEST_MAP_ID,
                                                               DUNGEON_DIFFICULTY_HEROIC));
    EXPECT_EQ(EncounterBindHookProbe::CallCount(OfflineMember->GetGUID()), 0u);
}

// cppcheck-suppress syntaxError
TEST_F(EncounterParticipantBindTest, CrossMapParticipantDefersHookAndNotificationsToInstanceSaveUpdate)
{
    MovePlayerToMap(Leaver, GetTestMap());
    Leaver->SetPendingBind(TEST_INSTANCE_ID, 60000);

    ParticipantBindPacketCapture::Clear();
    EncounterBindHookProbe::Clear();
    EncounterBindHookProbe::Capturing = true;

    Unit::Kill(Killer, Boss.get());

    // Same-map player is handled immediately
    EXPECT_TRUE(sInstanceSaveMgr->PlayerIsPermBoundToInstance(Killer->GetGUID(), TEST_MAP_ID,
                                                              DUNGEON_DIFFICULTY_HEROIC));
    EXPECT_EQ(EncounterBindHookProbe::CallCount(Killer->GetGUID()), 1u);
    EXPECT_EQ(SaveCreatedCount(Killer), 1u);
    EXPECT_EQ(LockoutAddedCount(Killer), 1u);

    // Cross-map player is only queued; bind, player state, packets and hooks wait for Update
    EXPECT_FALSE(sInstanceSaveMgr->PlayerIsPermBoundToInstance(Leaver->GetGUID(), TEST_MAP_ID,
                                                               DUNGEON_DIFFICULTY_HEROIC));
    EXPECT_EQ(Leaver->GetPendingBind(), TEST_INSTANCE_ID);
    EXPECT_EQ(EncounterBindHookProbe::CallCount(Leaver->GetGUID()), 0u);
    EXPECT_EQ(SaveCreatedCount(Leaver), 0u);
    EXPECT_EQ(LockoutAddedCount(Leaver), 0u);

    sInstanceSaveMgr->Update();

    EXPECT_TRUE(sInstanceSaveMgr->PlayerIsPermBoundToInstance(Leaver->GetGUID(), TEST_MAP_ID,
                                                              DUNGEON_DIFFICULTY_HEROIC));
    EXPECT_EQ(sInstanceSaveMgr->PlayerGetInstanceSave(Leaver->GetGUID(), TEST_MAP_ID, DUNGEON_DIFFICULTY_HEROIC),
              HeroicSave);
    EXPECT_EQ(Leaver->GetPendingBind(), 0u);
    EXPECT_EQ(EncounterBindHookProbe::CallCount(Leaver->GetGUID()), 1u);
    EXPECT_EQ(SaveCreatedCount(Leaver), 1u);
    EXPECT_EQ(LockoutAddedCount(Leaver), 1u);
    EXPECT_EQ(EncounterBindHookProbe::CallCount(Killer->GetGUID()), 1u);

    // A second Update finds the queue empty and does not fire again
    sInstanceSaveMgr->Update();

    EXPECT_EQ(EncounterBindHookProbe::CallCount(Leaver->GetGUID()), 1u);
    EXPECT_EQ(SaveCreatedCount(Leaver), 1u);
    EXPECT_EQ(LockoutAddedCount(Leaver), 1u);
}

// cppcheck-suppress syntaxError
TEST_F(EncounterParticipantBindTest, CrossMapParticipantLoggingOutBeforeUpdateTriggersNoHookOrPackets)
{
    MovePlayerToMap(Leaver, GetTestMap());

    ParticipantBindPacketCapture::Clear();
    EncounterBindHookProbe::Clear();
    EncounterBindHookProbe::Capturing = true;

    Unit::Kill(Killer, Boss.get());

    EXPECT_FALSE(sInstanceSaveMgr->PlayerIsPermBoundToInstance(Leaver->GetGUID(), TEST_MAP_ID,
                                                               DUNGEON_DIFFICULTY_HEROIC));
    EXPECT_EQ(EncounterBindHookProbe::CallCount(Leaver->GetGUID()), 0u);
    EXPECT_EQ(SaveCreatedCount(Leaver), 0u);
    EXPECT_EQ(LockoutAddedCount(Leaver), 0u);

    DisconnectPlayer(Leaver);
    sInstanceSaveMgr->Update();

    EXPECT_TRUE(sInstanceSaveMgr->PlayerIsPermBoundToInstance(Leaver->GetGUID(), TEST_MAP_ID,
                                                              DUNGEON_DIFFICULTY_HEROIC));
    EXPECT_EQ(sInstanceSaveMgr->PlayerGetInstanceSave(Leaver->GetGUID(), TEST_MAP_ID, DUNGEON_DIFFICULTY_HEROIC),
              HeroicSave);
    EXPECT_EQ(EncounterBindHookProbe::CallCount(Leaver->GetGUID()), 0u);
    EXPECT_EQ(SaveCreatedCount(Leaver), 0u);
    EXPECT_EQ(LockoutAddedCount(Leaver), 0u);
}

// cppcheck-suppress syntaxError
TEST_F(EncounterParticipantBindTest, ReformedGroupBindsAbsentNewMemberAndSkipsOldOnlyMember)
{
    // Leaver and OfflineMember participated and left; old group disbands and reforms without OfflineMember
    MovePlayerToMap(Leaver, GetTestMap());
    MovePlayerToMap(OfflineMember, GetTestMap());

    Killer->SetGroup(nullptr);
    Leaver->SetGroup(nullptr);
    OfflineMember->SetGroup(nullptr);
    NeverEntered->SetGroup(nullptr);
    sGroupMgr->RemoveGroup(GroupObj.get());
    GroupObj.reset();

    OtherGroup = std::make_unique<TestParticipantGroup>(96202, std::vector<Player*>{ Killer, Leaver, NeverEntered });
    sGroupMgr->AddGroup(OtherGroup.get());

    ASSERT_EQ(Boss->GetLootRecipientGroup(), nullptr);
    ASSERT_TRUE(Boss->HasAllowedLooter(Leaver->GetGUID()));
    ASSERT_TRUE(Boss->HasAllowedLooter(OfflineMember->GetGUID()));
    ASSERT_FALSE(Boss->HasAllowedLooter(NeverEntered->GetGUID()));

    ParticipantBindPacketCapture::Clear();
    EncounterBindHookProbe::Clear();
    EncounterBindHookProbe::Capturing = true;

    Unit::Kill(Killer, Boss.get());

    EXPECT_FALSE(sInstanceSaveMgr->PlayerIsPermBoundToInstance(Leaver->GetGUID(), TEST_MAP_ID,
                                                               DUNGEON_DIFFICULTY_HEROIC));

    sInstanceSaveMgr->Update();

    EXPECT_TRUE(sInstanceSaveMgr->PlayerIsPermBoundToInstance(Leaver->GetGUID(), TEST_MAP_ID,
                                                              DUNGEON_DIFFICULTY_HEROIC));
    EXPECT_EQ(sInstanceSaveMgr->PlayerGetInstanceSave(Leaver->GetGUID(), TEST_MAP_ID, DUNGEON_DIFFICULTY_HEROIC),
              HeroicSave);
    EXPECT_EQ(SaveCreatedCount(Leaver), 1u);
    EXPECT_EQ(EncounterBindHookProbe::CallCount(Leaver->GetGUID()), 1u);

    EXPECT_FALSE(sInstanceSaveMgr->PlayerIsPermBoundToInstance(OfflineMember->GetGUID(), TEST_MAP_ID,
                                                               DUNGEON_DIFFICULTY_HEROIC));
    EXPECT_EQ(SaveCreatedCount(OfflineMember), 0u);
    EXPECT_EQ(EncounterBindHookProbe::CallCount(OfflineMember->GetGUID()), 0u);

    EXPECT_FALSE(sInstanceSaveMgr->PlayerIsPermBoundToInstance(NeverEntered->GetGUID(), TEST_MAP_ID,
                                                               DUNGEON_DIFFICULTY_HEROIC));
    EXPECT_EQ(SaveCreatedCount(NeverEntered), 0u);
    EXPECT_EQ(EncounterBindHookProbe::CallCount(NeverEntered->GetGUID()), 0u);
}

// cppcheck-suppress syntaxError
TEST_F(EncounterParticipantBindTest, LootRecipientLeavingGroupInsideSkipsAbsentOldGroupMembers)
{
    // Killer leaves the group while staying inside; Leaver and OfflineMember remain in the old group outside
    GroupObj->RemoveMemberSlot(Killer->GetGUID());
    Killer->SetGroup(nullptr);
    MovePlayerToMap(Leaver, GetTestMap());
    DisconnectPlayer(OfflineMember);

    ASSERT_EQ(Boss->GetLootRecipientGroup(), GroupObj.get());
    ASSERT_EQ(Killer->GetGroup(), nullptr);
    ASSERT_TRUE(GroupObj->IsMember(Leaver->GetGUID()));
    ASSERT_TRUE(GroupObj->IsMember(OfflineMember->GetGUID()));
    ASSERT_TRUE(Boss->HasAllowedLooter(Leaver->GetGUID()));
    ASSERT_TRUE(Boss->HasAllowedLooter(OfflineMember->GetGUID()));

    ParticipantBindPacketCapture::Clear();
    EncounterBindHookProbe::Clear();
    EncounterBindHookProbe::Capturing = true;

    Unit::Kill(Killer, Boss.get());
    sInstanceSaveMgr->Update();

    EXPECT_TRUE(sInstanceSaveMgr->PlayerIsPermBoundToInstance(Killer->GetGUID(), TEST_MAP_ID,
                                                              DUNGEON_DIFFICULTY_HEROIC));
    EXPECT_EQ(SaveCreatedCount(Killer), 1u);
    EXPECT_EQ(EncounterBindHookProbe::CallCount(Killer->GetGUID()), 1u);

    EXPECT_FALSE(sInstanceSaveMgr->PlayerIsPermBoundToInstance(Leaver->GetGUID(), TEST_MAP_ID,
                                                               DUNGEON_DIFFICULTY_HEROIC));
    EXPECT_EQ(SaveCreatedCount(Leaver), 0u);
    EXPECT_EQ(EncounterBindHookProbe::CallCount(Leaver->GetGUID()), 0u);

    EXPECT_FALSE(sInstanceSaveMgr->PlayerIsPermBoundToInstance(OfflineMember->GetGUID(), TEST_MAP_ID,
                                                               DUNGEON_DIFFICULTY_HEROIC));
    EXPECT_EQ(SaveCreatedCount(OfflineMember), 0u);
    EXPECT_EQ(EncounterBindHookProbe::CallCount(OfflineMember->GetGUID()), 0u);
}

// cppcheck-suppress syntaxError
TEST_F(EncounterParticipantBindTest, GroupOfTheKillerCountsWhenTheLootRecipientIsOutside)
{
    // The group disbands, Killer (who has the loot right) leaves, the other two finish the boss in a new group
    MovePlayerToMap(Killer, GetTestMap());
    MovePlayerToMap(OfflineMember, GetTestMap());

    Killer->SetGroup(nullptr);
    Leaver->SetGroup(nullptr);
    OfflineMember->SetGroup(nullptr);
    NeverEntered->SetGroup(nullptr);
    sGroupMgr->RemoveGroup(GroupObj.get());
    GroupObj.reset();

    OtherGroup = std::make_unique<TestParticipantGroup>(96202, std::vector<Player*>{ Leaver, OfflineMember });
    sGroupMgr->AddGroup(OtherGroup.get());

    ASSERT_EQ(Boss->GetLootRecipientGUID(), Killer->GetGUID());
    ASSERT_TRUE(Boss->HasAllowedLooter(OfflineMember->GetGUID()));

    Unit::Kill(Leaver, Boss.get());
    sInstanceSaveMgr->Update();

    EXPECT_TRUE(sInstanceSaveMgr->PlayerIsPermBoundToInstance(Leaver->GetGUID(), TEST_MAP_ID,
                                                              DUNGEON_DIFFICULTY_HEROIC));
    EXPECT_TRUE(sInstanceSaveMgr->PlayerIsPermBoundToInstance(OfflineMember->GetGUID(), TEST_MAP_ID,
                                                              DUNGEON_DIFFICULTY_HEROIC));
    EXPECT_FALSE(sInstanceSaveMgr->PlayerIsPermBoundToInstance(Killer->GetGUID(), TEST_MAP_ID,
                                                               DUNGEON_DIFFICULTY_HEROIC));
}
