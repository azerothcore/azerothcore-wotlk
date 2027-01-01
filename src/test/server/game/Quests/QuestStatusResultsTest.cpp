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
#include "Field.h"
#include "Group.h"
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
#include <vector>

namespace
{
struct CapturedPacket
{
    WorldSession* Session;
    WorldPacket Packet;
};

class QuestStatusResultsCapture : public ServerScript
{
public:
    QuestStatusResultsCapture() : ServerScript("QuestStatusResultsCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (!Capturing)
            return;

        if (packet.GetOpcode() == SMSG_QUESTGIVER_QUEST_INVALID || packet.GetOpcode() == MSG_QUEST_PUSH_RESULT)
            Sent.push_back(CapturedPacket{ session, packet });
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new QuestStatusResultsCapture();
    }

    inline static QuestStatusResultsCapture* Instance = nullptr;
    inline static bool Capturing = false;
    inline static std::vector<CapturedPacket> Sent;
};

// quest_template columns the Quest constructor reads
constexpr std::size_t QUEST_TEMPLATE_FIELDS = 104;
constexpr uint32 SHARED_QUEST_ID = 99048;
constexpr uint32 DAILY_QUEST_ID = 99049;

class TestQuest : public Quest
{
public:
    TestQuest(uint32 id, uint32 flags, uint32 specialFlags) : Quest(EmptyFields().data())
    {
        Id = id;
        Flags = flags;
        SpecialFlags = specialFlags;
    }

private:
    static std::vector<::Field>& EmptyFields()
    {
        static std::vector<::Field> fields(QUEST_TEMPLATE_FIELDS);
        return fields;
    }
};

void PutQuestInLog(Player* player, uint32 questId)
{
    QuestStatusData status;
    status.Status = QUEST_STATUS_INCOMPLETE;
    player->getQuestStatusMap()[questId] = status;
}

std::vector<uint32> InvalidReasonsSentTo(Player const* player)
{
    std::vector<uint32> reasons;
    for (CapturedPacket const& captured : QuestStatusResultsCapture::Sent)
    {
        if (captured.Packet.GetOpcode() != SMSG_QUESTGIVER_QUEST_INVALID || captured.Session != player->GetSession())
            continue;

        WorldPacket packet(captured.Packet);
        uint32 reason = 0;
        packet >> reason;
        EXPECT_EQ(packet.rpos(), packet.size());
        reasons.push_back(reason);
    }
    return reasons;
}

// Push results the sharer received about one member, in order
std::vector<uint8> PushResultsAbout(Player const* sharer, Player const* member)
{
    std::vector<uint8> results;
    for (CapturedPacket const& captured : QuestStatusResultsCapture::Sent)
    {
        if (captured.Packet.GetOpcode() != MSG_QUEST_PUSH_RESULT || captured.Session != sharer->GetSession())
            continue;

        WorldPacket packet(captured.Packet);
        ObjectGuid guid;
        uint8 result = 0;
        packet >> guid >> result;
        EXPECT_EQ(packet.rpos(), packet.size());
        if (guid == member->GetGUID())
            results.push_back(result);
    }
    return results;
}

class QuestStatusResultsTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        QuestStatusResultsCapture::EnsureRegistered();

        // The Quest constructor reads world config: build them once the world mock is in place
        SharedQuest = std::make_unique<TestQuest>(SHARED_QUEST_ID, QUEST_FLAGS_SHARABLE, 0);
        DailyQuest = std::make_unique<TestQuest>(DAILY_QUEST_ID, QUEST_FLAGS_DAILY, QUEST_SPECIAL_FLAGS_REPEATABLE);
        sObjectMgr->AddQuestTemplateForTest(SharedQuest.get());

        QuestStatusResultsCapture::Sent.clear();
        QuestStatusResultsCapture::Capturing = true;
    }

    void TearDown() override
    {
        QuestStatusResultsCapture::Capturing = false;
        QuestStatusResultsCapture::Sent.clear();
        sObjectMgr->RemoveQuestTemplateForTest(SHARED_QUEST_ID);
        SharedQuest.reset();
        DailyQuest.reset();

        IntegrationTestFixture::TearDown();
    }

    std::unique_ptr<TestQuest> SharedQuest; // non-repeatable, sharable
    std::unique_ptr<TestQuest> DailyQuest;
};
}

// The client shows reason 7 as "You have completed that quest."
TEST_F(QuestStatusResultsTest, RewardedQuestSendsAlreadyDone)
{
    TestPlayer* player = CreateTestPlayer(9481, "QuestRewarded");
    player->SetRewardedQuest(SHARED_QUEST_ID);
    ASSERT_EQ(player->GetQuestStatus(SHARED_QUEST_ID), QUEST_STATUS_REWARDED);

    EXPECT_FALSE(player->SatisfyQuestStatus(SharedQuest.get(), true));

    EXPECT_EQ(InvalidReasonsSentTo(player), std::vector<uint32>{ INVALIDREASON_QUEST_ALREADY_DONE });
}

TEST_F(QuestStatusResultsTest, QuestInLogSendsAlreadyOn)
{
    TestPlayer* player = CreateTestPlayer(9482, "QuestInLog");
    PutQuestInLog(player, SHARED_QUEST_ID);

    EXPECT_FALSE(player->SatisfyQuestStatus(SharedQuest.get(), true));

    EXPECT_EQ(InvalidReasonsSentTo(player), std::vector<uint32>{ INVALIDREASON_QUEST_ALREADY_ON });
}

TEST_F(QuestStatusResultsTest, RewardedQuestWithoutMsgSendsNothing)
{
    TestPlayer* player = CreateTestPlayer(9483, "QuestSilent");
    player->SetRewardedQuest(SHARED_QUEST_ID);

    EXPECT_FALSE(player->SatisfyQuestStatus(SharedQuest.get(), false));

    EXPECT_TRUE(QuestStatusResultsCapture::Sent.empty());
}

// The client shows reason 29 as "You have completed that daily quest today."
TEST_F(QuestStatusResultsTest, DailyDoneTodaySendsCompletedToday)
{
    TestPlayer* player = CreateTestPlayer(9484, "DailyDone");
    player->SetUInt32Value(PLAYER_FIELD_DAILY_QUESTS_1, DAILY_QUEST_ID);

    EXPECT_FALSE(player->SatisfyQuestDay(DailyQuest.get(), true));

    EXPECT_EQ(InvalidReasonsSentTo(player), std::vector<uint32>{ INVALIDREASON_DAILY_QUEST_COMPLETED_TODAY });
}

TEST_F(QuestStatusResultsTest, DailyDoneTodayWithoutMsgSendsNothing)
{
    TestPlayer* player = CreateTestPlayer(9485, "DailySilent");
    player->SetUInt32Value(PLAYER_FIELD_DAILY_QUESTS_1, DAILY_QUEST_ID);

    EXPECT_FALSE(player->SatisfyQuestDay(DailyQuest.get(), false));

    EXPECT_TRUE(QuestStatusResultsCapture::Sent.empty());
}

TEST_F(QuestStatusResultsTest, DailyLimitReachedStillSendsQuestsRemaining)
{
    TestPlayer* player = CreateTestPlayer(9486, "DailyFull");
    for (uint32 i = 0; i < PLAYER_MAX_DAILY_QUESTS; ++i)
        player->SetUInt32Value(PLAYER_FIELD_DAILY_QUESTS_1 + i, DAILY_QUEST_ID + 1 + i);

    EXPECT_FALSE(player->SatisfyQuestDay(DailyQuest.get(), true));

    EXPECT_EQ(InvalidReasonsSentTo(player), std::vector<uint32>{ INVALIDREASON_DAILY_QUESTS_REMAINING });
}

// The client shows push result 7 as "<name> has completed that quest" and 6 as "<name> is already on that quest"
TEST_F(QuestStatusResultsTest, PushToMemberWhoTurnedQuestInSendsFinishQuest)
{
    Group group;
    TestPlayer* sharer = CreateTestPlayer(9487, "QuestSharer");
    TestPlayer* rewarded = CreateTestPlayer(9488, "QuestDoneMember");
    TestPlayer* onQuest = CreateTestPlayer(9489, "QuestOnMember");

    PutQuestInLog(sharer, SHARED_QUEST_ID);
    rewarded->SetRewardedQuest(SHARED_QUEST_ID);
    PutQuestInLog(onQuest, SHARED_QUEST_ID);
    sharer->SetGroup(&group, 0);
    rewarded->SetGroup(&group, 0);
    onQuest->SetGroup(&group, 0);

    WorldPacket data(CMSG_PUSHQUESTTOPARTY, 4);
    data << SHARED_QUEST_ID;
    WorldPackets::Quest::PushQuestToParty packet(std::move(data));
    packet.Read();
    sharer->GetSession()->HandlePushQuestToParty(packet);

    EXPECT_EQ(PushResultsAbout(sharer, rewarded), std::vector<uint8>{ QUEST_PARTY_MSG_FINISH_QUEST });
    EXPECT_EQ(PushResultsAbout(sharer, onQuest), std::vector<uint8>{ QUEST_PARTY_MSG_HAVE_QUEST });
    EXPECT_TRUE(InvalidReasonsSentTo(rewarded).empty());
    EXPECT_TRUE(InvalidReasonsSentTo(onQuest).empty());
}
