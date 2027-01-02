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
#include "Item.h"
#include "ItemTemplate.h"
#include "MovementGenerator.h"
#include "ObjectAccessor.h"
#include "ObjectGuid.h"
#include "ObjectMgr.h"
#include "Opcodes.h"
#include "PassiveAI.h"
#include "Player.h"
#include "PlayerMovementMgr.h"
#include "QuestDef.h"
#include "QuestPackets.h"
#include "ScriptDefines/PlayerScript.h"
#include "ScriptDefines/ServerScript.h"
#include "UnitDefines.h"
#include "WorldConfig.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include "gtest/gtest.h"
#include <cstddef>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace
{
constexpr uint32 SHARABLE_QUEST_ID = 99171, AUTO_ACCEPT_QUEST_ID = 99172;
constexpr uint32 ITEM_START_QUEST_ID = 99173, AUTO_COMPLETE_QUEST_ID = 99174;
constexpr uint32 OBJECTIVE_QUEST_ID = 99175;
constexpr uint32 STARTER_NPC_ENTRY = 900917, ENDER_NPC_ENTRY = 900918;
constexpr uint32 STARTER_ITEM_ID = 905101, QUEST_REWARD_MONEY = 100;

class TestQuest : public Quest
{
public:
    TestQuest(uint32 id, uint32 m, uint32 f, uint32 sf = 0, uint32 minL = 0, uint32 maxL = 0, int32 rew = 0)
        : Quest(EmptyFields())
    {
        Id = id; Method = m; Flags = f; SpecialFlags = sf; MinLevel = minL; MaxLevel = maxL; RewardMoney = rew;
    }
private:
    static ::Field* EmptyFields() { static std::vector<::Field> f(104); return f.data(); }
};
class QuestWindowCapture : public ServerScript
{
public:
    QuestWindowCapture() : ServerScript("QuestWindowCapture", { SERVERHOOK_ON_PACKET_SENT }) { }
    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        uint16 const opcode = packet.GetOpcode();
        if (Session && session == Session && (opcode == SMSG_QUESTGIVER_QUEST_DETAILS
            || opcode == SMSG_QUESTGIVER_REQUEST_ITEMS || opcode == SMSG_QUESTGIVER_OFFER_REWARD))
            ++Count;

        if (Session && session == Session && opcode == SMSG_QUESTGIVER_QUEST_INVALID)
        {
            WorldPacket copy(packet);
            RefusalReasons.push_back(copy.read<uint32>());
        }
    }
    inline static QuestWindowCapture* Instance = nullptr;
    inline static WorldSession* Session = nullptr;
    inline static uint32 Count = 0;
    inline static std::vector<uint32> RefusalReasons;
};

class BeforeQuestCompleteRefuser : public PlayerScript
{
public:
    BeforeQuestCompleteRefuser()
        : PlayerScript("QuestGiverChecksBeforeQuestCompleteRefuser", { PLAYERHOOK_ON_BEFORE_QUEST_COMPLETE }) { }

    bool OnPlayerBeforeQuestComplete(Player* /*player*/, uint32 questId) override
    {
        return questId != RefusedQuestId;
    }

    inline static BeforeQuestCompleteRefuser* Instance = nullptr;
    inline static uint32 RefusedQuestId = 0;
};

class QuestGiverChecksTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        if (!QuestWindowCapture::Instance)
            QuestWindowCapture::Instance = new QuestWindowCapture();

        if (!BeforeQuestCompleteRefuser::Instance)
            BeforeQuestCompleteRefuser::Instance = new BeforeQuestCompleteRefuser();

        if (!sMovementGeneratorRegistry->HasItem(IDLE_MOTION_TYPE))
            (new IdleMovementFactory())->RegisterSelf();

        ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_QUEST_HIGH_LEVEL_HIDE_DIFF)).WillByDefault(Return(7));
        AddQuest(SHARABLE_QUEST_ID, 2, QUEST_FLAGS_SHARABLE);
        AddQuest(AUTO_ACCEPT_QUEST_ID, 2, QUEST_FLAGS_AUTO_ACCEPT, QUEST_SPECIAL_FLAGS_AUTO_ACCEPT);
        AddQuest(ITEM_START_QUEST_ID, 2, 0);
        AddQuest(AUTO_COMPLETE_QUEST_ID, 0, QUEST_FLAGS_AUTOCOMPLETE,
            QUEST_SPECIAL_FLAGS_REPEATABLE, 20, 25, QUEST_REWARD_MONEY);
        AddQuest(OBJECTIVE_QUEST_ID, 2, 0, QUEST_SPECIAL_FLAGS_EXPLORATION_OR_EVENT);

        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        OldTemplateSize = templates->size();
        if (templates->size() <= STARTER_ITEM_ID)
            templates->resize(STARTER_ITEM_ID + 1);

        StarterItem = ItemTemplate{};
        StarterItem.ItemId = STARTER_ITEM_ID; StarterItem.Class = ITEM_CLASS_MISC; StarterItem.Stackable = 1;
        StarterItem.AllowableClass = -1; StarterItem.AllowableRace = -1; StarterItem.StartQuest = ITEM_START_QUEST_ID;
        (*templates)[STARTER_ITEM_ID] = &StarterItem;
        QuestWindowCapture::Session = nullptr;
        QuestWindowCapture::Count = 0;
        QuestWindowCapture::RefusalReasons.clear();
        BeforeQuestCompleteRefuser::RefusedQuestId = 0;
    }

    void TearDown() override
    {
        QuestWindowCapture::Session = nullptr;
        QuestWindowCapture::Count = 0;
        BeforeQuestCompleteRefuser::RefusedQuestId = 0;
        for (TestPlayer* player : Players)
            ObjectAccessor::RemoveObject<Player>(player);
        for (TestCreature* npc : Npcs)
            GetTestMap()->GetObjectsStore().Remove<Creature>(npc->GetGUID());
        sObjectMgr->GetCreatureQuestRelationMap()->erase(STARTER_NPC_ENTRY);
        sObjectMgr->GetCreatureQuestInvolvedRelationMap()->erase(ENDER_NPC_ENTRY);
        for (auto const& quest : Quests)
            sObjectMgr->RemoveQuestTemplateForTest(quest->GetQuestId());
        Quests.clear();
        IntegrationTestFixture::TearDown();
        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        (*templates)[STARTER_ITEM_ID] = nullptr;
        templates->resize(OldTemplateSize);
    }

    void AddQuest(uint32 id, uint32 m, uint32 f, uint32 sf = 0, uint32 minL = 0, uint32 maxL = 0, int32 rew = 0)
    {
        Quests.push_back(std::make_unique<TestQuest>(id, m, f, sf, minL, maxL, rew));
        sObjectMgr->AddQuestTemplateForTest(Quests.back().get());
    }

    TestPlayer* MakePlayer(ObjectGuid::LowType guidLow, std::string const& name, uint8 level = 80)
    {
        TestPlayer* p = CreateTestPlayer(guidLow, name);
        p->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
        p->SetLevel(level);
        p->GetMovementMgr().SetSemaphoreTeleportFar(1); // RewardQuest saves the player: a teleport delays it
        ObjectAccessor::AddObject<Player>(p);
        Players.push_back(p);
        return p;
    }

    TestCreature* MakeNpc(ObjectGuid::LowType guidLow, uint32 entry)
    {
        TestCreature* n = CreateTestCreature(guidLow, entry, TEST_FACTION_HOSTILE_TO_MONSTERS);
        n->SetEntry(entry);
        n->SetNpcFlag(UNIT_NPC_FLAG_QUESTGIVER);
        n->AIM_Initialize(new NullCreatureAI(n));
        GetTestMap()->GetObjectsStore().Insert<Creature>(n->GetGUID(), n);
        Npcs.push_back(n);
        return n;
    }

    static void Handle(Player* p, void (WorldSession::*fn)(WorldPacket&), ObjectGuid g, uint32 q, bool u8 = false)
    {
        WorldPacket d(0, 16);
        d << g << q;
        if (u8)
            d << uint8(1);
        else
            d << uint32(0);

        (p->GetSession()->*fn)(d);
    }

    std::vector<std::unique_ptr<TestQuest>> Quests;
    std::vector<TestPlayer*> Players;
    std::vector<TestCreature*> Npcs;
    ItemTemplate StarterItem{};
    std::size_t OldTemplateSize = 0;
};
}
// A shared quest can be accepted only from the player who offered it
TEST_F(QuestGiverChecksTest, SharedQuestAcceptRequiresPendingOffer)
{
    TestPlayer* sharer = MakePlayer(9171, "QuestSharer");
    TestPlayer* other = MakePlayer(9172, "OtherSharer");
    TestPlayer* receiver = MakePlayer(9173, "QuestReceiver");
    sharer->getQuestStatusMap()[SHARABLE_QUEST_ID].Status = QUEST_STATUS_INCOMPLETE;
    other->getQuestStatusMap()[SHARABLE_QUEST_ID].Status = QUEST_STATUS_INCOMPLETE;
    constexpr auto accept = &WorldSession::HandleQuestgiverAcceptQuestOpcode;
    Handle(receiver, accept, sharer->GetGUID(), SHARABLE_QUEST_ID);
    EXPECT_EQ(receiver->GetQuestStatus(SHARABLE_QUEST_ID), QUEST_STATUS_NONE);
    receiver->SetDivider(other->GetGUID());
    Handle(receiver, accept, sharer->GetGUID(), SHARABLE_QUEST_ID);
    EXPECT_EQ(receiver->GetQuestStatus(SHARABLE_QUEST_ID), QUEST_STATUS_NONE);

    Group group;
    sharer->SetGroup(&group, 0);
    receiver->SetGroup(&group, 0);
    WorldPacket data(CMSG_PUSHQUESTTOPARTY, 4);
    data << SHARABLE_QUEST_ID;
    WorldPackets::Quest::PushQuestToParty push(std::move(data));
    push.Read();
    sharer->GetSession()->HandlePushQuestToParty(push);
    Handle(receiver, accept, sharer->GetGUID(), SHARABLE_QUEST_ID);
    EXPECT_EQ(receiver->GetQuestStatus(SHARABLE_QUEST_ID), QUEST_STATUS_COMPLETE);
}
// Querying a quest checks interaction with the quest giver and starts auto-accept quests only from a starter
TEST_F(QuestGiverChecksTest, QuestQueryChecksQuestGiverInteraction)
{
    TestPlayer* player = MakePlayer(9174, "QuestQuerier");
    TestCreature* starter = MakeNpc(9175, STARTER_NPC_ENTRY);
    TestCreature* ender = MakeNpc(9176, ENDER_NPC_ENTRY);
    sObjectMgr->GetCreatureQuestRelationMap()->insert({ STARTER_NPC_ENTRY, AUTO_ACCEPT_QUEST_ID });
    sObjectMgr->GetCreatureQuestInvolvedRelationMap()->insert({ ENDER_NPC_ENTRY, AUTO_ACCEPT_QUEST_ID });

    constexpr auto query = &WorldSession::HandleQuestgiverQueryQuestOpcode;
    player->Relocate(50.0f, 0.0f, 0.0f);
    Handle(player, query, starter->GetGUID(), AUTO_ACCEPT_QUEST_ID, true);
    EXPECT_EQ(player->GetQuestStatus(AUTO_ACCEPT_QUEST_ID), QUEST_STATUS_NONE);
    player->Relocate(0.0f, 0.0f, 0.0f);
    Handle(player, query, ender->GetGUID(), AUTO_ACCEPT_QUEST_ID, true);
    EXPECT_EQ(player->GetQuestStatus(AUTO_ACCEPT_QUEST_ID), QUEST_STATUS_NONE);
    Handle(player, query, starter->GetGUID(), AUTO_ACCEPT_QUEST_ID, true);
    EXPECT_EQ(player->GetQuestStatus(AUTO_ACCEPT_QUEST_ID), QUEST_STATUS_COMPLETE);

    ItemPosCountVec dest;
    ASSERT_EQ(player->CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, STARTER_ITEM_ID, 1), EQUIP_ERR_OK);
    Item* item = player->StoreNewItem(dest, STARTER_ITEM_ID, false);
    ASSERT_NE(item, nullptr);
    QuestWindowCapture::Session = player->GetSession();
    Handle(player, query, item->GetGUID(), ITEM_START_QUEST_ID, true);
    EXPECT_EQ(QuestWindowCapture::Count, 1u);
}

// Rewarding a quest not in the log requires all quest-taking requirements to be met
TEST_F(QuestGiverChecksTest, UnloggedQuestRewardChecksTakeRequirements)
{
    TestPlayer* lowLevel = MakePlayer(9177, "LowLevelPlayer", 15);
    TestPlayer* highLevel = MakePlayer(9178, "HighLevelPlayer", 30);
    TestPlayer* eligible = MakePlayer(9179, "EligiblePlayer", 20);
    TestCreature* ender = MakeNpc(9180, ENDER_NPC_ENTRY);
    sObjectMgr->GetCreatureQuestInvolvedRelationMap()->insert({ ENDER_NPC_ENTRY, AUTO_COMPLETE_QUEST_ID });

    constexpr auto complete = &WorldSession::HandleQuestgiverCompleteQuest;
    QuestWindowCapture::Session = highLevel->GetSession();
    Handle(highLevel, complete, ender->GetGUID(), AUTO_COMPLETE_QUEST_ID);
    EXPECT_EQ(QuestWindowCapture::Count, 0u);
    QuestWindowCapture::Session = eligible->GetSession();
    Handle(eligible, complete, ender->GetGUID(), AUTO_COMPLETE_QUEST_ID);
    EXPECT_EQ(QuestWindowCapture::Count, 1u);
    QuestWindowCapture::Session = nullptr;

    constexpr auto choose = &WorldSession::HandleQuestgiverChooseRewardOpcode;
    Handle(lowLevel, choose, ender->GetGUID(), AUTO_COMPLETE_QUEST_ID);
    EXPECT_EQ(lowLevel->GetMoney(), 0u);
    EXPECT_FALSE(lowLevel->IsQuestRewarded(AUTO_COMPLETE_QUEST_ID));
    Handle(highLevel, choose, ender->GetGUID(), AUTO_COMPLETE_QUEST_ID);
    EXPECT_EQ(highLevel->GetMoney(), 0u);
    EXPECT_FALSE(highLevel->IsQuestRewarded(AUTO_COMPLETE_QUEST_ID));
    Handle(eligible, choose, ender->GetGUID(), AUTO_COMPLETE_QUEST_ID);
    EXPECT_EQ(eligible->GetMoney(), QUEST_REWARD_MONEY);
    EXPECT_TRUE(eligible->IsQuestRewarded(AUTO_COMPLETE_QUEST_ID));
    Handle(eligible, choose, ender->GetGUID(), AUTO_COMPLETE_QUEST_ID);
    EXPECT_EQ(eligible->GetMoney(), 2 * QUEST_REWARD_MONEY);
}

// The objective can be lost while the reward window is open, or the quest abandoned
TEST_F(QuestGiverChecksTest, ChoosingTheRewardOfAnUnfinishedQuestIsAnswered)
{
    TestPlayer* player = MakePlayer(9181, "UnfinishedPlayer");
    TestCreature* ender = MakeNpc(9182, ENDER_NPC_ENTRY);
    sObjectMgr->GetCreatureQuestInvolvedRelationMap()->insert({ ENDER_NPC_ENTRY, SHARABLE_QUEST_ID });
    QuestWindowCapture::Session = player->GetSession();
    constexpr auto choose = &WorldSession::HandleQuestgiverChooseRewardOpcode;

    for (QuestStatus status : { QUEST_STATUS_INCOMPLETE, QUEST_STATUS_FAILED, QUEST_STATUS_NONE })
    {
        SCOPED_TRACE(status);
        QuestWindowCapture::RefusalReasons.clear();
        if (status == QUEST_STATUS_NONE)
            player->getQuestStatusMap().erase(SHARABLE_QUEST_ID);
        else
            player->getQuestStatusMap()[SHARABLE_QUEST_ID].Status = status;

        Handle(player, choose, ender->GetGUID(), SHARABLE_QUEST_ID);

        EXPECT_EQ(QuestWindowCapture::RefusalReasons, std::vector<uint32>{ INVALIDREASON_DONT_HAVE_REQ });
        EXPECT_FALSE(player->IsQuestRewarded(SHARABLE_QUEST_ID));
    }
}

// The objective can be lost, the quest abandoned, or a script can refuse it while the progress window is open
TEST_F(QuestGiverChecksTest, RequestingRewardOfAnUnfinishedQuestIsAnswered)
{
    TestPlayer* lowLevel = MakePlayer(9183, "LowLevelProgress", 15);
    TestPlayer* eligible = MakePlayer(9184, "EligibleProgress", 20);
    TestCreature* ender = MakeNpc(9185, ENDER_NPC_ENTRY);
    sObjectMgr->GetCreatureQuestInvolvedRelationMap()->insert({ ENDER_NPC_ENTRY, AUTO_COMPLETE_QUEST_ID });
    sObjectMgr->GetCreatureQuestInvolvedRelationMap()->insert({ ENDER_NPC_ENTRY, OBJECTIVE_QUEST_ID });
    sObjectMgr->GetCreatureQuestInvolvedRelationMap()->insert({ ENDER_NPC_ENTRY, SHARABLE_QUEST_ID });
    constexpr auto request = &WorldSession::HandleQuestgiverRequestRewardOpcode;

    // Unlogged quest whose requirements are no longer met
    QuestWindowCapture::Session = lowLevel->GetSession();
    Handle(lowLevel, request, ender->GetGUID(), AUTO_COMPLETE_QUEST_ID);
    EXPECT_EQ(QuestWindowCapture::RefusalReasons, std::vector<uint32>{ INVALIDREASON_DONT_HAVE_REQ });
    EXPECT_EQ(QuestWindowCapture::Count, 0u);

    // Unlogged quest refused by a script hook
    QuestWindowCapture::Session = eligible->GetSession();
    QuestWindowCapture::RefusalReasons.clear();
    BeforeQuestCompleteRefuser::RefusedQuestId = AUTO_COMPLETE_QUEST_ID;
    Handle(eligible, request, ender->GetGUID(), AUTO_COMPLETE_QUEST_ID);
    EXPECT_EQ(QuestWindowCapture::RefusalReasons, std::vector<uint32>{ INVALIDREASON_DONT_HAVE_REQ });
    EXPECT_EQ(QuestWindowCapture::Count, 0u);

    // Logged quest that is no longer complete
    BeforeQuestCompleteRefuser::RefusedQuestId = 0;
    for (QuestStatus status : { QUEST_STATUS_INCOMPLETE, QUEST_STATUS_FAILED, QUEST_STATUS_NONE })
    {
        SCOPED_TRACE(status);
        QuestWindowCapture::RefusalReasons.clear();
        if (status == QUEST_STATUS_NONE)
            eligible->getQuestStatusMap().erase(OBJECTIVE_QUEST_ID);
        else
            eligible->getQuestStatusMap()[OBJECTIVE_QUEST_ID].Status = status;

        Handle(eligible, request, ender->GetGUID(), OBJECTIVE_QUEST_ID);

        EXPECT_EQ(QuestWindowCapture::RefusalReasons, std::vector<uint32>{ INVALIDREASON_DONT_HAVE_REQ });
        EXPECT_EQ(QuestWindowCapture::Count, 0u);
    }

    // Logged quest whose completion is refused by a script hook
    QuestWindowCapture::RefusalReasons.clear();
    eligible->getQuestStatusMap()[SHARABLE_QUEST_ID].Status = QUEST_STATUS_INCOMPLETE;
    BeforeQuestCompleteRefuser::RefusedQuestId = SHARABLE_QUEST_ID;
    Handle(eligible, request, ender->GetGUID(), SHARABLE_QUEST_ID);
    EXPECT_EQ(QuestWindowCapture::RefusalReasons, std::vector<uint32>{ INVALIDREASON_DONT_HAVE_REQ });
    EXPECT_EQ(QuestWindowCapture::Count, 0u);
    EXPECT_EQ(eligible->GetQuestStatus(SHARABLE_QUEST_ID), QUEST_STATUS_INCOMPLETE);
}
