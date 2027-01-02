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
#include "Creature.h"
#include "DBCStores.h"
#include "DBCStructure.h"
#include "Define.h"
#include "DynamicObject.h"
#include "GameTime.h"
#include "ObjectAccessor.h"
#include "ObjectGuid.h"
#include "ObjectVisibilityContainer.h"
#include "Opcodes.h"
#include "Player.h"
#include "Position.h"
#include "ScriptDefines/ServerScript.h"
#include "SharedDefines.h"
#include "Spell.h"
#include "SpellAuraDefines.h"
#include "SpellDefines.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "Unit.h"
#include "UnitDefines.h"
#include "UpdateFields.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include "SpellInfoTestHelper.h"
#include "gmock/gmock.h"
#include "gtest/gtest.h"
#include <vector>

namespace
{
constexpr uint32 TEST_MODEL_ID = 99890;
constexpr uint32 TEST_CHANNEL_SPELL_ID = 99891;
constexpr uint32 TEST_CAST_CHANNEL_SPELL_ID = 99892;
constexpr uint32 TEST_FARSIGHT_SPELL_ID = 99893;
constexpr int32 CAST_TIME_MS = 2000;
constexpr int32 CHANNEL_DURATION_MS = 15000;
constexpr uint32 FARSIGHT_MANA_COST = 200;
constexpr uint32 TEST_SPELL_IDS[] =
{
    TEST_CHANNEL_SPELL_ID,
    TEST_CAST_CHANNEL_SPELL_ID,
    TEST_FARSIGHT_SPELL_ID
};

class ChannelPacketCapture : public ServerScript
{
public:
    ChannelPacketCapture() : ServerScript("ChannelRecastCancelPacketCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (!Session || session != Session)
            return;

        WorldPacket copy(packet);
        switch (copy.GetOpcode())
        {
            case MSG_CHANNEL_UPDATE:
            {
                ObjectGuid guid;
                uint32 remaining = 0;
                copy >> guid.ReadAsPacked() >> remaining;
                ChannelUpdates.push_back(remaining);
                ChannelOpcodes.push_back(MSG_CHANNEL_UPDATE);
                break;
            }
            case MSG_CHANNEL_START:
                ChannelOpcodes.push_back(MSG_CHANNEL_START);
                break;
            case SMSG_CAST_FAILED:
            case SMSG_SPELL_FAILURE:
            case SMSG_SPELL_FAILED_OTHER:
                ++CastFailedCount;
                break;
            default:
                break;
        }
    }

    static void Reset(WorldSession* session)
    {
        Session = session;
        ChannelUpdates.clear();
        ChannelOpcodes.clear();
        CastFailedCount = 0;
    }

    inline static WorldSession* Session = nullptr;
    inline static std::vector<uint32> ChannelUpdates;
    inline static std::vector<uint16> ChannelOpcodes;
    inline static uint32 CastFailedCount = 0;
};

class ChannelRecastCancelTest : public IntegrationTestFixture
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
        static bool const registered = (new ChannelPacketCapture(), true);
        (void)registered;

        TestCastTime.CastTime = CAST_TIME_MS;
        TestDuration.Duration[0] = CHANNEL_DURATION_MS;
        TestDuration.Duration[1] = CHANNEL_DURATION_MS;
        TestDuration.Duration[2] = CHANNEL_DURATION_MS;
        TestRange.RangeMax[0] = 100.0f;
        TestRange.RangeMax[1] = 100.0f;

        SpellInfo* enemyChannel = SpellInfoBuilder()
            .WithId(TEST_CHANNEL_SPELL_ID)
            .WithAttributesEx(SPELL_ATTR1_IS_CHANNELED)
            .WithAttributesEx3(SPELL_ATTR3_ALWAYS_HIT)
            .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_DUMMY)
            .WithEffectImplicitTargets(EFFECT_0, TARGET_UNIT_TARGET_ENEMY)
            .Build();
        enemyChannel->AttributesEx2 |= SPELL_ATTR2_IGNORE_LINE_OF_SIGHT;
        enemyChannel->ExplicitTargetMask = TARGET_FLAG_UNIT_ENEMY;
        enemyChannel->DurationEntry = &TestDuration;
        enemyChannel->RangeEntry = &TestRange;
        sSpellMgr->SetSpellInfoForTest(TEST_CHANNEL_SPELL_ID, enemyChannel);

        SpellInfo* castChannel = SpellInfoBuilder()
            .WithId(TEST_CAST_CHANNEL_SPELL_ID)
            .WithAttributesEx(SPELL_ATTR1_IS_CHANNELED)
            .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_DUMMY)
            .WithEffectImplicitTargets(EFFECT_0, TARGET_UNIT_CASTER)
            .Build();
        castChannel->CastTimeEntry = &TestCastTime;
        castChannel->DurationEntry = &TestDuration;
        sSpellMgr->SetSpellInfoForTest(TEST_CAST_CHANNEL_SPELL_ID, castChannel);

        SpellInfo* farSight = SpellInfoBuilder()
            .WithId(TEST_FARSIGHT_SPELL_ID)
            .WithAttributesEx(SPELL_ATTR1_IS_CHANNELED)
            .WithEffect(EFFECT_0, SPELL_EFFECT_ADD_FARSIGHT)
            .WithEffectImplicitTargets(EFFECT_0, TARGET_DEST_DEST)
            .WithEffect(EFFECT_1, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_DUMMY)
            .WithEffectImplicitTargets(EFFECT_1, TARGET_UNIT_CASTER)
            .Build();
        farSight->AttributesEx2 |= SPELL_ATTR2_IGNORE_LINE_OF_SIGHT;
        farSight->ExplicitTargetMask = TARGET_FLAG_DEST_LOCATION;
        farSight->CastTimeEntry = &TestCastTime;
        farSight->DurationEntry = &TestDuration;
        farSight->RangeEntry = &TestRange;
        farSight->PowerType = POWER_MANA;
        farSight->ManaCost = FARSIGHT_MANA_COST;
        sSpellMgr->SetSpellInfoForTest(TEST_FARSIGHT_SPELL_ID, farSight);

        Caster = CreateTestPlayer(9891, "Channeler");
        Caster->SetLevel(80);
        Caster->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
        Caster->SetUnitFlag(UNIT_FLAG_PLAYER_CONTROLLED);
        Caster->SetMaxHealth(10000);
        Caster->SetHealth(10000);
        Caster->SetMaxPower(POWER_MANA, 1000);
        Caster->SetPower(POWER_MANA, 1000);
        Caster->SetPhaseMask(1, false);
        Caster->SetNativeDisplayId(TEST_MODEL_ID);
        ObjectAccessor::AddObject<Player>(Caster);
        for (uint32 id : TEST_SPELL_IDS)
        {
            Caster->GetSpellMap()[id] = new PlayerSpell{
                PLAYERSPELL_UNCHANGED, true, static_cast<uint8>(1u << Caster->GetActiveSpec())
            };
        }

        TargetA = CreateTestCreature(9892, 12355, TEST_FACTION_HOSTILE_TO_ALL);
        TargetA->SetMaxHealth(10000);
        TargetA->SetHealth(10000);
        TargetA->SetPhaseMask(1, false);
        TargetA->SetNativeDisplayId(TEST_MODEL_ID);
        GetTestMap()->GetObjectsStore().Insert<Creature>(TargetA->GetGUID(), TargetA);

        TargetB = CreateTestCreature(9893, 12356, TEST_FACTION_HOSTILE_TO_ALL);
        TargetB->SetMaxHealth(10000);
        TargetB->SetHealth(10000);
        TargetB->SetPhaseMask(1, false);
        TargetB->SetNativeDisplayId(TEST_MODEL_ID);
        GetTestMap()->GetObjectsStore().Insert<Creature>(TargetB->GetGUID(), TargetB);

        ChannelPacketCapture::Reset(Caster->GetSession());
    }

    void TearDown() override
    {
        ChannelPacketCapture::Reset(nullptr);

        if (Caster)
        {
            Caster->RemoveAllAuras();
            Caster->InterruptNonMeleeSpells(true);
            Caster->RemoveAllDynObjects();
            Caster->m_Events.KillAllEvents(true);
            GetTestMap()->RemoveAllObjectsInRemoveList();
            Caster->GetObjectVisibilityContainer().CleanVisibilityReferences();
            ObjectAccessor::RemoveObject<Player>(Caster);
        }

        if (TargetA)
        {
            TargetA->RemoveAllAuras();
            TargetA->m_Events.KillAllEvents(true);
            TargetA->GetObjectVisibilityContainer().CleanVisibilityReferences();
            GetTestMap()->GetObjectsStore().Remove<Creature>(TargetA->GetGUID());
        }

        if (TargetB)
        {
            TargetB->RemoveAllAuras();
            TargetB->m_Events.KillAllEvents(true);
            TargetB->GetObjectVisibilityContainer().CleanVisibilityReferences();
            GetTestMap()->GetObjectsStore().Remove<Creature>(TargetB->GetGUID());
        }

        IntegrationTestFixture::TearDown();

        for (uint32 id : TEST_SPELL_IDS)
            sSpellMgr->SetSpellInfoForTest(id, nullptr);
    }

    void PrepareUnitSpell(uint32 spellId, Unit* target, uint8 castCount)
    {
        SpellCastTargets targets;
        targets.SetUnitTarget(target);
        Spell* spell = new Spell(Caster, sSpellMgr->GetSpellInfo(spellId), TRIGGERED_NONE);
        spell->SetFromClient();
        spell->m_cast_count = castCount;
        ASSERT_EQ(spell->prepare(&targets), SPELL_CAST_OK);
    }

    void PrepareFarSight(Position const& dest, uint8 castCount)
    {
        SpellCastTargets targets;
        targets.SetDst(dest);
        Spell* spell = new Spell(Caster, sSpellMgr->GetSpellInfo(TEST_FARSIGHT_SPELL_ID), TRIGGERED_NONE);
        spell->SetFromClient();
        spell->m_cast_count = castCount;
        ASSERT_EQ(spell->prepare(&targets), SPELL_CAST_OK);
    }

    void SendCancelCast(uint8 count, uint32 spellId)
    {
        WorldPacket packet(CMSG_CANCEL_CAST, 5);
        packet << count << spellId;
        Caster->GetSession()->HandleCancelCastOpcode(packet);
    }

    TestPlayer* Caster = nullptr;
    TestCreature* TargetA = nullptr;
    TestCreature* TargetB = nullptr;
    SpellCastTimesEntry TestCastTime{};
    SpellDurationEntry TestDuration{};
    SpellRangeEntry TestRange{};
};
}

// cppcheck-suppress syntaxError
TEST_F(ChannelRecastCancelTest, RecastOnAnotherTargetRemovesFirstAuraAndSendsChannelUpdateZero)
{
    PrepareUnitSpell(TEST_CHANNEL_SPELL_ID, TargetA, 1);
    Caster->m_Events.Update(1);

    Spell* first = Caster->GetCurrentSpell(CURRENT_CHANNELED_SPELL);
    ASSERT_NE(first, nullptr);
    ASSERT_EQ(first->getState(), SPELL_STATE_CASTING);
    ASSERT_TRUE(TargetA->HasAura(TEST_CHANNEL_SPELL_ID, Caster->GetGUID()));
    ASSERT_EQ(Caster->GetUInt32Value(UNIT_CHANNEL_SPELL), TEST_CHANNEL_SPELL_ID);

    ChannelPacketCapture::Reset(Caster->GetSession());

    PrepareUnitSpell(TEST_CHANNEL_SPELL_ID, TargetB, 2);

    EXPECT_FALSE(TargetA->HasAura(TEST_CHANNEL_SPELL_ID, Caster->GetGUID()));
    EXPECT_EQ(Caster->GetUInt32Value(UNIT_CHANNEL_SPELL), 0u);
    EXPECT_THAT(ChannelPacketCapture::ChannelUpdates, ElementsAre(0u));
    EXPECT_EQ(ChannelPacketCapture::CastFailedCount, 0u);

    Caster->m_Events.Update(1);

    EXPECT_TRUE(TargetB->HasAura(TEST_CHANNEL_SPELL_ID, Caster->GetGUID()));
    EXPECT_FALSE(TargetA->HasAura(TEST_CHANNEL_SPELL_ID, Caster->GetGUID()));
    EXPECT_EQ(Caster->GetUInt32Value(UNIT_CHANNEL_SPELL), TEST_CHANNEL_SPELL_ID);
    EXPECT_THAT(ChannelPacketCapture::ChannelOpcodes, ElementsAre(MSG_CHANNEL_UPDATE, MSG_CHANNEL_START));
}

// cppcheck-suppress syntaxError
TEST_F(ChannelRecastCancelTest, LateCancelCastDoesNotTouchRunningChannel)
{
    PrepareUnitSpell(TEST_CAST_CHANNEL_SPELL_ID, Caster, 1);
    Caster->m_Events.Update(CAST_TIME_MS);

    Spell* running = Caster->GetCurrentSpell(CURRENT_CHANNELED_SPELL);
    ASSERT_NE(running, nullptr);
    ASSERT_EQ(running->getState(), SPELL_STATE_CASTING);
    ASSERT_TRUE(Caster->HasAura(TEST_CAST_CHANNEL_SPELL_ID, Caster->GetGUID()));
    ASSERT_EQ(Caster->GetUInt32Value(UNIT_CHANNEL_SPELL), TEST_CAST_CHANNEL_SPELL_ID);

    ChannelPacketCapture::Reset(Caster->GetSession());

    SendCancelCast(1, TEST_CAST_CHANNEL_SPELL_ID);
    SendCancelCast(2, 0);

    EXPECT_EQ(Caster->GetCurrentSpell(CURRENT_CHANNELED_SPELL), running);
    EXPECT_EQ(running->getState(), SPELL_STATE_CASTING);
    EXPECT_TRUE(Caster->HasAura(TEST_CAST_CHANNEL_SPELL_ID, Caster->GetGUID()));
    EXPECT_EQ(Caster->GetUInt32Value(UNIT_CHANNEL_SPELL), TEST_CAST_CHANNEL_SPELL_ID);
    EXPECT_TRUE(ChannelPacketCapture::ChannelUpdates.empty());
}

// cppcheck-suppress syntaxError
TEST_F(ChannelRecastCancelTest, CancelCastWithZeroSpellIdDoesNotCancelPreparingCast)
{
    PrepareUnitSpell(TEST_CAST_CHANNEL_SPELL_ID, Caster, 1);

    Spell* preparing = Caster->GetCurrentSpell(CURRENT_CHANNELED_SPELL);
    ASSERT_NE(preparing, nullptr);
    ASSERT_EQ(preparing->getState(), SPELL_STATE_PREPARING);

    SendCancelCast(1, 0);

    EXPECT_EQ(Caster->GetCurrentSpell(CURRENT_CHANNELED_SPELL), preparing);
    EXPECT_EQ(preparing->getState(), SPELL_STATE_PREPARING);
}

// cppcheck-suppress syntaxError
TEST_F(ChannelRecastCancelTest, FarSightViewStaysDuringSecondCastAndEndsOnCancel)
{
    PrepareFarSight(Position(10.0f, 10.0f, 0.0f), 1);
    Caster->m_Events.Update(CAST_TIME_MS);

    Spell* first = Caster->GetCurrentSpell(CURRENT_CHANNELED_SPELL);
    ASSERT_NE(first, nullptr);
    ASSERT_EQ(first->getState(), SPELL_STATE_CASTING);

    DynamicObject* firstView = Caster->GetDynObject(TEST_FARSIGHT_SPELL_ID);
    ASSERT_NE(firstView, nullptr);
    ASSERT_EQ(Caster->GetViewpoint(), firstView);
    ASSERT_TRUE(Caster->HasAura(TEST_FARSIGHT_SPELL_ID, Caster->GetGUID()));
    ASSERT_EQ(Caster->GetUInt32Value(UNIT_CHANNEL_SPELL), TEST_FARSIGHT_SPELL_ID);

    ChannelPacketCapture::Reset(Caster->GetSession());

    PrepareFarSight(Position(20.0f, 20.0f, 0.0f), 2);

    Spell* second = Caster->GetCurrentSpell(CURRENT_CHANNELED_SPELL);
    ASSERT_NE(second, nullptr);
    ASSERT_NE(second, first);
    EXPECT_EQ(second->getState(), SPELL_STATE_PREPARING);
    EXPECT_EQ(Caster->GetDynObject(TEST_FARSIGHT_SPELL_ID), firstView);
    EXPECT_EQ(Caster->GetViewpoint(), firstView);
    EXPECT_EQ(Caster->GetUInt32Value(UNIT_CHANNEL_SPELL), 0u);
    EXPECT_FALSE(Caster->HasAura(TEST_FARSIGHT_SPELL_ID, Caster->GetGUID()));
    EXPECT_THAT(ChannelPacketCapture::ChannelUpdates, ElementsAre(0u));

    SendCancelCast(2, TEST_FARSIGHT_SPELL_ID);

    EXPECT_EQ(Caster->GetCurrentSpell(CURRENT_CHANNELED_SPELL), nullptr);
    EXPECT_EQ(Caster->GetDynObject(TEST_FARSIGHT_SPELL_ID), nullptr);
    EXPECT_EQ(Caster->GetViewpoint(), nullptr);
    EXPECT_EQ(Caster->GetUInt32Value(UNIT_CHANNEL_SPELL), 0u);
    EXPECT_FALSE(Caster->HasAura(TEST_FARSIGHT_SPELL_ID, Caster->GetGUID()));
}

// cppcheck-suppress syntaxError
TEST_F(ChannelRecastCancelTest, FarSightViewEndsWhenSecondCastFails)
{
    PrepareFarSight(Position(10.0f, 10.0f, 0.0f), 1);
    Caster->m_Events.Update(CAST_TIME_MS);

    DynamicObject* firstView = Caster->GetDynObject(TEST_FARSIGHT_SPELL_ID);
    ASSERT_NE(firstView, nullptr);
    ASSERT_EQ(Caster->GetViewpoint(), firstView);

    PrepareFarSight(Position(20.0f, 20.0f, 0.0f), 2);

    ASSERT_EQ(Caster->GetViewpoint(), firstView);

    Caster->SetPower(POWER_MANA, 0);
    Caster->m_Events.Update(CAST_TIME_MS);

    EXPECT_EQ(Caster->GetDynObject(TEST_FARSIGHT_SPELL_ID), nullptr);
    EXPECT_EQ(Caster->GetViewpoint(), nullptr);
    EXPECT_EQ(Caster->GetUInt32Value(UNIT_CHANNEL_SPELL), 0u);
    EXPECT_FALSE(Caster->HasAura(TEST_FARSIGHT_SPELL_ID, Caster->GetGUID()));
}
