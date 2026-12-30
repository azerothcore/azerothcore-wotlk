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
#include "ItemTemplate.h"
#include "World.h"
#include "WorldConfig.h"
#include "WorldMock.h"
#include "gmock/gmock.h"
#include "gtest/gtest.h"
#include <algorithm>
#include <chrono>
#include <cstring>
#include <memory>
#include <set>
#include <string>
#include <thread>
#include <utility>
#include <vector>

namespace
{
struct ParsedAuctionPacket
{
    uint32 count{0};
    uint32 totalCount{0};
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

std::shared_ptr<SearchableAuctionEntry> MakeSearchableEntry(uint32 id, AuctionHouseFaction faction, ObjectGuid owner,
    ObjectGuid bidder, uint32 startBid, uint32 bid, uint32 buyout, time_t expireTime, ItemTemplate const* proto,
    std::wstring const& lowerName, std::string const& ownerName, uint32 stackCount = 1)
{
    auto entry = std::make_shared<SearchableAuctionEntry>();
    entry->Id = id;
    entry->ownerGuid = owner;
    entry->ownerName = ownerName;
    entry->buyout = buyout;
    entry->expire_time = expireTime;
    entry->startbid = startBid;
    entry->bid = bid;
    entry->bidderGuid = bidder;
    entry->listFaction = faction;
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

AuctionHouseSearchInfo MakeDefaultSearchInfo(uint32 listfrom, AuctionSortOrderVector sorting)
{
    AuctionHouseSearchInfo info;
    info.listfrom = listfrom;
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

struct ScopedAuctionWorkers
{
    explicit ScopedAuctionWorkers(ProducerConsumerQueue<AuctionSearcherRequest*>& queue) : _queue(queue) { }

    ~ScopedAuctionWorkers()
    {
        _queue.Cancel();
        for (AuctionHouseWorkerThread* worker : _workers)
            worker->Stop();
    }

    void Register(AuctionHouseWorkerThread& worker) { _workers.push_back(&worker); }

private:
    ProducerConsumerQueue<AuctionSearcherRequest*>& _queue;
    std::vector<AuctionHouseWorkerThread*> _workers;
};
} // namespace

class AuctionHousePerfTest : public ::testing::Test
{
protected:
    static void AddDirect(AuctionHouseObject& house, uint32 id, time_t expireTime)
    {
        auto* entry = new AuctionEntry{};
        entry->Id = id;
        entry->expire_time = expireTime;
        house._auctionsMap[id] = entry;
        house.PushExpiry(entry);
    }

    static void EraseDirect(AuctionHouseObject& house, uint32 id)
    {
        auto itr = house._auctionsMap.find(id);
        if (itr == house._auctionsMap.end())
            return;

        delete itr->second;
        house._auctionsMap.erase(itr);
        house.CompactExpiryHeapIfNeeded();
    }

    static AuctionEntry* PopNextExpired(AuctionHouseObject& house, time_t checkTime)
    {
        return house.PopNextExpiredAuction(checkTime);
    }

    static void CompactHeap(AuctionHouseObject& house) { house.CompactExpiryHeapIfNeeded(); }
    static std::size_t HeapSize(AuctionHouseObject const& house) { return house._expiryHeap.size(); }
};

TEST_F(AuctionHousePerfTest, ExpiryMinHeapOrderingLazySkipCapAndCompaction)
{
    AuctionHouseObject house;

    // Add out-of-order expirations with ties on expire_time = 200
    AddDirect(house, 50, 500);
    AddDirect(house, 12, 200);
    AddDirect(house, 5, 200);
    AddDirect(house, 20, 100);
    AddDirect(house, 30, 150);
    AddDirect(house, 40, 200);
    AddDirect(house, 60, 120);

    // Cancel id 30 before expiry (lazy skip)
    EraseDirect(house, 30);

    // Push id 60's expire_time forward into the future
    house.GetAuction(60)->expire_time = 600;

    EXPECT_TRUE(house.HasPendingExpirations(200));

    // Simulate per-tick cap of 2 across multiple ticks
    std::vector<uint32> expiredOrder;
    for (uint32 tick = 0; tick < 5; ++tick)
    {
        uint32 popped = 0;
        while (popped < 2)
        {
            AuctionEntry* next = PopNextExpired(house, 200);
            if (!next)
                break;

            expiredOrder.push_back(next->Id);
            EraseDirect(house, next->Id);
            ++popped;
        }
    }

    // Expected strict order: 20 (t=100), then ties at t=200 broken by ascending Id: 5, 12, 40.
    // 30 was lazily skipped, 60 was re-heaped to t=600, 50 remains at t=500.
    std::vector<uint32> const expected{ 20, 5, 12, 40 };
    EXPECT_EQ(expiredOrder, expected);
    EXPECT_FALSE(house.HasPendingExpirations(200));
    EXPECT_EQ(house.Getcount(), 2u);
    EXPECT_NE(house.GetAuction(50), nullptr);
    EXPECT_NE(house.GetAuction(60), nullptr);

    // At t=600, 50 (t=500) expires before 60 (t=600)
    EXPECT_TRUE(house.HasPendingExpirations(600));
    AuctionEntry* a50 = PopNextExpired(house, 600);
    ASSERT_NE(a50, nullptr);
    EXPECT_EQ(a50->Id, 50u);
    EraseDirect(house, 50);

    AuctionEntry* a60 = PopNextExpired(house, 600);
    ASSERT_NE(a60, nullptr);
    EXPECT_EQ(a60->Id, 60u);
    EraseDirect(house, 60);

    EXPECT_EQ(house.Getcount(), 0u);
    EXPECT_EQ(HeapSize(house), 0u);

    // Verify stale heap compaction bounds memory after heavy cancel churn
    for (uint32 i = 1; i <= 2500; ++i)
        AddDirect(house, i, 10000 + i);

    for (uint32 i = 1; i <= 2400; ++i)
        EraseDirect(house, i);

    CompactHeap(house);
    EXPECT_EQ(house.Getcount(), 100u);
    EXPECT_LE(HeapSize(house), house.Getcount() * 2 + 1024);
}

TEST_F(AuctionHousePerfTest, RebuildExpiryHeapPicksUpEarlierInPlaceMutationsWithPerTickCap)
{
    AuctionHouseObject house;
    house.RebuildExpiryHeap();
    EXPECT_EQ(HeapSize(house), 0u);

    constexpr uint32 totalAuctions = 600;
    constexpr uint32 mutatedCount = 550;
    constexpr time_t checkTime = 1000;

    for (uint32 id = 1; id <= totalAuctions; ++id)
        AddDirect(house, id, 4000);

    EXPECT_FALSE(house.HasPendingExpirations(checkTime));

    // Simulate a module mutating expire_time earlier directly on AuctionEntry (e.g. ahexpire)
    for (uint32 id = 1; id <= mutatedCount; ++id)
        house.GetAuction(id)->expire_time = checkTime - 100;

    EXPECT_FALSE(house.HasPendingExpirations(checkTime));

    // One-minute timer rebuilds the heap and picks up all earlier expire_time mutations
    house.RebuildExpiryHeap();
    EXPECT_EQ(HeapSize(house), totalAuctions);
    EXPECT_TRUE(house.HasPendingExpirations(checkTime));

    // Continuation ticks drain without rebuilding, preserving the 250/tick cap
    std::vector<uint32> batchCounts;
    std::vector<uint32> expiredIds;
    expiredIds.reserve(mutatedCount);

    while (house.HasPendingExpirations(checkTime))
    {
        uint32 popped = 0;
        while (popped < AuctionHouseObject::MAX_EXPIRED_AUCTIONS_PER_UPDATE)
        {
            AuctionEntry* next = PopNextExpired(house, checkTime);
            if (!next)
                break;

            expiredIds.push_back(next->Id);
            EraseDirect(house, next->Id);
            ++popped;
        }

        batchCounts.push_back(popped);
    }

    std::vector<uint32> const expectedBatches{ 250, 250, 50 };
    EXPECT_EQ(batchCounts, expectedBatches);
    ASSERT_EQ(expiredIds.size(), mutatedCount);
    for (uint32 i = 0; i < mutatedCount; ++i)
        EXPECT_EQ(expiredIds[i], i + 1);

    EXPECT_FALSE(house.HasPendingExpirations(checkTime));
    EXPECT_EQ(house.Getcount(), totalAuctions - mutatedCount);
    for (uint32 id = mutatedCount + 1; id <= totalAuctions; ++id)
    {
        AuctionEntry* remaining = house.GetAuction(id);
        ASSERT_NE(remaining, nullptr);
        EXPECT_EQ(remaining->expire_time, 4000);
    }
}

TEST(AuctionHouseSearcherPerfTest, OwnerAndBidderSecondaryIndexesStayConsistentAcrossLifecycle)
{
    GameTime::UpdateGameTimers();
    time_t const futureExpire = GameTime::GetGameTime().count() + 3600;

    ItemTemplate proto{};
    proto.ItemId = 2589;
    proto.Class = ITEM_CLASS_TRADE_GOODS;
    proto.SubClass = 0;
    proto.InventoryType = INVTYPE_NON_EQUIP;
    proto.Quality = ITEM_QUALITY_NORMAL;
    proto.RequiredLevel = 1;

    ObjectGuid const ownerA = ObjectGuid::Create<HighGuid::Player>(10);
    ObjectGuid const ownerB = ObjectGuid::Create<HighGuid::Player>(20);
    ObjectGuid const bidder1 = ObjectGuid::Create<HighGuid::Player>(30);
    ObjectGuid const bidder2 = ObjectGuid::Create<HighGuid::Player>(40);

    ProducerConsumerQueue<AuctionSearcherRequest*> requestQueue;
    MPSCQueue<AuctionSearcherResponse> responseQueue;
    AuctionHouseWorkerThread worker(&requestQueue, &responseQueue, false);
    ScopedAuctionWorkers workerGuard(requestQueue);
    workerGuard.Register(worker);

    // Add 4 auctions across Alliance & Horde
    worker.AddAuctionSearchUpdateToQueue(std::make_shared<AuctionSearchAdd>(
        MakeSearchableEntry(1, AuctionHouseFaction::Alliance, ownerA, ObjectGuid::Empty, 100, 0, 500, futureExpire,
            &proto, L"linen cloth", "OwnerA")));
    worker.AddAuctionSearchUpdateToQueue(std::make_shared<AuctionSearchAdd>(
        MakeSearchableEntry(2, AuctionHouseFaction::Alliance, ownerA, bidder1, 200, 250, 800, futureExpire,
            &proto, L"linen cloth", "OwnerA")));
    worker.AddAuctionSearchUpdateToQueue(std::make_shared<AuctionSearchAdd>(
        MakeSearchableEntry(3, AuctionHouseFaction::Alliance, ownerB, ObjectGuid::Empty, 300, 0, 900, futureExpire,
            &proto, L"linen cloth", "OwnerB")));
    worker.AddAuctionSearchUpdateToQueue(std::make_shared<AuctionSearchAdd>(
        MakeSearchableEntry(4, AuctionHouseFaction::Horde, ownerA, bidder1, 100, 150, 400, futureExpire,
            &proto, L"linen cloth", "OwnerA")));

    // OwnerA has {1, 2} on Alliance and {4} on Horde
    requestQueue.Push(new AuctionSearchOwnerListRequest(AuctionHouseFaction::Alliance, ownerA));
    std::unique_ptr<AuctionSearcherResponse> resp(WaitForResponse(responseQueue));
    ASSERT_NE(resp, nullptr);
    ParsedAuctionPacket parsed = ParseAuctionListPacket(resp->packet);
    EXPECT_EQ(parsed.count, 2u);
    EXPECT_EQ(parsed.totalCount, 2u);
    EXPECT_EQ((std::set<uint32>(parsed.auctionIds.begin(), parsed.auctionIds.end())), (std::set<uint32>{ 1, 2 }));

    // Bidder1 bids on auction 1, then Bidder2 outbids Bidder1 on auction 2
    worker.AddAuctionSearchUpdateToQueue(
        std::make_shared<AuctionSearchUpdateBid>(1, AuctionHouseFaction::Alliance, 150, bidder1));
    worker.AddAuctionSearchUpdateToQueue(
        std::make_shared<AuctionSearchUpdateBid>(2, AuctionHouseFaction::Alliance, 350, bidder2));

    // Bidder1 on Alliance: active bid {1}, plus outbiddedAuctionIds {2}
    requestQueue.Push(new AuctionSearchBidderListRequest(AuctionHouseFaction::Alliance, { 2 }, bidder1));
    resp.reset(WaitForResponse(responseQueue));
    ASSERT_NE(resp, nullptr);
    parsed = ParseAuctionListPacket(resp->packet);
    EXPECT_EQ(parsed.count, 2u);
    EXPECT_EQ((std::set<uint32>(parsed.auctionIds.begin(), parsed.auctionIds.end())), (std::set<uint32>{ 1, 2 }));

    // Bidder2 on Alliance: active bid {2}
    requestQueue.Push(new AuctionSearchBidderListRequest(AuctionHouseFaction::Alliance, {}, bidder2));
    resp.reset(WaitForResponse(responseQueue));
    ASSERT_NE(resp, nullptr);
    parsed = ParseAuctionListPacket(resp->packet);
    EXPECT_EQ(parsed.count, 1u);
    EXPECT_EQ(parsed.auctionIds, (std::vector<uint32>{ 2 }));

    // Remove auction 2 (buyout/cancel/expire): OwnerA should have {1}, Bidder2 should have {}
    worker.AddAuctionSearchUpdateToQueue(std::make_shared<AuctionSearchRemove>(2, AuctionHouseFaction::Alliance));

    requestQueue.Push(new AuctionSearchOwnerListRequest(AuctionHouseFaction::Alliance, ownerA));
    resp.reset(WaitForResponse(responseQueue));
    ASSERT_NE(resp, nullptr);
    parsed = ParseAuctionListPacket(resp->packet);
    EXPECT_EQ(parsed.count, 1u);
    EXPECT_EQ(parsed.auctionIds, (std::vector<uint32>{ 1 }));

    requestQueue.Push(new AuctionSearchBidderListRequest(AuctionHouseFaction::Alliance, {}, bidder2));
    resp.reset(WaitForResponse(responseQueue));
    ASSERT_NE(resp, nullptr);
    parsed = ParseAuctionListPacket(resp->packet);
    EXPECT_EQ(parsed.count, 0u);
    EXPECT_EQ(parsed.totalCount, 0u);
}

TEST(AuctionHouseSearcherPerfTest, PagedBrowseSortingMatchesFullSortAcrossAllPagesAndTies)
{
    GameTime::UpdateGameTimers();
    time_t const now = GameTime::GetGameTime().count();

    ItemTemplate proto{};
    proto.ItemId = 4306;
    proto.Class = ITEM_CLASS_TRADE_GOODS;
    proto.SubClass = 0;
    proto.InventoryType = INVTYPE_NON_EQUIP;
    proto.Quality = ITEM_QUALITY_UNCOMMON;
    proto.RequiredLevel = 40;

    constexpr uint32 TOTAL_AUCTIONS = 600;
    ProducerConsumerQueue<AuctionSearcherRequest*> requestQueue;
    MPSCQueue<AuctionSearcherResponse> responseQueue;
    AuctionHouseWorkerThread worker(&requestQueue, &responseQueue, false);
    ScopedAuctionWorkers workerGuard(requestQueue);
    workerGuard.Register(worker);

    std::vector<std::shared_ptr<SearchableAuctionEntry>> allEntries;
    allEntries.reserve(TOTAL_AUCTIONS);

    for (uint32 i = 1; i <= TOTAL_AUCTIONS; ++i)
    {
        // Deliberately introduce many ties on buyout and bid to exercise tie-breaking across pages
        uint32 const buyout = ((i * 37) % 25) * 100;
        uint32 const bid = ((i * 13) % 10) * 50;
        uint32 const startBid = 50;
        time_t const expire = now + 3600 + ((i * 19) % 12) * 60;
        auto entry = MakeSearchableEntry(i, AuctionHouseFaction::Neutral,
            ObjectGuid::Create<HighGuid::Player>(1 + (i % 15)), ObjectGuid::Empty, startBid, bid, buyout, expire,
            &proto, L"silk cloth", "Seller" + std::to_string(i % 7), 1 + (i % 20));
        allEntries.push_back(entry);
        worker.AddAuctionSearchUpdateToQueue(std::make_shared<AuctionSearchAdd>(entry));
    }

    AuctionSortOrderVector sorting;
    AuctionSortInfo primary;
    primary.sortOrder = AUCTION_SORT_MINBIDBUY;
    primary.isDesc = true;
    sorting.push_back(primary);

    AuctionSortInfo secondary;
    secondary.sortOrder = AUCTION_SORT_STACK;
    secondary.isDesc = false;
    sorting.push_back(secondary);

    // Reference full std::sort with AuctionSorter
    SortableAuctionEntriesList reference;
    reference.reserve(allEntries.size());
    for (auto const& entry : allEntries)
        reference.push_back(entry.get());

    AuctionSorter refSorter(&sorting, LOCALE_enUS);
    std::sort(reference.begin(), reference.end(), refSorter);

    ObjectGuid const searcher = ObjectGuid::Create<HighGuid::Player>(999);

    // Test partial_sort pages (0, 150), deep nth_element+sort pages (300, 550), partial last page (575),
    // exact end (600), out-of-range (9999), and uint32 overflow boundary (0xFFFFFFF0)
    std::vector<uint32> const offsets{ 0, 50, 150, 250, 300, 550, 575, 600, 9999, 0xFFFFFFF0u };
    for (uint32 const offset : offsets)
    {
        requestQueue.Push(new AuctionSearchListRequest(AuctionHouseFaction::Neutral,
            MakeDefaultSearchInfo(offset, sorting), MakePlayerInfo(searcher)));

        std::unique_ptr<AuctionSearcherResponse> resp(WaitForResponse(responseQueue));
        ASSERT_NE(resp, nullptr);
        ParsedAuctionPacket const parsed = ParseAuctionListPacket(resp->packet);
        EXPECT_EQ(parsed.totalCount, TOTAL_AUCTIONS);

        std::vector<uint32> expectedIds;
        if (offset < TOTAL_AUCTIONS)
        {
            std::size_t const end = std::min<std::size_t>(TOTAL_AUCTIONS, std::size_t(offset) + MAX_AUCTIONS_PER_PAGE);
            for (std::size_t idx = offset; idx < end; ++idx)
                expectedIds.push_back(reference[idx]->Id);
        }

        EXPECT_EQ(parsed.count, expectedIds.size()) << "offset=" << offset;
        EXPECT_EQ(parsed.auctionIds, expectedIds) << "offset=" << offset;
    }
}

TEST(AuctionHouseSearcherPerfTest, MultiWorkerSharedEntriesBidUpdateIsSafeAndConsistent)
{
    GameTime::UpdateGameTimers();
    time_t const futureExpire = GameTime::GetGameTime().count() + 3600;

    ItemTemplate proto{};
    proto.ItemId = 3820;
    proto.Class = ITEM_CLASS_TRADE_GOODS;
    proto.InventoryType = INVTYPE_NON_EQUIP;
    proto.Quality = ITEM_QUALITY_NORMAL;
    proto.RequiredLevel = 1;

    ObjectGuid const owner = ObjectGuid::Create<HighGuid::Player>(1);
    ObjectGuid const bidderA = ObjectGuid::Create<HighGuid::Player>(2);
    ObjectGuid const bidderB = ObjectGuid::Create<HighGuid::Player>(3);

    ProducerConsumerQueue<AuctionSearcherRequest*> requestQueue;
    MPSCQueue<AuctionSearcherResponse> responseQueue;
    AuctionHouseWorkerThread worker1(&requestQueue, &responseQueue, true);
    AuctionHouseWorkerThread worker2(&requestQueue, &responseQueue, true);
    ScopedAuctionWorkers workerGuard(requestQueue);
    workerGuard.Register(worker1);
    workerGuard.Register(worker2);

    auto sharedEntry = MakeSearchableEntry(77, AuctionHouseFaction::Alliance, owner, bidderA, 100, 100, 500,
        futureExpire, &proto, L"stranglekelp", "Owner");
    auto addMsg = std::make_shared<AuctionSearchAdd>(sharedEntry);
    worker1.AddAuctionSearchUpdateToQueue(addMsg);
    worker2.AddAuctionSearchUpdateToQueue(addMsg);

    auto bidMsg = std::make_shared<AuctionSearchUpdateBid>(77, AuctionHouseFaction::Alliance, 200, bidderB);
    worker1.AddAuctionSearchUpdateToQueue(bidMsg);
    worker2.AddAuctionSearchUpdateToQueue(bidMsg);

    // Query both old and new bidders multiple times to hit both workers
    for (int i = 0; i < 6; ++i)
    {
        requestQueue.Push(new AuctionSearchBidderListRequest(AuctionHouseFaction::Alliance, {}, bidderB));
        std::unique_ptr<AuctionSearcherResponse> resp(WaitForResponse(responseQueue));
        ASSERT_NE(resp, nullptr);
        ParsedAuctionPacket const parsed = ParseAuctionListPacket(resp->packet);
        EXPECT_EQ(parsed.auctionIds, (std::vector<uint32>{ 77 }));

        requestQueue.Push(new AuctionSearchBidderListRequest(AuctionHouseFaction::Alliance, {}, bidderA));
        resp.reset(WaitForResponse(responseQueue));
        ASSERT_NE(resp, nullptr);
        ParsedAuctionPacket const parsedOld = ParseAuctionListPacket(resp->packet);
        EXPECT_EQ(parsedOld.count, 0u);
    }
}

namespace
{
class ScopedAuctionWorldMock
{
public:
    explicit ScopedAuctionWorldMock(uint32 workerThreads)
    {
        _originalWorld = sWorld.release();
        _worldMock = new ::testing::NiceMock<WorldMock>();
        sWorld.reset(_worldMock);

        ON_CALL(*_worldMock, getIntConfig(::testing::_)).WillByDefault(::testing::Return(0));
        ON_CALL(*_worldMock, getIntConfig(CONFIG_AUCTIONHOUSE_WORKERTHREADS)).WillByDefault(::testing::Return(workerThreads));
    }

    ~ScopedAuctionWorldMock()
    {
        IWorld* currentWorld = sWorld.release();
        delete currentWorld;
        sWorld.reset(_originalWorld);
    }

private:
    IWorld* _originalWorld = nullptr;
    ::testing::NiceMock<WorldMock>* _worldMock = nullptr;
};
}

TEST(AuctionHouseSearcherLimitsTest, GetAllCooldownMatchesClientWindowAndDoesNotResetOnReject)
{
    ScopedAuctionWorldMock worldGuard(0);
    AuctionHouseSearcher searcher;

    ObjectGuid const playerA = ObjectGuid::Create<HighGuid::Player>(1001);
    ObjectGuid const playerB = ObjectGuid::Create<HighGuid::Player>(1002);
    auto const t0 = std::chrono::steady_clock::now();

    EXPECT_TRUE(searcher.TryBeginGetAllQuery(playerA, t0));
    EXPECT_FALSE(searcher.TryBeginGetAllQuery(playerA, t0));
    EXPECT_FALSE(searcher.TryBeginGetAllQuery(playerA, t0 + std::chrono::minutes(10)));

    // Still rejected 1 second before the cooldown expires, and does not push out the original window.
    EXPECT_FALSE(searcher.TryBeginGetAllQuery(playerA, t0 + AuctionHouseSearcher::GETALL_COOLDOWN - std::chrono::seconds(1)));

    // Another player is independent.
    EXPECT_TRUE(searcher.TryBeginGetAllQuery(playerB, t0 + std::chrono::seconds(1)));
    EXPECT_FALSE(searcher.TryBeginGetAllQuery(playerB, t0 + std::chrono::seconds(2)));

    // Allowed once GETALL_COOLDOWN (15 min minus grace) elapses from t0, well before the client's 15:00 mark.
    EXPECT_TRUE(searcher.TryBeginGetAllQuery(playerA, t0 + AuctionHouseSearcher::GETALL_COOLDOWN));
    EXPECT_FALSE(searcher.TryBeginGetAllQuery(playerA, t0 + AuctionHouseSearcher::GETALL_COOLDOWN + std::chrono::seconds(1)));
}

TEST(AuctionHouseSearcherLimitsTest, PerPlayerInFlightCapBoundsRequestsIndependentlyByTypeAndReleases)
{
    ScopedAuctionWorldMock worldGuard(0);
    AuctionHouseSearcher searcher;

    ObjectGuid const playerA = ObjectGuid::Create<HighGuid::Player>(2001);
    ObjectGuid const playerB = ObjectGuid::Create<HighGuid::Player>(2002);

    // Queue beyond the per-type cap for LIST; excess requests must be dropped without growing count.
    for (int i = 0; i < 10; ++i)
    {
        searcher.QueueSearchRequest(new AuctionSearchListRequest(AuctionHouseFaction::Alliance,
            MakeDefaultSearchInfo(0, {}), MakePlayerInfo(playerA)));
    }

    EXPECT_EQ(searcher.GetInFlightCount(playerA, AuctionSearcherRequest::Type::LIST),
        AuctionHouseSearcher::MAX_IN_FLIGHT_REQUESTS_PER_TYPE);
    EXPECT_FALSE(searcher.HasInFlightCapacity(playerA, AuctionSearcherRequest::Type::LIST));

    // Other request types for the same player and requests for other players keep independent capacity.
    EXPECT_TRUE(searcher.HasInFlightCapacity(playerA, AuctionSearcherRequest::Type::OWNER_LIST));
    EXPECT_TRUE(searcher.HasInFlightCapacity(playerA, AuctionSearcherRequest::Type::BIDDER_LIST));
    EXPECT_TRUE(searcher.HasInFlightCapacity(playerB, AuctionSearcherRequest::Type::LIST));

    searcher.QueueSearchRequest(new AuctionSearchOwnerListRequest(AuctionHouseFaction::Alliance, playerA));
    searcher.QueueSearchRequest(new AuctionSearchBidderListRequest(AuctionHouseFaction::Alliance, {}, playerA));
    EXPECT_EQ(searcher.GetInFlightCount(playerA, AuctionSearcherRequest::Type::OWNER_LIST), 1u);
    EXPECT_EQ(searcher.GetInFlightCount(playerA, AuctionSearcherRequest::Type::BIDDER_LIST), 1u);

    // Verify with a real worker that completing responses releases in-flight counts back to 0.
    ScopedAuctionWorldMock liveWorldGuard(1);
    AuctionHouseSearcher liveSearcher;
    liveSearcher.QueueSearchRequest(new AuctionSearchOwnerListRequest(AuctionHouseFaction::Alliance, playerB));
    liveSearcher.QueueSearchRequest(new AuctionSearchBidderListRequest(AuctionHouseFaction::Alliance, {}, playerB));

    auto const deadline = std::chrono::steady_clock::now() + std::chrono::seconds(5);
    while (std::chrono::steady_clock::now() < deadline &&
        (liveSearcher.GetInFlightCount(playerB, AuctionSearcherRequest::Type::OWNER_LIST) > 0 ||
            liveSearcher.GetInFlightCount(playerB, AuctionSearcherRequest::Type::BIDDER_LIST) > 0))
    {
        liveSearcher.Update();
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }

    EXPECT_EQ(liveSearcher.GetInFlightCount(playerB, AuctionSearcherRequest::Type::OWNER_LIST), 0u);
    EXPECT_EQ(liveSearcher.GetInFlightCount(playerB, AuctionSearcherRequest::Type::BIDDER_LIST), 0u);
}

TEST(AuctionHouseSearcherLimitsTest, RequestConstructorsMovePayloadsWithoutCopying)
{
    AuctionHouseSearchInfo searchInfo = MakeDefaultSearchInfo(0, {});
    searchInfo.wsearchedname = L"this is a long auction search string that avoids small string optimization";
    wchar_t const* const originalNamePtr = searchInfo.wsearchedname.data();

    AuctionHousePlayerInfo playerInfo = MakePlayerInfo(ObjectGuid::Create<HighGuid::Player>(3001));
    AuctionHouseUsablePlayerInfo usable;
    usable.classMask = 1;
    usable.raceMask = 1;
    usable.level = 80;
    for (uint32 spell = 1; spell <= 64; ++spell)
        usable.spells.insert(spell);

    playerInfo.usablePlayerInfo = std::move(usable);
    AuctionSearchListRequest listReq(AuctionHouseFaction::Alliance, std::move(searchInfo), std::move(playerInfo));
    EXPECT_EQ(listReq.searchInfo.wsearchedname.data(), originalNamePtr);
    EXPECT_TRUE(listReq.playerInfo.usablePlayerInfo.has_value());
    EXPECT_EQ(listReq.playerInfo.usablePlayerInfo->spells.size(), 64u);

    std::vector<uint32> outbidded{ 10, 20, 30, 40, 50 };
    uint32 const* const originalVecPtr = outbidded.data();
    AuctionSearchBidderListRequest bidderReq(AuctionHouseFaction::Alliance, std::move(outbidded),
        ObjectGuid::Create<HighGuid::Player>(3001));
    EXPECT_EQ(bidderReq.outbiddedAuctionIds.data(), originalVecPtr);
    EXPECT_EQ(bidderReq.outbiddedAuctionIds.size(), 5u);
}

TEST(AuctionHouseSearcherLimitsTest, GetAllAndOwnerListResponsesExactSizeWithoutOvergrowth)
{
    GameTime::UpdateGameTimers();
    time_t const futureExpire = GameTime::GetGameTime().count() + 3600;

    ItemTemplate proto{};
    proto.ItemId = 4306;
    proto.Class = ITEM_CLASS_TRADE_GOODS;
    proto.InventoryType = INVTYPE_NON_EQUIP;
    proto.Quality = ITEM_QUALITY_NORMAL;
    proto.RequiredLevel = 1;

    ObjectGuid const owner = ObjectGuid::Create<HighGuid::Player>(4001);
    ObjectGuid const searcher = ObjectGuid::Create<HighGuid::Player>(4002);

    ProducerConsumerQueue<AuctionSearcherRequest*> requestQueue;
    MPSCQueue<AuctionSearcherResponse> responseQueue;
    AuctionHouseWorkerThread worker(&requestQueue, &responseQueue);
    ScopedAuctionWorkers workerGuard(requestQueue);
    workerGuard.Register(worker);

    constexpr uint32 AUCTION_COUNT = 250;
    for (uint32 id = 1; id <= AUCTION_COUNT; ++id)
    {
        worker.AddAuctionSearchUpdateToQueue(std::make_shared<AuctionSearchAdd>(
            MakeSearchableEntry(id, AuctionHouseFaction::Alliance, owner, ObjectGuid::Empty, 100, 0, 500,
                futureExpire, &proto, L"silk cloth", "Owner")));
    }

    AuctionHouseSearchInfo getAllSearch = MakeDefaultSearchInfo(0, {});
    getAllSearch.getAll = true;
    requestQueue.Push(new AuctionSearchListRequest(AuctionHouseFaction::Alliance,
        std::move(getAllSearch), MakePlayerInfo(searcher)));

    std::unique_ptr<AuctionSearcherResponse> getAllResp(WaitForResponse(responseQueue));
    ASSERT_NE(getAllResp, nullptr);
    EXPECT_EQ(getAllResp->requestType, AuctionSearcherRequest::Type::LIST);
    EXPECT_EQ(getAllResp->packet.size(), 12u + AUCTION_COUNT * 148u);
    EXPECT_EQ(getAllResp->packet.capacity(), 12u + AUCTION_COUNT * 148u);

    requestQueue.Push(new AuctionSearchOwnerListRequest(AuctionHouseFaction::Alliance, owner));
    std::unique_ptr<AuctionSearcherResponse> ownerResp(WaitForResponse(responseQueue));
    ASSERT_NE(ownerResp, nullptr);
    EXPECT_EQ(ownerResp->requestType, AuctionSearcherRequest::Type::OWNER_LIST);
    EXPECT_EQ(ownerResp->packet.size(), 12u + AUCTION_COUNT * 148u);
    EXPECT_EQ(ownerResp->packet.capacity(), 12u + AUCTION_COUNT * 148u);
}
