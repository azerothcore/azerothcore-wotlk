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

#ifndef ACORE_SMARTSCRIPT_H
#define ACORE_SMARTSCRIPT_H

#include "Creature.h"
#include "GridNotifiers.h"
#include "Player.h"
#include "SmartScriptMgr.h"
#include "Spell.h"
#include "Unit.h"
#include <bitset>
#include <vector>

class SmartScript
{
    struct SmartScriptFrame
    {
        SmartScriptHolder* holder;
        Unit* unit;
        uint32 var0;
        uint32 var1;
        bool bvar;
        SpellInfo const* spell;
        GameObject* gob;
    };

public:
    SmartScript();
    ~SmartScript();

    void OnInitialize(WorldObject* obj, AreaTrigger const* at = nullptr, uint32 eventId = 0);
    void GetScript();
    void FillScript(SmartAIEventList const& e, WorldObject* obj, AreaTrigger const* at);

    void ProcessEventsFor(SMART_EVENT e, Unit* unit = nullptr, uint32 var0 = 0, uint32 var1 = 0, bool bvar = false, SpellInfo const* spell = nullptr, GameObject* gob = nullptr);
    void ProcessEvent(SmartScriptHolder& e, Unit* unit = nullptr, uint32 var0 = 0, uint32 var1 = 0, bool bvar = false, SpellInfo const* spell = nullptr, GameObject* gob = nullptr);
    bool CheckTimer(SmartScriptHolder const& e) const;
    static void RecalcTimer(SmartScriptHolder& e, uint32 min, uint32 max);
    void UpdateTimer(SmartScriptHolder& e, uint32 const diff);
    static void InitTimer(SmartScriptHolder& e);
    void ProcessAction(SmartScriptHolder& e, Unit* unit = nullptr, uint32 var0 = 0, uint32 var1 = 0, bool bvar = false, SpellInfo const* spell = nullptr, GameObject* gob = nullptr);
    void ProcessTimedAction(SmartScriptHolder& e, uint32 const& min, uint32 const& max, Unit* unit = nullptr, uint32 var0 = 0, uint32 var1 = 0, bool bvar = false, SpellInfo const* spell = nullptr, GameObject* gob = nullptr);
    void GetTargets(ObjectVector& targets, SmartScriptHolder const& e, WorldObject* invoker = nullptr) const;
    void GetWorldObjectsInDist(ObjectVector& objects, float dist) const;
    void InstallTemplate(SmartScriptHolder const& e);
    static SmartScriptHolder CreateSmartEvent(SMART_EVENT e, uint32 event_flags, uint32 event_param1, uint32 event_param2, uint32 event_param3, uint32 event_param4, uint32 event_param5, uint32 event_param6, SMART_ACTION action, uint32 action_param1, uint32 action_param2, uint32 action_param3, uint32 action_param4, uint32 action_param5, uint32 action_param6, SMARTAI_TARGETS t, uint32 target_param1, uint32 target_param2, uint32 target_param3, uint32 target_param4, uint32 phaseMask);
    void AddEvent(SMART_EVENT e, uint32 event_flags, uint32 event_param1, uint32 event_param2, uint32 event_param3, uint32 event_param4, uint32 event_param5, uint32 event_param6, SMART_ACTION action, uint32 action_param1, uint32 action_param2, uint32 action_param3, uint32 action_param4, uint32 action_param5, uint32 action_param6, SMARTAI_TARGETS t, uint32 target_param1, uint32 target_param2, uint32 target_param3, uint32 target_param4, uint32 phaseMask);
    void SetPathId(uint32 id) { mPathId = id; }
    uint32 GetPathId() const { return mPathId; }
    WorldObject* GetBaseObject() const
    {
        WorldObject* obj = nullptr;
        if (me)
            obj = me;
        else if (go)
            obj = go;
        else if (_basePlayer)
            obj = _basePlayer;
        return obj;
    }
    // For event scripts whose object is gone, invoker only tells on which map to look for others
    void ClearBaseObject(WorldObject* invoker)
    {
        me = nullptr;
        go = nullptr;
        _basePlayer = nullptr;
        _lookupObject = invoker;
    }

    static bool IsUnit(WorldObject* obj);
    static bool IsPlayer(WorldObject* obj);
    static bool IsCreature(WorldObject* obj);
    static bool IsCharmedCreature(WorldObject* obj);
    static bool IsGameObject(WorldObject* obj);

    void OnUpdate(const uint32 diff);
    void OnMoveInLineOfSight(Unit* who);

    Unit* DoSelectLowestHpFriendly(float range, uint32 MinHPDiff) const;
    Unit* DoSelectLowestHpPercentFriendly(float range, uint32 minHpPct, uint32 maxHpPct) const;
    void DoFindFriendlyCC(std::vector<Creature*>& creatures, float range) const;
    void DoFindFriendlyMissingBuff(std::vector<Creature*>& creatures, float range, uint32 spellid) const;
    Unit* DoFindClosestFriendlyInRange(float range, bool playerOnly) const;

    bool IsSmart(Creature* c, bool silent = false) const;
    bool IsSmart(GameObject* g, bool silent = false) const;
    bool IsSmart(SmartScriptHolder const& e, Creature* c) const;
    bool IsSmart(SmartScriptHolder const& e, GameObject* g) const;

    void StoreTargetList(ObjectVector const& targets, uint32 id)
    {
        // insert or replace
        _storedTargets.erase(id);
        _storedTargets.emplace(id, ObjectGuidVector(targets));
    }

    ObjectVector const* GetStoredTargetVector(uint32 id, WorldObject const& ref) const
    {
        auto itr = _storedTargets.find(id);
        if (itr != _storedTargets.end())
            return itr->second.GetObjectVector(ref);
        return nullptr;
    }

    void StoreCounter(uint32 id, uint32 value, uint32 reset, uint32 subtract)
    {
        CounterMap::iterator itr = mCounterList.find(id);
        if (itr != mCounterList.end())
        {
            if (!reset && !subtract)
            {
                itr->second += value;
            }
            else if (subtract)
            {
                itr->second -= value;
            }
            else
            {
                itr->second = value;
            }
        }
        else
        {
            mCounterList.insert(std::make_pair(id, value));
        }

        ProcessEventsFor(SMART_EVENT_COUNTER_SET, nullptr, id);
    }

    uint32 GetCounterValue(uint32 id)
    {
        CounterMap::iterator itr = mCounterList.find(id);
        if (itr != mCounterList.end())
            return itr->second;
        return 0;
    }

    GameObject* FindGameObjectNear(WorldObject* searchObject, ObjectGuid::LowType guid) const
    {
        auto bounds = searchObject->GetMap()->GetGameObjectBySpawnIdStore().equal_range(guid);
        if (bounds.first == bounds.second)
            return nullptr;

        return bounds.first->second;
    }

    Creature* FindCreatureNear(WorldObject* searchObject, ObjectGuid::LowType guid) const
    {
        auto bounds = searchObject->GetMap()->GetCreatureBySpawnIdStore().equal_range(guid);
        if (bounds.first == bounds.second)
            return nullptr;

        auto creatureItr = std::find_if(bounds.first, bounds.second, [](Map::CreatureBySpawnIdContainer::value_type const& pair)
        {
            return pair.second->IsAlive();
        });

        return creatureItr != bounds.second ? creatureItr->second : bounds.first->second;
    }

    void OnReset();
    void ResetBaseObject()
    {
        WorldObject* lookupRoot = me;
        if (!lookupRoot)
            lookupRoot = go;

        // The script did not start with a creature or gameobject
        if (_basePlayer || _lookupObject || trigger)
        {
            me = nullptr;
            go = nullptr;
        }
        else if (lookupRoot)
        {
            if (meOrigGUID)
            {
                if (Creature* m = ObjectAccessor::GetCreature(*lookupRoot, meOrigGUID))
                {
                    me = m;
                    go = nullptr;
                }
            }

            if (goOrigGUID)
            {
                if (GameObject* o = ObjectAccessor::GetGameObject(*lookupRoot, goOrigGUID))
                {
                    me = nullptr;
                    go = o;
                }
            }
        }

        goOrigGUID.Clear();
        meOrigGUID.Clear();
    }

    //TIMED_ACTIONLIST (script type 9 aka script9)
    void SetScript9(SmartScriptHolder& e, uint32 entry);
    WorldObject* GetLastInvoker(WorldObject* invoker = nullptr) const;
    ObjectGuid mLastInvoker;
    typedef std::unordered_map<uint32, uint32> CounterMap;
    CounterMap mCounterList;

    bool AllowPhaseReset() const { return _allowPhaseReset; }
    void SetPhaseReset(bool allow) { _allowPhaseReset = allow; }

    void AddCreatureSummon(ObjectGuid const& guid);
    void RemoveCreatureSummon(ObjectGuid const& guid);

    SmartAIEventList const& GetEvents() const { return mEvents; }
    bool HasAnyEventWithFlag(uint32 flag) const { return _allEventFlags & flag; }
    bool HasEvent(SMART_EVENT e) const
    {
        auto const idx = static_cast<std::size_t>(e);
        return idx < _eventTypeMask.size() && _eventTypeMask.test(idx);
    }
    bool HasLOSEvent() const { return HasEvent(SMART_EVENT_OOC_LOS) || HasEvent(SMART_EVENT_IC_LOS); }
    static constexpr bool IsTimedEvent(uint32 eventType)
    {
        switch (eventType)
        {
            case SMART_EVENT_NEAR_PLAYERS:
            case SMART_EVENT_NEAR_PLAYERS_NEGATION:
            case SMART_EVENT_NEAR_UNIT:
            case SMART_EVENT_NEAR_UNIT_NEGATION:
            case SMART_EVENT_UPDATE:
            case SMART_EVENT_UPDATE_OOC:
            case SMART_EVENT_UPDATE_IC:
            case SMART_EVENT_HEALTH_PCT:
            case SMART_EVENT_TARGET_HEALTH_PCT:
            case SMART_EVENT_MANA_PCT:
            case SMART_EVENT_TARGET_MANA_PCT:
            case SMART_EVENT_RANGE:
            case SMART_EVENT_AREA_RANGE:
            case SMART_EVENT_VICTIM_CASTING:
            case SMART_EVENT_AREA_CASTING:
            case SMART_EVENT_FRIENDLY_HEALTH:
            case SMART_EVENT_FRIENDLY_IS_CC:
            case SMART_EVENT_FRIENDLY_MISSING_BUFF:
            case SMART_EVENT_HAS_AURA:
            case SMART_EVENT_TARGET_BUFFED:
            case SMART_EVENT_IS_BEHIND_TARGET:
            case SMART_EVENT_FRIENDLY_HEALTH_PCT:
            case SMART_EVENT_DISTANCE_CREATURE:
            case SMART_EVENT_DISTANCE_GAMEOBJECT:
            case SMART_EVENT_IS_IN_MELEE_RANGE:
                return true;
            default:
                return false;
        }
    }
    static constexpr bool IsCombatOnlyTimedEvent(uint32 eventType)
    {
        switch (eventType)
        {
            case SMART_EVENT_UPDATE_IC:
            case SMART_EVENT_HEALTH_PCT:
            case SMART_EVENT_TARGET_HEALTH_PCT:
            case SMART_EVENT_MANA_PCT:
            case SMART_EVENT_TARGET_MANA_PCT:
            case SMART_EVENT_RANGE:
            case SMART_EVENT_AREA_RANGE:
            case SMART_EVENT_VICTIM_CASTING:
            case SMART_EVENT_AREA_CASTING:
            case SMART_EVENT_FRIENDLY_HEALTH:
            case SMART_EVENT_FRIENDLY_IS_CC:
            case SMART_EVENT_FRIENDLY_HEALTH_PCT:
                return true;
            default:
                return false;
        }
    }

private:
    void RegisterEvent(SmartScriptHolder const& e);
    void IncPhase(uint32 p);
    void DecPhase(uint32 p);
    void SetPhase(uint32 p);
    bool IsInPhase(uint32 p) const;

    void SortEvents(SmartAIEventList& events);
    void RaisePriority(SmartScriptHolder& e);
    void RetryLater(SmartScriptHolder& e, bool ignoreChanceRoll = false);

    SmartAIEventList mEvents;
    SmartAIEventList mInstallEvents;
    SmartAIEventList mTimedActionList;
    bool isProcessingTimedActionList;
    Creature* me;
    ObjectGuid meOrigGUID;
    GameObject* go;
    ObjectGuid goOrigGUID;
    AreaTrigger const* trigger;
    Player* _basePlayer; // only set by event scripts
    WorldObject* _lookupObject; // only set by event scripts without a base object
    uint32 _eventId;
    SmartScriptType mScriptType;
    uint32 mEventPhase;

    std::unordered_map<int32, int32> mStoredDecimals;
    uint32 mPathId;
    SmartAIEventStoredList mStoredEvents;
    std::list<uint32> mRemIDs;

    uint32 mTextTimer;
    uint32 mLastTextID;
    uint32 mTalkerEntry;
    bool mUseTextTimer;
    uint32 mCurrentPriority;
    bool mEventSortingRequired;

    uint32 _allEventFlags;
    std::bitset<SMART_EVENT_AC_END> _eventTypeMask;
    bool _hasTimedEvents;
    bool _hasOocTimedEvents;
    bool _hasPendingEventTimers;

    // Xinef: misc
    bool _allowPhaseReset;

    ObjectVectorMap _storedTargets;

    SMARTAI_TEMPLATE mTemplate;
    void InstallEvents();

    void RemoveStoredEvent (uint32 id)
    {
        if (!mStoredEvents.empty())
        {
            for (SmartAIEventStoredList::iterator i = mStoredEvents.begin(); i != mStoredEvents.end(); ++i)
            {
                if (i->event_id == id)
                {
                    mStoredEvents.erase(i);
                    return;
                }
            }
        }
    }
    std::optional<std::reference_wrapper<
        SmartScriptHolder>> FindLinkedEvent(uint32 link)
    {
        if (!mEvents.empty())
        {
            for (SmartAIEventList::iterator i = mEvents.begin(); i != mEvents.end(); ++i)
            {
                if (i->event_id == link)
                {
                    return std::ref(*i);
                }
            }
        }
        return std::nullopt;
    }

    GuidUnorderedSet _summonList;

    std::vector<SmartScriptFrame> executionStack;
};

#endif
