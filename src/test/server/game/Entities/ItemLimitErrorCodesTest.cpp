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
#include "TestPlayer.h"
#include "TradeData.h"
#include "Unit.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include <cstring>
#include <utility>
#include <vector>

namespace
{
constexpr uint32 TEST_ARENA_VENDOR_ENTRY = 900500;
constexpr uint32 TEST_ARENA_EXTENDED_COST_ID = 9005;
constexpr uint32 TEST_ARENA_ITEM_ENTRY = 900501;

constexpr uint32 TEST_TRINKET_NORMAL_ENTRY = 900502;
constexpr uint32 TEST_TRINKET_HEROIC_ENTRY = 900503;
constexpr uint32 TEST_TRINKET_LIMITCAT_ID = 9005;

constexpr uint32 TEST_GEM_LIMITCAT_ID = 9006;
constexpr uint32 TEST_GEM_SINGLE_LIMITCAT_ID = 9007;
constexpr uint32 TEST_GEM_ENCHANT_ID = 9006;
constexpr uint32 TEST_GEM_SINGLE_ENCHANT_ID = 9007;
constexpr uint32 TEST_GEM_UNIQUE_ENCHANT_ID = 9008;
constexpr uint32 TEST_GEM_PROPS_ID = 9006;
constexpr uint32 TEST_GEM_SINGLE_PROPS_ID = 9007;
constexpr uint32 TEST_GEM_UNIQUE_PROPS_ID = 9008;

constexpr uint32 TEST_GEM_LIMITCAT_ENTRY = 900504;
constexpr uint32 TEST_GEM_SINGLE_LIMITCAT_ENTRY = 900505;
constexpr uint32 TEST_GEM_UNIQUE_ENTRY = 900506;
constexpr uint32 TEST_ARMOUR_HEAD_ENTRY = 900507;
constexpr uint32 TEST_ARMOUR_CHEST_ENTRY = 900508;
constexpr uint32 TEST_ARMOUR_LEGS_ENTRY = 900509;
constexpr uint32 TEST_ARMOUR_HANDS_ENTRY = 900510;
constexpr uint32 TEST_NO_LIMITCAT_ITEM_ENTRY = 900511;
constexpr uint32 TEST_INVALID_LIMITCAT_ITEM_ENTRY = 900512;
constexpr uint32 TEST_INVALID_LIMITCAT_ID = 999999;

struct EquipErrorEvent
{
    uint8 Code;
    ObjectGuid ItemGuid;
    ObjectGuid OtherItemGuid;
    uint8 BagSubClass;
    bool HasExtraU32;
    uint32 ExtraU32;
};

class EquipErrorPacketCapture : public ServerScript
{
public:
    EquipErrorPacketCapture() : ServerScript("EquipErrorPacketCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (!Capturing || session != Session || packet.GetOpcode() != SMSG_INVENTORY_CHANGE_FAILURE)
            return;

        WorldPacket copy(packet);
        EquipErrorEvent ev{};
        copy >> ev.Code;
        if (ev.Code != EQUIP_ERR_OK)
        {
            copy >> ev.ItemGuid >> ev.OtherItemGuid >> ev.BagSubClass;
            if (copy.rpos() + sizeof(uint32) <= copy.size())
            {
                ev.HasExtraU32 = true;
                copy >> ev.ExtraU32;
            }
        }

        Errors.push_back(ev);
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new EquipErrorPacketCapture();
    }

    static void Clear()
    {
        Errors.clear();
    }

    inline static EquipErrorPacketCapture* Instance = nullptr;
    inline static WorldSession* Session = nullptr;
    inline static bool Capturing = false;
    inline static std::vector<EquipErrorEvent> Errors;
};

ItemTemplate MakeEquipTemplate(uint32 entry, uint32 itemClass, uint32 subClass, uint32 invType)
{
    ItemTemplate tmpl{};
    tmpl.ItemId = entry;
    tmpl.Class = itemClass;
    tmpl.SubClass = subClass;
    tmpl.InventoryType = invType;
    tmpl.Quality = ITEM_QUALITY_EPIC;
    tmpl.Stackable = 1;
    tmpl.BuyCount = 1;
    tmpl.AllowableClass = -1;
    tmpl.AllowableRace = -1;
    return tmpl;
}

class ItemLimitErrorCodesTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        EquipErrorPacketCapture::EnsureRegistered();
        EnsureDbcEntries();

        _arenaItem = MakeEquipTemplate(
            TEST_ARENA_ITEM_ENTRY, ITEM_CLASS_ARMOR, ITEM_SUBCLASS_ARMOR_MISC, INVTYPE_TRINKET);

        _trinketNormal = MakeEquipTemplate(
            TEST_TRINKET_NORMAL_ENTRY, ITEM_CLASS_ARMOR, ITEM_SUBCLASS_ARMOR_MISC, INVTYPE_TRINKET);
        _trinketNormal.ItemLimitCategory = TEST_TRINKET_LIMITCAT_ID;

        _trinketHeroic = MakeEquipTemplate(
            TEST_TRINKET_HEROIC_ENTRY, ITEM_CLASS_ARMOR, ITEM_SUBCLASS_ARMOR_MISC, INVTYPE_TRINKET);
        _trinketHeroic.ItemLimitCategory = TEST_TRINKET_LIMITCAT_ID;

        _gemLimitCat = MakeEquipTemplate(
            TEST_GEM_LIMITCAT_ENTRY, ITEM_CLASS_GEM, ITEM_SUBCLASS_GEM_RED, INVTYPE_NON_EQUIP);
        _gemLimitCat.GemProperties = TEST_GEM_PROPS_ID;
        _gemLimitCat.ItemLimitCategory = TEST_GEM_LIMITCAT_ID;

        _gemSingleLimitCat = MakeEquipTemplate(
            TEST_GEM_SINGLE_LIMITCAT_ENTRY, ITEM_CLASS_GEM, ITEM_SUBCLASS_GEM_RED, INVTYPE_NON_EQUIP);
        _gemSingleLimitCat.GemProperties = TEST_GEM_SINGLE_PROPS_ID;
        _gemSingleLimitCat.ItemLimitCategory = TEST_GEM_SINGLE_LIMITCAT_ID;

        _gemUnique = MakeEquipTemplate(
            TEST_GEM_UNIQUE_ENTRY, ITEM_CLASS_GEM, ITEM_SUBCLASS_GEM_RED, INVTYPE_NON_EQUIP);
        _gemUnique.GemProperties = TEST_GEM_UNIQUE_PROPS_ID;
        _gemUnique.Flags = ITEM_FLAG_UNIQUE_EQUIPPABLE;

        _armourHead = MakeEquipTemplate(
            TEST_ARMOUR_HEAD_ENTRY, ITEM_CLASS_ARMOR, ITEM_SUBCLASS_ARMOR_MISC, INVTYPE_NECK);
        _armourHead.Socket[0].Color = SOCKET_COLOR_RED;
        _armourHead.Socket[1].Color = SOCKET_COLOR_RED;

        _armourChest = MakeEquipTemplate(
            TEST_ARMOUR_CHEST_ENTRY, ITEM_CLASS_ARMOR, ITEM_SUBCLASS_ARMOR_MISC, INVTYPE_FINGER);
        _armourChest.Socket[0].Color = SOCKET_COLOR_RED;
        _armourChest.Socket[1].Color = SOCKET_COLOR_RED;

        _armourLegs = MakeEquipTemplate(
            TEST_ARMOUR_LEGS_ENTRY, ITEM_CLASS_ARMOR, ITEM_SUBCLASS_ARMOR_MISC, INVTYPE_TRINKET);
        _armourLegs.Socket[0].Color = SOCKET_COLOR_RED;
        _armourLegs.Socket[1].Color = SOCKET_COLOR_RED;

        _armourHands = MakeEquipTemplate(
            TEST_ARMOUR_HANDS_ENTRY, ITEM_CLASS_ARMOR, ITEM_SUBCLASS_ARMOR_MISC, INVTYPE_BODY);
        _armourHands.Socket[0].Color = SOCKET_COLOR_RED;
        _armourHands.Socket[1].Color = SOCKET_COLOR_RED;

        _noLimitCatItem = MakeEquipTemplate(TEST_NO_LIMITCAT_ITEM_ENTRY, ITEM_CLASS_MISC, 0, INVTYPE_NON_EQUIP);

        _invalidLimitCatItem = MakeEquipTemplate(
            TEST_INVALID_LIMITCAT_ITEM_ENTRY, ITEM_CLASS_ARMOR, ITEM_SUBCLASS_ARMOR_MISC, INVTYPE_TRINKET);
        _invalidLimitCatItem.ItemLimitCategory = TEST_INVALID_LIMITCAT_ID;

        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        _oldTemplateSize = templates->size();
        if (templates->size() <= TEST_INVALID_LIMITCAT_ITEM_ENTRY)
            templates->resize(TEST_INVALID_LIMITCAT_ITEM_ENTRY + 1);

        (*templates)[TEST_ARENA_ITEM_ENTRY] = &_arenaItem;
        (*templates)[TEST_TRINKET_NORMAL_ENTRY] = &_trinketNormal;
        (*templates)[TEST_TRINKET_HEROIC_ENTRY] = &_trinketHeroic;
        (*templates)[TEST_GEM_LIMITCAT_ENTRY] = &_gemLimitCat;
        (*templates)[TEST_GEM_SINGLE_LIMITCAT_ENTRY] = &_gemSingleLimitCat;
        (*templates)[TEST_GEM_UNIQUE_ENTRY] = &_gemUnique;
        (*templates)[TEST_ARMOUR_HEAD_ENTRY] = &_armourHead;
        (*templates)[TEST_ARMOUR_CHEST_ENTRY] = &_armourChest;
        (*templates)[TEST_ARMOUR_LEGS_ENTRY] = &_armourLegs;
        (*templates)[TEST_ARMOUR_HANDS_ENTRY] = &_armourHands;
        (*templates)[TEST_NO_LIMITCAT_ITEM_ENTRY] = &_noLimitCatItem;
        (*templates)[TEST_INVALID_LIMITCAT_ITEM_ENTRY] = &_invalidLimitCatItem;

        sObjectMgr->AddVendorItem(
            TEST_ARENA_VENDOR_ENTRY, TEST_ARENA_ITEM_ENTRY, 0, 0, TEST_ARENA_EXTENDED_COST_ID, false);

        PlayerObj = CreateTestPlayer(9601, "LimitTestPlayer");
        PlayerObj->SetName("LimitTestPlayer");
        PlayerObj->SetByteValue(UNIT_FIELD_BYTES_0, 0, RACE_HUMAN);
        PlayerObj->SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_WARRIOR);
        PlayerObj->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
        PlayerObj->SetLevel(80);
        PlayerObj->Relocate(0.0f, 0.0f, 0.0f, 0.0f);
        ObjectAccessor::AddObject<Player>(PlayerObj);

        Vendor = CreateTestCreature(9602, TEST_ARENA_VENDOR_ENTRY, TEST_FACTION_HOSTILE_TO_MONSTERS);
        Vendor->SetEntry(TEST_ARENA_VENDOR_ENTRY);
        Vendor->SetNpcFlag(UNIT_NPC_FLAG_VENDOR);
        Vendor->Relocate(1.0f, 0.0f, 0.0f, 0.0f);
        GetTestMap()->GetObjectsStore().Insert<Creature>(Vendor->GetGUID(), Vendor);

        EquipErrorPacketCapture::Session = PlayerObj->GetSession();
        EquipErrorPacketCapture::Clear();
        EquipErrorPacketCapture::Capturing = true;
    }

    void TearDown() override
    {
        EquipErrorPacketCapture::Capturing = false;
        EquipErrorPacketCapture::Session = nullptr;
        EquipErrorPacketCapture::Clear();

        if (PlayerObj->GetTradeData())
            PlayerObj->TradeCancel(false);

        if (Partner)
        {
            ObjectAccessor::RemoveObject<Player>(Partner);
            Partner = nullptr;
        }

        GetTestMap()->GetObjectsStore().Remove<Creature>(Vendor->GetGUID());
        ObjectAccessor::RemoveObject<Player>(PlayerObj);

        sObjectMgr->RemoveVendorItem(TEST_ARENA_VENDOR_ENTRY, TEST_ARENA_ITEM_ENTRY, false);

        IntegrationTestFixture::TearDown();

        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        (*templates)[TEST_ARENA_ITEM_ENTRY] = nullptr;
        (*templates)[TEST_TRINKET_NORMAL_ENTRY] = nullptr;
        (*templates)[TEST_TRINKET_HEROIC_ENTRY] = nullptr;
        (*templates)[TEST_GEM_LIMITCAT_ENTRY] = nullptr;
        (*templates)[TEST_GEM_SINGLE_LIMITCAT_ENTRY] = nullptr;
        (*templates)[TEST_GEM_UNIQUE_ENTRY] = nullptr;
        (*templates)[TEST_ARMOUR_HEAD_ENTRY] = nullptr;
        (*templates)[TEST_ARMOUR_CHEST_ENTRY] = nullptr;
        (*templates)[TEST_ARMOUR_LEGS_ENTRY] = nullptr;
        (*templates)[TEST_ARMOUR_HANDS_ENTRY] = nullptr;
        (*templates)[TEST_NO_LIMITCAT_ITEM_ENTRY] = nullptr;
        (*templates)[TEST_INVALID_LIMITCAT_ITEM_ENTRY] = nullptr;
        templates->resize(_oldTemplateSize);
    }

    Item* AddItem(uint32 entry)
    {
        ItemPosCountVec dest;
        if (PlayerObj->CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, entry, 1) != EQUIP_ERR_OK)
            return nullptr;

        return PlayerObj->StoreNewItem(dest, entry, true);
    }

    Item* AddItemToBank(uint32 entry, uint8 bankSlot)
    {
        Item* item = AddItem(entry);
        if (!item)
            return nullptr;

        PlayerObj->SwapItem(item->GetPos(), uint16((INVENTORY_SLOT_BAG_0 << 8) | bankSlot));
        EquipErrorPacketCapture::Clear();
        return PlayerObj->GetItemByPos(INVENTORY_SLOT_BAG_0, bankSlot) == item ? item : nullptr;
    }

    void OpenTradeWithPartner()
    {
        Partner = CreateTestPlayer(9603, "TradePartner");
        ObjectAccessor::AddObject<Player>(Partner);

        WorldPacket initPkt(CMSG_INITIATE_TRADE, 8);
        initPkt << Partner->GetGUID();
        PlayerObj->GetSession()->HandleInitiateTradeOpcode(initPkt);

        WorldPacket beginPkt(CMSG_BEGIN_TRADE, 0);
        Partner->GetSession()->HandleBeginTradeOpcode(beginPkt);
        EquipErrorPacketCapture::Clear();
    }

    void SendSetTradeItem(uint8 tradeSlot, Item* item)
    {
        WorldPacket pkt(CMSG_SET_TRADE_ITEM, 3);
        pkt << tradeSlot << item->GetBagSlot() << item->GetSlot();
        PlayerObj->GetSession()->HandleSetTradeItemOpcode(pkt);
    }

    void SendAutoEquip(Item* item)
    {
        WorldPacket raw(CMSG_AUTOEQUIP_ITEM, 2);
        raw << item->GetBagSlot() << item->GetSlot();
        WorldPackets::Item::AutoEquipItem packet(std::move(raw));
        packet.Read();
        PlayerObj->GetSession()->HandleAutoEquipItemOpcode(packet);
    }

    void SendSocketGems(Item* target, ObjectGuid gem0,
        ObjectGuid gem1 = ObjectGuid::Empty, ObjectGuid gem2 = ObjectGuid::Empty)
    {
        WorldPacket raw(CMSG_SOCKET_GEMS, 32);
        raw << target->GetGUID() << gem0 << gem1 << gem2;
        WorldPackets::Item::SocketGems packet(std::move(raw));
        packet.Read();
        PlayerObj->GetSession()->HandleSocketOpcode(packet);
    }

    void ExpectSocketRefused(Item* target, Item* gem, InventoryResult code)
    {
        EquipErrorPacketCapture::Clear();
        SendSocketGems(target, gem->GetGUID());

        ASSERT_EQ(EquipErrorPacketCapture::Errors.size(), 1u);
        EXPECT_EQ(EquipErrorPacketCapture::Errors[0].Code, uint8(code));
        EXPECT_EQ(EquipErrorPacketCapture::Errors[0].ItemGuid, ObjectGuid::Empty);
        EXPECT_EQ(EquipErrorPacketCapture::Errors[0].OtherItemGuid, ObjectGuid::Empty);
        EXPECT_EQ(target->GetEnchantmentId(SOCK_ENCHANTMENT_SLOT), 0u);
        EXPECT_EQ(PlayerObj->GetItemByGuid(gem->GetGUID()), gem);
    }

    void SendBuyItem(uint32 itemId, uint32 vendorSlotZeroBased)
    {
        WorldPacket raw(CMSG_BUY_ITEM, 8 + 4 + 4 + 4 + 1);
        raw << Vendor->GetGUID() << itemId << uint32(vendorSlotZeroBased + 1) << uint32(1) << uint8(1);
        WorldPackets::Item::BuyItem packet(std::move(raw));
        packet.Read();
        PlayerObj->GetSession()->HandleBuyItemOpcode(packet);
    }

    TestPlayer* PlayerObj = nullptr;
    TestPlayer* Partner = nullptr;
    TestCreature* Vendor = nullptr;

private:
    static void EnsureDbcEntries()
    {
        static bool initialized = false;
        if (initialized)
            return;

        initialized = true;

        auto* extCost = new ItemExtendedCostEntry();
        std::memset(extCost, 0, sizeof(ItemExtendedCostEntry));
        extCost->ID = TEST_ARENA_EXTENDED_COST_ID;
        extCost->reqarenapoints = 1000;
        extCost->reqarenaslot = 0;
        extCost->reqpersonalarenarating = 1800;
        sItemExtendedCostStore.SetEntry(TEST_ARENA_EXTENDED_COST_ID, extCost);

        auto* trinketCat = new ItemLimitCategoryEntry();
        std::memset(trinketCat, 0, sizeof(ItemLimitCategoryEntry));
        trinketCat->ID = TEST_TRINKET_LIMITCAT_ID;
        trinketCat->maxCount = 1;
        trinketCat->mode = ITEM_LIMIT_CATEGORY_MODE_EQUIP;
        sItemLimitCategoryStore.SetEntry(TEST_TRINKET_LIMITCAT_ID, trinketCat);

        auto* gemCat = new ItemLimitCategoryEntry();
        std::memset(gemCat, 0, sizeof(ItemLimitCategoryEntry));
        gemCat->ID = TEST_GEM_LIMITCAT_ID;
        gemCat->maxCount = 3;
        gemCat->mode = ITEM_LIMIT_CATEGORY_MODE_EQUIP;
        sItemLimitCategoryStore.SetEntry(TEST_GEM_LIMITCAT_ID, gemCat);

        auto* gemSingleCat = new ItemLimitCategoryEntry();
        std::memset(gemSingleCat, 0, sizeof(ItemLimitCategoryEntry));
        gemSingleCat->ID = TEST_GEM_SINGLE_LIMITCAT_ID;
        gemSingleCat->maxCount = 1;
        gemSingleCat->mode = ITEM_LIMIT_CATEGORY_MODE_EQUIP;
        sItemLimitCategoryStore.SetEntry(TEST_GEM_SINGLE_LIMITCAT_ID, gemSingleCat);

        auto* gemEnch = new SpellItemEnchantmentEntry();
        std::memset(gemEnch, 0, sizeof(SpellItemEnchantmentEntry));
        gemEnch->ID = TEST_GEM_ENCHANT_ID;
        gemEnch->GemID = TEST_GEM_LIMITCAT_ENTRY;
        sSpellItemEnchantmentStore.SetEntry(TEST_GEM_ENCHANT_ID, gemEnch);

        auto* gemSingleEnch = new SpellItemEnchantmentEntry();
        std::memset(gemSingleEnch, 0, sizeof(SpellItemEnchantmentEntry));
        gemSingleEnch->ID = TEST_GEM_SINGLE_ENCHANT_ID;
        gemSingleEnch->GemID = TEST_GEM_SINGLE_LIMITCAT_ENTRY;
        sSpellItemEnchantmentStore.SetEntry(TEST_GEM_SINGLE_ENCHANT_ID, gemSingleEnch);

        auto* gemUniqueEnch = new SpellItemEnchantmentEntry();
        std::memset(gemUniqueEnch, 0, sizeof(SpellItemEnchantmentEntry));
        gemUniqueEnch->ID = TEST_GEM_UNIQUE_ENCHANT_ID;
        gemUniqueEnch->GemID = TEST_GEM_UNIQUE_ENTRY;
        sSpellItemEnchantmentStore.SetEntry(TEST_GEM_UNIQUE_ENCHANT_ID, gemUniqueEnch);

        auto* gemProps = new GemPropertiesEntry();
        std::memset(gemProps, 0, sizeof(GemPropertiesEntry));
        gemProps->ID = TEST_GEM_PROPS_ID;
        gemProps->spellitemenchantement = TEST_GEM_ENCHANT_ID;
        gemProps->color = SOCKET_COLOR_RED;
        sGemPropertiesStore.SetEntry(TEST_GEM_PROPS_ID, gemProps);

        auto* gemSingleProps = new GemPropertiesEntry();
        std::memset(gemSingleProps, 0, sizeof(GemPropertiesEntry));
        gemSingleProps->ID = TEST_GEM_SINGLE_PROPS_ID;
        gemSingleProps->spellitemenchantement = TEST_GEM_SINGLE_ENCHANT_ID;
        gemSingleProps->color = SOCKET_COLOR_RED;
        sGemPropertiesStore.SetEntry(TEST_GEM_SINGLE_PROPS_ID, gemSingleProps);

        auto* gemUniqueProps = new GemPropertiesEntry();
        std::memset(gemUniqueProps, 0, sizeof(GemPropertiesEntry));
        gemUniqueProps->ID = TEST_GEM_UNIQUE_PROPS_ID;
        gemUniqueProps->spellitemenchantement = TEST_GEM_UNIQUE_ENCHANT_ID;
        gemUniqueProps->color = SOCKET_COLOR_RED;
        sGemPropertiesStore.SetEntry(TEST_GEM_UNIQUE_PROPS_ID, gemUniqueProps);
    }

    ItemTemplate _arenaItem{};
    ItemTemplate _trinketNormal{};
    ItemTemplate _trinketHeroic{};
    ItemTemplate _gemLimitCat{};
    ItemTemplate _gemSingleLimitCat{};
    ItemTemplate _gemUnique{};
    ItemTemplate _armourHead{};
    ItemTemplate _armourChest{};
    ItemTemplate _armourLegs{};
    ItemTemplate _armourHands{};
    ItemTemplate _noLimitCatItem{};
    ItemTemplate _invalidLimitCatItem{};
    std::size_t _oldTemplateSize = 0;
};
} // namespace

// cppcheck-suppress syntaxError
TEST_F(ItemLimitErrorCodesTest, VendorPurchaseWithLowPersonalArenaRatingSendsRatingError)
{
    PlayerObj->SetUInt32Value(PLAYER_FIELD_ARENA_CURRENCY, 5000);
    EquipErrorPacketCapture::Clear();

    SendBuyItem(TEST_ARENA_ITEM_ENTRY, 0);

    ASSERT_EQ(EquipErrorPacketCapture::Errors.size(), 1u);
    EXPECT_EQ(EquipErrorPacketCapture::Errors[0].Code, uint8(EQUIP_ERR_PERSONAL_ARENA_RATING_TOO_LOW));
}

// cppcheck-suppress syntaxError
TEST_F(ItemLimitErrorCodesTest, EquippingSecondLimitCategoryItemSendsCode85WithCategory)
{
    Item* normal = AddItem(TEST_TRINKET_NORMAL_ENTRY);
    Item* heroic = AddItem(TEST_TRINKET_HEROIC_ENTRY);
    ASSERT_NE(normal, nullptr);
    ASSERT_NE(heroic, nullptr);

    SendAutoEquip(normal);
    ASSERT_TRUE(normal->IsEquipped());

    EquipErrorPacketCapture::Clear();
    SendAutoEquip(heroic);

    ASSERT_EQ(EquipErrorPacketCapture::Errors.size(), 1u);
    EXPECT_EQ(EquipErrorPacketCapture::Errors[0].Code, uint8(EQUIP_ERR_ITEM_MAX_LIMIT_CATEGORY_SOCKETED_EXCEEDED));
    EXPECT_EQ(EquipErrorPacketCapture::Errors[0].ItemGuid, heroic->GetGUID());
    ASSERT_TRUE(EquipErrorPacketCapture::Errors[0].HasExtraU32);
    EXPECT_EQ(EquipErrorPacketCapture::Errors[0].ExtraU32, TEST_TRINKET_LIMITCAT_ID);
}

// cppcheck-suppress syntaxError
TEST_F(ItemLimitErrorCodesTest, EquippingArmourWithFourthLimitCategoryGemSendsCode85WithGemCategory)
{
    Item* head = AddItem(TEST_ARMOUR_HEAD_ENTRY);
    Item* chest = AddItem(TEST_ARMOUR_CHEST_ENTRY);
    Item* legs = AddItem(TEST_ARMOUR_LEGS_ENTRY);
    Item* hands = AddItem(TEST_ARMOUR_HANDS_ENTRY);
    ASSERT_NE(head, nullptr);
    ASSERT_NE(chest, nullptr);
    ASSERT_NE(legs, nullptr);
    ASSERT_NE(hands, nullptr);

    head->SetEnchantment(SOCK_ENCHANTMENT_SLOT, TEST_GEM_ENCHANT_ID, 0, 0);
    chest->SetEnchantment(SOCK_ENCHANTMENT_SLOT, TEST_GEM_ENCHANT_ID, 0, 0);
    legs->SetEnchantment(SOCK_ENCHANTMENT_SLOT, TEST_GEM_ENCHANT_ID, 0, 0);
    hands->SetEnchantment(SOCK_ENCHANTMENT_SLOT, TEST_GEM_ENCHANT_ID, 0, 0);

    SendAutoEquip(head);
    SendAutoEquip(chest);
    SendAutoEquip(legs);
    ASSERT_TRUE(head->IsEquipped());
    ASSERT_TRUE(chest->IsEquipped());
    ASSERT_TRUE(legs->IsEquipped());

    EquipErrorPacketCapture::Clear();
    SendAutoEquip(hands);

    ASSERT_EQ(EquipErrorPacketCapture::Errors.size(), 1u);
    EXPECT_EQ(EquipErrorPacketCapture::Errors[0].Code, uint8(EQUIP_ERR_ITEM_MAX_LIMIT_CATEGORY_SOCKETED_EXCEEDED));
    EXPECT_EQ(EquipErrorPacketCapture::Errors[0].ItemGuid, hands->GetGUID());
    ASSERT_TRUE(EquipErrorPacketCapture::Errors[0].HasExtraU32);
    EXPECT_EQ(EquipErrorPacketCapture::Errors[0].ExtraU32, TEST_GEM_LIMITCAT_ID);
}

// cppcheck-suppress syntaxError
TEST_F(ItemLimitErrorCodesTest, SocketingFourthLimitCategoryGemIntoEquippedItemSendsCode85WithGemCategory)
{
    Item* head = AddItem(TEST_ARMOUR_HEAD_ENTRY);
    Item* chest = AddItem(TEST_ARMOUR_CHEST_ENTRY);
    Item* legs = AddItem(TEST_ARMOUR_LEGS_ENTRY);
    Item* hands = AddItem(TEST_ARMOUR_HANDS_ENTRY);
    Item* gem4 = AddItem(TEST_GEM_LIMITCAT_ENTRY);
    ASSERT_NE(head, nullptr);
    ASSERT_NE(chest, nullptr);
    ASSERT_NE(legs, nullptr);
    ASSERT_NE(hands, nullptr);
    ASSERT_NE(gem4, nullptr);

    head->SetEnchantment(SOCK_ENCHANTMENT_SLOT, TEST_GEM_ENCHANT_ID, 0, 0);
    chest->SetEnchantment(SOCK_ENCHANTMENT_SLOT, TEST_GEM_ENCHANT_ID, 0, 0);
    legs->SetEnchantment(SOCK_ENCHANTMENT_SLOT, TEST_GEM_ENCHANT_ID, 0, 0);

    SendAutoEquip(head);
    SendAutoEquip(chest);
    SendAutoEquip(legs);
    SendAutoEquip(hands);
    ASSERT_TRUE(hands->IsEquipped());

    EquipErrorPacketCapture::Clear();
    SendSocketGems(hands, gem4->GetGUID());

    ASSERT_EQ(EquipErrorPacketCapture::Errors.size(), 1u);
    EXPECT_EQ(EquipErrorPacketCapture::Errors[0].Code, uint8(EQUIP_ERR_ITEM_MAX_LIMIT_CATEGORY_SOCKETED_EXCEEDED));
    EXPECT_EQ(EquipErrorPacketCapture::Errors[0].ItemGuid, ObjectGuid::Empty);
    ASSERT_TRUE(EquipErrorPacketCapture::Errors[0].HasExtraU32);
    EXPECT_EQ(EquipErrorPacketCapture::Errors[0].ExtraU32, TEST_GEM_LIMITCAT_ID);
}

// cppcheck-suppress syntaxError
TEST_F(ItemLimitErrorCodesTest, SocketingTooManyLimitCategoryGemsInOneItemSendsCode85WithGemCategory)
{
    Item* hands = AddItem(TEST_ARMOUR_HANDS_ENTRY);
    Item* gem1 = AddItem(TEST_GEM_SINGLE_LIMITCAT_ENTRY);
    Item* gem2 = AddItem(TEST_GEM_SINGLE_LIMITCAT_ENTRY);
    ASSERT_NE(hands, nullptr);
    ASSERT_NE(gem1, nullptr);
    ASSERT_NE(gem2, nullptr);

    EquipErrorPacketCapture::Clear();
    SendSocketGems(hands, gem1->GetGUID(), gem2->GetGUID());

    ASSERT_EQ(EquipErrorPacketCapture::Errors.size(), 1u);
    EXPECT_EQ(EquipErrorPacketCapture::Errors[0].Code, uint8(EQUIP_ERR_ITEM_MAX_LIMIT_CATEGORY_SOCKETED_EXCEEDED));
    EXPECT_EQ(EquipErrorPacketCapture::Errors[0].ItemGuid, ObjectGuid::Empty);
    ASSERT_TRUE(EquipErrorPacketCapture::Errors[0].HasExtraU32);
    EXPECT_EQ(EquipErrorPacketCapture::Errors[0].ExtraU32, TEST_GEM_SINGLE_LIMITCAT_ID);
}

// cppcheck-suppress syntaxError
TEST_F(ItemLimitErrorCodesTest, SocketingDuplicateUniqueEquippedGemStillSendsCode76)
{
    Item* hands = AddItem(TEST_ARMOUR_HANDS_ENTRY);
    Item* gem1 = AddItem(TEST_GEM_UNIQUE_ENTRY);
    Item* gem2 = AddItem(TEST_GEM_UNIQUE_ENTRY);
    ASSERT_NE(hands, nullptr);
    ASSERT_NE(gem1, nullptr);
    ASSERT_NE(gem2, nullptr);

    EquipErrorPacketCapture::Clear();
    SendSocketGems(hands, gem1->GetGUID(), gem2->GetGUID());

    ASSERT_EQ(EquipErrorPacketCapture::Errors.size(), 1u);
    EXPECT_EQ(EquipErrorPacketCapture::Errors[0].Code, uint8(EQUIP_ERR_ITEM_UNIQUE_EQUIPPABLE_SOCKETED));
    EXPECT_EQ(EquipErrorPacketCapture::Errors[0].ItemGuid, ObjectGuid::Empty);
    EXPECT_EQ(EquipErrorPacketCapture::Errors[0].OtherItemGuid, ObjectGuid::Empty);
    EXPECT_FALSE(EquipErrorPacketCapture::Errors[0].HasExtraU32);

    SendSocketGems(hands, gem1->GetGUID());
    ASSERT_EQ(hands->GetEnchantmentId(SOCK_ENCHANTMENT_SLOT), TEST_GEM_UNIQUE_ENCHANT_ID);

    EquipErrorPacketCapture::Clear();
    SendSocketGems(hands, ObjectGuid::Empty, gem2->GetGUID());

    ASSERT_EQ(EquipErrorPacketCapture::Errors.size(), 1u);
    EXPECT_EQ(EquipErrorPacketCapture::Errors[0].Code, uint8(EQUIP_ERR_ITEM_UNIQUE_EQUIPPABLE_SOCKETED));
    EXPECT_EQ(EquipErrorPacketCapture::Errors[0].ItemGuid, ObjectGuid::Empty);
    EXPECT_EQ(EquipErrorPacketCapture::Errors[0].OtherItemGuid, ObjectGuid::Empty);
    EXPECT_EQ(hands->GetEnchantmentId(SOCK_ENCHANTMENT_SLOT_2), 0u);
}

// cppcheck-suppress syntaxError
TEST_F(ItemLimitErrorCodesTest, SocketingTradedItemOrGemIsRefused)
{
    Item* tradedItem = AddItem(TEST_ARMOUR_HANDS_ENTRY);
    Item* bagItem = AddItem(TEST_ARMOUR_HANDS_ENTRY);
    Item* tradedGem = AddItem(TEST_GEM_LIMITCAT_ENTRY);
    Item* bagGem = AddItem(TEST_GEM_LIMITCAT_ENTRY);
    ASSERT_NE(tradedItem, nullptr);
    ASSERT_NE(bagItem, nullptr);
    ASSERT_NE(tradedGem, nullptr);
    ASSERT_NE(bagGem, nullptr);

    OpenTradeWithPartner();
    SendSetTradeItem(0, tradedItem);
    SendSetTradeItem(1, tradedGem);
    ASSERT_NE(PlayerObj->GetTradeData(), nullptr);
    ASSERT_TRUE(PlayerObj->GetTradeData()->HasItem(tradedItem->GetGUID()));
    ASSERT_TRUE(PlayerObj->GetTradeData()->HasItem(tradedGem->GetGUID()));

    ExpectSocketRefused(tradedItem, bagGem, EQUIP_ERR_CANT_DO_RIGHT_NOW);
    ExpectSocketRefused(bagItem, tradedGem, EQUIP_ERR_CANT_DO_RIGHT_NOW);

    // Items outside the trade can be socketed
    SendSocketGems(bagItem, bagGem->GetGUID());
    EXPECT_EQ(bagItem->GetEnchantmentId(SOCK_ENCHANTMENT_SLOT), TEST_GEM_ENCHANT_ID);
}

// cppcheck-suppress syntaxError
TEST_F(ItemLimitErrorCodesTest, SocketingBankItemOrGemRequiresOpenBank)
{
    Item* bagItem = AddItem(TEST_ARMOUR_HANDS_ENTRY);
    Item* bagGem = AddItem(TEST_GEM_LIMITCAT_ENTRY);
    Item* bankItem = AddItemToBank(TEST_ARMOUR_HANDS_ENTRY, BANK_SLOT_ITEM_START);
    Item* bankGem = AddItemToBank(TEST_GEM_LIMITCAT_ENTRY, BANK_SLOT_ITEM_START + 1);
    ASSERT_NE(bagItem, nullptr);
    ASSERT_NE(bagGem, nullptr);
    ASSERT_NE(bankItem, nullptr);
    ASSERT_NE(bankGem, nullptr);

    ExpectSocketRefused(bagItem, bankGem, EQUIP_ERR_TOO_FAR_AWAY_FROM_BANK);
    ExpectSocketRefused(bankItem, bagGem, EQUIP_ERR_TOO_FAR_AWAY_FROM_BANK);

    Vendor->SetNpcFlag(UNIT_NPC_FLAG_BANKER);
    PlayerObj->GetSession()->SendShowBank(Vendor->GetGUID());

    ObjectGuid const bankGemGuid = bankGem->GetGUID();
    EquipErrorPacketCapture::Clear();
    SendSocketGems(bankItem, bankGemGuid);

    EXPECT_TRUE(EquipErrorPacketCapture::Errors.empty());
    EXPECT_EQ(bankItem->GetEnchantmentId(SOCK_ENCHANTMENT_SLOT), TEST_GEM_ENCHANT_ID);
    EXPECT_EQ(PlayerObj->GetItemByGuid(bankGemGuid), nullptr);
}

// cppcheck-suppress syntaxError
TEST_F(ItemLimitErrorCodesTest, SendEquipErrorNeverWritesCategoryZeroForLimitCategoryCodes)
{
    Item* noLimitItem = AddItem(TEST_NO_LIMITCAT_ITEM_ENTRY);
    ASSERT_NE(noLimitItem, nullptr);

    InventoryResult const codes[] = {
        EQUIP_ERR_ITEM_MAX_LIMIT_CATEGORY_COUNT_EXCEEDED,
        EQUIP_ERR_ITEM_MAX_LIMIT_CATEGORY_SOCKETED_EXCEEDED,
        EQUIP_ERR_ITEM_MAX_LIMIT_CATEGORY_EQUIPPED_EXCEEDED
    };

    for (InventoryResult code : codes)
    {
        EquipErrorPacketCapture::Clear();
        PlayerObj->SendEquipError(code, nullptr, nullptr);
        PlayerObj->SendEquipError(code, noLimitItem, nullptr);
        PlayerObj->SendEquipError(code, nullptr, nullptr, TEST_INVALID_LIMITCAT_ITEM_ENTRY);

        ASSERT_EQ(EquipErrorPacketCapture::Errors.size(), 3u);
        for (auto const& ev : EquipErrorPacketCapture::Errors)
        {
            EXPECT_NE(ev.Code, uint8(EQUIP_ERR_ITEM_MAX_LIMIT_CATEGORY_COUNT_EXCEEDED));
            EXPECT_NE(ev.Code, uint8(EQUIP_ERR_ITEM_MAX_LIMIT_CATEGORY_SOCKETED_EXCEEDED));
            EXPECT_NE(ev.Code, uint8(EQUIP_ERR_ITEM_MAX_LIMIT_CATEGORY_EQUIPPED_EXCEEDED));
            EXPECT_FALSE(ev.HasExtraU32);
        }
    }
}
