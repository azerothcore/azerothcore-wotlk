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

#include "ByteBuffer.h"
#include "Creature.h"
#include "Define.h"
#include "Field.h"
#include "Group.h"
#include "IntegrationTestFixture.h"
#include "Item.h"
#include "ItemTemplate.h"
#include "LootMgr.h"
#include "ObjectGuid.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "QuestDef.h"
#include "TestCreature.h"
#include "TestPlayer.h"
#include "WorldConfig.h"
#include "gmock/gmock.h"
#include "gtest/gtest.h"
#include <cstddef>
#include <memory>
#include <vector>

namespace
{
constexpr uint32 TEST_QUEST_ID = 99060;
constexpr uint32 TEST_QUEST_ITEM_ID = 900110;
constexpr uint32 REQUIRED_ITEM_COUNT = 10;

// quest_template columns the Quest constructor reads
constexpr std::size_t QUEST_TEMPLATE_FIELDS = 104;

class CollectItemsQuest : public Quest
{
public:
    CollectItemsQuest() : Quest(EmptyFields().data())
    {
        Id = TEST_QUEST_ID;
        RequiredItemId[0] = TEST_QUEST_ITEM_ID;
        RequiredItemCount[0] = REQUIRED_ITEM_COUNT;
    }

private:
    static std::vector<::Field>& EmptyFields()
    {
        static std::vector<::Field> fields(QUEST_TEMPLATE_FIELDS);
        return fields;
    }
};

class MasterLootGroup : public Group
{
public:
    MasterLootGroup(Player* masterLooter, Player* member)
    {
        m_guid = ObjectGuid::Create<HighGuid::Group>(9704);
        m_leaderGuid = masterLooter->GetGUID();
        m_groupType = GROUPTYPE_NORMAL;
        m_lootMethod = MASTER_LOOT;
        m_masterLooterGuid = masterLooter->GetGUID();

        for (Player* player : { masterLooter, member })
        {
            m_memberSlots.push_back({ player->GetGUID(), player->GetName(), 0, 0, 0 });
            player->SetGroup(this, 0);
        }
    }
};

class BankedQuestItemTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        ON_CALL(*GetWorldMock(), getFloatConfig(CONFIG_GROUP_XP_DISTANCE)).WillByDefault(testing::Return(74.0f));

        _itemTemplate.ItemId = TEST_QUEST_ITEM_ID;
        _itemTemplate.Class = ITEM_CLASS_QUEST;
        _itemTemplate.InventoryType = INVTYPE_NON_EQUIP;
        _itemTemplate.Stackable = REQUIRED_ITEM_COUNT;

        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        _oldTemplateSize = templates->size();
        if (templates->size() <= TEST_QUEST_ITEM_ID)
            templates->resize(TEST_QUEST_ITEM_ID + 1);
        (*templates)[TEST_QUEST_ITEM_ID] = &_itemTemplate;

        // The Quest constructor reads world config: build it once the world mock is in place
        _quest = std::make_unique<CollectItemsQuest>();
        sObjectMgr->AddQuestTemplateForTest(_quest.get());

        First = CreateTestPlayer(9701, "First");
        Second = CreateTestPlayer(9702, "Second");
        for (TestPlayer* player : { First, Second })
        {
            QuestStatusData status;
            status.Status = QUEST_STATUS_INCOMPLETE;
            player->getQuestStatusMap()[TEST_QUEST_ID] = status;
            player->SetQuestSlot(0, TEST_QUEST_ID);
        }

        Corpse = CreateTestCreature(9703, 18131, TEST_FACTION_HOSTILE_TO_ALL);
        LootItem questItem{};
        questItem.itemid = TEST_QUEST_ITEM_ID;
        questItem.count = 1;
        questItem.needs_quest = true;
        Corpse->loot.quest_items.push_back(questItem);
    }

    void TearDown() override
    {
        First->SetGroup(nullptr);
        Second->SetGroup(nullptr);
        _group.reset();

        sObjectMgr->RemoveQuestTemplateForTest(TEST_QUEST_ID);
        _quest.reset();

        IntegrationTestFixture::TearDown();

        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        (*templates)[TEST_QUEST_ITEM_ID] = nullptr;
        templates->resize(_oldTemplateSize);
    }

    // Puts both players in a group with Master Loot, with First as the master looter
    void GroupWithMasterLoot() { _group = std::make_unique<MasterLootGroup>(First, Second); }

    void FillLootForBoth()
    {
        for (TestPlayer* player : { First, Second })
            Corpse->loot.FillNotNormalLootFor(player, Corpse);
    }

    static void PutAllItemsInBank(Player* player)
    {
        uint16 const bankSlot = (INVENTORY_SLOT_BAG_0 << 8) | BANK_SLOT_ITEM_START;
        Item* item = Item::CreateItem(TEST_QUEST_ITEM_ID, REQUIRED_ITEM_COUNT, player);
        player->BankItem({ ItemPosCount(bankSlot, REQUIRED_ITEM_COUNT) }, item, false);
    }

    // Opens the loot window and returns how many items it shows
    uint8 OpenLootWindow(Player* player, PermissionTypes permission = ALL_PERMISSION)
    {
        ByteBuffer data;
        data << LootView(Corpse->loot, player, permission);

        uint32 gold = 0;
        uint8 itemCount = 0;
        data >> gold >> itemCount;
        return itemCount;
    }

    TestPlayer* First = nullptr;
    TestPlayer* Second = nullptr;
    TestCreature* Corpse = nullptr;

private:
    ItemTemplate _itemTemplate{};
    std::size_t _oldTemplateSize = 0;
    std::unique_ptr<CollectItemsQuest> _quest;
    std::unique_ptr<MasterLootGroup> _group;
};
} // namespace

// cppcheck-suppress syntaxError
TEST_F(BankedQuestItemTest, ItemIsNotLeftOnTheCorpse)
{
    PutAllItemsInBank(First);
    Corpse->loot.FillNotNormalLootFor(First, Corpse);
    EXPECT_TRUE(Corpse->loot.isLooted());

    EXPECT_EQ(OpenLootWindow(First), 0);
    EXPECT_TRUE(Corpse->loot.isLooted());
}

// cppcheck-suppress syntaxError
TEST_F(BankedQuestItemTest, OthersStillGetTheItem)
{
    PutAllItemsInBank(First);
    FillLootForBoth();

    EXPECT_EQ(OpenLootWindow(First), 0);
    EXPECT_EQ(OpenLootWindow(Second), 1);
    EXPECT_FALSE(Corpse->loot.isLooted());
}

// cppcheck-suppress syntaxError
TEST_F(BankedQuestItemTest, ItemsBankedAfterTheKill)
{
    FillLootForBoth();

    PutAllItemsInBank(First);
    EXPECT_EQ(OpenLootWindow(First), 0);
    EXPECT_EQ(OpenLootWindow(Second), 1);
    EXPECT_FALSE(Corpse->loot.isLooted());

    PutAllItemsInBank(Second);
    EXPECT_EQ(OpenLootWindow(Second), 0);
    EXPECT_TRUE(Corpse->loot.isLooted());
}

// cppcheck-suppress syntaxError
TEST_F(BankedQuestItemTest, MasterLooterSeesTheItemWhileAnotherPlayerNeedsIt)
{
    GroupWithMasterLoot();
    FillLootForBoth();

    PutAllItemsInBank(First);
    EXPECT_EQ(OpenLootWindow(First, MASTER_PERMISSION), 1);
    EXPECT_FALSE(Corpse->loot.isLooted());

    PutAllItemsInBank(Second);
    EXPECT_EQ(OpenLootWindow(Second, RESTRICTED_PERMISSION), 0);
    EXPECT_EQ(OpenLootWindow(First, MASTER_PERMISSION), 0);
    EXPECT_TRUE(Corpse->loot.isLooted());
}

// cppcheck-suppress syntaxError
TEST_F(BankedQuestItemTest, MasterLooterCannotGiveFreeForAllItems)
{
    Corpse->loot.quest_items.front().freeforall = true;
    GroupWithMasterLoot();
    FillLootForBoth();

    PutAllItemsInBank(First);
    EXPECT_EQ(OpenLootWindow(First, MASTER_PERMISSION), 0);
    EXPECT_FALSE(Corpse->loot.isLooted());

    PutAllItemsInBank(Second);
    EXPECT_EQ(OpenLootWindow(Second, RESTRICTED_PERMISSION), 0);
    EXPECT_TRUE(Corpse->loot.isLooted());
}

// cppcheck-suppress syntaxError
TEST_F(BankedQuestItemTest, MasterLooterWithoutTheQuest)
{
    First->SetQuestSlot(0, 0);
    GroupWithMasterLoot();
    FillLootForBoth();
    EXPECT_EQ(OpenLootWindow(First, MASTER_PERMISSION), 1);

    PutAllItemsInBank(Second);
    EXPECT_EQ(OpenLootWindow(Second, RESTRICTED_PERMISSION), 0);
    EXPECT_EQ(OpenLootWindow(First, MASTER_PERMISSION), 0);
    EXPECT_TRUE(Corpse->loot.isLooted());
}
