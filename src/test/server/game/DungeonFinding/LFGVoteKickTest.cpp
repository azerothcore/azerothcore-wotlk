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

#include "DatabaseEnv.h"
#include "LFGMgr.h"
#include "IntegrationTestFixture.h"
#include "gtest/gtest.h"
#include <vector>

namespace
{
class LFGVoteKickTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        CharacterDatabase.InitPreparedStatementSizesForTest(MAX_CHARACTERDATABASE_STATEMENTS);
    }

    void TearDown() override
    {
        while (SQLOperation* operation = CharacterDatabase.PopQueuedOperationForTest())
            delete operation;

        sLFGMgr->RemoveGroupData(GroupGuid);
        IntegrationTestFixture::TearDown();
    }

    // The first member starts the vote, the last one is the target
    void StartVote(uint8 memberCount)
    {
        for (uint8 i = 0; i < memberCount; ++i)
        {
            ObjectGuid const guid = ObjectGuid::Create<HighGuid::Player>(9301 + i);
            sLFGMgr->SetGroup(guid, GroupGuid);
            sLFGMgr->AddPlayerToGroup(GroupGuid, guid);
            Members.push_back(guid);
        }

        sLFGMgr->InitBoot(GroupGuid, Members.front(), Members.back(), "reason");
    }

    // What LFGGroupScript::OnRemoveMember does
    void LeaveGroup(ObjectGuid guid)
    {
        sLFGMgr->LeaveLfg(guid);
        sLFGMgr->SetGroup(guid, ObjectGuid::Empty);
        sLFGMgr->RemovePlayerFromGroup(GroupGuid, guid);
    }

    ObjectGuid const GroupGuid = ObjectGuid::Create<HighGuid::Group>(9300);
    std::vector<ObjectGuid> Members;
};
}

TEST_F(LFGVoteKickTest, VoteOfFourEndsWhenItCannotPassAnymore)
{
    StartVote(4);
    ASSERT_EQ(sLFGMgr->GetState(GroupGuid), lfg::LFG_STATE_BOOT);

    // Three of four must agree, and the target never does
    sLFGMgr->UpdateBoot(Members[1], false);
    EXPECT_EQ(sLFGMgr->GetState(GroupGuid), lfg::LFG_STATE_DUNGEON);
}

TEST_F(LFGVoteKickTest, TargetIsBackInTheDungeonAfterAFailedVote)
{
    StartVote(5);
    sLFGMgr->UpdateBoot(Members[1], false);
    ASSERT_EQ(sLFGMgr->GetState(GroupGuid), lfg::LFG_STATE_BOOT);

    sLFGMgr->UpdateBoot(Members[2], false);
    EXPECT_EQ(sLFGMgr->GetState(GroupGuid), lfg::LFG_STATE_DUNGEON);
    EXPECT_EQ(sLFGMgr->GetState(Members.back()), lfg::LFG_STATE_DUNGEON);
}

TEST_F(LFGVoteKickTest, MemberWhoLeavesIsNotPartOfTheVote)
{
    StartVote(5);
    ObjectGuid const leaver = Members[1];
    LeaveGroup(leaver);
    ASSERT_EQ(sLFGMgr->GetState(GroupGuid), lfg::LFG_STATE_BOOT);

    // Four are left, so one more vote against it ends the vote
    sLFGMgr->UpdateBoot(Members[2], false);
    EXPECT_EQ(sLFGMgr->GetState(GroupGuid), lfg::LFG_STATE_DUNGEON);
    EXPECT_EQ(sLFGMgr->GetState(leaver), lfg::LFG_STATE_NONE);
}

TEST_F(LFGVoteKickTest, VoteEndsWhenTheTargetLeaves)
{
    StartVote(5);
    LeaveGroup(Members.back());
    EXPECT_EQ(sLFGMgr->GetState(GroupGuid), lfg::LFG_STATE_DUNGEON);
    EXPECT_EQ(sLFGMgr->GetState(Members[1]), lfg::LFG_STATE_DUNGEON);
    EXPECT_EQ(sLFGMgr->GetState(Members.back()), lfg::LFG_STATE_NONE);
}

TEST_F(LFGVoteKickTest, OpenVoteEndsWithTheDungeon)
{
    StartVote(5);
    sLFGMgr->FinishDungeon(GroupGuid, sLFGMgr->GetDungeon(GroupGuid), nullptr);
    ASSERT_EQ(sLFGMgr->GetState(GroupGuid), lfg::LFG_STATE_FINISHED_DUNGEON);

    // Would have ended the vote
    sLFGMgr->UpdateBoot(Members[1], false);
    sLFGMgr->UpdateBoot(Members[2], false);
    EXPECT_EQ(sLFGMgr->GetState(GroupGuid), lfg::LFG_STATE_FINISHED_DUNGEON);
    for (ObjectGuid const& member : Members)
        EXPECT_EQ(sLFGMgr->GetState(member), lfg::LFG_STATE_FINISHED_DUNGEON);
}
