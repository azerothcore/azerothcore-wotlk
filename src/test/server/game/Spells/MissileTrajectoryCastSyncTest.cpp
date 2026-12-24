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
#include "DBCStores.h"
#include "ObjectAccessor.h"
#include "Opcodes.h"
#include "Spell.h"
#include "SpellMgr.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include "gtest/gtest.h"
#include <optional>
#include <vector>

namespace
{
constexpr uint32 TEST_RANGE_70YD_ID = 996;
constexpr uint32 TEST_DISPLAY_ID = 90130;
constexpr uint32 TEST_MODEL_ID = 90130;
constexpr uint32 TEST_CAST_TIME_500MS_ID = 996;

constexpr uint32 TEST_CAST_TRAJ_SPELL_ID = 99601;
constexpr uint32 TEST_INSTANT_TRAJ_SPELL_ID = 99602;
constexpr uint32 TEST_CAST_PLAIN_SPELL_ID = 99603;
constexpr uint32 TEST_CHANNELED_TRAJ_SPELL_ID = 99604;

struct DecodedSpellStart
{
    uint8 CastCount = 0;
    uint32 SpellId = 0;
    uint32 CastFlags = 0;
    int32 CastTime = 0;
};

struct DecodedSpellGo
{
    uint8 CastCount = 0;
    uint32 SpellId = 0;
    uint32 CastFlags = 0;
    bool HasDst = false;
    Position Dst;
    bool HasAdjustMissile = false;
    float Elevation = 0.0f;
    uint32 MissileDelay = 0;
};

class TrajCapturePlayer : public TestPlayer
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

    void LearnActiveSpellForTest(uint32 spellId)
    {
        PlayerSpell* ps = new PlayerSpell();
        ps->State = PLAYERSPELL_UNCHANGED;
        ps->Active = true;
        ps->specMask = static_cast<uint8>(1u << GetActiveSpec());
        GetSpellMap()[spellId] = ps;
    }

    void ClearBroadcasts() { _broadcasts.clear(); }
    std::vector<WorldPacket> const& Broadcasts() const { return _broadcasts; }

private:
    mutable std::vector<WorldPacket> _broadcasts;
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

std::optional<DecodedSpellStart> FindLastSpellStart(TrajCapturePlayer const* player, uint32 spellId)
{
    std::optional<DecodedSpellStart> result;
    for (WorldPacket pkt : player->Broadcasts())
    {
        if (pkt.GetOpcode() != SMSG_SPELL_START)
            continue;

        uint64 casterItem = 0;
        uint64 casterUnit = 0;
        pkt.readPackGUID(casterItem);
        pkt.readPackGUID(casterUnit);

        DecodedSpellStart decoded;
        pkt >> decoded.CastCount >> decoded.SpellId >> decoded.CastFlags >> decoded.CastTime;
        if (decoded.SpellId == spellId)
            result = decoded;
    }
    return result;
}

bool HasBroadcastOpcode(TrajCapturePlayer const* player, uint16 opcode)
{
    for (WorldPacket const& pkt : player->Broadcasts())
        if (pkt.GetOpcode() == opcode)
            return true;

    return false;
}

std::optional<DecodedSpellGo> FindLastSpellGo(TrajCapturePlayer const* player, uint32 spellId)
{
    std::optional<DecodedSpellGo> result;
    for (WorldPacket pkt : player->Broadcasts())
    {
        if (pkt.GetOpcode() != SMSG_SPELL_GO)
            continue;

        uint64 casterItem = 0;
        uint64 casterUnit = 0;
        pkt.readPackGUID(casterItem);
        pkt.readPackGUID(casterUnit);

        DecodedSpellGo decoded;
        uint32 timestamp = 0;
        pkt >> decoded.CastCount >> decoded.SpellId >> decoded.CastFlags >> timestamp;
        if (decoded.SpellId != spellId)
            continue;

        uint8 hitCount = pkt.read<uint8>();
        for (uint8 i = 0; i < hitCount; ++i)
            pkt.read_skip<uint64>();

        uint8 missCount = pkt.read<uint8>();
        for (uint8 i = 0; i < missCount; ++i)
        {
            pkt.read_skip<uint64>();
            if (pkt.read<uint8>() == SPELL_MISS_REFLECT)
                pkt.read_skip<uint8>();
        }

        uint32 targetFlags = pkt.read<uint32>();
        if (targetFlags & (TARGET_FLAG_UNIT | TARGET_FLAG_CORPSE_ENEMY | TARGET_FLAG_GAMEOBJECT |
                           TARGET_FLAG_CORPSE_ALLY | TARGET_FLAG_UNIT_MINIPET))
        {
            uint64 guid = 0;
            pkt.readPackGUID(guid);
        }
        if (targetFlags & (TARGET_FLAG_ITEM | TARGET_FLAG_TRADE_ITEM))
        {
            uint64 guid = 0;
            pkt.readPackGUID(guid);
        }
        if (targetFlags & TARGET_FLAG_SOURCE_LOCATION)
        {
            uint64 transport = 0;
            pkt.readPackGUID(transport);
            pkt.read_skip<float>();
            pkt.read_skip<float>();
            pkt.read_skip<float>();
        }
        if (targetFlags & TARGET_FLAG_DEST_LOCATION)
        {
            uint64 transport = 0;
            pkt.readPackGUID(transport);
            float x = 0.0f, y = 0.0f, z = 0.0f;
            pkt >> x >> y >> z;
            decoded.HasDst = true;
            decoded.Dst.Relocate(x, y, z);
        }
        if (decoded.CastFlags & CAST_FLAG_POWER_LEFT_SELF)
            pkt.read_skip<uint32>();

        if (decoded.CastFlags & CAST_FLAG_RUNE_LIST)
        {
            uint8 before = pkt.read<uint8>();
            uint8 after = pkt.read<uint8>();
            for (uint8 i = 0; i < 6; ++i)
                if ((before & (1u << i)) && !(after & (1u << i)))
                    pkt.read_skip<uint8>();
        }
        if (decoded.CastFlags & CAST_FLAG_ADJUST_MISSILE)
        {
            decoded.HasAdjustMissile = true;
            pkt >> decoded.Elevation >> decoded.MissileDelay;
        }
        result = decoded;
    }
    return result;
}

class MissileTrajectoryCastSyncTest : public IntegrationTestFixture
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

        auto* range70 = new SpellRangeEntry{};
        range70->ID = TEST_RANGE_70YD_ID;
        range70->RangeMax[0] = 70.0f;
        range70->RangeMax[1] = 70.0f;
        sSpellRangeStore.SetEntry(TEST_RANGE_70YD_ID, range70);

        auto* cast500 = new SpellCastTimesEntry{};
        cast500->ID = TEST_CAST_TIME_500MS_ID;
        cast500->CastTime = 500;
        sSpellCastTimesStore.SetEntry(TEST_CAST_TIME_500MS_ID, cast500);

        auto registerSpell = [](SpellEntry* entry) -> SpellInfo*
        {
            sSpellStore.SetEntry(entry->Id, entry);
            auto* info = new SpellInfo(entry);
            sSpellMgr->SetSpellInfoForTest(entry->Id, info);
            return info;
        };

        // 500ms cast-time trajectory missile spell (modeled on 50672 "The Demoralizer").
        SpellEntry* castTraj = MakeBaseSpellEntry(TEST_CAST_TRAJ_SPELL_ID);
        castTraj->CastingTimeIndex = TEST_CAST_TIME_500MS_ID;
        castTraj->RangeIndex = TEST_RANGE_70YD_ID;
        castTraj->Targets = TARGET_FLAG_DEST_LOCATION;
        castTraj->Speed = 20.0f;
        castTraj->SpellVisual[0] = 11128;
        castTraj->Effect[0] = SPELL_EFFECT_DUMMY;
        castTraj->EffectImplicitTargetA[0] = TARGET_DEST_TRAJ;
        SpellInfo* castTrajInfo = registerSpell(castTraj);
        castTrajInfo->CastTimeEntry = cast500;
        castTrajInfo->ExplicitTargetMask = TARGET_FLAG_SOURCE_LOCATION | TARGET_FLAG_DEST_LOCATION;

        // Instant (0ms) trajectory missile spell.
        SpellEntry* instantTraj = MakeBaseSpellEntry(TEST_INSTANT_TRAJ_SPELL_ID);
        instantTraj->RangeIndex = TEST_RANGE_70YD_ID;
        instantTraj->Targets = TARGET_FLAG_DEST_LOCATION;
        instantTraj->Speed = 20.0f;
        instantTraj->SpellVisual[0] = 11128;
        instantTraj->Effect[0] = SPELL_EFFECT_DUMMY;
        instantTraj->EffectImplicitTargetA[0] = TARGET_DEST_TRAJ;
        SpellInfo* instantTrajInfo = registerSpell(instantTraj);
        instantTrajInfo->ExplicitTargetMask = TARGET_FLAG_SOURCE_LOCATION | TARGET_FLAG_DEST_LOCATION;

        // Plain 500ms cast-time non-trajectory spell.
        SpellEntry* castPlain = MakeBaseSpellEntry(TEST_CAST_PLAIN_SPELL_ID);
        castPlain->CastingTimeIndex = TEST_CAST_TIME_500MS_ID;
        castPlain->RangeIndex = TEST_RANGE_70YD_ID;
        castPlain->SpellVisual[0] = 11128;
        castPlain->Effect[0] = SPELL_EFFECT_DUMMY;
        castPlain->EffectImplicitTargetA[0] = TARGET_UNIT_CASTER;
        SpellInfo* castPlainInfo = registerSpell(castPlain);
        castPlainInfo->CastTimeEntry = cast500;

        // Channeled spell with a 500ms pre-channel cast time and trajectory target (uses CURRENT_CHANNELED_SPELL).
        SpellEntry* chanTraj = MakeBaseSpellEntry(TEST_CHANNELED_TRAJ_SPELL_ID);
        chanTraj->AttributesEx = SPELL_ATTR1_IS_CHANNELED;
        chanTraj->CastingTimeIndex = TEST_CAST_TIME_500MS_ID;
        chanTraj->RangeIndex = TEST_RANGE_70YD_ID;
        chanTraj->Targets = TARGET_FLAG_DEST_LOCATION;
        chanTraj->Speed = 20.0f;
        chanTraj->SpellVisual[0] = 11128;
        chanTraj->Effect[0] = SPELL_EFFECT_DUMMY;
        chanTraj->EffectImplicitTargetA[0] = TARGET_DEST_TRAJ;
        SpellInfo* chanTrajInfo = registerSpell(chanTraj);
        chanTrajInfo->CastTimeEntry = cast500;
        chanTrajInfo->ExplicitTargetMask = TARGET_FLAG_SOURCE_LOCATION | TARGET_FLAG_DEST_LOCATION;
    }

    static void TearDownTestSuite()
    {
        for (uint32 id : { TEST_CAST_TRAJ_SPELL_ID, TEST_INSTANT_TRAJ_SPELL_ID,
                           TEST_CAST_PLAIN_SPELL_ID, TEST_CHANNELED_TRAJ_SPELL_ID })
        {
            sSpellMgr->SetSpellInfoForTest(id, nullptr);
            sSpellStore.SetEntry(id, nullptr);
        }
        sSpellCastTimesStore.SetEntry(TEST_CAST_TIME_500MS_ID, nullptr);
        sSpellRangeStore.SetEntry(TEST_RANGE_70YD_ID, nullptr);
        sCreatureDisplayInfoStore.SetEntry(TEST_DISPLAY_ID, nullptr);
        sCreatureModelDataStore.SetEntry(TEST_MODEL_ID, nullptr);
    }

    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        auto* session = new WorldSession(9961, "TrajCaster", 0, nullptr, SEC_PLAYER,
            EXPANSION_WRATH_OF_THE_LICH_KING, 0, LOCALE_enUS, 0, false, false, 0);
        session->InitRBACDataForTest();

        Caster = new TrajCapturePlayer(session);
        Caster->ForceInitValues(9961);
        Caster->SetUInt32Value(UNIT_FIELD_DISPLAYID, TEST_DISPLAY_ID);
        Caster->SetUInt32Value(UNIT_FIELD_NATIVEDISPLAYID, TEST_DISPLAY_ID);
        Caster->SetUnitFlag(UNIT_FLAG_PLAYER_CONTROLLED);
        session->SetPlayer(Caster);
        Caster->SetSession(session);
        Caster->SetMap(GetTestMap());
        Caster->Relocate(100.0f, 100.0f, 10.0f, 0.0f);
        Caster->SetMaxHealth(10000);
        Caster->SetHealth(10000);
        Caster->setDeathState(DeathState::Alive);
        Caster->AddToWorld();
        ObjectAccessor::AddObject<Player>(Caster);

        Caster->LearnActiveSpellForTest(TEST_CAST_TRAJ_SPELL_ID);
        Caster->LearnActiveSpellForTest(TEST_INSTANT_TRAJ_SPELL_ID);
        Caster->LearnActiveSpellForTest(TEST_CAST_PLAIN_SPELL_ID);
        Caster->LearnActiveSpellForTest(TEST_CHANNELED_TRAJ_SPELL_ID);
    }

    void TearDown() override
    {
        if (Caster)
        {
            Caster->m_Events.KillAllEvents(false);
            ObjectAccessor::RemoveObject<Player>(Caster);
            Caster = nullptr;
        }
        IntegrationTestFixture::TearDown();
    }

    static WorldPacket BuildTrajectoryCastPacket(uint8 castCount, uint32 spellId,
        Position const& src, Position const& dst, float elevation, float speed)
    {
        WorldPacket pkt(CMSG_CAST_SPELL, 64);
        pkt << castCount << spellId << uint8(0x02);
        pkt << uint32(TARGET_FLAG_SOURCE_LOCATION | TARGET_FLAG_DEST_LOCATION);
        pkt << uint8(0) << src.GetPositionX() << src.GetPositionY() << src.GetPositionZ();
        pkt << uint8(0) << dst.GetPositionX() << dst.GetPositionY() << dst.GetPositionZ();
        pkt << elevation << speed;
        pkt << uint8(0); // no embedded movement
        return pkt;
    }

    static WorldPacket BuildUpdateMissileTrajectoryPacket(ObjectGuid casterGuid, uint32 spellId,
        float elevation, float speed, Position const& src, Position const& dst)
    {
        WorldPacket pkt(CMSG_UPDATE_MISSILE_TRAJECTORY, 64);
        pkt << casterGuid << spellId << elevation << speed;
        pkt << src.GetPositionX() << src.GetPositionY() << src.GetPositionZ();
        pkt << dst.GetPositionX() << dst.GetPositionY() << dst.GetPositionZ();
        pkt << uint8(0); // no embedded movement
        return pkt;
    }

    TrajCapturePlayer* Caster = nullptr;
};
}

// SMSG_SPELL_START must include CAST_FLAG_ADJUST_MISSILE for trajectory casts so the client sets
// MISSILE_FLAG_TRAJECTORY on predicted missiles created before SMSG_SPELL_GO arrives.
// cppcheck-suppress syntaxError
TEST_F(MissileTrajectoryCastSyncTest, SendSpellStartIncludesAdjustMissileFlagForTrajectory)
{
    Position const src(100.0f, 100.0f, 11.0f);
    Position const dst(135.0f, 100.0f, 10.0f);
    WorldPacket trajPkt = BuildTrajectoryCastPacket(1, TEST_CAST_TRAJ_SPELL_ID, src, dst, 0.35f, 45.0f);
    Caster->GetSession()->HandleCastSpellOpcode(trajPkt);

    auto start = FindLastSpellStart(Caster, TEST_CAST_TRAJ_SPELL_ID);
    ASSERT_TRUE(start.has_value());
    EXPECT_NE(start->CastFlags & CAST_FLAG_ADJUST_MISSILE, 0u);
    EXPECT_EQ(start->CastTime, 500);

    Caster->m_Events.KillAllEvents(false);
    Caster->ClearBroadcasts();

    // Non-trajectory cast must not set CAST_FLAG_ADJUST_MISSILE.
    WorldPacket plainPkt(CMSG_CAST_SPELL, 16);
    plainPkt << uint8(2) << TEST_CAST_PLAIN_SPELL_ID << uint8(0x00) << uint32(0);
    Caster->GetSession()->HandleCastSpellOpcode(plainPkt);

    auto plainStart = FindLastSpellStart(Caster, TEST_CAST_PLAIN_SPELL_ID);
    ASSERT_TRUE(plainStart.has_value());
    EXPECT_EQ(plainStart->CastFlags & CAST_FLAG_ADJUST_MISSILE, 0u);
}

// A client-initiated cast-time trajectory spell must wait for CMSG_UPDATE_MISSILE_TRAJECTORY once
// the cast timer expires so SMSG_SPELL_GO does not prematurely cancel client trajectory correction
// and so SMSG_SPELL_GO uses the updated aim from the release frame.
// cppcheck-suppress syntaxError
TEST_F(MissileTrajectoryCastSyncTest, CastTimeTrajectoryWaitsForUpdateBeforeSpellGo)
{
    Position const initialSrc(100.0f, 100.0f, 11.0f);
    Position const initialDst(135.0f, 100.0f, 10.0f);
    WorldPacket castPkt = BuildTrajectoryCastPacket(1, TEST_CAST_TRAJ_SPELL_ID, initialSrc, initialDst, 0.30f, 45.0f);
    Caster->GetSession()->HandleCastSpellOpcode(castPkt);

    Spell* spell = Caster->GetCurrentSpell(CURRENT_GENERIC_SPELL);
    ASSERT_NE(spell, nullptr);
    EXPECT_EQ(spell->getState(), SPELL_STATE_PREPARING);

    // Cast timer finishes (500 ms), then animation windup runs (400 ms): SMSG_SPELL_GO must not fire yet.
    spell->update(500);
    EXPECT_EQ(spell->getState(), SPELL_STATE_PREPARING);
    EXPECT_FALSE(FindLastSpellGo(Caster, TEST_CAST_TRAJ_SPELL_ID).has_value());

    spell->update(400);
    EXPECT_EQ(spell->getState(), SPELL_STATE_PREPARING);
    EXPECT_FALSE(FindLastSpellGo(Caster, TEST_CAST_TRAJ_SPELL_ID).has_value());

    // Client animation releases missile and sends CMSG_UPDATE_MISSILE_TRAJECTORY with updated aim.
    Position const finalSrc(100.5f, 100.0f, 11.2f);
    Position const finalDst(142.0f, 118.0f, 10.5f);
    WorldPacket updPkt = BuildUpdateMissileTrajectoryPacket(Caster->GetGUID(), TEST_CAST_TRAJ_SPELL_ID,
        0.55f, 52.0f, finalSrc, finalDst);
    Caster->GetSession()->HandleUpdateMissileTrajectory(updPkt);

    // Next update tick casts with the updated trajectory.
    spell->update(50);
    auto go = FindLastSpellGo(Caster, TEST_CAST_TRAJ_SPELL_ID);
    ASSERT_TRUE(go.has_value());
    EXPECT_TRUE(go->HasAdjustMissile);
    EXPECT_TRUE(go->HasDst);
    EXPECT_FLOAT_EQ(go->Dst.GetPositionX(), finalDst.GetPositionX());
    EXPECT_FLOAT_EQ(go->Dst.GetPositionY(), finalDst.GetPositionY());
    EXPECT_FLOAT_EQ(go->Dst.GetPositionZ(), finalDst.GetPositionZ());
    EXPECT_FLOAT_EQ(go->Elevation, 0.55f);
}

// If CMSG_UPDATE_MISSILE_TRAJECTORY arrives before the cast timer reaches 0, the spell fires
// immediately when the cast timer finishes without waiting further.
// cppcheck-suppress syntaxError
TEST_F(MissileTrajectoryCastSyncTest, EarlyTrajectoryUpdateCastsImmediatelyOnTimerExpiry)
{
    Position const initialSrc(100.0f, 100.0f, 11.0f);
    Position const initialDst(135.0f, 100.0f, 10.0f);
    WorldPacket castPkt = BuildTrajectoryCastPacket(1, TEST_CAST_TRAJ_SPELL_ID, initialSrc, initialDst, 0.30f, 45.0f);
    Caster->GetSession()->HandleCastSpellOpcode(castPkt);

    Spell* spell = Caster->GetCurrentSpell(CURRENT_GENERIC_SPELL);
    ASSERT_NE(spell, nullptr);

    spell->update(400);
    EXPECT_EQ(spell->getState(), SPELL_STATE_PREPARING);

    Position const finalDst(140.0f, 110.0f, 10.0f);
    WorldPacket updPkt = BuildUpdateMissileTrajectoryPacket(Caster->GetGUID(), TEST_CAST_TRAJ_SPELL_ID,
        0.48f, 50.0f, initialSrc, finalDst);
    Caster->GetSession()->HandleUpdateMissileTrajectory(updPkt);

    spell->update(100);
    auto go = FindLastSpellGo(Caster, TEST_CAST_TRAJ_SPELL_ID);
    ASSERT_TRUE(go.has_value());
    EXPECT_FLOAT_EQ(go->Dst.GetPositionX(), finalDst.GetPositionX());
    EXPECT_FLOAT_EQ(go->Elevation, 0.48f);
}

// If the client never sends CMSG_UPDATE_MISSILE_TRAJECTORY, the wait times out and falls back to
// casting with the initial trajectory instead of wedging the spell.
// cppcheck-suppress syntaxError
TEST_F(MissileTrajectoryCastSyncTest, MissingTrajectoryUpdateFallsBackAfterTimeout)
{
    Position const initialSrc(100.0f, 100.0f, 11.0f);
    Position const initialDst(135.0f, 100.0f, 10.0f);
    WorldPacket castPkt = BuildTrajectoryCastPacket(1, TEST_CAST_TRAJ_SPELL_ID, initialSrc, initialDst, 0.30f, 45.0f);
    Caster->GetSession()->HandleCastSpellOpcode(castPkt);

    Spell* spell = Caster->GetCurrentSpell(CURRENT_GENERIC_SPELL);
    ASSERT_NE(spell, nullptr);

    spell->update(500);
    EXPECT_FALSE(FindLastSpellGo(Caster, TEST_CAST_TRAJ_SPELL_ID).has_value());

    spell->update(2000);
    EXPECT_FALSE(FindLastSpellGo(Caster, TEST_CAST_TRAJ_SPELL_ID).has_value());

    spell->update(500);
    auto go = FindLastSpellGo(Caster, TEST_CAST_TRAJ_SPELL_ID);
    ASSERT_TRUE(go.has_value());
    EXPECT_FLOAT_EQ(go->Dst.GetPositionX(), initialDst.GetPositionX());
    EXPECT_FLOAT_EQ(go->Elevation, 0.30f);
}

// Server-initiated trajectory casts (m_cast_count == 0) have no client sending an update and must
// cast immediately when the cast timer finishes.
// cppcheck-suppress syntaxError
TEST_F(MissileTrajectoryCastSyncTest, ServerInitiatedTrajectoryCastDoesNotWait)
{
    SpellCastTargets targets;
    targets.SetSrc(Position(100.0f, 100.0f, 11.0f));
    targets.SetDst(Position(135.0f, 100.0f, 10.0f));
    targets.SetElevation(0.35f);
    targets.SetSpeed(45.0f);

    Spell* spell = new Spell(Caster, sSpellMgr->GetSpellInfo(TEST_CAST_TRAJ_SPELL_ID), TRIGGERED_NONE);
    spell->prepare(&targets);

    ASSERT_EQ(Caster->GetCurrentSpell(CURRENT_GENERIC_SPELL), spell);
    spell->update(500);
    EXPECT_TRUE(FindLastSpellGo(Caster, TEST_CAST_TRAJ_SPELL_ID).has_value());
}

// Instant trajectory spells do not call StartUpdatingMissileTrajectory on the client and must cast
// immediately without waiting.
// cppcheck-suppress syntaxError
TEST_F(MissileTrajectoryCastSyncTest, InstantTrajectorySpellDoesNotWait)
{
    Position const src(100.0f, 100.0f, 11.0f);
    Position const dst(135.0f, 100.0f, 10.0f);
    WorldPacket castPkt = BuildTrajectoryCastPacket(1, TEST_INSTANT_TRAJ_SPELL_ID, src, dst, 0.35f, 45.0f);
    Caster->GetSession()->HandleCastSpellOpcode(castPkt);

    EXPECT_TRUE(FindLastSpellGo(Caster, TEST_INSTANT_TRAJ_SPELL_ID).has_value());
}

// Pushback arriving during the post-cast trajectory wait window must not resurrect m_timer or send
// SMSG_SPELL_DELAYED after the cast bar has already completed.
// cppcheck-suppress syntaxError
TEST_F(MissileTrajectoryCastSyncTest, PushbackDuringTrajectoryWaitDoesNotRestartTimer)
{
    Position const initialSrc(100.0f, 100.0f, 11.0f);
    Position const initialDst(135.0f, 100.0f, 10.0f);
    WorldPacket castPkt = BuildTrajectoryCastPacket(1, TEST_CAST_TRAJ_SPELL_ID, initialSrc, initialDst, 0.30f, 45.0f);
    Caster->GetSession()->HandleCastSpellOpcode(castPkt);

    Spell* spell = Caster->GetCurrentSpell(CURRENT_GENERIC_SPELL);
    ASSERT_NE(spell, nullptr);

    // Finish cast bar; spell is now waiting with m_timer == 0.
    spell->update(500);
    EXPECT_EQ(spell->getState(), SPELL_STATE_PREPARING);

    spell->Delayed();
    EXPECT_FALSE(HasBroadcastOpcode(Caster, SMSG_SPELL_DELAYED));

    Position const finalDst(142.0f, 112.0f, 10.0f);
    WorldPacket updPkt = BuildUpdateMissileTrajectoryPacket(Caster->GetGUID(), TEST_CAST_TRAJ_SPELL_ID,
        0.52f, 50.0f, initialSrc, finalDst);
    Caster->GetSession()->HandleUpdateMissileTrajectory(updPkt);

    spell->update(50);
    auto go = FindLastSpellGo(Caster, TEST_CAST_TRAJ_SPELL_ID);
    ASSERT_TRUE(go.has_value());
    EXPECT_FLOAT_EQ(go->Dst.GetPositionX(), finalDst.GetPositionX());
}

// Non-generic spell containers (e.g. CURRENT_CHANNELED_SPELL) cannot be unblocked by
// HandleUpdateMissileTrajectory and must not arm the trajectory wait timer.
// cppcheck-suppress syntaxError
TEST_F(MissileTrajectoryCastSyncTest, NonGenericContainerTrajectorySpellDoesNotWait)
{
    Position const src(100.0f, 100.0f, 11.0f);
    Position const dst(135.0f, 100.0f, 10.0f);
    WorldPacket castPkt = BuildTrajectoryCastPacket(1, TEST_CHANNELED_TRAJ_SPELL_ID, src, dst, 0.35f, 45.0f);
    Caster->GetSession()->HandleCastSpellOpcode(castPkt);

    Spell* spell = Caster->GetCurrentSpell(CURRENT_CHANNELED_SPELL);
    ASSERT_NE(spell, nullptr);

    spell->update(500);
    EXPECT_TRUE(FindLastSpellGo(Caster, TEST_CHANNELED_TRAJ_SPELL_ID).has_value());
}
