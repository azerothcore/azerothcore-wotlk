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

#ifndef SpellHistory_h__
#define SpellHistory_h__

#include "DatabaseEnvFwd.h"
#include "GameTime.h"
#include "Optional.h"
#include "SharedDefines.h"
#include <atomic>
#include <map>
#include <memory>
#include <unordered_map>
#include <vector>

class Item;
class Pet;
class Player;
class Spell;
class SpellInfo;
class Unit;
class WorldPacket;

class AC_GAME_API SpellHistory
{
public:
    typedef std::chrono::system_clock Clock;

    struct CooldownEntry
    {
        uint32 SpellId = 0;
        Clock::time_point CooldownEnd;
        uint32 ItemId = 0;
        uint32 CategoryId = 0;
        Clock::time_point CategoryEnd;
        bool OnHold = false;
        uint32 SpectatorDuration = 0; // cooldown length announced to arena spectators, 0 when not announced
    };

    // Keyed as the client keys them: by spell and, for a use-spell item enchantment, by the item entry that owns it.
    // The item is 0 for the cooldown of the spell itself.
    struct SpellCooldownKey
    {
        uint32 SpellId = 0;
        uint32 ItemId = 0;

        bool operator<(SpellCooldownKey const& other) const
        {
            return SpellId != other.SpellId ? SpellId < other.SpellId : ItemId < other.ItemId;
        }
    };

    // Ordered: a spell's entries stay adjacent for the per-spell resets
    typedef std::map<SpellCooldownKey, CooldownEntry> CooldownStorageType;
    // Keyed by CategoryKey: unrelated spells share category ids across spell families and between item and spell sources
    typedef std::unordered_map<uint64 /*CategoryKey*/, CooldownEntry*> CategoryCooldownStorageType;
    typedef std::unordered_map<uint32 /*categoryId*/, Clock::time_point> GlobalCooldownStorageType;

    explicit SpellHistory(Unit* owner) : _owner(owner), _schoolLockouts() { }

    template<class OwnerType>
    void LoadFromDB(PreparedQueryResult cooldownsResult);

    template<class OwnerType>
    void SaveToDB(CharacterDatabaseTransaction trans);

    void Update();

    void HandleCooldowns(SpellInfo const* spellInfo, Item const* item, Spell* spell = nullptr);
    void HandleCooldowns(SpellInfo const* spellInfo, uint32 itemID, Spell* spell = nullptr);
    [[nodiscard]] bool IsReady(SpellInfo const* spellInfo, uint32 itemId = 0, bool ignoreCategoryCooldown = false) const;

    // Writes the cooldown list of SMSG_INITIAL_SPELLS (Player) or of the pet/vehicle spell bar (Pet)
    template<class OwnerType>
    void WritePacket(WorldPacket& packet) const;

    // Cooldowns
    static Clock::duration const InfinityCooldownDelay;  // used for set "infinity cooldowns" for spells and check

    void StartCooldown(SpellInfo const* spellInfo, uint32 itemId, Spell* spell = nullptr, bool onHold = false);
    void SendCooldownEvent(SpellInfo const* spellInfo, uint32 itemId = 0, Spell* spell = nullptr, bool startCooldown = true);

    template<class Type, class Period>
    void AddCooldown(uint32 spellId, uint32 itemId, std::chrono::duration<Type, Period> cooldownDuration,
        bool perItemCooldown = false)
    {
        Clock::time_point now = GameTime::GetSystemTime();
        AddCooldown(spellId, itemId, now + std::chrono::duration_cast<Clock::duration>(cooldownDuration), 0, now,
            false, perItemCooldown);
    }

    // perItemCooldown blocks only the item entry that owns the cooldown
    void AddCooldown(uint32 spellId, uint32 itemId, Clock::time_point cooldownEnd, uint32 categoryId,
        Clock::time_point categoryEnd, bool onHold = false, bool perItemCooldown = false);
    // Announces a player's cooldown to arena spectators when its length is in the range they track
    void AnnounceToSpectators(SpellCooldownKey const& key, uint32 durationMs);
    void ModifyCooldown(uint32 spellId, int32 cooldownModMs);
    void ResetCooldown(uint32 spellId, bool update = false);
    void ResetCooldown(CooldownStorageType::iterator& itr, bool update = false);
    template<typename Predicate>
    void ResetCooldowns(Predicate predicate, bool update = false)
    {
        std::vector<int32> resetCooldowns;
        resetCooldowns.reserve(_spellCooldowns.size());
        for (auto itr = _spellCooldowns.begin(); itr != _spellCooldowns.end();)
        {
            if (predicate(itr))
            {
                // a spell held by several items is cleared once; its entries are adjacent
                if (resetCooldowns.empty() || resetCooldowns.back() != int32(itr->first.SpellId))
                    resetCooldowns.push_back(int32(itr->first.SpellId));

                ResetCooldown(itr, false);
            }
            else
                ++itr;
        }

        if (update && !resetCooldowns.empty())
            SendClearCooldowns(resetCooldowns);
    }

    void ResetAllCooldowns();
    [[nodiscard]] bool HasCooldown(SpellInfo const* spellInfo, uint32 itemId = 0, bool ignoreCategoryCooldown = false) const;
    [[nodiscard]] bool HasCooldown(uint32 spellId, uint32 itemId = 0, bool ignoreCategoryCooldown = false) const;
    [[nodiscard]] bool HasItemCooldown(uint32 spellId, uint32 itemId) const;
    [[nodiscard]] uint32 GetRemainingCooldown(SpellInfo const* spellInfo, uint32 itemId = 0) const;
    [[nodiscard]] uint32 GetRemainingCooldown(uint32 spellId) const;

    // School lockouts
    void SetSchoolLockout(SpellSchoolMask schoolMask, uint32 lockoutTime); // only the lock, without the cooldowns
    void LockSpellSchool(SpellSchoolMask schoolMask, uint32 lockoutTime);
    [[nodiscard]] bool IsSchoolLocked(SpellSchoolMask schoolMask) const;
    void ResetSchoolLockouts();

    // Global cooldown
    [[nodiscard]] bool HasGlobalCooldown(SpellInfo const* spellInfo) const;
    [[nodiscard]] uint32 GetRemainingGlobalCooldown(SpellInfo const* spellInfo) const;
    Clock::time_point AddGlobalCooldown(SpellInfo const* spellInfo, uint32 duration,
        Optional<Clock::time_point> earliestStart = {});
    // End of the running global cooldown, zero if there never was one
    [[nodiscard]] Clock::time_point GetGlobalCooldownEnd(SpellInfo const* spellInfo) const;
    void CancelGlobalCooldown(SpellInfo const* spellInfo);

    static void GetCooldownDurations(SpellInfo const* spellInfo, uint32 itemId, int32* cooldown, uint32* categoryId, int32* categoryCooldown);
    [[nodiscard]] static bool IsCooldownStartedOnEvent(SpellInfo const* spellInfo, uint32 itemId);

    [[nodiscard]] CooldownStorageType const& GetSpellCooldowns() const { return _spellCooldowns; }
    [[nodiscard]] CooldownStorageType::size_type GetCooldownsSizeForPacket() const { return _spellCooldowns.size(); }
    void SaveCooldownStateBeforeDuel();
    void RestoreCooldownStateAfterDuel();

private:
    Player* GetPlayerOwner() const;
    void SendClearCooldowns(std::vector<int32> const& cooldowns) const;
    void SendCreatureCooldowns(SpellInfo const* spellInfo, uint32 categoryId) const;
    [[nodiscard]] CooldownEntry const* GetBlockingCategoryCooldown(SpellInfo const* spellInfo, uint32 itemId) const;
    // The cooldown of this spell for this item, then the cooldown of the spell itself
    [[nodiscard]] CooldownEntry const* FindSpellCooldown(uint32 spellId, uint32 itemId) const;
    // First entry of the spell's block, its own entry when it has one
    [[nodiscard]] CooldownStorageType::iterator FirstCooldownOfSpell(uint32 spellId);
    [[nodiscard]] CooldownStorageType::const_iterator FirstCooldownOfSpell(uint32 spellId) const;
    static uint64 CategoryKey(uint32 categoryId, uint32 spellId, uint32 itemId);
    // The only way to add an entry: it flags the owner, or Unit::Update would never expire it
    CooldownEntry& GetOrAddCooldown(SpellCooldownKey const& key);
    void LinkCategoryCooldown(CooldownEntry& entry);
    void UnlinkCategoryCooldown(CooldownEntry const& entry);
    CooldownStorageType::iterator EraseCooldown(CooldownStorageType::iterator itr)
    {
        UnlinkCategoryCooldown(itr->second);
        ++_cooldownsDirtyGen;
        return _spellCooldowns.erase(itr);
    }

    [[nodiscard]] bool IsCooldownsDirty() const
    {
        uint64 const savedGen = _cooldownsSavedGen ? _cooldownsSavedGen->load(std::memory_order_acquire) : 0;
        return _cooldownsDirtyGen != savedGen;
    }

    Unit* _owner;
    CooldownStorageType _spellCooldowns;
    CooldownStorageType _spellCooldownsBeforeDuel;
    CategoryCooldownStorageType _categoryCooldowns;
    Clock::time_point _schoolLockouts[MAX_SPELL_SCHOOL];
    GlobalCooldownStorageType _globalCooldowns;
    uint64 _cooldownsDirtyGen{0};
    std::shared_ptr<std::atomic<uint64>> _cooldownsSavedGen;

    template<class T>
    struct PersistenceHelper { };
};

template<> AC_GAME_API void SpellHistory::WritePacket<Pet>(WorldPacket& packet) const;
template<> AC_GAME_API void SpellHistory::WritePacket<Player>(WorldPacket& packet) const;

#endif // SpellHistory_h__
