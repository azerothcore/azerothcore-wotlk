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
#include "Transaction.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include <cstddef>
#include <cstdint>
#include <string>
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

uint32 CountAndDrainQueuedCharacterOperations()
{
    return DrainQueuedCharacterOperations().Operations;
}

class PartyAssignmentTestGroup : public Group
{
public:
    PartyAssignmentTestGroup(uint8 groupType, ObjectGuid::LowType groupGuidLow, Player* leader)
    {
        m_groupType = GroupType(groupType);
        m_guid = ObjectGuid::Create<HighGuid::Group>(groupGuidLow);
        m_leaderGuid = leader->GetGUID();
        m_leaderName = leader->GetName();
        if (isRaidGroup())
            _initRaidSubGroupsCounter();
    }

    ~PartyAssignmentTestGroup()
    {
        m_bgGroup = nullptr;
        m_bfGroup = nullptr;

        for (Player* player : _linked)
        {
            if (player->GetGroup() == this)
                player->SetGroup(nullptr);
        }
    }

    void AddTestMember(Player* player, uint8 flags = 0)
    {
        MemberSlot slot;
        slot.guid = player->GetGUID();
        slot.name = player->GetName();
        slot.group = 0;
        slot.flags = flags;
        slot.roles = 0;
        m_memberSlots.push_back(slot);
        SubGroupCounterIncrease(0);

        player->SetGroup(this, 0);
        _linked.push_back(player);
    }

    uint8 GetTestMemberFlags(ObjectGuid guid) const
    {
        for (MemberSlot const& slot : GetMemberSlots())
        {
            if (slot.guid == guid)
                return slot.flags;
        }

        return 0;
    }

    void MarkAsBattlegroundGroup(Battleground* bg)
    {
        m_bgGroup = bg;
    }

private:
    std::vector<Player*> _linked;
};

class PartyAssignmentTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        CharacterDatabase.InitPreparedStatementSizesForTest(MAX_CHARACTERDATABASE_STATEMENTS, 32);
        CountAndDrainQueuedCharacterOperations();

        Leader = CreateNamedPlayer(91101, "PartyLeader");
        MemberA = CreateNamedPlayer(91102, "TankMember");
        MemberB = CreateNamedPlayer(91103, "AssistMember");
    }

    void TearDown() override
    {
        for (TestPlayer* player : _added)
            ObjectAccessor::RemoveObject<Player>(player);
        _added.clear();

        CountAndDrainQueuedCharacterOperations();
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

    static WorldPacket MakePartyAssignment(uint8 assignment, bool apply, ObjectGuid guid)
    {
        WorldPacket packet(MSG_PARTY_ASSIGNMENT, 1 + 1 + 8);
        packet << assignment << apply << guid;
        return packet;
    }

    TestPlayer* Leader = nullptr;
    TestPlayer* MemberA = nullptr;
    TestPlayer* MemberB = nullptr;

private:
    std::vector<TestPlayer*> _added;
};
}

// Five-player party leaders can assign Main Tank and Main Assist, while Raid Assistant stays raid-only
// cppcheck-suppress syntaxError
TEST_F(PartyAssignmentTest, MainTankAndMainAssistAllowedInFivePlayerParty)
{
    PartyAssignmentTestGroup grp(GROUPTYPE_NORMAL, 91101, Leader);
    grp.AddTestMember(Leader);
    grp.AddTestMember(MemberA);
    grp.AddTestMember(MemberB);

    WorldPacket assignTank = MakePartyAssignment(GROUP_ASSIGN_MAINTANK, true, MemberA->GetGUID());
    Leader->GetSession()->HandlePartyAssignmentOpcode(assignTank);
    EXPECT_EQ(grp.GetTestMemberFlags(MemberA->GetGUID()), uint8(MEMBER_FLAG_MAINTANK));

    WorldPacket assignAssist = MakePartyAssignment(GROUP_ASSIGN_MAINASSIST, true, MemberB->GetGUID());
    Leader->GetSession()->HandlePartyAssignmentOpcode(assignAssist);
    EXPECT_EQ(grp.GetTestMemberFlags(MemberB->GetGUID()), uint8(MEMBER_FLAG_MAINASSIST));
    EXPECT_EQ(grp.GetTestMemberFlags(MemberA->GetGUID()), uint8(MEMBER_FLAG_MAINTANK));

    WorldPacket promoteAssistant(CMSG_GROUP_ASSISTANT_LEADER, 8 + 1);
    promoteAssistant << MemberA->GetGUID() << true;
    Leader->GetSession()->HandleGroupAssistantLeaderOpcode(promoteAssistant);
    EXPECT_EQ(grp.GetTestMemberFlags(MemberA->GetGUID()) & MEMBER_FLAG_ASSISTANT, 0u);
}

// Assigning multiple Main Tanks keeps earlier holders, and clearing with an empty guid clears all of them in DB
// cppcheck-suppress syntaxError
TEST_F(PartyAssignmentTest, MultipleMainTanksAndClearAllPersistToDatabase)
{
    PartyAssignmentTestGroup grp(GROUPTYPE_RAID, 91102, Leader);
    grp.AddTestMember(Leader);
    grp.AddTestMember(MemberA);
    grp.AddTestMember(MemberB);

    WorldPacket assignA = MakePartyAssignment(GROUP_ASSIGN_MAINTANK, true, MemberA->GetGUID());
    Leader->GetSession()->HandlePartyAssignmentOpcode(assignA);
    ASSERT_EQ(grp.GetTestMemberFlags(MemberA->GetGUID()), uint8(MEMBER_FLAG_MAINTANK));
    CountAndDrainQueuedCharacterOperations();

    // Assigning Main Tank to MemberB keeps MemberA as Main Tank and writes only MemberB's row
    WorldPacket assignB = MakePartyAssignment(GROUP_ASSIGN_MAINTANK, true, MemberB->GetGUID());
    Leader->GetSession()->HandlePartyAssignmentOpcode(assignB);
    EXPECT_EQ(grp.GetTestMemberFlags(MemberA->GetGUID()), uint8(MEMBER_FLAG_MAINTANK));
    EXPECT_EQ(grp.GetTestMemberFlags(MemberB->GetGUID()), uint8(MEMBER_FLAG_MAINTANK));
    EXPECT_EQ(CountAndDrainQueuedCharacterOperations(), 1u);

    // Clearing with an empty guid removes Main Tank from every holder in one transaction
    WorldPacket clearAll = MakePartyAssignment(GROUP_ASSIGN_MAINTANK, false, ObjectGuid::Empty);
    Leader->GetSession()->HandlePartyAssignmentOpcode(clearAll);
    EXPECT_EQ(grp.GetTestMemberFlags(MemberA->GetGUID()), 0u);
    EXPECT_EQ(grp.GetTestMemberFlags(MemberB->GetGUID()), 0u);
    QueuedCharacterOperations clearOps = DrainQueuedCharacterOperations();
    EXPECT_EQ(clearOps.Operations, 1u);
    ASSERT_EQ(clearOps.TransactionSizes.size(), 1u);
    EXPECT_EQ(clearOps.TransactionSizes[0], 2u);

    // Clearing again when no member holds Main Tank queues nothing
    WorldPacket clearNone = MakePartyAssignment(GROUP_ASSIGN_MAINTANK, false, ObjectGuid::Empty);
    Leader->GetSession()->HandlePartyAssignmentOpcode(clearNone);
    EXPECT_EQ(CountAndDrainQueuedCharacterOperations(), 0u);
}

// Assigning multiple Main Assists keeps earlier holders, and clearing all Main Assists leaves Main Tanks intact
// cppcheck-suppress syntaxError
TEST_F(PartyAssignmentTest, MultipleMainAssistsAndClearAllPersistToDatabase)
{
    PartyAssignmentTestGroup grp(GROUPTYPE_RAID, 91106, Leader);
    grp.AddTestMember(Leader);
    grp.AddTestMember(MemberA);
    grp.AddTestMember(MemberB);

    WorldPacket assignTank = MakePartyAssignment(GROUP_ASSIGN_MAINTANK, true, Leader->GetGUID());
    Leader->GetSession()->HandlePartyAssignmentOpcode(assignTank);
    WorldPacket assignAssistA = MakePartyAssignment(GROUP_ASSIGN_MAINASSIST, true, MemberA->GetGUID());
    Leader->GetSession()->HandlePartyAssignmentOpcode(assignAssistA);
    ASSERT_EQ(grp.GetTestMemberFlags(MemberA->GetGUID()), uint8(MEMBER_FLAG_MAINASSIST));
    CountAndDrainQueuedCharacterOperations();

    WorldPacket assignAssistB = MakePartyAssignment(GROUP_ASSIGN_MAINASSIST, true, MemberB->GetGUID());
    Leader->GetSession()->HandlePartyAssignmentOpcode(assignAssistB);
    EXPECT_EQ(grp.GetTestMemberFlags(MemberA->GetGUID()), uint8(MEMBER_FLAG_MAINASSIST));
    EXPECT_EQ(grp.GetTestMemberFlags(MemberB->GetGUID()), uint8(MEMBER_FLAG_MAINASSIST));
    EXPECT_EQ(grp.GetTestMemberFlags(Leader->GetGUID()), uint8(MEMBER_FLAG_MAINTANK));
    EXPECT_EQ(CountAndDrainQueuedCharacterOperations(), 1u);

    WorldPacket clearAllAssist = MakePartyAssignment(GROUP_ASSIGN_MAINASSIST, false, ObjectGuid::Empty);
    Leader->GetSession()->HandlePartyAssignmentOpcode(clearAllAssist);
    EXPECT_EQ(grp.GetTestMemberFlags(MemberA->GetGUID()), 0u);
    EXPECT_EQ(grp.GetTestMemberFlags(MemberB->GetGUID()), 0u);
    EXPECT_EQ(grp.GetTestMemberFlags(Leader->GetGUID()), uint8(MEMBER_FLAG_MAINTANK));
    QueuedCharacterOperations clearOps = DrainQueuedCharacterOperations();
    EXPECT_EQ(clearOps.Operations, 1u);
    ASSERT_EQ(clearOps.TransactionSizes.size(), 1u);
    EXPECT_EQ(clearOps.TransactionSizes[0], 2u);
}

// Switching a member between Main Tank and Main Assist clears the opposite role while preserving Raid Assistant
// cppcheck-suppress syntaxError
TEST_F(PartyAssignmentTest, SwitchingBetweenMainTankAndMainAssistClearsOppositeFlag)
{
    PartyAssignmentTestGroup grp(GROUPTYPE_RAID, 91107, Leader);
    grp.AddTestMember(Leader);
    grp.AddTestMember(MemberA, MEMBER_FLAG_ASSISTANT);

    WorldPacket assignTankA = MakePartyAssignment(GROUP_ASSIGN_MAINTANK, true, MemberA->GetGUID());
    Leader->GetSession()->HandlePartyAssignmentOpcode(assignTankA);
    ASSERT_EQ(grp.GetTestMemberFlags(MemberA->GetGUID()), uint8(MEMBER_FLAG_ASSISTANT | MEMBER_FLAG_MAINTANK));
    CountAndDrainQueuedCharacterOperations();

    // Switching MemberA to Main Assist clears Main Tank on MemberA without clearing Assistant
    WorldPacket assignAssistA = MakePartyAssignment(GROUP_ASSIGN_MAINASSIST, true, MemberA->GetGUID());
    Leader->GetSession()->HandlePartyAssignmentOpcode(assignAssistA);
    EXPECT_EQ(grp.GetTestMemberFlags(MemberA->GetGUID()), uint8(MEMBER_FLAG_ASSISTANT | MEMBER_FLAG_MAINASSIST));
    EXPECT_EQ(CountAndDrainQueuedCharacterOperations(), 1u);

    // Switching MemberA back to Main Tank clears Main Assist on MemberA without clearing Assistant
    WorldPacket assignTankAgain = MakePartyAssignment(GROUP_ASSIGN_MAINTANK, true, MemberA->GetGUID());
    Leader->GetSession()->HandlePartyAssignmentOpcode(assignTankAgain);
    EXPECT_EQ(grp.GetTestMemberFlags(MemberA->GetGUID()), uint8(MEMBER_FLAG_ASSISTANT | MEMBER_FLAG_MAINTANK));
    EXPECT_EQ(CountAndDrainQueuedCharacterOperations(), 1u);
}

// Five-player parties can also assign multiple Main Tanks and switch a member's role cleanly
// cppcheck-suppress syntaxError
TEST_F(PartyAssignmentTest, MultipleMainTanksAllowedInFivePlayerParty)
{
    PartyAssignmentTestGroup grp(GROUPTYPE_NORMAL, 91108, Leader);
    grp.AddTestMember(Leader);
    grp.AddTestMember(MemberA);
    grp.AddTestMember(MemberB);

    WorldPacket assignA = MakePartyAssignment(GROUP_ASSIGN_MAINTANK, true, MemberA->GetGUID());
    Leader->GetSession()->HandlePartyAssignmentOpcode(assignA);
    WorldPacket assignB = MakePartyAssignment(GROUP_ASSIGN_MAINTANK, true, MemberB->GetGUID());
    Leader->GetSession()->HandlePartyAssignmentOpcode(assignB);
    EXPECT_EQ(grp.GetTestMemberFlags(MemberA->GetGUID()), uint8(MEMBER_FLAG_MAINTANK));
    EXPECT_EQ(grp.GetTestMemberFlags(MemberB->GetGUID()), uint8(MEMBER_FLAG_MAINTANK));

    WorldPacket swapA = MakePartyAssignment(GROUP_ASSIGN_MAINASSIST, true, MemberA->GetGUID());
    Leader->GetSession()->HandlePartyAssignmentOpcode(swapA);
    EXPECT_EQ(grp.GetTestMemberFlags(MemberA->GetGUID()), uint8(MEMBER_FLAG_MAINASSIST));
    EXPECT_EQ(grp.GetTestMemberFlags(MemberB->GetGUID()), uint8(MEMBER_FLAG_MAINTANK));
}

// Assigning Main Tank to its holder again must not queue a clear next to the set of the same row
// cppcheck-suppress syntaxError
TEST_F(PartyAssignmentTest, AssigningTheHolderAgainWritesTheFlagOnce)
{
    PartyAssignmentTestGroup grp(GROUPTYPE_RAID, 91105, Leader);
    grp.AddTestMember(Leader);
    grp.AddTestMember(MemberA);

    for (int i = 0; i < 2; ++i)
    {
        CountAndDrainQueuedCharacterOperations();
        WorldPacket assign = MakePartyAssignment(GROUP_ASSIGN_MAINTANK, true, MemberA->GetGUID());
        Leader->GetSession()->HandlePartyAssignmentOpcode(assign);
        EXPECT_EQ(grp.GetTestMemberFlags(MemberA->GetGUID()), uint8(MEMBER_FLAG_MAINTANK));
        EXPECT_EQ(CountAndDrainQueuedCharacterOperations(), 1u);
    }
}

// Clearing Main Tank on a member who is not Main Tank must leave the actual Main Tank intact
// cppcheck-suppress syntaxError
TEST_F(PartyAssignmentTest, ClearingNonHolderDoesNotStripActualMainTank)
{
    PartyAssignmentTestGroup grp(GROUPTYPE_RAID, 91103, Leader);
    grp.AddTestMember(Leader);
    grp.AddTestMember(MemberA);
    grp.AddTestMember(MemberB);

    WorldPacket assignA = MakePartyAssignment(GROUP_ASSIGN_MAINTANK, true, MemberA->GetGUID());
    Leader->GetSession()->HandlePartyAssignmentOpcode(assignA);
    ASSERT_EQ(grp.GetTestMemberFlags(MemberA->GetGUID()), uint8(MEMBER_FLAG_MAINTANK));

    WorldPacket clearB = MakePartyAssignment(GROUP_ASSIGN_MAINTANK, false, MemberB->GetGUID());
    Leader->GetSession()->HandlePartyAssignmentOpcode(clearB);
    EXPECT_EQ(grp.GetTestMemberFlags(MemberA->GetGUID()), uint8(MEMBER_FLAG_MAINTANK));
    EXPECT_EQ(grp.GetTestMemberFlags(MemberB->GetGUID()), 0u);
}

// Battleground groups are not stored in the character database and must not queue member flag updates
// cppcheck-suppress syntaxError
TEST_F(PartyAssignmentTest, BattlegroundGroupSkipsMemberFlagDatabaseWrites)
{
    PartyAssignmentTestGroup grp(GROUPTYPE_BGRAID, 91104, Leader);
    grp.MarkAsBattlegroundGroup(reinterpret_cast<Battleground*>(1));
    grp.AddTestMember(Leader);
    grp.AddTestMember(MemberA);
    CountAndDrainQueuedCharacterOperations();

    WorldPacket assignA = MakePartyAssignment(GROUP_ASSIGN_MAINTANK, true, MemberA->GetGUID());
    Leader->GetSession()->HandlePartyAssignmentOpcode(assignA);
    EXPECT_EQ(grp.GetTestMemberFlags(MemberA->GetGUID()), uint8(MEMBER_FLAG_MAINTANK));
    EXPECT_EQ(CountAndDrainQueuedCharacterOperations(), 0u);

    WorldPacket clearAll = MakePartyAssignment(GROUP_ASSIGN_MAINTANK, false, ObjectGuid::Empty);
    Leader->GetSession()->HandlePartyAssignmentOpcode(clearAll);
    EXPECT_EQ(grp.GetTestMemberFlags(MemberA->GetGUID()), 0u);
    EXPECT_EQ(CountAndDrainQueuedCharacterOperations(), 0u);
}
