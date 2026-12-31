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

#include "AuctionHouseSearcher.h"
#include "AuctionHouseMgr.h"
#include "CharacterCache.h"
#include "DBCStores.h"
#include "GameTime.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "World.h"
#include "WorldConfig.h"
#include <algorithm>

namespace
{
    constexpr std::size_t PARTIAL_SORT_CUTOFF = 256;
    constexpr std::size_t AUCTION_INFO_ENTRY_SIZE = 148;
    constexpr std::size_t AUCTION_LIST_HEADER_SIZE = 4 + 4 + 4;
}

AuctionHouseWorkerThread::AuctionHouseWorkerThread(
    ProducerConsumerQueue<AuctionSearcherRequest*>* requestQueue,
    MPSCQueue<AuctionSearcherResponse>* responseQueue,
    bool sharedEntries /*= false*/) :
    _requestQueue(requestQueue),
    _responseQueue(responseQueue),
    _stopped(false),
    _sharedEntries(sharedEntries)
{
    _workerThread = std::thread(&AuctionHouseWorkerThread::Run, this);
}

void AuctionHouseWorkerThread::Stop()
{
    _stopped = true;
    _workerThread.join();
}

void AuctionHouseWorkerThread::AddAuctionSearchUpdateToQueue(std::shared_ptr<AuctionSearcherUpdate> const auctionSearchUpdate)
{
    _auctionUpdatesQueue.add(auctionSearchUpdate);
}

void AuctionHouseWorkerThread::Run()
{
    while (!_stopped)
    {
        std::this_thread::sleep_for(Milliseconds(25));

        ProcessSearchUpdates();
        ProcessSearchRequests();
    }
}

void AuctionHouseWorkerThread::ProcessSearchUpdates()
{
    std::shared_ptr<AuctionSearcherUpdate> auctionSearchUpdate;
    while (_auctionUpdatesQueue.next(auctionSearchUpdate))
    {
        switch (auctionSearchUpdate->updateType)
        {
        case AuctionSearcherUpdate::Type::ADD:
        {
            std::shared_ptr<AuctionSearchAdd> const auctionAdd = std::static_pointer_cast<AuctionSearchAdd>(auctionSearchUpdate);
            SearchUpdateAdd(*auctionAdd.get());
            break;
        }
        case AuctionSearcherUpdate::Type::REMOVE:
        {
            std::shared_ptr<AuctionSearchRemove> const auctionRemove = std::static_pointer_cast<AuctionSearchRemove>(auctionSearchUpdate);
            SearchUpdateRemove(*auctionRemove.get());
            break;
        }
        case AuctionSearcherUpdate::Type::UPDATE_BID:
        {
            std::shared_ptr<AuctionSearchUpdateBid> const auctionUpdateBid = std::static_pointer_cast<AuctionSearchUpdateBid>(auctionSearchUpdate);
            SearchUpdateBid(*auctionUpdateBid.get());
            break;
        }
        default:
            break;
        }
    }
}

void AuctionHouseWorkerThread::IndexAdd(AuctionOwnerIndexMap& index, ObjectGuid guid, uint32 auctionId)
{
    if (!guid)
        return;

    index[guid].insert(auctionId);
}

void AuctionHouseWorkerThread::IndexRemove(AuctionOwnerIndexMap& index, ObjectGuid guid, uint32 auctionId)
{
    if (!guid)
        return;

    AuctionOwnerIndexMap::iterator itr = index.find(guid);
    if (itr == index.end())
        return;

    itr->second.erase(auctionId);
    if (itr->second.empty())
        index.erase(itr);
}

void AuctionHouseWorkerThread::SearchUpdateAdd(AuctionSearchAdd const& auctionAdd)
{
    uint8 const factionIdx = static_cast<uint8>(auctionAdd.listFaction);
    SearchableAuctionEntriesMap& searchableAuctionMap = _searchableAuctionMap[factionIdx];
    std::shared_ptr<SearchableAuctionEntry> const& entry = auctionAdd.searchableAuctionEntry;
    uint32 const auctionId = entry->Id;

    if (auto existing = searchableAuctionMap.find(auctionId); existing != searchableAuctionMap.end())
    {
        IndexRemove(_ownerAuctionMap[factionIdx], existing->second->ownerGuid, auctionId);
        if (auto bidderItr = _auctionBidderIndex[factionIdx].find(auctionId);
            bidderItr != _auctionBidderIndex[factionIdx].end())
        {
            IndexRemove(_bidderAuctionMap[factionIdx], bidderItr->second, auctionId);
            _auctionBidderIndex[factionIdx].erase(bidderItr);
        }
    }

    searchableAuctionMap[auctionId] = entry;
    IndexAdd(_ownerAuctionMap[factionIdx], entry->ownerGuid, auctionId);
    if (entry->bidderGuid)
    {
        IndexAdd(_bidderAuctionMap[factionIdx], entry->bidderGuid, auctionId);
        _auctionBidderIndex[factionIdx][auctionId] = entry->bidderGuid;
    }
}

void AuctionHouseWorkerThread::SearchUpdateRemove(AuctionSearchRemove const& auctionRemove)
{
    uint8 const factionIdx = static_cast<uint8>(auctionRemove.listFaction);
    SearchableAuctionEntriesMap& searchableAuctionMap = _searchableAuctionMap[factionIdx];
    SearchableAuctionEntriesMap::iterator itr = searchableAuctionMap.find(auctionRemove.auctionId);
    if (itr == searchableAuctionMap.end())
        return;

    IndexRemove(_ownerAuctionMap[factionIdx], itr->second->ownerGuid, auctionRemove.auctionId);
    if (auto bidderItr = _auctionBidderIndex[factionIdx].find(auctionRemove.auctionId);
        bidderItr != _auctionBidderIndex[factionIdx].end())
    {
        IndexRemove(_bidderAuctionMap[factionIdx], bidderItr->second, auctionRemove.auctionId);
        _auctionBidderIndex[factionIdx].erase(bidderItr);
    }

    searchableAuctionMap.erase(itr);
}

void AuctionHouseWorkerThread::SearchUpdateBid(AuctionSearchUpdateBid const& auctionUpdateBid)
{
    uint8 const factionIdx = static_cast<uint8>(auctionUpdateBid.listFaction);
    SearchableAuctionEntriesMap& searchableAuctionMap = _searchableAuctionMap[factionIdx];
    SearchableAuctionEntriesMap::iterator itr = searchableAuctionMap.find(auctionUpdateBid.auctionId);
    if (itr == searchableAuctionMap.end())
        return;

    AuctionBidderIndexMap& bidderIndex = _auctionBidderIndex[factionIdx];
    AuctionBidderIndexMap::iterator bidderItr = bidderIndex.find(auctionUpdateBid.auctionId);
    if (bidderItr != bidderIndex.end())
    {
        if (bidderItr->second != auctionUpdateBid.bidderGuid)
        {
            IndexRemove(_bidderAuctionMap[factionIdx], bidderItr->second, auctionUpdateBid.auctionId);
            if (auctionUpdateBid.bidderGuid)
            {
                bidderItr->second = auctionUpdateBid.bidderGuid;
                IndexAdd(_bidderAuctionMap[factionIdx], auctionUpdateBid.bidderGuid, auctionUpdateBid.auctionId);
            }
            else
                bidderIndex.erase(bidderItr);
        }
    }
    else if (auctionUpdateBid.bidderGuid)
    {
        bidderIndex.emplace(auctionUpdateBid.auctionId, auctionUpdateBid.bidderGuid);
        IndexAdd(_bidderAuctionMap[factionIdx], auctionUpdateBid.bidderGuid, auctionUpdateBid.auctionId);
    }

    // Copy-on-write when multiple worker threads share entries so concurrent workers never race on bid fields
    if (_sharedEntries)
        itr->second = std::make_shared<SearchableAuctionEntry>(*itr->second);

    itr->second->bid = auctionUpdateBid.bid;
    itr->second->bidderGuid = auctionUpdateBid.bidderGuid;
}

void AuctionHouseWorkerThread::ProcessSearchRequests()
{
    AuctionSearcherRequest* searchRequest;
    while (_requestQueue->Pop(searchRequest))
    {
        if (!_auctionUpdatesQueue.empty())
            ProcessSearchUpdates();

        switch (searchRequest->requestType)
        {
        case AuctionSearcherRequest::Type::LIST:
        {
            AuctionSearchListRequest const* searchListRequest = static_cast<AuctionSearchListRequest*>(searchRequest);
            SearchListRequest(*searchListRequest);
            break;
        }
        case AuctionSearcherRequest::Type::OWNER_LIST:
        {
            AuctionSearchOwnerListRequest const* searchOwnerListRequest = static_cast<AuctionSearchOwnerListRequest*>(searchRequest);
            SearchOwnerListRequest(*searchOwnerListRequest);
            break;
        }
        case AuctionSearcherRequest::Type::BIDDER_LIST:
        {
            AuctionSearchBidderListRequest const* searchBidderListRequest = static_cast<AuctionSearchBidderListRequest*>(searchRequest);
            SearchBidderListRequest(*searchBidderListRequest);
            break;
        }
        default:
            break;
        }

        delete searchRequest;
    }
}

void AuctionHouseWorkerThread::SearchListRequest(AuctionSearchListRequest const& searchListRequest)
{
    SearchableAuctionEntriesMap const& searchableAuctionMap = GetSearchableAuctionMap(searchListRequest.listFaction);
    uint32 count = 0, totalCount = 0;

    AuctionSearcherResponse* searchResponse = new AuctionSearcherResponse();
    searchResponse->playerGuid = searchListRequest.playerInfo.playerGuid;
    searchResponse->requestType = AuctionSearcherRequest::Type::LIST;

    if (!searchListRequest.searchInfo.getAll)
    {
        SortableAuctionEntriesList auctionEntries;
        BuildListAuctionItems(searchListRequest, auctionEntries, searchableAuctionMap);

        std::size_t const totalEntries = auctionEntries.size();
        std::size_t const start = searchListRequest.searchInfo.listfrom;
        std::size_t const end = (start < totalEntries)
            ? std::min<std::size_t>(totalEntries, start + MAX_AUCTIONS_PER_PAGE)
            : start;
        std::size_t const expectedEntries = end - start;

        searchResponse->packet.Initialize(SMSG_AUCTION_LIST_RESULT,
            AUCTION_LIST_HEADER_SIZE + expectedEntries * AUCTION_INFO_ENTRY_SIZE);
        searchResponse->packet << (uint32)0;

        if (start < totalEntries)
        {
            if (!searchListRequest.searchInfo.sorting.empty() && totalEntries > MAX_AUCTIONS_PER_PAGE)
            {
                AuctionSorter sorter(&searchListRequest.searchInfo.sorting, searchListRequest.playerInfo.loc_idx,
                    searchListRequest.playerInfo.playerGuid);
                if (end <= PARTIAL_SORT_CUTOFF)
                {
                    std::partial_sort(auctionEntries.begin(), auctionEntries.begin() + end,
                        auctionEntries.end(), sorter);
                }
                else
                {
                    if (start > 0)
                        std::nth_element(auctionEntries.begin(), auctionEntries.begin() + start,
                            auctionEntries.end(), sorter);

                    if (end < totalEntries)
                        std::nth_element(auctionEntries.begin() + start, auctionEntries.begin() + end,
                            auctionEntries.end(), sorter);

                    std::sort(auctionEntries.begin() + start, auctionEntries.begin() + end, sorter);
                }
            }

            for (std::size_t i = start; i < end; ++i)
            {
                auctionEntries[i]->BuildAuctionInfo(searchResponse->packet);
                ++count;
            }
        }

        totalCount = static_cast<uint32>(totalEntries);
    }
    else
    {
        std::size_t const expectedEntries = std::min<std::size_t>(searchableAuctionMap.size(), MAX_GETALL_RETURN);
        searchResponse->packet.Initialize(SMSG_AUCTION_LIST_RESULT,
            AUCTION_LIST_HEADER_SIZE + expectedEntries * AUCTION_INFO_ENTRY_SIZE);
        searchResponse->packet << (uint32)0;

        // getAll handling
        for (auto const& pair : searchableAuctionMap)
        {
            std::shared_ptr<SearchableAuctionEntry> const& Aentry = pair.second;
            ++count;
            Aentry->BuildAuctionInfo(searchResponse->packet);

            if (count >= MAX_GETALL_RETURN)
                break;
        }

        totalCount = searchableAuctionMap.size();
    }

    searchResponse->packet.put<uint32>(0, count);
    searchResponse->packet << totalCount;
    searchResponse->packet << uint32(AUCTION_SEARCH_DELAY);

    _responseQueue->Enqueue(searchResponse);
}

void AuctionHouseWorkerThread::SearchOwnerListRequest(AuctionSearchOwnerListRequest const& searchOwnerListRequest)
{
    uint8 const factionIdx = static_cast<uint8>(searchOwnerListRequest.listFaction);
    SearchableAuctionEntriesMap const& searchableAuctionMap = _searchableAuctionMap[factionIdx];
    AuctionOwnerIndexMap const& ownerAuctionMap = _ownerAuctionMap[factionIdx];

    auto ownerItr = ownerAuctionMap.find(searchOwnerListRequest.ownerGuid);
    std::size_t const expectedEntries = (ownerItr != ownerAuctionMap.end()) ? ownerItr->second.size() : 0;

    AuctionSearcherResponse* searchResponse = new AuctionSearcherResponse();
    searchResponse->playerGuid = searchOwnerListRequest.ownerGuid;
    searchResponse->requestType = AuctionSearcherRequest::Type::OWNER_LIST;
    searchResponse->packet.Initialize(SMSG_AUCTION_OWNER_LIST_RESULT,
        AUCTION_LIST_HEADER_SIZE + expectedEntries * AUCTION_INFO_ENTRY_SIZE);
    searchResponse->packet << (uint32)0;                                     // amount place holder

    uint32 count = 0;
    uint32 totalcount = 0;

    if (ownerItr != ownerAuctionMap.end())
    {
        for (uint32 const auctionId : ownerItr->second)
        {
            SearchableAuctionEntriesMap::const_iterator itr = searchableAuctionMap.find(auctionId);
            if (itr == searchableAuctionMap.end())
                continue;

            itr->second->BuildAuctionInfo(searchResponse->packet);
            ++count;
            ++totalcount;
        }
    }

    searchResponse->packet.put<uint32>(0, count);
    searchResponse->packet << (uint32)totalcount;
    searchResponse->packet << uint32(AUCTION_SEARCH_DELAY);

    _responseQueue->Enqueue(searchResponse);
}

void AuctionHouseWorkerThread::SearchBidderListRequest(AuctionSearchBidderListRequest const& searchBidderListRequest)
{
    uint8 const factionIdx = static_cast<uint8>(searchBidderListRequest.listFaction);
    SearchableAuctionEntriesMap const& searchableAuctionMap = _searchableAuctionMap[factionIdx];
    AuctionOwnerIndexMap const& bidderAuctionMap = _bidderAuctionMap[factionIdx];

    auto bidderItr = bidderAuctionMap.find(searchBidderListRequest.ownerGuid);
    std::size_t const expectedEntries = searchBidderListRequest.outbiddedAuctionIds.size()
        + ((bidderItr != bidderAuctionMap.end()) ? bidderItr->second.size() : 0);

    AuctionSearcherResponse* searchResponse = new AuctionSearcherResponse();
    searchResponse->playerGuid = searchBidderListRequest.ownerGuid;
    searchResponse->requestType = AuctionSearcherRequest::Type::BIDDER_LIST;
    searchResponse->packet.Initialize(SMSG_AUCTION_BIDDER_LIST_RESULT,
        AUCTION_LIST_HEADER_SIZE + expectedEntries * AUCTION_INFO_ENTRY_SIZE);
    searchResponse->packet << (uint32)0;                                     //add 0 as count

    uint32 count = 0;
    uint32 totalcount = 0;

    for (uint32 const auctionId : searchBidderListRequest.outbiddedAuctionIds)
    {
        SearchableAuctionEntriesMap::const_iterator itr = searchableAuctionMap.find(auctionId);
        if (itr == searchableAuctionMap.end())
            continue;

        std::shared_ptr<SearchableAuctionEntry> const& auctionEntry = itr->second;
        auctionEntry->BuildAuctionInfo(searchResponse->packet);
        ++count;
        ++totalcount;
    }

    if (bidderItr != bidderAuctionMap.end())
    {
        for (uint32 const auctionId : bidderItr->second)
        {
            SearchableAuctionEntriesMap::const_iterator itr = searchableAuctionMap.find(auctionId);
            if (itr == searchableAuctionMap.end())
                continue;

            itr->second->BuildAuctionInfo(searchResponse->packet);
            ++count;
            ++totalcount;
        }
    }

    searchResponse->packet.put<uint32>(0, count);                           // add count to placeholder
    searchResponse->packet << totalcount;
    searchResponse->packet << uint32(AUCTION_SEARCH_DELAY);

    _responseQueue->Enqueue(searchResponse);
}

void AuctionHouseWorkerThread::BuildListAuctionItems(AuctionSearchListRequest const& searchRequest, SortableAuctionEntriesList& auctionEntries, SearchableAuctionEntriesMap const& auctionMap) const
{
    // pussywizard: optimization, this is a simplified case for the default search state (no filters)
    if (searchRequest.searchInfo.itemClass == 0xffffffff && searchRequest.searchInfo.itemSubClass == 0xffffffff
        && searchRequest.searchInfo.inventoryType == 0xffffffff && searchRequest.searchInfo.quality == 0xffffffff
        && searchRequest.searchInfo.levelmin == 0x00 && searchRequest.searchInfo.levelmax == 0x00
        && searchRequest.searchInfo.usable == 0x00 && searchRequest.searchInfo.wsearchedname.empty())
    {
        auctionEntries.reserve(auctionMap.size());
        for (auto const& pair : auctionMap)
            auctionEntries.push_back(pair.second.get());

        return;
    }

    for (auto const& pair : auctionMap)
    {
        std::shared_ptr<SearchableAuctionEntry> const& Aentry = pair.second;
        SearchableAuctionEntryItem const& Aitem = Aentry->item;
        ItemTemplate const* proto = Aitem.itemTemplate;

        if (searchRequest.searchInfo.itemClass != 0xffffffff && proto->Class != searchRequest.searchInfo.itemClass)
            continue;

        if (searchRequest.searchInfo.itemSubClass != 0xffffffff && proto->SubClass != searchRequest.searchInfo.itemSubClass)
            continue;

        if (searchRequest.searchInfo.inventoryType != 0xffffffff && proto->InventoryType != searchRequest.searchInfo.inventoryType)
        {
            // xinef: exception, robes are counted as chests
            if (searchRequest.searchInfo.inventoryType != INVTYPE_CHEST || proto->InventoryType != INVTYPE_ROBE)
                continue;
        }

        if (searchRequest.searchInfo.quality != 0xffffffff && proto->Quality < searchRequest.searchInfo.quality)
            continue;

        if (searchRequest.searchInfo.levelmin != 0x00 && proto->RequiredLevel < searchRequest.searchInfo.levelmin)
            continue;

        if (searchRequest.searchInfo.levelmax != 0x00 && proto->RequiredLevel > searchRequest.searchInfo.levelmax)
            continue;

        if (searchRequest.searchInfo.usable != 0x00)
        {
            if (!searchRequest.playerInfo.usablePlayerInfo.value().PlayerCanUseItem(proto))
                continue;
        }

        // Allow search by suffix (ie: of the Monkey) or partial name (ie: Monkey)
        // No need to do any of this if no search term was entered
        if (!searchRequest.searchInfo.wsearchedname.empty())
        {
            if (Aitem.itemName[searchRequest.playerInfo.loc_idx].find(searchRequest.searchInfo.wsearchedname) == std::wstring::npos)
                continue;
        }

        auctionEntries.push_back(Aentry.get());
    }
}

AuctionHouseSearcher::AuctionHouseSearcher()
{
    uint32 const workerCount = sWorld->getIntConfig(CONFIG_AUCTIONHOUSE_WORKERTHREADS);
    bool const sharedEntries = workerCount > 1;
    for (uint32 i = 0; i < workerCount; ++i)
        _workerThreads.push_back(
            std::make_unique<AuctionHouseWorkerThread>(&_requestQueue, &_responseQueue, sharedEntries));
}

AuctionHouseSearcher::~AuctionHouseSearcher()
{
    _requestQueue.Cancel();
    for (std::unique_ptr<AuctionHouseWorkerThread> const& workerThread : _workerThreads)
        workerThread->Stop();
}

void AuctionHouseSearcher::Update()
{
    AuctionSearcherResponse* response = nullptr;
    while (_responseQueue.Dequeue(response))
    {
        ReleaseInFlightRequest(response->playerGuid, response->requestType);

        Player* player = ObjectAccessor::FindConnectedPlayer(response->playerGuid);
        if (player)
            player->SendDirectMessage(&response->packet);

        delete response;
    }

    PruneExpiredGetAllQueries(std::chrono::steady_clock::now());
}

std::size_t AuctionHouseSearcher::RequestTypeIndex(AuctionSearcherRequest::Type requestType)
{
    return static_cast<std::size_t>(requestType);
}

bool AuctionHouseSearcher::HasInFlightCapacity(ObjectGuid playerGuid, AuctionSearcherRequest::Type requestType) const
{
    return GetInFlightCount(playerGuid, requestType) < MAX_IN_FLIGHT_REQUESTS_PER_TYPE;
}

uint8 AuctionHouseSearcher::GetInFlightCount(ObjectGuid playerGuid, AuctionSearcherRequest::Type requestType) const
{
    std::size_t const typeIdx = RequestTypeIndex(requestType);
    if (typeIdx >= 3)
        return MAX_IN_FLIGHT_REQUESTS_PER_TYPE;

    std::lock_guard<std::mutex> lock(_playerStateLock);
    auto itr = _inFlightRequests.find(playerGuid);
    if (itr == _inFlightRequests.end())
        return 0;

    return itr->second.byType[typeIdx];
}

void AuctionHouseSearcher::ReleaseInFlightRequest(ObjectGuid playerGuid, AuctionSearcherRequest::Type requestType)
{
    std::size_t const typeIdx = RequestTypeIndex(requestType);
    if (typeIdx >= 3)
        return;

    std::lock_guard<std::mutex> lock(_playerStateLock);
    auto itr = _inFlightRequests.find(playerGuid);
    if (itr == _inFlightRequests.end())
        return;

    uint8& count = itr->second.byType[typeIdx];
    if (count > 0)
        --count;

    if (itr->second.byType[0] == 0 && itr->second.byType[1] == 0 && itr->second.byType[2] == 0)
        _inFlightRequests.erase(itr);
}

void AuctionHouseSearcher::PruneExpiredGetAllQueries(std::chrono::steady_clock::time_point now)
{
    int64 const nowTicks = now.time_since_epoch().count();
    if (nowTicks < _nextGetAllPruneTicks.load(std::memory_order_relaxed))
        return;

    std::lock_guard<std::mutex> lock(_playerStateLock);
    PruneExpiredGetAllQueriesLocked(now);
}

void AuctionHouseSearcher::PruneExpiredGetAllQueriesLocked(std::chrono::steady_clock::time_point now)
{
    int64 const nowTicks = now.time_since_epoch().count();
    if (nowTicks < _nextGetAllPruneTicks.load(std::memory_order_relaxed))
        return;

    _nextGetAllPruneTicks.store((now + GETALL_COOLDOWN_PRUNE_INTERVAL).time_since_epoch().count(),
        std::memory_order_relaxed);

    for (auto itr = _lastGetAllQueryTime.begin(); itr != _lastGetAllQueryTime.end();)
    {
        if (now - itr->second >= GETALL_COOLDOWN)
            itr = _lastGetAllQueryTime.erase(itr);
        else
            ++itr;
    }
}

bool AuctionHouseSearcher::TryBeginGetAllQuery(ObjectGuid playerGuid, std::chrono::steady_clock::time_point now)
{
    std::lock_guard<std::mutex> lock(_playerStateLock);
    PruneExpiredGetAllQueriesLocked(now);

    if (auto itr = _lastGetAllQueryTime.find(playerGuid); itr != _lastGetAllQueryTime.end())
    {
        if (now - itr->second < GETALL_COOLDOWN)
            return false;

        itr->second = now;
        return true;
    }

    _lastGetAllQueryTime.emplace(playerGuid, now);
    return true;
}

void AuctionHouseSearcher::QueueSearchRequest(AuctionSearcherRequest* searchRequestInfo)
{
    if (!searchRequestInfo)
        return;

    std::size_t const typeIdx = RequestTypeIndex(searchRequestInfo->requestType);
    if (typeIdx >= 3)
    {
        delete searchRequestInfo;
        return;
    }

    if (searchRequestInfo->playerGuid)
    {
        std::lock_guard<std::mutex> lock(_playerStateLock);
        uint8& count = _inFlightRequests[searchRequestInfo->playerGuid].byType[typeIdx];
        if (count >= MAX_IN_FLIGHT_REQUESTS_PER_TYPE)
        {
            delete searchRequestInfo;
            return;
        }

        ++count;
    }

    _requestQueue.Push(searchRequestInfo);
}

void AuctionHouseSearcher::AddAuction(AuctionEntry const* auctionEntry)
{
    Item* item = sAuctionMgr->GetAItem(auctionEntry->item_guid);
    if (!item)
        return;

    // SearchableAuctionEntry is a shared_ptr as it will be shared among all the worker threads and needs to be self-managed
    std::shared_ptr<SearchableAuctionEntry> searchableAuctionEntry = std::make_shared<SearchableAuctionEntry>();
    searchableAuctionEntry->Id = auctionEntry->Id;

    // Auction info
    searchableAuctionEntry->ownerGuid = auctionEntry->owner;
    sCharacterCache->GetCharacterNameByGuid(auctionEntry->owner, searchableAuctionEntry->ownerName);
    searchableAuctionEntry->startbid = auctionEntry->startbid;
    searchableAuctionEntry->buyout = auctionEntry->buyout;
    searchableAuctionEntry->expire_time = auctionEntry->expire_time;
    searchableAuctionEntry->listFaction = auctionEntry->GetFactionId();
    searchableAuctionEntry->bid = auctionEntry->bid;
    searchableAuctionEntry->bidderGuid = auctionEntry->bidder;

    // Item info
    searchableAuctionEntry->item.entry = item->GetEntry();

    for (uint8 i = 0; i < MAX_INSPECTED_ENCHANTMENT_SLOT; ++i)
    {
        searchableAuctionEntry->item.enchants[i].id = item->GetEnchantmentId(EnchantmentSlot(i));
        searchableAuctionEntry->item.enchants[i].duration = item->GetEnchantmentDuration(EnchantmentSlot(i));
        searchableAuctionEntry->item.enchants[i].charges = item->GetEnchantmentCharges(EnchantmentSlot(i));
    }

    searchableAuctionEntry->item.randomPropertyId = item->GetItemRandomPropertyId();
    searchableAuctionEntry->item.suffixFactor = item->GetItemSuffixFactor();
    searchableAuctionEntry->item.count = item->GetCount();
    searchableAuctionEntry->item.spellCharges = item->GetOnUseSpellCharges();
    searchableAuctionEntry->item.itemTemplate = item->GetTemplate();

    searchableAuctionEntry->SetItemNames();

    // Let the worker threads know we have a new auction
    NotifyAllWorkers(std::make_shared<AuctionSearchAdd>(searchableAuctionEntry));
}

void AuctionHouseSearcher::RemoveAuction(AuctionEntry const* auctionEntry)
{
    NotifyAllWorkers(std::make_shared<AuctionSearchRemove>(auctionEntry->Id, auctionEntry->GetFactionId()));
}

void AuctionHouseSearcher::UpdateBid(AuctionEntry const* auctionEntry)
{
    // Notify all workers so every worker keeps its bidder secondary index and copy-on-write bid fields in sync.
    NotifyAllWorkers(std::make_shared<AuctionSearchUpdateBid>(auctionEntry->Id, auctionEntry->GetFactionId(),
        auctionEntry->bid, auctionEntry->bidder));
}

void AuctionHouseSearcher::NotifyAllWorkers(std::shared_ptr<AuctionSearcherUpdate> const auctionSearchUpdate)
{
    for (std::unique_ptr<AuctionHouseWorkerThread> const& workerThread : _workerThreads)
        workerThread->AddAuctionSearchUpdateToQueue(auctionSearchUpdate);
}

void SearchableAuctionEntry::BuildAuctionInfo(WorldPacket& data) const
{
    data << uint32(Id);
    data << uint32(item.entry);

    for (uint8 i = 0; i < MAX_INSPECTED_ENCHANTMENT_SLOT; ++i)
    {
        data << uint32(item.enchants[i].id);
        data << uint32(item.enchants[i].duration);
        data << uint32(item.enchants[i].charges);
    }

    data << int32(item.randomPropertyId);                           // Random item property id
    data << uint32(item.suffixFactor);                              // SuffixFactor
    data << uint32(item.count);                                     // item->count
    data << uint32(item.spellCharges);                              // item->charge FFFFFFF
    data << uint32(0);                                              // item->flags (client doesnt do anything with it)
    data << ownerGuid;                                              // Auction->owner
    data << uint32(startbid);                                       // Auction->startbid (not sure if useful)
    data << uint32(bid ? AuctionEntry::CalculateAuctionOutBid(bid) : 0);
    // Minimal outbid
    data << uint32(buyout);                                         // Auction->buyout
    data << uint32((expire_time - GameTime::GetGameTime().count()) * IN_MILLISECONDS); // time left
    data << bidderGuid;                                             // auction->bidder current
    data << uint32(bid);                                            // current bid
}

void SearchableAuctionEntry::SetItemNames()
{
    ItemTemplate const* proto = item.itemTemplate;
    ItemLocale const* il = sObjectMgr->GetItemLocale(proto->ItemId);

    for (uint32 locale = 0; locale < TOTAL_LOCALES; ++locale)
    {
        if (proto->Name1.empty() || !IsLocaleRegistered(LocaleConstant(locale)))
            continue;

        std::string itemName = proto->Name1;

        // local name
        LocaleConstant locdbc_idx = sWorld->GetAvailableDbcLocale(static_cast<LocaleConstant>(locale));
        if (locdbc_idx >= LOCALE_enUS && il)
            ObjectMgr::GetLocaleString(il->Name, locale, itemName);

        // DO NOT use GetItemEnchantMod(proto->RandomProperty) as it may return a result
        //  that matches the search but it may not equal item->GetItemRandomPropertyId()
        //  used in BuildAuctionInfo() which then causes wrong items to be listed
        int32 propRefID = item.randomPropertyId;

        if (propRefID)
        {
            // Append the suffix to the name (ie: of the Monkey) if one exists
            // These are found in ItemRandomSuffix.dbc and ItemRandomProperties.dbc
            // even though the DBC name seems misleading
            std::array<char const*, 16> const* suffix = nullptr;

            if (propRefID < 0)
            {
                ItemRandomSuffixEntry const* itemRandEntry = sItemRandomSuffixStore.LookupEntry(-item.randomPropertyId);
                if (itemRandEntry)
                    suffix = &itemRandEntry->Name;
            }
            else
            {
                ItemRandomPropertiesEntry const* itemRandEntry = sItemRandomPropertiesStore.LookupEntry(item.randomPropertyId);
                if (itemRandEntry)
                    suffix = &itemRandEntry->Name;
            }

            // dbc local name
            if (suffix)
            {
                // Append the suffix (ie: of the Monkey) to the name using localization
                // or default enUS if localization is invalid
                itemName += ' ';
                itemName += (*suffix)[locdbc_idx >= 0 ? locdbc_idx : LOCALE_enUS];
            }
        }

        if (!Utf8toWStr(itemName, item.itemName[locale]))
            continue;

        wstrToLower(item.itemName[locale]);
    }
}

int SearchableAuctionEntry::CompareAuctionEntry(uint32 column, SearchableAuctionEntry const& auc, int loc_idx,
    ObjectGuid playerGuid) const
{
    switch (column)
    {
    case AUCTION_SORT_MINLEVEL:                                             // level = 0
    {
        // Items with required level 0 display and sort as level 1
        uint32 level1 = std::max<uint32>(1, item.itemTemplate->RequiredLevel);
        uint32 level2 = std::max<uint32>(1, auc.item.itemTemplate->RequiredLevel);

        if (level1 > level2)
            return -1;
        else if (level1 < level2)
            return +1;

        break;
    }
    case AUCTION_SORT_RARITY:                                             // quality = 1
    {
        ItemTemplate const* itemProto1 = item.itemTemplate;
        ItemTemplate const* itemProto2 = auc.item.itemTemplate;

        if (itemProto1->Quality < itemProto2->Quality)
            return -1;
        else if (itemProto1->Quality > itemProto2->Quality)
            return +1;

        break;
    }
    case AUCTION_SORT_BUYOUT:                                             // buyoutthenbid = 2
    {
        uint32 bid1 = bid ? bid : startbid;
        uint32 bid2 = auc.bid ? auc.bid : auc.startbid;
        uint32 buyout1 = buyout ? buyout : bid1;
        uint32 buyout2 = auc.buyout ? auc.buyout : bid2;

        if (buyout1 > buyout2)
            return -1;
        else if (buyout1 < buyout2)
            return +1;

        if (bid1 > bid2)
            return -1;
        else if (bid1 < bid2)
            return +1;

        break;
    }
    case AUCTION_SORT_TIMELEFT:                                             // duration = 3
        if (expire_time > auc.expire_time)
            return -1;
        else if (expire_time < auc.expire_time)
            return +1;

        break;
    case AUCTION_SORT_UNK4:                                             // status = 4
    {
        // Higher bidder priority: searching player first, then another bidder, then no bid
        uint8 status1 = bidderGuid ? (bidderGuid == playerGuid ? 2 : 1) : 0;
        uint8 status2 = auc.bidderGuid ? (auc.bidderGuid == playerGuid ? 2 : 1) : 0;

        if (status1 < status2)
            return -1;
        else if (status1 > status2)
            return +1;

        break;
    }
    case AUCTION_SORT_ITEM:                                             // name = 5
    {
        int comparison = item.itemName[loc_idx].compare(auc.item.itemName[loc_idx]);
        if (comparison > 0)
            return -1;
        else if (comparison < 0)
            return +1;

        break;
    }
    case AUCTION_SORT_MINBIDBUY:                                             // minbidbuyout = 6
    {
        // Auctions without buyout sort by their current or starting bid; ties fall through to later columns
        uint32 buyout1 = buyout ? buyout : (bid ? bid : startbid);
        uint32 buyout2 = auc.buyout ? auc.buyout : (auc.bid ? auc.bid : auc.startbid);

        if (buyout1 > buyout2)
            return -1;
        else if (buyout1 < buyout2)
            return +1;

        break;
    }
    case AUCTION_SORT_OWNER:                                             // seller = 7
    {
        int comparison = ownerName.compare(auc.ownerName);
        if (comparison > 0)
            return -1;
        else if (comparison < 0)
            return +1;

        break;
    }
    case AUCTION_SORT_BID:                                             // bid = 8
    {
        uint32 bid1 = bid ? bid : startbid;
        uint32 bid2 = auc.bid ? auc.bid : auc.startbid;

        if (bid1 > bid2)
            return -1;
        else if (bid1 < bid2)
            return +1;

        break;
    }
    case AUCTION_SORT_STACK:                                             // quantity = 9
        if (item.count > auc.item.count)
            return -1;
        else if (item.count < auc.item.count)
            return +1;

        break;
    case AUCTION_SORT_BUYOUT_2:                                            // buyout = 10
        if (buyout > auc.buyout)
            return -1;
        else if (buyout < auc.buyout)
            return +1;

        break;
    default:
        break;
    }

    return 0;
}

bool AuctionSorter::operator()(SearchableAuctionEntry const* auc1, SearchableAuctionEntry const* auc2) const
{
    if (_sort->empty())                      // not sorted
        return false;

    for (AuctionSortOrderVector::const_iterator itr = _sort->begin(); itr != _sort->end(); ++itr)
    {
        int res = auc1->CompareAuctionEntry(itr->sortOrder, *auc2, _loc_idx, _playerGuid);
        // "equal" by used column
        if (res == 0)
            continue;
        // less/greater and normal/reversed ordered
        return (res < 0) == itr->isDesc;
    }

    // Deterministic tie-breaker so partial_sort / nth_element match full std::sort across all pages
    return auc1->Id < auc2->Id;
}

// Slightly simplified version of Player::CanUseItem. Only checks relevant to auctionhouse items
bool AuctionHouseUsablePlayerInfo::PlayerCanUseItem(ItemTemplate const* proto) const
{
    if (proto->HasFlag2(ITEM_FLAG2_FACTION_HORDE) && teamId != TEAM_HORDE)
        return false;

    if (proto->HasFlag2(ITEM_FLAG2_FACTION_ALLIANCE) && teamId != TEAM_ALLIANCE)
        return false;

    uint32 itemSkill = proto->GetSkill();
    if (itemSkill != 0)
    {
        if (GetSkillValue(itemSkill) == 0)
            return false;
    }

    if ((proto->AllowableClass & classMask) == 0 || (proto->AllowableRace & raceMask) == 0)
        return false;

    if (proto->InventoryType == INVTYPE_RELIC)
    {
        switch (proto->SubClass)
        {
            case ITEM_SUBCLASS_ARMOR_LIBRAM:
                if (!(classMask & (1u << (CLASS_PALADIN - 1))))
                    return false;

                break;
            case ITEM_SUBCLASS_ARMOR_IDOL:
                if (!(classMask & (1u << (CLASS_DRUID - 1))))
                    return false;

                break;
            case ITEM_SUBCLASS_ARMOR_TOTEM:
                if (!(classMask & (1u << (CLASS_SHAMAN - 1))))
                    return false;

                break;
            case ITEM_SUBCLASS_ARMOR_MISC:
                if (!(classMask & (1u << (CLASS_WARLOCK - 1))))
                    return false;

                break;
            case ITEM_SUBCLASS_ARMOR_SIGIL:
                if (!(classMask & (1u << (CLASS_DEATH_KNIGHT - 1))))
                    return false;

                break;
            default:
                break;
        }
    }

    if (proto->RequiredSkill != 0)
    {
        if (GetSkillValue(proto->RequiredSkill) == 0)
            return false;
        else if (GetSkillValue(proto->RequiredSkill) < proto->RequiredSkillRank)
            return false;
    }

    if (proto->RequiredSpell != 0 && !HasSpell(proto->RequiredSpell))
        return false;

    if (level < proto->RequiredLevel)
        return false;

    if (proto->RequiredReputationFaction &&
        uint32(GetReputationRank(proto->RequiredReputationFaction)) < proto->RequiredReputationRank)
        return false;

    if (proto->Spells[0].SpellId)
    {
        // this check is for vanilla recipies. Spells are learned through individual learning spells instead of spell 483 and 55884
        SpellEntry const* spellEntry = sSpellStore.LookupEntry(proto->Spells[0].SpellId);
        if (spellEntry && spellEntry->Effect[0] == SPELL_EFFECT_LEARN_SPELL && spellEntry->EffectTriggerSpell[0])
            if (HasSpell(spellEntry->EffectTriggerSpell[0]))
                return false;

        // this check is for tbc/wotlk recipies. Spells are learned through 483 and 55884, the second spell in the item will be the actual spell learned.
        if (proto->Spells[0].SpellId == 483 || proto->Spells[0].SpellId == 55884)
            if (HasSpell(proto->Spells[1].SpellId))
                return false;
    }

    return true;
}

uint16 AuctionHouseUsablePlayerInfo::GetSkillValue(uint32 skill) const
{
    if (!skill)
        return 0;

    AuctionPlayerSkills::const_iterator itr = skills.find(skill);
    if (itr == skills.end())
        return 0;

    return itr->second;
}

bool AuctionHouseUsablePlayerInfo::HasSpell(uint32 spell) const
{
    AuctionPlayerSpells::const_iterator itr = spells.find(spell);
    return (itr != spells.end());
}

ReputationRank AuctionHouseUsablePlayerInfo::GetReputationRank(uint32 faction) const
{
    AuctionPlayerReputations::const_iterator itr = reputations.find(faction);
    if (itr == reputations.end())
        return REP_NEUTRAL;

    return itr->second;
}
