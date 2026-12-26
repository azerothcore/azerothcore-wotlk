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

#include "DBCFileLoader.h"
#include "DBCfmt.h"
#include "DBCStore.h"
#include "DBCStores.h"
#include "DBCStructure.h"
#include "IntegrationTestFixture.h"
#include "SharedDefines.h"
#include "SpellInfo.h"
#include "SpellInfoTestHelper.h"
#include "SpellMgr.h"
#include "UnitDefines.h"
#include "gtest/gtest.h"
#include <cstdlib>
#include <memory>
#include <string>

namespace
{
constexpr uint32 TEST_SKILL_LINE = 165; // Leatherworking
constexpr uint32 TEST_SKILL_ABILITY_ID = 90010;
constexpr uint32 TEST_CRAFT_SPELL_ID = 90011;
constexpr uint32 TEST_TRANSMUTE_ABILITY_ID = 90012;
constexpr uint32 TEST_TRANSMUTE_SPELL_ID = 90013;

void EnsureSkillLine(uint32 skillId)
{
    if (sSkillLineStore.LookupEntry(skillId))
        return;

    auto* entry = new SkillLineEntry{};
    entry->id = skillId;
    sSkillLineStore.SetEntry(skillId, entry);
}

class SpellCastTimeScalingTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        EnsureSkillLine(TEST_SKILL_LINE);

        auto* craftAbility = new SkillLineAbilityEntry{};
        craftAbility->ID = TEST_SKILL_ABILITY_ID;
        craftAbility->SkillLine = TEST_SKILL_LINE;
        craftAbility->Spell = TEST_CRAFT_SPELL_ID;
        sSkillLineAbilityStore.SetEntry(TEST_SKILL_ABILITY_ID, craftAbility);

        auto* transmuteAbility = new SkillLineAbilityEntry{};
        transmuteAbility->ID = TEST_TRANSMUTE_ABILITY_ID;
        transmuteAbility->SkillLine = TEST_SKILL_LINE;
        transmuteAbility->Spell = TEST_TRANSMUTE_SPELL_ID;
        sSkillLineAbilityStore.SetEntry(TEST_TRANSMUTE_ABILITY_ID, transmuteAbility);

        sSpellMgr->LoadSkillLineAbilityMap();

        _player = CreateTestPlayer(9601, "Crafter");
        _creature = CreateTestCreature(9602, 12345, TEST_FACTION_HOSTILE_TO_ALL);
    }

    void TearDown() override
    {
        sSkillLineAbilityStore.SetEntry(TEST_SKILL_ABILITY_ID, nullptr);
        sSkillLineAbilityStore.SetEntry(TEST_TRANSMUTE_ABILITY_ID, nullptr);
        sSpellMgr->LoadSkillLineAbilityMap();

        IntegrationTestFixture::TearDown();
    }

    TestPlayer* GetPlayer() const { return _player; }
    TestCreature* GetCreature() const { return _creature; }

private:
    TestPlayer* _player = nullptr;
    TestCreature* _creature = nullptr;
};
}

TEST(SpellCastTimeDbcTest, LoadsPerLevelAndMinimumFromDbc)
{
    EXPECT_EQ(DBCFileLoader::GetFormatRecordSize(SpellCastTimefmt), sizeof(SpellCastTimesEntry));

    char const* dataDir = std::getenv("AC_DATA_DIR");
    if (!dataDir || !*dataDir)
        GTEST_SKIP() << "AC_DATA_DIR is not set";

    DBCStorage<SpellCastTimesEntry> store(SpellCastTimefmt);
    std::string const path = std::string(dataDir) + "/dbc/SpellCastTimes.dbc";
    if (!store.Load(path.c_str()))
        GTEST_SKIP() << "SpellCastTimes.dbc not found at " << path;

    SpellCastTimesEntry const* row35 = store.LookupEntry(35);
    ASSERT_NE(row35, nullptr);
    EXPECT_EQ(row35->CastTime, 12500);
    EXPECT_EQ(row35->CastTimePerLevel, -250);
    EXPECT_EQ(row35->MinCastTime, 5000);

    SpellCastTimesEntry const* row37 = store.LookupEntry(37);
    ASSERT_NE(row37, nullptr);
    EXPECT_EQ(row37->CastTime, 25000);
    EXPECT_EQ(row37->CastTimePerLevel, -400);
    EXPECT_EQ(row37->MinCastTime, 8000);

    SpellCastTimesEntry const* row38 = store.LookupEntry(38);
    ASSERT_NE(row38, nullptr);
    EXPECT_EQ(row38->CastTime, 45000);
    EXPECT_EQ(row38->CastTimePerLevel, -500);
    EXPECT_EQ(row38->MinCastTime, 15000);

    SpellCastTimesEntry const* row39 = store.LookupEntry(39);
    ASSERT_NE(row39, nullptr);
    EXPECT_EQ(row39->CastTime, 50000);
    EXPECT_EQ(row39->CastTimePerLevel, -500);
    EXPECT_EQ(row39->MinCastTime, 25000);
}

TEST_F(SpellCastTimeScalingTest, PlayerCraftCastTimeScalesWithSkillAndClampsToMinimum)
{
    SpellCastTimesEntry castTime{};
    castTime.ID = 35;
    castTime.CastTime = 12500;
    castTime.CastTimePerLevel = -250;
    castTime.MinCastTime = 5000;

    std::unique_ptr<SpellInfo> spellInfo = SpellInfoBuilder().WithId(TEST_CRAFT_SPELL_ID).BuildUnique();
    spellInfo->CastTimeEntry = &castTime;

    EXPECT_EQ(spellInfo->CalcCastTime(GetPlayer()), 12500u);

    GetPlayer()->SetSkill(TEST_SKILL_LINE, 0, 100, 450);
    EXPECT_EQ(spellInfo->CalcCastTime(GetPlayer()), 7500u);

    GetPlayer()->SetSkill(TEST_SKILL_LINE, 0, 150, 450);
    EXPECT_EQ(spellInfo->CalcCastTime(GetPlayer()), 5000u);

    GetPlayer()->SetSkill(TEST_SKILL_LINE, 0, 450, 450);
    EXPECT_EQ(spellInfo->CalcCastTime(GetPlayer()), 5000u);
}

TEST_F(SpellCastTimeScalingTest, CapsSkillRankAtMaxLevelAndOffsetsByBaseLevel)
{
    SpellCastTimesEntry castTime{};
    castTime.ID = 37;
    castTime.CastTime = 25000;
    castTime.CastTimePerLevel = -400;
    castTime.MinCastTime = 8000;

    std::unique_ptr<SpellInfo> spellInfo = SpellInfoBuilder().WithId(TEST_TRANSMUTE_SPELL_ID).BuildUnique();
    spellInfo->CastTimeEntry = &castTime;
    spellInfo->MaxLevel = 45;
    spellInfo->BaseLevel = 45;

    GetPlayer()->SetSkill(TEST_SKILL_LINE, 0, 300, 450);
    EXPECT_EQ(spellInfo->CalcCastTime(GetPlayer()), 25000u);

    GetPlayer()->SetSkill(TEST_SKILL_LINE, 0, 200, 450);
    EXPECT_EQ(spellInfo->CalcCastTime(GetPlayer()), 27000u);

    spellInfo->BaseLevel = 0;
    spellInfo->MaxLevel = 30;
    GetPlayer()->SetSkill(TEST_SKILL_LINE, 0, 300, 450);
    EXPECT_EQ(spellInfo->CalcCastTime(GetPlayer()), 13000u);
}

TEST_F(SpellCastTimeScalingTest, CreatureCastTimeScalesWithUnitLevel)
{
    SpellCastTimesEntry castTime{};
    castTime.ID = 37;
    castTime.CastTime = 25000;
    castTime.CastTimePerLevel = -400;
    castTime.MinCastTime = 8000;

    std::unique_ptr<SpellInfo> spellInfo = SpellInfoBuilder().WithId(TEST_CRAFT_SPELL_ID).BuildUnique();
    spellInfo->CastTimeEntry = &castTime;

    GetCreature()->SetLevel(40);
    EXPECT_EQ(spellInfo->CalcCastTime(GetCreature()), 9000u);

    GetCreature()->SetLevel(80);
    EXPECT_EQ(spellInfo->CalcCastTime(GetCreature()), 8000u);
}

TEST_F(SpellCastTimeScalingTest, AppliesSpellHasteAfterMinimumFloor)
{
    SpellCastTimesEntry castTime{};
    castTime.ID = 35;
    castTime.CastTime = 12500;
    castTime.CastTimePerLevel = -250;
    castTime.MinCastTime = 5000;

    std::unique_ptr<SpellInfo> spellInfo = SpellInfoBuilder()
        .WithId(TEST_CRAFT_SPELL_ID)
        .WithDmgClass(SPELL_DAMAGE_CLASS_MAGIC)
        .BuildUnique();
    spellInfo->CastTimeEntry = &castTime;

    GetPlayer()->SetSkill(TEST_SKILL_LINE, 0, 450, 450);
    GetPlayer()->SetFloatValue(UNIT_MOD_CAST_SPEED, 0.5f);
    EXPECT_EQ(spellInfo->CalcCastTime(GetPlayer()), 2500u);
}
