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
#include "Common.h"
#include "DBCEnums.h"
#include "DBCStores.h"
#include "DBCStructure.h"
#include "gtest/gtest.h"
#include "IntegrationTestFixture.h"
#include "Opcodes.h"
#include "ScriptDefines/ServerScript.h"
#include "TestPlayer.h"
#include "WorldPacket.h"
#include <cstring>
#include <vector>

namespace
{
    constexpr uint32 TEST_ACH_TIMED_EVENT      = 971001;
    constexpr uint32 TEST_ACH_TIMED_BG         = 971002;
    constexpr uint32 TEST_ACH_UNTIMED          = 971003;

    constexpr uint32 TEST_CRIT_TIMED_EVENT     = 971101;
    constexpr uint32 TEST_CRIT_TIMED_BG        = 971102;
    constexpr uint32 TEST_CRIT_UNTIMED         = 971103;

    constexpr uint32 TEST_EVENT_START          = 971201;
    constexpr uint32 TEST_BG_EVENT_START       = 971202;
    constexpr uint32 TEST_BG_MAP_ID            = 529;
    constexpr uint32 TEST_ITEM_ID              = 971301;
    constexpr uint32 TEST_TIMED_LIMIT_SEC      = 120;
    constexpr uint32 TEST_BG_TIMED_LIMIT_SEC   = 360;

    struct CriteriaUpdatePacket
    {
        uint32 criteriaId = 0;
        uint64 counter = 0;
        uint64 playerGuid = 0;
        uint32 flags = 0;
        uint32 date = 0;
        uint32 timeElapsed = 0;
        uint32 timeElapsed2 = 0;
    };

    CriteriaUpdatePacket ParseCriteriaUpdate(WorldPacket pkt)
    {
        CriteriaUpdatePacket out;
        pkt.rpos(0);
        pkt >> out.criteriaId;
        pkt.readPackGUID(out.counter);
        pkt.readPackGUID(out.playerGuid);
        pkt >> out.flags;
        out.date = pkt.ReadPackedTime();
        pkt >> out.timeElapsed;
        pkt >> out.timeElapsed2;
        return out;
    }

    class TimedCriteriaPacketCapture : public ServerScript
    {
    public:
        TimedCriteriaPacketCapture() : ServerScript("TimedCriteriaPacketCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

        void OnPacketSent(WorldSession* /*session*/, WorldPacket const& packet) override
        {
            if (!Capturing)
                return;

            uint16 const opcode = packet.GetOpcode();
            if (opcode == SMSG_CRITERIA_UPDATE || opcode == SMSG_CRITERIA_DELETED)
                Sent.push_back(packet);
        }

        static void EnsureRegistered()
        {
            if (!Instance)
                Instance = new TimedCriteriaPacketCapture();
        }

        inline static TimedCriteriaPacketCapture* Instance = nullptr;
        inline static bool Capturing = false;
        inline static std::vector<WorldPacket> Sent;
    };

    AchievementEntry* MakeAchievement(uint32 id)
    {
        auto* ach = new AchievementEntry{};
        std::memset(ach, 0, sizeof(AchievementEntry));
        ach->ID = id;
        ach->requiredFaction = ACHIEVEMENT_FACTION_ANY;
        ach->mapID = -1;
        return ach;
    }

    void EnsureTimedTestData()
    {
        static bool initialized = false;
        if (initialized)
            return;

        initialized = true;

        sAchievementStore.SetEntry(TEST_ACH_TIMED_EVENT, MakeAchievement(TEST_ACH_TIMED_EVENT));
        sAchievementStore.SetEntry(TEST_ACH_TIMED_BG, MakeAchievement(TEST_ACH_TIMED_BG));
        sAchievementStore.SetEntry(TEST_ACH_UNTIMED, MakeAchievement(TEST_ACH_UNTIMED));

        auto* timedEvent = new AchievementCriteriaEntry{};
        std::memset(timedEvent, 0, sizeof(AchievementCriteriaEntry));
        timedEvent->ID = TEST_CRIT_TIMED_EVENT;
        timedEvent->referredAchievement = TEST_ACH_TIMED_EVENT;
        timedEvent->requiredType = ACHIEVEMENT_CRITERIA_TYPE_USE_ITEM;
        timedEvent->use_item.itemID = TEST_ITEM_ID;
        timedEvent->use_item.itemCount = 10;
        timedEvent->timedType = ACHIEVEMENT_TIMED_TYPE_EVENT;
        timedEvent->timerStartEvent = TEST_EVENT_START;
        timedEvent->timeLimit = TEST_TIMED_LIMIT_SEC;
        sAchievementCriteriaStore.SetEntry(TEST_CRIT_TIMED_EVENT, timedEvent);

        auto* timedBg = new AchievementCriteriaEntry{};
        std::memset(timedBg, 0, sizeof(AchievementCriteriaEntry));
        timedBg->ID = TEST_CRIT_TIMED_BG;
        timedBg->referredAchievement = TEST_ACH_TIMED_BG;
        timedBg->requiredType = ACHIEVEMENT_CRITERIA_TYPE_WIN_BG;
        timedBg->win_bg.bgMapID = TEST_BG_MAP_ID;
        timedBg->win_bg.winCount = 1;
        timedBg->additionalRequirements[0].additionalRequirement_type = ACHIEVEMENT_CRITERIA_CONDITION_BG_MAP;
        timedBg->additionalRequirements[0].additionalRequirement_value = TEST_BG_MAP_ID;
        timedBg->timedType = ACHIEVEMENT_TIMED_TYPE_EVENT;
        timedBg->timerStartEvent = TEST_BG_EVENT_START;
        timedBg->timeLimit = TEST_BG_TIMED_LIMIT_SEC;
        sAchievementCriteriaStore.SetEntry(TEST_CRIT_TIMED_BG, timedBg);

        auto* untimed = new AchievementCriteriaEntry{};
        std::memset(untimed, 0, sizeof(AchievementCriteriaEntry));
        untimed->ID = TEST_CRIT_UNTIMED;
        untimed->referredAchievement = TEST_ACH_UNTIMED;
        untimed->requiredType = ACHIEVEMENT_CRITERIA_TYPE_USE_ITEM;
        untimed->use_item.itemID = TEST_ITEM_ID;
        untimed->use_item.itemCount = 10;
        sAchievementCriteriaStore.SetEntry(TEST_CRIT_UNTIMED, untimed);

        sAchievementMgr->LoadAchievementCriteriaList();
    }

    class TimedCriteriaClearTest : public IntegrationTestFixture
    {
    protected:
        void SetUp() override
        {
            IntegrationTestFixture::SetUp();
            EnsureTimedTestData();
            TimedCriteriaPacketCapture::EnsureRegistered();
            TimedCriteriaPacketCapture::Sent.clear();
            TimedCriteriaPacketCapture::Capturing = false;
        }

        void TearDown() override
        {
            TimedCriteriaPacketCapture::Capturing = false;
            TimedCriteriaPacketCapture::Sent.clear();
            IntegrationTestFixture::TearDown();
        }
    };
}

TEST_F(TimedCriteriaClearTest, StoppingTimedCriteriaSendsExpiredUpdateAndAllowsRestart)
{
    TestPlayer* player = CreateTestPlayer(1, "TimedStopper", SEC_PLAYER);
    AchievementMgr* mgr = player->GetAchievementMgr();
    AchievementCriteriaEntry const* timed = sAchievementCriteriaStore.LookupEntry(TEST_CRIT_TIMED_EVENT);
    AchievementCriteriaEntry const* untimed = sAchievementCriteriaStore.LookupEntry(TEST_CRIT_UNTIMED);
    ASSERT_NE(timed, nullptr);
    ASSERT_NE(untimed, nullptr);

    // Start the timed criteria and record partial progress on both timed and untimed criteria.
    mgr->StartTimedAchievement(ACHIEVEMENT_TIMED_TYPE_EVENT, TEST_EVENT_START);
    mgr->UpdateAchievementCriteria(ACHIEVEMENT_CRITERIA_TYPE_USE_ITEM, TEST_ITEM_ID);
    mgr->UpdateAchievementCriteria(ACHIEVEMENT_CRITERIA_TYPE_USE_ITEM, TEST_ITEM_ID);
    ASSERT_NE(mgr->GetCriteriaProgress(timed), nullptr);
    EXPECT_EQ(mgr->GetCriteriaProgress(timed)->counter, 2u);
    ASSERT_NE(mgr->GetCriteriaProgress(untimed), nullptr);
    EXPECT_EQ(mgr->GetCriteriaProgress(untimed)->counter, 2u);

    TimedCriteriaPacketCapture::Sent.clear();
    TimedCriteriaPacketCapture::Capturing = true;

    mgr->RemoveTimedAchievement(ACHIEVEMENT_TIMED_TYPE_EVENT, TEST_EVENT_START);
    mgr->RemoveCriteriaProgress(untimed);

    TimedCriteriaPacketCapture::Capturing = false;

    ASSERT_EQ(TimedCriteriaPacketCapture::Sent.size(), 2u);

    // Stopping a timed criteria must send SMSG_CRITERIA_UPDATE with delete flag and elapsed == timeLimit
    // so the client clears both the criteria progress and the WatchFrame countdown timer.
    ASSERT_EQ(TimedCriteriaPacketCapture::Sent[0].GetOpcode(), SMSG_CRITERIA_UPDATE);
    CriteriaUpdatePacket const stopPkt = ParseCriteriaUpdate(TimedCriteriaPacketCapture::Sent[0]);
    EXPECT_EQ(stopPkt.criteriaId, TEST_CRIT_TIMED_EVENT);
    EXPECT_EQ(stopPkt.counter, 0u);
    EXPECT_EQ(stopPkt.playerGuid, player->GetGUID().GetRawValue());
    EXPECT_EQ(stopPkt.flags, 1u);
    EXPECT_EQ(stopPkt.timeElapsed, TEST_TIMED_LIMIT_SEC);
    EXPECT_EQ(stopPkt.timeElapsed2, TEST_TIMED_LIMIT_SEC);
    EXPECT_EQ(mgr->GetCriteriaProgress(timed), nullptr);

    // Untimed criteria keep using SMSG_CRITERIA_DELETED.
    EXPECT_EQ(TimedCriteriaPacketCapture::Sent[1].GetOpcode(), SMSG_CRITERIA_DELETED);
    EXPECT_EQ(mgr->GetCriteriaProgress(untimed), nullptr);

    // Starting the same timed criteria again must emit a fresh active update with flags=0 and elapsed=0.
    TimedCriteriaPacketCapture::Sent.clear();
    TimedCriteriaPacketCapture::Capturing = true;

    mgr->StartTimedAchievement(ACHIEVEMENT_TIMED_TYPE_EVENT, TEST_EVENT_START);

    TimedCriteriaPacketCapture::Capturing = false;

    ASSERT_EQ(TimedCriteriaPacketCapture::Sent.size(), 1u);
    ASSERT_EQ(TimedCriteriaPacketCapture::Sent[0].GetOpcode(), SMSG_CRITERIA_UPDATE);
    CriteriaUpdatePacket const restartPkt = ParseCriteriaUpdate(TimedCriteriaPacketCapture::Sent[0]);
    EXPECT_EQ(restartPkt.criteriaId, TEST_CRIT_TIMED_EVENT);
    EXPECT_EQ(restartPkt.counter, 0u);
    EXPECT_EQ(restartPkt.flags, 0u);
    EXPECT_EQ(restartPkt.timeElapsed, 0u);
    EXPECT_EQ(restartPkt.timeElapsed2, 0u);
}

TEST_F(TimedCriteriaClearTest, ExpiringTimedCriteriaSendsExpiredUpdate)
{
    TestPlayer* player = CreateTestPlayer(2, "TimedExpirer", SEC_PLAYER);
    AchievementMgr* mgr = player->GetAchievementMgr();
    AchievementCriteriaEntry const* timed = sAchievementCriteriaStore.LookupEntry(TEST_CRIT_TIMED_EVENT);
    ASSERT_NE(timed, nullptr);

    mgr->StartTimedAchievement(ACHIEVEMENT_TIMED_TYPE_EVENT, TEST_EVENT_START);
    mgr->UpdateAchievementCriteria(ACHIEVEMENT_CRITERIA_TYPE_USE_ITEM, TEST_ITEM_ID);
    ASSERT_NE(mgr->GetCriteriaProgress(timed), nullptr);
    EXPECT_EQ(mgr->GetCriteriaProgress(timed)->counter, 1u);

    TimedCriteriaPacketCapture::Sent.clear();
    TimedCriteriaPacketCapture::Capturing = true;

    mgr->Update(TEST_TIMED_LIMIT_SEC * IN_MILLISECONDS);

    TimedCriteriaPacketCapture::Capturing = false;

    ASSERT_EQ(TimedCriteriaPacketCapture::Sent.size(), 1u);
    ASSERT_EQ(TimedCriteriaPacketCapture::Sent[0].GetOpcode(), SMSG_CRITERIA_UPDATE);
    CriteriaUpdatePacket const expirePkt = ParseCriteriaUpdate(TimedCriteriaPacketCapture::Sent[0]);
    EXPECT_EQ(expirePkt.criteriaId, TEST_CRIT_TIMED_EVENT);
    EXPECT_EQ(expirePkt.counter, 0u);
    EXPECT_EQ(expirePkt.playerGuid, player->GetGUID().GetRawValue());
    EXPECT_EQ(expirePkt.flags, 1u);
    EXPECT_EQ(expirePkt.timeElapsed, TEST_TIMED_LIMIT_SEC);
    EXPECT_EQ(expirePkt.timeElapsed2, TEST_TIMED_LIMIT_SEC);
    EXPECT_EQ(mgr->GetCriteriaProgress(timed), nullptr);
}

TEST_F(TimedCriteriaClearTest, ConditionResetClearsTimedCriteriaAndAllowsRestart)
{
    TestPlayer* player = CreateTestPlayer(3, "TimedCondition", SEC_PLAYER);
    AchievementMgr* mgr = player->GetAchievementMgr();
    AchievementCriteriaEntry const* timedBg = sAchievementCriteriaStore.LookupEntry(TEST_CRIT_TIMED_BG);
    ASSERT_NE(timedBg, nullptr);

    mgr->StartTimedAchievement(ACHIEVEMENT_TIMED_TYPE_EVENT, TEST_BG_EVENT_START);
    ASSERT_NE(mgr->GetCriteriaProgress(timedBg), nullptr);

    TimedCriteriaPacketCapture::Sent.clear();
    TimedCriteriaPacketCapture::Capturing = true;

    mgr->ResetAchievementCriteria(ACHIEVEMENT_CRITERIA_CONDITION_BG_MAP, TEST_BG_MAP_ID, true);

    TimedCriteriaPacketCapture::Capturing = false;

    ASSERT_EQ(TimedCriteriaPacketCapture::Sent.size(), 1u);
    ASSERT_EQ(TimedCriteriaPacketCapture::Sent[0].GetOpcode(), SMSG_CRITERIA_UPDATE);
    CriteriaUpdatePacket const resetPkt = ParseCriteriaUpdate(TimedCriteriaPacketCapture::Sent[0]);
    EXPECT_EQ(resetPkt.criteriaId, TEST_CRIT_TIMED_BG);
    EXPECT_EQ(resetPkt.counter, 0u);
    EXPECT_EQ(resetPkt.flags, 1u);
    EXPECT_EQ(resetPkt.timeElapsed, TEST_BG_TIMED_LIMIT_SEC);
    EXPECT_EQ(resetPkt.timeElapsed2, TEST_BG_TIMED_LIMIT_SEC);
    EXPECT_EQ(mgr->GetCriteriaProgress(timedBg), nullptr);

    // Re-entering a matching battleground before the previous timer would have expired must start a fresh timer.
    TimedCriteriaPacketCapture::Sent.clear();
    TimedCriteriaPacketCapture::Capturing = true;

    mgr->StartTimedAchievement(ACHIEVEMENT_TIMED_TYPE_EVENT, TEST_BG_EVENT_START);

    TimedCriteriaPacketCapture::Capturing = false;

    ASSERT_EQ(TimedCriteriaPacketCapture::Sent.size(), 1u);
    ASSERT_EQ(TimedCriteriaPacketCapture::Sent[0].GetOpcode(), SMSG_CRITERIA_UPDATE);
    CriteriaUpdatePacket const restartPkt = ParseCriteriaUpdate(TimedCriteriaPacketCapture::Sent[0]);
    EXPECT_EQ(restartPkt.criteriaId, TEST_CRIT_TIMED_BG);
    EXPECT_EQ(restartPkt.flags, 0u);
    EXPECT_EQ(restartPkt.timeElapsed, 0u);
}
