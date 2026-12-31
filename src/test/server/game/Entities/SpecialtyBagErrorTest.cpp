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

#include "IntegrationTestFixture.h"
#include <cstddef>
#include <utility>
#include <vector>

namespace
{
constexpr uint32 TEST_HERB_BAG_ENTRY      = 904501;
constexpr uint32 TEST_QUIVER_ENTRY        = 904502;
constexpr uint32 TEST_SOUL_BAG_ENTRY      = 904503;
constexpr uint32 TEST_PLAIN_ITEM_ENTRY    = 904504;
constexpr uint32 TEST_HERB_ITEM_ENTRY     = 904505;
constexpr uint32 TEST_SHARD_ITEM_ENTRY    = 904506;
constexpr uint32 TEST_BANKER_ENTRY        = 904510;

constexpr uint8 QUIVER_BAG_SLOT           = INVENTORY_SLOT_BAG_START;
constexpr uint8 HERB_BAG_SLOT             = INVENTORY_SLOT_BAG_START + 1;
constexpr uint8 BANK_SOUL_BAG_SLOT        = BANK_SLOT_BAG_START;

struct BagErrorPacket
{
    uint8 Code = 0;
    ObjectGuid ItemGuid;
    ObjectGuid OtherItemGuid;
    uint8 BagSlot = 0;
    std::size_t Size = 0;
};

uint16 Pos(uint8 bag, uint8 slot)
{
    return uint16((bag << 8) | slot);
}

class BagErrorPacketCapture : public ServerScript
{
public:
    BagErrorPacketCapture() : ServerScript("BagErrorPacketCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (session != Session || packet.GetOpcode() != SMSG_INVENTORY_CHANGE_FAILURE)
            return;

        WorldPacket copy(packet);
        BagErrorPacket ev;
        ev.Size = packet.size();
        copy >> ev.Code;
        if (ev.Code != EQUIP_ERR_OK)
            copy >> ev.ItemGuid >> ev.OtherItemGuid >> ev.BagSlot;

        Packets.push_back(ev);
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new BagErrorPacketCapture();
    }

    static void Clear()
    {
        Packets.clear();
    }

    inline static BagErrorPacketCapture* Instance = nullptr;
    inline static WorldSession* Session = nullptr;
    inline static std::vector<BagErrorPacket> Packets;
};

ItemTemplate MakeBagItemTemplate(uint32 entry, uint32 itemClass, uint32 subClass, uint32 invType, int32 stackable,
    uint32 bagFamily, uint32 containerSlots = 0)
{
    ItemTemplate tmpl{};
    tmpl.ItemId = entry;
    tmpl.Class = itemClass;
    tmpl.SubClass = subClass;
    tmpl.InventoryType = invType;
    tmpl.Quality = ITEM_QUALITY_NORMAL;
    tmpl.Stackable = stackable;
    tmpl.AllowableClass = -1;
    tmpl.AllowableRace = -1;
    tmpl.BagFamily = bagFamily;
    tmpl.ContainerSlots = containerSlots;
    return tmpl;
}

class SpecialtyBagErrorTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        BagErrorPacketCapture::EnsureRegistered();

        _herbBag = MakeBagItemTemplate(TEST_HERB_BAG_ENTRY, ITEM_CLASS_CONTAINER, ITEM_SUBCLASS_HERB_CONTAINER,
            INVTYPE_BAG, 1, BAG_FAMILY_MASK_HERBS, 8);
        _quiver = MakeBagItemTemplate(TEST_QUIVER_ENTRY, ITEM_CLASS_QUIVER, ITEM_SUBCLASS_QUIVER,
            INVTYPE_BAG, 1, BAG_FAMILY_MASK_ARROWS, 8);
        _soulBag = MakeBagItemTemplate(TEST_SOUL_BAG_ENTRY, ITEM_CLASS_CONTAINER, ITEM_SUBCLASS_SOUL_CONTAINER,
            INVTYPE_BAG, 1, BAG_FAMILY_MASK_SOUL_SHARDS, 8);
        _plainItem = MakeBagItemTemplate(TEST_PLAIN_ITEM_ENTRY, ITEM_CLASS_TRADE_GOODS, ITEM_SUBCLASS_TRADE_GOODS,
            INVTYPE_NON_EQUIP, 20, 0);
        _herbItem = MakeBagItemTemplate(TEST_HERB_ITEM_ENTRY, ITEM_CLASS_TRADE_GOODS, ITEM_SUBCLASS_HERB,
            INVTYPE_NON_EQUIP, 20, BAG_FAMILY_MASK_HERBS);
        _shardItem = MakeBagItemTemplate(TEST_SHARD_ITEM_ENTRY, ITEM_CLASS_MISC, ITEM_SUBCLASS_JUNK,
            INVTYPE_NON_EQUIP, 1, BAG_FAMILY_MASK_SOUL_SHARDS);

        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        _oldTemplateSize = templates->size();
        if (templates->size() <= TEST_SHARD_ITEM_ENTRY)
            templates->resize(TEST_SHARD_ITEM_ENTRY + 1);

        (*templates)[TEST_HERB_BAG_ENTRY] = &_herbBag;
        (*templates)[TEST_QUIVER_ENTRY] = &_quiver;
        (*templates)[TEST_SOUL_BAG_ENTRY] = &_soulBag;
        (*templates)[TEST_PLAIN_ITEM_ENTRY] = &_plainItem;
        (*templates)[TEST_HERB_ITEM_ENTRY] = &_herbItem;
        (*templates)[TEST_SHARD_ITEM_ENTRY] = &_shardItem;

        Tester = CreateTestPlayer(9851, "BagErrorTester");
        Tester->SetName("BagErrorTester");
        Tester->SetByteValue(UNIT_FIELD_BYTES_0, 0, RACE_HUMAN);
        Tester->SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_WARLOCK);
        Tester->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
        Tester->setTeamId(TEAM_ALLIANCE);
        Tester->SetLevel(80);
        Tester->SetMaxHealth(1000);
        Tester->SetHealth(1000);
        Tester->Relocate(0.0f, 0.0f, 0.0f, 0.0f);
        ObjectAccessor::AddObject<Player>(Tester);

        Banker = CreateTestCreature(9852, TEST_BANKER_ENTRY, TEST_FACTION_HOSTILE_TO_MONSTERS);
        Banker->ReplaceAllNpcFlags(UNIT_NPC_FLAG_BANKER);
        Banker->Relocate(1.0f, 0.0f, 0.0f, 0.0f);
        GetTestMap()->GetObjectsStore().Insert<Creature>(Banker->GetGUID(), Banker);

        BagErrorPacketCapture::Session = Tester->GetSession();
        BagErrorPacketCapture::Clear();
    }

    void TearDown() override
    {
        BagErrorPacketCapture::Session = nullptr;
        BagErrorPacketCapture::Clear();

        GetTestMap()->GetObjectsStore().Remove<Creature>(Banker->GetGUID());
        ObjectAccessor::RemoveObject<Player>(Tester);

        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        for (uint32 entry = TEST_HERB_BAG_ENTRY; entry <= TEST_SHARD_ITEM_ENTRY; ++entry)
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

    Item* EquipInventoryBag(uint8 bagSlot, uint32 entry)
    {
        return Tester->EquipNewItem(Pos(INVENTORY_SLOT_BAG_0, bagSlot), entry, true);
    }

    Item* EquipBankBag(uint8 bankBagSlot, uint32 entry)
    {
        Tester->SetBankBagSlotCount(BANK_SLOT_BAG_END - BANK_SLOT_BAG_START);
        Item* bag = StoreInSlot(INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_ITEM_START, entry);
        if (!bag)
            return nullptr;

        Tester->SwapItem(bag->GetPos(), Pos(INVENTORY_SLOT_BAG_0, bankBagSlot));
        BagErrorPacketCapture::Clear();
        return Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, bankBagSlot);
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

    TestPlayer* Tester = nullptr;
    TestCreature* Banker = nullptr;

private:
    ItemTemplate _herbBag{};
    ItemTemplate _quiver{};
    ItemTemplate _soulBag{};
    ItemTemplate _plainItem{};
    ItemTemplate _herbItem{};
    ItemTemplate _shardItem{};
    std::size_t _oldTemplateSize = 0;
};
}

// cppcheck-suppress syntaxError
TEST_F(SpecialtyBagErrorTest, MoveAndSwapIntoInventorySpecialtyBagSendBagSlot)
{
    ASSERT_NE(EquipInventoryBag(HERB_BAG_SLOT, TEST_HERB_BAG_ENTRY), nullptr);
    ASSERT_NE(EquipInventoryBag(QUIVER_BAG_SLOT, TEST_QUIVER_ENTRY), nullptr);

    Item* plain = StoreInSlot(INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_ITEM_START, TEST_PLAIN_ITEM_ENTRY, 20);
    ASSERT_NE(plain, nullptr);

    BagErrorPacketCapture::Clear();
    Tester->SwapItem(plain->GetPos(), Pos(HERB_BAG_SLOT, 0));

    ASSERT_EQ(BagErrorPacketCapture::Packets.size(), 1u);
    EXPECT_EQ(BagErrorPacketCapture::Packets[0].Size, 18u);
    EXPECT_EQ(BagErrorPacketCapture::Packets[0].Code, uint8(EQUIP_ERR_ITEM_DOESNT_GO_INTO_BAG2));
    EXPECT_EQ(BagErrorPacketCapture::Packets[0].ItemGuid, plain->GetGUID());
    EXPECT_EQ(BagErrorPacketCapture::Packets[0].OtherItemGuid, ObjectGuid::Empty);
    EXPECT_EQ(BagErrorPacketCapture::Packets[0].BagSlot, HERB_BAG_SLOT);

    BagErrorPacketCapture::Clear();
    Tester->SwapItem(plain->GetPos(), Pos(QUIVER_BAG_SLOT, 0));

    ASSERT_EQ(BagErrorPacketCapture::Packets.size(), 1u);
    EXPECT_EQ(BagErrorPacketCapture::Packets[0].Code, uint8(EQUIP_ERR_ITEM_DOESNT_GO_INTO_BAG2));
    EXPECT_EQ(BagErrorPacketCapture::Packets[0].BagSlot, QUIVER_BAG_SLOT);

    // Swapping a matching herb out of the herb bag onto a plain item in the backpack fails on the source bag.
    Item* herb = StoreInSlot(HERB_BAG_SLOT, 0, TEST_HERB_ITEM_ENTRY);
    ASSERT_NE(herb, nullptr);

    BagErrorPacketCapture::Clear();
    Tester->SwapItem(herb->GetPos(), plain->GetPos());

    ASSERT_EQ(BagErrorPacketCapture::Packets.size(), 1u);
    EXPECT_EQ(BagErrorPacketCapture::Packets[0].Code, uint8(EQUIP_ERR_ITEM_DOESNT_GO_INTO_BAG2));
    EXPECT_EQ(BagErrorPacketCapture::Packets[0].ItemGuid, plain->GetGUID());
    EXPECT_EQ(BagErrorPacketCapture::Packets[0].OtherItemGuid, herb->GetGUID());
    EXPECT_EQ(BagErrorPacketCapture::Packets[0].BagSlot, HERB_BAG_SLOT);

    // Automatic storing across all bags skips incompatible specialty bags (quiver before herb bag)
    // and still ends with INVENTORY_FULL when no compatible slot has space.
    ItemPosCountVec herbDest;
    ASSERT_EQ(Tester->CanStoreNewItem(NULL_BAG, NULL_SLOT, herbDest, TEST_HERB_ITEM_ENTRY, 1), EQUIP_ERR_OK);
    ASSERT_EQ(herbDest.size(), 1u);
    EXPECT_EQ(uint8(herbDest[0].pos >> 8), HERB_BAG_SLOT);

    for (uint8 slot = INVENTORY_SLOT_ITEM_START + 1; slot < INVENTORY_SLOT_ITEM_END; ++slot)
        ASSERT_NE(StoreInSlot(INVENTORY_SLOT_BAG_0, slot, TEST_PLAIN_ITEM_ENTRY, 20), nullptr);

    ItemPosCountVec overflow;
    EXPECT_EQ(Tester->CanStoreNewItem(NULL_BAG, NULL_SLOT, overflow, TEST_PLAIN_ITEM_ENTRY, 1),
        EQUIP_ERR_INVENTORY_FULL);
}

// cppcheck-suppress syntaxError
TEST_F(SpecialtyBagErrorTest, MoveAndSwapIntoBankSpecialtyBagSendBankBagSlot)
{
    ASSERT_NE(EquipBankBag(BANK_SOUL_BAG_SLOT, TEST_SOUL_BAG_ENTRY), nullptr);

    Item* plain = StoreInSlot(INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_ITEM_START, TEST_PLAIN_ITEM_ENTRY, 20);
    ASSERT_NE(plain, nullptr);

    BagErrorPacketCapture::Clear();
    Tester->SwapItem(plain->GetPos(), Pos(BANK_SOUL_BAG_SLOT, 0));

    ASSERT_EQ(BagErrorPacketCapture::Packets.size(), 1u);
    EXPECT_EQ(BagErrorPacketCapture::Packets[0].Size, 18u);
    EXPECT_EQ(BagErrorPacketCapture::Packets[0].Code, uint8(EQUIP_ERR_ITEM_DOESNT_GO_INTO_BAG2));
    EXPECT_EQ(BagErrorPacketCapture::Packets[0].ItemGuid, plain->GetGUID());
    EXPECT_EQ(BagErrorPacketCapture::Packets[0].BagSlot, BANK_SOUL_BAG_SLOT);

    // Swapping a shard from the bank soul bag onto a plain item in the backpack fails on the bank bag slot.
    Item* shard = StoreInSlot(INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_ITEM_START + 1, TEST_SHARD_ITEM_ENTRY);
    ASSERT_NE(shard, nullptr);
    Tester->SwapItem(shard->GetPos(), Pos(BANK_SOUL_BAG_SLOT, 0));
    ASSERT_EQ(Tester->GetItemByPos(BANK_SOUL_BAG_SLOT, 0), shard);

    BagErrorPacketCapture::Clear();
    Tester->SwapItem(shard->GetPos(), plain->GetPos());

    ASSERT_EQ(BagErrorPacketCapture::Packets.size(), 1u);
    EXPECT_EQ(BagErrorPacketCapture::Packets[0].Code, uint8(EQUIP_ERR_ITEM_DOESNT_GO_INTO_BAG2));
    EXPECT_EQ(BagErrorPacketCapture::Packets[0].ItemGuid, plain->GetGUID());
    EXPECT_EQ(BagErrorPacketCapture::Packets[0].OtherItemGuid, shard->GetGUID());
    EXPECT_EQ(BagErrorPacketCapture::Packets[0].BagSlot, BANK_SOUL_BAG_SLOT);
}

// cppcheck-suppress syntaxError
TEST_F(SpecialtyBagErrorTest, SplitAndAutoStoreIntoSpecialtyBagSendBagSlot)
{
    ASSERT_NE(EquipInventoryBag(HERB_BAG_SLOT, TEST_HERB_BAG_ENTRY), nullptr);
    ASSERT_NE(EquipBankBag(BANK_SOUL_BAG_SLOT, TEST_SOUL_BAG_ENTRY), nullptr);

    Item* stack = StoreInSlot(INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_ITEM_START, TEST_PLAIN_ITEM_ENTRY, 5);
    ASSERT_NE(stack, nullptr);
    OpenBank();

    BagErrorPacketCapture::Clear();
    SendSplit(INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_ITEM_START, HERB_BAG_SLOT, 0, 1);

    ASSERT_EQ(BagErrorPacketCapture::Packets.size(), 1u);
    EXPECT_EQ(BagErrorPacketCapture::Packets[0].Code, uint8(EQUIP_ERR_ITEM_DOESNT_GO_INTO_BAG2));
    EXPECT_EQ(BagErrorPacketCapture::Packets[0].BagSlot, HERB_BAG_SLOT);

    BagErrorPacketCapture::Clear();
    SendSplit(INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_ITEM_START, BANK_SOUL_BAG_SLOT, 0, 1);

    ASSERT_EQ(BagErrorPacketCapture::Packets.size(), 1u);
    EXPECT_EQ(BagErrorPacketCapture::Packets[0].Code, uint8(EQUIP_ERR_ITEM_DOESNT_GO_INTO_BAG2));
    EXPECT_EQ(BagErrorPacketCapture::Packets[0].BagSlot, BANK_SOUL_BAG_SLOT);

    BagErrorPacketCapture::Clear();
    SendAutoStoreBag(INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_ITEM_START, HERB_BAG_SLOT);

    ASSERT_EQ(BagErrorPacketCapture::Packets.size(), 1u);
    EXPECT_EQ(BagErrorPacketCapture::Packets[0].Code, uint8(EQUIP_ERR_ITEM_DOESNT_GO_INTO_BAG2));
    EXPECT_EQ(BagErrorPacketCapture::Packets[0].BagSlot, HERB_BAG_SLOT);

    BagErrorPacketCapture::Clear();
    SendAutoStoreBag(INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_ITEM_START, BANK_SOUL_BAG_SLOT);

    ASSERT_EQ(BagErrorPacketCapture::Packets.size(), 1u);
    EXPECT_EQ(BagErrorPacketCapture::Packets[0].Code, uint8(EQUIP_ERR_ITEM_DOESNT_GO_INTO_BAG2));
    EXPECT_EQ(BagErrorPacketCapture::Packets[0].BagSlot, BANK_SOUL_BAG_SLOT);
}

// cppcheck-suppress syntaxError
TEST_F(SpecialtyBagErrorTest, SendEquipErrorWithoutBagSlotFallsBackToGenericBagError)
{
    Item* plain = StoreInSlot(INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_ITEM_START, TEST_PLAIN_ITEM_ENTRY, 20);
    ASSERT_NE(plain, nullptr);

    BagErrorPacketCapture::Clear();
    Tester->SendEquipError(EQUIP_ERR_ITEM_DOESNT_GO_INTO_BAG2, plain, nullptr);

    ASSERT_EQ(BagErrorPacketCapture::Packets.size(), 1u);
    EXPECT_EQ(BagErrorPacketCapture::Packets[0].Size, 18u);
    EXPECT_EQ(BagErrorPacketCapture::Packets[0].Code, uint8(EQUIP_ERR_ITEM_DOESNT_GO_INTO_BAG));
    EXPECT_EQ(BagErrorPacketCapture::Packets[0].BagSlot, 0u);
}
