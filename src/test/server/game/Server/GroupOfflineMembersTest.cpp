/*
 * This file is part of the AzerothCore Project. See AUTHORS file for Copyright information
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the
 * Free Software Foundation; either version 2 of the License, or (at your
 * option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for
 * more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program. If not, see <http://www.gnu.org/licenses/>.
 */

#include "ByteBuffer.h"
#include "Common.h"
#include "DatabaseEnv.h"
#include "Define.h"
#include "Group.h"
#include "GroupMgr.h"
#include "ObjectAccessor.h"
#include "ObjectGuid.h"
#include "Opcodes.h"
#include "Player.h"
#include "ScriptDefines/ServerScript.h"
#include "SharedDefines.h"
#include "SQLOperation.h"
#include "WorldConfig.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include <set>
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

class GroupOfflinePacketCapture : public ServerScript
{
public:
    GroupOfflinePacketCapture()
        : ServerScript("GroupOfflineMembersCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (!Active)
            return;

        uint16 const opcode = packet.GetOpcode();
        if (opcode != SMSG_GROUP_DESTROYED && opcode != SMSG_GROUP_LIST && opcode != SMSG_GROUP_SET_LEADER)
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
            Instance = new GroupOfflinePacketCapture();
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

    inline static GroupOfflinePacketCapture* Instance = nullptr;
    inline static bool Active = false;
    inline static std::vector<CapturedPacket> Packets;
};

void DrainQueuedCharacterOperations()
{
    while (SQLOperation* op = CharacterDatabase.PopQueuedOperationForTest())
        delete op;
}

// Tracks a heap-allocated Group in sGroupMgr so Disband() can delete it safely and survivors clean up on scope exit
class ScopedGroup
{
public:
    explicit ScopedGroup(Group* group) : _group(group), _lowGuid(group->GetGUID().GetCounter())
    {
        sGroupMgr->AddGroup(_group);
    }

    ~ScopedGroup()
    {
        if (sGroupMgr->GetGroupByGUID(_lowGuid) == _group)
            _group->Disband(true);
    }

    ScopedGroup(ScopedGroup const&) = delete;
    ScopedGroup& operator=(ScopedGroup const&) = delete;

    [[nodiscard]] bool Exists() const { return sGroupMgr->GetGroupByGUID(_lowGuid) == _group; }
    Group* operator->() const { return _group; }
    Group* Get() const { return _group; }

private:
    Group* _group;
    ObjectGuid::LowType _lowGuid;
};

void ExpectGroupList(Player* player, Group const& group, ObjectGuid expectedLeader)
{
    auto const lists = GroupOfflinePacketCapture::ForSession(player->GetSession(), SMSG_GROUP_LIST);
    ASSERT_FALSE(lists.empty());

    CapturedPacket const& last = lists.back();
    ByteBuffer data(last.Body.size());
    data.append(last.Body.data(), last.Body.size());

    uint8 groupType = 0;
    uint8 subgroup = 0;
    uint8 flags = 0;
    uint8 roles = 0;
    ObjectGuid groupGuid;
    uint32 counter = 0;
    uint32 otherMembers = 0;
    data >> groupType >> subgroup >> flags >> roles >> groupGuid >> counter >> otherMembers;

    EXPECT_EQ(groupGuid, group.GetGUID());

    std::set<ObjectGuid> members{ player->GetGUID() };
    for (uint32 i = 0; i < otherMembers; ++i)
    {
        std::string name;
        ObjectGuid guid;
        uint8 onlineState = 0;
        uint8 memberSubgroup = 0;
        uint8 memberFlags = 0;
        uint8 memberRoles = 0;
        data >> name >> guid >> onlineState >> memberSubgroup >> memberFlags >> memberRoles;
        members.insert(guid);
    }

    ObjectGuid leaderGuid;
    data >> leaderGuid;
    EXPECT_EQ(leaderGuid, expectedLeader);

    std::set<ObjectGuid> expected;
    for (Group::MemberSlot const& slot : group.GetMemberSlots())
        expected.insert(slot.guid);

    EXPECT_EQ(members, expected);
}

class GroupOfflineMembersTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        GroupOfflinePacketCapture::EnsureRegistered();

        CharacterDatabase.InitPreparedStatementSizesForTest(MAX_CHARACTERDATABASE_STATEMENTS, 32);
        DrainQueuedCharacterOperations();

        Leader = CreateNamedPlayer(90801, "Leader");
        MemberA = CreateNamedPlayer(90802, "MemberA");
        MemberB = CreateNamedPlayer(90803, "MemberB");

        GroupOfflinePacketCapture::Packets.clear();
        GroupOfflinePacketCapture::Active = true;
    }

    void TearDown() override
    {
        GroupOfflinePacketCapture::Active = false;
        GroupOfflinePacketCapture::Packets.clear();

        for (TestPlayer* player : _allPlayers)
        {
            player->SetGroup(nullptr);
            player->SetOriginalGroup(nullptr);
        }

        for (TestPlayer* player : _onlinePlayers)
            ObjectAccessor::RemoveObject<Player>(player);

        _onlinePlayers.clear();
        _allPlayers.clear();
        DrainQueuedCharacterOperations();
        IntegrationTestFixture::TearDown();
    }

    TestPlayer* CreateNamedPlayer(ObjectGuid::LowType guidLow, std::string const& name)
    {
        TestPlayer* player = CreateTestPlayer(guidLow, name);
        player->SetName(name);
        player->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
        ObjectAccessor::AddObject<Player>(player);
        _allPlayers.push_back(player);
        _onlinePlayers.push_back(player);
        return player;
    }

    void GoOffline(TestPlayer* player)
    {
        player->SetGroup(nullptr);
        player->SetOriginalGroup(nullptr);
        ObjectAccessor::RemoveObject<Player>(player);
        std::erase(_onlinePlayers, player);
    }

    void GoOnline(TestPlayer* player, Group* group)
    {
        ObjectAccessor::AddObject<Player>(player);
        _onlinePlayers.push_back(player);
        player->SetGroup(group, 0);
    }

    TestPlayer* Leader = nullptr;
    TestPlayer* MemberA = nullptr;
    TestPlayer* MemberB = nullptr;

private:
    std::vector<TestPlayer*> _allPlayers;
    std::vector<TestPlayer*> _onlinePlayers;
};
}

// Leaving a group that still has an offline member must keep the group alive for the remaining online member.
// cppcheck-suppress syntaxError
TEST_F(GroupOfflineMembersTest, LeaveWithOfflineMemberKeepsGroup)
{
    auto* rawGroup = new Group();
    ASSERT_TRUE(rawGroup->Create(Leader));
    ScopedGroup group(rawGroup);

    ASSERT_TRUE(group->AddMember(MemberA));
    ASSERT_TRUE(group->AddMember(MemberB));
    GoOffline(MemberB);

    GroupOfflinePacketCapture::Packets.clear();
    ASSERT_TRUE(group->RemoveMember(MemberA->GetGUID(), GROUP_REMOVEMETHOD_LEAVE));

    EXPECT_TRUE(group.Exists());
    EXPECT_EQ(group->GetMembersCount(), 2u);
    EXPECT_EQ(group->GetLeaderGUID(), Leader->GetGUID());
    EXPECT_EQ(Leader->GetGroup(), group.Get());
    EXPECT_EQ(MemberA->GetGroup(), nullptr);
    EXPECT_TRUE(GroupOfflinePacketCapture::ForSession(Leader->GetSession(), SMSG_GROUP_DESTROYED).empty());
    ExpectGroupList(Leader, *group.Get(), Leader->GetGUID());
}

// When the leader leaves with offline members plus one online member left, the online member becomes leader.
// cppcheck-suppress syntaxError
TEST_F(GroupOfflineMembersTest, LeaderLeavePromotesOnlineMemberOverOfflineMember)
{
    auto* rawGroup = new Group();
    ASSERT_TRUE(rawGroup->Create(Leader));
    ScopedGroup group(rawGroup);

    // Put the offline member ahead of the online member so leadership must skip offline slots
    ASSERT_TRUE(group->AddMember(MemberA));
    ASSERT_TRUE(group->AddMember(MemberB));
    GoOffline(MemberA);

    GroupOfflinePacketCapture::Packets.clear();
    ASSERT_TRUE(group->RemoveMember(Leader->GetGUID(), GROUP_REMOVEMETHOD_LEAVE));

    EXPECT_TRUE(group.Exists());
    EXPECT_EQ(group->GetMembersCount(), 2u);
    EXPECT_EQ(group->GetLeaderGUID(), MemberB->GetGUID());
    EXPECT_EQ(MemberB->GetGroup(), group.Get());
    EXPECT_EQ(Leader->GetGroup(), nullptr);
    EXPECT_TRUE(MemberB->HasPlayerFlag(PLAYER_FLAGS_GROUP_LEADER));
    EXPECT_FALSE(Leader->HasPlayerFlag(PLAYER_FLAGS_GROUP_LEADER));
    EXPECT_TRUE(GroupOfflinePacketCapture::ForSession(MemberB->GetSession(), SMSG_GROUP_DESTROYED).empty());
    EXPECT_EQ(GroupOfflinePacketCapture::ForSession(MemberB->GetSession(), SMSG_GROUP_SET_LEADER).size(), 1u);
    ExpectGroupList(MemberB, *group.Get(), MemberB->GetGUID());
}

// When the leader leaves and nobody is online, leadership moves to a remaining member and hands off on login.
// cppcheck-suppress syntaxError
TEST_F(GroupOfflineMembersTest, LeaderLeaveWithOnlyOfflineMembersAssignsOfflineLeader)
{
    ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_GROUP_LEADER_OFFLINE_TIMER_PARTY)).WillByDefault(Return(120));

    auto* rawGroup = new Group();
    ASSERT_TRUE(rawGroup->Create(Leader));
    ScopedGroup group(rawGroup);

    ASSERT_TRUE(group->AddMember(MemberA));
    ASSERT_TRUE(group->AddMember(MemberB));
    GoOffline(MemberA);
    GoOffline(MemberB);

    GroupOfflinePacketCapture::Packets.clear();
    ASSERT_TRUE(group->RemoveMember(Leader->GetGUID(), GROUP_REMOVEMETHOD_LEAVE));

    EXPECT_TRUE(group.Exists());
    EXPECT_EQ(group->GetMembersCount(), 2u);
    EXPECT_EQ(group->GetLeaderGUID(), MemberA->GetGUID());
    EXPECT_TRUE(group->IsMember(group->GetLeaderGUID()));
    EXPECT_STREQ(group->GetLeaderName(), MemberA->GetName().c_str());
    EXPECT_FALSE(Leader->HasPlayerFlag(PLAYER_FLAGS_GROUP_LEADER));
    EXPECT_EQ(Leader->GetGroup(), nullptr);

    GoOnline(MemberB, group.Get());
    group->Update(120 * IN_MILLISECONDS);
    EXPECT_EQ(group->GetLeaderGUID(), MemberB->GetGUID());
    EXPECT_TRUE(MemberB->HasPlayerFlag(PLAYER_FLAGS_GROUP_LEADER));
}

// Once a surviving group is down to two members in all, removing one more member disbands it.
// cppcheck-suppress syntaxError
TEST_F(GroupOfflineMembersTest, GroupDownToTwoMembersInAllDisbandsWhenOneLeaves)
{
    auto* rawGroup = new Group();
    ASSERT_TRUE(rawGroup->Create(Leader));
    ScopedGroup group(rawGroup);

    ASSERT_TRUE(group->AddMember(MemberA));
    ASSERT_TRUE(group->AddMember(MemberB));
    GoOffline(MemberB);

    ASSERT_TRUE(group->RemoveMember(MemberA->GetGUID(), GROUP_REMOVEMETHOD_LEAVE));
    ASSERT_TRUE(group.Exists());
    ASSERT_EQ(group->GetMembersCount(), 2u);

    GroupOfflinePacketCapture::Packets.clear();
    EXPECT_FALSE(group->RemoveMember(MemberB->GetGUID(), GROUP_REMOVEMETHOD_KICK, Leader->GetGUID()));

    EXPECT_FALSE(group.Exists());
    EXPECT_EQ(Leader->GetGroup(), nullptr);
    EXPECT_EQ(GroupOfflinePacketCapture::ForSession(Leader->GetSession(), SMSG_GROUP_DESTROYED).size(), 1u);
}
