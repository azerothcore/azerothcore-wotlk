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

#ifndef _AUCTION_HOUSE_SEARCHER_H
#define _AUCTION_HOUSE_SEARCHER_H

#include "AuctionHouseMgr.h"
#include "Common.h"
#include "Item.h"
#include "LockedQueue.h"
#include "MPSCQueue.h"
#include "ObjectGuid.h"
#include "PCQueue.h"
#include "SharedDefines.h"
#include <array>
#include <atomic>
#include <chrono>
#include <cstddef>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <thread>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

struct ItemTemplate;

enum AuctionSortOrder
{
    AUCTION_SORT_MINLEVEL       = 0,
    AUCTION_SORT_RARITY         = 1,
    AUCTION_SORT_BUYOUT         = 2,
    AUCTION_SORT_TIMELEFT       = 3,
    AUCTION_SORT_UNK4           = 4,
    AUCTION_SORT_ITEM           = 5,
    AUCTION_SORT_MINBIDBUY      = 6,
    AUCTION_SORT_OWNER          = 7,
    AUCTION_SORT_BID            = 8,
    AUCTION_SORT_STACK          = 9,
    AUCTION_SORT_BUYOUT_2       = 10,

    AUCTION_SORT_MAX
};

struct AuctionSortInfo
{
    AuctionSortInfo() = default;

    AuctionSortOrder sortOrder{ AUCTION_SORT_MAX };
    bool isDesc{ true };
};

struct AuctionEntryItemEnchants
{
    uint32 id;
    uint32 duration;
    uint32 charges;
};

struct SearchableAuctionEntryItem
{
    std::wstring itemName[TOTAL_LOCALES];
    uint32 entry;
    AuctionEntryItemEnchants enchants[MAX_INSPECTED_ENCHANTMENT_SLOT];
    int32 randomPropertyId;
    uint32 suffixFactor;
    uint32 count;
    int32 spellCharges;
    ItemTemplate const* itemTemplate;
};

struct SearchableAuctionEntry
{
    uint32 Id;
    ObjectGuid ownerGuid;
    std::string ownerName;
    uint32 buyout;
    time_t expire_time;
    uint32 startbid;
    uint32 bid;
    ObjectGuid bidderGuid;
    AuctionHouseFaction listFaction;
    SearchableAuctionEntryItem item;

    void BuildAuctionInfo(WorldPacket& data) const;
    void SetItemNames();

    int CompareAuctionEntry(uint32 column, SearchableAuctionEntry const& auc, int loc_idx,
        ObjectGuid playerGuid = ObjectGuid::Empty) const;
};

typedef std::vector<AuctionSortInfo> AuctionSortOrderVector;

struct AuctionHouseSearchInfo
{
    std::wstring wsearchedname;
    uint32 listfrom;
    uint8 levelmin;
    uint8 levelmax;
    bool usable;
    uint32 inventoryType;
    uint32 itemClass;
    uint32 itemSubClass;
    uint32 quality;
    bool getAll;
    AuctionSortOrderVector sorting;
};

typedef std::unordered_map<uint32, uint16> AuctionPlayerSkills;
typedef std::unordered_set<uint32> AuctionPlayerSpells;
typedef std::unordered_map<uint32, ReputationRank> AuctionPlayerReputations;

struct AuctionHouseUsablePlayerInfo
{
    uint32 classMask;
    uint32 raceMask;
    uint8 level;
    TeamId teamId{ TEAM_NEUTRAL };
    AuctionPlayerSkills skills; // active skills only
    AuctionPlayerSpells spells; // active spells only
    AuctionPlayerReputations reputations;

    bool PlayerCanUseItem(ItemTemplate const* proto) const;
    uint16 GetSkillValue(uint32 skill) const;
    bool HasSpell(uint32 spell) const;
    ReputationRank GetReputationRank(uint32 faction) const;
};

struct AuctionHousePlayerInfo
{
    ObjectGuid playerGuid;
    uint32 faction;
    int loc_idx;
    int locdbc_idx;
    std::optional<AuctionHouseUsablePlayerInfo> usablePlayerInfo;
};

struct AuctionSearcherRequest
{
    enum class Type : uint8
    {
        LIST,
        OWNER_LIST,
        BIDDER_LIST
    };

    AuctionSearcherRequest(Type const _requestType, AuctionHouseFaction _listFaction, ObjectGuid _playerGuid = ObjectGuid::Empty)
        : requestType(_requestType), listFaction(_listFaction), playerGuid(_playerGuid) { }
    virtual ~AuctionSearcherRequest() = default;

    Type requestType;
    AuctionHouseFaction listFaction;
    ObjectGuid playerGuid;
};

struct AuctionSearchListRequest : AuctionSearcherRequest
{
    AuctionSearchListRequest(AuctionHouseFaction _listFaction, AuctionHouseSearchInfo&& _searchInfo, AuctionHousePlayerInfo&& _playerInfo)
        : AuctionSearcherRequest(AuctionSearcherRequest::Type::LIST, _listFaction, _playerInfo.playerGuid),
          searchInfo(std::move(_searchInfo)), playerInfo(std::move(_playerInfo)) { }

    AuctionHouseSearchInfo searchInfo;
    AuctionHousePlayerInfo playerInfo;
};

struct AuctionSearchOwnerListRequest : AuctionSearcherRequest
{
    AuctionSearchOwnerListRequest(AuctionHouseFaction _listFaction, ObjectGuid _ownerGuid)
        : AuctionSearcherRequest(AuctionSearcherRequest::Type::OWNER_LIST, _listFaction, _ownerGuid), ownerGuid(_ownerGuid) { }

    ObjectGuid ownerGuid;
};

struct AuctionSearchBidderListRequest : AuctionSearcherRequest
{
    AuctionSearchBidderListRequest(AuctionHouseFaction _listFaction, std::vector<uint32>&& _outbiddedAuctionIds, ObjectGuid _ownerGuid)
        : AuctionSearcherRequest(AuctionSearcherRequest::Type::BIDDER_LIST, _listFaction, _ownerGuid),
          outbiddedAuctionIds(std::move(_outbiddedAuctionIds)), ownerGuid(_ownerGuid) { }

    std::vector<uint32> outbiddedAuctionIds;
    ObjectGuid ownerGuid;
};

struct AuctionSearcherResponse
{
    ObjectGuid playerGuid;
    AuctionSearcherRequest::Type requestType{ AuctionSearcherRequest::Type::LIST };
    WorldPacket packet;
};

struct AuctionSearcherUpdate
{
    enum class Type : uint8
    {
        ADD,
        REMOVE,
        UPDATE_BID
    };

    AuctionSearcherUpdate(Type const _updateType, AuctionHouseFaction _listFaction) : updateType(_updateType), listFaction(_listFaction) { }
    virtual ~AuctionSearcherUpdate() = default;

    Type updateType;
    AuctionHouseFaction listFaction;
};

struct AuctionSearchAdd : AuctionSearcherUpdate
{
    AuctionSearchAdd(std::shared_ptr<SearchableAuctionEntry> _searchableAuctionEntry)
        : AuctionSearcherUpdate(AuctionSearcherUpdate::Type::ADD, _searchableAuctionEntry->listFaction), searchableAuctionEntry(_searchableAuctionEntry) { }

    std::shared_ptr<SearchableAuctionEntry> searchableAuctionEntry;
};

struct AuctionSearchRemove : AuctionSearcherUpdate
{
    AuctionSearchRemove(uint32 _auctionId, AuctionHouseFaction _listFaction)
        : AuctionSearcherUpdate(AuctionSearcherUpdate::Type::REMOVE, _listFaction), auctionId(_auctionId) { }

    uint32 auctionId;
};

struct AuctionSearchUpdateBid : AuctionSearcherUpdate
{
    AuctionSearchUpdateBid(uint32 _auctionId, AuctionHouseFaction _listFaction, uint32 _bid, ObjectGuid _bidderGuid)
        : AuctionSearcherUpdate(AuctionSearcherUpdate::Type::UPDATE_BID, _listFaction), auctionId(_auctionId), bid(_bid), bidderGuid(_bidderGuid) { }

    uint32 auctionId;
    uint32 bid;
    ObjectGuid bidderGuid;
};

typedef std::unordered_map<uint32, std::shared_ptr<SearchableAuctionEntry>> SearchableAuctionEntriesMap;
typedef std::vector<SearchableAuctionEntry*> SortableAuctionEntriesList;

class AuctionSorter
{
public:
    AuctionSorter(AuctionSortOrderVector const* sort, int loc_idx, ObjectGuid playerGuid = ObjectGuid::Empty)
        : _sort(sort), _loc_idx(loc_idx), _playerGuid(playerGuid) {}
    bool operator()(SearchableAuctionEntry const* auc1, SearchableAuctionEntry const* auc2) const;

private:
    AuctionSortOrderVector const* _sort;
    int _loc_idx;
    ObjectGuid _playerGuid;
};

class AuctionHouseWorkerThread
{
public:
    AuctionHouseWorkerThread(ProducerConsumerQueue<AuctionSearcherRequest*>* requestQueue,
        MPSCQueue<AuctionSearcherResponse>* responseQueue, bool sharedEntries = false);

    void Stop();

    void AddAuctionSearchUpdateToQueue(std::shared_ptr<AuctionSearcherUpdate> const auctionSearchUpdate);

private:
    void Run();

    void ProcessSearchUpdates();
    void SearchUpdateAdd(AuctionSearchAdd const& auctionAdd);
    void SearchUpdateRemove(AuctionSearchRemove const& auctionRemove);
    void SearchUpdateBid(AuctionSearchUpdateBid const& auctionUpdateBid);

    void ProcessSearchRequests();
    void SearchListRequest(AuctionSearchListRequest const& searchListRequest);
    void SearchOwnerListRequest(AuctionSearchOwnerListRequest const& searchOwnerListRequest);
    void SearchBidderListRequest(AuctionSearchBidderListRequest const& searchBidderListRequest);

    void BuildListAuctionItems(AuctionSearchListRequest const& searchRequest, SortableAuctionEntriesList& auctionEntries, SearchableAuctionEntriesMap const& auctionMap) const;

    typedef std::unordered_map<ObjectGuid, std::unordered_set<uint32>> AuctionOwnerIndexMap;
    typedef std::unordered_map<uint32, ObjectGuid> AuctionBidderIndexMap;

    static void IndexAdd(AuctionOwnerIndexMap& index, ObjectGuid guid, uint32 auctionId);
    static void IndexRemove(AuctionOwnerIndexMap& index, ObjectGuid guid, uint32 auctionId);

    SearchableAuctionEntriesMap& GetSearchableAuctionMap(AuctionHouseFaction faction) { return _searchableAuctionMap[static_cast<uint8>(faction)]; };

    SearchableAuctionEntriesMap _searchableAuctionMap[MAX_AUCTION_HOUSE_FACTIONS];
    AuctionOwnerIndexMap _ownerAuctionMap[MAX_AUCTION_HOUSE_FACTIONS];
    AuctionOwnerIndexMap _bidderAuctionMap[MAX_AUCTION_HOUSE_FACTIONS];
    AuctionBidderIndexMap _auctionBidderIndex[MAX_AUCTION_HOUSE_FACTIONS];
    LockedQueue<std::shared_ptr<AuctionSearcherUpdate>> _auctionUpdatesQueue;

    ProducerConsumerQueue<AuctionSearcherRequest*>* _requestQueue;
    MPSCQueue<AuctionSearcherResponse>* _responseQueue;

    std::thread _workerThread;
    std::atomic<bool> _stopped;
    bool _sharedEntries;
};

class AuctionHouseSearcher
{
public:
    // Matches the client's 15-minute getAll cooldown with a small tolerance for network RTT and clock drift.
    static constexpr std::chrono::seconds GETALL_COOLDOWN{ 15 * 60 - 5 };
    static constexpr std::chrono::seconds GETALL_COOLDOWN_PRUNE_INTERVAL{ 60 };
    static constexpr uint8 MAX_IN_FLIGHT_REQUESTS_PER_TYPE = 2;

    AuctionHouseSearcher();
    ~AuctionHouseSearcher();

    void Update();

    void QueueSearchRequest(AuctionSearcherRequest* searchRequestInfo);

    [[nodiscard]] bool HasInFlightCapacity(ObjectGuid playerGuid, AuctionSearcherRequest::Type requestType) const;
    [[nodiscard]] uint8 GetInFlightCount(ObjectGuid playerGuid, AuctionSearcherRequest::Type requestType) const;
    bool TryBeginGetAllQuery(ObjectGuid playerGuid, std::chrono::steady_clock::time_point now = std::chrono::steady_clock::now());

    void AddAuction(AuctionEntry const* auctionEntry);
    void RemoveAuction(AuctionEntry const* auctionEntry);
    void UpdateBid(AuctionEntry const* auctionEntry);

    void NotifyAllWorkers(std::shared_ptr<AuctionSearcherUpdate> const auctionSearchUpdate);

private:
    struct PlayerPendingSearchCounts
    {
        std::array<uint8, 3> byType{};
    };

    static std::size_t RequestTypeIndex(AuctionSearcherRequest::Type requestType);
    void ReleaseInFlightRequest(ObjectGuid playerGuid, AuctionSearcherRequest::Type requestType);
    void PruneExpiredGetAllQueries(std::chrono::steady_clock::time_point now);
    void PruneExpiredGetAllQueriesLocked(std::chrono::steady_clock::time_point now);

    ProducerConsumerQueue<AuctionSearcherRequest*> _requestQueue;
    MPSCQueue<AuctionSearcherResponse> _responseQueue;
    std::vector<std::unique_ptr<AuctionHouseWorkerThread>> _workerThreads;

    mutable std::mutex _playerStateLock;
    std::unordered_map<ObjectGuid, PlayerPendingSearchCounts> _inFlightRequests;
    std::unordered_map<ObjectGuid, std::chrono::steady_clock::time_point> _lastGetAllQueryTime;
    std::atomic<int64> _nextGetAllPruneTicks{ 0 };
};

#endif
