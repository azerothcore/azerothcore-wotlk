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

// Game headers first: IntegrationTestFixture.h has using namespace testing, whose Field and Optional clash with them
#include "DBCStructure.h"
#include "GameTime.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "SharedDefines.h"
#include "Spell.h"
#include "SpellDefines.h"
#include "SpellInfo.h"
#include "Unit.h"
#include "UpdateFields.h"
#include "Util.h"
#include "IntegrationTestFixture.h"
#include "SpellInfoTestHelper.h"
#include "gtest/gtest.h"
#include <memory>
#include <utility>
#include <vector>

namespace
{
    constexpr uint32 CHANNEL_SPELL_ID      = 99701;
    constexpr int32  CHANNEL_DURATION_MS   = 8000;
    constexpr int32  PRE_CAST_TIME_MS      = 2000;
    constexpr uint32 MANA_COST             = 200;
    constexpr uint32 EXPIRED_RULE_OFFSETMS = 6000;

    class ChannelManaRegenTest : public IntegrationTestFixture
    {
    protected:
        void SetUp() override
        {
            IntegrationTestFixture::SetUp();
            GameTime::UpdateGameTimers();

            Duration.Duration[0] = Duration.Duration[1] = Duration.Duration[2] = CHANNEL_DURATION_MS;
            CastTime.CastTime = PRE_CAST_TIME_MS;

            Caster = CreateTestPlayer(9901, "Channelmage");
            Caster->SetLevel(80);
            Caster->SetMaxHealth(5000);
            Caster->SetHealth(5000);
            Caster->SetMaxPower(POWER_MANA, 5000);
            Caster->SetPower(POWER_MANA, 2000);
            ObjectAccessor::AddObject<Player>(Caster);
        }

        void TearDown() override
        {
            Caster->InterruptNonMeleeSpells(true);
            Caster->m_Events.KillAllEvents(true);
            ObjectAccessor::RemoveObject<Player>(Caster);
            SpellInfos.clear();
            IntegrationTestFixture::TearDown();
        }

        SpellInfo const* MakeChannelSpell(Powers powerType, uint32 powerCost,
            uint32 attributesEx2 = 0, bool withCastTime = false)
        {
            std::unique_ptr<SpellInfo> info = SpellInfoBuilder()
                .WithId(CHANNEL_SPELL_ID)
                .WithAttributesEx(SPELL_ATTR1_IS_CHANNELED)
                .WithEffect(EFFECT_0, SPELL_EFFECT_DUMMY)
                .BuildUnique();
            info->Effects[EFFECT_0].TargetA = SpellImplicitTargetInfo(TARGET_UNIT_CASTER);
            info->PowerType = powerType;
            info->ManaCost = powerCost;
            info->AttributesEx2 = attributesEx2;
            info->DurationEntry = &Duration;
            if (withCastTime)
                info->CastTimeEntry = &CastTime;

            SpellInfos.push_back(std::move(info));
            return SpellInfos.back().get();
        }

        Spell* CastSpell(SpellInfo const* info, TriggerCastFlags triggerFlags = TRIGGERED_NONE)
        {
            SpellCastTargets targets;
            targets.SetUnitTarget(Caster);
            Spell* spell = new Spell(Caster, info, triggerFlags);
            EXPECT_EQ(spell->prepare(&targets), SPELL_CAST_OK);
            Caster->m_Events.Update(1);
            return Caster->GetCurrentSpell(CURRENT_CHANNELED_SPELL);
        }

        void ExpireLastManaUse()
        {
            uint32 const now = static_cast<uint32>(GameTime::GetGameTimeMS().count());
            Caster->SetLastManaUse(now - EXPIRED_RULE_OFFSETMS);
        }

        void StopChannel()
        {
            Caster->FinishSpell(CURRENT_CHANNELED_SPELL);
            Caster->m_Events.Update(1);
        }

        std::vector<std::unique_ptr<SpellInfo>> SpellInfos;
        SpellDurationEntry Duration{};
        SpellCastTimesEntry CastTime{};
        TestPlayer* Caster = nullptr;
    };
}

TEST_F(ChannelManaRegenTest, ManaChannelKeepsFiveSecondRulePastFiveSeconds)
{
    SpellInfo const* manaChannel = MakeChannelSpell(POWER_MANA, MANA_COST);
    Spell* active = CastSpell(manaChannel);
    ASSERT_NE(active, nullptr);
    ASSERT_EQ(active->getState(), SPELL_STATE_CASTING);

    ExpireLastManaUse();
    EXPECT_TRUE(Caster->IsUnderLastManaUseEffect());

    // Ending the channel lets spirit regen resume immediately once the 5 s window has elapsed
    StopChannel();
    EXPECT_FALSE(Caster->IsUnderLastManaUseEffect());

    // Zero-cost mana channels (e.g. Evocation, Hymn of Hope) do not block mana regen
    SpellInfo const* freeChannel = MakeChannelSpell(POWER_MANA, 0);
    active = CastSpell(freeChannel);
    ASSERT_NE(active, nullptr);
    ASSERT_EQ(active->getState(), SPELL_STATE_CASTING);
    ExpireLastManaUse();
    EXPECT_FALSE(Caster->IsUnderLastManaUseEffect());
    StopChannel();

    // Mana channels that are cast for free do not block mana regen
    active = CastSpell(manaChannel, TRIGGERED_IGNORE_POWER_AND_REAGENT_COST);
    ASSERT_NE(active, nullptr);
    ASSERT_EQ(active->getState(), SPELL_STATE_CASTING);
    ExpireLastManaUse();
    EXPECT_FALSE(Caster->IsUnderLastManaUseEffect());
    StopChannel();

    // Channels flagged SPELL_ATTR2_DONT_BLOCK_MANA_REGEN do not block mana regen
    SpellInfo const* exemptChannel = MakeChannelSpell(
        POWER_MANA, MANA_COST, SPELL_ATTR2_DONT_BLOCK_MANA_REGEN);
    active = CastSpell(exemptChannel);
    ASSERT_NE(active, nullptr);
    ASSERT_EQ(active->getState(), SPELL_STATE_CASTING);
    ExpireLastManaUse();
    EXPECT_FALSE(Caster->IsUnderLastManaUseEffect());
    StopChannel();

    // Non-mana channels (e.g. health-costing) do not block mana regen
    SpellInfo const* healthChannel = MakeChannelSpell(POWER_HEALTH, MANA_COST);
    active = CastSpell(healthChannel);
    ASSERT_NE(active, nullptr);
    ASSERT_EQ(active->getState(), SPELL_STATE_CASTING);
    ExpireLastManaUse();
    EXPECT_FALSE(Caster->IsUnderLastManaUseEffect());
    StopChannel();
}

TEST_F(ChannelManaRegenTest, PreChannelCastDoesNotBlockUntilChannelStarts)
{
    SpellInfo const* castChannel = MakeChannelSpell(POWER_MANA, MANA_COST, 0, true);
    ExpireLastManaUse();

    Spell* spell = CastSpell(castChannel);
    ASSERT_NE(spell, nullptr);
    ASSERT_EQ(spell->getState(), SPELL_STATE_PREPARING);
    EXPECT_FALSE(Caster->IsUnderLastManaUseEffect());

    // Finishing the cast time begins the channel and spends mana
    spell->update(PRE_CAST_TIME_MS);
    ASSERT_EQ(spell->getState(), SPELL_STATE_CASTING);

    ExpireLastManaUse();
    EXPECT_TRUE(Caster->IsUnderLastManaUseEffect());

    Caster->InterruptNonMeleeSpells(true);
    EXPECT_FALSE(Caster->IsUnderLastManaUseEffect());
}

TEST_F(ChannelManaRegenTest, PlayerRegenerateUsesInterruptedRateDuringManaChannel)
{
    uint16 const normalField = UNIT_FIELD_POWER_REGEN_FLAT_MODIFIER + AsUnderlyingType(POWER_MANA);
    uint16 const castingField = UNIT_FIELD_POWER_REGEN_INTERRUPTED_FLAT_MODIFIER + AsUnderlyingType(POWER_MANA);
    Caster->SetFloatValue(normalField, 100.0f);
    Caster->SetFloatValue(castingField, 10.0f);

    SpellInfo const* manaChannel = MakeChannelSpell(POWER_MANA, MANA_COST);
    Spell* active = CastSpell(manaChannel);
    ASSERT_NE(active, nullptr);
    ASSERT_EQ(active->getState(), SPELL_STATE_CASTING);

    ExpireLastManaUse();
    uint32 const manaBeforeChannelTick = Caster->GetPower(POWER_MANA);
    Caster->SetRegenTimerForTest(2000);
    Caster->Regenerate(POWER_MANA);
    EXPECT_EQ(Caster->GetPower(POWER_MANA), manaBeforeChannelTick + 20u);

    StopChannel();
    uint32 const manaBeforeNormalTick = Caster->GetPower(POWER_MANA);
    Caster->SetRegenTimerForTest(2000);
    Caster->Regenerate(POWER_MANA);
    EXPECT_EQ(Caster->GetPower(POWER_MANA), manaBeforeNormalTick + 200u);
}
