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

#ifndef ACORE_LOOTSTORE_H
#define ACORE_LOOTSTORE_H

#include "Define.h"
#include "LootMgr.h"
#include <set>
#include <unordered_map>
#include <vector>

class LootTemplate;

typedef std::unordered_map<uint32, LootTemplate*> LootTemplateMap;

typedef std::set<uint32> LootIdSet;

class LootStore
{
public:
    explicit LootStore(char const* name, char const* entryName, bool ratesAllowed)
        : _name(name), _entryName(entryName), _ratesAllowed(ratesAllowed) {}

    virtual ~LootStore() { Clear(); }

    uint32 LoadAndCollectLootIds(LootIdSet& ids_set);
    void ResetConditions();

    void Verify() const;
    void CheckLootRefs(LootIdSet* ref_set = nullptr) const; // check existence reference and remove it from ref_set
    void ReportUnusedIds(LootIdSet const& ids_set) const;
    void ReportNonExistingId(uint32 lootId) const;
    void ReportNonExistingId(uint32 lootId, char const* ownerType, uint32 ownerId) const;
    void ReportInvalidCount(uint32 lootId, char const* ownerType, uint32 ownerId, uint32 itemId,
        uint8 minCount, uint8 maxCount) const;

    [[nodiscard]] bool HaveLootFor(uint32 loot_id) const
    {
        return _lootTemplates.find(loot_id) != _lootTemplates.end();
    }
    [[nodiscard]] bool HaveQuestLootFor(uint32 loot_id) const;
    bool HaveQuestLootForPlayer(uint32 loot_id, Player const* player) const;

    [[nodiscard]] LootTemplate const* GetLootFor(uint32 loot_id) const;
    [[nodiscard]] LootTemplate* GetLootForConditionFill(uint32 loot_id) const;

    [[nodiscard]] char const* GetName() const { return _name; }
    [[nodiscard]] char const* GetEntryName() const { return _entryName; }
    [[nodiscard]] bool IsRatesAllowed() const { return _ratesAllowed; }

    friend class EncounterParticipantBindTest;
    friend class LootTemplateCollectItemIdsTest;
    friend class LootQuestReferenceTest;
    friend class LootItemStorageTest;
    friend class SpellExecuteLogTest;
    friend class FishingBobberTest;
protected:
    uint32 LoadLootTable();
    void Clear();
private:
    LootTemplateMap _lootTemplates;
    char const* _name;
    char const* _entryName;
    bool _ratesAllowed;
};

class LootTemplate
{
    class LootGroup;                        // A set of loot definitions for items (refs are not allowed inside)
    typedef std::vector<LootGroup*> LootGroups;

public:
    LootTemplate() = default;
    ~LootTemplate();

    // Adds an entry to the group (at loading stage)
    void AddEntry(LootStoreItem* item);
    // Rolls for every item in the template and adds the rolled items the the loot
    void Process(Loot& loot, LootStore const& store, uint16 lootMode, Player const* player,
        uint8 groupId = 0, bool isTopLevel = true, bool personal = false) const;
    void CopyConditions(std::vector<Condition*> conditions);
    bool CopyConditions(LootItem* li, uint32 conditionLootId = 0) const;

    // True if template includes at least 1 quest drop entry
    [[nodiscard]] bool HasQuestDrop() const;
    // True if template includes at least 1 quest drop for an active quest of the player
    bool HasQuestDropForPlayer(Player const* player) const;

    // Checks integrity of the template
    void Verify(LootStore const& store, uint32 Id) const;
    void CheckLootRefs(LootStore const& lootstore, uint32 Id, LootIdSet* ref_set) const;
    bool addConditionItem(Condition* cond);
    [[nodiscard]] bool isReference(uint32 id) const;

    // Appends every item id this template can produce to itemIds without clearing it. Covers
    // ungrouped and grouped entries and referenced templates, recursively; cycles are skipped.
    // Items gated by conditions, loot mode or quests are included. No chance rolls: answers
    // "what can this ever drop", not "what drops this time".
    void CollectItemIds(std::set<uint32>& itemIds) const;

private:
    static void CollectItemIdsFromList(LootStoreItemList const& list, std::set<uint32>& itemIds,
                                       std::set<LootTemplate const*>& visited);
    void CollectItemIds(std::set<uint32>& itemIds, std::set<LootTemplate const*>& visited) const;

    LootStoreItemList _entries;             // not grouped only
    LootGroups        _groups;              // groups have own (optimised) processing, grouped entries go there

    // Objects of this class must never be copied, we are storing pointers in container
    LootTemplate(LootTemplate const&);
    LootTemplate& operator=(LootTemplate const&);
};

extern LootStore LootTemplates_Creature;
extern LootStore LootTemplates_Fishing;
extern LootStore LootTemplates_Gameobject;
extern LootStore LootTemplates_Item;
extern LootStore LootTemplates_Mail;
extern LootStore LootTemplates_Milling;
extern LootStore LootTemplates_Pickpocketing;
extern LootStore LootTemplates_Reference;
extern LootStore LootTemplates_Skinning;
extern LootStore LootTemplates_Disenchant;
extern LootStore LootTemplates_Prospecting;
extern LootStore LootTemplates_Spell;
extern LootStore LootTemplates_Player;

void LoadLootTemplates_Creature();
void LoadLootTemplates_Fishing();
void LoadLootTemplates_Gameobject();
void LoadLootTemplates_Item();
void LoadLootTemplates_Mail();
void LoadLootTemplates_Milling();
void LoadLootTemplates_Pickpocketing();
void LoadLootTemplates_Skinning();
void LoadLootTemplates_Disenchant();
void LoadLootTemplates_Prospecting();

void LoadLootTemplates_Spell();
void LoadLootTemplates_Reference();

void LoadLootTemplates_Player();

inline void LoadLootTables()
{
    LoadLootTemplates_Creature();
    LoadLootTemplates_Fishing();
    LoadLootTemplates_Gameobject();
    LoadLootTemplates_Item();
    LoadLootTemplates_Mail();
    LoadLootTemplates_Milling();
    LoadLootTemplates_Pickpocketing();
    LoadLootTemplates_Skinning();
    LoadLootTemplates_Disenchant();
    LoadLootTemplates_Prospecting();
    LoadLootTemplates_Spell();

    LoadLootTemplates_Reference();

    LoadLootTemplates_Player();
}

#endif
