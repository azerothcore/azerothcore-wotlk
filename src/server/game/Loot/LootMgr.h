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

#ifndef ACORE_LOOTMGR_H
#define ACORE_LOOTMGR_H

#include "ByteBuffer.h"
#include "Define.h"
#include "ObjectGuid.h"
#include "RefMgr.h"
#include "SharedDefines.h"
#include <list>
#include <map>
#include <memory>
#include <vector>

enum ServerConfigs : uint32;

enum RollType
{
    ROLL_PASS                           = 0,
    ROLL_NEED                           = 1,
    ROLL_GREED                          = 2,
    ROLL_DISENCHANT                     = 3,
    MAX_ROLL_TYPE                       = 4
};

enum RollMask
{
    ROLL_FLAG_TYPE_PASS                 = 0x01,
    ROLL_FLAG_TYPE_NEED                 = 0x02,
    ROLL_FLAG_TYPE_GREED                = 0x04,
    ROLL_FLAG_TYPE_DISENCHANT           = 0x08,

    ROLL_ALL_TYPE_NO_DISENCHANT         = 0x07,
    ROLL_ALL_TYPE_MASK                  = 0x0F
};

#define MAX_NR_LOOT_ITEMS 18
// note: the client cannot show more than 18 items in the loot window on 3.3.5a
#define MAX_NR_QUEST_ITEMS 32
// unrelated to the number of quest items shown, just for reserve

enum LootMethod
{
    FREE_FOR_ALL                        = 0,
    ROUND_ROBIN                         = 1,
    MASTER_LOOT                         = 2,
    GROUP_LOOT                          = 3,
    NEED_BEFORE_GREED                   = 4
};

enum PermissionTypes
{
    ALL_PERMISSION                      = 0,
    GROUP_PERMISSION                    = 1,
    MASTER_PERMISSION                   = 2,
    RESTRICTED_PERMISSION               = 3,
    ROUND_ROBIN_PERMISSION              = 4,
    OWNER_PERMISSION                    = 5,
    NONE_PERMISSION                     = 6
};

enum LootType
{
    LOOT_NONE                           = 0,

    LOOT_CORPSE                         = 1,
    LOOT_PICKPOCKETING                  = 2,
    LOOT_FISHING                        = 3,
    LOOT_DISENCHANTING                  = 4,
    // ignored always by client
    LOOT_SKINNING                       = 6,
    LOOT_PROSPECTING                    = 7,
    LOOT_MILLING                        = 8,

    LOOT_FISHINGHOLE                    = 20,   // unsupported by client, sending LOOT_FISHING instead
    LOOT_INSIGNIA                       = 21,   // unsupported by client, sending LOOT_CORPSE instead
    LOOT_FISHING_JUNK                   = 22    // unsupported by client, sending LOOT_FISHING instead
};

enum LootError
{
    LOOT_ERROR_DIDNT_KILL               = 0,    // You don't have permission to loot that corpse.
    LOOT_ERROR_TOO_FAR                  = 4,    // You are too far away to loot that corpse.
    LOOT_ERROR_BAD_FACING               = 5,    // You must be facing the corpse to loot it.
    LOOT_ERROR_LOCKED                   = 6,    // Someone is already looting that corpse.
    LOOT_ERROR_NOTSTANDING              = 8,    // You need to be standing up to loot something!
    LOOT_ERROR_STUNNED                  = 9,    // You can't loot anything while stunned!
    LOOT_ERROR_PLAYER_NOT_FOUND         = 10,   // Player not found
    LOOT_ERROR_PLAY_TIME_EXCEEDED       = 11,   // Maximum play time exceeded
    LOOT_ERROR_MASTER_INV_FULL          = 12,   // That player's inventory is full
    LOOT_ERROR_MASTER_UNIQUE_ITEM       = 13,   // Player has too many of that item already
    LOOT_ERROR_MASTER_OTHER             = 14,   // Can't assign item to that player
    LOOT_ERROR_ALREADY_PICKPOCKETED     = 15,   // Your target has already had its pockets picked
    LOOT_ERROR_NOT_WHILE_SHAPESHIFTED   = 16    // You can't do that while shapeshifted.
};

// type of Loot Item in Loot View
enum LootSlotType
{
    LOOT_SLOT_TYPE_ALLOW_LOOT           = 0,    // player can loot the item.
    LOOT_SLOT_TYPE_ROLL_ONGOING         = 1,    // roll is ongoing. player cannot loot.
    LOOT_SLOT_TYPE_MASTER               = 2,    // item can only be distributed by group loot master.
    LOOT_SLOT_TYPE_LOCKED               = 3,    // item is shown in red. player cannot loot.
    LOOT_SLOT_TYPE_OWNER                = 4,    // ignore binding confirmation and etc, for single player looting
};

class Player;
class LootStore;
class GameObject;
class Group;
class Roll;
class WorldObject;
struct Condition;
struct Loot;

struct LootStoreItem
{
    uint32  itemid;                             // id of the item
    int32   reference;                          // referenced TemplateleId
    float   chance;                             // chance to drop for both quest and non-quest items, chance to be used for refs
    bool    needs_quest : 1;                    // quest drop (quest is required for item to drop)
    uint16  lootmode;
    uint8   groupid     : 7;
    uint8   mincount;                           // mincount for drop items
    uint8   maxcount;                           // max drop count for the item mincount or Ref multiplicator
    std::vector<Condition*> conditions;         // additional loot condition

    // Constructor
    // displayid is filled in IsValid() which must be called after
    LootStoreItem(uint32 _itemid, int32 _reference, float _chance, bool _needs_quest, uint16 _lootmode, uint8 _groupid, int32 _mincount, uint8 _maxcount)
        : itemid(_itemid), reference(_reference), chance(_chance), needs_quest(_needs_quest),
          lootmode(_lootmode), groupid(_groupid), mincount(_mincount), maxcount(_maxcount)
    {}

    bool Roll(bool rate, Player const* player, Loot& loot, LootStore const& store) const;   // Checks if the entry takes it's chance (at loot generation)
    [[nodiscard]] bool IsValid(LootStore const& store, uint32 entry) const;
    // Checks correctness of values
};

typedef GuidSet AllowedLooterSet;

struct LootItem
{
    uint32  itemid;
    uint32  itemIndex;
    uint32  randomSuffix;
    int32   randomPropertyId;
    std::vector<Condition*> conditions;                     // additional loot condition
    AllowedLooterSet allowedGUIDs;
    ObjectGuid rollWinnerGUID;                              // Stores the guid of person who won loot, if his bags are full only he can see the item in loot list!
    uint32  count;
    bool    is_looted         : 1;
    bool    is_blocked        : 1;
    bool    freeforall        : 1;                          // free for all
    bool    is_underthreshold : 1;
    bool    is_counted        : 1;
    bool    needs_quest       : 1;                          // quest drop
    bool    follow_loot_rules : 1;
    uint8   groupid           : 7;

    // Constructor, copies most fields from LootStoreItem, generates random count and random suffixes/properties
    // Should be called for non-reference LootStoreItem entries only (reference = 0)
    explicit LootItem(LootStoreItem const& li);

    LootItem() = default;

    // Basic checks for player/item compatibility - if false no chance to see the item in the loot
    bool AllowedForPlayer(Player const* player, ObjectGuid source) const;
    void AddAllowedLooter(Player const* player);
    void AddAllowedLooter(ObjectGuid guid);
    void RemoveAllowedLooter(ObjectGuid guid) { allowedGUIDs.erase(guid); }
    [[nodiscard]] AllowedLooterSet const& GetAllowedLooters() const { return allowedGUIDs; }
};

struct QuestItem
{
    uint8   index{0};                                          // position in quest_items;
    bool    is_looted{false};

    QuestItem()
         = default;

    QuestItem(uint8 _index, bool _islooted = false)
        : index(_index), is_looted(_islooted) {}
};

typedef std::vector<QuestItem> QuestItemList;
typedef std::vector<LootItem> LootItemList;
typedef std::map<ObjectGuid, QuestItemList*> QuestItemMap;
typedef std::list<LootStoreItem*> LootStoreItemList;

//=====================================================

class LootValidatorRef :  public Reference<Loot, LootValidatorRef>
{
public:
    LootValidatorRef() = default;
    void targetObjectDestroyLink() override {}
    void sourceObjectDestroyLink() override {}
};

//=====================================================

class LootValidatorRefMgr : public RefMgr<Loot, LootValidatorRef>
{
public:
    typedef LinkedListHead::Iterator< LootValidatorRef > iterator;

    LootValidatorRef* getFirst() { return (LootValidatorRef*)RefMgr<Loot, LootValidatorRef>::getFirst(); }
    LootValidatorRef* getLast() { return (LootValidatorRef*)RefMgr<Loot, LootValidatorRef>::getLast(); }

    iterator begin() { return iterator(getFirst()); }
    iterator end() { return iterator(nullptr); }
    iterator rbegin() { return iterator(getLast()); }
    iterator rend() { return iterator(nullptr); }
};

//=====================================================
struct LootView;

ByteBuffer& operator<<(ByteBuffer& b, LootItem const& li);
ByteBuffer& operator<<(ByteBuffer& b, LootView const& lv);

// Scales a rolled stack count by a profession drop-amount rate.
// A fractional result is resolved by draw, a value in [0, 1): the fraction is the chance of rounding
// up, so the long-run average is rolled * rate rather than whatever rounding to nearest would give.
// Never returns 0 for an item that already passed its drop roll: a rate below 1 thins stacks, it
// does not delete drops, so a stack of one stays at one.
uint32 CalculateDropAmount(uint32 rolled, float rate, double draw);

// Returns the rate a single loot row may be scaled by. Rows flagged as quest drops keep their
// fixed count - note this is the row's quest flag, not the item's Quest class - and an
// item limited by ItemTemplate::MaxCount is never duplicated: the copies past the limit can never
// be taken, so unlootedCount never reaches 0, Loot::isLooted() stays false and the corpse or node
// that owns the loot never clears.
float ScalableDropRate(bool needsQuest, int32 itemMaxCount, float rate);

// Maps a loot source to the Rate.<Profession>.DropAmount config it is scaled by, or
// MAX_NUM_SERVER_CONFIGS when the source is not a profession one and must not be scaled.
//
// Two discriminators, because two stores each serve more than one profession:
//  - lockSkillType is the gathering LockType of a gameobject (GameObject::GetGatheringLockType),
//    telling ore veins, herbs and fishing pools apart within gameobject_loot_template;
//  - corpseLootSkill is the SkillType that opens a creature corpse
//    (CreatureTemplate::GetRequiredLootSkill), telling skinning from the corpses that are mined or
//    herbed instead, since all of them read skinning_loot_template.
// Either is 0 when the loot has no source of that kind.
ServerConfigs RateForLootSource(LootStore const& store, uint32 lockSkillType, uint32 corpseLootSkill);

struct Loot
{
    friend ByteBuffer& operator<<(ByteBuffer& b, LootView const& lv);

    [[nodiscard]] QuestItemMap const& GetPlayerQuestItems() const { return _lootingState ? _lootingState->PlayerQuestItems : _emptyQuestItemMap; }
    [[nodiscard]] QuestItemMap const& GetPlayerFFAItems() const { return _lootingState ? _lootingState->PlayerFFAItems : _emptyQuestItemMap; }
    [[nodiscard]] QuestItemMap const& GetPlayerNonQuestNonFFAConditionalItems() const { return _lootingState ? _lootingState->PlayerNonQuestNonFFAConditionalItems : _emptyQuestItemMap; }

    std::vector<LootItem> items;
    std::vector<LootItem> quest_items;
    ObjectGuid roundRobinPlayer;        // GUID of the player having the Round-Robin ownership for the loot. If 0, round robin owner has released.
    ObjectGuid lootOwnerGUID;

    // GUID of container that holds this loot (item_instance.entry), set for items that can be looted
    ObjectGuid containerGUID;
    ObjectGuid sourceWorldObjectGUID;
    GameObject* sourceGameObject{nullptr};

    // Rate.<Profession>.DropAmount resolved once per FillLoot, applied to every stack count in
    // AddItem. 1.0f for loot that is not profession loot.
    float professionDropRate{1.0f};
    uint32 gold;
    LootType loot_type{LOOT_NONE};      // required for achievement system
    uint8 unlootedCount{0};
    bool FinishedByRoll{false};         // a roll settled the last item on a corpse, Creature::Update finishes it

    Loot(uint32 _gold = 0) : gold(_gold) { }
    ~Loot() = default;

    Loot(Loot const&) = delete;
    Loot& operator=(Loot const&) = delete;
    Loot(Loot&&) = delete;
    Loot& operator=(Loot&&) = delete;

    // if loot becomes invalid this reference is used to inform the listener
    void addLootValidatorRef(LootValidatorRef* pLootValidatorRef)
    {
        EnsureLootingState().ValidatorRefMgr.insertFirst(pLootValidatorRef);
    }

    void clear()
    {
        _lootingState.reset();
        if (items.capacity())
            LootItemList().swap(items);

        if (quest_items.capacity())
            LootItemList().swap(quest_items);

        gold = 0;
        unlootedCount = 0;
        roundRobinPlayer.Clear();
        loot_type = LOOT_NONE;
        FinishedByRoll = false;
        professionDropRate = 1.0f;
    }

    [[nodiscard]] bool empty() const { return items.empty() && gold == 0; }
    [[nodiscard]] bool isLooted() const { return gold == 0 && unlootedCount == 0 && !HasPendingDeferredLoot(); }

    void NotifyItemRemoved(uint8 lootIndex);
    void NotifyQuestItemRemoved(uint8 questIndex);
    void NotifyMoneyRemoved();
    void AddLooter(ObjectGuid GUID) { EnsureLootingState().PlayersLooting.insert(GUID); }
    void RemoveLooter(ObjectGuid GUID)
    {
        if (_lootingState)
            _lootingState->PlayersLooting.erase(GUID);
    }
    // clear() empties the list too, so a player has to open the loot again after it
    [[nodiscard]] bool HasLooter(ObjectGuid guid) const { return _lootingState && _lootingState->PlayersLooting.contains(guid); }
    [[nodiscard]] bool HasLootingState() const { return _lootingState != nullptr; }

    void generateMoneyLoot(uint32 minAmount, uint32 maxAmount);
    bool FillLoot(uint32 lootId, LootStore const& store, Player* lootOwner, bool personal, bool noEmptyError = false, uint16 lootMode = LOOT_MODE_DEFAULT, WorldObject* lootSource = nullptr);

    // Inserts the item into the loot (called by LootTemplate processors)
    void AddItem(LootStoreItem const& item);

    // Lowers unlootedCount for a taken item, unless it was never counted because nobody online could loot it when
    // the loot was generated or loaded. For a container, only its owner is checked
    void LowerUnlootedCount(LootItem const& item);

    // Counts the items left that nobody online could loot when the loot was generated, but that a group member
    // near lootSource can get now, or that players of any group are still rolling for. Without a group, only the
    // items being rolled for are counted. Call it before isLooted() clears the loot.
    void CountItemsForGroup(Group const* group, WorldObject const* lootSource);

    // Takes back the count of a quest or conditional item that a roll left behind and that no player has listed,
    // unless masterLooter (null without Master Loot) can still take it
    void UncountUnlistedItem(uint32 slot, Player const* masterLooter);

    // Whether a player still has the loot window of sourceWorldObjectGUID open
    [[nodiscard]] bool HasOpenWindow() const;

    LootItem* LootItemInSlot(uint32 lootslot, Player* player, QuestItem** qitem = nullptr,
                             QuestItem** ffaitem = nullptr, QuestItem** conditem = nullptr,
                             bool checkAllowed = true);
    uint32 GetMaxSlotInLootFor(Player* player) const;
    // Slot of an item in the player's loot window. Items come first (slot is their index), then the quest items the
    // player has listed. Quest items not listed for the player (slot is items.size() + index) get the free slots after
    // them, so no two items share a slot.
    [[nodiscard]] uint32 GetSlotFor(uint32 slot, ObjectGuid playerGuid) const;
    // A group roll for the item is running (slot is Roll::itemSlot)
    [[nodiscard]] bool IsRolledFor(uint32 slot) const;
    [[nodiscard]] bool hasItemForAll() const;
    bool hasItemFor(Player* player) const;
    [[nodiscard]] bool hasOverThresholdItem() const;
    // lootSource is the looted creature or gameobject when the loot follows group rules, nullptr for personal loot.
    // Under Master Loot, the master looter's list keeps a quest item they cannot loot only if a master-loot candidate
    // of lootSource can loot it.
    void FillNotNormalLootFor(Player* player, WorldObject const* lootSource = nullptr);

    // Returns whether any deferred looter is still waiting for FFA, quest or conditional loot on this object
    [[nodiscard]] bool HasDeferredLooters() const { return _lootingState && !_lootingState->DeferredLooters.empty(); }
    // Removes a player who declined or left with a pending bind from deferred and BoP-trade looters.
    // Returns true if the player was holding the object open for deferred FFA loot.
    bool RemoveAllowedLooter(ObjectGuid guid);
    // Fills FFA, quest and conditional loot once for a deferred looter now on the loot source's map
    void FillDeferredLootFor(Player* player, WorldObject const* lootSource = nullptr);

private:
    [[nodiscard]] bool HasPendingDeferredLoot() const;
    QuestItemList* FillFFALoot(Player* player);
    QuestItemList* FillQuestLoot(Player* player, WorldObject const* lootSource);
    QuestItemList* FillNonQuestNonFFAConditionalLoot(Player* player);

    // Running roll of any group for the item, null if there is none (slot is Roll::itemSlot)
    [[nodiscard]] Roll const* GetRollFor(uint32 slot) const;

    typedef GuidSet PlayersLootingSet;

    struct LootingState
    {
        PlayersLootingSet PlayersLooting;
        QuestItemMap PlayerQuestItems;
        QuestItemMap PlayerFFAItems;
        QuestItemMap PlayerNonQuestNonFFAConditionalItems;
        GuidUnorderedSet DeferredLooters;
        GuidUnorderedSet HoldingDeferredLooters;

        // All rolls are registered here. They need to know, when the loot is not valid anymore
        LootValidatorRefMgr ValidatorRefMgr;

        ~LootingState()
        {
            for (auto const& [guid, list] : PlayerQuestItems)
                delete list;

            for (auto const& [guid, list] : PlayerFFAItems)
                delete list;

            for (auto const& [guid, list] : PlayerNonQuestNonFFAConditionalItems)
                delete list;
        }
    };

    LootingState& EnsureLootingState()
    {
        if (!_lootingState)
            _lootingState = std::make_unique<LootingState>();

        return *_lootingState;
    }

    static QuestItemMap const _emptyQuestItemMap;

    std::unique_ptr<LootingState> _lootingState;
};

struct LootView
{
    Loot& loot;
    Player* viewer;
    PermissionTypes permission;
    LootView(Loot& _loot, Player* _viewer, PermissionTypes _permission = ALL_PERMISSION)
        : loot(_loot), viewer(_viewer), permission(_permission) {}
};

#endif
