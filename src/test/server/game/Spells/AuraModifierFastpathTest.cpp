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

// Game headers before the fixture: its `using namespace testing` makes Optional ambiguous in them
#include "DBCStores.h"
#include "Player.h"
#include "SharedDefines.h"
#include "SpellAuraDefines.h"
#include "SpellAuraEffects.h"
#include "SpellAuras.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "Unit.h"
#include "Util.h"
#include "IntegrationTestFixture.h"
#include "TestPlayer.h"
#include "gtest/gtest.h"
#include <functional>
#include <limits>
#include <map>
#include <utility>
#include <vector>

namespace
{
// Test spell IDs outside standard 3.3.5a DBC range
constexpr uint32 TEST_SPELL_BASE = 99500;
constexpr uint32 TEST_AFFECTED_SPELL = 99550;

// Test spell group IDs in DB range (> SPELL_GROUP_DB_RANGE_MIN = 1000)
constexpr uint32 GROUP_SAME_EFF_1 = 9101;
constexpr uint32 GROUP_SAME_EFF_2 = 9102;
constexpr uint32 GROUP_OVERFLOW_BASE = 9110; // 10 distinct groups: 9110..9119
constexpr uint32 GROUP_SHARED_MISC_A = 9130;
constexpr uint32 GROUP_SHARED_MISC_B = 9131;
constexpr uint32 GROUP_WAYLAY = 9140;
constexpr uint32 GROUP_EXCL = 9150;
constexpr uint32 GROUP_EXCL_SAME_CASTER = 9151;
constexpr uint32 GROUP_EXCL_HIGHEST = 9152;
constexpr uint32 GROUP_SUB_A = 9160;
constexpr uint32 GROUP_SUB_B = 9161;
constexpr uint32 GROUP_PARENT = 9162;

SpellEntry* MakeAuraSpellEntry(uint32 id, AuraType auraType, int32 basePoints, int32 miscValue = 0,
    uint32 familyName = 0, uint32 affectMask0 = 0)
{
    auto* entry = new SpellEntry{};
    entry->Id = id;
    entry->EquippedItemClass = -1;
    entry->SchoolMask = SPELL_SCHOOL_MASK_NORMAL;
    entry->SpellFamilyName = familyName;
    entry->Effect[0] = SPELL_EFFECT_APPLY_AURA;
    entry->EffectApplyAuraName[0] = static_cast<uint32>(auraType);
    entry->EffectBasePoints[0] = basePoints - 1; // CalcValue adds 1 when DieSides == 1
    entry->EffectDieSides[0] = 1;
    entry->EffectMiscValue[0] = miscValue;
    entry->EffectSpellClassMask[0][0] = affectMask0;
    entry->EffectImplicitTargetA[0] = TARGET_UNIT_CASTER;
    for (auto& name : entry->SpellName)
        name = "";
    for (auto& rank : entry->Rank)
        rank = "";
    return entry;
}

class AuraModifierFastpathTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        _player = CreateTestPlayer(9901, "AuraModTester");
        sSpellMgr->LoadSpellGroupsForTest({});
        sSpellMgr->LoadSpellGroupStackRulesForTest({});
    }

    void TearDown() override
    {
        if (_player)
            _player->RemoveAllAuras();

        sSpellMgr->LoadSpellGroupStackRulesForTest({});
        sSpellMgr->LoadSpellGroupsForTest({});

        for (uint32 id : _registeredSpells)
        {
            sSpellMgr->SetSpellInfoForTest(id, nullptr);
            sSpellStore.SetEntry(id, nullptr);
        }
        _registeredSpells.clear();
        _chainNodes.clear();

        IntegrationTestFixture::TearDown();
    }

    SpellInfo* RegisterSpell(SpellEntry* entry)
    {
        uint32 const id = entry->Id;
        sSpellStore.SetEntry(id, entry);
        auto* info = new SpellInfo(entry);
        sSpellMgr->SetSpellInfoForTest(id, info);
        _registeredSpells.push_back(id);
        return info;
    }

    Aura* ApplyTestAura(uint32 spellId, int32 amountOverride = 0, bool overrideAmount = false)
    {
        SpellInfo const* info = sSpellMgr->GetSpellInfo(spellId);
        EXPECT_NE(info, nullptr);
        if (!info)
            return nullptr;

        Aura* aura = _player->AddAura(info, 0x1, _player);
        EXPECT_NE(aura, nullptr);
        if (aura && overrideAmount)
            if (AuraEffect* eff = aura->GetEffect(EFFECT_0))
                eff->ChangeAmount(amountOverride);

        return aura;
    }

    TestPlayer* _player = nullptr;
    std::vector<uint32> _registeredSpells;
    std::vector<SpellChainNode> _chainNodes;
};
} // namespace

TEST_F(AuraModifierFastpathTest, NonGroupedOverloadsAndPredicates)
{
    SpellInfo* affected = RegisterSpell(MakeAuraSpellEntry(TEST_AFFECTED_SPELL, SPELL_AURA_NONE, 0, 0, SPELLFAMILY_MAGE, 0));
    affected->SpellFamilyFlags[0] = 0x4;

    RegisterSpell(MakeAuraSpellEntry(TEST_SPELL_BASE + 1, SPELL_AURA_MOD_DAMAGE_DONE, 10, SPELL_SCHOOL_MASK_FIRE, SPELLFAMILY_MAGE, 0x4));
    RegisterSpell(MakeAuraSpellEntry(TEST_SPELL_BASE + 2, SPELL_AURA_MOD_DAMAGE_DONE, 25, SPELL_SCHOOL_MASK_FROST | SPELL_SCHOOL_MASK_FIRE, SPELLFAMILY_MAGE, 0x2));
    RegisterSpell(MakeAuraSpellEntry(TEST_SPELL_BASE + 3, SPELL_AURA_MOD_DAMAGE_DONE, -15, SPELL_SCHOOL_MASK_FIRE, SPELLFAMILY_MAGE, 0x4));
    RegisterSpell(MakeAuraSpellEntry(TEST_SPELL_BASE + 4, SPELL_AURA_MOD_DAMAGE_DONE, -5, SPELL_SCHOOL_MASK_FROST, SPELLFAMILY_MAGE, 0x4));

    EXPECT_FALSE(sSpellMgr->HasSameEffectStackRuleForAuraType(SPELL_AURA_MOD_DAMAGE_DONE));
    EXPECT_EQ(_player->GetTotalAuraModifier(SPELL_AURA_MOD_DAMAGE_DONE), 0);
    EXPECT_FLOAT_EQ(_player->GetTotalAuraMultiplier(SPELL_AURA_MOD_DAMAGE_DONE), 1.0f);
    EXPECT_EQ(_player->GetMaxPositiveAuraModifier(SPELL_AURA_MOD_DAMAGE_DONE), 0);
    EXPECT_EQ(_player->GetMaxNegativeAuraModifier(SPELL_AURA_MOD_DAMAGE_DONE), 0);

    Aura* aura1 = ApplyTestAura(TEST_SPELL_BASE + 1);
    Aura* aura2 = ApplyTestAura(TEST_SPELL_BASE + 2);
    ApplyTestAura(TEST_SPELL_BASE + 3);
    ApplyTestAura(TEST_SPELL_BASE + 4);
    ASSERT_NE(aura1, nullptr);
    ASSERT_NE(aura2, nullptr);

    // Unfiltered
    EXPECT_EQ(_player->GetTotalAuraModifier(SPELL_AURA_MOD_DAMAGE_DONE), 10 + 25 - 15 - 5);
    EXPECT_EQ(_player->GetMaxPositiveAuraModifier(SPELL_AURA_MOD_DAMAGE_DONE), 25);
    EXPECT_EQ(_player->GetMaxNegativeAuraModifier(SPELL_AURA_MOD_DAMAGE_DONE), -15);
    EXPECT_NEAR(_player->GetTotalAuraMultiplier(SPELL_AURA_MOD_DAMAGE_DONE), 1.10f * 1.25f * 0.85f * 0.95f, 1e-5f);

    // ByMiscMask
    EXPECT_EQ(_player->GetTotalAuraModifierByMiscMask(SPELL_AURA_MOD_DAMAGE_DONE, SPELL_SCHOOL_MASK_FIRE), 10 + 25 - 15);
    EXPECT_EQ(_player->GetMaxPositiveAuraModifierByMiscMask(SPELL_AURA_MOD_DAMAGE_DONE, SPELL_SCHOOL_MASK_FIRE), 25);
    EXPECT_EQ(_player->GetMaxPositiveAuraModifierByMiscMask(SPELL_AURA_MOD_DAMAGE_DONE, SPELL_SCHOOL_MASK_FIRE, aura2->GetEffect(EFFECT_0)), 10);
    EXPECT_EQ(_player->GetMaxNegativeAuraModifierByMiscMask(SPELL_AURA_MOD_DAMAGE_DONE, SPELL_SCHOOL_MASK_FIRE), -15);
    EXPECT_NEAR(_player->GetTotalAuraMultiplierByMiscMask(SPELL_AURA_MOD_DAMAGE_DONE, SPELL_SCHOOL_MASK_FIRE), 1.10f * 1.25f * 0.85f, 1e-5f);

    // ByMiscValue
    EXPECT_EQ(_player->GetTotalAuraModifierByMiscValue(SPELL_AURA_MOD_DAMAGE_DONE, SPELL_SCHOOL_MASK_FIRE), 10 - 15);
    EXPECT_EQ(_player->GetMaxPositiveAuraModifierByMiscValue(SPELL_AURA_MOD_DAMAGE_DONE, SPELL_SCHOOL_MASK_FIRE), 10);
    EXPECT_EQ(_player->GetMaxNegativeAuraModifierByMiscValue(SPELL_AURA_MOD_DAMAGE_DONE, SPELL_SCHOOL_MASK_FIRE), -15);
    EXPECT_NEAR(_player->GetTotalAuraMultiplierByMiscValue(SPELL_AURA_MOD_DAMAGE_DONE, SPELL_SCHOOL_MASK_FIRE), 1.10f * 0.85f, 1e-5f);

    // ByAffectMask
    EXPECT_EQ(_player->GetTotalAuraModifierByAffectMask(SPELL_AURA_MOD_DAMAGE_DONE, affected), 10 - 15 - 5);
    EXPECT_EQ(_player->GetMaxPositiveAuraModifierByAffectMask(SPELL_AURA_MOD_DAMAGE_DONE, affected), 10);
    EXPECT_EQ(_player->GetMaxNegativeAuraModifierByAffectMask(SPELL_AURA_MOD_DAMAGE_DONE, affected), -15);
    EXPECT_NEAR(_player->GetTotalAuraMultiplierByAffectMask(SPELL_AURA_MOD_DAMAGE_DONE, affected), 1.10f * 0.85f * 0.95f, 1e-5f);

    // Public std::function predicate overloads remain ABI-compatible and exact
    std::function<bool(AuraEffect const*)> const pred = [](AuraEffect const* eff)
    {
        return eff->GetId() == TEST_SPELL_BASE + 1 || eff->GetId() == TEST_SPELL_BASE + 4;
    };
    EXPECT_EQ(_player->GetTotalAuraModifier(SPELL_AURA_MOD_DAMAGE_DONE, pred), 10 - 5);
    EXPECT_NEAR(_player->GetTotalAuraMultiplier(SPELL_AURA_MOD_DAMAGE_DONE, pred), 1.10f * 0.95f, 1e-5f);
    EXPECT_EQ(_player->GetMaxPositiveAuraModifier(SPELL_AURA_MOD_DAMAGE_DONE, pred), 10);
    EXPECT_EQ(_player->GetMaxNegativeAuraModifier(SPELL_AURA_MOD_DAMAGE_DONE, pred), -5);
}

TEST_F(AuraModifierFastpathTest, ExclusiveSameEffectStackingMixedAndSignTies)
{
    RegisterSpell(MakeAuraSpellEntry(TEST_SPELL_BASE + 10, SPELL_AURA_MOD_DAMAGE_PERCENT_DONE, 10, SPELL_SCHOOL_MASK_ALL));
    RegisterSpell(MakeAuraSpellEntry(TEST_SPELL_BASE + 11, SPELL_AURA_MOD_DAMAGE_PERCENT_DONE, 25, SPELL_SCHOOL_MASK_ALL));
    RegisterSpell(MakeAuraSpellEntry(TEST_SPELL_BASE + 12, SPELL_AURA_MOD_DAMAGE_PERCENT_DONE, -30, SPELL_SCHOOL_MASK_ALL));
    RegisterSpell(MakeAuraSpellEntry(TEST_SPELL_BASE + 13, SPELL_AURA_MOD_DAMAGE_PERCENT_DONE, 15, SPELL_SCHOOL_MASK_ALL)); // ungrouped
    RegisterSpell(MakeAuraSpellEntry(TEST_SPELL_BASE + 14, SPELL_AURA_MOD_DAMAGE_PERCENT_DONE, 20, SPELL_SCHOOL_MASK_ALL)); // group 2
    RegisterSpell(MakeAuraSpellEntry(TEST_SPELL_BASE + 15, SPELL_AURA_MOD_DAMAGE_PERCENT_DONE, -20, SPELL_SCHOOL_MASK_ALL)); // group 2 equal-abs tie

    sSpellMgr->LoadSpellGroupsForTest({
        { GROUP_SAME_EFF_1, static_cast<int32>(TEST_SPELL_BASE + 10) },
        { GROUP_SAME_EFF_1, static_cast<int32>(TEST_SPELL_BASE + 11) },
        { GROUP_SAME_EFF_1, static_cast<int32>(TEST_SPELL_BASE + 12) },
        { GROUP_SAME_EFF_2, static_cast<int32>(TEST_SPELL_BASE + 14) },
        { GROUP_SAME_EFF_2, static_cast<int32>(TEST_SPELL_BASE + 15) }
    });
    sSpellMgr->LoadSpellGroupStackRulesForTest({
        { GROUP_SAME_EFF_1, SPELL_GROUP_STACK_RULE_EXCLUSIVE_SAME_EFFECT },
        { GROUP_SAME_EFF_2, SPELL_GROUP_STACK_RULE_EXCLUSIVE_SAME_EFFECT }
    });

    EXPECT_TRUE(sSpellMgr->HasSameEffectStackRuleForAuraType(SPELL_AURA_MOD_DAMAGE_PERCENT_DONE));
    EXPECT_TRUE(sSpellMgr->GetSpellInfo(TEST_SPELL_BASE + 10)->HasSpellGroup());
    EXPECT_FALSE(sSpellMgr->GetSpellInfo(TEST_SPELL_BASE + 13)->HasSpellGroup());

    ApplyTestAura(TEST_SPELL_BASE + 10); // +10 (G1)
    ApplyTestAura(TEST_SPELL_BASE + 11); // +25 (G1)
    ApplyTestAura(TEST_SPELL_BASE + 13); // +15 (ungrouped)
    EXPECT_EQ(_player->GetTotalAuraModifier(SPELL_AURA_MOD_DAMAGE_PERCENT_DONE), 25 + 15);
    EXPECT_NEAR(_player->GetTotalAuraMultiplier(SPELL_AURA_MOD_DAMAGE_PERCENT_DONE), 1.15f * 1.25f, 1e-5f);

    // Negative aura with larger magnitude (-30 vs +25) wins in G1
    ApplyTestAura(TEST_SPELL_BASE + 12); // -30 (G1)
    EXPECT_EQ(_player->GetTotalAuraModifier(SPELL_AURA_MOD_DAMAGE_PERCENT_DONE), -30 + 15);
    EXPECT_NEAR(_player->GetTotalAuraMultiplier(SPELL_AURA_MOD_DAMAGE_PERCENT_DONE), 1.15f * 0.70f, 1e-5f);

    // Equal-magnitude tie in G2 (+20 applied before -20): strict '<' keeps first-seen (+20)
    ApplyTestAura(TEST_SPELL_BASE + 14); // +20 (G2)
    ApplyTestAura(TEST_SPELL_BASE + 15); // -20 (G2)
    EXPECT_EQ(_player->GetTotalAuraModifier(SPELL_AURA_MOD_DAMAGE_PERCENT_DONE), 15 - 30 + 20);
    EXPECT_NEAR(_player->GetTotalAuraMultiplier(SPELL_AURA_MOD_DAMAGE_PERCENT_DONE), 1.15f * 0.70f * 1.20f, 1e-5f);

    // Public AddSameEffectStackRuleSpellGroups parity (including INT32_MIN magnitude comparison)
    std::map<SpellGroup, int32> groups;
    EXPECT_TRUE(sSpellMgr->AddSameEffectStackRuleSpellGroups(sSpellMgr->GetSpellInfo(TEST_SPELL_BASE + 10), SPELL_AURA_MOD_DAMAGE_PERCENT_DONE, SPELL_SCHOOL_MASK_ALL, 10, groups));
    EXPECT_TRUE(sSpellMgr->AddSameEffectStackRuleSpellGroups(sSpellMgr->GetSpellInfo(TEST_SPELL_BASE + 12), SPELL_AURA_MOD_DAMAGE_PERCENT_DONE, SPELL_SCHOOL_MASK_ALL, -30, groups));
    EXPECT_FALSE(sSpellMgr->AddSameEffectStackRuleSpellGroups(sSpellMgr->GetSpellInfo(TEST_SPELL_BASE + 13), SPELL_AURA_MOD_DAMAGE_PERCENT_DONE, SPELL_SCHOOL_MASK_ALL, 15, groups));
    ASSERT_EQ(groups.size(), 1u);
    EXPECT_EQ(groups.at(SpellGroup(GROUP_SAME_EFF_1)), -30);

    // INT32_MIN magnitude comparison without UB in both public helper and Unit accumulator
    EXPECT_TRUE(sSpellMgr->AddSameEffectStackRuleSpellGroups(sSpellMgr->GetSpellInfo(TEST_SPELL_BASE + 11), SPELL_AURA_MOD_DAMAGE_PERCENT_DONE, SPELL_SCHOOL_MASK_ALL, std::numeric_limits<int32>::min(), groups));
    EXPECT_EQ(groups.at(SpellGroup(GROUP_SAME_EFF_1)), std::numeric_limits<int32>::min());

    _player->RemoveAllAuras();
    ApplyTestAura(TEST_SPELL_BASE + 10, 100, true);
    ApplyTestAura(TEST_SPELL_BASE + 11, std::numeric_limits<int32>::min(), true);
    EXPECT_EQ(_player->GetTotalAuraModifier(SPELL_AURA_MOD_DAMAGE_PERCENT_DONE), std::numeric_limits<int32>::min());
}

TEST_F(AuraModifierFastpathTest, ExclusiveSameEffectOverflowMoreThanEightGroups)
{
    // Create 10 distinct EXCLUSIVE_SAME_EFFECT groups (> InlineCapacity = 8) on the same AuraType
    std::vector<std::pair<uint32, int32>> groupEntries;
    std::vector<std::pair<uint32, uint8>> ruleEntries;
    int32 expectedMod = 0;
    float expectedMult = 1.0f;

    for (uint32 i = 0; i < 10; ++i)
    {
        uint32 const lowSpell = TEST_SPELL_BASE + 100 + i * 2;
        uint32 const highSpell = TEST_SPELL_BASE + 100 + i * 2 + 1;
        int32 const lowAmt = static_cast<int32>(i + 1);
        int32 const highAmt = static_cast<int32>(i + 11);

        RegisterSpell(MakeAuraSpellEntry(lowSpell, SPELL_AURA_MOD_CRIT_PCT, lowAmt));
        RegisterSpell(MakeAuraSpellEntry(highSpell, SPELL_AURA_MOD_CRIT_PCT, highAmt));

        groupEntries.emplace_back(GROUP_OVERFLOW_BASE + i, static_cast<int32>(lowSpell));
        groupEntries.emplace_back(GROUP_OVERFLOW_BASE + i, static_cast<int32>(highSpell));
        ruleEntries.emplace_back(GROUP_OVERFLOW_BASE + i, SPELL_GROUP_STACK_RULE_EXCLUSIVE_SAME_EFFECT);

        expectedMod += highAmt;
        AddPct(expectedMult, highAmt);
    }

    sSpellMgr->LoadSpellGroupsForTest(groupEntries);
    sSpellMgr->LoadSpellGroupStackRulesForTest(ruleEntries);

    for (uint32 i = 0; i < 10; ++i)
    {
        ApplyTestAura(TEST_SPELL_BASE + 100 + i * 2);
        ApplyTestAura(TEST_SPELL_BASE + 100 + i * 2 + 1);
    }

    EXPECT_EQ(_player->GetTotalAuraModifier(SPELL_AURA_MOD_CRIT_PCT), expectedMod);
    EXPECT_NEAR(_player->GetTotalAuraMultiplier(SPELL_AURA_MOD_CRIT_PCT), expectedMult, 1e-4f);
}

TEST_F(AuraModifierFastpathTest, SharedMiscDisambiguationAndWaylaySubGroup)
{
    // Shared-misc disambiguation: spell A has two SPELL_AURA_MOD_STAT effects (Stamina + Intellect) and is in both groups
    SpellEntry* dualEntry = MakeAuraSpellEntry(TEST_SPELL_BASE + 20, SPELL_AURA_MOD_STAT, 40, STAT_STAMINA);
    dualEntry->Effect[1] = SPELL_EFFECT_APPLY_AURA;
    dualEntry->EffectApplyAuraName[1] = SPELL_AURA_MOD_STAT;
    dualEntry->EffectBasePoints[1] = 29;
    dualEntry->EffectDieSides[1] = 1;
    dualEntry->EffectMiscValue[1] = STAT_INTELLECT;
    dualEntry->EffectImplicitTargetA[1] = TARGET_UNIT_CASTER;
    SpellInfo* dualSpell = RegisterSpell(dualEntry);

    RegisterSpell(MakeAuraSpellEntry(TEST_SPELL_BASE + 21, SPELL_AURA_MOD_STAT, 50, STAT_STAMINA));
    RegisterSpell(MakeAuraSpellEntry(TEST_SPELL_BASE + 22, SPELL_AURA_MOD_STAT, 35, STAT_INTELLECT));
    RegisterSpell(MakeAuraSpellEntry(TEST_SPELL_BASE + 23, SPELL_AURA_MOD_MELEE_HASTE, 20));
    RegisterSpell(MakeAuraSpellEntry(TEST_SPELL_BASE + 24, SPELL_AURA_MOD_RANGED_HASTE, 15));

    sSpellMgr->LoadSpellGroupsForTest({
        { GROUP_SHARED_MISC_A, static_cast<int32>(TEST_SPELL_BASE + 20) },
        { GROUP_SHARED_MISC_A, static_cast<int32>(TEST_SPELL_BASE + 21) },
        { GROUP_SHARED_MISC_B, static_cast<int32>(TEST_SPELL_BASE + 20) },
        { GROUP_SHARED_MISC_B, static_cast<int32>(TEST_SPELL_BASE + 22) },
        { GROUP_WAYLAY, static_cast<int32>(TEST_SPELL_BASE + 23) },
        { GROUP_WAYLAY, static_cast<int32>(TEST_SPELL_BASE + 24) }
    });
    sSpellMgr->LoadSpellGroupStackRulesForTest({
        { GROUP_SHARED_MISC_A, SPELL_GROUP_STACK_RULE_EXCLUSIVE_SAME_EFFECT },
        { GROUP_SHARED_MISC_B, SPELL_GROUP_STACK_RULE_EXCLUSIVE_SAME_EFFECT },
        { GROUP_WAYLAY, SPELL_GROUP_STACK_RULE_EXCLUSIVE_SAME_EFFECT }
    });

    EXPECT_EQ(sSpellMgr->GetSameEffectStackRuleSpellGroup(dualSpell, SPELL_AURA_MOD_STAT, STAT_STAMINA), SpellGroup(GROUP_SHARED_MISC_A));
    EXPECT_EQ(sSpellMgr->GetSameEffectStackRuleSpellGroup(dualSpell, SPELL_AURA_MOD_STAT, STAT_INTELLECT), SpellGroup(GROUP_SHARED_MISC_B));

    // Waylay sub-group marks all three haste aura types in the bitset
    EXPECT_TRUE(sSpellMgr->HasSameEffectStackRuleForAuraType(SPELL_AURA_MOD_MELEE_HASTE));
    EXPECT_TRUE(sSpellMgr->HasSameEffectStackRuleForAuraType(SPELL_AURA_MOD_MELEE_RANGED_HASTE));
    EXPECT_TRUE(sSpellMgr->HasSameEffectStackRuleForAuraType(SPELL_AURA_MOD_RANGED_HASTE));
}

TEST_F(AuraModifierFastpathTest, CheckSpellGroupStackRulesAndNestedSubgroups)
{
    SpellInfo* sp1 = RegisterSpell(MakeAuraSpellEntry(TEST_SPELL_BASE + 30, SPELL_AURA_MOD_STAT, 10));
    SpellInfo* sp2 = RegisterSpell(MakeAuraSpellEntry(TEST_SPELL_BASE + 31, SPELL_AURA_MOD_STAT, 20));
    SpellInfo* sp3 = RegisterSpell(MakeAuraSpellEntry(TEST_SPELL_BASE + 32, SPELL_AURA_MOD_STAT, 30));
    SpellInfo* sp4 = RegisterSpell(MakeAuraSpellEntry(TEST_SPELL_BASE + 33, SPELL_AURA_MOD_STAT, 40));
    SpellInfo* ungrouped = RegisterSpell(MakeAuraSpellEntry(TEST_SPELL_BASE + 34, SPELL_AURA_MOD_STAT, 50));

    // Higher-rank chain for sp1 -> sp1Rank2
    SpellInfo* sp1Rank2 = RegisterSpell(MakeAuraSpellEntry(TEST_SPELL_BASE + 35, SPELL_AURA_MOD_STAT, 25));
    // SpellChainNode order: prev, next, first, last, rank
    _chainNodes.resize(2);
    _chainNodes[0] = { .prev = nullptr, .next = sp1Rank2, .first = sp1, .last = sp1Rank2, .rank = 1 };
    _chainNodes[1] = { .prev = sp1, .next = nullptr, .first = sp1, .last = sp1Rank2, .rank = 2 };
    sp1->ChainEntry = &_chainNodes[0];
    sp1Rank2->ChainEntry = &_chainNodes[1];

    sSpellMgr->LoadSpellGroupsForTest({
        { GROUP_EXCL, static_cast<int32>(sp1->Id) },
        { GROUP_EXCL, static_cast<int32>(sp2->Id) },
        { GROUP_EXCL_SAME_CASTER, static_cast<int32>(sp2->Id) },
        { GROUP_EXCL_SAME_CASTER, static_cast<int32>(sp3->Id) },
        { GROUP_EXCL_HIGHEST, static_cast<int32>(sp1->Id) },
        { GROUP_EXCL_HIGHEST, static_cast<int32>(sp3->Id) },
        { GROUP_SUB_A, static_cast<int32>(sp1->Id) },
        { GROUP_SUB_A, static_cast<int32>(sp4->Id) },
        { GROUP_SUB_B, static_cast<int32>(sp3->Id) },
        { GROUP_PARENT, -static_cast<int32>(GROUP_SUB_A) },
        { GROUP_PARENT, -static_cast<int32>(GROUP_SUB_B) }
    });
    sSpellMgr->LoadSpellGroupStackRulesForTest({
        { GROUP_EXCL, SPELL_GROUP_STACK_RULE_EXCLUSIVE },
        { GROUP_EXCL_SAME_CASTER, SPELL_GROUP_STACK_RULE_EXCLUSIVE_FROM_SAME_CASTER },
        { GROUP_EXCL_HIGHEST, SPELL_GROUP_STACK_RULE_EXCLUSIVE_HIGHEST },
        { GROUP_SUB_A, SPELL_GROUP_STACK_RULE_DEFAULT },
        { GROUP_PARENT, SPELL_GROUP_STACK_RULE_EXCLUSIVE }
    });

    // Higher rank inherits _hasSpellGroup and stack rules from rank 1
    EXPECT_TRUE(sp1->HasSpellGroup());
    EXPECT_TRUE(sp1Rank2->HasSpellGroup());
    EXPECT_FALSE(ungrouped->HasSpellGroup());

    EXPECT_EQ(sSpellMgr->CheckSpellGroupStackRules(sp1, ungrouped), SPELL_GROUP_STACK_RULE_DEFAULT);
    EXPECT_EQ(sSpellMgr->CheckSpellGroupStackRules(sp1, sp2), SPELL_GROUP_STACK_RULE_EXCLUSIVE);
    EXPECT_EQ(sSpellMgr->CheckSpellGroupStackRules(sp1Rank2, sp2), SPELL_GROUP_STACK_RULE_EXCLUSIVE);
    EXPECT_EQ(sSpellMgr->CheckSpellGroupStackRules(sp2, sp3), SPELL_GROUP_STACK_RULE_EXCLUSIVE_FROM_SAME_CASTER);

    // sp1 & sp3 share GROUP_EXCL_HIGHEST (9152) and GROUP_PARENT (9162): lowest SpellGroup (9152) wins
    EXPECT_EQ(sSpellMgr->CheckSpellGroupStackRules(sp1, sp3), SPELL_GROUP_STACK_RULE_EXCLUSIVE_HIGHEST);

    // Nested subgroup exclusion: sp1 & sp4 share GROUP_SUB_A (-9160 inside GROUP_PARENT), so GROUP_PARENT is excluded
    EXPECT_EQ(sSpellMgr->CheckSpellGroupStackRules(sp1, sp4), SPELL_GROUP_STACK_RULE_DEFAULT);
    // sp4 (in SUB_A) vs sp3 (in SUB_B): different subgroups, so GROUP_PARENT rule applies
    EXPECT_EQ(sSpellMgr->CheckSpellGroupStackRules(sp4, sp3), SPELL_GROUP_STACK_RULE_EXCLUSIVE);
}

TEST_F(AuraModifierFastpathTest, ReloadConsistencyIndependentAndCombined)
{
    SpellInfo* sp1 = RegisterSpell(MakeAuraSpellEntry(TEST_SPELL_BASE + 40, SPELL_AURA_MOD_MELEE_HASTE, 10));
    SpellInfo* sp2 = RegisterSpell(MakeAuraSpellEntry(TEST_SPELL_BASE + 41, SPELL_AURA_MOD_MELEE_HASTE, 20));
    SpellInfo* sp1Rank2 = RegisterSpell(MakeAuraSpellEntry(TEST_SPELL_BASE + 42, SPELL_AURA_MOD_MELEE_HASTE, 30));

    // SpellChainNode order: prev, next, first, last, rank
    _chainNodes.resize(2);
    _chainNodes[0] = { .prev = nullptr, .next = sp1Rank2, .first = sp1, .last = sp1Rank2, .rank = 1 };
    _chainNodes[1] = { .prev = sp1, .next = nullptr, .first = sp1, .last = sp1Rank2, .rank = 2 };
    sp1->ChainEntry = &_chainNodes[0];
    sp1Rank2->ChainEntry = &_chainNodes[1];

    // Initial load: sp1 + sp2 in GROUP_SAME_EFF_1 with EXCLUSIVE_SAME_EFFECT
    sSpellMgr->LoadSpellGroupsForTest({
        { GROUP_SAME_EFF_1, static_cast<int32>(sp1->Id) },
        { GROUP_SAME_EFF_1, static_cast<int32>(sp2->Id) }
    });
    sSpellMgr->LoadSpellGroupStackRulesForTest({
        { GROUP_SAME_EFF_1, SPELL_GROUP_STACK_RULE_EXCLUSIVE_SAME_EFFECT }
    });

    EXPECT_TRUE(sp1->HasSpellGroup());
    EXPECT_TRUE(sp1Rank2->HasSpellGroup());
    EXPECT_TRUE(sp2->HasSpellGroup());
    EXPECT_TRUE(sSpellMgr->HasSameEffectStackRuleForAuraType(SPELL_AURA_MOD_MELEE_HASTE));

    ApplyTestAura(sp1Rank2->Id); // +30 (Rank 2 of sp1)
    ApplyTestAura(sp2->Id);      // +20
    EXPECT_EQ(_player->GetTotalAuraModifier(SPELL_AURA_MOD_MELEE_HASTE), 30);

    // 1) Reload spell_group_stack_rules ALONE -> switch group to EXCLUSIVE (not SAME_EFFECT)
    sSpellMgr->LoadSpellGroupStackRulesForTest({
        { GROUP_SAME_EFF_1, SPELL_GROUP_STACK_RULE_EXCLUSIVE }
    });
    EXPECT_FALSE(sSpellMgr->HasSameEffectStackRuleForAuraType(SPELL_AURA_MOD_MELEE_HASTE));
    EXPECT_TRUE(sp1->HasSpellGroup());
    EXPECT_TRUE(sp1Rank2->HasSpellGroup());
    EXPECT_EQ(_player->GetTotalAuraModifier(SPELL_AURA_MOD_MELEE_HASTE), 30 + 20);

    // 2) Reload spell_group_stack_rules ALONE -> restore EXCLUSIVE_SAME_EFFECT
    sSpellMgr->LoadSpellGroupStackRulesForTest({
        { GROUP_SAME_EFF_1, SPELL_GROUP_STACK_RULE_EXCLUSIVE_SAME_EFFECT }
    });
    EXPECT_TRUE(sSpellMgr->HasSameEffectStackRuleForAuraType(SPELL_AURA_MOD_MELEE_HASTE));
    EXPECT_EQ(_player->GetTotalAuraModifier(SPELL_AURA_MOD_MELEE_HASTE), 30);

    // 3) Reload spell_group ALONE -> remove sp1 (and its Rank 2) from group
    sSpellMgr->LoadSpellGroupsForTest({
        { GROUP_SAME_EFF_1, static_cast<int32>(sp2->Id) }
    });
    EXPECT_FALSE(sp1->HasSpellGroup());
    EXPECT_FALSE(sp1Rank2->HasSpellGroup());
    EXPECT_TRUE(sp2->HasSpellGroup());
    EXPECT_EQ(_player->GetTotalAuraModifier(SPELL_AURA_MOD_MELEE_HASTE), 30 + 20);

    // 4) Reload empty spell_group ALONE: clears both _hasSpellGroup and _sameEffectStackAuraTypes
    sSpellMgr->LoadSpellGroupsForTest({});
    EXPECT_FALSE(sp2->HasSpellGroup());
    EXPECT_FALSE(sSpellMgr->HasSameEffectStackRuleForAuraType(SPELL_AURA_MOD_MELEE_HASTE));
    sSpellMgr->LoadSpellGroupStackRulesForTest({});
    EXPECT_FALSE(sSpellMgr->HasSameEffectStackRuleForAuraType(SPELL_AURA_MOD_MELEE_HASTE));
}
