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
#include "Item.h"
#include "ItemTemplate.h"
#include "ObjectMgr.h"
#include "Opcodes.h"
#include "Player.h"
#include "ScriptDefines/ServerScript.h"
#include "SharedDefines.h"
#include "SmartEnum.h"
#include "UnitDefines.h"
#include "WorldPacket.h"
#include "IntegrationTestFixture.h"
#include <array>
#include <cstddef>
#include <gtest/gtest.h>
#include <vector>

namespace
{
enum TestItems : uint32
{
    ITEM_TEST_STAFF_A = 900701,
    ITEM_TEST_STAFF_B,
    ITEM_TEST_ROBE,
    ITEM_TEST_END
};

class EquipErrorCapture : public ServerScript
{
public:
    EquipErrorCapture() : ServerScript("EquipErrorCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (session != Session || packet.GetOpcode() != SMSG_INVENTORY_CHANGE_FAILURE)
            return;

        WorldPacket copy(packet);
        Errors.push_back(copy.read<uint8>());
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new EquipErrorCapture();
    }

    inline static EquipErrorCapture* Instance = nullptr;
    inline static WorldSession* Session = nullptr;
    inline static std::vector<uint8> Errors;
};

class ShapeshiftEquipLockTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        EquipErrorCapture::EnsureRegistered();

        auto* entry = new SpellShapeshiftFormEntry{};
        entry->ID = FORM_SPIRITOFREDEMPTION;
        entry->flags1 = SHAPESHIFT_FLAG_DONT_AUTO_UNSHIFT | SHAPESHIFT_FLAG_CANNOT_CHANGE_EQUIPPED_ITEMS;
        sSpellShapeshiftFormStore.SetEntry(FORM_SPIRITOFREDEMPTION, entry);

        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        _oldTemplateSize = templates->size();
        if (templates->size() < ITEM_TEST_END)
            templates->resize(ITEM_TEST_END);

        AddTemplate(ITEM_TEST_STAFF_A, ITEM_CLASS_WEAPON, ITEM_SUBCLASS_WEAPON_MISC, INVTYPE_WEAPONMAINHAND, 2000);
        AddTemplate(ITEM_TEST_STAFF_B, ITEM_CLASS_WEAPON, ITEM_SUBCLASS_WEAPON_MISC, INVTYPE_WEAPONMAINHAND, 2200);
        AddTemplate(ITEM_TEST_ROBE, ITEM_CLASS_ARMOR, ITEM_SUBCLASS_ARMOR_MISC, INVTYPE_CHEST, 0);

        _priest = CreateTestPlayer(9831, "Redemption");
        _priest->SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_PRIEST);
        _priest->SetLevel(80);
        _priest->SetMaxHealth(10000);
        _priest->SetHealth(10000);

        _equippedWeapon = EquipNew(ITEM_TEST_STAFF_A, EQUIPMENT_SLOT_MAINHAND);
        _equippedRobe = EquipNew(ITEM_TEST_ROBE, EQUIPMENT_SLOT_CHEST);
        _bagWeapon = StoreNew(ITEM_TEST_STAFF_B);

        EquipErrorCapture::Session = _priest->GetSession();
        EquipErrorCapture::Errors.clear();
    }

    void TearDown() override
    {
        EquipErrorCapture::Session = nullptr;
        EquipErrorCapture::Errors.clear();

        IntegrationTestFixture::TearDown();

        sSpellShapeshiftFormStore.SetEntry(FORM_SPIRITOFREDEMPTION, nullptr);

        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        for (uint32 entry = ITEM_TEST_STAFF_A; entry < ITEM_TEST_END; ++entry)
            (*templates)[entry] = nullptr;

        templates->resize(_oldTemplateSize);
    }

    void AddTemplate(uint32 entry, uint32 itemClass, uint32 subClass, InventoryType invType, uint32 delay)
    {
        ItemTemplate& tmpl = _templates[entry - ITEM_TEST_STAFF_A];
        tmpl.ItemId = entry;
        tmpl.Class = itemClass;
        tmpl.SubClass = subClass;
        tmpl.InventoryType = invType;
        tmpl.Delay = delay;
        tmpl.Stackable = 1;
        tmpl.AllowableClass = -1;
        tmpl.AllowableRace = -1;

        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        (*templates)[entry] = &tmpl;
    }

    Item* StoreNew(uint32 entry)
    {
        ItemPosCountVec dest;
        EXPECT_EQ(_priest->CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, entry, 1), EQUIP_ERR_OK);
        Item* item = _priest->StoreNewItem(dest, entry, true);
        EXPECT_NE(item, nullptr);
        return item;
    }

    Item* EquipNew(uint32 entry, uint8 slot)
    {
        Item* item = StoreNew(entry);
        _priest->SwapItem(item->GetPos(), (INVENTORY_SLOT_BAG_0 << 8) | slot);
        EXPECT_EQ(_priest->GetItemByPos(INVENTORY_SLOT_BAG_0, slot), item);
        return item;
    }

    TestPlayer* Priest() const { return _priest; }
    Item* EquippedWeapon() const { return _equippedWeapon; }
    Item* EquippedRobe() const { return _equippedRobe; }
    Item* BagWeapon() const { return _bagWeapon; }

private:
    TestPlayer* _priest = nullptr;
    Item* _equippedWeapon = nullptr;
    Item* _equippedRobe = nullptr;
    Item* _bagWeapon = nullptr;
    std::array<ItemTemplate, ITEM_TEST_END - ITEM_TEST_STAFF_A> _templates{};
    std::size_t _oldTemplateSize = 0;
};
}

// cppcheck-suppress syntaxError
TEST_F(ShapeshiftEquipLockTest, SpiritOfRedemptionBlocksEquipAndUnequipChecks)
{
    Priest()->SetShapeshiftForm(FORM_SPIRITOFREDEMPTION);

    uint16 dest = 0;
    EXPECT_EQ(Priest()->CanEquipItem(NULL_SLOT, dest, BagWeapon(), true, true),
        EQUIP_ERR_SHAPESHIFT_FORM_CANNOT_EQUIP);
    EXPECT_EQ(Priest()->CanUnequipItem((INVENTORY_SLOT_BAG_0 << 8) | EQUIPMENT_SLOT_MAINHAND, false),
        EQUIP_ERR_SHAPESHIFT_FORM_CANNOT_EQUIP);
    EXPECT_EQ(Priest()->CanUnequipItem((INVENTORY_SLOT_BAG_0 << 8) | EQUIPMENT_SLOT_CHEST, false),
        EQUIP_ERR_SHAPESHIFT_FORM_CANNOT_EQUIP);

    // Loading inventory on login must not be blocked
    EXPECT_EQ(Priest()->CanEquipItem(EQUIPMENT_SLOT_MAINHAND, dest, BagWeapon(), true, false), EQUIP_ERR_OK);
    EXPECT_STREQ(EnumUtils::ToConstant(EQUIP_ERR_SHAPESHIFT_FORM_CANNOT_EQUIP),
        "EQUIP_ERR_SHAPESHIFT_FORM_CANNOT_EQUIP");
}

TEST_F(ShapeshiftEquipLockTest, SpiritOfRedemptionSwapItemSendsError90AndKeepsItems)
{
    Priest()->SetShapeshiftForm(FORM_SPIRITOFREDEMPTION);
    EquipErrorCapture::Errors.clear();

    Priest()->SwapItem(BagWeapon()->GetPos(), (INVENTORY_SLOT_BAG_0 << 8) | EQUIPMENT_SLOT_MAINHAND);
    EXPECT_EQ(Priest()->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_MAINHAND), EquippedWeapon());
    ASSERT_EQ(EquipErrorCapture::Errors.size(), 1u);
    EXPECT_EQ(EquipErrorCapture::Errors.back(), uint8(EQUIP_ERR_SHAPESHIFT_FORM_CANNOT_EQUIP));

    Priest()->SwapItem((INVENTORY_SLOT_BAG_0 << 8) | EQUIPMENT_SLOT_CHEST,
        (INVENTORY_SLOT_BAG_0 << 8) | (INVENTORY_SLOT_ITEM_START + 2));
    EXPECT_EQ(Priest()->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_CHEST), EquippedRobe());
    ASSERT_EQ(EquipErrorCapture::Errors.size(), 2u);
    EXPECT_EQ(EquipErrorCapture::Errors.back(), uint8(EQUIP_ERR_SHAPESHIFT_FORM_CANNOT_EQUIP));

    // Leaving Spirit of Redemption restores swapping
    Priest()->SetShapeshiftForm(FORM_NONE);
    Priest()->SwapItem(BagWeapon()->GetPos(), (INVENTORY_SLOT_BAG_0 << 8) | EQUIPMENT_SLOT_MAINHAND);
    EXPECT_EQ(Priest()->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_MAINHAND), BagWeapon());
}
