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
#include "CharacterDatabase.h"
#include "DatabaseEnv.h"
#include "DBCEnums.h"
#include "DBCStores.h"
#include "DBCStructure.h"
#include "Field.h"
#include "GameTime.h"
#include "Opcodes.h"
#include "Player.h"
#include "PreparedStatement.h"
#include "QueryResult.h"
#include "ScriptDefines/PlayerScript.h"
#include "ScriptDefines/ServerScript.h"
#include "SharedDefines.h"
#include "SpellInfo.h"
#include "SpellInfoTestHelper.h"
#include "SpellMgr.h"
#include "TestPlayer.h"
#include "Transaction.h"
#include "WorldPacket.h"
// IntegrationTestFixture.h has using namespace testing, whose Field clashes with Field.h
#include "IntegrationTestFixture.h"
#include "gtest/gtest.h"
#include <cstring>
#include <limits>
#include <memory>
#include <utility>
#include <variant>
#include <vector>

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
    constexpr uint32 TEST_ACH_DMG_STAT          = 970009;
    constexpr uint32 TEST_ACH_GOLD_STAT         = 970010;
    constexpr uint32 TEST_ACH_SUMM_TRUNC        = 970011;

    constexpr uint32 TEST_CRIT_PLAY_MAP_A       = 970101;
    constexpr uint32 TEST_CRIT_PLAY_MAP_B       = 970102;
    constexpr uint32 TEST_CRIT_PLAY_SUM_A       = 970103;
    constexpr uint32 TEST_CRIT_PLAY_SUM_B       = 970104;
    constexpr uint32 TEST_CRIT_SKILLLINE_SPELLS = 970105;
    constexpr uint32 TEST_CRIT_SKILL_LINE_STAT  = 970106;
    constexpr uint32 TEST_CRIT_SKILL_LINE_DONE  = 970107;
    constexpr uint32 TEST_CRIT_RANKED_SKILL     = 970108;
    constexpr uint32 TEST_CRIT_SKILL_RANK       = 970109;
    constexpr uint16 TEST_CRIT_DMG_STAT         = 60401;
    constexpr uint16 TEST_CRIT_GOLD_STAT        = 60402;
    constexpr uint16 TEST_CRIT_SUMM_TRUNC_A     = 60403;
    constexpr uint16 TEST_CRIT_SUMM_TRUNC_B     = 60404;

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

    AchievementCriteriaEntry* MakeCriteria(uint32 id, uint32 achId, uint32 type, uint32 field3, uint32 count,
                                           uint32 flags = 0)
    {
        auto* crit = new AchievementCriteriaEntry{};
        std::memset(crit, 0, sizeof(AchievementCriteriaEntry));
        crit->ID = id;
        crit->referredAchievement = achId;
        crit->requiredType = type;
        crit->raw.field3 = field3;
        crit->raw.count = count;
        crit->flags = flags;
        return crit;
    }

    class CounterProgressField : public ::Field
    {
    public:
        CounterProgressField(void const* data, uint32 length, QueryResultFieldMetadata const* metadata)
        {
            SetMetadata(metadata);
            SetByteValue(static_cast<char const*>(data), length);
        }
    };

    class CounterProgressResultSet : public PreparedResultSet
    {
    public:
        CounterProgressResultSet(uint16 criteria, uint64 counter, uint32 date)
            : PreparedResultSet(nullptr, nullptr, 0, 0), _criteria(criteria), _counter(counter), _date(date)
        {
            m_fieldCount = 3;
            m_rowCount = 1;
            m_fieldMetadata.resize(3);
            m_fieldMetadata[0].Type = DatabaseFieldTypes::Int16;
            m_fieldMetadata[1].Type = DatabaseFieldTypes::Int64;
            m_fieldMetadata[2].Type = DatabaseFieldTypes::Int32;
            m_rows.resize(3);
            m_rows[0] = CounterProgressField(&_criteria, sizeof(_criteria), &m_fieldMetadata[0]);
            m_rows[1] = CounterProgressField(&_counter, sizeof(_counter), &m_fieldMetadata[1]);
            m_rows[2] = CounterProgressField(&_date, sizeof(_date), &m_fieldMetadata[2]);
        }

    private:
        uint16 _criteria;
        uint64 _counter;
        uint32 _date;
    };

    class AchievementPacketCapture : public ServerScript
    {
    public:
        AchievementPacketCapture() : ServerScript("AchievementPacketCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

        void OnPacketSent(WorldSession* /*session*/, WorldPacket const& packet) override
        {
            if (!Capturing)
                return;

            uint16 const opcode = packet.GetOpcode();
            if (opcode == SMSG_CRITERIA_UPDATE || opcode == SMSG_ALL_ACHIEVEMENT_DATA
                || opcode == SMSG_RESPOND_INSPECT_ACHIEVEMENTS)
                Sent.push_back(packet);
        }

        static void EnsureRegistered()
        {
            if (!Instance)
                Instance = new AchievementPacketCapture();
        }

        inline static AchievementPacketCapture* Instance = nullptr;
        inline static bool Capturing = false;
        inline static std::vector<WorldPacket> Sent;
    };

    class CriteriaSaveHookCapture : public PlayerScript
    {
    public:
        CriteriaSaveHookCapture() : PlayerScript("CriteriaSaveHookCapture", { PLAYERHOOK_ON_CRITERIA_SAVE }) { }

        void OnPlayerCriteriaSave(CharacterDatabaseTransaction /*trans*/, Player* /*player*/, uint16 critId,
                                  CriteriaProgress criteriaData) override
        {
            if (Capturing)
                Saved.emplace_back(critId, criteriaData.counter);
        }

        static void EnsureRegistered()
        {
            if (!Instance)
                Instance = new CriteriaSaveHookCapture();
        }

        inline static CriteriaSaveHookCapture* Instance = nullptr;
        inline static bool Capturing = false;
        inline static std::vector<std::pair<uint16, uint64>> Saved;
    };

    bool FindCriteriaCounterInAllData(WorldPacket pkt, bool hasInspectGuid, uint32 wantedCriteria, uint64& outCounter)
    {
        pkt.rpos(0);
        if (hasInspectGuid)
        {
            uint64 inspectedGuid = 0;
            pkt.readPackGUID(inspectedGuid);
        }

        int32 id = 0;
        for (pkt >> id; id >= 0; pkt >> id)
            pkt.ReadPackedTime();

        for (pkt >> id; id >= 0; pkt >> id)
        {
            uint64 counter = 0;
            uint64 playerGuid = 0;
            uint32 flags = 0;
            uint32 timer1 = 0;
            uint32 timer2 = 0;
            pkt.readPackGUID(counter);
            pkt.readPackGUID(playerGuid);
            pkt >> flags;
            pkt.ReadPackedTime();
            pkt >> timer1 >> timer2;
            if (uint32(id) == wantedCriteria)
            {
                outCounter = counter;
                return true;
            }
        }

        return false;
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
        sAchievementStore.SetEntry(TEST_ACH_DMG_STAT, MakeAchievement(TEST_ACH_DMG_STAT, ACHIEVEMENT_FLAG_COUNTER));
        sAchievementStore.SetEntry(TEST_ACH_GOLD_STAT, MakeAchievement(TEST_ACH_GOLD_STAT, ACHIEVEMENT_FLAG_COUNTER));
        sAchievementStore.SetEntry(TEST_ACH_SUMM_TRUNC, MakeAchievement(TEST_ACH_SUMM_TRUNC, ACHIEVEMENT_FLAG_SUMM));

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
        sAchievementCriteriaStore.SetEntry(TEST_CRIT_DMG_STAT,
            MakeCriteria(TEST_CRIT_DMG_STAT, TEST_ACH_DMG_STAT,
                         ACHIEVEMENT_CRITERIA_TYPE_DAMAGE_DONE, 0, 0));
        sAchievementCriteriaStore.SetEntry(TEST_CRIT_GOLD_STAT,
            MakeCriteria(TEST_CRIT_GOLD_STAT, TEST_ACH_GOLD_STAT,
                         ACHIEVEMENT_CRITERIA_TYPE_LOOT_MONEY, 0, 0, ACHIEVEMENT_CRITERIA_FLAG_MONEY_COUNTER));
        sAchievementCriteriaStore.SetEntry(TEST_CRIT_SUMM_TRUNC_A,
            MakeCriteria(TEST_CRIT_SUMM_TRUNC_A, TEST_ACH_SUMM_TRUNC,
                         ACHIEVEMENT_CRITERIA_TYPE_TOTAL_DAMAGE_RECEIVED, 0, 100));
        sAchievementCriteriaStore.SetEntry(TEST_CRIT_SUMM_TRUNC_B,
            MakeCriteria(TEST_CRIT_SUMM_TRUNC_B, TEST_ACH_SUMM_TRUNC,
                         ACHIEVEMENT_CRITERIA_TYPE_TOTAL_HEALING_RECEIVED, 0, 100));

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

        void TearDown() override
        {
            AchievementPacketCapture::Capturing = false;
            CriteriaSaveHookCapture::Capturing = false;
            IntegrationTestFixture::TearDown();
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

TEST_F(AchievementCriteriaCountersTest, OnlyMoneyStatisticsHaveALimit)
{
    AchievementPacketCapture::EnsureRegistered();
    AchievementPacketCapture::Sent.clear();
    AchievementPacketCapture::Capturing = true;

    TestPlayer* player = CreateTestPlayer(6, "StatCounterTester", SEC_PLAYER);
    player->SetRaceForTest(RACE_HUMAN);
    AchievementMgr* mgr = player->GetAchievementMgr();

    player->UpdateAchievementCriteria(ACHIEVEMENT_CRITERIA_TYPE_DAMAGE_DONE, 3000000000u);
    AchievementPacketCapture::Sent.clear();
    player->UpdateAchievementCriteria(ACHIEVEMENT_CRITERIA_TYPE_DAMAGE_DONE, 2000000000u);

    CriteriaProgress* dmg = mgr->GetCriteriaProgress(sAchievementCriteriaStore.LookupEntry(TEST_CRIT_DMG_STAT));
    ASSERT_NE(dmg, nullptr);
    EXPECT_EQ(dmg->counter, 5000000000ULL);
    ASSERT_EQ(AchievementPacketCapture::Sent.size(), 1u);
    {
        WorldPacket pkt = AchievementPacketCapture::Sent[0];
        EXPECT_EQ(pkt.GetOpcode(), SMSG_CRITERIA_UPDATE);
        uint32 criteriaId = 0;
        uint64 packedCounter = 0;
        pkt >> criteriaId;
        pkt.readPackGUID(packedCounter);
        EXPECT_EQ(criteriaId, TEST_CRIT_DMG_STAT);
        EXPECT_EQ(packedCounter, 5000000000ULL);
    }

    // The client shows an amount of money above INT32_MAX as a negative one
    player->UpdateAchievementCriteria(ACHIEVEMENT_CRITERIA_TYPE_LOOT_MONEY, 2000000000u);
    AchievementPacketCapture::Sent.clear();
    player->UpdateAchievementCriteria(ACHIEVEMENT_CRITERIA_TYPE_LOOT_MONEY, 2000000000u);
    CriteriaProgress const* gold = mgr->GetCriteriaProgress(sAchievementCriteriaStore.LookupEntry(TEST_CRIT_GOLD_STAT));
    ASSERT_NE(gold, nullptr);
    EXPECT_EQ(gold->counter, uint64(std::numeric_limits<int32>::max()));
    ASSERT_EQ(AchievementPacketCapture::Sent.size(), 1u);
    {
        WorldPacket pkt = AchievementPacketCapture::Sent[0];
        uint32 criteriaId = 0;
        uint64 packedCounter = 0;
        pkt >> criteriaId;
        pkt.readPackGUID(packedCounter);
        EXPECT_EQ(criteriaId, TEST_CRIT_GOLD_STAT);
        EXPECT_EQ(packedCounter, uint64(std::numeric_limits<int32>::max()));
    }
}

TEST_F(AchievementCriteriaCountersTest, AllAchievementDataAndInspectEncode64BitCounter)
{
    AchievementPacketCapture::EnsureRegistered();
    TestPlayer* target = CreateTestPlayer(7, "InspectTarget", SEC_PLAYER);
    target->SetRaceForTest(RACE_HUMAN);
    TestPlayer* inspector = CreateTestPlayer(8, "Inspector", SEC_PLAYER);
    inspector->SetRaceForTest(RACE_HUMAN);

    target->UpdateAchievementCriteria(ACHIEVEMENT_CRITERIA_TYPE_DAMAGE_DONE, 3000000000u);
    target->UpdateAchievementCriteria(ACHIEVEMENT_CRITERIA_TYPE_DAMAGE_DONE, 2000000000u);

    AchievementPacketCapture::Sent.clear();
    AchievementPacketCapture::Capturing = true;
    target->GetAchievementMgr()->SendAllAchievementData();
    target->GetAchievementMgr()->SendRespondInspectAchievements(inspector);

    ASSERT_EQ(AchievementPacketCapture::Sent.size(), 2u);
    EXPECT_EQ(AchievementPacketCapture::Sent[0].GetOpcode(), SMSG_ALL_ACHIEVEMENT_DATA);
    EXPECT_EQ(AchievementPacketCapture::Sent[1].GetOpcode(), SMSG_RESPOND_INSPECT_ACHIEVEMENTS);

    uint64 selfCounter = 0;
    uint64 inspectCounter = 0;
    EXPECT_TRUE(FindCriteriaCounterInAllData(AchievementPacketCapture::Sent[0], false, TEST_CRIT_DMG_STAT,
                                             selfCounter));
    EXPECT_TRUE(FindCriteriaCounterInAllData(AchievementPacketCapture::Sent[1], true, TEST_CRIT_DMG_STAT,
                                             inspectCounter));
    EXPECT_EQ(selfCounter, 5000000000ULL);
    EXPECT_EQ(inspectCounter, 5000000000ULL);
}

TEST_F(AchievementCriteriaCountersTest, LoadAndSaveRoundTrip64BitCounter)
{
    CriteriaSaveHookCapture::EnsureRegistered();
    CharacterDatabase.InitPreparedStatementSizesForTest(MAX_CHARACTERDATABASE_STATEMENTS, 32);

    TestPlayer* player = CreateTestPlayer(9, "RoundTripTester", SEC_PLAYER);
    player->SetRaceForTest(RACE_HUMAN);
    AchievementMgr* mgr = player->GetAchievementMgr();

    uint32 const savedAt = uint32(GameTime::GetGameTime().count());
    mgr->LoadFromDB(nullptr, std::make_shared<CounterProgressResultSet>(TEST_CRIT_DMG_STAT, 5000000000ULL, savedAt),
                    nullptr);

    CriteriaProgress const* progress =
        mgr->GetCriteriaProgress(sAchievementCriteriaStore.LookupEntry(TEST_CRIT_DMG_STAT));
    ASSERT_NE(progress, nullptr);
    EXPECT_EQ(progress->counter, 5000000000ULL);

    player->UpdateAchievementCriteria(ACHIEVEMENT_CRITERIA_TYPE_DAMAGE_DONE, 100u);
    EXPECT_EQ(progress->counter, 5000000100ULL);

    CriteriaSaveHookCapture::Saved.clear();
    CriteriaSaveHookCapture::Capturing = true;
    CharacterDatabaseTransaction trans = CharacterDatabase.BeginTransaction();
    mgr->SaveToDB(trans);

    bool foundInsert = false;
    for (SQLElementData const& elem : trans->GetQueriesForTest())
    {
        if (elem.type != SQL_ELEMENT_PREPARED)
            continue;

        PreparedStatementBase* stmt = std::get<PreparedStatementBase*>(elem.element);
        if (!stmt || stmt->GetIndex() != uint32(CHAR_INS_CHAR_ACHIEVEMENT_PROGRESS))
            continue;

        auto const& params = stmt->GetParameters();
        ASSERT_GE(params.size(), 4u);
        ASSERT_TRUE(std::holds_alternative<uint64>(params[2].data));
        EXPECT_EQ(std::get<uint64>(params[2].data), 5000000100ULL);
        foundInsert = true;
    }

    EXPECT_TRUE(foundInsert);
    ASSERT_EQ(CriteriaSaveHookCapture::Saved.size(), 1u);
    EXPECT_EQ(CriteriaSaveHookCapture::Saved[0].first, TEST_CRIT_DMG_STAT);
    EXPECT_EQ(CriteriaSaveHookCapture::Saved[0].second, 5000000100ULL);
}

TEST_F(AchievementCriteriaCountersTest, SummAchievementDoesNotTruncate64BitCounters)
{
    uint32 const savedAt = uint32(GameTime::GetGameTime().count());

    // Low 32 bits are 0; truncating the sum to uint32 would see 0 + 1 < 100 and miss completion.
    TestPlayer* truncPlayer = CreateTestPlayer(10, "SummTruncTester", SEC_PLAYER);
    truncPlayer->SetRaceForTest(RACE_HUMAN);
    AchievementMgr* truncMgr = truncPlayer->GetAchievementMgr();
    truncMgr->LoadFromDB(nullptr,
                         std::make_shared<CounterProgressResultSet>(TEST_CRIT_SUMM_TRUNC_A, 0x100000000ULL, savedAt),
                         nullptr);
    truncPlayer->UpdateAchievementCriteria(ACHIEVEMENT_CRITERIA_TYPE_TOTAL_HEALING_RECEIVED, 1u);
    EXPECT_TRUE(truncMgr->HasAchieved(TEST_ACH_SUMM_TRUNC));
}

TEST_F(AchievementCriteriaCountersTest, StoredMoneyStatisticIsCappedOnLoad)
{
    TestPlayer* player = CreateTestPlayer(11, "MoneyLoadTester", SEC_PLAYER);
    player->SetRaceForTest(RACE_HUMAN);
    AchievementMgr* mgr = player->GetAchievementMgr();

    uint32 const savedAt = uint32(GameTime::GetGameTime().count());
    uint64 const aboveLimit = uint64(std::numeric_limits<int32>::max()) + 1000ULL;
    mgr->LoadFromDB(nullptr, std::make_shared<CounterProgressResultSet>(TEST_CRIT_GOLD_STAT, aboveLimit, savedAt),
                    nullptr);

    CriteriaProgress const* gold = mgr->GetCriteriaProgress(sAchievementCriteriaStore.LookupEntry(TEST_CRIT_GOLD_STAT));
    ASSERT_NE(gold, nullptr);
    EXPECT_EQ(gold->counter, uint64(std::numeric_limits<int32>::max()));
}

TEST_F(AchievementCriteriaCountersTest, FirstMoneyStatisticAmountIsCapped)
{
    TestPlayer* player = CreateTestPlayer(12, "FirstMoneyTester", SEC_PLAYER);
    player->SetRaceForTest(RACE_HUMAN);
    AchievementMgr* mgr = player->GetAchievementMgr();

    uint32 const aboveLimit = uint32(std::numeric_limits<int32>::max()) + 1000u;
    player->UpdateAchievementCriteria(ACHIEVEMENT_CRITERIA_TYPE_LOOT_MONEY, aboveLimit);

    CriteriaProgress const* gold = mgr->GetCriteriaProgress(sAchievementCriteriaStore.LookupEntry(TEST_CRIT_GOLD_STAT));
    ASSERT_NE(gold, nullptr);
    EXPECT_EQ(gold->counter, uint64(std::numeric_limits<int32>::max()));
}

TEST_F(AchievementCriteriaCountersTest, StatisticCounterStopsAtMaximumWithoutWrapping)
{
    TestPlayer* player = CreateTestPlayer(13, "MaxCounterTester", SEC_PLAYER);
    player->SetRaceForTest(RACE_HUMAN);
    AchievementMgr* mgr = player->GetAchievementMgr();

    uint32 const savedAt = uint32(GameTime::GetGameTime().count());
    uint64 const maxCounter = std::numeric_limits<uint64>::max();
    mgr->LoadFromDB(nullptr, std::make_shared<CounterProgressResultSet>(TEST_CRIT_DMG_STAT, maxCounter, savedAt),
                    nullptr);

    player->UpdateAchievementCriteria(ACHIEVEMENT_CRITERIA_TYPE_DAMAGE_DONE, 100u);

    CriteriaProgress const* dmg = mgr->GetCriteriaProgress(sAchievementCriteriaStore.LookupEntry(TEST_CRIT_DMG_STAT));
    ASSERT_NE(dmg, nullptr);
    EXPECT_EQ(dmg->counter, maxCounter);
}
