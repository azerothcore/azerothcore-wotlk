/*
 * This file is part of the AzerothCore Project. See AUTHORS file for Copyright information
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the
 * Free Software Foundation; either version 2 of the License, or (at your
 * option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for
 * more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program. If not, see <http://www.gnu.org/licenses/>.
 */

/*
 * Ported from TrinityCore with modifications for AzerothCore
 * Original authors:
 *   Treeston <treeston.mmoc@gmail.com> - Combat/Threat system rewrite (PR #19930)
 *   Shauren <shauren.trinity@gmail.com>
 *   Spp <spp@jorge.gr>
 */

#include "ThreatManager.h"
#include "CombatManager.h"
#include "Containers.h"
#include "Creature.h"
#include "CreatureAI.h"
#include "CreatureGroups.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "SpellAuraEffects.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "TemporarySummon.h"
#include "Unit.h"
#include "UnitAI.h"
#include "WorldPacket.h"
#include <algorithm>
#include <boost/heap/fibonacci_heap.hpp>
#include <limits>
#include <memory>
#include <utility>

CompareThreatLessThan const ThreatManager::CompareThreat;
ThreatManager::ThreatenedByMeMap const ThreatManager::_emptyThreatenedByMe;

class ThreatManager::Heap : public boost::heap::fibonacci_heap<ThreatReference const*, boost::heap::compare<CompareThreatLessThan>>
{
};

struct ThreatManager::ThreatListState
{
    Heap Sorted;
    std::unordered_map<ObjectGuid, ThreatReference*> Entries;
    std::vector<ObjectGuid> NeedsAIUpdate;
};

void ThreatReference::AddThreat(float amount)
{
    if (amount == 0.0f)
        return;
    _baseAmount = std::max<float>(_baseAmount + amount, 0.0f);
    if (amount > 0.0f)
        HeapNotifyIncreased();
    else
        HeapNotifyDecreased();
    _mgr._needClientUpdate = true;
}

void ThreatReference::ScaleThreat(float factor)
{
    if (factor == 1.0f)
        return;
    _baseAmount *= factor;
    if (factor > 1.0f)
        HeapNotifyIncreased();
    else
        HeapNotifyDecreased();
    _mgr._needClientUpdate = true;
}

void ThreatReference::UpdateOffline()
{
    bool const shouldBeOffline = ShouldBeOffline();
    if (shouldBeOffline == IsOffline())
        return;

    if (shouldBeOffline)
    {
        _online = ONLINE_STATE_OFFLINE;
        HeapNotifyDecreased();
        _mgr.SendRemoveToClients(_victim);
    }
    else
    {
        _online = ShouldBeSuppressed() ? ONLINE_STATE_SUPPRESSED : ONLINE_STATE_ONLINE;
        HeapNotifyIncreased();
        _mgr.RegisterForAIUpdate(GetVictim()->GetGUID());
    }
}

/*static*/ bool ThreatReference::FlagsAllowFighting(Unit const* a, Unit const* b)
{
    if (a->IsCreature() && a->ToCreature()->IsTrigger())
        return false;
    if (a->HasUnitFlag(UNIT_FLAG_PLAYER_CONTROLLED))
    {
        if (b->HasUnitFlag(UNIT_FLAG_IMMUNE_TO_PC))
            return false;
    }
    else
    {
        if (b->HasUnitFlag(UNIT_FLAG_IMMUNE_TO_NPC))
            return false;
    }
    return true;
}

bool ThreatReference::ShouldBeOffline() const
{
    if (!_owner->CanSeeOrDetect(_victim))
        return true;
    if (!_owner->_IsTargetAcceptable(_victim) || !_owner->CanCreatureAttack(_victim))
        return true;
    if (!FlagsAllowFighting(_owner, _victim) || !FlagsAllowFighting(_victim, _owner))
        return true;
    return false;
}

bool ThreatReference::ShouldBeSuppressed() const
{
    if (IsTaunting()) // a taunting victim can never be suppressed
        return false;
    if (_victim->IsImmunedToDamage(_owner->GetMeleeDamageSchoolMask()))
        return true;
    if (_victim->HasAuraType(SPELL_AURA_MOD_CONFUSE))
        return true;
    if (_victim->HasBreakableByDamageAuraType(SPELL_AURA_MOD_STUN))
        return true;
    return false;
}

void ThreatReference::UpdateTauntState(TauntState state)
{
    // Check for SPELL_AURA_MOD_DETAUNT (applied from owner to victim)
    if (state < TAUNT_STATE_TAUNT && _victim->HasAuraTypeWithCaster(SPELL_AURA_MOD_DETAUNT, _owner->GetGUID()))
        state = TAUNT_STATE_DETAUNT;

    if (state == _taunted)
        return;

    std::swap(state, _taunted);

    if (_taunted < state)
        HeapNotifyDecreased();
    else
        HeapNotifyIncreased();

    // a taunting victim is never suppressed; re-check suppression when the taunt starts or ends
    // after the swap, state holds the previous taunt state
    bool const wasTaunting = state >= TAUNT_STATE_TAUNT;
    if (wasTaunting != IsTaunting())
    {
        bool const shouldBeSuppressed = ShouldBeSuppressed();
        if (IsSuppressed() && !shouldBeSuppressed)
        {
            _online = ONLINE_STATE_ONLINE;
            HeapNotifyIncreased();
        }
        else if (IsOnline() && shouldBeSuppressed)
        {
            _online = ONLINE_STATE_SUPPRESSED;
            HeapNotifyDecreased();
        }
    }

    _mgr._needClientUpdate = true;
}

void ThreatReference::ClearThreat()
{
    _mgr.ClearThreat(this);
}

void ThreatReference::UnregisterAndFree()
{
    _owner->GetThreatMgr().PurgeThreatListRef(_victim->GetGUID());
    _victim->GetThreatMgr().PurgeThreatenedByMeRef(_owner->GetGUID());
    delete this;
}

class ThreatReferenceImpl : public ThreatReference
{
public:
    explicit ThreatReferenceImpl(ThreatManager* mgr, Unit* victim) : ThreatReference(mgr, victim)
    {
        // Only creatures can have threat lists (verified by CanHaveThreatList)
        ASSERT(mgr->_owner->ToCreature());
    }

    ThreatManager::Heap::handle_type _handle;
};

void ThreatReference::HeapNotifyIncreased()
{
    ASSERT(_mgr._threatList);
    _mgr._threatList->Sorted.increase(static_cast<ThreatReferenceImpl*>(this)->_handle);
}

void ThreatReference::HeapNotifyDecreased()
{
    ASSERT(_mgr._threatList);
    _mgr._threatList->Sorted.decrease(static_cast<ThreatReferenceImpl*>(this)->_handle);
}

/*static*/ bool ThreatManager::CanHaveThreatList(Unit const* who)
{
    if (!who)
        return false;

    Creature const* cWho = who->ToCreature();
    // only creatures can have threat list
    if (!cWho)
        return false;

    // pets, totems and triggers cannot have threat list
    if (cWho->IsPet() || cWho->IsTotem() || cWho->IsTrigger())
        return false;

    // summons cannot have a threat list if they were summoned by a player
    if (cWho->HasUnitTypeMask(UNIT_MASK_MINION | UNIT_MASK_GUARDIAN))
    {
        if (TempSummon const* tWho = cWho->ToTempSummon())
        {
            if (tWho->GetSummonerGUID().IsPlayer())
                return false;

            if (Unit* summoner = tWho->GetSummonerUnit())
                if (summoner->IsTotem() && summoner->IsControlledByPlayer())
                    return false;
        }
    }

    // accessories are fully treated as components of the parent and cannot have threat
    if (cWho->HasUnitTypeMask(UNIT_MASK_ACCESSORY))
        return false;

    return true;
}

ThreatManager::ThreatManager(Unit* owner) : _owner(owner), _currentVictimRef(nullptr), _fixateRef(nullptr),
    _updateTimer(THREAT_UPDATE_INTERVAL), _ownerCanHaveThreatList(false), _needClientUpdate(false),
    _victimUpdatePending(false)
{
    for (int8 i = 0; i < MAX_SPELL_SCHOOL; ++i)
        _singleSchoolModifiers[i] = 1.0f;
}

ThreatManager::~ThreatManager()
{
    ASSERT(!_threatList || _threatList->Entries.empty(), "ThreatManager::~ThreatManager - %s: we still have %zu things threatening us, one of them is %s.", _owner->GetGUID().ToString().c_str(), _threatList->Entries.size(), _threatList->Entries.begin()->first.ToString().c_str());
    ASSERT(!_threatList || _threatList->Sorted.empty(), "ThreatManager::~ThreatManager - %s: we still have %zu things threatening us, one of them is %s.", _owner->GetGUID().ToString().c_str(), _threatList->Sorted.size(), (*_threatList->Sorted.begin())->GetVictim()->GetGUID().ToString().c_str());
    ASSERT(!_threatenedByMe || _threatenedByMe->empty(), "ThreatManager::~ThreatManager - %s: we are still threatening %zu things, one of them is %s.", _owner->GetGUID().ToString().c_str(), _threatenedByMe->size(), _threatenedByMe->begin()->first.ToString().c_str());
}

void ThreatManager::Initialize()
{
    _ownerCanHaveThreatList = ThreatManager::CanHaveThreatList(_owner);
}

void ThreatManager::Update(uint32 tdiff)
{
    if (!CanHaveThreatList() || IsThreatListEmpty(true))
        return;
    if (_updateTimer <= tdiff)
    {
        UpdateVictim();
        _updateTimer = THREAT_UPDATE_INTERVAL;
    }
    else
    {
        _updateTimer -= tdiff;
        // a threat change since the last update put someone past the current victim: switch now, not on the timer
        if (_victimUpdatePending)
            UpdateVictimIfChanged();
    }
}

Unit* ThreatManager::GetCurrentVictim()
{
    bool ranAIUpdates = false;
    return GetCurrentVictim(ranAIUpdates);
}

Unit* ThreatManager::GetCurrentVictim(bool& ranAIUpdates)
{
    ranAIUpdates = false;
    if (!_currentVictimRef || _currentVictimRef->ShouldBeOffline())
        ranAIUpdates = UpdateVictim();

    ASSERT(!_currentVictimRef || _currentVictimRef->IsAvailable());
    return _currentVictimRef ? _currentVictimRef->GetVictim() : nullptr;
}

Unit* ThreatManager::GetLastVictim() const
{
    if (_currentVictimRef && !_currentVictimRef->ShouldBeOffline())
        return _currentVictimRef->GetVictim();
    return nullptr;
}

Unit* ThreatManager::GetAnyTarget() const
{
    if (!_threatList)
        return nullptr;

    for (ThreatReference const* ref : _threatList->Sorted)
        if (!ref->IsOffline())
            return ref->GetVictim();

    return nullptr;
}

bool ThreatManager::IsThreatListEmpty(bool includeOffline) const
{
    if (!_threatList)
        return true;

    if (includeOffline)
        return _threatList->Entries.empty();

    for (ThreatReference const* ref : _threatList->Sorted)
        if (ref->IsAvailable())
            return false;

    return true;
}

bool ThreatManager::IsThreatenedBy(ObjectGuid const& who, bool includeOffline) const
{
    if (!_threatList)
        return false;

    auto it = _threatList->Entries.find(who);
    if (it == _threatList->Entries.end())
        return false;

    return (includeOffline || it->second->IsAvailable());
}
bool ThreatManager::IsThreatenedBy(Unit const* who, bool includeOffline) const { return IsThreatenedBy(who->GetGUID(), includeOffline); }

float ThreatManager::GetThreat(Unit const* who, bool includeOffline) const
{
    if (!_threatList)
        return 0.0f;

    auto it = _threatList->Entries.find(who->GetGUID());
    if (it == _threatList->Entries.end())
        return 0.0f;

    return (includeOffline || it->second->IsAvailable()) ? it->second->GetThreat() : 0.0f;
}

size_t ThreatManager::GetThreatListSize() const
{
    return _threatList ? _threatList->Sorted.size() : 0;
}

uint32 ThreatManager::GetThreatListPlayerCount(bool includeOffline/* = false*/) const
{
    if (!_threatList)
        return 0;

    uint32 returnValue = 0;
    for (ThreatReference const* ref : _threatList->Sorted)
    {
        if (!includeOffline && !ref->IsAvailable())
            continue;

        if (ref->GetVictim()->IsPlayer())
            ++returnValue;
    }
    return returnValue;
}

Acore::IteratorPair<ThreatManager::ThreatListIterator> ThreatManager::GetUnsortedThreatList() const
{
    if (!_threatList || _threatList->Entries.empty())
    {
        return
        {
            ThreatListIterator{ []() -> ThreatReference const* { return nullptr; } },
            ThreatListIterator{ []() -> ThreatReference const* { return nullptr; } }
        };
    }

    auto itr = _threatList->Entries.begin();
    auto end = _threatList->Entries.end();
    std::function<ThreatReference const* ()> generator = [itr, end]() mutable -> ThreatReference const*
    {
        if (itr == end)
            return nullptr;

        return (itr++)->second;
    };
    std::function<ThreatReference const* ()> endGenerator = []() -> ThreatReference const* { return nullptr; };
    return { ThreatListIterator{ std::move(generator) }, ThreatListIterator{ std::move(endGenerator) } };
}

Acore::IteratorPair<ThreatManager::ThreatListIterator> ThreatManager::GetSortedThreatList() const
{
    if (!_threatList || _threatList->Sorted.empty())
    {
        return
        {
            ThreatListIterator{ []() -> ThreatReference const* { return nullptr; } },
            ThreatListIterator{ []() -> ThreatReference const* { return nullptr; } }
        };
    }

    auto itr = _threatList->Sorted.ordered_begin();
    auto end = _threatList->Sorted.ordered_end();
    std::function<ThreatReference const* ()> generator = [itr, end]() mutable -> ThreatReference const*
    {
        if (itr == end)
            return nullptr;

        return *(itr++);
    };
    std::function<ThreatReference const* ()> endGenerator = []() -> ThreatReference const* { return nullptr; };
    return { ThreatListIterator{ std::move(generator) }, ThreatListIterator{ std::move(endGenerator) } };
}

std::vector<ThreatReference*> ThreatManager::GetModifiableThreatList()
{
    std::vector<ThreatReference*> list;
    if (!_threatList || _threatList->Entries.empty())
        return list;

    list.reserve(_threatList->Entries.size());
    for (auto it = _threatList->Sorted.ordered_begin(), end = _threatList->Sorted.ordered_end(); it != end; ++it)
        list.push_back(const_cast<ThreatReference*>(*it));

    return list;
}

bool ThreatManager::IsThreateningAnyone(bool includeOffline) const
{
    if (!_threatenedByMe)
        return false;

    if (includeOffline)
        return !_threatenedByMe->empty();

    for (auto const& pair : *_threatenedByMe)
        if (pair.second->IsAvailable())
            return true;

    return false;
}

bool ThreatManager::IsThreateningTo(ObjectGuid const& who, bool includeOffline) const
{
    if (!_threatenedByMe)
        return false;

    auto it = _threatenedByMe->find(who);
    if (it == _threatenedByMe->end())
        return false;

    return (includeOffline || it->second->IsAvailable());
}
bool ThreatManager::IsThreateningTo(Unit const* who, bool includeOffline) const { return IsThreateningTo(who->GetGUID(), includeOffline); }

void ThreatManager::EvaluateSuppressed(bool canExpire)
{
    if (!_threatenedByMe)
        return;

    for (auto const& pair : *_threatenedByMe)
    {
        bool const shouldBeSuppressed = pair.second->ShouldBeSuppressed();
        if (pair.second->IsOnline() && shouldBeSuppressed)
        {
            pair.second->_online = ThreatReference::ONLINE_STATE_SUPPRESSED;
            pair.second->HeapNotifyDecreased();
        }
        else if (canExpire && pair.second->IsSuppressed() && !shouldBeSuppressed)
        {
            pair.second->_online = ThreatReference::ONLINE_STATE_ONLINE;
            pair.second->HeapNotifyIncreased();
        }
    }
}

void ThreatManager::AddThreat(Unit* target, float amount, SpellInfo const* spell, bool ignoreModifiers, bool ignoreRedirects)
{
    // step 1: we can shortcut if the spell has one of the NO_THREAT attrs set - nothing will happen
    if (spell)
    {
        if (spell->HasAttribute(SPELL_ATTR1_NO_THREAT))
            return;
        if (!_owner->IsEngaged() && spell->HasAttribute(SPELL_ATTR3_SUPPRESS_TARGET_PROCS))
            return;
    }

    // while riding a vehicle, all threat goes to the vehicle, not the pilot
    if (Unit* vehicle = target->GetVehicleBase())
    {
        AddThreat(vehicle, amount, spell, ignoreModifiers, ignoreRedirects);
        if (target->HasUnitTypeMask(UNIT_MASK_ACCESSORY)) // accessories are fully treated as components of the parent and cannot have threat
            return;
        amount = 0.0f;
    }

    // if we cannot actually have a threat list, we instead just set combat state and avoid creating threat refs altogether
    if (!CanHaveThreatList())
    {
        CombatManager& combatMgr = _owner->GetCombatManager();
        if (!combatMgr.SetInCombatWith(target))
            return;

        // traverse redirects and put them in combat, too
        // intentional index iteration: SetInCombatWith can invoke hooks that clear target's redirects
        for (size_t i = 0; target->GetThreatMgr()._redirectState && i < target->GetThreatMgr()._redirectState->Info.size(); ++i)
        {
            ObjectGuid const redirGuid = target->GetThreatMgr()._redirectState->Info[i].first;
            if (!combatMgr.IsInCombatWith(redirGuid))
                if (Unit* redirTarget = ObjectAccessor::GetUnit(*_owner, redirGuid))
                    combatMgr.SetInCombatWith(redirTarget);
        }

        return;
    }

    // apply threat modifiers to the amount
    if (!ignoreModifiers)
        amount = CalculateModifiedThreat(amount, target, spell);

    // the owner's AI sees the threat once, before any of it is redirected; the redirected shares are not reported again
    if (!ignoreRedirects)
    {
        if (Creature* creatureOwner = _owner->ToCreature())
            if (creatureOwner->IsAIEnabled)
                creatureOwner->AI()->CalculateThreat(target, amount, spell);
    }

    // if we're increasing threat, send some/all of it to redirection targets instead if applicable
    if (!ignoreRedirects && amount > 0.0f)
    {
        if (target->GetThreatMgr()._redirectState && !target->GetThreatMgr()._redirectState->Info.empty())
        {
            float const origAmount = amount;
            // intentional iteration by index - there's a nested AddThreat call further down that might cause AI calls which might modify redirect info through spells
            for (size_t i = 0; target->GetThreatMgr()._redirectState && i < target->GetThreatMgr()._redirectState->Info.size(); ++i)
            {
                auto const pair = target->GetThreatMgr()._redirectState->Info[i]; // (victim,pct)
                Unit* redirTarget = nullptr;
                if (_threatList)
                {
                    auto it = _threatList->Entries.find(pair.first); // try to look it up in our threat list first (faster)
                    if (it != _threatList->Entries.end())
                        redirTarget = it->second->_victim;
                }

                if (!redirTarget)
                    redirTarget = ObjectAccessor::GetUnit(*_owner, pair.first);

                if (redirTarget)
                {
                    float amountRedirected = CalculatePct(origAmount, pair.second);
                    AddThreat(redirTarget, amountRedirected, spell, true, true);
                    amount -= amountRedirected;
                }
            }
        }
    }

    // ensure we're in combat (threat implies combat!)
    if (!_owner->GetCombatManager().SetInCombatWith(target)) // if this returns false, we're not actually in combat, and thus cannot have threat!
        return;                                              // typical causes: bad scripts trying to add threat to GMs, dead targets etc

    // ok, now we actually apply threat
    // check if we already have an entry - if we do, just increase threat for that entry and we're done
    if (_threatList)
    {
        auto it = _threatList->Entries.find(target->GetGUID());
        if (it != _threatList->Entries.end())
        {
            ThreatReference* const ref = it->second;

            // SUPPRESSED threat states don't go back to ONLINE until threat is caused by them (retail behavior)
            if (ref->GetOnlineState() == ThreatReference::ONLINE_STATE_SUPPRESSED)
                if (!ref->ShouldBeSuppressed())
                {
                    ref->_online = ThreatReference::ONLINE_STATE_ONLINE;
                    ref->HeapNotifyIncreased();
                }

            if (ref->IsOnline())
                ref->AddThreat(amount);

            FlagVictimUpdateIfOvertaken();
            return;
        }
    }

    // ok, we're now in combat - create the threat list reference and push it to the respective managers
    ThreatReference* ref = new ThreatReferenceImpl(this, target);
    PutThreatListRef(target->GetGUID(), ref);
    target->GetThreatMgr().PutThreatenedByMeRef(_owner->GetGUID(), ref);

    ref->UpdateOffline();
    if (ref->IsOnline()) // we only add the threat if the ref is currently available
        ref->AddThreat(amount);
    // Note: AI update registration is handled inside UpdateOffline() when transitioning from OFFLINE

    if (!_currentVictimRef)
        UpdateVictim();
    else
    {
        FlagVictimUpdateIfOvertaken();
        ProcessAIUpdates();
    }
}

void ThreatManager::ScaleThreat(Unit* target, float factor)
{
    if (!_threatList)
        return;

    auto it = _threatList->Entries.find(target->GetGUID());
    if (it == _threatList->Entries.end())
        return;

    it->second->ScaleThreat(std::max<float>(factor, 0.0f));
    FlagVictimUpdateIfOvertaken();
}

void ThreatManager::MatchUnitThreatToHighestThreat(Unit* target)
{
    if (!_threatList || _threatList->Sorted.empty())
        return;

    auto it = _threatList->Sorted.ordered_begin(), end = _threatList->Sorted.ordered_end();
    ThreatReference const* highest = *it;
    if (!highest->IsAvailable())
        return;

    // taunting entries come first whatever their threat, so compare all of them and the first entry after them
    while ((*it)->IsTaunting() && ((++it) != end))
    {
        ThreatReference const* next = *it;
        if (next->IsAvailable() && next->GetThreat() > highest->GetThreat())
            highest = next;
    }

    float const threatDiff = highest->GetThreat() - GetThreat(target, true);
    AddThreat(target, threatDiff, nullptr, true, true);

    // a suppressed reference ignores AddThreat, but a taunt still matches the highest threat
    if (threatDiff > 0.0f && !target->GetVehicleBase() && _threatList)
        if (ThreatReference* ref = Acore::Containers::MapGetValuePtr(_threatList->Entries, target->GetGUID()))
            if (ref->IsSuppressed())
                ref->AddThreat(threatDiff);
}

void ThreatManager::TauntUpdate()
{
    if (_threatList && !_threatList->Entries.empty())
    {
        Unit::AuraEffectList const& tauntEffects = _owner->GetAuraEffectsByType(SPELL_AURA_MOD_TAUNT);

        uint32 state = ThreatReference::TAUNT_STATE_TAUNT;
        std::unordered_map<ObjectGuid, ThreatReference::TauntState> tauntStates;
        // Only the last taunt effect applied by something still on our threat list is considered
        for (auto it = tauntEffects.begin(), end = tauntEffects.end(); it != end; ++it)
            tauntStates[(*it)->GetCasterGUID()] = ThreatReference::TauntState(state++);

        for (auto const& pair : _threatList->Entries)
        {
            auto it = tauntStates.find(pair.first);
            if (it != tauntStates.end())
                pair.second->UpdateTauntState(it->second);
            else
                pair.second->UpdateTauntState();
        }
    }

    // taunt aura update also re-evaluates all suppressed states (retail behavior)
    EvaluateSuppressed(true);

    // immediately reselect victim so taunt takes effect without waiting
    // for the next THREAT_UPDATE_INTERVAL (1 s) timer tick
    UpdateVictim();
    _updateTimer = THREAT_UPDATE_INTERVAL;
}

void ThreatManager::SetTauntStateForTesting(
    Unit* target, uint32 state)
{
    if (!_threatList)
        return;

    auto it = _threatList->Entries.find(target->GetGUID());
    if (it != _threatList->Entries.end())
        it->second->UpdateTauntState(
            static_cast<ThreatReference::TauntState>(state));
}

void ThreatManager::ResetAllThreat()
{
    if (!_threatList)
        return;

    for (auto const& pair : _threatList->Entries)
        pair.second->ScaleThreat(0.0f);
}

void ThreatManager::ClearThreat(Unit* target)
{
    if (!_threatList)
        return;

    auto it = _threatList->Entries.find(target->GetGUID());
    if (it != _threatList->Entries.end())
        ClearThreat(it->second);
}

void ThreatManager::ClearThreat(ThreatReference* ref)
{
    SendRemoveToClients(ref->_victim);
    ref->UnregisterAndFree();
    if (!_currentVictimRef)
        UpdateVictim();
}

void ThreatManager::ClearAllThreat()
{
    if (_threatList && !_threatList->Entries.empty())
    {
        SendClearAllThreatToClients();
        do
            _threatList->Entries.begin()->second->UnregisterAndFree();
        while (_threatList && !_threatList->Entries.empty());
    }
}

void ThreatManager::FixateTarget(Unit* target)
{
    if (target && _threatList)
    {
        auto it = _threatList->Entries.find(target->GetGUID());
        if (it != _threatList->Entries.end())
        {
            _fixateRef = it->second;
            return;
        }
    }

    _fixateRef = nullptr;
}

Unit* ThreatManager::GetFixateTarget() const
{
    if (_fixateRef)
        return _fixateRef->GetVictim();
    else
        return nullptr;
}

bool ThreatManager::UpdateVictim()
{
    ThreatReference const* const newVictim = ReselectVictim();
    bool const newHighest = newVictim && (newVictim != _currentVictimRef);

    _currentVictimRef = newVictim;
    _victimUpdatePending = false;
    if (newHighest || _needClientUpdate)
    {
        SendThreatListToClients(newHighest);
        _needClientUpdate = false;
    }

    return ProcessAIUpdates();
}

// runs on every threat change, so it only compares against the top of the list and leaves the reselect to Update():
// a script's reset-then-set (or a loop over the whole list) is then seen as one change, like the timer tick sees it
void ThreatManager::FlagVictimUpdateIfOvertaken()
{
    if (_victimUpdatePending || !_currentVictimRef || !_threatList || _threatList->Sorted.empty())
        return;

    // a fixated target always wins; taunt updates the victim itself
    if (_fixateRef && _fixateRef->IsAvailable())
        return;

    // nothing can take over unless the top of the list beats the current victim by the 110% melee margin
    ThreatReference const* highest = _threatList->Sorted.top();
    if (highest != _currentVictimRef && CompareReferencesLT(_currentVictimRef, highest, 1.1f))
        _victimUpdatePending = true;
}

// UpdateVictim() for a flagged threat change: only a new victim is sent to the clients, the timer tick sends the rest
void ThreatManager::UpdateVictimIfChanged()
{
    _victimUpdatePending = false;

    ThreatReference const* const newVictim = ReselectVictim();
    if (newVictim != _currentVictimRef)
    {
        _currentVictimRef = newVictim;
        if (newVictim)
        {
            SendThreatListToClients(true);
            _needClientUpdate = false;
        }
    }

    ProcessAIUpdates();
}

ThreatReference const* ThreatManager::ReselectVictim()
{
    if (!_threatList || _threatList->Sorted.empty())
        return nullptr;

    for (auto const& pair : _threatList->Entries)
        pair.second->UpdateOffline(); // AI notifies are processed in ::UpdateVictim caller

    // fixated target is always preferred
    if (_fixateRef && _fixateRef->IsAvailable())
        return _fixateRef;

    ThreatReference const* oldVictimRef = _currentVictimRef;
    if (oldVictimRef && oldVictimRef->IsOffline())
        oldVictimRef = nullptr;

    // in 99% of cases - we won't need to actually look at anything beyond the first element
    ThreatReference const* highest = _threatList->Sorted.top();

    // if the highest reference is offline, the entire list is offline, and we indicate this
    if (!highest->IsAvailable())
        return nullptr;

    // if we have no old victim, or old victim is still highest, then highest is our target and we're done
    if (!oldVictimRef || highest == oldVictimRef)
        return highest;

    // if highest threat doesn't break 110% of old victim, nothing below it is going to do so either; new victim = old victim and done
    if (!ThreatManager::CompareReferencesLT(oldVictimRef, highest, 1.1f))
        return oldVictimRef;

    // if highest threat breaks 130%, it's our new target regardless of range (and we're done)
    if (ThreatManager::CompareReferencesLT(oldVictimRef, highest, 1.3f))
        return highest;

    // if it doesn't break 130%, we need to check if it's melee - if yes, it breaks 110% (we checked earlier) and is our new target
    if (_owner->IsWithinMeleeRange(highest->_victim))
        return highest;

    // If we get here, highest threat is ranged, but below 130% of current - there might be a melee that breaks 110% below us somewhere
    auto it = _threatList->Sorted.ordered_begin(), end = _threatList->Sorted.ordered_end();
    while (it != end)
    {
        ThreatReference const* next = *it;
        // if we've found current victim, we're done (nothing above is higher, and nothing below can be higher)
        if (next == oldVictimRef)
            return next;

        // if next isn't above 110% threat, then nothing below it can be either - we're done, old victim stays
        if (!ThreatManager::CompareReferencesLT(oldVictimRef, next, 1.1f))
            return oldVictimRef;

        // if next is melee, he's above 110% and our new victim
        if (_owner->IsWithinMeleeRange(next->_victim))
            return next;

        // otherwise the next highest target may still be a melee above 110% and we need to look further
        ++it;
    }
    // we should have found the old victim at some point in the loop above
    ASSERT(false && "Current victim not found in sorted threat list even though it has a reference - manager desync!");
    return nullptr;
}

bool ThreatManager::ProcessAIUpdates()
{
    if (!_threatList || _threatList->NeedsAIUpdate.empty())
        return false;

    CreatureAI* ai = ASSERT_NOTNULL(_owner->ToCreature())->AI();
    std::vector<ObjectGuid> v(std::move(_threatList->NeedsAIUpdate)); // _needsAIUpdate is now empty in case this triggers a recursive call
    if (_threatList->Entries.empty())
        _threatList.reset();

    if (!ai)
        return false;

    bool ranCallbacks = false;
    for (ObjectGuid const& guid : v)
        if (_threatList)
            if (ThreatReference const* ref = Acore::Containers::MapGetValuePtr(_threatList->Entries, guid))
            {
                ai->JustStartedThreateningMe(ref->GetVictim());
                ranCallbacks = true;
            }

    return ranCallbacks;
}

void ThreatManager::RegisterForAIUpdate(ObjectGuid const& guid)
{
    if (!_threatList)
        _threatList = std::make_unique<ThreatListState>();

    _threatList->NeedsAIUpdate.push_back(guid);
}

// returns true if a is LOWER on the threat list than b
/*static*/ bool ThreatManager::CompareReferencesLT(ThreatReference const* a, ThreatReference const* b, float aWeight)
{
    if (a->_online != b->_online) // online state precedence (ONLINE > SUPPRESSED > OFFLINE)
        return a->_online < b->_online;
    if (a->_taunted != b->_taunted) // taunt state precedence (TAUNT > NONE > DETAUNT)
        return a->_taunted < b->_taunted;
    return (a->GetThreat() * aWeight < b->GetThreat());
}

/*static*/ float ThreatManager::CalculateModifiedThreat(float threat, Unit const* victim, SpellInfo const* spell)
{
    if (spell)
        if (SpellThreatEntry const* threatEntry = sSpellMgr->GetSpellThreatEntry(spell->Id))
            if (threatEntry->pctMod != 1.0f) // flat/AP modifiers handled in Spell::HandleThreatSpells
                threat *= threatEntry->pctMod;

    return ApplyThreatModifiers(threat, victim, spell);
}

/*static*/ float ThreatManager::ApplyThreatModifiers(float threat, Unit const* victim, SpellInfo const* spell)
{
    // modifiers by spell
    if (spell)
        if (Player* modOwner = victim->GetSpellModOwner())
            modOwner->ApplySpellMod(spell->Id, SPELLMOD_THREAT, threat);

    // modifiers by effect school
    ThreatManager const& victimMgr = victim->GetThreatMgr();
    SpellSchoolMask const mask = spell ? spell->GetSchoolMask() : SPELL_SCHOOL_MASK_NORMAL;
    switch (mask)
    {
        case SPELL_SCHOOL_MASK_NORMAL:
            threat *= victimMgr._singleSchoolModifiers[SPELL_SCHOOL_NORMAL];
            break;
        case SPELL_SCHOOL_MASK_HOLY:
            threat *= victimMgr._singleSchoolModifiers[SPELL_SCHOOL_HOLY];
            break;
        case SPELL_SCHOOL_MASK_FIRE:
            threat *= victimMgr._singleSchoolModifiers[SPELL_SCHOOL_FIRE];
            break;
        case SPELL_SCHOOL_MASK_NATURE:
            threat *= victimMgr._singleSchoolModifiers[SPELL_SCHOOL_NATURE];
            break;
        case SPELL_SCHOOL_MASK_FROST:
            threat *= victimMgr._singleSchoolModifiers[SPELL_SCHOOL_FROST];
            break;
        case SPELL_SCHOOL_MASK_SHADOW:
            threat *= victimMgr._singleSchoolModifiers[SPELL_SCHOOL_SHADOW];
            break;
        case SPELL_SCHOOL_MASK_ARCANE:
            threat *= victimMgr._singleSchoolModifiers[SPELL_SCHOOL_ARCANE];
            break;
        default:
        {
            if (victimMgr._multiSchoolModifiers)
            {
                auto it = victimMgr._multiSchoolModifiers->find(mask);
                if (it != victimMgr._multiSchoolModifiers->end())
                {
                    threat *= it->second;
                    break;
                }
            }

            float mod = victim->GetTotalAuraMultiplierByMiscMask(SPELL_AURA_MOD_THREAT, mask);
            if (!victimMgr._multiSchoolModifiers)
                victimMgr._multiSchoolModifiers = std::make_unique<MultiSchoolModifierMap>();

            (*victimMgr._multiSchoolModifiers)[mask] = mod;
            threat *= mod;
            break;
        }
    }
    return threat;
}

void ThreatManager::ForwardThreatForAssistingMe(Unit* assistant, float baseAmount, SpellInfo const* spell, bool ignoreModifiers)
{
    if (spell && spell->HasAttribute(SPELL_ATTR1_NO_THREAT)) // shortcut, none of the calls would do anything
        return;

    if (!_threatenedByMe || _threatenedByMe->empty())
        return;

    std::vector<Creature*> canBeThreatened, cannotBeThreatened;
    for (auto const& pair : *_threatenedByMe)
    {
        Creature* owner = pair.second->GetOwner();
        if (!owner->HasUnitState(UNIT_STATE_CONTROLLED))
            canBeThreatened.push_back(owner);
        else
            cannotBeThreatened.push_back(owner);
    }

    if (!canBeThreatened.empty()) // targets under CC cannot gain assist threat - split evenly among the rest
    {
        float const perTarget = baseAmount / canBeThreatened.size();
        for (Creature* threatened : canBeThreatened)
            threatened->GetThreatMgr().AddThreat(assistant, perTarget, spell, ignoreModifiers);
    }

    for (Creature* threatened : cannotBeThreatened)
        threatened->GetThreatMgr().AddThreat(assistant, 0.0f, spell, true);
}

void ThreatManager::ResetAllMyThreatOnOthers()
{
    if (!_threatenedByMe)
        return;

    for (auto const& pair : *_threatenedByMe)
    {
        pair.second->ScaleThreat(0.0f);
        // the creature drops us on its next update, not on its 1s timer (Feign Death, Vanish)
        pair.second->_mgr._victimUpdatePending = true;
    }
}

void ThreatManager::RemoveMeFromThreatLists()
{
    while (_threatenedByMe && !_threatenedByMe->empty())
    {
        auto& ref = _threatenedByMe->begin()->second;
        ref->_mgr.ClearThreat(_owner);
    }
}

void ThreatManager::UpdateMyTempModifiers()
{
    if (!_threatenedByMe || _threatenedByMe->empty())
        return;

    int32 mod = 0;
    for (AuraEffect const* eff : _owner->GetAuraEffectsByType(SPELL_AURA_MOD_TOTAL_THREAT))
        mod += eff->GetAmount();

    for (auto const& pair : *_threatenedByMe)
    {
        ThreatReference* ref = pair.second;
        if (ref->_tempModifier == mod)
            continue;

        // a mob engaged while an aura was already up still has 0 here, so the direction can differ per mob
        bool const isIncrease = ref->_tempModifier < mod;
        ref->_tempModifier = mod;
        if (isIncrease)
            ref->HeapNotifyIncreased();
        else
            ref->HeapNotifyDecreased();

        ref->_mgr._needClientUpdate = true;
    }
}

void ThreatManager::UpdateMySpellSchoolModifiers()
{
    for (uint8 i = 0; i < MAX_SPELL_SCHOOL; ++i)
        _singleSchoolModifiers[i] = _owner->GetTotalAuraMultiplierByMiscMask(SPELL_AURA_MOD_THREAT, 1 << i);

    _multiSchoolModifiers.reset();
}

void ThreatManager::RegisterRedirectThreat(uint32 spellId, ObjectGuid const& victim, uint32 pct)
{
    if (!_redirectState)
        _redirectState = std::make_unique<RedirectState>();

    _redirectState->Registry[spellId][victim] = pct;
    UpdateRedirectInfo();
}

void ThreatManager::UnregisterRedirectThreat(uint32 spellId)
{
    if (!_redirectState)
        return;

    auto it = _redirectState->Registry.find(spellId);
    if (it == _redirectState->Registry.end())
        return;

    _redirectState->Registry.erase(it);
    UpdateRedirectInfo();
}

void ThreatManager::UnregisterRedirectThreat(uint32 spellId, ObjectGuid const& victim)
{
    if (!_redirectState)
        return;

    auto it = _redirectState->Registry.find(spellId);
    if (it == _redirectState->Registry.end())
        return;

    auto& victimMap = it->second;
    auto it2 = victimMap.find(victim);
    if (it2 == victimMap.end())
        return;

    victimMap.erase(it2);
    if (victimMap.empty())
        _redirectState->Registry.erase(it);

    UpdateRedirectInfo();
}

void ThreatManager::SendClearAllThreatToClients() const
{
    WorldPacket data(SMSG_THREAT_CLEAR, 8);
    data << _owner->GetPackGUID();
    _owner->SendMessageToSet(&data, false);
}

void ThreatManager::SendRemoveToClients(Unit const* victim) const
{
    WorldPacket data(SMSG_THREAT_REMOVE, 16);
    data << _owner->GetPackGUID();
    data << victim->GetPackGUID();
    _owner->SendMessageToSet(&data, false);
}

void ThreatManager::SendThreatListToClients(bool newHighest) const
{
    size_t const listSize = _threatList ? _threatList->Sorted.size() : 0;
    WorldPacket data(newHighest ? SMSG_HIGHEST_THREAT_UPDATE : SMSG_THREAT_UPDATE, (listSize + 2) * 8); // guess
    data << _owner->GetPackGUID();
    if (newHighest)
        data << _currentVictimRef->GetVictim()->GetPackGUID();

    size_t countPos = data.wpos();
    data << uint32(0); // placeholder
    uint32 count = 0;
    if (_threatList)
    {
        for (ThreatReference const* ref : _threatList->Sorted)
        {
            if (!ref->IsAvailable())
                continue;

            data << ref->GetVictim()->GetPackGUID();
            // the client reads the value as a signed number
            data << int32(std::min<double>(ref->GetThreat() * 100, std::numeric_limits<int32>::max()));
            ++count;
        }
    }

    data.put<uint32>(countPos, count);
    _owner->SendMessageToSet(&data, false);
}

void ThreatManager::PutThreatListRef(ObjectGuid const& guid, ThreatReference* ref)
{
    _needClientUpdate = true;
    if (!_threatList)
        _threatList = std::make_unique<ThreatListState>();

    auto& inMap = _threatList->Entries[guid];
    ASSERT(!inMap, "Duplicate threat reference at %p being inserted on %s for %s - memory leak!", (void*)ref, _owner->GetGUID().ToString().c_str(), guid.ToString().c_str());
    inMap = ref;
    static_cast<ThreatReferenceImpl*>(ref)->_handle = _threatList->Sorted.push(ref);
}

void ThreatManager::PurgeThreatListRef(ObjectGuid const& guid)
{
    if (!_threatList)
        return;

    auto it = _threatList->Entries.find(guid);
    if (it == _threatList->Entries.end())
        return;

    ThreatReference* ref = it->second;
    _threatList->Entries.erase(it);
    _threatList->Sorted.erase(static_cast<ThreatReferenceImpl*>(ref)->_handle);

    if (_fixateRef == ref)
        _fixateRef = nullptr;

    if (_currentVictimRef == ref)
        _currentVictimRef = nullptr;

    if (_threatList->Entries.empty() && _threatList->NeedsAIUpdate.empty())
        _threatList.reset();
}

void ThreatManager::PutThreatenedByMeRef(ObjectGuid const& guid, ThreatReference* ref)
{
    if (!_threatenedByMe)
        _threatenedByMe = std::make_unique<ThreatenedByMeMap>();

    auto& inMap = (*_threatenedByMe)[guid];
    ASSERT(!inMap, "Duplicate threatened-by-me reference at %p being inserted on %s for %s - memory leak!", (void*)ref, _owner->GetGUID().ToString().c_str(), guid.ToString().c_str());
    inMap = ref;
}

void ThreatManager::PurgeThreatenedByMeRef(ObjectGuid const& guid)
{
    if (!_threatenedByMe)
        return;

    auto it = _threatenedByMe->find(guid);
    if (it != _threatenedByMe->end())
    {
        _threatenedByMe->erase(it);
        if (_threatenedByMe->empty())
            _threatenedByMe.reset();
    }
}

void ThreatManager::UpdateRedirectInfo()
{
    if (!_redirectState)
        return;

    if (_redirectState->Registry.empty())
    {
        _redirectState.reset();
        return;
    }

    _redirectState->Info.clear();
    uint32 totalPct = 0;
    for (auto const& pair : _redirectState->Registry) // (spellid, victim -> pct)
        for (auto const& victimPair : pair.second) // (victim,pct)
        {
            uint32 thisPct = std::min<uint32>(100 - totalPct, victimPair.second);
            if (thisPct > 0)
            {
                _redirectState->Info.push_back({ victimPair.first, thisPct });
                totalPct += thisPct;
                ASSERT(totalPct <= 100);
                if (totalPct == 100)
                    return;
            }
        }
}
