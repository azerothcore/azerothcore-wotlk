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

#include "BankPackets.h"
#include "IntegrationTestFixture.h"
#include "Item.h"
#include "ItemPackets.h"
#include "ItemTemplate.h"
#include "ObjectAccessor.h"
#include "ObjectGuid.h"
#include "ObjectMgr.h"
#include "Opcodes.h"
#include "Player.h"
#include "ScriptDefines/ServerScript.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include <utility>
#include <vector>

namespace
{
constexpr uint32 TEST_BANK_CLOTH_ENTRY = 904001;
constexpr uint32 TEST_BANK_HELM_ENTRY  = 904002;
constexpr uint32 TEST_BANK_BAG_ENTRY   = 904003;
constexpr uint32 TEST_BANKER_ENTRY     = 904011;

constexpr uint8 BACKPACK_SLOT = INVENTORY_SLOT_ITEM_START;
constexpr uint8 INV_BAG_SLOT  = INVENTORY_SLOT_BAG_START;
constexpr uint8 BANK_SLOT     = BANK_SLOT_ITEM_START;
constexpr uint8 BANK_BAG_SLOT = BANK_SLOT_BAG_START;

struct CapturedEquipError
{
    uint8 Code = 0;
    ObjectGuid Item1;
    ObjectGuid Item2;
};

uint16 Pos(uint8 bag, uint8 slot)
{
    return uint16((bag << 8) | slot);
}

class BankMovePacketCapture : public ServerScript
{
public:
    BankMovePacketCapture() : ServerScript("BankMovePacketCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (session != Session)
            return;

        if (packet.GetOpcode() == SMSG_INVENTORY_CHANGE_FAILURE)
        {
            WorldPacket copy(packet);
            CapturedEquipError error;
            copy >> error.Code;
            if (error.Code != EQUIP_ERR_OK)
                copy >> error.Item1 >> error.Item2;

            EquipErrors.push_back(error.Code);
            EquipErrorPackets.push_back(error);
        }
        else if (packet.GetOpcode() == SMSG_EQUIPMENT_SET_USE_RESULT)
        {
            WorldPacket copy(packet);
            uint8 result = 0;
            copy >> result;
            SetUseResults.push_back(result);
        }
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new BankMovePacketCapture();
    }

    static void Clear()
    {
        EquipErrors.clear();
        EquipErrorPackets.clear();
        SetUseResults.clear();
    }

    inline static BankMovePacketCapture* Instance = nullptr;
    inline static WorldSession* Session = nullptr;
    inline static std::vector<uint8> EquipErrors;
    inline static std::vector<CapturedEquipError> EquipErrorPackets;
    inline static std::vector<uint8> SetUseResults;
};

ItemTemplate MakeTemplate(uint32 entry, uint32 itemClass, uint32 inventoryType, int32 stackable)
{
    ItemTemplate tmpl{};
    tmpl.ItemId = entry;
    tmpl.Class = itemClass;
    tmpl.InventoryType = inventoryType;
    tmpl.Quality = ITEM_QUALITY_NORMAL;
    tmpl.Stackable = stackable;
    tmpl.AllowableClass = -1;
    tmpl.AllowableRace = -1;
    tmpl.Bonding = NO_BIND;
    return tmpl;
}

class BankItemMoveChecksTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        BankMovePacketCapture::EnsureRegistered();

        _clothTemplate = MakeTemplate(TEST_BANK_CLOTH_ENTRY, ITEM_CLASS_TRADE_GOODS, INVTYPE_NON_EQUIP, 20);
        _helmTemplate = MakeTemplate(TEST_BANK_HELM_ENTRY, ITEM_CLASS_ARMOR, INVTYPE_HEAD, 1);
        _helmTemplate.SubClass = ITEM_SUBCLASS_ARMOR_MISC;
        _bagTemplate = MakeTemplate(TEST_BANK_BAG_ENTRY, ITEM_CLASS_CONTAINER, INVTYPE_BAG, 1);
        _bagTemplate.ContainerSlots = 4;

        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        _oldTemplateSize = templates->size();
        if (templates->size() <= TEST_BANK_BAG_ENTRY)
            templates->resize(TEST_BANK_BAG_ENTRY + 1);

        (*templates)[TEST_BANK_CLOTH_ENTRY] = &_clothTemplate;
        (*templates)[TEST_BANK_HELM_ENTRY] = &_helmTemplate;
        (*templates)[TEST_BANK_BAG_ENTRY] = &_bagTemplate;

        Tester = CreateTestPlayer(9801, "BankTester");
        Tester->SetName("BankTester");
        Tester->SetByteValue(UNIT_FIELD_BYTES_0, 0, RACE_HUMAN);
        Tester->SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_PRIEST);
        Tester->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
        Tester->setTeamId(TEAM_ALLIANCE);
        Tester->SetLevel(80);
        Tester->SetMaxHealth(1000);
        Tester->SetHealth(1000);
        Tester->Relocate(0.0f, 0.0f, 0.0f, 0.0f);
        ObjectAccessor::AddObject<Player>(Tester);

        Banker = CreateTestCreature(9811, TEST_BANKER_ENTRY, TEST_FACTION_HOSTILE_TO_MONSTERS);
        Banker->ReplaceAllNpcFlags(UNIT_NPC_FLAG_BANKER);
        Banker->Relocate(1.0f, 0.0f, 0.0f, 0.0f);
        GetTestMap()->GetObjectsStore().Insert<Creature>(Banker->GetGUID(), Banker);

        BankMovePacketCapture::Session = Tester->GetSession();
        BankMovePacketCapture::Clear();
    }

    void TearDown() override
    {
        BankMovePacketCapture::Session = nullptr;
        BankMovePacketCapture::Clear();

        GetTestMap()->GetObjectsStore().Remove<Creature>(Banker->GetGUID());
        ObjectAccessor::RemoveObject<Player>(Tester);

        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        (*templates)[TEST_BANK_CLOTH_ENTRY] = nullptr;
        (*templates)[TEST_BANK_HELM_ENTRY] = nullptr;
        (*templates)[TEST_BANK_BAG_ENTRY] = nullptr;
        templates->resize(_oldTemplateSize);

        IntegrationTestFixture::TearDown();
    }

    Item* AddToBackpack(uint32 entry, uint32 count)
    {
        ItemPosCountVec dest;
        if (Tester->CanStoreNewItem(INVENTORY_SLOT_BAG_0, BACKPACK_SLOT, dest, entry, count) != EQUIP_ERR_OK)
            return nullptr;

        return Tester->StoreNewItem(dest, entry, true);
    }

    // Puts the item in the given bank slot the way a visit to a banker does, then leaves no banker open.
    Item* AddToBank(uint32 entry, uint32 count, uint8 bankSlot = BANK_SLOT)
    {
        Item* item = AddToBackpack(entry, count);
        if (!item)
            return nullptr;

        Tester->SwapItem(item->GetPos(), Pos(INVENTORY_SLOT_BAG_0, bankSlot));
        BankMovePacketCapture::Clear();
        return Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, bankSlot) == item ? item : nullptr;
    }

    void OpenBank()
    {
        Tester->GetSession()->SendShowBank(Banker->GetGUID());
    }

    void SendSplit(uint8 srcBag, uint8 srcSlot, uint8 dstBag, uint8 dstSlot, uint32 count)
    {
        WorldPacket raw(CMSG_SPLIT_ITEM, 1 + 1 + 1 + 1 + 4);
        raw << srcBag << srcSlot << dstBag << dstSlot << count;
        WorldPackets::Item::SplitItem packet(std::move(raw));
        packet.Read();
        Tester->GetSession()->HandleSplitItemOpcode(packet);
    }

    void SendAutoStoreBag(uint8 srcBag, uint8 srcSlot, uint8 dstBag)
    {
        WorldPacket raw(CMSG_AUTOSTORE_BAG_ITEM, 1 + 1 + 1);
        raw << srcBag << srcSlot << dstBag;
        WorldPackets::Item::AutoStoreBagItem packet(std::move(raw));
        packet.Read();
        Tester->GetSession()->HandleAutoStoreBagItemOpcode(packet);
    }

    void SendAutoEquip(uint8 srcBag, uint8 srcSlot)
    {
        WorldPacket raw(CMSG_AUTOEQUIP_ITEM, 1 + 1);
        raw << srcBag << srcSlot;
        WorldPackets::Item::AutoEquipItem packet(std::move(raw));
        packet.Read();
        Tester->GetSession()->HandleAutoEquipItemOpcode(packet);
    }

    void SendAutoEquipSlot(ObjectGuid itemGuid, uint8 dstSlot)
    {
        WorldPacket raw(CMSG_AUTOEQUIP_ITEM_SLOT, 8 + 1);
        raw << itemGuid << dstSlot;
        WorldPackets::Item::AutoEquipItemSlot packet(std::move(raw));
        packet.Read();
        Tester->GetSession()->HandleAutoEquipItemSlotOpcode(packet);
    }

    void SendEquipmentSetUse(uint8 equipSlot, ObjectGuid itemGuid)
    {
        WorldPacket pkt(CMSG_EQUIPMENT_SET_USE);
        for (uint8 slot = 0; slot < EQUIPMENT_SLOT_END; ++slot)
        {
            pkt.appendPackGUID(slot == equipSlot ? itemGuid.GetRawValue() : uint64(1));
            pkt << uint8(0) << uint8(0);
        }

        Tester->GetSession()->HandleEquipmentSetUse(pkt);
    }

    void SendAutoBank(uint8 bag, uint8 slot)
    {
        WorldPacket raw(CMSG_AUTOBANK_ITEM, 1 + 1);
        raw << bag << slot;
        WorldPackets::Bank::AutoBankItem packet(std::move(raw));
        packet.Read();
        Tester->GetSession()->HandleAutoBankItemOpcode(packet);
    }

    void SendAutoStoreBank(uint8 bag, uint8 slot)
    {
        WorldPacket raw(CMSG_AUTOSTORE_BANK_ITEM, 1 + 1);
        raw << bag << slot;
        WorldPackets::Bank::AutoStoreBankItem packet(std::move(raw));
        packet.Read();
        Tester->GetSession()->HandleAutoStoreBankItemOpcode(packet);
    }

    void SendSwapInvItem(uint8 dstSlot, uint8 srcSlot)
    {
        WorldPacket raw(CMSG_SWAP_INV_ITEM, 1 + 1);
        raw << dstSlot << srcSlot;
        WorldPackets::Item::SwapInventoryItem packet(std::move(raw));
        packet.Read();
        Tester->GetSession()->HandleSwapInvItemOpcode(packet);
    }

    void SendSwapItem(uint8 dstBag, uint8 dstSlot, uint8 srcBag, uint8 srcSlot)
    {
        WorldPacket raw(CMSG_SWAP_ITEM, 1 + 1 + 1 + 1);
        raw << dstBag << dstSlot << srcBag << srcSlot;
        WorldPackets::Item::SwapItem packet(std::move(raw));
        packet.Read();
        Tester->GetSession()->HandleSwapItem(packet);
    }

    TestPlayer* Tester = nullptr;
    TestCreature* Banker = nullptr;

private:
    ItemTemplate _clothTemplate{};
    ItemTemplate _helmTemplate{};
    ItemTemplate _bagTemplate{};
    std::size_t _oldTemplateSize = 0;
};
}

// Splitting a bank stack into the backpack needs a banker in range, like moving it whole does.
// cppcheck-suppress syntaxError
TEST_F(BankItemMoveChecksTest, SplitFromBankNeedsBanker)
{
    Item* cloth = AddToBank(TEST_BANK_CLOTH_ENTRY, 20);
    ASSERT_NE(cloth, nullptr);

    SendSplit(INVENTORY_SLOT_BAG_0, BANK_SLOT, INVENTORY_SLOT_BAG_0, BACKPACK_SLOT, 1);

    EXPECT_EQ(cloth->GetCount(), 20u);
    EXPECT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, BACKPACK_SLOT), nullptr);
    ASSERT_EQ(BankMovePacketCapture::EquipErrors.size(), 1u);
    EXPECT_EQ(BankMovePacketCapture::EquipErrors[0], uint8(EQUIP_ERR_TOO_FAR_AWAY_FROM_BANK));

    OpenBank();
    SendSplit(INVENTORY_SLOT_BAG_0, BANK_SLOT, INVENTORY_SLOT_BAG_0, BACKPACK_SLOT, 1);

    EXPECT_EQ(cloth->GetCount(), 19u);
    Item* split = Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, BACKPACK_SLOT);
    ASSERT_NE(split, nullptr);
    EXPECT_EQ(split->GetCount(), 1u);
}

// cppcheck-suppress syntaxError
TEST_F(BankItemMoveChecksTest, SplitIntoBankNeedsBanker)
{
    Item* cloth = AddToBackpack(TEST_BANK_CLOTH_ENTRY, 20);
    ASSERT_NE(cloth, nullptr);

    SendSplit(INVENTORY_SLOT_BAG_0, BACKPACK_SLOT, INVENTORY_SLOT_BAG_0, BANK_SLOT, 1);

    EXPECT_EQ(cloth->GetCount(), 20u);
    EXPECT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, BANK_SLOT), nullptr);
    ASSERT_EQ(BankMovePacketCapture::EquipErrors.size(), 1u);
    EXPECT_EQ(BankMovePacketCapture::EquipErrors[0], uint8(EQUIP_ERR_TOO_FAR_AWAY_FROM_BANK));
}

// cppcheck-suppress syntaxError
TEST_F(BankItemMoveChecksTest, AutoStoreFromBankNeedsBanker)
{
    Item* cloth = AddToBank(TEST_BANK_CLOTH_ENTRY, 20);
    ASSERT_NE(cloth, nullptr);

    SendAutoStoreBag(INVENTORY_SLOT_BAG_0, BANK_SLOT, INVENTORY_SLOT_BAG_0);

    EXPECT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, BANK_SLOT), cloth);
    ASSERT_EQ(BankMovePacketCapture::EquipErrors.size(), 1u);
    EXPECT_EQ(BankMovePacketCapture::EquipErrors[0], uint8(EQUIP_ERR_TOO_FAR_AWAY_FROM_BANK));

    OpenBank();
    SendAutoStoreBag(INVENTORY_SLOT_BAG_0, BANK_SLOT, INVENTORY_SLOT_BAG_0);

    EXPECT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, BANK_SLOT), nullptr);
    EXPECT_TRUE(Player::IsInventoryPos(cloth->GetPos()));
}

// cppcheck-suppress syntaxError
TEST_F(BankItemMoveChecksTest, AutoStoreIntoBankBagNeedsBanker)
{
    Tester->SetBankBagSlotCount(1);
    ASSERT_NE(AddToBank(TEST_BANK_BAG_ENTRY, 1, BANK_BAG_SLOT), nullptr);
    Item* cloth = AddToBackpack(TEST_BANK_CLOTH_ENTRY, 20);
    ASSERT_NE(cloth, nullptr);

    SendAutoStoreBag(INVENTORY_SLOT_BAG_0, BACKPACK_SLOT, BANK_BAG_SLOT);

    EXPECT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, BACKPACK_SLOT), cloth);
    ASSERT_EQ(BankMovePacketCapture::EquipErrors.size(), 1u);
    EXPECT_EQ(BankMovePacketCapture::EquipErrors[0], uint8(EQUIP_ERR_TOO_FAR_AWAY_FROM_BANK));
}

// cppcheck-suppress syntaxError
TEST_F(BankItemMoveChecksTest, AutoEquipFromBankNeedsBanker)
{
    Item* helm = AddToBank(TEST_BANK_HELM_ENTRY, 1);
    ASSERT_NE(helm, nullptr);

    SendAutoEquip(INVENTORY_SLOT_BAG_0, BANK_SLOT);

    EXPECT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, BANK_SLOT), helm);
    EXPECT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_HEAD), nullptr);
    ASSERT_EQ(BankMovePacketCapture::EquipErrors.size(), 1u);
    EXPECT_EQ(BankMovePacketCapture::EquipErrors[0], uint8(EQUIP_ERR_TOO_FAR_AWAY_FROM_BANK));

    OpenBank();
    SendAutoEquip(INVENTORY_SLOT_BAG_0, BANK_SLOT);

    EXPECT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_HEAD), helm);
}

// cppcheck-suppress syntaxError
TEST_F(BankItemMoveChecksTest, AutoEquipSlotFromBankNeedsBanker)
{
    Item* helm = AddToBank(TEST_BANK_HELM_ENTRY, 1);
    ASSERT_NE(helm, nullptr);

    SendAutoEquipSlot(helm->GetGUID(), EQUIPMENT_SLOT_HEAD);

    EXPECT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, BANK_SLOT), helm);
    EXPECT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_HEAD), nullptr);
    ASSERT_EQ(BankMovePacketCapture::EquipErrors.size(), 1u);
    EXPECT_EQ(BankMovePacketCapture::EquipErrors[0], uint8(EQUIP_ERR_TOO_FAR_AWAY_FROM_BANK));

    OpenBank();
    SendAutoEquipSlot(helm->GetGUID(), EQUIPMENT_SLOT_HEAD);

    EXPECT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_HEAD), helm);
}

// The client leaves bank items out of an equipment set while the bank is closed; the server reports the slot failed.
// cppcheck-suppress syntaxError
TEST_F(BankItemMoveChecksTest, EquipmentSetUseFromBankNeedsBanker)
{
    Item* helm = AddToBank(TEST_BANK_HELM_ENTRY, 1);
    ASSERT_NE(helm, nullptr);

    SendEquipmentSetUse(EQUIPMENT_SLOT_HEAD, helm->GetGUID());

    EXPECT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, BANK_SLOT), helm);
    EXPECT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_HEAD), nullptr);
    ASSERT_EQ(BankMovePacketCapture::SetUseResults.size(), 1u);
    EXPECT_EQ(BankMovePacketCapture::SetUseResults[0], 1u);

    BankMovePacketCapture::Clear();
    OpenBank();
    SendEquipmentSetUse(EQUIPMENT_SLOT_HEAD, helm->GetGUID());

    EXPECT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_HEAD), helm);
    ASSERT_EQ(BankMovePacketCapture::SetUseResults.size(), 1u);
    EXPECT_EQ(BankMovePacketCapture::SetUseResults[0], 0u);
}

// Moving an item into the bank without a banker must return the equip error with the item's guid so it unlocks.
// cppcheck-suppress syntaxError
TEST_F(BankItemMoveChecksTest, AutoBankItemNeedsBanker)
{
    Item* cloth = AddToBackpack(TEST_BANK_CLOTH_ENTRY, 20);
    ASSERT_NE(cloth, nullptr);

    SendAutoBank(INVENTORY_SLOT_BAG_0, BACKPACK_SLOT);

    EXPECT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, BACKPACK_SLOT), cloth);
    ASSERT_EQ(BankMovePacketCapture::EquipErrorPackets.size(), 1u);
    EXPECT_EQ(BankMovePacketCapture::EquipErrorPackets[0].Code, uint8(EQUIP_ERR_TOO_FAR_AWAY_FROM_BANK));
    EXPECT_EQ(BankMovePacketCapture::EquipErrorPackets[0].Item1, cloth->GetGUID());
    EXPECT_EQ(BankMovePacketCapture::EquipErrorPackets[0].Item2, ObjectGuid::Empty);

    BankMovePacketCapture::Clear();
    OpenBank();
    SendAutoBank(INVENTORY_SLOT_BAG_0, BACKPACK_SLOT);

    EXPECT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, BACKPACK_SLOT), nullptr);
    EXPECT_TRUE(Player::IsBankPos(cloth->GetPos()));
}

// cppcheck-suppress syntaxError
TEST_F(BankItemMoveChecksTest, AutoStoreBankItemNeedsBanker)
{
    Item* cloth = AddToBank(TEST_BANK_CLOTH_ENTRY, 20);
    ASSERT_NE(cloth, nullptr);

    SendAutoStoreBank(INVENTORY_SLOT_BAG_0, BANK_SLOT);

    EXPECT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, BANK_SLOT), cloth);
    ASSERT_EQ(BankMovePacketCapture::EquipErrorPackets.size(), 1u);
    EXPECT_EQ(BankMovePacketCapture::EquipErrorPackets[0].Code, uint8(EQUIP_ERR_TOO_FAR_AWAY_FROM_BANK));
    EXPECT_EQ(BankMovePacketCapture::EquipErrorPackets[0].Item1, cloth->GetGUID());
    EXPECT_EQ(BankMovePacketCapture::EquipErrorPackets[0].Item2, ObjectGuid::Empty);

    BankMovePacketCapture::Clear();
    OpenBank();
    SendAutoStoreBank(INVENTORY_SLOT_BAG_0, BANK_SLOT);

    EXPECT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, BANK_SLOT), nullptr);
    EXPECT_TRUE(Player::IsInventoryPos(cloth->GetPos()));
}

// Swapping between backpack and bank slots without a banker must unlock both involved items.
// cppcheck-suppress syntaxError
TEST_F(BankItemMoveChecksTest, SwapInvItemWithBankNeedsBanker)
{
    Item* helm = AddToBank(TEST_BANK_HELM_ENTRY, 1);
    Item* cloth = AddToBackpack(TEST_BANK_CLOTH_ENTRY, 20);
    ASSERT_NE(helm, nullptr);
    ASSERT_NE(cloth, nullptr);

    SendSwapInvItem(BANK_SLOT, BACKPACK_SLOT);

    EXPECT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, BACKPACK_SLOT), cloth);
    EXPECT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, BANK_SLOT), helm);
    ASSERT_EQ(BankMovePacketCapture::EquipErrorPackets.size(), 1u);
    EXPECT_EQ(BankMovePacketCapture::EquipErrorPackets[0].Code, uint8(EQUIP_ERR_TOO_FAR_AWAY_FROM_BANK));
    EXPECT_EQ(BankMovePacketCapture::EquipErrorPackets[0].Item1, cloth->GetGUID());
    EXPECT_EQ(BankMovePacketCapture::EquipErrorPackets[0].Item2, helm->GetGUID());

    BankMovePacketCapture::Clear();
    SendSwapInvItem(BACKPACK_SLOT + 1, BANK_SLOT);

    EXPECT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, BANK_SLOT), helm);
    ASSERT_EQ(BankMovePacketCapture::EquipErrorPackets.size(), 1u);
    EXPECT_EQ(BankMovePacketCapture::EquipErrorPackets[0].Code, uint8(EQUIP_ERR_TOO_FAR_AWAY_FROM_BANK));
    EXPECT_EQ(BankMovePacketCapture::EquipErrorPackets[0].Item1, helm->GetGUID());
    EXPECT_EQ(BankMovePacketCapture::EquipErrorPackets[0].Item2, ObjectGuid::Empty);

    BankMovePacketCapture::Clear();
    OpenBank();
    SendSwapInvItem(BANK_SLOT, BACKPACK_SLOT);

    EXPECT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, BANK_SLOT), cloth);
    EXPECT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, BACKPACK_SLOT), helm);
}

// cppcheck-suppress syntaxError
TEST_F(BankItemMoveChecksTest, SwapBagItemWithBankNeedsBanker)
{
    Tester->SetBankBagSlotCount(1);
    Item* invBag = AddToBackpack(TEST_BANK_BAG_ENTRY, 1);
    ASSERT_NE(invBag, nullptr);
    Tester->SwapItem(invBag->GetPos(), Pos(INVENTORY_SLOT_BAG_0, INV_BAG_SLOT));
    ASSERT_NE(AddToBank(TEST_BANK_BAG_ENTRY, 1, BANK_BAG_SLOT), nullptr);

    Item* cloth = AddToBackpack(TEST_BANK_CLOTH_ENTRY, 20);
    ASSERT_NE(cloth, nullptr);
    Tester->SwapItem(cloth->GetPos(), Pos(INV_BAG_SLOT, 0));

    Item* helm = AddToBackpack(TEST_BANK_HELM_ENTRY, 1);
    ASSERT_NE(helm, nullptr);
    Tester->SwapItem(helm->GetPos(), Pos(BANK_BAG_SLOT, 0));
    BankMovePacketCapture::Clear();

    SendSwapItem(BANK_BAG_SLOT, 0, INV_BAG_SLOT, 0);

    EXPECT_EQ(Tester->GetItemByPos(INV_BAG_SLOT, 0), cloth);
    EXPECT_EQ(Tester->GetItemByPos(BANK_BAG_SLOT, 0), helm);
    ASSERT_EQ(BankMovePacketCapture::EquipErrorPackets.size(), 1u);
    EXPECT_EQ(BankMovePacketCapture::EquipErrorPackets[0].Code, uint8(EQUIP_ERR_TOO_FAR_AWAY_FROM_BANK));
    EXPECT_EQ(BankMovePacketCapture::EquipErrorPackets[0].Item1, cloth->GetGUID());
    EXPECT_EQ(BankMovePacketCapture::EquipErrorPackets[0].Item2, helm->GetGUID());

    BankMovePacketCapture::Clear();
    SendSwapItem(INV_BAG_SLOT, 1, BANK_BAG_SLOT, 0);

    EXPECT_EQ(Tester->GetItemByPos(BANK_BAG_SLOT, 0), helm);
    ASSERT_EQ(BankMovePacketCapture::EquipErrorPackets.size(), 1u);
    EXPECT_EQ(BankMovePacketCapture::EquipErrorPackets[0].Code, uint8(EQUIP_ERR_TOO_FAR_AWAY_FROM_BANK));
    EXPECT_EQ(BankMovePacketCapture::EquipErrorPackets[0].Item1, helm->GetGUID());
    EXPECT_EQ(BankMovePacketCapture::EquipErrorPackets[0].Item2, ObjectGuid::Empty);

    BankMovePacketCapture::Clear();
    OpenBank();
    SendSwapItem(BANK_BAG_SLOT, 0, INV_BAG_SLOT, 0);

    EXPECT_EQ(Tester->GetItemByPos(BANK_BAG_SLOT, 0), cloth);
    EXPECT_EQ(Tester->GetItemByPos(INV_BAG_SLOT, 0), helm);
}
