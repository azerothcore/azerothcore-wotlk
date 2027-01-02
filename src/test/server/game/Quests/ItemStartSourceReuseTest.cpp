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
#include "QuestPackets.h"
#include "ScriptDefines/ServerScript.h"
#include "UnitDefines.h"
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
constexpr std::size_t QUEST_TEMPLATE_FIELDS = 104;
constexpr std::size_t REQUIRED_ITEM_FIELD = 87;
constexpr std::size_t REQUIRED_COUNT_FIELD = 93;

constexpr uint32 DECK_QUEST_ID = 99250;
constexpr uint32 TRINKET_QUEST_ID = 99251;
constexpr uint32 QUEST_NPC_ENTRY = 900950;

constexpr uint32 FILLER_ITEM_ID = 905501;
constexpr uint32 DECK_ITEM_ID = 905502;
constexpr uint32 TRINKET_ITEM_ID = 905503;

class TestField : public ::Field
{
public:
    TestField(void const* data, uint32 length, QueryResultFieldMetadata const* metadata)
    {
        SetMetadata(metadata);
        SetByteValue(static_cast<char const*>(data), length);
    }
};

class TestSourceItemQuest : public Quest
{
public:
    TestSourceItemQuest(uint32 id, uint32 startItemId, uint32 requiredItemId = 0, uint16 requiredItemCount = 0)
        : Quest(Fields(requiredItemId, requiredItemCount))
    {
        Id = id;
        Method = 2;
        StartItem = startItemId;
        StartItemCount = 1;
        if (requiredItemId)
            SpecialFlags |= QUEST_SPECIAL_FLAGS_DELIVER;
    }

private:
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

class SourceReusePacketCapture : public ServerScript
{
public:
    SourceReusePacketCapture()
        : ServerScript("SourceReusePacketCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (Capturing)
            Sent.push_back(CapturedPacket{ session, packet });
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new SourceReusePacketCapture();
    }

    inline static SourceReusePacketCapture* Instance = nullptr;
    inline static bool Capturing = false;
    inline static std::vector<CapturedPacket> Sent;
};

std::vector<WorldPacket> SentTo(Player const* player, uint16 opcode)
{
    std::vector<WorldPacket> packets;
    for (CapturedPacket const& captured : SourceReusePacketCapture::Sent)
        if (captured.Session == player->GetSession() && captured.Packet.GetOpcode() == opcode)
            packets.push_back(captured.Packet);

    return packets;
}

class ItemStartSourceReuseTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        SourceReusePacketCapture::EnsureRegistered();
        if (!sMovementGeneratorRegistry->HasItem(IDLE_MOTION_TYPE))
            (new IdleMovementFactory())->RegisterSelf();

        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        _oldTemplateSize = templates->size();
        if (templates->size() <= TRINKET_ITEM_ID)
            templates->resize(TRINKET_ITEM_ID + 1);

        _fillerItem = ItemTemplate{};
        _fillerItem.ItemId = FILLER_ITEM_ID;
        _fillerItem.Class = ITEM_CLASS_MISC;
        _fillerItem.Stackable = 1;
        _fillerItem.AllowableClass = -1;
        _fillerItem.AllowableRace = -1;
        (*templates)[FILLER_ITEM_ID] = &_fillerItem;

        _deckItem = ItemTemplate{};
        _deckItem.ItemId = DECK_ITEM_ID;
        _deckItem.Class = ITEM_CLASS_MISC;
        _deckItem.Stackable = 1;
        _deckItem.MaxCount = 0;
        _deckItem.StartQuest = DECK_QUEST_ID;
        _deckItem.AllowableClass = -1;
        _deckItem.AllowableRace = -1;
        (*templates)[DECK_ITEM_ID] = &_deckItem;

        _trinketItem = ItemTemplate{};
        _trinketItem.ItemId = TRINKET_ITEM_ID;
        _trinketItem.Class = ITEM_CLASS_ARMOR;
        _trinketItem.SubClass = ITEM_SUBCLASS_ARMOR_MISC;
        _trinketItem.InventoryType = INVTYPE_TRINKET;
        _trinketItem.Stackable = 1;
        _trinketItem.MaxCount = 0;
        _trinketItem.StartQuest = TRINKET_QUEST_ID;
        _trinketItem.AllowableClass = -1;
        _trinketItem.AllowableRace = -1;
        (*templates)[TRINKET_ITEM_ID] = &_trinketItem;

        AddQuest(DECK_QUEST_ID, DECK_ITEM_ID, DECK_ITEM_ID, 1);
        AddQuest(TRINKET_QUEST_ID, TRINKET_ITEM_ID);

        SourceReusePacketCapture::Sent.clear();
        SourceReusePacketCapture::Capturing = true;
    }

    void TearDown() override
    {
        SourceReusePacketCapture::Capturing = false;
        SourceReusePacketCapture::Sent.clear();

        for (TestPlayer* player : _players)
            ObjectAccessor::RemoveObject<Player>(player);

        for (TestCreature* npc : _npcs)
            GetTestMap()->GetObjectsStore().Remove<Creature>(npc->GetGUID());

        sObjectMgr->GetCreatureQuestInvolvedRelationMap()->erase(QUEST_NPC_ENTRY);

        for (auto const& quest : _quests)
            sObjectMgr->RemoveQuestTemplateForTest(quest->GetQuestId());

        _quests.clear();
        IntegrationTestFixture::TearDown();

        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        for (uint32 id : { FILLER_ITEM_ID, DECK_ITEM_ID, TRINKET_ITEM_ID })
            (*templates)[id] = nullptr;

        templates->resize(_oldTemplateSize);
    }

    void AddQuest(uint32 id, uint32 startItemId, uint32 requiredItemId = 0, uint16 requiredItemCount = 0)
    {
        _quests.push_back(std::make_unique<TestSourceItemQuest>(
            id, startItemId, requiredItemId, requiredItemCount));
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

    static void AcceptQuest(Player* player, ObjectGuid questGiver, uint32 questId)
    {
        WorldPacket packet(CMSG_QUESTGIVER_ACCEPT_QUEST, 16);
        packet << questGiver << questId << uint32(0);
        player->GetSession()->HandleQuestgiverAcceptQuestOpcode(packet);
    }

    static void AbandonSlot(Player* player, uint8 slot)
    {
        WorldPacket data(CMSG_QUESTLOG_REMOVE_QUEST, 1);
        data << slot;
        WorldPackets::Quest::QuestLogRemoveQuest packet(std::move(data));
        packet.Read();
        player->GetSession()->HandleQuestLogRemoveQuest(packet);
    }

    static void ChooseReward(Player* player, ObjectGuid questGiver, uint32 questId)
    {
        WorldPacket packet(CMSG_QUESTGIVER_CHOOSE_REWARD, 16);
        packet << questGiver << questId << uint32(0);
        player->GetSession()->HandleQuestgiverChooseRewardOpcode(packet);
    }

private:
    std::vector<std::unique_ptr<TestSourceItemQuest>> _quests;
    std::vector<TestPlayer*> _players;
    std::vector<TestCreature*> _npcs;
    ItemTemplate _fillerItem{};
    ItemTemplate _deckItem{};
    ItemTemplate _trinketItem{};
    std::size_t _oldTemplateSize = 0;
};
}

TEST_F(ItemStartSourceReuseTest, FullBagsItemStartQuestReusesItemInPlace)
{
    TestCreature* npc = MakeNpc(9250, QUEST_NPC_ENTRY);
    sObjectMgr->GetCreatureQuestInvolvedRelationMap()->insert({ QUEST_NPC_ENTRY, DECK_QUEST_ID });

    TestPlayer* player = MakePlayer(9251, "FullBagStarter");
    ItemPosCountVec dest;
    ASSERT_EQ(player->CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, DECK_ITEM_ID, 1), EQUIP_ERR_OK);
    Item* deckItem = player->StoreNewItem(dest, DECK_ITEM_ID, false);
    ASSERT_NE(deckItem, nullptr);

    for (uint8 i = INVENTORY_SLOT_ITEM_START + 1; i < INVENTORY_SLOT_ITEM_END; ++i)
    {
        ItemPosCountVec fillerDest;
        ASSERT_EQ(player->CanStoreNewItem(NULL_BAG, NULL_SLOT, fillerDest, FILLER_ITEM_ID, 1), EQUIP_ERR_OK);
        ASSERT_NE(player->StoreNewItem(fillerDest, FILLER_ITEM_ID, false), nullptr);
    }

    SourceReusePacketCapture::Sent.clear();
    AcceptQuest(player, deckItem->GetGUID(), DECK_QUEST_ID);

    EXPECT_EQ(player->GetQuestStatus(DECK_QUEST_ID), QUEST_STATUS_COMPLETE);
    EXPECT_EQ(player->GetItemByPos(INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_ITEM_START), deckItem);
    EXPECT_EQ(player->GetItemCount(DECK_ITEM_ID), 1u);
    EXPECT_TRUE(SentTo(player, SMSG_ITEM_PUSH_RESULT).empty());

    AcceptQuest(player, deckItem->GetGUID(), DECK_QUEST_ID);
    EXPECT_EQ(player->GetItemCount(DECK_ITEM_ID), 1u);

    AbandonSlot(player, 0);
    EXPECT_EQ(player->GetQuestStatus(DECK_QUEST_ID), QUEST_STATUS_NONE);
    EXPECT_EQ(player->GetItemByPos(INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_ITEM_START), deckItem);

    AcceptQuest(player, deckItem->GetGUID(), DECK_QUEST_ID);
    ASSERT_EQ(player->GetQuestStatus(DECK_QUEST_ID), QUEST_STATUS_COMPLETE);
    ChooseReward(player, npc->GetGUID(), DECK_QUEST_ID);
    EXPECT_TRUE(player->IsQuestRewarded(DECK_QUEST_ID));
    EXPECT_EQ(player->GetItemCount(DECK_ITEM_ID), 0u);

    // Without the item, a player accepting the same quest from an NPC still needs a free slot
    TestPlayer* noItemPlayer = MakePlayer(9253, "FullBagNoItem");
    for (uint8 i = INVENTORY_SLOT_ITEM_START; i < INVENTORY_SLOT_ITEM_END; ++i)
    {
        ItemPosCountVec fillerDest;
        ASSERT_EQ(noItemPlayer->CanStoreNewItem(NULL_BAG, NULL_SLOT, fillerDest, FILLER_ITEM_ID, 1), EQUIP_ERR_OK);
        ASSERT_NE(noItemPlayer->StoreNewItem(fillerDest, FILLER_ITEM_ID, false), nullptr);
    }

    Quest const* deckQuest = sObjectMgr->GetQuestTemplate(DECK_QUEST_ID);
    ASSERT_NE(deckQuest, nullptr);
    EXPECT_FALSE(noItemPlayer->CanAddQuest(deckQuest, false));
}

TEST_F(ItemStartSourceReuseTest, EquippedTrinketStaysEquippedOnAcceptAndAbandon)
{
    TestPlayer* player = MakePlayer(9252, "EquippedStarter");
    uint16 dest = 0;
    ASSERT_EQ(player->CanEquipNewItem(EQUIPMENT_SLOT_TRINKET1, dest, TRINKET_ITEM_ID, false), EQUIP_ERR_OK);
    Item* trinket = player->EquipNewItem(dest, TRINKET_ITEM_ID, false);
    ASSERT_NE(trinket, nullptr);

    SourceReusePacketCapture::Sent.clear();
    AcceptQuest(player, trinket->GetGUID(), TRINKET_QUEST_ID);

    EXPECT_EQ(player->GetQuestStatus(TRINKET_QUEST_ID), QUEST_STATUS_COMPLETE);
    EXPECT_EQ(player->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_TRINKET1), trinket);
    EXPECT_EQ(player->GetItemCount(TRINKET_ITEM_ID), 1u);
    EXPECT_TRUE(SentTo(player, SMSG_ITEM_PUSH_RESULT).empty());

    AbandonSlot(player, 0);
    EXPECT_EQ(player->GetQuestStatus(TRINKET_QUEST_ID), QUEST_STATUS_NONE);
    EXPECT_EQ(player->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_TRINKET1), trinket);
}

TEST_F(ItemStartSourceReuseTest, StoredItemStaysInPlace)
{
    TestPlayer* player = MakePlayer(9254, "BankStarter");
    ItemPosCountVec dest;
    ASSERT_EQ(player->CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, DECK_ITEM_ID, 1), EQUIP_ERR_OK);
    Item* deckItem = player->StoreNewItem(dest, DECK_ITEM_ID, false);
    ASSERT_NE(deckItem, nullptr);
    player->SwapItem(deckItem->GetPos(), (INVENTORY_SLOT_BAG_0 << 8) | BANK_SLOT_ITEM_START);
    ASSERT_EQ(player->GetItemByPos(INVENTORY_SLOT_BAG_0, BANK_SLOT_ITEM_START), deckItem);

    SourceReusePacketCapture::Sent.clear();
    AcceptQuest(player, deckItem->GetGUID(), DECK_QUEST_ID);

    EXPECT_NE(player->GetQuestStatus(DECK_QUEST_ID), QUEST_STATUS_NONE);
    EXPECT_EQ(player->GetItemByPos(INVENTORY_SLOT_BAG_0, BANK_SLOT_ITEM_START), deckItem);
    EXPECT_EQ(player->GetItemCount(DECK_ITEM_ID, true), 1u);
    EXPECT_TRUE(SentTo(player, SMSG_ITEM_PUSH_RESULT).empty());
}
