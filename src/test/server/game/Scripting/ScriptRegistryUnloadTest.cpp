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

// Game headers first: IntegrationTestFixture.h has using namespace testing, whose Field and Optional clash with them
#include "Creature.h"
#include "CreatureData.h"
#include "GameObject.h"
#include "GameObjectData.h"
#include "ObjectGuid.h"
#include "ScriptDefines/CreatureScript.h"
#include "ScriptDefines/GameObjectScript.h"
#include "ScriptDefines/MiscScript.h"
#include "ScriptMgr.h"
#include "TestCreature.h"
#include "IntegrationTestFixture.h"
#include "gtest/gtest.h"

namespace
{
class TestDestructGroupScript : public MiscScript
{
public:
    TestDestructGroupScript() : MiscScript("TestDestructGroupScript", { MISCHOOK_ON_DESTRUCT_GROUP }) { }

    void OnDestructGroup(Group* /*origin*/) override { ++CallCount; }

    inline static uint32 CallCount = 0;
};

class TestUpdateCreatureScript : public CreatureScript
{
public:
    TestUpdateCreatureScript() : CreatureScript("TestUpdateCreatureScript") { }

    void OnUpdate(Creature* /*creature*/, uint32 /*diff*/) override { ++CallCount; }

    uint32 CallCount = 0;
};

class TestUpdateGameObjectScript : public GameObjectScript
{
public:
    TestUpdateGameObjectScript() : GameObjectScript("TestUpdateGameObjectScript") { }

    void OnUpdate(GameObject* /*go*/, uint32 /*diff*/) override { ++CallCount; }

    uint32 CallCount = 0;
};

class TestSpawnedCreature : public TestCreature
{
public:
    void SetData(CreatureData const* data) { m_creatureData = data; }
};

class TestTemplatedGameObject : public GameObject
{
public:
    void Init(GameObjectTemplate const* goInfo)
    {
        Object::_Create(1, goInfo->entry, HighGuid::GameObject);
        m_goInfo = goInfo;
    }
};

class ScriptUpdateLookupTest : public IntegrationTestFixture { };
}

// Each lookup test also stores a script under id 0, so that a lookup for an object without a script is noticed.
TEST_F(ScriptUpdateLookupTest, CreatureUpdateReachesOnlyAnAssignedScript)
{
    auto* atZero = new TestUpdateCreatureScript();
    auto* assigned = new TestUpdateCreatureScript();
    ScriptRegistry<CreatureScript>::ScriptPointerList[0] = atZero;
    ScriptRegistry<CreatureScript>::ScriptPointerList[1] = assigned;

    TestSpawnedCreature unscripted;
    unscripted.ForceInitValues(1, 1);

    CreatureData data;
    data.id = 2;
    data.ScriptId = 1;
    TestSpawnedCreature scripted;
    scripted.ForceInitValues(2, data.id);
    scripted.SetEntry(data.id);
    scripted.SetData(&data);

    sScriptMgr->OnCreatureUpdate(&unscripted, 1);
    EXPECT_EQ(atZero->CallCount, 0u);
    EXPECT_EQ(assigned->CallCount, 0u);

    sScriptMgr->OnCreatureUpdate(&scripted, 1);
    EXPECT_EQ(atZero->CallCount, 0u);
    EXPECT_EQ(assigned->CallCount, 1u);

    ScriptRegistry<CreatureScript>::ScriptPointerList.erase(0);
    ScriptRegistry<CreatureScript>::ScriptPointerList.erase(1);
}

TEST_F(ScriptUpdateLookupTest, GameObjectUpdateReachesOnlyAnAssignedScript)
{
    auto* atZero = new TestUpdateGameObjectScript();
    auto* assigned = new TestUpdateGameObjectScript();
    ScriptRegistry<GameObjectScript>::ScriptPointerList[0] = atZero;
    ScriptRegistry<GameObjectScript>::ScriptPointerList[1] = assigned;

    GameObjectTemplate unscriptedInfo{};
    TestTemplatedGameObject unscripted;
    unscripted.Init(&unscriptedInfo);

    GameObjectTemplate scriptedInfo{};
    scriptedInfo.ScriptId = 1;
    TestTemplatedGameObject scripted;
    scripted.Init(&scriptedInfo);

    sScriptMgr->OnGameObjectUpdate(&unscripted, 1);
    EXPECT_EQ(atZero->CallCount, 0u);
    EXPECT_EQ(assigned->CallCount, 0u);

    sScriptMgr->OnGameObjectUpdate(&scripted, 1);
    EXPECT_EQ(atZero->CallCount, 0u);
    EXPECT_EQ(assigned->CallCount, 1u);

    ScriptRegistry<GameObjectScript>::ScriptPointerList.erase(0);
    ScriptRegistry<GameObjectScript>::ScriptPointerList.erase(1);
}

// ScriptMgr::Unload() runs before the static destructors of GroupMgr and
// AuctionHouseMgr, which still call OnDestructGroup/OnDestructObject. After an
// unload those hooks must find no scripts instead of the deleted ones (#19635).
TEST(ScriptRegistryUnloadTest, UnloadEmptiesEnabledHooks)
{
    TestDestructGroupScript::CallCount = 0;
    new TestDestructGroupScript();

    sScriptMgr->OnDestructGroup(nullptr);
    ASSERT_EQ(TestDestructGroupScript::CallCount, 1u);

    ScriptRegistry<MiscScript>::Unload();

    EXPECT_TRUE(ScriptRegistry<MiscScript>::ScriptPointerList.empty());
    ASSERT_EQ(ScriptRegistry<MiscScript>::EnabledHooks.size(), std::size_t(MISCHOOK_END));
    for (auto const& hookScripts : ScriptRegistry<MiscScript>::EnabledHooks)
        EXPECT_TRUE(hookScripts.empty());

    sScriptMgr->OnDestructGroup(nullptr);
    EXPECT_EQ(TestDestructGroupScript::CallCount, 1u);
}
