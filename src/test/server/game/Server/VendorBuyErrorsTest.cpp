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
#include "Creature.h"
#include "Define.h"
#include "Item.h"
#include "ItemPackets.h"
#include "ItemTemplate.h"
#include "ObjectAccessor.h"
#include "ObjectGuid.h"
#include "ObjectMgr.h"
#include "Opcodes.h"
#include "Player.h"
#include "ScriptDefines/ServerScript.h"
#include "SharedDefines.h"
#include "UnitDefines.h"
#include "UpdateFields.h"
#include "WorldPacket.h"
#include "WorldSession.h"

#include "IntegrationTestFixture.h"
#include <cstddef>
#include <utility>
#include <vector>

namespace
{
constexpr uint32 TEST_PLAIN_ITEM_ENTRY    = 904601; // vendor slot 1 (unlimited)
constexpr uint32 TEST_KEY_ITEM_ENTRY      = 904602; // vendor slot 2 (key)
constexpr uint32 TEST_LIMITED_ITEM_ENTRY  = 904603; // vendor slot 3 (maxcount 1)
constexpr uint32 TEST_STACK_LIMITED_ENTRY = 904604; // vendor slot 4 (maxcount 3, stackable)
constexpr uint32 TEST_VENDOR_ENTRY        = 904610;

constexpr uint32 TEST_ITEM_PRICE          = 100;
constexpr uint32 TEST_SELL_PRICE          = 25;
constexpr uint32 TEST_RESTOCK_SECONDS     = 3600;

struct BuyFailedPacket
{
    ObjectGuid VendorGuid;
    uint32 Slot = 0;
    uint8 Error = 0;
    std::size_t Size = 0;
};

struct SellItemPacket
{
    ObjectGuid VendorGuid;
    ObjectGuid ItemGuid;
    uint8 Error = 0;
    std::size_t Size = 0;
};

class VendorBuyErrorsCapture : public ServerScript
{
public:
    VendorBuyErrorsCapture() : ServerScript("VendorBuyErrorsCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (session != Session)
            return;

        WorldPacket copy(packet);
        if (packet.GetOpcode() == SMSG_BUY_FAILED)
        {
            BuyFailedPacket ev;
            ev.Size = packet.size();
            copy >> ev.VendorGuid >> ev.Slot >> ev.Error;
            BuyFailed.push_back(ev);
        }
        else if (packet.GetOpcode() == SMSG_SELL_ITEM)
        {
            SellItemPacket ev;
            ev.Size = packet.size();
            copy >> ev.VendorGuid >> ev.ItemGuid >> ev.Error;
            SellItems.push_back(ev);
        }
        else if (packet.GetOpcode() == SMSG_INVENTORY_CHANGE_FAILURE)
        {
            uint8 code = 0;
            copy >> code;
            EquipErrors.push_back(code);
        }
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new VendorBuyErrorsCapture();
    }

    static void Clear()
    {
        BuyFailed.clear();
        SellItems.clear();
        EquipErrors.clear();
    }

    inline static VendorBuyErrorsCapture* Instance = nullptr;
    inline static WorldSession* Session = nullptr;
    inline static std::vector<BuyFailedPacket> BuyFailed;
    inline static std::vector<SellItemPacket> SellItems;
    inline static std::vector<uint8> EquipErrors;
};

ItemTemplate MakeVendorItemTemplate(uint32 entry, uint32 itemClass, uint32 buyPrice, uint32 sellPrice,
    int32 stackable, uint32 bagFamily)
{
    ItemTemplate tmpl{};
    tmpl.ItemId = entry;
    tmpl.Class = itemClass;
    tmpl.InventoryType = INVTYPE_NON_EQUIP;
    tmpl.Quality = ITEM_QUALITY_NORMAL;
    tmpl.BuyCount = 1;
    tmpl.BuyPrice = buyPrice;
    tmpl.SellPrice = sellPrice;
    tmpl.Stackable = stackable;
    tmpl.AllowableClass = -1;
    tmpl.AllowableRace = -1;
    tmpl.BagFamily = bagFamily;
    return tmpl;
}

class VendorBuyErrorsTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        VendorBuyErrorsCapture::EnsureRegistered();

        _plainTemplate = MakeVendorItemTemplate(TEST_PLAIN_ITEM_ENTRY, ITEM_CLASS_MISC,
            TEST_ITEM_PRICE, TEST_SELL_PRICE, 20, 0);
        _keyTemplate = MakeVendorItemTemplate(TEST_KEY_ITEM_ENTRY, ITEM_CLASS_KEY,
            TEST_ITEM_PRICE, TEST_SELL_PRICE, 1, BAG_FAMILY_MASK_KEYS);
        _limitedTemplate = MakeVendorItemTemplate(TEST_LIMITED_ITEM_ENTRY, ITEM_CLASS_MISC,
            TEST_ITEM_PRICE, TEST_SELL_PRICE, 1, 0);
        _stackLimitedTemplate = MakeVendorItemTemplate(TEST_STACK_LIMITED_ENTRY, ITEM_CLASS_TRADE_GOODS,
            TEST_ITEM_PRICE, TEST_SELL_PRICE, 20, 0);

        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        _oldTemplateSize = templates->size();
        if (templates->size() <= TEST_STACK_LIMITED_ENTRY)
            templates->resize(TEST_STACK_LIMITED_ENTRY + 1);

        (*templates)[TEST_PLAIN_ITEM_ENTRY] = &_plainTemplate;
        (*templates)[TEST_KEY_ITEM_ENTRY] = &_keyTemplate;
        (*templates)[TEST_LIMITED_ITEM_ENTRY] = &_limitedTemplate;
        (*templates)[TEST_STACK_LIMITED_ENTRY] = &_stackLimitedTemplate;

        sObjectMgr->AddVendorItem(TEST_VENDOR_ENTRY, TEST_PLAIN_ITEM_ENTRY, 0, 0, 0, false);
        sObjectMgr->AddVendorItem(TEST_VENDOR_ENTRY, TEST_KEY_ITEM_ENTRY, 0, 0, 0, false);
        sObjectMgr->AddVendorItem(TEST_VENDOR_ENTRY, TEST_LIMITED_ITEM_ENTRY, 1, TEST_RESTOCK_SECONDS, 0, false);
        sObjectMgr->AddVendorItem(TEST_VENDOR_ENTRY, TEST_STACK_LIMITED_ENTRY, 3, TEST_RESTOCK_SECONDS, 0, false);

        Tester = CreateTestPlayer(9861, "VendorBuyErrTester");
        Tester->SetName("VendorBuyErrTester");
        Tester->SetByteValue(UNIT_FIELD_BYTES_0, 0, RACE_HUMAN);
        Tester->SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_PRIEST);
        Tester->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
        Tester->setTeamId(TEAM_ALLIANCE);
        Tester->SetLevel(80);
        Tester->SetMaxHealth(1000);
        Tester->SetHealth(1000);
        Tester->Relocate(0.0f, 0.0f, 0.0f, 0.0f);
        ObjectAccessor::AddObject<Player>(Tester);

        Vendor = CreateTestCreature(9862, TEST_VENDOR_ENTRY, TEST_FACTION_HOSTILE_TO_MONSTERS);
        Vendor->SetEntry(TEST_VENDOR_ENTRY);
        Vendor->ReplaceAllNpcFlags(UNIT_NPC_FLAG_VENDOR);
        Vendor->Relocate(1.0f, 0.0f, 0.0f, 0.0f);
        GetTestMap()->GetObjectsStore().Insert<Creature>(Vendor->GetGUID(), Vendor);

        VendorBuyErrorsCapture::Session = Tester->GetSession();
        VendorBuyErrorsCapture::Clear();
    }

    void TearDown() override
    {
        VendorBuyErrorsCapture::Session = nullptr;
        VendorBuyErrorsCapture::Clear();

        GetTestMap()->GetObjectsStore().Remove<Creature>(Vendor->GetGUID());
        ObjectAccessor::RemoveObject<Player>(Tester);

        sObjectMgr->RemoveVendorItem(TEST_VENDOR_ENTRY, TEST_PLAIN_ITEM_ENTRY, false);
        sObjectMgr->RemoveVendorItem(TEST_VENDOR_ENTRY, TEST_KEY_ITEM_ENTRY, false);
        sObjectMgr->RemoveVendorItem(TEST_VENDOR_ENTRY, TEST_LIMITED_ITEM_ENTRY, false);
        sObjectMgr->RemoveVendorItem(TEST_VENDOR_ENTRY, TEST_STACK_LIMITED_ENTRY, false);

        IntegrationTestFixture::TearDown();

        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        (*templates)[TEST_PLAIN_ITEM_ENTRY] = nullptr;
        (*templates)[TEST_KEY_ITEM_ENTRY] = nullptr;
        (*templates)[TEST_LIMITED_ITEM_ENTRY] = nullptr;
        (*templates)[TEST_STACK_LIMITED_ENTRY] = nullptr;
        templates->resize(_oldTemplateSize);
    }

    void SendBuy(uint32 itemId, uint32 oneBasedVendorSlot, uint32 count = 1)
    {
        WorldPacket raw(CMSG_BUY_ITEM, 8 + 4 + 4 + 4 + 1);
        raw << Vendor->GetGUID() << itemId << oneBasedVendorSlot << count << uint8(1);
        WorldPackets::Item::BuyItem packet(std::move(raw));
        packet.Read();
        Tester->GetSession()->HandleBuyItemOpcode(packet);
    }

    void SendBuyInSlot(uint32 itemId, uint32 oneBasedVendorSlot, ObjectGuid bagGuid, uint8 bagSlot, uint32 count = 1)
    {
        WorldPacket raw(CMSG_BUY_ITEM_IN_SLOT, 8 + 4 + 4 + 8 + 1 + 4);
        raw << Vendor->GetGUID() << itemId << oneBasedVendorSlot << bagGuid << bagSlot << count;
        WorldPackets::Item::BuyItemInSlot packet(std::move(raw));
        packet.Read();
        Tester->GetSession()->HandleBuyItemInSlotOpcode(packet);
    }

    void SendSell(ObjectGuid vendorGuid, ObjectGuid itemGuid)
    {
        WorldPacket raw(CMSG_SELL_ITEM, 8 + 8 + 4);
        raw << vendorGuid << itemGuid << uint32(0);
        WorldPackets::Item::SellItem packet(std::move(raw));
        packet.Read();
        Tester->GetSession()->HandleSellItemOpcode(packet);
    }

    void SendBuyback(ObjectGuid vendorGuid, uint32 slot)
    {
        WorldPacket raw(CMSG_BUYBACK_ITEM, 8 + 4);
        raw << vendorGuid << slot;
        WorldPackets::Item::BuybackItem packet(std::move(raw));
        packet.Read();
        Tester->GetSession()->HandleBuybackItem(packet);
    }

    TestPlayer* Tester = nullptr;
    TestCreature* Vendor = nullptr;

private:
    ItemTemplate _plainTemplate{};
    ItemTemplate _keyTemplate{};
    ItemTemplate _limitedTemplate{};
    ItemTemplate _stackLimitedTemplate{};
    std::size_t _oldTemplateSize = 0;
};
}

// cppcheck-suppress syntaxError
TEST_F(VendorBuyErrorsTest, BuyInSlotAllowsBackpackEndAndKeyringAndRefusesOtherRanges)
{
    Tester->SetMoney(TEST_ITEM_PRICE * 10);

    constexpr uint8 backpackSlot15 = INVENTORY_SLOT_ITEM_START + 14;
    constexpr uint8 backpackSlot16 = INVENTORY_SLOT_ITEM_START + 15;
    constexpr uint8 keyringFirst = KEYRING_SLOT_START;
    constexpr uint8 keyringLast = KEYRING_SLOT_END - 1;

    SendBuyInSlot(TEST_PLAIN_ITEM_ENTRY, 1, Tester->GetGUID(), backpackSlot15);
    SendBuyInSlot(TEST_PLAIN_ITEM_ENTRY, 1, Tester->GetGUID(), backpackSlot16);
    SendBuyInSlot(TEST_KEY_ITEM_ENTRY, 2, Tester->GetGUID(), keyringFirst);
    SendBuyInSlot(TEST_KEY_ITEM_ENTRY, 2, Tester->GetGUID(), keyringLast);

    Item* bp15 = Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, backpackSlot15);
    Item* bp16 = Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, backpackSlot16);
    Item* krFirst = Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, keyringFirst);
    Item* krLast = Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, keyringLast);

    ASSERT_NE(bp15, nullptr);
    ASSERT_NE(bp16, nullptr);
    ASSERT_NE(krFirst, nullptr);
    ASSERT_NE(krLast, nullptr);
    EXPECT_EQ(bp15->GetEntry(), TEST_PLAIN_ITEM_ENTRY);
    EXPECT_EQ(bp16->GetEntry(), TEST_PLAIN_ITEM_ENTRY);
    EXPECT_EQ(krFirst->GetEntry(), TEST_KEY_ITEM_ENTRY);
    EXPECT_EQ(krLast->GetEntry(), TEST_KEY_ITEM_ENTRY);
    EXPECT_EQ(Tester->GetMoney(), TEST_ITEM_PRICE * 6);

    uint32 const moneyAfterValidBuys = Tester->GetMoney();
    for (uint8 refusedSlot : { uint8(BANK_SLOT_ITEM_START), uint8(BANK_SLOT_BAG_START),
        uint8(BUYBACK_SLOT_START), uint8(CURRENCYTOKEN_SLOT_START) })
    {
        SendBuyInSlot(TEST_PLAIN_ITEM_ENTRY, 1, Tester->GetGUID(), refusedSlot);
        EXPECT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, refusedSlot), nullptr);
    }

    EXPECT_EQ(Tester->GetMoney(), moneyAfterValidBuys);
}

// cppcheck-suppress syntaxError
TEST_F(VendorBuyErrorsTest, BuyNonKeyIntoKeyringSendsBagError)
{
    Tester->SetMoney(TEST_ITEM_PRICE * 2);

    SendBuyInSlot(TEST_PLAIN_ITEM_ENTRY, 1, Tester->GetGUID(), KEYRING_SLOT_START);

    EXPECT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, KEYRING_SLOT_START), nullptr);
    EXPECT_EQ(Tester->GetMoney(), TEST_ITEM_PRICE * 2);
    ASSERT_EQ(VendorBuyErrorsCapture::EquipErrors.size(), 1u);
    EXPECT_EQ(VendorBuyErrorsCapture::EquipErrors[0], uint8(EQUIP_ERR_ITEM_DOESNT_GO_INTO_BAG));
}

// cppcheck-suppress syntaxError
TEST_F(VendorBuyErrorsTest, SoldOutBuyFailedSendsVendorSlotAndAlreadySold)
{
    Tester->SetMoney(TEST_ITEM_PRICE * 2);

    SendBuy(TEST_LIMITED_ITEM_ENTRY, 3, 1);
    ASSERT_EQ(Tester->GetItemCount(TEST_LIMITED_ITEM_ENTRY), 1u);
    VendorBuyErrorsCapture::Clear();

    SendBuy(TEST_LIMITED_ITEM_ENTRY, 3, 1);

    ASSERT_EQ(VendorBuyErrorsCapture::BuyFailed.size(), 1u);
    EXPECT_EQ(VendorBuyErrorsCapture::BuyFailed[0].VendorGuid, Vendor->GetGUID());
    EXPECT_EQ(VendorBuyErrorsCapture::BuyFailed[0].Slot, 3u);
    EXPECT_EQ(VendorBuyErrorsCapture::BuyFailed[0].Error, uint8(BUY_ERR_ITEM_ALREADY_SOLD));
    EXPECT_EQ(VendorBuyErrorsCapture::BuyFailed[0].Size, 13u);
}

// cppcheck-suppress syntaxError
TEST_F(VendorBuyErrorsTest, PartialLimitedStockSendsSoldOutWithVendorSlot)
{
    Tester->SetMoney(TEST_ITEM_PRICE * 10);

    SendBuy(TEST_STACK_LIMITED_ENTRY, 4, 5);

    ASSERT_EQ(VendorBuyErrorsCapture::BuyFailed.size(), 1u);
    EXPECT_EQ(VendorBuyErrorsCapture::BuyFailed[0].VendorGuid, Vendor->GetGUID());
    EXPECT_EQ(VendorBuyErrorsCapture::BuyFailed[0].Slot, 4u);
    EXPECT_EQ(VendorBuyErrorsCapture::BuyFailed[0].Error, uint8(BUY_ERR_ITEM_SOLD_OUT));
    EXPECT_EQ(Tester->GetItemCount(TEST_STACK_LIMITED_ENTRY), 0u);

    // Remaining stock is still purchasable.
    SendBuy(TEST_STACK_LIMITED_ENTRY, 4, 3);
    EXPECT_EQ(Tester->GetItemCount(TEST_STACK_LIMITED_ENTRY), 3u);
}

// cppcheck-suppress syntaxError
TEST_F(VendorBuyErrorsTest, OtherBuyFailuresSendVendorSlot)
{
    Tester->SetMoney(0);
    SendBuy(TEST_LIMITED_ITEM_ENTRY, 3, 1);

    ASSERT_EQ(VendorBuyErrorsCapture::BuyFailed.size(), 1u);
    EXPECT_EQ(VendorBuyErrorsCapture::BuyFailed[0].VendorGuid, Vendor->GetGUID());
    EXPECT_EQ(VendorBuyErrorsCapture::BuyFailed[0].Slot, 3u);
    EXPECT_EQ(VendorBuyErrorsCapture::BuyFailed[0].Error, uint8(BUY_ERR_NOT_ENOUGHT_MONEY));

    VendorBuyErrorsCapture::Clear();
    Tester->Relocate(100.0f, 0.0f, 0.0f, 0.0f);
    SendBuy(TEST_LIMITED_ITEM_ENTRY, 3, 1);

    ASSERT_EQ(VendorBuyErrorsCapture::BuyFailed.size(), 1u);
    EXPECT_EQ(VendorBuyErrorsCapture::BuyFailed[0].Slot, 3u);
    EXPECT_EQ(VendorBuyErrorsCapture::BuyFailed[0].Error, uint8(BUY_ERR_DISTANCE_TOO_FAR));
}

// cppcheck-suppress syntaxError
TEST_F(VendorBuyErrorsTest, CantFindVendorSellErrorSendsRequestedVendorGuid)
{
    ItemPosCountVec dest;
    ASSERT_EQ(Tester->CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, TEST_PLAIN_ITEM_ENTRY, 1), EQUIP_ERR_OK);
    Item* item = Tester->StoreNewItem(dest, TEST_PLAIN_ITEM_ENTRY, true);
    ASSERT_NE(item, nullptr);

    Tester->Relocate(100.0f, 0.0f, 0.0f, 0.0f);
    VendorBuyErrorsCapture::Clear();

    SendSell(Vendor->GetGUID(), item->GetGUID());
    SendBuyback(Vendor->GetGUID(), BUYBACK_SLOT_START);
    Tester->GetSession()->SendListInventory(Vendor->GetGUID());

    ASSERT_EQ(VendorBuyErrorsCapture::SellItems.size(), 3u);
    EXPECT_EQ(VendorBuyErrorsCapture::SellItems[0].VendorGuid, Vendor->GetGUID());
    EXPECT_EQ(VendorBuyErrorsCapture::SellItems[0].ItemGuid, item->GetGUID());
    EXPECT_EQ(VendorBuyErrorsCapture::SellItems[0].Error, uint8(SELL_ERR_CANT_FIND_VENDOR));
    EXPECT_EQ(VendorBuyErrorsCapture::SellItems[0].Size, 17u);

    EXPECT_EQ(VendorBuyErrorsCapture::SellItems[1].VendorGuid, Vendor->GetGUID());
    EXPECT_EQ(VendorBuyErrorsCapture::SellItems[1].ItemGuid, ObjectGuid::Empty);
    EXPECT_EQ(VendorBuyErrorsCapture::SellItems[1].Error, uint8(SELL_ERR_CANT_FIND_VENDOR));

    EXPECT_EQ(VendorBuyErrorsCapture::SellItems[2].VendorGuid, Vendor->GetGUID());
    EXPECT_EQ(VendorBuyErrorsCapture::SellItems[2].ItemGuid, ObjectGuid::Empty);
    EXPECT_EQ(VendorBuyErrorsCapture::SellItems[2].Error, uint8(SELL_ERR_CANT_FIND_VENDOR));
}
