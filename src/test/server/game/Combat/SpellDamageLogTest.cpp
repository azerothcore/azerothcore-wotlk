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
#include "Opcodes.h"
#include "ScriptDefines/ServerScript.h"
#include "SpellAuraEffects.h"
#include "SpellAuras.h"
#include "SpellInfoTestHelper.h"
#include "SpellMgr.h"
#include "WorldPacket.h"
#include "IntegrationTestFixture.h"
#include "gtest/gtest.h"
#include <memory>
#include <vector>

namespace
{
constexpr uint32 SPELL_DEVOURING_PLAGUE = 2944;
constexpr uint32 SPELL_IGNITE_MANA = 19659;

struct SpellDamageLog
{
    explicit SpellDamageLog(WorldPacket packet)
    {
        uint8 unused = 0;
        uint8 debug = 0;
        packet >> Target.ReadAsPacked() >> Attacker.ReadAsPacked() >> SpellId >> Damage >> Overkill >> SchoolMask;
        packet >> Absorb >> Resist >> Periodic >> unused >> Blocked >> HitInfo >> debug;
        EXPECT_EQ(packet.rpos(), packet.size());
    }

    ObjectGuid Target;
    ObjectGuid Attacker;
    uint32 SpellId = 0;
    uint32 Damage = 0;
    uint32 Overkill = 0;
    uint8 SchoolMask = 0;
    uint32 Absorb = 0;
    uint32 Resist = 0;
    uint8 Periodic = 0;
    uint32 Blocked = 0;
    uint32 HitInfo = 0;
};

class SpellDamageLogCapture : public ServerScript
{
public:
    SpellDamageLogCapture() : ServerScript("SpellDamageLogCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (session == Receiver && packet.GetOpcode() == SMSG_SPELLNONMELEEDAMAGELOG)
            Sent.emplace_back(packet);
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new SpellDamageLogCapture();
    }

    inline static SpellDamageLogCapture* Instance = nullptr;
    inline static WorldSession* Receiver = nullptr;
    inline static std::vector<SpellDamageLog> Sent;
};

class SpellDamageLogTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        SpellDamageLogCapture::EnsureRegistered();
        SpellDamageLogCapture::Sent.clear();

        PermanentDuration.Duration[0] = PermanentDuration.Duration[1] = PermanentDuration.Duration[2] = -1;
        TestedPlayer = CreateTestPlayer(1, "Tested");
        TestedPlayer->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
        TestedPlayer->SetLevel(80);
        TestedPlayer->SetMaxHealth(10000);
        TestedPlayer->SetHealth(10000);
        Mob = CreateTestCreature(100, 12345, TEST_FACTION_HOSTILE_TO_ALL);

        SpellDamageLogCapture::Receiver = TestedPlayer->GetSession();
    }

    void TearDown() override
    {
        SpellDamageLogCapture::Receiver = nullptr;
        SpellDamageLogCapture::Sent.clear();
        Mob->RemoveAllAuras();
        Mob->CleanupCombatState();
        TestedPlayer->RemoveAllAuras();
        for (uint32 spellId : RegisteredSpells)
            sSpellMgr->SetSpellInfoForTest(spellId, nullptr);

        IntegrationTestFixture::TearDown();
    }

    // SpellMgr owns the spell, TearDown deletes it
    SpellInfo* AddSpell(uint32 spellId, SpellInfoBuilder& builder)
    {
        SpellInfo* spellInfo = builder.WithId(spellId).Build();
        spellInfo->DurationEntry = &PermanentDuration;
        sSpellMgr->SetSpellInfoForTest(spellId, spellInfo);
        RegisteredSpells.push_back(spellId);
        return spellInfo;
    }

    void Tick(Unit* caster, Unit* target, SpellInfo* spellInfo)
    {
        Aura* aura = caster->AddAura(spellInfo, 0x1, target);
        ASSERT_NE(aura, nullptr);
        aura->GetEffect(EFFECT_0)->PeriodicTick(aura->GetApplicationOfTarget(target->GetGUID()), caster);
    }

    SpellDurationEntry PermanentDuration{};
    std::vector<uint32> RegisteredSpells;
    TestPlayer* TestedPlayer = nullptr;
    TestCreature* Mob = nullptr;
};
} // namespace

// The client logs SPELL_PERIODIC_DAMAGE if the byte after the resisted damage is set, else SPELL_DAMAGE
TEST_F(SpellDamageLogTest, HealthLeechTickIsPeriodic)
{
    Tick(TestedPlayer, Mob, AddSpell(SPELL_DEVOURING_PLAGUE, SpellInfoBuilder()
        .WithSchoolMask(SPELL_SCHOOL_MASK_SHADOW)
        .WithEffect(0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_PERIODIC_LEECH)
        .WithEffectBasePoints(0, 100)));

    ASSERT_EQ(SpellDamageLogCapture::Sent.size(), 1u);
    EXPECT_EQ(SpellDamageLogCapture::Sent[0].SpellId, SPELL_DEVOURING_PLAGUE);
    EXPECT_EQ(SpellDamageLogCapture::Sent[0].Damage, 100u);
    EXPECT_EQ(SpellDamageLogCapture::Sent[0].Periodic, 1);
}

TEST_F(SpellDamageLogTest, PowerBurnTickIsPeriodic)
{
    Mob->setPowerType(POWER_MANA);
    Mob->SetMaxPower(POWER_MANA, 1000);
    Mob->SetPower(POWER_MANA, 1000);
    SpellInfo* igniteMana = AddSpell(SPELL_IGNITE_MANA, SpellInfoBuilder()
        .WithSchoolMask(SPELL_SCHOOL_MASK_FIRE)
        .WithEffect(0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_POWER_BURN)
        .WithEffectBasePoints(0, 100)
        .WithEffectMiscValue(0, POWER_MANA));
    igniteMana->Effects[EFFECT_0].ValueMultiplier = 1.0f;
    Tick(TestedPlayer, Mob, igniteMana);

    ASSERT_EQ(SpellDamageLogCapture::Sent.size(), 1u);
    EXPECT_EQ(SpellDamageLogCapture::Sent[0].SpellId, SPELL_IGNITE_MANA);
    EXPECT_EQ(SpellDamageLogCapture::Sent[0].Damage, 100u);
    EXPECT_EQ(SpellDamageLogCapture::Sent[0].Periodic, 1);
}
