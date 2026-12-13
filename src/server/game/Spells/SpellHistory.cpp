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

#include "SpellHistory.h"
#include "ArenaSpectator.h"
#include "DBCStores.h"
#include "DatabaseEnv.h"
#include "Item.h"
#include "ObjectMgr.h"
#include "Pet.h"
#include "Player.h"
#include "Spell.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include <set>

SpellHistory::Clock::duration const SpellHistory::InfinityCooldownDelay = std::chrono::duration_cast<SpellHistory::Clock::duration>(std::chrono::seconds(MONTH));

template<>
struct SpellHistory::PersistenceHelper<Player>
{
    static CharacterDatabaseStatements const CooldownsDeleteStatement = CHAR_DEL_CHAR_SPELL_COOLDOWN;
    static CharacterDatabaseStatements const CooldownsInsertStatement = CHAR_INS_CHAR_SPELL_COOLDOWN;

    static void SetIdentifier(PreparedStatementBase* stmt, uint8 index, Unit* owner) { stmt->SetData(index, owner->GetGUID().GetCounter()); }

    static bool ReadCooldown(Field* fields, uint32* spellId, CooldownEntry* cooldownEntry)
    {
        *spellId = fields[0].Get<uint32>();
        if (!sSpellMgr->GetSpellInfo(*spellId))
            return false;

        cooldownEntry->SpellId = *spellId;
        cooldownEntry->CooldownEnd = Clock::from_time_t(time_t(fields[2].Get<uint32>()));
        cooldownEntry->ItemId = fields[1].Get<uint32>();
        cooldownEntry->CategoryId = fields[3].Get<uint32>();
        cooldownEntry->CategoryEnd = Clock::from_time_t(time_t(fields[4].Get<uint32>()));
        return true;
    }

    static void WriteCooldown(PreparedStatementBase* stmt, uint8& index, CooldownStorageType::value_type const& cooldown)
    {
        stmt->SetData(index++, cooldown.first);
        stmt->SetData(index++, cooldown.second.ItemId);
        stmt->SetData(index++, uint32(Clock::to_time_t(cooldown.second.CooldownEnd)));
        stmt->SetData(index++, cooldown.second.CategoryId);
        stmt->SetData(index++, uint32(Clock::to_time_t(cooldown.second.CategoryEnd)));
    }
};

template<>
struct SpellHistory::PersistenceHelper<Pet>
{
    static CharacterDatabaseStatements const CooldownsDeleteStatement = CHAR_DEL_PET_SPELL_COOLDOWNS;
    static CharacterDatabaseStatements const CooldownsInsertStatement = CHAR_INS_PET_SPELL_COOLDOWN;

    static void SetIdentifier(PreparedStatementBase* stmt, uint8 index, Unit* owner) { stmt->SetData(index, owner->GetCharmInfo()->GetPetNumber()); }

    static bool ReadCooldown(Field* fields, uint32* spellId, CooldownEntry* cooldownEntry)
    {
        *spellId = fields[0].Get<uint32>();
        if (!sSpellMgr->GetSpellInfo(*spellId))
            return false;

        cooldownEntry->SpellId = *spellId;
        cooldownEntry->CooldownEnd = Clock::from_time_t(time_t(fields[1].Get<uint32>()));
        cooldownEntry->ItemId = 0;
        cooldownEntry->CategoryId = fields[2].Get<uint32>();
        cooldownEntry->CategoryEnd = Clock::from_time_t(time_t(fields[3].Get<uint32>()));
        return true;
    }

    static void WriteCooldown(PreparedStatementBase* stmt, uint8& index, CooldownStorageType::value_type const& cooldown)
    {
        stmt->SetData(index++, cooldown.first);
        stmt->SetData(index++, uint32(Clock::to_time_t(cooldown.second.CooldownEnd)));
        stmt->SetData(index++, cooldown.second.CategoryId);
        stmt->SetData(index++, uint32(Clock::to_time_t(cooldown.second.CategoryEnd)));
    }
};

template<class OwnerType>
void SpellHistory::LoadFromDB(PreparedQueryResult cooldownsResult)
{
    typedef PersistenceHelper<OwnerType> StatementInfo;

    if (cooldownsResult)
    {
        do
        {
            uint32 spellId;
            CooldownEntry cooldown;
            if (StatementInfo::ReadCooldown(cooldownsResult->Fetch(), &spellId, &cooldown))
            {
                CooldownEntry& entry = _spellCooldowns[spellId];
                entry = cooldown;
                LinkCategoryCooldown(entry);
            }
        } while (cooldownsResult->NextRow());
    }
}

template<class OwnerType>
void SpellHistory::SaveToDB(CharacterDatabaseTransaction trans)
{
    typedef PersistenceHelper<OwnerType> StatementInfo;

    uint8 index = 0;
    CharacterDatabasePreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(StatementInfo::CooldownsDeleteStatement);
    StatementInfo::SetIdentifier(stmt, index++, _owner);
    trans->Append(stmt);

    for (auto const& p : _spellCooldowns)
    {
        if (!p.second.OnHold)
        {
            index = 0;
            stmt = CharacterDatabase.GetPreparedStatement(StatementInfo::CooldownsInsertStatement);
            StatementInfo::SetIdentifier(stmt, index++, _owner);
            StatementInfo::WriteCooldown(stmt, index, p);
            trans->Append(stmt);
        }
    }
}

void SpellHistory::Update()
{
    Clock::time_point now = GameTime::GetSystemTime();
    for (auto itr = _categoryCooldowns.begin(); itr != _categoryCooldowns.end();)
    {
        if (itr->second->CategoryEnd < now)
            itr = _categoryCooldowns.erase(itr);
        else
            ++itr;
    }

    for (auto itr = _spellCooldowns.begin(); itr != _spellCooldowns.end();)
    {
        if (itr->second.CooldownEnd < now)
            itr = EraseCooldown(itr);
        else
            ++itr;
    }
}

void SpellHistory::HandleCooldowns(SpellInfo const* spellInfo, Item const* item, Spell* spell /*= nullptr*/)
{
    HandleCooldowns(spellInfo, item ? item->GetEntry() : 0, spell);
}

void SpellHistory::HandleCooldowns(SpellInfo const* spellInfo, uint32 itemID, Spell* spell /*= nullptr*/)
{
    if (Player* player = _owner->ToPlayer())
    {
        // potions start cooldown until exiting combat
        if (ItemTemplate const* itemTemplate = sObjectMgr->GetItemTemplate(itemID))
        {
            if (itemTemplate->IsPotion() || spellInfo->IsCooldownStartedOnEvent())
            {
                player->SetLastPotionId(itemID);
                return;
            }
        }
    }

    if (spellInfo->IsCooldownStartedOnEvent() || spellInfo->IsPassive())
        return;

    // Triggered casts start no cooldown, unless an item was used (Reincarnation relies on this)
    if (spell && ((spell->IsIgnoringCooldowns() && !itemID) || spell->HasTriggeredCastFlag(TRIGGERED_IGNORE_EFFECTS)))
        return;

    StartCooldown(spellInfo, itemID, spell);
}

bool SpellHistory::IsReady(SpellInfo const* spellInfo, uint32 itemId /*= 0*/, bool ignoreCategoryCooldown /*= false*/) const
{
    if (spellInfo->PreventionType == SPELL_PREVENTION_TYPE_SILENCE)
        if (IsSchoolLocked(spellInfo->GetSchoolMask()))
            return false;

    if (HasCooldown(spellInfo->Id, itemId, ignoreCategoryCooldown))
        return false;

    return true;
}

template<>
void SpellHistory::WritePacket<Pet>(WorldPacket& packet) const
{
    Clock::time_point now = GameTime::GetSystemTime();

    uint8 cooldownsCount = uint8(_spellCooldowns.size());
    packet << uint8(cooldownsCount);

    for (auto const& spellCooldown : _spellCooldowns)
    {
        packet << uint32(spellCooldown.first);              // spell ID
        packet << uint16(spellCooldown.second.CategoryId);  // spell category

        // send infinity cooldown in special format
        if (spellCooldown.second.OnHold)
        {
            packet << uint32(1);                            // cooldown
            packet << uint32(0x80000000);                   // category cooldown
            continue;
        }

        std::chrono::milliseconds cooldownDuration = std::chrono::duration_cast<std::chrono::milliseconds>(spellCooldown.second.CooldownEnd - now);
        if (cooldownDuration.count() <= 0)
        {
            packet << uint32(0);
            packet << uint32(0);
            continue;
        }

        // The own recovery outlasting the category one is sent too, as in WritePacket<Player>
        std::chrono::milliseconds categoryDuration = std::chrono::duration_cast<std::chrono::milliseconds>(spellCooldown.second.CategoryEnd - now);
        packet << uint32(cooldownDuration > categoryDuration ? cooldownDuration.count() : 0);
        packet << uint32(categoryDuration.count() > 0 ? categoryDuration.count() : 0);
    }
}

template<>
void SpellHistory::WritePacket<Player>(WorldPacket& packet) const
{
    Clock::time_point now = GameTime::GetSystemTime();

    std::size_t countPos = packet.wpos();
    uint16 cooldownsCount = 0;
    packet << uint16(cooldownsCount);

    for (auto const& spellCooldown : _spellCooldowns)
    {
        uint32 recoveryTime = 0;
        uint32 categoryRecoveryTime = 0;

        if (!spellCooldown.second.OnHold)
        {
            std::chrono::milliseconds cooldownDuration = std::chrono::duration_cast<std::chrono::milliseconds>(spellCooldown.second.CooldownEnd - now);
            if (cooldownDuration.count() <= 0)
                continue;

            std::chrono::milliseconds categoryDuration = std::chrono::duration_cast<std::chrono::milliseconds>(spellCooldown.second.CategoryEnd - now);
            if (categoryDuration.count() >= 0)
                categoryRecoveryTime = uint32(categoryDuration.count());

            if (cooldownDuration > categoryDuration)
                recoveryTime = uint32(cooldownDuration.count());
        }

        packet << uint32(spellCooldown.first);
        packet << uint16(spellCooldown.second.ItemId);      // cast item id
        packet << uint16(spellCooldown.second.CategoryId);  // spell category

        // send infinity cooldown in special format
        if (spellCooldown.second.OnHold)
        {
            packet << uint32(1);                            // cooldown
            packet << uint32(0x80000000);                   // category cooldown
        }
        else
        {
            packet << uint32(recoveryTime);
            packet << uint32(categoryRecoveryTime);
        }

        ++cooldownsCount;
    }

    packet.put<uint16>(countPos, cooldownsCount);
}

void SpellHistory::StartCooldown(SpellInfo const* spellInfo, uint32 itemId, Spell* spell /*= nullptr*/, bool onHold /*= false*/)
{
    // init cooldown values
    uint32 categoryId = 0;
    int32 cooldown = -1;
    int32 categoryCooldown = -1;

    GetCooldownDurations(spellInfo, itemId, &cooldown, &categoryId, &categoryCooldown);

    Clock::time_point curTime = GameTime::GetSystemTime();
    Clock::time_point catrecTime;
    Clock::time_point recTime;
    bool needsCooldownPacket = false;

    // overwrite time for selected category
    if (onHold)
    {
        // use +MONTH as infinite cooldown marker
        catrecTime = categoryCooldown > 0 ? (curTime + InfinityCooldownDelay) : curTime;
        recTime = cooldown > 0 ? (curTime + InfinityCooldownDelay) : catrecTime;
    }
    else
    {
        // shoot spells used equipped item cooldown values already assigned in GetAttackTime(RANGED_ATTACK)
        // prevent 0 cooldowns set by another way
        if (cooldown <= 0 && categoryCooldown <= 0 && (categoryId == 76 || (spellInfo->IsAutoRepeatRangedSpell() && spellInfo->Id != 75)))
            cooldown = _owner->GetAttackTime(RANGED_ATTACK);

        // Now we have cooldown data (if found any), time to apply mods
        if (Player* modOwner = _owner->GetSpellModOwner())
        {
            if (cooldown > 0)
                modOwner->ApplySpellMod(spellInfo->Id, SPELLMOD_COOLDOWN, cooldown, spell);

            if (categoryCooldown > 0 && !spellInfo->HasAttribute(SPELL_ATTR6_NO_CATEGORY_COOLDOWN_MODS))
                modOwner->ApplySpellMod(spellInfo->Id, SPELLMOD_COOLDOWN, categoryCooldown, spell);
        }

        if (int32 cooldownMod = _owner->GetTotalAuraModifier(SPELL_AURA_MOD_COOLDOWN))
        {
            // Apply SPELL_AURA_MOD_COOLDOWN only to own spells
            Player* playerOwner = GetPlayerOwner();
            if (!playerOwner || playerOwner->HasSpell(spellInfo->Id))
            {
                needsCooldownPacket = true;
                cooldown += cooldownMod * IN_MILLISECONDS;   // SPELL_AURA_MOD_COOLDOWN does not affect category cooldows, verified with shaman shocks
            }
        }

        // replace negative cooldowns by 0
        if (cooldown < 0)
            cooldown = 0;

        if (categoryCooldown < 0)
            categoryCooldown = 0;

        // no cooldown after applying spell mods
        if (cooldown == 0 && categoryCooldown == 0)
            return;

        catrecTime = categoryCooldown ? curTime + std::chrono::duration_cast<Clock::duration>(std::chrono::milliseconds(categoryCooldown)) : curTime;
        recTime = cooldown ? curTime + std::chrono::duration_cast<Clock::duration>(std::chrono::milliseconds(cooldown)) : catrecTime;
    }

    // self spell cooldown
    if (recTime != curTime)
    {
        AddCooldown(spellInfo->Id, itemId, recTime, categoryId, catrecTime, onHold);

        if (needsCooldownPacket)
        {
            if (Player* playerOwner = GetPlayerOwner())
            {
                WorldPacket data;
                _owner->BuildCooldownPacket(data, SPELL_COOLDOWN_FLAG_NONE, spellInfo->Id, uint32(cooldown));
                playerOwner->SendDirectMessage(&data);
            }
        }

        if (!onHold)
        {
            AnnounceToSpectators(spellInfo->Id, uint32(std::chrono::duration_cast<std::chrono::milliseconds>(recTime - curTime).count()));

            // The client applies DBC category cooldowns itself; spells with modded category cooldowns need them sent
            if (categoryCooldown && spellInfo->HasAttribute(SPELL_ATTR0_CU_FORCE_SEND_CATEGORY_COOLDOWNS))
            {
                if (Player* playerOwner = GetPlayerOwner())
                {
                    PacketCooldowns categoryCooldowns;
                    SpellCategoryStore::const_iterator categoryItr = sSpellsByCategoryStore.find(categoryId);
                    if (categoryItr != sSpellsByCategoryStore.end())
                    {
                        for (auto const& [itemBased, categorySpellId] : categoryItr->second)
                        {
                            if (categorySpellId == spellInfo->Id || (itemId != 0) != itemBased)
                                continue;

                            SpellInfo const* categorySpellInfo = sSpellMgr->GetSpellInfo(categorySpellId);
                            if (!categorySpellInfo || categorySpellInfo->SpellFamilyName != spellInfo->SpellFamilyName)
                                continue;

                            categoryCooldowns[categorySpellId] = uint32(categoryCooldown);
                        }
                    }

                    if (!categoryCooldowns.empty())
                    {
                        WorldPacket data;
                        _owner->BuildCooldownPacket(data, SPELL_COOLDOWN_FLAG_NONE, categoryCooldowns);
                        playerOwner->SendDirectMessage(&data);
                    }
                }
            }
        }

        if (!onHold && !_owner->IsPlayer())
            SendCreatureCooldowns(spellInfo, categoryId);
    }
}

void SpellHistory::SendCooldownEvent(SpellInfo const* spellInfo, uint32 itemId /*= 0*/, Spell* spell /*= nullptr*/, bool startCooldown /*= true*/)
{
    // .cheat cooldown resets cooldowns at cast, but cooldowns started on event (e.g. aura removal) only start here.
    // The event still goes out to release the client's hold, then the clear cancels the timer it starts.
    bool const cheatCooldown = startCooldown && _owner->IsPlayer() && _owner->ToPlayer()->GetCommandStatus(CHEAT_COOLDOWN);
    auto startOrClearCooldown = [&](SpellInfo const* cooldownSpellInfo)
    {
        if (!cheatCooldown)
        {
            if (startCooldown)
                StartCooldown(cooldownSpellInfo, itemId, spell);

            return;
        }

        ResetCooldown(cooldownSpellInfo->Id);

        // Potions keep no entry while held, so the clear is sent regardless
        if (Player* playerOwner = GetPlayerOwner())
            playerOwner->SendClearCooldown(cooldownSpellInfo->Id, _owner);
    };

    // Send activate cooldown timer (possible 0) at client side
    if (Player* player = GetPlayerOwner())
    {
        CooldownEntry const* categoryEntry = GetBlockingCategoryCooldown(spellInfo, itemId);
        if (categoryEntry && categoryEntry->SpellId != spellInfo->Id)
        {
            uint32 const categorySpellId = categoryEntry->SpellId;
            WorldPacket data(SMSG_COOLDOWN_EVENT, 4 + 8);
            data << uint32(categorySpellId);
            data << _owner->GetGUID();
            player->SendDirectMessage(&data);

            startOrClearCooldown(sSpellMgr->AssertSpellInfo(categorySpellId));
        }

        WorldPacket data(SMSG_COOLDOWN_EVENT, 4 + 8);
        data << uint32(spellInfo->Id);
        data << _owner->GetGUID();
        player->SendDirectMessage(&data);
    }

    // start cooldowns at server side, if any
    startOrClearCooldown(spellInfo);
}

void SpellHistory::AddCooldown(uint32 spellId, uint32 itemId, Clock::time_point cooldownEnd, uint32 categoryId, Clock::time_point categoryEnd, bool onHold /*= false*/)
{
    CooldownEntry& cooldownEntry = _spellCooldowns[spellId];
    UnlinkCategoryCooldown(cooldownEntry);

    cooldownEntry.SpellId = spellId;
    cooldownEntry.CooldownEnd = cooldownEnd;
    cooldownEntry.ItemId = itemId;
    cooldownEntry.CategoryId = categoryId;
    cooldownEntry.CategoryEnd = categoryEnd;
    cooldownEntry.OnHold = onHold;
    cooldownEntry.SpectatorDuration = 0;

    LinkCategoryCooldown(cooldownEntry);
}

void SpellHistory::AnnounceToSpectators(uint32 spellId, uint32 durationMs)
{
    Player* player = _owner->ToPlayer();
    if (!player || durationMs < SPECTATOR_COOLDOWN_MIN * IN_MILLISECONDS || durationMs > SPECTATOR_COOLDOWN_MAX * IN_MILLISECONDS)
        return;

    auto itr = _spellCooldowns.find(spellId);
    if (itr == _spellCooldowns.end() || !player->NeedSendSpectatorData() || (!itr->second.ItemId && !player->HasActiveSpell(spellId)))
        return;

    itr->second.SpectatorDuration = durationMs;
    ArenaSpectator::SendCommand_Cooldown(player->FindMap(), player->GetGUID(), "ACD", spellId, durationMs / IN_MILLISECONDS, durationMs / IN_MILLISECONDS);
}

void SpellHistory::ModifyCooldown(uint32 spellId, int32 cooldownModMs)
{
    auto itr = _spellCooldowns.find(spellId);
    if (!cooldownModMs || itr == _spellCooldowns.end())
        return;

    Clock::time_point now = GameTime::GetSystemTime();
    Clock::duration offset = std::chrono::duration_cast<Clock::duration>(std::chrono::milliseconds(cooldownModMs));
    if (itr->second.CooldownEnd + offset > now)
        itr->second.CooldownEnd += offset;
    else
        EraseCooldown(itr);

    if (Player* playerOwner = GetPlayerOwner())
    {
        WorldPacket data(SMSG_MODIFY_COOLDOWN, 4 + 8 + 4);
        data << uint32(spellId);
        data << _owner->GetGUID();
        data << int32(cooldownModMs);
        playerOwner->SendDirectMessage(&data);
    }
}

void SpellHistory::ResetCooldown(uint32 spellId, bool update /*= false*/)
{
    auto itr = _spellCooldowns.find(spellId);
    if (itr == _spellCooldowns.end())
        return;

    ResetCooldown(itr, update);
}

void SpellHistory::ResetCooldown(CooldownStorageType::iterator& itr, bool update /*= false*/)
{
    if (update)
        if (Player* playerOwner = GetPlayerOwner())
            playerOwner->SendClearCooldown(itr->first, _owner);

    itr = EraseCooldown(itr);
}

void SpellHistory::ResetAllCooldowns()
{
    if (GetPlayerOwner())
    {
        std::vector<int32> cooldowns;
        cooldowns.reserve(_spellCooldowns.size());
        for (auto const& p : _spellCooldowns)
            cooldowns.push_back(p.first);

        SendClearCooldowns(cooldowns);
    }

    _categoryCooldowns.clear();
    _spellCooldowns.clear();
}

bool SpellHistory::HasCooldown(SpellInfo const* spellInfo, uint32 itemId /*= 0*/, bool ignoreCategoryCooldown /*= false*/) const
{
    // Expired entries linger until the owner's next Update
    Clock::time_point now = GameTime::GetSystemTime();
    auto itr = _spellCooldowns.find(spellInfo->Id);
    if (itr != _spellCooldowns.end() && itr->second.CooldownEnd > now)
        return true;

    if (ignoreCategoryCooldown)
        return false;

    CooldownEntry const* categoryEntry = GetBlockingCategoryCooldown(spellInfo, itemId);
    return categoryEntry && categoryEntry->CategoryEnd > now;
}

SpellHistory::CooldownEntry const* SpellHistory::GetBlockingCategoryCooldown(SpellInfo const* spellInfo, uint32 itemId) const
{
    uint32 category = 0;
    GetCooldownDurations(spellInfo, itemId, nullptr, &category, nullptr);
    if (!category)
        return nullptr;

    auto categoryItr = _categoryCooldowns.find(CategoryKey(category, spellInfo->Id, itemId));
    return categoryItr != _categoryCooldowns.end() ? categoryItr->second : nullptr;
}

uint64 SpellHistory::CategoryKey(uint32 categoryId, uint32 spellId, uint32 itemId)
{
    // Only spells of the same source (item or spell) and spell family block each other
    SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(spellId);
    uint32 familyName = spellInfo ? spellInfo->SpellFamilyName : 0;
    return (uint64(categoryId) << 32) | (uint64(itemId != 0) << 31) | familyName;
}

void SpellHistory::LinkCategoryCooldown(CooldownEntry& entry)
{
    if (entry.CategoryId)
        _categoryCooldowns[CategoryKey(entry.CategoryId, entry.SpellId, entry.ItemId)] = &entry;
}

void SpellHistory::UnlinkCategoryCooldown(CooldownEntry const& entry)
{
    if (!entry.CategoryId)
        return;

    // Another spell may hold the category by now
    auto categoryItr = _categoryCooldowns.find(CategoryKey(entry.CategoryId, entry.SpellId, entry.ItemId));
    if (categoryItr != _categoryCooldowns.end() && categoryItr->second == &entry)
        _categoryCooldowns.erase(categoryItr);
}

bool SpellHistory::HasCooldown(uint32 spellId, uint32 itemId /*= 0*/, bool ignoreCategoryCooldown /*= false*/) const
{
    if (SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(spellId))
        return HasCooldown(spellInfo, itemId, ignoreCategoryCooldown);

    // Scripts also track cooldowns on ids missing from Spell.dbc
    auto itr = _spellCooldowns.find(spellId);
    return itr != _spellCooldowns.end() && itr->second.CooldownEnd > GameTime::GetSystemTime();
}

bool SpellHistory::HasItemCooldown(uint32 spellId, uint32 itemId) const
{
    auto itr = _spellCooldowns.find(spellId);
    return itr != _spellCooldowns.end() && itr->second.ItemId == itemId && itr->second.CooldownEnd > GameTime::GetSystemTime();
}

uint32 SpellHistory::GetRemainingCooldown(SpellInfo const* spellInfo, uint32 itemId /*= 0*/) const
{
    Clock::time_point end;
    auto itr = _spellCooldowns.find(spellInfo->Id);
    if (itr != _spellCooldowns.end())
        end = itr->second.CooldownEnd;
    else if (CooldownEntry const* categoryEntry = GetBlockingCategoryCooldown(spellInfo, itemId))
        end = categoryEntry->CategoryEnd;
    else
        return 0;

    Clock::time_point now = GameTime::GetSystemTime();
    if (end < now)
        return 0;

    Clock::duration remaining = end - now;
    return uint32(std::chrono::duration_cast<std::chrono::milliseconds>(remaining).count());
}

uint32 SpellHistory::GetRemainingCooldown(uint32 spellId) const
{
    if (SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(spellId))
        return GetRemainingCooldown(spellInfo);

    // Scripts also track cooldowns on ids missing from Spell.dbc
    auto itr = _spellCooldowns.find(spellId);
    if (itr == _spellCooldowns.end())
        return 0;

    Clock::time_point now = GameTime::GetSystemTime();
    if (itr->second.CooldownEnd < now)
        return 0;

    return uint32(std::chrono::duration_cast<std::chrono::milliseconds>(itr->second.CooldownEnd - now).count());
}

void SpellHistory::LockSpellSchool(SpellSchoolMask schoolMask, uint32 lockoutTime)
{
    Clock::time_point now = GameTime::GetSystemTime();
    Clock::time_point lockoutEnd = now + std::chrono::duration_cast<Clock::duration>(std::chrono::milliseconds(lockoutTime));
    for (uint32 i = 0; i < MAX_SPELL_SCHOOL; ++i)
        if (SpellSchoolMask(1 << i) & schoolMask)
            _schoolLockouts[i] = lockoutEnd;

    std::set<uint32> knownSpells;
    if (Player* plrOwner = _owner->ToPlayer())
    {
        for (auto const& p : plrOwner->GetSpellMap())
            if (p.second->State != PLAYERSPELL_REMOVED)
                knownSpells.insert(p.first);
    }
    else if (Pet* petOwner = _owner->ToPet())
    {
        for (auto const& p : petOwner->m_spells)
            if (p.second.state != PETSPELL_REMOVED)
                knownSpells.insert(p.first);
    }
    else if (Creature* creatureOwner = _owner->ToCreature())
    {
        for (uint8 i = 0; i < MAX_CREATURE_SPELLS; ++i)
            if (creatureOwner->m_spells[i])
                knownSpells.insert(creatureOwner->m_spells[i]);
    }

    PacketCooldowns cooldowns;
    for (uint32 spellId : knownSpells)
    {
        SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(spellId);
        if (!spellInfo)
            continue;

        if (spellInfo->IsCooldownStartedOnEvent())
            continue;

        if (spellInfo->PreventionType != SPELL_PREVENTION_TYPE_SILENCE)
            continue;

        if ((schoolMask & spellInfo->GetSchoolMask()) && GetRemainingCooldown(spellInfo) < lockoutTime)
        {
            cooldowns[spellId] = lockoutTime;
            AddCooldown(spellId, 0, lockoutEnd, 0, now);
        }
    }

    if (Player* player = GetPlayerOwner())
    {
        if (!cooldowns.empty())
        {
            WorldPacket data;
            _owner->BuildCooldownPacket(data, SPELL_COOLDOWN_FLAG_NONE, cooldowns);
            player->SendDirectMessage(&data);
        }
    }
}

bool SpellHistory::IsSchoolLocked(SpellSchoolMask schoolMask) const
{
    Clock::time_point now = GameTime::GetSystemTime();
    for (uint32 i = 0; i < MAX_SPELL_SCHOOL; ++i)
        if (SpellSchoolMask(1 << i) & schoolMask)
            if (_schoolLockouts[i] > now)
                return true;

    return false;
}

void SpellHistory::ResetSchoolLockouts()
{
    for (Clock::time_point& lockoutEnd : _schoolLockouts)
        lockoutEnd = Clock::time_point();
}

bool SpellHistory::HasGlobalCooldown(SpellInfo const* spellInfo) const
{
    auto itr = _globalCooldowns.find(spellInfo->StartRecoveryCategory);
    return itr != _globalCooldowns.end() && itr->second > GameTime::GetSystemTime();
}

uint32 SpellHistory::GetRemainingGlobalCooldown(SpellInfo const* spellInfo) const
{
    auto itr = _globalCooldowns.find(spellInfo->StartRecoveryCategory);
    if (itr == _globalCooldowns.end())
        return 0;

    Clock::time_point now = GameTime::GetSystemTime();
    if (itr->second <= now)
        return 0;

    return uint32(std::chrono::duration_cast<std::chrono::milliseconds>(itr->second - now).count());
}

void SpellHistory::AddGlobalCooldown(SpellInfo const* spellInfo, uint32 duration, Optional<Clock::time_point> earliestStart /*= {}*/)
{
    Clock::time_point start = GameTime::GetSystemTime();

    // A cast replayed from the spell queue continues from where the previous GCD ended, not from the later update that
    // picked it up, as long as that end is no earlier than earliestStart. The client starts its GCD when it sends the
    // cast and never learns of that delay, so it would add up over back-to-back queued casts until one lands outside
    // the queue window and fails.
    if (earliestStart)
    {
        auto itr = _globalCooldowns.find(spellInfo->StartRecoveryCategory);
        if (itr != _globalCooldowns.end() && itr->second >= *earliestStart && itr->second < start)
            start = itr->second;
    }

    _globalCooldowns[spellInfo->StartRecoveryCategory] = start + std::chrono::duration_cast<Clock::duration>(std::chrono::milliseconds(duration));
}

void SpellHistory::CancelGlobalCooldown(SpellInfo const* spellInfo)
{
    _globalCooldowns[spellInfo->StartRecoveryCategory] = Clock::time_point(Clock::duration(0));
}

Player* SpellHistory::GetPlayerOwner() const
{
    return _owner->GetCharmerOrOwnerPlayerOrPlayerItself();
}

void SpellHistory::SendClearCooldowns(std::vector<int32> const& cooldowns) const
{
    if (Player* playerOwner = GetPlayerOwner())
        for (int32 spell : cooldowns)
            playerOwner->SendClearCooldown(spell, _owner);
}

void SpellHistory::SendCreatureCooldowns(SpellInfo const* spellInfo, uint32 categoryId) const
{
    // The controlling player only learns creature cooldowns from us, category spells included
    Player* player = GetPlayerOwner();
    if (!player)
        return;

    PacketCooldowns cooldowns;
    if (categoryId)
    {
        SpellCategoryStore::const_iterator categoryItr = sSpellsByCategoryStore.find(categoryId);
        if (categoryItr != sSpellsByCategoryStore.end())
        {
            for (auto const& [itemBased, categorySpellId] : categoryItr->second)
            {
                if (!_owner->HasSpell(categorySpellId))
                    continue;

                if (SpellInfo const* categorySpellInfo = sSpellMgr->GetSpellInfo(categorySpellId))
                    if (uint32 remaining = GetRemainingCooldown(categorySpellInfo))
                        cooldowns[categorySpellId] = remaining;
            }
        }
    }

    if (uint32 remaining = GetRemainingCooldown(spellInfo))
        cooldowns[spellInfo->Id] = remaining;

    if (cooldowns.empty())
        return;

    WorldPacket data;
    _owner->BuildCooldownPacket(data, SPELL_COOLDOWN_FLAG_NONE, cooldowns);
    player->SendDirectMessage(&data);
}

void SpellHistory::GetCooldownDurations(SpellInfo const* spellInfo, uint32 itemId, int32* cooldown, uint32* categoryId, int32* categoryCooldown)
{
    ASSERT(cooldown || categoryId || categoryCooldown);
    int32 tmpCooldown = -1;
    uint32 tmpCategoryId = 0;
    int32 tmpCategoryCooldown = -1;
    bool onUse = false;

    // some special item spells without correct cooldown in SpellInfo
    // cooldown information stored in item prototype
    if (itemId)
    {
        if (ItemTemplate const* proto = sObjectMgr->GetItemTemplate(itemId))
        {
            for (uint8 idx = 0; idx < MAX_ITEM_SPELLS; ++idx)
            {
                if (uint32(proto->Spells[idx].SpellId) == spellInfo->Id)
                {
                    tmpCooldown = proto->Spells[idx].SpellCooldown;
                    tmpCategoryId = proto->Spells[idx].SpellCategory;
                    tmpCategoryCooldown = proto->Spells[idx].SpellCategoryCooldown;
                    onUse = proto->Spells[idx].SpellTrigger == ITEM_SPELLTRIGGER_ON_USE;
                    break;
                }
            }
        }
    }

    // like the client, an on-use spell takes each value the item leaves unset from the spell
    if (onUse)
    {
        if (tmpCooldown < 0)
            tmpCooldown = spellInfo->RecoveryTime;

        if (!tmpCategoryId)
            tmpCategoryId = spellInfo->GetCategory();

        if (tmpCategoryCooldown < 0)
            tmpCategoryCooldown = spellInfo->CategoryRecoveryTime;
    }
    // other item spells (procs, equip spells) and spells cast without an item use the spell's values unless the item
    // sets a cooldown
    else if (tmpCooldown < 0 && tmpCategoryCooldown < 0)
    {
        tmpCooldown = spellInfo->RecoveryTime;
        tmpCategoryId = spellInfo->GetCategory();
        tmpCategoryCooldown = spellInfo->CategoryRecoveryTime;
    }

    if (cooldown)
        *cooldown = tmpCooldown;

    if (categoryId)
        *categoryId = tmpCategoryId;

    if (categoryCooldown)
        *categoryCooldown = tmpCategoryCooldown;
}

void SpellHistory::SaveCooldownStateBeforeDuel()
{
    _spellCooldownsBeforeDuel = _spellCooldowns;
}

void SpellHistory::RestoreCooldownStateAfterDuel()
{
    // category cooldows are not preserved.
    if (Player* player = _owner->ToPlayer())
    {
        // add all profession CDs created while in duel (if any)
        for (auto itr = _spellCooldowns.begin(); itr != _spellCooldowns.end(); ++itr)
        {
            SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(itr->first);
            if (!spellInfo)
                continue;

            if (spellInfo->RecoveryTime > 10 * MINUTE * IN_MILLISECONDS ||
                spellInfo->CategoryRecoveryTime > 10 * MINUTE * IN_MILLISECONDS)
                _spellCooldownsBeforeDuel[itr->first] = _spellCooldowns[itr->first];
        }

        // check for spell with onHold active before and during the duel
        for (auto itr = _spellCooldownsBeforeDuel.begin(); itr != _spellCooldownsBeforeDuel.end(); ++itr)
        {
            if (itr->second.OnHold)
                continue;

            CooldownEntry& entry = _spellCooldowns[itr->first];
            if (entry.OnHold)
                continue;

            UnlinkCategoryCooldown(entry);
            entry = itr->second;
            LinkCategoryCooldown(entry);
        }

        // update the client: restore old cooldowns
        PacketCooldowns cooldowns;
        Clock::time_point now = GameTime::GetSystemTime();
        for (auto itr = _spellCooldowns.begin(); itr != _spellCooldowns.end(); ++itr)
        {
            uint32 cooldownDuration = itr->second.CooldownEnd > now ? uint32(std::chrono::duration_cast<std::chrono::milliseconds>(itr->second.CooldownEnd - now).count()) : 0;

            // cooldownDuration must be between 0 and 10 minutes in order to avoid any visual bugs
            if (!cooldownDuration || cooldownDuration > 10 * MINUTE * IN_MILLISECONDS || itr->second.OnHold)
                continue;

            cooldowns[itr->first] = cooldownDuration;
        }

        WorldPacket data;
        _owner->BuildCooldownPacket(data, SPELL_COOLDOWN_FLAG_INCLUDE_EVENT_COOLDOWNS, cooldowns);
        player->SendDirectMessage(&data);
    }
}

template void SpellHistory::LoadFromDB<Player>(PreparedQueryResult cooldownsResult);
template void SpellHistory::LoadFromDB<Pet>(PreparedQueryResult cooldownsResult);
template void SpellHistory::SaveToDB<Player>(CharacterDatabaseTransaction trans);
template void SpellHistory::SaveToDB<Pet>(CharacterDatabaseTransaction trans);
