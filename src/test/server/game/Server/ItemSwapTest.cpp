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
#include "Bag.h"
#include "DBCEnums.h"
#include "DBCStores.h"
#include "Field.h"
#include "Item.h"
#include "ItemTemplate.h"
#include "ObjectAccessor.h"
#include "ObjectGuid.h"
#include "ObjectMgr.h"
#include "Opcodes.h"
#include "Player.h"
#include "ScriptDefines/ServerScript.h"
#include "SocialMgr.h"
#include "TradeData.h"
#include "WorldPacket.h"
#include "WorldSession.h"

#include "IntegrationTestFixture.h"
#include <cstddef>
#include <cstring>
#include <vector>

namespace
{
constexpr uint32 TEST_SWAP_UNIQUE_RING     = 904301;
constexpr uint32 TEST_SWAP_LIMIT_TRINKET   = 904302;
constexpr uint32 TEST_SWAP_CLOTH           = 904303;
constexpr uint32 TEST_SWAP_HERB            = 904304;
constexpr uint32 TEST_SWAP_FILLER          = 904305;
constexpr uint32 TEST_SWAP_SMALL_BAG       = 904306;
constexpr uint32 TEST_SWAP_LARGE_BAG       = 904307;
constexpr uint32 TEST_SWAP_TINY_BAG        = 904308;
constexpr uint32 TEST_SWAP_HERB_BAG        = 904309;
constexpr uint32 TEST_SWAP_LIMITCAT_ID     = 9043;

constexpr uint8 INV_BAG_1      = INVENTORY_SLOT_BAG_START;
constexpr uint8 INV_BAG_2      = INVENTORY_SLOT_BAG_START + 1;
constexpr uint8 BANK_BAG_1     = BANK_SLOT_BAG_START;
constexpr uint8 BANK_BAG_2     = BANK_SLOT_BAG_START + 1;

uint16 Pos(uint8 bag, uint8 slot)
{
    return uint16((bag << 8) | slot);
}

class ItemSwapErrorCapture : public ServerScript
{
public:
    ItemSwapErrorCapture() : ServerScript("ItemSwapErrorCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (session != Session || packet.GetOpcode() != SMSG_INVENTORY_CHANGE_FAILURE)
            return;

        WorldPacket copy(packet);
        uint8 code = 0;
        copy >> code;
        EquipErrors.push_back(code);
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new ItemSwapErrorCapture();
    }

    static void Clear()
    {
        EquipErrors.clear();
    }

    inline static ItemSwapErrorCapture* Instance = nullptr;
    inline static WorldSession* Session = nullptr;
    inline static std::vector<uint8> EquipErrors;
};

ItemTemplate MakeItemTemplate(uint32 entry, uint32 itemClass, uint32 subClass, uint32 invType, int32 stackable)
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
    tmpl.Bonding = NO_BIND;
    return tmpl;
}

class ItemSwapTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        ItemSwapErrorCapture::EnsureRegistered();
        EnsureLimitCategory();

        _uniqueRing = MakeItemTemplate(TEST_SWAP_UNIQUE_RING, ITEM_CLASS_ARMOR, ITEM_SUBCLASS_ARMOR_MISC,
            INVTYPE_FINGER, 1);
        _uniqueRing.Flags = ITEM_FLAG_UNIQUE_EQUIPPABLE;

        _limitTrinket = MakeItemTemplate(TEST_SWAP_LIMIT_TRINKET, ITEM_CLASS_ARMOR, ITEM_SUBCLASS_ARMOR_MISC,
            INVTYPE_TRINKET, 1);
        _limitTrinket.ItemLimitCategory = TEST_SWAP_LIMITCAT_ID;

        _cloth = MakeItemTemplate(TEST_SWAP_CLOTH, ITEM_CLASS_TRADE_GOODS, 0, INVTYPE_NON_EQUIP, 20);
        _cloth.Flags = ITEM_FLAG_HAS_LOOT;

        _herb = MakeItemTemplate(TEST_SWAP_HERB, ITEM_CLASS_TRADE_GOODS, 0, INVTYPE_NON_EQUIP, 20);
        _herb.BagFamily = BAG_FAMILY_MASK_HERBS;

        _filler = MakeItemTemplate(TEST_SWAP_FILLER, ITEM_CLASS_MISC, 0, INVTYPE_NON_EQUIP, 1);

        _smallBag = MakeItemTemplate(TEST_SWAP_SMALL_BAG, ITEM_CLASS_CONTAINER, ITEM_SUBCLASS_CONTAINER,
            INVTYPE_BAG, 1);
        _smallBag.ContainerSlots = 6;

        _largeBag = MakeItemTemplate(TEST_SWAP_LARGE_BAG, ITEM_CLASS_CONTAINER, ITEM_SUBCLASS_CONTAINER,
            INVTYPE_BAG, 1);
        _largeBag.ContainerSlots = 16;

        _tinyBag = MakeItemTemplate(TEST_SWAP_TINY_BAG, ITEM_CLASS_CONTAINER, ITEM_SUBCLASS_CONTAINER,
            INVTYPE_BAG, 1);
        _tinyBag.ContainerSlots = 2;

        _herbBag = MakeItemTemplate(TEST_SWAP_HERB_BAG, ITEM_CLASS_CONTAINER, ITEM_SUBCLASS_HERB_CONTAINER,
            INVTYPE_BAG, 1);
        _herbBag.ContainerSlots = 8;
        _herbBag.BagFamily = BAG_FAMILY_MASK_HERBS;

        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        _oldTemplateSize = templates->size();
        if (templates->size() <= TEST_SWAP_HERB_BAG)
            templates->resize(TEST_SWAP_HERB_BAG + 1);

        (*templates)[TEST_SWAP_UNIQUE_RING] = &_uniqueRing;
        (*templates)[TEST_SWAP_LIMIT_TRINKET] = &_limitTrinket;
        (*templates)[TEST_SWAP_CLOTH] = &_cloth;
        (*templates)[TEST_SWAP_HERB] = &_herb;
        (*templates)[TEST_SWAP_FILLER] = &_filler;
        (*templates)[TEST_SWAP_SMALL_BAG] = &_smallBag;
        (*templates)[TEST_SWAP_LARGE_BAG] = &_largeBag;
        (*templates)[TEST_SWAP_TINY_BAG] = &_tinyBag;
        (*templates)[TEST_SWAP_HERB_BAG] = &_herbBag;

        Tester = CreateTestPlayer(9841, "SwapTester");
        Peer = CreateTestPlayer(9842, "SwapPeer");
        ConfigurePlayer(Tester, "SwapTester");
        ConfigurePlayer(Peer, "SwapPeer");

        SocialTester = sSocialMgr->LoadFromDB(nullptr, Tester->GetGUID());
        SocialPeer = sSocialMgr->LoadFromDB(nullptr, Peer->GetGUID());
        Tester->SetSocialForTest(SocialTester);
        Peer->SetSocialForTest(SocialPeer);

        ItemSwapErrorCapture::Session = Tester->GetSession();
        ItemSwapErrorCapture::Clear();
    }

    void TearDown() override
    {
        ItemSwapErrorCapture::Session = nullptr;
        ItemSwapErrorCapture::Clear();

        if (Tester && Tester->GetTradeData())
            Tester->TradeCancel(false);

        if (Tester)
        {
            Tester->SetLootGUID(ObjectGuid::Empty);
            Tester->SetSocialForTest(nullptr);
            sSocialMgr->RemovePlayerSocial(Tester->GetGUID());
            ObjectAccessor::RemoveObject<Player>(Tester);
        }

        if (Peer)
        {
            Peer->SetSocialForTest(nullptr);
            sSocialMgr->RemovePlayerSocial(Peer->GetGUID());
            ObjectAccessor::RemoveObject<Player>(Peer);
        }

        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        (*templates)[TEST_SWAP_UNIQUE_RING] = nullptr;
        (*templates)[TEST_SWAP_LIMIT_TRINKET] = nullptr;
        (*templates)[TEST_SWAP_CLOTH] = nullptr;
        (*templates)[TEST_SWAP_HERB] = nullptr;
        (*templates)[TEST_SWAP_FILLER] = nullptr;
        (*templates)[TEST_SWAP_SMALL_BAG] = nullptr;
        (*templates)[TEST_SWAP_LARGE_BAG] = nullptr;
        (*templates)[TEST_SWAP_TINY_BAG] = nullptr;
        (*templates)[TEST_SWAP_HERB_BAG] = nullptr;
        templates->resize(_oldTemplateSize);

        IntegrationTestFixture::TearDown();
    }

    static void EnsureLimitCategory()
    {
        static bool initialized = false;
        if (initialized)
            return;

        initialized = true;
        auto* entry = new ItemLimitCategoryEntry();
        std::memset(entry, 0, sizeof(ItemLimitCategoryEntry));
        entry->ID = TEST_SWAP_LIMITCAT_ID;
        entry->maxCount = 1;
        entry->mode = ITEM_LIMIT_CATEGORY_MODE_EQUIP;
        sItemLimitCategoryStore.SetEntry(TEST_SWAP_LIMITCAT_ID, entry);
    }

    void ConfigurePlayer(TestPlayer* player, std::string const& name)
    {
        player->SetName(name);
        player->SetByteValue(UNIT_FIELD_BYTES_0, 0, RACE_HUMAN);
        player->SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_PALADIN);
        player->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
        player->setTeamId(TEAM_ALLIANCE);
        player->SetLevel(80);
        player->SetMaxHealth(1000);
        player->SetHealth(1000);
        player->Relocate(0.0f, 0.0f, 0.0f, 0.0f);
        ObjectAccessor::AddObject<Player>(player);
    }

    Item* StoreAt(uint8 bag, uint8 slot, uint32 entry, uint32 count)
    {
        ItemPosCountVec dest;
        if (Tester->CanStoreNewItem(bag, slot, dest, entry, count) != EQUIP_ERR_OK)
            return nullptr;

        return Tester->StoreNewItem(dest, entry, true);
    }

    Item* PlaceInBank(uint8 bankSlot, uint32 entry, uint32 count)
    {
        Item* item = StoreAt(NULL_BAG, NULL_SLOT, entry, count);
        if (!item)
            return nullptr;

        Tester->SwapItem(item->GetPos(), Pos(INVENTORY_SLOT_BAG_0, bankSlot));
        ItemSwapErrorCapture::Clear();
        return Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, bankSlot) == item ? item : nullptr;
    }

    void OpenTradeWithPeer()
    {
        WorldPacket initPkt(CMSG_INITIATE_TRADE, 8);
        initPkt << Peer->GetGUID();
        Tester->GetSession()->HandleInitiateTradeOpcode(initPkt);

        WorldPacket beginPkt(CMSG_BEGIN_TRADE, 0);
        Peer->GetSession()->HandleBeginTradeOpcode(beginPkt);
    }

    TestPlayer* Tester = nullptr;
    TestPlayer* Peer = nullptr;
    PlayerSocial* SocialTester = nullptr;
    PlayerSocial* SocialPeer = nullptr;

private:
    ItemTemplate _uniqueRing{};
    ItemTemplate _limitTrinket{};
    ItemTemplate _cloth{};
    ItemTemplate _herb{};
    ItemTemplate _filler{};
    ItemTemplate _smallBag{};
    ItemTemplate _largeBag{};
    ItemTemplate _tinyBag{};
    ItemTemplate _herbBag{};
    size_t _oldTemplateSize = 0;
};
}

// Moving a worn unique-equipped or limit-category-capped item into its empty paired slot succeeds,
// while equipping a second copy or moving a looted/traded item remains blocked.
// cppcheck-suppress syntaxError
TEST_F(ItemSwapTest, UniqueEquippedMovesToEmptyPairedSlotWithoutBypassingCap)
{
    Item* ring1 = StoreAt(INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_ITEM_START, TEST_SWAP_UNIQUE_RING, 1);
    Item* ring2 = StoreAt(INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_ITEM_START + 1, TEST_SWAP_UNIQUE_RING, 1);
    Item* trinket1 = StoreAt(INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_ITEM_START + 2, TEST_SWAP_LIMIT_TRINKET, 1);
    Item* trinket2 = StoreAt(INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_ITEM_START + 3, TEST_SWAP_LIMIT_TRINKET, 1);
    ASSERT_NE(ring1, nullptr);
    ASSERT_NE(ring2, nullptr);
    ASSERT_NE(trinket1, nullptr);
    ASSERT_NE(trinket2, nullptr);

    Tester->SwapItem(ring1->GetPos(), Pos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_FINGER1));
    Tester->SwapItem(trinket1->GetPos(), Pos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_TRINKET1));
    ASSERT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_FINGER1), ring1);
    ASSERT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_FINGER2), nullptr);
    ASSERT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_TRINKET1), trinket1);
    ASSERT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_TRINKET2), nullptr);
    ASSERT_EQ(Tester->GetItemCount(TEST_SWAP_UNIQUE_RING, true), 2u);
    ASSERT_EQ(Tester->GetItemCount(TEST_SWAP_LIMIT_TRINKET, true), 2u);
    ItemSwapErrorCapture::Clear();

    // Move worn unique-equipped ring to empty paired slot.
    Tester->SwapItem(Pos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_FINGER1),
        Pos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_FINGER2));

    EXPECT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_FINGER1), nullptr);
    EXPECT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_FINGER2), ring1);
    EXPECT_EQ(ring1->GetCount(), 1u);
    EXPECT_EQ(Tester->GetItemCount(TEST_SWAP_UNIQUE_RING, true), 2u);
    EXPECT_TRUE(ItemSwapErrorCapture::EquipErrors.empty());

    // Move worn limit-category-capped trinket to empty paired slot.
    Tester->SwapItem(Pos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_TRINKET1),
        Pos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_TRINKET2));

    EXPECT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_TRINKET1), nullptr);
    EXPECT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_TRINKET2), trinket1);
    EXPECT_EQ(trinket1->GetCount(), 1u);
    EXPECT_EQ(Tester->GetItemCount(TEST_SWAP_LIMIT_TRINKET, true), 2u);
    EXPECT_TRUE(ItemSwapErrorCapture::EquipErrors.empty());

    // Equipping a second unique-equipped ring into the now-empty paired slot must still fail.
    Tester->SwapItem(ring2->GetPos(), Pos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_FINGER1));

    EXPECT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_FINGER1), nullptr);
    EXPECT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_FINGER2), ring1);
    EXPECT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_ITEM_START + 1), ring2);
    ASSERT_EQ(ItemSwapErrorCapture::EquipErrors.size(), 1u);
    EXPECT_EQ(ItemSwapErrorCapture::EquipErrors[0], uint8(EQUIP_ERR_ITEM_UNIQUE_EQUIPABLE));

    // Equipping a second limit-category-capped trinket must still fail.
    ItemSwapErrorCapture::Clear();
    Tester->SwapItem(trinket2->GetPos(), Pos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_TRINKET1));

    EXPECT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_TRINKET1), nullptr);
    EXPECT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_TRINKET2), trinket1);
    EXPECT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_ITEM_START + 3), trinket2);
    ASSERT_EQ(ItemSwapErrorCapture::EquipErrors.size(), 1u);
    EXPECT_EQ(ItemSwapErrorCapture::EquipErrors[0], uint8(EQUIP_ERR_ITEM_MAX_LIMIT_CATEGORY_SOCKETED_EXCEEDED));

    // Moving a currently looted worn ring must remain blocked.
    ItemSwapErrorCapture::Clear();
    Tester->SetLootGUID(ring1->GetGUID());
    Tester->SwapItem(Pos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_FINGER2),
        Pos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_FINGER1));
    Tester->SetLootGUID(ObjectGuid::Empty);

    EXPECT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_FINGER2), ring1);
    EXPECT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_FINGER1), nullptr);
    ASSERT_EQ(ItemSwapErrorCapture::EquipErrors.size(), 1u);
    EXPECT_EQ(ItemSwapErrorCapture::EquipErrors[0], uint8(EQUIP_ERR_CANT_DO_RIGHT_NOW));
}

// Dragging a non-empty equipped or bank bag onto an empty bag transfers its contents, while
// self-nesting, incompatible special bags, too-small bags, unpurchased bank slots and traded contents fail.
// cppcheck-suppress syntaxError
TEST_F(ItemSwapTest, NonEmptyEquippedAndBankBagDragOntoEmptyBagPreservesGuards)
{
    Tester->SetBankBagSlotCount(1);

    Item* smallBag = StoreAt(INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_ITEM_START, TEST_SWAP_SMALL_BAG, 1);
    Item* largeBag = StoreAt(INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_ITEM_START + 1, TEST_SWAP_LARGE_BAG, 1);
    Item* tinyBag = StoreAt(INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_ITEM_START + 2, TEST_SWAP_TINY_BAG, 1);
    Item* herbBag = StoreAt(INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_ITEM_START + 3, TEST_SWAP_HERB_BAG, 1);
    Item* bankBag = PlaceInBank(BANK_BAG_1, TEST_SWAP_SMALL_BAG, 1);
    Item* emptyBankBag = PlaceInBank(BANK_SLOT_ITEM_START, TEST_SWAP_LARGE_BAG, 1);
    ASSERT_NE(smallBag, nullptr);
    ASSERT_NE(largeBag, nullptr);
    ASSERT_NE(tinyBag, nullptr);
    ASSERT_NE(herbBag, nullptr);
    ASSERT_NE(bankBag, nullptr);
    ASSERT_NE(emptyBankBag, nullptr);

    Tester->SwapItem(smallBag->GetPos(), Pos(INVENTORY_SLOT_BAG_0, INV_BAG_1));
    ASSERT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, INV_BAG_1), smallBag);

    Item* cloth = StoreAt(INV_BAG_1, 0, TEST_SWAP_CLOTH, 7);
    Item* herb = StoreAt(INV_BAG_1, 1, TEST_SWAP_HERB, 3);
    Item* nestedBag = StoreAt(INV_BAG_1, 2, TEST_SWAP_TINY_BAG, 1);
    Item* bankCloth = StoreAt(INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_ITEM_START + 4, TEST_SWAP_CLOTH, 4);
    ASSERT_NE(cloth, nullptr);
    ASSERT_NE(herb, nullptr);
    ASSERT_NE(nestedBag, nullptr);
    ASSERT_NE(bankCloth, nullptr);
    Tester->SwapItem(bankCloth->GetPos(), Pos(BANK_BAG_1, 0));
    ASSERT_EQ(Tester->GetItemByPos(BANK_BAG_1, 0), bankCloth);
    ASSERT_EQ(Tester->GetItemCount(TEST_SWAP_CLOTH, true), 11u);
    ASSERT_EQ(Tester->GetItemCount(TEST_SWAP_HERB, true), 3u);
    ItemSwapErrorCapture::Clear();

    // A container that still has loot stays when its loot window closes
    cloth->loot.gold = 1;

    // Drag non-empty equipped 6-slot bag onto empty 16-slot bag in backpack while looting an item inside it.
    Tester->SetLootGUID(cloth->GetGUID());
    Tester->SwapItem(Pos(INVENTORY_SLOT_BAG_0, INV_BAG_1),
        Pos(INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_ITEM_START + 1));

    EXPECT_EQ(Tester->GetLootGUID(), ObjectGuid::Empty);
    EXPECT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, INV_BAG_1), largeBag);
    EXPECT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_ITEM_START + 1), smallBag);
    EXPECT_TRUE(smallBag->ToBag()->IsEmpty());
    EXPECT_EQ(Tester->GetItemByPos(INV_BAG_1, 0), cloth);
    EXPECT_EQ(Tester->GetItemByPos(INV_BAG_1, 1), herb);
    EXPECT_EQ(Tester->GetItemByPos(INV_BAG_1, 2), nestedBag);
    EXPECT_EQ(cloth->GetCount(), 7u);
    EXPECT_EQ(herb->GetCount(), 3u);
    EXPECT_EQ(Tester->GetItemCount(TEST_SWAP_CLOTH, true), 11u);
    EXPECT_EQ(Tester->GetItemCount(TEST_SWAP_HERB, true), 3u);
    EXPECT_TRUE(ItemSwapErrorCapture::EquipErrors.empty());

    // Reverse direction (empty bag onto non-empty equipped bag) also releases loot for an item inside it.
    Tester->SetLootGUID(cloth->GetGUID());
    Tester->SwapItem(Pos(INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_ITEM_START + 1),
        Pos(INVENTORY_SLOT_BAG_0, INV_BAG_1));

    EXPECT_EQ(Tester->GetLootGUID(), ObjectGuid::Empty);
    EXPECT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, INV_BAG_1), smallBag);
    EXPECT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_ITEM_START + 1), largeBag);
    EXPECT_TRUE(largeBag->ToBag()->IsEmpty());
    EXPECT_EQ(Tester->GetItemByPos(INV_BAG_1, 0), cloth);
    EXPECT_TRUE(ItemSwapErrorCapture::EquipErrors.empty());

    // Swap largeBag back into INV_BAG_1 for the remaining guard checks.
    Tester->SwapItem(Pos(INVENTORY_SLOT_BAG_0, INV_BAG_1),
        Pos(INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_ITEM_START + 1));
    ASSERT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, INV_BAG_1), largeBag);
    ItemSwapErrorCapture::Clear();

    // Drag non-empty bank bag onto empty bag in bank main slot.
    Tester->SwapItem(Pos(INVENTORY_SLOT_BAG_0, BANK_BAG_1), Pos(INVENTORY_SLOT_BAG_0, BANK_SLOT_ITEM_START));

    EXPECT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, BANK_BAG_1), emptyBankBag);
    EXPECT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, BANK_SLOT_ITEM_START), bankBag);
    EXPECT_TRUE(bankBag->ToBag()->IsEmpty());
    EXPECT_EQ(Tester->GetItemByPos(BANK_BAG_1, 0), bankCloth);
    EXPECT_EQ(bankCloth->GetCount(), 4u);
    EXPECT_EQ(Tester->GetItemCount(TEST_SWAP_CLOTH, true), 11u);
    EXPECT_TRUE(ItemSwapErrorCapture::EquipErrors.empty());

    // Dragging non-empty bag onto an empty bag inside itself must fail.
    Tester->SwapItem(Pos(INVENTORY_SLOT_BAG_0, INV_BAG_1), Pos(INV_BAG_1, 2));

    EXPECT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, INV_BAG_1), largeBag);
    EXPECT_EQ(Tester->GetItemByPos(INV_BAG_1, 2), nestedBag);
    ASSERT_EQ(ItemSwapErrorCapture::EquipErrors.size(), 1u);
    EXPECT_EQ(ItemSwapErrorCapture::EquipErrors[0], uint8(EQUIP_ERR_NONEMPTY_BAG_OVER_OTHER_BAG));

    // Dragging non-empty bag holding cloth onto empty herb bag must fail without moving contents.
    ItemSwapErrorCapture::Clear();
    Tester->SwapItem(Pos(INVENTORY_SLOT_BAG_0, INV_BAG_1),
        Pos(INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_ITEM_START + 3));

    EXPECT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, INV_BAG_1), largeBag);
    EXPECT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_ITEM_START + 3), herbBag);
    EXPECT_TRUE(herbBag->ToBag()->IsEmpty());
    EXPECT_EQ(Tester->GetItemByPos(INV_BAG_1, 0), cloth);
    EXPECT_EQ(Tester->GetItemByPos(INV_BAG_1, 1), herb);
    EXPECT_EQ(Tester->GetItemCount(TEST_SWAP_CLOTH, true), 11u);
    ASSERT_EQ(ItemSwapErrorCapture::EquipErrors.size(), 1u);
    EXPECT_EQ(ItemSwapErrorCapture::EquipErrors[0], uint8(EQUIP_ERR_NONEMPTY_BAG_OVER_OTHER_BAG));

    // Dragging non-empty bag with 3 items onto a 2-slot empty bag must fail without losing items.
    ItemSwapErrorCapture::Clear();
    Tester->SwapItem(Pos(INVENTORY_SLOT_BAG_0, INV_BAG_1),
        Pos(INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_ITEM_START + 2));

    EXPECT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, INV_BAG_1), largeBag);
    EXPECT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_ITEM_START + 2), tinyBag);
    EXPECT_TRUE(tinyBag->ToBag()->IsEmpty());
    EXPECT_EQ(Tester->GetItemByPos(INV_BAG_1, 0), cloth);
    EXPECT_EQ(Tester->GetItemByPos(INV_BAG_1, 1), herb);
    EXPECT_EQ(Tester->GetItemByPos(INV_BAG_1, 2), nestedBag);
    ASSERT_EQ(ItemSwapErrorCapture::EquipErrors.size(), 1u);
    EXPECT_EQ(ItemSwapErrorCapture::EquipErrors[0], uint8(EQUIP_ERR_ITEMS_CANT_BE_SWAPPED));

    // Moving non-empty bank bag into an unpurchased bank bag slot must fail.
    ItemSwapErrorCapture::Clear();
    Tester->SwapItem(Pos(INVENTORY_SLOT_BAG_0, BANK_BAG_1), Pos(INVENTORY_SLOT_BAG_0, BANK_BAG_2));

    EXPECT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, BANK_BAG_1), emptyBankBag);
    EXPECT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, BANK_BAG_2), nullptr);
    ASSERT_EQ(ItemSwapErrorCapture::EquipErrors.size(), 1u);
    EXPECT_EQ(ItemSwapErrorCapture::EquipErrors[0], uint8(EQUIP_ERR_MUST_PURCHASE_THAT_BAG_SLOT));

    // Dragging a bag whose content is offered in trade must fail without moving the traded item.
    ItemSwapErrorCapture::Clear();
    OpenTradeWithPeer();
    ASSERT_NE(Tester->GetTradeData(), nullptr);
    Tester->GetTradeData()->SetItem(TradeSlots(0), cloth);
    Tester->SwapItem(Pos(INVENTORY_SLOT_BAG_0, INV_BAG_1),
        Pos(INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_ITEM_START + 1));

    EXPECT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, INV_BAG_1), largeBag);
    EXPECT_EQ(Tester->GetItemByPos(INV_BAG_1, 0), cloth);
    EXPECT_EQ(Tester->GetTradeData()->GetItem(TradeSlots(0)), cloth);
    ASSERT_EQ(ItemSwapErrorCapture::EquipErrors.size(), 1u);
    EXPECT_EQ(ItemSwapErrorCapture::EquipErrors[0], uint8(EQUIP_ERR_CANT_DO_RIGHT_NOW));
}

// Partial stack merges fill the destination stack and keep the remainder at the source even when
// destination storage is full, in both bank directions and between full bags, without bypassing guards.
// cppcheck-suppress syntaxError
TEST_F(ItemSwapTest, PartialStackMergeAcrossFullStoragePreservesTotalAndGuards)
{
    Item* bag1 = StoreAt(INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_ITEM_START, TEST_SWAP_TINY_BAG, 1);
    Item* bag2 = StoreAt(INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_ITEM_START + 1, TEST_SWAP_TINY_BAG, 1);
    Item* herbBag = StoreAt(INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_ITEM_START + 2, TEST_SWAP_HERB_BAG, 1);
    ASSERT_NE(bag1, nullptr);
    ASSERT_NE(bag2, nullptr);
    ASSERT_NE(herbBag, nullptr);

    Tester->SwapItem(bag1->GetPos(), Pos(INVENTORY_SLOT_BAG_0, INV_BAG_1));
    Tester->SwapItem(bag2->GetPos(), Pos(INVENTORY_SLOT_BAG_0, INV_BAG_2));
    Tester->SwapItem(herbBag->GetPos(), Pos(INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_BAG_START + 2));

    // Place bank cloth (18) and backpack cloth (5), plus herb stacks in bag1 (18) and bag2 (5),
    // and fill every remaining slot in backpack, bag1, bag2 and herb bag so zero free slots and
    // zero alternate partial stacks exist for either item.
    Item* bankStack = PlaceInBank(BANK_SLOT_ITEM_START, TEST_SWAP_CLOTH, 18);
    Item* bpStack = StoreAt(INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_ITEM_START, TEST_SWAP_CLOTH, 5);
    Item* bag1Stack = StoreAt(INV_BAG_1, 0, TEST_SWAP_HERB, 18);
    Item* bag2Stack = StoreAt(INV_BAG_2, 0, TEST_SWAP_HERB, 5);
    Item* herbBagStack = StoreAt(INVENTORY_SLOT_BAG_START + 2, 0, TEST_SWAP_HERB, 20);
    ASSERT_NE(bankStack, nullptr);
    ASSERT_NE(bpStack, nullptr);
    ASSERT_NE(bag1Stack, nullptr);
    ASSERT_NE(bag2Stack, nullptr);
    ASSERT_NE(herbBagStack, nullptr);

    for (uint8 slot = 1; slot < 8; ++slot)
        ASSERT_NE(StoreAt(INVENTORY_SLOT_BAG_START + 2, slot, TEST_SWAP_HERB, 20), nullptr);

    for (uint8 slot = INVENTORY_SLOT_ITEM_START + 1; slot < INVENTORY_SLOT_ITEM_END; ++slot)
        ASSERT_NE(StoreAt(INVENTORY_SLOT_BAG_0, slot, TEST_SWAP_FILLER, 1), nullptr);

    ASSERT_NE(StoreAt(INV_BAG_1, 1, TEST_SWAP_FILLER, 1), nullptr);
    ASSERT_NE(StoreAt(INV_BAG_2, 1, TEST_SWAP_FILLER, 1), nullptr);

    uint32 const totalCloth = Tester->GetItemCount(TEST_SWAP_CLOTH, true);
    uint32 const totalHerb = Tester->GetItemCount(TEST_SWAP_HERB, true);
    ASSERT_EQ(totalCloth, 23u);
    ASSERT_EQ(totalHerb, 183u);
    ItemSwapErrorCapture::Clear();

    // 1) Bank (18) -> full backpack (5) merges to 20 in backpack and 3 in bank.
    Tester->SwapItem(Pos(INVENTORY_SLOT_BAG_0, BANK_SLOT_ITEM_START),
        Pos(INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_ITEM_START));

    EXPECT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_ITEM_START), bpStack);
    EXPECT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, BANK_SLOT_ITEM_START), bankStack);
    EXPECT_EQ(bpStack->GetCount(), 20u);
    EXPECT_EQ(bankStack->GetCount(), 3u);
    EXPECT_EQ(Tester->GetItemCount(TEST_SWAP_CLOTH, true), totalCloth);
    EXPECT_TRUE(ItemSwapErrorCapture::EquipErrors.empty());

    // 2) Full bag1 (18) -> full bag2 (5) merges to 20 in bag2 and 3 in bag1.
    Tester->SwapItem(Pos(INV_BAG_1, 0), Pos(INV_BAG_2, 0));

    EXPECT_EQ(Tester->GetItemByPos(INV_BAG_1, 0), bag1Stack);
    EXPECT_EQ(Tester->GetItemByPos(INV_BAG_2, 0), bag2Stack);
    EXPECT_EQ(bag2Stack->GetCount(), 20u);
    EXPECT_EQ(bag1Stack->GetCount(), 3u);
    EXPECT_EQ(Tester->GetItemCount(TEST_SWAP_HERB, true), totalHerb);
    EXPECT_TRUE(ItemSwapErrorCapture::EquipErrors.empty());

    // 3) Already-full destination stack (3 onto 20) still swaps rather than losing items.
    Tester->SwapItem(Pos(INVENTORY_SLOT_BAG_0, BANK_SLOT_ITEM_START),
        Pos(INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_ITEM_START));

    EXPECT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_ITEM_START), bankStack);
    EXPECT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, BANK_SLOT_ITEM_START), bpStack);
    EXPECT_EQ(bankStack->GetCount(), 3u);
    EXPECT_EQ(bpStack->GetCount(), 20u);
    EXPECT_EQ(Tester->GetItemCount(TEST_SWAP_CLOTH, true), totalCloth);

    // 4) Backpack (18) -> full bank (5): fill all remaining bank slots so bank has 0 free slots.
    bankStack->SetCount(18);
    bpStack->SetCount(5);
    for (uint8 bslot = BANK_SLOT_ITEM_START + 1; bslot < BANK_SLOT_ITEM_END; ++bslot)
    {
        Item* filler = Item::CreateItem(TEST_SWAP_FILLER, 1, Tester);
        ASSERT_NE(filler, nullptr);
        ItemPosCountVec bdest;
        ASSERT_EQ(Tester->CanBankItem(INVENTORY_SLOT_BAG_0, bslot, bdest, filler, false), EQUIP_ERR_OK);
        Tester->BankItem(bdest, filler, true);
    }

    uint32 const totalBeforeBankMerge = Tester->GetItemCount(TEST_SWAP_CLOTH, true);
    ItemSwapErrorCapture::Clear();

    Tester->SwapItem(Pos(INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_ITEM_START),
        Pos(INVENTORY_SLOT_BAG_0, BANK_SLOT_ITEM_START));

    EXPECT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_ITEM_START), bankStack);
    EXPECT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, BANK_SLOT_ITEM_START), bpStack);
    EXPECT_EQ(bankStack->GetCount(), 3u);
    EXPECT_EQ(bpStack->GetCount(), 20u);
    EXPECT_EQ(Tester->GetItemCount(TEST_SWAP_CLOTH, true), totalBeforeBankMerge);
    EXPECT_TRUE(ItemSwapErrorCapture::EquipErrors.empty());

    // 5) Incompatible special bag target (cloth onto herb in herb bag) must still fail.
    ItemSwapErrorCapture::Clear();
    Tester->SwapItem(Pos(INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_ITEM_START),
        Pos(INVENTORY_SLOT_BAG_START + 2, 0));

    EXPECT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_ITEM_START), bankStack);
    EXPECT_EQ(Tester->GetItemByPos(INVENTORY_SLOT_BAG_START + 2, 0), herbBagStack);
    EXPECT_EQ(bankStack->GetCount(), 3u);
    EXPECT_EQ(herbBagStack->GetCount(), 20u);
    ASSERT_EQ(ItemSwapErrorCapture::EquipErrors.size(), 1u);
    EXPECT_EQ(ItemSwapErrorCapture::EquipErrors[0], uint8(EQUIP_ERR_ITEM_DOESNT_GO_INTO_BAG2));

    // 6) Bound item owned by another player cannot merge onto own stack.
    bpStack->SetCount(5);
    bankStack->SetCount(18);
    bankStack->SetOwnerGUID(Peer->GetGUID());
    bankStack->SetBinding(true);
    ItemSwapErrorCapture::Clear();

    Tester->SwapItem(Pos(INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_ITEM_START),
        Pos(INVENTORY_SLOT_BAG_0, BANK_SLOT_ITEM_START));

    EXPECT_EQ(bankStack->GetCount(), 18u);
    EXPECT_EQ(bpStack->GetCount(), 5u);
    ASSERT_EQ(ItemSwapErrorCapture::EquipErrors.size(), 1u);
    EXPECT_EQ(ItemSwapErrorCapture::EquipErrors[0], uint8(EQUIP_ERR_DONT_OWN_THAT_ITEM));
    bankStack->SetOwnerGUID(Tester->GetGUID());
    bankStack->SetBinding(false);

    // 7) Loot-locked destination stack cannot be merged into or swapped.
    ItemSwapErrorCapture::Clear();
    Tester->SetLootGUID(bpStack->GetGUID());
    Tester->SwapItem(Pos(INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_ITEM_START),
        Pos(INVENTORY_SLOT_BAG_0, BANK_SLOT_ITEM_START));
    Tester->SetLootGUID(ObjectGuid::Empty);

    EXPECT_EQ(bankStack->GetCount(), 18u);
    EXPECT_EQ(bpStack->GetCount(), 5u);
    ASSERT_EQ(ItemSwapErrorCapture::EquipErrors.size(), 1u);
    EXPECT_EQ(ItemSwapErrorCapture::EquipErrors[0], uint8(EQUIP_ERR_CANT_DO_RIGHT_NOW));

    // 8) Destination stack offered in trade cannot be modified by merging onto it.
    ItemSwapErrorCapture::Clear();
    OpenTradeWithPeer();
    ASSERT_NE(Tester->GetTradeData(), nullptr);
    Tester->GetTradeData()->SetItem(TradeSlots(0), bpStack);
    Tester->SwapItem(Pos(INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_ITEM_START),
        Pos(INVENTORY_SLOT_BAG_0, BANK_SLOT_ITEM_START));

    EXPECT_EQ(bankStack->GetCount(), 18u);
    EXPECT_EQ(bpStack->GetCount(), 5u);
    EXPECT_EQ(Tester->GetTradeData()->GetItem(TradeSlots(0)), bpStack);
    ASSERT_EQ(ItemSwapErrorCapture::EquipErrors.size(), 1u);
    EXPECT_EQ(ItemSwapErrorCapture::EquipErrors[0], uint8(EQUIP_ERR_CANT_DO_RIGHT_NOW));
}
