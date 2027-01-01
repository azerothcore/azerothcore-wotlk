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
#include "Common.h"
#include "Field.h"
#include "Group.h"
#include "MotionMaster.h"
#include "MovementGenerator.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Opcodes.h"
#include "QuestDef.h"
#include "QuestPackets.h"
#include "ScriptDefines/ServerScript.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include "gtest/gtest.h"
#include <memory>
#include <utility>
#include <vector>

namespace
{
enum : uint32
{
    TIMED_START_QUEST_ID = 99381, NONTIMED_START_QUEST_ID = 99382,
    TIMED_GOAL_QUEST_ID = 99383, OTHER_TIMED_QUEST_ID = 99384,
    START_ITEM_ID = 993811, REQ_ITEM_ID = 993812
};

class TestTimedQuest : public Quest
{
public:
    TestTimedQuest(uint32 id, uint32 flags, uint32 specialFlags, uint32 reqItemId = 0, uint32 srcItemId = 0)
        : Quest(EmptyFields().data())
    {
        Id = id;
        Method = 2;
        Flags = flags;
        SpecialFlags = specialFlags;
        TimeAllowed = (specialFlags & QUEST_SPECIAL_FLAGS_TIMED) ? 300 : 0;
        StartItem = srcItemId;
        StartItemCount = srcItemId ? 1 : 0;
        RequiredItemId[0] = reqItemId;
        RequiredItemCount[0] = reqItemId ? 1 : 0;
    }

    static std::vector<::Field>& EmptyFields() { static std::vector<::Field> f(104); return f; }
};

class TimedQuestCapture : public ServerScript
{
public:
    TimedQuestCapture() : ServerScript("TimedQuestCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (Capturing)
            Sent.emplace_back(session, packet);
    }

    inline static TimedQuestCapture* Instance = nullptr;
    inline static bool Capturing = false;
    inline static std::vector<std::pair<WorldSession*, WorldPacket>> Sent;
};

std::vector<WorldPacket> SentTo(Player const* player, uint16 opcode)
{
    std::vector<WorldPacket> packets;
    for (auto const& [session, packet] : TimedQuestCapture::Sent)
        if (session == player->GetSession() && packet.GetOpcode() == opcode)
            packets.push_back(packet);

    return packets;
}

class TimedQuestExpiryTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        if (!TimedQuestCapture::Instance)
            TimedQuestCapture::Instance = new TimedQuestCapture();

        if (!sMovementGeneratorRegistry->HasItem(IDLE_MOTION_TYPE))
            (new IdleMovementFactory())->RegisterSelf();

        uint32 const startFlags = QUEST_SPECIAL_FLAGS_DELIVER | QUEST_SPECIAL_FLAGS_COMPLETED_AT_START;
        uint32 const timedDeliver = QUEST_SPECIAL_FLAGS_TIMED | QUEST_SPECIAL_FLAGS_DELIVER;
        AddTestQuest(TIMED_START_QUEST_ID, 0, QUEST_SPECIAL_FLAGS_TIMED | startFlags, START_ITEM_ID, START_ITEM_ID);
        AddTestQuest(NONTIMED_START_QUEST_ID, 0, startFlags, START_ITEM_ID, START_ITEM_ID);
        AddTestQuest(TIMED_GOAL_QUEST_ID, QUEST_FLAGS_SHARABLE, timedDeliver, REQ_ITEM_ID);
        AddTestQuest(OTHER_TIMED_QUEST_ID, 0, QUEST_SPECIAL_FLAGS_TIMED);
        TimedQuestCapture::Sent.clear();
        TimedQuestCapture::Capturing = true;
    }

    void TearDown() override
    {
        TimedQuestCapture::Capturing = false;
        TimedQuestCapture::Sent.clear();
        for (TestPlayer* player : Players)
            ObjectAccessor::RemoveObject<Player>(player);
        for (auto const& quest : Quests)
            sObjectMgr->RemoveQuestTemplateForTest(quest->GetQuestId());

        Players.clear();
        Quests.clear();
        IntegrationTestFixture::TearDown();
    }

    void AddTestQuest(uint32 id, uint32 flags, uint32 specialFlags, uint32 reqItemId = 0, uint32 srcItemId = 0)
    {
        Quests.push_back(std::make_unique<TestTimedQuest>(id, flags, specialFlags, reqItemId, srcItemId));
        sObjectMgr->AddQuestTemplateForTest(Quests.back().get());
    }

    TestPlayer* CreateQuestPlayer(ObjectGuid::LowType guidLow, char const* name)
    {
        TestPlayer* player = CreateTestPlayer(guidLow, name);
        player->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
        player->GetMotionMaster()->Initialize();
        ObjectAccessor::AddObject<Player>(player);
        Players.push_back(player);
        return player;
    }

    static void PutCompleteQuestInSlot(Player* player, uint16 slot, uint32 questId, uint32 timerMs, bool trackTimed)
    {
        QuestStatusData& status = player->getQuestStatusMap()[questId];
        status.Status = QUEST_STATUS_COMPLETE;
        status.Timer = timerMs;
        status.ItemCount[0] = 1;
        player->SetQuestSlot(slot, questId, timerMs ? 50000 : 0);
        player->SetQuestSlotState(slot, QUEST_STATE_COMPLETE);
        if (trackTimed)
            player->AddTimedQuest(questId);
    }

    static void ShareQuest(Player* sharer, uint32 questId)
    {
        WorldPacket data(CMSG_PUSHQUESTTOPARTY, 4);
        data << questId;
        WorldPackets::Quest::PushQuestToParty packet(std::move(data));
        packet.Read();
        sharer->GetSession()->HandlePushQuestToParty(packet);
    }

    std::vector<std::unique_ptr<TestTimedQuest>> Quests;
    std::vector<TestPlayer*> Players;
};
}

TEST_F(TimedQuestExpiryTest, TimedQuestCompletedAtStartFailsWhenTimeRunsOut)
{
    TestPlayer* player = CreateQuestPlayer(9381, "TimedDelivery");
    PutCompleteQuestInSlot(player, 0, TIMED_START_QUEST_ID, 1000, true);
    PutCompleteQuestInSlot(player, 1, NONTIMED_START_QUEST_ID, 0, false);

    player->FailQuest(NONTIMED_START_QUEST_ID);
    player->FailQuest(TIMED_START_QUEST_ID);
    EXPECT_EQ(player->GetQuestStatus(NONTIMED_START_QUEST_ID), QUEST_STATUS_COMPLETE);
    EXPECT_EQ(player->GetQuestStatus(TIMED_START_QUEST_ID), QUEST_STATUS_COMPLETE);

    player->Update(2000);
    EXPECT_EQ(player->GetQuestStatus(TIMED_START_QUEST_ID), QUEST_STATUS_FAILED);
    EXPECT_EQ(player->GetQuestSlotState(0), uint32(QUEST_STATE_FAIL));
    EXPECT_EQ(player->GetQuestSlotTime(0), 1u);
    EXPECT_TRUE(player->SatisfyQuestTimed(sObjectMgr->GetQuestTemplate(OTHER_TIMED_QUEST_ID), false));
    std::vector<WorldPacket> failedTimer = SentTo(player, SMSG_QUESTUPDATE_FAILEDTIMER);
    ASSERT_EQ(failedTimer.size(), 1u);
    EXPECT_EQ(failedTimer[0].read<uint32>(), TIMED_START_QUEST_ID);
    EXPECT_TRUE(SentTo(player, SMSG_QUESTUPDATE_FAILED).empty());

    player->ItemRemovedQuestCheck(START_ITEM_ID, 1);
    EXPECT_EQ(player->GetQuestStatus(TIMED_START_QUEST_ID), QUEST_STATUS_FAILED);
}

TEST_F(TimedQuestExpiryTest, CompletedTimedQuestStopsTimerAndStaysComplete)
{
    TestPlayer* player = CreateQuestPlayer(9382, "TimedGoalDone");
    PutCompleteQuestInSlot(player, 0, TIMED_GOAL_QUEST_ID, 1000, true);

    player->Update(2000);
    EXPECT_EQ(player->GetQuestStatus(TIMED_GOAL_QUEST_ID), QUEST_STATUS_COMPLETE);
    EXPECT_EQ(player->GetQuestSlotState(0), uint32(QUEST_STATE_COMPLETE));
    EXPECT_EQ(player->GetQuestSlotTime(0), 0u);
    EXPECT_EQ(player->getQuestStatusMap()[TIMED_GOAL_QUEST_ID].Timer, 0u);
    EXPECT_TRUE(player->GetQuestStatusSaveMap()[TIMED_GOAL_QUEST_ID]);
    EXPECT_TRUE(player->SatisfyQuestTimed(sObjectMgr->GetQuestTemplate(OTHER_TIMED_QUEST_ID), false));
    EXPECT_TRUE(SentTo(player, SMSG_QUESTUPDATE_FAILEDTIMER).empty());
    EXPECT_TRUE(SentTo(player, SMSG_QUESTUPDATE_FAILED).empty());

    player->ItemRemovedQuestCheck(REQ_ITEM_ID, 1);
    player->IncompleteQuest(TIMED_GOAL_QUEST_ID);
    EXPECT_EQ(player->GetQuestStatus(TIMED_GOAL_QUEST_ID), QUEST_STATUS_COMPLETE);

    TestPlayer* active = CreateQuestPlayer(9383, "TimedGoalActive");
    PutCompleteQuestInSlot(active, 0, TIMED_GOAL_QUEST_ID, 5000, true);
    active->ItemRemovedQuestCheck(REQ_ITEM_ID, 1);
    EXPECT_EQ(active->GetQuestStatus(TIMED_GOAL_QUEST_ID), QUEST_STATUS_INCOMPLETE);
}

TEST_F(TimedQuestExpiryTest, ExpiredTimedQuestCannotBeSharedToParty)
{
    Group group;
    TestPlayer* sharer = CreateQuestPlayer(9384, "TimedSharer");
    TestPlayer* member = CreateQuestPlayer(9385, "TimedMember");
    sharer->SetGroup(&group, 0);
    member->SetGroup(&group, 0);
    PutCompleteQuestInSlot(sharer, 0, TIMED_GOAL_QUEST_ID, 1500, true);

    ShareQuest(sharer, TIMED_GOAL_QUEST_ID);
    std::vector<WorldPacket> okResults = SentTo(sharer, MSG_QUEST_PUSH_RESULT);
    ASSERT_EQ(okResults.size(), 1u);
    EXPECT_EQ(okResults[0].read<ObjectGuid>(), member->GetGUID());
    EXPECT_EQ(okResults[0].read<uint8>(), QUEST_PARTY_MSG_SHARING_QUEST);
    EXPECT_EQ(member->GetDivider(), sharer->GetGUID());

    for (uint32 remainingMs : { 999u, 0u })
    {
        member->SetDivider();
        TimedQuestCapture::Sent.clear();
        sharer->getQuestStatusMap()[TIMED_GOAL_QUEST_ID].Timer = remainingMs;
        ShareQuest(sharer, TIMED_GOAL_QUEST_ID);
        std::vector<WorldPacket> results = SentTo(sharer, MSG_QUEST_PUSH_RESULT);
        ASSERT_EQ(results.size(), 1u);
        EXPECT_EQ(results[0].read<ObjectGuid>(), sharer->GetGUID());
        EXPECT_EQ(results[0].read<uint8>(), QUEST_PARTY_MSG_SHARING_TIMER_EXPIRED);
        EXPECT_TRUE(SentTo(member, SMSG_QUESTGIVER_QUEST_DETAILS).empty());
        EXPECT_EQ(member->GetDivider(), ObjectGuid::Empty);
    }

    // the time ran out while the offer was open
    member->SetDivider(sharer->GetGUID());
    WorldPacket accept(CMSG_QUESTGIVER_ACCEPT_QUEST, 16);
    accept << sharer->GetGUID() << uint32(TIMED_GOAL_QUEST_ID) << uint32(0);
    member->GetSession()->HandleQuestgiverAcceptQuestOpcode(accept);
    EXPECT_EQ(member->GetQuestStatus(TIMED_GOAL_QUEST_ID), QUEST_STATUS_NONE);
}
