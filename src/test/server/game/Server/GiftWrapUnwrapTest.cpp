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
#include "CharacterDatabase.h"
#include "DBCStores.h"
#include "DBCStructure.h"
#include "DatabaseEnv.h"
#include "Define.h"
#include "Field.h"
#include "Item.h"
#include "ItemPackets.h"
#include "ItemTemplate.h"
#include "ObjectAccessor.h"
#include "ObjectGuid.h"
#include "ObjectMgr.h"
#include "Opcodes.h"
#include "Player.h"
#include "QueryResult.h"
#include "QuestDef.h"
#include "SQLOperation.h"
#include "SharedDefines.h"
#include "TestPlayer.h"
#include "UpdateFields.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include <cstddef>
#include <gtest/gtest.h>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace
{
enum GiftTestItems : uint32
{
    ITEM_TEST_WRAPPER = 906201,
    ITEM_TEST_SUFFIX_GEAR,
    ITEM_TEST_QUEST_DELIVERY,
    ITEM_TEST_END
};

constexpr uint32 TEST_SUFFIX_ITEM_LEVEL = 901;
constexpr uint32 TEST_RANDOM_SUFFIX_ID = 901;
constexpr uint32 TEST_SUFFIX_FACTOR = 42;
constexpr uint32 TEST_DELIVERY_QUEST_ID = 99621;

constexpr std::size_t QUEST_TEMPLATE_FIELDS = 104;
constexpr std::size_t REQUIRED_ITEM_FIELD = 87;
constexpr std::size_t REQUIRED_COUNT_FIELD = 93;

class TestField : public ::Field
{
public:
    TestField(void const* data, uint32 length, QueryResultFieldMetadata const* metadata)
    {
        SetMetadata(metadata);
        SetByteValue(static_cast<char const*>(data), length);
    }
};

class GiftRowResultSet : public PreparedResultSet
{
public:
    GiftRowResultSet(uint32 entry, uint32 flags)
        : PreparedResultSet(nullptr, nullptr, 0, 0), _entry(entry), _flags(flags)
    {
        m_fieldCount = 2;
        m_rowCount = 1;
        m_fieldMetadata.resize(m_fieldCount);
        m_fieldMetadata[0].Type = DatabaseFieldTypes::Int32;
        m_fieldMetadata[1].Type = DatabaseFieldTypes::Int32;

        m_rows.resize(m_fieldCount);
        m_rows[0] = TestField(&_entry, sizeof(_entry), &m_fieldMetadata[0]);
        m_rows[1] = TestField(&_flags, sizeof(_flags), &m_fieldMetadata[1]);
    }

private:
    uint32 _entry;
    uint32 _flags;
};

class TestDeliveryQuest : public Quest
{
public:
    TestDeliveryQuest(uint32 id, uint32 requiredItemId, uint16 requiredItemCount)
        : Quest(Fields(requiredItemId, requiredItemCount))
    {
        Id = id;
        Method = 2;
        SpecialFlags |= QUEST_SPECIAL_FLAGS_DELIVER;
    }

private:
    static ::Field* Fields(uint32 const& requiredItemId, uint16 const& requiredItemCount)
    {
        static std::vector<::Field> fields(QUEST_TEMPLATE_FIELDS);
        static QueryResultFieldMetadata itemMetadata;
        static QueryResultFieldMetadata countMetadata;
        itemMetadata.Type = DatabaseFieldTypes::Int32;
        countMetadata.Type = DatabaseFieldTypes::Int16;
        fields[REQUIRED_ITEM_FIELD] = TestField(&requiredItemId, sizeof(requiredItemId), &itemMetadata);
        fields[REQUIRED_COUNT_FIELD] = TestField(&requiredItemCount, sizeof(requiredItemCount), &countMetadata);
        return fields.data();
    }
};

ItemTemplate MakeItemTemplate(uint32 entry, uint32 itemClass, uint32 subClass, uint32 invType)
{
    ItemTemplate t{};
    t.ItemId = entry;
    t.Class = itemClass;
    t.SubClass = subClass;
    t.InventoryType = invType;
    t.Quality = ITEM_QUALITY_NORMAL;
    t.Stackable = 1;
    t.AllowableClass = -1;
    t.AllowableRace = -1;
    return t;
}

void DrainQueuedOperations()
{
    while (SQLOperation* op = CharacterDatabase.PopQueuedOperationForTest())
        delete op;
}

void WrapItem(Player* player, Item const* wrapper, Item const* target)
{
    WorldPacket data(CMSG_WRAP_ITEM, 4);
    data << wrapper->GetBagSlot() << wrapper->GetSlot() << target->GetBagSlot() << target->GetSlot();
    WorldPackets::Item::WrapItem packet(std::move(data));
    packet.Read();
    player->GetSession()->HandleWrapItemOpcode(packet);
}

void UnwrapItem(Player* player, Item const* gift, uint32 originalEntry, uint32 originalFlags = 0)
{
    PreparedQueryResult result = std::make_shared<GiftRowResultSet>(originalEntry, originalFlags);
    player->GetSession()->HandleOpenWrappedItemCallback(
        gift->GetBagSlot(), gift->GetSlot(), gift->GetGUID().GetCounter(), std::move(result));
}

class GiftWrapUnwrapTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        CharacterDatabase.InitPreparedStatementSizesForTest(MAX_CHARACTERDATABASE_STATEMENTS, 32);
        DrainQueuedOperations();

        auto* store = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        _oldTemplateSize = store->size();
        if (store->size() < ITEM_TEST_END)
            store->resize(ITEM_TEST_END);

        _wrapper = MakeItemTemplate(ITEM_TEST_WRAPPER, ITEM_CLASS_MISC, 0, INVTYPE_NON_EQUIP);
        _wrapper.Flags = ITEM_FLAG_IS_WRAPPER;
        _wrapper.Stackable = 20;

        _suffixGear = MakeItemTemplate(
            ITEM_TEST_SUFFIX_GEAR, ITEM_CLASS_ARMOR, ITEM_SUBCLASS_ARMOR_PLATE, INVTYPE_WAIST);
        _suffixGear.Quality = ITEM_QUALITY_RARE;
        _suffixGear.ItemLevel = TEST_SUFFIX_ITEM_LEVEL;
        _suffixGear.RandomSuffix = 1;
        _suffixGear.MaxDurability = 40;

        _questDelivery = MakeItemTemplate(
            ITEM_TEST_QUEST_DELIVERY, ITEM_CLASS_ARMOR, ITEM_SUBCLASS_ARMOR_PLATE, INVTYPE_WRISTS);

        (*store)[ITEM_TEST_WRAPPER] = &_wrapper;
        (*store)[ITEM_TEST_SUFFIX_GEAR] = &_suffixGear;
        (*store)[ITEM_TEST_QUEST_DELIVERY] = &_questDelivery;

        if (RandomPropertiesPointsEntry const* prev = sRandomPropertiesPointsStore.LookupEntry(TEST_SUFFIX_ITEM_LEVEL))
        {
            _savedPoints = *prev;
            _hadPoints = true;
        }

        auto* points = new RandomPropertiesPointsEntry{};
        points->itemLevel = TEST_SUFFIX_ITEM_LEVEL;
        points->RarePropertiesPoints[1] = TEST_SUFFIX_FACTOR;
        sRandomPropertiesPointsStore.SetEntry(TEST_SUFFIX_ITEM_LEVEL, points);

        if (ItemRandomSuffixEntry const* prev = sItemRandomSuffixStore.LookupEntry(TEST_RANDOM_SUFFIX_ID))
        {
            _savedSuffix = *prev;
            _hadSuffix = true;
        }

        auto* suffix = new ItemRandomSuffixEntry{};
        suffix->ID = TEST_RANDOM_SUFFIX_ID;
        suffix->AllocationPct[0] = 5000;
        sItemRandomSuffixStore.SetEntry(TEST_RANDOM_SUFFIX_ID, suffix);

        DeliveryQuest = std::make_unique<TestDeliveryQuest>(TEST_DELIVERY_QUEST_ID, ITEM_TEST_QUEST_DELIVERY, 1);
        sObjectMgr->AddQuestTemplateForTest(DeliveryQuest.get());

        Tester = CreateTestPlayer(9621, "GiftTester");
        Tester->SetLevel(80);
        ObjectAccessor::AddObject<Player>(Tester);
    }

    void TearDown() override
    {
        if (Tester)
            ObjectAccessor::RemoveObject<Player>(Tester);

        sObjectMgr->RemoveQuestTemplateForTest(TEST_DELIVERY_QUEST_ID);
        DeliveryQuest.reset();

        DrainQueuedOperations();
        IntegrationTestFixture::TearDown();

        sItemRandomSuffixStore.SetEntry(
            TEST_RANDOM_SUFFIX_ID, _hadSuffix ? new ItemRandomSuffixEntry(_savedSuffix) : nullptr);
        sRandomPropertiesPointsStore.SetEntry(
            TEST_SUFFIX_ITEM_LEVEL, _hadPoints ? new RandomPropertiesPointsEntry(_savedPoints) : nullptr);

        auto* store = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        for (uint32 entry = ITEM_TEST_WRAPPER; entry < ITEM_TEST_END; ++entry)
            (*store)[entry] = nullptr;

        store->resize(_oldTemplateSize);
    }

    Item* AddBagItem(uint32 entry, uint32 count = 1, int32 randomPropertyId = 0)
    {
        ItemPosCountVec dest;
        EXPECT_EQ(Tester->CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, entry, count), EQUIP_ERR_OK);
        return Tester->StoreNewItem(dest, entry, false, randomPropertyId);
    }

    TestPlayer* Tester = nullptr;
    std::unique_ptr<TestDeliveryQuest> DeliveryQuest;

private:
    ItemTemplate _wrapper{};
    ItemTemplate _suffixGear{};
    ItemTemplate _questDelivery{};
    RandomPropertiesPointsEntry _savedPoints{};
    ItemRandomSuffixEntry _savedSuffix{};
    bool _hadPoints = false;
    bool _hadSuffix = false;
    std::size_t _oldTemplateSize = 0;
};
}

TEST_F(GiftWrapUnwrapTest, UnwrappingReloadedRandomSuffixGiftRestoresSuffixFactor)
{
    Item* wrapper = AddBagItem(ITEM_TEST_WRAPPER);
    Item* gear = AddBagItem(ITEM_TEST_SUFFIX_GEAR, 1, -int32(TEST_RANDOM_SUFFIX_ID));
    ASSERT_NE(wrapper, nullptr);
    ASSERT_NE(gear, nullptr);
    ASSERT_EQ(gear->GetItemRandomPropertyId(), -int32(TEST_RANDOM_SUFFIX_ID));
    ASSERT_EQ(gear->GetItemSuffixFactor(), TEST_SUFFIX_FACTOR);

    WrapItem(Tester, wrapper, gear);
    ASSERT_TRUE(gear->IsWrapped());
    ASSERT_EQ(gear->GetEntry(), ITEM_TEST_WRAPPER);

    // Reloading a wrapped gift computes the suffix factor against the wrapper template (0)
    gear->UpdateItemSuffixFactor();
    ASSERT_EQ(gear->GetItemSuffixFactor(), 0u);

    UnwrapItem(Tester, gear, ITEM_TEST_SUFFIX_GEAR);
    EXPECT_FALSE(gear->IsWrapped());
    EXPECT_EQ(gear->GetEntry(), ITEM_TEST_SUFFIX_GEAR);
    EXPECT_EQ(gear->GetUInt32Value(ITEM_FIELD_MAXDURABILITY), 40u);
    EXPECT_EQ(gear->GetItemSuffixFactor(), TEST_SUFFIX_FACTOR);
}

TEST_F(GiftWrapUnwrapTest, UnwrappingDeliveryQuestGiftCompletesQuest)
{
    Item* wrapper = AddBagItem(ITEM_TEST_WRAPPER);
    Item* questItem = AddBagItem(ITEM_TEST_QUEST_DELIVERY);
    ASSERT_NE(wrapper, nullptr);
    ASSERT_NE(questItem, nullptr);

    WrapItem(Tester, wrapper, questItem);
    ASSERT_TRUE(questItem->IsWrapped());

    Tester->AddQuestAndCheckCompletion(DeliveryQuest.get(), nullptr);
    uint16 const logSlot = Tester->FindQuestSlot(TEST_DELIVERY_QUEST_ID);
    ASSERT_LT(logSlot, MAX_QUEST_LOG_SIZE);
    ASSERT_EQ(Tester->GetQuestStatus(TEST_DELIVERY_QUEST_ID), QUEST_STATUS_INCOMPLETE);
    ASSERT_EQ(Tester->getQuestStatusMap()[TEST_DELIVERY_QUEST_ID].ItemCount[0], 0u);

    UnwrapItem(Tester, questItem, ITEM_TEST_QUEST_DELIVERY);
    EXPECT_EQ(Tester->GetQuestStatus(TEST_DELIVERY_QUEST_ID), QUEST_STATUS_COMPLETE);
    EXPECT_EQ(Tester->getQuestStatusMap()[TEST_DELIVERY_QUEST_ID].ItemCount[0], 1u);
    EXPECT_EQ(Tester->GetQuestSlotState(logSlot) & QUEST_STATE_COMPLETE, uint32(QUEST_STATE_COMPLETE));
}

TEST_F(GiftWrapUnwrapTest, WrappingDeliveryQuestItemMarksQuestIncomplete)
{
    Item* wrappers = AddBagItem(ITEM_TEST_WRAPPER, 2);
    Item* first = AddBagItem(ITEM_TEST_QUEST_DELIVERY);
    Item* second = AddBagItem(ITEM_TEST_QUEST_DELIVERY);
    ASSERT_NE(wrappers, nullptr);
    ASSERT_NE(first, nullptr);
    ASSERT_NE(second, nullptr);

    Tester->AddQuestAndCheckCompletion(DeliveryQuest.get(), nullptr);
    uint16 const logSlot = Tester->FindQuestSlot(TEST_DELIVERY_QUEST_ID);
    ASSERT_LT(logSlot, MAX_QUEST_LOG_SIZE);
    ASSERT_EQ(Tester->GetQuestStatus(TEST_DELIVERY_QUEST_ID), QUEST_STATUS_COMPLETE);
    ASSERT_EQ(Tester->getQuestStatusMap()[TEST_DELIVERY_QUEST_ID].ItemCount[0], 1u);

    // One unwrapped copy remains, so the quest stays complete
    WrapItem(Tester, wrappers, first);
    ASSERT_EQ(wrappers->GetCount(), 1u);
    EXPECT_EQ(Tester->GetQuestStatus(TEST_DELIVERY_QUEST_ID), QUEST_STATUS_COMPLETE);
    EXPECT_EQ(Tester->getQuestStatusMap()[TEST_DELIVERY_QUEST_ID].ItemCount[0], 1u);

    // Wrapping the last copy removes the quest objective
    WrapItem(Tester, wrappers, second);
    EXPECT_EQ(Tester->GetQuestStatus(TEST_DELIVERY_QUEST_ID), QUEST_STATUS_INCOMPLETE);
    EXPECT_EQ(Tester->getQuestStatusMap()[TEST_DELIVERY_QUEST_ID].ItemCount[0], 0u);
    EXPECT_EQ(Tester->GetQuestSlotState(logSlot) & QUEST_STATE_COMPLETE, 0u);
}
