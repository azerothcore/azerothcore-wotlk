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
#include "Creature.h"
#include "DBCStores.h"
#include "DBCStructure.h"
#include "GameTime.h"
#include "ObjectAccessor.h"
#include "ObjectGuid.h"
#include "ObjectVisibilityContainer.h"
#include "Opcodes.h"
#include "Player.h"
#include "ScriptDefines/ServerScript.h"
#include "SharedDefines.h"
#include "Spell.h"
#include "SpellAuraDefines.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "Unit.h"
#include "UnitDefines.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include "SpellInfoTestHelper.h"
#include "gtest/gtest.h"
#include <cstddef>
#include <vector>

namespace
{
constexpr uint32 TEST_MODEL_ID = 99880;
constexpr uint32 TEST_AUTOREPEAT_SPELL_ID = 99881;
constexpr uint32 TEST_CAST_TIME_SPELL_ID = 99882;
constexpr uint32 TEST_FEIGN_DEATH_SPELL_ID = 99883;
constexpr uint32 AUTO_SHOT_SPELL_ID = 75;
constexpr uint8 INITIAL_CAST_COUNT = 5;
constexpr uint8 RECAST_COUNT = 9;
constexpr int32 CAST_TIME_MS = 3000;
constexpr int32 FEIGN_DEATH_DURATION_MS = 60000;
constexpr uint32 TEST_SPELL_IDS[] =
{
    TEST_AUTOREPEAT_SPELL_ID,
    TEST_CAST_TIME_SPELL_ID,
    TEST_FEIGN_DEATH_SPELL_ID,
    AUTO_SHOT_SPELL_ID
};

struct CapturedCastFailed
{
    ObjectGuid Caster;
    uint8 CastCount = 0;
    uint32 SpellId = 0;
    uint8 Reason = 0;
};

class AutoRepeatPacketCapture : public ServerScript
{
public:
    AutoRepeatPacketCapture() : ServerScript("AutoRepeatPacketCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (ObserverSession && session == ObserverSession)
        {
            if (packet.GetOpcode() == SMSG_SPELL_FAILURE)
                ++ObserverSpellFailureCount;
            else if (packet.GetOpcode() == SMSG_SPELL_FAILED_OTHER)
            {
                WorldPacket copy(packet);
                CapturedCastFailed entry;
                copy >> entry.Caster.ReadAsPacked() >> entry.CastCount >> entry.SpellId >> entry.Reason;
                ObserverFailedOther.push_back(entry);
            }
            return;
        }

        if (!Session || session != Session)
            return;

        WorldPacket copy(packet);
        switch (copy.GetOpcode())
        {
            case SMSG_CANCEL_AUTO_REPEAT:
            {
                ObjectGuid guid;
                copy >> guid.ReadAsPacked();
                CancelAutoRepeatGuids.push_back(guid);
                break;
            }
            case SMSG_CAST_FAILED:
            {
                CapturedCastFailed entry;
                copy >> entry.CastCount >> entry.SpellId >> entry.Reason;
                CastFailed.push_back(entry);
                break;
            }
            case SMSG_SPELL_FAILURE:
                SpellFailureCount++;
                break;
            case SMSG_SPELL_FAILED_OTHER:
                SpellFailedOtherCount++;
                break;
            default:
                break;
        }
    }

    static void Reset(WorldSession* session)
    {
        Session = session;
        CancelAutoRepeatGuids.clear();
        CastFailed.clear();
        SpellFailureCount = 0;
        SpellFailedOtherCount = 0;
        ObserverSession = nullptr;
        ObserverFailedOther.clear();
        ObserverSpellFailureCount = 0;
    }

    inline static WorldSession* Session = nullptr;
    inline static WorldSession* ObserverSession = nullptr;
    inline static std::vector<CapturedCastFailed> ObserverFailedOther;
    inline static uint32 ObserverSpellFailureCount = 0;
    inline static std::vector<ObjectGuid> CancelAutoRepeatGuids;
    inline static std::vector<CapturedCastFailed> CastFailed;
    inline static std::size_t SpellFailureCount = 0;
    inline static std::size_t SpellFailedOtherCount = 0;
};

class AutoRepeatSpellMessagesTest : public IntegrationTestFixture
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
        displayInfo->Displayid = TEST_MODEL_ID;
        displayInfo->ModelId = TEST_MODEL_ID;
        displayInfo->scale = 1.0f;
        sCreatureDisplayInfoStore.SetEntry(TEST_MODEL_ID, displayInfo);
    }

    static void TearDownTestSuite()
    {
        sCreatureDisplayInfoStore.SetEntry(TEST_MODEL_ID, nullptr);
        sCreatureModelDataStore.SetEntry(TEST_MODEL_ID, nullptr);
    }

    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        GameTime::UpdateGameTimers();
        static bool const registered = (new AutoRepeatPacketCapture(), true);
        (void)registered;

        _castTimeEntry.CastTime = CAST_TIME_MS;
        _feignDurationEntry.Duration[0] = FEIGN_DEATH_DURATION_MS;
        _feignDurationEntry.Duration[1] = FEIGN_DEATH_DURATION_MS;
        _feignDurationEntry.Duration[2] = FEIGN_DEATH_DURATION_MS;
        _rangeEntry.RangeMax[0] = 100.0f;
        _rangeEntry.RangeMax[1] = 100.0f;

        for (uint32 id : { TEST_AUTOREPEAT_SPELL_ID, AUTO_SHOT_SPELL_ID })
        {
            SpellInfo* autoRepeatInfo = SpellInfoBuilder()
                .WithId(id)
                .WithEffect(EFFECT_0, SPELL_EFFECT_DUMMY)
                .WithEffectImplicitTargets(EFFECT_0, TARGET_UNIT_TARGET_ENEMY)
                .Build();
            autoRepeatInfo->AttributesEx2 |= SPELL_ATTR2_AUTO_REPEAT | SPELL_ATTR2_IGNORE_LINE_OF_SIGHT;
            autoRepeatInfo->ExplicitTargetMask = TARGET_FLAG_UNIT_ENEMY;
            autoRepeatInfo->RangeEntry = &_rangeEntry;
            sSpellMgr->SetSpellInfoForTest(id, autoRepeatInfo);
        }

        SpellInfo* castTimeInfo = SpellInfoBuilder()
            .WithId(TEST_CAST_TIME_SPELL_ID)
            .WithEffect(EFFECT_0, SPELL_EFFECT_DUMMY)
            .WithEffectImplicitTargets(EFFECT_0, TARGET_UNIT_CASTER)
            .Build();
        castTimeInfo->CastTimeEntry = &_castTimeEntry;
        sSpellMgr->SetSpellInfoForTest(TEST_CAST_TIME_SPELL_ID, castTimeInfo);

        SpellInfo* feignDeathInfo = SpellInfoBuilder()
            .WithId(TEST_FEIGN_DEATH_SPELL_ID)
            .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_FEIGN_DEATH)
            .WithEffectImplicitTargets(EFFECT_0, TARGET_UNIT_CASTER)
            .Build();
        feignDeathInfo->DurationEntry = &_feignDurationEntry;
        sSpellMgr->SetSpellInfoForTest(TEST_FEIGN_DEATH_SPELL_ID, feignDeathInfo);

        Caster = CreateTestPlayer(9881, "Ranger");
        Caster->SetLevel(80);
        Caster->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
        Caster->SetUnitFlag(UNIT_FLAG_PLAYER_CONTROLLED);
        Caster->SetMaxHealth(10000);
        Caster->SetHealth(10000);
        Caster->SetPhaseMask(1, false);
        Caster->SetNativeDisplayId(TEST_MODEL_ID);
        ObjectAccessor::AddObject<Player>(Caster);
        for (uint32 id : { TEST_AUTOREPEAT_SPELL_ID, TEST_CAST_TIME_SPELL_ID, AUTO_SHOT_SPELL_ID })
        {
            Caster->GetSpellMap()[id] = new PlayerSpell{
                PLAYERSPELL_UNCHANGED, true, static_cast<uint8>(1u << Caster->GetActiveSpec())
            };
        }

        Enemy = CreateTestCreature(9882, 12345, TEST_FACTION_HOSTILE_TO_ALL);
        Enemy->SetMaxHealth(10000);
        Enemy->SetHealth(10000);
        Enemy->SetPhaseMask(1, false);
        Enemy->SetNativeDisplayId(TEST_MODEL_ID);
        GetTestMap()->GetObjectsStore().Insert<Creature>(Enemy->GetGUID(), Enemy);
        EnemyInserted = true;

        Other = CreateTestCreature(9883, 12346, TEST_FACTION_HOSTILE_TO_ALL);
        Other->SetMaxHealth(10000);
        Other->SetHealth(10000);
        Other->SetPhaseMask(1, false);
        Other->SetNativeDisplayId(TEST_MODEL_ID);
        GetTestMap()->GetObjectsStore().Insert<Creature>(Other->GetGUID(), Other);

        AutoRepeatPacketCapture::Reset(Caster->GetSession());
    }

    void TearDown() override
    {
        AutoRepeatPacketCapture::Reset(nullptr);

        if (Caster)
        {
            Caster->RemoveAllAuras();
            Caster->InterruptNonMeleeSpells(true);
            Caster->m_Events.KillAllEvents(true);
            Caster->GetObjectVisibilityContainer().CleanVisibilityReferences();
            ObjectAccessor::RemoveObject<Player>(Caster);
        }

        if (Enemy)
        {
            Enemy->m_Events.KillAllEvents(true);
            Enemy->GetObjectVisibilityContainer().CleanVisibilityReferences();
            if (EnemyInserted)
                GetTestMap()->GetObjectsStore().Remove<Creature>(Enemy->GetGUID());
        }

        if (Other)
        {
            Other->GetObjectVisibilityContainer().CleanVisibilityReferences();
            GetTestMap()->GetObjectsStore().Remove<Creature>(Other->GetGUID());
        }

        IntegrationTestFixture::TearDown();

        for (uint32 id : TEST_SPELL_IDS)
            sSpellMgr->SetSpellInfoForTest(id, nullptr);
    }

    void StartPlayerAutoRepeat(uint32 spellId = TEST_AUTOREPEAT_SPELL_ID)
    {
        SpellCastTargets targets;
        targets.SetUnitTarget(Enemy);
        Spell* spell = new Spell(Caster, sSpellMgr->GetSpellInfo(spellId), TRIGGERED_NONE);
        spell->SetFromClient();
        spell->m_cast_count = INITIAL_CAST_COUNT;
        ASSERT_EQ(spell->prepare(&targets), SPELL_CAST_OK);
        ASSERT_EQ(Caster->GetCurrentSpell(CURRENT_AUTOREPEAT_SPELL), spell);
        ASSERT_EQ(spell->getState(), SPELL_STATE_PREPARING);
    }

    void Select(Unit const* target)
    {
        WorldPacket selection(CMSG_SET_SELECTION, 8);
        selection << (target ? target->GetGUID() : ObjectGuid::Empty);
        Caster->GetSession()->HandleSetSelectionOpcode(selection);
    }

    void NextShot()
    {
        // The first update of a wand only starts its delay of half a second
        for (uint8 i = 0; i < 2; ++i)
        {
            Caster->setAttackTimer(RANGED_ATTACK, 0);
            Caster->_UpdateAutoRepeatSpell();
        }
    }

    TestPlayer* Caster = nullptr;
    TestCreature* Enemy = nullptr;
    TestCreature* Other = nullptr;
    bool EnemyInserted = false;

private:
    SpellCastTimesEntry _castTimeEntry{};
    SpellDurationEntry _feignDurationEntry{};
    SpellRangeEntry _rangeEntry{};
};
}

// cppcheck-suppress syntaxError
TEST_F(AutoRepeatSpellMessagesTest, CancelAutoRepeatSpellSendsNoInterruptedFailure)
{
    StartPlayerAutoRepeat();
    AutoRepeatPacketCapture::Reset(Caster->GetSession());

    WorldPacket cancelAutoRepeat(CMSG_CANCEL_AUTO_REPEAT_SPELL, 0);
    Caster->GetSession()->HandleCancelAutoRepeatSpellOpcode(cancelAutoRepeat);

    EXPECT_EQ(Caster->GetCurrentSpell(CURRENT_AUTOREPEAT_SPELL), nullptr);
    ASSERT_EQ(AutoRepeatPacketCapture::CancelAutoRepeatGuids.size(), 1u);
    EXPECT_EQ(AutoRepeatPacketCapture::CancelAutoRepeatGuids[0], Caster->GetGUID());
    EXPECT_TRUE(AutoRepeatPacketCapture::CastFailed.empty());
    EXPECT_EQ(AutoRepeatPacketCapture::SpellFailureCount, 0u);
    EXPECT_EQ(AutoRepeatPacketCapture::SpellFailedOtherCount, 0u);

    // Normal cast-time spells still report interruption on cancel.
    SpellCastTargets selfTargets;
    selfTargets.SetUnitTarget(Caster);
    Spell* normalSpell = new Spell(Caster, sSpellMgr->GetSpellInfo(TEST_CAST_TIME_SPELL_ID), TRIGGERED_NONE);
    normalSpell->SetFromClient();
    normalSpell->m_cast_count = INITIAL_CAST_COUNT;
    ASSERT_EQ(normalSpell->prepare(&selfTargets), SPELL_CAST_OK);

    AutoRepeatPacketCapture::Reset(Caster->GetSession());
    WorldPacket cancelCast(CMSG_CANCEL_CAST, 5);
    cancelCast << uint8(1) << TEST_CAST_TIME_SPELL_ID;
    Caster->GetSession()->HandleCancelCastOpcode(cancelCast);

    EXPECT_EQ(Caster->GetCurrentSpell(CURRENT_GENERIC_SPELL), nullptr);
    ASSERT_EQ(AutoRepeatPacketCapture::CastFailed.size(), 1u);
    EXPECT_EQ(AutoRepeatPacketCapture::CastFailed[0].SpellId, TEST_CAST_TIME_SPELL_ID);
    EXPECT_EQ(AutoRepeatPacketCapture::CastFailed[0].Reason, uint8(SPELL_FAILED_INTERRUPTED));
    EXPECT_EQ(AutoRepeatPacketCapture::SpellFailureCount, 1u);
    EXPECT_EQ(AutoRepeatPacketCapture::SpellFailedOtherCount, 1u);
}

// cppcheck-suppress syntaxError
TEST_F(AutoRepeatSpellMessagesTest, TargetRemovalCancelsAutoRepeatWithoutFailure)
{
    StartPlayerAutoRepeat();
    Spell* spell = Caster->GetCurrentSpell(CURRENT_AUTOREPEAT_SPELL);
    ASSERT_NE(spell, nullptr);

    AutoRepeatPacketCapture::Reset(Caster->GetSession());
    GetTestMap()->GetObjectsStore().Remove<Creature>(Enemy->GetGUID());
    EnemyInserted = false;

    spell->update(1);

    EXPECT_EQ(Caster->GetCurrentSpell(CURRENT_AUTOREPEAT_SPELL), nullptr);
    ASSERT_EQ(AutoRepeatPacketCapture::CancelAutoRepeatGuids.size(), 1u);
    EXPECT_EQ(AutoRepeatPacketCapture::CancelAutoRepeatGuids[0], Caster->GetGUID());
    EXPECT_TRUE(AutoRepeatPacketCapture::CastFailed.empty());
    EXPECT_EQ(AutoRepeatPacketCapture::SpellFailureCount, 0u);
    EXPECT_EQ(AutoRepeatPacketCapture::SpellFailedOtherCount, 0u);
}

// cppcheck-suppress syntaxError
TEST_F(AutoRepeatSpellMessagesTest, RecastingActiveAutoRepeatSpellSendsDontReport)
{
    StartPlayerAutoRepeat();
    Spell* activeAutoRepeat = Caster->GetCurrentSpell(CURRENT_AUTOREPEAT_SPELL);
    AutoRepeatPacketCapture::Reset(Caster->GetSession());

    WorldPacket recastPacket(CMSG_CAST_SPELL, 24);
    recastPacket << RECAST_COUNT << TEST_AUTOREPEAT_SPELL_ID << uint8(0) << uint32(TARGET_FLAG_UNIT);
    recastPacket << Enemy->GetPackGUID();
    Caster->GetSession()->HandleCastSpellOpcode(recastPacket);

    EXPECT_EQ(Caster->GetCurrentSpell(CURRENT_AUTOREPEAT_SPELL), activeAutoRepeat);
    EXPECT_TRUE(AutoRepeatPacketCapture::CancelAutoRepeatGuids.empty());
    ASSERT_EQ(AutoRepeatPacketCapture::CastFailed.size(), 1u);
    EXPECT_EQ(AutoRepeatPacketCapture::CastFailed[0].CastCount, RECAST_COUNT);
    EXPECT_EQ(AutoRepeatPacketCapture::CastFailed[0].SpellId, TEST_AUTOREPEAT_SPELL_ID);
    EXPECT_EQ(AutoRepeatPacketCapture::CastFailed[0].Reason, uint8(SPELL_FAILED_DONT_REPORT));
}

// cppcheck-suppress syntaxError
TEST_F(AutoRepeatSpellMessagesTest, AutoShotEndsAfterSelectingAnUnattackableEnemy)
{
    Other->SetUnitFlag(UNIT_FLAG_NOT_ATTACKABLE_1);
    StartPlayerAutoRepeat(AUTO_SHOT_SPELL_ID);
    AutoRepeatPacketCapture::Reset(Caster->GetSession());

    // Back on the enemy before the next shot: nothing ends
    Select(Other);
    Select(Enemy);
    ASSERT_NE(Caster->GetCurrentSpell(CURRENT_AUTOREPEAT_SPELL), nullptr);
    EXPECT_EQ(Caster->GetCurrentSpell(CURRENT_AUTOREPEAT_SPELL)->m_targets.GetUnitTargetGUID(), Enemy->GetGUID());

    Select(Other);
    NextShot();

    EXPECT_EQ(Caster->GetCurrentSpell(CURRENT_AUTOREPEAT_SPELL), nullptr);
    EXPECT_EQ(AutoRepeatPacketCapture::CancelAutoRepeatGuids, std::vector<ObjectGuid>{ Caster->GetGUID() });
}

// cppcheck-suppress syntaxError
TEST_F(AutoRepeatSpellMessagesTest, AutoRepeatEndsAfterSelectingAFriendOrNobody)
{
    Other->SetFaction(Caster->GetFaction());
    ASSERT_TRUE(Caster->IsFriendlyTo(Other));
    for (uint32 id : { TEST_AUTOREPEAT_SPELL_ID, AUTO_SHOT_SPELL_ID })
        for (Unit* selected : { static_cast<Unit*>(Other), static_cast<Unit*>(nullptr) })
        {
            StartPlayerAutoRepeat(id);
            AutoRepeatPacketCapture::Reset(Caster->GetSession());

            Select(selected);
            NextShot();

            EXPECT_EQ(Caster->GetCurrentSpell(CURRENT_AUTOREPEAT_SPELL), nullptr);
            EXPECT_EQ(AutoRepeatPacketCapture::CancelAutoRepeatGuids, std::vector<ObjectGuid>{ Caster->GetGUID() });
            Caster->InterruptNonMeleeSpells(true);
        }
}

// cppcheck-suppress syntaxError
TEST_F(AutoRepeatSpellMessagesTest, FeignDeathCancelsAutoRepeatOnceWithoutFailure)
{
    StartPlayerAutoRepeat();
    AutoRepeatPacketCapture::Reset(Caster->GetSession());

    ASSERT_NE(Caster->AddAura(sSpellMgr->GetSpellInfo(TEST_FEIGN_DEATH_SPELL_ID), MAX_EFFECT_MASK, Caster), nullptr);

    EXPECT_EQ(Caster->GetCurrentSpell(CURRENT_AUTOREPEAT_SPELL), nullptr);
    ASSERT_EQ(AutoRepeatPacketCapture::CancelAutoRepeatGuids.size(), 1u);
    EXPECT_EQ(AutoRepeatPacketCapture::CancelAutoRepeatGuids[0], Caster->GetGUID());
    EXPECT_TRUE(AutoRepeatPacketCapture::CastFailed.empty());
    EXPECT_EQ(AutoRepeatPacketCapture::SpellFailureCount, 0u);
    EXPECT_EQ(AutoRepeatPacketCapture::SpellFailedOtherCount, 0u);
}

// cppcheck-suppress syntaxError
TEST_F(AutoRepeatSpellMessagesTest, CancelAutoRepeatSpellEndsTheCastForOtherPlayers)
{
    TestPlayer* observer = CreateTestPlayer(9883, "Observer");
    observer->SetPhaseMask(1, false);
    observer->SetNativeDisplayId(TEST_MODEL_ID);
    observer->GetObjectVisibilityContainer().LinkWorldObjectVisibility(Caster);

    StartPlayerAutoRepeat();
    AutoRepeatPacketCapture::Reset(Caster->GetSession());
    AutoRepeatPacketCapture::ObserverSession = observer->GetSession();

    WorldPacket cancelAutoRepeat(CMSG_CANCEL_AUTO_REPEAT_SPELL, 0);
    Caster->GetSession()->HandleCancelAutoRepeatSpellOpcode(cancelAutoRepeat);

    ASSERT_EQ(AutoRepeatPacketCapture::ObserverFailedOther.size(), 1u);
    EXPECT_EQ(AutoRepeatPacketCapture::ObserverFailedOther[0].Caster, Caster->GetGUID());
    EXPECT_EQ(AutoRepeatPacketCapture::ObserverFailedOther[0].CastCount, INITIAL_CAST_COUNT);
    EXPECT_EQ(AutoRepeatPacketCapture::ObserverFailedOther[0].SpellId, TEST_AUTOREPEAT_SPELL_ID);
    EXPECT_EQ(AutoRepeatPacketCapture::ObserverFailedOther[0].Reason, uint8(SPELL_FAILED_DONT_REPORT));
    EXPECT_EQ(AutoRepeatPacketCapture::ObserverSpellFailureCount, 0u);
    EXPECT_EQ(AutoRepeatPacketCapture::SpellFailedOtherCount, 0u);

    // A shot is a cast of its own and has no wind-up
    for (SpellState state : { SPELL_STATE_PREPARING, SPELL_STATE_DELAYED })
    {
        Spell shot(Caster, sSpellMgr->GetSpellInfo(TEST_AUTOREPEAT_SPELL_ID), TRIGGERED_FULL_MASK);
        shot.setState(state);
        shot.cancel();
    }

    EXPECT_EQ(AutoRepeatPacketCapture::ObserverFailedOther.size(), 1u);

    observer->GetObjectVisibilityContainer().CleanVisibilityReferences();
}
