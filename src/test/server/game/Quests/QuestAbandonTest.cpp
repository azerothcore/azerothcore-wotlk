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

#include "Define.h"
#include "Field.h"
#include "Item.h"
#include "ItemTemplate.h"
#include "ObjectMgr.h"
#include "Opcodes.h"
#include "Player.h"
#include "QuestDef.h"
#include "QuestPackets.h"
#include "TestPlayer.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include "gtest/gtest.h"
#include <array>
#include <cstddef>
#include <ctime>
#include <memory>
#include <utility>
#include <vector>

namespace
{
constexpr std::size_t QUEST_TEMPLATE_FIELDS = 104;

enum : uint32
{
    QUEST_SHARED_REQ_A     = 99510,
    QUEST_SHARED_REQ_B     = 99511,
    QUEST_SHARED_SRC_A     = 99512,
    QUEST_SHARED_SRC_B     = 99513,
    QUEST_STACK_SRC        = 99514,
    QUEST_ITEM_DROP_A      = 99515,
    QUEST_SHARED_DROP_B    = 99516,
    QUEST_PVP_A            = 99517,
    QUEST_PVP_B            = 99518,
    QUEST_SURPLUS_REQ      = 99519,
    QUEST_EQUIP_REQ        = 99520,
    QUEST_SURPLUS_DROP     = 99521,
    QUEST_ZERO_DROP        = 99522,
    QUEST_EQUIP_SRC        = 99523,

    ITEM_SHARED_REQ        = 900510,
    ITEM_ONLY_FIRST        = 900511,
    ITEM_SHARED_SRC        = 900512,
    ITEM_STACK_SRC         = 900513,
    ITEM_SHARED_DROP       = 900514,
    ITEM_EQUIP_QUEST       = 900515
};

constexpr std::array<uint32, 6> TEST_ITEM_IDS = {
    ITEM_SHARED_REQ,
    ITEM_ONLY_FIRST,
    ITEM_SHARED_SRC,
    ITEM_STACK_SRC,
    ITEM_SHARED_DROP,
    ITEM_EQUIP_QUEST
};

class TestAbandonQuest : public Quest
{
public:
    explicit TestAbandonQuest(uint32 id, uint32 flags = 0) : Quest(EmptyFields().data())
    {
        Id = id;
        Method = 2;
        Flags = flags;
    }

    TestAbandonQuest& WithRequiredItem(uint8 index, uint32 itemId, uint32 count)
    {
        RequiredItemId[index] = itemId;
        RequiredItemCount[index] = count;
        SpecialFlags |= QUEST_SPECIAL_FLAGS_DELIVER;
        return *this;
    }

    TestAbandonQuest& WithSourceItem(uint32 itemId, uint32 count = 1)
    {
        StartItem = itemId;
        StartItemCount = count;
        return *this;
    }

    TestAbandonQuest& WithItemDrop(uint8 index, uint32 itemId, uint32 count)
    {
        ItemDrop[index] = itemId;
        ItemDropQuantity[index] = count;
        return *this;
    }

private:
    static std::vector<::Field>& EmptyFields()
    {
        static std::vector<::Field> fields(QUEST_TEMPLATE_FIELDS);
        return fields;
    }
};

class QuestAbandonTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        _oldTemplateSize = templates->size();
        if (templates->size() <= ITEM_EQUIP_QUEST)
            templates->resize(ITEM_EQUIP_QUEST + 1);

        for (std::size_t i = 0; i < TEST_ITEM_IDS.size(); ++i)
        {
            _itemTemplates[i] = ItemTemplate{};
            _itemTemplates[i].ItemId = TEST_ITEM_IDS[i];
            _itemTemplates[i].Class = ITEM_CLASS_QUEST;
            _itemTemplates[i].InventoryType = INVTYPE_NON_EQUIP;
            _itemTemplates[i].Bonding = BIND_QUEST_ITEM;
            _itemTemplates[i].Stackable = 20;
            _itemTemplates[i].AllowableClass = -1;
            _itemTemplates[i].AllowableRace = -1;
            (*templates)[TEST_ITEM_IDS[i]] = &_itemTemplates[i];
        }

        _itemTemplates[3].Bonding = BIND_WHEN_PICKED_UP;
        _itemTemplates[5].Class = ITEM_CLASS_ARMOR;
        _itemTemplates[5].SubClass = ITEM_SUBCLASS_ARMOR_MISC;
        _itemTemplates[5].InventoryType = INVTYPE_TRINKET;
        _itemTemplates[5].Stackable = 1;

        AddQuest(QUEST_SHARED_REQ_A)
            .WithRequiredItem(0, ITEM_SHARED_REQ, 12)
            .WithRequiredItem(1, ITEM_ONLY_FIRST, 1);
        AddQuest(QUEST_SHARED_REQ_B)
            .WithRequiredItem(0, ITEM_SHARED_REQ, 12);

        AddQuest(QUEST_SHARED_SRC_A)
            .WithSourceItem(ITEM_SHARED_SRC, 1)
            .WithRequiredItem(0, ITEM_ONLY_FIRST, 1);
        AddQuest(QUEST_SHARED_SRC_B)
            .WithSourceItem(ITEM_SHARED_SRC, 1);

        AddQuest(QUEST_STACK_SRC)
            .WithSourceItem(ITEM_STACK_SRC, 1);

        AddQuest(QUEST_ITEM_DROP_A)
            .WithItemDrop(0, ITEM_SHARED_DROP, 1);
        AddQuest(QUEST_SHARED_DROP_B)
            .WithRequiredItem(0, ITEM_SHARED_DROP, 1);

        AddQuest(QUEST_PVP_A, QUEST_FLAGS_FLAGS_PVP);
        AddQuest(QUEST_PVP_B, QUEST_FLAGS_FLAGS_PVP);

        AddQuest(QUEST_SURPLUS_REQ)
            .WithRequiredItem(0, ITEM_ONLY_FIRST, 2);
        AddQuest(QUEST_EQUIP_REQ)
            .WithRequiredItem(0, ITEM_EQUIP_QUEST, 1);
        AddQuest(QUEST_SURPLUS_DROP)
            .WithItemDrop(0, ITEM_SHARED_DROP, 2);
        AddQuest(QUEST_ZERO_DROP)
            .WithItemDrop(0, ITEM_SHARED_DROP, 0);
        AddQuest(QUEST_EQUIP_SRC)
            .WithSourceItem(ITEM_EQUIP_QUEST, 1);

        Tester = CreateTestPlayer(9511, "AbandonTester");
    }

    void TearDown() override
    {
        for (auto const& quest : _quests)
            sObjectMgr->RemoveQuestTemplateForTest(quest->GetQuestId());

        _quests.clear();
        IntegrationTestFixture::TearDown();

        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        for (uint32 itemId : TEST_ITEM_IDS)
            (*templates)[itemId] = nullptr;

        templates->resize(_oldTemplateSize);
    }

    TestAbandonQuest& AddQuest(uint32 id, uint32 flags = 0)
    {
        _quests.push_back(std::make_unique<TestAbandonQuest>(id, flags));
        sObjectMgr->AddQuestTemplateForTest(_quests.back().get());
        return *_quests.back();
    }

    void PutQuestInSlot(uint8 slot, uint32 questId, QuestStatus status = QUEST_STATUS_INCOMPLETE,
                        uint16 itemCount0 = 0)
    {
        QuestStatusData data;
        data.Status = status;
        data.ItemCount[0] = itemCount0;
        Tester->getQuestStatusMap()[questId] = data;
        Tester->SetQuestSlot(slot, questId);
    }

    void GiveItem(uint32 itemId, uint32 count)
    {
        ItemPosCountVec dest;
        ASSERT_EQ(Tester->CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, itemId, count), EQUIP_ERR_OK);
        ASSERT_NE(Tester->StoreNewItem(dest, itemId, false), nullptr);
    }

    void GiveItemInBank(uint32 itemId, uint32 count, uint8 bankSlot = BANK_SLOT_ITEM_START)
    {
        ItemPosCountVec dest;
        ASSERT_EQ(Tester->CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, itemId, count), EQUIP_ERR_OK);
        Item* item = Tester->StoreNewItem(dest, itemId, false);
        ASSERT_NE(item, nullptr);
        Tester->SwapItem(item->GetPos(), (INVENTORY_SLOT_BAG_0 << 8) | bankSlot);
        ASSERT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, bankSlot), item);
    }

    void EquipItemInTrinketSlot(uint32 itemId)
    {
        uint16 dest = 0;
        ASSERT_EQ(Tester->CanEquipNewItem(EQUIPMENT_SLOT_TRINKET1, dest, itemId, false), EQUIP_ERR_OK);
        ASSERT_NE(Tester->EquipNewItem(dest, itemId, false), nullptr);
    }

    void AbandonSlot(uint8 slot)
    {
        WorldPacket data(CMSG_QUESTLOG_REMOVE_QUEST, 1);
        data << slot;
        WorldPackets::Quest::QuestLogRemoveQuest packet(std::move(data));
        packet.Read();
        Tester->GetSession()->HandleQuestLogRemoveQuest(packet);
    }

    TestPlayer* Tester = nullptr;

private:
    std::array<ItemTemplate, TEST_ITEM_IDS.size()> _itemTemplates{};
    std::size_t _oldTemplateSize = 0;
    std::vector<std::unique_ptr<TestAbandonQuest>> _quests;
};
} // namespace

// cppcheck-suppress syntaxError
TEST_F(QuestAbandonTest, AbandonKeepsSharedRequiredItemAndRemovesUnsharedItem)
{
    PutQuestInSlot(0, QUEST_SHARED_REQ_A, QUEST_STATUS_COMPLETE, 12);
    PutQuestInSlot(1, QUEST_SHARED_REQ_B, QUEST_STATUS_COMPLETE, 12);
    GiveItem(ITEM_SHARED_REQ, 12);
    GiveItem(ITEM_ONLY_FIRST, 1);

    AbandonSlot(0);

    EXPECT_EQ(Tester->GetQuestSlotQuestId(0), 0u);
    EXPECT_EQ(Tester->GetItemCount(ITEM_SHARED_REQ), 12u);
    EXPECT_EQ(Tester->GetItemCount(ITEM_ONLY_FIRST), 0u);

    AbandonSlot(1);

    EXPECT_EQ(Tester->GetItemCount(ITEM_SHARED_REQ), 0u);
}

// cppcheck-suppress syntaxError
TEST_F(QuestAbandonTest, AbandonKeepsSharedSourceItemAndRemovesUnsharedItem)
{
    PutQuestInSlot(0, QUEST_SHARED_SRC_A, QUEST_STATUS_INCOMPLETE);
    PutQuestInSlot(1, QUEST_SHARED_SRC_B, QUEST_STATUS_INCOMPLETE);
    GiveItem(ITEM_SHARED_SRC, 1);
    GiveItem(ITEM_ONLY_FIRST, 1);

    AbandonSlot(0);

    EXPECT_EQ(Tester->GetQuestSlotQuestId(0), 0u);
    EXPECT_EQ(Tester->GetItemCount(ITEM_SHARED_SRC), 1u);
    EXPECT_EQ(Tester->GetItemCount(ITEM_ONLY_FIRST), 0u);

    AbandonSlot(1);

    EXPECT_EQ(Tester->GetItemCount(ITEM_SHARED_SRC), 0u);
}

// cppcheck-suppress syntaxError
TEST_F(QuestAbandonTest, AbandonKeepsSharedItemDropNeededByOtherQuest)
{
    PutQuestInSlot(0, QUEST_ITEM_DROP_A, QUEST_STATUS_INCOMPLETE);
    PutQuestInSlot(1, QUEST_SHARED_DROP_B, QUEST_STATUS_INCOMPLETE);
    GiveItem(ITEM_SHARED_DROP, 1);

    AbandonSlot(0);

    EXPECT_EQ(Tester->GetQuestSlotQuestId(0), 0u);
    EXPECT_EQ(Tester->GetItemCount(ITEM_SHARED_DROP), 1u);
}

// cppcheck-suppress syntaxError
TEST_F(QuestAbandonTest, AbandonRemovesStackableSourceItemOnce)
{
    PutQuestInSlot(0, QUEST_STACK_SRC, QUEST_STATUS_INCOMPLETE);
    GiveItem(ITEM_STACK_SRC, 3);

    AbandonSlot(0);

    EXPECT_EQ(Tester->GetQuestSlotQuestId(0), 0u);
    EXPECT_EQ(Tester->GetItemCount(ITEM_STACK_SRC), 2u);
}

// cppcheck-suppress syntaxError
TEST_F(QuestAbandonTest, AbandonPvPQuestStartsDecayAndRespectsOtherPvPSources)
{
    // Friendly area, single PvP quest: abandoning clears IsHostile and starts the 5-minute decay timer
    PutQuestInSlot(0, QUEST_PVP_A, QUEST_STATUS_INCOMPLETE);
    Tester->pvpInfo.IsInHostileArea = false;
    Tester->pvpInfo.IsHostile = true;
    Tester->UpdatePvPState();
    ASSERT_TRUE(Tester->IsPvP());
    ASSERT_EQ(Tester->pvpInfo.EndTimer, 0);

    AbandonSlot(0);

    EXPECT_EQ(Tester->GetQuestSlotQuestId(0), 0u);
    EXPECT_FALSE(Tester->pvpInfo.IsHostile);
    EXPECT_TRUE(Tester->IsPvP());
    ASSERT_NE(Tester->pvpInfo.EndTimer, 0);

    time_t const start = Tester->pvpInfo.EndTimer;
    Tester->UpdatePvPFlag(start + 5);
    EXPECT_TRUE(Tester->HasPlayerFlag(PLAYER_FLAGS_PVP_TIMER));

    Tester->UpdatePvPFlag(start + 305);
    EXPECT_FALSE(Tester->IsPvP());

    // Second PvP quest still active: stays hostile with no decay timer
    PutQuestInSlot(0, QUEST_PVP_A, QUEST_STATUS_INCOMPLETE);
    PutQuestInSlot(1, QUEST_PVP_B, QUEST_STATUS_INCOMPLETE);
    Tester->pvpInfo.IsInHostileArea = false;
    Tester->pvpInfo.IsHostile = true;
    Tester->UpdatePvPState();

    AbandonSlot(0);

    EXPECT_TRUE(Tester->pvpInfo.IsHostile);
    EXPECT_TRUE(Tester->IsPvP());
    EXPECT_EQ(Tester->pvpInfo.EndTimer, 0);
    AbandonSlot(1);

    // Hostile area (e.g. contested zone on PvP realm or opposing capital): stays hostile with no timer
    PutQuestInSlot(0, QUEST_PVP_A, QUEST_STATUS_INCOMPLETE);
    Tester->pvpInfo.IsInHostileArea = true;
    Tester->pvpInfo.IsHostile = true;
    Tester->UpdatePvPState();

    AbandonSlot(0);

    EXPECT_TRUE(Tester->pvpInfo.IsHostile);
    EXPECT_TRUE(Tester->IsPvP());
    EXPECT_EQ(Tester->pvpInfo.EndTimer, 0);

    // Manual /pvp toggle on in a friendly area: IsHostile clears, but PvP stays on without decay timer
    Tester->pvpInfo.IsInHostileArea = false;
    Tester->SetPlayerFlag(PLAYER_FLAGS_IN_PVP);
    PutQuestInSlot(0, QUEST_PVP_A, QUEST_STATUS_INCOMPLETE);
    Tester->pvpInfo.IsHostile = true;
    Tester->UpdatePvPState();

    AbandonSlot(0);

    EXPECT_FALSE(Tester->pvpInfo.IsHostile);
    EXPECT_TRUE(Tester->IsPvP());
    EXPECT_EQ(Tester->pvpInfo.EndTimer, 0);
}

// cppcheck-suppress syntaxError
TEST_F(QuestAbandonTest, AbandonRemovesSurplusRequiredItemsFromBagsAndBank)
{
    PutQuestInSlot(0, QUEST_SURPLUS_REQ, QUEST_STATUS_COMPLETE, 2);
    GiveItemInBank(ITEM_ONLY_FIRST, 3);
    GiveItem(ITEM_ONLY_FIRST, 5);
    ASSERT_EQ(Tester->GetItemCount(ITEM_ONLY_FIRST, true), 8u);

    AbandonSlot(0);

    EXPECT_EQ(Tester->GetQuestSlotQuestId(0), 0u);
    EXPECT_EQ(Tester->GetItemCount(ITEM_ONLY_FIRST, true), 0u);
    EXPECT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, BANK_SLOT_ITEM_START), nullptr);
}

// cppcheck-suppress syntaxError
TEST_F(QuestAbandonTest, AbandonRemovesEquippedAndBankedRequiredQuestItem)
{
    PutQuestInSlot(0, QUEST_EQUIP_REQ, QUEST_STATUS_COMPLETE, 1);
    EquipItemInTrinketSlot(ITEM_EQUIP_QUEST);
    GiveItemInBank(ITEM_EQUIP_QUEST, 1);
    GiveItem(ITEM_EQUIP_QUEST, 1);
    ASSERT_EQ(Tester->GetItemCount(ITEM_EQUIP_QUEST, true), 3u);

    AbandonSlot(0);

    EXPECT_EQ(Tester->GetQuestSlotQuestId(0), 0u);
    EXPECT_EQ(Tester->GetItemCount(ITEM_EQUIP_QUEST, true), 0u);
    EXPECT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_TRINKET1), nullptr);
    EXPECT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, BANK_SLOT_ITEM_START), nullptr);
}

// cppcheck-suppress syntaxError
TEST_F(QuestAbandonTest, AbandonRemovesSurplusItemDropsAndZeroQuantityDrops)
{
    PutQuestInSlot(0, QUEST_SURPLUS_DROP, QUEST_STATUS_INCOMPLETE);
    GiveItemInBank(ITEM_SHARED_DROP, 2);
    GiveItem(ITEM_SHARED_DROP, 4);
    ASSERT_EQ(Tester->GetItemCount(ITEM_SHARED_DROP, true), 6u);

    AbandonSlot(0);

    EXPECT_EQ(Tester->GetQuestSlotQuestId(0), 0u);
    EXPECT_EQ(Tester->GetItemCount(ITEM_SHARED_DROP, true), 0u);

    PutQuestInSlot(0, QUEST_ZERO_DROP, QUEST_STATUS_INCOMPLETE);
    GiveItem(ITEM_SHARED_DROP, 3);
    ASSERT_EQ(Tester->GetItemCount(ITEM_SHARED_DROP, true), 3u);

    AbandonSlot(0);

    EXPECT_EQ(Tester->GetQuestSlotQuestId(0), 0u);
    EXPECT_EQ(Tester->GetItemCount(ITEM_SHARED_DROP, true), 0u);
}

// cppcheck-suppress syntaxError
TEST_F(QuestAbandonTest, AbandonRemovesAllCopiesOfQuestBoundSourceItem)
{
    PutQuestInSlot(0, QUEST_SHARED_SRC_B, QUEST_STATUS_INCOMPLETE);
    GiveItemInBank(ITEM_SHARED_SRC, 2);
    GiveItem(ITEM_SHARED_SRC, 3);
    ASSERT_EQ(Tester->GetItemCount(ITEM_SHARED_SRC, true), 5u);

    AbandonSlot(0);

    EXPECT_EQ(Tester->GetQuestSlotQuestId(0), 0u);
    EXPECT_EQ(Tester->GetItemCount(ITEM_SHARED_SRC, true), 0u);

    PutQuestInSlot(0, QUEST_EQUIP_SRC, QUEST_STATUS_INCOMPLETE);
    EquipItemInTrinketSlot(ITEM_EQUIP_QUEST);
    GiveItemInBank(ITEM_EQUIP_QUEST, 1);
    GiveItem(ITEM_EQUIP_QUEST, 1);
    ASSERT_EQ(Tester->GetItemCount(ITEM_EQUIP_QUEST, true), 3u);

    AbandonSlot(0);

    EXPECT_EQ(Tester->GetQuestSlotQuestId(0), 0u);
    EXPECT_EQ(Tester->GetItemCount(ITEM_EQUIP_QUEST, true), 0u);
    EXPECT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_TRINKET1), nullptr);
    EXPECT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, BANK_SLOT_ITEM_START), nullptr);
}

// cppcheck-suppress syntaxError
TEST_F(QuestAbandonTest, AbandonKeepsItemListedInOtherQuestItemDrop)
{
    PutQuestInSlot(0, QUEST_SHARED_DROP_B, QUEST_STATUS_COMPLETE, 1);
    PutQuestInSlot(1, QUEST_ITEM_DROP_A, QUEST_STATUS_INCOMPLETE);
    GiveItem(ITEM_SHARED_DROP, 3);

    AbandonSlot(0);

    EXPECT_EQ(Tester->GetQuestSlotQuestId(0), 0u);
    EXPECT_EQ(Tester->GetItemCount(ITEM_SHARED_DROP), 3u);

    AbandonSlot(1);

    EXPECT_EQ(Tester->GetItemCount(ITEM_SHARED_DROP), 0u);
}
