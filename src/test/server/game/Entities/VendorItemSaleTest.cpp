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
#include "Spell.h"
#include "SpellInfoTestHelper.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include <vector>

namespace
{
constexpr uint32 TEST_WEAPON_ENTRY        = 904201;
constexpr uint32 TEST_OIL_ENTRY           = 904202;
constexpr uint32 TEST_CHEAP_CHARGES_ENTRY = 904203;
constexpr uint32 TEST_VENDOR_ENTRY        = 904211;

constexpr uint32 TEST_SPELL_ID            = 904221;
constexpr uint32 TEST_FREE_ENCHANT        = 904231; // oils, sharpening stones
constexpr uint32 TEST_BINDING_ENCHANT     = 904232; // poisons, shaman weapon imbues

constexpr uint32 WEAPON_SELL_PRICE        = 5000;
constexpr uint32 OIL_SELL_PRICE           = 1000;
constexpr int32 OIL_CHARGES               = -5;     // negative: the item is gone after the last use
constexpr uint32 CHEAP_SELL_PRICE         = 25;
constexpr int32 CHEAP_CHARGES             = -50;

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
        if (session != Session || packet.GetOpcode() != SMSG_SELL_ITEM)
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

        _weaponTemplate = MakeTemplate(TEST_WEAPON_ENTRY, WEAPON_SELL_PRICE, 0);
        _oilTemplate = MakeTemplate(TEST_OIL_ENTRY, OIL_SELL_PRICE, OIL_CHARGES);
        _cheapTemplate = MakeTemplate(TEST_CHEAP_CHARGES_ENTRY, CHEAP_SELL_PRICE, CHEAP_CHARGES);

        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        _oldTemplateSize = templates->size();
        if (templates->size() <= TEST_CHEAP_CHARGES_ENTRY)
            templates->resize(TEST_CHEAP_CHARGES_ENTRY + 1);
        (*templates)[TEST_WEAPON_ENTRY] = &_weaponTemplate;
        (*templates)[TEST_OIL_ENTRY] = &_oilTemplate;
        (*templates)[TEST_CHEAP_CHARGES_ENTRY] = &_cheapTemplate;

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
    }

    void TearDown() override
    {
        SellAnswerCapture::Session = nullptr;
        SellAnswerCapture::Answers.clear();

        GetTestMap()->GetObjectsStore().Remove<Creature>(Vendor->GetGUID());
        ObjectAccessor::RemoveObject<Player>(Seller);

        DrainCharacterQueue();
        IntegrationTestFixture::TearDown();

        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        (*templates)[TEST_WEAPON_ENTRY] = nullptr;
        (*templates)[TEST_OIL_ENTRY] = nullptr;
        (*templates)[TEST_CHEAP_CHARGES_ENTRY] = nullptr;
        templates->resize(_oldTemplateSize);
    }

    Item* AddToBackpack(uint32 entry)
    {
        ItemPosCountVec dest;
        if (Seller->CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, entry, 1) != EQUIP_ERR_OK)
            return nullptr;

        return Seller->StoreNewItem(dest, entry, true);
    }

    // The state Player::_StoreOrEquipNewItem gives an item bought for an extended cost
    Item* AddRefundable()
    {
        Item* item = AddToBackpack(TEST_WEAPON_ENTRY);
        if (!item)
            return nullptr;

        item->SetFlag(ITEM_FIELD_FLAGS, ITEM_FIELD_FLAG_REFUNDABLE);
        item->SetRefundRecipient(Seller->GetGUID().GetCounter());
        Seller->AddRefundReference(item->GetGUID());
        return item;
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

    ItemTemplate _weaponTemplate{};
    ItemTemplate _oilTemplate{};
    ItemTemplate _cheapTemplate{};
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
