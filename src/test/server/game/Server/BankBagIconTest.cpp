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
constexpr uint32 TEST_CLOTH_ENTRY  = 904701;
constexpr uint32 TEST_FILLER_ENTRY = 904702;
constexpr uint32 TEST_BAG_ENTRY    = 904703;
constexpr uint32 TEST_KEY_ENTRY    = 904704;
constexpr uint32 TEST_BANKER_ENTRY = 904710;

constexpr uint8 BANK_BAG_1 = BANK_SLOT_BAG_START;

struct BankBagIconEquipError
{
    uint8 Code = 0;
    ObjectGuid Item1;
    ObjectGuid Item2;
};

uint16 Pos(uint8 bag, uint8 slot)
{
    return uint16((bag << 8) | slot);
}

class BankBagIconPacketCapture : public ServerScript
{
public:
    BankBagIconPacketCapture() : ServerScript("BankBagIconPacketCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (session != Session || packet.GetOpcode() != SMSG_INVENTORY_CHANGE_FAILURE)
            return;

        WorldPacket copy(packet);
        BankBagIconEquipError error;
        copy >> error.Code;
        if (error.Code != EQUIP_ERR_OK)
            copy >> error.Item1 >> error.Item2;

        EquipErrors.push_back(error);
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new BankBagIconPacketCapture();
    }

    static void Clear()
    {
        EquipErrors.clear();
    }

    inline static BankBagIconPacketCapture* Instance = nullptr;
    inline static WorldSession* Session = nullptr;
    inline static std::vector<BankBagIconEquipError> EquipErrors;
};

ItemTemplate MakeTemplate(uint32 entry, uint32 itemClass, uint32 subClass, uint32 inventoryType, int32 stackable,
    uint32 containerSlots = 0)
{
    ItemTemplate tmpl{};
    tmpl.ItemId = entry;
    tmpl.Class = itemClass;
    tmpl.SubClass = subClass;
    tmpl.InventoryType = inventoryType;
    tmpl.Quality = ITEM_QUALITY_NORMAL;
    tmpl.Stackable = stackable;
    tmpl.AllowableClass = -1;
    tmpl.AllowableRace = -1;
    tmpl.Bonding = NO_BIND;
    tmpl.ContainerSlots = containerSlots;
    return tmpl;
}

class BankBagIconTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        BankBagIconPacketCapture::EnsureRegistered();

        _clothTemplate = MakeTemplate(TEST_CLOTH_ENTRY, ITEM_CLASS_TRADE_GOODS, ITEM_SUBCLASS_TRADE_GOODS,
            INVTYPE_NON_EQUIP, 20);
        _fillerTemplate = MakeTemplate(TEST_FILLER_ENTRY, ITEM_CLASS_MISC, ITEM_SUBCLASS_JUNK, INVTYPE_NON_EQUIP, 1);
        _bagTemplate = MakeTemplate(TEST_BAG_ENTRY, ITEM_CLASS_CONTAINER, ITEM_SUBCLASS_CONTAINER, INVTYPE_BAG, 1, 4);
        _keyTemplate = MakeTemplate(TEST_KEY_ENTRY, ITEM_CLASS_KEY, ITEM_SUBCLASS_KEY, INVTYPE_NON_EQUIP, 1);
        _keyTemplate.BagFamily = BAG_FAMILY_MASK_KEYS;

        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        _oldTemplateSize = templates->size();
        if (templates->size() <= TEST_KEY_ENTRY)
            templates->resize(TEST_KEY_ENTRY + 1);

        (*templates)[TEST_CLOTH_ENTRY] = &_clothTemplate;
        (*templates)[TEST_FILLER_ENTRY] = &_fillerTemplate;
        (*templates)[TEST_BAG_ENTRY] = &_bagTemplate;
        (*templates)[TEST_KEY_ENTRY] = &_keyTemplate;

        Tester = CreateTestPlayer(9871, "BagIconTester");
        Tester->SetName("BagIconTester");
        Tester->SetByteValue(UNIT_FIELD_BYTES_0, 0, RACE_HUMAN);
        Tester->SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_PRIEST);
        Tester->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
        Tester->setTeamId(TEAM_ALLIANCE);
        Tester->SetLevel(80);
        Tester->SetMaxHealth(1000);
        Tester->SetHealth(1000);
        Tester->Relocate(0.0f, 0.0f, 0.0f, 0.0f);
        ObjectAccessor::AddObject<Player>(Tester);

        Banker = CreateTestCreature(9872, TEST_BANKER_ENTRY, TEST_FACTION_HOSTILE_TO_MONSTERS);
        Banker->ReplaceAllNpcFlags(UNIT_NPC_FLAG_BANKER);
        Banker->Relocate(1.0f, 0.0f, 0.0f, 0.0f);
        GetTestMap()->GetObjectsStore().Insert<Creature>(Banker->GetGUID(), Banker);

        BankBagIconPacketCapture::Session = Tester->GetSession();
        BankBagIconPacketCapture::Clear();
    }

    void TearDown() override
    {
        BankBagIconPacketCapture::Session = nullptr;
        BankBagIconPacketCapture::Clear();

        GetTestMap()->GetObjectsStore().Remove<Creature>(Banker->GetGUID());
        ObjectAccessor::RemoveObject<Player>(Tester);

        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        for (uint32 entry = TEST_CLOTH_ENTRY; entry <= TEST_KEY_ENTRY; ++entry)
            (*templates)[entry] = nullptr;

        templates->resize(_oldTemplateSize);

        IntegrationTestFixture::TearDown();
    }

    Item* StoreInSlot(uint8 bag, uint8 slot, uint32 entry, uint32 count = 1)
    {
        ItemPosCountVec dest;
        if (Tester->CanStoreNewItem(bag, slot, dest, entry, count) != EQUIP_ERR_OK)
            return nullptr;

        return Tester->StoreNewItem(dest, entry, true);
    }

    Item* StoreInBankSlot(uint8 bag, uint8 slot, uint32 entry, uint32 count = 1)
    {
        uint8 tempSlot = NULL_SLOT;
        for (uint8 s = INVENTORY_SLOT_ITEM_START; s < INVENTORY_SLOT_ITEM_END; ++s)
        {
            if (!Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, s))
            {
                tempSlot = s;
                break;
            }
        }

        if (tempSlot == NULL_SLOT)
            return nullptr;

        Item* item = StoreInSlot(INVENTORY_SLOT_BAG_0, tempSlot, entry, count);
        if (!item)
            return nullptr;

        Tester->SwapItem(item->GetPos(), Pos(bag, slot));
        BankBagIconPacketCapture::Clear();
        return Tester->GetItemByPos(bag, slot) == item ? item : nullptr;
    }

    Item* EquipBankBag(uint8 bankBagSlot)
    {
        Tester->SetBankBagSlotCount(BANK_SLOT_BAG_END - BANK_SLOT_BAG_START);
        return StoreInBankSlot(INVENTORY_SLOT_BAG_0, bankBagSlot, TEST_BAG_ENTRY, 1);
    }

    void FillBag(uint8 bag, uint8 slots)
    {
        for (uint8 s = 0; s < slots; ++s)
            ASSERT_NE(StoreInBankSlot(bag, s, TEST_FILLER_ENTRY, 1), nullptr);
    }

    void OpenBank()
    {
        Tester->GetSession()->SendShowBank(Banker->GetGUID());
    }

    void SendAutoStoreBag(uint8 srcBag, uint8 srcSlot, uint8 dstBag)
    {
        WorldPacket raw(CMSG_AUTOSTORE_BAG_ITEM, 1 + 1 + 1);
        raw << srcBag << srcSlot << dstBag;
        WorldPackets::Item::AutoStoreBagItem packet(std::move(raw));
        packet.Read();
        Tester->GetSession()->HandleAutoStoreBagItemOpcode(packet);
    }

    TestPlayer* Tester = nullptr;
    TestCreature* Banker = nullptr;

private:
    ItemTemplate _clothTemplate{};
    ItemTemplate _fillerTemplate{};
    ItemTemplate _bagTemplate{};
    ItemTemplate _keyTemplate{};
    std::size_t _oldTemplateSize = 0;
};
}

// cppcheck-suppress syntaxError
TEST_F(BankBagIconTest, AutoStoreIntoFullBankBagStaysInBank)
{
    ASSERT_NE(EquipBankBag(BANK_BAG_1), nullptr);
    FillBag(BANK_BAG_1, 4);

    Item* bankCloth = StoreInBankSlot(INVENTORY_SLOT_BAG_0, BANK_SLOT_ITEM_START, TEST_CLOTH_ENTRY, 10);
    ASSERT_NE(bankCloth, nullptr);
    OpenBank();

    // The first bank slot onto a full bank bag: the item stays, and the bag is reported as full.
    BankBagIconPacketCapture::Clear();
    SendAutoStoreBag(INVENTORY_SLOT_BAG_0, BANK_SLOT_ITEM_START, BANK_BAG_1);

    EXPECT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, BANK_SLOT_ITEM_START), bankCloth);
    EXPECT_EQ(bankCloth->GetCount(), 10u);
    EXPECT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_ITEM_START), nullptr);
    ASSERT_EQ(BankBagIconPacketCapture::EquipErrors.size(), 1u);
    EXPECT_EQ(BankBagIconPacketCapture::EquipErrors[0].Code, uint8(EQUIP_ERR_BAG_FULL));
    EXPECT_EQ(BankBagIconPacketCapture::EquipErrors[0].Item1, bankCloth->GetGUID());

    // Moving from a later main bank slot onto a full bank bag stays inside the bank instead of spilling to bags.
    Tester->SwapItem(bankCloth->GetPos(), Pos(INVENTORY_SLOT_BAG_0, BANK_SLOT_ITEM_START + 1));
    BankBagIconPacketCapture::Clear();
    SendAutoStoreBag(INVENTORY_SLOT_BAG_0, BANK_SLOT_ITEM_START + 1, BANK_BAG_1);

    EXPECT_EQ(bankCloth->GetPos(), Pos(INVENTORY_SLOT_BAG_0, BANK_SLOT_ITEM_START));
    EXPECT_EQ(bankCloth->GetCount(), 10u);
    EXPECT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_ITEM_START), nullptr);
    EXPECT_TRUE(BankBagIconPacketCapture::EquipErrors.empty());

    // With the whole bank full, dropping from the backpack onto the bank bag fails with bank full.
    bankCloth->SetCount(20);
    for (uint8 s = BANK_SLOT_ITEM_START + 1; s < BANK_SLOT_ITEM_END; ++s)
        ASSERT_NE(StoreInBankSlot(INVENTORY_SLOT_BAG_0, s, TEST_FILLER_ENTRY, 1), nullptr);

    Item* bpCloth = StoreInSlot(INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_ITEM_START, TEST_CLOTH_ENTRY, 10);
    ASSERT_NE(bpCloth, nullptr);

    BankBagIconPacketCapture::Clear();
    SendAutoStoreBag(INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_ITEM_START, BANK_BAG_1);

    EXPECT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_ITEM_START), bpCloth);
    EXPECT_EQ(bpCloth->GetCount(), 10u);
    ASSERT_EQ(BankBagIconPacketCapture::EquipErrors.size(), 1u);
    EXPECT_EQ(BankBagIconPacketCapture::EquipErrors[0].Code, uint8(EQUIP_ERR_BANK_FULL));
    EXPECT_EQ(BankBagIconPacketCapture::EquipErrors[0].Item1, bpCloth->GetGUID());
}

// cppcheck-suppress syntaxError
TEST_F(BankBagIconTest, AutoStoreIntoFullInventoryBagReportsBagFull)
{
    constexpr uint8 inventoryBag = INVENTORY_SLOT_BAG_START;
    ASSERT_NE(Tester->EquipNewItem(Pos(INVENTORY_SLOT_BAG_0, inventoryBag), TEST_BAG_ENTRY, true), nullptr);
    for (uint8 slot = 0; slot < 4; ++slot)
        ASSERT_NE(StoreInSlot(inventoryBag, slot, TEST_FILLER_ENTRY, 1), nullptr);

    Item* cloth = StoreInSlot(INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_ITEM_START, TEST_CLOTH_ENTRY, 10);
    ASSERT_NE(cloth, nullptr);

    BankBagIconPacketCapture::Clear();
    SendAutoStoreBag(INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_ITEM_START, inventoryBag);

    EXPECT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_ITEM_START), cloth);
    ASSERT_EQ(BankBagIconPacketCapture::EquipErrors.size(), 1u);
    EXPECT_EQ(BankBagIconPacketCapture::EquipErrors[0].Code, uint8(EQUIP_ERR_BAG_FULL));
}

// cppcheck-suppress syntaxError
TEST_F(BankBagIconTest, AutoStoreIntoSameBagUnlocksSilently)
{
    constexpr uint8 inventoryBag = INVENTORY_SLOT_BAG_START;
    ASSERT_NE(Tester->EquipNewItem(Pos(INVENTORY_SLOT_BAG_0, inventoryBag), TEST_BAG_ENTRY, true), nullptr);
    Item* bagCloth = StoreInSlot(inventoryBag, 0, TEST_CLOTH_ENTRY, 10);
    ASSERT_NE(bagCloth, nullptr);

    // Same inventory bag with other free slots: unlock silently instead of reporting bag full.
    BankBagIconPacketCapture::Clear();
    SendAutoStoreBag(inventoryBag, 0, inventoryBag);

    EXPECT_EQ(Tester->GetItemByPos(inventoryBag, 0), bagCloth);
    ASSERT_EQ(BankBagIconPacketCapture::EquipErrors.size(), 1u);
    EXPECT_EQ(BankBagIconPacketCapture::EquipErrors[0].Code, uint8(EQUIP_ERR_NO_OUTPUT));
    EXPECT_EQ(BankBagIconPacketCapture::EquipErrors[0].Item1, bagCloth->GetGUID());

    // Same inventory bag when full: still unlock silently.
    for (uint8 slot = 1; slot < 4; ++slot)
        ASSERT_NE(StoreInSlot(inventoryBag, slot, TEST_FILLER_ENTRY, 1), nullptr);

    BankBagIconPacketCapture::Clear();
    SendAutoStoreBag(inventoryBag, 0, inventoryBag);

    EXPECT_EQ(Tester->GetItemByPos(inventoryBag, 0), bagCloth);
    ASSERT_EQ(BankBagIconPacketCapture::EquipErrors.size(), 1u);
    EXPECT_EQ(BankBagIconPacketCapture::EquipErrors[0].Code, uint8(EQUIP_ERR_NO_OUTPUT));
    EXPECT_EQ(BankBagIconPacketCapture::EquipErrors[0].Item1, bagCloth->GetGUID());

    // Same bank bag with free slots and when full: unlock silently.
    ASSERT_NE(EquipBankBag(BANK_BAG_1), nullptr);
    Item* bankCloth = StoreInBankSlot(BANK_BAG_1, 0, TEST_CLOTH_ENTRY, 10);
    ASSERT_NE(bankCloth, nullptr);
    OpenBank();

    BankBagIconPacketCapture::Clear();
    SendAutoStoreBag(BANK_BAG_1, 0, BANK_BAG_1);

    EXPECT_EQ(Tester->GetItemByPos(BANK_BAG_1, 0), bankCloth);
    ASSERT_EQ(BankBagIconPacketCapture::EquipErrors.size(), 1u);
    EXPECT_EQ(BankBagIconPacketCapture::EquipErrors[0].Code, uint8(EQUIP_ERR_NO_OUTPUT));
    EXPECT_EQ(BankBagIconPacketCapture::EquipErrors[0].Item1, bankCloth->GetGUID());

    for (uint8 slot = 1; slot < 4; ++slot)
        ASSERT_NE(StoreInBankSlot(BANK_BAG_1, slot, TEST_FILLER_ENTRY, 1), nullptr);

    BankBagIconPacketCapture::Clear();
    SendAutoStoreBag(BANK_BAG_1, 0, BANK_BAG_1);

    EXPECT_EQ(Tester->GetItemByPos(BANK_BAG_1, 0), bankCloth);
    ASSERT_EQ(BankBagIconPacketCapture::EquipErrors.size(), 1u);
    EXPECT_EQ(BankBagIconPacketCapture::EquipErrors[0].Code, uint8(EQUIP_ERR_NO_OUTPUT));
    EXPECT_EQ(BankBagIconPacketCapture::EquipErrors[0].Item1, bankCloth->GetGUID());

    // Same backpack container (backpack item and keyring key): unlock silently.
    Item* bpCloth = StoreInSlot(INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_ITEM_START, TEST_CLOTH_ENTRY, 10);
    ASSERT_NE(bpCloth, nullptr);

    BankBagIconPacketCapture::Clear();
    SendAutoStoreBag(INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_ITEM_START, INVENTORY_SLOT_BAG_0);

    EXPECT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_ITEM_START), bpCloth);
    ASSERT_EQ(BankBagIconPacketCapture::EquipErrors.size(), 1u);
    EXPECT_EQ(BankBagIconPacketCapture::EquipErrors[0].Code, uint8(EQUIP_ERR_NO_OUTPUT));
    EXPECT_EQ(BankBagIconPacketCapture::EquipErrors[0].Item1, bpCloth->GetGUID());

    Item* key = StoreInSlot(INVENTORY_SLOT_BAG_0, KEYRING_SLOT_START, TEST_KEY_ENTRY, 1);
    ASSERT_NE(key, nullptr);

    BankBagIconPacketCapture::Clear();
    SendAutoStoreBag(INVENTORY_SLOT_BAG_0, KEYRING_SLOT_START, INVENTORY_SLOT_BAG_0);

    EXPECT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, KEYRING_SLOT_START), key);
    ASSERT_EQ(BankBagIconPacketCapture::EquipErrors.size(), 1u);
    EXPECT_EQ(BankBagIconPacketCapture::EquipErrors[0].Code, uint8(EQUIP_ERR_NO_OUTPUT));
    EXPECT_EQ(BankBagIconPacketCapture::EquipErrors[0].Item1, key->GetGUID());
}
