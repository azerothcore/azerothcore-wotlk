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
#include "DBCStores.h"
#include "DBCStructure.h"
#include "IntegrationTestFixture.h"
#include "SharedDefines.h"
#include "TestPlayer.h"
#include "gtest/gtest.h"
#include <cstring>

namespace
{
    constexpr uint32 ACHIEVEMENT_FOR_THE_CHILDREN = 1793;
    constexpr uint32 ACHIEVEMENT_FACTION_TITLE    = 870;

    constexpr uint32 TITLE_PATRON                 = 138;
    constexpr uint32 TITLE_MATRON                 = 137;
    constexpr uint32 TITLE_OF_THE_ALLIANCE        = 126;
    constexpr uint32 TITLE_OF_THE_HORDE           = 127;

    constexpr uint32 RACE_TEAM_ID_HORDE           = 1;
    constexpr uint32 RACE_TEAM_ID_ALLIANCE        = 7;

    ChrRacesEntry* MakeRaceEntry(uint32 raceId, uint32 teamId)
    {
        auto* entry = new ChrRacesEntry{};
        std::memset(entry, 0, sizeof(ChrRacesEntry));
        entry->RaceID = raceId;
        entry->TeamID = teamId;
        return entry;
    }

    class AchievementTitleRewardTest : public IntegrationTestFixture
    {
    protected:
        void SetUp() override
        {
            IntegrationTestFixture::SetUp();

            // the store owns its entries
            sChrRacesStore.SetEntry(RACE_HUMAN, MakeRaceEntry(RACE_HUMAN, RACE_TEAM_ID_ALLIANCE));
            sChrRacesStore.SetEntry(RACE_ORC, MakeRaceEntry(RACE_ORC, RACE_TEAM_ID_HORDE));
        }

        void TearDown() override
        {
            sChrRacesStore.SetEntry(RACE_HUMAN, nullptr);
            sChrRacesStore.SetEntry(RACE_ORC, nullptr);

            IntegrationTestFixture::TearDown();
        }
    };
}

TEST_F(AchievementTitleRewardTest, ForTheChildrenUsesGenderNotFaction)
{
    AchievementEntry forTheChildren{};
    std::memset(&forTheChildren, 0, sizeof(AchievementEntry));
    forTheChildren.ID = ACHIEVEMENT_FOR_THE_CHILDREN;

    AchievementReward genderReward{};
    genderReward.titleId[0] = TITLE_PATRON;
    genderReward.titleId[1] = TITLE_MATRON;

    AchievementEntry factionAch{};
    std::memset(&factionAch, 0, sizeof(AchievementEntry));
    factionAch.ID = ACHIEVEMENT_FACTION_TITLE;

    AchievementReward factionReward{};
    factionReward.titleId[TEAM_ALLIANCE] = TITLE_OF_THE_ALLIANCE;
    factionReward.titleId[TEAM_HORDE] = TITLE_OF_THE_HORDE;

    // Female Alliance: must receive Matron (137), not Patron (138).
    TestPlayer* femaleAlliance = CreateTestPlayer(10, "FemaleHuman", SEC_PLAYER);
    femaleAlliance->SetRaceForTest(RACE_HUMAN);
    femaleAlliance->SetByteValue(PLAYER_BYTES_3, PLAYER_BYTES_3_OFFSET_GENDER, GENDER_FEMALE);
    EXPECT_EQ(femaleAlliance->GetAchievementMgr()->GetRewardTitleId(&forTheChildren, &genderReward), TITLE_MATRON);
    EXPECT_EQ(femaleAlliance->GetAchievementMgr()->GetRewardTitleId(&factionAch, &factionReward),
              TITLE_OF_THE_ALLIANCE);

    // Male Horde before SetFactionForRace (m_team still default TEAM_ALLIANCE, as during LoadFromDB):
    // must receive Patron (138) for 1793 and Horde title (127) for faction achievements.
    TestPlayer* maleHorde = CreateTestPlayer(11, "MaleOrc", SEC_PLAYER);
    maleHorde->SetRaceForTest(RACE_ORC);
    maleHorde->SetByteValue(PLAYER_BYTES_3, PLAYER_BYTES_3_OFFSET_GENDER, GENDER_MALE);
    EXPECT_EQ(maleHorde->GetAchievementMgr()->GetRewardTitleId(&forTheChildren, &genderReward), TITLE_PATRON);
    EXPECT_EQ(maleHorde->GetAchievementMgr()->GetRewardTitleId(&factionAch, &factionReward), TITLE_OF_THE_HORDE);

    // Male Alliance and Female Horde match both gender and faction.
    TestPlayer* maleAlliance = CreateTestPlayer(12, "MaleHuman", SEC_PLAYER);
    maleAlliance->SetRaceForTest(RACE_HUMAN);
    maleAlliance->SetByteValue(PLAYER_BYTES_3, PLAYER_BYTES_3_OFFSET_GENDER, GENDER_MALE);
    EXPECT_EQ(maleAlliance->GetAchievementMgr()->GetRewardTitleId(&forTheChildren, &genderReward), TITLE_PATRON);

    TestPlayer* femaleHorde = CreateTestPlayer(13, "FemaleOrc", SEC_PLAYER);
    femaleHorde->SetRaceForTest(RACE_ORC);
    femaleHorde->SetByteValue(PLAYER_BYTES_3, PLAYER_BYTES_3_OFFSET_GENDER, GENDER_FEMALE);
    EXPECT_EQ(femaleHorde->GetAchievementMgr()->GetRewardTitleId(&forTheChildren, &genderReward), TITLE_MATRON);

    // the model of a shapeshift form changes only the gender of the unit
    femaleAlliance->SetByteValue(UNIT_FIELD_BYTES_0, 2, GENDER_MALE);
    EXPECT_EQ(femaleAlliance->GetAchievementMgr()->GetRewardTitleId(&forTheChildren, &genderReward), TITLE_MATRON);
    femaleAlliance->SetByteValue(UNIT_FIELD_BYTES_0, 2, GENDER_NONE);
    EXPECT_EQ(femaleAlliance->GetAchievementMgr()->GetRewardTitleId(&forTheChildren, &genderReward), TITLE_MATRON);
}
