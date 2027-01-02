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

#include "AuctionHouseMgr.h"
#include "AuctionHouseSearcher.h"
#include "GameTime.h"
#include "Item.h"
#include "ItemTemplate.h"
#include "MPSCQueue.h"
#include "ObjectGuid.h"
#include "PCQueue.h"
#include "SharedDefines.h"
#include "WorldPacket.h"
#include "gtest/gtest.h"
#include <algorithm>
#include <chrono>
#include <cstring>
#include <ctime>
#include <memory>
#include <string>
#include <thread>
#include <utility>
#include <vector>

namespace
{
struct ParsedAuctionPacket
{
    uint32 count{ 0 };
    uint32 totalCount{ 0 };
    std::vector<uint32> auctionIds;
};

ParsedAuctionPacket ParseAuctionListPacket(WorldPacket& packet)
{
    ParsedAuctionPacket parsed;
    packet.rpos(0);
    packet >> parsed.count;
    parsed.auctionIds.reserve(parsed.count);

    for (uint32 i = 0; i < parsed.count; ++i)
    {
        uint32 id = 0;
        packet >> id;
        parsed.auctionIds.push_back(id);

        uint32 itemEntry = 0;
        packet >> itemEntry;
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

    uint32 delay = 0;
    packet >> parsed.totalCount >> delay;
    return parsed;
}

AuctionSortInfo MakeSortInfo(AuctionSortOrder order, bool isDesc)
{
    AuctionSortInfo info;
    info.sortOrder = order;
    info.isDesc = isDesc;
    return info;
}

ItemTemplate MakeItemTemplate(uint32 id, uint32 itemClass, uint32 subClass, uint32 invType, uint32 quality,
    uint32 requiredLevel)
{
    ItemTemplate proto{};
    proto.ItemId = id;
    proto.Class = itemClass;
    proto.SubClass = subClass;
    proto.InventoryType = invType;
    proto.Quality = quality;
    proto.RequiredLevel = requiredLevel;
    proto.AllowableClass = -1;
    proto.AllowableRace = -1;
    return proto;
}

std::shared_ptr<SearchableAuctionEntry> MakeSearchableEntry(uint32 id, ObjectGuid bidder, uint32 startBid, uint32 bid,
    uint32 buyout, time_t expireTime, ItemTemplate const* proto, std::wstring const& lowerName, uint32 stackCount = 1)
{
    auto entry = std::make_shared<SearchableAuctionEntry>();
    entry->Id = id;
    entry->ownerGuid = ObjectGuid::Create<HighGuid::Player>(1);
    entry->ownerName = "Seller";
    entry->buyout = buyout;
    entry->expire_time = expireTime;
    entry->startbid = startBid;
    entry->bid = bid;
    entry->bidderGuid = bidder;
    entry->listFaction = AuctionHouseFaction::Alliance;
    entry->item.entry = proto->ItemId;
    std::memset(entry->item.enchants, 0, sizeof(entry->item.enchants));
    entry->item.randomPropertyId = 0;
    entry->item.suffixFactor = 0;
    entry->item.count = stackCount;
    entry->item.spellCharges = 0;
    entry->item.itemTemplate = proto;
    entry->item.itemName[LOCALE_enUS] = lowerName;
    return entry;
}

AuctionSearcherResponse* WaitForResponse(MPSCQueue<AuctionSearcherResponse>& responseQueue)
{
    AuctionSearcherResponse* response = nullptr;
    auto const deadline = std::chrono::steady_clock::now() + std::chrono::seconds(5);
    while (!responseQueue.Dequeue(response))
    {
        if (std::chrono::steady_clock::now() >= deadline)
            return nullptr;

        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }

    return response;
}

AuctionHouseSearchInfo MakeSearchInfo(AuctionSortOrderVector sorting)
{
    AuctionHouseSearchInfo info;
    info.listfrom = 0;
    info.levelmin = 0;
    info.levelmax = 0;
    info.usable = false;
    info.inventoryType = 0xffffffff;
    info.itemClass = 0xffffffff;
    info.itemSubClass = 0xffffffff;
    info.quality = 0xffffffff;
    info.getAll = false;
    info.sorting = std::move(sorting);
    return info;
}

AuctionHousePlayerInfo MakePlayerInfo(ObjectGuid guid)
{
    AuctionHousePlayerInfo info;
    info.playerGuid = guid;
    info.faction = 0;
    info.loc_idx = LOCALE_enUS;
    info.locdbc_idx = LOCALE_enUS;
    return info;
}

struct ScopedAuctionWorker
{
    ScopedAuctionWorker(ProducerConsumerQueue<AuctionSearcherRequest*>& queue, AuctionHouseWorkerThread& worker)
        : _queue(queue), _worker(worker) { }

    ~ScopedAuctionWorker()
    {
        _queue.Cancel();
        _worker.Stop();
    }

private:
    ProducerConsumerQueue<AuctionSearcherRequest*>& _queue;
    AuctionHouseWorkerThread& _worker;
};
} // namespace

TEST(AuctionHouseSearchOrderTest, DefaultBrowseSortOrdersBuyoutNoBuyoutBidAndTimeLeft)
{
    GameTime::UpdateGameTimers();
    time_t const now = GameTime::GetGameTime().count();

    ItemTemplate const proto = MakeItemTemplate(1, ITEM_CLASS_TRADE_GOODS, 0, INVTYPE_NON_EQUIP,
        ITEM_QUALITY_NORMAL, 1);

    ProducerConsumerQueue<AuctionSearcherRequest*> requestQueue;
    MPSCQueue<AuctionSearcherResponse> responseQueue;
    AuctionHouseWorkerThread worker(&requestQueue, &responseQueue, false);
    ScopedAuctionWorker guard(requestQueue, worker);

    // Same item with more than 50 listings so multi-page server sorting runs
    worker.AddAuctionSearchUpdateToQueue(std::make_shared<AuctionSearchAdd>(
        MakeSearchableEntry(101, ObjectGuid::Empty, 200000, 0, 260000, now + 3600, &proto, L"test cloth")));
    worker.AddAuctionSearchUpdateToQueue(std::make_shared<AuctionSearchAdd>(
        MakeSearchableEntry(102, ObjectGuid::Empty, 250000, 0, 260000, now + 1800, &proto, L"test cloth")));
    worker.AddAuctionSearchUpdateToQueue(std::make_shared<AuctionSearchAdd>(
        MakeSearchableEntry(103, ObjectGuid::Empty, 200000, 0, 260000, now + 7200, &proto, L"test cloth")));
    worker.AddAuctionSearchUpdateToQueue(std::make_shared<AuctionSearchAdd>(
        MakeSearchableEntry(104, ObjectGuid::Empty, 300100, 0, 0, now + 3600, &proto, L"test cloth")));
    worker.AddAuctionSearchUpdateToQueue(std::make_shared<AuctionSearchAdd>(
        MakeSearchableEntry(105, ObjectGuid::Empty, 4000000, 0, 5000000, now + 3600, &proto, L"test cloth")));
    worker.AddAuctionSearchUpdateToQueue(std::make_shared<AuctionSearchAdd>(
        MakeSearchableEntry(106, ObjectGuid::Empty, 100000, 400000, 0, now + 3600, &proto, L"test cloth")));

    for (uint32 id = 200; id < 250; ++id)
    {
        worker.AddAuctionSearchUpdateToQueue(std::make_shared<AuctionSearchAdd>(
            MakeSearchableEntry(id, ObjectGuid::Empty, 8000000, 0, 9000000, now + 3600, &proto, L"test cloth")));
    }

    AuctionSortOrderVector sorting;
    sorting.push_back(MakeSortInfo(AUCTION_SORT_RARITY, false));
    sorting.push_back(MakeSortInfo(AUCTION_SORT_MINLEVEL, true));
    sorting.push_back(MakeSortInfo(AUCTION_SORT_ITEM, false));
    sorting.push_back(MakeSortInfo(AUCTION_SORT_MINBIDBUY, false));
    sorting.push_back(MakeSortInfo(AUCTION_SORT_STACK, true));
    sorting.push_back(MakeSortInfo(AUCTION_SORT_BID, false));
    sorting.push_back(MakeSortInfo(AUCTION_SORT_TIMELEFT, false));

    requestQueue.Push(new AuctionSearchListRequest(AuctionHouseFaction::Alliance, MakeSearchInfo(std::move(sorting)),
        MakePlayerInfo(ObjectGuid::Create<HighGuid::Player>(99))));

    std::unique_ptr<AuctionSearcherResponse> resp(WaitForResponse(responseQueue));
    ASSERT_NE(resp, nullptr);
    ParsedAuctionPacket const parsed = ParseAuctionListPacket(resp->packet);
    ASSERT_EQ(parsed.totalCount, 56u);
    ASSERT_EQ(parsed.count, uint32(MAX_AUCTIONS_PER_PAGE));

    std::vector<uint32> const firstSix(parsed.auctionIds.begin(), parsed.auctionIds.begin() + 6);
    std::vector<uint32> const expected{ 101, 103, 102, 104, 106, 105 };
    EXPECT_EQ(firstSix, expected);
}

TEST(AuctionHouseSearchOrderTest, TimeLeftAndStackSizeMatchSortDirection)
{
    GameTime::UpdateGameTimers();
    time_t const now = GameTime::GetGameTime().count();

    ItemTemplate const proto = MakeItemTemplate(2, ITEM_CLASS_TRADE_GOODS, 0, INVTYPE_NON_EQUIP,
        ITEM_QUALITY_NORMAL, 1);

    auto shortSmall = MakeSearchableEntry(1, ObjectGuid::Empty, 100, 0, 500, now + 1800, &proto, L"item", 1);
    auto medMedium = MakeSearchableEntry(2, ObjectGuid::Empty, 100, 0, 500, now + 7200, &proto, L"item", 5);
    auto longLarge = MakeSearchableEntry(3, ObjectGuid::Empty, 100, 0, 500, now + 43200, &proto, L"item", 20);

    std::vector<SearchableAuctionEntry const*> entries{ longLarge.get(), shortSmall.get(), medMedium.get() };

    AuctionSortOrderVector timeAsc{ MakeSortInfo(AUCTION_SORT_TIMELEFT, false) };
    std::sort(entries.begin(), entries.end(), AuctionSorter(&timeAsc, LOCALE_enUS));
    EXPECT_EQ(entries[0]->Id, 1u);
    EXPECT_EQ(entries[1]->Id, 2u);
    EXPECT_EQ(entries[2]->Id, 3u);

    AuctionSortOrderVector timeDesc{ MakeSortInfo(AUCTION_SORT_TIMELEFT, true) };
    std::sort(entries.begin(), entries.end(), AuctionSorter(&timeDesc, LOCALE_enUS));
    EXPECT_EQ(entries[0]->Id, 3u);
    EXPECT_EQ(entries[1]->Id, 2u);
    EXPECT_EQ(entries[2]->Id, 1u);

    AuctionSortOrderVector stackAsc{ MakeSortInfo(AUCTION_SORT_STACK, false) };
    std::sort(entries.begin(), entries.end(), AuctionSorter(&stackAsc, LOCALE_enUS));
    EXPECT_EQ(entries[0]->Id, 1u);
    EXPECT_EQ(entries[1]->Id, 2u);
    EXPECT_EQ(entries[2]->Id, 3u);

    AuctionSortOrderVector stackDesc{ MakeSortInfo(AUCTION_SORT_STACK, true) };
    std::sort(entries.begin(), entries.end(), AuctionSorter(&stackDesc, LOCALE_enUS));
    EXPECT_EQ(entries[0]->Id, 3u);
    EXPECT_EQ(entries[1]->Id, 2u);
    EXPECT_EQ(entries[2]->Id, 1u);
}

TEST(AuctionHouseSearchOrderTest, BuyoutColumnsLevelZeroAndStatusOrder)
{
    GameTime::UpdateGameTimers();
    time_t const now = GameTime::GetGameTime().count();

    ItemTemplate const lvlZero = MakeItemTemplate(3, ITEM_CLASS_TRADE_GOODS, 0, INVTYPE_NON_EQUIP,
        ITEM_QUALITY_NORMAL, 0);
    ItemTemplate const lvlOne = MakeItemTemplate(4, ITEM_CLASS_TRADE_GOODS, 0, INVTYPE_NON_EQUIP,
        ITEM_QUALITY_NORMAL, 1);

    auto eBuyLow = MakeSearchableEntry(1, ObjectGuid::Empty, 200, 0, 300, now + 3600, &lvlZero, L"zeta");
    auto eNoBuy = MakeSearchableEntry(2, ObjectGuid::Empty, 400, 0, 0, now + 3600, &lvlOne, L"alpha");
    auto eBuyHigh = MakeSearchableEntry(3, ObjectGuid::Empty, 100, 0, 500, now + 3600, &lvlOne, L"beta");

    std::vector<SearchableAuctionEntry const*> entries{ eBuyHigh.get(), eNoBuy.get(), eBuyLow.get() };

    AuctionSortOrderVector col2{ MakeSortInfo(AUCTION_SORT_BUYOUT, false) };
    std::sort(entries.begin(), entries.end(), AuctionSorter(&col2, LOCALE_enUS));
    EXPECT_EQ(entries[0]->Id, 1u);
    EXPECT_EQ(entries[1]->Id, 2u);
    EXPECT_EQ(entries[2]->Id, 3u);

    AuctionSortOrderVector col10{ MakeSortInfo(AUCTION_SORT_BUYOUT_2, false) };
    std::sort(entries.begin(), entries.end(), AuctionSorter(&col10, LOCALE_enUS));
    EXPECT_EQ(entries[0]->Id, 2u);
    EXPECT_EQ(entries[1]->Id, 1u);
    EXPECT_EQ(entries[2]->Id, 3u);

    AuctionSortOrderVector lvlThenName{ MakeSortInfo(AUCTION_SORT_MINLEVEL, false),
        MakeSortInfo(AUCTION_SORT_ITEM, false) };
    std::sort(entries.begin(), entries.end(), AuctionSorter(&lvlThenName, LOCALE_enUS));
    EXPECT_EQ(entries[0]->Id, 2u);
    EXPECT_EQ(entries[1]->Id, 3u);
    EXPECT_EQ(entries[2]->Id, 1u);

    ObjectGuid const searcher = ObjectGuid::Create<HighGuid::Player>(5);
    ObjectGuid const otherBidder = ObjectGuid::Create<HighGuid::Player>(500);

    ProducerConsumerQueue<AuctionSearcherRequest*> requestQueue;
    MPSCQueue<AuctionSearcherResponse> responseQueue;
    AuctionHouseWorkerThread worker(&requestQueue, &responseQueue, false);
    ScopedAuctionWorker guard(requestQueue, worker);

    worker.AddAuctionSearchUpdateToQueue(std::make_shared<AuctionSearchAdd>(
        MakeSearchableEntry(2, searcher, 100, 100, 500, now + 3600, &lvlOne, L"item")));
    worker.AddAuctionSearchUpdateToQueue(std::make_shared<AuctionSearchAdd>(
        MakeSearchableEntry(1, otherBidder, 100, 100, 500, now + 3600, &lvlOne, L"item")));
    worker.AddAuctionSearchUpdateToQueue(std::make_shared<AuctionSearchAdd>(
        MakeSearchableEntry(3, ObjectGuid::Empty, 100, 0, 500, now + 3600, &lvlOne, L"item")));

    for (uint32 id = 10; id < 60; ++id)
    {
        worker.AddAuctionSearchUpdateToQueue(std::make_shared<AuctionSearchAdd>(
            MakeSearchableEntry(id, ObjectGuid::Empty, 100, 0, 500, now + 3600, &lvlOne, L"item")));
    }

    AuctionSortOrderVector byStatus{ MakeSortInfo(AUCTION_SORT_UNK4, false) };
    requestQueue.Push(new AuctionSearchListRequest(AuctionHouseFaction::Alliance, MakeSearchInfo(std::move(byStatus)),
        MakePlayerInfo(searcher)));

    std::unique_ptr<AuctionSearcherResponse> resp(WaitForResponse(responseQueue));
    ASSERT_NE(resp, nullptr);
    ParsedAuctionPacket const parsed = ParseAuctionListPacket(resp->packet);
    ASSERT_GE(parsed.count, 3u);
    EXPECT_EQ(parsed.auctionIds[0], 2u);
    EXPECT_EQ(parsed.auctionIds[1], 1u);
    EXPECT_EQ(parsed.auctionIds[2], 3u);
}

TEST(AuctionHouseSearchOrderTest, MaxLevelFilterAppliesWithoutMinLevel)
{
    GameTime::UpdateGameTimers();
    time_t const now = GameTime::GetGameTime().count();

    ItemTemplate const lowItem = MakeItemTemplate(10, ITEM_CLASS_TRADE_GOODS, 0, INVTYPE_NON_EQUIP,
        ITEM_QUALITY_NORMAL, 10);
    ItemTemplate const midItem = MakeItemTemplate(11, ITEM_CLASS_TRADE_GOODS, 0, INVTYPE_NON_EQUIP,
        ITEM_QUALITY_NORMAL, 20);
    ItemTemplate const highItem = MakeItemTemplate(12, ITEM_CLASS_TRADE_GOODS, 0, INVTYPE_NON_EQUIP,
        ITEM_QUALITY_NORMAL, 70);

    ProducerConsumerQueue<AuctionSearcherRequest*> requestQueue;
    MPSCQueue<AuctionSearcherResponse> responseQueue;
    AuctionHouseWorkerThread worker(&requestQueue, &responseQueue, false);
    ScopedAuctionWorker guard(requestQueue, worker);

    worker.AddAuctionSearchUpdateToQueue(std::make_shared<AuctionSearchAdd>(
        MakeSearchableEntry(1, ObjectGuid::Empty, 100, 0, 200, now + 3600, &lowItem, L"low")));
    worker.AddAuctionSearchUpdateToQueue(std::make_shared<AuctionSearchAdd>(
        MakeSearchableEntry(2, ObjectGuid::Empty, 100, 0, 200, now + 3600, &midItem, L"mid")));
    worker.AddAuctionSearchUpdateToQueue(std::make_shared<AuctionSearchAdd>(
        MakeSearchableEntry(3, ObjectGuid::Empty, 100, 0, 200, now + 3600, &highItem, L"high")));

    AuctionHouseSearchInfo search = MakeSearchInfo({});
    search.levelmin = 0;
    search.levelmax = 20;

    requestQueue.Push(new AuctionSearchListRequest(AuctionHouseFaction::Alliance, std::move(search),
        MakePlayerInfo(ObjectGuid::Create<HighGuid::Player>(99))));

    std::unique_ptr<AuctionSearcherResponse> resp(WaitForResponse(responseQueue));
    ASSERT_NE(resp, nullptr);
    ParsedAuctionPacket const parsed = ParseAuctionListPacket(resp->packet);
    EXPECT_EQ(parsed.totalCount, 2u);
    EXPECT_EQ(parsed.count, 2u);

    std::vector<uint32> ids = parsed.auctionIds;
    std::sort(ids.begin(), ids.end());
    std::vector<uint32> const expected{ 1, 2 };
    EXPECT_EQ(ids, expected);
}

TEST(AuctionHouseSearchOrderTest, UsableFilterRejectsWrongClassRelicAndMissingReputation)
{
    ItemTemplate idol = MakeItemTemplate(20, ITEM_CLASS_ARMOR, ITEM_SUBCLASS_ARMOR_IDOL, INVTYPE_RELIC,
        ITEM_QUALITY_RARE, 60);
    idol.AllowableClass = 32767;

    ItemTemplate libram = MakeItemTemplate(21, ITEM_CLASS_ARMOR, ITEM_SUBCLASS_ARMOR_LIBRAM, INVTYPE_RELIC,
        ITEM_QUALITY_RARE, 60);
    libram.AllowableClass = 32767;

    ItemTemplate totem = MakeItemTemplate(22, ITEM_CLASS_ARMOR, ITEM_SUBCLASS_ARMOR_TOTEM, INVTYPE_RELIC,
        ITEM_QUALITY_RARE, 60);
    totem.AllowableClass = 32767;

    ItemTemplate sigil = MakeItemTemplate(23, ITEM_CLASS_ARMOR, ITEM_SUBCLASS_ARMOR_SIGIL, INVTYPE_RELIC,
        ITEM_QUALITY_RARE, 60);
    sigil.AllowableClass = 32767;

    ItemTemplate repItem = MakeItemTemplate(24, ITEM_CLASS_TRADE_GOODS, 0, INVTYPE_NON_EQUIP,
        ITEM_QUALITY_NORMAL, 45);
    repItem.RequiredReputationFaction = 1;
    repItem.RequiredReputationRank = REP_HONORED;

    AuctionHouseUsablePlayerInfo warrior;
    warrior.classMask = 1u << (CLASS_WARRIOR - 1);
    warrior.raceMask = 1u;
    warrior.level = 80;

    EXPECT_FALSE(warrior.PlayerCanUseItem(&idol));
    EXPECT_FALSE(warrior.PlayerCanUseItem(&libram));
    EXPECT_FALSE(warrior.PlayerCanUseItem(&totem));
    EXPECT_FALSE(warrior.PlayerCanUseItem(&sigil));
    EXPECT_FALSE(warrior.PlayerCanUseItem(&repItem));

    AuctionHouseUsablePlayerInfo druid;
    druid.classMask = 1u << (CLASS_DRUID - 1);
    druid.raceMask = 1u;
    druid.level = 80;

    EXPECT_TRUE(druid.PlayerCanUseItem(&idol));
    EXPECT_FALSE(druid.PlayerCanUseItem(&libram));

    AuctionHouseUsablePlayerInfo paladin;
    paladin.classMask = 1u << (CLASS_PALADIN - 1);
    paladin.raceMask = 1u;
    paladin.level = 80;

    EXPECT_TRUE(paladin.PlayerCanUseItem(&libram));
    EXPECT_FALSE(paladin.PlayerCanUseItem(&totem));

    AuctionHouseUsablePlayerInfo shaman;
    shaman.classMask = 1u << (CLASS_SHAMAN - 1);
    shaman.raceMask = 1u;
    shaman.level = 80;

    EXPECT_TRUE(shaman.PlayerCanUseItem(&totem));
    EXPECT_FALSE(shaman.PlayerCanUseItem(&sigil));

    AuctionHouseUsablePlayerInfo deathKnight;
    deathKnight.classMask = 1u << (CLASS_DEATH_KNIGHT - 1);
    deathKnight.raceMask = 1u;
    deathKnight.level = 80;

    EXPECT_TRUE(deathKnight.PlayerCanUseItem(&sigil));
    EXPECT_FALSE(deathKnight.PlayerCanUseItem(&idol));
}
