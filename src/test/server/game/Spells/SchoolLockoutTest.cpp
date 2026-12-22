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
#include "GameTime.h"
#include "ObjectAccessor.h"
#include "Opcodes.h"
#include "ScriptDefines/ServerScript.h"
#include "Spell.h"
#include "SpellHistory.h"
#include "SpellMgr.h"
#include "WorldPacket.h"
#include "IntegrationTestFixture.h"
#include "SpellInfoTestHelper.h"
#include "gtest/gtest.h"
#include <map>
#include <memory>
#include <vector>

/*
 * SMSG_SPELL_COOLDOWN: guid, uint8 flags, then uint32 spell and uint32 duration up to the end. Without flag 0x2 the
 * client puts a spell whose cooldown starts on an event on hold instead of starting the duration it was sent. It drops
 * the cooldown of such a spell at SMSG_CLEAR_COOLDOWN and at every SMSG_CAST_FAILED but "not ready".
 */

namespace
{
    constexpr uint32 FIREBALL_SPELL_ID   = 133;
    constexpr uint32 COMBUSTION_SPELL_ID = 11129;
    constexpr uint32 RITUAL_SPELL_ID     = 18540;
    constexpr uint32 INTERRUPT_SPELL_ID  = 2139;
    constexpr uint32 EARTH_SHOCK_ID      = 49231;
    constexpr uint32 FLAME_SHOCK_ID      = 49233;
    constexpr uint32 LOCKOUT_TIME        = 8000;
    constexpr uint32 SHOCK_COOLDOWN      = 6000;

    struct CooldownPacket
    {
        uint8 Flags = 0;
        std::map<uint32, uint32> Durations;
    };

    class CooldownCapture : public ServerScript
    {
    public:
        CooldownCapture() : ServerScript("CooldownCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

        void OnPacketSent(WorldSession* /*session*/, WorldPacket const& packet) override
        {
            if (!Capturing)
                return;

            WorldPacket copy(packet);
            if (packet.GetOpcode() == SMSG_CLEAR_COOLDOWN)
                ClientCooldowns.erase(copy.read<uint32>());
            else if (packet.GetOpcode() == SMSG_CAST_FAILED)
            {
                copy.read_skip<uint8>(); // cast count
                uint32 spellId = copy.read<uint32>();
                if (copy.read<uint8>() != SPELL_FAILED_NOT_READY)
                    ClientCooldowns.erase(spellId);
            }

            if (packet.GetOpcode() != SMSG_SPELL_COOLDOWN)
                return;

            CooldownPacket sent;
            copy.read_skip<uint64>();
            copy >> sent.Flags;
            while (copy.rpos() < copy.size())
            {
                uint32 spellId = copy.read<uint32>();
                sent.Durations[spellId] = copy.read<uint32>();
                ClientCooldowns[spellId] = sent.Durations[spellId];
            }

            Sent.push_back(sent);
        }

        static void EnsureRegistered()
        {
            if (!Instance)
                Instance = new CooldownCapture();
        }

        inline static CooldownCapture* Instance = nullptr;
        inline static bool Capturing = false;
        inline static std::vector<CooldownPacket> Sent;
        inline static std::map<uint32, uint32> ClientCooldowns; // what the client still shows of them
    };

    class SchoolLockoutTest : public IntegrationTestFixture
    {
    protected:
        void SetUp() override
        {
            IntegrationTestFixture::SetUp();
            GameTime::UpdateGameTimers();
            CooldownCapture::EnsureRegistered();

            Victim = CreateTestPlayer(9701, "Lockedout");
            Learn(FIREBALL_SPELL_ID, 0);
            Learn(COMBUSTION_SPELL_ID, SPELL_ATTR0_COOLDOWN_ON_EVENT);

            CooldownCapture::Sent.clear();
            CooldownCapture::ClientCooldowns.clear();
            CooldownCapture::Capturing = true;
        }

        void TearDown() override
        {
            CooldownCapture::Capturing = false;
            CooldownCapture::Sent.clear();
            ObjectAccessor::RemoveObject<Player>(Victim);
            Victim->m_Events.KillAllEvents(true);
            for (auto& [spellId, playerSpell] : Victim->GetSpellMap())
            {
                delete playerSpell;
                sSpellMgr->SetSpellInfoForTest(spellId, nullptr); // deletes the SpellInfo
            }

            Victim->GetSpellMap().clear();
            IntegrationTestFixture::TearDown();
        }

        void Learn(uint32 spellId, uint32 attributes)
        {
            SpellInfo* info = SpellInfoBuilder()
                .WithId(spellId)
                .WithSchoolMask(SPELL_SCHOOL_MASK_FIRE)
                .WithAttributes(attributes)
                .Build();
            info->PreventionType = SPELL_PREVENTION_TYPE_SILENCE;
            info->RecoveryTime = attributes ? 120000 : 0;
            sSpellMgr->SetSpellInfoForTest(spellId, info);
            Victim->GetSpellMap()[spellId] = new PlayerSpell{ PLAYERSPELL_UNCHANGED, true, SPEC_MASK_ALL };
        }

        // The victim starts the ritual and is interrupted by another player
        void InterruptRitual(uint32 attributesEx, uint32 castTime)
        {
            Learn(RITUAL_SPELL_ID, SPELL_ATTR0_COOLDOWN_ON_EVENT);
            SpellInfo* ritual = const_cast<SpellInfo*>(sSpellMgr->GetSpellInfo(RITUAL_SPELL_ID));
            ritual->AttributesEx = attributesEx;
            ritual->InterruptFlags = SPELL_INTERRUPT_FLAG_INTERRUPT;
            ritual->ChannelInterruptFlags = CHANNEL_INTERRUPT_FLAG_INTERRUPT;
            ritual->DurationEntry = &RitualDuration;
            CastTime.CastTime = int32(castTime);
            ritual->CastTimeEntry = &CastTime;
            ritual->Effects[EFFECT_0].Effect = SPELL_EFFECT_DUMMY;
            ritual->Effects[EFFECT_0].TargetA = SpellImplicitTargetInfo(TARGET_UNIT_CASTER);

            SpellCastTargets targets;
            targets.SetUnitTarget(Victim);
            ASSERT_EQ((new Spell(Victim, ritual, TRIGGERED_NONE))->prepare(&targets), SPELL_CAST_OK);
            Victim->m_Events.Update(1); // the channel begins
            ASSERT_TRUE(Victim->IsNonMeleeSpellCast(false));

            std::unique_ptr<SpellInfo> interrupt = SpellInfoBuilder()
                .WithId(INTERRUPT_SPELL_ID)
                .WithEffect(EFFECT_0, SPELL_EFFECT_INTERRUPT_CAST)
                .WithEffectImplicitTargets(EFFECT_0, TARGET_UNIT_TARGET_ANY)
                .WithAttributesEx3(SPELL_ATTR3_ALWAYS_HIT)
                .BuildUnique();
            interrupt->ExplicitTargetMask = TARGET_FLAG_UNIT;
            interrupt->AttributesEx2 = SPELL_ATTR2_IGNORE_LINE_OF_SIGHT;
            interrupt->DurationEntry = &LockoutDuration;
            interrupt->RangeEntry = &AnyRange;

            ObjectAccessor::AddObject<Player>(Victim); // the interrupt looks its target up
            TestPlayer* attacker = CreateTestPlayer(9702, "Interrupter");
            ASSERT_EQ((new Spell(attacker, interrupt.get(), TRIGGERED_FULL_MASK))->prepare(&targets), SPELL_CAST_OK);
            attacker->m_Events.KillAllEvents(true);
            ASSERT_FALSE(Victim->IsNonMeleeSpellCast(false));
        }

        void LearnShock(uint32 spellId, SpellSchoolMask school)
        {
            Learn(spellId, 0);
            SpellInfo* shock = const_cast<SpellInfo*>(sSpellMgr->GetSpellInfo(spellId));
            shock->SchoolMask = school;
            shock->CategoryEntry = &ShockCategory;
            shock->CategoryRecoveryTime = SHOCK_COOLDOWN;
        }

        void ExpectRitualLocked()
        {
            EXPECT_EQ(Victim->GetSpellHistory()->GetRemainingCooldown(RITUAL_SPELL_ID), LOCKOUT_TIME);
            std::map<uint32, uint32> const expected =
            {
                { FIREBALL_SPELL_ID, LOCKOUT_TIME },
                { COMBUSTION_SPELL_ID, LOCKOUT_TIME },
                { RITUAL_SPELL_ID, LOCKOUT_TIME }
            };
            EXPECT_EQ(CooldownCapture::ClientCooldowns, expected);
        }

        SpellCategoryEntry ShockCategory{ 19, 0 };
        SpellCastTimesEntry CastTime{};
        SpellRangeEntry AnyRange{ 1, { 0.0f, 0.0f }, { 0.0f, 0.0f }, 0 }; // range 1 is never checked
        SpellDurationEntry RitualDuration{ 1, { 60000, 0, 60000 } };
        SpellDurationEntry LockoutDuration{ 2, { int32(LOCKOUT_TIME), 0, int32(LOCKOUT_TIME) } };
        TestPlayer* Victim = nullptr;
    };
}

// The server refuses the whole school, so the client has to show the lockout on a spell with an event cooldown too.
// cppcheck-suppress syntaxError
TEST_F(SchoolLockoutTest, LockoutIsSentForSpellsWithAnEventCooldown)
{
    Victim->GetSpellHistory()->LockSpellSchool(SPELL_SCHOOL_MASK_FIRE, LOCKOUT_TIME);

    EXPECT_FALSE(Victim->GetSpellHistory()->IsReady(sSpellMgr->GetSpellInfo(COMBUSTION_SPELL_ID)));
    ASSERT_EQ(CooldownCapture::Sent.size(), 1u);
    CooldownPacket const& sent = CooldownCapture::Sent.front();
    std::map<uint32, uint32> const expected =
    {
        { FIREBALL_SPELL_ID, LOCKOUT_TIME },
        { COMBUSTION_SPELL_ID, LOCKOUT_TIME }
    };
    EXPECT_EQ(sent.Durations, expected);
    EXPECT_EQ(sent.Flags, uint8(SPELL_COOLDOWN_FLAG_INCLUDE_EVENT_COOLDOWNS));
}

// The interrupt resets the cooldown of the ritual itself, so its lockout has to come after that.
TEST_F(SchoolLockoutTest, InterruptedChannelWithAnEventCooldownIsLocked)
{
    InterruptRitual(SPELL_ATTR1_IS_CHANNELED, 0);
    ExpectRitualLocked();
}

TEST_F(SchoolLockoutTest, InterruptedCastWithAnEventCooldownIsLocked)
{
    InterruptRitual(0, 10000);
    ExpectRitualLocked();
}

// The shocks share a cooldown, which a longer lockout of one of them must not end for the others.
TEST_F(SchoolLockoutTest, LockoutKeepsTheSharedCooldownOfOtherSchools)
{
    LearnShock(EARTH_SHOCK_ID, SPELL_SCHOOL_MASK_NATURE);
    LearnShock(FLAME_SHOCK_ID, SPELL_SCHOOL_MASK_FIRE);
    SpellHistory* history = Victim->GetSpellHistory();
    history->StartCooldown(sSpellMgr->GetSpellInfo(EARTH_SHOCK_ID), 0);
    ASSERT_EQ(history->GetRemainingCooldown(FLAME_SHOCK_ID), SHOCK_COOLDOWN);

    history->LockSpellSchool(SPELL_SCHOOL_MASK_NATURE, LOCKOUT_TIME);

    EXPECT_EQ(history->GetRemainingCooldown(EARTH_SHOCK_ID), LOCKOUT_TIME);
    EXPECT_EQ(history->GetRemainingCooldown(FLAME_SHOCK_ID), SHOCK_COOLDOWN);
}
