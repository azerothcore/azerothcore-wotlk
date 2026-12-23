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

// Game headers before IntegrationTestFixture.h (which pulls in using namespace testing).
#include "DBCStores.h"
#include "Item.h"
#include "ItemTemplate.h"
#include "ObjectMgr.h"
#include "Opcodes.h"
#include "ScriptDefines/AllItemScript.h"
#include "ScriptDefines/ServerScript.h"
#include "SpellInfoTestHelper.h"
#include "SpellMgr.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include "gtest/gtest.h"
#include <memory>
#include <vector>

/*
 * CMSG_USE_ITEM in a shapeshift form: the client uses an item in a form without the stance flag only when the form
 * allows any item (0x80), the form allows equipped items (0x40) and the item is equippable, or the item has
 * ITEM_FLAG_USE_WHEN_SHAPESHIFTED. Otherwise it leaves the form first or shows "Can't use items while shapeshifted".
 */

namespace
{
    constexpr uint32 POTION_ITEM_ID = 99411;
    constexpr uint32 TRINKET_ITEM_ID = 99412;
    constexpr uint32 USE_SPELL_ID = 99413;
    constexpr uint8 CAST_COUNT = 7;
    // Only the item-use flags matter here; Flight Form's real flags have neither item-use bit
    constexpr uint32 FLIGHT_FORM_FLAGS = 0x00000008;
    constexpr ShapeshiftForm EQUIPPED_ITEMS_FORM = FORM_AMBIENT;

    struct CastFailed
    {
        uint8 CastCount = 0;
        uint32 SpellId = 0;
        uint8 Reason = 0;
    };

    // Collects SMSG_CAST_FAILED while Capturing is set (the test sessions have no socket).
    class CastFailedCapture : public ServerScript
    {
    public:
        CastFailedCapture() : ServerScript("UseItemShapeshiftCastFailedCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

        void OnPacketSent(WorldSession* /*session*/, WorldPacket const& packet) override
        {
            if (!Capturing || packet.GetOpcode() != SMSG_CAST_FAILED)
                return;

            WorldPacket copy(packet);
            CastFailed failed;
            copy >> failed.CastCount >> failed.SpellId >> failed.Reason;
            Sent.push_back(failed);
        }

        inline static bool Capturing = false;
        inline static std::vector<CastFailed> Sent;
    };

    // Records the items that got past the handler's checks and stops there, before the cast.
    class ItemUseCapture : public AllItemScript
    {
    public:
        ItemUseCapture() : AllItemScript("UseItemShapeshiftItemUseCapture") { }

        bool CanItemUse(Player* /*player*/, Item* item, SpellCastTargets const& /*targets*/) override
        {
            if (!Capturing)
                return false;

            Used.push_back(item->GetEntry());
            return true;
        }

        inline static bool Capturing = false;
        inline static std::vector<uint32> Used;
    };

    void EnsureCapturesRegistered()
    {
        static CastFailedCapture* castFailed = new CastFailedCapture();
        static ItemUseCapture* itemUse = new ItemUseCapture();
        (void)castFailed;
        (void)itemUse;
    }

    class UseItemShapeshiftTest : public IntegrationTestFixture
    {
    protected:
        void SetUp() override
        {
            IntegrationTestFixture::SetUp();
            EnsureCapturesRegistered();

            _potionTemplate = MakeTemplate(POTION_ITEM_ID, INVTYPE_NON_EQUIP);
            _trinketTemplate = MakeTemplate(TRINKET_ITEM_ID, INVTYPE_TRINKET);
            auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
            _oldTemplateSize = templates->size();
            if (templates->size() <= TRINKET_ITEM_ID)
                templates->resize(TRINKET_ITEM_ID + 1);
            (*templates)[POTION_ITEM_ID] = &_potionTemplate;
            (*templates)[TRINKET_ITEM_ID] = &_trinketTemplate;

            sSpellMgr->SetSpellInfoForTest(USE_SPELL_ID, SpellInfoBuilder().WithId(USE_SPELL_ID).Build());

            SetForm(FORM_FLIGHT, FLIGHT_FORM_FLAGS);
            SetForm(EQUIPPED_ITEMS_FORM, SHAPESHIFT_FLAG_CAN_USE_EQUIPPED_ITEMS);

            _player = CreateTestPlayer(9411, "Formuser");
            _player->SetLevel(80);

            CastFailedCapture::Sent.clear();
            ItemUseCapture::Used.clear();
            CastFailedCapture::Capturing = true;
            ItemUseCapture::Capturing = true;
        }

        void TearDown() override
        {
            CastFailedCapture::Capturing = false;
            ItemUseCapture::Capturing = false;
            CastFailedCapture::Sent.clear();
            ItemUseCapture::Used.clear();

            for (auto const& [bag, slot] : _slots)
                _player->RemoveItem(bag, slot, false);
            _slots.clear();
            _items.clear();

            IntegrationTestFixture::TearDown();

            sSpellShapeshiftFormStore.SetEntry(FORM_FLIGHT, nullptr);
            sSpellShapeshiftFormStore.SetEntry(EQUIPPED_ITEMS_FORM, nullptr);
            sSpellMgr->SetSpellInfoForTest(USE_SPELL_ID, nullptr); // deletes the SpellInfo

            auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
            (*templates)[POTION_ITEM_ID] = nullptr;
            (*templates)[TRINKET_ITEM_ID] = nullptr;
            templates->resize(_oldTemplateSize);
        }

        static ItemTemplate MakeTemplate(uint32 entry, InventoryType inventoryType)
        {
            ItemTemplate tmpl{};
            tmpl.ItemId = entry;
            tmpl.Class = inventoryType == INVTYPE_NON_EQUIP ? ITEM_CLASS_CONSUMABLE : ITEM_CLASS_ARMOR;
            tmpl.InventoryType = inventoryType;
            tmpl.AllowableClass = -1;
            tmpl.AllowableRace = -1;
            tmpl.Stackable = 20;
            tmpl.Spells[0].SpellId = USE_SPELL_ID;
            tmpl.Spells[0].SpellTrigger = ITEM_SPELLTRIGGER_ON_USE;
            return tmpl;
        }

        static void SetForm(ShapeshiftForm form, uint32 flags)
        {
            auto* entry = new SpellShapeshiftFormEntry{};
            entry->ID = form;
            entry->flags1 = flags;
            sSpellShapeshiftFormStore.SetEntry(form, entry);
        }

        Item* GiveItem(uint32 entry, uint8 slot)
        {
            auto item = std::make_unique<Item>();
            EXPECT_TRUE(item->Create(slot + 1, entry, _player));
            _player->VisualizeItem(slot, item.get());
            _slots.emplace_back(INVENTORY_SLOT_BAG_0, slot);
            _items.push_back(std::move(item));
            return _items.back().get();
        }

        // CMSG_USE_ITEM as the client sends it, with a self target
        void UseItem(Item* item)
        {
            WorldPacket packet(CMSG_USE_ITEM, 1 + 1 + 1 + 4 + 8 + 4 + 1 + 4);
            packet << uint8(INVENTORY_SLOT_BAG_0) << uint8(item->GetSlot()) << CAST_COUNT << USE_SPELL_ID;
            packet << item->GetGUID() << uint32(0) << uint8(0) << uint32(TARGET_FLAG_NONE);
            _player->GetSession()->HandleUseItemOpcode(packet);
        }

        static void ExpectRefused()
        {
            EXPECT_TRUE(ItemUseCapture::Used.empty());
            ASSERT_EQ(CastFailedCapture::Sent.size(), 1u);
            EXPECT_EQ(CastFailedCapture::Sent[0].CastCount, CAST_COUNT);
            EXPECT_EQ(CastFailedCapture::Sent[0].SpellId, USE_SPELL_ID);
            EXPECT_EQ(CastFailedCapture::Sent[0].Reason, uint8(SPELL_FAILED_NO_ITEMS_WHILE_SHAPESHIFTED));
            CastFailedCapture::Sent.clear();
        }

        static void ExpectUsed(uint32 entry)
        {
            EXPECT_TRUE(CastFailedCapture::Sent.empty());
            ASSERT_EQ(ItemUseCapture::Used.size(), 1u);
            EXPECT_EQ(ItemUseCapture::Used[0], entry);
            ItemUseCapture::Used.clear();
        }

        ItemTemplate _potionTemplate{};
        ItemTemplate _trinketTemplate{};
        size_t _oldTemplateSize = 0;
        std::vector<std::unique_ptr<Item>> _items;
        std::vector<std::pair<uint8, uint8>> _slots;
        TestPlayer* _player = nullptr;
    };
}

// Flight Form allows no item: the potion is refused until the form is gone or the item is flagged for forms.
// cppcheck-suppress syntaxError
TEST_F(UseItemShapeshiftTest, FormWithoutItemUseRefusesItem)
{
    Item* potion = GiveItem(POTION_ITEM_ID, INVENTORY_SLOT_ITEM_START);
    _player->SetShapeshiftForm(FORM_FLIGHT);

    UseItem(potion);
    ExpectRefused();

    _potionTemplate.Flags = ITEM_FLAG_USE_WHEN_SHAPESHIFTED;
    UseItem(potion);
    ExpectUsed(POTION_ITEM_ID);

    _potionTemplate.Flags = ItemFlags(0);
    _player->SetShapeshiftForm(FORM_NONE);
    UseItem(potion);
    ExpectUsed(POTION_ITEM_ID);
}

// A form with only the equipped-items flag allows the equipped trinket and refuses the potion in the backpack.
TEST_F(UseItemShapeshiftTest, EquippedItemsFormRefusesBagItem)
{
    Item* potion = GiveItem(POTION_ITEM_ID, INVENTORY_SLOT_ITEM_START);
    Item* trinket = GiveItem(TRINKET_ITEM_ID, EQUIPMENT_SLOT_TRINKET1);
    _player->SetShapeshiftForm(EQUIPPED_ITEMS_FORM);

    UseItem(potion);
    ExpectRefused();

    UseItem(trinket);
    ExpectUsed(TRINKET_ITEM_ID);
}
