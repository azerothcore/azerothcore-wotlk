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

#include "Group.h"
#include "IntegrationTestFixture.h"
#include "ItemTemplate.h"
#include "LootMgr.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Opcodes.h"
#include "ScriptDefines/ServerScript.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include <vector>

namespace
{
constexpr uint32 TEST_LOOT_ITEM_ID = 900100;
constexpr uint32 TEST_QUEST_ITEM_A_ID = 900101;
constexpr uint32 TEST_QUEST_ITEM_B_ID = 900102;

struct LootErrorEvent
{
    ObjectGuid LootGuid;
    uint8 LootType;
    uint8 Error;
};

class MasterLootPacketCapture : public ServerScript
{
public:
    MasterLootPacketCapture() : ServerScript("MasterLootPacketCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (!Capturing || session != Session)
            return;

        if (packet.GetOpcode() == SMSG_LOOT_RESPONSE)
        {
            WorldPacket copy(packet);
            ObjectGuid guid;
            uint8 lootType = 0;
            copy >> guid >> lootType;
            uint8 error = 0;
            if (lootType == LOOT_NONE && copy.rpos() < copy.size())
                copy >> error;

            Errors.push_back({ guid, lootType, error });
        }
        else if (packet.GetOpcode() == SMSG_LOOT_REMOVED)
        {
            WorldPacket copy(packet);
            uint8 slot = 0;
            copy >> slot;
            RemovedSlots.push_back(slot);
        }
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new MasterLootPacketCapture();
    }

    inline static MasterLootPacketCapture* Instance = nullptr;
    inline static WorldSession* Session = nullptr;
    inline static bool Capturing = false;
    inline static std::vector<LootErrorEvent> Errors;
    inline static std::vector<uint8> RemovedSlots;
};

class MasterLootTestGroup : public Group
{
public:
    MasterLootTestGroup(Player* master, std::vector<Player*> const& members)
    {
        m_guid = ObjectGuid::Create<HighGuid::Group>(900200);
        m_leaderGuid = master->GetGUID();
        m_groupType = GROUPTYPE_NORMAL;
        m_lootMethod = MASTER_LOOT;
        m_masterLooterGuid = master->GetGUID();
        m_lootThreshold = ITEM_QUALITY_EPIC;

        for (Player* member : members)
        {
            m_memberSlots.push_back({ member->GetGUID(), member->GetName(), 0, 0, 0 });
            member->SetGroup(this, 0);
        }
    }

    void SetLootMethodForTest(LootMethod method) { m_lootMethod = method; }

    void AddActiveRoll(Loot* loot, LootItem const& li, uint8 slot)
    {
        Roll* roll = new Roll(ObjectGuid::Create<HighGuid::Item>(900500 + slot), li, false);
        roll->setLoot(loot);
        roll->itemSlot = slot;
        RollId.push_back(roll);
    }

    void ClearRollsForTest()
    {
        for (Roll* roll : RollId)
            delete roll;
        RollId.clear();
    }
};

ItemTemplate MakeTestItemTemplate(uint32 entry, ItemFlags2 flags2 = ItemFlags2(0),
                                  ItemFlagsCustom flagsCu = ItemFlagsCustom(0))
{
    ItemTemplate tmpl{};
    tmpl.ItemId = entry;
    tmpl.Class = ITEM_CLASS_TRADE_GOODS;
    tmpl.SubClass = 0;
    tmpl.InventoryType = INVTYPE_NON_EQUIP;
    tmpl.Quality = ITEM_QUALITY_EPIC;
    tmpl.Stackable = 20;
    tmpl.Flags2 = flags2;
    tmpl.FlagsCu = flagsCu;
    return tmpl;
}

class MasterLootGiveTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        MasterLootPacketCapture::EnsureRegistered();

        ON_CALL(*GetWorldMock(), getFloatConfig(CONFIG_GROUP_XP_DISTANCE)).WillByDefault(Return(74.0f));

        _itemTemplate = MakeTestItemTemplate(TEST_LOOT_ITEM_ID);
        _questItemATemplate = MakeTestItemTemplate(TEST_QUEST_ITEM_A_ID, ITEM_FLAG2_FACTION_HORDE);
        _questItemBTemplate = MakeTestItemTemplate(TEST_QUEST_ITEM_B_ID, ITEM_FLAG2_FACTION_ALLIANCE,
                                                   ITEM_FLAGS_CU_FOLLOW_LOOT_RULES);

        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        _oldTemplateSize = templates->size();
        if (templates->size() <= TEST_QUEST_ITEM_B_ID)
            templates->resize(TEST_QUEST_ITEM_B_ID + 1);

        (*templates)[TEST_LOOT_ITEM_ID] = &_itemTemplate;
        (*templates)[TEST_QUEST_ITEM_A_ID] = &_questItemATemplate;
        (*templates)[TEST_QUEST_ITEM_B_ID] = &_questItemBTemplate;

        Master = CreateTestPlayer(9101, "MasterLooter");
        Master->SetName("MasterLooter");
        Master->SetByteValue(UNIT_FIELD_BYTES_0, 0, RACE_HUMAN);
        Master->Relocate(0.0f, 0.0f, 0.0f, 0.0f);
        ObjectAccessor::AddObject<Player>(Master);

        Member = CreateTestPlayer(9102, "LootMember");
        Member->SetName("LootMember");
        Member->SetByteValue(UNIT_FIELD_BYTES_0, 0, RACE_HUMAN);
        Member->Relocate(5.0f, 0.0f, 0.0f, 0.0f);
        ObjectAccessor::AddObject<Player>(Member);

        FarMember = CreateTestPlayer(9103, "FarMember");
        FarMember->SetName("FarMember");
        FarMember->SetByteValue(UNIT_FIELD_BYTES_0, 0, RACE_HUMAN);
        FarMember->Relocate(150.0f, 0.0f, 0.0f, 0.0f);
        ObjectAccessor::AddObject<Player>(FarMember);

        GroupObj = std::make_unique<MasterLootTestGroup>(Master, std::vector<Player*>{ Master, Member, FarMember });

        Corpse = CreateTestCreature(9201, 15209, TEST_FACTION_HOSTILE_TO_ALL);
        Corpse->SetAlive(false);
        Corpse->Relocate(0.0f, 0.0f, 0.0f, 0.0f);
        GetTestMap()->GetObjectsStore().Insert<Creature>(Corpse->GetGUID(), Corpse);

        Master->SetLootGUID(Corpse->GetGUID());
        Corpse->loot.AddLooter(Master->GetGUID());

        MasterLootPacketCapture::Session = Master->GetSession();
        MasterLootPacketCapture::Errors.clear();
        MasterLootPacketCapture::RemovedSlots.clear();
        MasterLootPacketCapture::Capturing = true;
    }

    void TearDown() override
    {
        MasterLootPacketCapture::Capturing = false;
        MasterLootPacketCapture::Session = nullptr;
        MasterLootPacketCapture::Errors.clear();
        MasterLootPacketCapture::RemovedSlots.clear();

        if (GroupObj)
            GroupObj->ClearRollsForTest();

        Corpse->loot.clear();
        GetTestMap()->GetObjectsStore().Remove<Creature>(Corpse->GetGUID());

        for (TestPlayer* player : { Master, Member, FarMember })
        {
            player->SetGroup(nullptr);
            ObjectAccessor::RemoveObject<Player>(player);
        }

        GroupObj.reset();

        IntegrationTestFixture::TearDown();

        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        (*templates)[TEST_LOOT_ITEM_ID] = nullptr;
        (*templates)[TEST_QUEST_ITEM_A_ID] = nullptr;
        (*templates)[TEST_QUEST_ITEM_B_ID] = nullptr;
        templates->resize(_oldTemplateSize);
    }

    LootItem& AddNormalLootItem(uint32 itemId, bool blocked, bool looted = false, bool freeForAll = false)
    {
        LootItem li{};
        li.itemid = itemId;
        li.count = 1;
        li.is_looted = looted;
        li.is_blocked = blocked;
        li.freeforall = freeForAll;
        li.is_underthreshold = !blocked;
        li.is_counted = true;
        li.needs_quest = false;
        li.follow_loot_rules = false;
        Corpse->loot.items.push_back(li);
        if (!looted)
            ++Corpse->loot.unlootedCount;

        return Corpse->loot.items.back();
    }

    void SendMasterGive(uint8 slot, ObjectGuid targetGuid)
    {
        WorldPacket pkt(CMSG_LOOT_MASTER_GIVE, 8 + 1 + 8);
        pkt << Corpse->GetGUID();
        pkt << slot;
        pkt << targetGuid;
        Master->GetSession()->HandleLootMasterGiveOpcode(pkt);
    }

    TestPlayer* Master = nullptr;
    TestPlayer* Member = nullptr;
    TestPlayer* FarMember = nullptr;
    TestCreature* Corpse = nullptr;
    std::unique_ptr<MasterLootTestGroup> GroupObj;

private:
    ItemTemplate _itemTemplate{};
    ItemTemplate _questItemATemplate{};
    ItemTemplate _questItemBTemplate{};
    std::size_t _oldTemplateSize = 0;
};
} // namespace

// cppcheck-suppress syntaxError
TEST_F(MasterLootGiveTest, RefusesAlreadyLootedSlot)
{
    LootItem& item = AddNormalLootItem(TEST_LOOT_ITEM_ID, true, true);
    Corpse->loot.unlootedCount = 1;

    SendMasterGive(0, Member->GetGUID());

    EXPECT_EQ(Member->GetItemCount(TEST_LOOT_ITEM_ID), 0u);
    EXPECT_EQ(Corpse->loot.unlootedCount, 1u);
    EXPECT_TRUE(item.is_looted);
    ASSERT_EQ(MasterLootPacketCapture::Errors.size(), 1u);
    EXPECT_EQ(MasterLootPacketCapture::Errors[0].LootType, LOOT_NONE);
    EXPECT_EQ(MasterLootPacketCapture::Errors[0].Error, LOOT_ERROR_MASTER_OTHER);
}

// cppcheck-suppress syntaxError
TEST_F(MasterLootGiveTest, RefusesSecondGiveOnSameSlot)
{
    AddNormalLootItem(TEST_LOOT_ITEM_ID, true, false);

    SendMasterGive(0, Member->GetGUID());
    ASSERT_EQ(Member->GetItemCount(TEST_LOOT_ITEM_ID), 1u);
    ASSERT_EQ(Corpse->loot.unlootedCount, 0u);
    ASSERT_TRUE(MasterLootPacketCapture::Errors.empty());
    ASSERT_EQ(MasterLootPacketCapture::RemovedSlots, (std::vector<uint8>{ 0 }));

    SendMasterGive(0, Member->GetGUID());
    EXPECT_EQ(Member->GetItemCount(TEST_LOOT_ITEM_ID), 1u);
    EXPECT_EQ(Corpse->loot.unlootedCount, 0u);
    EXPECT_EQ(MasterLootPacketCapture::RemovedSlots, (std::vector<uint8>{ 0 }));
    ASSERT_EQ(MasterLootPacketCapture::Errors.size(), 1u);
    EXPECT_EQ(MasterLootPacketCapture::Errors[0].Error, LOOT_ERROR_MASTER_OTHER);
}

// cppcheck-suppress syntaxError
TEST_F(MasterLootGiveTest, RefusesFreeForAllSlot)
{
    LootItem& item = AddNormalLootItem(TEST_LOOT_ITEM_ID, false, false, true);

    SendMasterGive(0, Member->GetGUID());

    EXPECT_EQ(Member->GetItemCount(TEST_LOOT_ITEM_ID), 0u);
    EXPECT_FALSE(item.is_looted);
    EXPECT_EQ(Corpse->loot.unlootedCount, 1u);
    ASSERT_EQ(MasterLootPacketCapture::Errors.size(), 1u);
    EXPECT_EQ(MasterLootPacketCapture::Errors[0].Error, LOOT_ERROR_MASTER_OTHER);
}

// cppcheck-suppress syntaxError
TEST_F(MasterLootGiveTest, RefusesUnderThresholdUnblockedSlot)
{
    LootItem& item = AddNormalLootItem(TEST_LOOT_ITEM_ID, false, false, false);

    SendMasterGive(0, Member->GetGUID());

    EXPECT_EQ(Member->GetItemCount(TEST_LOOT_ITEM_ID), 0u);
    EXPECT_FALSE(item.is_looted);
    EXPECT_EQ(Corpse->loot.unlootedCount, 1u);
    ASSERT_EQ(MasterLootPacketCapture::Errors.size(), 1u);
    EXPECT_EQ(MasterLootPacketCapture::Errors[0].Error, LOOT_ERROR_MASTER_OTHER);
}

// cppcheck-suppress syntaxError
TEST_F(MasterLootGiveTest, RefusesSlotWithRollWinner)
{
    LootItem& item = AddNormalLootItem(TEST_LOOT_ITEM_ID, true, false);
    item.rollWinnerGUID = Member->GetGUID();

    SendMasterGive(0, Member->GetGUID());

    EXPECT_EQ(Member->GetItemCount(TEST_LOOT_ITEM_ID), 0u);
    EXPECT_FALSE(item.is_looted);
    ASSERT_EQ(MasterLootPacketCapture::Errors.size(), 1u);
    EXPECT_EQ(MasterLootPacketCapture::Errors[0].Error, LOOT_ERROR_MASTER_OTHER);
}

// cppcheck-suppress syntaxError
TEST_F(MasterLootGiveTest, RefusesSlotWithActiveRoll)
{
    LootItem& item = AddNormalLootItem(TEST_LOOT_ITEM_ID, true, false);
    GroupObj->AddActiveRoll(&Corpse->loot, item, 0);

    SendMasterGive(0, Member->GetGUID());

    EXPECT_EQ(Member->GetItemCount(TEST_LOOT_ITEM_ID), 0u);
    EXPECT_FALSE(item.is_looted);
    ASSERT_EQ(MasterLootPacketCapture::Errors.size(), 1u);
    EXPECT_EQ(MasterLootPacketCapture::Errors[0].Error, LOOT_ERROR_MASTER_OTHER);
}

// cppcheck-suppress syntaxError
TEST_F(MasterLootGiveTest, ResolvesQuestItemByMasterLooterSlot)
{
    // Build PlayerQuestItems while the group is not yet MASTER_LOOT so Master only gets quest_items[1]
    // (Alliance item), mapping client slot 0 (items.size() + 0) to quest_items[1] instead of quest_items[0].
    LootItem qA{};
    qA.itemid = TEST_QUEST_ITEM_A_ID;
    qA.count = 1;
    qA.needs_quest = false;
    qA.follow_loot_rules = false;

    LootItem qB{};
    qB.itemid = TEST_QUEST_ITEM_B_ID;
    qB.count = 1;
    qB.needs_quest = false;
    qB.follow_loot_rules = true;

    Corpse->loot.quest_items.push_back(qA);
    Corpse->loot.quest_items.push_back(qB);

    GroupObj->SetLootMethodForTest(GROUP_LOOT);
    Corpse->loot.FillNotNormalLootFor(Master);
    GroupObj->SetLootMethodForTest(MASTER_LOOT);

    // Master's slot 0 corresponds to quest_items[1] (TEST_QUEST_ITEM_B_ID).
    SendMasterGive(0, Member->GetGUID());

    EXPECT_EQ(Member->GetItemCount(TEST_QUEST_ITEM_B_ID), 1u);
    EXPECT_EQ(Member->GetItemCount(TEST_QUEST_ITEM_A_ID), 0u);
    EXPECT_TRUE(Corpse->loot.quest_items[1].is_looted);
    EXPECT_FALSE(Corpse->loot.quest_items[0].is_looted);
    EXPECT_EQ(MasterLootPacketCapture::RemovedSlots, (std::vector<uint8>{ 0 }));

    // Repeating the same quest slot must be refused.
    SendMasterGive(0, Member->GetGUID());
    EXPECT_EQ(Member->GetItemCount(TEST_QUEST_ITEM_B_ID), 1u);
    EXPECT_EQ(MasterLootPacketCapture::RemovedSlots, (std::vector<uint8>{ 0 }));
    ASSERT_EQ(MasterLootPacketCapture::Errors.size(), 1u);
    EXPECT_EQ(MasterLootPacketCapture::Errors[0].Error, LOOT_ERROR_MASTER_OTHER);
}

// cppcheck-suppress syntaxError
TEST_F(MasterLootGiveTest, GivesFollowLootRulesQuestItemWhenMasterLooterIsNotAllowed)
{
    // Master is Horde, Member is Alliance, and the quest item is Alliance-only with follow_loot_rules.
    Master->SetByteValue(UNIT_FIELD_BYTES_0, 0, RACE_ORC);

    LootItem qB{};
    qB.itemid = TEST_QUEST_ITEM_B_ID;
    qB.count = 1;
    qB.needs_quest = false;
    qB.follow_loot_rules = true;
    Corpse->loot.quest_items.push_back(qB);

    // Under MASTER_LOOT, FillQuestLoot adds quest_items to Master even though Master is not allowed.
    Corpse->loot.FillNotNormalLootFor(Master);
    Corpse->loot.FillNotNormalLootFor(Member);

    SendMasterGive(0, Member->GetGUID());

    EXPECT_EQ(Member->GetItemCount(TEST_QUEST_ITEM_B_ID), 1u);
    EXPECT_TRUE(Corpse->loot.quest_items[0].is_looted);
    EXPECT_TRUE(MasterLootPacketCapture::Errors.empty());
}

// cppcheck-suppress syntaxError
TEST_F(MasterLootGiveTest, RefusesOutOfRangeMemberInOpenWorld)
{
    LootItem& item = AddNormalLootItem(TEST_LOOT_ITEM_ID, true, false);

    SendMasterGive(0, FarMember->GetGUID());

    EXPECT_EQ(FarMember->GetItemCount(TEST_LOOT_ITEM_ID), 0u);
    EXPECT_FALSE(item.is_looted);
    ASSERT_EQ(MasterLootPacketCapture::Errors.size(), 1u);
    EXPECT_EQ(MasterLootPacketCapture::Errors[0].Error, LOOT_ERROR_MASTER_OTHER);
}

// cppcheck-suppress syntaxError
TEST_F(MasterLootGiveTest, RefusesDungeonMemberNotInAllowedLooters)
{
    GetTestMap()->SetIsDungeon(true);
    Corpse->AddAllowedLooter(Master->GetGUID());
    Corpse->AddAllowedLooter(Member->GetGUID());
    FarMember->Relocate(5.0f, 0.0f, 0.0f, 0.0f);

    LootItem& item = AddNormalLootItem(TEST_LOOT_ITEM_ID, true, false);

    SendMasterGive(0, FarMember->GetGUID());

    EXPECT_EQ(FarMember->GetItemCount(TEST_LOOT_ITEM_ID), 0u);
    EXPECT_FALSE(item.is_looted);
    ASSERT_EQ(MasterLootPacketCapture::Errors.size(), 1u);
    EXPECT_EQ(MasterLootPacketCapture::Errors[0].Error, LOOT_ERROR_MASTER_OTHER);
}

// cppcheck-suppress syntaxError
TEST_F(MasterLootGiveTest, AllowsDungeonMemberInAllowedLooters)
{
    GetTestMap()->SetIsDungeon(true);
    Corpse->AddAllowedLooter(Master->GetGUID());
    Corpse->AddAllowedLooter(Member->GetGUID());

    LootItem& item = AddNormalLootItem(TEST_LOOT_ITEM_ID, true, false);

    SendMasterGive(0, Member->GetGUID());

    EXPECT_EQ(Member->GetItemCount(TEST_LOOT_ITEM_ID), 1u);
    EXPECT_TRUE(item.is_looted);
    EXPECT_TRUE(MasterLootPacketCapture::Errors.empty());
}

// cppcheck-suppress syntaxError
TEST_F(MasterLootGiveTest, RefusesMemberWithPendingBind)
{
    GetTestMap()->SetIsDungeon(true);
    Member->SetPendingBind(1, 60000);

    LootItem& item = AddNormalLootItem(TEST_LOOT_ITEM_ID, true, false);

    SendMasterGive(0, Member->GetGUID());

    EXPECT_EQ(Member->GetItemCount(TEST_LOOT_ITEM_ID), 0u);
    EXPECT_FALSE(item.is_looted);
    ASSERT_EQ(MasterLootPacketCapture::Errors.size(), 1u);
    EXPECT_EQ(MasterLootPacketCapture::Errors[0].Error, LOOT_ERROR_MASTER_OTHER);
}
