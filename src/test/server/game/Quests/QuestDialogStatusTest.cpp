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
#include "Define.h"
#include "Field.h"
#include "GameObject.h"
#include "GameObjectData.h"
#include "ObjectGuid.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "QuestDef.h"
#include "SharedDefines.h"
#include "TestCreature.h"
#include "TestPlayer.h"
#include "UnitDefines.h"
#include "WorldConfig.h"
#include "IntegrationTestFixture.h"
#include <cstddef>
#include <gmock/gmock.h>
#include <gtest/gtest.h>
#include <memory>
#include <string>
#include <vector>

namespace
{
constexpr std::size_t QUEST_TEMPLATE_FIELDS = 104;

constexpr uint32 BLOCKING_QUEST_ID = 99300;
constexpr uint32 CONDITIONED_QUEST_ID = 99301;
constexpr uint32 REPEATABLE_TURNIN_QUEST_ID = 99302;
constexpr uint32 MAX_LEVEL_QUEST_ID = 99303;
constexpr uint32 UNCAPPED_QUEST_ID = 99304;

constexpr uint32 CONDITIONED_NPC_ENTRY = 900931;
constexpr uint32 REPEATABLE_NPC_ENTRY = 900932;
constexpr uint32 MAX_LEVEL_NPC_ENTRY = 900933;
constexpr uint32 UNCAPPED_NPC_ENTRY = 900934;
constexpr uint32 CONDITIONED_GO_ENTRY = 900935;

class DialogTestQuest : public Quest
{
public:
    DialogTestQuest(uint32 id, uint32 method, int32 level = 1, uint32 minLevel = 1, uint32 maxLevel = 0,
        uint32 specialFlags = 0, uint32 flags = 0)
        : Quest(EmptyFields())
    {
        Id = id;
        Method = method;
        Level = level;
        MinLevel = minLevel;
        MaxLevel = maxLevel;
        SpecialFlags = specialFlags;
        Flags = flags;
    }

private:
    static ::Field* EmptyFields()
    {
        static std::vector<::Field> fields(QUEST_TEMPLATE_FIELDS);
        return fields.data();
    }
};

class DialogTestGameObject : public GameObject
{
public:
    DialogTestGameObject(ObjectGuid::LowType guidLow, uint32 entry)
    {
        _template.entry = entry;
        _template.type = GAMEOBJECT_TYPE_QUESTGIVER;
        _template.IsForQuests = true;
        Object::_Create(guidLow, entry, HighGuid::GameObject);
        SetEntry(entry);
        m_goInfo = &_template;
        SetGoType(GAMEOBJECT_TYPE_QUESTGIVER);
    }

    ~DialogTestGameObject() override
    {
        m_goInfo = nullptr;
    }

private:
    GameObjectTemplate _template{};
};
}

class QuestDialogStatusTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        sConditionMgr->Clean();

        ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_QUEST_LOW_LEVEL_HIDE_DIFF)).WillByDefault(Return(10));
        ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_QUEST_HIGH_LEVEL_HIDE_DIFF)).WillByDefault(Return(7));

        AddQuest(BLOCKING_QUEST_ID, 2);
        AddQuest(CONDITIONED_QUEST_ID, 2);
        AddQuest(REPEATABLE_TURNIN_QUEST_ID, 0, 1, 1, 0, QUEST_SPECIAL_FLAGS_REPEATABLE, QUEST_FLAGS_AUTOCOMPLETE);
        AddQuest(MAX_LEVEL_QUEST_ID, 2, 18, 14, 22);
        AddQuest(UNCAPPED_QUEST_ID, 2, 18, 14, 0);
    }

    void TearDown() override
    {
        sObjectMgr->GetCreatureQuestRelationMap()->erase(CONDITIONED_NPC_ENTRY);
        sObjectMgr->GetCreatureQuestInvolvedRelationMap()->erase(CONDITIONED_NPC_ENTRY);
        sObjectMgr->GetCreatureQuestInvolvedRelationMap()->erase(REPEATABLE_NPC_ENTRY);
        sObjectMgr->GetCreatureQuestRelationMap()->erase(MAX_LEVEL_NPC_ENTRY);
        sObjectMgr->GetCreatureQuestRelationMap()->erase(UNCAPPED_NPC_ENTRY);
        sObjectMgr->GetGOQuestInvolvedRelationMap()->erase(CONDITIONED_GO_ENTRY);

        for (auto const& quest : _quests)
            sObjectMgr->RemoveQuestTemplateForTest(quest->GetQuestId());

        _quests.clear();
        sConditionMgr->Clean();
        IntegrationTestFixture::TearDown();
    }

    DialogTestQuest* AddQuest(uint32 id, uint32 method, int32 level = 1, uint32 minLevel = 1, uint32 maxLevel = 0,
        uint32 specialFlags = 0, uint32 flags = 0)
    {
        _quests.push_back(
            std::make_unique<DialogTestQuest>(id, method, level, minLevel, maxLevel, specialFlags, flags));
        DialogTestQuest* quest = _quests.back().get();
        sObjectMgr->AddQuestTemplateForTest(quest);
        return quest;
    }

    // Require BLOCKING_QUEST_ID to not be rewarded for the quest to be offered
    static void AddUnrewardedOfferCondition(uint32 questId)
    {
        Condition* cond = new Condition();
        cond->SourceType = CONDITION_SOURCE_TYPE_QUEST_AVAILABLE;
        cond->SourceEntry = static_cast<int32>(questId);
        cond->ConditionType = CONDITION_QUESTREWARDED;
        cond->ConditionValue1 = BLOCKING_QUEST_ID;
        cond->NegativeCondition = true;
        sConditionMgr->ConditionStore[CONDITION_SOURCE_TYPE_QUEST_AVAILABLE][questId].push_back(cond);
    }

    TestPlayer* MakePlayer(ObjectGuid::LowType guidLow, std::string const& name, uint8 level = 80)
    {
        TestPlayer* player = CreateTestPlayer(guidLow, name);
        player->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
        player->SetLevel(level);
        return player;
    }

    TestCreature* MakeQuestGiver(ObjectGuid::LowType guidLow, uint32 entry)
    {
        TestCreature* npc = CreateTestCreature(guidLow, entry, TEST_FACTION_HOSTILE_TO_MONSTERS);
        npc->SetEntry(entry);
        npc->SetNpcFlag(UNIT_NPC_FLAG_QUESTGIVER);
        return npc;
    }

    static void PutQuestInLog(Player* player, uint32 questId, QuestStatus status)
    {
        QuestStatusData data;
        data.Status = status;
        player->getQuestStatusMap()[questId] = data;
        player->SetQuestSlot(0, questId);
    }

private:
    std::vector<std::unique_ptr<DialogTestQuest>> _quests;
};

TEST_F(QuestDialogStatusTest, CompletedAndIncompleteQuestInLogIgnoreOfferCondition)
{
    AddUnrewardedOfferCondition(CONDITIONED_QUEST_ID);
    AddUnrewardedOfferCondition(REPEATABLE_TURNIN_QUEST_ID);

    TestCreature* npc = MakeQuestGiver(9301, CONDITIONED_NPC_ENTRY);
    sObjectMgr->GetCreatureQuestRelationMap()->insert({ CONDITIONED_NPC_ENTRY, CONDITIONED_QUEST_ID });
    sObjectMgr->GetCreatureQuestInvolvedRelationMap()->insert({ CONDITIONED_NPC_ENTRY, CONDITIONED_QUEST_ID });

    TestCreature* repNpc = MakeQuestGiver(9302, REPEATABLE_NPC_ENTRY);
    sObjectMgr->GetCreatureQuestInvolvedRelationMap()->insert({ REPEATABLE_NPC_ENTRY, REPEATABLE_TURNIN_QUEST_ID });

    TestPlayer* player = MakePlayer(9311, "PromotedPlayer");
    player->SetRewardedQuest(BLOCKING_QUEST_ID);

    // Unaccepted offer still honours the availability condition
    EXPECT_EQ(player->GetQuestDialogStatus(npc), DIALOG_STATUS_NONE);

    // Repeatable turn-in without taking the quest still requires the availability condition
    EXPECT_EQ(player->GetQuestDialogStatus(repNpc), DIALOG_STATUS_NONE);

    // Once accepted in the log, turn-in marks stay visible even when the offer condition fails
    PutQuestInLog(player, CONDITIONED_QUEST_ID, QUEST_STATUS_INCOMPLETE);
    EXPECT_EQ(player->GetQuestDialogStatus(npc), DIALOG_STATUS_INCOMPLETE);

    PutQuestInLog(player, CONDITIONED_QUEST_ID, QUEST_STATUS_COMPLETE);
    EXPECT_EQ(player->GetQuestDialogStatus(npc), DIALOG_STATUS_REWARD);

    // A player who meets the condition still sees the repeatable turn-in mark
    TestPlayer* eligiblePlayer = MakePlayer(9312, "EligiblePlayer");
    EXPECT_EQ(eligiblePlayer->GetQuestDialogStatus(repNpc), DIALOG_STATUS_REWARD_REP);
}

TEST_F(QuestDialogStatusTest, GameObjectTurnInActivatesWhenOfferConditionNoLongerMet)
{
    AddUnrewardedOfferCondition(CONDITIONED_QUEST_ID);

    DialogTestGameObject go(9303, CONDITIONED_GO_ENTRY);
    sObjectMgr->GetGOQuestInvolvedRelationMap()->insert({ CONDITIONED_GO_ENTRY, CONDITIONED_QUEST_ID });

    TestPlayer* player = MakePlayer(9313, "GoTurnInPlayer");
    player->SetRewardedQuest(BLOCKING_QUEST_ID);
    PutQuestInLog(player, CONDITIONED_QUEST_ID, QUEST_STATUS_COMPLETE);

    EXPECT_EQ(player->GetQuestDialogStatus(&go), DIALOG_STATUS_REWARD);
    EXPECT_TRUE(go.ActivateToQuest(player));
}

TEST_F(QuestDialogStatusTest, OutleveledMaxLevelQuestShowsNoMark)
{
    TestCreature* cappedNpc = MakeQuestGiver(9304, MAX_LEVEL_NPC_ENTRY);
    sObjectMgr->GetCreatureQuestRelationMap()->insert({ MAX_LEVEL_NPC_ENTRY, MAX_LEVEL_QUEST_ID });

    TestCreature* uncappedNpc = MakeQuestGiver(9305, UNCAPPED_NPC_ENTRY);
    sObjectMgr->GetCreatureQuestRelationMap()->insert({ UNCAPPED_NPC_ENTRY, UNCAPPED_QUEST_ID });

    Quest const* cappedQuest = sObjectMgr->GetQuestTemplate(MAX_LEVEL_QUEST_ID);
    Quest const* uncappedQuest = sObjectMgr->GetQuestTemplate(UNCAPPED_QUEST_ID);
    ASSERT_NE(cappedQuest, nullptr);
    ASSERT_NE(uncappedQuest, nullptr);

    TestPlayer* player = MakePlayer(9314, "LevelCheckPlayer", 23);

    // Above MaxLevel (22): hidden, not the unavailable grey mark
    EXPECT_FALSE(player->CanSeeStartQuest(cappedQuest));
    EXPECT_EQ(player->GetQuestDialogStatus(cappedNpc), DIALOG_STATUS_NONE);

    player->SetLevel(80);
    EXPECT_FALSE(player->CanSeeStartQuest(cappedQuest));
    EXPECT_EQ(player->GetQuestDialogStatus(cappedNpc), DIALOG_STATUS_NONE);

    // At MaxLevel (22): still available
    player->SetLevel(22);
    EXPECT_TRUE(player->CanSeeStartQuest(cappedQuest));
    EXPECT_EQ(player->GetQuestDialogStatus(cappedNpc), DIALOG_STATUS_AVAILABLE);

    // Below MinLevel (14) within hide diff (7): still shows the grey mark
    player->SetLevel(10);
    EXPECT_TRUE(player->CanSeeStartQuest(cappedQuest));
    EXPECT_EQ(player->GetQuestDialogStatus(cappedNpc), DIALOG_STATUS_UNAVAILABLE);

    // MaxLevel == 0 remains uncapped
    player->SetLevel(80);
    EXPECT_TRUE(player->CanSeeStartQuest(uncappedQuest));
    EXPECT_EQ(player->GetQuestDialogStatus(uncappedNpc), DIALOG_STATUS_LOW_LEVEL_AVAILABLE);
}
