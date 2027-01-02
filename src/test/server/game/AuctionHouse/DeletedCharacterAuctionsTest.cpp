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
#include "AuctionHouseSearcher.h"
#include "CharacterDatabase.h"
#include "Common.h"
#include "DatabaseEnv.h"
#include "DatabaseEnvFwd.h"
#include "Define.h"
#include "GameTime.h"
#include "Item.h"
#include "ItemTemplate.h"
#include "Mail.h"
#include "ObjectAccessor.h"
#include "ObjectGuid.h"
#include "ObjectMgr.h"
#include "Opcodes.h"
#include "Player.h"
#include "PreparedStatement.h"
#include "SQLOperation.h"
#include "ScriptDefines/AuctionHouseScript.h"
#include "ScriptDefines/ServerScript.h"
#include "ScriptMgr.h"
#include "SharedDefines.h"
#include "Transaction.h"
#include "UpdateFields.h"
#include "WorldConfig.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include "gmock/gmock.h"
#include "gtest/gtest.h"
#include <chrono>
#include <cstddef>
#include <memory>
#include <set>
#include <string>
#include <thread>
#include <utility>
#include <variant>
#include <vector>

namespace
{
constexpr uint32 TEST_ITEM_ENTRY        = 900711;
constexpr int32  TEST_RANDOM_PROP_ID    = 1180;

constexpr uint32 TEST_AUCTION_ALLIANCE   = 900901;
constexpr uint32 TEST_AUCTION_NEUTRAL    = 900902;
constexpr uint32 TEST_AUCTION_HORDE      = 900903;
constexpr uint32 TEST_AUCTION_OTHER      = 900904;
constexpr uint32 TEST_AUCTION_OWNER_ZERO = 900905;

constexpr ObjectGuid::LowType SELLER_GUID_LOW       = 9851;
constexpr ObjectGuid::LowType BIDDER_GUID_LOW       = 9852;
constexpr ObjectGuid::LowType OTHER_SELLER_GUID_LOW = 9854;

struct InsertedMailRecord
{
    uint8 MessageType{ 0 };
    uint32 ReceiverLow{ 0 };
    std::string Subject;
    uint32 Money{ 0 };
};

struct TransactionSummary
{
    std::vector<uint32> DeletedAuctions;
    std::vector<uint32> DeletedItems;
    std::vector<InsertedMailRecord> InsertedMails;
};

class DeletedAuctionPacketCapture : public ServerScript
{
public:
    DeletedAuctionPacketCapture()
        : ServerScript("DeletedAuctionPacketCapture", { SERVERHOOK_ON_PACKET_SENT })
    {
    }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (!Active)
            return;

        uint16 const opcode = packet.GetOpcode();
        if (opcode == SMSG_AUCTION_REMOVED_NOTIFICATION)
            RemovedNotifications.emplace_back(session, packet);
        else if (opcode == SMSG_AUCTION_LIST_RESULT)
            ListResults.emplace_back(session, packet);
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new DeletedAuctionPacketCapture();
    }

    static void Clear()
    {
        RemovedNotifications.clear();
        ListResults.clear();
    }

    inline static DeletedAuctionPacketCapture* Instance = nullptr;
    inline static bool Active = false;
    inline static std::vector<std::pair<WorldSession*, WorldPacket>> RemovedNotifications;
    inline static std::vector<std::pair<WorldSession*, WorldPacket>> ListResults;
};

TransactionSummary CollectTransaction(TransactionBase const& trans)
{
    TransactionSummary summary;
    for (SQLElementData const& query : trans.GetQueriesForTest())
    {
        if (query.type != SQL_ELEMENT_PREPARED)
            continue;

        PreparedStatementBase const* stmt = std::get<PreparedStatementBase*>(query.element);
        if (!stmt)
            continue;

        auto const& params = stmt->GetParameters();
        switch (stmt->GetIndex())
        {
            case CHAR_DEL_AUCTION:
                if (!params.empty())
                    summary.DeletedAuctions.push_back(std::get<uint32>(params[0].data));

                break;
            case CHAR_DEL_ITEM_INSTANCE:
                if (!params.empty())
                    summary.DeletedItems.push_back(std::get<uint32>(params[0].data));

                break;
            case CHAR_INS_MAIL:
                if (params.size() > 11)
                {
                    InsertedMailRecord rec;
                    rec.MessageType = std::get<uint8>(params[1].data);
                    rec.ReceiverLow = std::get<uint32>(params[5].data);
                    rec.Subject = std::get<std::string>(params[6].data);
                    rec.Money = std::get<uint32>(params[11].data);
                    summary.InsertedMails.push_back(std::move(rec));
                }
                break;
            default:
                break;
        }
    }

    return summary;
}

std::set<uint32> ParseAuctionListIds(WorldPacket packet)
{
    std::set<uint32> ids;
    packet.rpos(0);
    uint32 count = 0;
    packet >> count;

    for (uint32 i = 0; i < count; ++i)
    {
        uint32 id = 0;
        uint32 itemEntry = 0;
        packet >> id >> itemEntry;
        ids.insert(id);

        for (uint8 slot = 0; slot < MAX_INSPECTED_ENCHANTMENT_SLOT; ++slot)
        {
            uint32 enchId = 0;
            uint32 enchDur = 0;
            uint32 enchCharges = 0;
            packet >> enchId >> enchDur >> enchCharges;
        }

        int32 randomProp = 0;
        uint32 suffixFactor = 0;
        uint32 stackCount = 0;
        uint32 spellCharges = 0;
        uint32 flags = 0;
        ObjectGuid ownerGuid;
        uint32 startBid = 0;
        uint32 outBid = 0;
        uint32 buyout = 0;
        uint32 timeLeft = 0;
        ObjectGuid bidderGuid;
        uint32 bid = 0;
        packet >> randomProp >> suffixFactor >> stackCount >> spellCharges >> flags >> ownerGuid >> startBid >> outBid
            >> buyout >> timeLeft >> bidderGuid >> bid;
    }

    return ids;
}
} // namespace

class DeletedCharacterAuctionsTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        GameTime::UpdateGameTimers();

        ScriptRegistry<AuctionHouseScript>::InitEnabledHooksIfNeeded(AUCTIONHOUSEHOOK_END);
        DeletedAuctionPacketCapture::EnsureRegistered();
        CharacterDatabase.InitPreparedStatementSizesForTest(MAX_CHARACTERDATABASE_STATEMENTS, 32);

        // Install a single-worker searcher so queued list requests run during the test
        _previousSearcher = sAuctionMgr->_auctionHouseSearcher;
        ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_AUCTIONHOUSE_WORKERTHREADS)).WillByDefault(Return(1));
        _testSearcher = std::make_unique<AuctionHouseSearcher>();
        sAuctionMgr->_auctionHouseSearcher = _testSearcher.get();

        _itemTemplate.ItemId = TEST_ITEM_ENTRY;
        _itemTemplate.Class = ITEM_CLASS_ARMOR;
        _itemTemplate.InventoryType = INVTYPE_WRISTS;
        _itemTemplate.Quality = ITEM_QUALITY_UNCOMMON;
        _itemTemplate.Stackable = 1;
        _itemTemplate.AllowableClass = -1;
        _itemTemplate.AllowableRace = -1;

        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        _oldTemplateSize = templates->size();
        if (templates->size() <= TEST_ITEM_ENTRY)
            templates->resize(TEST_ITEM_ENTRY + 1);

        (*templates)[TEST_ITEM_ENTRY] = &_itemTemplate;

        Seller = MakePlayer(SELLER_GUID_LOW, "DelSeller");
        Bidder = MakePlayer(BIDDER_GUID_LOW, "DelBidder");

        DeletedAuctionPacketCapture::Clear();
        DeletedAuctionPacketCapture::Active = true;
    }

    void TearDown() override
    {
        DeletedAuctionPacketCapture::Active = false;
        DeletedAuctionPacketCapture::Clear();

        for (auto const& [houseId, auctionId] : _trackedAuctions)
        {
            AuctionHouseObject* house = sAuctionMgr->GetAuctionsMapByHouseId(houseId);
            if (AuctionEntry* auction = house->GetAuction(auctionId))
                house->RemoveAuction(auction);
        }
        _trackedAuctions.clear();

        for (ObjectGuid itemGuid : _trackedItemGuids)
        {
            Item* item = sAuctionMgr->GetAItem(itemGuid);
            sAuctionMgr->RemoveAItem(itemGuid);
            delete item;
        }
        _trackedItemGuids.clear();

        sAuctionMgr->_auctionHouseSearcher = _previousSearcher;
        _previousSearcher = nullptr;
        _testSearcher.reset();

        ObjectAccessor::RemoveObject<Player>(Bidder);
        ObjectAccessor::RemoveObject<Player>(Seller);

        auto* templates = const_cast<std::vector<ItemTemplate*>*>(sObjectMgr->GetItemTemplateStoreFast());
        (*templates)[TEST_ITEM_ENTRY] = nullptr;
        templates->resize(_oldTemplateSize);

        IntegrationTestFixture::TearDown();
    }

    TestPlayer* MakePlayer(ObjectGuid::LowType guidLow, char const* name)
    {
        TestPlayer* player = CreateTestPlayer(guidLow, name);
        ObjectAccessor::AddObject<Player>(player);
        return player;
    }

    ObjectGuid ListAuction(AuctionHouseId houseId, uint32 auctionId, ObjectGuid owner, uint32 bid, ObjectGuid bidder,
        int32 randomPropertyId = 0)
    {
        Item* item = Item::CreateItem(TEST_ITEM_ENTRY, 1, nullptr);
        item->SetInt32Value(ITEM_FIELD_RANDOM_PROPERTIES_ID, randomPropertyId);
        ObjectGuid const itemGuid = item->GetGUID();
        sAuctionMgr->AddAItem(item);
        _trackedItemGuids.push_back(itemGuid);

        auto* auction = new AuctionEntry();
        auction->Id = auctionId;
        auction->houseId = houseId;
        auction->item_guid = itemGuid;
        auction->item_template = TEST_ITEM_ENTRY;
        auction->itemCount = 1;
        auction->owner = owner;
        auction->startbid = 10000;
        auction->bid = bid;
        auction->buyout = 50000;
        auction->expire_time = GameTime::GetGameTime().count() + HOUR;
        auction->bidder = bidder;
        auction->deposit = 500;
        auction->auctionHouseEntry = nullptr;

        sAuctionMgr->GetAuctionsMapByHouseId(houseId)->AddAuction(auction);
        _trackedAuctions.emplace_back(houseId, auctionId);
        return itemGuid;
    }

    std::set<uint32> QueryHouseAuctionIds(AuctionHouseFaction faction)
    {
        DeletedAuctionPacketCapture::ListResults.clear();

        AuctionHouseSearchInfo searchInfo;
        searchInfo.listfrom = 0;
        searchInfo.levelmin = 0;
        searchInfo.levelmax = 0;
        searchInfo.usable = false;
        searchInfo.inventoryType = 0xffffffff;
        searchInfo.itemClass = 0xffffffff;
        searchInfo.itemSubClass = 0xffffffff;
        searchInfo.quality = 0xffffffff;
        searchInfo.getAll = true;

        AuctionHousePlayerInfo playerInfo;
        playerInfo.playerGuid = Bidder->GetGUID();
        playerInfo.faction = 0;
        playerInfo.loc_idx = LOCALE_enUS;
        playerInfo.locdbc_idx = LOCALE_enUS;

        sAuctionMgr->GetAuctionHouseSearcher()->QueueSearchRequest(
            new AuctionSearchListRequest(faction, std::move(searchInfo), std::move(playerInfo)));

        auto const deadline = std::chrono::steady_clock::now() + std::chrono::seconds(5);
        while (DeletedAuctionPacketCapture::ListResults.empty() && std::chrono::steady_clock::now() < deadline)
        {
            sAuctionMgr->GetAuctionHouseSearcher()->Update();
            if (DeletedAuctionPacketCapture::ListResults.empty())
                std::this_thread::sleep_for(std::chrono::milliseconds(5));
        }

        if (DeletedAuctionPacketCapture::ListResults.empty())
        {
            ADD_FAILURE() << "Timed out waiting for SMSG_AUCTION_LIST_RESULT";
            return std::set<uint32>();
        }

        return ParseAuctionListIds(DeletedAuctionPacketCapture::ListResults.back().second);
    }

    TestPlayer* Seller = nullptr;
    TestPlayer* Bidder = nullptr;

private:
    AuctionHouseSearcher* _previousSearcher = nullptr;
    std::unique_ptr<AuctionHouseSearcher> _testSearcher;
    ItemTemplate _itemTemplate{};
    std::size_t _oldTemplateSize = 0;
    std::vector<std::pair<AuctionHouseId, uint32>> _trackedAuctions;
    std::vector<ObjectGuid> _trackedItemGuids;
};

// Removing a player's auctions across houses refunds an external bidder once and skips mail for unbidded and self-bid
// listings while clearing memory, the searcher, and the database transaction.
// cppcheck-suppress syntaxError
TEST_F(DeletedCharacterAuctionsTest, RemovePlayerAuctionsCancelsOwnerAuctionsAcrossHouses)
{
    ObjectGuid const itemAlliance = ListAuction(AuctionHouseId::Alliance, TEST_AUCTION_ALLIANCE, Seller->GetGUID(),
        25000, Bidder->GetGUID(), TEST_RANDOM_PROP_ID);
    ObjectGuid const itemNeutral = ListAuction(AuctionHouseId::Neutral, TEST_AUCTION_NEUTRAL, Seller->GetGUID(),
        0, ObjectGuid::Empty);
    ObjectGuid const itemHorde = ListAuction(AuctionHouseId::Horde, TEST_AUCTION_HORDE, Seller->GetGUID(),
        15000, Seller->GetGUID());

    DeletedAuctionPacketCapture::Clear();

    CharacterDatabaseTransaction trans = CharacterDatabase.BeginTransaction();
    sAuctionMgr->RemovePlayerAuctions(Seller->GetGUID(), trans);

    EXPECT_EQ(sAuctionMgr->GetAuctionsMapByHouseId(AuctionHouseId::Alliance)->GetAuction(TEST_AUCTION_ALLIANCE),
        nullptr);
    EXPECT_EQ(sAuctionMgr->GetAuctionsMapByHouseId(AuctionHouseId::Neutral)->GetAuction(TEST_AUCTION_NEUTRAL),
        nullptr);
    EXPECT_EQ(sAuctionMgr->GetAuctionsMapByHouseId(AuctionHouseId::Horde)->GetAuction(TEST_AUCTION_HORDE), nullptr);
    EXPECT_EQ(sAuctionMgr->GetAItem(itemAlliance), nullptr);
    EXPECT_EQ(sAuctionMgr->GetAItem(itemNeutral), nullptr);
    EXPECT_EQ(sAuctionMgr->GetAItem(itemHorde), nullptr);

    EXPECT_TRUE(QueryHouseAuctionIds(AuctionHouseFaction::Alliance).empty());
    EXPECT_TRUE(QueryHouseAuctionIds(AuctionHouseFaction::Neutral).empty());
    EXPECT_TRUE(QueryHouseAuctionIds(AuctionHouseFaction::Horde).empty());

    ASSERT_EQ(DeletedAuctionPacketCapture::RemovedNotifications.size(), 1u);
    EXPECT_EQ(DeletedAuctionPacketCapture::RemovedNotifications[0].first, Bidder->GetSession());
    {
        WorldPacket pkt = DeletedAuctionPacketCapture::RemovedNotifications[0].second;
        EXPECT_EQ(pkt.read<uint32>(), TEST_AUCTION_ALLIANCE);
        EXPECT_EQ(pkt.read<uint32>(), TEST_ITEM_ENTRY);
        EXPECT_EQ(pkt.read<int32>(), TEST_RANDOM_PROP_ID);
        EXPECT_EQ(pkt.rpos(), pkt.size());
    }

    std::string const expectedSubject = std::to_string(TEST_ITEM_ENTRY) + ':' + std::to_string(TEST_RANDOM_PROP_ID)
        + ':' + std::to_string(AUCTION_CANCELLED_TO_BIDDER) + ':' + std::to_string(TEST_AUCTION_ALLIANCE) + ":1";
    ASSERT_EQ(Bidder->GetMails().size(), 1u);
    EXPECT_EQ(Bidder->GetMails().front()->money, 25000u);
    EXPECT_EQ(Bidder->GetMails().front()->subject, expectedSubject);
    EXPECT_TRUE(Seller->GetMails().empty());

    TransactionSummary const tx = CollectTransaction(*trans);
    ASSERT_EQ(tx.InsertedMails.size(), 1u);
    EXPECT_EQ(tx.InsertedMails[0].MessageType, uint8(MAIL_AUCTION));
    EXPECT_EQ(tx.InsertedMails[0].ReceiverLow, BIDDER_GUID_LOW);
    EXPECT_EQ(tx.InsertedMails[0].Money, 25000u);
    EXPECT_EQ(tx.InsertedMails[0].Subject, expectedSubject);

    EXPECT_EQ(tx.DeletedAuctions.size(), 3u);
    EXPECT_EQ(std::set<uint32>(tx.DeletedAuctions.begin(), tx.DeletedAuctions.end()),
        (std::set<uint32>{ TEST_AUCTION_ALLIANCE, TEST_AUCTION_NEUTRAL, TEST_AUCTION_HORDE }));

    EXPECT_EQ(tx.DeletedItems.size(), 3u);
    EXPECT_EQ(std::set<uint32>(tx.DeletedItems.begin(), tx.DeletedItems.end()),
        (std::set<uint32>{ itemAlliance.GetCounter(), itemNeutral.GetCounter(), itemHorde.GetCounter() }));
}

// Auctions owned by other characters or by owner 0 stay intact with their bids.
// cppcheck-suppress syntaxError
TEST_F(DeletedCharacterAuctionsTest, RemovePlayerAuctionsKeepsOtherOwnersAndOwnerZeroWithBids)
{
    ObjectGuid const otherOwner = ObjectGuid::Create<HighGuid::Player>(OTHER_SELLER_GUID_LOW);
    ObjectGuid const sellerItem = ListAuction(AuctionHouseId::Alliance, TEST_AUCTION_ALLIANCE, Seller->GetGUID(),
        0, ObjectGuid::Empty);
    ObjectGuid const otherItem = ListAuction(AuctionHouseId::Neutral, TEST_AUCTION_OTHER, otherOwner,
        12000, Seller->GetGUID());
    ObjectGuid const ownerZeroItem = ListAuction(AuctionHouseId::Horde, TEST_AUCTION_OWNER_ZERO, ObjectGuid::Empty,
        8000, Bidder->GetGUID());

    DeletedAuctionPacketCapture::Clear();

    CharacterDatabaseTransaction trans = CharacterDatabase.BeginTransaction();
    sAuctionMgr->RemovePlayerAuctions(Seller->GetGUID(), trans);
    sAuctionMgr->RemovePlayerAuctions(ObjectGuid::Empty, trans);

    EXPECT_EQ(sAuctionMgr->GetAuctionsMapByHouseId(AuctionHouseId::Alliance)->GetAuction(TEST_AUCTION_ALLIANCE),
        nullptr);
    EXPECT_EQ(sAuctionMgr->GetAItem(sellerItem), nullptr);

    AuctionEntry const* otherAuction = sAuctionMgr->GetAuctionsMapByHouseId(AuctionHouseId::Neutral)->GetAuction(
        TEST_AUCTION_OTHER);
    ASSERT_NE(otherAuction, nullptr);
    EXPECT_EQ(otherAuction->bidder, Seller->GetGUID());
    EXPECT_EQ(otherAuction->bid, 12000u);
    EXPECT_NE(sAuctionMgr->GetAItem(otherItem), nullptr);

    AuctionEntry const* ownerZeroAuction = sAuctionMgr->GetAuctionsMapByHouseId(AuctionHouseId::Horde)->GetAuction(
        TEST_AUCTION_OWNER_ZERO);
    ASSERT_NE(ownerZeroAuction, nullptr);
    EXPECT_EQ(ownerZeroAuction->bidder, Bidder->GetGUID());
    EXPECT_EQ(ownerZeroAuction->bid, 8000u);
    EXPECT_NE(sAuctionMgr->GetAItem(ownerZeroItem), nullptr);

    EXPECT_TRUE(QueryHouseAuctionIds(AuctionHouseFaction::Alliance).empty());
    EXPECT_EQ(QueryHouseAuctionIds(AuctionHouseFaction::Neutral), (std::set<uint32>{ TEST_AUCTION_OTHER }));
    EXPECT_EQ(QueryHouseAuctionIds(AuctionHouseFaction::Horde), (std::set<uint32>{ TEST_AUCTION_OWNER_ZERO }));

    EXPECT_TRUE(DeletedAuctionPacketCapture::RemovedNotifications.empty());
    EXPECT_TRUE(Bidder->GetMails().empty());
    EXPECT_TRUE(Seller->GetMails().empty());

    TransactionSummary const tx = CollectTransaction(*trans);
    EXPECT_TRUE(tx.InsertedMails.empty());
    EXPECT_EQ(tx.DeletedAuctions, (std::vector<uint32>{ TEST_AUCTION_ALLIANCE }));
    EXPECT_EQ(tx.DeletedItems, (std::vector<uint32>{ sellerItem.GetCounter() }));
}
