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
#include "DBCStores.h"
#include "DBCStructure.h"
#include "Group.h"
#include "GroupMgr.h"
#include "Item.h"
#include "ItemTemplate.h"
#include "LootMgr.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Opcodes.h"
#include "Player.h"
#include "ScriptDefines/ServerScript.h"
#include "SharedDefines.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include <algorithm>
#include <cstddef>
#include <memory>
#include <utility>
#include <vector>

namespace
{
constexpr uint32 TEST_LOCKBOX_ID = 909100;
constexpr uint32 TEST_PLAIN_ITEM_ID = 909101;
constexpr uint32 TEST_BAD_LOCK_ITEM_ID = 909102;
constexpr uint32 TEST_LOOT_ITEM_ID = 909104;
constexpr uint32 TEST_QUEST_LOOT_ITEM_ID = 909105;
constexpr uint32 TEST_CURRENCY_TOKEN_ID = 909106;
constexpr uint32 TEST_LOCK_ID = 9091;
constexpr uint32 TEST_MISSING_LOCK_ID = 9092;

struct EquipErrorEvent
{
    uint8 Result = 0;
    ObjectGuid ItemGuid;
};

struct LootResponseEvent
{
    ObjectGuid LootGuid;
    uint8 LootType = 0;
    uint8 Error = 0;
};

class LootRefusedPacketCapture : public ServerScript
{
public:
    LootRefusedPacketCapture() : ServerScript("LootRefusedPacketCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (!Capturing)
            return;

        if (std::find(Sessions.begin(), Sessions.end(), session) == Sessions.end())
            return;

        WorldPacket copy(packet);
        uint16 const opcode = packet.GetOpcode();
        switch (opcode)
        {
            case SMSG_INVENTORY_CHANGE_FAILURE:
            {
                uint8 result = 0;
                ObjectGuid itemGuid;
                copy >> result;
                if (result != EQUIP_ERR_OK && copy.rpos() < copy.size())
                    copy >> itemGuid;

                EquipErrors.push_back({ result, itemGuid });
                Opcodes.push_back({ session, opcode });
                break;
            }
            case SMSG_LOOT_RESPONSE:
            {
                ObjectGuid guid;
                uint8 lootType = 0;
                uint8 error = 0;
                copy >> guid >> lootType;
                if (lootType == LOOT_NONE && copy.rpos() < copy.size())
                    copy >> error;

                Responses.push_back({ guid, lootType, error });
                Opcodes.push_back({ session, opcode });
                break;
            }
            case SMSG_LOOT_RELEASE_RESPONSE:
            {
                ObjectGuid guid;
                uint8 released = 0;
                copy >> guid >> released;
                if (released)
                {
                    Releases.push_back({ session, guid });
                    Opcodes.push_back({ session, opcode });
                }
                break;
            }
            case SMSG_LOOT_REMOVED:
            {
                uint8 slot = 0;
                copy >> slot;
                RemovedSlots.push_back({ session, slot });
                Opcodes.push_back({ session, opcode });
                break;
            }
            default:
                break;
        }
    }

    static void Start(std::vector<WorldSession*> sessions)
    {
        static auto* instance = new LootRefusedPacketCapture();
        (void)instance;
        Sessions = std::move(sessions);
        Clear();
        Capturing = true;
    }

    static void Clear()
    {
        EquipErrors.clear();
        Responses.clear();
        Releases.clear();
        RemovedSlots.clear();
        Opcodes.clear();
    }

    static void Stop()
    {
        Capturing = false;
        Sessions.clear();
        Clear();
    }

    static std::vector<uint16> OpcodesFor(WorldSession const* session)
    {
        std::vector<uint16> result;
        for (auto const& entry : Opcodes)
            if (entry.first == session)
                result.push_back(entry.second);

        return result;
    }

    static std::vector<ObjectGuid> ReleasesFor(WorldSession const* session)
    {
        std::vector<ObjectGuid> result;
        for (auto const& entry : Releases)
            if (entry.first == session)
                result.push_back(entry.second);

        return result;
    }

    static std::vector<uint8> RemovedSlotsFor(WorldSession const* session)
    {
        std::vector<uint8> result;
        for (auto const& entry : RemovedSlots)
            if (entry.first == session)
                result.push_back(entry.second);

        return result;
    }

    inline static bool Capturing = false;
    inline static std::vector<WorldSession*> Sessions;
    inline static std::vector<EquipErrorEvent> EquipErrors;
    inline static std::vector<LootResponseEvent> Responses;
    inline static std::vector<std::pair<WorldSession*, ObjectGuid>> Releases;
    inline static std::vector<std::pair<WorldSession*, uint8>> RemovedSlots;
    inline static std::vector<std::pair<WorldSession*, uint16>> Opcodes;
};

class LootRefusedTestGroup : public Group
{
public:
    LootRefusedTestGroup(Player* leader, std::vector<Player*> const& members, LootMethod method)
    {
        m_guid = ObjectGuid::Create<HighGuid::Group>(909200);
        m_leaderGuid = leader->GetGUID();
        m_groupType = GROUPTYPE_NORMAL;
        m_lootMethod = method;
        m_masterLooterGuid = leader->GetGUID();
        m_lootThreshold = ITEM_QUALITY_UNCOMMON;

        for (Player* member : members)
        {
            m_memberSlots.push_back({ member->GetGUID(), member->GetName(), 0, 0, 0 });
            member->SetGroup(this, 0);
        }
    }

    void SetMasterLooterForTest(ObjectGuid guid) { m_masterLooterGuid = guid; }
};

ItemTemplate MakeItemTemplate(uint32 entry, ItemFlags flags, uint32 lockId = 0, uint32 bagFamily = 0)
{
    ItemTemplate tmpl{};
    tmpl.ItemId = entry;
    tmpl.Class = ITEM_CLASS_MISC;
    tmpl.InventoryType = INVTYPE_NON_EQUIP;
    tmpl.Quality = ITEM_QUALITY_EPIC;
    tmpl.Stackable = 20;
    tmpl.Flags = flags;
    tmpl.LockID = lockId;
    tmpl.BagFamily = bagFamily;
    tmpl.AllowableClass = uint32(-1);
    tmpl.AllowableRace = uint32(-1);
    return tmpl;
}

LootItem MakeLootItem(uint32 itemId, uint32 itemIndex, bool needsQuest = false, bool blocked = false,
                      bool freeForAll = false)
{
    LootItem li{};
    li.itemid = itemId;
    li.itemIndex = itemIndex;
    li.count = 1;
    li.is_looted = false;
    li.is_blocked = blocked;
    li.freeforall = freeForAll;
    li.is_underthreshold = false;
    li.is_counted = true;
    li.needs_quest = needsQuest;
    li.follow_loot_rules = false;
    return li;
}

class LootRefusedStateTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        auto* lock = new LockEntry{};
        lock->ID = TEST_LOCK_ID;
        sLockStore.SetEntry(TEST_LOCK_ID, lock);
        sLockStore.SetEntry(TEST_MISSING_LOCK_ID, nullptr);

        _lockboxTemplate = MakeItemTemplate(TEST_LOCKBOX_ID, ITEM_FLAG_HAS_LOOT, TEST_LOCK_ID);
        _plainItemTemplate = MakeItemTemplate(TEST_PLAIN_ITEM_ID, ItemFlags(0));
        _badLockTemplate = MakeItemTemplate(TEST_BAD_LOCK_ITEM_ID, ITEM_FLAG_HAS_LOOT, TEST_MISSING_LOCK_ID);
        _lootItemTemplate = MakeItemTemplate(TEST_LOOT_ITEM_ID, ItemFlags(0));
        _questLootTemplate = MakeItemTemplate(TEST_QUEST_LOOT_ITEM_ID, ItemFlags(0));
        _currencyTemplate = MakeItemTemplate(TEST_CURRENCY_TOKEN_ID, ItemFlags(0), 0, BAG_FAMILY_MASK_CURRENCY_TOKENS);

        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        _oldTemplateSize = templates->size();
        if (templates->size() <= TEST_CURRENCY_TOKEN_ID)
            templates->resize(TEST_CURRENCY_TOKEN_ID + 1, nullptr);

        (*templates)[TEST_LOCKBOX_ID] = &_lockboxTemplate;
        (*templates)[TEST_PLAIN_ITEM_ID] = &_plainItemTemplate;
        (*templates)[TEST_BAD_LOCK_ITEM_ID] = &_badLockTemplate;
        (*templates)[TEST_LOOT_ITEM_ID] = &_lootItemTemplate;
        (*templates)[TEST_QUEST_LOOT_ITEM_ID] = &_questLootTemplate;
        (*templates)[TEST_CURRENCY_TOKEN_ID] = &_currencyTemplate;

        Looter = CreateMember(909301, "RefusedLooter");
        Member = CreateMember(909302, "RefusedMember");

        DeadMob = CreateDeadCreature(909310);
        OtherMob = CreateDeadCreature(909311);

        LootRefusedPacketCapture::Start({ Looter->GetSession(), Member->GetSession() });
    }

    void TearDown() override
    {
        LootRefusedPacketCapture::Stop();

        if (GroupObj)
        {
            sGroupMgr->RemoveGroup(GroupObj.get());
            GroupObj.reset();
        }

        for (TestCreature* creature : { DeadMob, OtherMob })
        {
            creature->loot.clear();
            GetTestMap()->GetObjectsStore().Remove<Creature>(creature->GetGUID());
        }

        for (TestPlayer* player : { Looter, Member })
        {
            player->SetGroup(nullptr);
            ObjectAccessor::RemoveObject<Player>(player);
        }

        sLockStore.SetEntry(TEST_LOCK_ID, nullptr);

        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        for (uint32 id : { TEST_LOCKBOX_ID, TEST_PLAIN_ITEM_ID, TEST_BAD_LOCK_ITEM_ID, TEST_LOOT_ITEM_ID,
                           TEST_QUEST_LOOT_ITEM_ID, TEST_CURRENCY_TOKEN_ID })
            (*templates)[id] = nullptr;

        templates->resize(_oldTemplateSize);

        IntegrationTestFixture::TearDown();
    }

    TestPlayer* CreateMember(ObjectGuid::LowType guidLow, char const* name)
    {
        TestPlayer* player = CreateTestPlayer(guidLow, name);
        player->SetName(name);
        player->SetLevel(80);
        player->Relocate(0.0f, 0.0f, 0.0f, 0.0f);
        ObjectAccessor::AddObject<Player>(player);
        return player;
    }

    TestCreature* CreateDeadCreature(ObjectGuid::LowType guidLow)
    {
        TestCreature* creature = CreateTestCreature(guidLow, 15209, TEST_FACTION_HOSTILE_TO_ALL);
        creature->SetAlive(false);
        creature->Relocate(1.0f, 0.0f, 0.0f, 0.0f);
        creature->SetDynamicFlag(UNIT_DYNFLAG_LOOTABLE);
        creature->loot.sourceWorldObjectGUID = creature->GetGUID();
        creature->loot.loot_type = LOOT_CORPSE;
        GetTestMap()->GetObjectsStore().Insert<Creature>(creature->GetGUID(), creature);
        return creature;
    }

    void FormGroup(LootMethod method)
    {
        GroupObj = std::make_unique<LootRefusedTestGroup>(Looter, std::vector<Player*>{ Looter, Member }, method);
        sGroupMgr->AddGroup(GroupObj.get());
    }

    Item* PlaceItemInBackpack(TestPlayer* owner, ObjectGuid::LowType guidLow, uint32 entry, uint8 slot)
    {
        Item* item = new Item();
        EXPECT_TRUE(item->Create(guidLow, entry, owner));
        item->SetCount(1);
        owner->VisualizeItem(slot, item);
        return item;
    }

    static void SendOpenItem(TestPlayer* player, uint8 slot)
    {
        WorldPacket pkt(CMSG_OPEN_ITEM, 2);
        pkt << uint8(INVENTORY_SLOT_BAG_0) << slot;
        player->GetSession()->HandleOpenItemOpcode(pkt);
    }

    static void SendLoot(TestPlayer* player, ObjectGuid guid)
    {
        WorldPacket pkt(CMSG_LOOT, 8);
        pkt << guid;
        player->GetSession()->HandleLootOpcode(pkt);
    }

    static void SendAutostoreLootItem(TestPlayer* player, uint8 slot)
    {
        WorldPacket pkt(CMSG_AUTOSTORE_LOOT_ITEM, 1);
        pkt << slot;
        player->GetSession()->HandleAutostoreLootItemOpcode(pkt);
    }

    static void SendMasterGive(TestPlayer* player, ObjectGuid lootGuid, uint8 slot, ObjectGuid targetGuid)
    {
        WorldPacket pkt(CMSG_LOOT_MASTER_GIVE, 8 + 1 + 8);
        pkt << lootGuid << slot << targetGuid;
        player->GetSession()->HandleLootMasterGiveOpcode(pkt);
    }

    TestPlayer* Looter = nullptr;
    TestPlayer* Member = nullptr;
    TestCreature* DeadMob = nullptr;
    TestCreature* OtherMob = nullptr;
    std::unique_ptr<LootRefusedTestGroup> GroupObj;

private:
    ItemTemplate _lockboxTemplate{};
    ItemTemplate _plainItemTemplate{};
    ItemTemplate _badLockTemplate{};
    ItemTemplate _lootItemTemplate{};
    ItemTemplate _questLootTemplate{};
    ItemTemplate _currencyTemplate{};
    std::size_t _oldTemplateSize = 0;
};
} // namespace

TEST_F(LootRefusedStateTest, LockedLockboxAndOpenItemRefusalsSendErrorThenRelease)
{
    Item* lockbox = PlaceItemInBackpack(Looter, 909401, TEST_LOCKBOX_ID, INVENTORY_SLOT_ITEM_START);
    ASSERT_TRUE(lockbox->IsLocked());

    SendOpenItem(Looter, INVENTORY_SLOT_ITEM_START);

    EXPECT_TRUE(Looter->GetLootGUID().IsEmpty());
    ASSERT_EQ(LootRefusedPacketCapture::EquipErrors.size(), 1u);
    EXPECT_EQ(LootRefusedPacketCapture::EquipErrors[0].Result, uint8(EQUIP_ERR_ITEM_LOCKED));
    EXPECT_EQ(LootRefusedPacketCapture::EquipErrors[0].ItemGuid, lockbox->GetGUID());
    EXPECT_EQ(LootRefusedPacketCapture::ReleasesFor(Looter->GetSession()),
              (std::vector<ObjectGuid>{ lockbox->GetGUID() }));
    EXPECT_EQ(LootRefusedPacketCapture::OpcodesFor(Looter->GetSession()),
              (std::vector<uint16>{ SMSG_INVENTORY_CHANGE_FAILURE, SMSG_LOOT_RELEASE_RESPONSE }));

    // Non-openable item and missing lock entry must also release after the equip error.
    Item* plainItem = PlaceItemInBackpack(Looter, 909402, TEST_PLAIN_ITEM_ID, INVENTORY_SLOT_ITEM_START + 1);
    LootRefusedPacketCapture::Clear();
    SendOpenItem(Looter, INVENTORY_SLOT_ITEM_START + 1);

    ASSERT_EQ(LootRefusedPacketCapture::EquipErrors.size(), 1u);
    EXPECT_EQ(LootRefusedPacketCapture::EquipErrors[0].Result, uint8(EQUIP_ERR_CANT_DO_RIGHT_NOW));
    EXPECT_EQ(LootRefusedPacketCapture::ReleasesFor(Looter->GetSession()),
              (std::vector<ObjectGuid>{ plainItem->GetGUID() }));
    EXPECT_EQ(LootRefusedPacketCapture::OpcodesFor(Looter->GetSession()),
              (std::vector<uint16>{ SMSG_INVENTORY_CHANGE_FAILURE, SMSG_LOOT_RELEASE_RESPONSE }));

    Item* badLockItem = PlaceItemInBackpack(Looter, 909403, TEST_BAD_LOCK_ITEM_ID, INVENTORY_SLOT_ITEM_START + 2);
    LootRefusedPacketCapture::Clear();
    SendOpenItem(Looter, INVENTORY_SLOT_ITEM_START + 2);

    ASSERT_EQ(LootRefusedPacketCapture::EquipErrors.size(), 1u);
    EXPECT_EQ(LootRefusedPacketCapture::EquipErrors[0].Result, uint8(EQUIP_ERR_ITEM_LOCKED));
    EXPECT_EQ(LootRefusedPacketCapture::ReleasesFor(Looter->GetSession()),
              (std::vector<ObjectGuid>{ badLockItem->GetGUID() }));
    EXPECT_EQ(LootRefusedPacketCapture::OpcodesFor(Looter->GetSession()),
              (std::vector<uint16>{ SMSG_INVENTORY_CHANGE_FAILURE, SMSG_LOOT_RELEASE_RESPONSE }));
}

TEST_F(LootRefusedStateTest, RefusedItemIsHiddenAndAutoLootGoesOn)
{
    FormGroup(FREE_FOR_ALL);
    DeadMob->SetLootRecipient(Looter, true);
    DeadMob->loot.gold = 50;
    DeadMob->loot.items.push_back(MakeLootItem(TEST_QUEST_LOOT_ITEM_ID, 0, true));
    DeadMob->loot.items.push_back(MakeLootItem(TEST_LOOT_ITEM_ID, 1));
    DeadMob->loot.unlootedCount = 2;

    SendLoot(Looter, DeadMob->GetGUID());
    SendLoot(Member, DeadMob->GetGUID());
    ASSERT_EQ(Looter->GetLootGUID(), DeadMob->GetGUID());
    ASSERT_EQ(Member->GetLootGUID(), DeadMob->GetGUID());

    // Auto-loot asks for every item without waiting for an answer
    LootRefusedPacketCapture::Clear();
    SendAutostoreLootItem(Looter, 0);
    SendAutostoreLootItem(Looter, 1);

    EXPECT_EQ(Looter->GetItemCount(TEST_QUEST_LOOT_ITEM_ID), 0u);
    EXPECT_EQ(Looter->GetItemCount(TEST_LOOT_ITEM_ID), 1u);
    EXPECT_EQ(LootRefusedPacketCapture::RemovedSlotsFor(Looter->GetSession()), (std::vector<uint8>{ 0, 1 }));
    EXPECT_TRUE(LootRefusedPacketCapture::ReleasesFor(Looter->GetSession()).empty());
    EXPECT_EQ(Looter->GetLootGUID(), DeadMob->GetGUID());

    // The refused item stays for the others
    EXPECT_FALSE(DeadMob->loot.items[0].is_looted);
    EXPECT_EQ(LootRefusedPacketCapture::RemovedSlotsFor(Member->GetSession()), (std::vector<uint8>{ 1 }));
    EXPECT_EQ(DeadMob->loot.gold, 50u);

    // An item that is gone already is not hidden again
    LootRefusedPacketCapture::Clear();
    SendAutostoreLootItem(Looter, 1);
    EXPECT_TRUE(LootRefusedPacketCapture::OpcodesFor(Looter->GetSession()).empty());
}

TEST_F(LootRefusedStateTest, StoreLootItemForUnrelatedLootDoesNotCloseOpenWindow)
{
    DeadMob->SetLootRecipient(Looter, false);
    DeadMob->loot.gold = 25;
    SendLoot(Looter, DeadMob->GetGUID());
    ASSERT_EQ(Looter->GetLootGUID(), DeadMob->GetGUID());

    OtherMob->loot.items.push_back(MakeLootItem(TEST_CURRENCY_TOKEN_ID, 0, false, true, true));
    OtherMob->loot.unlootedCount = 1;

    LootRefusedPacketCapture::Clear();
    OtherMob->loot.FillNotNormalLootFor(Looter, OtherMob);

    EXPECT_EQ(Looter->GetLootGUID(), DeadMob->GetGUID());
    EXPECT_TRUE(DeadMob->loot.HasLooter(Looter->GetGUID()));
    EXPECT_TRUE(LootRefusedPacketCapture::ReleasesFor(Looter->GetSession()).empty());
}

TEST_F(LootRefusedStateTest, MasterLootGiveAfterLooterChangeKeepsWindowInSync)
{
    FormGroup(MASTER_LOOT);
    DeadMob->SetLootRecipient(Looter, true);
    DeadMob->loot.items.push_back(MakeLootItem(TEST_LOOT_ITEM_ID, 0, false, true));
    DeadMob->loot.unlootedCount = 1;
    DeadMob->loot.AddLooter(Looter->GetGUID());
    Looter->SetLootGUID(DeadMob->GetGUID());

    // Mismatched loot guid must not send an error that would clear the active looting state.
    LootRefusedPacketCapture::Clear();
    SendMasterGive(Looter, OtherMob->GetGUID(), 0, Member->GetGUID());

    EXPECT_TRUE(LootRefusedPacketCapture::Responses.empty());
    EXPECT_EQ(Looter->GetLootGUID(), DeadMob->GetGUID());

    // After the master looter changes, refusing an open-window give must send LOOT_ERROR_MASTER_OTHER.
    GroupObj->SetMasterLooterForTest(Member->GetGUID());
    LootRefusedPacketCapture::Clear();
    SendMasterGive(Looter, DeadMob->GetGUID(), 0, Member->GetGUID());

    EXPECT_FALSE(DeadMob->loot.items[0].is_looted);
    EXPECT_EQ(Member->GetItemCount(TEST_LOOT_ITEM_ID), 0u);
    EXPECT_EQ(Looter->GetLootGUID(), DeadMob->GetGUID());
    EXPECT_TRUE(LootRefusedPacketCapture::ReleasesFor(Looter->GetSession()).empty());
    ASSERT_EQ(LootRefusedPacketCapture::Responses.size(), 1u);
    EXPECT_EQ(LootRefusedPacketCapture::Responses[0].LootGuid, DeadMob->GetGUID());
    EXPECT_EQ(LootRefusedPacketCapture::Responses[0].LootType, LOOT_NONE);
    EXPECT_EQ(LootRefusedPacketCapture::Responses[0].Error, uint8(LOOT_ERROR_MASTER_OTHER));
}
