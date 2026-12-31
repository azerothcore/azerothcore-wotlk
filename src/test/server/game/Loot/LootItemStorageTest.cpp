/*
 * This file is part of the AzerothCore Project. See AUTHORS file for Copyright information
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by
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

#include "DatabaseEnv.h"
#include "Field.h"
#include "Group.h"
#include "Item.h"
#include "LootItemStorage.h"
#include "LootMgr.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Opcodes.h"
#include "Player.h"
#include "QuestDef.h"
#include "TestPlayer.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include <algorithm>
#include <cstddef>
#include <vector>

namespace
{
constexpr uint32 CONTAINER_ITEM_ID = 987601;
constexpr uint32 LOOT_ITEM_ID_A = 987602;
constexpr uint32 LOOT_ITEM_ID_B = 987603;
constexpr uint32 FILLER_ITEM_ID = 987604;
constexpr uint32 QUEST_ID = 987605;
constexpr uint32 RECIPE_SPELL_ID = 987606;

// quest_template columns the Quest constructor reads
constexpr std::size_t QUEST_TEMPLATE_FIELDS = 104;

// Asks for one LOOT_ITEM_ID_A
class CollectItemQuest : public Quest
{
public:
    explicit CollectItemQuest(std::vector<::Field> fields = std::vector<::Field>(QUEST_TEMPLATE_FIELDS))
        : Quest(fields.data())
    {
        Id = QUEST_ID;
        RequiredItemId[0] = LOOT_ITEM_ID_A;
        RequiredItemCount[0] = 1;
    }
};

class TestGroup : public Group
{
public:
    explicit TestGroup(std::vector<Player*> const& members)
    {
        m_guid = ObjectGuid::Create<HighGuid::Group>(900300);
        m_groupType = GROUPTYPE_NORMAL;
        for (Player* member : members)
            member->SetGroup(this, 0);
    }
};

std::vector<uint32> ExtractStatementIndices(TransactionBase const* trans)
{
    std::vector<uint32> indices;
    if (!trans)
        return indices;

    for (SQLElementData const& elem : trans->GetQueriesForTest())
    {
        if (elem.type != SQL_ELEMENT_PREPARED)
            continue;

        if (PreparedStatementBase* stmt = std::get<PreparedStatementBase*>(elem.element))
            indices.push_back(stmt->GetIndex());
    }

    return indices;
}

std::vector<std::vector<uint32>> DrainQueuedStatements()
{
    std::vector<std::vector<uint32>> batches;
    while (SQLOperation* op = CharacterDatabase.PopQueuedOperationForTest())
    {
        if (auto* txTask = dynamic_cast<TransactionTask*>(op))
            batches.push_back(ExtractStatementIndices(txTask->GetTransactionForTest()));
        else if (auto* stmtTask = dynamic_cast<PreparedStatementTask*>(op))
        {
            std::vector<uint32> single;
            if (PreparedStatementBase const* stmt = stmtTask->GetStatementForTest())
                single.push_back(stmt->GetIndex());

            batches.push_back(single);
        }

        delete op;
    }

    return batches;
}

bool ContainsStatement(std::vector<uint32> const& stmts, uint32 stmtIndex)
{
    return std::find(stmts.begin(), stmts.end(), stmtIndex) != stmts.end();
}

ItemTemplate MakeTemplate(uint32 entry, ItemFlags flags, uint32 stackable)
{
    ItemTemplate tmpl{};
    tmpl.ItemId = entry;
    tmpl.Class = ITEM_CLASS_TRADE_GOODS;
    tmpl.Flags = flags;
    tmpl.Stackable = stackable;
    tmpl.MaxCount = 0;
    return tmpl;
}

LootItem MakeLootItem(uint32 itemId, uint32 count, uint32 itemIndex)
{
    LootItem li{};
    li.itemid = itemId;
    li.itemIndex = itemIndex;
    li.count = count;
    li.randomSuffix = 0;
    li.randomPropertyId = 0;
    li.is_looted = false;
    li.is_blocked = false;
    li.freeforall = false;
    li.is_underthreshold = false;
    li.is_counted = true;
    li.needs_quest = false;
    li.follow_loot_rules = false;
    return li;
}
} // namespace

class LootItemStorageTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        CharacterDatabase.InitPreparedStatementSizesForTest(MAX_CHARACTERDATABASE_STATEMENTS, 32);
        DrainQueuedStatements();

        _containerTemplate = MakeTemplate(CONTAINER_ITEM_ID, ITEM_FLAG_HAS_LOOT, 1);
        _lootTemplateA = MakeTemplate(LOOT_ITEM_ID_A, ItemFlags(0), 20);
        _lootTemplateB = MakeTemplate(LOOT_ITEM_ID_B, ItemFlags(0), 20);
        _fillerTemplate = MakeTemplate(FILLER_ITEM_ID, ItemFlags(0), 1);

        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        _oldTemplateSize = templates->size();
        if (templates->size() <= FILLER_ITEM_ID)
            templates->resize(FILLER_ITEM_ID + 1, nullptr);

        (*templates)[CONTAINER_ITEM_ID] = &_containerTemplate;
        (*templates)[LOOT_ITEM_ID_A] = &_lootTemplateA;
        (*templates)[LOOT_ITEM_ID_B] = &_lootTemplateB;
        (*templates)[FILLER_ITEM_ID] = &_fillerTemplate;

        Looter = CreateTestPlayer(9601, "ContainerLooter");
        Looter->SetLevel(80);
        Looter->SetMoney(1000);
    }

    void TearDown() override
    {
        for (ObjectGuid const& guid : TrackedContainerGuids)
            sLootItemStorage->RemoveStoredLoot(guid);
        TrackedContainerGuids.clear();

        RemoveContainerLootTemplate();
        DrainQueuedStatements();

        IntegrationTestFixture::TearDown();

        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        (*templates)[CONTAINER_ITEM_ID] = nullptr;
        (*templates)[LOOT_ITEM_ID_A] = nullptr;
        (*templates)[LOOT_ITEM_ID_B] = nullptr;
        (*templates)[FILLER_ITEM_ID] = nullptr;
        templates->resize(_oldTemplateSize);
    }

    Item* GivePersistedContainer(ObjectGuid::LowType guidLow, uint8 slot, bool withSecondItem, uint32 gold)
    {
        Item* container = new Item();
        EXPECT_TRUE(container->Create(guidLow, CONTAINER_ITEM_ID, Looter));
        container->SetCount(1);
        Looter->VisualizeItem(slot, container);

        // Flush initial creation so the container starts in ITEM_UNCHANGED state with an empty update queue.
        CharacterDatabaseTransaction initTrans = CharacterDatabase.BeginTransaction();
        Looter->SaveInventoryAndGoldToDB(initTrans);

        container->m_lootGenerated = true;
        container->loot.clear();
        container->loot.containerGUID = container->GetGUID();
        container->loot.loot_type = LOOT_CORPSE;
        container->loot.gold = gold;
        container->loot.items.push_back(MakeLootItem(LOOT_ITEM_ID_A, 1, 0));
        ++container->loot.unlootedCount;
        if (withSecondItem)
        {
            container->loot.items.push_back(MakeLootItem(LOOT_ITEM_ID_B, 1, 1));
            ++container->loot.unlootedCount;
        }

        sLootItemStorage->AddNewStoredLoot(&container->loot, Looter);
        TrackedContainerGuids.push_back(container->GetGUID());
        DrainQueuedStatements();

        return container;
    }

    void AddContainerLootTemplate()
    {
        auto* lootTemplate = new LootTemplate();
        lootTemplate->AddEntry(new LootStoreItem(LOOT_ITEM_ID_A, 0, 100.0f, false, LOOT_MODE_DEFAULT, 0, 1, 1));
        LootTemplates_Item.m_LootTemplates[CONTAINER_ITEM_ID] = lootTemplate;
    }

    void RemoveContainerLootTemplate()
    {
        auto itr = LootTemplates_Item.m_LootTemplates.find(CONTAINER_ITEM_ID);
        if (itr == LootTemplates_Item.m_LootTemplates.end())
            return;

        delete itr->second;
        LootTemplates_Item.m_LootTemplates.erase(itr);
    }

    // Saves the loot of the container and loads it again.
    void ReloadContainerLoot(Item* container)
    {
        sLootItemStorage->RemoveStoredLoot(container->GetGUID());
        sLootItemStorage->AddNewStoredLoot(&container->loot, Looter);
        container->loot.clear();
        container->loot.containerGUID = container->GetGUID();
        ASSERT_TRUE(sLootItemStorage->LoadStoredLoot(container, Looter));
        DrainQueuedStatements();
    }

    void MakeCurrencyToken(uint32 itemId)
    {
        const_cast<ItemTemplate*>(sObjectMgr->GetItemTemplate(itemId))->BagFamily = BAG_FAMILY_MASK_CURRENCY_TOKENS;
    }

    // The player can't loot the item: it's a recipe that binds when picked up, and they know it
    void MakeKnownRecipe(uint32 itemId, Player* player)
    {
        auto* proto = const_cast<ItemTemplate*>(sObjectMgr->GetItemTemplate(itemId));
        proto->Class = ITEM_CLASS_RECIPE;
        proto->Bonding = BIND_WHEN_PICKED_UP;
        proto->Spells[1].SpellId = RECIPE_SPELL_ID;

        auto* spell = new PlayerSpell();
        spell->State = PLAYERSPELL_UNCHANGED;
        spell->Active = true;
        spell->specMask = SPEC_MASK_ALL;
        player->GetSpellMap()[RECIPE_SPELL_ID] = spell;
    }

    void AutostoreLootItem(uint8 slot)
    {
        WorldPacket pkt(CMSG_AUTOSTORE_LOOT_ITEM, 1);
        pkt << slot;
        Looter->GetSession()->HandleAutostoreLootItemOpcode(pkt);
    }

    TestPlayer* Looter = nullptr;
    std::vector<ObjectGuid> TrackedContainerGuids;

private:
    ItemTemplate _containerTemplate{};
    ItemTemplate _lootTemplateA{};
    ItemTemplate _lootTemplateB{};
    ItemTemplate _fillerTemplate{};
    std::size_t _oldTemplateSize = 0;
};

TEST_F(LootItemStorageTest, AutostoreContainerItemSavesInventoryInSameTransaction)
{
    Item* container = GivePersistedContainer(70001, INVENTORY_SLOT_ITEM_START, true, 0);
    Looter->SetLootGUID(container->GetGUID());

    WorldPacket pkt(CMSG_AUTOSTORE_LOOT_ITEM, 1);
    pkt << uint8(0);
    Looter->GetSession()->HandleAutostoreLootItemOpcode(pkt);

    auto batches = DrainQueuedStatements();
    ASSERT_EQ(batches.size(), 1u);
    EXPECT_TRUE(ContainsStatement(batches[0], CHAR_DEL_ITEMCONTAINER_SINGLE_ITEM));
    EXPECT_TRUE(ContainsStatement(batches[0], CHAR_REP_INVENTORY_ITEM));
    EXPECT_TRUE(ContainsStatement(batches[0], CHAR_REP_ITEM_INSTANCE));
}

TEST_F(LootItemStorageTest, AutostoreLastContainerItemDeletesContainerInSameTransaction)
{
    Item* container = GivePersistedContainer(70002, INVENTORY_SLOT_ITEM_START, false, 0);
    Looter->SetLootGUID(container->GetGUID());

    WorldPacket pkt(CMSG_AUTOSTORE_LOOT_ITEM, 1);
    pkt << uint8(0);
    Looter->GetSession()->HandleAutostoreLootItemOpcode(pkt);

    auto batches = DrainQueuedStatements();
    ASSERT_EQ(batches.size(), 1u);
    EXPECT_TRUE(ContainsStatement(batches[0], CHAR_DEL_ITEMCONTAINER_SINGLE_ITEM));
    EXPECT_TRUE(ContainsStatement(batches[0], CHAR_REP_INVENTORY_ITEM));
    EXPECT_TRUE(ContainsStatement(batches[0], CHAR_REP_ITEM_INSTANCE));
    EXPECT_TRUE(ContainsStatement(batches[0], CHAR_DEL_CHAR_INVENTORY_BY_ITEM));
    EXPECT_TRUE(ContainsStatement(batches[0], CHAR_DEL_ITEM_INSTANCE));
    EXPECT_TRUE(ContainsStatement(batches[0], CHAR_DEL_ITEMCONTAINER_CONTAINER));
}

TEST_F(LootItemStorageTest, LootingReloadedItemSavedAsUncountedDeletesContainer)
{
    AddContainerLootTemplate();
    Item* container = GivePersistedContainer(70008, INVENTORY_SLOT_ITEM_START, false, 0);

    // Save the row again the way it was saved before AddItem set is_counted.
    sLootItemStorage->RemoveStoredLoot(container->GetGUID());
    container->loot.items[0].is_counted = false;
    sLootItemStorage->AddNewStoredLoot(&container->loot, Looter);
    container->loot.clear();
    container->loot.containerGUID = container->GetGUID();

    ASSERT_TRUE(sLootItemStorage->LoadStoredLoot(container, Looter));
    ASSERT_EQ(container->loot.items.size(), 1u);
    EXPECT_EQ(container->loot.unlootedCount, 1u);
    DrainQueuedStatements();

    Looter->SetLootGUID(container->GetGUID());
    WorldPacket pkt(CMSG_AUTOSTORE_LOOT_ITEM, 1);
    pkt << uint8(0);
    Looter->GetSession()->HandleAutostoreLootItemOpcode(pkt);

    auto batches = DrainQueuedStatements();
    ASSERT_EQ(batches.size(), 1u);
    EXPECT_TRUE(ContainsStatement(batches[0], CHAR_DEL_ITEM_INSTANCE));
}

TEST_F(LootItemStorageTest, LootingReloadedFreeForAllItemDeletesContainer)
{
    AddContainerLootTemplate();
    Item* container = GivePersistedContainer(70012, INVENTORY_SLOT_ITEM_START, true, 0);
    container->loot.items[1].freeforall = true;
    container->loot.items[1].is_counted = false;
    ReloadContainerLoot(container);
    ASSERT_EQ(container->loot.items.size(), 2u);
    EXPECT_EQ(container->loot.unlootedCount, 2u);

    Looter->SetLootGUID(container->GetGUID());
    AutostoreLootItem(0);
    auto batches = DrainQueuedStatements();
    ASSERT_EQ(batches.size(), 1u);
    EXPECT_FALSE(ContainsStatement(batches[0], CHAR_DEL_ITEM_INSTANCE));

    AutostoreLootItem(1);
    batches = DrainQueuedStatements();
    ASSERT_EQ(batches.size(), 1u);
    EXPECT_TRUE(ContainsStatement(batches[0], CHAR_DEL_ITEM_INSTANCE));
}

TEST_F(LootItemStorageTest, ReloadedContainerWithOnlyFreeForAllItemsCanBeLooted)
{
    AddContainerLootTemplate();
    Item* container = GivePersistedContainer(70013, INVENTORY_SLOT_ITEM_START, false, 0);
    container->loot.items[0].freeforall = true;
    container->loot.items[0].is_counted = false;
    ReloadContainerLoot(container);
    ASSERT_EQ(container->loot.items.size(), 1u);
    EXPECT_EQ(container->loot.unlootedCount, 1u);

    Looter->SetLootGUID(container->GetGUID());
    AutostoreLootItem(0);
    auto batches = DrainQueuedStatements();
    ASSERT_EQ(batches.size(), 1u);
    EXPECT_TRUE(ContainsStatement(batches[0], CHAR_DEL_ITEM_INSTANCE));
}

TEST_F(LootItemStorageTest, ReloadedLootIsCountedWhenContainerHasMultiDropFlag)
{
    AddContainerLootTemplate();
    Item* container = GivePersistedContainer(70014, INVENTORY_SLOT_ITEM_START, true, 0);
    const_cast<ItemTemplate*>(container->GetTemplate())->Flags = ItemFlags(ITEM_FLAG_HAS_LOOT | ITEM_FLAG_MULTI_DROP);
    for (LootItem& item : container->loot.items)
        item.is_counted = false;

    ReloadContainerLoot(container);
    ASSERT_EQ(container->loot.items.size(), 2u);
    EXPECT_EQ(container->loot.unlootedCount, 2u);
}

TEST_F(LootItemStorageTest, ReloadedContainerKeepsCurrencyToken)
{
    AddContainerLootTemplate();
    MakeCurrencyToken(LOOT_ITEM_ID_B);
    Item* container = GivePersistedContainer(70015, INVENTORY_SLOT_ITEM_START, true, 0);

    ReloadContainerLoot(container);
    ASSERT_EQ(container->loot.items.size(), 2u);
    EXPECT_EQ(container->loot.items[1].itemid, LOOT_ITEM_ID_B);
    EXPECT_EQ(container->loot.unlootedCount, 2u);
}

TEST_F(LootItemStorageTest, ReloadedContainerDoesNotKeepCurrencyTokenGivenToPlayer)
{
    AddContainerLootTemplate();
    MakeCurrencyToken(LOOT_ITEM_ID_B);
    Item* container = GivePersistedContainer(70016, INVENTORY_SLOT_ITEM_START, true, 0);
    container->loot.items[1].freeforall = true;
    container->loot.items[1].is_counted = false;
    container->loot.unlootedCount = 1;
    container->loot.FillNotNormalLootFor(Looter);
    ASSERT_EQ(Looter->GetItemCount(LOOT_ITEM_ID_B), 1u);
    ASSERT_EQ(container->loot.unlootedCount, 1u);

    ReloadContainerLoot(container);
    ASSERT_EQ(container->loot.items.size(), 1u);
    EXPECT_EQ(container->loot.items[0].itemid, LOOT_ITEM_ID_A);
    EXPECT_EQ(container->loot.unlootedCount, 1u);
    EXPECT_EQ(Looter->GetItemCount(LOOT_ITEM_ID_B), 1u);
}

TEST_F(LootItemStorageTest, ReloadedContainerKeepsQuestItem)
{
    AddContainerLootTemplate();
    Item* container = GivePersistedContainer(70017, INVENTORY_SLOT_ITEM_START, true, 0);
    const_cast<ItemTemplate*>(sObjectMgr->GetItemTemplate(LOOT_ITEM_ID_B))->FlagsCu = ITEM_FLAGS_CU_IGNORE_QUEST_STATUS;
    Loot& loot = container->loot;
    loot.items[1].needs_quest = true;
    loot.quest_items.push_back(loot.items[1]);
    loot.items.pop_back();

    ReloadContainerLoot(container);
    ASSERT_EQ(loot.items.size(), 1u);
    ASSERT_EQ(loot.quest_items.size(), 1u);
    EXPECT_EQ(loot.quest_items[0].itemid, LOOT_ITEM_ID_B);
    EXPECT_EQ(loot.unlootedCount, 2u);

    Looter->SetLootGUID(container->GetGUID());
    AutostoreLootItem(0);
    auto batches = DrainQueuedStatements();
    ASSERT_EQ(batches.size(), 1u);
    EXPECT_FALSE(ContainsStatement(batches[0], CHAR_DEL_ITEM_INSTANCE));

    AutostoreLootItem(1);
    batches = DrainQueuedStatements();
    ASSERT_EQ(batches.size(), 1u);
    EXPECT_TRUE(ContainsStatement(batches[0], CHAR_DEL_ITEM_INSTANCE));
    EXPECT_EQ(Looter->GetItemCount(LOOT_ITEM_ID_B), 1u);
}

TEST_F(LootItemStorageTest, LootingOneOfTwoEqualItemsRemovesItsOwnStoredEntry)
{
    AddContainerLootTemplate();
    Item* container = GivePersistedContainer(70018, INVENTORY_SLOT_ITEM_START, true, 0);
    Loot& loot = container->loot;
    loot.items[1].itemid = LOOT_ITEM_ID_A;
    sLootItemStorage->RemoveStoredLoot(container->GetGUID());
    sLootItemStorage->AddNewStoredLoot(&loot, Looter);

    Looter->SetLootGUID(container->GetGUID());
    AutostoreLootItem(1);

    loot.clear();
    loot.containerGUID = container->GetGUID();
    ASSERT_TRUE(sLootItemStorage->LoadStoredLoot(container, Looter));
    ASSERT_EQ(loot.items.size(), 1u);
    EXPECT_EQ(loot.items[0].itemIndex, 0u);
}

TEST_F(LootItemStorageTest, LootContainerMoneySavesGoldInSameTransaction)
{
    Item* container = GivePersistedContainer(70003, INVENTORY_SLOT_ITEM_START, false, 500);
    Looter->SetLootGUID(container->GetGUID());

    WorldPacket pkt(CMSG_LOOT_MONEY, 0);
    Looter->GetSession()->HandleLootMoneyOpcode(pkt);

    auto batches = DrainQueuedStatements();
    ASSERT_EQ(batches.size(), 1u);
    EXPECT_TRUE(ContainsStatement(batches[0], CHAR_DEL_ITEMCONTAINER_SINGLE_ITEM));
    EXPECT_TRUE(ContainsStatement(batches[0], CHAR_UDP_CHAR_MONEY));
    EXPECT_EQ(Looter->GetMoney(), 1500u);
}

TEST_F(LootItemStorageTest, DestroySavedContainerDefersStoredLootDeleteToSaveTransaction)
{
    GivePersistedContainer(70004, INVENTORY_SLOT_ITEM_START, true, 500);

    Looter->DestroyItem(INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_ITEM_START, true);

    // Must not delete item_loot_storage before the item itself is deleted from DB.
    auto immediateBatches = DrainQueuedStatements();
    EXPECT_TRUE(immediateBatches.empty());

    CharacterDatabaseTransaction trans = CharacterDatabase.BeginTransaction();
    Looter->SaveInventoryAndGoldToDB(trans);

    EXPECT_TRUE(DrainQueuedStatements().empty());

    auto stmts = ExtractStatementIndices(trans.get());
    EXPECT_TRUE(ContainsStatement(stmts, CHAR_DEL_CHAR_INVENTORY_BY_ITEM));
    EXPECT_TRUE(ContainsStatement(stmts, CHAR_DEL_ITEM_INSTANCE));
    EXPECT_TRUE(ContainsStatement(stmts, CHAR_DEL_ITEMCONTAINER_CONTAINER));
}

TEST_F(LootItemStorageTest, BuybackContainerSaveAppendsStoredLootDeleteToTransaction)
{
    Item* container = GivePersistedContainer(70005, INVENTORY_SLOT_ITEM_START, true, 0);
    Looter->RemoveItem(INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_ITEM_START, false);
    Looter->AddItemToBuyBackSlot(container, 10);
    DrainQueuedStatements();

    CharacterDatabaseTransaction trans = CharacterDatabase.BeginTransaction();
    Looter->SaveInventoryAndGoldToDB(trans);

    EXPECT_TRUE(DrainQueuedStatements().empty());

    auto stmts = ExtractStatementIndices(trans.get());
    EXPECT_TRUE(ContainsStatement(stmts, CHAR_DEL_CHAR_INVENTORY_BY_ITEM));
    EXPECT_TRUE(ContainsStatement(stmts, CHAR_DEL_ITEM_INSTANCE));
    EXPECT_TRUE(ContainsStatement(stmts, CHAR_DEL_ITEMCONTAINER_CONTAINER));
}

TEST_F(LootItemStorageTest, BoughtBackContainerKeepsItsStoredLoot)
{
    AddContainerLootTemplate();
    Item* container = GivePersistedContainer(70024, INVENTORY_SLOT_ITEM_START, true, 500);
    ObjectGuid const contGuid = container->GetGUID();
    Looter->RemoveItem(INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_ITEM_START, false);
    Looter->AddItemToBuyBackSlot(container, 10);

    CharacterDatabaseTransaction trans = CharacterDatabase.BeginTransaction();
    Looter->SaveInventoryAndGoldToDB(trans);
    ASSERT_TRUE(ContainsStatement(ExtractStatementIndices(trans.get()), CHAR_DEL_ITEMCONTAINER_CONTAINER));
    DrainQueuedStatements();

    EXPECT_TRUE(sLootItemStorage->HasStoredLoot(contGuid));
    Looter->RemoveItemFromBuyBackSlot(BUYBACK_SLOT_START, false);
    Looter->StoreItem({ ItemPosCount((INVENTORY_SLOT_BAG_0 << 8) | INVENTORY_SLOT_ITEM_START, 1) }, container, true);

    // Nothing is written until the container is saved too
    EXPECT_TRUE(DrainQueuedStatements().empty());

    trans = CharacterDatabase.BeginTransaction();
    Looter->SaveInventoryAndGoldToDB(trans);
    EXPECT_TRUE(DrainQueuedStatements().empty());

    // The money and the two items
    std::vector<uint32> const stmts = ExtractStatementIndices(trans.get());
    EXPECT_TRUE(ContainsStatement(stmts, CHAR_REP_ITEM_INSTANCE));
    EXPECT_EQ(std::ranges::count(stmts, uint32(CHAR_INS_ITEMCONTAINER_SINGLE_ITEM)), 3);

    // As after a relog
    container->m_lootGenerated = false;
    container->loot.clear();
    ASSERT_TRUE(sLootItemStorage->LoadStoredLoot(container, Looter));
    EXPECT_EQ(container->loot.gold, 500u);
    EXPECT_EQ(container->loot.items.size(), 2u);
}

TEST_F(LootItemStorageTest, NewContainerOpenedBeforeTheSaveHasItsStoredLootOnce)
{
    Item* container = GivePersistedContainer(70026, INVENTORY_SLOT_ITEM_START, true, 0);
    container->SetState(ITEM_NEW, Looter);

    CharacterDatabaseTransaction trans = CharacterDatabase.BeginTransaction();
    Looter->SaveInventoryAndGoldToDB(trans);

    // Opening it already wrote the rows, and the table has no key
    std::vector<uint32> const stmts = ExtractStatementIndices(trans.get());
    EXPECT_EQ(std::ranges::count(stmts, uint32(CHAR_INS_ITEMCONTAINER_SINGLE_ITEM)), 2);
    EXPECT_LT(std::ranges::find(stmts, uint32(CHAR_DEL_ITEMCONTAINER_CONTAINER)),
        std::ranges::find(stmts, uint32(CHAR_INS_ITEMCONTAINER_SINGLE_ITEM)));
}

TEST_F(LootItemStorageTest, WrappedContainerKeepsItsStoredLootUntilItIsDestroyed)
{
    Item* container = GivePersistedContainer(70027, INVENTORY_SLOT_ITEM_START, true, 0);
    ObjectGuid const contGuid = container->GetGUID();
    container->SetState(ITEM_NEW, Looter);
    container->SetEntry(LOOT_ITEM_ID_A);
    container->SetFlag(ITEM_FIELD_FLAGS, ITEM_FIELD_FLAG_WRAPPED);

    CharacterDatabaseTransaction trans = CharacterDatabase.BeginTransaction();
    Looter->SaveInventoryAndGoldToDB(trans);
    EXPECT_EQ(std::ranges::count(ExtractStatementIndices(trans.get()), uint32(CHAR_INS_ITEMCONTAINER_SINGLE_ITEM)), 2);

    Looter->DestroyItem(INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_ITEM_START, false);
    trans = CharacterDatabase.BeginTransaction();
    Looter->SaveInventoryAndGoldToDB(trans);
    EXPECT_FALSE(sLootItemStorage->HasStoredLoot(contGuid));
}

TEST_F(LootItemStorageTest, ContainerThatCannotBeBoughtBackLosesItsStoredLoot)
{
    Item* container = GivePersistedContainer(70025, INVENTORY_SLOT_ITEM_START, true, 0);
    ObjectGuid const contGuid = container->GetGUID();
    Looter->RemoveItem(INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_ITEM_START, false);
    Looter->AddItemToBuyBackSlot(container, 10);

    CharacterDatabaseTransaction trans = CharacterDatabase.BeginTransaction();
    Looter->SaveInventoryAndGoldToDB(trans);
    ASSERT_TRUE(sLootItemStorage->HasStoredLoot(contGuid));

    Looter->RemoveItemFromBuyBackSlot(BUYBACK_SLOT_START, true);
    EXPECT_FALSE(sLootItemStorage->HasStoredLoot(contGuid));
}

TEST_F(LootItemStorageTest, AutostoreContainerItemWithFullBagsDoesNotMailOrDeleteStoredLoot)
{
    Item* container = GivePersistedContainer(70006, INVENTORY_SLOT_ITEM_START, true, 0);
    for (uint8 slot = INVENTORY_SLOT_ITEM_START + 1; slot < INVENTORY_SLOT_ITEM_END; ++slot)
    {
        Item* filler = new Item();
        ASSERT_TRUE(filler->Create(70100 + slot, FILLER_ITEM_ID, Looter));
        filler->SetCount(1);
        Looter->VisualizeItem(slot, filler);
    }

    CharacterDatabaseTransaction initTrans = CharacterDatabase.BeginTransaction();
    Looter->SaveInventoryAndGoldToDB(initTrans);
    DrainQueuedStatements();

    Looter->SetLootGUID(container->GetGUID());

    WorldPacket pkt(CMSG_AUTOSTORE_LOOT_ITEM, 1);
    pkt << uint8(0);
    Looter->GetSession()->HandleAutostoreLootItemOpcode(pkt);

    auto batches = DrainQueuedStatements();
    EXPECT_TRUE(batches.empty());
    EXPECT_FALSE(container->loot.items[0].is_looted);
    EXPECT_EQ(container->loot.unlootedCount, 2u);
}

TEST_F(LootItemStorageTest, RemoveHelpersAppendToCallerTransaction)
{
    Item* container = GivePersistedContainer(70007, INVENTORY_SLOT_ITEM_START, true, 500);
    ObjectGuid const contGuid = container->GetGUID();

    CharacterDatabaseTransaction trans = CharacterDatabase.BeginTransaction();
    container->loot.unlootedCount = 1;
    sLootItemStorage->RemoveStoredLootItem(contGuid, LOOT_ITEM_ID_A, 1, &container->loot, 0, trans);
    sLootItemStorage->RemoveStoredLootMoney(contGuid, &container->loot, trans);
    sLootItemStorage->RemoveStoredLoot(contGuid, trans);

    EXPECT_TRUE(DrainQueuedStatements().empty());
    EXPECT_FALSE(sLootItemStorage->HasStoredLoot(contGuid));

    auto stmts = ExtractStatementIndices(trans.get());
    ASSERT_EQ(stmts.size(), 3u);
    EXPECT_EQ(stmts[0], CHAR_DEL_ITEMCONTAINER_SINGLE_ITEM);
    EXPECT_EQ(stmts[1], CHAR_DEL_ITEMCONTAINER_SINGLE_ITEM);
    EXPECT_EQ(stmts[2], CHAR_DEL_ITEMCONTAINER_CONTAINER);
}

TEST_F(LootItemStorageTest, LootContainerMoneyLastEntryDeletesContainerInSameTransaction)
{
    Item* container = GivePersistedContainer(70008, INVENTORY_SLOT_ITEM_START, false, 750);
    container->loot.items[0].is_looted = true;
    container->loot.unlootedCount = 0;
    Looter->SetLootGUID(container->GetGUID());

    WorldPacket pkt(CMSG_LOOT_MONEY, 0);
    Looter->GetSession()->HandleLootMoneyOpcode(pkt);

    auto batches = DrainQueuedStatements();
    ASSERT_EQ(batches.size(), 1u);
    EXPECT_TRUE(ContainsStatement(batches[0], CHAR_DEL_ITEMCONTAINER_SINGLE_ITEM));
    EXPECT_TRUE(ContainsStatement(batches[0], CHAR_UDP_CHAR_MONEY));
    EXPECT_TRUE(ContainsStatement(batches[0], CHAR_DEL_CHAR_INVENTORY_BY_ITEM));
    EXPECT_TRUE(ContainsStatement(batches[0], CHAR_DEL_ITEM_INSTANCE));
    EXPECT_TRUE(ContainsStatement(batches[0], CHAR_DEL_ITEMCONTAINER_CONTAINER));
    EXPECT_EQ(Looter->GetMoney(), 1750u);
}

TEST_F(LootItemStorageTest, DestroyUnsavedOpenedContainerCleansUpStoredLoot)
{
    Item* container = new Item();
    ASSERT_TRUE(container->Create(70009, CONTAINER_ITEM_ID, Looter));
    container->SetCount(1);
    Looter->VisualizeItem(INVENTORY_SLOT_ITEM_START, container);
    ASSERT_EQ(container->GetState(), ITEM_NEW);

    container->m_lootGenerated = true;
    container->loot.clear();
    container->loot.containerGUID = container->GetGUID();
    container->loot.loot_type = LOOT_CORPSE;
    container->loot.gold = 200;
    sLootItemStorage->AddNewStoredLoot(&container->loot, Looter);
    TrackedContainerGuids.push_back(container->GetGUID());
    DrainQueuedStatements();
    ASSERT_TRUE(sLootItemStorage->HasStoredLoot(container->GetGUID()));

    ObjectGuid const contGuid = container->GetGUID();
    Looter->DestroyItem(INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_ITEM_START, true);

    EXPECT_FALSE(sLootItemStorage->HasStoredLoot(contGuid));
    auto batches = DrainQueuedStatements();
    ASSERT_EQ(batches.size(), 1u);
    EXPECT_TRUE(ContainsStatement(batches[0], CHAR_DEL_ITEMCONTAINER_CONTAINER));
}

TEST_F(LootItemStorageTest, StoreLootItemDirectCallSavesContainerLootInOneTransaction)
{
    Item* container = GivePersistedContainer(70010, INVENTORY_SLOT_ITEM_START, true, 0);
    Looter->SetLootGUID(container->GetGUID());

    InventoryResult msg = EQUIP_ERR_OK;
    LootItem* taken = Looter->StoreLootItem(0, &container->loot, msg);
    ASSERT_NE(taken, nullptr);
    EXPECT_EQ(msg, EQUIP_ERR_OK);

    auto batches = DrainQueuedStatements();
    ASSERT_EQ(batches.size(), 1u);
    EXPECT_TRUE(ContainsStatement(batches[0], CHAR_DEL_ITEMCONTAINER_SINGLE_ITEM));
    EXPECT_TRUE(ContainsStatement(batches[0], CHAR_REP_INVENTORY_ITEM));
    EXPECT_TRUE(ContainsStatement(batches[0], CHAR_REP_ITEM_INSTANCE));
}

TEST_F(LootItemStorageTest, AutostoreLastVisibleItemOnUnsavedContainerCleansHiddenStoredLoot)
{
    Item* container = new Item();
    ASSERT_TRUE(container->Create(70011, CONTAINER_ITEM_ID, Looter));
    container->SetCount(1);
    Looter->VisualizeItem(INVENTORY_SLOT_ITEM_START, container);
    ASSERT_EQ(container->GetState(), ITEM_NEW);

    container->m_lootGenerated = true;
    container->loot.clear();
    container->loot.containerGUID = container->GetGUID();
    container->loot.loot_type = LOOT_CORPSE;
    container->loot.gold = 0;

    // One visible counted item plus one uncounted hidden item stored in item_loot_storage.
    container->loot.items.push_back(MakeLootItem(LOOT_ITEM_ID_A, 1, 0));
    container->loot.items.push_back(MakeLootItem(LOOT_ITEM_ID_B, 1, 1));
    container->loot.unlootedCount = 1;

    sLootItemStorage->AddNewStoredLoot(&container->loot, Looter);
    ObjectGuid const contGuid = container->GetGUID();
    TrackedContainerGuids.push_back(contGuid);
    DrainQueuedStatements();

    Looter->SetLootGUID(contGuid);

    WorldPacket pkt(CMSG_AUTOSTORE_LOOT_ITEM, 1);
    pkt << uint8(0);
    Looter->GetSession()->HandleAutostoreLootItemOpcode(pkt);

    EXPECT_FALSE(sLootItemStorage->HasStoredLoot(contGuid));

    auto batches = DrainQueuedStatements();
    ASSERT_EQ(batches.size(), 1u);
    EXPECT_TRUE(ContainsStatement(batches[0], CHAR_DEL_ITEMCONTAINER_SINGLE_ITEM));
    EXPECT_TRUE(ContainsStatement(batches[0], CHAR_DEL_ITEMCONTAINER_CONTAINER));
    EXPECT_TRUE(ContainsStatement(batches[0], CHAR_REP_INVENTORY_ITEM));
    EXPECT_TRUE(ContainsStatement(batches[0], CHAR_REP_ITEM_INSTANCE));
}

TEST_F(LootItemStorageTest, ReloadedQuestItemIsNotCountedWithTheItemsInTheBank)
{
    AddContainerLootTemplate();
    CollectItemQuest quest;
    sObjectMgr->AddQuestTemplateForTest(&quest);
    QuestStatusData status;
    status.Status = QUEST_STATUS_INCOMPLETE;
    Looter->getQuestStatusMap()[QUEST_ID] = status;
    Looter->SetQuestSlot(0, QUEST_ID);

    Item* container = GivePersistedContainer(70019, INVENTORY_SLOT_ITEM_START, false, 0);
    Loot& loot = container->loot;
    loot.items[0].needs_quest = true;
    loot.quest_items.push_back(loot.items[0]);
    loot.items.clear();

    ReloadContainerLoot(container);
    EXPECT_EQ(loot.unlootedCount, 1u);

    uint16 const bankSlot = (INVENTORY_SLOT_BAG_0 << 8) | BANK_SLOT_ITEM_START;
    Looter->BankItem({ ItemPosCount(bankSlot, 1) }, Item::CreateItem(LOOT_ITEM_ID_A, 1, Looter), false);
    ReloadContainerLoot(container);
    EXPECT_EQ(loot.quest_items.size(), 1u);
    EXPECT_EQ(loot.unlootedCount, 0u);

    sObjectMgr->RemoveQuestTemplateForTest(QUEST_ID);
}

TEST_F(LootItemStorageTest, ReloadedContainerIsNotKeptByAKnownRecipe)
{
    AddContainerLootTemplate();
    Item* container = GivePersistedContainer(70020, INVENTORY_SLOT_ITEM_START, true, 0);
    MakeKnownRecipe(LOOT_ITEM_ID_B, Looter);

    ReloadContainerLoot(container);
    ASSERT_EQ(container->loot.items.size(), 2u);
    EXPECT_EQ(container->loot.unlootedCount, 1u);

    Looter->SetLootGUID(container->GetGUID());
    AutostoreLootItem(0);
    auto batches = DrainQueuedStatements();
    ASSERT_EQ(batches.size(), 1u);
    EXPECT_TRUE(ContainsStatement(batches[0], CHAR_DEL_ITEM_INSTANCE));
}

TEST_F(LootItemStorageTest, OpenedContainerIsCountedForItsNewOwner)
{
    AddContainerLootTemplate();
    Item* container = GivePersistedContainer(70022, INVENTORY_SLOT_ITEM_START, true, 0);
    MakeKnownRecipe(LOOT_ITEM_ID_B, Looter);
    Looter->SendLoot(container->GetGUID(), LOOT_CORPSE);
    EXPECT_EQ(container->loot.unlootedCount, 1u);

    // Like the mail, without loading the item again
    Looter->SetLootGUID(ObjectGuid::Empty);
    Looter->MoveItemFromInventory(INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_ITEM_START, true);
    TestPlayer* newOwner = CreateTestPlayer(9603, "NewOwner");
    newOwner->VisualizeItem(INVENTORY_SLOT_ITEM_START, container);
    newOwner->SendLoot(container->GetGUID(), LOOT_CORPSE);
    ASSERT_EQ(container->loot.items.size(), 2u);
    EXPECT_EQ(container->loot.unlootedCount, 2u);
}

TEST_F(LootItemStorageTest, OpenedContainerIsNotKeptByARecipeLearnedLater)
{
    AddContainerLootTemplate();
    Item* container = GivePersistedContainer(70023, INVENTORY_SLOT_ITEM_START, true, 0);
    Looter->SendLoot(container->GetGUID(), LOOT_CORPSE);
    EXPECT_EQ(container->loot.unlootedCount, 2u);

    MakeKnownRecipe(LOOT_ITEM_ID_B, Looter);
    Looter->SetLootGUID(ObjectGuid::Empty);
    Looter->SendLoot(container->GetGUID(), LOOT_CORPSE);
    ASSERT_EQ(container->loot.items.size(), 2u);
    EXPECT_EQ(container->loot.unlootedCount, 1u);
    DrainQueuedStatements();

    AutostoreLootItem(0);
    auto batches = DrainQueuedStatements();
    ASSERT_EQ(batches.size(), 1u);
    EXPECT_TRUE(ContainsStatement(batches[0], CHAR_DEL_ITEM_INSTANCE));
}

TEST_F(LootItemStorageTest, OtherGroupMembersDoNotCountForAContainer)
{
    MakeKnownRecipe(LOOT_ITEM_ID_A, Looter);
    Player* member = CreateTestPlayer(9602, "GroupMember");
    TestGroup group({ Looter, member });
    ObjectAccessor::AddObject<Player>(Looter);

    LootStoreItem const recipe(LOOT_ITEM_ID_A, 0, 100.0f, false, LOOT_MODE_DEFAULT, 0, 1, 1);
    Loot corpseLoot;
    corpseLoot.lootOwnerGUID = Looter->GetGUID();
    corpseLoot.AddItem(recipe);
    EXPECT_EQ(corpseLoot.unlootedCount, 1u);

    Loot containerLoot;
    containerLoot.lootOwnerGUID = Looter->GetGUID();
    containerLoot.containerGUID = ObjectGuid::Create<HighGuid::Item>(70021);
    containerLoot.AddItem(recipe);
    EXPECT_EQ(containerLoot.items.size(), 1u);
    EXPECT_EQ(containerLoot.unlootedCount, 0u);

    ObjectAccessor::RemoveObject<Player>(Looter);
    Looter->SetGroup(nullptr);
    member->SetGroup(nullptr);
}
