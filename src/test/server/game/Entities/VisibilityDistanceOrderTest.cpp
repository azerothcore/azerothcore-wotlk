/*
 * This file is part of the AzerothCore Project. See AUTHORS file for Copyright information
 *
 * This program is free software; you can redistribute it and/or modify it under
 * the terms of the GNU General Public License as published by the Free Software
 * Foundation; either version 2 of the License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS
 * FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License along with
 * this program. If not, see <http://www.gnu.org/licenses/>.
 */

#include "ConditionMgr.h"
#include "CreatureAI.h"
#include "GameObject.h"
#include "GameObjectAI.h"
#include "GameObjectAIFactory.h"
#include "ObjectMgr.h"
#include "IntegrationTestFixture.h"
#include "TestCreature.h"
#include "TestPlayer.h"
#include "gtest/gtest.h"
#include <memory>
#include <utility>

namespace
{
    constexpr uint32 SIGHT_CREATURE_ENTRY = 900700;
    constexpr uint32 SIGHT_GAMEOBJECT_ENTRY = 900701;
    constexpr uint32 SIGHT_DATA_VALUE = 7;
    constexpr float IN_SIGHT_X = 10.0f;
    constexpr float OUT_OF_SIGHT_X = 1000.0f;
    constexpr char const* SIGHT_GAMEOBJECT_AI = "SightGameObjectAI";

    // The store is only filled from the database
    ObjectVisibilityConditionContainer& VisibilityStore(ConditionMgr& mgr);

    template <ObjectVisibilityConditionContainer ConditionMgr::* Store>
    struct ExposeVisibilityStore
    {
        friend ObjectVisibilityConditionContainer& VisibilityStore(ConditionMgr& mgr) { return mgr.*Store; }
    };

    template struct ExposeVisibilityStore<&ConditionMgr::ObjectVisibilityConditionStore>;

    struct SightAnswers
    {
        bool Script = true;
        bool Condition = true;
        uint32 ScriptCalls = 0;
        uint32 ConditionCalls = 0;

        bool AskScript()
        {
            ++ScriptCalls;
            return Script;
        }

        // Read back by a CONDITION_AI_DATA condition
        uint32 AskCondition()
        {
            ++ConditionCalls;
            return Condition ? SIGHT_DATA_VALUE : 0;
        }
    };

    SightAnswers answers;

    class SightCreatureAI : public CreatureAI
    {
    public:
        explicit SightCreatureAI(Creature* creature) : CreatureAI(creature) { }

        void UpdateAI(uint32 /*diff*/) override { }
        bool CanBeSeen(Player const* /*seer*/) override { return answers.AskScript(); }
        uint32 GetData(uint32 /*id*/) const override { return answers.AskCondition(); }
    };

    class SightGameObjectAI : public GameObjectAI
    {
    public:
        explicit SightGameObjectAI(GameObject* go) : GameObjectAI(go) { }

        static int32 Permissible(GameObject const* /*go*/) { return PERMIT_BASE_NO; }

        bool CanBeSeen(Player const* /*seer*/) override { return answers.AskScript(); }
        uint32 GetData(uint32 /*id*/) const override { return answers.AskCondition(); }
    };

    class SightGameObject : public GameObject
    {
    public:
        void Init(GameObjectTemplate const* goInfo, Map* map)
        {
            Object::_Create(1, goInfo->entry, HighGuid::GameObject);
            SetEntry(goInfo->entry);
            m_goInfo = goInfo;
            SetMap(map);
            SetPhaseMask(1, false);
            SetGoType(GameobjectTypes(goInfo->type));
            SetSpawnedByDefault(true);
            Object::AddToWorld();
            AIM_Initialize();
        }

        void Cleanup()
        {
            if (IsInWorld())
                Object::RemoveFromWorld();
        }
    };

    enum class SightTarget
    {
        Creature,
        GameObject
    };
}

class VisibilityDistanceOrderTest : public IntegrationTestFixture, public WithParamInterface<SightTarget>
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        answers = SightAnswers();

        _player = CreateTestPlayer();

        if (GetParam() == SightTarget::Creature)
        {
            TestCreature* creature = CreateTestCreature(1, SIGHT_CREATURE_ENTRY, TEST_FACTION_HOSTILE_TO_ALL);
            creature->SetEntry(SIGHT_CREATURE_ENTRY);
            creature->SetAI(new SightCreatureAI(creature));
            creature->IsAIEnabled = true;
            _target = creature;
            _conditionKey = { SIGHT_CREATURE_ENTRY, 0 };
        }
        else
        {
            static bool registered = false;
            if (!registered)
            {
                registered = true;
                (new GameObjectAIFactory<SightGameObjectAI>(SIGHT_GAMEOBJECT_AI))->RegisterSelf();
            }

            GameObjectTemplate& goInfo = (*GameObjectTemplates())[SIGHT_GAMEOBJECT_ENTRY];
            goInfo = GameObjectTemplate{};
            goInfo.entry = SIGHT_GAMEOBJECT_ENTRY;
            goInfo.type = GAMEOBJECT_TYPE_GOOBER;
            goInfo.AIName = SIGHT_GAMEOBJECT_AI;

            _gameObject = std::make_unique<SightGameObject>();
            _gameObject->Init(&goInfo, GetTestMap());
            _target = _gameObject.get();
            _conditionKey = { SIGHT_GAMEOBJECT_ENTRY, 1 };
        }

        _condition.ConditionType = CONDITION_AI_DATA;
        _condition.ConditionTarget = 1;
        _condition.ConditionValue2 = SIGHT_DATA_VALUE;
        VisibilityStore(*sConditionMgr)[_conditionKey][0].push_back(&_condition);
    }

    void TearDown() override
    {
        VisibilityStore(*sConditionMgr).erase(_conditionKey);

        if (_gameObject)
            _gameObject->Cleanup();

        _gameObject.reset();
        GameObjectTemplates()->erase(SIGHT_GAMEOBJECT_ENTRY);
        IntegrationTestFixture::TearDown();
    }

    TestPlayer* Player() const { return _player; }

    bool SeesAt(float x, bool distanceCheck = true)
    {
        _target->Relocate(x, 0.0f, 0.0f, 0.0f);
        return _player->CanSeeOrDetect(_target, false, distanceCheck);
    }

private:
    static GameObjectTemplateContainer* GameObjectTemplates()
    {
        return const_cast<GameObjectTemplateContainer*>(sObjectMgr->GetGameObjectTemplates());
    }

    TestPlayer* _player = nullptr;
    WorldObject* _target = nullptr;
    std::unique_ptr<SightGameObject> _gameObject;
    Condition _condition;
    std::pair<uint32, uint32> _conditionKey;
};

TEST_P(VisibilityDistanceOrderTest, OutOfSightIsHiddenWithoutAskingScriptOrCondition)
{
    EXPECT_FALSE(SeesAt(OUT_OF_SIGHT_X));
    EXPECT_EQ(answers.ScriptCalls, 0u);
    EXPECT_EQ(answers.ConditionCalls, 0u);
}

TEST_P(VisibilityDistanceOrderTest, InSightIsSeenWhenScriptAndConditionAllow)
{
    EXPECT_TRUE(SeesAt(IN_SIGHT_X));
    EXPECT_EQ(answers.ScriptCalls, 1u);
    EXPECT_EQ(answers.ConditionCalls, 1u);
}

TEST_P(VisibilityDistanceOrderTest, InSightScriptCanHide)
{
    answers.Script = false;

    EXPECT_FALSE(SeesAt(IN_SIGHT_X));
    EXPECT_EQ(answers.ScriptCalls, 1u);
}

TEST_P(VisibilityDistanceOrderTest, InSightConditionCanHide)
{
    answers.Condition = false;

    EXPECT_FALSE(SeesAt(IN_SIGHT_X));
    EXPECT_EQ(answers.ConditionCalls, 1u);
}

TEST_P(VisibilityDistanceOrderTest, GameMasterSightDoesNotSkipScript)
{
    Player()->m_serverSideVisibilityDetect.SetValue(SERVERSIDE_VISIBILITY_GM, SEC_GAMEMASTER);
    answers.Script = false;

    EXPECT_FALSE(SeesAt(IN_SIGHT_X));
}

TEST_P(VisibilityDistanceOrderTest, WithoutDistanceCheckFarTargetStillAsksScriptAndCondition)
{
    EXPECT_TRUE(SeesAt(OUT_OF_SIGHT_X, false));
    EXPECT_EQ(answers.ScriptCalls, 1u);
    EXPECT_EQ(answers.ConditionCalls, 1u);

    answers.Condition = false;
    EXPECT_FALSE(SeesAt(OUT_OF_SIGHT_X, false));
}

INSTANTIATE_TEST_SUITE_P(Targets, VisibilityDistanceOrderTest, Values(SightTarget::Creature, SightTarget::GameObject),
    [](TestParamInfo<SightTarget> const& info) { return info.param == SightTarget::Creature ? "Creature" : "GameObject"; });
