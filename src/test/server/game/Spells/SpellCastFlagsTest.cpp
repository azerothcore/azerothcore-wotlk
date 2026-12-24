/*
 * This file is part of the AzerothCore Project. See AUTHORS file for Copyright information
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the
 * Free Software Foundation; either version 2 of the License, or (at your
 * option) any later version.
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
#include "Opcodes.h"
#include "ScriptDefines/ServerScript.h"
#include "Spell.h"
#include "WorldPacket.h"
#include "IntegrationTestFixture.h"
#include "SpellInfoTestHelper.h"
#include "gtest/gtest.h"
#include <memory>
#include <vector>

namespace
{
constexpr uint32 SPELL_CHAIN_LIGHTNING = 421;
constexpr uint32 MISS_FLAGS = CAST_FLAG_UNKNOWN_10 | CAST_FLAG_PROCESS_MISSES_FIRST;

// Collects the cast packets while Capturing is set (the test sessions have no socket).
class CastPacketCapture : public ServerScript
{
public:
    CastPacketCapture() : ServerScript("CastPacketCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* /*session*/, WorldPacket const& packet) override
    {
        if (Capturing && (packet.GetOpcode() == SMSG_SPELL_START || packet.GetOpcode() == SMSG_SPELL_GO))
            Sent.push_back(packet);
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new CastPacketCapture();
    }

    inline static CastPacketCapture* Instance = nullptr;
    inline static bool Capturing = false;
    inline static std::vector<WorldPacket> Sent;
};

class SpellCastFlagsTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        CastPacketCapture::EnsureRegistered();
        CastPacketCapture::Sent.clear();
        CastPacketCapture::Capturing = true;

        _info = SpellInfoBuilder().WithId(SPELL_CHAIN_LIGHTNING).BuildUnique();
        _caster = CreateTestPlayer(1, "Caster");
    }

    void TearDown() override
    {
        CastPacketCapture::Capturing = false;
        CastPacketCapture::Sent.clear();
        IntegrationTestFixture::TearDown();
    }

    static uint32 SentFlags(uint16 opcode)
    {
        if (CastPacketCapture::Sent.size() != 1 || CastPacketCapture::Sent[0].GetOpcode() != opcode)
        {
            ADD_FAILURE() << "expected one packet with opcode " << opcode << ", got "
                << CastPacketCapture::Sent.size() << " packets";
            return 0;
        }

        WorldPacket packet = CastPacketCapture::Sent[0];
        CastPacketCapture::Sent.clear();
        ObjectGuid source;
        ObjectGuid caster;
        uint8 castCount = 0;
        uint32 spellId = 0;
        uint32 castFlags = 0;
        packet >> source.ReadAsPacked() >> caster.ReadAsPacked() >> castCount >> spellId >> castFlags;
        return castFlags;
    }

    // The cast flags for targets with these results, in the order in which the spell chose them
    uint32 GoFlags(std::vector<SpellMissInfo> const& results, uint8 effectMask = 1)
    {
        Spell spell(_caster, _info.get(), TRIGGERED_NONE);
        uint32 counter = 100;
        for (SpellMissInfo result : results)
        {
            TargetInfo target{};
            target.targetGUID = ObjectGuid::Create<HighGuid::Unit>(12345, ++counter);
            target.missCondition = result;
            target.effectMask = effectMask;
            spell.GetUniqueTargetInfo()->push_back(target);
        }
        spell.SendSpellGo();
        return SentFlags(SMSG_SPELL_GO);
    }

    std::unique_ptr<SpellInfo> _info;
    TestPlayer* _caster = nullptr;
};
}

// cppcheck-suppress syntaxError
TEST_F(SpellCastFlagsTest, NoHitTargetIsFlagged)
{
    EXPECT_EQ(GoFlags({}) & MISS_FLAGS, uint32(CAST_FLAG_UNKNOWN_10));
    EXPECT_EQ(GoFlags({ SPELL_MISS_RESIST }) & MISS_FLAGS, MISS_FLAGS);
    EXPECT_EQ(GoFlags({ SPELL_MISS_IMMUNE, SPELL_MISS_MISS }) & MISS_FLAGS, MISS_FLAGS);
    EXPECT_EQ(GoFlags({ SPELL_MISS_NONE }, 0) & MISS_FLAGS, MISS_FLAGS); // sent as immune
}

// The client draws a chain through the missed targets first only with this flag
TEST_F(SpellCastFlagsTest, MissedFirstTargetIsFlagged)
{
    EXPECT_EQ(GoFlags({ SPELL_MISS_RESIST, SPELL_MISS_NONE }) & MISS_FLAGS, uint32(CAST_FLAG_PROCESS_MISSES_FIRST));
    EXPECT_EQ(GoFlags({ SPELL_MISS_NONE, SPELL_MISS_RESIST }) & MISS_FLAGS, 0u);
}

TEST_F(SpellCastFlagsTest, IgnoredLineOfSightIsFlagged)
{
    EXPECT_FALSE(GoFlags({ SPELL_MISS_NONE }) & CAST_FLAG_UNKNOWN_4);

    _info->AttributesEx2 |= SPELL_ATTR2_IGNORE_LINE_OF_SIGHT;
    EXPECT_TRUE(GoFlags({ SPELL_MISS_NONE }) & CAST_FLAG_UNKNOWN_4);

    Spell spell(_caster, _info.get(), TRIGGERED_NONE);
    spell.SendSpellStart();
    EXPECT_TRUE(SentFlags(SMSG_SPELL_START) & CAST_FLAG_UNKNOWN_4);
}

TEST_F(SpellCastFlagsTest, PendingStartHasTheLineOfSightFlag)
{
    _info->SpellVisual[0] = 1; // a triggered cast without a visual is not sent

    Spell spell(_caster, _info.get(), TRIGGERED_FULL_MASK);
    spell.SendSpellStart();
    uint32 castFlags = SentFlags(SMSG_SPELL_START);
    EXPECT_TRUE(castFlags & CAST_FLAG_PENDING);
    EXPECT_TRUE(castFlags & CAST_FLAG_UNKNOWN_4);
}
