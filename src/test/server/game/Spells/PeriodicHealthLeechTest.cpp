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
#include "DBCStructure.h"
#include "MovementGenerator.h"
#include "ObjectAccessor.h"
#include "Opcodes.h"
#include "ScriptDefines/ServerScript.h"
#include "SpellAuraEffects.h"
#include "SpellAuras.h"
#include "SpellInfoTestHelper.h"
#include "SpellMgr.h"
#include "Unit.h"
#include "WorldPacket.h"
#include "IntegrationTestFixture.h"
#include "gtest/gtest.h"
#include <string>
#include <vector>

namespace
{
constexpr uint32 SPELL_HEALTH_LEECH = 900101;
constexpr uint32 SPELL_SHIELD = 900102;
constexpr uint32 TICK_DAMAGE = 1000;

struct LeechDamageLog
{
    explicit LeechDamageLog(WorldPacket packet)
    {
        ObjectGuid target;
        ObjectGuid attacker;
        uint32 spellId = 0;
        uint8 schoolMask = 0;
        packet >> target.ReadAsPacked() >> attacker.ReadAsPacked() >> spellId >> Damage >> Overkill >> schoolMask;
        packet >> Absorb;
        EXPECT_EQ(spellId, SPELL_HEALTH_LEECH);
    }

    uint32 Damage = 0;
    uint32 Overkill = 0;
    uint32 Absorb = 0;
};

class LeechDamageLogCapture : public ServerScript
{
public:
    LeechDamageLogCapture() : ServerScript("LeechDamageLogCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (session == Receiver && packet.GetOpcode() == SMSG_SPELLNONMELEEDAMAGELOG)
            Sent.emplace_back(packet);
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new LeechDamageLogCapture();
    }

    inline static LeechDamageLogCapture* Instance = nullptr;
    inline static WorldSession* Receiver = nullptr;
    inline static std::vector<LeechDamageLog> Sent;
};

class PeriodicHealthLeechTest : public IntegrationTestFixture
{
protected:
    static constexpr uint32 CasterHealth = 5000;

    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        LeechDamageLogCapture::EnsureRegistered();
        LeechDamageLogCapture::Sent.clear();

        // A dying unit gets the idle movement generator
        if (!sMovementGeneratorRegistry->HasItem(IDLE_MOTION_TYPE))
            (new IdleMovementFactory())->RegisterSelf();

        PermanentDuration.Duration[0] = PermanentDuration.Duration[1] = PermanentDuration.Duration[2] = -1;
        Caster = CreateUnit(1, "Caster", TEST_FACTION_HOSTILE_TO_MONSTERS);
        Target = CreateUnit(2, "Target", TEST_FACTION_HOSTILE_TO_ALL);
        // Room for the healing
        Caster->SetHealth(CasterHealth);
        LeechDamageLogCapture::Receiver = Caster->GetSession();
    }

    void TearDown() override
    {
        LeechDamageLogCapture::Receiver = nullptr;
        LeechDamageLogCapture::Sent.clear();
        for (TestPlayer* player : { Caster, Target })
        {
            player->RemoveAllAuras();
            ObjectAccessor::RemoveObject<Player>(player);
        }

        for (uint32 spellId : RegisteredSpells)
            sSpellMgr->SetSpellInfoForTest(spellId, nullptr);

        IntegrationTestFixture::TearDown();
    }

    TestPlayer* CreateUnit(ObjectGuid::LowType guidLow, std::string const& name, uint32 factionId)
    {
        TestPlayer* player = CreateTestPlayer(guidLow, name);
        player->SetFaction(factionId);
        player->SetLevel(80);
        player->SetMaxHealth(2 * CasterHealth);
        player->SetHealth(2 * CasterHealth);
        ObjectAccessor::AddObject<Player>(player);
        return player;
    }

    // SpellMgr owns the spell, TearDown deletes it
    SpellInfo* AddSpell(uint32 spellId, AuraType auraType, int32 amount, int32 miscValue = 0)
    {
        SpellInfo* spellInfo = SpellInfoBuilder()
            .WithId(spellId)
            .WithSchoolMask(SPELL_SCHOOL_MASK_SHADOW)
            .WithEffect(0, SPELL_EFFECT_APPLY_AURA, auraType)
            .WithEffectBasePoints(0, amount)
            .WithEffectMiscValue(0, miscValue)
            .Build();
        spellInfo->DurationEntry = &PermanentDuration;
        sSpellMgr->SetSpellInfoForTest(spellId, spellInfo);
        RegisteredSpells.push_back(spellId);
        return spellInfo;
    }

    void Tick(float healMultiplier)
    {
        SpellInfo* spellInfo = AddSpell(SPELL_HEALTH_LEECH, SPELL_AURA_PERIODIC_LEECH, TICK_DAMAGE);
        spellInfo->Effects[EFFECT_0].ValueMultiplier = healMultiplier;
        Aura* aura = Caster->AddAura(spellInfo, 0x1, Target);
        ASSERT_NE(aura, nullptr);
        aura->GetEffect(EFFECT_0)->PeriodicTick(aura->GetApplicationOfTarget(Target->GetGUID()), Caster);
    }

    void ExpectLog(uint32 damage, uint32 overkill, uint32 absorb)
    {
        ASSERT_EQ(LeechDamageLogCapture::Sent.size(), 1u);
        EXPECT_EQ(LeechDamageLogCapture::Sent[0].Damage, damage);
        EXPECT_EQ(LeechDamageLogCapture::Sent[0].Overkill, overkill);
        EXPECT_EQ(LeechDamageLogCapture::Sent[0].Absorb, absorb);
    }

    SpellDurationEntry PermanentDuration{};
    std::vector<uint32> RegisteredSpells;
    TestPlayer* Caster = nullptr;
    TestPlayer* Target = nullptr;
};
} // namespace

TEST_F(PeriodicHealthLeechTest, KillingTickHealsForTheDrainedHealth)
{
    Target->SetHealth(200);

    Tick(1.0f);

    EXPECT_FALSE(Target->IsAlive());
    ExpectLog(TICK_DAMAGE, 800, 0);
    EXPECT_EQ(Caster->GetHealth(), CasterHealth + 200);
}

TEST_F(PeriodicHealthLeechTest, KillingTickAppliesTheMultiplierToTheDrainedHealth)
{
    Target->SetHealth(900);

    Tick(0.5f);

    EXPECT_FALSE(Target->IsAlive());
    ExpectLog(TICK_DAMAGE, 100, 0);
    EXPECT_EQ(Caster->GetHealth(), CasterHealth + 450);
}

TEST_F(PeriodicHealthLeechTest, AbsorbedDamageIsNeitherOverkillNorHealing)
{
    Target->SetHealth(200);
    SpellInfo* shield = AddSpell(SPELL_SHIELD, SPELL_AURA_SCHOOL_ABSORB, 300, SPELL_SCHOOL_MASK_ALL);
    ASSERT_NE(Target->AddAura(shield, 0x1, Target), nullptr);

    Tick(1.0f);

    EXPECT_FALSE(Target->IsAlive());
    ExpectLog(TICK_DAMAGE - 300, 500, 300);
    EXPECT_EQ(Caster->GetHealth(), CasterHealth + 200);
}

TEST(DamageInfoTest, ModifyDamageOnlyLimitsAReduction)
{
    DamageInfo damageInfo(nullptr, nullptr, 100, nullptr, SPELL_SCHOOL_MASK_SHADOW, DOT);

    damageInfo.ModifyDamage(400);
    EXPECT_EQ(damageInfo.GetDamage(), 500u);

    damageInfo.ModifyDamage(-501);
    EXPECT_EQ(damageInfo.GetDamage(), 0u);
}
