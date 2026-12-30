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
#include "ScriptDefines/ServerScript.h"
#include "UnitDefines.h"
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
constexpr std::size_t REWARD_ITEM_FIELD = 27;
constexpr std::size_t REWARD_COUNT_FIELD = 28;
constexpr std::size_t CHOICE_ITEM_FIELD = 35;
constexpr std::size_t CHOICE_COUNT_FIELD = 36;

constexpr uint32 REWARD_QUEST_ID = 99240;
constexpr uint32 UNIQUE_CHOICE_QUEST_ID = 99241;
constexpr uint32 START_ITEM_QUEST_ID = 99242;
constexpr uint32 AUTO_ACCEPT_QUEST_ID = 99243;
constexpr uint32 CHAIN_QUEST_ID = 99244;
constexpr uint32 QUEST_NPC_ENTRY = 900940;

constexpr uint32 FILLER_ITEM_ID = 905401;
constexpr uint32 REWARD_ITEM_ID = 905402;
constexpr uint32 UNIQUE_REWARD_ITEM_ID = 905403;
constexpr uint32 SOURCE_ITEM_ID = 905404;

class TestField : public ::Field
{
public:
    TestField(void const* data, uint32 length, QueryResultFieldMetadata const* metadata)
    {
        SetMetadata(metadata);
        SetByteValue(static_cast<char const*>(data), length);
    }
};

class TestInventoryQuest : public Quest
{
public:
    TestInventoryQuest(uint32 id, uint32 rewardItemId, uint16 rewardItemCount,
        uint32 choiceItemId, uint16 choiceItemCount, uint32 startItemId = 0, uint32 startItemCount = 0,
        uint32 nextQuestId = 0, uint32 flags = 0)
        : Quest(Fields(rewardItemId, rewardItemCount, choiceItemId, choiceItemCount))
    {
        Id = id;
        Method = 2;
        StartItem = startItemId;
        StartItemCount = startItemCount;
        RewardNextQuest = nextQuestId;
        Flags = flags;
    }

private:
    static ::Field* Fields(uint32 const& rewardItemId, uint16 const& rewardItemCount,
        uint32 const& choiceItemId, uint16 const& choiceItemCount)
    {
        static std::vector<::Field> fields(QUEST_TEMPLATE_FIELDS);
        static QueryResultFieldMetadata itemMetadata;
        static QueryResultFieldMetadata countMetadata;
        itemMetadata.Type = DatabaseFieldTypes::Int32;
        countMetadata.Type = DatabaseFieldTypes::Int16;
        fields[REWARD_ITEM_FIELD] = TestField(&rewardItemId, sizeof(rewardItemId), &itemMetadata);
        fields[REWARD_COUNT_FIELD] = TestField(&rewardItemCount, sizeof(rewardItemCount), &countMetadata);
        fields[CHOICE_ITEM_FIELD] = TestField(&choiceItemId, sizeof(choiceItemId), &itemMetadata);
        fields[CHOICE_COUNT_FIELD] = TestField(&choiceItemCount, sizeof(choiceItemCount), &countMetadata);
        return fields.data();
    }
};

struct CapturedPacket
{
    WorldSession* Session;
    WorldPacket Packet;
};

class QuestInventoryPacketCapture : public ServerScript
{
public:
    QuestInventoryPacketCapture()
        : ServerScript("QuestInventoryPacketCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (Capturing)
            Sent.push_back(CapturedPacket{ session, packet });
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new QuestInventoryPacketCapture();
    }

    inline static QuestInventoryPacketCapture* Instance = nullptr;
    inline static bool Capturing = false;
    inline static std::vector<CapturedPacket> Sent;
};

std::vector<WorldPacket> SentTo(Player const* player, uint16 opcode)
{
    std::vector<WorldPacket> packets;
    for (CapturedPacket const& captured : QuestInventoryPacketCapture::Sent)
        if (captured.Session == player->GetSession() && captured.Packet.GetOpcode() == opcode)
            packets.push_back(captured.Packet);

    return packets;
}

class QuestInventoryFailureTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        QuestInventoryPacketCapture::EnsureRegistered();
        if (!sMovementGeneratorRegistry->HasItem(IDLE_MOTION_TYPE))
            (new IdleMovementFactory())->RegisterSelf();

        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        _oldTemplateSize = templates->size();
        if (templates->size() <= SOURCE_ITEM_ID)
            templates->resize(SOURCE_ITEM_ID + 1);

        InitItem(templates, _fillerItem, FILLER_ITEM_ID, 0);
        InitItem(templates, _rewardItem, REWARD_ITEM_ID, 0);
        InitItem(templates, _uniqueRewardItem, UNIQUE_REWARD_ITEM_ID, 1);
        InitItem(templates, _sourceItem, SOURCE_ITEM_ID, 0);

        AddQuest(REWARD_QUEST_ID, REWARD_ITEM_ID, 1, 0, 0);
        AddQuest(UNIQUE_CHOICE_QUEST_ID, 0, 0, UNIQUE_REWARD_ITEM_ID, 1);
        AddQuest(START_ITEM_QUEST_ID, 0, 0, 0, 0, SOURCE_ITEM_ID, 1);
        AddQuest(AUTO_ACCEPT_QUEST_ID, 0, 0, 0, 0, SOURCE_ITEM_ID, 1, 0, QUEST_FLAGS_AUTO_ACCEPT);
        AddQuest(CHAIN_QUEST_ID, 0, 0, 0, 0, 0, 0, AUTO_ACCEPT_QUEST_ID);

        QuestInventoryPacketCapture::Sent.clear();
        QuestInventoryPacketCapture::Capturing = true;
    }

    void TearDown() override
    {
        QuestInventoryPacketCapture::Capturing = false;
        QuestInventoryPacketCapture::Sent.clear();

        for (TestPlayer* player : _players)
            ObjectAccessor::RemoveObject<Player>(player);

        for (TestCreature* npc : _npcs)
            GetTestMap()->GetObjectsStore().Remove<Creature>(npc->GetGUID());

        sObjectMgr->GetCreatureQuestRelationMap()->erase(QUEST_NPC_ENTRY);
        sObjectMgr->GetCreatureQuestInvolvedRelationMap()->erase(QUEST_NPC_ENTRY);

        for (auto const& quest : _quests)
            sObjectMgr->RemoveQuestTemplateForTest(quest->GetQuestId());

        _quests.clear();
        IntegrationTestFixture::TearDown();

        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        for (uint32 id : { FILLER_ITEM_ID, REWARD_ITEM_ID, UNIQUE_REWARD_ITEM_ID, SOURCE_ITEM_ID })
            (*templates)[id] = nullptr;

        templates->resize(_oldTemplateSize);
    }

    static void InitItem(std::vector<ItemTemplate*>* templates, ItemTemplate& proto, uint32 id, int32 maxCount)
    {
        proto = ItemTemplate{};
        proto.ItemId = id;
        proto.Class = ITEM_CLASS_MISC;
        proto.Stackable = 1;
        proto.MaxCount = maxCount;
        proto.AllowableClass = -1;
        proto.AllowableRace = -1;
        (*templates)[id] = &proto;
    }

    void AddQuest(uint32 id, uint32 rewardItemId, uint16 rewardItemCount,
        uint32 choiceItemId, uint16 choiceItemCount, uint32 startItemId = 0, uint32 startItemCount = 0,
        uint32 nextQuestId = 0, uint32 flags = 0)
    {
        _quests.push_back(std::make_unique<TestInventoryQuest>(id, rewardItemId, rewardItemCount, choiceItemId,
            choiceItemCount, startItemId, startItemCount, nextQuestId, flags));
        sObjectMgr->AddQuestTemplateForTest(_quests.back().get());
    }

    TestPlayer* MakePlayer(ObjectGuid::LowType guidLow, std::string const& name)
    {
        TestPlayer* player = CreateTestPlayer(guidLow, name);
        player->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
        player->SetLevel(60);
        player->GetMovementMgr().SetSemaphoreTeleportFar(1);
        ObjectAccessor::AddObject<Player>(player);
        _players.push_back(player);
        return player;
    }

    TestCreature* MakeNpc(ObjectGuid::LowType guidLow, uint32 entry)
    {
        TestCreature* npc = CreateTestCreature(guidLow, entry, TEST_FACTION_HOSTILE_TO_MONSTERS);
        npc->SetEntry(entry);
        npc->SetNpcFlag(UNIT_NPC_FLAG_QUESTGIVER);
        npc->AIM_Initialize(new NullCreatureAI(npc));
        GetTestMap()->GetObjectsStore().Insert<Creature>(npc->GetGUID(), npc);
        _npcs.push_back(npc);
        return npc;
    }

    static void FillBackpack(Player* player)
    {
        for (uint8 i = INVENTORY_SLOT_ITEM_START; i < INVENTORY_SLOT_ITEM_END; ++i)
        {
            ItemPosCountVec dest;
            ASSERT_EQ(player->CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, FILLER_ITEM_ID, 1), EQUIP_ERR_OK);
            ASSERT_NE(player->StoreNewItem(dest, FILLER_ITEM_ID, false), nullptr);
        }
    }

    static void PutCompleteQuestInLog(Player* player, uint32 questId)
    {
        QuestStatusData status;
        status.Status = QUEST_STATUS_COMPLETE;
        player->getQuestStatusMap()[questId] = status;
        player->SetQuestSlot(0, questId);
    }

    static void ChooseReward(Player* player, ObjectGuid questGiver, uint32 questId, uint32 reward = 0)
    {
        WorldPacket packet(CMSG_QUESTGIVER_CHOOSE_REWARD, 16);
        packet << questGiver << questId << reward;
        player->GetSession()->HandleQuestgiverChooseRewardOpcode(packet);
    }

    static void AcceptQuest(Player* player, ObjectGuid questGiver, uint32 questId)
    {
        WorldPacket packet(CMSG_QUESTGIVER_ACCEPT_QUEST, 16);
        packet << questGiver << questId << uint32(0);
        player->GetSession()->HandleQuestgiverAcceptQuestOpcode(packet);
    }

private:
    std::vector<std::unique_ptr<TestInventoryQuest>> _quests;
    std::vector<TestPlayer*> _players;
    std::vector<TestCreature*> _npcs;
    ItemTemplate _fillerItem{};
    ItemTemplate _rewardItem{};
    ItemTemplate _uniqueRewardItem{};
    ItemTemplate _sourceItem{};
    std::size_t _oldTemplateSize = 0;
};
}

TEST_F(QuestInventoryFailureTest, FullBagTurnInSendsOnlyQuestFailed)
{
    TestCreature* npc = MakeNpc(9240, QUEST_NPC_ENTRY);
    sObjectMgr->GetCreatureQuestInvolvedRelationMap()->insert({ QUEST_NPC_ENTRY, REWARD_QUEST_ID });

    TestPlayer* player = MakePlayer(9241, "FullBagTurnIn");
    FillBackpack(player);
    PutCompleteQuestInLog(player, REWARD_QUEST_ID);
    QuestInventoryPacketCapture::Sent.clear();

    ChooseReward(player, npc->GetGUID(), REWARD_QUEST_ID);

    EXPECT_FALSE(player->IsQuestRewarded(REWARD_QUEST_ID));
    EXPECT_TRUE(SentTo(player, SMSG_INVENTORY_CHANGE_FAILURE).empty());
    EXPECT_TRUE(SentTo(player, SMSG_QUESTGIVER_OFFER_REWARD).empty());

    std::vector<WorldPacket> failed = SentTo(player, SMSG_QUESTGIVER_QUEST_FAILED);
    ASSERT_EQ(failed.size(), 1u);
    uint32 questId = 0;
    uint32 reason = 0;
    failed[0] >> questId >> reason;
    EXPECT_EQ(questId, REWARD_QUEST_ID);
    EXPECT_EQ(reason, uint32(EQUIP_ERR_INVENTORY_FULL));
}

TEST_F(QuestInventoryFailureTest, DuplicateUniqueRewardSendsOnlyQuestFailed)
{
    TestCreature* npc = MakeNpc(9242, QUEST_NPC_ENTRY);
    sObjectMgr->GetCreatureQuestInvolvedRelationMap()->insert({ QUEST_NPC_ENTRY, UNIQUE_CHOICE_QUEST_ID });

    TestPlayer* player = MakePlayer(9243, "UniqueRewardTurnIn");
    ItemPosCountVec dest;
    ASSERT_EQ(player->CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, UNIQUE_REWARD_ITEM_ID, 1), EQUIP_ERR_OK);
    ASSERT_NE(player->StoreNewItem(dest, UNIQUE_REWARD_ITEM_ID, false), nullptr);
    PutCompleteQuestInLog(player, UNIQUE_CHOICE_QUEST_ID);
    QuestInventoryPacketCapture::Sent.clear();

    ChooseReward(player, npc->GetGUID(), UNIQUE_CHOICE_QUEST_ID, 0);

    EXPECT_FALSE(player->IsQuestRewarded(UNIQUE_CHOICE_QUEST_ID));
    EXPECT_TRUE(SentTo(player, SMSG_INVENTORY_CHANGE_FAILURE).empty());
    EXPECT_TRUE(SentTo(player, SMSG_QUESTGIVER_OFFER_REWARD).empty());

    std::vector<WorldPacket> failed = SentTo(player, SMSG_QUESTGIVER_QUEST_FAILED);
    ASSERT_EQ(failed.size(), 1u);
    uint32 questId = 0;
    uint32 reason = 0;
    failed[0] >> questId >> reason;
    EXPECT_EQ(questId, UNIQUE_CHOICE_QUEST_ID);
    EXPECT_EQ(reason, uint32(EQUIP_ERR_CANT_CARRY_MORE_OF_THIS));
}

TEST_F(QuestInventoryFailureTest, FullBagAcceptSendsQuestFailed)
{
    TestCreature* npc = MakeNpc(9244, QUEST_NPC_ENTRY);
    sObjectMgr->GetCreatureQuestRelationMap()->insert({ QUEST_NPC_ENTRY, START_ITEM_QUEST_ID });

    TestPlayer* player = MakePlayer(9245, "FullBagAccept");
    FillBackpack(player);
    QuestInventoryPacketCapture::Sent.clear();

    AcceptQuest(player, npc->GetGUID(), START_ITEM_QUEST_ID);

    EXPECT_EQ(player->GetQuestStatus(START_ITEM_QUEST_ID), QUEST_STATUS_NONE);
    EXPECT_TRUE(SentTo(player, SMSG_INVENTORY_CHANGE_FAILURE).empty());
    EXPECT_TRUE(SentTo(player, SMSG_PLAY_SOUND).empty());

    std::vector<WorldPacket> failed = SentTo(player, SMSG_QUESTGIVER_QUEST_FAILED);
    ASSERT_EQ(failed.size(), 1u);
    uint32 questId = 0;
    uint32 reason = 0;
    failed[0] >> questId >> reason;
    EXPECT_EQ(questId, START_ITEM_QUEST_ID);
    EXPECT_EQ(reason, uint32(EQUIP_ERR_INVENTORY_FULL));
}

TEST_F(QuestInventoryFailureTest, SilentCanAddQuestProbeSendsNoError)
{
    TestPlayer* player = MakePlayer(9246, "SilentProbe");
    FillBackpack(player);
    QuestInventoryPacketCapture::Sent.clear();

    Quest const* quest = sObjectMgr->GetQuestTemplate(START_ITEM_QUEST_ID);
    ASSERT_NE(quest, nullptr);
    EXPECT_FALSE(player->CanAddQuest(quest, false));
    EXPECT_TRUE(SentTo(player, SMSG_QUESTGIVER_QUEST_FAILED).empty());
    EXPECT_TRUE(SentTo(player, SMSG_INVENTORY_CHANGE_FAILURE).empty());
    EXPECT_TRUE(SentTo(player, SMSG_PLAY_SOUND).empty());
}

TEST_F(QuestInventoryFailureTest, FullBagForAutoAcceptedNextQuestSendsQuestFailed)
{
    TestCreature* npc = MakeNpc(9247, QUEST_NPC_ENTRY);
    sObjectMgr->GetCreatureQuestInvolvedRelationMap()->insert({ QUEST_NPC_ENTRY, CHAIN_QUEST_ID });
    sObjectMgr->GetCreatureQuestRelationMap()->insert({ QUEST_NPC_ENTRY, AUTO_ACCEPT_QUEST_ID });

    TestPlayer* player = MakePlayer(9248, "FullBagNextQuest");
    FillBackpack(player);
    PutCompleteQuestInLog(player, CHAIN_QUEST_ID);
    QuestInventoryPacketCapture::Sent.clear();

    ChooseReward(player, npc->GetGUID(), CHAIN_QUEST_ID);

    EXPECT_TRUE(player->IsQuestRewarded(CHAIN_QUEST_ID));
    EXPECT_EQ(player->GetQuestStatus(AUTO_ACCEPT_QUEST_ID), QUEST_STATUS_NONE);

    std::vector<WorldPacket> failed = SentTo(player, SMSG_QUESTGIVER_QUEST_FAILED);
    ASSERT_EQ(failed.size(), 1u);
    uint32 questId = 0;
    uint32 reason = 0;
    failed[0] >> questId >> reason;
    EXPECT_EQ(questId, AUTO_ACCEPT_QUEST_ID);
    EXPECT_EQ(reason, uint32(EQUIP_ERR_INVENTORY_FULL));
}
