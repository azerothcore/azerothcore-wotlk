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

#include "WhoListCacheMgr.h"
#include "gtest/gtest.h"
#include <string>
#include <utility>

TEST(WhoListCacheMgrTest, PlayerInfoMoveConstructionPreservesFields)
{
    ObjectGuid const guid = ObjectGuid::Create<HighGuid::Player>(42);
    std::wstring widePlayer = L"arthas";
    std::wstring wideGuild = L"silver hand";
    std::string player = "Arthas";
    std::string guild = "Silver Hand";

    WhoListPlayerInfo info(guid, TEAM_ALLIANCE, SEC_PLAYER, 80, CLASS_PALADIN, RACE_HUMAN, 4395, GENDER_MALE, true,
        std::move(widePlayer), std::move(wideGuild), std::move(player), std::move(guild));

    EXPECT_EQ(info.GetGuid(), guid);
    EXPECT_EQ(info.GetTeamId(), TEAM_ALLIANCE);
    EXPECT_EQ(info.GetSecurity(), SEC_PLAYER);
    EXPECT_EQ(info.GetLevel(), 80u);
    EXPECT_EQ(info.GetClass(), CLASS_PALADIN);
    EXPECT_EQ(info.GetRace(), RACE_HUMAN);
    EXPECT_EQ(info.GetZoneId(), 4395u);
    EXPECT_EQ(info.GetGender(), GENDER_MALE);
    EXPECT_TRUE(info.IsVisible());
    EXPECT_EQ(info.GetWidePlayerName(), L"arthas");
    EXPECT_EQ(info.GetWideGuildName(), L"silver hand");
    EXPECT_EQ(info.GetPlayerName(), "Arthas");
    EXPECT_EQ(info.GetGuildName(), "Silver Hand");
}

TEST(WhoListCacheMgrTest, LazyRefreshSkipsIdleAndEnforcesFiveSecondCadence)
{
    TimePoint const t0 = TimePoint(Seconds(1000));

    // Seed an initial known state at t0
    sWhoListCacheMgr->Update(t0);
    EXPECT_FALSE(sWhoListCacheMgr->IsQueryRequested());
    EXPECT_FALSE(sWhoListCacheMgr->NeedsRefresh(t0));
    EXPECT_FALSE(sWhoListCacheMgr->NeedsRefresh(t0 + Milliseconds(4999)));
    EXPECT_TRUE(sWhoListCacheMgr->NeedsRefresh(t0 + WhoListCacheMgr::UPDATE_INTERVAL));

    // Idle server: even long after 5 seconds, no rebuild happens without a query request
    EXPECT_FALSE(sWhoListCacheMgr->UpdateIfRequested(t0 + Seconds(60)));
    EXPECT_TRUE(sWhoListCacheMgr->NeedsRefresh(t0 + Seconds(60)));

    // Query within the 5-second freshness window does not trigger a rebuild and clears the request flag
    sWhoListCacheMgr->MarkQueryRequested();
    EXPECT_TRUE(sWhoListCacheMgr->IsQueryRequested());
    EXPECT_FALSE(sWhoListCacheMgr->UpdateIfRequested(t0 + Seconds(3)));
    EXPECT_FALSE(sWhoListCacheMgr->IsQueryRequested());

    // Query at exactly the 5-second mark triggers a single rebuild and resets freshness
    sWhoListCacheMgr->MarkQueryRequested();
    TimePoint const t1 = t0 + WhoListCacheMgr::UPDATE_INTERVAL;
    EXPECT_TRUE(sWhoListCacheMgr->UpdateIfRequested(t1));
    EXPECT_FALSE(sWhoListCacheMgr->IsQueryRequested());
    EXPECT_FALSE(sWhoListCacheMgr->NeedsRefresh(t1));
    EXPECT_FALSE(sWhoListCacheMgr->NeedsRefresh(t1 + Seconds(4)));

    // Reading GetWhoList() also marks a query request so future stale checks refresh lazily
    (void)sWhoListCacheMgr->GetWhoList();
    EXPECT_TRUE(sWhoListCacheMgr->IsQueryRequested());
    EXPECT_FALSE(sWhoListCacheMgr->UpdateIfRequested(t1 + Seconds(2)));
    EXPECT_FALSE(sWhoListCacheMgr->IsQueryRequested());

    (void)sWhoListCacheMgr->GetWhoList();
    TimePoint const t2 = t1 + Seconds(10);
    EXPECT_TRUE(sWhoListCacheMgr->UpdateIfRequested(t2));
    EXPECT_FALSE(sWhoListCacheMgr->NeedsRefresh(t2));
}
