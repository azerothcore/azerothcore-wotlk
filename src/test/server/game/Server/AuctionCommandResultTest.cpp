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
#include "AuctionHouseMgr.h"
#include "DBCStores.h"
#include "Item.h"
#include "ItemTemplate.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Opcodes.h"
#include "Player.h"
#include "ScriptDefines/AuctionHouseScript.h"
#include "ScriptDefines/ServerScript.h"
#include "ScriptMgr.h"
#include "SharedDefines.h"
#include "UnitDefines.h"
#include "World.h"
#include "WorldMock.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include "gmock/gmock.h"
#include "gtest/gtest.h"
#include <vector>

using namespace testing;

namespace
{
// Collects the SMSG_AUCTION_COMMAND_RESULT packets sent to Session (the test session has no socket).
class AuctionResultCapture : public ServerScript
{
public:
    AuctionResultCapture() : ServerScript("AuctionResultCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (session != Session || packet.GetOpcode() != SMSG_AUCTION_COMMAND_RESULT)
            return;

        Sent.push_back(packet);
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new AuctionResultCapture();
    }

    inline static AuctionResultCapture* Instance = nullptr;
    inline static WorldSession* Session = nullptr;
    inline static std::vector<WorldPacket> Sent;
};

AuctionEntry MakeAuction(uint32 id, uint32 bid, ObjectGuid bidder)
{
    AuctionEntry auction{};
    auction.Id = id;
    auction.startbid = 10000;
    auction.bid = bid;
    auction.bidder = bidder;
    return auction;
}

// The one packet sent, its three leading fields checked.
WorldPacket& Result(uint32 auctionId, uint32 action, uint32 errorCode)
{
    EXPECT_EQ(AuctionResultCapture::Sent.size(), 1u);
    if (AuctionResultCapture::Sent.empty())
        AuctionResultCapture::Sent.emplace_back(SMSG_AUCTION_COMMAND_RESULT, 0);

    WorldPacket& packet = AuctionResultCapture::Sent.front();
    EXPECT_EQ(packet.read<uint32>(), auctionId);
    EXPECT_EQ(packet.read<uint32>(), action);
    EXPECT_EQ(packet.read<uint32>(), errorCode);
    return packet;
}

class AuctionCommandResultTest : public ::testing::Test
{
protected:
    void SetUp() override
    {
        AuctionResultCapture::EnsureRegistered();

        originalWorld = sWorld.release();
        worldMock = new NiceMock<WorldMock>();
        sWorld.reset(worldMock);

        static std::string emptyString;
        ON_CALL(*worldMock, GetDataPath()).WillByDefault(ReturnRef(emptyString));
        ON_CALL(*worldMock, GetRealmName()).WillByDefault(ReturnRef(emptyString));
        ON_CALL(*worldMock, GetDefaultDbcLocale()).WillByDefault(Return(LOCALE_enUS));
        ON_CALL(*worldMock, getBoolConfig(_)).WillByDefault(Return(false));
        ON_CALL(*worldMock, getIntConfig(_)).WillByDefault(Return(0));
        ON_CALL(*worldMock, getFloatConfig(_)).WillByDefault(Return(0.0f));
        ON_CALL(*worldMock, getFloatConfig(AnyRate())).WillByDefault(Return(1.0f));

        session = new WorldSession(1, "auction", 0, nullptr, SEC_PLAYER, EXPANSION_WRATH_OF_THE_LICH_KING,
            0, LOCALE_enUS, 0, false, false, 0);

        AuctionResultCapture::Session = session;
        AuctionResultCapture::Sent.clear();
    }

    void TearDown() override
    {
        AuctionResultCapture::Session = nullptr;
        AuctionResultCapture::Sent.clear();

        // Intentional leak of the session to avoid database access in its destructor.
        IWorld* currentWorld = sWorld.release();
        delete currentWorld;
        worldMock = nullptr;

        sWorld.reset(originalWorld);
        originalWorld = nullptr;
        session = nullptr;
    }

    IWorld* originalWorld = nullptr;
    NiceMock<WorldMock>* worldMock = nullptr;
    WorldSession* session = nullptr;
};

constexpr uint32 TEST_AUCTION_ITEM_ENTRY = 900501;
constexpr uint32 TEST_AUCTION_BAG_ENTRY = 900502;
constexpr uint32 TEST_AUCTION_ARMOR_ENTRY = 900503;
constexpr uint32 TEST_AUCTION_ID = 900601;
constexpr uint32 TEST_NEUTRAL_HOUSE_ID = 7;

class AuctionHandlerResultsTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        ScriptRegistry<AuctionHouseScript>::InitEnabledHooksIfNeeded(AUCTIONHOUSEHOOK_END);
        AuctionResultCapture::EnsureRegistered();

        _itemTemplate.ItemId = TEST_AUCTION_ITEM_ENTRY;
        _itemTemplate.Class = ITEM_CLASS_TRADE_GOODS;
        _itemTemplate.InventoryType = INVTYPE_NON_EQUIP;
        _itemTemplate.Quality = ITEM_QUALITY_NORMAL;
        _itemTemplate.Stackable = 20;
        _itemTemplate.AllowableClass = -1;
        _itemTemplate.AllowableRace = -1;

        _bagTemplate.ItemId = TEST_AUCTION_BAG_ENTRY;
        _bagTemplate.Class = ITEM_CLASS_CONTAINER;
        _bagTemplate.SubClass = ITEM_SUBCLASS_CONTAINER;
        _bagTemplate.InventoryType = INVTYPE_BAG;
        _bagTemplate.Quality = ITEM_QUALITY_NORMAL;
        _bagTemplate.Stackable = 1;
        _bagTemplate.ContainerSlots = 6;
        _bagTemplate.AllowableClass = -1;
        _bagTemplate.AllowableRace = -1;

        _armorTemplate.ItemId = TEST_AUCTION_ARMOR_ENTRY;
        _armorTemplate.Class = ITEM_CLASS_ARMOR;
        _armorTemplate.SubClass = ITEM_SUBCLASS_ARMOR_CLOTH;
        _armorTemplate.InventoryType = INVTYPE_CHEST;
        _armorTemplate.Quality = ITEM_QUALITY_NORMAL;
        _armorTemplate.Stackable = 1;
        _armorTemplate.AllowableClass = -1;
        _armorTemplate.AllowableRace = -1;

        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        _oldTemplateSize = templates->size();
        if (templates->size() <= TEST_AUCTION_ARMOR_ENTRY)
            templates->resize(TEST_AUCTION_ARMOR_ENTRY + 1);

        (*templates)[TEST_AUCTION_ITEM_ENTRY] = &_itemTemplate;
        (*templates)[TEST_AUCTION_BAG_ENTRY] = &_bagTemplate;
        (*templates)[TEST_AUCTION_ARMOR_ENTRY] = &_armorTemplate;

        // The test factions belong to no team: their auctioneers use the neutral house (cut 15%).
        // The store owns the entry and deletes it in TearDown, so it cannot point at a fixture member.
        _houseEntry = new AuctionHouseEntry{};
        _houseEntry->houseId = TEST_NEUTRAL_HOUSE_ID;
        _houseEntry->depositPercent = 25;
        _houseEntry->cutPercent = 15;
        sAuctionHouseStore.SetEntry(TEST_NEUTRAL_HOUSE_ID, _houseEntry);

        Actor = CreateTestPlayer(9601, "AuctionActor");
        Actor->SetName("AuctionActor");
        Actor->SetByteValue(UNIT_FIELD_BYTES_0, 0, RACE_HUMAN);
        Actor->SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_WARRIOR);
        Actor->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
        Actor->setTeamId(TEAM_ALLIANCE);
        Actor->SetLevel(80);
        Actor->SetMaxHealth(1000);
        Actor->SetHealth(1000);
        Actor->Relocate(0.0f, 0.0f, 0.0f, 0.0f);
        ObjectAccessor::AddObject<Player>(Actor);

        Auctioneer = CreateTestCreature(9701, 8669, TEST_FACTION_HOSTILE_TO_MONSTERS);
        Auctioneer->ReplaceAllNpcFlags(UNIT_NPC_FLAG_AUCTIONEER);
        Auctioneer->Relocate(1.0f, 0.0f, 0.0f, 0.0f);
        GetTestMap()->GetObjectsStore().Insert<Creature>(Auctioneer->GetGUID(), Auctioneer);

        AuctionResultCapture::Session = Actor->GetSession();
        AuctionResultCapture::Sent.clear();
    }

    void TearDown() override
    {
        AuctionResultCapture::Session = nullptr;
        AuctionResultCapture::Sent.clear();

        if (AuctionEntry* auction = House()->GetAuction(TEST_AUCTION_ID))
            House()->RemoveAuction(auction);

        for (Item* item : _auctionItems)
        {
            sAuctionMgr->RemoveAItem(item->GetGUID());
            delete item;
        }
        _auctionItems.clear();

        GetTestMap()->GetObjectsStore().Remove<Creature>(Auctioneer->GetGUID());
        ObjectAccessor::RemoveObject<Player>(Actor);

        sAuctionHouseStore.SetEntry(TEST_NEUTRAL_HOUSE_ID, nullptr);
        _houseEntry = nullptr;

        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        (*templates)[TEST_AUCTION_ITEM_ENTRY] = nullptr;
        (*templates)[TEST_AUCTION_BAG_ENTRY] = nullptr;
        (*templates)[TEST_AUCTION_ARMOR_ENTRY] = nullptr;
        templates->resize(_oldTemplateSize);

        IntegrationTestFixture::TearDown();
    }

    AuctionHouseObject* House() { return sAuctionMgr->GetAuctionsMap(TEST_FACTION_HOSTILE_TO_MONSTERS); }

    // An auction listed at the neutral house, start bid 10000 copper, no buyout.
    AuctionEntry* ListAuction(ObjectGuid owner, uint32 bid, ObjectGuid bidder)
    {
        Item* item = Item::CreateItem(TEST_AUCTION_ITEM_ENTRY, 1, nullptr);
        sAuctionMgr->AddAItem(item);
        _auctionItems.push_back(item);

        auto* auction = new AuctionEntry();
        auction->Id = TEST_AUCTION_ID;
        auction->houseId = AuctionHouseId::Neutral;
        auction->item_guid = item->GetGUID();
        auction->item_template = TEST_AUCTION_ITEM_ENTRY;
        auction->itemCount = 1;
        auction->owner = owner;
        auction->startbid = 10000;
        auction->bid = bid;
        auction->buyout = 0;
        auction->expire_time = 0;
        auction->bidder = bidder;
        auction->deposit = 0;
        auction->auctionHouseEntry = _houseEntry;
        House()->AddAuction(auction);
        return auction;
    }

    Item* AddItemToBackpack(uint32 count)
    {
        ItemPosCountVec dest;
        if (Actor->CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, TEST_AUCTION_ITEM_ENTRY, count) != EQUIP_ERR_OK)
            return nullptr;

        return Actor->StoreNewItem(dest, TEST_AUCTION_ITEM_ENTRY, true);
    }

    void SendPlaceBid(uint32 price)
    {
        WorldPacket pkt(CMSG_AUCTION_PLACE_BID, 8 + 4 + 4);
        pkt << Auctioneer->GetGUID() << uint32(TEST_AUCTION_ID) << price;
        Actor->GetSession()->HandleAuctionPlaceBid(pkt);
    }

    void SendRemoveItem()
    {
        WorldPacket pkt(CMSG_AUCTION_REMOVE_ITEM, 8 + 4);
        pkt << Auctioneer->GetGUID() << uint32(TEST_AUCTION_ID);
        Actor->GetSession()->HandleAuctionRemoveItem(pkt);
    }

    // One stack, start bid 10000 copper, no buyout, 12 hours.
    void SendSellItem(Item* item, uint32 count)
    {
        WorldPacket pkt(CMSG_AUCTION_SELL_ITEM, 8 + 4 + 8 + 4 + 4 + 4 + 4);
        pkt << Auctioneer->GetGUID() << uint32(1) << item->GetGUID() << count;
        pkt << uint32(10000) << uint32(0) << uint32(12 * 60);
        Actor->GetSession()->HandleAuctionSellItem(pkt);
    }

    TestPlayer* Actor = nullptr;
    TestCreature* Auctioneer = nullptr;

private:
    ItemTemplate _itemTemplate{};
    ItemTemplate _bagTemplate{};
    ItemTemplate _armorTemplate{};
    AuctionHouseEntry* _houseEntry = nullptr;
    size_t _oldTemplateSize = 0;
    std::vector<Item*> _auctionItems;
};
}

// A bid accepted carries the auction's new minimum increment: the client stores it in the browse row and suggests
// bid + increment as the next bid, which must be what HandleAuctionPlaceBid accepts (bid + 5%).
// cppcheck-suppress syntaxError
TEST_F(AuctionCommandResultTest, BidAcceptedCarriesMinIncrement)
{
    AuctionEntry auction = MakeAuction(9001, 10500, ObjectGuid::Create<HighGuid::Player>(1));
    session->SendAuctionCommandResult(&auction, AUCTION_PLACE_BID, ERR_AUCTION_OK);

    WorldPacket& packet = Result(9001, AUCTION_PLACE_BID, ERR_AUCTION_OK);
    EXPECT_EQ(packet.read<uint32>(), 525u);
    EXPECT_EQ(packet.rpos(), packet.size());
}

// Below 20 copper 5% rounds to 0: the server still needs 1 copper more, and so does the client.
TEST_F(AuctionCommandResultTest, SmallBidMinIncrementIsOneCopper)
{
    AuctionEntry auction = MakeAuction(9002, 10, ObjectGuid::Create<HighGuid::Player>(1));
    session->SendAuctionCommandResult(&auction, AUCTION_PLACE_BID, ERR_AUCTION_OK);

    WorldPacket& packet = Result(9002, AUCTION_PLACE_BID, ERR_AUCTION_OK);
    EXPECT_EQ(packet.read<uint32>(), 1u);
    EXPECT_EQ(packet.rpos(), packet.size());
}

// The client reads nothing after a sell or cancel accepted.
TEST_F(AuctionCommandResultTest, SellAcceptedHasNoMinIncrement)
{
    AuctionEntry auction = MakeAuction(9003, 0, ObjectGuid::Empty);
    session->SendAuctionCommandResult(&auction, AUCTION_SELL_ITEM, ERR_AUCTION_OK);

    WorldPacket& packet = Result(9003, AUCTION_SELL_ITEM, ERR_AUCTION_OK);
    EXPECT_EQ(packet.rpos(), packet.size());
}

TEST_F(AuctionCommandResultTest, CancelAcceptedHasNoMinIncrement)
{
    AuctionEntry auction = MakeAuction(9004, 12000, ObjectGuid::Create<HighGuid::Player>(1));
    session->SendAuctionCommandResult(&auction, AUCTION_CANCEL, ERR_AUCTION_OK);

    WorldPacket& packet = Result(9004, AUCTION_CANCEL, ERR_AUCTION_OK);
    EXPECT_EQ(packet.rpos(), packet.size());
}

// Errors without an auction send id 0 and nothing else.
TEST_F(AuctionCommandResultTest, ErrorWithoutAuctionSendsIdZero)
{
    session->SendAuctionCommandResult(nullptr, AUCTION_PLACE_BID, ERR_AUCTION_ITEM_NOT_FOUND);

    WorldPacket& packet = Result(0, AUCTION_PLACE_BID, ERR_AUCTION_ITEM_NOT_FOUND);
    EXPECT_EQ(packet.rpos(), packet.size());
}

// The client reads a uint32 inventory error after ERR_AUCTION_INVENTORY.
TEST_F(AuctionCommandResultTest, InventoryErrorCarriesBagResult)
{
    session->SendAuctionCommandResult(nullptr, AUCTION_SELL_ITEM, ERR_AUCTION_INVENTORY, EQUIP_ERR_ITEM_NOT_FOUND);

    WorldPacket& packet = Result(0, AUCTION_SELL_ITEM, ERR_AUCTION_INVENTORY);
    EXPECT_EQ(packet.read<uint32>(), uint32(EQUIP_ERR_ITEM_NOT_FOUND));
    EXPECT_EQ(packet.rpos(), packet.size());
}

// The client reads the high bidder, the bid and the min increment after ERR_AUCTION_HIGHER_BID.
TEST_F(AuctionCommandResultTest, HigherBidCarriesBidderBidAndMinIncrement)
{
    ObjectGuid const bidder = ObjectGuid::Create<HighGuid::Player>(42);
    AuctionEntry auction = MakeAuction(9005, 20000, bidder);
    session->SendAuctionCommandResult(&auction, AUCTION_PLACE_BID, ERR_AUCTION_HIGHER_BID);

    WorldPacket& packet = Result(9005, AUCTION_PLACE_BID, ERR_AUCTION_HIGHER_BID);
    EXPECT_EQ(packet.read<uint64>(), bidder.GetRawValue());
    EXPECT_EQ(packet.read<uint32>(), 20000u);
    EXPECT_EQ(packet.read<uint32>(), 1000u);
    EXPECT_EQ(packet.rpos(), packet.size());
}

// Someone else outbid the auction since the client's last search: the client only knows the old bid, so it offers
// old bid + increment. The reply carries the new bidder, bid and increment, which the client copies into its row.
TEST_F(AuctionHandlerResultsTest, BidAtOrBelowCurrentBidGetsHigherBid)
{
    ObjectGuid const owner = ObjectGuid::Create<HighGuid::Player>(9602);
    ObjectGuid const bidder = ObjectGuid::Create<HighGuid::Player>(9603);
    ListAuction(owner, 20000, bidder);
    Actor->SetMoney(100000);

    SendPlaceBid(15000);

    WorldPacket& packet = Result(TEST_AUCTION_ID, AUCTION_PLACE_BID, ERR_AUCTION_HIGHER_BID);
    EXPECT_EQ(packet.read<uint64>(), bidder.GetRawValue());
    EXPECT_EQ(packet.read<uint32>(), 20000u);
    EXPECT_EQ(packet.read<uint32>(), 1000u);
    EXPECT_EQ(packet.rpos(), packet.size());
    EXPECT_EQ(House()->GetAuction(TEST_AUCTION_ID)->bidder, bidder);
    EXPECT_EQ(Actor->GetMoney(), 100000u);
}

TEST_F(AuctionHandlerResultsTest, BidEqualToCurrentBidGetsHigherBid)
{
    ObjectGuid const bidder = ObjectGuid::Create<HighGuid::Player>(9603);
    ListAuction(ObjectGuid::Create<HighGuid::Player>(9602), 20000, bidder);
    Actor->SetMoney(100000);

    SendPlaceBid(20000);

    WorldPacket& packet = Result(TEST_AUCTION_ID, AUCTION_PLACE_BID, ERR_AUCTION_HIGHER_BID);
    EXPECT_EQ(packet.read<uint64>(), bidder.GetRawValue());
    EXPECT_EQ(packet.read<uint32>(), 20000u);
    EXPECT_EQ(packet.read<uint32>(), 1000u);
    EXPECT_EQ(packet.rpos(), packet.size());
}

// Above the current bid but below bid + 5%: the client's own check shows "Your bid increment is too small" for this.
TEST_F(AuctionHandlerResultsTest, BidBelowIncrementGetsBidIncrement)
{
    ObjectGuid const bidder = ObjectGuid::Create<HighGuid::Player>(9603);
    ListAuction(ObjectGuid::Create<HighGuid::Player>(9602), 20000, bidder);
    Actor->SetMoney(100000);

    SendPlaceBid(20500);

    WorldPacket& packet = Result(TEST_AUCTION_ID, AUCTION_PLACE_BID, ERR_AUCTION_BID_INCREMENT);
    EXPECT_EQ(packet.rpos(), packet.size());
    EXPECT_EQ(House()->GetAuction(TEST_AUCTION_ID)->bid, 20000u);
}

// Below the start bid only a crafted packet gets here (the start bid never changes): no reply.
TEST_F(AuctionHandlerResultsTest, BidBelowStartBidIsIgnored)
{
    ListAuction(ObjectGuid::Create<HighGuid::Player>(9602), 0, ObjectGuid::Empty);
    Actor->SetMoney(100000);

    SendPlaceBid(9000);

    EXPECT_TRUE(AuctionResultCapture::Sent.empty());
}

// The high bidder raising their own bid pays only the difference, and so is only refused below the difference.
TEST_F(AuctionHandlerResultsTest, HighBidderRaiseWithoutTheDifferenceGetsNotEnoughMoney)
{
    ListAuction(ObjectGuid::Create<HighGuid::Player>(9602), 20000, Actor->GetGUID());
    Actor->SetMoney(500);

    SendPlaceBid(21000);

    WorldPacket& packet = Result(TEST_AUCTION_ID, AUCTION_PLACE_BID, ERR_AUCTION_NOT_ENOUGHT_MONEY);
    EXPECT_EQ(packet.rpos(), packet.size());
    EXPECT_EQ(Actor->GetMoney(), 500u);
}

// A soulbound item: ERR_AUCTION_INVENTORY with the inventory error the client shows ("You can't trade a soulbound
// item."), not "Internal auction error.".
TEST_F(AuctionHandlerResultsTest, SellSoulboundItemGetsCannotTradeThat)
{
    Item* item = AddItemToBackpack(1);
    ASSERT_NE(item, nullptr);
    item->SetBinding(true);

    SendSellItem(item, 1);

    WorldPacket& packet = Result(0, AUCTION_SELL_ITEM, ERR_AUCTION_INVENTORY);
    EXPECT_EQ(packet.read<uint32>(), uint32(EQUIP_ERR_CANNOT_TRADE_THAT));
    EXPECT_EQ(packet.rpos(), packet.size());
    EXPECT_EQ(Actor->GetItemByGuid(item->GetGUID()), item);
}

TEST_F(AuctionHandlerResultsTest, SellMoreThanTheStackGetsTriedToSplitMoreThanCount)
{
    Item* item = AddItemToBackpack(5);
    ASSERT_NE(item, nullptr);

    SendSellItem(item, 10);

    WorldPacket& packet = Result(0, AUCTION_SELL_ITEM, ERR_AUCTION_INVENTORY);
    EXPECT_EQ(packet.read<uint32>(), uint32(EQUIP_ERR_TRIED_TO_SPLIT_MORE_THAN_COUNT));
    EXPECT_EQ(packet.rpos(), packet.size());
    EXPECT_EQ(item->GetCount(), 5u);
}

// A bank item can be put up for auction only while a banker is in range.
TEST_F(AuctionHandlerResultsTest, SellBankItemWithoutBankerGetsItemNotFound)
{
    Item* item = AddItemToBackpack(1);
    ASSERT_NE(item, nullptr);
    Actor->SwapItem(item->GetPos(), uint16((INVENTORY_SLOT_BAG_0 << 8) | BANK_SLOT_ITEM_START));
    ASSERT_EQ(Actor->GetItemByPos(INVENTORY_SLOT_BAG_0, BANK_SLOT_ITEM_START), item);
    AuctionResultCapture::Sent.clear();

    SendSellItem(item, 1);

    WorldPacket& packet = Result(0, AUCTION_SELL_ITEM, ERR_AUCTION_ITEM_NOT_FOUND);
    EXPECT_EQ(packet.rpos(), packet.size());
    EXPECT_EQ(Actor->GetItemByPos(INVENTORY_SLOT_BAG_0, BANK_SLOT_ITEM_START), item);
}

// The client lets the owner cancel with 5% of the bid; the server charges the house cut (15% at a neutral house).
// Short of the cut, the owner gets "You don't have enough money." and the auction stays listed.
TEST_F(AuctionHandlerResultsTest, CancelWithoutTheCutGetsNotEnoughMoney)
{
    ListAuction(Actor->GetGUID(), 10000, ObjectGuid::Create<HighGuid::Player>(9603));
    Actor->SetMoney(1000);

    SendRemoveItem();

    WorldPacket& packet = Result(TEST_AUCTION_ID, AUCTION_CANCEL, ERR_AUCTION_NOT_ENOUGHT_MONEY);
    EXPECT_EQ(packet.rpos(), packet.size());
    EXPECT_NE(House()->GetAuction(TEST_AUCTION_ID), nullptr);
    EXPECT_EQ(Actor->GetMoney(), 1000u);
}

TEST_F(AuctionHandlerResultsTest, SellEquippedEmptyBagGetsCantTradeEquipBags)
{
    ItemPosCountVec dest;
    ASSERT_EQ(Actor->CanStoreNewItem(
                  INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_BAG_START, dest, TEST_AUCTION_BAG_ENTRY, 1),
              EQUIP_ERR_OK);

    Item* bag = Actor->StoreNewItem(dest, TEST_AUCTION_BAG_ENTRY, true);
    ASSERT_NE(bag, nullptr);
    ASSERT_TRUE(bag->IsBag());
    ASSERT_TRUE(Player::IsBagPos(bag->GetPos()));
    ASSERT_FALSE(bag->IsNotEmptyBag());

    SendSellItem(bag, 1);

    WorldPacket& packet = Result(0, AUCTION_SELL_ITEM, ERR_AUCTION_INVENTORY);
    EXPECT_EQ(packet.read<uint32>(), uint32(EQUIP_ERR_CANT_TRADE_EQUIP_BAGS));
    EXPECT_EQ(packet.rpos(), packet.size());
    EXPECT_EQ(Actor->GetItemByPos(INVENTORY_SLOT_BAG_0, INVENTORY_SLOT_BAG_START), bag);
}

TEST_F(AuctionHandlerResultsTest, SellEquippedItemInCombatGetsNotInCombat)
{
    Item* armor = Item::CreateItem(TEST_AUCTION_ARMOR_ENTRY, 1, Actor);
    ASSERT_NE(armor, nullptr);
    Actor->EquipItem(uint16((INVENTORY_SLOT_BAG_0 << 8) | EQUIPMENT_SLOT_CHEST), armor, true);
    ASSERT_EQ(Actor->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_CHEST), armor);

    Actor->SetUnitFlag(UNIT_FLAG_IN_COMBAT);
    SendSellItem(armor, 1);
    Actor->RemoveUnitFlag(UNIT_FLAG_IN_COMBAT);

    WorldPacket& packet = Result(0, AUCTION_SELL_ITEM, ERR_AUCTION_INVENTORY);
    EXPECT_EQ(packet.read<uint32>(), uint32(EQUIP_ERR_NOT_IN_COMBAT));
    EXPECT_EQ(packet.rpos(), packet.size());
    EXPECT_EQ(Actor->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_CHEST), armor);
}
