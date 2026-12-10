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

#include "Group.h"
#include "IntegrationTestFixture.h"
#include "Opcodes.h"
#include "Player.h"
#include "ScriptDefines/ServerScript.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include <string>
#include <vector>

namespace
{
struct CapturedGroupCancel
{
    WorldSession* Session = nullptr;
    std::vector<uint8> Body;
};

class GroupCancelCapture : public ServerScript
{
public:
    GroupCancelCapture() : ServerScript("GroupCancelCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (!Active || packet.GetOpcode() != SMSG_GROUP_CANCEL)
            return;

        CapturedGroupCancel entry;
        entry.Session = session;
        if (!packet.empty())
            entry.Body.assign(packet.contents(), packet.contents() + packet.size());

        Packets.push_back(std::move(entry));
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new GroupCancelCapture();
    }

    static std::vector<CapturedGroupCancel> ForSession(WorldSession* session)
    {
        std::vector<CapturedGroupCancel> result;
        for (auto const& pkt : Packets)
        {
            if (pkt.Session == session)
                result.push_back(pkt);
        }

        return result;
    }

    inline static GroupCancelCapture* Instance = nullptr;
    inline static bool Active = false;
    inline static std::vector<CapturedGroupCancel> Packets;
};

std::string DecodeGroupCancelName(CapturedGroupCancel const& pkt)
{
    EXPECT_FALSE(pkt.Body.empty());
    if (pkt.Body.empty())
        return std::string();

    EXPECT_EQ(pkt.Body.back(), 0u);

    ByteBuffer buf(pkt.Body.size());
    buf.append(pkt.Body.data(), pkt.Body.size());

    std::string name;
    buf >> name;
    EXPECT_EQ(buf.rpos(), buf.size());
    return name;
}

class TestGroup : public Group
{
public:
    TestGroup() = default;

    ~TestGroup()
    {
        for (Player* p : _linkedMembers)
        {
            if (p->GetGroup() == this)
                p->SetGroup(nullptr);
        }
    }

    void SetupCreatedGroup(Player* leader, Player* member)
    {
        m_leaderGuid = leader->GetGUID();
        m_leaderName = leader->GetName();

        AddTestMember(leader);
        AddTestMember(member);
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

        player->SetGroup(this, 0);
        _linkedMembers.push_back(player);
    }

    void FillToPartyCap()
    {
        for (uint32 i = static_cast<uint32>(m_memberSlots.size()); i < MAXGROUPSIZE; ++i)
        {
            MemberSlot slot;
            slot.guid = ObjectGuid::Create<HighGuid::Player>(909000 + i);
            slot.name = "Filler" + std::to_string(i);
            slot.group = 0;
            slot.flags = 0;
            slot.roles = 0;
            m_memberSlots.push_back(slot);
        }
    }

private:
    std::vector<Player*> _linkedMembers;
};

class GroupCancelTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        GroupCancelCapture::EnsureRegistered();

        Leader = CreateTestPlayer(90101, "Leader");
        Leader->SetName("Leader");
        Member = CreateTestPlayer(90102, "Member");
        Member->SetName("Member");
        InviteeA = CreateTestPlayer(90103, "Alpha");
        InviteeA->SetName("Alpha");
        InviteeB = CreateTestPlayer(90104, "Beta");
        InviteeB->SetName("Beta");

        GroupCancelCapture::Packets.clear();
        GroupCancelCapture::Active = true;
    }

    void TearDown() override
    {
        GroupCancelCapture::Active = false;
        GroupCancelCapture::Packets.clear();

        IntegrationTestFixture::TearDown();
    }

    TestPlayer* Leader = nullptr;
    TestPlayer* Member = nullptr;
    TestPlayer* InviteeA = nullptr;
    TestPlayer* InviteeB = nullptr;
};
}

// Uninviting a pending invitee by GUID must send SMSG_GROUP_CANCEL with the leader's name.
// cppcheck-suppress syntaxError
TEST_F(GroupCancelTest, UninviteByGuidSendsGroupCancelToPendingInvitee)
{
    TestGroup grp;
    grp.SetupCreatedGroup(Leader, Member);
    ASSERT_TRUE(grp.AddInvite(InviteeA));

    WorldPacket pkt(CMSG_GROUP_UNINVITE_GUID, 8 + 1);
    pkt << InviteeA->GetGUID();
    pkt << std::string();
    Leader->GetSession()->HandleGroupUninviteGuidOpcode(pkt);

    EXPECT_EQ(InviteeA->GetGroupInvite(), nullptr);

    auto const sentInvitee = GroupCancelCapture::ForSession(InviteeA->GetSession());
    ASSERT_EQ(sentInvitee.size(), 1u);
    EXPECT_EQ(DecodeGroupCancelName(sentInvitee[0]), Leader->GetName());
    EXPECT_TRUE(GroupCancelCapture::ForSession(Leader->GetSession()).empty());
    EXPECT_TRUE(GroupCancelCapture::ForSession(Member->GetSession()).empty());
}

// Uninviting a pending invitee by name must send SMSG_GROUP_CANCEL with the leader's name.
// cppcheck-suppress syntaxError
TEST_F(GroupCancelTest, UninviteByNameSendsGroupCancelToPendingInvitee)
{
    TestGroup grp;
    grp.SetupCreatedGroup(Leader, Member);
    ASSERT_TRUE(grp.AddInvite(InviteeA));

    WorldPacket pkt(CMSG_GROUP_UNINVITE, InviteeA->GetName().size() + 1);
    pkt << InviteeA->GetName();
    Leader->GetSession()->HandleGroupUninviteOpcode(pkt);

    EXPECT_EQ(InviteeA->GetGroupInvite(), nullptr);

    auto const sentInvitee = GroupCancelCapture::ForSession(InviteeA->GetSession());
    ASSERT_EQ(sentInvitee.size(), 1u);
    EXPECT_EQ(DecodeGroupCancelName(sentInvitee[0]), Leader->GetName());
    EXPECT_TRUE(GroupCancelCapture::ForSession(Leader->GetSession()).empty());
}

// Disbanding a group with pending invites must send SMSG_GROUP_CANCEL to every pending invitee,
// but not to the group leader.
// cppcheck-suppress syntaxError
TEST_F(GroupCancelTest, DisbandSendsGroupCancelToPendingInviteesNotLeader)
{
    auto* grp = new Group();
    // Mark as BF group so ForcedDisband skips CharacterDatabase writes (Group::~Group never dereferences m_bfGroup).
    grp->SetBattlefieldGroup(reinterpret_cast<Battlefield*>(0x1));
    ASSERT_TRUE(grp->AddLeaderInvite(Leader));
    ASSERT_TRUE(grp->AddInvite(InviteeA));
    ASSERT_TRUE(grp->AddInvite(InviteeB));

    grp->Disband();

    EXPECT_EQ(Leader->GetGroupInvite(), nullptr);
    EXPECT_EQ(InviteeA->GetGroupInvite(), nullptr);
    EXPECT_EQ(InviteeB->GetGroupInvite(), nullptr);

    auto const sentA = GroupCancelCapture::ForSession(InviteeA->GetSession());
    auto const sentB = GroupCancelCapture::ForSession(InviteeB->GetSession());
    ASSERT_EQ(sentA.size(), 1u);
    ASSERT_EQ(sentB.size(), 1u);
    EXPECT_EQ(DecodeGroupCancelName(sentA[0]), Leader->GetName());
    EXPECT_EQ(DecodeGroupCancelName(sentB[0]), Leader->GetName());
    EXPECT_TRUE(GroupCancelCapture::ForSession(Leader->GetSession()).empty());
}

// When the leader of an uncreated pending group leaves/logs out via UninviteFromGroup,
// every pending invitee (even when multiple players were invited) receives SMSG_GROUP_CANCEL.
// cppcheck-suppress syntaxError
TEST_F(GroupCancelTest, PendingLeaderUninviteCancelsAllInvitees)
{
    auto* grp = new Group();
    ASSERT_TRUE(grp->AddLeaderInvite(Leader));
    ASSERT_TRUE(grp->AddInvite(InviteeA));
    ASSERT_TRUE(grp->AddInvite(InviteeB));

    Leader->UninviteFromGroup();

    EXPECT_EQ(Leader->GetGroupInvite(), nullptr);
    EXPECT_EQ(InviteeA->GetGroupInvite(), nullptr);
    EXPECT_EQ(InviteeB->GetGroupInvite(), nullptr);

    auto const sentA = GroupCancelCapture::ForSession(InviteeA->GetSession());
    auto const sentB = GroupCancelCapture::ForSession(InviteeB->GetSession());
    ASSERT_EQ(sentA.size(), 1u);
    ASSERT_EQ(sentB.size(), 1u);
    EXPECT_EQ(DecodeGroupCancelName(sentA[0]), Leader->GetName());
    EXPECT_EQ(DecodeGroupCancelName(sentB[0]), Leader->GetName());
    EXPECT_TRUE(GroupCancelCapture::ForSession(Leader->GetSession()).empty());
}

// Declining an invite must not send SMSG_GROUP_CANCEL to the declining invitee or to the leader.
// cppcheck-suppress syntaxError
TEST_F(GroupCancelTest, DeclineDoesNotSendGroupCancel)
{
    auto* grp = new Group();
    ASSERT_TRUE(grp->AddLeaderInvite(Leader));
    ASSERT_TRUE(grp->AddInvite(InviteeA));

    WorldPacket decline(CMSG_GROUP_DECLINE, 0);
    InviteeA->GetSession()->HandleGroupDeclineOpcode(decline);

    EXPECT_EQ(InviteeA->GetGroupInvite(), nullptr);
    EXPECT_EQ(Leader->GetGroupInvite(), nullptr);
    EXPECT_TRUE(GroupCancelCapture::ForSession(InviteeA->GetSession()).empty());
    EXPECT_TRUE(GroupCancelCapture::ForSession(Leader->GetSession()).empty());
}

// Accepting an invite must not send SMSG_GROUP_CANCEL to the accepting player.
// cppcheck-suppress syntaxError
TEST_F(GroupCancelTest, AcceptDoesNotSendGroupCancel)
{
    TestGroup grp;
    grp.SetupCreatedGroup(Leader, Member);
    ASSERT_TRUE(grp.AddInvite(InviteeA));
    // Fill to cap after inviting so HandleGroupAcceptOpcode runs RemoveInvite(InviteeA)
    // and exits cleanly on IsFull() before AddMember touches the database.
    grp.FillToPartyCap();

    WorldPacket accept(CMSG_GROUP_ACCEPT, 4);
    accept << uint32(0);
    InviteeA->GetSession()->HandleGroupAcceptOpcode(accept);

    EXPECT_EQ(InviteeA->GetGroupInvite(), nullptr);
    EXPECT_TRUE(GroupCancelCapture::ForSession(InviteeA->GetSession()).empty());
}

// Disbanding or removing an invite from groupA must not clear or cancel an invite held from groupB.
// cppcheck-suppress syntaxError
TEST_F(GroupCancelTest, InviteFromAnotherGroupIsPreserved)
{
    auto* grpA = new Group();
    grpA->SetBattlefieldGroup(reinterpret_cast<Battlefield*>(0x1));
    TestGroup grpB;
    ASSERT_TRUE(grpA->AddLeaderInvite(Leader));
    ASSERT_TRUE(grpA->AddInvite(InviteeA));

    // InviteeA now holds a pending invite from grpB while still listed in grpA's invitees.
    InviteeA->SetGroupInvite(&grpB);

    grpA->Disband();

    EXPECT_EQ(InviteeA->GetGroupInvite(), &grpB);
    EXPECT_TRUE(GroupCancelCapture::ForSession(InviteeA->GetSession()).empty());
    InviteeA->SetGroupInvite(nullptr);
}

// When an uncreated group cannot form on accept because the leader is offline,
// remaining pending invitees receive SMSG_GROUP_CANCEL while the accepting player does not.
// cppcheck-suppress syntaxError
TEST_F(GroupCancelTest, AcceptWithOfflineLeaderCancelsOtherInvitees)
{
    TestGroup grp;
    ASSERT_TRUE(grp.AddLeaderInvite(Leader));
    ASSERT_TRUE(grp.AddInvite(InviteeA));
    ASSERT_TRUE(grp.AddInvite(InviteeB));

    WorldPacket accept(CMSG_GROUP_ACCEPT, 4);
    accept << uint32(0);
    InviteeA->GetSession()->HandleGroupAcceptOpcode(accept);

    EXPECT_EQ(InviteeA->GetGroupInvite(), nullptr);
    EXPECT_EQ(InviteeB->GetGroupInvite(), nullptr);
    EXPECT_EQ(Leader->GetGroupInvite(), nullptr);

    EXPECT_TRUE(GroupCancelCapture::ForSession(InviteeA->GetSession()).empty());
    EXPECT_TRUE(GroupCancelCapture::ForSession(Leader->GetSession()).empty());

    auto const sentB = GroupCancelCapture::ForSession(InviteeB->GetSession());
    ASSERT_EQ(sentB.size(), 1u);
    EXPECT_EQ(DecodeGroupCancelName(sentB[0]), Leader->GetName());
}

// Joining another group via AddMember while leading or invited to an uncreated pending group
// must collapse that pending group and send SMSG_GROUP_CANCEL to affected invitees.
// cppcheck-suppress syntaxError
TEST_F(GroupCancelTest, AddMemberToAnotherGroupCancelsUncreatedPendingGroup)
{
    auto* pendingLeaderGrp = new Group();
    ASSERT_TRUE(pendingLeaderGrp->AddLeaderInvite(Leader));
    ASSERT_TRUE(pendingLeaderGrp->AddInvite(InviteeA));
    ASSERT_TRUE(pendingLeaderGrp->AddInvite(InviteeB));

    TestGroup otherGrp;
    otherGrp.SetBattlefieldGroup(reinterpret_cast<Battlefield*>(0x1));
    ASSERT_TRUE(otherGrp.AddMember(Leader));

    EXPECT_EQ(Leader->GetGroupInvite(), nullptr);
    EXPECT_EQ(InviteeA->GetGroupInvite(), nullptr);
    EXPECT_EQ(InviteeB->GetGroupInvite(), nullptr);

    auto const sentA = GroupCancelCapture::ForSession(InviteeA->GetSession());
    auto const sentB = GroupCancelCapture::ForSession(InviteeB->GetSession());
    ASSERT_EQ(sentA.size(), 1u);
    ASSERT_EQ(sentB.size(), 1u);
    EXPECT_EQ(DecodeGroupCancelName(sentA[0]), Leader->GetName());
    EXPECT_EQ(DecodeGroupCancelName(sentB[0]), Leader->GetName());
    EXPECT_TRUE(GroupCancelCapture::ForSession(Leader->GetSession()).empty());

    Leader->SetGroup(nullptr);
    GroupCancelCapture::Packets.clear();

    // Sole invitee joining another group cancels their invite and cleans up the pending group on the leader.
    auto* pendingInviteeGrp = new Group();
    ASSERT_TRUE(pendingInviteeGrp->AddLeaderInvite(Member));
    ASSERT_TRUE(pendingInviteeGrp->AddInvite(InviteeA));

    ASSERT_TRUE(otherGrp.AddMember(InviteeA));

    EXPECT_EQ(InviteeA->GetGroupInvite(), nullptr);
    EXPECT_EQ(Member->GetGroupInvite(), nullptr);

    auto const sentSole = GroupCancelCapture::ForSession(InviteeA->GetSession());
    ASSERT_EQ(sentSole.size(), 1u);
    EXPECT_EQ(DecodeGroupCancelName(sentSole[0]), Member->GetName());
    EXPECT_TRUE(GroupCancelCapture::ForSession(Member->GetSession()).empty());

    InviteeA->SetGroup(nullptr);
}
