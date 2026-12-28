/*
 * This file is part of the AzerothCore Project. See AUTHORS file for Copyright information
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by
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

// Game headers before IntegrationTestFixture.h (which pulls in using namespace testing).
#include "DBCStores.h"
#include "GridTerrainData.h"
#include "Map.h"
#include "ObjectGuid.h"
#include "Opcodes.h"
#include "Player.h"
#include "ScriptDefines/MovementHandlerScript.h"
#include "ScriptMgr.h"
#include "SpellAuras.h"
#include "SpellInfo.h"
#include "Unit.h"
#include "UnitDefines.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include "SpellInfoTestHelper.h"
#include "TestCreature.h"
#include "gtest/gtest.h"
#include <memory>

namespace
{
constexpr uint32 TEST_DISPLAY_ID = 99610;
constexpr uint32 TEST_MODEL_ID = 99610;
constexpr uint32 SPELL_AQUATIC_FORM_TEST = 99611;
constexpr uint32 TEST_CREATURE_ENTRY = 99612;
constexpr float TEST_COLLISION_HEIGHT = 2.0f;
Position const StartPos(10.0f, 20.0f, 30.0f, 1.0f);

class SwimmingTestPlayer : public TestPlayer
{
public:
    using TestPlayer::TestPlayer;

    void SetLiquidForTest(LiquidData const& liquidData)
    {
        _updatePositionData = false;
        _liquidData = liquidData;
    }

    void SetMovementForTest(MovementInfo const& movementInfo)
    {
        m_movementInfo = movementInfo;
    }

    void SetTransGUIDForTest(ObjectGuid const& guid)
    {
        _transGUID = guid;
    }

    [[nodiscard]] ObjectGuid GetTransGUID() const override
    {
        return _transGUID.IsEmpty() ? TestPlayer::GetTransGUID() : _transGUID;
    }

    void ProcessTerrainForTest()
    {
        ProcessTerrainStatusUpdate();
    }

private:
    ObjectGuid _transGUID;
};

class SwimmingStateTest : public IntegrationTestFixture
{
protected:
    static void SetUpTestSuite()
    {
        ScriptRegistry<MovementHandlerScript>::InitEnabledHooksIfNeeded(MOVEMENTHOOK_END);

        auto* modelData = new CreatureModelDataEntry{};
        modelData->Id = TEST_MODEL_ID;
        modelData->Scale = 1.0f;
        modelData->CollisionWidth = 1.0f;
        modelData->CollisionHeight = TEST_COLLISION_HEIGHT;
        sCreatureModelDataStore.SetEntry(TEST_MODEL_ID, modelData);

        auto* displayInfo = new CreatureDisplayInfoEntry{};
        displayInfo->Displayid = TEST_DISPLAY_ID;
        displayInfo->ModelId = TEST_MODEL_ID;
        displayInfo->scale = 1.0f;
        sCreatureDisplayInfoStore.SetEntry(TEST_DISPLAY_ID, displayInfo);
    }

    static void TearDownTestSuite()
    {
        sCreatureDisplayInfoStore.SetEntry(TEST_DISPLAY_ID, nullptr);
        sCreatureModelDataStore.SetEntry(TEST_MODEL_ID, nullptr);
    }

    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        auto* session = new WorldSession(9701, "Swimmer", 0, nullptr, SEC_PLAYER,
            EXPANSION_WRATH_OF_THE_LICH_KING, 0, LOCALE_enUS, 0, false, false, 0);
        session->InitRBACDataForTest();
        session->IncrementOrderCounter();

        _player = new SwimmingTestPlayer(session);
        _player->ForceInitValues(9701);
        _player->SetUInt32Value(UNIT_FIELD_DISPLAYID, TEST_DISPLAY_ID);
        _player->SetUInt32Value(UNIT_FIELD_NATIVEDISPLAYID, TEST_DISPLAY_ID);
        _player->SetUnitFlag(UNIT_FLAG_PLAYER_CONTROLLED);
        _player->SetObjectScale(1.0f);
        _player->SetMaxHealth(10000);
        _player->SetHealth(10000);
        _player->setDeathState(DeathState::Alive);
        session->SetPlayer(_player);
        _player->SetSession(session);
        _player->SetMap(GetTestMap());
        _player->Relocate(StartPos);
        _player->AddToWorld();
    }

    void TearDown() override
    {
        if (_player)
        {
            _player->RemoveAllAuras();
            if (_player->IsInWorld())
                _player->RemoveFromWorld();
        }

        _aquaticAura.reset();
        IntegrationTestFixture::TearDown();
    }

    void ApplyAquaticAura()
    {
        _aquaticAura = SpellInfoBuilder()
            .WithId(SPELL_AQUATIC_FORM_TEST)
            .WithEffect(0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_DUMMY)
            .BuildUnique();
        _aquaticAura->AuraInterruptFlags = AURA_INTERRUPT_FLAG_NOT_UNDERWATER;
        ASSERT_NE(_player->AddAura(_aquaticAura.get(), 1, _player), nullptr);
        ASSERT_TRUE(_player->HasAura(SPELL_AQUATIC_FORM_TEST));
    }

    LiquidData MakeLiquid(LiquidStatus status, float level, float depthLevel = StartPos.GetPositionZ() - 10.0f) const
    {
        LiquidData liquidData;
        liquidData.Status = status;
        liquidData.Level = level;
        liquidData.DepthLevel = depthLevel;
        liquidData.Flags = status == LIQUID_MAP_NO_WATER ? 0 : MAP_LIQUID_TYPE_WATER;
        return liquidData;
    }

    MovementInfo MakeMovementInfo(uint32 flags) const
    {
        MovementInfo movementInfo;
        movementInfo.guid = _player->GetGUID();
        movementInfo.flags = flags;
        movementInfo.time = 1000;
        movementInfo.pos = StartPos;
        return movementInfo;
    }

    void ProcessMove(Opcodes opcode, uint32 flags)
    {
        MovementInfo movementInfo = MakeMovementInfo(flags);
        WorldPacket packet(opcode, 0);
        ASSERT_TRUE(_player->GetSession()->ProcessMovementInfo(movementInfo, _player, _player, packet));
    }

    TestCreature* CreateSwimmingCreature(ObjectGuid::LowType guidLow, bool canSwim)
    {
        TestCreature* creature = CreateTestCreature(guidLow, TEST_CREATURE_ENTRY, TEST_FACTION_HOSTILE_TO_MONSTERS);
        creature->SetUInt32Value(UNIT_FIELD_DISPLAYID, TEST_DISPLAY_ID);
        creature->SetUInt32Value(UNIT_FIELD_NATIVEDISPLAYID, TEST_DISPLAY_ID);
        creature->SetObjectScale(1.0f);
        creature->Relocate(StartPos);
        if (canSwim)
            creature->SetUnitFlag(UNIT_FLAG_SWIMMING);

        return creature;
    }

    PositionFullTerrainStatus MakeTerrain(LiquidStatus status, float level, float depthLevel)
    {
        PositionFullTerrainStatus data;
        data.floorZ = StartPos.GetPositionZ();
        data.liquidInfo = MakeLiquid(status, level, depthLevel);
        return data;
    }

    SwimmingTestPlayer* _player = nullptr;

private:
    std::unique_ptr<SpellInfo> _aquaticAura;
};
}

TEST_F(SwimmingStateTest, KeepsUnderwaterAuraWithSwimmingFlagWhenLiquidDataIsMissing)
{
    ApplyAquaticAura();
    _player->SetMovementForTest(MakeMovementInfo(MOVEMENTFLAG_SWIMMING));
    _player->SetLiquidForTest(MakeLiquid(LIQUID_MAP_NO_WATER, 0.0f, 0.0f));

    _player->ProcessTerrainForTest();

    EXPECT_TRUE(_player->HasAura(SPELL_AQUATIC_FORM_TEST));
}

TEST_F(SwimmingStateTest, RemovesUnderwaterAuraWithoutSwimmingFlagOrLiquidData)
{
    ApplyAquaticAura();
    _player->SetMovementForTest(MakeMovementInfo(0));
    _player->SetLiquidForTest(MakeLiquid(LIQUID_MAP_NO_WATER, 0.0f, 0.0f));

    _player->ProcessTerrainForTest();

    EXPECT_FALSE(_player->HasAura(SPELL_AQUATIC_FORM_TEST));
}

TEST_F(SwimmingStateTest, TreatsDeepLiquidAsSwimmingWithoutSwimmingFlag)
{
    ApplyAquaticAura();
    _player->SetMovementForTest(MakeMovementInfo(0));
    _player->SetLiquidForTest(MakeLiquid(LIQUID_MAP_IN_WATER,
        StartPos.GetPositionZ() + TEST_COLLISION_HEIGHT * 0.75f + 0.1f));

    _player->ProcessTerrainForTest();

    EXPECT_TRUE(_player->HasAura(SPELL_AQUATIC_FORM_TEST));
}

TEST_F(SwimmingStateTest, DoesNotTreatShallowLiquidAsSwimmingWithoutSwimmingFlag)
{
    ApplyAquaticAura();
    _player->SetMovementForTest(MakeMovementInfo(0));
    _player->SetLiquidForTest(MakeLiquid(LIQUID_MAP_IN_WATER,
        StartPos.GetPositionZ() + TEST_COLLISION_HEIGHT * 0.75f - 0.1f));

    _player->ProcessTerrainForTest();

    EXPECT_FALSE(_player->HasAura(SPELL_AQUATIC_FORM_TEST));
}

TEST_F(SwimmingStateTest, DoesNotTreatDeepLiquidAsSwimmingOnTransportOrVehicle)
{
    ApplyAquaticAura();
    _player->SetMovementForTest(MakeMovementInfo(0));
    _player->SetLiquidForTest(MakeLiquid(LIQUID_MAP_UNDER_WATER, StartPos.GetPositionZ() + 5.0f));
    _player->SetTransGUIDForTest(ObjectGuid::Create<HighGuid::Player>(987654));

    _player->ProcessTerrainForTest();

    EXPECT_FALSE(_player->HasAura(SPELL_AQUATIC_FORM_TEST));
}

TEST_F(SwimmingStateTest, KeepsUnderwaterAuraDuringUnderwaterJumpWhenLiquidDataIsMissing)
{
    ApplyAquaticAura();
    _player->SetInWater(true);
    _player->SetMovementForTest(MakeMovementInfo(MOVEMENTFLAG_FALLING));
    _player->SetLiquidForTest(MakeLiquid(LIQUID_MAP_NO_WATER, 0.0f, 0.0f));

    _player->ProcessTerrainForTest();

    EXPECT_TRUE(_player->HasAura(SPELL_AQUATIC_FORM_TEST));
}

TEST_F(SwimmingStateTest, MovementStartSwimUsesIncomingStateWhenLiquidDataIsMissing)
{
    ApplyAquaticAura();
    _player->SetMovementForTest(MakeMovementInfo(0));

    ProcessMove(MSG_MOVE_START_SWIM, MOVEMENTFLAG_SWIMMING);

    EXPECT_TRUE(_player->IsInWater());
    EXPECT_TRUE(_player->HasAura(SPELL_AQUATIC_FORM_TEST));
}

TEST_F(SwimmingStateTest, MovementStopSwimClearsStateAndAuraWithoutLiquidData)
{
    ApplyAquaticAura();
    ProcessMove(MSG_MOVE_START_SWIM, MOVEMENTFLAG_SWIMMING);
    ASSERT_TRUE(_player->IsInWater());

    ProcessMove(MSG_MOVE_STOP_SWIM, MOVEMENTFLAG_FALLING);

    EXPECT_FALSE(_player->IsInWater());
    EXPECT_FALSE(_player->HasAura(SPELL_AQUATIC_FORM_TEST));
}

TEST_F(SwimmingStateTest, MovementJumpUnderwaterKeepsStateAndAuraWithoutLiquidData)
{
    ApplyAquaticAura();
    ProcessMove(MSG_MOVE_START_SWIM, MOVEMENTFLAG_SWIMMING);
    ASSERT_TRUE(_player->IsInWater());

    ProcessMove(MSG_MOVE_JUMP, MOVEMENTFLAG_FALLING);

    EXPECT_TRUE(_player->IsInWater());
    EXPECT_TRUE(_player->HasAura(SPELL_AQUATIC_FORM_TEST));
}

TEST_F(SwimmingStateTest, CreatureCannotSwimFlagOverridesSwimAbility)
{
    TestCreature* creature = CreateSwimmingCreature(9801, true);
    creature->SetControlledByPlayer(true);
    creature->SetUnitFlag(UNIT_FLAG_PLAYER_CONTROLLED);
    creature->SetUnitFlag(UNIT_FLAG_CANNOT_SWIM);

    EXPECT_FALSE(creature->CanSwim());

    creature->ProcessPositionDataChanged(MakeTerrain(LIQUID_MAP_UNDER_WATER, StartPos.GetPositionZ() + 5.0f,
        StartPos.GetPositionZ() - 10.0f));
    EXPECT_FALSE(creature->HasUnitMovementFlag(MOVEMENTFLAG_SWIMMING));
}

TEST_F(SwimmingStateTest, CreatureSwimFlagUsesLiquidSurfaceDepth)
{
    TestCreature* creature = CreateSwimmingCreature(9802, true);

    creature->ProcessPositionDataChanged(MakeTerrain(LIQUID_MAP_IN_WATER,
        StartPos.GetPositionZ() + TEST_COLLISION_HEIGHT * 0.75f - 0.1f, StartPos.GetPositionZ() - 10.0f));
    EXPECT_FALSE(creature->HasUnitMovementFlag(MOVEMENTFLAG_SWIMMING));

    creature->SetUnitFlag(UNIT_FLAG_SWIMMING);
    creature->ProcessPositionDataChanged(MakeTerrain(LIQUID_MAP_IN_WATER,
        StartPos.GetPositionZ() + TEST_COLLISION_HEIGHT * 0.75f + 0.1f, StartPos.GetPositionZ() - 10.0f));
    EXPECT_TRUE(creature->HasUnitMovementFlag(MOVEMENTFLAG_SWIMMING));
}

TEST_F(SwimmingStateTest, CreatureSwimFlagIgnoresWaterWalking)
{
    TestCreature* creature = CreateSwimmingCreature(9803, true);

    creature->ProcessPositionDataChanged(MakeTerrain(LIQUID_MAP_WATER_WALK,
        StartPos.GetPositionZ() + 0.05f, StartPos.GetPositionZ() - 10.0f));

    EXPECT_FALSE(creature->HasUnitMovementFlag(MOVEMENTFLAG_SWIMMING));
}
