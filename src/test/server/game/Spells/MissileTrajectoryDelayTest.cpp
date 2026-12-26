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

// Game headers before IntegrationTestFixture.h (which pulls in using namespace testing).
#include "CellImpl.h"
#include "DBCStores.h"
#include "GameObject.h"
#include "ObjectAccessor.h"
#include "Opcodes.h"
#include "Spell.h"
#include "SpellMgr.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include "gtest/gtest.h"
#include <cmath>
#include <vector>

namespace
{
constexpr uint32 TEST_RANGE_100YD_ID = 997;
constexpr uint32 TEST_RADIUS_50YD_ID = 997;
constexpr uint32 TEST_DISPLAY_ID = 90140;
constexpr uint32 TEST_MODEL_ID = 90140;

constexpr uint32 TEST_TRAJ_SPELL_ID = 99710;
constexpr uint32 TEST_UNIT_MISSILE_SPELL_ID = 99714;
constexpr uint32 TEST_GO_MISSILE_SPELL_ID = 99715;
constexpr uint32 TEST_MULTI_UNIT_MISSILE_SPELL_ID = 99716;

struct DecodedSetProjectilePos
{
    ObjectGuid CasterGuid;
    uint8 CastCount = 0;
    float X = 0.0f;
    float Y = 0.0f;
    float Z = 0.0f;
};

class MissileCapturePlayer : public TestPlayer
{
public:
    using TestPlayer::SendMessageToSet;
    using TestPlayer::TestPlayer;

    void SendMessageToSet(WorldPacket const* data, bool /*self*/) const override
    {
        _broadcasts.push_back(*data);
    }

    void SendMessageToSet(WorldPacket const* data, Player const* /*skipped_rcvr*/) const override
    {
        _broadcasts.push_back(*data);
    }

    void SetCurrentSpellForTest(CurrentSpellTypes type, Spell* spell)
    {
        m_currentSpells[type] = spell;
    }

    void ClearBroadcasts() { _broadcasts.clear(); }
    std::vector<WorldPacket> const& Broadcasts() const { return _broadcasts; }

private:
    mutable std::vector<WorldPacket> _broadcasts;
};

class MissileTestGameObject : public GameObject
{
public:
    void Init(ObjectGuid::LowType guidLow, GameObjectTemplate const* goInfo, Map* map, Position const& pos)
    {
        Object::_Create(guidLow, goInfo->entry, HighGuid::GameObject);
        m_goInfo = goInfo;
        SetMap(map);
        Relocate(pos);
        SetPhaseMask(1, false);
        SetGoType(GameobjectTypes(goInfo->type));
        SetGoState(GO_STATE_READY);
        SetSpawnedByDefault(true);
        m_respawnTime = 0;
        m_respawnDelayTime = 0;
        Object::AddToWorld();
    }

    void Cleanup()
    {
        if (IsInWorld())
            Object::RemoveFromWorld();

        m_goInfo = nullptr;
        ResetMap();
    }
};

// Puts a creature into the grid of the map, so that the spells of others find it
struct MapGridAccessor : public TestMap
{
    static void AddCreature(TestMap* map, Creature* creature)
    {
        Cell cell(creature->GetPositionX(), creature->GetPositionY());
        GridCoord coord(cell.GridX(), cell.GridY());
        map->EnsureGridCreated(coord);
        if (MapGridType* grid = (map->*&MapGridAccessor::_mapGridManager).GetGrid(coord.x_coord, coord.y_coord))
            grid->SetObjectDataLoaded();

        void (Map::*addToGrid)(Creature*, Cell const&) = &MapGridAccessor::AddToGrid<Creature>;
        (map->*addToGrid)(creature, cell);
    }
};

struct SpellFriendAccessor : public Spell
{
    using Spell::Spell;
    using Spell::AddGOTarget;
    using Spell::AddUnitTarget;
    using Spell::SelectImplicitTrajTargets;
    using Spell::m_UniqueGOTargetInfo;
    using Spell::m_UniqueTargetInfo;
};

SpellEntry* MakeBaseSpellEntry(uint32 id)
{
    auto* entry = new SpellEntry{};
    entry->Id = id;
    entry->EquippedItemClass = -1;
    entry->SchoolMask = SPELL_SCHOOL_MASK_NORMAL;
    for (auto& name : entry->SpellName)
        name = "";
    for (auto& rank : entry->Rank)
        rank = "";
    return entry;
}

WorldPacket BuildProjectilePosPacket(ObjectGuid casterGuid, uint32 spellId, uint8 castCount,
    float x, float y, float z)
{
    WorldPacket packet(CMSG_UPDATE_PROJECTILE_POSITION, 32);
    packet << casterGuid << spellId << castCount << x << y << z;
    return packet;
}

std::vector<DecodedSetProjectilePos> ExtractSetProjectilePosPackets(MissileCapturePlayer const* player)
{
    std::vector<DecodedSetProjectilePos> result;
    for (WorldPacket pkt : player->Broadcasts())
    {
        if (pkt.GetOpcode() != SMSG_SET_PROJECTILE_POSITION)
            continue;

        DecodedSetProjectilePos decoded;
        pkt >> decoded.CasterGuid >> decoded.CastCount >> decoded.X >> decoded.Y >> decoded.Z;
        result.push_back(decoded);
    }

    return result;
}

class MissileTrajectoryDelayTest : public IntegrationTestFixture
{
protected:
    static void SetUpTestSuite()
    {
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

        auto* range100 = new SpellRangeEntry{};
        range100->ID = TEST_RANGE_100YD_ID;
        range100->RangeMax[0] = 100.0f;
        range100->RangeMax[1] = 100.0f;
        sSpellRangeStore.SetEntry(TEST_RANGE_100YD_ID, range100);

        auto* radius50 = new SpellRadiusEntry{};
        radius50->ID = TEST_RADIUS_50YD_ID;
        radius50->RadiusMin = 50.0f;
        radius50->RadiusMax = 50.0f;
        sSpellRadiusStore.SetEntry(TEST_RADIUS_50YD_ID, radius50);

        auto registerSpell = [](SpellEntry* entry, uint32 explicitTargetMask)
        {
            sSpellStore.SetEntry(entry->Id, entry);
            auto* info = new SpellInfo(entry);
            info->ExplicitTargetMask = explicitTargetMask;
            sSpellMgr->SetSpellInfoForTest(entry->Id, info);
        };

        {
            SpellEntry* e = MakeBaseSpellEntry(TEST_TRAJ_SPELL_ID);
            e->RangeIndex = TEST_RANGE_100YD_ID;
            e->Targets = TARGET_FLAG_DEST_LOCATION;
            e->Speed = 10.0f;
            e->Effect[0] = SPELL_EFFECT_DUMMY;
            e->EffectImplicitTargetA[0] = TARGET_DEST_TRAJ;
            registerSpell(e, TARGET_FLAG_SOURCE_LOCATION | TARGET_FLAG_DEST_LOCATION);
        }

        {
            SpellEntry* e = MakeBaseSpellEntry(TEST_UNIT_MISSILE_SPELL_ID);
            e->RangeIndex = TEST_RANGE_100YD_ID;
            e->Speed = 24.0f;
            e->AttributesEx3 = SPELL_ATTR3_ALWAYS_HIT;
            e->Effect[0] = SPELL_EFFECT_SCHOOL_DAMAGE;
            e->EffectBasePoints[0] = 99;
            e->EffectImplicitTargetA[0] = TARGET_UNIT_TARGET_ENEMY;
            registerSpell(e, TARGET_FLAG_UNIT_ENEMY);
            SpellInfo* info = const_cast<SpellInfo*>(sSpellMgr->GetSpellInfo(TEST_UNIT_MISSILE_SPELL_ID));
            info->AttributesCu |= SPELL_ATTR0_CU_NEGATIVE;
        }

        {
            SpellEntry* e = MakeBaseSpellEntry(TEST_GO_MISSILE_SPELL_ID);
            e->RangeIndex = TEST_RANGE_100YD_ID;
            e->Speed = 20.0f;
            e->Effect[0] = SPELL_EFFECT_DUMMY;
            e->EffectImplicitTargetA[0] = TARGET_GAMEOBJECT_TARGET;
            registerSpell(e, TARGET_FLAG_GAMEOBJECT);
        }

        {
            SpellEntry* e = MakeBaseSpellEntry(TEST_MULTI_UNIT_MISSILE_SPELL_ID);
            e->RangeIndex = TEST_RANGE_100YD_ID;
            e->Speed = 24.0f;
            e->AttributesEx3 = SPELL_ATTR3_ALWAYS_HIT;
            e->Effect[0] = SPELL_EFFECT_SCHOOL_DAMAGE;
            e->EffectBasePoints[0] = 99;
            e->EffectImplicitTargetA[0] = TARGET_UNIT_TARGET_ENEMY;
            e->Effect[1] = SPELL_EFFECT_SCHOOL_DAMAGE;
            e->EffectBasePoints[1] = 99;
            e->EffectRadiusIndex[1] = TEST_RADIUS_50YD_ID;
            e->EffectImplicitTargetA[1] = TARGET_UNIT_SRC_AREA_ENEMY;
            registerSpell(e, TARGET_FLAG_UNIT_ENEMY);
            SpellInfo* info = const_cast<SpellInfo*>(sSpellMgr->GetSpellInfo(TEST_MULTI_UNIT_MISSILE_SPELL_ID));
            info->AttributesCu |= SPELL_ATTR0_CU_NEGATIVE;
        }
    }

    static void TearDownTestSuite()
    {
        uint32 const spellIds[] = {
            TEST_TRAJ_SPELL_ID, TEST_UNIT_MISSILE_SPELL_ID, TEST_GO_MISSILE_SPELL_ID,
            TEST_MULTI_UNIT_MISSILE_SPELL_ID
        };
        for (uint32 id : spellIds)
        {
            sSpellMgr->SetSpellInfoForTest(id, nullptr);
            sSpellStore.SetEntry(id, nullptr);
        }

        sSpellRangeStore.SetEntry(TEST_RANGE_100YD_ID, nullptr);
        sSpellRadiusStore.SetEntry(TEST_RADIUS_50YD_ID, nullptr);
        sCreatureDisplayInfoStore.SetEntry(TEST_DISPLAY_ID, nullptr);
        sCreatureModelDataStore.SetEntry(TEST_MODEL_ID, nullptr);
    }

    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        auto* session = new WorldSession(9701, "MissileCaster", 0, nullptr, SEC_PLAYER,
            EXPANSION_WRATH_OF_THE_LICH_KING, 0, LOCALE_enUS, 0, false, false, 0);
        session->InitRBACDataForTest();
        _caster = new MissileCapturePlayer(session);
        _caster->ForceInitValues(9701);
        _caster->SetUInt32Value(UNIT_FIELD_DISPLAYID, TEST_DISPLAY_ID);
        _caster->SetUInt32Value(UNIT_FIELD_NATIVEDISPLAYID, TEST_DISPLAY_ID);
        _caster->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
        _caster->SetPhaseMask(1, false);
        _caster->SetMaxHealth(10000);
        _caster->SetHealth(10000);
        session->SetPlayer(_caster);
        _caster->SetSession(session);
        _caster->SetMap(GetTestMap());
        _caster->Relocate(0.0f, 0.0f, 0.0f, 0.0f);
        _caster->AddToWorld();
        ObjectAccessor::AddObject(static_cast<Player*>(_caster));
    }

    void TearDown() override
    {
        for (MissileTestGameObject* go : _spawnedGOs)
        {
            GetTestMap()->GetObjectsStore().Remove<GameObject>(go->GetGUID());
            go->Cleanup();
            delete go;
        }
        _spawnedGOs.clear();

        for (GameObjectTemplate* tmpl : _goTemplates)
            delete tmpl;
        _goTemplates.clear();

        if (_caster)
        {
            _caster->m_Events.KillAllEvents(true);
            _caster->SetCurrentSpellForTest(CURRENT_GENERIC_SPELL, nullptr);
            ObjectAccessor::RemoveObject(static_cast<Player*>(_caster));
            if (_caster->IsInWorld())
                _caster->RemoveFromWorld();

            _caster = nullptr;
        }

        IntegrationTestFixture::TearDown();
    }

    MissileCapturePlayer* GetCaster() const { return _caster; }

    Spell* LaunchDelayedTrajSpell(uint8 castCount, Position const& dst)
    {
        SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(TEST_TRAJ_SPELL_ID);
        auto* spell = new Spell(_caster, spellInfo, TRIGGERED_NONE);
        spell->m_cast_count = castCount;

        SpellCastTargets targets;
        targets.SetSrc(0.0f, 0.0f, 0.0f);
        targets.SetDst(dst);
        targets.SetElevation(0.4f);
        targets.SetSpeed(20.0f);

        spell->prepare(&targets);
        _caster->m_Events.Update(1);
        return spell;
    }

    TestCreature* SpawnEnemyCreature(ObjectGuid::LowType guidLow, Position const& pos)
    {
        TestCreature* creature = CreateTestCreature(guidLow, 99700 + static_cast<uint32>(guidLow),
            TEST_FACTION_HOSTILE_TO_ALL);
        creature->SetUInt32Value(UNIT_FIELD_DISPLAYID, TEST_DISPLAY_ID);
        creature->SetUInt32Value(UNIT_FIELD_NATIVEDISPLAYID, TEST_DISPLAY_ID);
        creature->Relocate(pos);
        return creature;
    }

    MissileTestGameObject* SpawnGameObject(ObjectGuid::LowType guidLow, Position const& pos)
    {
        auto* tmpl = new GameObjectTemplate{};
        tmpl->entry = 99700 + static_cast<uint32>(guidLow);
        tmpl->type = GAMEOBJECT_TYPE_GENERIC;
        _goTemplates.push_back(tmpl);

        auto* go = new MissileTestGameObject();
        go->Init(guidLow, tmpl, GetTestMap(), pos);
        GetTestMap()->GetObjectsStore().Insert<GameObject>(go->GetGUID(), go);
        _spawnedGOs.push_back(go);
        return go;
    }

private:
    MissileCapturePlayer* _caster = nullptr;
    std::vector<MissileTestGameObject*> _spawnedGOs;
    std::vector<GameObjectTemplate*> _goTemplates;
};
} // namespace

// Two shots of the same spell are in the air, only the last one is in m_currentSpells. The client names the
// one that hit something by its cast count.
// cppcheck-suppress syntaxError
TEST_F(MissileTrajectoryDelayTest, ProjectilePositionMatchesByCastCountAcrossInFlightShots)
{
    Spell* shot1 = LaunchDelayedTrajSpell(11, Position(40.0f, 0.0f, 0.0f, 0.0f));
    Spell* shot2 = LaunchDelayedTrajSpell(12, Position(60.0f, 0.0f, 0.0f, 0.0f));

    ASSERT_EQ(shot1->getState(), SPELL_STATE_DELAYED);
    ASSERT_EQ(shot2->getState(), SPELL_STATE_DELAYED);
    ASSERT_EQ(GetCaster()->GetCurrentSpell(CURRENT_GENERIC_SPELL), shot2);

    GetCaster()->ClearBroadcasts();

    // Collide shot #1 mid-air along (0,0,0) -> (40,0,0) at elevation 0.4: expected Z at x=20 is ~4.228.
    WorldPacket pkt1 = BuildProjectilePosPacket(GetCaster()->GetGUID(), TEST_TRAJ_SPELL_ID, 11, 20.0f, 0.0f, 4.23f);
    GetCaster()->GetSession()->HandleUpdateProjectilePosition(pkt1);

    EXPECT_FLOAT_EQ(shot1->m_targets.GetDstPos()->GetPositionX(), 20.0f);
    EXPECT_FLOAT_EQ(shot1->m_targets.GetDstPos()->GetPositionZ(), 4.23f);
    EXPECT_TRUE(shot1->HasUpdatedProjectilePosition());
    // Shot #2 must remain untouched.
    EXPECT_FLOAT_EQ(shot2->m_targets.GetDstPos()->GetPositionX(), 60.0f);
    EXPECT_FALSE(shot2->HasUpdatedProjectilePosition());

    auto broadcasts = ExtractSetProjectilePosPackets(GetCaster());
    ASSERT_EQ(broadcasts.size(), 1u);
    EXPECT_EQ(broadcasts[0].CasterGuid, GetCaster()->GetGUID());
    EXPECT_EQ(broadcasts[0].CastCount, 11u);
    EXPECT_FLOAT_EQ(broadcasts[0].X, 20.0f);

    // A mismatched castCount must be dropped without touching either shot.
    GetCaster()->ClearBroadcasts();
    WorldPacket bogus = BuildProjectilePosPacket(GetCaster()->GetGUID(), TEST_TRAJ_SPELL_ID, 99, 30.0f, 0.0f, 6.34f);
    GetCaster()->GetSession()->HandleUpdateProjectilePosition(bogus);
    EXPECT_FLOAT_EQ(shot2->m_targets.GetDstPos()->GetPositionX(), 60.0f);
    EXPECT_TRUE(ExtractSetProjectilePosPackets(GetCaster()).empty());

    // Collide shot #2 with its own castCount = 12.
    WorldPacket pkt2 = BuildProjectilePosPacket(GetCaster()->GetGUID(), TEST_TRAJ_SPELL_ID, 12, 30.0f, 0.0f, 6.34f);
    GetCaster()->GetSession()->HandleUpdateProjectilePosition(pkt2);
    EXPECT_FLOAT_EQ(shot2->m_targets.GetDstPos()->GetPositionX(), 30.0f);
    EXPECT_TRUE(shot2->HasUpdatedProjectilePosition());

    broadcasts = ExtractSetProjectilePosPackets(GetCaster());
    ASSERT_EQ(broadcasts.size(), 1u);
    EXPECT_EQ(broadcasts[0].CastCount, 12u);
}

// A cast count that no shot has is ignored
// cppcheck-suppress syntaxError
TEST_F(MissileTrajectoryDelayTest, ProjectilePositionRejectsMismatchedCastCountOnCurrentSpell)
{
    Spell* shot = LaunchDelayedTrajSpell(5, Position(40.0f, 0.0f, 0.0f, 0.0f));
    ASSERT_EQ(shot->getState(), SPELL_STATE_DELAYED);
    GetCaster()->ClearBroadcasts();

    WorldPacket wrongCount = BuildProjectilePosPacket(GetCaster()->GetGUID(), TEST_TRAJ_SPELL_ID, 6,
        20.0f, 0.0f, 4.23f);
    GetCaster()->GetSession()->HandleUpdateProjectilePosition(wrongCount);

    EXPECT_FLOAT_EQ(shot->m_targets.GetDstPos()->GetPositionX(), 40.0f);
    EXPECT_FALSE(shot->HasUpdatedProjectilePosition());
    EXPECT_TRUE(ExtractSetProjectilePosPackets(GetCaster()).empty());
}

// Obstacles are searched from the source to the destination, not where the caster looks
// cppcheck-suppress syntaxError
TEST_F(MissileTrajectoryDelayTest, SelectImplicitTrajTargetsUsesLaunchAzimuthNotCasterFacing)
{
    // Caster at origin faces North (pi/2), while trajectory shoots East (0,0,0) -> (40,0,0).
    GetCaster()->Relocate(0.0f, 0.0f, 0.0f, static_cast<float>(M_PI / 2.0));

    TestCreature* obstacle = SpawnEnemyCreature(9710, Position(20.0f, 0.0f, 0.0f, 0.0f));
    obstacle->SetFloatValue(UNIT_FIELD_COMBATREACH, 1.5f);
    auto* creatureTemplate = const_cast<CreatureTemplate*>(obstacle->GetCreatureTemplate());
    creatureTemplate->type_flags = CREATURE_TYPE_FLAG_COLLIDE_WITH_MISSILES;

    MapGridAccessor::AddCreature(GetTestMap(), obstacle);

    SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(TEST_TRAJ_SPELL_ID);
    SpellFriendAccessor spell(GetCaster(), spellInfo, TRIGGERED_NONE);
    spell.m_targets.SetSrc(0.0f, 0.0f, 0.0f);
    spell.m_targets.SetDst(40.0f, 0.0f, 0.0f, 0.0f);
    spell.m_targets.SetElevation(0.0f);
    spell.m_targets.SetSpeed(65.0f);

    spell.SelectImplicitTrajTargets(EFFECT_0, spellInfo->Effects[EFFECT_0].TargetA);

    obstacle->RemoveFromGrid();
    creatureTemplate->type_flags = 0; // all test creatures share the template

    // Destination must be truncated along East (+X) near x = 20 - 1.5 = 18.5, y = 0.
    EXPECT_NEAR(spell.m_targets.GetDstPos()->GetPositionX(), 18.5f, 0.5f);
    EXPECT_NEAR(spell.m_targets.GetDstPos()->GetPositionY(), 0.0f, 0.5f);
}

// The first obstacle on the way of the shot counts, not the one that is closest to the caster
TEST_F(MissileTrajectoryDelayTest, SelectImplicitTrajTargetsStopsAtFirstObstacleFromSource)
{
    // The shot starts at (0,0,0) and goes East past the caster at x = 30.
    GetCaster()->Relocate(30.0f, 0.0f, 0.0f, 0.0f);

    std::vector<TestCreature*> obstacles;
    for (float x : { 10.0f, 25.0f })
    {
        TestCreature* obstacle = SpawnEnemyCreature(9711 + obstacles.size(), Position(x, 0.0f, 0.0f, 0.0f));
        obstacle->SetFloatValue(UNIT_FIELD_COMBATREACH, 1.5f);
        const_cast<CreatureTemplate*>(obstacle->GetCreatureTemplate())->type_flags =
            CREATURE_TYPE_FLAG_COLLIDE_WITH_MISSILES;

        MapGridAccessor::AddCreature(GetTestMap(), obstacle);
        obstacles.push_back(obstacle);
    }

    SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(TEST_TRAJ_SPELL_ID);
    SpellFriendAccessor spell(GetCaster(), spellInfo, TRIGGERED_NONE);
    spell.m_targets.SetSrc(0.0f, 0.0f, 0.0f);
    spell.m_targets.SetDst(40.0f, 0.0f, 0.0f, 0.0f);
    spell.m_targets.SetElevation(0.0f);
    spell.m_targets.SetSpeed(65.0f);

    spell.SelectImplicitTrajTargets(EFFECT_0, spellInfo->Effects[EFFECT_0].TargetA);

    for (TestCreature* obstacle : obstacles)
    {
        obstacle->RemoveFromGrid();
        const_cast<CreatureTemplate*>(obstacle->GetCreatureTemplate())->type_flags = 0;
    }

    EXPECT_NEAR(spell.m_targets.GetDstPos()->GetPositionX(), 8.5f, 0.5f);
}

// The flight time uses the distance from center to center, without a minimum
// cppcheck-suppress syntaxError
TEST_F(MissileTrajectoryDelayTest, UnitMissileDelayUsesExactCenterDistanceWithoutFiveYardFloor)
{
    SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(TEST_UNIT_MISSILE_SPELL_ID); // Speed = 24.0f

    // 1. Point-blank target at 1.5 yd: exact delay = floor(1.5 / 24.0 * 1000) = 62 ms.
    {
        TestCreature* closeTarget = SpawnEnemyCreature(9720, Position(1.5f, 0.0f, 0.0f, 0.0f));

        SpellFriendAccessor spell(GetCaster(), spellInfo, TRIGGERED_NONE);
        spell.AddUnitTarget(closeTarget, 1u << EFFECT_0, false, false);

        ASSERT_EQ(spell.m_UniqueTargetInfo.size(), 1u);
        EXPECT_EQ(spell.m_UniqueTargetInfo.front().timeDelay, 62u);
        EXPECT_EQ(spell.GetDelayMoment(), 62u);
    }

    // 2. Large caster (combatReach = 10 yd) casting at target 20 yd center-to-center:
    //    exact delay = floor(20.0 / 24.0 * 1000) = 833 ms.
    {
        TestCreature* bigCaster = SpawnEnemyCreature(9721, Position(0.0f, 0.0f, 0.0f, 0.0f));
        bigCaster->SetFloatValue(UNIT_FIELD_COMBATREACH, 10.0f);
        bigCaster->SetFloatValue(UNIT_FIELD_BOUNDINGRADIUS, 10.0f);

        GetCaster()->Relocate(20.0f, 0.0f, 0.0f, 0.0f);

        SpellFriendAccessor spell(bigCaster, spellInfo, TRIGGERED_NONE);
        spell.AddUnitTarget(GetCaster(), 1u << EFFECT_0, false, false);

        ASSERT_EQ(spell.m_UniqueTargetInfo.size(), 1u);
        EXPECT_EQ(spell.m_UniqueTargetInfo.front().timeDelay, 833u);
        EXPECT_EQ(spell.GetDelayMoment(), 833u);

        GetCaster()->Relocate(0.0f, 0.0f, 0.0f, 0.0f);
    }

    // 3. Distance-0 target added first and farther target second: the distance-0 target gets the 1 ms
    //    minimum delay, does not wait for the farther target (1000 ms), and both hit and finish cleanly.
    {
        TestCreature* samePoint = SpawnEnemyCreature(9724, Position(0.0f, 0.0f, 0.0f, 0.0f));
        TestCreature* farTarget = SpawnEnemyCreature(9725, Position(24.0f, 0.0f, 0.0f, 0.0f));
        GetTestMap()->GetObjectsStore().Insert<Creature>(samePoint->GetGUID(), samePoint);
        GetTestMap()->GetObjectsStore().Insert<Creature>(farTarget->GetGUID(), farTarget);

        MapGridAccessor::AddCreature(GetTestMap(), farTarget);

        SpellInfo const* multiSpellInfo = sSpellMgr->GetSpellInfo(TEST_MULTI_UNIT_MISSILE_SPELL_ID);
        auto* spell = new Spell(GetCaster(), multiSpellInfo, TRIGGERED_FULL_MASK);
        SpellCastTargets targets;
        targets.SetUnitTarget(samePoint);
        spell->prepare(&targets);

        ASSERT_EQ(spell->getState(), SPELL_STATE_DELAYED);
        EXPECT_EQ(spell->GetDelayMoment(), 1u);

        uint32 const samePointHpBefore = samePoint->GetHealth();
        uint32 const farTargetHpBefore = farTarget->GetHealth();

        // First tick records delayStart (e_time = 1) and schedules hit at e_time = 2; second tick hits at 1 ms.
        GetCaster()->m_Events.Update(1);
        GetCaster()->m_Events.Update(1);
        EXPECT_LT(samePoint->GetHealth(), samePointHpBefore);
        EXPECT_EQ(farTarget->GetHealth(), farTargetHpBefore);
        EXPECT_EQ(spell->getState(), SPELL_STATE_DELAYED);

        // Farther target lands at 1000 ms (999 ms later) and finishes the spell.
        GetCaster()->m_Events.Update(999);
        EXPECT_LT(farTarget->GetHealth(), farTargetHpBefore);
        EXPECT_EQ(spell->getState(), SPELL_STATE_FINISHED);

        GetCaster()->m_Events.Update(1);
        farTarget->RemoveFromGrid();
        GetTestMap()->GetObjectsStore().Remove<Creature>(samePoint->GetGUID());
        GetTestMap()->GetObjectsStore().Remove<Creature>(farTarget->GetGUID());
    }
}

// cppcheck-suppress syntaxError
TEST_F(MissileTrajectoryDelayTest, GameObjectMissileDelayUsesExactCenterDistanceWithoutFiveYardFloor)
{
    SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(TEST_GO_MISSILE_SPELL_ID); // Speed = 20.0f

    // 1. Point-blank GO at 2.0 yd: exact delay = floor(2.0 / 20.0 * 1000) = 100 ms.
    {
        MissileTestGameObject* closeGo = SpawnGameObject(1, Position(2.0f, 0.0f, 0.0f, 0.0f));
        SpellFriendAccessor spell(GetCaster(), spellInfo, TRIGGERED_NONE);
        spell.AddGOTarget(closeGo, 1u << EFFECT_0);

        ASSERT_EQ(spell.m_UniqueGOTargetInfo.size(), 1u);
        EXPECT_EQ(spell.m_UniqueGOTargetInfo.front().timeDelay, 100u);
        EXPECT_EQ(spell.GetDelayMoment(), 100u);
    }

    // 2. Large caster (combatReach = 10 yd) targeting GO at 20 yd: exact delay = 1000 ms.
    {
        TestCreature* bigCaster = SpawnEnemyCreature(9730, Position(0.0f, 0.0f, 0.0f, 0.0f));
        bigCaster->SetFloatValue(UNIT_FIELD_COMBATREACH, 10.0f);
        bigCaster->SetFloatValue(UNIT_FIELD_BOUNDINGRADIUS, 10.0f);

        MissileTestGameObject* farGo = SpawnGameObject(2, Position(20.0f, 0.0f, 0.0f, 0.0f));
        SpellFriendAccessor spell(bigCaster, spellInfo, TRIGGERED_NONE);
        spell.AddGOTarget(farGo, 1u << EFFECT_0);

        ASSERT_EQ(spell.m_UniqueGOTargetInfo.size(), 1u);
        EXPECT_EQ(spell.m_UniqueGOTargetInfo.front().timeDelay, 1000u);
        EXPECT_EQ(spell.GetDelayMoment(), 1000u);
    }

    // 3. Distance-0 GO first and farther GO second: m_delayMoment stays 1 ms (not overwritten by 1000 ms).
    {
        MissileTestGameObject* samePointGo = SpawnGameObject(3, Position(0.0f, 0.0f, 0.0f, 0.0f));
        MissileTestGameObject* farGo = SpawnGameObject(4, Position(20.0f, 0.0f, 0.0f, 0.0f));

        SpellFriendAccessor spell(GetCaster(), spellInfo, TRIGGERED_NONE);
        spell.AddGOTarget(samePointGo, 1u << EFFECT_0);
        spell.AddGOTarget(farGo, 1u << EFFECT_0);

        ASSERT_EQ(spell.m_UniqueGOTargetInfo.size(), 2u);
        EXPECT_EQ(spell.m_UniqueGOTargetInfo.front().timeDelay, 1u);
        EXPECT_EQ(spell.m_UniqueGOTargetInfo.back().timeDelay, 1000u);
        EXPECT_EQ(spell.GetDelayMoment(), 1u);
    }
}
