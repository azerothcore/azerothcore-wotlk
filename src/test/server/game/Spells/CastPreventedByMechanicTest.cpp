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
#include "Opcodes.h"
#include "ScriptDefines/ServerScript.h"
#include "Spell.h"
#include "SpellAuras.h"
#include "WorldPacket.h"
#include "IntegrationTestFixture.h"
#include "SpellInfoTestHelper.h"
#include "gtest/gtest.h"
#include <memory>
#include <vector>

/*
 * SMSG_CAST_FAILED, SPELL_FAILED_PREVENTED_BY_MECHANIC: the argument after the reason is the mechanic of the aura that
 * prevents the cast. The client prints its name ("Can't do that while asleep"); in its own check it does the same.
 */

namespace
{
    constexpr uint32 STUN_SPELL_ID    = 853;
    constexpr uint32 SLEEP_SPELL_ID   = 2637;
    constexpr uint32 GOUGE_SPELL_ID   = 1776;
    constexpr uint32 HEX_SPELL_ID     = 51514;
    constexpr uint32 SILENCE_SPELL_ID = 15487;
    constexpr uint32 CAST_SPELL_ID    = 47585;

    struct CastFailed
    {
        uint8 Reason = 0;
        std::vector<uint32> Args;
    };

    class MechanicFailCapture : public ServerScript
    {
    public:
        MechanicFailCapture() : ServerScript("MechanicFailCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

        void OnPacketSent(WorldSession* /*session*/, WorldPacket const& packet) override
        {
            if (!Capturing || packet.GetOpcode() != SMSG_CAST_FAILED)
                return;

            WorldPacket copy(packet);
            CastFailed failed;
            copy.read_skip<uint8>();  // cast count
            copy.read_skip<uint32>(); // spell
            copy >> failed.Reason;
            while (copy.rpos() < copy.size())
                failed.Args.push_back(copy.read<uint32>());

            Sent.push_back(failed);
        }

        static void EnsureRegistered()
        {
            if (!Instance)
                Instance = new MechanicFailCapture();
        }

        inline static MechanicFailCapture* Instance = nullptr;
        inline static bool Capturing = false;
        inline static std::vector<CastFailed> Sent;
    };

    class CastPreventedByMechanicTest : public IntegrationTestFixture
    {
    protected:
        void SetUp() override
        {
            IntegrationTestFixture::SetUp();
            GameTime::UpdateGameTimers(); // no school counts as locked
            MechanicFailCapture::EnsureRegistered();

            Stun = BuildAura(STUN_SPELL_ID, SPELL_AURA_MOD_STUN, MECHANIC_STUN);
            Sleep = BuildAura(SLEEP_SPELL_ID, SPELL_AURA_MOD_STUN, MECHANIC_SLEEP);
            Gouge = BuildAura(GOUGE_SPELL_ID, SPELL_AURA_MOD_STUN, MECHANIC_NONE);
            Gouge->Effects[EFFECT_0].Mechanic = MECHANIC_KNOCKOUT;
            Hex = BuildAura(HEX_SPELL_ID, SPELL_AURA_MOD_PACIFY_SILENCE, MECHANIC_POLYMORPH);
            Silence = BuildAura(SILENCE_SPELL_ID, SPELL_AURA_MOD_SILENCE, MECHANIC_SILENCE);

            CastedSpell = SpellInfoBuilder()
                .WithId(CAST_SPELL_ID)
                .WithEffect(EFFECT_0, SPELL_EFFECT_DUMMY)
                .BuildUnique();

            Caster = CreateTestPlayer(9702, "Prevented");
            Caster->SetLevel(80);
            Caster->SetMaxHealth(5000);
            Caster->SetHealth(5000);

            MechanicFailCapture::Sent.clear();
            MechanicFailCapture::Capturing = true;
        }

        void TearDown() override
        {
            MechanicFailCapture::Capturing = false;
            MechanicFailCapture::Sent.clear();
            Caster->RemoveAllAuras();
            Caster->m_Events.KillAllEvents(true);
            IntegrationTestFixture::TearDown();
        }

        static std::unique_ptr<SpellInfo> BuildAura(uint32 spellId, AuraType type, Mechanics mechanic)
        {
            std::unique_ptr<SpellInfo> info = SpellInfoBuilder()
                .WithId(spellId)
                .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, type)
                .BuildUnique();
            info->Mechanic = mechanic;
            info->AttributesCu |= SPELL_ATTR0_CU_NEGATIVE_EFF0;
            return info;
        }

        void Apply(std::unique_ptr<SpellInfo> const& info)
        {
            Caster->AddAura(info.get(), 1, Caster);
            ASSERT_TRUE(Caster->HasAura(info->Id));
        }

        // Casts the spell as the client asks for it and expects one failure that names the mechanic
        void ExpectPreventedBy(Mechanics mechanic)
        {
            SpellCastTargets targets;
            targets.SetUnitTarget(Caster);
            auto* spell = new Spell(Caster, CastedSpell.get(), TRIGGERED_NONE);
            spell->prepare(&targets);
            Caster->m_Events.Update(1);

            ASSERT_EQ(MechanicFailCapture::Sent.size(), 1u);
            CastFailed const& failed = MechanicFailCapture::Sent.front();
            EXPECT_EQ(failed.Reason, uint8(SPELL_FAILED_PREVENTED_BY_MECHANIC));
            EXPECT_EQ(failed.Args, std::vector<uint32>{ uint32(mechanic) });
        }

        std::unique_ptr<SpellInfo> Stun;
        std::unique_ptr<SpellInfo> Sleep;
        std::unique_ptr<SpellInfo> Gouge;
        std::unique_ptr<SpellInfo> Hex;
        std::unique_ptr<SpellInfo> Silence;
        std::unique_ptr<SpellInfo> CastedSpell;
        TestPlayer* Caster = nullptr;
    };
}

// cppcheck-suppress syntaxError
TEST_F(CastPreventedByMechanicTest, StunAuraIsNamedByItsMechanic)
{
    Apply(Stun);
    ExpectPreventedBy(MECHANIC_STUN);
}

TEST_F(CastPreventedByMechanicTest, EffectMechanicIsUsedFirst)
{
    Apply(Gouge);
    Gouge->Mechanic = MECHANIC_STUN;
    ExpectPreventedBy(MECHANIC_KNOCKOUT);
}

// Dispersion: usable while stunned, so of the two auras only the sleep prevents it
TEST_F(CastPreventedByMechanicTest, SpellUsableWhileStunnedNamesTheOtherAura)
{
    CastedSpell->AttributesEx5 |= SPELL_ATTR5_ALLOW_WHILE_STUNNED;
    Apply(Stun);
    Apply(Sleep);
    ExpectPreventedBy(MECHANIC_SLEEP);
}

// A spell that makes immune to the stun is still prevented by the sleep
TEST_F(CastPreventedByMechanicTest, ImmunitySpellNamesTheAuraItDoesNotCancel)
{
    CastedSpell->AttributesEx |= SPELL_ATTR1_IMMUNITY_PURGES_EFFECT;
    CastedSpell->Effects[EFFECT_0].ApplyAuraName = SPELL_AURA_MECHANIC_IMMUNITY;
    CastedSpell->Effects[EFFECT_0].MiscValue = MECHANIC_STUN;
    Apply(Stun);
    Apply(Sleep);
    ExpectPreventedBy(MECHANIC_SLEEP);
}

TEST_F(CastPreventedByMechanicTest, HexIsNamedForSilencedAndPacifiedSpells)
{
    Apply(Hex);
    CastedSpell->PreventionType = SPELL_PREVENTION_TYPE_SILENCE;
    ExpectPreventedBy(MECHANIC_POLYMORPH);

    MechanicFailCapture::Sent.clear();
    CastedSpell->PreventionType = SPELL_PREVENTION_TYPE_PACIFY;
    ExpectPreventedBy(MECHANIC_POLYMORPH);
}

TEST_F(CastPreventedByMechanicTest, HexIsNamedBeforeAPlainSilence)
{
    CastedSpell->PreventionType = SPELL_PREVENTION_TYPE_SILENCE;
    Apply(Silence);
    Apply(Hex);
    ExpectPreventedBy(MECHANIC_POLYMORPH);
}

// The later aura took the slot of the one that ended, so the client finds it first
TEST_F(CastPreventedByMechanicTest, AuraInTheLowestSlotIsNamed)
{
    Apply(Stun);
    Apply(Sleep);
    Caster->RemoveAurasDueToSpell(STUN_SPELL_ID);
    Apply(Gouge);
    ExpectPreventedBy(MECHANIC_KNOCKOUT);
}
