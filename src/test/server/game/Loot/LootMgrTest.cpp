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

#include "Define.h"
#include "Field.h"
#include "gtest/gtest.h"
#include "LootMgr.h"
#include "LootStore.h"
#include "ObjectMgr.h"
#include "QuestDef.h"
#include "SharedDefines.h"
#include "TestPlayer.h"
#include "IntegrationTestFixture.h"
#include <cstddef>
#include <memory>
#include <set>
#include <vector>

namespace
{
// Test ids chosen to avoid collisions with real data
constexpr uint32 TEST_REFERENCE_ID_A = 999001;
constexpr uint32 TEST_REFERENCE_ID_B = 999002;
constexpr uint32 TEST_MISSING_REFERENCE_ID = 999999;

constexpr uint32 TEST_COLLIDING_ID = 999101;
constexpr uint32 TEST_REF_QUEST_DIRECT_ID = 999102;
constexpr uint32 TEST_REF_QUEST_GROUPED_ID = 999103;
constexpr uint32 TEST_REF_NESTED_ID = 999104;

constexpr uint32 TEST_UNGROUPED_COLLIDING_LOOT = 999110;
constexpr uint32 TEST_UNGROUPED_REF_QUEST_LOOT = 999111;
constexpr uint32 TEST_EXPLICIT_GROUP_COLLIDING_LOOT = 999112;
constexpr uint32 TEST_EXPLICIT_GROUP_REF_QUEST_LOOT = 999113;
constexpr uint32 TEST_EQUAL_GROUP_COLLIDING_LOOT = 999114;
constexpr uint32 TEST_EQUAL_GROUP_REF_QUEST_LOOT = 999115;

constexpr uint32 TEST_NORMAL_ITEM_ID = 999120;
constexpr uint32 TEST_COLLIDING_QUEST_ITEM_ID = 999121;
constexpr uint32 TEST_REF_QUEST_ITEM_ID = 999122;
constexpr uint32 TEST_QUEST_ID = 999130;

// quest_template columns the Quest constructor reads
constexpr std::size_t QUEST_TEMPLATE_FIELDS = 104;

class ReferenceQuestItemQuest : public Quest
{
public:
    explicit ReferenceQuestItemQuest(std::vector<::Field> fields = std::vector<::Field>(QUEST_TEMPLATE_FIELDS))
        : Quest(fields.data())
    {
        Id = TEST_QUEST_ID;
        RequiredItemId[0] = TEST_COLLIDING_QUEST_ITEM_ID;
        RequiredItemCount[0] = 1;
        RequiredItemId[1] = TEST_REF_QUEST_ITEM_ID;
        RequiredItemCount[1] = 1;
    }
};
}  // namespace

class LootTemplateCollectItemIdsTest : public ::testing::Test
{
protected:
    void SetUp() override
    {
        // A references B, and B references A, forming a cycle.
        LootTemplate* templateA = new LootTemplate();
        templateA->AddEntry(new LootStoreItem(500, 0, 100.0f, false, 1, 0, 1, 1));
        templateA->AddEntry(new LootStoreItem(0, TEST_REFERENCE_ID_B, 100.0f, false, 1, 0, 1, 1));
        LootTemplates_Reference.m_LootTemplates[TEST_REFERENCE_ID_A] = templateA;

        LootTemplate* templateB = new LootTemplate();
        templateB->AddEntry(new LootStoreItem(600, 0, 100.0f, false, 1, 0, 1, 1));
        templateB->AddEntry(new LootStoreItem(0, TEST_REFERENCE_ID_A, 100.0f, false, 1, 0, 1, 1));
        LootTemplates_Reference.m_LootTemplates[TEST_REFERENCE_ID_B] = templateB;
    }

    void TearDown() override
    {
        auto removeTemplate = [](uint32 lootId)
        {
            auto itr = LootTemplates_Reference.m_LootTemplates.find(lootId);
            if (itr == LootTemplates_Reference.m_LootTemplates.end())
                return;

            delete itr->second;
            LootTemplates_Reference.m_LootTemplates.erase(itr);
        };

        removeTemplate(TEST_REFERENCE_ID_A);
        removeTemplate(TEST_REFERENCE_ID_B);
    }
};

TEST_F(LootTemplateCollectItemIdsTest, CollectsEveryItemOnce)
{
    LootTemplate loot;

    loot.AddEntry(new LootStoreItem(100, 0, 100.0f, false, 1, 0, 1, 1));  // ungrouped
    loot.AddEntry(new LootStoreItem(200, 0, 100.0f, false, 1, 1, 1, 1));  // group 1, explicit chance
    loot.AddEntry(new LootStoreItem(300, 0, 0.0f, false, 1, 1, 1, 1));    // group 1, equal chanced
    loot.AddEntry(new LootStoreItem(400, 0, 50.0f, false, 1, 2, 1, 1));   // group 2
    loot.AddEntry(new LootStoreItem(100, 0, 100.0f, false, 1, 0, 1, 1));  // duplicate collapses

    std::set<uint32> itemIds;
    loot.CollectItemIds(itemIds);

    EXPECT_EQ(itemIds, (std::set<uint32>{100, 200, 300, 400}));
}

TEST_F(LootTemplateCollectItemIdsTest, AppendsWithoutClearing)
{
    LootTemplate loot;
    loot.AddEntry(new LootStoreItem(100, 0, 100.0f, false, 1, 0, 1, 1));

    std::set<uint32> itemIds{42};
    loot.CollectItemIds(itemIds);

    EXPECT_EQ(itemIds, (std::set<uint32>{42, 100}));
}

TEST_F(LootTemplateCollectItemIdsTest, CollectsGatedEntries)
{
    LootTemplate loot;
    loot.AddEntry(new LootStoreItem(700, 0, 100.0f, true, 2, 0, 1, 1));   // quest drop, loot mode 2
    loot.AddEntry(new LootStoreItem(800, 0, 100.0f, false, 4, 1, 1, 1));  // group, loot mode 4

    std::set<uint32> itemIds;
    loot.CollectItemIds(itemIds);

    EXPECT_EQ(itemIds, (std::set<uint32>{700, 800}));
}

TEST_F(LootTemplateCollectItemIdsTest, EmptyTemplate)
{
    LootTemplate loot;

    std::set<uint32> itemIds;
    loot.CollectItemIds(itemIds);

    EXPECT_TRUE(itemIds.empty());
}

TEST_F(LootTemplateCollectItemIdsTest, FollowsReferencesAndTerminatesOnCycles)
{
    LootTemplate loot;

    loot.AddEntry(new LootStoreItem(400, 0, 100.0f, false, 1, 0, 1, 1));
    loot.AddEntry(new LootStoreItem(0, TEST_REFERENCE_ID_A, 100.0f, false, 1, 0, 1, 1));

    std::set<uint32> itemIds;
    loot.CollectItemIds(itemIds);

    // A -> B -> A must terminate, collecting each referenced item once.
    EXPECT_EQ(itemIds, (std::set<uint32>{400, 500, 600}));
}

TEST_F(LootTemplateCollectItemIdsTest, IgnoresMissingReferences)
{
    LootTemplate loot;

    loot.AddEntry(new LootStoreItem(0, TEST_MISSING_REFERENCE_ID, 100.0f, false, 1, 0, 1, 1));

    std::set<uint32> itemIds;
    loot.CollectItemIds(itemIds);

    EXPECT_TRUE(itemIds.empty());
}

class LootQuestReferenceTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        Store = std::make_unique<LootStore>("test_loot_template", "entry", false);

        // Same numeric ID holds a quest drop in Store, but only a normal drop in LootTemplates_Reference.
        auto* collidingStoreTemplate = new LootTemplate();
        collidingStoreTemplate->AddEntry(
            new LootStoreItem(TEST_COLLIDING_QUEST_ITEM_ID, 0, 100.0f, true, LOOT_MODE_DEFAULT, 0, 1, 1));
        Store->m_LootTemplates[TEST_COLLIDING_ID] = collidingStoreTemplate;

        auto* collidingRefTemplate = new LootTemplate();
        collidingRefTemplate->AddEntry(
            new LootStoreItem(TEST_NORMAL_ITEM_ID, 0, 100.0f, false, LOOT_MODE_DEFAULT, 0, 1, 1));
        AddReferenceTemplate(TEST_COLLIDING_ID, collidingRefTemplate);

        // Direct quest item inside a reference template.
        auto* directQuestRef = new LootTemplate();
        directQuestRef->AddEntry(
            new LootStoreItem(TEST_REF_QUEST_ITEM_ID, 0, 100.0f, true, LOOT_MODE_DEFAULT, 0, 1, 1));
        AddReferenceTemplate(TEST_REF_QUEST_DIRECT_ID, directQuestRef);

        // Grouped quest item inside a nested reference template.
        auto* groupedQuestRef = new LootTemplate();
        groupedQuestRef->AddEntry(
            new LootStoreItem(TEST_REF_QUEST_ITEM_ID, 0, 0.0f, true, LOOT_MODE_DEFAULT, 1, 1, 1));
        AddReferenceTemplate(TEST_REF_QUEST_GROUPED_ID, groupedQuestRef);

        auto* nestedRef = new LootTemplate();
        nestedRef->AddEntry(
            new LootStoreItem(1, TEST_REF_QUEST_GROUPED_ID, 100.0f, false, LOOT_MODE_DEFAULT, 0, 1, 1));
        AddReferenceTemplate(TEST_REF_NESTED_ID, nestedRef);

        // Ungrouped references in Store.
        AddStoreReference(TEST_UNGROUPED_COLLIDING_LOOT, TEST_COLLIDING_ID, 100.0f, 0);
        AddStoreReference(TEST_UNGROUPED_REF_QUEST_LOOT, TEST_REF_QUEST_DIRECT_ID, 100.0f, 0);

        // Explicitly-chanced grouped references in Store.
        AddStoreReference(TEST_EXPLICIT_GROUP_COLLIDING_LOOT, TEST_COLLIDING_ID, 50.0f, 1);
        AddStoreReference(TEST_EXPLICIT_GROUP_REF_QUEST_LOOT, TEST_REF_NESTED_ID, 50.0f, 1);

        // Equal-chanced grouped references in Store.
        AddStoreReference(TEST_EQUAL_GROUP_COLLIDING_LOOT, TEST_COLLIDING_ID, 0.0f, 1);
        AddStoreReference(TEST_EQUAL_GROUP_REF_QUEST_LOOT, TEST_REF_NESTED_ID, 0.0f, 1);
    }

    void TearDown() override
    {
        if (QuestRegistered)
        {
            sObjectMgr->RemoveQuestTemplateForTest(TEST_QUEST_ID);
            QuestRegistered = false;
        }

        for (uint32 refId : AddedReferenceIds)
        {
            auto itr = LootTemplates_Reference.m_LootTemplates.find(refId);
            if (itr == LootTemplates_Reference.m_LootTemplates.end())
                continue;

            delete itr->second;
            LootTemplates_Reference.m_LootTemplates.erase(itr);
        }

        AddedReferenceIds.clear();
        Store.reset();
        IntegrationTestFixture::TearDown();
    }

    void AddReferenceTemplate(uint32 refId, LootTemplate* tmpl)
    {
        LootTemplates_Reference.m_LootTemplates[refId] = tmpl;
        AddedReferenceIds.push_back(refId);
    }

    void AddStoreReference(uint32 lootId, int32 refId, float chance, uint8 groupId)
    {
        auto* tmpl = new LootTemplate();
        tmpl->AddEntry(new LootStoreItem(1, refId, chance, false, LOOT_MODE_DEFAULT, groupId, 1, 1));
        Store->m_LootTemplates[lootId] = tmpl;
    }

    std::unique_ptr<LootStore> Store;
    std::vector<uint32> AddedReferenceIds;
    bool QuestRegistered{false};
};

TEST_F(LootQuestReferenceTest, HaveQuestLootForResolvesReferencesInReferenceStore)
{
    EXPECT_FALSE(Store->HaveQuestLootFor(TEST_UNGROUPED_COLLIDING_LOOT));
    EXPECT_TRUE(Store->HaveQuestLootFor(TEST_UNGROUPED_REF_QUEST_LOOT));
}

TEST_F(LootQuestReferenceTest, HaveQuestLootForResolvesGroupedAndNestedReferences)
{
    EXPECT_FALSE(Store->HaveQuestLootFor(TEST_EXPLICIT_GROUP_COLLIDING_LOOT));
    EXPECT_TRUE(Store->HaveQuestLootFor(TEST_EXPLICIT_GROUP_REF_QUEST_LOOT));
    EXPECT_FALSE(Store->HaveQuestLootFor(TEST_EQUAL_GROUP_COLLIDING_LOOT));
    EXPECT_TRUE(Store->HaveQuestLootFor(TEST_EQUAL_GROUP_REF_QUEST_LOOT));
}

TEST_F(LootQuestReferenceTest, HaveQuestLootForPlayerResolvesReferencesInReferenceStore)
{
    ReferenceQuestItemQuest quest;
    sObjectMgr->AddQuestTemplateForTest(&quest);
    QuestRegistered = true;

    TestPlayer* player = CreateTestPlayer(9701, "QuestLooter");
    QuestStatusData status;
    status.Status = QUEST_STATUS_INCOMPLETE;
    player->getQuestStatusMap()[TEST_QUEST_ID] = status;
    player->SetQuestSlot(0, TEST_QUEST_ID);

    EXPECT_FALSE(Store->HaveQuestLootForPlayer(TEST_UNGROUPED_COLLIDING_LOOT, player));
    EXPECT_TRUE(Store->HaveQuestLootForPlayer(TEST_UNGROUPED_REF_QUEST_LOOT, player));
    EXPECT_FALSE(Store->HaveQuestLootForPlayer(TEST_EXPLICIT_GROUP_COLLIDING_LOOT, player));
    EXPECT_TRUE(Store->HaveQuestLootForPlayer(TEST_EXPLICIT_GROUP_REF_QUEST_LOOT, player));
    EXPECT_FALSE(Store->HaveQuestLootForPlayer(TEST_EQUAL_GROUP_COLLIDING_LOOT, player));
    EXPECT_TRUE(Store->HaveQuestLootForPlayer(TEST_EQUAL_GROUP_REF_QUEST_LOOT, player));
}
