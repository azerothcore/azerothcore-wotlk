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

#include "AchievementMgr.h"
#include "DBCEnums.h"
#include "DBCStores.h"
#include "DBCStructure.h"
#include "IntegrationTestFixture.h"
#include "Player.h"
#include "SharedDefines.h"
#include "SpellInfo.h"
#include "SpellInfoTestHelper.h"
#include "SpellMgr.h"
#include "TestPlayer.h"
#include "gtest/gtest.h"
#include <cstring>

namespace
{
    constexpr uint32 TEST_ARENA_MAP_A           = 562;
    constexpr uint32 TEST_ARENA_MAP_B           = 559;

    constexpr uint32 TEST_ACH_PLAY_MAP_A        = 970001;
    constexpr uint32 TEST_ACH_PLAY_MAP_B        = 970002;
    constexpr uint32 TEST_ACH_PLAY_SUM          = 970003;
    constexpr uint32 TEST_ACH_SKILLLINE_SPELLS  = 970004;
    constexpr uint32 TEST_ACH_SKILL_LINE_STAT   = 970005;
    constexpr uint32 TEST_ACH_SKILL_LINE_DONE   = 970006;
    constexpr uint32 TEST_ACH_RANKED_SKILL      = 970007;
    constexpr uint32 TEST_ACH_SKILL_RANK        = 970008;

    constexpr uint32 TEST_CRIT_PLAY_MAP_A       = 970101;
    constexpr uint32 TEST_CRIT_PLAY_MAP_B       = 970102;
    constexpr uint32 TEST_CRIT_PLAY_SUM_A       = 970103;
    constexpr uint32 TEST_CRIT_PLAY_SUM_B       = 970104;
    constexpr uint32 TEST_CRIT_SKILLLINE_SPELLS = 970105;
    constexpr uint32 TEST_CRIT_SKILL_LINE_STAT  = 970106;
    constexpr uint32 TEST_CRIT_SKILL_LINE_DONE  = 970107;
    constexpr uint32 TEST_CRIT_RANKED_SKILL     = 970108;
    constexpr uint32 TEST_CRIT_SKILL_RANK       = 970109;

    constexpr uint32 TEST_SKILL_COOKING_LIKE    = 97001;
    constexpr uint32 TEST_SKILL_RANKED_PROF     = 97002;
    constexpr uint32 TEST_SKILL_WITH_RANKS      = 60003; // Player::SetSkill takes 16 bits

    constexpr uint32 TEST_SPELL_RECIPE_1        = 970201;
    constexpr uint32 TEST_SPELL_RECIPE_2        = 970202;
    constexpr uint32 TEST_SPELL_PROF_ACTIVE     = 970203;
    constexpr uint32 TEST_SPELL_PROF_INACTIVE   = 970204;
    constexpr uint32 TEST_SPELL_RECIPE_REMOVED  = 970205;
    constexpr uint32 TEST_SPELL_CHAIN_RANK_1    = 970211;
    constexpr uint32 TEST_SPELL_CHAIN_RANK_2    = 970212;

    constexpr uint32 TEST_SLA_BASE_ID           = 970301;

    AchievementEntry* MakeAchievement(uint32 id, uint32 flags)
    {
        auto* ach = new AchievementEntry{};
        std::memset(ach, 0, sizeof(AchievementEntry));
        ach->ID = id;
        ach->requiredFaction = ACHIEVEMENT_FACTION_ANY;
        ach->mapID = -1;
        ach->flags = flags;
        return ach;
    }

    AchievementCriteriaEntry* MakeCriteria(uint32 id, uint32 achId, uint32 type, uint32 field3, uint32 count)
    {
        auto* crit = new AchievementCriteriaEntry{};
        std::memset(crit, 0, sizeof(AchievementCriteriaEntry));
        crit->ID = id;
        crit->referredAchievement = achId;
        crit->requiredType = type;
        crit->raw.field3 = field3;
        crit->raw.count = count;
        return crit;
    }

    void RegisterSkillLineAbility(uint32 entryId, uint32 skillLine, uint32 spellId)
    {
        auto* sla = new SkillLineAbilityEntry{};
        std::memset(sla, 0, sizeof(SkillLineAbilityEntry));
        sla->ID = entryId;
        sla->SkillLine = skillLine;
        sla->Spell = spellId;
        sSkillLineAbilityStore.SetEntry(entryId, sla);
    }

    void AddPlayerSpell(TestPlayer* player, uint32 spellId, bool active, PlayerSpellState state)
    {
        auto* ps = new PlayerSpell();
        ps->State = state;
        ps->Active = active;
        ps->specMask = SPEC_MASK_ALL;
        player->GetSpellMap()[spellId] = ps;
    }

    void EnsureTestAchievementData()
    {
        static bool initialized = false;
        if (initialized)
            return;

        initialized = true;

        sAchievementStore.SetEntry(TEST_ACH_PLAY_MAP_A, MakeAchievement(TEST_ACH_PLAY_MAP_A, ACHIEVEMENT_FLAG_COUNTER));
        sAchievementStore.SetEntry(TEST_ACH_PLAY_MAP_B, MakeAchievement(TEST_ACH_PLAY_MAP_B, ACHIEVEMENT_FLAG_COUNTER));
        sAchievementStore.SetEntry(TEST_ACH_PLAY_SUM,
            MakeAchievement(TEST_ACH_PLAY_SUM, ACHIEVEMENT_FLAG_COUNTER | ACHIEVEMENT_FLAG_SUMM));
        sAchievementStore.SetEntry(TEST_ACH_SKILLLINE_SPELLS,
            MakeAchievement(TEST_ACH_SKILLLINE_SPELLS, ACHIEVEMENT_FLAG_COUNTER));
        sAchievementStore.SetEntry(TEST_ACH_SKILL_LINE_STAT,
            MakeAchievement(TEST_ACH_SKILL_LINE_STAT, ACHIEVEMENT_FLAG_COUNTER));
        sAchievementStore.SetEntry(TEST_ACH_SKILL_LINE_DONE, MakeAchievement(TEST_ACH_SKILL_LINE_DONE, 0));
        sAchievementStore.SetEntry(TEST_ACH_RANKED_SKILL,
            MakeAchievement(TEST_ACH_RANKED_SKILL, ACHIEVEMENT_FLAG_COUNTER));

        sAchievementStore.SetEntry(TEST_ACH_SKILL_RANK, MakeAchievement(TEST_ACH_SKILL_RANK, 0));

        sAchievementCriteriaStore.SetEntry(TEST_CRIT_PLAY_MAP_A,
            MakeCriteria(TEST_CRIT_PLAY_MAP_A, TEST_ACH_PLAY_MAP_A,
                         ACHIEVEMENT_CRITERIA_TYPE_PLAY_ARENA, TEST_ARENA_MAP_A, 0));
        sAchievementCriteriaStore.SetEntry(TEST_CRIT_PLAY_MAP_B,
            MakeCriteria(TEST_CRIT_PLAY_MAP_B, TEST_ACH_PLAY_MAP_B,
                         ACHIEVEMENT_CRITERIA_TYPE_PLAY_ARENA, TEST_ARENA_MAP_B, 0));
        sAchievementCriteriaStore.SetEntry(TEST_CRIT_PLAY_SUM_A,
            MakeCriteria(TEST_CRIT_PLAY_SUM_A, TEST_ACH_PLAY_SUM,
                         ACHIEVEMENT_CRITERIA_TYPE_PLAY_ARENA, TEST_ARENA_MAP_A, 0));
        sAchievementCriteriaStore.SetEntry(TEST_CRIT_PLAY_SUM_B,
            MakeCriteria(TEST_CRIT_PLAY_SUM_B, TEST_ACH_PLAY_SUM,
                         ACHIEVEMENT_CRITERIA_TYPE_PLAY_ARENA, TEST_ARENA_MAP_B, 0));
        sAchievementCriteriaStore.SetEntry(TEST_CRIT_SKILLLINE_SPELLS,
            MakeCriteria(TEST_CRIT_SKILLLINE_SPELLS, TEST_ACH_SKILLLINE_SPELLS,
                         ACHIEVEMENT_CRITERIA_TYPE_LEARN_SKILLLINE_SPELLS, TEST_SKILL_COOKING_LIKE, 0));
        sAchievementCriteriaStore.SetEntry(TEST_CRIT_SKILL_LINE_STAT,
            MakeCriteria(TEST_CRIT_SKILL_LINE_STAT, TEST_ACH_SKILL_LINE_STAT,
                         ACHIEVEMENT_CRITERIA_TYPE_LEARN_SKILL_LINE, TEST_SKILL_COOKING_LIKE, 0));
        sAchievementCriteriaStore.SetEntry(TEST_CRIT_SKILL_LINE_DONE,
            MakeCriteria(TEST_CRIT_SKILL_LINE_DONE, TEST_ACH_SKILL_LINE_DONE,
                         ACHIEVEMENT_CRITERIA_TYPE_LEARN_SKILL_LINE, TEST_SKILL_COOKING_LIKE, 4));
        sAchievementCriteriaStore.SetEntry(TEST_CRIT_RANKED_SKILL,
            MakeCriteria(TEST_CRIT_RANKED_SKILL, TEST_ACH_RANKED_SKILL,
                         ACHIEVEMENT_CRITERIA_TYPE_LEARN_SKILLLINE_SPELLS, TEST_SKILL_RANKED_PROF, 0));
        sAchievementCriteriaStore.SetEntry(TEST_CRIT_SKILL_RANK,
            MakeCriteria(TEST_CRIT_SKILL_RANK, TEST_ACH_SKILL_RANK,
                         ACHIEVEMENT_CRITERIA_TYPE_LEARN_SKILL_LEVEL, TEST_SKILL_WITH_RANKS, 3));

        auto* skillLine = new SkillLineEntry{};
        skillLine->id = TEST_SKILL_WITH_RANKS;
        sSkillLineStore.SetEntry(TEST_SKILL_WITH_RANKS, skillLine);

        sAchievementMgr->LoadAchievementCriteriaList();

        sSpellMgr->SetSpellInfoForTest(TEST_SPELL_RECIPE_1,
            SpellInfoBuilder().WithId(TEST_SPELL_RECIPE_1).WithAttributes(SPELL_ATTR0_IS_TRADESKILL).Build());
        sSpellMgr->SetSpellInfoForTest(TEST_SPELL_RECIPE_2,
            SpellInfoBuilder().WithId(TEST_SPELL_RECIPE_2).WithAttributes(SPELL_ATTR0_IS_TRADESKILL).Build());
        sSpellMgr->SetSpellInfoForTest(TEST_SPELL_PROF_ACTIVE,
            SpellInfoBuilder().WithId(TEST_SPELL_PROF_ACTIVE).Build());
        sSpellMgr->SetSpellInfoForTest(TEST_SPELL_PROF_INACTIVE,
            SpellInfoBuilder().WithId(TEST_SPELL_PROF_INACTIVE).Build());
        sSpellMgr->SetSpellInfoForTest(TEST_SPELL_RECIPE_REMOVED,
            SpellInfoBuilder().WithId(TEST_SPELL_RECIPE_REMOVED).WithAttributes(SPELL_ATTR0_IS_TRADESKILL).Build());

        SpellInfo* rank1 = SpellInfoBuilder().WithId(TEST_SPELL_CHAIN_RANK_1).Build();
        SpellInfo* rank2 = SpellInfoBuilder().WithId(TEST_SPELL_CHAIN_RANK_2).Build();
        rank1->SetStackableWithRanks(false);
        rank2->SetStackableWithRanks(false);

        static SpellChainNode rank1Node{ nullptr, rank2, rank1, rank2, 1 };
        static SpellChainNode rank2Node{ rank1, nullptr, rank1, rank2, 2 };
        rank1->ChainEntry = &rank1Node;
        rank2->ChainEntry = &rank2Node;

        sSpellMgr->SetSpellInfoForTest(TEST_SPELL_CHAIN_RANK_1, rank1);
        sSpellMgr->SetSpellInfoForTest(TEST_SPELL_CHAIN_RANK_2, rank2);

        RegisterSkillLineAbility(TEST_SLA_BASE_ID + 0, TEST_SKILL_COOKING_LIKE, TEST_SPELL_RECIPE_1);
        RegisterSkillLineAbility(TEST_SLA_BASE_ID + 1, TEST_SKILL_COOKING_LIKE, TEST_SPELL_RECIPE_2);
        RegisterSkillLineAbility(TEST_SLA_BASE_ID + 2, TEST_SKILL_COOKING_LIKE, TEST_SPELL_PROF_ACTIVE);
        RegisterSkillLineAbility(TEST_SLA_BASE_ID + 3, TEST_SKILL_COOKING_LIKE, TEST_SPELL_PROF_INACTIVE);
        RegisterSkillLineAbility(TEST_SLA_BASE_ID + 4, TEST_SKILL_COOKING_LIKE, TEST_SPELL_RECIPE_REMOVED);
        RegisterSkillLineAbility(TEST_SLA_BASE_ID + 5, TEST_SKILL_RANKED_PROF, TEST_SPELL_CHAIN_RANK_1);
        RegisterSkillLineAbility(TEST_SLA_BASE_ID + 6, TEST_SKILL_RANKED_PROF, TEST_SPELL_CHAIN_RANK_2);

        sSpellMgr->LoadSkillLineAbilityMap();
    }

    class AchievementCriteriaCountersTest : public IntegrationTestFixture
    {
    protected:
        void SetUp() override
        {
            IntegrationTestFixture::SetUp();
            EnsureTestAchievementData();
        }
    };
}

TEST_F(AchievementCriteriaCountersTest, PlayArenaAcceptsNonScriptCriteriaData)
{
    AchievementCriteriaEntry const* criteria = sAchievementCriteriaStore.LookupEntry(TEST_CRIT_PLAY_MAP_A);
    ASSERT_NE(criteria, nullptr);

    AchievementCriteriaData noneData(ACHIEVEMENT_CRITERIA_DATA_TYPE_NONE, 0, 0, 0);
    EXPECT_TRUE(noneData.IsValid(criteria));
}

TEST_F(AchievementCriteriaCountersTest, PlayArenaCountsRowlessMapCriteria)
{
    TestPlayer* player = CreateTestPlayer(1, "ArenaTester", SEC_PLAYER);
    player->SetRaceForTest(RACE_HUMAN);
    AchievementMgr* mgr = player->GetAchievementMgr();

    // Login call with miscValue1 == 0 must not increment any arena counter.
    player->UpdateAchievementCriteria(ACHIEVEMENT_CRITERIA_TYPE_PLAY_ARENA, 0);
    EXPECT_EQ(mgr->GetCriteriaProgress(sAchievementCriteriaStore.LookupEntry(TEST_CRIT_PLAY_MAP_A)), nullptr);
    EXPECT_EQ(mgr->GetCriteriaProgress(sAchievementCriteriaStore.LookupEntry(TEST_CRIT_PLAY_MAP_B)), nullptr);

    // Playing on map A increments only map A's per-map and SUMM criteria.
    player->UpdateAchievementCriteria(ACHIEVEMENT_CRITERIA_TYPE_PLAY_ARENA, TEST_ARENA_MAP_A);

    CriteriaProgress const* mapA =
        mgr->GetCriteriaProgress(sAchievementCriteriaStore.LookupEntry(TEST_CRIT_PLAY_MAP_A));
    CriteriaProgress const* mapB =
        mgr->GetCriteriaProgress(sAchievementCriteriaStore.LookupEntry(TEST_CRIT_PLAY_MAP_B));
    CriteriaProgress const* sumA =
        mgr->GetCriteriaProgress(sAchievementCriteriaStore.LookupEntry(TEST_CRIT_PLAY_SUM_A));
    CriteriaProgress const* sumB =
        mgr->GetCriteriaProgress(sAchievementCriteriaStore.LookupEntry(TEST_CRIT_PLAY_SUM_B));

    ASSERT_NE(mapA, nullptr);
    EXPECT_EQ(mapA->counter, 1u);
    EXPECT_EQ(mapB, nullptr);
    ASSERT_NE(sumA, nullptr);
    EXPECT_EQ(sumA->counter, 1u);
    EXPECT_EQ(sumB, nullptr);
}

TEST_F(AchievementCriteriaCountersTest, LearnSkillLineSpellsSkipsRemovedAndInactive)
{
    TestPlayer* player = CreateTestPlayer(2, "SpellCountTester", SEC_PLAYER);
    player->SetRaceForTest(RACE_HUMAN);

    AddPlayerSpell(player, TEST_SPELL_RECIPE_1, true, PLAYERSPELL_UNCHANGED);
    AddPlayerSpell(player, TEST_SPELL_RECIPE_2, true, PLAYERSPELL_UNCHANGED);
    AddPlayerSpell(player, TEST_SPELL_PROF_ACTIVE, true, PLAYERSPELL_UNCHANGED);
    AddPlayerSpell(player, TEST_SPELL_PROF_INACTIVE, false, PLAYERSPELL_UNCHANGED);
    AddPlayerSpell(player, TEST_SPELL_RECIPE_REMOVED, true, PLAYERSPELL_REMOVED);

    player->UpdateAchievementCriteria(ACHIEVEMENT_CRITERIA_TYPE_LEARN_SKILLLINE_SPELLS, TEST_SKILL_COOKING_LIKE);

    CriteriaProgress const* progress = player->GetAchievementMgr()->GetCriteriaProgress(
        sAchievementCriteriaStore.LookupEntry(TEST_CRIT_SKILLLINE_SPELLS));
    ASSERT_NE(progress, nullptr);
    EXPECT_EQ(progress->counter, 3u);
}

TEST_F(AchievementCriteriaCountersTest, LearnSkillLineCountsOnlyActiveTradeskillRecipesAndLowersCounter)
{
    TestPlayer* player = CreateTestPlayer(3, "RecipeCountTester", SEC_PLAYER);
    player->SetRaceForTest(RACE_HUMAN);
    AchievementMgr* mgr = player->GetAchievementMgr();

    AddPlayerSpell(player, TEST_SPELL_RECIPE_1, true, PLAYERSPELL_UNCHANGED);
    AddPlayerSpell(player, TEST_SPELL_RECIPE_2, true, PLAYERSPELL_UNCHANGED);
    AddPlayerSpell(player, TEST_SPELL_PROF_ACTIVE, true, PLAYERSPELL_UNCHANGED);
    AddPlayerSpell(player, TEST_SPELL_PROF_INACTIVE, false, PLAYERSPELL_UNCHANGED);
    AddPlayerSpell(player, TEST_SPELL_RECIPE_REMOVED, true, PLAYERSPELL_REMOVED);

    // a lower counter must not take away a completed achievement
    mgr->CompletedAchievement(sAchievementStore.LookupEntry(TEST_ACH_SKILL_LINE_DONE));
    ASSERT_TRUE(mgr->HasAchieved(TEST_ACH_SKILL_LINE_DONE));

    // a saved counter that is too high
    player->UpdateAchievementCriteria(ACHIEVEMENT_CRITERIA_TYPE_LEARN_SKILL_LINE, TEST_SKILL_COOKING_LIKE);
    CriteriaProgress* stat = mgr->GetCriteriaProgress(sAchievementCriteriaStore.LookupEntry(TEST_CRIT_SKILL_LINE_STAT));
    ASSERT_NE(stat, nullptr);
    stat->counter = 5u;

    player->UpdateAchievementCriteria(ACHIEVEMENT_CRITERIA_TYPE_LEARN_SKILL_LINE, TEST_SKILL_COOKING_LIKE);

    EXPECT_EQ(stat->counter, 2u);
    EXPECT_TRUE(mgr->HasAchieved(TEST_ACH_SKILL_LINE_DONE));
}

TEST_F(AchievementCriteriaCountersTest, AddSpellDeactivatesLowerRankBeforeUpdatingCriteria)
{
    TestPlayer* player = CreateTestPlayer(4, "RankOrderTester", SEC_PLAYER);
    player->SetRaceForTest(RACE_HUMAN);

    // Know rank 2 first, then add rank 1: addSpell marks rank 1 inactive before updating criteria.
    AddPlayerSpell(player, TEST_SPELL_CHAIN_RANK_2, true, PLAYERSPELL_UNCHANGED);
    player->addSpell(TEST_SPELL_CHAIN_RANK_1, SPEC_MASK_ALL, true);

    CriteriaProgress const* progress =
        player->GetAchievementMgr()->GetCriteriaProgress(sAchievementCriteriaStore.LookupEntry(TEST_CRIT_RANKED_SKILL));
    ASSERT_NE(progress, nullptr);
    EXPECT_EQ(progress->counter, 1u);
}

// The client marks the criteria as done when the progress reaches the rank (1 - 6)
TEST_F(AchievementCriteriaCountersTest, LearnSkillLevelCountsRanks)
{
    TestPlayer* player = CreateTestPlayer(5, "SkillRankTester", SEC_PLAYER);
    player->SetRaceForTest(RACE_HUMAN);
    AchievementMgr* mgr = player->GetAchievementMgr();

    player->SetSkill(TEST_SKILL_WITH_RANKS, 2, 1, 150);
    CriteriaProgress const* progress =
        mgr->GetCriteriaProgress(sAchievementCriteriaStore.LookupEntry(TEST_CRIT_SKILL_RANK));
    ASSERT_NE(progress, nullptr);
    EXPECT_EQ(progress->counter, 2u);
    EXPECT_FALSE(mgr->HasAchieved(TEST_ACH_SKILL_RANK));

    player->SetSkill(TEST_SKILL_WITH_RANKS, 3, 1, 225);
    EXPECT_EQ(progress->counter, 3u);
    EXPECT_TRUE(mgr->HasAchieved(TEST_ACH_SKILL_RANK));
}
