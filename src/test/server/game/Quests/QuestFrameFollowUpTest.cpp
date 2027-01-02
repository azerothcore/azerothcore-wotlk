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
#include "GameObject.h"
#include "GameObjectAI.h"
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
#include "ScriptDefines/AllGameObjectScript.h"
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
#include <vector>

namespace
{
constexpr std::size_t QUEST_TEMPLATE_FIELDS = 104;
constexpr std::size_t REQUIRED_ITEM_FIELD = 87;
constexpr std::size_t REQUIRED_COUNT_FIELD = 93;
constexpr uint32 FOLLOWUP_QUEST_ID = 99202;
constexpr uint32 GO_CHAIN_QUEST_ID = 99204;
constexpr uint32 ITEM_TURNIN_QUEST_ID = 99205;
constexpr uint32 REPEATABLE_TURNIN_QUEST_ID = 99206;
constexpr uint32 FILLER_QUEST_ID = 99207;
constexpr uint32 PAID_TURNIN_QUEST_ID = 99208;
constexpr uint32 INSTANT_CHAIN_START_ID = 99209;
constexpr uint32 INSTANT_FOLLOWUP_ID = 99210;
constexpr uint32 GO_INSTANT_CHAIN_START_ID = 99211;
constexpr uint32 GO_INSTANT_FOLLOWUP_ID = 99212;
constexpr uint32 LOGGED_ITEM_QUEST_ID = 99213;
constexpr uint32 AUTO_ACCEPT_INSTANT_QUEST_ID = 99214;
constexpr uint32 TURNIN_NPC_ENTRY = 900922;
constexpr uint32 REPEATABLE_NPC_ENTRY = 900923;
constexpr uint32 CHAIN_GO_ENTRY = 900924;
constexpr uint32 TURNIN_ITEM_ID = 905201;

class TestField : public ::Field
{
public:
    TestField(void const* data, uint32 length, QueryResultFieldMetadata const* metadata)
    {
        SetMetadata(metadata);
        SetByteValue(static_cast<char const*>(data), length);
    }
};

class TestQuest : public Quest
{
public:
    TestQuest(uint32 id, uint32 method, uint32 flags = 0, uint32 specialFlags = 0,
        uint32 minLevel = 0, uint32 nextQuestInChain = 0, uint32 requiredItemId = 0, uint16 requiredItemCount = 0)
        : Quest(Fields(requiredItemId, requiredItemCount))
    {
        Id = id;
        Method = method;
        Flags = flags;
        SpecialFlags = specialFlags;
        MinLevel = minLevel;
        RewardNextQuest = nextQuestInChain;
    }

    void SetRequiredMoney(int32 money) { RewardMoney = -money; }

private:
    // a row of quest_template that is empty except for the first required item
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

struct CapturedPacket
{
    WorldSession* Session;
    WorldPacket Packet;
};

class QuestFollowUpPacketCapture : public ServerScript
{
public:
    QuestFollowUpPacketCapture()
        : ServerScript("QuestFollowUpPacketCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (Capturing)
            Sent.push_back(CapturedPacket{ session, packet });
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new QuestFollowUpPacketCapture();
    }

    inline static QuestFollowUpPacketCapture* Instance = nullptr;
    inline static bool Capturing = false;
    inline static std::vector<CapturedPacket> Sent;
};

class ChainQuestGoAIScript : public AllGameObjectScript
{
public:
    ChainQuestGoAIScript() : AllGameObjectScript("ChainQuestGoAIScript") { }

    GameObjectAI* GetGameObjectAI(GameObject* go) const override
    {
        return go->GetEntry() == CHAIN_GO_ENTRY ? new NullGameObjectAI(go) : nullptr;
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new ChainQuestGoAIScript();
    }

    inline static ChainQuestGoAIScript* Instance = nullptr;
};

class TestQuestGameObject : public GameObject
{
public:
    TestQuestGameObject(ObjectGuid::LowType guidLow, uint32 entry, Map* map)
    {
        ChainQuestGoAIScript::EnsureRegistered();
        _template.entry = entry;
        _template.type = GAMEOBJECT_TYPE_QUESTGIVER;
        Object::_Create(guidLow, entry, HighGuid::GameObject);
        SetEntry(entry);
        m_goInfo = &_template;
        SetMap(map);
        Relocate(0.0f, 0.0f, 0.0f, 0.0f);
        SetPhaseMask(1, false);
        SetGoType(GAMEOBJECT_TYPE_QUESTGIVER);
        m_lootState = GO_READY;
        AIM_Initialize();
        Object::AddToWorld();
        map->GetObjectsStore().Insert<GameObject>(GetGUID(), this);
    }

    void Cleanup()
    {
        GetMap()->GetObjectsStore().Remove<GameObject>(GetGUID());
        if (IsInWorld())
            Object::RemoveFromWorld();

        m_goInfo = nullptr;
        ResetMap();
    }

private:
    GameObjectTemplate _template{};
};

std::vector<WorldPacket> SentTo(Player const* player, uint16 opcode)
{
    std::vector<WorldPacket> packets;
    for (CapturedPacket const& captured : QuestFollowUpPacketCapture::Sent)
        if (captured.Session == player->GetSession() && captured.Packet.GetOpcode() == opcode)
            packets.push_back(captured.Packet);
    return packets;
}

uint8 ReadDetailsAutoLaunched(WorldPacket packet)
{
    ObjectGuid npcGuid;
    ObjectGuid sharerGuid;
    uint32 questId = 0;
    std::string title;
    std::string details;
    std::string objectives;
    uint8 autoLaunched = 0xFF;
    packet >> npcGuid >> sharerGuid >> questId >> title >> details >> objectives >> autoLaunched;
    return autoLaunched;
}

uint8 ReadOfferRewardAutoLaunched(WorldPacket packet)
{
    ObjectGuid npcGuid;
    uint32 questId = 0;
    std::string title;
    std::string rewardText;
    uint8 autoLaunched = 0xFF;
    packet >> npcGuid >> questId >> title >> rewardText >> autoLaunched;
    return autoLaunched;
}

class QuestFrameFollowUpTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        QuestFollowUpPacketCapture::EnsureRegistered();
        if (!sMovementGeneratorRegistry->HasItem(IDLE_MOTION_TYPE))
            (new IdleMovementFactory())->RegisterSelf();

        ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_QUEST_LOW_LEVEL_HIDE_DIFF)).WillByDefault(Return(10));
        ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_QUEST_HIGH_LEVEL_HIDE_DIFF)).WillByDefault(Return(7));

        AddQuest(FOLLOWUP_QUEST_ID, 2, 0, 0, 9);
        AddQuest(GO_CHAIN_QUEST_ID, 0, QUEST_FLAGS_AUTOCOMPLETE, 0, 1, FOLLOWUP_QUEST_ID);
        AddQuest(FILLER_QUEST_ID, 2);

        AddItemTurnIn(ITEM_TURNIN_QUEST_ID);

        AddItemTurnIn(PAID_TURNIN_QUEST_ID)->SetRequiredMoney(100);

        AddItemTurnIn(REPEATABLE_TURNIN_QUEST_ID, QUEST_SPECIAL_FLAGS_REPEATABLE);

        AddQuest(INSTANT_FOLLOWUP_ID, 0);
        AddQuest(INSTANT_CHAIN_START_ID, 0, QUEST_FLAGS_AUTOCOMPLETE, 0, 1, INSTANT_FOLLOWUP_ID);
        AddItemTurnIn(GO_INSTANT_FOLLOWUP_ID);
        AddQuest(GO_INSTANT_CHAIN_START_ID, 0, QUEST_FLAGS_AUTOCOMPLETE, 0, 1, GO_INSTANT_FOLLOWUP_ID);
        AddQuest(LOGGED_ITEM_QUEST_ID, 2, 0, QUEST_SPECIAL_FLAGS_DELIVER, 1, 0, TURNIN_ITEM_ID, 2);
        AddQuest(AUTO_ACCEPT_INSTANT_QUEST_ID, 0, QUEST_FLAGS_AUTO_ACCEPT, QUEST_SPECIAL_FLAGS_AUTO_ACCEPT, 1);

        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        OldTemplateSize = templates->size();
        if (templates->size() <= TURNIN_ITEM_ID)
            templates->resize(TURNIN_ITEM_ID + 1);

        TurnInItem = ItemTemplate{};
        TurnInItem.ItemId = TURNIN_ITEM_ID;
        TurnInItem.Class = ITEM_CLASS_TRADE_GOODS;
        TurnInItem.Stackable = 20;
        TurnInItem.AllowableClass = -1;
        TurnInItem.AllowableRace = -1;
        (*templates)[TURNIN_ITEM_ID] = &TurnInItem;

        QuestFollowUpPacketCapture::Sent.clear();
        QuestFollowUpPacketCapture::Capturing = true;
    }

    void TearDown() override
    {
        QuestFollowUpPacketCapture::Capturing = false;
        QuestFollowUpPacketCapture::Sent.clear();

        for (TestPlayer* player : Players)
            ObjectAccessor::RemoveObject<Player>(player);

        for (TestCreature* npc : Npcs)
            GetTestMap()->GetObjectsStore().Remove<Creature>(npc->GetGUID());

        if (QuestGo)
        {
            QuestGo->Cleanup();
            delete QuestGo;
            QuestGo = nullptr;
        }

        sObjectMgr->GetCreatureQuestRelationMap()->erase(TURNIN_NPC_ENTRY);
        sObjectMgr->GetCreatureQuestInvolvedRelationMap()->erase(TURNIN_NPC_ENTRY);
        sObjectMgr->GetCreatureQuestRelationMap()->erase(REPEATABLE_NPC_ENTRY);
        sObjectMgr->GetCreatureQuestInvolvedRelationMap()->erase(REPEATABLE_NPC_ENTRY);
        sObjectMgr->GetGOQuestRelationMap()->erase(CHAIN_GO_ENTRY);
        sObjectMgr->GetGOQuestInvolvedRelationMap()->erase(CHAIN_GO_ENTRY);

        for (auto const& quest : Quests)
            sObjectMgr->RemoveQuestTemplateForTest(quest->GetQuestId());

        Quests.clear();
        IntegrationTestFixture::TearDown();

        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        (*templates)[TURNIN_ITEM_ID] = nullptr;
        templates->resize(OldTemplateSize);
    }

    // a quest that takes two items and is never in the quest log
    TestQuest* AddItemTurnIn(uint32 id, uint32 specialFlags = 0)
    {
        return AddQuest(id, 0, 0, specialFlags | QUEST_SPECIAL_FLAGS_DELIVER, 1, 0, TURNIN_ITEM_ID, 2);
    }

    TestQuest* AddQuest(uint32 id, uint32 method, uint32 flags = 0, uint32 specialFlags = 0,
        uint32 minLevel = 0, uint32 nextQuestInChain = 0, uint32 requiredItemId = 0, uint16 requiredItemCount = 0)
    {
        Quests.push_back(std::make_unique<TestQuest>(id, method, flags, specialFlags,
            minLevel, nextQuestInChain, requiredItemId, requiredItemCount));
        TestQuest* quest = Quests.back().get();
        sObjectMgr->AddQuestTemplateForTest(quest);
        return quest;
    }

    TestPlayer* MakePlayer(ObjectGuid::LowType guidLow, std::string const& name, uint8 level)
    {
        TestPlayer* player = CreateTestPlayer(guidLow, name);
        player->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
        player->SetLevel(level);
        player->GetMovementMgr().SetSemaphoreTeleportFar(1); // RewardQuest saves the player: a teleport delays it
        ObjectAccessor::AddObject<Player>(player);
        Players.push_back(player);
        return player;
    }

    TestCreature* MakeNpc(ObjectGuid::LowType guidLow, uint32 entry)
    {
        TestCreature* npc = CreateTestCreature(guidLow, entry, TEST_FACTION_HOSTILE_TO_MONSTERS);
        npc->SetEntry(entry);
        npc->SetNpcFlag(UNIT_NPC_FLAG_QUESTGIVER);
        npc->AIM_Initialize(new NullCreatureAI(npc));
        GetTestMap()->GetObjectsStore().Insert<Creature>(npc->GetGUID(), npc);
        Npcs.push_back(npc);
        return npc;
    }

    static void GiveTurnInItems(Player* player, uint32 count)
    {
        ItemPosCountVec dest;
        ASSERT_EQ(player->CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, TURNIN_ITEM_ID, count), EQUIP_ERR_OK);
        ASSERT_NE(player->StoreNewItem(dest, TURNIN_ITEM_ID, false), nullptr);
    }

    static void ChooseReward(Player* player, ObjectGuid questGiver, uint32 questId, uint32 reward = 0)
    {
        WorldPacket packet(CMSG_QUESTGIVER_CHOOSE_REWARD, 16);
        packet << questGiver << questId << reward;
        player->GetSession()->HandleQuestgiverChooseRewardOpcode(packet);
    }

    static void QueryQuest(Player* player, ObjectGuid questGiver, uint32 questId)
    {
        WorldPacket packet(CMSG_QUESTGIVER_QUERY_QUEST, 13);
        packet << questGiver << questId << uint8(0);
        player->GetSession()->HandleQuestgiverQueryQuestOpcode(packet);
    }

    static void RequestReward(Player* player, ObjectGuid questGiver, uint32 questId)
    {
        WorldPacket packet(CMSG_QUESTGIVER_REQUEST_REWARD, 12);
        packet << questGiver << questId;
        player->GetSession()->HandleQuestgiverRequestRewardOpcode(packet);
    }

    static void CompleteQuest(Player* player, ObjectGuid questGiver, uint32 questId)
    {
        WorldPacket packet(CMSG_QUESTGIVER_COMPLETE_QUEST, 12);
        packet << questGiver << questId;
        player->GetSession()->HandleQuestgiverCompleteQuest(packet);
    }

    std::vector<std::unique_ptr<TestQuest>> Quests;
    std::vector<TestPlayer*> Players;
    std::vector<TestCreature*> Npcs;
    TestQuestGameObject* QuestGo = nullptr;
    ItemTemplate TurnInItem{};
    std::size_t OldTemplateSize = 0;
};
}

TEST_F(QuestFrameFollowUpTest, ObjectOffersNextQuestWithFullQuestLog)
{
    QuestGo = new TestQuestGameObject(9202, CHAIN_GO_ENTRY, GetTestMap());
    sObjectMgr->GetGOQuestInvolvedRelationMap()->insert({ CHAIN_GO_ENTRY, GO_CHAIN_QUEST_ID });
    sObjectMgr->GetGOQuestRelationMap()->insert({ CHAIN_GO_ENTRY, FOLLOWUP_QUEST_ID });

    TestPlayer* player = MakePlayer(9215, "FullLogGoChain", 12);
    for (uint16 slot = 0; slot < MAX_QUEST_LOG_SIZE; ++slot)
        player->SetQuestSlot(slot, FILLER_QUEST_ID);

    ChooseReward(player, QuestGo->GetGUID(), GO_CHAIN_QUEST_ID);
    EXPECT_TRUE(player->IsQuestRewarded(GO_CHAIN_QUEST_ID));
    EXPECT_EQ(SentTo(player, SMSG_QUESTGIVER_QUEST_DETAILS).size(), 1u);
}

TEST_F(QuestFrameFollowUpTest, ContinueDoesNotCompleteItemTurnIn)
{
    TestCreature* oneTimeNpc = MakeNpc(9203, TURNIN_NPC_ENTRY);
    sObjectMgr->GetCreatureQuestRelationMap()->insert({ TURNIN_NPC_ENTRY, ITEM_TURNIN_QUEST_ID });
    sObjectMgr->GetCreatureQuestInvolvedRelationMap()->insert({ TURNIN_NPC_ENTRY, ITEM_TURNIN_QUEST_ID });

    TestPlayer* player = MakePlayer(9217, "ClothDonor", 60);
    GiveTurnInItems(player, 2);

    RequestReward(player, oneTimeNpc->GetGUID(), ITEM_TURNIN_QUEST_ID);
    EXPECT_EQ(SentTo(player, SMSG_QUESTGIVER_OFFER_REWARD).size(), 1u);
    EXPECT_EQ(player->GetQuestStatus(ITEM_TURNIN_QUEST_ID), QUEST_STATUS_NONE);
    EXPECT_EQ(player->GetQuestDialogStatus(oneTimeNpc), DIALOG_STATUS_AVAILABLE);

    ChooseReward(player, oneTimeNpc->GetGUID(), ITEM_TURNIN_QUEST_ID);
    EXPECT_TRUE(player->IsQuestRewarded(ITEM_TURNIN_QUEST_ID));
    EXPECT_EQ(player->GetItemCount(TURNIN_ITEM_ID), 0u);

    TestCreature* repeatableNpc = MakeNpc(9204, REPEATABLE_NPC_ENTRY);
    sObjectMgr->GetCreatureQuestRelationMap()->insert({ REPEATABLE_NPC_ENTRY, REPEATABLE_TURNIN_QUEST_ID });
    sObjectMgr->GetCreatureQuestInvolvedRelationMap()->insert({ REPEATABLE_NPC_ENTRY, REPEATABLE_TURNIN_QUEST_ID });

    TestPlayer* repeatablePlayer = MakePlayer(9218, "RepeatableDonor", 60);
    GiveTurnInItems(repeatablePlayer, 2);

    RequestReward(repeatablePlayer, repeatableNpc->GetGUID(), REPEATABLE_TURNIN_QUEST_ID);
    EXPECT_EQ(SentTo(repeatablePlayer, SMSG_QUESTGIVER_OFFER_REWARD).size(), 1u);
    EXPECT_EQ(repeatablePlayer->GetQuestStatus(REPEATABLE_TURNIN_QUEST_ID), QUEST_STATUS_NONE);
    EXPECT_EQ(repeatablePlayer->GetQuestDialogStatus(repeatableNpc), DIALOG_STATUS_REWARD_REP);

    ChooseReward(repeatablePlayer, repeatableNpc->GetGUID(), REPEATABLE_TURNIN_QUEST_ID);
    EXPECT_TRUE(repeatablePlayer->IsQuestRewarded(REPEATABLE_TURNIN_QUEST_ID));
    EXPECT_EQ(repeatablePlayer->GetItemCount(TURNIN_ITEM_ID), 0u);
    EXPECT_EQ(repeatablePlayer->GetQuestDialogStatus(repeatableNpc), DIALOG_STATUS_REWARD_REP);
}

TEST_F(QuestFrameFollowUpTest, ContinueWithoutItemsShowsNoReward)
{
    TestCreature* npc = MakeNpc(9205, TURNIN_NPC_ENTRY);
    sObjectMgr->GetCreatureQuestRelationMap()->insert({ TURNIN_NPC_ENTRY, ITEM_TURNIN_QUEST_ID });
    sObjectMgr->GetCreatureQuestInvolvedRelationMap()->insert({ TURNIN_NPC_ENTRY, ITEM_TURNIN_QUEST_ID });

    TestPlayer* player = MakePlayer(9219, "NoClothDonor", 60);

    RequestReward(player, npc->GetGUID(), ITEM_TURNIN_QUEST_ID);
    EXPECT_TRUE(SentTo(player, SMSG_QUESTGIVER_OFFER_REWARD).empty());
    EXPECT_EQ(player->GetQuestStatus(ITEM_TURNIN_QUEST_ID), QUEST_STATUS_NONE);
}

TEST_F(QuestFrameFollowUpTest, ItemTurnInWithoutMoneyIsNotCompletable)
{
    TestCreature* npc = MakeNpc(9206, TURNIN_NPC_ENTRY);
    sObjectMgr->GetCreatureQuestRelationMap()->insert({ TURNIN_NPC_ENTRY, PAID_TURNIN_QUEST_ID });
    sObjectMgr->GetCreatureQuestInvolvedRelationMap()->insert({ TURNIN_NPC_ENTRY, PAID_TURNIN_QUEST_ID });

    TestPlayer* player = MakePlayer(9220, "PoorDonor", 60);
    GiveTurnInItems(player, 2);

    // the packet ends with four numbers, the first one says if the quest can be completed
    constexpr std::size_t TRAILING_SIZE = 4 * sizeof(uint32);

    QueryQuest(player, npc->GetGUID(), PAID_TURNIN_QUEST_ID);
    std::vector<WorldPacket> requests = SentTo(player, SMSG_QUESTGIVER_REQUEST_ITEMS);
    ASSERT_EQ(requests.size(), 1u);
    EXPECT_EQ(requests[0].read<uint32>(requests[0].size() - TRAILING_SIZE), 0u);

    RequestReward(player, npc->GetGUID(), PAID_TURNIN_QUEST_ID);
    EXPECT_TRUE(SentTo(player, SMSG_QUESTGIVER_OFFER_REWARD).empty());

    player->SetMoney(100);
    QueryQuest(player, npc->GetGUID(), PAID_TURNIN_QUEST_ID);
    requests = SentTo(player, SMSG_QUESTGIVER_REQUEST_ITEMS);
    ASSERT_EQ(requests.size(), 2u);
    EXPECT_EQ(requests[1].read<uint32>(requests[1].size() - TRAILING_SIZE), 3u);

    RequestReward(player, npc->GetGUID(), PAID_TURNIN_QUEST_ID);
    EXPECT_EQ(SentTo(player, SMSG_QUESTGIVER_OFFER_REWARD).size(), 1u);
}

TEST_F(QuestFrameFollowUpTest, InstantFollowUpOpensOfferRewardDirectly)
{
    TestCreature* npc = MakeNpc(9207, TURNIN_NPC_ENTRY);
    sObjectMgr->GetCreatureQuestInvolvedRelationMap()->insert({ TURNIN_NPC_ENTRY, INSTANT_CHAIN_START_ID });
    sObjectMgr->GetCreatureQuestRelationMap()->insert({ TURNIN_NPC_ENTRY, INSTANT_FOLLOWUP_ID });

    TestPlayer* player = MakePlayer(9221, "InstantChain", 60);

    ChooseReward(player, npc->GetGUID(), INSTANT_CHAIN_START_ID);
    EXPECT_TRUE(player->IsQuestRewarded(INSTANT_CHAIN_START_ID));
    EXPECT_TRUE(SentTo(player, SMSG_QUESTGIVER_QUEST_DETAILS).empty());

    std::vector<WorldPacket> offers = SentTo(player, SMSG_QUESTGIVER_OFFER_REWARD);
    ASSERT_EQ(offers.size(), 1u);
    ObjectGuid senderGuid;
    uint32 offeredQuestId = 0;
    offers[0] >> senderGuid >> offeredQuestId;
    EXPECT_EQ(senderGuid, npc->GetGUID());
    EXPECT_EQ(offeredQuestId, INSTANT_FOLLOWUP_ID);
}

TEST_F(QuestFrameFollowUpTest, ObjectInstantFollowUpWithItemsOpensRequestItems)
{
    QuestGo = new TestQuestGameObject(9208, CHAIN_GO_ENTRY, GetTestMap());
    sObjectMgr->GetGOQuestInvolvedRelationMap()->insert({ CHAIN_GO_ENTRY, GO_INSTANT_CHAIN_START_ID });
    sObjectMgr->GetGOQuestRelationMap()->insert({ CHAIN_GO_ENTRY, GO_INSTANT_FOLLOWUP_ID });

    TestPlayer* player = MakePlayer(9222, "GoInstantChain", 60);

    ChooseReward(player, QuestGo->GetGUID(), GO_INSTANT_CHAIN_START_ID);
    EXPECT_TRUE(player->IsQuestRewarded(GO_INSTANT_CHAIN_START_ID));
    EXPECT_TRUE(SentTo(player, SMSG_QUESTGIVER_QUEST_DETAILS).empty());

    std::vector<WorldPacket> requests = SentTo(player, SMSG_QUESTGIVER_REQUEST_ITEMS);
    ASSERT_EQ(requests.size(), 1u);
    ObjectGuid senderGuid;
    uint32 requestedQuestId = 0;
    requests[0] >> senderGuid >> requestedQuestId;
    EXPECT_EQ(senderGuid, QuestGo->GetGUID());
    EXPECT_EQ(requestedQuestId, GO_INSTANT_FOLLOWUP_ID);
}

TEST_F(QuestFrameFollowUpTest, QueryQuestDetailsLeavesAutoLaunchedClear)
{
    TestCreature* npc = MakeNpc(9209, TURNIN_NPC_ENTRY);
    sObjectMgr->GetCreatureQuestInvolvedRelationMap()->insert({ TURNIN_NPC_ENTRY, GO_CHAIN_QUEST_ID });
    sObjectMgr->GetCreatureQuestRelationMap()->insert({ TURNIN_NPC_ENTRY, FOLLOWUP_QUEST_ID });

    TestPlayer* player = MakePlayer(9223, "QueryDetails", 12);

    QueryQuest(player, npc->GetGUID(), FOLLOWUP_QUEST_ID);
    std::vector<WorldPacket> details = SentTo(player, SMSG_QUESTGIVER_QUEST_DETAILS);
    ASSERT_EQ(details.size(), 1u);
    EXPECT_EQ(ReadDetailsAutoLaunched(details[0]), 0u);

    // follow-up after reward and single-quest hello keep autoLaunched set
    ChooseReward(player, npc->GetGUID(), GO_CHAIN_QUEST_ID);
    details = SentTo(player, SMSG_QUESTGIVER_QUEST_DETAILS);
    ASSERT_EQ(details.size(), 2u);
    EXPECT_EQ(ReadDetailsAutoLaunched(details[1]), 1u);

    player->PrepareQuestMenu(npc->GetGUID());
    player->SendPreparedQuest(npc->GetGUID());
    details = SentTo(player, SMSG_QUESTGIVER_QUEST_DETAILS);
    ASSERT_EQ(details.size(), 3u);
    EXPECT_EQ(ReadDetailsAutoLaunched(details[2]), 1u);
}

TEST_F(QuestFrameFollowUpTest, RequestRewardOfferLeavesAutoLaunchedClear)
{
    TestCreature* npc = MakeNpc(9210, TURNIN_NPC_ENTRY);
    sObjectMgr->GetCreatureQuestRelationMap()->insert({ TURNIN_NPC_ENTRY, ITEM_TURNIN_QUEST_ID });
    sObjectMgr->GetCreatureQuestInvolvedRelationMap()->insert({ TURNIN_NPC_ENTRY, ITEM_TURNIN_QUEST_ID });
    sObjectMgr->GetCreatureQuestInvolvedRelationMap()->insert({ TURNIN_NPC_ENTRY, LOGGED_ITEM_QUEST_ID });

    TestPlayer* player = MakePlayer(9224, "RewardCancel", 60);
    GiveTurnInItems(player, 2);

    RequestReward(player, npc->GetGUID(), ITEM_TURNIN_QUEST_ID);
    std::vector<WorldPacket> offers = SentTo(player, SMSG_QUESTGIVER_OFFER_REWARD);
    ASSERT_EQ(offers.size(), 1u);
    EXPECT_EQ(ReadOfferRewardAutoLaunched(offers[0]), 0u);

    QuestStatusData status;
    status.Status = QUEST_STATUS_COMPLETE;
    player->getQuestStatusMap()[LOGGED_ITEM_QUEST_ID] = status;
    player->SetQuestSlot(0, LOGGED_ITEM_QUEST_ID);

    RequestReward(player, npc->GetGUID(), LOGGED_ITEM_QUEST_ID);
    offers = SentTo(player, SMSG_QUESTGIVER_OFFER_REWARD);
    ASSERT_EQ(offers.size(), 2u);
    EXPECT_EQ(ReadOfferRewardAutoLaunched(offers[1]), 0u);
}

TEST_F(QuestFrameFollowUpTest, AutoAcceptInstantQuestOpensOfferReward)
{
    TestCreature* npc = MakeNpc(9211, TURNIN_NPC_ENTRY);
    sObjectMgr->GetCreatureQuestRelationMap()->insert({ TURNIN_NPC_ENTRY, AUTO_ACCEPT_INSTANT_QUEST_ID });
    sObjectMgr->GetCreatureQuestInvolvedRelationMap()->insert({ TURNIN_NPC_ENTRY, AUTO_ACCEPT_INSTANT_QUEST_ID });

    TestPlayer* queryPlayer = MakePlayer(9225, "AutoInstantQuery", 10);
    QueryQuest(queryPlayer, npc->GetGUID(), AUTO_ACCEPT_INSTANT_QUEST_ID);
    EXPECT_EQ(queryPlayer->GetQuestStatus(AUTO_ACCEPT_INSTANT_QUEST_ID), QUEST_STATUS_COMPLETE);
    EXPECT_TRUE(SentTo(queryPlayer, SMSG_QUESTGIVER_REQUEST_ITEMS).empty());
    std::vector<WorldPacket> offers = SentTo(queryPlayer, SMSG_QUESTGIVER_OFFER_REWARD);
    ASSERT_EQ(offers.size(), 1u);
    EXPECT_EQ(ReadOfferRewardAutoLaunched(offers[0]), 0u);

    TestPlayer* helloPlayer = MakePlayer(9226, "AutoInstantHello", 10);
    helloPlayer->PrepareQuestMenu(npc->GetGUID());
    helloPlayer->SendPreparedQuest(npc->GetGUID());
    EXPECT_EQ(helloPlayer->GetQuestStatus(AUTO_ACCEPT_INSTANT_QUEST_ID), QUEST_STATUS_COMPLETE);
    EXPECT_TRUE(SentTo(helloPlayer, SMSG_QUESTGIVER_REQUEST_ITEMS).empty());
    offers = SentTo(helloPlayer, SMSG_QUESTGIVER_OFFER_REWARD);
    ASSERT_EQ(offers.size(), 1u);
    EXPECT_EQ(ReadOfferRewardAutoLaunched(offers[0]), 1u);

    // The same quest again, now completed in the log and clicked in the quest list
    CompleteQuest(helloPlayer, npc->GetGUID(), AUTO_ACCEPT_INSTANT_QUEST_ID);
    offers = SentTo(helloPlayer, SMSG_QUESTGIVER_OFFER_REWARD);
    ASSERT_EQ(offers.size(), 2u);
    EXPECT_EQ(ReadOfferRewardAutoLaunched(offers[1]), 0u);
}
