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

#include "DBCfmt.h"
#include "DBCStore.h"
#include "DBCStructure.h"
#include "Define.h"
#include "ProcEventInfoHelper.h"
#include "SharedDefines.h"
#include "SpellAuraDefines.h"
#include "SpellInfo.h"
#include "SpellInfoTestHelper.h"
#include "SpellMgr.h"
#include "Unit.h"
#include "gtest/gtest.h"
#include <array>
#include <cstdlib>
#include <string>
#include <vector>

namespace
{
constexpr uint32 TEST_AP_PCT_SPELL_ID = 98001;
constexpr uint32 TEST_DMG_PCT_SPELL_ID = 98002;
constexpr uint32 TEST_BLOCK_PCT_SPELL_ID = 98003;

constexpr uint32 SPELL_PET_CHARGE = 61685;
constexpr uint32 SPELL_PET_SWOOP = 52825;
constexpr uint32 SPELL_NERUBAR_RUSH = 50347;
constexpr uint32 SPELL_NERUBAR_CHAMPION_RUSH = 71801;
constexpr uint32 SPELL_NPC_SHIELD_BLOCK = 69580;

constexpr uint32 MELEE_DONE_PROC_FLAGS =
    PROC_FLAG_DONE_MELEE_AUTO_ATTACK | PROC_FLAG_DONE_SPELL_MELEE_DMG_CLASS;
constexpr uint32 PHYSICAL_TAKEN_PROC_FLAGS =
    PROC_FLAG_TAKEN_MELEE_AUTO_ATTACK | PROC_FLAG_TAKEN_SPELL_MELEE_DMG_CLASS |
    PROC_FLAG_TAKEN_RANGED_AUTO_ATTACK | PROC_FLAG_TAKEN_SPELL_RANGED_DMG_CLASS;

class SpellProcTriggerAuraTest : public ::testing::Test
{
protected:
    void TearDown() override
    {
        for (uint32 spellId : _registeredIds)
            sSpellMgr->SetSpellInfoForTest(spellId, nullptr);

        _registeredIds.clear();
        sSpellMgr->LoadSpellProcs(false);
    }

    void RegisterSpell(uint32 spellId, SpellInfo* spellInfo)
    {
        sSpellMgr->SetSpellInfoForTest(spellId, spellInfo);
        _registeredIds.push_back(spellId);
    }

private:
    std::vector<uint32> _registeredIds;
};
}

TEST_F(SpellProcTriggerAuraTest, ModAttackPowerPctGeneratesDefaultProc)
{
    SpellInfo* spellInfo = SpellInfoBuilder()
        .WithId(TEST_AP_PCT_SPELL_ID)
        .WithProcFlags(MELEE_DONE_PROC_FLAGS)
        .WithProcChance(101)
        .WithProcCharges(1)
        .WithEffect(EFFECT_1, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_MOD_ATTACK_POWER_PCT)
        .Build();
    RegisterSpell(TEST_AP_PCT_SPELL_ID, spellInfo);

    sSpellMgr->LoadSpellProcs(false);

    SpellProcEntry const* procEntry = sSpellMgr->GetSpellProcEntry(TEST_AP_PCT_SPELL_ID);
    ASSERT_NE(procEntry, nullptr);
    EXPECT_EQ(procEntry->ProcFlags, MELEE_DONE_PROC_FLAGS);
    EXPECT_FLOAT_EQ(procEntry->Chance, 101.0f);
    EXPECT_EQ(procEntry->Charges, 1u);
    EXPECT_EQ(procEntry->HitMask, PROC_HIT_NONE);
    EXPECT_EQ(procEntry->DisableEffectsMask, 0u);
}

TEST_F(SpellProcTriggerAuraTest, ModDamagePercentDoneGeneratesDefaultProc)
{
    SpellInfo* spellInfo = SpellInfoBuilder()
        .WithId(TEST_DMG_PCT_SPELL_ID)
        .WithProcFlags(MELEE_DONE_PROC_FLAGS)
        .WithProcChance(100)
        .WithProcCharges(1)
        .WithEffect(EFFECT_1, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_MOD_DAMAGE_PERCENT_DONE)
        .Build();
    RegisterSpell(TEST_DMG_PCT_SPELL_ID, spellInfo);

    sSpellMgr->LoadSpellProcs(false);

    SpellProcEntry const* procEntry = sSpellMgr->GetSpellProcEntry(TEST_DMG_PCT_SPELL_ID);
    ASSERT_NE(procEntry, nullptr);
    EXPECT_EQ(procEntry->ProcFlags, MELEE_DONE_PROC_FLAGS);
    EXPECT_FLOAT_EQ(procEntry->Chance, 100.0f);
    EXPECT_EQ(procEntry->Charges, 1u);
    EXPECT_EQ(procEntry->HitMask, PROC_HIT_NONE);
    EXPECT_EQ(procEntry->DisableEffectsMask, 0u);
}

TEST_F(SpellProcTriggerAuraTest, ModBlockPercentGeneratesDefaultProcRequiringBlockHit)
{
    SpellInfo* spellInfo = SpellInfoBuilder()
        .WithId(TEST_BLOCK_PCT_SPELL_ID)
        .WithProcFlags(PHYSICAL_TAKEN_PROC_FLAGS)
        .WithProcChance(100)
        .WithProcCharges(1)
        .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_MOD_BLOCK_PERCENT)
        .Build();
    RegisterSpell(TEST_BLOCK_PCT_SPELL_ID, spellInfo);

    sSpellMgr->LoadSpellProcs(false);

    SpellProcEntry const* procEntry = sSpellMgr->GetSpellProcEntry(TEST_BLOCK_PCT_SPELL_ID);
    ASSERT_NE(procEntry, nullptr);
    EXPECT_EQ(procEntry->ProcFlags, PHYSICAL_TAKEN_PROC_FLAGS);
    EXPECT_FLOAT_EQ(procEntry->Chance, 100.0f);
    EXPECT_EQ(procEntry->Charges, 1u);
    EXPECT_EQ(procEntry->HitMask, PROC_HIT_BLOCK);
    EXPECT_EQ(procEntry->DisableEffectsMask, 0u);

    ProcEventInfo blockedHit = ProcEventInfoBuilder()
        .WithTypeMask(PROC_FLAG_TAKEN_MELEE_AUTO_ATTACK)
        .WithHitMask(PROC_HIT_BLOCK)
        .Build();
    EXPECT_TRUE(sSpellMgr->CanSpellTriggerProcOnEvent(*procEntry, blockedHit));

    ProcEventInfo unblockedHit = ProcEventInfoBuilder()
        .WithTypeMask(PROC_FLAG_TAKEN_MELEE_AUTO_ATTACK)
        .WithHitMask(PROC_HIT_NORMAL)
        .Build();
    EXPECT_FALSE(sSpellMgr->CanSpellTriggerProcOnEvent(*procEntry, unblockedHit));
}

TEST_F(SpellProcTriggerAuraTest, DbcSpellsGenerateDefaultProcs)
{
    char const* dataDir = std::getenv("AC_DATA_DIR");
    if (!dataDir || !*dataDir)
        GTEST_SKIP() << "AC_DATA_DIR is not set";

    DBCStorage<SpellEntry> store(SpellEntryfmt);
    std::string const path = std::string(dataDir) + "/dbc/Spell.dbc";
    if (!store.Load(path.c_str()))
        GTEST_SKIP() << "Spell.dbc not found at " << path;

    std::array<uint32, 5> const spellIds = {
        SPELL_PET_CHARGE,
        SPELL_PET_SWOOP,
        SPELL_NERUBAR_RUSH,
        SPELL_NERUBAR_CHAMPION_RUSH,
        SPELL_NPC_SHIELD_BLOCK
    };

    for (uint32 spellId : spellIds)
    {
        SpellEntry const* entry = store.LookupEntry(spellId);
        ASSERT_NE(entry, nullptr) << "Spell " << spellId << " missing from Spell.dbc";
        RegisterSpell(spellId, new SpellInfo(entry));
    }

    sSpellMgr->LoadSpellProcs(false);

    for (uint32 spellId : { SPELL_PET_CHARGE, SPELL_PET_SWOOP, SPELL_NERUBAR_RUSH, SPELL_NERUBAR_CHAMPION_RUSH })
    {
        SpellProcEntry const* procEntry = sSpellMgr->GetSpellProcEntry(spellId);
        ASSERT_NE(procEntry, nullptr) << "Expected default proc for spell " << spellId;
        EXPECT_EQ(procEntry->ProcFlags, MELEE_DONE_PROC_FLAGS);
        EXPECT_EQ(procEntry->Charges, 1u);
        EXPECT_EQ(procEntry->HitMask, PROC_HIT_NONE);
    }

    SpellProcEntry const* shieldBlock = sSpellMgr->GetSpellProcEntry(SPELL_NPC_SHIELD_BLOCK);
    ASSERT_NE(shieldBlock, nullptr);
    EXPECT_EQ(shieldBlock->ProcFlags, PHYSICAL_TAKEN_PROC_FLAGS);
    EXPECT_EQ(shieldBlock->Charges, 1u);
    EXPECT_EQ(shieldBlock->HitMask, PROC_HIT_BLOCK);
}
