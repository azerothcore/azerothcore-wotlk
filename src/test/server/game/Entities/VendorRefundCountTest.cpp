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
#include <vector>

namespace
{
constexpr uint32 TEST_VENDOR_ENTRY = 900300;
constexpr uint32 TEST_EXTENDED_COST_ID = 9001;

constexpr uint32 TEST_CURRENCY_ITEM_ID = 900310;
constexpr uint32 TEST_REFUNDABLE_ITEM_ID = 900311;
constexpr uint32 TEST_REFUNDABLE_BUYCOUNT2_ID = 900312;
constexpr uint32 TEST_STACKABLE_REFUNDABLE_ID = 900313;
constexpr uint32 TEST_NON_REFUNDABLE_ITEM_ID = 900314;
constexpr uint32 TEST_NO_EXTENDED_COST_ITEM_ID = 900315;

constexpr uint32 TEST_ITEM_BUY_PRICE = 5000000;

struct BuyFailedEvent
{
    ObjectGuid VendorGuid;
    uint32 ItemId;
    uint8 Error;
};

struct BuySuccessEvent
{
    ObjectGuid VendorGuid;
    uint32 Slot;
    int32 NewCount;
    uint32 BoughtCount;
};

class VendorBuyPacketCapture : public ServerScript
{
public:
    VendorBuyPacketCapture() : ServerScript("VendorBuyPacketCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (!Capturing || session != Session)
            return;

        if (packet.GetOpcode() == SMSG_BUY_FAILED)
        {
            WorldPacket copy(packet);
            BuyFailedEvent ev{};
            copy >> ev.VendorGuid >> ev.ItemId >> ev.Error;
            BuyErrors.push_back(ev);
        }
        else if (packet.GetOpcode() == SMSG_BUY_ITEM)
        {
            WorldPacket copy(packet);
            BuySuccessEvent ev{};
            copy >> ev.VendorGuid >> ev.Slot >> ev.NewCount >> ev.BoughtCount;
            BuySuccesses.push_back(ev);
        }
        else if (packet.GetOpcode() == SMSG_INVENTORY_CHANGE_FAILURE)
        {
            WorldPacket copy(packet);
            uint8 err = 0;
            copy >> err;
            EquipErrors.push_back(err);
        }
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new VendorBuyPacketCapture();
    }

    static void Reset()
    {
        BuyErrors.clear();
        BuySuccesses.clear();
        EquipErrors.clear();
    }

    inline static VendorBuyPacketCapture* Instance = nullptr;
    inline static WorldSession* Session = nullptr;
    inline static bool Capturing = false;
    inline static std::vector<BuyFailedEvent> BuyErrors;
    inline static std::vector<BuySuccessEvent> BuySuccesses;
    inline static std::vector<uint8> EquipErrors;
};

ItemTemplate MakeVendorItemTemplate(uint32 entry, ItemFlags flags, ItemFlags2 flags2, uint32 buyCount,
                                    uint32 buyPrice, int32 stackable)
{
    ItemTemplate tmpl{};
    tmpl.ItemId = entry;
    tmpl.Class = ITEM_CLASS_MISC;
    tmpl.SubClass = 0;
    tmpl.InventoryType = INVTYPE_NON_EQUIP;
    tmpl.Quality = ITEM_QUALITY_NORMAL;
    tmpl.Flags = flags;
    tmpl.Flags2 = flags2;
    tmpl.BuyCount = buyCount;
    tmpl.BuyPrice = buyPrice;
    tmpl.Stackable = stackable;
    tmpl.AllowableClass = -1;
    tmpl.AllowableRace = -1;
    return tmpl;
}

class VendorRefundCountTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        VendorBuyPacketCapture::EnsureRegistered();

        EnsureExtendedCostEntry();

        _currencyTemplate = MakeVendorItemTemplate(TEST_CURRENCY_ITEM_ID, ItemFlags(0), ItemFlags2(0), 1, 0, 200);
        _refundableTemplate = MakeVendorItemTemplate(
            TEST_REFUNDABLE_ITEM_ID, ITEM_FLAG_ITEM_PURCHASE_RECORD, ITEM_FLAG2_DONT_IGNORE_BUY_PRICE,
            1, TEST_ITEM_BUY_PRICE, 1);
        _refundableBuyCount2Template = MakeVendorItemTemplate(
            TEST_REFUNDABLE_BUYCOUNT2_ID, ITEM_FLAG_ITEM_PURCHASE_RECORD, ITEM_FLAG2_DONT_IGNORE_BUY_PRICE,
            2, TEST_ITEM_BUY_PRICE, 1);
        _stackableRefundableTemplate = MakeVendorItemTemplate(
            TEST_STACKABLE_REFUNDABLE_ID, ITEM_FLAG_ITEM_PURCHASE_RECORD, ITEM_FLAG2_DONT_IGNORE_BUY_PRICE,
            1, TEST_ITEM_BUY_PRICE, 20);
        _nonRefundableTemplate = MakeVendorItemTemplate(
            TEST_NON_REFUNDABLE_ITEM_ID, ItemFlags(0), ITEM_FLAG2_DONT_IGNORE_BUY_PRICE, 1, 1000, 1);
        _noExtCostTemplate = MakeVendorItemTemplate(
            TEST_NO_EXTENDED_COST_ITEM_ID, ITEM_FLAG_ITEM_PURCHASE_RECORD, ItemFlags2(0), 1, 1000, 1);

        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        _oldTemplateSize = templates->size();
        if (templates->size() <= TEST_NO_EXTENDED_COST_ITEM_ID)
            templates->resize(TEST_NO_EXTENDED_COST_ITEM_ID + 1);

        (*templates)[TEST_CURRENCY_ITEM_ID] = &_currencyTemplate;
        (*templates)[TEST_REFUNDABLE_ITEM_ID] = &_refundableTemplate;
        (*templates)[TEST_REFUNDABLE_BUYCOUNT2_ID] = &_refundableBuyCount2Template;
        (*templates)[TEST_STACKABLE_REFUNDABLE_ID] = &_stackableRefundableTemplate;
        (*templates)[TEST_NON_REFUNDABLE_ITEM_ID] = &_nonRefundableTemplate;
        (*templates)[TEST_NO_EXTENDED_COST_ITEM_ID] = &_noExtCostTemplate;

        sObjectMgr->AddVendorItem(TEST_VENDOR_ENTRY, TEST_REFUNDABLE_ITEM_ID, 0, 0, TEST_EXTENDED_COST_ID, false);
        sObjectMgr->AddVendorItem(TEST_VENDOR_ENTRY, TEST_REFUNDABLE_BUYCOUNT2_ID, 0, 0, TEST_EXTENDED_COST_ID, false);
        sObjectMgr->AddVendorItem(TEST_VENDOR_ENTRY, TEST_STACKABLE_REFUNDABLE_ID, 0, 0, TEST_EXTENDED_COST_ID, false);
        sObjectMgr->AddVendorItem(TEST_VENDOR_ENTRY, TEST_NON_REFUNDABLE_ITEM_ID, 0, 0, TEST_EXTENDED_COST_ID, false);
        sObjectMgr->AddVendorItem(TEST_VENDOR_ENTRY, TEST_NO_EXTENDED_COST_ITEM_ID, 0, 0, 0, false);

        Buyer = CreateTestPlayer(9301, "VendorBuyer");
        Buyer->SetName("VendorBuyer");
        Buyer->SetByteValue(UNIT_FIELD_BYTES_0, 0, RACE_HUMAN);
        Buyer->SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_WARRIOR);
        Buyer->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
        Buyer->Relocate(0.0f, 0.0f, 0.0f, 0.0f);
        ObjectAccessor::AddObject<Player>(Buyer);

        Vendor = CreateTestCreature(9401, TEST_VENDOR_ENTRY, TEST_FACTION_HOSTILE_TO_MONSTERS);
        Vendor->SetEntry(TEST_VENDOR_ENTRY);
        Vendor->SetNpcFlag(UNIT_NPC_FLAG_VENDOR);
        Vendor->Relocate(1.0f, 0.0f, 0.0f, 0.0f);
        GetTestMap()->GetObjectsStore().Insert<Creature>(Vendor->GetGUID(), Vendor);

        VendorBuyPacketCapture::Session = Buyer->GetSession();
        VendorBuyPacketCapture::Reset();
        VendorBuyPacketCapture::Capturing = true;
    }

    void TearDown() override
    {
        VendorBuyPacketCapture::Capturing = false;
        VendorBuyPacketCapture::Session = nullptr;
        VendorBuyPacketCapture::Reset();

        GetTestMap()->GetObjectsStore().Remove<Creature>(Vendor->GetGUID());
        ObjectAccessor::RemoveObject<Player>(Buyer);

        sObjectMgr->RemoveVendorItem(TEST_VENDOR_ENTRY, TEST_REFUNDABLE_ITEM_ID, false);
        sObjectMgr->RemoveVendorItem(TEST_VENDOR_ENTRY, TEST_REFUNDABLE_BUYCOUNT2_ID, false);
        sObjectMgr->RemoveVendorItem(TEST_VENDOR_ENTRY, TEST_STACKABLE_REFUNDABLE_ID, false);
        sObjectMgr->RemoveVendorItem(TEST_VENDOR_ENTRY, TEST_NON_REFUNDABLE_ITEM_ID, false);
        sObjectMgr->RemoveVendorItem(TEST_VENDOR_ENTRY, TEST_NO_EXTENDED_COST_ITEM_ID, false);

        IntegrationTestFixture::TearDown();

        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        (*templates)[TEST_CURRENCY_ITEM_ID] = nullptr;
        (*templates)[TEST_REFUNDABLE_ITEM_ID] = nullptr;
        (*templates)[TEST_REFUNDABLE_BUYCOUNT2_ID] = nullptr;
        (*templates)[TEST_STACKABLE_REFUNDABLE_ID] = nullptr;
        (*templates)[TEST_NON_REFUNDABLE_ITEM_ID] = nullptr;
        (*templates)[TEST_NO_EXTENDED_COST_ITEM_ID] = nullptr;
        templates->resize(_oldTemplateSize);
    }

    void GiveCurrency(uint32 count)
    {
        ItemPosCountVec dest;
        ASSERT_EQ(Buyer->CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, TEST_CURRENCY_ITEM_ID, count), EQUIP_ERR_OK);
        ASSERT_NE(Buyer->StoreNewItem(dest, TEST_CURRENCY_ITEM_ID, true), nullptr);
    }

    void SendBuyItem(uint32 itemId, uint32 vendorSlotZeroBased, uint32 count)
    {
        WorldPacket raw(CMSG_BUY_ITEM, 8 + 4 + 4 + 4 + 1);
        raw << Vendor->GetGUID();
        raw << itemId;
        raw << uint32(vendorSlotZeroBased + 1);
        raw << count;
        raw << uint8(1);

        WorldPackets::Item::BuyItem packet(std::move(raw));
        packet.Read();
        Buyer->GetSession()->HandleBuyItemOpcode(packet);
    }

    void SendBuyItemInSlot(uint32 itemId, uint32 vendorSlotZeroBased, uint8 bagSlot, uint32 count)
    {
        WorldPacket raw(CMSG_BUY_ITEM_IN_SLOT, 8 + 4 + 4 + 8 + 1 + 4);
        raw << Vendor->GetGUID();
        raw << itemId;
        raw << uint32(vendorSlotZeroBased + 1);
        raw << Buyer->GetGUID();
        raw << bagSlot;
        raw << count;

        WorldPackets::Item::BuyItemInSlot packet(std::move(raw));
        packet.Read();
        Buyer->GetSession()->HandleBuyItemInSlotOpcode(packet);
    }

    TestPlayer* Buyer = nullptr;
    TestCreature* Vendor = nullptr;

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
        entry->reqitem[0] = TEST_CURRENCY_ITEM_ID;
        entry->reqitemcount[0] = 5;
        sItemExtendedCostStore.SetEntry(TEST_EXTENDED_COST_ID, entry);
    }

    ItemTemplate _currencyTemplate{};
    ItemTemplate _refundableTemplate{};
    ItemTemplate _refundableBuyCount2Template{};
    ItemTemplate _stackableRefundableTemplate{};
    ItemTemplate _nonRefundableTemplate{};
    ItemTemplate _noExtCostTemplate{};
    std::size_t _oldTemplateSize = 0;
};
} // namespace

// cppcheck-suppress syntaxError
TEST_F(VendorRefundCountTest, RefusesMultiCopyBuyOfRefundableItemBeforeCostCheck)
{
    SendBuyItem(TEST_REFUNDABLE_ITEM_ID, 0, 2);

    EXPECT_EQ(Buyer->GetItemCount(TEST_REFUNDABLE_ITEM_ID), 0u);
    EXPECT_TRUE(VendorBuyPacketCapture::BuySuccesses.empty());
    EXPECT_TRUE(VendorBuyPacketCapture::EquipErrors.empty());
    ASSERT_EQ(VendorBuyPacketCapture::BuyErrors.size(), 1u);
    EXPECT_EQ(VendorBuyPacketCapture::BuyErrors[0].VendorGuid, Vendor->GetGUID());
    EXPECT_EQ(VendorBuyPacketCapture::BuyErrors[0].ItemId, TEST_REFUNDABLE_ITEM_ID);
    EXPECT_EQ(VendorBuyPacketCapture::BuyErrors[0].Error, BUY_ERR_CANT_FIND_ITEM);
}

// cppcheck-suppress syntaxError
TEST_F(VendorRefundCountTest, RefusesMultiCopyBuyInSlotAndPreservesFunds)
{
    Buyer->SetMoney(TEST_ITEM_BUY_PRICE * 2);
    GiveCurrency(10);
    VendorBuyPacketCapture::Reset();

    SendBuyItemInSlot(TEST_REFUNDABLE_ITEM_ID, 0, INVENTORY_SLOT_ITEM_START, 2);

    EXPECT_EQ(Buyer->GetMoney(), TEST_ITEM_BUY_PRICE * 2);
    EXPECT_EQ(Buyer->GetItemCount(TEST_CURRENCY_ITEM_ID), 10u);
    EXPECT_EQ(Buyer->GetItemCount(TEST_REFUNDABLE_ITEM_ID), 0u);
    EXPECT_TRUE(VendorBuyPacketCapture::BuySuccesses.empty());
    EXPECT_TRUE(VendorBuyPacketCapture::EquipErrors.empty());
    ASSERT_EQ(VendorBuyPacketCapture::BuyErrors.size(), 1u);
    EXPECT_EQ(VendorBuyPacketCapture::BuyErrors[0].Error, BUY_ERR_CANT_FIND_ITEM);
}

// cppcheck-suppress syntaxError
TEST_F(VendorRefundCountTest, RefusesRefundableItemWhenBuyCountExceedsOne)
{
    SendBuyItem(TEST_REFUNDABLE_BUYCOUNT2_ID, 1, 1);

    EXPECT_EQ(Buyer->GetItemCount(TEST_REFUNDABLE_BUYCOUNT2_ID), 0u);
    EXPECT_TRUE(VendorBuyPacketCapture::EquipErrors.empty());
    ASSERT_EQ(VendorBuyPacketCapture::BuyErrors.size(), 1u);
    EXPECT_EQ(VendorBuyPacketCapture::BuyErrors[0].ItemId, TEST_REFUNDABLE_BUYCOUNT2_ID);
    EXPECT_EQ(VendorBuyPacketCapture::BuyErrors[0].Error, BUY_ERR_CANT_FIND_ITEM);
}

// cppcheck-suppress syntaxError
TEST_F(VendorRefundCountTest, AllowsSingleCopyBuyOfRefundableItemToReachCostCheck)
{
    GiveCurrency(5);
    VendorBuyPacketCapture::Reset();

    SendBuyItem(TEST_REFUNDABLE_ITEM_ID, 0, 1);

    EXPECT_TRUE(VendorBuyPacketCapture::EquipErrors.empty());
    ASSERT_EQ(VendorBuyPacketCapture::BuyErrors.size(), 1u);
    EXPECT_EQ(VendorBuyPacketCapture::BuyErrors[0].Error, BUY_ERR_NOT_ENOUGHT_MONEY);
}

// cppcheck-suppress syntaxError
TEST_F(VendorRefundCountTest, AllowsMultiCopyBuyOfStackableItemWithExtendedCost)
{
    Buyer->SetMoney(TEST_ITEM_BUY_PRICE * 2);
    GiveCurrency(10);
    VendorBuyPacketCapture::Reset();

    SendBuyItem(TEST_STACKABLE_REFUNDABLE_ID, 2, 2);

    EXPECT_EQ(Buyer->GetMoney(), 0u);
    EXPECT_EQ(Buyer->GetItemCount(TEST_CURRENCY_ITEM_ID), 0u);
    EXPECT_EQ(Buyer->GetItemCount(TEST_STACKABLE_REFUNDABLE_ID), 2u);
    EXPECT_TRUE(VendorBuyPacketCapture::BuyErrors.empty());
    EXPECT_TRUE(VendorBuyPacketCapture::EquipErrors.empty());
    ASSERT_EQ(VendorBuyPacketCapture::BuySuccesses.size(), 1u);
    EXPECT_EQ(VendorBuyPacketCapture::BuySuccesses[0].BoughtCount, 2u);
}

// cppcheck-suppress syntaxError
TEST_F(VendorRefundCountTest, AllowsMultiCopyBuyOfNonRefundableOnePerSlotItems)
{
    Buyer->SetMoney(4000);
    GiveCurrency(10);
    VendorBuyPacketCapture::Reset();

    SendBuyItem(TEST_NON_REFUNDABLE_ITEM_ID, 3, 2);
    SendBuyItem(TEST_NO_EXTENDED_COST_ITEM_ID, 4, 2);

    EXPECT_EQ(Buyer->GetMoney(), 0u);
    EXPECT_EQ(Buyer->GetItemCount(TEST_CURRENCY_ITEM_ID), 0u);
    EXPECT_EQ(Buyer->GetItemCount(TEST_NON_REFUNDABLE_ITEM_ID), 2u);
    EXPECT_EQ(Buyer->GetItemCount(TEST_NO_EXTENDED_COST_ITEM_ID), 2u);
    EXPECT_TRUE(VendorBuyPacketCapture::BuyErrors.empty());
    EXPECT_TRUE(VendorBuyPacketCapture::EquipErrors.empty());
    ASSERT_EQ(VendorBuyPacketCapture::BuySuccesses.size(), 2u);
}
