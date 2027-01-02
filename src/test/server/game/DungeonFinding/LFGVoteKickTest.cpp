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
#include "CharacterDatabase.h"
#include "DatabaseEnv.h"
#include "Define.h"
#include "GameTime.h"
#include "Group.h"
#include "GroupMgr.h"
#include "LFG.h"
#include "LFGMgr.h"
#include "LFGPlayerData.h"
#include "LFGQueue.h"
#include "LFGScripts.h"
#include "ObjectAccessor.h"
#include "ObjectGuid.h"
#include "Opcodes.h"
#include "Player.h"
#include "RBAC.h"
#include "SQLOperation.h"
#include "ScriptDefines/GroupScript.h"
#include "ScriptDefines/ServerScript.h"
#include "ScriptMgr.h"
#include "SharedDefines.h"
#include "UpdateFields.h"
#include "WorldConfig.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include "TestPlayer.h"
#include "WorldMock.h"
#include <ctime>
#include <gmock/gmock.h>
#include <gtest/gtest.h>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace
{
constexpr uint32 TEST_DUNGEON = 900301;

class VoteKickPacketCapture : public ServerScript
{
public:
    VoteKickPacketCapture() : ServerScript("VoteKickPacketCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (!Capturing || !session || !session->GetPlayer())
            return;

        uint16 const opcode = packet.GetOpcode();
        if (opcode != SMSG_LFG_UPDATE_PARTY && opcode != SMSG_LFG_UPDATE_PLAYER && opcode != SMSG_GROUP_UNINVITE)
            return;

        Sent.emplace_back(session->GetPlayer()->GetGUID(), packet);
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new VoteKickPacketCapture();
    }

    inline static VoteKickPacketCapture* Instance = nullptr;
    inline static bool Capturing = false;
    inline static std::vector<std::pair<ObjectGuid, WorldPacket>> Sent;
};

class VoteKickTestGroup : public Group
{
public:
    VoteKickTestGroup(ObjectGuid::LowType groupGuidLow, Player* leader)
    {
        m_groupType = GroupType(GROUPTYPE_LFG | GROUPTYPE_LFG_RESTRICTED);
        m_guid = ObjectGuid::Create<HighGuid::Group>(groupGuidLow);
        m_leaderGuid = leader->GetGUID();
        m_leaderName = leader->GetName();
    }

    ~VoteKickTestGroup()
    {
        for (Player* player : _linked)
            if (player->GetGroup() == this)
                player->SetGroup(nullptr);
    }

    void AddTestMember(Player* player)
    {
        MemberSlot slot;
        slot.guid = player->GetGUID();
        slot.name = player->GetName();
        slot.group = 0;
        slot.flags = 0;
        slot.roles = 0;
        m_memberSlots.push_back(slot);
        SubGroupCounterIncrease(0);

        player->SetGroup(this, 0);
        _linked.push_back(player);
    }

private:
    std::vector<Player*> _linked;
};

void EnsureLfgGroupScriptRegistered()
{
    for (auto const& [id, script] : ScriptRegistry<GroupScript>::ScriptPointerList)
        if (script && script->GetName() == "LFGGroupScript")
            return;

    new lfg::LFGGroupScript();
}

uint32 CountOpcode(ObjectGuid receiver, uint16 opcode)
{
    uint32 count = 0;
    for (auto const& [guid, packet] : VoteKickPacketCapture::Sent)
        if (guid == receiver && packet.GetOpcode() == opcode)
            ++count;

    return count;
}

uint32 CountLfgUpdate(ObjectGuid receiver, uint16 opcode, lfg::LfgUpdateType updateType)
{
    uint32 count = 0;
    for (auto const& [guid, packet] : VoteKickPacketCapture::Sent)
    {
        if (guid != receiver || packet.GetOpcode() != opcode || packet.empty())
            continue;

        if (packet.contents()[0] == uint8(updateType))
            ++count;
    }

    return count;
}
}

class LFGVoteKickTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        GameTime::UpdateGameTimers();
        VoteKickPacketCapture::EnsureRegistered();
        EnsureLfgGroupScriptRegistered();
        CharacterDatabase.InitPreparedStatementSizesForTest(MAX_CHARACTERDATABASE_STATEMENTS);
        ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_LFG_MAX_KICK_COUNT)).WillByDefault(Return(3));

        _savedOptions = sLFGMgr->GetOptions();
        sLFGMgr->SetOptions(lfg::LFG_OPTION_ENABLE_DUNGEON_FINDER);

        lfg::LFGDungeonData& dungeon = sLFGMgr->LfgDungeonStore[TEST_DUNGEON];
        dungeon.id = TEST_DUNGEON;
        dungeon.type = lfg::LFG_TYPE_DUNGEON;
        dungeon.minlevel = 1;
        dungeon.maxlevel = 80;

        VoteKickPacketCapture::Sent.clear();
        VoteKickPacketCapture::Capturing = true;
    }

    void TearDown() override
    {
        VoteKickPacketCapture::Capturing = false;
        VoteKickPacketCapture::Sent.clear();

        if (GroupObj)
        {
            sGroupMgr->RemoveGroup(GroupObj.get());
            GroupObj.reset();
        }

        sLFGMgr->SetOptions(_savedOptions);

        while (SQLOperation* operation = CharacterDatabase.PopQueuedOperationForTest())
            delete operation;

        sLFGMgr->RoleChecksStore.erase(GroupGuid);
        sLFGMgr->ProposalsStore.clear();
        sLFGMgr->QueuesStore.clear();
        sLFGMgr->RemoveGroupData(GroupGuid);
        sLFGMgr->LfgDungeonStore.erase(TEST_DUNGEON);
        for (ObjectGuid const& guid : Members)
            sLFGMgr->PlayersStore.erase(guid);
        for (ObjectGuid const& guid : ExtraPlayers)
            sLFGMgr->PlayersStore.erase(guid);
        for (TestPlayer* player : AddedPlayers)
            ObjectAccessor::RemoveObject<Player>(player);
        AddedPlayers.clear();

        IntegrationTestFixture::TearDown();
    }

    TestPlayer* CreateDungeonPlayer(ObjectGuid::LowType guidLow, std::string const& name, uint8 playerClass)
    {
        TestPlayer* player = CreateTestPlayer(guidLow, name);
        player->SetName(name);
        player->setTeamId(TEAM_ALLIANCE);
        player->SetByteValue(UNIT_FIELD_BYTES_0, 1, playerClass);
        auto& permissions = const_cast<rbac::RBACPermissionContainer&>(
            player->GetSession()->GetRBACData()->GetPermissions());
        permissions.insert(rbac::RBAC_PERM_JOIN_DUNGEON_FINDER);
        ObjectAccessor::AddObject<Player>(player);
        AddedPlayers.push_back(player);
        return player;
    }

    // The first member starts the vote, the last one is the target
    void StartVote(uint8 memberCount)
    {
        sLFGMgr->SetState(GroupGuid, lfg::LFG_STATE_DUNGEON);
        for (uint8 i = 0; i < memberCount; ++i)
        {
            ObjectGuid const guid = ObjectGuid::Create<HighGuid::Player>(9301 + i);
            sLFGMgr->SetGroup(guid, GroupGuid);
            sLFGMgr->AddPlayerToGroup(GroupGuid, guid);
            sLFGMgr->SetState(guid, lfg::LFG_STATE_DUNGEON);
            Members.push_back(guid);
        }

        sLFGMgr->InitBoot(GroupGuid, Members.front(), Members.back(), "reason");
    }

    void SetupFourPlayerDungeon(std::vector<TestPlayer*>& players)
    {
        uint8 const classes[4] = { CLASS_PRIEST, CLASS_WARRIOR, CLASS_WARRIOR, CLASS_WARRIOR };
        sLFGMgr->SetDungeon(GroupGuid, TEST_DUNGEON);
        sLFGMgr->SetState(GroupGuid, lfg::LFG_STATE_DUNGEON);
        for (uint8 i = 0; i < 4; ++i)
        {
            TestPlayer* player = CreateDungeonPlayer(9311 + i, "KickMember" + std::to_string(i), classes[i]);
            ObjectGuid const guid = player->GetGUID();
            sLFGMgr->SetTeam(guid, TEAM_ALLIANCE);
            sLFGMgr->SetGroup(guid, GroupGuid);
            sLFGMgr->AddPlayerToGroup(GroupGuid, guid);
            sLFGMgr->SetState(guid, lfg::LFG_STATE_DUNGEON);
            players.push_back(player);
            Members.push_back(guid);
        }
        sLFGMgr->SetLeader(GroupGuid, Members.front());

        GroupObj = std::make_unique<VoteKickTestGroup>(GroupGuid.GetCounter(), players[0]);
        for (TestPlayer* player : players)
            GroupObj->AddTestMember(player);

        sGroupMgr->AddGroup(GroupObj.get());
    }

    void QueueFourPlayers(time_t joinTime)
    {
        lfg::LfgDungeonSet dungeons{ TEST_DUNGEON };
        lfg::LfgRolesMap roles;
        roles[Members[0]] = lfg::PLAYER_ROLE_LEADER | lfg::PLAYER_ROLE_HEALER;
        roles[Members[1]] = lfg::PLAYER_ROLE_TANK;
        roles[Members[2]] = lfg::PLAYER_ROLE_DAMAGE;
        roles[Members[3]] = lfg::PLAYER_ROLE_DAMAGE;

        sLFGMgr->SetState(GroupGuid, lfg::LFG_STATE_QUEUED);
        for (ObjectGuid const& guid : Members)
            sLFGMgr->SetState(guid, lfg::LFG_STATE_QUEUED);

        sLFGMgr->QueuesStore[TEAM_ALLIANCE].AddQueueData(GroupGuid, joinTime, dungeons, roles);
    }

    // What LFGGroupScript::OnRemoveMember does
    void LeaveGroup(ObjectGuid guid)
    {
        sLFGMgr->LeaveLfg(guid);
        sLFGMgr->LeaveAllLfgQueues(guid, true, GroupGuid);
        sLFGMgr->SetGroup(guid, ObjectGuid::Empty);
        sLFGMgr->LeaveLfg(guid);
        sLFGMgr->RemovePlayerFromGroup(GroupGuid, guid);
    }

    bool HasDeclineCooldown(ObjectGuid guid, time_t now)
    {
        return sLFGMgr->PlayersStore[guid].HasDeclineCooldown(now);
    }

    void SetLfgState(ObjectGuid guid, lfg::LfgState state)
    {
        sLFGMgr->SetState(guid, state);
    }

    time_t QueueJoinTime(ObjectGuid guid)
    {
        return sLFGMgr->QueuesStore[TEAM_ALLIANCE].GetJoinTime(guid);
    }

    void AddSoloToQueue(ObjectGuid guid, time_t joinTime)
    {
        lfg::LfgDungeonSet dungeons{ TEST_DUNGEON };
        lfg::LfgRolesMap soloRoles{ { guid, lfg::PLAYER_ROLE_DAMAGE } };
        sLFGMgr->QueuesStore[TEAM_ALLIANCE].AddQueueData(guid, joinTime, dungeons, soloRoles);
    }

    void RemoveFromQueuePartial(ObjectGuid guid)
    {
        sLFGMgr->QueuesStore[TEAM_ALLIANCE].RemoveFromQueue(guid, true);
    }

    bool HasProposals()
    {
        return !sLFGMgr->ProposalsStore.empty();
    }

    bool HasRoleCheck(ObjectGuid guid)
    {
        return sLFGMgr->RoleChecksStore.contains(guid);
    }

    void ExpectTargetKicked(TestPlayer const* target, lfg::LfgUpdateType partyUpdate)
    {
        ObjectGuid const targetGuid = target->GetGUID();
        EXPECT_FALSE(sLFGMgr->IsVoteKickActive(GroupGuid));
        EXPECT_EQ(GroupObj->GetMembersCount(), 3u);
        EXPECT_FALSE(GroupObj->IsMember(targetGuid));
        EXPECT_EQ(target->GetGroup(), nullptr);
        EXPECT_EQ(sLFGMgr->GetGroup(targetGuid), ObjectGuid::Empty);
        EXPECT_EQ(sLFGMgr->GetPlayers(GroupGuid).size(), 3u);
        EXPECT_EQ(sLFGMgr->GetState(GroupGuid), lfg::LFG_STATE_DUNGEON);
        EXPECT_EQ(sLFGMgr->GetState(targetGuid), lfg::LFG_STATE_NONE);
        EXPECT_EQ(CountOpcode(targetGuid, SMSG_GROUP_UNINVITE), 1u);
        for (uint8 i = 0; i < 3; ++i)
        {
            EXPECT_EQ(sLFGMgr->GetState(Members[i]), lfg::LFG_STATE_DUNGEON);
            EXPECT_EQ(CountLfgUpdate(Members[i], SMSG_LFG_UPDATE_PARTY, partyUpdate), 1u);
        }
    }

    ObjectGuid const GroupGuid = ObjectGuid::Create<HighGuid::Group>(9300);
    std::unique_ptr<VoteKickTestGroup> GroupObj;
    std::vector<ObjectGuid> Members;
    std::vector<ObjectGuid> ExtraPlayers;
    std::vector<TestPlayer*> AddedPlayers;

private:
    uint32 _savedOptions = 0;
};

TEST_F(LFGVoteKickTest, VoteOfFourEndsWhenItCannotPassAnymore)
{
    StartVote(4);
    ASSERT_TRUE(sLFGMgr->IsVoteKickActive(GroupGuid));

    // Three of four must agree, and the target never does
    sLFGMgr->UpdateBoot(Members[1], false);
    EXPECT_FALSE(sLFGMgr->IsVoteKickActive(GroupGuid));
    EXPECT_EQ(sLFGMgr->GetState(GroupGuid), lfg::LFG_STATE_DUNGEON);
}

TEST_F(LFGVoteKickTest, TargetIsBackInTheDungeonAfterAFailedVote)
{
    StartVote(5);
    sLFGMgr->UpdateBoot(Members[1], false);
    ASSERT_TRUE(sLFGMgr->IsVoteKickActive(GroupGuid));

    sLFGMgr->UpdateBoot(Members[2], false);
    EXPECT_FALSE(sLFGMgr->IsVoteKickActive(GroupGuid));
    EXPECT_EQ(sLFGMgr->GetState(GroupGuid), lfg::LFG_STATE_DUNGEON);
    EXPECT_EQ(sLFGMgr->GetState(Members.back()), lfg::LFG_STATE_DUNGEON);
}

TEST_F(LFGVoteKickTest, MemberWhoLeavesIsNotPartOfTheVote)
{
    StartVote(5);
    ObjectGuid const leaver = Members[1];
    LeaveGroup(leaver);
    ASSERT_TRUE(sLFGMgr->IsVoteKickActive(GroupGuid));

    // Four are left, so one more vote against it ends the vote
    sLFGMgr->UpdateBoot(Members[2], false);
    EXPECT_FALSE(sLFGMgr->IsVoteKickActive(GroupGuid));
    EXPECT_EQ(sLFGMgr->GetState(GroupGuid), lfg::LFG_STATE_DUNGEON);
    EXPECT_EQ(sLFGMgr->GetState(leaver), lfg::LFG_STATE_NONE);
}

TEST_F(LFGVoteKickTest, VoteEndsWhenTheTargetLeaves)
{
    StartVote(5);
    LeaveGroup(Members.back());
    EXPECT_FALSE(sLFGMgr->IsVoteKickActive(GroupGuid));
    EXPECT_EQ(sLFGMgr->GetState(GroupGuid), lfg::LFG_STATE_DUNGEON);
    EXPECT_EQ(sLFGMgr->GetState(Members[1]), lfg::LFG_STATE_DUNGEON);
    EXPECT_EQ(sLFGMgr->GetState(Members.back()), lfg::LFG_STATE_NONE);
}

TEST_F(LFGVoteKickTest, OpenVoteEndsWithTheDungeon)
{
    StartVote(5);
    sLFGMgr->FinishDungeon(GroupGuid, sLFGMgr->GetDungeon(GroupGuid), nullptr);
    ASSERT_EQ(sLFGMgr->GetState(GroupGuid), lfg::LFG_STATE_FINISHED_DUNGEON);
    EXPECT_FALSE(sLFGMgr->IsVoteKickActive(GroupGuid));

    // Would have ended the vote
    sLFGMgr->UpdateBoot(Members[1], false);
    sLFGMgr->UpdateBoot(Members[2], false);
    EXPECT_EQ(sLFGMgr->GetState(GroupGuid), lfg::LFG_STATE_FINISHED_DUNGEON);
    for (ObjectGuid const& member : Members)
        EXPECT_EQ(sLFGMgr->GetState(member), lfg::LFG_STATE_FINISHED_DUNGEON);
}

TEST_F(LFGVoteKickTest, FailedVoteWhileQueuedKeepsGroupInQueue)
{
    std::vector<TestPlayer*> players;
    SetupFourPlayerDungeon(players);
    time_t const joinTime = GameTime::GetGameTime().count() - 60;
    QueueFourPlayers(joinTime);

    sLFGMgr->InitBoot(GroupGuid, Members[0], Members[3], "afk");
    ASSERT_TRUE(sLFGMgr->IsVoteKickActive(GroupGuid));
    EXPECT_EQ(sLFGMgr->GetState(GroupGuid), lfg::LFG_STATE_QUEUED);

    sLFGMgr->UpdateBoot(Members[1], false);
    EXPECT_FALSE(sLFGMgr->IsVoteKickActive(GroupGuid));
    EXPECT_EQ(sLFGMgr->GetState(GroupGuid), lfg::LFG_STATE_QUEUED);
    EXPECT_TRUE(sLFGMgr->AllQueued(lfg::Lfg5Guids(GroupGuid)));
    EXPECT_EQ(QueueJoinTime(GroupGuid), joinTime);

    VoteKickPacketCapture::Sent.clear();
    sLFGMgr->LeaveLfg(GroupGuid);
    for (ObjectGuid const& member : Members)
        EXPECT_EQ(CountLfgUpdate(member, SMSG_LFG_UPDATE_PARTY, lfg::LFG_UPDATETYPE_REMOVED_FROM_QUEUE), 1u);
}

TEST_F(LFGVoteKickTest, PassedVoteWhileQueuedLeavesQueueAndNotifiesMembers)
{
    std::vector<TestPlayer*> players;
    SetupFourPlayerDungeon(players);
    time_t const joinTime = GameTime::GetGameTime().count() - 60;
    QueueFourPlayers(joinTime);

    sLFGMgr->InitBoot(GroupGuid, Members[0], Members[3], "afk");
    VoteKickPacketCapture::Sent.clear();

    sLFGMgr->UpdateBoot(Members[1], true);
    sLFGMgr->UpdateBoot(Members[2], true);

    ExpectTargetKicked(players[3], lfg::LFG_UPDATETYPE_REMOVED_FROM_QUEUE);
    EXPECT_NE(QueueJoinTime(GroupGuid), joinTime);
}

TEST_F(LFGVoteKickTest, PassedVoteDuringProposalCancelsProposalWithoutDeclineCooldown)
{
    std::vector<TestPlayer*> players;
    SetupFourPlayerDungeon(players);
    time_t const now = GameTime::GetGameTime().count();
    time_t const joinTime = now - 60;
    QueueFourPlayers(joinTime);

    TestPlayer* replacement = CreateDungeonPlayer(9320, "KickReplacement", CLASS_WARRIOR);
    ObjectGuid const replacementGuid = replacement->GetGUID();
    ExtraPlayers.push_back(replacementGuid);
    sLFGMgr->SetTeam(replacementGuid, TEAM_ALLIANCE);
    SetLfgState(replacementGuid, lfg::LFG_STATE_PROPOSAL);
    AddSoloToQueue(replacementGuid, joinTime);
    RemoveFromQueuePartial(GroupGuid);
    RemoveFromQueuePartial(replacementGuid);

    lfg::LfgProposal proposal(TEST_DUNGEON);
    proposal.group = GroupGuid;
    proposal.leader = Members[0];
    proposal.isNew = false;
    proposal.cancelTime = now + lfg::LFG_TIME_PROPOSAL;
    proposal.queues.insert(GroupGuid);
    proposal.queues.insert(replacementGuid);
    for (ObjectGuid const& member : Members)
    {
        SetLfgState(member, lfg::LFG_STATE_PROPOSAL);
        lfg::LfgProposalPlayer& pdata = proposal.players[member];
        pdata.group = GroupGuid;
        pdata.role = lfg::PLAYER_ROLE_DAMAGE;
        pdata.accept = lfg::LFG_ANSWER_AGREE;
    }
    SetLfgState(GroupGuid, lfg::LFG_STATE_PROPOSAL);
    lfg::LfgProposalPlayer& rdata = proposal.players[replacementGuid];
    rdata.role = lfg::PLAYER_ROLE_DAMAGE;
    rdata.accept = lfg::LFG_ANSWER_PENDING;
    sLFGMgr->AddProposal(proposal);

    sLFGMgr->InitBoot(GroupGuid, Members[0], Members[3], "afk");
    VoteKickPacketCapture::Sent.clear();

    sLFGMgr->UpdateBoot(Members[1], true);
    sLFGMgr->UpdateBoot(Members[2], true);

    ExpectTargetKicked(players[3], lfg::LFG_UPDATETYPE_REMOVED_FROM_QUEUE);
    EXPECT_FALSE(HasProposals());
    EXPECT_EQ(sLFGMgr->GetState(replacementGuid), lfg::LFG_STATE_QUEUED);
    EXPECT_EQ(CountLfgUpdate(replacementGuid, SMSG_LFG_UPDATE_PLAYER, lfg::LFG_UPDATETYPE_ADDED_TO_QUEUE), 1u);
    EXPECT_NE(QueueJoinTime(GroupGuid), joinTime);
    EXPECT_EQ(QueueJoinTime(replacementGuid), joinTime);
    for (ObjectGuid const& member : Members)
        EXPECT_FALSE(HasDeclineCooldown(member, now));

    EXPECT_FALSE(HasDeclineCooldown(replacementGuid, now));
}

TEST_F(LFGVoteKickTest, VoteKickDuringRoleCheckPreservesAndAbortsRoleCheck)
{
    std::vector<TestPlayer*> players;
    SetupFourPlayerDungeon(players);
    time_t const now = GameTime::GetGameTime().count();

    lfg::LfgGuidSet memberSet(Members.begin(), Members.end());
    lfg::LfgDungeonSet dungeons{ TEST_DUNGEON };
    SetLfgState(GroupGuid, lfg::LFG_STATE_ROLECHECK);
    for (ObjectGuid const& member : Members)
        SetLfgState(member, lfg::LFG_STATE_ROLECHECK);

    sLFGMgr->BeginRoleCheck(GroupGuid, Members[0], lfg::PLAYER_ROLE_LEADER | lfg::PLAYER_ROLE_HEALER, memberSet,
        dungeons, 0);

    // Failed vote leaves the role check running
    sLFGMgr->InitBoot(GroupGuid, Members[0], Members[3], "afk");
    ASSERT_TRUE(sLFGMgr->IsVoteKickActive(GroupGuid));
    EXPECT_EQ(sLFGMgr->GetState(GroupGuid), lfg::LFG_STATE_ROLECHECK);

    sLFGMgr->UpdateBoot(Members[1], false);
    EXPECT_FALSE(sLFGMgr->IsVoteKickActive(GroupGuid));
    EXPECT_EQ(sLFGMgr->GetState(GroupGuid), lfg::LFG_STATE_ROLECHECK);
    EXPECT_TRUE(HasRoleCheck(GroupGuid));

    // Passed vote aborts the role check without applying the decline cooldown
    sLFGMgr->InitBoot(GroupGuid, Members[0], Members[3], "afk");
    VoteKickPacketCapture::Sent.clear();
    sLFGMgr->UpdateBoot(Members[1], true);
    sLFGMgr->UpdateBoot(Members[2], true);

    ExpectTargetKicked(players[3], lfg::LFG_UPDATETYPE_ROLECHECK_FAILED);
    EXPECT_FALSE(HasRoleCheck(GroupGuid));
    for (ObjectGuid const& member : Members)
        EXPECT_FALSE(HasDeclineCooldown(member, now));
}

TEST_F(LFGVoteKickTest, JoiningQueueDuringVoteKickKeepsVoteActive)
{
    std::vector<TestPlayer*> players;
    SetupFourPlayerDungeon(players);

    sLFGMgr->InitBoot(GroupGuid, Members[0], Members[3], "afk");
    ASSERT_TRUE(sLFGMgr->IsVoteKickActive(GroupGuid));

    // Starting a replacement queue keeps the running vote intact through role check and queue
    lfg::LfgDungeonSet dungeons{ TEST_DUNGEON };
    sLFGMgr->JoinLfg(players[0], lfg::PLAYER_ROLE_LEADER | lfg::PLAYER_ROLE_HEALER, dungeons, "");
    EXPECT_EQ(sLFGMgr->GetState(GroupGuid), lfg::LFG_STATE_ROLECHECK);
    EXPECT_TRUE(sLFGMgr->IsVoteKickActive(GroupGuid));
    EXPECT_EQ(players[0]->CanUninviteFromGroup(Members[3]), ERR_PARTY_LFG_BOOT_IN_PROGRESS);

    sLFGMgr->UpdateRoleCheck(GroupGuid, Members[1], lfg::PLAYER_ROLE_TANK);
    sLFGMgr->UpdateRoleCheck(GroupGuid, Members[2], lfg::PLAYER_ROLE_DAMAGE);
    sLFGMgr->UpdateRoleCheck(GroupGuid, Members[3], lfg::PLAYER_ROLE_DAMAGE);
    EXPECT_EQ(sLFGMgr->GetState(GroupGuid), lfg::LFG_STATE_QUEUED);
    EXPECT_TRUE(sLFGMgr->IsVoteKickActive(GroupGuid));
    EXPECT_EQ(players[0]->CanUninviteFromGroup(Members[3]), ERR_PARTY_LFG_BOOT_IN_PROGRESS);

    // Once the vote ends, a queued group can still start another kick
    sLFGMgr->UpdateBoot(Members[1], false);
    EXPECT_FALSE(sLFGMgr->IsVoteKickActive(GroupGuid));
    EXPECT_EQ(sLFGMgr->GetState(GroupGuid), lfg::LFG_STATE_QUEUED);
    EXPECT_EQ(players[0]->CanUninviteFromGroup(Members[3]), ERR_PARTY_RESULT_OK);
}
