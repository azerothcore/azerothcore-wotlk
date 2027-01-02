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

// Game headers before IntegrationTestFixture.h (which pulls in using namespace testing).
#include "AreaDefines.h"
#include "Common.h"
#include "DBCEnums.h"
#include "DBCStores.h"
#include "DBCStructure.h"
#include "Define.h"
#include "MapInstanced.h"
#include "MapMgr.h"
#include "Player.h"
#include "PlayerMovementMgr.h"
#include "SharedDefines.h"
#include "SocialMgr.h"
#include "SpellAuraDefines.h"
#include "SpellAuras.h"
#include "SpellInfo.h"
#include "SpellInfoTestHelper.h"
#include "Unit.h"
#include "UnitDefines.h"
#include "UpdateFields.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include "TestMap.h"
#include "TestPlayer.h"
#include "gtest/gtest.h"
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace
{
constexpr uint32 TEST_WORLDPORT_MAP_ID = 0;
constexpr uint32 TEST_MODEL_ID = 99740;
constexpr uint32 TEST_DISPLAY_ID = 99740;
constexpr uint32 TEST_WATER_WALK_SPELL = 99741;
constexpr uint32 TEST_FEATHER_FALL_SPELL = 99742;
constexpr uint32 TEST_HOVER_SPELL = 99743;
constexpr uint32 TEST_GHOST_SPELL = 99744;
constexpr uint32 TEST_FLY_SPELL = 99745;

constexpr uint32 STALE_MOVEMENT_FLAGS = MOVEMENTFLAG_WATERWALKING | MOVEMENTFLAG_FALLING_SLOW |
    MOVEMENTFLAG_HOVER | MOVEMENTFLAG_DISABLE_GRAVITY;

class MovementCaptureMap : public TestMap
{
public:
    bool AddPlayerToMap(Player* player) override
    {
        FlagsOnAdd = player->GetUnitMovementFlags();
        PositionZOnAdd = player->GetPositionZ();
        player->SetMap(this);
        player->AddToWorld();
        static_cast<TestPlayer*>(player)->SetZoneAndAreaForTest(AREA_TIRISFAL_GLADES, AREA_TIRISFAL_GLADES);
        return true;
    }

    uint32 FlagsOnAdd = 0;
    float PositionZOnAdd = 0.0f;
};

class StaleMovementFlagsTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        // Instanceable map skips DB loads in CreateBaseMap and routes CreateMap via GetInstancedMaps().
        MapEntry* mapEntry = const_cast<MapEntry*>(sMapStore.LookupEntry(TEST_WORLDPORT_MAP_ID));
        _savedMapType = mapEntry->map_type;
        mapEntry->map_type = MAP_BATTLEGROUND;
        _baseMap = sMapMgr->CreateBaseMap(TEST_WORLDPORT_MAP_ID)->ToMapInstanced();

        auto* modelData = new CreatureModelDataEntry{};
        modelData->Id = TEST_MODEL_ID;
        modelData->Scale = 1.0f;
        modelData->CollisionWidth = 1.0f;
        modelData->CollisionHeight = 2.0f;
        sCreatureModelDataStore.SetEntry(TEST_MODEL_ID, modelData);

        auto* displayInfo = new CreatureDisplayInfoEntry{};
        displayInfo->Displayid = TEST_DISPLAY_ID;
        displayInfo->ModelId = TEST_MODEL_ID;
        displayInfo->scale = 1.0f;
        sCreatureDisplayInfoStore.SetEntry(TEST_DISPLAY_ID, displayInfo);

        Traveler = CreateTestPlayer(99740, "Traveler");
        Traveler->SetDisplayId(TEST_DISPLAY_ID);
        Traveler->SetNativeDisplayId(TEST_DISPLAY_ID);
        Traveler->SetUnitFlag(UNIT_FLAG_PLAYER_CONTROLLED);
        Traveler->SetFloatValue(UNIT_FIELD_HOVERHEIGHT, 1.0f);
        Traveler->SetSocialForTest(&Social);
        OriginalSession = Traveler->GetSession();
    }

    void TearDown() override
    {
        if (Traveler)
        {
            Traveler->RemoveAllAuras();

            if (Traveler->IsInWorld())
                Traveler->RemoveFromWorld();

            Traveler->SetBattlegroundId(0, BATTLEGROUND_TYPE_NONE, PLAYER_MAX_BATTLEGROUND_QUEUES,
                false, false, TEAM_NEUTRAL);
            Traveler->ResetMap();
            Traveler->SetMap(GetTestMap());
            Traveler->AddToWorld();

            if (OriginalSession)
            {
                Traveler->SetSession(OriginalSession);
                OriginalSession->SetPlayer(Traveler);
            }

            Traveler->SetSocialForTest(nullptr);
        }

        for (std::unique_ptr<WorldSession>& session : _extraSessions)
            session->SetPlayer(nullptr);

        _extraSessions.clear();

        if (_baseMap)
            _baseMap->GetInstancedMaps().clear();

        sMapMgr->UnloadAll();
        _baseMap = nullptr;

        if (MapEntry* mapEntry = const_cast<MapEntry*>(sMapStore.LookupEntry(TEST_WORLDPORT_MAP_ID)))
            mapEntry->map_type = _savedMapType;

        sCreatureDisplayInfoStore.SetEntry(TEST_DISPLAY_ID, nullptr);
        sCreatureModelDataStore.SetEntry(TEST_MODEL_ID, nullptr);

        _maps.clear();
        _spellInfos.clear();
        IntegrationTestFixture::TearDown();
    }

    MovementCaptureMap* AddCopy(uint32 instanceId)
    {
        _maps.push_back(std::make_unique<MovementCaptureMap>());
        MovementCaptureMap* map = _maps.back().get();
        _baseMap->GetInstancedMaps()[instanceId] = map;
        return map;
    }

    void CompleteFarTeleportTo(uint32 instanceId)
    {
        if (Traveler->IsInWorld())
            Traveler->RemoveFromWorld();

        Traveler->SetBattlegroundId(instanceId, BATTLEGROUND_TYPE_NONE, PLAYER_MAX_BATTLEGROUND_QUEUES,
            false, false, TEAM_NEUTRAL);
        Traveler->GetMovementMgr().GetTeleportDest().WorldRelocate(TEST_WORLDPORT_MAP_ID, 0.0f, 0.0f, 0.0f, 0.0f);
        Traveler->GetMovementMgr().SetSemaphoreTeleportFar(1);

        Traveler->GetSession()->HandleMoveWorldportAck();
    }

    WorldSession* ReconnectWithFreshSession(std::string name)
    {
        WorldSession* previousSession = Traveler->GetSession();
        WorldSession* newSession = _extraSessions.emplace_back(std::make_unique<WorldSession>(1, std::move(name), 0,
            nullptr, SEC_PLAYER, EXPANSION_WRATH_OF_THE_LICH_KING, 0, LOCALE_enUS, 0, false, false, 0)).get();
        newSession->InitRBACDataForTest();

        previousSession->SetPlayer(nullptr);
        newSession->SetPlayer(Traveler);
        Traveler->SetSession(newSession);
        newSession->HandlePlayerLoginToCharInWorld(Traveler, previousSession);
        return newSession;
    }

    void ApplySingleAura(uint32 spellId, AuraType auraType)
    {
        _spellInfos.push_back(SpellInfoBuilder()
            .WithId(spellId)
            .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, auraType)
            .BuildUnique());

        SpellInfo const* spellInfo = _spellInfos.back().get();
        Aura* aura = Aura::TryRefreshStackOrCreate(spellInfo, 1, Traveler, Traveler);
        ASSERT_NE(aura, nullptr);
        AuraApplication* application = Traveler->_CreateAuraApplication(aura, 1);
        ASSERT_NE(application, nullptr);
        Traveler->_ApplyAura(application, 1);
    }

    PlayerSocial Social;
    TestPlayer* Traveler = nullptr;
    WorldSession* OriginalSession = nullptr;

private:
    uint32 _savedMapType = MAP_COMMON;
    MapInstanced* _baseMap = nullptr;
    std::vector<std::unique_ptr<MovementCaptureMap>> _maps;
    std::vector<std::unique_ptr<WorldSession>> _extraSessions;
    std::vector<std::unique_ptr<SpellInfo>> _spellInfos;
};
} // namespace

TEST_F(StaleMovementFlagsTest, FarTeleportAckClearsStaleMovementFlags)
{
    MovementCaptureMap* firstCopy = AddCopy(1);
    MovementCaptureMap* secondCopy = AddCopy(2);

    // Flags left in m_movementInfo without backing auras or gravity state must be cleared before AddPlayerToMap
    Traveler->AddUnitMovementFlag(STALE_MOVEMENT_FLAGS);
    CompleteFarTeleportTo(1);

    EXPECT_EQ(firstCopy->FlagsOnAdd & STALE_MOVEMENT_FLAGS, 0u);
    EXPECT_FLOAT_EQ(firstCopy->PositionZOnAdd, 0.0f);

    // Flags backed by an active aura, gravity state or flight stay intact while unbacked ones are stripped
    ApplySingleAura(TEST_WATER_WALK_SPELL, SPELL_AURA_WATER_WALK);
    ApplySingleAura(TEST_FLY_SPELL, SPELL_AURA_FLY);
    Traveler->SetDisableGravity(true);
    Traveler->AddUnitMovementFlag(STALE_MOVEMENT_FLAGS | MOVEMENTFLAG_CAN_FLY);

    CompleteFarTeleportTo(2);

    EXPECT_NE(secondCopy->FlagsOnAdd & MOVEMENTFLAG_WATERWALKING, 0u);
    EXPECT_NE(secondCopy->FlagsOnAdd & MOVEMENTFLAG_DISABLE_GRAVITY, 0u);
    EXPECT_NE(secondCopy->FlagsOnAdd & MOVEMENTFLAG_CAN_FLY, 0u);
    EXPECT_EQ(secondCopy->FlagsOnAdd & (MOVEMENTFLAG_FALLING_SLOW | MOVEMENTFLAG_HOVER), 0u);
}

TEST_F(StaleMovementFlagsTest, ReconnectClearsStaleMovementFlags)
{
    // Flags whose auras or gravity state ended while the client was away must be cleared on reconnect
    Traveler->AddUnitMovementFlag(STALE_MOVEMENT_FLAGS);
    ReconnectWithFreshSession("reconnect-stale");

    EXPECT_EQ(Traveler->GetUnitMovementFlags() & STALE_MOVEMENT_FLAGS, 0u);

    // Ghost water walking, active feather fall and hover auras, gravity disable and GM flight stay intact
    ApplySingleAura(TEST_GHOST_SPELL, SPELL_AURA_GHOST);
    ApplySingleAura(TEST_FEATHER_FALL_SPELL, SPELL_AURA_FEATHER_FALL);
    ApplySingleAura(TEST_HOVER_SPELL, SPELL_AURA_HOVER);
    Traveler->SetDisableGravity(true);
    Traveler->GetSession()->IncrementOrderCounter();
    Traveler->SetCanFly(true);
    Traveler->AddUnitMovementFlag(STALE_MOVEMENT_FLAGS | MOVEMENTFLAG_CAN_FLY);

    ReconnectWithFreshSession("reconnect-backed");

    EXPECT_TRUE(Traveler->HasUnitMovementFlag(MOVEMENTFLAG_WATERWALKING));
    EXPECT_TRUE(Traveler->HasUnitMovementFlag(MOVEMENTFLAG_FALLING_SLOW));
    EXPECT_TRUE(Traveler->HasUnitMovementFlag(MOVEMENTFLAG_HOVER));
    EXPECT_TRUE(Traveler->HasUnitMovementFlag(MOVEMENTFLAG_DISABLE_GRAVITY));
    EXPECT_TRUE(Traveler->HasUnitMovementFlag(MOVEMENTFLAG_CAN_FLY));

    // Waterwalk cheat also keeps MOVEMENTFLAG_WATERWALKING across reconnect
    Traveler->RemoveAllAuras();
    Traveler->SetDisableGravity(false);
    Traveler->SetCommandStatusOn(CHEAT_WATERWALK);
    Traveler->AddUnitMovementFlag(STALE_MOVEMENT_FLAGS);

    ReconnectWithFreshSession("reconnect-cheat");

    EXPECT_TRUE(Traveler->HasUnitMovementFlag(MOVEMENTFLAG_WATERWALKING));
    EXPECT_EQ(Traveler->GetUnitMovementFlags() & (MOVEMENTFLAG_FALLING_SLOW | MOVEMENTFLAG_HOVER |
        MOVEMENTFLAG_DISABLE_GRAVITY), 0u);
}
