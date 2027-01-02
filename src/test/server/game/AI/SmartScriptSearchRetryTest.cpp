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

#include "GameObject.h"
#include "SmartScript.h"
// last, its "using namespace testing" makes Field ambiguous in the headers above
#include "IntegrationTestFixture.h"
#include "gtest/gtest.h"
#include <memory>
#include <vector>

namespace
{
constexpr uint32 ENTRY_CASTER = 1000;
constexpr uint32 ENTRY_FRIEND = 1001;
constexpr uint32 ENTRY_OBJECT = 1002;
constexpr uint32 MISSING_SPELL = 12345;
constexpr uint32 RANGE = 30;
constexpr uint32 REPEAT = 5000;
constexpr uint32 RAN = 1; // emote state the event's action sets

class EngagedTestCreature : public TestCreature
{
public:
    bool IsEngaged() const override { return Engaged; }

    bool Engaged = true;
};

class SearchTestGameObject : public GameObject
{
public:
    void Init(Map* map, GameObjectTemplate const* goInfo)
    {
        Object::_Create(1, goInfo->entry, HighGuid::GameObject);
        SetEntry(goInfo->entry);
        m_goInfo = goInfo;
        SetMap(map);
        SetPhaseMask(1, false);
    }

    void AddToWorld() override { Object::AddToWorld(); }
    void RemoveFromWorld() override { Object::RemoveFromWorld(); }
};

class SmartScriptSearchRetryTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        GetTestMap()->LoadGrid(0.0f, 0.0f);

        Caster = NewCreature(1, ENTRY_CASTER);
        Caster->SetInWorld(true);
        Script = std::make_unique<SmartScript>();
        Script->OnInitialize(Caster);
    }

    void TearDown() override
    {
        Script.reset();

        if (_object)
        {
            _object->RemoveFromGrid();
            _object->RemoveFromWorld();
            _object.reset();
        }

        for (std::unique_ptr<EngagedTestCreature>& creature : _creatures)
            if (creature->IsInGrid())
                creature->RemoveFromGrid();
        _creatures.clear();

        IntegrationTestFixture::TearDown();
    }

    EngagedTestCreature* NewCreature(ObjectGuid::LowType guidLow, uint32 entry)
    {
        EngagedTestCreature* creature = _creatures.emplace_back(std::make_unique<EngagedTestCreature>()).get();
        creature->ForceInitValues(guidLow, entry);
        creature->SetEntry(entry);
        creature->SetTestMap(GetTestMap());
        creature->SetAlive(true);
        creature->SetPhase(1);
        creature->SetFaction(TEST_FACTION_HOSTILE_TO_ALL);
        creature->SetMaxHealth(10000);
        creature->SetHealth(10000);
        creature->SetUnitFlag(UNIT_FLAG_IN_COMBAT);
        return creature;
    }

    // a creature the grid searches can find
    EngagedTestCreature* SpawnFriend()
    {
        EngagedTestCreature* creature = NewCreature(2, ENTRY_FRIEND);
        GetTestMap()->AddToMap<Creature>(creature);
        creature->SetInWorld(true);
        return creature;
    }

    void SpawnObject()
    {
        _objectTemplate.entry = ENTRY_OBJECT;
        _object = std::make_unique<SearchTestGameObject>();
        _object->Init(GetTestMap(), &_objectTemplate);
        GetTestMap()->AddToMap<GameObject>(_object.get());
    }

    void AddEvent(SMART_EVENT type, SMARTAI_TARGETS target, uint32 param1, uint32 param2, uint32 param3,
        uint32 param4, uint32 param5 = 0, uint32 param6 = 0)
    {
        Script->AddEvent(type, 0, param1, param2, param3, param4, param5, param6,
            SMART_ACTION_SET_EMOTE_STATE, RAN, 0, 0, 0, 0, 0, target, 0, 0, 0, 0, 0);
    }

    void AddMissingBuffEvent()
    {
        AddEvent(SMART_EVENT_FRIENDLY_MISSING_BUFF, SMART_TARGET_ACTION_INVOKER,
            MISSING_SPELL, RANGE, REPEAT, REPEAT, 1);
    }

    static bool Ran(Unit const* unit) { return unit->GetUInt32Value(UNIT_NPC_EMOTESTATE) == RAN; }

    void Update(uint32 diff) { Script->OnUpdate(diff); }

    EngagedTestCreature* Caster = nullptr;
    std::unique_ptr<SmartScript> Script;

private:
    std::vector<std::unique_ptr<EngagedTestCreature>> _creatures;
    GameObjectTemplate _objectTemplate{};
    std::unique_ptr<SearchTestGameObject> _object;
};
} // namespace

TEST_F(SmartScriptSearchRetryTest, MissingBuffSearchesAgainAfterOneToThreeSeconds)
{
    AddMissingBuffEvent();
    Update(1); // nobody around

    EngagedTestCreature* ally = SpawnFriend();
    Update(999);
    EXPECT_FALSE(Ran(ally));

    Update(2002);
    EXPECT_TRUE(Ran(ally));
}

TEST_F(SmartScriptSearchRetryTest, FriendlyHealthPctSearchesAgainAfterOneToThreeSeconds)
{
    EngagedTestCreature* ally = SpawnFriend();
    AddEvent(SMART_EVENT_FRIENDLY_HEALTH_PCT, SMART_TARGET_ACTION_INVOKER, 0, 0, REPEAT, REPEAT, 50, RANGE);
    Update(1); // nobody hurt

    ally->SetHealth(2000);
    Update(999);
    EXPECT_FALSE(Ran(ally));

    Update(2002);
    EXPECT_TRUE(Ran(ally));
}

TEST_F(SmartScriptSearchRetryTest, DistanceCreatureSearchesAgainAfterHalfASecond)
{
    AddEvent(SMART_EVENT_DISTANCE_CREATURE, SMART_TARGET_SELF, 0, ENTRY_FRIEND, RANGE, REPEAT);
    Update(REPEAT); // the row's first timer
    Update(1); // nothing in range

    SpawnFriend();
    Update(499);
    EXPECT_FALSE(Ran(Caster));

    Update(2);
    EXPECT_TRUE(Ran(Caster));
}

TEST_F(SmartScriptSearchRetryTest, DistanceGameObjectSearchesAgainAfterHalfASecond)
{
    AddEvent(SMART_EVENT_DISTANCE_GAMEOBJECT, SMART_TARGET_SELF, 0, ENTRY_OBJECT, RANGE, REPEAT);
    Update(REPEAT); // the row's first timer
    Update(1); // nothing in range

    SpawnObject();
    Update(499);
    EXPECT_FALSE(Ran(Caster));

    Update(2);
    EXPECT_TRUE(Ran(Caster));
}

TEST_F(SmartScriptSearchRetryTest, AMatchKeepsTheRepeatTimeOfTheRow)
{
    EngagedTestCreature* ally = SpawnFriend();
    AddMissingBuffEvent();
    Update(1);
    ASSERT_TRUE(Ran(ally));

    ally->SetEmoteState(EMOTE_ONESHOT_NONE);
    Update(REPEAT - 1);
    EXPECT_FALSE(Ran(ally));

    Update(2);
    EXPECT_TRUE(Ran(ally));
}

TEST_F(SmartScriptSearchRetryTest, InCombatOnlyMissingBuffRunsOnTheFirstEngagedUpdate)
{
    EngagedTestCreature* ally = SpawnFriend();
    Caster->Engaged = false;
    AddMissingBuffEvent();
    Update(1); // no search out of combat, so nothing to wait for

    Caster->Engaged = true;
    Update(1);
    EXPECT_TRUE(Ran(ally));
}
