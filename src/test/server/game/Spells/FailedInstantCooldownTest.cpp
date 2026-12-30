/*
 * This file is part of the AzerothCore Project. See AUTHORS file for Copyright information
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS
 * FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program. If not, see <http://www.gnu.org/licenses/>.
 */

// Game headers before IntegrationTestFixture.h (which pulls in using namespace testing).
#include "DBCStructure.h"
#include "Define.h"
#include "GameTime.h"
#include "ObjectAccessor.h"
#include "ObjectGuid.h"
#include "Opcodes.h"
#include "Player.h"
#include "SharedDefines.h"
#include "Spell.h"
#include "SpellAuraDefines.h"
#include "SpellDefines.h"
#include "SpellHistory.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "Unit.h"
#include "WorldConfig.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include "SpellInfoTestHelper.h"
#include "gtest/gtest.h"
#include <string>
#include <vector>

/*
 * Verifies that player casts failing at launch (instant or short cast time) do not leave a global cooldown behind,
 * while casting on a valid target still starts it.
 */

namespace
{
constexpr uint32 BUFF_SPELL_ID = 99910;
constexpr uint32 FOLLOWUP_SPELL_ID = 99911;
constexpr uint32 SHORT_CAST_SPELL_ID = 99912;
constexpr uint32 GCD_CATEGORY = 133;
constexpr uint32 GCD_DURATION_MS = 1500;
constexpr int32 SHORT_CAST_MS = 500;

class QueueSpellPlayer : public TestPlayer
{
public:
    using TestPlayer::ProcessSpellQueue;
    using TestPlayer::TestPlayer;

    void LearnActiveSpellForTest(uint32 spellId)
    {
        auto* spell = new PlayerSpell();
        spell->State = PLAYERSPELL_UNCHANGED;
        spell->Active = true;
        spell->specMask = uint8(1u << GetActiveSpec());
        GetSpellMap()[spellId] = spell;
    }
};

class FailedInstantCooldownTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        GameTime::UpdateGameTimers();

        _duration.ID = 99910;
        _duration.Duration[0] = 60000;
        _duration.Duration[2] = 60000;

        _range.ID = 99910;
        _range.RangeMax[0] = 30.0f;
        _range.RangeMax[1] = 30.0f;

        _shortCastTime.ID = 99912;
        _shortCastTime.CastTime = SHORT_CAST_MS;
        _shortCastTime.MinCastTime = SHORT_CAST_MS;

        Buff = SpellInfoBuilder()
            .WithId(BUFF_SPELL_ID)
            .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_MOD_STAT)
            .WithEffectImplicitTargets(EFFECT_0, TARGET_UNIT_TARGET_ALLY)
            .WithEffectBasePoints(EFFECT_0, 10)
            .Build();
        Buff->AttributesEx2 |= SPELL_ATTR2_IGNORE_LINE_OF_SIGHT;
        Buff->SpellLevel = 20;
        Buff->StartRecoveryCategory = GCD_CATEGORY;
        Buff->StartRecoveryTime = GCD_DURATION_MS;
        Buff->DurationEntry = &_duration;
        Buff->RangeEntry = &_range;
        Buff->_InitializeExplicitTargetMask();
        sSpellMgr->SetSpellInfoForTest(BUFF_SPELL_ID, Buff);

        Followup = SpellInfoBuilder()
            .WithId(FOLLOWUP_SPELL_ID)
            .WithEffect(EFFECT_0, SPELL_EFFECT_DUMMY)
            .WithEffectImplicitTargets(EFFECT_0, TARGET_UNIT_CASTER)
            .Build();
        Followup->StartRecoveryCategory = GCD_CATEGORY;
        Followup->StartRecoveryTime = GCD_DURATION_MS;
        Followup->RangeEntry = &_range;
        Followup->_InitializeExplicitTargetMask();
        sSpellMgr->SetSpellInfoForTest(FOLLOWUP_SPELL_ID, Followup);

        ShortCast = SpellInfoBuilder()
            .WithId(SHORT_CAST_SPELL_ID)
            .WithEffect(EFFECT_0, SPELL_EFFECT_DUMMY)
            .WithEffectImplicitTargets(EFFECT_0, TARGET_UNIT_TARGET_ALLY)
            .Build();
        ShortCast->AttributesEx2 |= SPELL_ATTR2_IGNORE_LINE_OF_SIGHT;
        ShortCast->StartRecoveryCategory = GCD_CATEGORY;
        ShortCast->StartRecoveryTime = GCD_DURATION_MS;
        ShortCast->CastTimeEntry = &_shortCastTime;
        ShortCast->RangeEntry = &_range;
        ShortCast->_InitializeExplicitTargetMask();
        sSpellMgr->SetSpellInfoForTest(SHORT_CAST_SPELL_ID, ShortCast);

        Caster = CreateConfiguredPlayer(9911, "BuffCaster", 80);
        Ally = CreateConfiguredPlayer(9912, "LowTarget", 1);
        Caster->LearnActiveSpellForTest(BUFF_SPELL_ID);
        Caster->LearnActiveSpellForTest(FOLLOWUP_SPELL_ID);
    }

    void TearDown() override
    {
        for (QueueSpellPlayer* player : _players)
        {
            player->RemoveAllAuras();
            player->InterruptSpell(CURRENT_GENERIC_SPELL);
            player->m_Events.KillAllEvents(true);
            ObjectAccessor::RemoveObject<Player>(player);
            player->RemoveFromWorld();
        }
        _players.clear();

        IntegrationTestFixture::TearDown();

        sSpellMgr->SetSpellInfoForTest(BUFF_SPELL_ID, nullptr);
        sSpellMgr->SetSpellInfoForTest(FOLLOWUP_SPELL_ID, nullptr);
        sSpellMgr->SetSpellInfoForTest(SHORT_CAST_SPELL_ID, nullptr);
    }

    QueueSpellPlayer* CreateConfiguredPlayer(ObjectGuid::LowType guidLow, std::string const& name, uint8 level)
    {
        auto* session = new WorldSession(guidLow, std::string(name), 0, nullptr, SEC_PLAYER,
            EXPANSION_WRATH_OF_THE_LICH_KING, 0, LOCALE_enUS, 0, false, false, 0);
        session->InitRBACDataForTest();

        auto* player = new QueueSpellPlayer(session);
        player->ForceInitValues(guidLow);
        session->SetPlayer(player);
        player->SetSession(session);
        player->SetMap(GetTestMap());
        player->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
        player->SetMaxHealth(5000);
        player->SetHealth(5000);
        player->SetLevel(level);
        player->AddToWorld();
        ObjectAccessor::AddObject<Player>(player);
        _players.push_back(player);
        return player;
    }

    void SendClientCastOnUnit(uint8 castCount, uint32 spellId, Unit const* target)
    {
        WorldPacket packet(CMSG_CAST_SPELL, 1 + 4 + 1 + 4 + 9);
        packet << castCount << spellId << uint8(0) << uint32(TARGET_FLAG_UNIT);
        packet << target->GetPackGUID();
        Caster->GetSession()->HandleCastSpellOpcode(packet);
    }

    SpellInfo* Buff = nullptr;
    SpellInfo* Followup = nullptr;
    SpellInfo* ShortCast = nullptr;
    QueueSpellPlayer* Caster = nullptr;
    QueueSpellPlayer* Ally = nullptr;

private:
    SpellDurationEntry _duration{};
    SpellRangeEntry _range{};
    SpellCastTimesEntry _shortCastTime{};
    std::vector<QueueSpellPlayer*> _players;
};
} // namespace

TEST_F(FailedInstantCooldownTest, DirectCastFailureLeavesNoGlobalCooldown)
{
    SpellCastTargets allyTargets;
    allyTargets.SetUnitTarget(Ally);

    SpellCastTargets selfTargets;
    selfTargets.SetUnitTarget(Caster);

    // Target is level 1 for a level 20 buff: target selection ends the cast with SPELL_FAILED_LOWLEVEL.
    auto* failedCast = new Spell(Caster, Buff, TRIGGERED_NONE);
    EXPECT_EQ(failedCast->prepare(&allyTargets), SPELL_CAST_OK);
    EXPECT_FALSE(Ally->HasAura(BUFF_SPELL_ID));
    EXPECT_FALSE(Caster->GetSpellHistory()->HasGlobalCooldown(Followup));

    auto* followupCast = new Spell(Caster, Followup, TRIGGERED_NONE);
    EXPECT_EQ(followupCast->prepare(&selfTargets), SPELL_CAST_OK);

    // Control: casting the same spell on a valid target starts the global cooldown.
    Caster->GetSpellHistory()->CancelGlobalCooldown(Buff);
    Ally->SetLevel(80);

    auto* validCast = new Spell(Caster, Buff, TRIGGERED_NONE);
    EXPECT_EQ(validCast->prepare(&allyTargets), SPELL_CAST_OK);
    EXPECT_TRUE(Ally->HasAura(BUFF_SPELL_ID));
    EXPECT_TRUE(Caster->GetSpellHistory()->HasGlobalCooldown(Followup));

    auto* blockedFollowup = new Spell(Caster, Followup, TRIGGERED_NONE);
    EXPECT_EQ(blockedFollowup->prepare(&selfTargets), SPELL_FAILED_NOT_READY);
}

TEST_F(FailedInstantCooldownTest, QueuedDirectCastFailureLeavesNoGlobalCooldown)
{
    ON_CALL(*GetWorldMock(), getBoolConfig(CONFIG_SPELL_QUEUE_ENABLED)).WillByDefault(Return(true));
    ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_SPELL_QUEUE_WINDOW)).WillByDefault(Return(400));

    // Queue the instant buff while the previous global cooldown is within the queue window.
    Caster->GetSpellHistory()->AddGlobalCooldown(Buff, 300);
    SendClientCastOnUnit(1, BUFF_SPELL_ID, Ally);
    ASSERT_EQ(Caster->SpellQueue.size(), 1u);

    // Previous global cooldown ends now; executing the queued cast fails in target selection.
    Caster->GetSpellHistory()->AddGlobalCooldown(Buff, 0);
    Caster->ProcessSpellQueue();

    EXPECT_TRUE(Caster->SpellQueue.empty());
    EXPECT_FALSE(Caster->GetQueuedCastEarliestGcdStart().has_value());
    EXPECT_FALSE(Ally->HasAura(BUFF_SPELL_ID));
    EXPECT_FALSE(Caster->GetSpellHistory()->HasGlobalCooldown(Followup));

    SpellCastTargets selfTargets;
    selfTargets.SetUnitTarget(Caster);

    auto* followupCast = new Spell(Caster, Followup, TRIGGERED_NONE);
    EXPECT_EQ(followupCast->prepare(&selfTargets), SPELL_CAST_OK);
}

TEST_F(FailedInstantCooldownTest, ShortCastTimeFailureCancelsGlobalCooldown)
{
    Ally->SetLevel(80);
    Caster->Relocate(0.0f, 0.0f, 0.0f, 0.0f);
    Ally->Relocate(10.0f, 0.0f, 0.0f, 0.0f);

    SpellCastTargets allyTargets;
    allyTargets.SetUnitTarget(Ally);

    SpellCastTargets selfTargets;
    selfTargets.SetUnitTarget(Caster);

    auto* castSpell = new Spell(Caster, ShortCast, TRIGGERED_NONE);
    ASSERT_EQ(castSpell->prepare(&allyTargets), SPELL_CAST_OK);
    ASSERT_TRUE(Caster->GetSpellHistory()->HasGlobalCooldown(Followup));

    // Target moves out of range before the 500 ms cast completes; CheckCast(false) fails at launch.
    Ally->Relocate(100.0f, 0.0f, 0.0f, 0.0f);
    castSpell->update(SHORT_CAST_MS);

    EXPECT_EQ(castSpell->getState(), SPELL_STATE_FINISHED);
    EXPECT_FALSE(Caster->GetSpellHistory()->HasGlobalCooldown(Followup));

    auto* followupCast = new Spell(Caster, Followup, TRIGGERED_NONE);
    EXPECT_EQ(followupCast->prepare(&selfTargets), SPELL_CAST_OK);
}
