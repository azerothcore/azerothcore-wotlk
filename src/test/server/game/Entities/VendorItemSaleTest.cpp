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

#include "Bag.h"
#include "DatabaseEnv.h"
#include "DBCStores.h"
#include "Item.h"
#include "ItemPackets.h"
#include "ItemTemplate.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Opcodes.h"
#include "Player.h"
#include "ScriptDefines/ServerScript.h"
#include "Spell.h"
#include "SpellInfoTestHelper.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include <array>
#include <memory>
#include <utility>
#include <vector>

namespace
{
constexpr uint32 TEST_WEAPON_ENTRY        = 904201;
constexpr uint32 TEST_OIL_ENTRY           = 904202;
constexpr uint32 TEST_CHEAP_CHARGES_ENTRY = 904203;
constexpr uint32 TEST_BAG_ENTRY           = 904204;
constexpr uint32 TEST_COST_ENTRY          = 904205; // and the next two
constexpr uint32 TEST_DAMAGED_RARE_ENTRY  = 904208;
constexpr uint32 TEST_DAMAGED_VEST_ENTRY  = 904209;
constexpr uint32 TEST_DAMAGED_STARTER_ENTRY = 904210;
constexpr uint32 TEST_DAMAGED_EXACT_ENTRY = 904212;
constexpr uint32 TEST_SELLABLE_BAG_ENTRY  = 904213;
constexpr uint32 TEST_VENDOR_ENTRY        = 904211;

constexpr uint32 TEST_SPELL_ID            = 904221;
constexpr uint32 TEST_FREE_ENCHANT        = 904231; // oils, sharpening stones
constexpr uint32 TEST_BINDING_ENCHANT     = 904232; // poisons, shaman weapon imbues

constexpr uint32 TEST_ONE_ITEM_COST       = 904241;
constexpr uint32 TEST_THREE_ITEMS_COST    = 904242;
constexpr uint32 TEST_BAG_SLOTS           = 4;

constexpr uint32 WEAPON_SELL_PRICE        = 5000;
constexpr uint32 OIL_SELL_PRICE           = 1000;
constexpr int32 OIL_CHARGES               = -5;     // negative: the item is gone after the last use
constexpr uint32 CHEAP_SELL_PRICE         = 25;
constexpr int32 CHEAP_CHARGES             = -50;
constexpr uint32 BAG_SELL_PRICE           = 200;

struct SellAnswer
{
    ObjectGuid ItemGuid;
    uint8 Result = 0;
};

class SellAnswerCapture : public ServerScript
{
public:
    SellAnswerCapture() : ServerScript("SellAnswerCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (session != Session)
            return;

        if (packet.GetOpcode() == SMSG_ITEM_REFUND_RESULT)
        {
            WorldPacket copy(packet);
            ObjectGuid item;
            uint32 result = 0;
            copy >> item >> result;
            RefundResults.push_back(result);
            return;
        }

        if (packet.GetOpcode() != SMSG_SELL_ITEM)
            return;

        WorldPacket copy(packet);
        ObjectGuid vendor;
        SellAnswer answer;
        copy >> vendor >> answer.ItemGuid >> answer.Result;
        Answers.push_back(answer);
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new SellAnswerCapture();
    }

    inline static SellAnswerCapture* Instance = nullptr;
    inline static WorldSession* Session = nullptr;
    inline static std::vector<SellAnswer> Answers;
    inline static std::vector<uint32> RefundResults;
};

ItemTemplate MakeTemplate(uint32 entry, uint32 sellPrice, int32 charges)
{
    ItemTemplate tmpl{};
    tmpl.ItemId = entry;
    tmpl.Class = ITEM_CLASS_MISC;
    tmpl.InventoryType = INVTYPE_NON_EQUIP;
    tmpl.Quality = ITEM_QUALITY_NORMAL;
    tmpl.BuyCount = 1;
    tmpl.SellPrice = sellPrice;
    tmpl.Stackable = 1;
    tmpl.AllowableClass = -1;
    tmpl.AllowableRace = -1;
    // The use spell is not always the first one
    tmpl.Spells[0].SpellId = charges ? TEST_SPELL_ID : 0;
    tmpl.Spells[0].SpellTrigger = ITEM_SPELLTRIGGER_ON_EQUIP;
    tmpl.Spells[1].SpellId = charges ? TEST_SPELL_ID : 0;
    tmpl.Spells[1].SpellTrigger = ITEM_SPELLTRIGGER_ON_USE;
    tmpl.Spells[1].SpellCharges = charges;
    return tmpl;
}

void DrainCharacterQueue()
{
    while (SQLOperation* op = CharacterDatabase.PopQueuedOperationForTest())
        delete op;
}

class VendorItemSaleTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        SellAnswerCapture::EnsureRegistered();
        CharacterDatabase.InitPreparedStatementSizesForTest(MAX_CHARACTERDATABASE_STATEMENTS, 32);
        DrainCharacterQueue();
        EnsureEnchantments();
        EnsureExtendedCosts();
        SetDurabilityCosts();

        _weaponTemplate = MakeTemplate(TEST_WEAPON_ENTRY, WEAPON_SELL_PRICE, 0);
        _oilTemplate = MakeTemplate(TEST_OIL_ENTRY, OIL_SELL_PRICE, OIL_CHARGES);
        _cheapTemplate = MakeTemplate(TEST_CHEAP_CHARGES_ENTRY, CHEAP_SELL_PRICE, CHEAP_CHARGES);

        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        _oldTemplateSize = templates->size();
        if (templates->size() <= TEST_SELLABLE_BAG_ENTRY)
            templates->resize(TEST_SELLABLE_BAG_ENTRY + 1);

        (*templates)[TEST_WEAPON_ENTRY] = &_weaponTemplate;
        (*templates)[TEST_OIL_ENTRY] = &_oilTemplate;
        (*templates)[TEST_CHEAP_CHARGES_ENTRY] = &_cheapTemplate;

        _damagedRareTemplate = MakeArmorTemplate(TEST_DAMAGED_RARE_ENTRY, ITEM_SUBCLASS_ARMOR_LEATHER,
            ITEM_QUALITY_RARE, 28, 35, 1070);
        _damagedVestTemplate = MakeArmorTemplate(TEST_DAMAGED_VEST_ENTRY, ITEM_SUBCLASS_ARMOR_CLOTH,
            ITEM_QUALITY_NORMAL, 22, 60, 454);
        _damagedStarterTemplate = MakeArmorTemplate(TEST_DAMAGED_STARTER_ENTRY, ITEM_SUBCLASS_ARMOR_CLOTH,
            ITEM_QUALITY_POOR, 1, 25, 1);
        _damagedExactTemplate = MakeArmorTemplate(TEST_DAMAGED_EXACT_ENTRY, ITEM_SUBCLASS_ARMOR_CLOTH,
            ITEM_QUALITY_NORMAL, 10, 35, 56);
        (*templates)[TEST_DAMAGED_RARE_ENTRY] = &_damagedRareTemplate;
        (*templates)[TEST_DAMAGED_VEST_ENTRY] = &_damagedVestTemplate;
        (*templates)[TEST_DAMAGED_STARTER_ENTRY] = &_damagedStarterTemplate;
        (*templates)[TEST_DAMAGED_EXACT_ENTRY] = &_damagedExactTemplate;

        _bagTemplate = MakeTemplate(TEST_BAG_ENTRY, 0, 0);
        _bagTemplate.Class = ITEM_CLASS_CONTAINER;
        _bagTemplate.InventoryType = INVTYPE_BAG;
        _bagTemplate.ContainerSlots = TEST_BAG_SLOTS;
        (*templates)[TEST_BAG_ENTRY] = &_bagTemplate;

        _sellableBagTemplate = MakeTemplate(TEST_SELLABLE_BAG_ENTRY, BAG_SELL_PRICE, 0);
        _sellableBagTemplate.Class = ITEM_CLASS_CONTAINER;
        _sellableBagTemplate.InventoryType = INVTYPE_BAG;
        _sellableBagTemplate.ContainerSlots = TEST_BAG_SLOTS;
        (*templates)[TEST_SELLABLE_BAG_ENTRY] = &_sellableBagTemplate;
        for (uint32 i = 0; i < _costTemplates.size(); ++i)
        {
            _costTemplates[i] = MakeTemplate(TEST_COST_ENTRY + i, 0, 0);
            (*templates)[TEST_COST_ENTRY + i] = &_costTemplates[i];
        }

        Seller = CreateTestPlayer(9841, "VendorSeller");
        Seller->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
        Seller->SetLevel(80);
        Seller->SetMaxHealth(1000);
        Seller->SetHealth(1000);
        Seller->Relocate(0.0f, 0.0f, 0.0f, 0.0f);
        ObjectAccessor::AddObject<Player>(Seller);

        Vendor = CreateTestCreature(9842, TEST_VENDOR_ENTRY, TEST_FACTION_HOSTILE_TO_MONSTERS);
        Vendor->SetEntry(TEST_VENDOR_ENTRY);
        Vendor->SetNpcFlag(UNIT_NPC_FLAG_VENDOR);
        Vendor->Relocate(1.0f, 0.0f, 0.0f, 0.0f);
        GetTestMap()->GetObjectsStore().Insert<Creature>(Vendor->GetGUID(), Vendor);

        SellAnswerCapture::Session = Seller->GetSession();
        SellAnswerCapture::Answers.clear();
        SellAnswerCapture::RefundResults.clear();
    }

    void TearDown() override
    {
        SellAnswerCapture::Session = nullptr;
        SellAnswerCapture::Answers.clear();
        SellAnswerCapture::RefundResults.clear();

        GetTestMap()->GetObjectsStore().Remove<Creature>(Vendor->GetGUID());
        ObjectAccessor::RemoveObject<Player>(Seller);

        DrainCharacterQueue();
        IntegrationTestFixture::TearDown();

        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        (*templates)[TEST_WEAPON_ENTRY] = nullptr;
        (*templates)[TEST_OIL_ENTRY] = nullptr;
        (*templates)[TEST_CHEAP_CHARGES_ENTRY] = nullptr;
        (*templates)[TEST_BAG_ENTRY] = nullptr;
        (*templates)[TEST_DAMAGED_RARE_ENTRY] = nullptr;
        (*templates)[TEST_DAMAGED_VEST_ENTRY] = nullptr;
        (*templates)[TEST_DAMAGED_STARTER_ENTRY] = nullptr;
        (*templates)[TEST_DAMAGED_EXACT_ENTRY] = nullptr;
        (*templates)[TEST_SELLABLE_BAG_ENTRY] = nullptr;
        for (uint32 i = 0; i < _costTemplates.size(); ++i)
            (*templates)[TEST_COST_ENTRY + i] = nullptr;
        templates->resize(_oldTemplateSize);

        for (auto& [id, entry] : _oldCosts)
            sDurabilityCostsStore.SetEntry(id, entry.release());
        for (auto& [id, entry] : _oldQualities)
            sDurabilityQualityStore.SetEntry(id, entry.release());
    }

    Item* AddToBackpack(uint32 entry)
    {
        ItemPosCountVec dest;
        if (Seller->CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, entry, 1) != EQUIP_ERR_OK)
            return nullptr;

        return Seller->StoreNewItem(dest, entry, true);
    }

    // The state Player::_StoreOrEquipNewItem gives an item bought for an extended cost
    void MakeRefundable(Item* item, uint32 extendedCost)
    {
        item->SetPaidExtendedCost(extendedCost);
        item->SetFlag(ITEM_FIELD_FLAGS, ITEM_FIELD_FLAG_REFUNDABLE);
        item->SetRefundRecipient(Seller->GetGUID().GetCounter());
        Seller->AddRefundReference(item->GetGUID());
    }

    Item* AddRefundable(uint32 extendedCost = 0)
    {
        Item* item = AddToBackpack(TEST_WEAPON_ENTRY);
        if (item)
            MakeRefundable(item, extendedCost);

        return item;
    }

    Bag* AddRefundableBag(uint32 extendedCost)
    {
        Item* item = Seller->EquipNewItem((INVENTORY_SLOT_BAG_0 << 8) | INVENTORY_SLOT_BAG_START, TEST_BAG_ENTRY, true);
        if (!item)
            return nullptr;

        MakeRefundable(item, extendedCost);
        return item->ToBag();
    }

    void FillBackpack(uint32 freeSlots)
    {
        for (uint8 slot = INVENTORY_SLOT_ITEM_START; slot < INVENTORY_SLOT_ITEM_END - freeSlots; ++slot)
            if (!Seller->GetItemByPos(INVENTORY_SLOT_BAG_0, slot))
                Seller->StoreNewItem({ ItemPosCount((INVENTORY_SLOT_BAG_0 << 8) | slot, 1) }, TEST_WEAPON_ENTRY, true);
    }

    // The state Player::StoreNewItem gives a bound raid drop that its looters may still trade
    Item* AddTradeableDrop()
    {
        Item* item = AddToBackpack(TEST_WEAPON_ENTRY);
        if (!item)
            return nullptr;

        AllowedLooterSet looters = { Seller->GetGUID(), ObjectGuid::Create<HighGuid::Player>(9843) };
        item->SetBinding(true);
        item->SetSoulboundTradeable(looters);
        Seller->AddTradeableItem(item);
        return item;
    }

    void SendSell(Item* item)
    {
        WorldPacket raw(CMSG_SELL_ITEM, 8 + 8 + 4);
        raw << Vendor->GetGUID() << item->GetGUID() << uint32(0);
        WorldPackets::Item::SellItem packet(std::move(raw));
        packet.Read();
        Seller->GetSession()->HandleSellItemOpcode(packet);
    }

    void SendRefund(Item* item)
    {
        WorldPacket raw(CMSG_ITEM_REFUND, 8);
        raw << item->GetGUID();
        WorldPackets::Item::ItemRefund packet(std::move(raw));
        packet.Read();
        Seller->GetSession()->SetCurrentVendor(Vendor->GetGUID(), 0);
        Seller->GetSession()->HandleItemRefund(packet);
    }

    void ApplyTemporaryEnchant(Item* item, uint32 enchantId)
    {
        SpellInfo* spellInfo = SpellInfoBuilder().WithId(TEST_SPELL_ID)
            .WithEffect(EFFECT_0, SPELL_EFFECT_ENCHANT_ITEM_TEMPORARY)
            .WithEffectMiscValue(EFFECT_0, int32(enchantId)).Build();
        {
            Spell spell(Seller, spellInfo, TRIGGERED_FULL_MASK);
            spell.HandleEffects(nullptr, item, nullptr, EFFECT_0, SPELL_EFFECT_HANDLE_HIT_TARGET);
        }
        delete spellInfo;
    }

    TestPlayer* Seller = nullptr;
    TestCreature* Vendor = nullptr;

private:
    static void EnsureEnchantments()
    {
        static bool initialized = false;
        if (initialized)
            return;

        initialized = true;
        auto* freeEnchant = new SpellItemEnchantmentEntry{};
        freeEnchant->ID = TEST_FREE_ENCHANT;
        sSpellItemEnchantmentStore.SetEntry(TEST_FREE_ENCHANT, freeEnchant);

        auto* bindingEnchant = new SpellItemEnchantmentEntry{};
        bindingEnchant->ID = TEST_BINDING_ENCHANT;
        bindingEnchant->slot = ENCHANTMENT_CAN_SOULBOUND;
        sSpellItemEnchantmentStore.SetEntry(TEST_BINDING_ENCHANT, bindingEnchant);
    }

    static void EnsureExtendedCosts()
    {
        static bool initialized = false;
        if (initialized)
            return;

        initialized = true;
        for (uint32 id : { TEST_ONE_ITEM_COST, TEST_THREE_ITEMS_COST })
        {
            auto* cost = new ItemExtendedCostEntry{};
            cost->ID = id;
            for (uint32 i = 0; i < (id == TEST_ONE_ITEM_COST ? 1u : 3u); ++i)
            {
                cost->reqitem[i] = TEST_COST_ENTRY + i;
                cost->reqitemcount[i] = 1;
            }
            sItemExtendedCostStore.SetEntry(id, cost);
        }
    }

    static ItemTemplate MakeArmorTemplate(uint32 entry, uint32 subClass, uint32 quality,
                                          uint32 itemLevel, uint32 maxDurability, uint32 sellPrice)
    {
        ItemTemplate tmpl = MakeTemplate(entry, sellPrice, 0);
        tmpl.Class = ITEM_CLASS_ARMOR;
        tmpl.SubClass = subClass;
        tmpl.InventoryType = INVTYPE_CHEST;
        tmpl.Quality = quality;
        tmpl.ItemLevel = itemLevel;
        tmpl.MaxDurability = maxDurability;
        return tmpl;
    }

    // Repair costs of the test items; TearDown() puts the old entries back
    void SetDurabilityCosts()
    {
        SetCost(1, ITEM_SUBCLASS_ARMOR_CLOTH, 1);
        SetCost(10, ITEM_SUBCLASS_ARMOR_CLOTH, 2);
        SetCost(22, ITEM_SUBCLASS_ARMOR_CLOTH, 5);
        SetCost(28, ITEM_SUBCLASS_ARMOR_LEATHER, 7);

        SetQuality(ITEM_QUALITY_POOR, 0.6f);
        SetQuality(ITEM_QUALITY_NORMAL, 0.8f);
        SetQuality(ITEM_QUALITY_RARE, 1.25f);
    }

    void SetCost(uint32 itemLevel, uint32 subClass, uint32 multiplier)
    {
        DurabilityCostsEntry const* old = sDurabilityCostsStore.LookupEntry(itemLevel);
        _oldCosts.emplace_back(itemLevel, old ? std::make_unique<DurabilityCostsEntry>(*old) : nullptr);

        auto entry = std::make_unique<DurabilityCostsEntry>();
        entry->Itemlvl = itemLevel;
        entry->multiplier[ItemSubClassToDurabilityMultiplierId(ITEM_CLASS_ARMOR, subClass)] = multiplier;
        sDurabilityCostsStore.SetEntry(itemLevel, entry.release());
    }

    void SetQuality(uint32 quality, float modifier)
    {
        uint32 const id = (quality + 1) * 2;
        DurabilityQualityEntry const* old = sDurabilityQualityStore.LookupEntry(id);
        _oldQualities.emplace_back(id, old ? std::make_unique<DurabilityQualityEntry>(*old) : nullptr);

        auto entry = std::make_unique<DurabilityQualityEntry>();
        entry->Id = id;
        entry->quality_mod = modifier;
        sDurabilityQualityStore.SetEntry(id, entry.release());
    }

    std::vector<std::pair<uint32, std::unique_ptr<DurabilityCostsEntry>>> _oldCosts;
    std::vector<std::pair<uint32, std::unique_ptr<DurabilityQualityEntry>>> _oldQualities;
    ItemTemplate _weaponTemplate{};
    ItemTemplate _oilTemplate{};
    ItemTemplate _cheapTemplate{};
    ItemTemplate _bagTemplate{};
    ItemTemplate _sellableBagTemplate{};
    ItemTemplate _damagedRareTemplate{};
    ItemTemplate _damagedVestTemplate{};
    ItemTemplate _damagedStarterTemplate{};
    ItemTemplate _damagedExactTemplate{};
    std::array<ItemTemplate, 3> _costTemplates{};
    std::size_t _oldTemplateSize = 0;
};
}

// The client keeps an item it offered for sale locked until SMSG_SELL_ITEM names it.
// cppcheck-suppress syntaxError
TEST_F(VendorItemSaleTest, RefusedSaleOfRefundableItemIsAnswered)
{
    Item* item = AddRefundable();
    ASSERT_NE(item, nullptr);

    SendSell(item);

    EXPECT_EQ(Seller->GetItemByGuid(item->GetGUID()), item);
    EXPECT_TRUE(item->IsRefundable());
    EXPECT_EQ(Seller->GetMoney(), 0u);
    ASSERT_EQ(SellAnswerCapture::Answers.size(), 1u);
    EXPECT_EQ(SellAnswerCapture::Answers[0].ItemGuid, item->GetGUID());
    EXPECT_EQ(SellAnswerCapture::Answers[0].Result, uint8(SELL_ERR_UNK)); // shows no error text
}

// The client offers a normal sale as soon as the two hours are over, not at the next character save.
// cppcheck-suppress syntaxError
TEST_F(VendorItemSaleTest, ItemSellsOnceItsRefundTimeIsOver)
{
    Item* item = AddRefundable();
    ASSERT_NE(item, nullptr);
    ObjectGuid const itemGuid = item->GetGUID();
    item->SetUInt32Value(ITEM_FIELD_CREATE_PLAYED_TIME, 2 * HOUR + 1);

    SendSell(item);

    EXPECT_EQ(Seller->GetItemByGuid(itemGuid), nullptr);
    EXPECT_EQ(Seller->GetMoney(), WEAPON_SELL_PRICE);
    EXPECT_TRUE(SellAnswerCapture::Answers.empty());
}

// cppcheck-suppress syntaxError
TEST_F(VendorItemSaleTest, UsedChargesLowerTheSellPrice)
{
    Item* item = AddToBackpack(TEST_OIL_ENTRY);
    ASSERT_NE(item, nullptr);
    ASSERT_EQ(item->GetSpellCharges(1), OIL_CHARGES);
    item->SetSpellCharges(1, -2);

    SendSell(item);

    EXPECT_EQ(Seller->GetMoney(), OIL_SELL_PRICE * 2 / 5);
    EXPECT_EQ(Seller->GetUInt32Value(PLAYER_FIELD_BUYBACK_PRICE_1), OIL_SELL_PRICE * 2 / 5);
}

// cppcheck-suppress syntaxError
TEST_F(VendorItemSaleTest, NearlyUsedUpItemStillSellsForOneCopper)
{
    Item* item = AddToBackpack(TEST_CHEAP_CHARGES_ENTRY);
    ASSERT_NE(item, nullptr);
    item->SetSpellCharges(1, -1);

    SendSell(item);

    EXPECT_EQ(Seller->GetMoney(), 1u);
}

// The client goes on offering the refund of an item with a temporary enchant.
// cppcheck-suppress syntaxError
TEST_F(VendorItemSaleTest, TemporaryEnchantKeepsTheRefund)
{
    Item* oiled = AddRefundable();
    Item* poisoned = AddRefundable();
    ASSERT_NE(oiled, nullptr);
    ASSERT_NE(poisoned, nullptr);

    ApplyTemporaryEnchant(oiled, TEST_FREE_ENCHANT);
    ApplyTemporaryEnchant(poisoned, TEST_BINDING_ENCHANT);

    ASSERT_EQ(oiled->GetEnchantmentId(TEMP_ENCHANTMENT_SLOT), TEST_FREE_ENCHANT);
    ASSERT_EQ(poisoned->GetEnchantmentId(TEMP_ENCHANTMENT_SLOT), TEST_BINDING_ENCHANT);
    EXPECT_TRUE(oiled->IsRefundable());
    EXPECT_TRUE(poisoned->IsRefundable());
}

// The client warns that trading ends only for a temporary enchant that binds the item.
// cppcheck-suppress syntaxError
TEST_F(VendorItemSaleTest, OnlyBindingTemporaryEnchantEndsTheTradeTime)
{
    Item* oiled = AddTradeableDrop();
    Item* poisoned = AddTradeableDrop();
    ASSERT_NE(oiled, nullptr);
    ASSERT_NE(poisoned, nullptr);

    ApplyTemporaryEnchant(oiled, TEST_FREE_ENCHANT);
    ApplyTemporaryEnchant(poisoned, TEST_BINDING_ENCHANT);

    EXPECT_TRUE(oiled->IsBOPTradable());
    EXPECT_TRUE(oiled->CanBeTraded(false, true));
    EXPECT_FALSE(poisoned->IsBOPTradable());
}

// cppcheck-suppress syntaxError
TEST_F(VendorItemSaleTest, RefundPutsReturnedItemsInFreeSlots)
{
    Item* item = AddRefundable(TEST_ONE_ITEM_COST);
    ASSERT_NE(item, nullptr);
    ObjectGuid const itemGuid = item->GetGUID();
    FillBackpack(0);

    SendRefund(item);

    ASSERT_EQ(SellAnswerCapture::RefundResults, std::vector<uint32>{ 0u });
    EXPECT_EQ(Seller->GetItemByGuid(itemGuid), nullptr);
    EXPECT_EQ(Seller->GetItemCount(TEST_COST_ENTRY), 1u);
}

// cppcheck-suppress syntaxError
TEST_F(VendorItemSaleTest, RefundOfBagWithItemsIsRefused)
{
    Bag* bag = AddRefundableBag(TEST_ONE_ITEM_COST);
    ASSERT_NE(bag, nullptr);
    Item* content = Seller->StoreNewItem({ ItemPosCount(INVENTORY_SLOT_BAG_START << 8, 1) }, TEST_WEAPON_ENTRY, true);
    ASSERT_EQ(bag->GetItemByPos(0), content);

    SendRefund(bag);

    EXPECT_EQ(SellAnswerCapture::RefundResults, std::vector<uint32>{ 10u });
    EXPECT_EQ(Seller->GetItemByPos(INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_BAG_START), bag);
    EXPECT_EQ(Seller->GetItemCount(TEST_WEAPON_ENTRY), 1u);
}

// cppcheck-suppress syntaxError
TEST_F(VendorItemSaleTest, RefundOfBagIsRefusedWhenReturnedItemsDoNotFit)
{
    Bag* bag = AddRefundableBag(TEST_ONE_ITEM_COST);
    ASSERT_NE(bag, nullptr);
    FillBackpack(0);

    SendRefund(bag);

    EXPECT_EQ(SellAnswerCapture::RefundResults, std::vector<uint32>{ 10u });
    EXPECT_EQ(Seller->GetItemByPos(INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_BAG_START), bag);
    EXPECT_EQ(Seller->GetItemCount(TEST_COST_ENTRY), 0u);
}

// cppcheck-suppress syntaxError
TEST_F(VendorItemSaleTest, RefundIsRefusedWhenReturnedItemsDoNotFit)
{
    Item* item = AddRefundable(TEST_THREE_ITEMS_COST);
    ASSERT_NE(item, nullptr);
    FillBackpack(1);

    SendRefund(item);

    EXPECT_EQ(SellAnswerCapture::RefundResults, std::vector<uint32>{ 10u });
    EXPECT_EQ(Seller->GetItemByGuid(item->GetGUID()), item);
    EXPECT_TRUE(item->IsRefundable());
    EXPECT_EQ(Seller->GetItemCount(TEST_COST_ENTRY), 0u);
}

// cppcheck-suppress syntaxError
TEST_F(VendorItemSaleTest, SoldItemTakesAFreeBuybackSlot)
{
    for (uint8 slot = BUYBACK_SLOT_START; slot < BUYBACK_SLOT_END; ++slot)
        SendSell(AddToBackpack(TEST_OIL_ENTRY));

    Item* const oldest = Seller->GetItemFromBuyBackSlot(BUYBACK_SLOT_START);
    ASSERT_NE(oldest, nullptr);

    // Two slots get free, and the next two items sold take them
    Seller->RemoveItemFromBuyBackSlot(BUYBACK_SLOT_START + 3, true);
    Seller->RemoveItemFromBuyBackSlot(BUYBACK_SLOT_START + 5, true);
    SendSell(AddToBackpack(TEST_OIL_ENTRY));
    SendSell(AddToBackpack(TEST_OIL_ENTRY));

    EXPECT_EQ(Seller->GetItemFromBuyBackSlot(BUYBACK_SLOT_START), oldest);
    EXPECT_NE(Seller->GetItemFromBuyBackSlot(BUYBACK_SLOT_START + 3), nullptr);
    EXPECT_NE(Seller->GetItemFromBuyBackSlot(BUYBACK_SLOT_START + 5), nullptr);
}

// Damaged gear deducts repair cost rounded half away from zero, matching the sell price the client shows:
// rare leather 35 x 7 x 1.25 = 306.25 -> 306 (1070 - 306 = 764);
// common cloth 60 x 5 x 0.8f = 240.0000036 -> 240 (454 - 240 = 214);
// common cloth with 1 lost durability 1 x 2 x 0.8f = 1.6 -> 2 (56 - 2 = 54).
// cppcheck-suppress syntaxError
TEST_F(VendorItemSaleTest, DamagedItemSellPriceRoundsRepairCostToNearest)
{
    Item* rare = AddToBackpack(TEST_DAMAGED_RARE_ENTRY);
    ASSERT_NE(rare, nullptr);
    rare->SetUInt32Value(ITEM_FIELD_DURABILITY, 0);

    SendSell(rare);

    EXPECT_EQ(Seller->GetMoney(), 764u);
    EXPECT_EQ(Seller->GetUInt32Value(PLAYER_FIELD_BUYBACK_PRICE_1), 764u);

    Seller->SetMoney(0);

    Item* vest = AddToBackpack(TEST_DAMAGED_VEST_ENTRY);
    ASSERT_NE(vest, nullptr);
    vest->SetUInt32Value(ITEM_FIELD_DURABILITY, 0);

    SendSell(vest);

    EXPECT_EQ(Seller->GetMoney(), 214u);
    EXPECT_EQ(Seller->GetUInt32Value(PLAYER_FIELD_BUYBACK_PRICE_1 + 1), 214u);

    Seller->SetMoney(0);

    Item* scratched = AddToBackpack(TEST_DAMAGED_EXACT_ENTRY);
    ASSERT_NE(scratched, nullptr);
    scratched->SetUInt32Value(ITEM_FIELD_DURABILITY, 34);

    SendSell(scratched);

    EXPECT_EQ(Seller->GetMoney(), 54u);
    EXPECT_EQ(Seller->GetUInt32Value(PLAYER_FIELD_BUYBACK_PRICE_1 + 2), 54u);
}

// A damaged item whose repair cost equals its sell price still sells for 1 copper, matching the tooltip:
// starter 1c cloth with 1 lost durability (1 x 1 x 0.6f -> 1 == 1);
// common 56c cloth at 0 durability (35 x 2 x 0.8f -> 56 == 56).
// cppcheck-suppress syntaxError
TEST_F(VendorItemSaleTest, DamagedItemSellsForOneCopperWhenRepairEqualsSellPrice)
{
    Item* starter = AddToBackpack(TEST_DAMAGED_STARTER_ENTRY);
    ASSERT_NE(starter, nullptr);
    starter->SetUInt32Value(ITEM_FIELD_DURABILITY, 24);

    SendSell(starter);

    EXPECT_EQ(Seller->GetMoney(), 1u);
    EXPECT_EQ(Seller->GetUInt32Value(PLAYER_FIELD_BUYBACK_PRICE_1), 1u);

    Seller->SetMoney(0);

    Item* exact = AddToBackpack(TEST_DAMAGED_EXACT_ENTRY);
    ASSERT_NE(exact, nullptr);
    exact->SetUInt32Value(ITEM_FIELD_DURABILITY, 0);

    SendSell(exact);

    EXPECT_EQ(Seller->GetMoney(), 1u);
    EXPECT_EQ(Seller->GetUInt32Value(PLAYER_FIELD_BUYBACK_PRICE_1 + 1), 1u);
}

// cppcheck-suppress syntaxError
TEST_F(VendorItemSaleTest, SellingNonEmptyBagSendsOnlyEmptyBagError)
{
    Item* bagItem = Seller->EquipNewItem((INVENTORY_SLOT_BAG_0 << 8) | INVENTORY_SLOT_BAG_START,
        TEST_SELLABLE_BAG_ENTRY, true);
    ASSERT_NE(bagItem, nullptr);
    Bag* bag = bagItem->ToBag();
    ASSERT_NE(bag, nullptr);

    Item* content = Seller->StoreNewItem({ ItemPosCount(INVENTORY_SLOT_BAG_START << 8, 1) }, TEST_WEAPON_ENTRY, true);
    ASSERT_EQ(bag->GetItemByPos(0), content);

    SendSell(bag);

    ASSERT_EQ(SellAnswerCapture::Answers.size(), 1u);
    EXPECT_EQ(SellAnswerCapture::Answers[0].ItemGuid, bag->GetGUID());
    EXPECT_EQ(SellAnswerCapture::Answers[0].Result, uint8(SELL_ERR_ONLY_EMPTY_BAG));
    EXPECT_EQ(Seller->GetItemByPos(INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_BAG_START), bag);
    EXPECT_EQ(bag->GetItemByPos(0), content);
    EXPECT_EQ(Seller->GetMoney(), 0u);

    // Once emptied, the same bag sells normally
    SellAnswerCapture::Answers.clear();
    Seller->DestroyItem(INVENTORY_SLOT_BAG_START, 0, true);
    SendSell(bag);

    EXPECT_TRUE(SellAnswerCapture::Answers.empty());
    EXPECT_EQ(Seller->GetItemByPos(INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_BAG_START), nullptr);
    EXPECT_EQ(Seller->GetMoney(), BAG_SELL_PRICE);
}
