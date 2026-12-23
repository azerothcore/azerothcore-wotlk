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
#include "ObjectMgr.h"
#include "Opcodes.h"
#include "QuestDef.h"
#include "ScriptDefines/ServerScript.h"
#include "WorldPacket.h"
#include "IntegrationTestFixture.h"
#include "gtest/gtest.h"
#include <memory>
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

private:
    static std::vector<::Field>& EmptyFields()
    {
        static std::vector<::Field> fields(QUEST_TEMPLATE_FIELDS);
        return fields;
    }
};

class ObjectUpdateCapture : public ServerScript
{
public:
    ObjectUpdateCapture() : ServerScript("ObjectUpdateCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (session == Session && packet.GetOpcode() == SMSG_UPDATE_OBJECT)
            ++Updates;
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new ObjectUpdateCapture();
    }

    inline static ObjectUpdateCapture* Instance = nullptr;
    inline static WorldSession* Session = nullptr;
    inline static uint32 Updates = 0;
};
}

class ItemWorldObjectUpdateTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        ObjectUpdateCapture::EnsureRegistered();
        sConditionMgr->Clean();

        // The Quest constructor reads world config: build it once the world mock is in place
        TestedQuest = std::make_unique<ItemQuest>();
        sObjectMgr->AddQuestTemplateForTest(TestedQuest.get());

        Tester = CreateTestPlayer(9901, "ItemUpdater");

        // A visible vendor is resent by every world object update
        Vendor = CreateTestCreature(9911, 905011, TEST_FACTION_HOSTILE_TO_MONSTERS);
        Vendor->ReplaceAllNpcFlags(UNIT_NPC_FLAG_VENDOR);
        Tester->GetObjectVisibilityContainer().LinkWorldObjectVisibility(Vendor);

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

    bool AddingUpdates(uint32 itemId)
    {
        ObjectUpdateCapture::Updates = 0;
        Tester->ItemAddedQuestCheck(itemId, 1);
        return ObjectUpdateCapture::Updates != 0;
    }

    bool RemovingUpdates(uint32 itemId)
    {
        ObjectUpdateCapture::Updates = 0;
        Tester->ItemRemovedQuestCheck(itemId, 1);
        return ObjectUpdateCapture::Updates != 0;
    }

    std::unique_ptr<ItemQuest> TestedQuest;
    TestPlayer* Tester = nullptr;
    TestCreature* Vendor = nullptr;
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
    ObjectUpdateCapture::Updates = 0;

    Tester->GiveLevel(11);

    ASSERT_EQ(Tester->GetLevel(), 11);
    EXPECT_NE(ObjectUpdateCapture::Updates, 0u);
}
