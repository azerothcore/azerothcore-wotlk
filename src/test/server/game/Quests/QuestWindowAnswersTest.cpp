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
#include "GossipDef.h"
#include "Group.h"
#include "MovementGenerator.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Opcodes.h"
#include "PassiveAI.h"
#include "QuestDef.h"
#include "QuestPackets.h"
#include "ScriptDefines/ServerScript.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include "gtest/gtest.h"
#include <memory>
#include <string>
#include <vector>

namespace
{
// quest_template columns the Quest constructor reads
constexpr std::size_t QUEST_TEMPLATE_FIELDS = 104;
constexpr uint32 PLAIN_QUEST_ID = 99161;
constexpr uint32 TIMED_QUEST_ID = 99162;
constexpr uint32 ESCORT_QUEST_ID = 99163;
constexpr uint32 OTHER_ESCORT_QUEST_ID = 99164;
constexpr uint32 AUTO_ACCEPT_SHARABLE_QUEST_ID = 99165;
constexpr uint32 NPC_ENTRY = 900916;

class TestQuest : public Quest
{
public:
    TestQuest(uint32 id, uint32 flags, uint32 specialFlags = 0) : Quest(EmptyFields().data())
    {
        Id = id;
        Method = 2;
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

struct CapturedPacket
{
    WorldSession* Session;
    WorldPacket Packet;
};

class QuestWindowCapture : public ServerScript
{
public:
    QuestWindowCapture() : ServerScript("QuestWindowCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (Capturing)
            Sent.push_back(CapturedPacket{ session, packet });
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new QuestWindowCapture();
    }

    inline static QuestWindowCapture* Instance = nullptr;
    inline static bool Capturing = false;
    inline static std::vector<CapturedPacket> Sent;
};

std::vector<WorldPacket> SentTo(Player const* player, uint16 opcode)
{
    std::vector<WorldPacket> packets;
    for (CapturedPacket const& captured : QuestWindowCapture::Sent)
        if (captured.Session == player->GetSession() && captured.Packet.GetOpcode() == opcode)
            packets.push_back(captured.Packet);
    return packets;
}

class QuestWindowAnswersTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        QuestWindowCapture::EnsureRegistered();
        if (!sMovementGeneratorRegistry->HasItem(IDLE_MOTION_TYPE))
            (new IdleMovementFactory())->RegisterSelf();

        // The Quest constructor reads world config: build them once the world mock is in place
        AddTestQuest(PLAIN_QUEST_ID, QUEST_FLAGS_SHARABLE);
        AddTestQuest(TIMED_QUEST_ID, 0, QUEST_SPECIAL_FLAGS_TIMED);
        AddTestQuest(ESCORT_QUEST_ID, QUEST_FLAGS_PARTY_ACCEPT, QUEST_SPECIAL_FLAGS_EXPLORATION_OR_EVENT);
        AddTestQuest(OTHER_ESCORT_QUEST_ID, QUEST_FLAGS_PARTY_ACCEPT, QUEST_SPECIAL_FLAGS_EXPLORATION_OR_EVENT);
        AddTestQuest(AUTO_ACCEPT_SHARABLE_QUEST_ID, QUEST_FLAGS_SHARABLE | QUEST_FLAGS_AUTO_ACCEPT);

        QuestWindowCapture::Sent.clear();
        QuestWindowCapture::Capturing = true;
    }

    void TearDown() override
    {
        QuestWindowCapture::Capturing = false;
        QuestWindowCapture::Sent.clear();
        for (TestPlayer* player : Players)
            ObjectAccessor::RemoveObject<Player>(player);
        if (Npc)
            GetTestMap()->GetObjectsStore().Remove<Creature>(Npc->GetGUID());
        sObjectMgr->GetCreatureQuestRelationMap()->erase(NPC_ENTRY);
        for (auto const& quest : Quests)
            sObjectMgr->RemoveQuestTemplateForTest(quest->GetQuestId());
        Quests.clear();

        IntegrationTestFixture::TearDown();
    }

    void AddTestQuest(uint32 id, uint32 flags, uint32 specialFlags = 0)
    {
        Quests.push_back(std::make_unique<TestQuest>(id, flags, specialFlags));
        sObjectMgr->AddQuestTemplateForTest(Quests.back().get());
    }

    TestPlayer* CreateQuestPlayer(ObjectGuid::LowType guidLow, std::string const& name)
    {
        TestPlayer* player = CreateTestPlayer(guidLow, name);
        player->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
        ObjectAccessor::AddObject<Player>(player);
        Players.push_back(player);
        return player;
    }

    void CreateQuestNpc()
    {
        Npc = CreateTestCreature(9169, NPC_ENTRY, TEST_FACTION_HOSTILE_TO_MONSTERS);
        Npc->SetEntry(NPC_ENTRY);
        Npc->SetNpcFlag(UNIT_NPC_FLAG_QUESTGIVER);
        Npc->AIM_Initialize(new NullCreatureAI(Npc));
        GetTestMap()->GetObjectsStore().Insert<Creature>(Npc->GetGUID(), Npc);
    }

    static void PutQuestInLog(Player* player, uint32 questId, QuestStatus questStatus, uint32 timer = 0)
    {
        QuestStatusData status;
        status.Status = questStatus;
        status.Timer = timer;
        player->getQuestStatusMap()[questId] = status;
    }

    static void AcceptQuest(Player* player, ObjectGuid questGiver, uint32 questId)
    {
        WorldPacket packet(CMSG_QUESTGIVER_ACCEPT_QUEST, 16);
        packet << questGiver << questId << uint32(0);
        player->GetSession()->HandleQuestgiverAcceptQuestOpcode(packet);
    }

    static void ShareQuest(Player* sharer, uint32 questId)
    {
        WorldPacket data(CMSG_PUSHQUESTTOPARTY, 4);
        data << questId;
        WorldPackets::Quest::PushQuestToParty packet(std::move(data));
        packet.Read();
        sharer->GetSession()->HandlePushQuestToParty(packet);
    }

    static void DeclineSharedQuest(Player* player, ObjectGuid sharer, uint32 questId)
    {
        WorldPacket data(MSG_QUEST_PUSH_RESULT, 13);
        data << sharer << questId << uint8(QUEST_PARTY_MSG_DECLINE_QUEST);
        WorldPackets::Quest::QuestPushResultClient packet(std::move(data));
        packet.Read();
        player->GetSession()->HandleQuestPushResult(packet);
    }

    static void ConfirmAccept(Player* player, uint32 questId)
    {
        WorldPacket data(CMSG_QUEST_CONFIRM_ACCEPT, 4);
        data << questId;
        WorldPackets::Quest::QuestConfirmAcceptClient packet(std::move(data));
        packet.Read();
        player->GetSession()->HandleQuestConfirmAccept(packet);
    }

    std::vector<std::unique_ptr<TestQuest>> Quests;
    std::vector<TestPlayer*> Players;
    TestCreature* Npc = nullptr;
};
}

// SMSG_QUESTGIVER_QUEST_FAILED closes the quest window of the client, it is only for a refused accept or turn-in
TEST_F(QuestWindowAnswersTest, FailedQuestSendsQuestUpdateFailed)
{
    TestPlayer* player = CreateQuestPlayer(9161, "QuestFailing");
    PutQuestInLog(player, PLAIN_QUEST_ID, QUEST_STATUS_INCOMPLETE);

    player->FailQuest(PLAIN_QUEST_ID);

    EXPECT_EQ(player->GetQuestStatus(PLAIN_QUEST_ID), QUEST_STATUS_FAILED);
    EXPECT_TRUE(SentTo(player, SMSG_QUESTGIVER_QUEST_FAILED).empty());
    std::vector<WorldPacket> failed = SentTo(player, SMSG_QUESTUPDATE_FAILED);
    ASSERT_EQ(failed.size(), 1u);
    ASSERT_EQ(failed[0].size(), 4u);
    EXPECT_EQ(failed[0].read<uint32>(), PLAIN_QUEST_ID);
}

TEST_F(QuestWindowAnswersTest, TimedQuestSendsFailedTimerOnlyWhenTimeRanOut)
{
    TestPlayer* early = CreateQuestPlayer(9162, "TimeLeft");
    TestPlayer* late = CreateQuestPlayer(9163, "TimeRanOut");
    PutQuestInLog(early, TIMED_QUEST_ID, QUEST_STATUS_INCOMPLETE, 270 * IN_MILLISECONDS);
    PutQuestInLog(late, TIMED_QUEST_ID, QUEST_STATUS_INCOMPLETE);

    early->FailQuest(TIMED_QUEST_ID);
    late->FailQuest(TIMED_QUEST_ID);

    EXPECT_EQ(SentTo(early, SMSG_QUESTUPDATE_FAILED).size(), 1u);
    EXPECT_TRUE(SentTo(early, SMSG_QUESTUPDATE_FAILEDTIMER).empty());
    EXPECT_TRUE(SentTo(late, SMSG_QUESTUPDATE_FAILED).empty());
    EXPECT_EQ(SentTo(late, SMSG_QUESTUPDATE_FAILEDTIMER).size(), 1u);
}

// The client sends nothing when the player declines or ignores the popup of an escort quest
TEST_F(QuestWindowAnswersTest, IgnoredEscortPopupDoesNotBlockQuestSharing)
{
    Group group;
    TestPlayer* starter = CreateQuestPlayer(9164, "EscortStarter");
    TestPlayer* member = CreateQuestPlayer(9165, "PopupIgnored");
    starter->SetGroup(&group, 0);
    member->SetGroup(&group, 0);
    CreateQuestNpc();
    sObjectMgr->GetCreatureQuestRelationMap()->insert({ NPC_ENTRY, ESCORT_QUEST_ID });

    AcceptQuest(starter, Npc->GetGUID(), ESCORT_QUEST_ID);
    ASSERT_EQ(SentTo(member, SMSG_QUEST_CONFIRM_ACCEPT).size(), 1u);

    PutQuestInLog(starter, PLAIN_QUEST_ID, QUEST_STATUS_INCOMPLETE);
    ShareQuest(starter, PLAIN_QUEST_ID);

    std::vector<WorldPacket> results = SentTo(starter, MSG_QUEST_PUSH_RESULT);
    ASSERT_EQ(results.size(), 1u);
    EXPECT_EQ(results[0].read<ObjectGuid>(), member->GetGUID());
    EXPECT_EQ(results[0].read<uint8>(), QUEST_PARTY_MSG_SHARING_QUEST);
}

TEST_F(QuestWindowAnswersTest, EscortPopupIsForTheOfferedQuest)
{
    Group group;
    TestPlayer* starter = CreateQuestPlayer(9166, "EscortStarter");
    TestPlayer* member = CreateQuestPlayer(9167, "PopupAccepted");
    starter->SetGroup(&group, 0);
    member->SetGroup(&group, 0);
    CreateQuestNpc();
    sObjectMgr->GetCreatureQuestRelationMap()->insert({ NPC_ENTRY, ESCORT_QUEST_ID });

    AcceptQuest(starter, Npc->GetGUID(), ESCORT_QUEST_ID);
    ConfirmAccept(member, OTHER_ESCORT_QUEST_ID);
    ConfirmAccept(member, ESCORT_QUEST_ID);

    EXPECT_EQ(member->GetQuestStatus(OTHER_ESCORT_QUEST_ID), QUEST_STATUS_NONE);
    EXPECT_EQ(member->GetQuestStatus(ESCORT_QUEST_ID), QUEST_STATUS_INCOMPLETE);
}

// The client accepts a quest offered by a spell with the player's own guid
TEST_F(QuestWindowAnswersTest, QuestOfferedBySpellCanBeAccepted)
{
    TestPlayer* player = CreateQuestPlayer(9168, "SpellQuest");

    AcceptQuest(player, player->GetGUID(), ESCORT_QUEST_ID);
    EXPECT_EQ(player->GetQuestStatus(ESCORT_QUEST_ID), QUEST_STATUS_NONE);

    player->SetQuestOffer(player->GetGUID(), ESCORT_QUEST_ID);
    AcceptQuest(player, player->GetGUID(), ESCORT_QUEST_ID);
    EXPECT_EQ(player->GetQuestStatus(ESCORT_QUEST_ID), QUEST_STATUS_INCOMPLETE);
}

// The client accepts a quest with the second guid of the window if there is one
TEST_F(QuestWindowAnswersTest, OnlySharedQuestWindowNamesSharer)
{
    Group group;
    TestPlayer* sharer = CreateQuestPlayer(9172, "QuestSharer");
    TestPlayer* member = CreateQuestPlayer(9173, "SharedBefore");
    sharer->SetGroup(&group, 0);
    member->SetGroup(&group, 0);
    CreateQuestNpc();
    PutQuestInLog(sharer, PLAIN_QUEST_ID, QUEST_STATUS_INCOMPLETE);
    Quest const* quest = sObjectMgr->GetQuestTemplate(PLAIN_QUEST_ID);

    ShareQuest(sharer, PLAIN_QUEST_ID);
    member->PlayerTalkClass->SendQuestGiverQuestDetails(quest, Npc->GetGUID(), true);
    member->PlayerTalkClass->SendQuestGiverQuestDetails(quest, member->GetGUID(), true); // offered by a spell

    std::vector<WorldPacket> windows = SentTo(member, SMSG_QUESTGIVER_QUEST_DETAILS);
    ASSERT_EQ(windows.size(), 3u);
    EXPECT_EQ(windows[0].read<ObjectGuid>(), member->GetGUID());
    EXPECT_EQ(windows[0].read<ObjectGuid>(), sharer->GetGUID());
    EXPECT_EQ(windows[1].read<ObjectGuid>(), Npc->GetGUID());
    EXPECT_EQ(windows[1].read<ObjectGuid>(), ObjectGuid::Empty);
    EXPECT_EQ(windows[2].read<ObjectGuid>(), member->GetGUID());
    EXPECT_EQ(windows[2].read<ObjectGuid>(), ObjectGuid::Empty);
}

TEST_F(QuestWindowAnswersTest, DeclinedShareEndsWhenSharerIsGone)
{
    TestPlayer* player = CreateQuestPlayer(9174, "SharerGone");
    ObjectGuid const sharer = ObjectGuid::Create<HighGuid::Player>(9175);
    player->SetDivider(sharer);

    DeclineSharedQuest(player, sharer, PLAIN_QUEST_ID);

    EXPECT_EQ(player->GetDivider(), ObjectGuid::Empty);
}

TEST_F(QuestWindowAnswersTest, NpcQuestIsNotReportedToSharer)
{
    TestPlayer* sharer = CreateQuestPlayer(9176, "QuestSharer");
    TestPlayer* player = CreateQuestPlayer(9177, "TakesNpcQuest");
    CreateQuestNpc();
    sObjectMgr->GetCreatureQuestRelationMap()->insert({ NPC_ENTRY, PLAIN_QUEST_ID });
    player->SetDivider(sharer->GetGUID());

    AcceptQuest(player, Npc->GetGUID(), PLAIN_QUEST_ID);

    EXPECT_EQ(player->GetQuestStatus(PLAIN_QUEST_ID), QUEST_STATUS_COMPLETE); // it has no objectives
    EXPECT_TRUE(SentTo(sharer, MSG_QUEST_PUSH_RESULT).empty());
    EXPECT_EQ(player->GetDivider(), ObjectGuid::Empty);
}

TEST_F(QuestWindowAnswersTest, RefusedAcceptEndsSharedQuest)
{
    TestPlayer* sharer = CreateQuestPlayer(9178, "QuestSharer");
    TestPlayer* player = CreateQuestPlayer(9179, "DeadPlayer");
    PutQuestInLog(sharer, PLAIN_QUEST_ID, QUEST_STATUS_INCOMPLETE);
    player->SetDivider(sharer->GetGUID());
    player->setDeathState(DeathState::Corpse);

    AcceptQuest(player, sharer->GetGUID(), PLAIN_QUEST_ID);

    EXPECT_EQ(player->GetQuestStatus(PLAIN_QUEST_ID), QUEST_STATUS_NONE);
    EXPECT_EQ(player->GetDivider(), ObjectGuid::Empty);
}

TEST_F(QuestWindowAnswersTest, FullQuestLogIsNotReportedAsAccepted)
{
    TestPlayer* sharer = CreateQuestPlayer(9180, "QuestSharer");
    TestPlayer* player = CreateQuestPlayer(9181, "FullQuestLog");
    PutQuestInLog(sharer, PLAIN_QUEST_ID, QUEST_STATUS_INCOMPLETE);
    player->SetDivider(sharer->GetGUID());
    for (uint16 slot = 0; slot < MAX_QUEST_LOG_SIZE; ++slot)
        player->SetQuestSlot(slot, TIMED_QUEST_ID);

    AcceptQuest(player, sharer->GetGUID(), PLAIN_QUEST_ID);

    EXPECT_EQ(player->GetQuestStatus(PLAIN_QUEST_ID), QUEST_STATUS_NONE);
    EXPECT_TRUE(SentTo(sharer, MSG_QUEST_PUSH_RESULT).empty());
}

TEST_F(QuestWindowAnswersTest, NpcQuestEndsOnlyItsOwnOffer)
{
    TestPlayer* starter = CreateQuestPlayer(9182, "EscortStarter");
    TestPlayer* player = CreateQuestPlayer(9183, "TakesNpcQuest");
    CreateQuestNpc();
    sObjectMgr->GetCreatureQuestRelationMap()->insert({ NPC_ENTRY, PLAIN_QUEST_ID });
    sObjectMgr->GetCreatureQuestRelationMap()->insert({ NPC_ENTRY, ESCORT_QUEST_ID });
    player->SetQuestOffer(starter->GetGUID(), ESCORT_QUEST_ID);

    AcceptQuest(player, Npc->GetGUID(), PLAIN_QUEST_ID);
    EXPECT_EQ(player->GetQuestOfferer(ESCORT_QUEST_ID), starter->GetGUID());

    AcceptQuest(player, Npc->GetGUID(), ESCORT_QUEST_ID);
    EXPECT_EQ(player->GetQuestOfferer(ESCORT_QUEST_ID), ObjectGuid::Empty);
}

TEST_F(QuestWindowAnswersTest, RefusedEscortPopupEndsOffer)
{
    TestPlayer* starter = CreateQuestPlayer(9184, "EscortStarter");
    TestPlayer* player = CreateQuestPlayer(9185, "LeftTheGroup");
    player->SetQuestOffer(starter->GetGUID(), ESCORT_QUEST_ID);

    ConfirmAccept(player, ESCORT_QUEST_ID);

    EXPECT_EQ(player->GetQuestStatus(ESCORT_QUEST_ID), QUEST_STATUS_NONE);
    EXPECT_EQ(player->GetQuestOfferer(ESCORT_QUEST_ID), ObjectGuid::Empty);
}

TEST_F(QuestWindowAnswersTest, LeavingWorldClearsPendingQuestShare)
{
    Group group;
    TestPlayer* sharer = CreateQuestPlayer(9186, "MapChangeSharer");
    TestPlayer* member = CreateQuestPlayer(9187, "MapChangeReceiver");
    sharer->SetGroup(&group, 0);
    member->SetGroup(&group, 0);
    PutQuestInLog(sharer, PLAIN_QUEST_ID, QUEST_STATUS_INCOMPLETE);

    ShareQuest(sharer, PLAIN_QUEST_ID);
    ASSERT_EQ(member->GetDivider(), sharer->GetGUID());

    member->Player::RemoveFromWorld();
    EXPECT_EQ(member->GetDivider(), ObjectGuid::Empty);
    member->AddToWorld();

    QuestWindowCapture::Sent.clear();
    ShareQuest(sharer, PLAIN_QUEST_ID);

    std::vector<WorldPacket> results = SentTo(sharer, MSG_QUEST_PUSH_RESULT);
    ASSERT_EQ(results.size(), 1u);
    EXPECT_EQ(results[0].read<ObjectGuid>(), member->GetGUID());
    EXPECT_EQ(results[0].read<uint8>(), QUEST_PARTY_MSG_SHARING_QUEST);
    EXPECT_EQ(SentTo(member, SMSG_QUESTGIVER_QUEST_DETAILS).size(), 1u);
}

TEST_F(QuestWindowAnswersTest, SharedAutoAcceptQuestReportsAcceptedAndIgnoresWindowClose)
{
    Group group;
    TestPlayer* sharer = CreateQuestPlayer(9188, "AutoAcceptSharer");
    TestPlayer* member = CreateQuestPlayer(9189, "AutoAcceptReceiver");
    sharer->SetGroup(&group, 0);
    member->SetGroup(&group, 0);
    PutQuestInLog(sharer, AUTO_ACCEPT_SHARABLE_QUEST_ID, QUEST_STATUS_INCOMPLETE);

    ShareQuest(sharer, AUTO_ACCEPT_SHARABLE_QUEST_ID);

    EXPECT_EQ(member->GetQuestStatus(AUTO_ACCEPT_SHARABLE_QUEST_ID), QUEST_STATUS_COMPLETE);
    EXPECT_EQ(member->GetDivider(), ObjectGuid::Empty);

    std::size_t detailsIdx = QuestWindowCapture::Sent.size();
    std::size_t acceptIdx = QuestWindowCapture::Sent.size();
    for (std::size_t i = 0; i < QuestWindowCapture::Sent.size(); ++i)
    {
        CapturedPacket const& captured = QuestWindowCapture::Sent[i];
        if (captured.Session == member->GetSession()
            && captured.Packet.GetOpcode() == SMSG_QUESTGIVER_QUEST_DETAILS)
            detailsIdx = i;
        else if (captured.Session == sharer->GetSession()
                 && captured.Packet.GetOpcode() == MSG_QUEST_PUSH_RESULT
                 && captured.Packet.read<uint8>(sizeof(ObjectGuid)) == QUEST_PARTY_MSG_ACCEPT_QUEST)
            acceptIdx = i;
    }

    ASSERT_LT(detailsIdx, QuestWindowCapture::Sent.size());
    ASSERT_LT(acceptIdx, QuestWindowCapture::Sent.size());
    EXPECT_LT(detailsIdx, acceptIdx);

    std::vector<WorldPacket> results = SentTo(sharer, MSG_QUEST_PUSH_RESULT);
    ASSERT_EQ(results.size(), 2u);
    EXPECT_EQ(results[0].read<ObjectGuid>(), member->GetGUID());
    EXPECT_EQ(results[0].read<uint8>(), QUEST_PARTY_MSG_SHARING_QUEST);
    EXPECT_EQ(results[1].read<ObjectGuid>(), member->GetGUID());
    EXPECT_EQ(results[1].read<uint8>(), QUEST_PARTY_MSG_ACCEPT_QUEST);

    QuestWindowCapture::Sent.clear();
    DeclineSharedQuest(member, sharer->GetGUID(), AUTO_ACCEPT_SHARABLE_QUEST_ID);
    EXPECT_TRUE(SentTo(sharer, MSG_QUEST_PUSH_RESULT).empty());
    EXPECT_EQ(member->GetQuestStatus(AUTO_ACCEPT_SHARABLE_QUEST_ID), QUEST_STATUS_COMPLETE);
}
