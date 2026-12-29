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

#include "GameObject.h"
#include "IntegrationTestFixture.h"
#include "Opcodes.h"
#include "ScriptDefines/ServerScript.h"
#include "Spell.h"
#include "SpellInfoTestHelper.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include <algorithm>
#include <iterator>
#include <memory>
#include <vector>

namespace
{
constexpr uint32 TEST_BUILDING_ENTRY = 900700;
constexpr uint32 TEST_SIEGE_SPELL_ID = 90700;
constexpr uint32 TEST_REPAIR_SPELL_ID = 90701;
constexpr uint32 TEST_BUILDING_HEALTH = 10000;

struct BuildingLog
{
    WorldSession* Receiver = nullptr;
    ObjectGuid Building;
    ObjectGuid Caster;
    ObjectGuid Owner;
    int32 Damage = 0;
    uint32 SpellId = 0;
};

class BuildingLogCapture : public ServerScript
{
public:
    BuildingLogCapture() : ServerScript("BuildingLogCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (!Capturing || packet.GetOpcode() != SMSG_DESTRUCTIBLE_BUILDING_DAMAGE)
            return;

        WorldPacket copy(packet);
        BuildingLog log;
        log.Receiver = session;
        copy >> log.Building.ReadAsPacked();
        copy >> log.Caster.ReadAsPacked();
        copy >> log.Owner.ReadAsPacked();
        copy >> log.Damage;
        copy >> log.SpellId;
        Sent.push_back(log);
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new BuildingLogCapture();
    }

    inline static BuildingLogCapture* Instance = nullptr;
    inline static bool Capturing = false;
    inline static std::vector<BuildingLog> Sent;
};

class TestBuilding : public GameObject
{
public:
    void Init(GameObjectTemplate const* goInfo, Map* map)
    {
        Object::_Create(9701, goInfo->entry, HighGuid::GameObject);
        m_goInfo = goInfo;
        SetMap(map);
        SetPhaseMask(1, false);
        SetGoType(GAMEOBJECT_TYPE_DESTRUCTIBLE_BUILDING);
        m_goValue.Building.Health = TEST_BUILDING_HEALTH / 2;
        m_goValue.Building.MaxHealth = TEST_BUILDING_HEALTH;
        Object::AddToWorld();
    }

    void Cleanup()
    {
        GetObjectVisibilityContainer().CleanVisibilityReferences();
        Object::RemoveFromWorld();
    }

    uint32 GetHealthForTest() const { return m_goValue.Building.Health; }
};

class TestRepairSpell : public Spell
{
public:
    using Spell::Spell;

    void Repair(GameObject* building, int32 amount)
    {
        effectHandleMode = SPELL_EFFECT_HANDLE_HIT_TARGET;
        gameObjTarget = building;
        damage = amount;
        EffectGameObjectRepair(EFFECT_0);
    }
};

class GameObjectBuildingDamageTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        BuildingLogCapture::EnsureRegistered();

        _template.entry = TEST_BUILDING_ENTRY;
        _template.type = GAMEOBJECT_TYPE_DESTRUCTIBLE_BUILDING;
        std::fill(std::begin(_template.raw.data), std::end(_template.raw.data), 0u);

        Building = std::make_unique<TestBuilding>();
        Building->Init(&_template, GetTestMap());

        Attacker = CreateTestPlayer(9711, "Attacker");
        Observer = CreateTestPlayer(9712, "Observer");
        for (TestPlayer* player : { Attacker, Observer })
            player->GetObjectVisibilityContainer().LinkWorldObjectVisibility(Building.get());

        BuildingLogCapture::Sent.clear();
        BuildingLogCapture::Capturing = true;
    }

    void TearDown() override
    {
        BuildingLogCapture::Capturing = false;
        BuildingLogCapture::Sent.clear();
        Building->Cleanup();
        Building.reset();
        IntegrationTestFixture::TearDown();
    }

    static std::vector<BuildingLog> LogsFor(TestPlayer* player)
    {
        std::vector<BuildingLog> logs;
        std::copy_if(BuildingLogCapture::Sent.begin(), BuildingLogCapture::Sent.end(), std::back_inserter(logs),
            [player](BuildingLog const& log) { return log.Receiver == player->GetSession(); });
        return logs;
    }

    std::unique_ptr<TestBuilding> Building;
    TestPlayer* Attacker = nullptr;
    TestPlayer* Observer = nullptr;

private:
    GameObjectTemplate _template{};
};
}

TEST_F(GameObjectBuildingDamageTest, DamageIsSentToEveryPlayerInSight)
{
    Building->ModifyHealth(-500, Attacker, TEST_SIEGE_SPELL_ID);

    for (TestPlayer* player : { Attacker, Observer })
    {
        std::vector<BuildingLog> logs = LogsFor(player);
        ASSERT_EQ(logs.size(), 1u) << player->GetName();
        EXPECT_EQ(logs[0].Building, Building->GetGUID());
        EXPECT_EQ(logs[0].Caster, Attacker->GetGUID());
        EXPECT_EQ(logs[0].Owner, Attacker->GetGUID());
        EXPECT_EQ(logs[0].Damage, 500);
        EXPECT_EQ(logs[0].SpellId, TEST_SIEGE_SPELL_ID);
    }
}

TEST_F(GameObjectBuildingDamageTest, ProtectedBuildingSendsNoLog)
{
    Building->SetDestructibleBuildingModifyState(false);

    Building->ModifyHealth(-500, Attacker, TEST_SIEGE_SPELL_ID);

    EXPECT_EQ(Building->GetHealthForTest(), TEST_BUILDING_HEALTH / 2);
    EXPECT_TRUE(BuildingLogCapture::Sent.empty());
}

TEST_F(GameObjectBuildingDamageTest, RepairIsSentWithItsSpell)
{
    std::unique_ptr<SpellInfo> repairInfo = SpellInfoBuilder()
        .WithId(TEST_REPAIR_SPELL_ID)
        .WithEffect(EFFECT_0, SPELL_EFFECT_GAMEOBJECT_REPAIR)
        .BuildUnique();

    TestRepairSpell spell(Attacker, repairInfo.get(), TRIGGERED_FULL_MASK);
    spell.Repair(Building.get(), 500);

    EXPECT_EQ(Building->GetHealthForTest(), TEST_BUILDING_HEALTH / 2 + 500);
    std::vector<BuildingLog> logs = LogsFor(Attacker);
    ASSERT_EQ(logs.size(), 1u);
    EXPECT_EQ(logs[0].Damage, -500);
    EXPECT_EQ(logs[0].SpellId, TEST_REPAIR_SPELL_ID);
}

TEST_F(GameObjectBuildingDamageTest, DamageWithoutAttackerChangesHealth)
{
    Building->ModifyHealth(-500);

    EXPECT_EQ(Building->GetHealthForTest(), TEST_BUILDING_HEALTH / 2 - 500);
    EXPECT_TRUE(BuildingLogCapture::Sent.empty());
}

TEST_F(GameObjectBuildingDamageTest, EveryHitChangesTheImpactFlag)
{
    Building->ModifyHealth(-500, Attacker, TEST_SIEGE_SPELL_ID);
    EXPECT_TRUE(Building->HasGameObjectFlag(GO_FLAG_IMPACT));

    Building->ModifyHealth(500, Attacker, TEST_REPAIR_SPELL_ID);
    EXPECT_TRUE(Building->HasGameObjectFlag(GO_FLAG_IMPACT));

    Building->ModifyHealth(-500, Attacker, TEST_SIEGE_SPELL_ID);
    EXPECT_FALSE(Building->HasGameObjectFlag(GO_FLAG_IMPACT));
}

TEST_F(GameObjectBuildingDamageTest, StateChangeClearsTheImpactFlag)
{
    for (GameObjectDestructibleState state : { GO_DESTRUCTIBLE_DAMAGED, GO_DESTRUCTIBLE_DESTROYED,
        GO_DESTRUCTIBLE_REBUILDING, GO_DESTRUCTIBLE_INTACT })
    {
        Building->SetGameObjectFlag(GO_FLAG_IMPACT);

        Building->SetDestructibleState(state);

        EXPECT_FALSE(Building->HasGameObjectFlag(GO_FLAG_IMPACT)) << "state " << uint32(state);
    }
}
