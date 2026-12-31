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

// Game headers first: IntegrationTestFixture.h has using namespace testing, whose Field clashes with them
#include "ConditionMgr.h"
#include "Field.h"
#include "Item.h"
#include "ItemTemplate.h"
#include "MovementGenerator.h"
#include "ObjectMgr.h"
#include "Opcodes.h"
#include "QuestDef.h"
#include "ScriptDefines/ServerScript.h"
#include "UpdateData.h"
#include "UpdateFields.h"
#include "WorldConfig.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include "gtest/gtest.h"
#include <array>
#include <memory>
#include <utility>
#include <vector>

namespace
{
// quest_template columns the Quest constructor reads
constexpr std::size_t QUEST_TEMPLATE_FIELDS = 104;
constexpr uint32 ITEM_QUEST_ID = 99130;
constexpr uint32 REQUIRED_ITEM = 905001;
constexpr uint32 SOURCE_ITEM = 905002;
constexpr uint32 CONDITION_ITEM_ID = 905003;
constexpr uint32 UNRELATED_ITEM = 905004;
constexpr uint32 SOURCE_ITEM_CAP = 2;
constexpr uint32 VENDOR_ENTRY = 905011;
constexpr std::array<uint32, 4> ITEM_IDS = { REQUIRED_ITEM, SOURCE_ITEM, CONDITION_ITEM_ID, UNRELATED_ITEM };

class ItemQuest : public Quest
{
public:
    ItemQuest() : Quest(EmptyFields().data())
    {
        Id = ITEM_QUEST_ID;
    }

    void RequireItem()
    {
        RequiredItemId[0] = REQUIRED_ITEM;
        RequiredItemCount[0] = 5;
        SetSpecialFlag(QUEST_SPECIAL_FLAGS_DELIVER);
    }

    void DropItem()
    {
        ItemDrop[0] = SOURCE_ITEM;
        ItemDropQuantity[0] = SOURCE_ITEM_CAP;
    }

private:
    static std::vector<::Field>& EmptyFields()
    {
        static std::vector<::Field> fields(QUEST_TEMPLATE_FIELDS);
        return fields;
    }
};

// What the player answers at the moment an object update is sent
struct SentUpdate
{
    bool VendorVisible;
    bool SourceItemWanted;
};

class ObjectUpdateCapture : public ServerScript
{
public:
    ObjectUpdateCapture() : ServerScript("ObjectUpdateCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (session == Session && packet.GetOpcode() == SMSG_UPDATE_OBJECT)
            Updates.push_back({ Session->GetPlayer()->CanSeeVendor(Vendor), Session->GetPlayer()->HasQuestForItem(SOURCE_ITEM) });
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new ObjectUpdateCapture();
    }

    inline static ObjectUpdateCapture* Instance = nullptr;
    inline static WorldSession* Session = nullptr;
    inline static Creature* Vendor = nullptr;
    inline static std::vector<SentUpdate> Updates;
};

uint32 ReadNpcFlagsFromValuesUpdate(Unit* source, Player* viewer)
{
    UpdateData data;
    source->BuildValuesUpdateBlockForPlayer(&data, viewer);

    WorldPacket packet;
    EXPECT_TRUE(data.BuildPacket(packet));

    uint32 blockCount = 0;
    uint8 updateType = 0;
    ObjectGuid guid;
    uint8 maskBlocks = 0;

    packet >> blockCount >> updateType;
    EXPECT_EQ(blockCount, 1u);
    EXPECT_EQ(updateType, static_cast<uint8>(UPDATETYPE_VALUES));

    packet >> guid.ReadAsPacked() >> maskBlocks;
    EXPECT_EQ(guid, source->GetGUID());

    std::vector<uint32> mask(maskBlocks, 0);
    for (uint8 i = 0; i < maskBlocks; ++i)
        packet >> mask[i];

    bool found = false;
    uint32 npcFlags = 0;
    for (uint16 index = 0; index < static_cast<uint16>(maskBlocks) * 32; ++index)
    {
        if (mask[index >> 5] & (1u << (index & 31)))
        {
            uint32 value = 0;
            packet >> value;
            if (index == UNIT_NPC_FLAGS)
            {
                found = true;
                npcFlags = value;
            }
        }
    }

    EXPECT_TRUE(found);
    EXPECT_EQ(packet.rpos(), packet.wpos());
    return npcFlags;
}
}

class ItemWorldObjectUpdateTest : public IntegrationTestFixture
{
protected:
    static void SetUpTestSuite()
    {
        if (!sMovementGeneratorRegistry->HasItem(IDLE_MOTION_TYPE))
            (new IdleMovementFactory())->RegisterSelf();
    }

    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        ObjectUpdateCapture::EnsureRegistered();
        sConditionMgr->Clean();

        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        OldTemplateSize = templates->size();
        if (templates->size() <= UNRELATED_ITEM)
            templates->resize(UNRELATED_ITEM + 1);

        for (std::size_t i = 0; i < ITEM_IDS.size(); ++i)
        {
            ItemTemplates[i] = ItemTemplate{};
            ItemTemplates[i].ItemId = ITEM_IDS[i];
            ItemTemplates[i].Class = ITEM_CLASS_MISC;
            ItemTemplates[i].Stackable = 20;
            ItemTemplates[i].AllowableClass = -1;
            ItemTemplates[i].AllowableRace = -1;
            (*templates)[ITEM_IDS[i]] = &ItemTemplates[i];
        }

        // The Quest constructor reads world config: build it once the world mock is in place
        TestedQuest = std::make_unique<ItemQuest>();
        sObjectMgr->AddQuestTemplateForTest(TestedQuest.get());

        Tester = CreateTestPlayer(9901, "ItemUpdater");
        // Player::Update runs the movement stack, which a test player does not start with
        Tester->GetMotionMaster()->Initialize();

        // A visible vendor is resent by every world object update
        Vendor = CreateTestCreature(9911, VENDOR_ENTRY, TEST_FACTION_HOSTILE_TO_MONSTERS);
        Vendor->SetEntry(VENDOR_ENTRY);
        Vendor->ReplaceAllNpcFlags(UNIT_NPC_FLAG_VENDOR);
        Tester->GetObjectVisibilityContainer().LinkWorldObjectVisibility(Vendor);

        ObjectUpdateCapture::Vendor = Vendor;
        ObjectUpdateCapture::Session = Tester->GetSession();
    }

    void TearDown() override
    {
        ObjectUpdateCapture::Session = nullptr;
        Tester->GetObjectVisibilityContainer().UnlinkWorldObjectVisibility(Vendor);
        sObjectMgr->RemoveQuestTemplateForTest(ITEM_QUEST_ID);
        TestedQuest.reset();
        sConditionMgr->Clean();

        IntegrationTestFixture::TearDown();

        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        for (uint32 itemId : ITEM_IDS)
            (*templates)[itemId] = nullptr;
        templates->resize(OldTemplateSize);
    }

    void PutQuestInLog(QuestStatus status = QUEST_STATUS_INCOMPLETE)
    {
        QuestStatusData data;
        data.Status = status;
        Tester->getQuestStatusMap()[ITEM_QUEST_ID] = data;
        Tester->SetQuestSlot(0, ITEM_QUEST_ID);
    }

    static void LoadItemCondition(ConditionTypes type, uint32 itemId)
    {
        Condition cond;
        cond.ConditionType = type;
        cond.ConditionValue1 = itemId;
        sConditionMgr->AddItemConditionId(cond);
    }

    // What LoadConditions does first on a reload
    static void UnloadConditions()
    {
        sConditionMgr->Clean();
    }

    // The vendor shows its flag only to a player who holds the condition item
    void RequireItemForVendor()
    {
        Condition* cond = new Condition();
        cond->ConditionType = CONDITION_ITEM;
        cond->ConditionValue1 = CONDITION_ITEM_ID;
        cond->ConditionValue2 = 1;
        sConditionMgr->AddItemConditionId(*cond);
        sConditionMgr->NpcVendorConditionContainerStore[VENDOR_ENTRY][0].push_back(cond);
    }

    void Store(uint32 itemId, uint32 count = 1)
    {
        ItemPosCountVec dest;
        ASSERT_EQ(Tester->CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, itemId, count), EQUIP_ERR_OK);
        ASSERT_NE(Tester->StoreNewItem(dest, itemId, false), nullptr);
    }

    // One player update, returning everything sent since the last one
    std::vector<SentUpdate> NextUpdate()
    {
        Tester->Update(1);
        return std::exchange(ObjectUpdateCapture::Updates, {});
    }

    bool AddingUpdates(uint32 itemId)
    {
        ObjectUpdateCapture::Updates.clear();
        Tester->ItemAddedQuestCheck(itemId, 1);
        return !NextUpdate().empty();
    }

    bool RemovingUpdates(uint32 itemId)
    {
        ObjectUpdateCapture::Updates.clear();
        Tester->ItemRemovedQuestCheck(itemId, 1);
        return !NextUpdate().empty();
    }

    std::unique_ptr<ItemQuest> TestedQuest;
    TestPlayer* Tester = nullptr;
    TestCreature* Vendor = nullptr;
    std::array<ItemTemplate, ITEM_IDS.size()> ItemTemplates{};
    std::size_t OldTemplateSize = 0;
};

TEST_F(ItemWorldObjectUpdateTest, UnrelatedItemDoesNotUpdate)
{
    TestedQuest->RequireItem();
    PutQuestInLog();

    EXPECT_FALSE(AddingUpdates(UNRELATED_ITEM));
    EXPECT_FALSE(RemovingUpdates(UNRELATED_ITEM));
}

TEST_F(ItemWorldObjectUpdateTest, RequiredItemOfQuestNotInLogDoesNotUpdate)
{
    TestedQuest->RequireItem();

    EXPECT_FALSE(AddingUpdates(REQUIRED_ITEM));
    EXPECT_FALSE(RemovingUpdates(REQUIRED_ITEM));
}

TEST_F(ItemWorldObjectUpdateTest, AddedRequiredItemUpdates)
{
    TestedQuest->RequireItem();
    PutQuestInLog();

    EXPECT_TRUE(AddingUpdates(REQUIRED_ITEM));
}

// With no counted item the quest stays as it is, so only the removal check itself can send the update
TEST_F(ItemWorldObjectUpdateTest, RemovedRequiredItemUpdates)
{
    TestedQuest->RequireItem();
    PutQuestInLog();

    EXPECT_TRUE(RemovingUpdates(REQUIRED_ITEM));
}

TEST_F(ItemWorldObjectUpdateTest, SourceItemOfQuestWithoutDeliverFlagUpdates)
{
    TestedQuest->ItemDrop[0] = SOURCE_ITEM;
    PutQuestInLog();

    EXPECT_TRUE(AddingUpdates(SOURCE_ITEM));
    EXPECT_TRUE(RemovingUpdates(SOURCE_ITEM));
}

TEST_F(ItemWorldObjectUpdateTest, ItemOfCompleteQuestUpdates)
{
    TestedQuest->ItemDrop[0] = SOURCE_ITEM;
    PutQuestInLog(QUEST_STATUS_COMPLETE);

    EXPECT_TRUE(RemovingUpdates(SOURCE_ITEM));
}

TEST_F(ItemWorldObjectUpdateTest, ConditionItemUpdatesWithoutQuest)
{
    LoadItemCondition(CONDITION_ITEM, CONDITION_ITEM_ID);

    EXPECT_TRUE(AddingUpdates(CONDITION_ITEM_ID));
    EXPECT_TRUE(RemovingUpdates(CONDITION_ITEM_ID));
    EXPECT_FALSE(AddingUpdates(UNRELATED_ITEM));
}

TEST_F(ItemWorldObjectUpdateTest, EquippedConditionItemUpdates)
{
    LoadItemCondition(CONDITION_ITEM_EQUIPPED, CONDITION_ITEM_ID);

    EXPECT_TRUE(RemovingUpdates(CONDITION_ITEM_ID));
}

// The gem leaves with the item it sits in, and only the item is named when that happens
TEST_F(ItemWorldObjectUpdateTest, AnyItemUpdatesWhenAGemConditionIsLoaded)
{
    ItemTemplates[2].GemProperties = 1;
    LoadItemCondition(CONDITION_ITEM_EQUIPPED, CONDITION_ITEM_ID);

    EXPECT_TRUE(Tester->CanItemAffectWorldObjects(UNRELATED_ITEM));

    UnloadConditions();

    EXPECT_FALSE(Tester->CanItemAffectWorldObjects(UNRELATED_ITEM));
}

// Value1 of other condition types is not an item
TEST_F(ItemWorldObjectUpdateTest, NonItemConditionDoesNotUpdate)
{
    LoadItemCondition(CONDITION_AURA, CONDITION_ITEM_ID);

    EXPECT_FALSE(AddingUpdates(CONDITION_ITEM_ID));
}

TEST_F(ItemWorldObjectUpdateTest, UnloadedConditionItemNoLongerUpdates)
{
    LoadItemCondition(CONDITION_ITEM, CONDITION_ITEM_ID);
    ASSERT_TRUE(AddingUpdates(CONDITION_ITEM_ID));

    UnloadConditions();

    EXPECT_FALSE(AddingUpdates(CONDITION_ITEM_ID));
}

// A new level can activate a quest giver object that is already in view
TEST_F(ItemWorldObjectUpdateTest, LevelUpUpdates)
{
    ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_MAX_PLAYER_LEVEL)).WillByDefault(Return(80));
    // A class past the last one skips the class stats lookup, which has no data here
    Tester->SetByteValue(UNIT_FIELD_BYTES_0, 1, MAX_CLASSES);
    Tester->SetLevel(10);
    ObjectUpdateCapture::Updates.clear();

    Tester->GiveLevel(11);

    ASSERT_EQ(Tester->GetLevel(), 11);
    EXPECT_FALSE(ObjectUpdateCapture::Updates.empty());
}

TEST_F(ItemWorldObjectUpdateTest, VendorFlagAppearsWithFirstItemAndGoesWithLast)
{
    RequireItemForVendor();
    ASSERT_FALSE(Tester->CanSeeVendor(Vendor));
    ObjectUpdateCapture::Updates.clear();

    Store(CONDITION_ITEM_ID, 2);
    std::vector<SentUpdate> sent = NextUpdate();
    ASSERT_EQ(sent.size(), 1u);
    EXPECT_TRUE(sent[0].VendorVisible);

    // Part of the stack
    Tester->DestroyItemCount(CONDITION_ITEM_ID, 1, false);
    sent = NextUpdate();
    ASSERT_EQ(sent.size(), 1u);
    EXPECT_TRUE(sent[0].VendorVisible);

    Tester->DestroyItemCount(CONDITION_ITEM_ID, 1, false);
    sent = NextUpdate();
    ASSERT_EQ(sent.size(), 1u);
    EXPECT_FALSE(sent[0].VendorVisible);
}

TEST_F(ItemWorldObjectUpdateTest, DestroyedItemIsGoneWhenObjectsAreSent)
{
    RequireItemForVendor();
    Store(CONDITION_ITEM_ID);
    NextUpdate();

    Tester->DestroyItem(INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_ITEM_START, false);

    std::vector<SentUpdate> const sent = NextUpdate();
    ASSERT_EQ(sent.size(), 1u);
    EXPECT_FALSE(sent[0].VendorVisible);
}

// A chest asks HasQuestForItem whether it still has something for the player
TEST_F(ItemWorldObjectUpdateTest, SourceItemCapIsSeenWhenObjectsAreSent)
{
    TestedQuest->DropItem();
    PutQuestInLog();
    ObjectUpdateCapture::Updates.clear();

    Store(SOURCE_ITEM, SOURCE_ITEM_CAP);
    std::vector<SentUpdate> sent = NextUpdate();
    ASSERT_EQ(sent.size(), 1u);
    EXPECT_FALSE(sent[0].SourceItemWanted);

    Tester->DestroyItemCount(SOURCE_ITEM, 1, false);
    sent = NextUpdate();
    ASSERT_EQ(sent.size(), 1u);
    EXPECT_TRUE(sent[0].SourceItemWanted);
}

TEST_F(ItemWorldObjectUpdateTest, SeveralItemsInOneUpdateSendObjectsOnce)
{
    TestedQuest->RequireItem();
    PutQuestInLog();
    ObjectUpdateCapture::Updates.clear();

    Store(REQUIRED_ITEM);
    Store(REQUIRED_ITEM);
    Store(REQUIRED_ITEM);

    EXPECT_EQ(NextUpdate().size(), 1u);
    EXPECT_TRUE(NextUpdate().empty());
}

TEST_F(ItemWorldObjectUpdateTest, UnavailableFoodVendorClearsFoodTrackingFlag)
{
    RequireItemForVendor();
    Vendor->ReplaceAllNpcFlags(UNIT_NPC_FLAG_VENDOR | UNIT_NPC_FLAG_VENDOR_FOOD);

    ASSERT_FALSE(Tester->CanSeeVendor(Vendor));
    EXPECT_EQ(ReadNpcFlagsFromValuesUpdate(Vendor, Tester), 0u);

    Store(CONDITION_ITEM_ID);
    ASSERT_TRUE(Tester->CanSeeVendor(Vendor));
    EXPECT_EQ(ReadNpcFlagsFromValuesUpdate(Vendor, Tester),
        static_cast<uint32>(UNIT_NPC_FLAG_VENDOR | UNIT_NPC_FLAG_VENDOR_FOOD));
}
