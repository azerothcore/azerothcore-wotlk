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
#include "DBCStores.h"
#include "MotionMaster.h"
#include "MovementGenerator.h"
#include "Opcodes.h"
#include "ScriptDefines/ServerScript.h"
#include "SpellAuraEffects.h"
#include "SpellAuras.h"
#include "SpellInfoTestHelper.h"
#include "SpellMgr.h"
#include "WorldPacket.h"
#include "IntegrationTestFixture.h"
#include "gtest/gtest.h"
#include <algorithm>
#include <vector>

/*
 * SMSG_SPELLBREAKLOG: client reads packed victim guid, packed caster guid, uint32 breaking spell id (0 for melee),
 * uint8 unused (0), uint32 count, then per broken aura uint32 spell id + uint8 harmful (1 = DEBUFF, 0 = BUFF).
 */

namespace
{
    constexpr uint32 POLYMORPH_SPELL_ID    = 118;
    constexpr uint32 FIREBALL_SPELL_ID     = 133;
    constexpr uint32 FEAR_SPELL_ID         = 5782;
    constexpr uint32 BUFF_BREAK_SPELL_ID   = 1243;
    constexpr uint32 DIRECT_BREAK_SPELL_ID = 48770;
    constexpr uint32 MOVE_BREAK_SPELL_ID   = 430;
    constexpr uint32 DRAIN_MANA_SPELL_ID   = 5138;
    constexpr uint32 NO_BREAK_DMG_SPELL_ID = 20001;
    constexpr uint32 ARENA_PREP_SPELL_ID   = 32727;
    constexpr uint32 TEST_MODEL_ID         = 99602;

    struct BrokenAuraEntry
    {
        uint32 SpellId = 0;
        uint8 Harmful = 0;
    };

    struct BreakLog
    {
        ObjectGuid Victim;
        ObjectGuid Caster;
        uint32 BreakingSpellId = 0;
        uint8 Unused = 0xFF;
        std::vector<BrokenAuraEntry> Auras;
        bool ReadToEnd = false;
    };

    class SpellBreakLogCapture : public ServerScript
    {
    public:
        SpellBreakLogCapture() : ServerScript("SpellBreakLogCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

        void OnPacketSent(WorldSession* /*session*/, WorldPacket const& packet) override
        {
            if (Capturing && packet.GetOpcode() == SMSG_SPELLBREAKLOG)
                Sent.push_back(packet);
        }

        static void EnsureRegistered()
        {
            if (!Instance)
                Instance = new SpellBreakLogCapture();
        }

        inline static SpellBreakLogCapture* Instance = nullptr;
        inline static bool Capturing = false;
        inline static std::vector<WorldPacket> Sent;
    };

    BreakLog ReadBreakLog(WorldPacket packet)
    {
        BreakLog log;
        packet >> log.Victim.ReadAsPacked();
        packet >> log.Caster.ReadAsPacked();
        packet >> log.BreakingSpellId;
        packet >> log.Unused;
        uint32 count = packet.read<uint32>();
        for (uint32 i = 0; i < count; ++i)
        {
            BrokenAuraEntry entry;
            packet >> entry.SpellId;
            packet >> entry.Harmful;
            log.Auras.push_back(entry);
        }

        log.ReadToEnd = packet.rpos() == packet.size();
        return log;
    }

    class SpellBreakLogTest : public IntegrationTestFixture
    {
    protected:
        // Fear movement reads the target's collision height and falls back to idle movement when it ends
        static void SetUpTestSuite()
        {
            if (!sMovementGeneratorRegistry->HasItem(IDLE_MOTION_TYPE))
                (new IdleMovementFactory())->RegisterSelf();

            auto* modelData = new CreatureModelDataEntry{};
            modelData->Id = TEST_MODEL_ID;
            modelData->Scale = 1.0f;
            modelData->CollisionWidth = 1.0f;
            modelData->CollisionHeight = 2.0f;
            sCreatureModelDataStore.SetEntry(TEST_MODEL_ID, modelData);

            auto* displayInfo = new CreatureDisplayInfoEntry{};
            displayInfo->Displayid = TEST_MODEL_ID;
            displayInfo->ModelId = TEST_MODEL_ID;
            displayInfo->scale = 1.0f;
            sCreatureDisplayInfoStore.SetEntry(TEST_MODEL_ID, displayInfo);
        }

        static void TearDownTestSuite()
        {
            sCreatureDisplayInfoStore.SetEntry(TEST_MODEL_ID, nullptr);
            sCreatureModelDataStore.SetEntry(TEST_MODEL_ID, nullptr);
        }

        void SetUp() override
        {
            IntegrationTestFixture::SetUp();
            SpellBreakLogCapture::EnsureRegistered();

            _polymorphInfo = BuildInterruptAura(POLYMORPH_SPELL_ID, AURA_INTERRUPT_FLAG_TAKE_DAMAGE, true);
            _buffBreakInfo = BuildInterruptAura(BUFF_BREAK_SPELL_ID, AURA_INTERRUPT_FLAG_TAKE_DAMAGE, false);
            _directBreakInfo = BuildInterruptAura(DIRECT_BREAK_SPELL_ID, AURA_INTERRUPT_FLAG_DIRECT_DAMAGE, true);
            _moveBreakInfo = BuildInterruptAura(MOVE_BREAK_SPELL_ID, AURA_INTERRUPT_FLAG_MOVE, false);

            _fireballInfo = SpellInfoBuilder()
                .WithId(FIREBALL_SPELL_ID)
                .WithSchoolMask(SPELL_SCHOOL_MASK_FIRE)
                .WithDmgClass(SPELL_DAMAGE_CLASS_MAGIC)
                .WithEffect(EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE)
                .BuildUnique();

            _noBreakDmgInfo = SpellInfoBuilder()
                .WithId(NO_BREAK_DMG_SPELL_ID)
                .WithSchoolMask(SPELL_SCHOOL_MASK_SHADOW)
                .WithDmgClass(SPELL_DAMAGE_CLASS_MAGIC)
                .WithEffect(EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE)
                .BuildUnique();
            _noBreakDmgInfo->AttributesEx4 |= SPELL_ATTR4_DAMAGE_DOESNT_BREAK_AURAS;

            _fearInfo = SpellInfoBuilder()
                .WithId(FEAR_SPELL_ID)
                .WithSchoolMask(SPELL_SCHOOL_MASK_SHADOW)
                .WithDmgClass(SPELL_DAMAGE_CLASS_MAGIC)
                .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_MOD_FEAR)
                .BuildUnique();
            _fearInfo->AttributesCu |= SPELL_ATTR0_CU_NEGATIVE_EFF0;

            _drainManaInfo = SpellInfoBuilder()
                .WithId(DRAIN_MANA_SPELL_ID)
                .WithSchoolMask(SPELL_SCHOOL_MASK_SHADOW)
                .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_PERIODIC_MANA_LEECH)
                .WithEffectMiscValue(EFFECT_0, POWER_MANA)
                .WithEffectBasePoints(EFFECT_0, 50)
                .BuildUnique();
            _drainManaInfo->AttributesCu |= SPELL_ATTR0_CU_NEGATIVE_EFF0;

            _arenaPrepInfo = SpellInfoBuilder()
                .WithId(ARENA_PREP_SPELL_ID)
                .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_ARENA_PREPARATION)
                .BuildUnique();
            _arenaPrepInfo->AuraInterruptFlags = AURA_INTERRUPT_FLAG_TAKE_DAMAGE;

            SpellBreakLogCapture::Sent.clear();
            SpellBreakLogCapture::Capturing = true;
        }

        void TearDown() override
        {
            SpellBreakLogCapture::Capturing = false;
            SpellBreakLogCapture::Sent.clear();

            for (TestCreature* creature : _creatures)
            {
                creature->RemoveAllAuras();
                creature->GetObjectVisibilityContainer().CleanVisibilityReferences();
                GetTestMap()->GetObjectsStore().Remove<Creature>(creature->GetGUID());
            }

            _creatures.clear();
            IntegrationTestFixture::TearDown();
        }

        static std::unique_ptr<SpellInfo> BuildInterruptAura(uint32 spellId, uint32 interruptFlags, bool negative)
        {
            std::unique_ptr<SpellInfo> info = SpellInfoBuilder()
                .WithId(spellId)
                .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_DUMMY)
                .BuildUnique();
            info->AuraInterruptFlags = interruptFlags;
            if (negative)
                info->AttributesCu |= SPELL_ATTR0_CU_NEGATIVE_EFF0;

            return info;
        }

        TestCreature* CreateHostileCreature(ObjectGuid::LowType guidLow, TestPlayer* observer = nullptr)
        {
            TestCreature* creature = CreateTestCreature(guidLow, 6, TEST_FACTION_HOSTILE_TO_ALL);
            creature->SetMaxHealth(5000);
            creature->SetHealth(5000);
            creature->SetDisplayId(TEST_MODEL_ID);
            creature->SetNativeDisplayId(TEST_MODEL_ID);
            GetTestMap()->GetObjectsStore().Insert<Creature>(creature->GetGUID(), creature);
            if (observer)
                observer->GetObjectVisibilityContainer().LinkWorldObjectVisibility(creature);

            _creatures.push_back(creature);
            return creature;
        }

        TestPlayer* CreatePlayer(ObjectGuid::LowType guidLow, std::string const& name)
        {
            TestPlayer* player = CreateTestPlayer(guidLow, name);
            player->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
            player->SetMaxHealth(5000);
            player->SetHealth(5000);
            player->SetDisplayId(TEST_MODEL_ID);
            player->SetNativeDisplayId(TEST_MODEL_ID);
            return player;
        }

        std::unique_ptr<SpellInfo> _polymorphInfo;
        std::unique_ptr<SpellInfo> _buffBreakInfo;
        std::unique_ptr<SpellInfo> _directBreakInfo;
        std::unique_ptr<SpellInfo> _moveBreakInfo;
        std::unique_ptr<SpellInfo> _fireballInfo;
        std::unique_ptr<SpellInfo> _noBreakDmgInfo;
        std::unique_ptr<SpellInfo> _fearInfo;
        std::unique_ptr<SpellInfo> _drainManaInfo;
        std::unique_ptr<SpellInfo> _arenaPrepInfo;
        std::vector<TestCreature*> _creatures;
    };
}

// cppcheck-suppress syntaxError
TEST_F(SpellBreakLogTest, SpellDamageBreaksDebuff)
{
    TestPlayer* mage = CreatePlayer(9501, "Breakmage");
    TestCreature* target = CreateHostileCreature(9502, mage);
    mage->AddAura(_polymorphInfo.get(), 1, target);
    ASSERT_TRUE(target->HasAura(POLYMORPH_SPELL_ID));

    Unit::DealDamage(mage, target, 100, nullptr, SPELL_DIRECT_DAMAGE, SPELL_SCHOOL_MASK_FIRE, _fireballInfo.get());

    EXPECT_FALSE(target->HasAura(POLYMORPH_SPELL_ID));
    ASSERT_EQ(SpellBreakLogCapture::Sent.size(), 1u);

    BreakLog log = ReadBreakLog(SpellBreakLogCapture::Sent.front());
    EXPECT_EQ(log.Victim, target->GetGUID());
    EXPECT_EQ(log.Caster, mage->GetGUID());
    EXPECT_EQ(log.BreakingSpellId, FIREBALL_SPELL_ID);
    EXPECT_EQ(int(log.Unused), 0);
    ASSERT_EQ(log.Auras.size(), 1u);
    EXPECT_EQ(log.Auras[0].SpellId, POLYMORPH_SPELL_ID);
    EXPECT_EQ(int(log.Auras[0].Harmful), 1);
    EXPECT_TRUE(log.ReadToEnd);
}

TEST_F(SpellBreakLogTest, MeleeDamageBreaksDebuffWithZeroSpellId)
{
    TestPlayer* attacker = CreatePlayer(9503, "Breakmelee");
    TestCreature* target = CreateHostileCreature(9504, attacker);
    attacker->AddAura(_polymorphInfo.get(), 1, target);
    ASSERT_TRUE(target->HasAura(POLYMORPH_SPELL_ID));

    Unit::DealDamage(attacker, target, 50, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr);

    EXPECT_FALSE(target->HasAura(POLYMORPH_SPELL_ID));
    ASSERT_EQ(SpellBreakLogCapture::Sent.size(), 1u);

    BreakLog log = ReadBreakLog(SpellBreakLogCapture::Sent.front());
    EXPECT_EQ(log.Victim, target->GetGUID());
    EXPECT_EQ(log.Caster, attacker->GetGUID());
    EXPECT_EQ(log.BreakingSpellId, 0u);
    EXPECT_EQ(int(log.Unused), 0);
    ASSERT_EQ(log.Auras.size(), 1u);
    EXPECT_EQ(log.Auras[0].SpellId, POLYMORPH_SPELL_ID);
    EXPECT_EQ(int(log.Auras[0].Harmful), 1);
    EXPECT_TRUE(log.ReadToEnd);
}

TEST_F(SpellBreakLogTest, MultipleAurasBrokenInSinglePacket)
{
    TestPlayer* attacker = CreatePlayer(9505, "Breakmulti");
    TestCreature* target = CreateHostileCreature(9506, attacker);
    attacker->AddAura(_polymorphInfo.get(), 1, target);
    target->AddAura(_buffBreakInfo.get(), 1, target);
    ASSERT_TRUE(target->HasAura(POLYMORPH_SPELL_ID));
    ASSERT_TRUE(target->HasAura(BUFF_BREAK_SPELL_ID));

    Unit::DealDamage(attacker, target, 100, nullptr, SPELL_DIRECT_DAMAGE, SPELL_SCHOOL_MASK_FIRE, _fireballInfo.get());

    EXPECT_FALSE(target->HasAura(POLYMORPH_SPELL_ID));
    EXPECT_FALSE(target->HasAura(BUFF_BREAK_SPELL_ID));
    ASSERT_EQ(SpellBreakLogCapture::Sent.size(), 1u);

    BreakLog log = ReadBreakLog(SpellBreakLogCapture::Sent.front());
    EXPECT_EQ(log.Victim, target->GetGUID());
    EXPECT_EQ(log.Caster, attacker->GetGUID());
    EXPECT_EQ(log.BreakingSpellId, FIREBALL_SPELL_ID);
    ASSERT_EQ(log.Auras.size(), 2u);
    EXPECT_TRUE(log.ReadToEnd);

    auto findAura = [&](uint32 spellId)
    {
        return std::find_if(log.Auras.begin(), log.Auras.end(),
            [spellId](BrokenAuraEntry const& e) { return e.SpellId == spellId; });
    };

    auto polyIt = findAura(POLYMORPH_SPELL_ID);
    auto buffIt = findAura(BUFF_BREAK_SPELL_ID);
    ASSERT_NE(polyIt, log.Auras.end());
    ASSERT_NE(buffIt, log.Auras.end());
    EXPECT_EQ(int(polyIt->Harmful), 1);
    EXPECT_EQ(int(buffIt->Harmful), 0);
}

TEST_F(SpellBreakLogTest, DirectDamageInterruptFlagSendsBreakLog)
{
    TestPlayer* attacker = CreatePlayer(9507, "Breakdirect");
    TestCreature* target = CreateHostileCreature(9508, attacker);
    attacker->AddAura(_directBreakInfo.get(), 1, target);
    ASSERT_TRUE(target->HasAura(DIRECT_BREAK_SPELL_ID));

    Unit::DealDamage(attacker, target, 50, nullptr, SPELL_DIRECT_DAMAGE, SPELL_SCHOOL_MASK_FIRE, _fireballInfo.get());

    EXPECT_FALSE(target->HasAura(DIRECT_BREAK_SPELL_ID));
    ASSERT_EQ(SpellBreakLogCapture::Sent.size(), 1u);

    BreakLog log = ReadBreakLog(SpellBreakLogCapture::Sent.front());
    EXPECT_EQ(log.Victim, target->GetGUID());
    EXPECT_EQ(log.Caster, attacker->GetGUID());
    EXPECT_EQ(log.BreakingSpellId, FIREBALL_SPELL_ID);
    ASSERT_EQ(log.Auras.size(), 1u);
    EXPECT_EQ(log.Auras[0].SpellId, DIRECT_BREAK_SPELL_ID);
    EXPECT_EQ(int(log.Auras[0].Harmful), 1);
    EXPECT_TRUE(log.ReadToEnd);
}

TEST_F(SpellBreakLogTest, DamageDoesntBreakAurasSendsNothing)
{
    TestPlayer* attacker = CreatePlayer(9509, "Breaknobreak");
    TestCreature* target = CreateHostileCreature(9510, attacker);
    attacker->AddAura(_polymorphInfo.get(), 1, target);
    ASSERT_TRUE(target->HasAura(POLYMORPH_SPELL_ID));

    Unit::DealDamage(attacker, target, 100, nullptr, SPELL_DIRECT_DAMAGE, SPELL_SCHOOL_MASK_SHADOW,
                     _noBreakDmgInfo.get());

    EXPECT_TRUE(target->HasAura(POLYMORPH_SPELL_ID));
    EXPECT_TRUE(SpellBreakLogCapture::Sent.empty());
}

TEST_F(SpellBreakLogTest, BreakableCCAuraProcSendsBreakLogOnlyWhenBroken)
{
    TestPlayer* attacker = CreatePlayer(9511, "Breakfear");
    TestCreature* target = CreateHostileCreature(9512, attacker);
    Aura* fear = attacker->AddAura(_fearInfo.get(), 1, target);
    ASSERT_NE(fear, nullptr);
    AuraApplication* aurApp = fear->GetApplicationOfTarget(target->GetGUID());
    ASSERT_NE(aurApp, nullptr);
    AuraEffect* aurEff = fear->GetEffect(EFFECT_0);
    ASSERT_NE(aurEff, nullptr);
    aurEff->SetAmount(500);

    // Below threshold: reduces remaining amount, aura stays, no SMSG_SPELLBREAKLOG
    DamageInfo smallDmg(attacker, target, 200, _fireballInfo.get(), SPELL_SCHOOL_MASK_FIRE, SPELL_DIRECT_DAMAGE);
    ProcEventInfo smallEvent(attacker, target, target, PROC_FLAG_TAKEN_SPELL_MAGIC_DMG_CLASS_NEG,
        PROC_SPELL_TYPE_DAMAGE, PROC_SPELL_PHASE_HIT, PROC_HIT_NORMAL, nullptr, &smallDmg, nullptr);
    aurEff->HandleBreakableCCAuraProc(aurApp, smallEvent);

    EXPECT_TRUE(target->HasAura(FEAR_SPELL_ID));
    EXPECT_TRUE(SpellBreakLogCapture::Sent.empty());

    // Exceeds remaining 300: breaks aura and sends SMSG_SPELLBREAKLOG
    DamageInfo breakDmg(attacker, target, 400, _fireballInfo.get(), SPELL_SCHOOL_MASK_FIRE, SPELL_DIRECT_DAMAGE);
    ProcEventInfo breakEvent(attacker, target, target, PROC_FLAG_TAKEN_SPELL_MAGIC_DMG_CLASS_NEG,
        PROC_SPELL_TYPE_DAMAGE, PROC_SPELL_PHASE_HIT, PROC_HIT_NORMAL, nullptr, &breakDmg, nullptr);
    aurEff->HandleBreakableCCAuraProc(aurApp, breakEvent);

    EXPECT_FALSE(target->HasAura(FEAR_SPELL_ID));
    ASSERT_EQ(SpellBreakLogCapture::Sent.size(), 1u);

    BreakLog log = ReadBreakLog(SpellBreakLogCapture::Sent.front());
    EXPECT_EQ(log.Victim, target->GetGUID());
    EXPECT_EQ(log.Caster, attacker->GetGUID());
    EXPECT_EQ(log.BreakingSpellId, FIREBALL_SPELL_ID);
    ASSERT_EQ(log.Auras.size(), 1u);
    EXPECT_EQ(log.Auras[0].SpellId, FEAR_SPELL_ID);
    EXPECT_EQ(int(log.Auras[0].Harmful), 1);
    EXPECT_TRUE(log.ReadToEnd);
}

TEST_F(SpellBreakLogTest, NonDamageInterruptDoesNotSendBreakLog)
{
    TestPlayer* player = CreatePlayer(9513, "Breakmove");
    player->AddAura(_moveBreakInfo.get(), 1, player);
    ASSERT_TRUE(player->HasAura(MOVE_BREAK_SPELL_ID));

    player->RemoveAurasWithInterruptFlags(AURA_INTERRUPT_FLAG_MOVE);

    EXPECT_FALSE(player->HasAura(MOVE_BREAK_SPELL_ID));
    EXPECT_TRUE(SpellBreakLogCapture::Sent.empty());
}

TEST_F(SpellBreakLogTest, BreakableCCAuraProcMeleeBreaksWithZeroSpellId)
{
    TestPlayer* attacker = CreatePlayer(9514, "Breakfearmelee");
    TestCreature* target = CreateHostileCreature(9515, attacker);
    Aura* fear = attacker->AddAura(_fearInfo.get(), 1, target);
    ASSERT_NE(fear, nullptr);
    AuraApplication* aurApp = fear->GetApplicationOfTarget(target->GetGUID());
    ASSERT_NE(aurApp, nullptr);
    AuraEffect* aurEff = fear->GetEffect(EFFECT_0);
    ASSERT_NE(aurEff, nullptr);
    aurEff->SetAmount(100);

    DamageInfo meleeDmg(attacker, target, 150, nullptr, SPELL_SCHOOL_MASK_NORMAL, DIRECT_DAMAGE);
    ProcEventInfo meleeEvent(attacker, target, target, PROC_FLAG_TAKEN_MELEE_AUTO_ATTACK,
        PROC_SPELL_TYPE_DAMAGE, PROC_SPELL_PHASE_HIT, PROC_HIT_NORMAL, nullptr, &meleeDmg, nullptr);
    aurEff->HandleBreakableCCAuraProc(aurApp, meleeEvent);

    EXPECT_FALSE(target->HasAura(FEAR_SPELL_ID));
    ASSERT_EQ(SpellBreakLogCapture::Sent.size(), 1u);

    BreakLog log = ReadBreakLog(SpellBreakLogCapture::Sent.front());
    EXPECT_EQ(log.Victim, target->GetGUID());
    EXPECT_EQ(log.Caster, attacker->GetGUID());
    EXPECT_EQ(log.BreakingSpellId, 0u);
    ASSERT_EQ(log.Auras.size(), 1u);
    EXPECT_EQ(log.Auras[0].SpellId, FEAR_SPELL_ID);
    EXPECT_EQ(int(log.Auras[0].Harmful), 1);
    EXPECT_TRUE(log.ReadToEnd);
}

TEST_F(SpellBreakLogTest, PowerLeechTickBreaksTakeDamageAuraWithCasterAndSpell)
{
    TestPlayer* warlock = CreatePlayer(9516, "Breaklock");
    TestCreature* target = CreateHostileCreature(9517, warlock);
    target->setPowerType(POWER_MANA);
    target->SetMaxPower(POWER_MANA, 1000);
    target->SetPower(POWER_MANA, 1000);
    warlock->AddAura(_polymorphInfo.get(), 1, target);
    ASSERT_TRUE(target->HasAura(POLYMORPH_SPELL_ID));

    Aura* drainAura = warlock->AddAura(_drainManaInfo.get(), 1, target);
    ASSERT_NE(drainAura, nullptr);
    AuraEffect const* drainEff = drainAura->GetEffect(EFFECT_0);
    ASSERT_NE(drainEff, nullptr);

    drainEff->HandlePeriodicManaLeechAuraTick(target, warlock);

    EXPECT_FALSE(target->HasAura(POLYMORPH_SPELL_ID));
    ASSERT_EQ(SpellBreakLogCapture::Sent.size(), 1u);

    BreakLog log = ReadBreakLog(SpellBreakLogCapture::Sent.front());
    EXPECT_EQ(log.Victim, target->GetGUID());
    EXPECT_EQ(log.Caster, warlock->GetGUID());
    EXPECT_EQ(log.BreakingSpellId, DRAIN_MANA_SPELL_ID);
    ASSERT_EQ(log.Auras.size(), 1u);
    EXPECT_EQ(log.Auras[0].SpellId, POLYMORPH_SPELL_ID);
    EXPECT_EQ(int(log.Auras[0].Harmful), 1);
    EXPECT_TRUE(log.ReadToEnd);
}

TEST_F(SpellBreakLogTest, UnremovedArenaPreparationAuraDoesNotSendBreakLog)
{
    TestPlayer* player = CreatePlayer(9518, "Breakarena");
    Aura* arenaPrepAura = player->AddAura(_arenaPrepInfo.get(), 1, player);
    ASSERT_NE(arenaPrepAura, nullptr);
    ASSERT_TRUE(player->HasAura(ARENA_PREP_SPELL_ID));

    Unit::DealDamage(player, player, 10, nullptr, SPELL_DIRECT_DAMAGE, SPELL_SCHOOL_MASK_FIRE, _fireballInfo.get());

    EXPECT_TRUE(player->HasAura(ARENA_PREP_SPELL_ID));
    EXPECT_TRUE(SpellBreakLogCapture::Sent.empty());

    arenaPrepAura->Remove();
}
