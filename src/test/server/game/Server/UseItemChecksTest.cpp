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
#include "Bag.h"
#include "DBCStores.h"
#include "DBCStructure.h"
#include "Item.h"
#include "ItemTemplate.h"
#include "ObjectAccessor.h"
#include "ObjectGuid.h"
#include "ObjectMgr.h"
#include "Opcodes.h"
#include "Player.h"
#include "ScriptDefines/AllItemScript.h"
#include "ScriptDefines/ServerScript.h"
#include "SharedDefines.h"
#include "SpellInfo.h"
#include "SpellInfoTestHelper.h"
#include "SpellMgr.h"
#include "UnitDefines.h"
#include "Vehicle.h"
#include "VehicleDefines.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include "gtest/gtest.h"
#include <cstddef>
#include <memory>
#include <tuple>
#include <utility>
#include <vector>

namespace
{
    constexpr uint32 TEST_BAG_ITEM_ID = 99561;
    constexpr uint32 TEST_POTION_ITEM_ID = 99562;
    constexpr uint32 TEST_VEHICLE_ITEM_ID = 99563;
    constexpr uint32 TEST_MOUNTED_ITEM_ID = 99564;
    constexpr uint32 TEST_WEAPON_ITEM_ID = 99565;

    constexpr uint32 REGULAR_SPELL_ID = 99571;
    constexpr uint32 VEHICLE_SPELL_ID = 99572;
    constexpr uint32 MOUNTED_SPELL_ID = 99573;

    constexpr uint32 TEST_VEHICLE_ID = 90061;
    constexpr uint32 TEST_DRIVER_SEAT_ID = 90062;
    constexpr uint32 TEST_ATTACK_SEAT_ID = 90063;
    constexpr uint8 TEST_CAST_COUNT = 9;

    using CastFailed = std::tuple<uint8 /*castCount*/, uint32 /*spellId*/, uint8 /*reason*/>;

    class UseItemChecksPacketCapture : public ServerScript
    {
    public:
        UseItemChecksPacketCapture() : ServerScript("UseItemChecksPacketCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

        void OnPacketSent(WorldSession* /*session*/, WorldPacket const& packet) override
        {
            if (!Capturing)
                return;

            WorldPacket copy(packet);
            if (packet.GetOpcode() == SMSG_CAST_FAILED)
            {
                uint8 castCount = 0;
                uint32 spellId = 0;
                uint8 reason = 0;
                copy >> castCount >> spellId >> reason;
                CastFailures.emplace_back(castCount, spellId, reason);
            }
            else if (packet.GetOpcode() == SMSG_INVENTORY_CHANGE_FAILURE)
            {
                uint8 error = 0;
                copy >> error;
                ObjectGuid itemGuid = error != EQUIP_ERR_OK ? copy.read<ObjectGuid>() : ObjectGuid::Empty;
                EquipErrors.emplace_back(error, itemGuid);
            }
        }

        static void Reset(bool capturing)
        {
            Capturing = capturing;
            CastFailures.clear();
            EquipErrors.clear();
        }

        inline static bool Capturing = false;
        inline static std::vector<CastFailed> CastFailures;
        inline static std::vector<std::pair<uint8, ObjectGuid>> EquipErrors;
    };

    class UseItemChecksUseCapture : public AllItemScript
    {
    public:
        UseItemChecksUseCapture() : AllItemScript("UseItemChecksUseCapture") { }

        bool CanItemUse(Player* /*player*/, Item* item, SpellCastTargets const& /*targets*/) override
        {
            if (!Capturing)
                return false;

            UsedItems.push_back(item->GetEntry());
            return true;
        }

        static void Reset(bool capturing)
        {
            Capturing = capturing;
            UsedItems.clear();
        }

        inline static bool Capturing = false;
        inline static std::vector<uint32> UsedItems;
    };

    ItemTemplate MakeConsumableTemplate(uint32 entry, uint32 spellId)
    {
        ItemTemplate tmpl{};
        tmpl.ItemId = entry;
        tmpl.Class = ITEM_CLASS_CONSUMABLE;
        tmpl.InventoryType = INVTYPE_NON_EQUIP;
        tmpl.AllowableClass = -1;
        tmpl.AllowableRace = -1;
        tmpl.Stackable = 20;
        tmpl.Spells[0].SpellId = static_cast<int32>(spellId);
        tmpl.Spells[0].SpellTrigger = ITEM_SPELLTRIGGER_ON_USE;
        return tmpl;
    }

    ItemTemplate MakeBagTemplate(uint32 entry, uint32 slots)
    {
        ItemTemplate tmpl{};
        tmpl.ItemId = entry;
        tmpl.Class = ITEM_CLASS_CONTAINER;
        tmpl.SubClass = ITEM_SUBCLASS_CONTAINER;
        tmpl.InventoryType = INVTYPE_BAG;
        tmpl.ContainerSlots = slots;
        tmpl.AllowableClass = -1;
        tmpl.AllowableRace = -1;
        tmpl.Stackable = 1;
        return tmpl;
    }

    ItemTemplate MakeWeaponTemplate(uint32 entry)
    {
        ItemTemplate tmpl{};
        tmpl.ItemId = entry;
        tmpl.Class = ITEM_CLASS_WEAPON;
        tmpl.SubClass = ITEM_SUBCLASS_WEAPON_SWORD;
        tmpl.InventoryType = INVTYPE_WEAPON;
        tmpl.AllowableClass = -1;
        tmpl.AllowableRace = -1;
        tmpl.Stackable = 1;
        return tmpl;
    }

    class UseItemChecksTest : public IntegrationTestFixture
    {
    protected:
        void SetUp() override
        {
            IntegrationTestFixture::SetUp();

            static UseItemChecksPacketCapture* packetCapture = new UseItemChecksPacketCapture();
            static UseItemChecksUseCapture* useCapture = new UseItemChecksUseCapture();
            (void)packetCapture;
            (void)useCapture;

            _bagTemplate = MakeBagTemplate(TEST_BAG_ITEM_ID, 18);
            _potionTemplate = MakeConsumableTemplate(TEST_POTION_ITEM_ID, REGULAR_SPELL_ID);
            _vehicleItemTemplate = MakeConsumableTemplate(TEST_VEHICLE_ITEM_ID, VEHICLE_SPELL_ID);
            _mountedItemTemplate = MakeConsumableTemplate(TEST_MOUNTED_ITEM_ID, MOUNTED_SPELL_ID);
            _weaponTemplate = MakeWeaponTemplate(TEST_WEAPON_ITEM_ID);

            auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
            _oldTemplateSize = templates->size();
            if (templates->size() <= TEST_WEAPON_ITEM_ID)
                templates->resize(TEST_WEAPON_ITEM_ID + 1);

            (*templates)[TEST_BAG_ITEM_ID] = &_bagTemplate;
            (*templates)[TEST_POTION_ITEM_ID] = &_potionTemplate;
            (*templates)[TEST_VEHICLE_ITEM_ID] = &_vehicleItemTemplate;
            (*templates)[TEST_MOUNTED_ITEM_ID] = &_mountedItemTemplate;
            (*templates)[TEST_WEAPON_ITEM_ID] = &_weaponTemplate;

            SpellInfo* regularSpell = SpellInfoBuilder().WithId(REGULAR_SPELL_ID).Build();
            sSpellMgr->SetSpellInfoForTest(REGULAR_SPELL_ID, regularSpell);

            SpellInfo* vehicleSpell = SpellInfoBuilder().WithId(VEHICLE_SPELL_ID).Build();
            vehicleSpell->AttributesEx6 = SPELL_ATTR6_ALLOW_WHILE_RIDING_VEHICLE;
            sSpellMgr->SetSpellInfoForTest(VEHICLE_SPELL_ID, vehicleSpell);

            SpellInfo* mountedSpell = SpellInfoBuilder().WithId(MOUNTED_SPELL_ID).Build();
            mountedSpell->Attributes = SPELL_ATTR0_ALLOW_WHILE_MOUNTED;
            sSpellMgr->SetSpellInfoForTest(MOUNTED_SPELL_ID, mountedSpell);

            EnsureVehicleEntriesRegistered();

            _player = CreateTestPlayer(9561, "Itemchecker");
            _player->SetLevel(80);

            UseItemChecksPacketCapture::Reset(true);
            UseItemChecksUseCapture::Reset(true);
        }

        void TearDown() override
        {
            UseItemChecksPacketCapture::Reset(false);
            UseItemChecksUseCapture::Reset(false);

            if (_player)
                _player->m_mover = _player;

            if (_bag)
            {
                for (uint8 slot : _bagSlots)
                    _bag->RemoveItem(slot, false);

                _bagSlots.clear();
                _player->RemoveItem(INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_BAG_START, false);
                _bag.reset();
            }

            for (uint8 slot : _invSlots)
                _player->RemoveItem(INVENTORY_SLOT_BAG_0, slot, false);

            _invSlots.clear();
            _items.clear();

            IntegrationTestFixture::TearDown();

            for (uint32 spellId : { REGULAR_SPELL_ID, VEHICLE_SPELL_ID, MOUNTED_SPELL_ID })
                sSpellMgr->SetSpellInfoForTest(spellId, nullptr);

            auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
            for (uint32 itemId : { TEST_BAG_ITEM_ID, TEST_POTION_ITEM_ID, TEST_VEHICLE_ITEM_ID, TEST_MOUNTED_ITEM_ID,
                TEST_WEAPON_ITEM_ID })
                (*templates)[itemId] = nullptr;

            templates->resize(_oldTemplateSize);
        }

        static void EnsureVehicleEntriesRegistered()
        {
            static bool registered = false;
            if (registered)
                return;

            auto* driverSeat = new VehicleSeatEntry{};
            driverSeat->m_ID = TEST_DRIVER_SEAT_ID;
            driverSeat->m_flags = VEHICLE_SEAT_FLAG_CAN_CONTROL | VEHICLE_SEAT_FLAG_CAN_ENTER_OR_EXIT;
            sVehicleSeatStore.SetEntry(TEST_DRIVER_SEAT_ID, driverSeat);

            auto* attackSeat = new VehicleSeatEntry{};
            attackSeat->m_ID = TEST_ATTACK_SEAT_ID;
            attackSeat->m_flags = VEHICLE_SEAT_FLAG_CAN_CONTROL | VEHICLE_SEAT_FLAG_CAN_ATTACK |
                VEHICLE_SEAT_FLAG_CAN_ENTER_OR_EXIT;
            sVehicleSeatStore.SetEntry(TEST_ATTACK_SEAT_ID, attackSeat);

            auto* vehicle = new VehicleEntry{};
            vehicle->m_ID = TEST_VEHICLE_ID;
            vehicle->m_seatID[0] = TEST_DRIVER_SEAT_ID;
            vehicle->m_seatID[1] = TEST_ATTACK_SEAT_ID;
            sVehicleStore.SetEntry(TEST_VEHICLE_ID, vehicle);

            registered = true;
        }

        Item* GiveInventoryItem(uint32 entry, uint8 slot)
        {
            auto item = std::make_unique<Item>();
            EXPECT_TRUE(item->Create(_nextItemGuid++, entry, _player));
            _player->VisualizeItem(slot, item.get());
            _invSlots.push_back(slot);
            _items.push_back(std::move(item));
            return _items.back().get();
        }

        Item* GiveBagItem(uint32 entry, uint8 bagSlot)
        {
            if (!_bag)
            {
                _bag = std::make_unique<Bag>();
                EXPECT_TRUE(_bag->Create(_nextItemGuid++, TEST_BAG_ITEM_ID, _player));
                _player->VisualizeItem(INVENTORY_SLOT_BAG_START, _bag.get());
            }

            auto item = std::make_unique<Item>();
            EXPECT_TRUE(item->Create(_nextItemGuid++, entry, _player));
            _bag->StoreItem(bagSlot, item.get(), false);
            _bagSlots.push_back(bagSlot);
            _items.push_back(std::move(item));
            return _items.back().get();
        }

        void SendUseItem(uint8 bag, uint8 slot, Item const* item, uint32 spellId, uint8 castCount = TEST_CAST_COUNT)
        {
            UseItemChecksPacketCapture::CastFailures.clear();
            UseItemChecksPacketCapture::EquipErrors.clear();
            UseItemChecksUseCapture::UsedItems.clear();

            WorldPacket packet(CMSG_USE_ITEM, 1 + 1 + 1 + 4 + 8 + 4 + 1 + 4);
            packet << bag << slot << castCount << spellId;
            packet << item->GetGUID() << uint32(0) << uint8(0) << uint32(TARGET_FLAG_NONE);
            _player->GetSession()->HandleUseItemOpcode(packet);
        }

        ItemTemplate _bagTemplate{};
        ItemTemplate _potionTemplate{};
        ItemTemplate _vehicleItemTemplate{};
        ItemTemplate _mountedItemTemplate{};
        ItemTemplate _weaponTemplate{};
        std::size_t _oldTemplateSize = 0;
        ObjectGuid::LowType _nextItemGuid = 1;
        std::unique_ptr<Bag> _bag;
        std::vector<uint8> _bagSlots;
        std::vector<uint8> _invSlots;
        std::vector<std::unique_ptr<Item>> _items;
        TestPlayer* _player = nullptr;
    };
}

// cppcheck-suppress syntaxError
TEST_F(UseItemChecksTest, DisarmDoesNotBlockEquippedBagSlotsMatchingWeaponIndices)
{
    Item* bagSlot16 = GiveBagItem(TEST_POTION_ITEM_ID, EQUIPMENT_SLOT_MAINHAND);
    Item* bagSlot17 = GiveBagItem(TEST_POTION_ITEM_ID, EQUIPMENT_SLOT_OFFHAND);
    Item* bagSlot18 = GiveBagItem(TEST_POTION_ITEM_ID, EQUIPMENT_SLOT_RANGED);
    Item* backpackItem = GiveInventoryItem(TEST_POTION_ITEM_ID, INVENTORY_SLOT_ITEM_START);
    GiveInventoryItem(TEST_WEAPON_ITEM_ID, EQUIPMENT_SLOT_MAINHAND);
    GiveInventoryItem(TEST_WEAPON_ITEM_ID, EQUIPMENT_SLOT_OFFHAND);
    GiveInventoryItem(TEST_WEAPON_ITEM_ID, EQUIPMENT_SLOT_RANGED);

    _player->SetUnitFlag(UNIT_FLAG_DISARMED);
    _player->SetUnitFlag2(UNIT_FLAG2_DISARM_OFFHAND);
    _player->SetUnitFlag2(UNIT_FLAG2_DISARM_RANGED);

    EXPECT_EQ(_player->GetUseableItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_MAINHAND), nullptr);
    EXPECT_EQ(_player->GetUseableItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_OFFHAND), nullptr);
    EXPECT_EQ(_player->GetUseableItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_RANGED), nullptr);
    EXPECT_EQ(_player->GetUseableItemByPos(INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_ITEM_START), backpackItem);

    EXPECT_EQ(_player->GetUseableItemByPos(INVENTORY_SLOT_BAG_START, EQUIPMENT_SLOT_MAINHAND), bagSlot16);
    EXPECT_EQ(_player->GetUseableItemByPos(INVENTORY_SLOT_BAG_START, EQUIPMENT_SLOT_OFFHAND), bagSlot17);
    EXPECT_EQ(_player->GetUseableItemByPos(INVENTORY_SLOT_BAG_START, EQUIPMENT_SLOT_RANGED), bagSlot18);

    for (auto const& [slot, item] : std::vector<std::pair<uint8, Item*>>{
        { EQUIPMENT_SLOT_MAINHAND, bagSlot16 },
        { EQUIPMENT_SLOT_OFFHAND, bagSlot17 },
        { EQUIPMENT_SLOT_RANGED, bagSlot18 } })
    {
        SendUseItem(INVENTORY_SLOT_BAG_START, slot, item, REGULAR_SPELL_ID);
        EXPECT_TRUE(UseItemChecksPacketCapture::EquipErrors.empty());
        EXPECT_EQ(UseItemChecksUseCapture::UsedItems, std::vector<uint32>{ TEST_POTION_ITEM_ID });
    }
}

TEST_F(UseItemChecksTest, VehicleDriverUsesOnlyItemsAllowedBySeat)
{
    Item* regularItem = GiveInventoryItem(TEST_POTION_ITEM_ID, INVENTORY_SLOT_ITEM_START);
    Item* vehicleItem = GiveInventoryItem(TEST_VEHICLE_ITEM_ID, INVENTORY_SLOT_ITEM_START + 1);
    Item* mountedItem = GiveInventoryItem(TEST_MOUNTED_ITEM_ID, INVENTORY_SLOT_ITEM_START + 2);

    TestCreature* vehicleUnit = CreateTestCreature(9562, 9562, FACTION_FRIENDLY);
    ASSERT_TRUE(vehicleUnit->CreateVehicleKit(TEST_VEHICLE_ID, 0));
    Vehicle* vehicle = vehicleUnit->GetVehicleKit();
    ASSERT_NE(vehicle, nullptr);

    // Seat 0: controllable driver seat without CAN_ATTACK.
    vehicle->Seats.at(0).Passenger.Guid = _player->GetGUID();
    _player->m_mover = vehicleUnit;

    SendUseItem(INVENTORY_SLOT_BAG_0, vehicleItem->GetSlot(), vehicleItem, VEHICLE_SPELL_ID);
    EXPECT_TRUE(UseItemChecksPacketCapture::CastFailures.empty());
    EXPECT_EQ(UseItemChecksUseCapture::UsedItems, std::vector<uint32>{ TEST_VEHICLE_ITEM_ID });

    SendUseItem(INVENTORY_SLOT_BAG_0, mountedItem->GetSlot(), mountedItem, MOUNTED_SPELL_ID);
    EXPECT_TRUE(UseItemChecksPacketCapture::CastFailures.empty());
    EXPECT_EQ(UseItemChecksUseCapture::UsedItems, std::vector<uint32>{ TEST_MOUNTED_ITEM_ID });

    SendUseItem(INVENTORY_SLOT_BAG_0, regularItem->GetSlot(), regularItem, REGULAR_SPELL_ID);
    EXPECT_TRUE(UseItemChecksUseCapture::UsedItems.empty());
    EXPECT_EQ(UseItemChecksPacketCapture::CastFailures,
        (std::vector<CastFailed>{ CastFailed(TEST_CAST_COUNT, REGULAR_SPELL_ID, SPELL_FAILED_DONT_REPORT) }));

    // Seat 1: controllable driver seat with CAN_ATTACK allows regular usable items.
    vehicle->Seats.at(0).Passenger.Guid.Clear();
    vehicle->Seats.at(1).Passenger.Guid = _player->GetGUID();

    SendUseItem(INVENTORY_SLOT_BAG_0, regularItem->GetSlot(), regularItem, REGULAR_SPELL_ID);
    EXPECT_TRUE(UseItemChecksPacketCapture::CastFailures.empty());
    EXPECT_EQ(UseItemChecksUseCapture::UsedItems, std::vector<uint32>{ TEST_POTION_ITEM_ID });

    // Controlling a unit without being seated on it (e.g. Eyes of the Beast or creature possess) stays refused.
    vehicle->Seats.at(1).Passenger.Guid.Clear();
    SendUseItem(INVENTORY_SLOT_BAG_0, vehicleItem->GetSlot(), vehicleItem, VEHICLE_SPELL_ID);
    EXPECT_TRUE(UseItemChecksUseCapture::UsedItems.empty());
    EXPECT_EQ(UseItemChecksPacketCapture::CastFailures,
        (std::vector<CastFailed>{ CastFailed(TEST_CAST_COUNT, VEHICLE_SPELL_ID, SPELL_FAILED_DONT_REPORT) }));

    // Possessing another unit stays refused even if seated on a vehicle.
    TestPlayer* controlledPlayer = CreateTestPlayer(9563, "Controlled");
    vehicle->Seats.at(1).Passenger.Guid = _player->GetGUID();
    ObjectAccessor::AddObject(static_cast<Player*>(controlledPlayer));
    _player->SetGuidValue(UNIT_FIELD_CHARM, controlledPlayer->GetGUID());
    controlledPlayer->AddUnitState(UNIT_STATE_POSSESSED);

    SendUseItem(INVENTORY_SLOT_BAG_0, vehicleItem->GetSlot(), vehicleItem, VEHICLE_SPELL_ID);
    EXPECT_TRUE(UseItemChecksUseCapture::UsedItems.empty());
    EXPECT_EQ(UseItemChecksPacketCapture::CastFailures,
        (std::vector<CastFailed>{ CastFailed(TEST_CAST_COUNT, VEHICLE_SPELL_ID, SPELL_FAILED_DONT_REPORT) }));

    _player->SetGuidValue(UNIT_FIELD_CHARM, ObjectGuid::Empty);
    controlledPlayer->ClearUnitState(UNIT_STATE_POSSESSED);
    ObjectAccessor::RemoveObject(static_cast<Player*>(controlledPlayer));
    vehicle->Seats.at(1).Passenger.Guid.Clear();
    vehicleUnit->RemoveVehicleKit();

    // Controlling another player (e.g. Mind Control) stays refused.
    _player->m_mover = controlledPlayer;

    SendUseItem(INVENTORY_SLOT_BAG_0, vehicleItem->GetSlot(), vehicleItem, VEHICLE_SPELL_ID);
    EXPECT_TRUE(UseItemChecksUseCapture::UsedItems.empty());
    EXPECT_EQ(UseItemChecksPacketCapture::CastFailures,
        (std::vector<CastFailed>{ CastFailed(TEST_CAST_COUNT, VEHICLE_SPELL_ID, SPELL_FAILED_DONT_REPORT) }));

    _player->m_mover = _player;
}
