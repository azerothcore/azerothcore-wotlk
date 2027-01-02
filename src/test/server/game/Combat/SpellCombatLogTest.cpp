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

// Game headers first: IntegrationTestFixture.h has using namespace testing, whose Field and Optional clash with them
#include "ObjectGuid.h"
#include "Opcodes.h"
#include "ScriptDefines/ServerScript.h"
#include "SharedDefines.h"
#include "Spell.h"
#include "SpellAuraDefines.h"
#include "SpellAuraEffects.h"
#include "SpellAuras.h"
#include "SpellInfoTestHelper.h"
#include "SpellMgr.h"
#include "ThreatManager.h"
#include "WorldPacket.h"
#include "IntegrationTestFixture.h"
#include "gtest/gtest.h"
#include <memory>
#include <vector>

namespace
{
constexpr uint32 SPELL_EXECUTE_DAMAGE = 20647;
constexpr uint32 SPELL_SLAM_DAMAGE = 50783;
constexpr uint32 SPELL_SHADOW_WORD_PAIN = 589;
constexpr uint32 SPELL_DARK_PACT = 18220;
constexpr uint32 SPELL_NITROUS_BOOST = 27746;
constexpr uint32 SPELL_SCHOOL_IMMUNITY_AURA = 900002;

class SpellCombatLogCapture : public ServerScript
{
public:
    SpellCombatLogCapture() : ServerScript("SpellCombatLogCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* /*session*/, WorldPacket const& packet) override
    {
        if (Capturing)
            Sent.push_back(packet);
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new SpellCombatLogCapture();
    }

    static std::vector<WorldPacket> Get(uint16 opcode)
    {
        std::vector<WorldPacket> found;
        for (WorldPacket const& packet : Sent)
            if (packet.GetOpcode() == opcode)
                found.push_back(packet);

        return found;
    }

    inline static SpellCombatLogCapture* Instance = nullptr;
    inline static bool Capturing = false;
    inline static std::vector<WorldPacket> Sent;
};

class SpellCombatLogTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        SpellCombatLogCapture::EnsureRegistered();
        SpellCombatLogCapture::Sent.clear();

        PermanentDuration.Duration[0] = PermanentDuration.Duration[1] = PermanentDuration.Duration[2] = -1;
        Caster = CreateTestPlayer(1, "Caster");
        Caster->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
        Caster->SetLevel(80);
        Caster->SetMaxHealth(10000);
        Caster->SetHealth(10000);
        Target = CreateTestCreature(100, 12345, TEST_FACTION_HOSTILE_TO_ALL);

        SpellCombatLogCapture::Capturing = true;
    }

    void TearDown() override
    {
        SpellCombatLogCapture::Capturing = false;
        SpellCombatLogCapture::Sent.clear();
        Target->RemoveAllAuras();
        Target->CleanupCombatState();
        Caster->RemoveAllAuras();
        for (uint32 spellId : { SPELL_DARK_PACT, SPELL_EXECUTE_DAMAGE, SPELL_SLAM_DAMAGE })
            sSpellMgr->SetSpellInfoForTest(spellId, nullptr);
        IntegrationTestFixture::TearDown();
    }

    SpellInfo* AddSpell(SpellInfoBuilder& builder)
    {
        Spells.push_back(builder.BuildUnique());
        Spells.back()->DurationEntry = &PermanentDuration;
        return Spells.back().get();
    }

    SpellDurationEntry PermanentDuration{};
    std::vector<std::unique_ptr<SpellInfo>> Spells;
    TestPlayer* Caster = nullptr;
    TestCreature* Target = nullptr;
};
} // namespace

// SMSG_SPELLORDAMAGE_IMMUNE: uint64 caster, uint64 target, uint32 spell, uint8 periodic.
// The client logs SPELL_PERIODIC_MISSED if the last byte is set, else DAMAGE_SHIELD_MISSED.
TEST_F(SpellCombatLogTest, ImmuneTickIsSentAsPeriodic)
{
    Aura* pain = Caster->AddAura(AddSpell(SpellInfoBuilder()
        .WithId(SPELL_SHADOW_WORD_PAIN)
        .WithSchoolMask(SPELL_SCHOOL_MASK_SHADOW)
        .WithEffect(0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_PERIODIC_DAMAGE)
        .WithEffectBasePoints(0, 100)), 0x1, Target);
    ASSERT_NE(pain, nullptr);
    ASSERT_NE(Target->AddAura(AddSpell(SpellInfoBuilder()
        .WithId(SPELL_SCHOOL_IMMUNITY_AURA)
        .WithEffect(0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_SCHOOL_IMMUNITY)
        .WithEffectMiscValue(0, SPELL_SCHOOL_MASK_ALL)), 0x1, Target), nullptr);

    pain->GetEffect(EFFECT_0)->PeriodicTick(pain->GetApplicationOfTarget(Target->GetGUID()), Caster);

    std::vector<WorldPacket> packets = SpellCombatLogCapture::Get(SMSG_SPELLORDAMAGE_IMMUNE);
    ASSERT_EQ(packets.size(), 1u);
    ASSERT_EQ(packets[0].size(), 8u + 8u + 4u + 1u);

    ObjectGuid caster;
    ObjectGuid target;
    uint32 spellId = 0;
    uint8 periodic = 0;
    packets[0] >> caster >> target >> spellId >> periodic;
    EXPECT_EQ(caster, Caster->GetGUID());
    EXPECT_EQ(target, Target->GetGUID());
    EXPECT_EQ(spellId, SPELL_SHADOW_WORD_PAIN);
    EXPECT_EQ(periodic, 1);
}

// The client logs SPELL_MISSED for the misses in SMSG_SPELL_GO, and DAMAGE_SHIELD_MISSED for SMSG_SPELLLOGMISS
TEST_F(SpellCombatLogTest, TriggeredSpellMissIsSentAsACast)
{
    SpellInfo* execute = SpellInfoBuilder().WithId(SPELL_EXECUTE_DAMAGE).Build();
    execute->AttributesEx2 = SPELL_ATTR2_IGNORE_LINE_OF_SIGHT;
    sSpellMgr->SetSpellInfoForTest(SPELL_EXECUTE_DAMAGE, execute); // TearDown deletes it

    Caster->SendTriggeredSpellMiss(Target, SPELL_EXECUTE_DAMAGE, SPELL_MISS_DODGE);

    EXPECT_TRUE(SpellCombatLogCapture::Get(SMSG_SPELLLOGMISS).empty());
    std::vector<WorldPacket> packets = SpellCombatLogCapture::Get(SMSG_SPELL_GO);
    ASSERT_EQ(packets.size(), 1u);

    WorldPacket& packet = packets[0];
    ObjectGuid source;
    ObjectGuid caster;
    uint8 castCount = 1;
    uint32 spellId = 0;
    uint32 castFlags = 0;
    uint32 time = 0;
    uint8 hits = 1;
    uint8 misses = 0;
    ObjectGuid missed;
    uint8 reason = 0;
    uint32 targetMask = 0;
    ObjectGuid target;
    packet >> source.ReadAsPacked() >> caster.ReadAsPacked() >> castCount >> spellId >> castFlags >> time;
    packet >> hits >> misses >> missed >> reason >> targetMask >> target.ReadAsPacked();

    EXPECT_EQ(source, Caster->GetGUID());
    EXPECT_EQ(caster, Caster->GetGUID());
    EXPECT_EQ(castCount, 0);
    EXPECT_EQ(spellId, SPELL_EXECUTE_DAMAGE);
    EXPECT_EQ(castFlags, uint32(CAST_FLAG_PENDING | CAST_FLAG_UNKNOWN_4 | CAST_FLAG_UNKNOWN_9
        | CAST_FLAG_UNKNOWN_10 | CAST_FLAG_PROCESS_MISSES_FIRST));
    EXPECT_EQ(hits, 0);
    EXPECT_EQ(misses, 1);
    EXPECT_EQ(missed, Target->GetGUID());
    EXPECT_EQ(reason, SPELL_MISS_DODGE);
    EXPECT_EQ(targetMask, uint32(TARGET_FLAG_UNIT));
    EXPECT_EQ(target, Target->GetGUID());
    EXPECT_EQ(packet.rpos(), packet.size());
}

TEST_F(SpellCombatLogTest, TriggeredSpellMissNeedsLineOfSight)
{
    sSpellMgr->SetSpellInfoForTest(SPELL_SLAM_DAMAGE, SpellInfoBuilder().WithId(SPELL_SLAM_DAMAGE).Build());

    Caster->SendTriggeredSpellMiss(Target, SPELL_SLAM_DAMAGE, SPELL_MISS_MISS);

    std::vector<WorldPacket> packets = SpellCombatLogCapture::Get(SMSG_SPELL_GO);
    ASSERT_EQ(packets.size(), 1u);

    ObjectGuid source;
    ObjectGuid caster;
    uint8 castCount = 1;
    uint32 spellId = 0;
    uint32 castFlags = 0;
    packets[0] >> source.ReadAsPacked() >> caster.ReadAsPacked() >> castCount >> spellId >> castFlags;
    EXPECT_EQ(spellId, SPELL_SLAM_DAMAGE);
    EXPECT_EQ(castFlags, uint32(CAST_FLAG_PENDING | CAST_FLAG_UNKNOWN_9
        | CAST_FLAG_UNKNOWN_10 | CAST_FLAG_PROCESS_MISSES_FIRST));
}

// SMSG_SPELLLOGEXECUTE and SMSG_SPELLENERGIZELOG both show the gain in the combat log and as floating text
TEST_F(SpellCombatLogTest, PowerDrainShowsTheGainOnce)
{
    SpellInfo* darkPact = SpellInfoBuilder()
        .WithId(SPELL_DARK_PACT)
        .WithSchoolMask(SPELL_SCHOOL_MASK_SHADOW)
        .WithEffect(0, SPELL_EFFECT_POWER_DRAIN)
        .WithEffectBasePoints(0, 300)
        .WithEffectMiscValue(0, POWER_MANA)
        .Build();
    darkPact->Effects[EFFECT_0].ValueMultiplier = 1.0f;
    sSpellMgr->SetSpellInfoForTest(SPELL_DARK_PACT, darkPact); // the threat looks it up; TearDown deletes it

    Caster->setPowerType(POWER_MANA);
    Caster->SetMaxPower(POWER_MANA, 10000);
    Caster->SetPower(POWER_MANA, 1000);
    Target->setPowerType(POWER_MANA);
    Target->SetMaxPower(POWER_MANA, 10000);
    Target->SetPower(POWER_MANA, 5000);
    TestCreature* mob = CreateTestCreature(101, 12346, TEST_FACTION_HOSTILE_TO_ALL);
    mob->TestGetThreatMgr().AddThreat(Caster, 0.0f);
    SpellCombatLogCapture::Sent.clear();

    {
        Spell spell(Caster, darkPact, TRIGGERED_FULL_MASK);
        spell.HandleEffects(Target, nullptr, nullptr, EFFECT_0, SPELL_EFFECT_HANDLE_HIT_TARGET);
        spell.SendLogExecute();
    }

    EXPECT_TRUE(SpellCombatLogCapture::Get(SMSG_SPELLENERGIZELOG).empty());
    EXPECT_EQ(SpellCombatLogCapture::Get(SMSG_SPELLLOGEXECUTE).size(), 1u);

    // The client added the energize log to the power it shows, so it needs the new value now
    std::vector<WorldPacket> updates = SpellCombatLogCapture::Get(SMSG_POWER_UPDATE);
    ASSERT_EQ(updates.size(), 1u);
    ObjectGuid unit;
    uint8 powerType = 0;
    uint32 power = 0;
    updates[0] >> unit.ReadAsPacked() >> powerType >> power;
    EXPECT_EQ(unit, Caster->GetGUID());
    EXPECT_EQ(powerType, POWER_MANA);
    EXPECT_EQ(power, 1300u);

    EXPECT_EQ(Caster->GetPower(POWER_MANA), 1300u);
    EXPECT_EQ(Target->GetPower(POWER_MANA), 4700u);
    EXPECT_FLOAT_EQ(mob->TestGetThreatMgr().GetThreat(Caster), 150.0f);
    mob->CleanupCombatState();
}

// Nitrous Boost drains mana on each tick and must not log a mana gain
TEST_F(SpellCombatLogTest, NitrousBoostTickDrainsManaWithoutEnergizeLog)
{
    Caster->setPowerType(POWER_MANA);
    Caster->SetMaxPower(POWER_MANA, 60);
    Caster->SetPower(POWER_MANA, 60);

    Aura* boost = Caster->AddAura(AddSpell(SpellInfoBuilder()
        .WithId(SPELL_NITROUS_BOOST)
        .WithEffect(0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_PERIODIC_TRIGGER_SPELL)), 0x1, Caster);
    ASSERT_NE(boost, nullptr);
    SpellCombatLogCapture::Sent.clear();

    boost->GetEffect(EFFECT_0)->PeriodicTick(boost->GetApplicationOfTarget(Caster->GetGUID()), Caster);

    EXPECT_EQ(Caster->GetPower(POWER_MANA), 50u);
    EXPECT_TRUE(SpellCombatLogCapture::Get(SMSG_SPELLENERGIZELOG).empty());

    std::vector<WorldPacket> updates = SpellCombatLogCapture::Get(SMSG_POWER_UPDATE);
    ASSERT_EQ(updates.size(), 1u);
    ObjectGuid unit;
    uint8 powerType = 0;
    uint32 power = 0;
    updates[0] >> unit.ReadAsPacked() >> powerType >> power;
    EXPECT_EQ(unit, Caster->GetGUID());
    EXPECT_EQ(powerType, POWER_MANA);
    EXPECT_EQ(power, 50u);
}
