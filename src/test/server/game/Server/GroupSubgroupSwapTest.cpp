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
#include "DatabaseEnv.h"
#include "Group.h"
#include "ObjectAccessor.h"
#include "Opcodes.h"
#include "Player.h"
#include "ScriptDefines/ServerScript.h"
#include "Transaction.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include <array>
#include <cstddef>
#include <string>
#include <unordered_map>
#include <vector>

namespace
{
struct QueuedCharacterOperations
{
    uint32 Operations = 0;
    std::vector<std::size_t> TransactionSizes;
};

QueuedCharacterOperations DrainQueuedCharacterOperations()
{
    QueuedCharacterOperations result;
    while (SQLOperation* op = CharacterDatabase.PopQueuedOperationForTest())
    {
        if (TransactionTask const* txTask = dynamic_cast<TransactionTask const*>(op))
        {
            TransactionBase const* tx = txTask->GetTransactionForTest();
            result.TransactionSizes.push_back(tx ? tx->GetSize() : 0u);
        }

        delete op;
        ++result.Operations;
    }

    return result;
}

struct CapturedGroupList
{
    WorldSession* Session = nullptr;
    uint8 OwnSubgroup = 0;
    std::unordered_map<ObjectGuid, uint8> MemberSubgroups;
};

class GroupSubgroupCapture : public ServerScript
{
public:
    GroupSubgroupCapture() : ServerScript("GroupSubgroupCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (!Active)
            return;

        if (packet.GetOpcode() == SMSG_GROUP_LIST)
        {
            WorldPacket copy(packet);
            uint8 groupType = 0;
            uint8 ownSubgroup = 0;
            uint8 flags = 0;
            uint8 roles = 0;
            ObjectGuid groupGuid;
            uint32 counter = 0;
            uint32 otherCount = 0;
            copy >> groupType >> ownSubgroup >> flags >> roles;
            if (groupType & GROUPTYPE_LFG)
            {
                uint8 lfgStatus = 0;
                uint32 lfgDungeon = 0;
                copy >> lfgStatus >> lfgDungeon;
            }

            copy >> groupGuid >> counter >> otherCount;

            CapturedGroupList entry;
            entry.Session = session;
            entry.OwnSubgroup = ownSubgroup;
            if (Player* self = session->GetPlayer())
                entry.MemberSubgroups[self->GetGUID()] = ownSubgroup;

            for (uint32 i = 0; i < otherCount; ++i)
            {
                std::string memberName;
                ObjectGuid memberGuid;
                uint8 onlineState = 0;
                uint8 memberSubgroup = 0;
                uint8 memberFlags = 0;
                uint8 memberRoles = 0;
                copy >> memberName >> memberGuid >> onlineState >> memberSubgroup >> memberFlags >> memberRoles;
                entry.MemberSubgroups[memberGuid] = memberSubgroup;
            }

            GroupLists.push_back(std::move(entry));
        }
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new GroupSubgroupCapture();
    }

    static std::vector<CapturedGroupList> GroupListsFor(WorldSession* session)
    {
        std::vector<CapturedGroupList> matches;
        for (CapturedGroupList const& entry : GroupLists)
            if (entry.Session == session)
                matches.push_back(entry);

        return matches;
    }

    inline static GroupSubgroupCapture* Instance = nullptr;
    inline static bool Active = false;
    inline static std::vector<CapturedGroupList> GroupLists;
};

class SubgroupTestRaid : public Group
{
public:
    SubgroupTestRaid(uint8 groupType, ObjectGuid::LowType groupGuidLow, Player* leader, bool isBg = false)
    {
        m_groupType = GroupType(groupType);
        m_guid = ObjectGuid::Create<HighGuid::Group>(groupGuidLow);
        m_leaderGuid = leader->GetGUID();
        m_leaderName = leader->GetName();
        if (isBg)
            m_bgGroup = reinterpret_cast<Battleground*>(0x1);

        if (isRaidGroup())
            _initRaidSubGroupsCounter();
    }

    ~SubgroupTestRaid()
    {
        m_bgGroup = nullptr;
        m_bfGroup = nullptr;

        for (Player* player : _linkedCurrent)
            if (player->GetGroup() == this)
                player->SetGroup(nullptr);

        for (Player* player : _linkedOriginal)
            if (player->GetOriginalGroup() == this)
                player->SetOriginalGroup(nullptr);
    }

    void AddTestMember(Player* player, uint8 subgroup, uint8 flags = 0)
    {
        AddSlot(player, subgroup, flags);
        player->SetGroup(this, int8(subgroup));
        _linkedCurrent.push_back(player);
    }

    void AddOriginalTestMember(Player* player, uint8 subgroup, uint8 flags = 0)
    {
        AddSlot(player, subgroup, flags);
        player->SetOriginalGroup(this, int8(subgroup));
        _linkedOriginal.push_back(player);
    }

private:
    void AddSlot(Player* player, uint8 subgroup, uint8 flags)
    {
        MemberSlot slot;
        slot.guid = player->GetGUID();
        slot.name = player->GetName();
        slot.group = subgroup;
        slot.flags = flags;
        slot.roles = 0;
        m_memberSlots.push_back(slot);
        SubGroupCounterIncrease(subgroup);
    }

    std::vector<Player*> _linkedCurrent;
    std::vector<Player*> _linkedOriginal;
};

class GroupSubgroupSwapTest : public IntegrationTestFixture
{
protected:
    static void SetUpTestSuite()
    {
        GroupSubgroupCapture::EnsureRegistered();
    }

    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        CharacterDatabase.InitPreparedStatementSizesForTest(MAX_CHARACTERDATABASE_STATEMENTS, 32);
        DrainQueuedCharacterOperations();

        GroupSubgroupCapture::GroupLists.clear();
        GroupSubgroupCapture::Active = true;
    }

    void TearDown() override
    {
        GroupSubgroupCapture::Active = false;
        GroupSubgroupCapture::GroupLists.clear();

        for (TestPlayer* player : _added)
            ObjectAccessor::RemoveObject<Player>(player);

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

    static WorldPacket MakeSwapPacket(std::string const& name1, std::string const& name2)
    {
        WorldPacket pkt(CMSG_GROUP_SWAP_SUB_GROUP, name1.size() + 1 + name2.size() + 1);
        pkt << name1 << name2;
        return pkt;
    }

    static WorldPacket MakeChangeSubgroupPacket(std::string const& name, uint8 subgroup)
    {
        WorldPacket pkt(CMSG_GROUP_CHANGE_SUB_GROUP, name.size() + 1 + 1);
        pkt << name << subgroup;
        return pkt;
    }

private:
    std::vector<TestPlayer*> _added;
};
}

// Swapping two members between full 5-player subgroups sends one SMSG_GROUP_LIST per member
// with both subgroups at 5 members, persists both updates in one transaction, and swaps player refs.
// cppcheck-suppress syntaxError
TEST_F(GroupSubgroupSwapTest, SwapBetweenFullSubgroupsUpdatesAtomicallyWithSingleBroadcast)
{
    std::vector<TestPlayer*> members;
    members.reserve(10);
    for (uint32 i = 0; i < 10; ++i)
        members.push_back(CreateNamedPlayer(91300 + i, "Raidmem" + std::to_string(i)));

    SubgroupTestRaid raid(GROUPTYPE_RAID, 91300, members[0]);
    for (uint32 i = 0; i < 5; ++i)
        raid.AddTestMember(members[i], 0);

    for (uint32 i = 5; i < 10; ++i)
        raid.AddTestMember(members[i], 1);

    DrainQueuedCharacterOperations();
    GroupSubgroupCapture::GroupLists.clear();

    TestPlayer* leader = members[0];
    TestPlayer* swappedFromZero = members[1];
    TestPlayer* swappedFromOne = members[5];

    WorldPacket swapPkt = MakeSwapPacket(swappedFromZero->GetName(), swappedFromOne->GetName());
    leader->GetSession()->HandleGroupSwapSubGroupOpcode(swapPkt);

    EXPECT_EQ(raid.GetMemberGroup(swappedFromZero->GetGUID()), 1u);
    EXPECT_EQ(raid.GetMemberGroup(swappedFromOne->GetGUID()), 0u);
    EXPECT_EQ(swappedFromZero->GetSubGroup(), 1u);
    EXPECT_EQ(swappedFromOne->GetSubGroup(), 0u);
    EXPECT_FALSE(raid.HasFreeSlotSubGroup(0));
    EXPECT_FALSE(raid.HasFreeSlotSubGroup(1));

    // Each raid member receives exactly one group list, never an intermediate 6-member subgroup
    for (TestPlayer* member : members)
    {
        auto const lists = GroupSubgroupCapture::GroupListsFor(member->GetSession());
        ASSERT_EQ(lists.size(), 1u);

        std::array<uint32, MAX_RAID_SUBGROUPS> counts{};
        for (auto const& [guid, subgroup] : lists[0].MemberSubgroups)
        {
            ASSERT_LT(subgroup, MAX_RAID_SUBGROUPS);
            ++counts[subgroup];
        }

        EXPECT_EQ(counts[0], 5u);
        EXPECT_EQ(counts[1], 5u);
        EXPECT_EQ(lists[0].MemberSubgroups.at(swappedFromZero->GetGUID()), 1u);
        EXPECT_EQ(lists[0].MemberSubgroups.at(swappedFromOne->GetGUID()), 0u);
    }

    QueuedCharacterOperations const dbOps = DrainQueuedCharacterOperations();
    EXPECT_EQ(dbOps.Operations, 1u);
    ASSERT_EQ(dbOps.TransactionSizes.size(), 1u);
    EXPECT_EQ(dbOps.TransactionSizes[0], 2u);
}

// Swapping a member whose normal raid is held as m_originalGroup while in a battleground updates
// their original-group subgroup reference and still broadcasts once.
// cppcheck-suppress syntaxError
TEST_F(GroupSubgroupSwapTest, SwapUpdatesOriginalGroupSubgroupForMemberInBattleground)
{
    TestPlayer* leader = CreateNamedPlayer(91320, "Bgswaplead");
    TestPlayer* memberA = CreateNamedPlayer(91321, "Bgswapone");
    TestPlayer* memberB = CreateNamedPlayer(91322, "Bgswaptwo");
    TestPlayer* bgLeader = CreateNamedPlayer(91323, "Bgonlylead");

    SubgroupTestRaid raid(GROUPTYPE_RAID, 91320, leader);
    raid.AddTestMember(leader, 0);
    raid.AddTestMember(memberA, 0);
    raid.AddOriginalTestMember(memberB, 1);

    SubgroupTestRaid bgRaid(GROUPTYPE_BGRAID, 91321, bgLeader, true);
    bgRaid.AddTestMember(bgLeader, 0);
    bgRaid.AddTestMember(memberB, 0);

    DrainQueuedCharacterOperations();
    GroupSubgroupCapture::GroupLists.clear();

    WorldPacket swapPkt = MakeSwapPacket(memberA->GetName(), memberB->GetName());
    leader->GetSession()->HandleGroupSwapSubGroupOpcode(swapPkt);

    EXPECT_EQ(raid.GetMemberGroup(memberA->GetGUID()), 1u);
    EXPECT_EQ(raid.GetMemberGroup(memberB->GetGUID()), 0u);
    EXPECT_EQ(memberA->GetSubGroup(), 1u);
    EXPECT_EQ(memberB->GetOriginalSubGroup(), 0u);
    EXPECT_EQ(memberB->GetSubGroup(), 0u);

    EXPECT_EQ(GroupSubgroupCapture::GroupListsFor(leader->GetSession()).size(), 1u);
    EXPECT_EQ(GroupSubgroupCapture::GroupListsFor(memberA->GetSession()).size(), 1u);

    QueuedCharacterOperations const dbOps = DrainQueuedCharacterOperations();
    EXPECT_EQ(dbOps.Operations, 1u);
    ASSERT_EQ(dbOps.TransactionSizes.size(), 1u);
    EXPECT_EQ(dbOps.TransactionSizes[0], 2u);
}

// The client of the raid leader shows the member in the new group at once. When that group is full, the leader gets
// the raid list again, so that the raid window puts the member back. The others get nothing.
// cppcheck-suppress syntaxError
TEST_F(GroupSubgroupSwapTest, MoveToFullSubgroupSendsRaidListToLeader)
{
    std::vector<TestPlayer*> members;
    members.reserve(6);
    for (uint32 i = 0; i < 6; ++i)
        members.push_back(CreateNamedPlayer(91340 + i, "Fullmem" + std::to_string(i)));

    SubgroupTestRaid raid(GROUPTYPE_RAID, 91340, members[0]);
    for (uint32 i = 0; i < 5; ++i)
        raid.AddTestMember(members[i], 0);

    raid.AddTestMember(members[5], 1);

    DrainQueuedCharacterOperations();
    GroupSubgroupCapture::GroupLists.clear();

    TestPlayer* leader = members[0];
    TestPlayer* moved = members[5];

    WorldPacket movePkt = MakeChangeSubgroupPacket(moved->GetName(), 0);
    leader->GetSession()->HandleGroupChangeSubGroupOpcode(movePkt);

    EXPECT_EQ(raid.GetMemberGroup(moved->GetGUID()), 1u);
    EXPECT_EQ(moved->GetSubGroup(), 1u);

    ASSERT_EQ(GroupSubgroupCapture::GroupLists.size(), 1u);
    EXPECT_EQ(GroupSubgroupCapture::GroupLists[0].Session, leader->GetSession());
    EXPECT_EQ(GroupSubgroupCapture::GroupLists[0].MemberSubgroups.at(moved->GetGUID()), 1u);
}
