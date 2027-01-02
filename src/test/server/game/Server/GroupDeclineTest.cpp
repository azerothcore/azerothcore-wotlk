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

#include "Battleground.h"
#include "ByteBuffer.h"
#include "CharacterDatabase.h"
#include "DatabaseEnv.h"
#include "Define.h"
#include "Group.h"
#include "ObjectAccessor.h"
#include "ObjectGuid.h"
#include "Opcodes.h"
#include "Player.h"
#include "SQLOperation.h"
#include "ScriptDefines/AllBattlegroundScript.h"
#include "ScriptDefines/ServerScript.h"
#include "ScriptMgr.h"
#include "SharedDefines.h"
#include "TestPlayer.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include "gtest/gtest.h"
#include <string>
#include <utility>
#include <vector>

namespace
{
struct CapturedPacket
{
    WorldSession* Session = nullptr;
    uint16 Opcode = 0;
    std::vector<uint8> Body;
};

class GroupAnswerPacketCapture : public ServerScript
{
public:
    GroupAnswerPacketCapture() : ServerScript("GroupAnswerPacketCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (!Active)
            return;

        uint16 const opcode = packet.GetOpcode();
        if (opcode != SMSG_GROUP_DECLINE && opcode != SMSG_GROUP_CANCEL && opcode != SMSG_GROUP_LIST)
            return;

        CapturedPacket entry;
        entry.Session = session;
        entry.Opcode = opcode;
        if (!packet.empty())
            entry.Body.assign(packet.contents(), packet.contents() + packet.size());

        Packets.push_back(std::move(entry));
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new GroupAnswerPacketCapture();
    }

    static std::vector<CapturedPacket> ForSession(WorldSession* session, uint16 opcode)
    {
        std::vector<CapturedPacket> result;
        for (auto const& pkt : Packets)
        {
            if (pkt.Session == session && pkt.Opcode == opcode)
                result.push_back(pkt);
        }

        return result;
    }

    inline static GroupAnswerPacketCapture* Instance = nullptr;
    inline static bool Active = false;
    inline static std::vector<CapturedPacket> Packets;
};

void DrainQueuedCharacterOperations()
{
    while (SQLOperation* op = CharacterDatabase.PopQueuedOperationForTest())
        delete op;
}

std::string DecodeSingleName(CapturedPacket const& pkt)
{
    EXPECT_FALSE(pkt.Body.empty());
    if (pkt.Body.empty())
        return std::string();

    ByteBuffer buf(pkt.Body.size());
    buf.append(pkt.Body.data(), pkt.Body.size());

    std::string name;
    buf >> name;
    return name;
}

class GroupDeclineTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        GroupAnswerPacketCapture::EnsureRegistered();
        ScriptRegistry<AllBattlegroundScript>::InitEnabledHooksIfNeeded(ALLBATTLEGROUNDHOOK_END);

        CharacterDatabase.InitPreparedStatementSizesForTest(MAX_CHARACTERDATABASE_STATEMENTS, 32);
        DrainQueuedCharacterOperations();

        Leader = CreateNamedPlayer(91201, "Leader");
        InviteeA = CreateNamedPlayer(91203, "Alpha");
        InviteeB = CreateNamedPlayer(91204, "Beta");

        GroupAnswerPacketCapture::Packets.clear();
        GroupAnswerPacketCapture::Active = true;
    }

    void TearDown() override
    {
        GroupAnswerPacketCapture::Active = false;
        GroupAnswerPacketCapture::Packets.clear();

        for (TestPlayer* player : _added)
        {
            player->SetGroupInvite(nullptr);
            player->SetGroup(nullptr);
            player->SetOriginalGroup(nullptr);
            ObjectAccessor::RemoveObject<Player>(player);
        }

        _added.clear();
        DrainQueuedCharacterOperations();
        IntegrationTestFixture::TearDown();
    }

    TestPlayer* CreateNamedPlayer(ObjectGuid::LowType guidLow, std::string const& name)
    {
        TestPlayer* player = CreateTestPlayer(guidLow, name);
        player->SetName(name);
        ObjectAccessor::AddObject<Player>(player);
        _added.push_back(player);
        return player;
    }

    TestPlayer* Leader = nullptr;
    TestPlayer* InviteeA = nullptr;
    TestPlayer* InviteeB = nullptr;

private:
    std::vector<TestPlayer*> _added;
};
} // namespace

// A decline packet from a solo inviter (such as during a UI reload or map change) must not cancel outgoing invites.
// cppcheck-suppress syntaxError
TEST_F(GroupDeclineTest, SoloInviterDeclinePreservesPendingInvites)
{
    auto* grp = new Group();
    ASSERT_TRUE(grp->AddLeaderInvite(Leader));
    ASSERT_TRUE(grp->AddInvite(InviteeA));
    ASSERT_TRUE(grp->AddInvite(InviteeB));

    GroupAnswerPacketCapture::Packets.clear();
    WorldPacket decline(CMSG_GROUP_DECLINE, 0);
    Leader->GetSession()->HandleGroupDeclineOpcode(decline);

    EXPECT_EQ(Leader->GetGroupInvite(), grp);
    EXPECT_EQ(InviteeA->GetGroupInvite(), grp);
    EXPECT_EQ(InviteeB->GetGroupInvite(), grp);
    EXPECT_TRUE(GroupAnswerPacketCapture::ForSession(Leader->GetSession(), SMSG_GROUP_DECLINE).empty());
    EXPECT_TRUE(GroupAnswerPacketCapture::ForSession(InviteeA->GetSession(), SMSG_GROUP_CANCEL).empty());
    EXPECT_TRUE(GroupAnswerPacketCapture::ForSession(InviteeB->GetSession(), SMSG_GROUP_CANCEL).empty());

    if (Leader->GetGroupInvite() == grp)
    {
        grp->RemoveAllInvites(false);
        delete grp;
    }
}

// Declining an invite to a single-member Dungeon Finder group must keep that group intact.
// cppcheck-suppress syntaxError
TEST_F(GroupDeclineTest, DecliningInviteToSingleMemberLfgGroupDoesNotDisband)
{
    auto* grp = new Group();
    ASSERT_TRUE(grp->Create(Leader));
    grp->ConvertToLFG(false);
    ASSERT_TRUE(grp->isLFGGroup());
    ASSERT_EQ(grp->GetMembersCount(), 1u);
    ASSERT_TRUE(grp->AddInvite(InviteeA));
    ASSERT_TRUE(grp->AddInvite(InviteeB));

    GroupAnswerPacketCapture::Packets.clear();
    WorldPacket decline(CMSG_GROUP_DECLINE, 0);
    InviteeA->GetSession()->HandleGroupDeclineOpcode(decline);

    EXPECT_EQ(InviteeA->GetGroupInvite(), nullptr);
    EXPECT_EQ(Leader->GetGroup(), grp);
    EXPECT_EQ(InviteeB->GetGroupInvite(), grp);
    EXPECT_TRUE(GroupAnswerPacketCapture::ForSession(Leader->GetSession(), SMSG_GROUP_LIST).empty());
    EXPECT_TRUE(GroupAnswerPacketCapture::ForSession(InviteeB->GetSession(), SMSG_GROUP_CANCEL).empty());

    auto const declines = GroupAnswerPacketCapture::ForSession(Leader->GetSession(), SMSG_GROUP_DECLINE);
    ASSERT_EQ(declines.size(), 1u);
    EXPECT_EQ(DecodeSingleName(declines[0]), InviteeA->GetName());

    if (Leader->GetGroup() == grp)
        grp->Disband(true);
}

// Declining an invite to a single-member battleground group must keep that group intact.
// cppcheck-suppress syntaxError
TEST_F(GroupDeclineTest, DecliningInviteToSingleMemberBattlegroundGroupDoesNotDisband)
{
    Battleground bg;
    auto* bgGrp = new Group();
    bg.SetBgRaid(TEAM_ALLIANCE, bgGrp);
    ASSERT_TRUE(bgGrp->Create(Leader));
    ASSERT_TRUE(bgGrp->isBGGroup());
    ASSERT_EQ(bgGrp->GetMembersCount(), 1u);
    ASSERT_TRUE(bgGrp->AddInvite(InviteeA));

    GroupAnswerPacketCapture::Packets.clear();
    WorldPacket decline(CMSG_GROUP_DECLINE, 0);
    InviteeA->GetSession()->HandleGroupDeclineOpcode(decline);

    EXPECT_EQ(InviteeA->GetGroupInvite(), nullptr);
    EXPECT_EQ(Leader->GetGroup(), bgGrp);
    EXPECT_TRUE(GroupAnswerPacketCapture::ForSession(Leader->GetSession(), SMSG_GROUP_LIST).empty());

    auto const declines = GroupAnswerPacketCapture::ForSession(Leader->GetSession(), SMSG_GROUP_DECLINE);
    ASSERT_EQ(declines.size(), 1u);
    EXPECT_EQ(DecodeSingleName(declines[0]), InviteeA->GetName());

    if (Leader->GetGroup() == bgGrp)
        bgGrp->Disband(true);
}
