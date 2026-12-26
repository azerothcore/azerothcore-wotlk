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
#include "ObjectGuid.h"
#include "Opcodes.h"
#include "ScriptDefines/ServerScript.h"
#include "SharedDefines.h"
#include "Spell.h"
#include "SpellAuraDefines.h"
#include "SpellInfo.h"
#include "WorldPacket.h"
#include "IntegrationTestFixture.h"
#include "SpellInfoTestHelper.h"
#include <gtest/gtest.h>
#include <memory>
#include <vector>

namespace
{
constexpr uint32 SPELL_TEST_CAST = 99711;

struct SpellStartImmunities
{
    uint32 CastFlags = 0;
    uint32 SchoolMask = 0;
    uint32 MechanicMask = 0;
};

class SpellStartCapture : public ServerScript
{
public:
    SpellStartCapture() : ServerScript("SpellStartCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* /*session*/, WorldPacket const& packet) override
    {
        if (Capturing && packet.GetOpcode() == SMSG_SPELL_START)
            Sent.push_back(packet);
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new SpellStartCapture();
    }

    inline static SpellStartCapture* Instance = nullptr;
    inline static bool Capturing = false;
    inline static std::vector<WorldPacket> Sent;
};

class SpellStartImmunityFlagsTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        SpellStartCapture::EnsureRegistered();
        SpellStartCapture::Sent.clear();
        SpellStartCapture::Capturing = true;

        _castTime.CastTime = 2000;
        _spellInfo = SpellInfoBuilder()
            .WithId(SPELL_TEST_CAST)
            .WithEffect(EFFECT_0, SPELL_EFFECT_DUMMY)
            .BuildUnique();
        _spellInfo->CastTimeEntry = &_castTime;

        _caster = CreateTestPlayer(9811, "ImmuneCaster");
        _caster->SetLevel(80);
        _caster->SetMaxHealth(10000);
        _caster->SetHealth(10000);
    }

    void TearDown() override
    {
        SpellStartCapture::Capturing = false;
        SpellStartCapture::Sent.clear();
        IntegrationTestFixture::TearDown();
    }

    SpellStartImmunities StartCast()
    {
        SpellStartCapture::Sent.clear();
        SpellCastTargets targets;
        auto* spell = new Spell(_caster, _spellInfo.get(), TRIGGERED_NONE);
        spell->prepare(&targets);
        _caster->InterruptNonMeleeSpells(false);

        SpellStartImmunities result;
        if (SpellStartCapture::Sent.size() != 1u)
        {
            ADD_FAILURE() << "expected 1 SMSG_SPELL_START packet, got " << SpellStartCapture::Sent.size();
            return result;
        }

        WorldPacket packet = SpellStartCapture::Sent.front();
        ObjectGuid source;
        ObjectGuid caster;
        uint8 castCount = 0;
        uint32 spellId = 0;
        int32 timer = 0;
        uint32 targetMask = 0;
        packet >> source.ReadAsPacked() >> caster.ReadAsPacked() >> castCount >> spellId >> result.CastFlags >> timer
               >> targetMask;

        if (result.CastFlags & CAST_FLAG_IMMUNITY)
            packet >> result.SchoolMask >> result.MechanicMask;

        return result;
    }

    TestPlayer* Caster() const { return _caster; }

private:
    SpellCastTimesEntry _castTime{};
    std::unique_ptr<SpellInfo> _spellInfo;
    TestPlayer* _caster = nullptr;
};
}

// cppcheck-suppress syntaxError
TEST_F(SpellStartImmunityFlagsTest, EffectInterruptImmunitySetsInterruptBit)
{
    Caster()->ApplySpellImmune(0, IMMUNITY_EFFECT, SPELL_EFFECT_INTERRUPT_CAST, true);

    SpellStartImmunities result = StartCast();

    EXPECT_TRUE(result.CastFlags & CAST_FLAG_IMMUNITY);
    EXPECT_EQ(result.MechanicMask, 1U << MECHANIC_INTERRUPT);
}

TEST_F(SpellStartImmunityFlagsTest, StateSilenceImmunitySetsSilenceBit)
{
    Caster()->ApplySpellImmune(0, IMMUNITY_STATE, SPELL_AURA_MOD_SILENCE, true);

    SpellStartImmunities result = StartCast();

    EXPECT_TRUE(result.CastFlags & CAST_FLAG_IMMUNITY);
    EXPECT_EQ(result.MechanicMask, 1U << MECHANIC_SILENCE);
}

TEST_F(SpellStartImmunityFlagsTest, EffectAndStateImmunitiesSetBothBits)
{
    Caster()->ApplySpellImmune(0, IMMUNITY_EFFECT, SPELL_EFFECT_INTERRUPT_CAST, true);
    Caster()->ApplySpellImmune(0, IMMUNITY_STATE, SPELL_AURA_MOD_SILENCE, true);

    SpellStartImmunities result = StartCast();

    EXPECT_TRUE(result.CastFlags & CAST_FLAG_IMMUNITY);
    EXPECT_EQ(result.MechanicMask, (1U << MECHANIC_INTERRUPT) | (1U << MECHANIC_SILENCE));
}
