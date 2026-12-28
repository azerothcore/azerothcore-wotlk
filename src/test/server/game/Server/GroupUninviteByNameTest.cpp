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
#include "LFGMgr.h"
#include "ObjectAccessor.h"
#include "Opcodes.h"
#include "Player.h"
#include "ScriptDefines/ServerScript.h"
#include "WorldConfig.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include <string>
#include <vector>

namespace
{
struct PartyCommandResult
{
    uint32 Operation = 0;
    std::string Member;
    uint32 Result = 0;
    uint32 Value = 0;
};

class PartyResultCapture : public ServerScript
{
public:
    PartyResultCapture() : ServerScript("GroupUninviteByNameCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (!Active || packet.GetOpcode() != SMSG_PARTY_COMMAND_RESULT)
            return;

        WorldPacket copy(packet);
        PartyCommandResult result;
        copy >> result.Operation >> result.Member >> result.Result >> result.Value;
        Sent.emplace_back(session, result);
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new PartyResultCapture();
    }

    static std::vector<PartyCommandResult> ForSession(WorldSession* session)
    {
        std::vector<PartyCommandResult> results;
        for (auto const& [sentTo, result] : Sent)
        {
            if (sentTo == session)
                results.push_back(result);
        }

        return results;
    }

    inline static PartyResultCapture* Instance = nullptr;
    inline static bool Active = false;
    inline static std::vector<std::pair<WorldSession*, PartyCommandResult>> Sent;
};

void DrainQueuedCharacterOperations()
{
    while (SQLOperation* op = CharacterDatabase.PopQueuedOperationForTest())
        delete op;
}

class TestGroup : public Group
{
public:
    TestGroup(uint8 groupType, ObjectGuid::LowType groupGuidLow, Player* leader)
    {
        m_groupType = GroupType(groupType);
        m_guid = ObjectGuid::Create<HighGuid::Group>(groupGuidLow);
        m_leaderGuid = leader->GetGUID();
        m_leaderName = leader->GetName();
        if (isRaidGroup())
            _initRaidSubGroupsCounter();
    }

    ~TestGroup()
    {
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

private:
    std::vector<Player*> _linked;
};

class GroupUninviteByNameTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        PartyResultCapture::EnsureRegistered();

        CharacterDatabase.InitPreparedStatementSizesForTest(MAX_CHARACTERDATABASE_STATEMENTS, 32);
        DrainQueuedCharacterOperations();

        ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_LFG_MAX_KICK_COUNT)).WillByDefault(Return(3));

        Leader = CreateNamedPlayer(90601, "Leader");
        Assistant = CreateNamedPlayer(90602, "Assistant");
        Member = CreateNamedPlayer(90603, "Member");
        Fourth = CreateNamedPlayer(90604, "Fourth");

        PartyResultCapture::Sent.clear();
        PartyResultCapture::Active = true;
    }

    void TearDown() override
    {
        PartyResultCapture::Active = false;
        PartyResultCapture::Sent.clear();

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

    static WorldPacket MakeUninviteByName(std::string const& name)
    {
        WorldPacket packet(CMSG_GROUP_UNINVITE, name.size() + 1);
        packet << name;
        return packet;
    }

    TestPlayer* Leader = nullptr;
    TestPlayer* Assistant = nullptr;
    TestPlayer* Member = nullptr;
    TestPlayer* Fourth = nullptr;

private:
    std::vector<TestPlayer*> _added;
};
}

// A raid assistant's by-name uninvite of the leader is refused like the by-guid request
// cppcheck-suppress syntaxError
TEST_F(GroupUninviteByNameTest, AssistantCannotUninviteLeaderByName)
{
    TestGroup grp(GROUPTYPE_RAID, 90601, Leader);
    grp.AddTestMember(Leader);
    grp.AddTestMember(Assistant, MEMBER_FLAG_ASSISTANT);
    grp.AddTestMember(Member);
    grp.AddTestMember(Fourth);

    WorldPacket packet = MakeUninviteByName("Leader");
    Assistant->GetSession()->HandleGroupUninviteOpcode(packet);

    EXPECT_TRUE(grp.IsMember(Leader->GetGUID()));
    EXPECT_TRUE(grp.IsLeader(Leader->GetGUID()));
    EXPECT_EQ(grp.GetMembersCount(), 4u);

    auto const results = PartyResultCapture::ForSession(Assistant->GetSession());
    ASSERT_EQ(results.size(), 1u);
    EXPECT_EQ(results[0].Operation, uint32(PARTY_OP_UNINVITE));
    EXPECT_EQ(results[0].Member, "Leader");
    EXPECT_EQ(results[0].Result, uint32(ERR_NOT_LEADER));
}

// A by-name uninvite in a dungeon finder group carries no reason, so no vote kick starts
// cppcheck-suppress syntaxError
TEST_F(GroupUninviteByNameTest, DungeonFinderUninviteByNameNeedsReason)
{
    TestGroup grp(GROUPTYPE_LFG | GROUPTYPE_LFG_RESTRICTED, 90602, Leader);
    grp.AddTestMember(Leader);
    grp.AddTestMember(Assistant);
    grp.AddTestMember(Member);
    grp.AddTestMember(Fourth);

    WorldPacket packet = MakeUninviteByName("Member");
    Leader->GetSession()->HandleGroupUninviteOpcode(packet);

    EXPECT_NE(sLFGMgr->GetState(grp.GetGUID()), lfg::LFG_STATE_BOOT);
    EXPECT_TRUE(grp.IsMember(Member->GetGUID()));

    auto const results = PartyResultCapture::ForSession(Leader->GetSession());
    ASSERT_EQ(results.size(), 1u);
    EXPECT_EQ(results[0].Operation, uint32(PARTY_OP_UNINVITE));
    EXPECT_EQ(results[0].Member, "Member");
    EXPECT_EQ(results[0].Result, uint32(ERR_VOTE_KICK_REASON_NEEDED));
}
