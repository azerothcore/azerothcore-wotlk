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
#include "ByteBuffer.h"
#include "DBCStores.h"
#include "GameTime.h"
#include "MotionMaster.h"
#include "MovementGenerator.h"
#include "Opcodes.h"
#include "ScriptDefines/ServerScript.h"
#include "Spell.h"
#include "SpellAuraDefines.h"
#include "SpellAuras.h"
#include "WorldPacket.h"
#include "IntegrationTestFixture.h"
#include "SpellInfoTestHelper.h"
#include "gtest/gtest.h"
#include <memory>
#include <vector>

namespace
{
    constexpr uint32 TEST_MODEL_ID          = 99801;
    constexpr uint32 SINGLE_AREA_GROUP_ID   = 9901;
    constexpr uint32 MULTI_AREA_GROUP_ID    = 9902;
    constexpr uint32 CHAIN_HEAD_GROUP_ID    = 9903;
    constexpr uint32 CHAIN_TAIL_GROUP_ID    = 9904;
    constexpr uint32 AREA_REQUIRED_ID       = 3811;
    constexpr uint32 AREA_SECOND_ID         = 3812;
    constexpr uint32 AREA_OTHER_ID          = 9910;
    constexpr uint32 AREA_NON_FLYABLE_ID    = 9911;
    constexpr uint32 AREA_NO_FLY_ZONE_ID    = 9912;

    struct CapturedCastFailed
    {
        uint16 Opcode = 0;
        uint8 CastCount = 0;
        uint32 SpellId = 0;
        uint8 Reason = 0;
        std::vector<uint32> Args;
        bool ReadToEnd = false;
    };

    CapturedCastFailed ReadCastFailed(WorldPacket packet)
    {
        CapturedCastFailed out;
        out.Opcode = packet.GetOpcode();
        packet >> out.CastCount;
        packet >> out.SpellId;
        packet >> out.Reason;
        while (packet.size() - packet.rpos() >= sizeof(uint32))
            out.Args.push_back(packet.read<uint32>());

        out.ReadToEnd = packet.rpos() == packet.size();
        return out;
    }

    class ParityCastFailCapture : public ServerScript
    {
    public:
        ParityCastFailCapture() : ServerScript("ParityCastFailCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

        void OnPacketSent(WorldSession* /*session*/, WorldPacket const& packet) override
        {
            if (Capturing && (packet.GetOpcode() == SMSG_CAST_FAILED || packet.GetOpcode() == SMSG_PET_CAST_FAILED))
                Sent.push_back(ReadCastFailed(packet));
        }

        static void EnsureRegistered()
        {
            if (!Instance)
                Instance = new ParityCastFailCapture();
        }

        inline static ParityCastFailCapture* Instance = nullptr;
        inline static bool Capturing = false;
        inline static std::vector<CapturedCastFailed> Sent;
    };

    class SpellClientParityTest : public IntegrationTestFixture
    {
    protected:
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
            GameTime::UpdateGameTimers();
            ParityCastFailCapture::EnsureRegistered();
            ParityCastFailCapture::Sent.clear();
            ParityCastFailCapture::Capturing = false;

            auto* singleAreaGroup = new AreaGroupEntry{};
            singleAreaGroup->AreaGroupId = SINGLE_AREA_GROUP_ID;
            singleAreaGroup->AreaId[0] = AREA_REQUIRED_ID;
            sAreaGroupStore.SetEntry(SINGLE_AREA_GROUP_ID, singleAreaGroup);

            auto* multiAreaGroup = new AreaGroupEntry{};
            multiAreaGroup->AreaGroupId = MULTI_AREA_GROUP_ID;
            multiAreaGroup->AreaId[0] = AREA_REQUIRED_ID;
            multiAreaGroup->AreaId[1] = AREA_SECOND_ID;
            sAreaGroupStore.SetEntry(MULTI_AREA_GROUP_ID, multiAreaGroup);

            auto* chainTailGroup = new AreaGroupEntry{};
            chainTailGroup->AreaGroupId = CHAIN_TAIL_GROUP_ID;
            chainTailGroup->AreaId[0] = AREA_SECOND_ID;
            sAreaGroupStore.SetEntry(CHAIN_TAIL_GROUP_ID, chainTailGroup);

            auto* chainHeadGroup = new AreaGroupEntry{};
            chainHeadGroup->AreaGroupId = CHAIN_HEAD_GROUP_ID;
            chainHeadGroup->AreaId[0] = AREA_REQUIRED_ID;
            chainHeadGroup->nextGroup = CHAIN_TAIL_GROUP_ID;
            sAreaGroupStore.SetEntry(CHAIN_HEAD_GROUP_ID, chainHeadGroup);

            auto* nonFlyableArea = new AreaTableEntry{};
            nonFlyableArea->ID = AREA_NON_FLYABLE_ID;
            nonFlyableArea->flags = 0;
            sAreaTableStore.SetEntry(AREA_NON_FLYABLE_ID, nonFlyableArea);

            auto* noFlyZoneArea = new AreaTableEntry{};
            noFlyZoneArea->ID = AREA_NO_FLY_ZONE_ID;
            noFlyZoneArea->flags = AREA_FLAG_OUTLAND | AREA_FLAG_NO_FLY_ZONE;
            sAreaTableStore.SetEntry(AREA_NO_FLY_ZONE_ID, noFlyZoneArea);
        }

        void TearDown() override
        {
            ParityCastFailCapture::Capturing = false;
            ParityCastFailCapture::Sent.clear();

            sAreaGroupStore.SetEntry(SINGLE_AREA_GROUP_ID, nullptr);
            sAreaGroupStore.SetEntry(MULTI_AREA_GROUP_ID, nullptr);
            sAreaGroupStore.SetEntry(CHAIN_HEAD_GROUP_ID, nullptr);
            sAreaGroupStore.SetEntry(CHAIN_TAIL_GROUP_ID, nullptr);
            sAreaTableStore.SetEntry(AREA_NON_FLYABLE_ID, nullptr);
            sAreaTableStore.SetEntry(AREA_NO_FLY_ZONE_ID, nullptr);

            IntegrationTestFixture::TearDown();
        }

        static uint8 ReadAuraUpdateCount(AuraApplication const* app)
        {
            ByteBuffer data;
            app->BuildUpdatePacket(data, false);
            data.read_skip<uint8>();  // slot
            data.read_skip<uint32>(); // spell id
            data.read_skip<uint8>();  // flags
            data.read_skip<uint8>();  // level
            return data.read<uint8>();
        }

        TestPlayer* MakeConfiguredPlayer(ObjectGuid::LowType guidLow, std::string const& name, Classes cls)
        {
            TestPlayer* player = CreateTestPlayer(guidLow, name);
            player->SetByteValue(UNIT_FIELD_BYTES_0, 1, cls);
            player->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
            player->SetLevel(80);
            player->SetMaxHealth(5000);
            player->SetHealth(5000);
            player->SetDisplayId(TEST_MODEL_ID);
            player->SetNativeDisplayId(TEST_MODEL_ID);
            return player;
        }

        TestCreature* MakeEnemyCreature(ObjectGuid::LowType guidLow)
        {
            TestCreature* enemy = CreateTestCreature(guidLow, guidLow, TEST_FACTION_HOSTILE_TO_ALL);
            enemy->SetDisplayId(TEST_MODEL_ID);
            enemy->SetNativeDisplayId(TEST_MODEL_ID);
            return enemy;
        }

        static std::unique_ptr<SpellInfo> BuildCcAura(uint32 id, AuraType type, Mechanics mechanic)
        {
            std::unique_ptr<SpellInfo> info = SpellInfoBuilder()
                .WithId(id)
                .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, type)
                .BuildUnique();
            info->SchoolMask = SPELL_SCHOOL_MASK_NORMAL;
            info->Mechanic = mechanic;
            info->AttributesCu |= SPELL_ATTR0_CU_NEGATIVE_EFF0;
            return info;
        }
    };
}

// cppcheck-suppress syntaxError
TEST_F(SpellClientParityTest, AuraUpdateSendsChargesWhenStackAmountIsOne)
{
    TestPlayer* player = MakeConfiguredPlayer(9801, "Cinderdk", CLASS_DEATH_KNIGHT);

    // Matches Cinderglacier (53386): StackAmount 1, ProcCharges 2
    std::unique_ptr<SpellInfo> cinder = SpellInfoBuilder()
        .WithId(90811)
        .WithProcCharges(2)
        .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_DUMMY)
        .BuildUnique();
    cinder->StackAmount = 1;

    Aura* cinderAura = player->AddAura(cinder.get(), 1, player);
    ASSERT_NE(cinderAura, nullptr);
    AuraApplication* cinderApp = cinderAura->GetApplicationOfTarget(player->GetGUID());
    ASSERT_NE(cinderApp, nullptr);

    EXPECT_EQ(ReadAuraUpdateCount(cinderApp), 2u);
    cinderAura->ModCharges(-1);
    EXPECT_EQ(ReadAuraUpdateCount(cinderApp), 1u);

    // Stacking auras with charges (like Rushed Assault 50262: StackAmount 3, ProcCharges 3) still send stack amount
    std::unique_ptr<SpellInfo> stacking = SpellInfoBuilder()
        .WithId(90812)
        .WithProcCharges(3)
        .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_DUMMY)
        .BuildUnique();
    stacking->StackAmount = 3;

    Aura* stackingAura = player->AddAura(stacking.get(), 1, player);
    ASSERT_NE(stackingAura, nullptr);
    AuraApplication* stackingApp = stackingAura->GetApplicationOfTarget(player->GetGUID());
    ASSERT_NE(stackingApp, nullptr);

    EXPECT_EQ(ReadAuraUpdateCount(stackingApp), 1u);
    stackingAura->ModStackAmount(1);
    EXPECT_EQ(ReadAuraUpdateCount(stackingApp), 2u);

    player->RemoveAllAuras();
}

TEST_F(SpellClientParityTest, WarriorMissingComboPointReturnsCasterAuraState)
{
    TestPlayer* warrior = MakeConfiguredPlayer(9802, "Overwarr", CLASS_WARRIOR);
    TestPlayer* rogue = MakeConfiguredPlayer(9803, "Finrogue", CLASS_ROGUE);
    TestCreature* enemy = MakeEnemyCreature(9804);

    std::unique_ptr<SpellInfo> targetedFinisher = SpellInfoBuilder()
        .WithId(90821)
        .WithAttributesEx(SPELL_ATTR1_FINISHING_MOVE_DAMAGE)
        .WithEffect(EFFECT_0, SPELL_EFFECT_DUMMY)
        .BuildUnique();
    targetedFinisher->Effects[EFFECT_0].TargetA = SpellImplicitTargetInfo(TARGET_UNIT_TARGET_ENEMY);
    targetedFinisher->ExplicitTargetMask = TARGET_FLAG_UNIT_ENEMY;

    SpellCastTargets targets;
    targets.SetUnitTarget(enemy);

    Spell warriorSpell(warrior, targetedFinisher.get(), TRIGGERED_NONE);
    warriorSpell.m_targets = targets;
    EXPECT_EQ(warriorSpell.CheckCast(true), SPELL_FAILED_CASTER_AURASTATE);

    Spell rogueSpell(rogue, targetedFinisher.get(), TRIGGERED_NONE);
    rogueSpell.m_targets = targets;
    EXPECT_EQ(rogueSpell.CheckCast(true), SPELL_FAILED_NO_COMBO_POINTS);

    // Once the warrior has a combo point on the target, the cast passes
    warrior->AddComboPoints(enemy, 1);
    {
        Spell readySpell(warrior, targetedFinisher.get(), TRIGGERED_NONE);
        readySpell.m_targets = targets;
        EXPECT_EQ(readySpell.CheckCast(true), SPELL_CAST_OK);
    }
    warrior->ClearComboPoints();

    // Non-explicit-target finishing move follows the same class split
    std::unique_ptr<SpellInfo> selfFinisher = SpellInfoBuilder()
        .WithId(90822)
        .WithAttributesEx(SPELL_ATTR1_FINISHING_MOVE_DURATION)
        .WithEffect(EFFECT_0, SPELL_EFFECT_DUMMY)
        .BuildUnique();

    Spell warriorSelfSpell(warrior, selfFinisher.get(), TRIGGERED_NONE);
    EXPECT_EQ(warriorSelfSpell.CheckCast(true), SPELL_FAILED_CASTER_AURASTATE);

    Spell rogueSelfSpell(rogue, selfFinisher.get(), TRIGGERED_NONE);
    EXPECT_EQ(rogueSelfSpell.CheckCast(true), SPELL_FAILED_NO_COMBO_POINTS);
}

TEST_F(SpellClientParityTest, SingleAreaGroupFailureSendsRequiresAreaWithAreaId)
{
    TestPlayer* player = MakeConfiguredPlayer(9805, "Areacast", CLASS_PRIEST);

    std::unique_ptr<SpellInfo> singleAreaSpell = SpellInfoBuilder()
        .WithId(90831)
        .WithEffect(EFFECT_0, SPELL_EFFECT_DUMMY)
        .BuildUnique();
    singleAreaSpell->AreaGroupId = SINGLE_AREA_GROUP_ID;

    std::unique_ptr<SpellInfo> multiAreaSpell = SpellInfoBuilder()
        .WithId(90832)
        .WithEffect(EFFECT_0, SPELL_EFFECT_DUMMY)
        .BuildUnique();
    multiAreaSpell->AreaGroupId = MULTI_AREA_GROUP_ID;

    std::unique_ptr<SpellInfo> chainedAreaSpell = SpellInfoBuilder()
        .WithId(90833)
        .WithEffect(EFFECT_0, SPELL_EFFECT_DUMMY)
        .BuildUnique();
    chainedAreaSpell->AreaGroupId = CHAIN_HEAD_GROUP_ID;

    EXPECT_EQ(singleAreaSpell->CheckLocation(530, AREA_OTHER_ID, AREA_OTHER_ID, player), SPELL_FAILED_REQUIRES_AREA);
    EXPECT_EQ(singleAreaSpell->CheckLocation(530, AREA_OTHER_ID, AREA_REQUIRED_ID, player), SPELL_CAST_OK);
    EXPECT_EQ(multiAreaSpell->CheckLocation(530, AREA_OTHER_ID, AREA_OTHER_ID, player), SPELL_FAILED_INCORRECT_AREA);
    EXPECT_EQ(chainedAreaSpell->CheckLocation(530, AREA_OTHER_ID, AREA_OTHER_ID, player), SPELL_FAILED_INCORRECT_AREA);

    // SMSG_CAST_FAILED carries the required area id
    ParityCastFailCapture::Sent.clear();
    ParityCastFailCapture::Capturing = true;
    Spell::SendCastResult(player, singleAreaSpell.get(), 7, SPELL_FAILED_REQUIRES_AREA);
    ParityCastFailCapture::Capturing = false;

    ASSERT_EQ(ParityCastFailCapture::Sent.size(), 1u);
    CapturedCastFailed const& castFailed = ParityCastFailCapture::Sent.front();
    EXPECT_EQ(castFailed.Opcode, SMSG_CAST_FAILED);
    EXPECT_EQ(castFailed.CastCount, 7u);
    EXPECT_EQ(castFailed.SpellId, singleAreaSpell->Id);
    EXPECT_EQ(castFailed.Reason, uint8(SPELL_FAILED_REQUIRES_AREA));
    EXPECT_EQ(castFailed.Args, std::vector<uint32>{ AREA_REQUIRED_ID });
    EXPECT_TRUE(castFailed.ReadToEnd);

    // SMSG_PET_CAST_FAILED shares WriteCastResultInfo and carries the same area id
    WorldPacket petPacket(SMSG_PET_CAST_FAILED, 1 + 4 + 1 + 4);
    Spell::WriteCastResultInfo(petPacket, player, singleAreaSpell.get(), 3, SPELL_FAILED_REQUIRES_AREA,
        SPELL_CUSTOM_ERROR_NONE);
    CapturedCastFailed const petFailed = ReadCastFailed(petPacket);
    EXPECT_EQ(petFailed.CastCount, 3u);
    EXPECT_EQ(petFailed.SpellId, singleAreaSpell->Id);
    EXPECT_EQ(petFailed.Reason, uint8(SPELL_FAILED_REQUIRES_AREA));
    EXPECT_EQ(petFailed.Args, std::vector<uint32>{ AREA_REQUIRED_ID });
    EXPECT_TRUE(petFailed.ReadToEnd);

    // Existing hardcoded SPELL_FAILED_REQUIRES_AREA spells keep their area id
    std::unique_ptr<SpellInfo> cenarionSalve = SpellInfoBuilder()
        .WithId(41617)
        .WithEffect(EFFECT_0, SPELL_EFFECT_DUMMY)
        .BuildUnique();
    WorldPacket salvePacket(SMSG_CAST_FAILED, 1 + 4 + 1 + 4);
    Spell::WriteCastResultInfo(salvePacket, player, cenarionSalve.get(), 1, SPELL_FAILED_REQUIRES_AREA,
        SPELL_CUSTOM_ERROR_NONE);
    CapturedCastFailed const salveFailed = ReadCastFailed(salvePacket);
    EXPECT_EQ(salveFailed.Args, std::vector<uint32>{ 3905u });
}

TEST_F(SpellClientParityTest, FlyingOnlyAreaFailureReturnsNotHere)
{
    TestPlayer* player = MakeConfiguredPlayer(9806, "Flycheck", CLASS_PRIEST);

    std::unique_ptr<SpellInfo> flyingMount = SpellInfoBuilder()
        .WithId(90841)
        .WithEffect(EFFECT_0, SPELL_EFFECT_DUMMY)
        .BuildUnique();
    flyingMount->AttributesEx4 = SPELL_ATTR4_ONLY_FLYING_AREAS;

    EXPECT_EQ(flyingMount->CheckLocation(0, AREA_NON_FLYABLE_ID, AREA_NON_FLYABLE_ID, player, true),
        SPELL_FAILED_NOT_HERE);
    EXPECT_EQ(flyingMount->CheckLocation(530, AREA_NO_FLY_ZONE_ID, AREA_NO_FLY_ZONE_ID, player, true),
        SPELL_FAILED_NOT_HERE);
    EXPECT_EQ(flyingMount->CheckLocation(530, AREA_NO_FLY_ZONE_ID, AREA_NO_FLY_ZONE_ID, player, false),
        SPELL_CAST_OK);
}

TEST_F(SpellClientParityTest, ImmunitySpellLossOfControlOrderMatchesClient)
{
    TestPlayer* player = MakeConfiguredPlayer(9807, "Locorder", CLASS_PRIEST);

    // Lower spell IDs for lower-priority CC so GetAppliedAuras() visits confuse/fear before silence/stun
    std::unique_ptr<SpellInfo> confuse = BuildCcAura(90851, SPELL_AURA_MOD_CONFUSE, MECHANIC_NONE);
    std::unique_ptr<SpellInfo> fear = BuildCcAura(90852, SPELL_AURA_MOD_FEAR, MECHANIC_NONE);
    std::unique_ptr<SpellInfo> silence = BuildCcAura(90853, SPELL_AURA_MOD_SILENCE, MECHANIC_NONE);
    std::unique_ptr<SpellInfo> stun = BuildCcAura(90854, SPELL_AURA_MOD_STUN, MECHANIC_NONE);

    // Immunity to fire only: enters the immunity scan, but none of the physical CC auras is purged
    std::unique_ptr<SpellInfo> fireImmuneSpell = SpellInfoBuilder()
        .WithId(90855)
        .WithAttributesEx(SPELL_ATTR1_IMMUNITY_PURGES_EFFECT)
        .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_SCHOOL_IMMUNITY)
        .WithEffectMiscValue(EFFECT_0, SPELL_SCHOOL_MASK_FIRE)
        .BuildUnique();
    fireImmuneSpell->PreventionType = SPELL_PREVENTION_TYPE_SILENCE;

    player->AddAura(confuse.get(), 1, player);
    player->AddAura(fear.get(), 1, player);
    player->AddAura(silence.get(), 1, player);
    player->AddAura(stun.get(), 1, player);

    // Client order: stun > silence > pacify > fear > confuse
    {
        Spell spell(player, fireImmuneSpell.get(), TRIGGERED_NONE);
        EXPECT_EQ(spell.CheckCasterAuras(false), SPELL_FAILED_STUNNED);
    }

    player->RemoveAura(stun->Id);
    {
        Spell spell(player, fireImmuneSpell.get(), TRIGGERED_NONE);
        EXPECT_EQ(spell.CheckCasterAuras(false), SPELL_FAILED_SILENCED);
    }

    player->RemoveAura(silence->Id);
    {
        Spell spell(player, fireImmuneSpell.get(), TRIGGERED_NONE);
        EXPECT_EQ(spell.CheckCasterAuras(false), SPELL_FAILED_FLEEING);
    }

    player->RemoveAura(fear->Id);
    {
        Spell spell(player, fireImmuneSpell.get(), TRIGGERED_NONE);
        EXPECT_EQ(spell.CheckCasterAuras(false), SPELL_FAILED_CONFUSED);
    }

    player->RemoveAllAuras();
}

TEST_F(SpellClientParityTest, ImmunitySpellIsNotSilencedByPacify)
{
    TestPlayer* player = MakeConfiguredPlayer(9809, "Pacified", CLASS_PRIEST);

    // The spell removes the stun, the pacify stays
    std::unique_ptr<SpellInfo> stun = BuildCcAura(90871, SPELL_AURA_MOD_STUN, MECHANIC_NONE);
    stun->SchoolMask = SPELL_SCHOOL_MASK_FIRE;
    std::unique_ptr<SpellInfo> pacify = BuildCcAura(90872, SPELL_AURA_MOD_PACIFY, MECHANIC_NONE);

    std::unique_ptr<SpellInfo> fireImmuneSpell = SpellInfoBuilder()
        .WithId(90873)
        .WithAttributesEx(SPELL_ATTR1_IMMUNITY_PURGES_EFFECT)
        .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_SCHOOL_IMMUNITY)
        .WithEffectMiscValue(EFFECT_0, SPELL_SCHOOL_MASK_FIRE)
        .BuildUnique();
    fireImmuneSpell->PreventionType = SPELL_PREVENTION_TYPE_SILENCE;

    player->AddAura(stun.get(), 1, player);
    player->AddAura(pacify.get(), 1, player);

    {
        Spell spell(player, fireImmuneSpell.get(), TRIGGERED_NONE);
        EXPECT_EQ(spell.CheckCasterAuras(false), SPELL_CAST_OK);
    }

    player->RemoveAllAuras();
}

// cppcheck-suppress syntaxError
TEST_F(SpellClientParityTest, ImmunitySpellNamesTheStunInTheFirstSlot)
{
    TestPlayer* player = MakeConfiguredPlayer(9810, "Twostuns", CLASS_PRIEST);

    std::unique_ptr<SpellInfo> second = BuildCcAura(90881, SPELL_AURA_MOD_STUN, MECHANIC_STUN);
    std::unique_ptr<SpellInfo> first = BuildCcAura(90882, SPELL_AURA_MOD_STUN, MECHANIC_SLEEP);

    std::unique_ptr<SpellInfo> fireImmuneSpell = SpellInfoBuilder()
        .WithId(90883)
        .WithAttributesEx(SPELL_ATTR1_IMMUNITY_PURGES_EFFECT)
        .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_SCHOOL_IMMUNITY)
        .WithEffectMiscValue(EFFECT_0, SPELL_SCHOOL_MASK_FIRE)
        .BuildUnique();

    player->AddAura(first.get(), 1, player);
    player->AddAura(second.get(), 1, player);

    {
        Spell spell(player, fireImmuneSpell.get(), TRIGGERED_NONE);
        uint32 mechanic = MECHANIC_NONE;
        EXPECT_EQ(spell.CheckCasterAuras(false, &mechanic), SPELL_FAILED_STUNNED);
        EXPECT_EQ(mechanic, uint32(MECHANIC_SLEEP));
    }

    player->RemoveAllAuras();
}

// cppcheck-suppress syntaxError
TEST_F(SpellClientParityTest, IgnoreAuraStateSkipsExcludeCasterAndTargetAuraState)
{
    TestPlayer* caster = MakeConfiguredPlayer(9808, "Ignstate", CLASS_WARRIOR);
    TestCreature* enemy = MakeEnemyCreature(9809);

    std::unique_ptr<SpellInfo> spellInfo = SpellInfoBuilder()
        .WithId(90861)
        .WithSpellFamilyName(SPELLFAMILY_WARRIOR)
        .WithSpellFamilyFlags(0x1, 0, 0)
        .WithEffect(EFFECT_0, SPELL_EFFECT_DUMMY)
        .BuildUnique();
    spellInfo->CasterAuraStateNot = AURA_STATE_DEFENSE;
    spellInfo->TargetAuraStateNot = AURA_STATE_FROZEN;
    spellInfo->Effects[EFFECT_0].TargetA = SpellImplicitTargetInfo(TARGET_UNIT_TARGET_ENEMY);
    spellInfo->ExplicitTargetMask = TARGET_FLAG_UNIT_ENEMY;

    std::unique_ptr<SpellInfo> ignoreAura = SpellInfoBuilder()
        .WithId(90862)
        .WithSpellFamilyName(SPELLFAMILY_WARRIOR)
        .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_ABILITY_IGNORE_AURASTATE)
        .BuildUnique();
    ignoreAura->Effects[EFFECT_0].SpellClassMask = flag96(0x1, 0, 0);

    caster->AddAura(ignoreAura.get(), 1, caster);

    SpellCastTargets targets;
    targets.SetUnitTarget(enemy);

    // Without the excluded states set, the ignore-aurastate aura must not invert the "Not" check into a failure
    {
        Spell spell(caster, spellInfo.get(), TRIGGERED_NONE);
        spell.m_targets = targets;
        EXPECT_EQ(spell.CheckCast(true), SPELL_CAST_OK);
        EXPECT_EQ(spellInfo->CheckTarget(caster, enemy), SPELL_CAST_OK);
    }

    // With the excluded states set, the ignore-aurastate aura skips both "Not" checks
    caster->ModifyAuraState(AURA_STATE_DEFENSE, true);
    enemy->ModifyAuraState(AURA_STATE_FROZEN, true);
    {
        Spell spell(caster, spellInfo.get(), TRIGGERED_NONE);
        spell.m_targets = targets;
        EXPECT_EQ(spell.CheckCast(true), SPELL_CAST_OK);
        EXPECT_EQ(spellInfo->CheckTarget(caster, enemy), SPELL_CAST_OK);
    }

    // Other callers of HasAuraState (such as damage/crit checks) still see the ignore-aurastate override
    EXPECT_TRUE(enemy->HasAuraState(AURA_STATE_HEALTHLESS_20_PERCENT, spellInfo.get(), caster));

    // Once the ignore-aurastate aura is gone, both "Not" checks enforce the excluded state again
    caster->RemoveAura(ignoreAura->Id);
    {
        Spell spell(caster, spellInfo.get(), TRIGGERED_NONE);
        spell.m_targets = targets;
        EXPECT_EQ(spell.CheckCast(true), SPELL_FAILED_CASTER_AURASTATE);
        EXPECT_EQ(spellInfo->CheckTarget(caster, enemy), SPELL_FAILED_TARGET_AURASTATE);
    }

    caster->ModifyAuraState(AURA_STATE_DEFENSE, false);
    enemy->ModifyAuraState(AURA_STATE_FROZEN, false);
}
