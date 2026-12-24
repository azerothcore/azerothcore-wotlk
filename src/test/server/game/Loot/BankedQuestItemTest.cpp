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
#include "IntegrationTestFixture.h"
#include "Item.h"
#include "ItemTemplate.h"
#include "LootMgr.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "QuestDef.h"
#include "TestCreature.h"
#include "TestPlayer.h"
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

class BankedQuestItemTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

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
        sObjectMgr->RemoveQuestTemplateForTest(TEST_QUEST_ID);
        _quest.reset();

        IntegrationTestFixture::TearDown();

        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        (*templates)[TEST_QUEST_ITEM_ID] = nullptr;
        templates->resize(_oldTemplateSize);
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
};
} // namespace

// cppcheck-suppress syntaxError
TEST_F(BankedQuestItemTest, ItemIsNotLeftOnTheCorpse)
{
    PutAllItemsInBank(First);
    Corpse->loot.FillNotNormalLootFor(First, Corpse);

    EXPECT_EQ(OpenLootWindow(First), 0);
    EXPECT_TRUE(Corpse->loot.isLooted());
}

// cppcheck-suppress syntaxError
TEST_F(BankedQuestItemTest, OthersStillGetTheItem)
{
    PutAllItemsInBank(First);
    Corpse->loot.FillNotNormalLootFor(First, Corpse);
    Corpse->loot.FillNotNormalLootFor(Second, Corpse);

    EXPECT_EQ(OpenLootWindow(First), 0);
    EXPECT_EQ(OpenLootWindow(Second), 1);
    EXPECT_FALSE(Corpse->loot.isLooted());
}

// cppcheck-suppress syntaxError
TEST_F(BankedQuestItemTest, ItemsBankedAfterTheKill)
{
    Corpse->loot.FillNotNormalLootFor(First, Corpse);
    Corpse->loot.FillNotNormalLootFor(Second, Corpse);

    PutAllItemsInBank(First);
    EXPECT_EQ(OpenLootWindow(First), 0);
    EXPECT_EQ(OpenLootWindow(Second), 1);
    EXPECT_FALSE(Corpse->loot.isLooted());

    PutAllItemsInBank(Second);
    EXPECT_EQ(OpenLootWindow(Second), 0);
    EXPECT_TRUE(Corpse->loot.isLooted());
}

// cppcheck-suppress syntaxError
TEST_F(BankedQuestItemTest, MasterLooterStillSeesTheItem)
{
    Corpse->loot.FillNotNormalLootFor(First, Corpse);
    PutAllItemsInBank(First);

    EXPECT_EQ(OpenLootWindow(First, MASTER_PERMISSION), 1);
}
