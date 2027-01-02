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
#include "ObjectAccessor.h"
#include "Opcodes.h"
#include "ScriptDefines/ServerScript.h"
#include "Spell.h"
#include "SpellAuraEffects.h"
#include "SpellAuras.h"
#include "SpellInfoTestHelper.h"
#include "SpellMgr.h"
#include "WorldPacket.h"
#include "IntegrationTestFixture.h"
#include "gtest/gtest.h"
#include <vector>

namespace
{
constexpr uint32 SPELL_DEVOURING_PLAGUE = 2944;
constexpr uint32 SPELL_SOUL_LINK = 25228;
constexpr uint32 SPELL_IGNITE_MANA = 19659;
constexpr uint32 SPELL_FIREBALL = 133;
constexpr uint32 SPELL_SPELL_REFLECTION = 23920;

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
        Range.RangeMax[0] = Range.RangeMax[1] = 30.0f;
        TestedPlayer = CreateTestPlayer(1, "Tested");
        TestedPlayer->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
        TestedPlayer->SetLevel(80);
        TestedPlayer->SetMaxHealth(10000);
        TestedPlayer->SetHealth(10000);
        ObjectAccessor::AddObject<Player>(TestedPlayer);
        Mob = CreateTestCreature(100, 12345, TEST_FACTION_HOSTILE_TO_ALL);
        Pet = CreateTestCreature(101, 12346, TEST_FACTION_HOSTILE_TO_MONSTERS);
        for (TestCreature* creature : { Mob, Pet })
        {
            GetTestMap()->GetObjectsStore().Insert<Creature>(creature->GetGUID(), creature);
            TestedPlayer->GetObjectVisibilityContainer().LinkWorldObjectVisibility(creature);
        }

        SpellDamageLogCapture::Receiver = TestedPlayer->GetSession();
    }

    void TearDown() override
    {
        SpellDamageLogCapture::Receiver = nullptr;
        SpellDamageLogCapture::Sent.clear();
        for (TestCreature* creature : { Mob, Pet })
        {
            creature->RemoveAllAuras();
            creature->CleanupCombatState();
            TestedPlayer->GetObjectVisibilityContainer().UnlinkWorldObjectVisibility(creature);
            GetTestMap()->GetObjectsStore().Remove<Creature>(creature->GetGUID());
        }
        TestedPlayer->RemoveAllAuras();
        ObjectAccessor::RemoveObject<Player>(TestedPlayer);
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

    void ExpectSplitFromTestedPlayer(Unit* attacker)
    {
        // The pet takes a part of the damage of the player
        ASSERT_NE(Pet->AddAura(AddSpell(SPELL_SOUL_LINK, SpellInfoBuilder()
            .WithSchoolMask(SPELL_SCHOOL_MASK_SHADOW)
            .WithEffect(0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_SPLIT_DAMAGE_PCT)
            .WithEffectBasePoints(0, 20)
            .WithEffectMiscValue(0, SPELL_SCHOOL_MASK_ALL)), 0x1, TestedPlayer), nullptr);

        DamageInfo damageInfo(attacker, TestedPlayer, 1000, nullptr, SPELL_SCHOOL_MASK_FIRE, DIRECT_DAMAGE);
        Unit::CalcAbsorbResist(damageInfo);

        EXPECT_EQ(damageInfo.GetDamage(), 800u);
        EXPECT_EQ(Pet->GetHealth(), 9800u);
        ASSERT_EQ(SpellDamageLogCapture::Sent.size(), 1u);
        SpellDamageLog const& log = SpellDamageLogCapture::Sent[0];
        EXPECT_EQ(log.Attacker, TestedPlayer->GetGUID());
        EXPECT_EQ(log.Target, Pet->GetGUID());
        EXPECT_EQ(log.SpellId, SPELL_SOUL_LINK);
        EXPECT_EQ(log.Damage, 200u);
        EXPECT_EQ(log.HitInfo, uint32(SPELL_HIT_TYPE_SPLIT));
    }

    // With SPELL_HIT_TYPE_VICTIM_IS_ATTACKER the client logs the target as the attacker, but shows the damage number to
    // the reflecting player
    void ExpectReflectedDamageLog()
    {
        ASSERT_NE(TestedPlayer->AddAura(AddSpell(SPELL_SPELL_REFLECTION, SpellInfoBuilder()
            .WithEffect(0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_REFLECT_SPELLS)
            .WithEffectBasePoints(0, 100)), 0x1, TestedPlayer), nullptr);
        SpellInfo* fireball = AddSpell(SPELL_FIREBALL, SpellInfoBuilder()
            .WithSchoolMask(SPELL_SCHOOL_MASK_FIRE)
            .WithDmgClass(SPELL_DAMAGE_CLASS_MAGIC)
            .WithEffect(0, SPELL_EFFECT_SCHOOL_DAMAGE)
            .WithEffectBasePoints(0, 100)
            .WithEffectImplicitTargets(0, TARGET_UNIT_TARGET_ENEMY));
        fireball->ExplicitTargetMask = TARGET_FLAG_UNIT;
        fireball->AttributesEx2 = SPELL_ATTR2_IGNORE_LINE_OF_SIGHT;
        fireball->AttributesCu = SPELL_ATTR0_CU_NEGATIVE_EFF0;
        fireball->RangeEntry = &Range;

        SpellCastTargets targets;
        targets.SetUnitTarget(TestedPlayer);
        Spell* spell = new Spell(Mob, fireball, TRIGGERED_FULL_MASK);
        ASSERT_EQ(spell->prepare(&targets), SPELL_CAST_OK);
        ASSERT_EQ(spell->GetUniqueTargetInfo()->size(), 1u);
        ASSERT_EQ(spell->GetUniqueTargetInfo()->front().missCondition, SPELL_MISS_REFLECT);
        ASSERT_EQ(spell->GetUniqueTargetInfo()->front().reflectResult, SPELL_MISS_NONE);
        Mob->m_Events.Update(1);

        EXPECT_EQ(TestedPlayer->GetHealth(), 10000u);
        EXPECT_EQ(Mob->GetHealth(), 9900u);
        ASSERT_EQ(SpellDamageLogCapture::Sent.size(), 1u);
        SpellDamageLog const& log = SpellDamageLogCapture::Sent[0];
        EXPECT_EQ(log.Attacker, TestedPlayer->GetGUID());
        EXPECT_EQ(log.Target, Mob->GetGUID());
        EXPECT_EQ(log.Damage, 100u);
        EXPECT_EQ(log.HitInfo, uint32(SPELL_HIT_TYPE_VICTIM_IS_ATTACKER));
    }

    SpellDurationEntry PermanentDuration{};
    SpellRangeEntry Range{};
    std::vector<uint32> RegisteredSpells;
    TestPlayer* TestedPlayer = nullptr;
    TestCreature* Mob = nullptr;
    TestCreature* Pet = nullptr;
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

// The client shows the attacker of a split as the one who passes the damage on
TEST_F(SpellDamageLogTest, SplitDamageComesFromTheVictim)
{
    ExpectSplitFromTestedPlayer(Mob);
}

TEST_F(SpellDamageLogTest, SplitDamageWithoutAnAttackerIsLogged)
{
    ExpectSplitFromTestedPlayer(nullptr);
}

TEST_F(SpellDamageLogTest, ReflectedDamageIsLoggedOnce)
{
    ExpectReflectedDamageLog();
}

TEST_F(SpellDamageLogTest, ReflectingPlayerWhoCannotSeeTheCasterGetsTheLog)
{
    TestedPlayer->GetObjectVisibilityContainer().UnlinkWorldObjectVisibility(Mob);
    ExpectReflectedDamageLog();
}
