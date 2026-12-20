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

#include "CharacterCache.h"
#include "DatabaseEnv.h"
#include "DBCStores.h"
#include "IntegrationTestFixture.h"
#include "Item.h"
#include "ItemPackets.h"
#include "ItemTemplate.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Opcodes.h"
#include "ScriptDefines/ServerScript.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include <cstring>
#include <string>
#include <vector>

namespace
{
constexpr uint32 TEST_LIST_ITEM_ENTRY       = 904101; // only on the gossip vendor list
constexpr uint32 TEST_OWN_ITEM_ENTRY        = 904102; // vendor B's own first item
constexpr uint32 TEST_CURRENCY_ENTRY        = 904103;
constexpr uint32 TEST_REFUNDABLE_ENTRY      = 904104; // vendor B's own second item
constexpr uint32 TEST_SELLABLE_ENTRY        = 904105;
constexpr uint32 TEST_VENDOR_A_ENTRY        = 904111;
constexpr uint32 TEST_VENDOR_B_ENTRY        = 904112;
constexpr uint32 TEST_GOSSIP_LIST_ENTRY     = 904113;
constexpr uint32 TEST_BANKER_ENTRY          = 904114;
constexpr uint32 TEST_MAILBOX_ENTRY         = 904115;
constexpr uint32 TEST_EXTENDED_COST_ID      = 9002;

constexpr uint32 TEST_ITEM_PRICE            = 100;
constexpr uint32 TEST_SELL_PRICE            = 50;
constexpr uint32 TEST_CURRENCY_COST         = 5;

constexpr uint8 BANK_SLOT = BANK_SLOT_ITEM_START;

class VendorBankPacketCapture : public ServerScript
{
public:
    VendorBankPacketCapture() : ServerScript("VendorBankPacketCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (session != Session)
            return;

        WorldPacket copy(packet);
        if (packet.GetOpcode() == SMSG_BUY_FAILED)
        {
            ObjectGuid vendor;
            uint32 item = 0;
            uint8 error = 0;
            copy >> vendor >> item >> error;
            BuyErrors.push_back(error);
        }
        else if (packet.GetOpcode() == SMSG_SELL_ITEM)
        {
            ObjectGuid vendor;
            ObjectGuid item;
            uint8 error = 0;
            copy >> vendor >> item >> error;
            SellErrors.push_back(error);
        }
        else if (packet.GetOpcode() == SMSG_SEND_MAIL_RESULT)
        {
            uint32 mailId = 0;
            uint32 action = 0;
            uint32 error = 0;
            copy >> mailId >> action >> error;
            MailResults.push_back(error);
        }
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new VendorBankPacketCapture();
    }

    static void Clear()
    {
        BuyErrors.clear();
        SellErrors.clear();
        MailResults.clear();
    }

    inline static VendorBankPacketCapture* Instance = nullptr;
    inline static WorldSession* Session = nullptr;
    inline static std::vector<uint8> BuyErrors;
    inline static std::vector<uint8> SellErrors;
    inline static std::vector<uint32> MailResults;
};

ItemTemplate MakeTemplate(uint32 entry, uint32 buyPrice, uint32 sellPrice, int32 stackable)
{
    ItemTemplate tmpl{};
    tmpl.ItemId = entry;
    tmpl.Class = ITEM_CLASS_MISC;
    tmpl.InventoryType = INVTYPE_NON_EQUIP;
    tmpl.Quality = ITEM_QUALITY_NORMAL;
    tmpl.BuyCount = 1;
    tmpl.BuyPrice = buyPrice;
    tmpl.SellPrice = sellPrice;
    tmpl.Stackable = stackable;
    tmpl.AllowableClass = -1;
    tmpl.AllowableRace = -1;
    return tmpl;
}

void DrainCharacterQueue()
{
    while (SQLOperation* op = CharacterDatabase.PopQueuedOperationForTest())
        delete op;
}

class VendorBankAccessTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        VendorBankPacketCapture::EnsureRegistered();
        CharacterDatabase.InitPreparedStatementSizesForTest(MAX_CHARACTERDATABASE_STATEMENTS, 32);
        DrainCharacterQueue();
        EnsureExtendedCostEntry();

        _listItemTemplate = MakeTemplate(TEST_LIST_ITEM_ENTRY, TEST_ITEM_PRICE, 0, 1);
        _ownItemTemplate = MakeTemplate(TEST_OWN_ITEM_ENTRY, TEST_ITEM_PRICE, 0, 1);
        _currencyTemplate = MakeTemplate(TEST_CURRENCY_ENTRY, 0, 0, 200);
        _refundableTemplate = MakeTemplate(TEST_REFUNDABLE_ENTRY, 0, 0, 1);
        _refundableTemplate.Flags = ITEM_FLAG_ITEM_PURCHASE_RECORD;
        _sellableTemplate = MakeTemplate(TEST_SELLABLE_ENTRY, 0, TEST_SELL_PRICE, 1);

        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        _oldTemplateSize = templates->size();
        if (templates->size() <= TEST_SELLABLE_ENTRY)
            templates->resize(TEST_SELLABLE_ENTRY + 1);

        (*templates)[TEST_LIST_ITEM_ENTRY] = &_listItemTemplate;
        (*templates)[TEST_OWN_ITEM_ENTRY] = &_ownItemTemplate;
        (*templates)[TEST_CURRENCY_ENTRY] = &_currencyTemplate;
        (*templates)[TEST_REFUNDABLE_ENTRY] = &_refundableTemplate;
        (*templates)[TEST_SELLABLE_ENTRY] = &_sellableTemplate;

        sObjectMgr->AddVendorItem(TEST_GOSSIP_LIST_ENTRY, TEST_LIST_ITEM_ENTRY, 0, 0, 0, false);
        sObjectMgr->AddVendorItem(TEST_VENDOR_B_ENTRY, TEST_OWN_ITEM_ENTRY, 0, 0, 0, false);
        sObjectMgr->AddVendorItem(TEST_VENDOR_B_ENTRY, TEST_REFUNDABLE_ENTRY, 0, 0, TEST_EXTENDED_COST_ID, false);

        Tester = CreateTestPlayer(9821, "VendorBankTester");
        Tester->SetName("VendorBankTester");
        Tester->SetByteValue(UNIT_FIELD_BYTES_0, 0, RACE_HUMAN);
        Tester->SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_WARRIOR);
        Tester->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
        Tester->setTeamId(TEAM_ALLIANCE);
        Tester->SetLevel(80);
        Tester->SetMaxHealth(1000);
        Tester->SetHealth(1000);
        Tester->Relocate(0.0f, 0.0f, 0.0f, 0.0f);
        ObjectAccessor::AddObject<Player>(Tester);

        VendorA = AddNpc(9831, TEST_VENDOR_A_ENTRY, UNIT_NPC_FLAG_GOSSIP | UNIT_NPC_FLAG_VENDOR, 1.0f, 0.0f);
        VendorB = AddNpc(9832, TEST_VENDOR_B_ENTRY, UNIT_NPC_FLAG_VENDOR, 2.0f, 0.0f);
        Banker = AddNpc(9833, TEST_BANKER_ENTRY, UNIT_NPC_FLAG_BANKER, 1.0f, 1.0f);
        Mailbox = AddNpc(9834, TEST_MAILBOX_ENTRY, UNIT_NPC_FLAG_MAILBOX, 0.0f, 1.0f);

        VendorBankPacketCapture::Session = Tester->GetSession();
        VendorBankPacketCapture::Clear();
    }

    void TearDown() override
    {
        VendorBankPacketCapture::Session = nullptr;
        VendorBankPacketCapture::Clear();

        for (TestCreature* npc : { VendorA, VendorB, Banker, Mailbox })
            GetTestMap()->GetObjectsStore().Remove<Creature>(npc->GetGUID());

        ObjectAccessor::RemoveObject<Player>(Tester);

        if (_receiverGuid)
            sCharacterCache->DeleteCharacterCacheEntry(_receiverGuid, "Receiver");

        sObjectMgr->RemoveVendorItem(TEST_GOSSIP_LIST_ENTRY, TEST_LIST_ITEM_ENTRY, false);
        sObjectMgr->RemoveVendorItem(TEST_VENDOR_B_ENTRY, TEST_OWN_ITEM_ENTRY, false);
        sObjectMgr->RemoveVendorItem(TEST_VENDOR_B_ENTRY, TEST_REFUNDABLE_ENTRY, false);

        DrainCharacterQueue();
        IntegrationTestFixture::TearDown();

        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        (*templates)[TEST_LIST_ITEM_ENTRY] = nullptr;
        (*templates)[TEST_OWN_ITEM_ENTRY] = nullptr;
        (*templates)[TEST_CURRENCY_ENTRY] = nullptr;
        (*templates)[TEST_REFUNDABLE_ENTRY] = nullptr;
        (*templates)[TEST_SELLABLE_ENTRY] = nullptr;
        templates->resize(_oldTemplateSize);
    }

    TestCreature* AddNpc(ObjectGuid::LowType guidLow, uint32 entry, uint32 npcFlags, float x, float y)
    {
        TestCreature* npc = CreateTestCreature(guidLow, entry, TEST_FACTION_HOSTILE_TO_MONSTERS);
        npc->SetEntry(entry);
        npc->ReplaceAllNpcFlags(NPCFlags(npcFlags));
        npc->Relocate(x, y, 0.0f, 0.0f);
        GetTestMap()->GetObjectsStore().Insert<Creature>(npc->GetGUID(), npc);
        return npc;
    }

    Item* AddToBackpack(uint32 entry, uint32 count)
    {
        ItemPosCountVec dest;
        if (Tester->CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, entry, count) != EQUIP_ERR_OK)
            return nullptr;

        return Tester->StoreNewItem(dest, entry, true);
    }

    // Moves a bag item into the first bank slot the way a visit to a banker does, then leaves no banker open.
    bool MoveToBank(Item* item)
    {
        Tester->SwapItem(item->GetPos(), uint16((INVENTORY_SLOT_BAG_0 << 8) | BANK_SLOT));
        VendorBankPacketCapture::Clear();
        return Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, BANK_SLOT) == item;
    }

    void SendBuy(Creature* vendor, uint32 itemId, uint32 vendorSlotZeroBased)
    {
        WorldPacket raw(CMSG_BUY_ITEM, 8 + 4 + 4 + 4 + 1);
        raw << vendor->GetGUID() << itemId << uint32(vendorSlotZeroBased + 1) << uint32(1) << uint8(1);
        WorldPackets::Item::BuyItem packet(std::move(raw));
        packet.Read();
        Tester->GetSession()->HandleBuyItemOpcode(packet);
    }

    void SendSell(Creature* vendor, Item* item)
    {
        WorldPacket raw(CMSG_SELL_ITEM, 8 + 8 + 4);
        raw << vendor->GetGUID() << item->GetGUID() << uint32(0);
        WorldPackets::Item::SellItem packet(std::move(raw));
        packet.Read();
        Tester->GetSession()->HandleSellItemOpcode(packet);
    }

    void SendRefund(ObjectGuid itemGuid)
    {
        WorldPacket raw(CMSG_ITEM_REFUND, 8);
        raw << itemGuid;
        WorldPackets::Item::ItemRefund packet(std::move(raw));
        packet.Read();
        Tester->GetSession()->HandleItemRefund(packet);
    }

    void SendMailWithItem(Item* item)
    {
        if (!_receiverGuid)
        {
            // Same account as the sender, so the faction check and the delivery delay don't apply.
            _receiverGuid = ObjectGuid::Create<HighGuid::Player>(9829);
            sCharacterCache->AddCharacterCacheEntry(_receiverGuid, Tester->GetSession()->GetAccountId(), "Receiver",
                                                    GENDER_MALE, RACE_HUMAN, CLASS_WARRIOR, 80);
        }

        WorldPacket pkt(CMSG_SEND_MAIL);
        pkt << Mailbox->GetGUID() << std::string("Receiver") << std::string("subject") << std::string("body");
        pkt << uint32(0) << uint32(0);
        pkt << uint8(1) << uint8(0) << item->GetGUID();
        pkt << uint32(0) << uint32(0) << uint64(0) << uint8(0);
        Tester->GetSession()->HandleSendMail(pkt);
    }

    // Buys the refundable item at vendor B after listing it, paying TEST_CURRENCY_COST currency.
    Item* BuyRefundable()
    {
        ItemPosCountVec dest;
        if (Tester->CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, TEST_CURRENCY_ENTRY, TEST_CURRENCY_COST) != EQUIP_ERR_OK)
            return nullptr;

        Tester->StoreNewItem(dest, TEST_CURRENCY_ENTRY, true);
        Tester->GetSession()->SendListInventory(VendorB->GetGUID());
        SendBuy(VendorB, TEST_REFUNDABLE_ENTRY, 1);

        Item* item = Tester->GetItemByEntry(TEST_REFUNDABLE_ENTRY);
        return item && item->IsRefundable() ? item : nullptr;
    }

    TestPlayer* Tester = nullptr;
    TestCreature* VendorA = nullptr;
    TestCreature* VendorB = nullptr;
    TestCreature* Banker = nullptr;
    TestCreature* Mailbox = nullptr;

private:
    static void EnsureExtendedCostEntry()
    {
        static bool initialized = false;
        if (initialized)
            return;

        initialized = true;
        auto* entry = new ItemExtendedCostEntry();
        std::memset(entry, 0, sizeof(ItemExtendedCostEntry));
        entry->ID = TEST_EXTENDED_COST_ID;
        entry->reqitem[0] = TEST_CURRENCY_ENTRY;
        entry->reqitemcount[0] = TEST_CURRENCY_COST;
        sItemExtendedCostStore.SetEntry(TEST_EXTENDED_COST_ID, entry);
    }

    ItemTemplate _listItemTemplate{};
    ItemTemplate _ownItemTemplate{};
    ItemTemplate _currencyTemplate{};
    ItemTemplate _refundableTemplate{};
    ItemTemplate _sellableTemplate{};
    ObjectGuid _receiverGuid;
    std::size_t _oldTemplateSize = 0;
};
}

// A list a gossip option opened at vendor A (another vendor entry's list) is bought from at vendor A only.
// cppcheck-suppress syntaxError
TEST_F(VendorBankAccessTest, GossipVendorListOnlyAppliesToItsVendor)
{
    Tester->SetMoney(TEST_ITEM_PRICE);
    Tester->GetSession()->SendListInventory(VendorA->GetGUID(), TEST_GOSSIP_LIST_ENTRY);

    SendBuy(VendorB, TEST_LIST_ITEM_ENTRY, 0);

    EXPECT_EQ(Tester->GetItemCount(TEST_LIST_ITEM_ENTRY), 0u);
    EXPECT_EQ(Tester->GetMoney(), TEST_ITEM_PRICE);
    ASSERT_EQ(VendorBankPacketCapture::BuyErrors.size(), 1u);
    EXPECT_EQ(VendorBankPacketCapture::BuyErrors[0], uint8(BUY_ERR_CANT_FIND_ITEM));

    SendBuy(VendorA, TEST_LIST_ITEM_ENTRY, 0);

    EXPECT_EQ(Tester->GetItemCount(TEST_LIST_ITEM_ENTRY), 1u);
    EXPECT_EQ(Tester->GetMoney(), 0u);
}

// The client asks for a refund only while a vendor window is open: the vendor whose list was sent must be in range.
// cppcheck-suppress syntaxError
TEST_F(VendorBankAccessTest, RefundNeedsTheListedVendorInRange)
{
    Item* item = BuyRefundable();
    ASSERT_NE(item, nullptr);
    ObjectGuid const itemGuid = item->GetGUID();
    ASSERT_EQ(Tester->GetItemCount(TEST_CURRENCY_ENTRY), 0u);

    Tester->Relocate(100.0f, 0.0f, 0.0f, 0.0f);
    SendRefund(itemGuid);

    EXPECT_EQ(Tester->GetItemByGuid(itemGuid), item);
    EXPECT_EQ(Tester->GetItemCount(TEST_CURRENCY_ENTRY), 0u);

    Tester->Relocate(0.0f, 0.0f, 0.0f, 0.0f);
    SendRefund(itemGuid);

    EXPECT_EQ(Tester->GetItemByGuid(itemGuid), nullptr);
    EXPECT_EQ(Tester->GetItemCount(TEST_CURRENCY_ENTRY), TEST_CURRENCY_COST);
}

// cppcheck-suppress syntaxError
TEST_F(VendorBankAccessTest, RefundOfBankItemNeedsBanker)
{
    Item* item = BuyRefundable();
    ASSERT_NE(item, nullptr);
    ObjectGuid const itemGuid = item->GetGUID();
    ASSERT_TRUE(MoveToBank(item));

    SendRefund(itemGuid);

    EXPECT_EQ(Tester->GetItemByGuid(itemGuid), item);
    EXPECT_EQ(Tester->GetItemCount(TEST_CURRENCY_ENTRY), 0u);

    Tester->GetSession()->SendShowBank(Banker->GetGUID());
    SendRefund(itemGuid);

    EXPECT_EQ(Tester->GetItemByGuid(itemGuid), nullptr);
    EXPECT_EQ(Tester->GetItemCount(TEST_CURRENCY_ENTRY), TEST_CURRENCY_COST);
}

// cppcheck-suppress syntaxError
TEST_F(VendorBankAccessTest, SellingBankItemNeedsBanker)
{
    Item* item = AddToBackpack(TEST_SELLABLE_ENTRY, 1);
    ASSERT_NE(item, nullptr);
    ASSERT_TRUE(MoveToBank(item));

    SendSell(VendorB, item);

    EXPECT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, BANK_SLOT), item);
    EXPECT_EQ(Tester->GetMoney(), 0u);
    ASSERT_EQ(VendorBankPacketCapture::SellErrors.size(), 1u);
    EXPECT_EQ(VendorBankPacketCapture::SellErrors[0], uint8(SELL_ERR_CANT_FIND_ITEM));

    Tester->GetSession()->SendShowBank(Banker->GetGUID());
    SendSell(VendorB, item);

    EXPECT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, BANK_SLOT), nullptr);
    EXPECT_EQ(Tester->GetMoney(), TEST_SELL_PRICE);
}

// cppcheck-suppress syntaxError
TEST_F(VendorBankAccessTest, MailingBankItemNeedsBanker)
{
    Item* item = AddToBackpack(TEST_SELLABLE_ENTRY, 1);
    ASSERT_NE(item, nullptr);
    ASSERT_TRUE(MoveToBank(item));
    Tester->SetMoney(1000);

    SendMailWithItem(item);

    EXPECT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, BANK_SLOT), item);
    EXPECT_EQ(Tester->GetMoney(), 1000u);
    ASSERT_EQ(VendorBankPacketCapture::MailResults.size(), 1u);
    EXPECT_EQ(VendorBankPacketCapture::MailResults[0], uint32(MAIL_ERR_MAIL_ATTACHMENT_INVALID));
}
