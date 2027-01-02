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

#include "DBCStores.h"
#include "GameObjectModel.h"
#include "SmartScript.h"
#include "VMapDefinitions.h"
#include "WorldModel.h"
// last, its "using namespace testing" makes Field ambiguous in the headers above
#include "IntegrationTestFixture.h"
#include "gtest/gtest.h"
#include <cstdio>
#include <filesystem>
#include <memory>
#include <string>
#include <vector>

namespace
{
constexpr uint32 ENTRY_CASTER = 1000;
constexpr uint32 ENTRY_TARGET = 1001;
constexpr uint32 DISPLAY_ID = 900001;
constexpr uint32 MAX_DIST = 30;
constexpr float IN_RANGE = 10.0f;
constexpr float OUT_OF_RANGE = 60.0f;
constexpr float WALL_X = 5.0f; // between the caster and both target positions
constexpr uint32 RAN = 1; // emote state the event's action sets
constexpr char WALL_NAME[] = "SmartScriptLosEventWall";

class LosTestCreature : public TestCreature
{
public:
    bool IsEngaged() const override { return Engaged; }

    bool Engaged = false;
};

class WallOwner : public GameObjectModelOwnerBase
{
public:
    bool IsSpawned() const override { return true; }
    uint32 GetDisplayId() const override { return DISPLAY_ID; }
    uint32 GetPhaseMask() const override { return 1; }
    G3D::Vector3 GetPosition() const override { return { WALL_X, 0.0f, 0.0f }; }
    float GetOrientation() const override { return 0.0f; }
    float GetScale() const override { return 1.0f; }
    void DebugVisualizeCorner(G3D::Vector3 const& /*corner*/) const override { }
};

// writes the two files a game object model is loaded from, so line of sight is blocked by the real collision code
std::unique_ptr<GameObjectModel> CreateWall()
{
    std::string const dataPath = testing::TempDir() + "smartscript_los_event/";
    std::filesystem::create_directories(dataPath + "vmaps");

    G3D::AABox const bound(G3D::Vector3(-1.0f, -50.0f, -50.0f), G3D::Vector3(1.0f, 50.0f, 50.0f));
    std::vector<G3D::Vector3> vertices{ { 0.0f, -50.0f, -50.0f }, { 0.0f, 50.0f, -50.0f },
        { 0.0f, 50.0f, 50.0f }, { 0.0f, -50.0f, 50.0f } };
    std::vector<VMAP::MeshTriangle> triangles{ { 0, 1, 2 }, { 0, 2, 3 } };
    std::vector<VMAP::GroupModel> groups;
    groups.emplace_back(0, 0, bound);
    groups.back().setMeshData(vertices, triangles);
    VMAP::WorldModel worldModel;
    worldModel.setGroupModels(groups);
    EXPECT_TRUE(worldModel.writeFile(dataPath + "vmaps/" + WALL_NAME + ".vmo"));

    FILE* list = fopen((dataPath + "vmaps/" + VMAP::GAMEOBJECT_MODELS).c_str(), "wb");
    if (!list)
        return nullptr;

    uint32 const displayId = DISPLAY_ID;
    uint8 const isWmo = 0;
    uint32 const nameLength = sizeof(WALL_NAME) - 1;
    fwrite(VMAP::VMAP_MAGIC, 1, 8, list);
    fwrite(&displayId, sizeof(displayId), 1, list);
    fwrite(&isWmo, sizeof(isWmo), 1, list);
    fwrite(&nameLength, sizeof(nameLength), 1, list);
    fwrite(WALL_NAME, 1, nameLength, list);
    fwrite(&bound.low(), sizeof(G3D::Vector3), 1, list);
    fwrite(&bound.high(), sizeof(G3D::Vector3), 1, list);
    fclose(list);

    LoadGameObjectModelList(dataPath);
    std::unique_ptr<GameObjectModel> wall(GameObjectModel::Create(std::make_unique<WallOwner>(), dataPath));
    std::filesystem::remove_all(dataPath);
    return wall;
}

struct LosCase
{
    SMART_EVENT event;
    SmartEvent::LOSHostilityMode mode;
    bool playerOnly;
    bool engaged;
    bool player;
    bool hostile;
    bool inRange;
    bool inSight;

    bool PassesAllButSight() const
    {
        return engaged == (event == SMART_EVENT_IC_LOS) && inRange && (player || !playerOnly) &&
            (mode == SmartEvent::LOSHostilityMode::Any || hostile == (mode == SmartEvent::LOSHostilityMode::Hostile));
    }

    std::string Describe() const
    {
        return std::string(event == SMART_EVENT_IC_LOS ? "IC_LOS" : "OOC_LOS") +
            " mode=" + std::to_string(uint32(mode)) + " playerOnly=" + std::to_string(playerOnly) +
            " engaged=" + std::to_string(engaged) + " player=" + std::to_string(player) +
            " hostile=" + std::to_string(hostile) + " inRange=" + std::to_string(inRange) +
            " inSight=" + std::to_string(inSight);
    }
};

class SmartScriptLosEventTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        EnsureDisplayInfo();

        ON_CALL(*GetWorldMock(), getBoolConfig(CONFIG_CHECK_GOBJECT_LOS)).WillByDefault([this](ServerConfigs)
        {
            ++SightChecks; // read once by each Map::isInLineOfSight
            return true;
        });

        _wall = CreateWall();
        ASSERT_TRUE(_wall);
        GetTestMap()->InsertGameObjectModel(*_wall);
        GetTestMap()->Balance();

        _caster = std::make_unique<LosTestCreature>();
        Prepare(*_caster, 1, ENTRY_CASTER);

        _creature = std::make_unique<LosTestCreature>();
        Prepare(*_creature, 2, ENTRY_TARGET);

        _player = CreateTestPlayer();
        _player->SetPhaseMask(1, false);
        _player->SetNativeDisplayId(DISPLAY_ID);
    }

    void TearDown() override
    {
        if (_wall)
            GetTestMap()->RemoveGameObjectModel(*_wall);

        _wall.reset();
        _caster.reset();
        _creature.reset();
        IntegrationTestFixture::TearDown();
    }

    std::unique_ptr<SmartScript> NewScript(SMART_EVENT event, SmartEvent::LOSHostilityMode mode, bool playerOnly,
        uint32 cooldown = 0)
    {
        auto script = std::make_unique<SmartScript>();
        script->OnInitialize(_caster.get());
        script->AddEvent(event, 0, uint32(mode), MAX_DIST, cooldown, cooldown, playerOnly, 0,
            SMART_ACTION_SET_EMOTE_STATE, RAN, 0, 0, 0, 0, 0, SMART_TARGET_SELF, 0, 0, 0, 0, 0);
        script->OnUpdate(1); // installs the event
        return script;
    }

    // returns whether the event ran
    bool Move(SmartScript& script, LosCase const& los)
    {
        Unit* target = _creature.get();
        if (los.player)
            target = _player;

        _caster->Engaged = los.engaged;
        _caster->SetEmoteState(EMOTE_ONESHOT_NONE);
        uint32 const faction = los.hostile ? TEST_FACTION_HOSTILE_TO_MONSTERS : TEST_FACTION_HOSTILE_TO_ALL;
        _creature->SetFaction(faction); // TestCreature's, Unit::SetFaction needs a creature template
        _player->SetFaction(faction);
        target->Relocate(los.inRange ? IN_RANGE : OUT_OF_RANGE, 0.0f, 0.0f);
        if (los.inSight)
            _wall->disable();
        else
            _wall->enable(1);

        SightChecks = 0;
        script.OnMoveInLineOfSight(target);
        return _caster->GetUInt32Value(UNIT_NPC_EMOTESTATE) == RAN;
    }

    template <typename Check>
    void ForEachCase(Check check)
    {
        for (SMART_EVENT event : { SMART_EVENT_OOC_LOS, SMART_EVENT_IC_LOS })
            for (SmartEvent::LOSHostilityMode mode : { SmartEvent::LOSHostilityMode::Hostile,
                SmartEvent::LOSHostilityMode::NotHostile, SmartEvent::LOSHostilityMode::Any })
                for (bool playerOnly : { false, true })
                {
                    std::unique_ptr<SmartScript> script = NewScript(event, mode, playerOnly);
                    for (uint32 bits = 0; bits < 32; ++bits)
                    {
                        LosCase const los{ event, mode, playerOnly, (bits & 1) != 0, (bits & 2) != 0,
                            (bits & 4) != 0, (bits & 8) != 0, (bits & 16) != 0 };
                        bool const ran = Move(*script, los);
                        check(los, ran);
                    }
                }
    }

    uint32 SightChecks = 0;

private:
    static void EnsureDisplayInfo()
    {
        if (!sCreatureModelDataStore.LookupEntry(DISPLAY_ID))
        {
            auto* model = new CreatureModelDataEntry{};
            model->Id = DISPLAY_ID;
            model->Scale = 1.0f;
            model->CollisionHeight = 2.0f;
            sCreatureModelDataStore.SetEntry(DISPLAY_ID, model);
        }

        if (!sCreatureDisplayInfoStore.LookupEntry(DISPLAY_ID))
        {
            auto* display = new CreatureDisplayInfoEntry{};
            display->Displayid = DISPLAY_ID;
            display->ModelId = DISPLAY_ID;
            display->scale = 1.0f;
            sCreatureDisplayInfoStore.SetEntry(DISPLAY_ID, display);
        }
    }

    void Prepare(LosTestCreature& creature, ObjectGuid::LowType guidLow, uint32 entry)
    {
        creature.ForceInitValues(guidLow, entry);
        creature.SetEntry(entry);
        creature.SetTestMap(GetTestMap());
        creature.SetInWorld(true);
        creature.SetAlive(true);
        creature.SetPhase(1);
        creature.SetFaction(TEST_FACTION_HOSTILE_TO_ALL);
        creature.SetNativeDisplayId(DISPLAY_ID);
    }

    std::unique_ptr<GameObjectModel> _wall;
    std::unique_ptr<LosTestCreature> _caster;
    std::unique_ptr<LosTestCreature> _creature;
    TestPlayer* _player = nullptr;
};
} // namespace

TEST_F(SmartScriptLosEventTest, RunsOnlyForAMatchingTargetInRangeAndInSight)
{
    uint32 ran = 0;
    ForEachCase([&](LosCase const& los, bool didRun)
    {
        EXPECT_EQ(los.PassesAllButSight() && los.inSight, didRun) << los.Describe();
        ran += didRun;
    });
    EXPECT_GT(ran, 0u);
}

TEST_F(SmartScriptLosEventTest, AsksForSightOnlyOfATargetThatPassesTheOtherChecks)
{
    ForEachCase([&](LosCase const& los, bool /*didRun*/)
    {
        EXPECT_EQ(los.PassesAllButSight() ? 1u : 0u, SightChecks) << los.Describe();
    });
}

TEST_F(SmartScriptLosEventTest, AnUnseenTargetDoesNotStartTheCooldown)
{
    for (SMART_EVENT event : { SMART_EVENT_OOC_LOS, SMART_EVENT_IC_LOS })
    {
        std::unique_ptr<SmartScript> script = NewScript(event, SmartEvent::LOSHostilityMode::Any, false, 5000);
        LosCase los{ event, SmartEvent::LOSHostilityMode::Any, false, event == SMART_EVENT_IC_LOS,
            false, true, true, false };
        EXPECT_FALSE(Move(*script, los)) << los.Describe();

        los.inSight = true;
        EXPECT_TRUE(Move(*script, los)) << los.Describe();
        EXPECT_FALSE(Move(*script, los)) << "on cooldown, " << los.Describe();
    }
}
