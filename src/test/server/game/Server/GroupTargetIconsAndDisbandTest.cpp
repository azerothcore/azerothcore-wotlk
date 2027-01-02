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

#include "ByteBuffer.h"
#include "DatabaseEnv.h"
#include "Define.h"
#include "Group.h"
#include "ObjectAccessor.h"
#include "ObjectGuid.h"
#include "Opcodes.h"
#include "Player.h"
#include "ScriptDefines/ServerScript.h"
#include "SharedDefines.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include "gtest/gtest.h"
#include <initializer_list>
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

class GroupPacketCapture : public ServerScript
{
public:
    GroupPacketCapture() : ServerScript("GroupTargetIconsAndDisbandCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (!Active)
            return;

        uint16 const opcode = packet.GetOpcode();
        if (opcode != MSG_RAID_TARGET_UPDATE && opcode != SMSG_GROUP_DESTROYED
            && opcode != SMSG_GROUP_UNINVITE && opcode != SMSG_GROUP_LIST)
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
            Instance = new GroupPacketCapture();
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

    static std::vector<CapturedPacket> AllForSession(WorldSession* session)
    {
        std::vector<CapturedPacket> result;
        for (auto const& pkt : Packets)
        {
            if (pkt.Session == session)
                result.push_back(pkt);
        }

        return result;
    }

    inline static GroupPacketCapture* Instance = nullptr;
    inline static bool Active = false;
    inline static std::vector<CapturedPacket> Packets;
};

void DrainQueuedCharacterOperations()
{
    while (SQLOperation* op = CharacterDatabase.PopQueuedOperationForTest())
        delete op;
}

// Checks that the player got one raid or party list, and that it is the list of this group
void ExpectOnlyGroupList(Player* player, Group const& group)
{
    auto const lists = GroupPacketCapture::ForSession(player->GetSession(), SMSG_GROUP_LIST);
    ASSERT_EQ(lists.size(), 1u);

    ByteBuffer data(lists[0].Body.size());
    data.append(lists[0].Body.data(), lists[0].Body.size());
    uint8 groupType = 0;
    uint8 subgroup = 0;
    uint8 flags = 0;
    uint8 roles = 0;
    ObjectGuid groupGuid;
    uint32 counter = 0;
    uint32 otherMembers = 0;
    data >> groupType >> subgroup >> flags >> roles >> groupGuid >> counter >> otherMembers;

    EXPECT_EQ(groupType, uint8(group.GetGroupType()));
    EXPECT_EQ(groupGuid, group.GetGUID());

    std::set<ObjectGuid> members{ player->GetGUID() };
    for (uint32 i = 0; i < otherMembers; ++i)
    {
        std::string name;
        ObjectGuid guid;
        uint32 stateGroupFlagsRoles = 0;
        data >> name >> guid >> stateGroupFlagsRoles;
        members.insert(guid);
    }

    std::set<ObjectGuid> expected;
    for (Group::MemberSlot const& slot : group.GetMemberSlots())
        expected.insert(slot.guid);

    EXPECT_EQ(members, expected);
}

class TestGroup : public Group
{
public:
    TestGroup(uint8 groupType, ObjectGuid::LowType groupGuidLow, Player* leader, bool isBattlefield = false,
        bool isBattleground = false)
    {
        m_groupType = GroupType(groupType);
        m_guid = ObjectGuid::Create<HighGuid::Group>(groupGuidLow);
        m_leaderGuid = leader->GetGUID();
        m_leaderName = leader->GetName();
        if (isBattlefield)
            m_bfGroup = reinterpret_cast<Battlefield*>(0x1);

        if (isBattleground)
            m_bgGroup = reinterpret_cast<Battleground*>(0x1);

        if (isRaidGroup())
            _initRaidSubGroupsCounter();
    }

    ~TestGroup()
    {
        for (Player* player : _linkedMembers)
        {
            if (player->GetGroup() == this)
                player->SetGroup(nullptr);

            if (player->GetOriginalGroup() == this)
                player->SetOriginalGroup(nullptr);
        }

        while (GroupReference* ref = GetFirstMember())
            ref->unlink();

        m_bgGroup = nullptr;
    }

    void AddCurrentMember(Player* player, uint8 flags = 0)
    {
        AddSlot(player->GetGUID(), player->GetName(), flags);
        player->SetGroup(this, 0);
        _linkedMembers.push_back(player);
    }

    void AddOriginalMember(Player* player, uint8 flags = 0)
    {
        AddSlot(player->GetGUID(), player->GetName(), flags);
        player->SetOriginalGroup(this, 0);
        _linkedMembers.push_back(player);
    }

    void AddOfflineMember(ObjectGuid guid, std::string const& name)
    {
        AddSlot(guid, name, 0);
    }

private:
    void AddSlot(ObjectGuid guid, std::string const& name, uint8 flags)
    {
        MemberSlot slot;
        slot.guid = guid;
        slot.name = name;
        slot.group = 0;
        slot.flags = flags;
        slot.roles = 0;
        m_memberSlots.push_back(slot);
        SubGroupCounterIncrease(0);
    }

    std::vector<Player*> _linkedMembers;
};

WorldPacket MakeTargetIconListRequest()
{
    WorldPacket pkt(MSG_RAID_TARGET_UPDATE, 1);
    pkt << uint8(0xFF);
    return pkt;
}

WorldPacket MakeSetTargetIconPacket(uint8 iconId, ObjectGuid targetGuid)
{
    WorldPacket pkt(MSG_RAID_TARGET_UPDATE, 1 + 8);
    pkt << iconId;
    pkt << targetGuid;
    return pkt;
}

std::vector<std::pair<uint8, ObjectGuid>> DecodeTargetIconList(CapturedPacket const& pkt)
{
    ByteBuffer buf(pkt.Body.size());
    if (!pkt.Body.empty())
        buf.append(pkt.Body.data(), pkt.Body.size());

    uint8 fullUpdate = 0;
    buf >> fullUpdate;
    EXPECT_EQ(fullUpdate, uint8(1));

    std::vector<std::pair<uint8, ObjectGuid>> icons;
    while (buf.rpos() < buf.size())
    {
        uint8 id = 0;
        ObjectGuid target;
        buf >> id >> target;
        icons.emplace_back(id, target);
    }

    return icons;
}

class GroupTargetIconsAndDisbandTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        GroupPacketCapture::EnsureRegistered();

        CharacterDatabase.InitPreparedStatementSizesForTest(MAX_CHARACTERDATABASE_STATEMENTS, 32);
        DrainQueuedCharacterOperations();

        Leader = CreateNamedPlayer(90701, "Leader");
        MemberA = CreateNamedPlayer(90702, "MemberA");
        MemberB = CreateNamedPlayer(90703, "MemberB");
        Outsider = CreateNamedPlayer(90704, "Outsider");

        GroupPacketCapture::Packets.clear();
        GroupPacketCapture::Active = true;
    }

    void TearDown() override
    {
        GroupPacketCapture::Active = false;
        GroupPacketCapture::Packets.clear();

        for (TestPlayer* player : _added)
        {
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
        player->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
        ObjectAccessor::AddObject<Player>(player);
        _added.push_back(player);
        return player;
    }

    TestPlayer* Leader = nullptr;
    TestPlayer* MemberA = nullptr;
    TestPlayer* MemberB = nullptr;
    TestPlayer* Outsider = nullptr;

private:
    std::vector<TestPlayer*> _added;
};
}

// Adding a member to a party keeps existing target icons so the new member receives the current icon list.
// cppcheck-suppress syntaxError
TEST_F(GroupTargetIconsAndDisbandTest, PartyAddMemberPreservesTargetIcons)
{
    TestGroup party(GROUPTYPE_NORMAL, 90710, Leader);
    party.AddCurrentMember(Leader);
    party.AddCurrentMember(MemberA);

    ObjectGuid const markedUnit = ObjectGuid::Create<HighGuid::Unit>(1234, 90750);
    party.SetTargetIcon(7, Leader->GetGUID(), markedUnit);
    party.SetTargetIcon(0, Leader->GetGUID(), MemberA->GetGUID());

    ASSERT_TRUE(party.AddMember(MemberB));

    EXPECT_EQ(party.GetTargetIcon(7), markedUnit);
    EXPECT_EQ(party.GetTargetIcon(0), MemberA->GetGUID());

    GroupPacketCapture::Packets.clear();
    WorldPacket request = MakeTargetIconListRequest();
    MemberB->GetSession()->HandleRaidTargetUpdateOpcode(request);

    auto const replies = GroupPacketCapture::ForSession(MemberB->GetSession(), MSG_RAID_TARGET_UPDATE);
    ASSERT_EQ(replies.size(), 1u);

    auto const icons = DecodeTargetIconList(replies[0]);
    ASSERT_EQ(icons.size(), 2u);
    EXPECT_EQ(icons[0].first, uint8(0));
    EXPECT_EQ(icons[0].second, MemberA->GetGUID());
    EXPECT_EQ(icons[1].first, uint8(7));
    EXPECT_EQ(icons[1].second, markedUnit);
}

// Disbanding a battlefield raid while members still have an original party must not send SMSG_GROUP_DESTROYED
// and must refresh only the players who were in the disbanded raid, not unaffected original-party members.
// cppcheck-suppress syntaxError
TEST_F(GroupTargetIconsAndDisbandTest, DisbandingBattlefieldRaidPreservesOriginalParty)
{
    TestGroup origParty(GROUPTYPE_NORMAL, 90720, Leader);
    origParty.AddCurrentMember(Leader);
    origParty.AddCurrentMember(MemberA);
    origParty.AddCurrentMember(MemberB);

    // Disband deletes the group, so it has to be a plain Group. The battlefield pointer is never read.
    auto* bfRaid = new Group();
    bfRaid->SetBattlefieldGroup(reinterpret_cast<Battlefield*>(0x1));
    ASSERT_TRUE(bfRaid->Create(Leader));
    ASSERT_TRUE(bfRaid->AddMember(MemberA));
    ASSERT_EQ(Leader->GetOriginalGroup(), &origParty);
    ASSERT_EQ(MemberA->GetOriginalGroup(), &origParty);

    GroupPacketCapture::Packets.clear();
    bfRaid->Disband();

    EXPECT_EQ(Leader->GetGroup(), &origParty);
    EXPECT_EQ(MemberA->GetGroup(), &origParty);
    EXPECT_EQ(Leader->GetOriginalGroup(), nullptr);
    EXPECT_EQ(MemberA->GetOriginalGroup(), nullptr);

    EXPECT_TRUE(GroupPacketCapture::ForSession(Leader->GetSession(), SMSG_GROUP_DESTROYED).empty());
    EXPECT_TRUE(GroupPacketCapture::ForSession(MemberA->GetSession(), SMSG_GROUP_DESTROYED).empty());

    ExpectOnlyGroupList(Leader, origParty);
    ExpectOnlyGroupList(MemberA, origParty);
    EXPECT_TRUE(GroupPacketCapture::ForSession(MemberB->GetSession(), SMSG_GROUP_LIST).empty());
}

// Disbanding an original party while members are in a battlefield raid must not send SMSG_GROUP_DESTROYED
// and must not broadcast SMSG_GROUP_LIST to unrelated members of the surviving raid.
// cppcheck-suppress syntaxError
TEST_F(GroupTargetIconsAndDisbandTest, DisbandingOriginalPartyInsideBattlefieldRaidKeepsRaidIntact)
{
    TestGroup bfRaid(GROUPTYPE_BGRAID, 90722, Outsider, true);
    bfRaid.AddCurrentMember(Outsider);
    bfRaid.AddCurrentMember(Leader);
    bfRaid.AddCurrentMember(MemberA);

    // Disband deletes the group, so it has to be a plain Group
    auto* origParty = new Group();
    ASSERT_TRUE(origParty->Create(Leader));
    ASSERT_TRUE(origParty->AddMember(MemberA));
    ASSERT_EQ(Leader->GetOriginalGroup(), origParty);
    ASSERT_EQ(MemberA->GetOriginalGroup(), origParty);

    GroupPacketCapture::Packets.clear();
    origParty->Disband();

    EXPECT_EQ(Leader->GetGroup(), &bfRaid);
    EXPECT_EQ(MemberA->GetGroup(), &bfRaid);
    EXPECT_EQ(Leader->GetOriginalGroup(), nullptr);
    EXPECT_EQ(MemberA->GetOriginalGroup(), nullptr);

    EXPECT_TRUE(GroupPacketCapture::ForSession(Leader->GetSession(), SMSG_GROUP_DESTROYED).empty());
    EXPECT_TRUE(GroupPacketCapture::ForSession(MemberA->GetSession(), SMSG_GROUP_DESTROYED).empty());

    ExpectOnlyGroupList(Leader, bfRaid);
    ExpectOnlyGroupList(MemberA, bfRaid);
    EXPECT_TRUE(GroupPacketCapture::ForSession(Outsider->GetSession(), SMSG_GROUP_LIST).empty());
}

// Kicking a player from their original party while they are inside a battlefield raid must not send
// SMSG_GROUP_UNINVITE while they still belong to the surviving raid.
// cppcheck-suppress syntaxError
TEST_F(GroupTargetIconsAndDisbandTest, KickFromOriginalPartyInsideBattlefieldRaidSuppressesUninvite)
{
    TestGroup bfRaid(GROUPTYPE_BGRAID, 90724, Outsider, true);
    bfRaid.AddCurrentMember(Outsider);
    bfRaid.AddCurrentMember(MemberA);

    TestGroup origParty(GROUPTYPE_NORMAL, 90725, Leader);
    origParty.AddCurrentMember(Leader);
    origParty.AddOriginalMember(MemberA);
    origParty.AddCurrentMember(MemberB);

    GroupPacketCapture::Packets.clear();
    ASSERT_TRUE(origParty.RemoveMember(MemberA->GetGUID(), GROUP_REMOVEMETHOD_KICK, Leader->GetGUID()));

    EXPECT_EQ(MemberA->GetGroup(), &bfRaid);
    EXPECT_EQ(MemberA->GetOriginalGroup(), nullptr);
    EXPECT_TRUE(GroupPacketCapture::ForSession(MemberA->GetSession(), SMSG_GROUP_UNINVITE).empty());
    ExpectOnlyGroupList(MemberA, bfRaid);
}

// A group member who is temporarily hostile (such as during Mind Control or a duel) can still receive a target icon,
// while hostile players outside the group remain rejected.
// cppcheck-suppress syntaxError
TEST_F(GroupTargetIconsAndDisbandTest, RaidTargetUpdateAllowsHostileGroupMember)
{
    TestGroup party(GROUPTYPE_NORMAL, 90730, Leader);
    party.AddCurrentMember(Leader);
    party.AddCurrentMember(MemberA);

    MemberA->SetFaction(TEST_FACTION_HOSTILE_TO_ALL);
    Outsider->SetFaction(TEST_FACTION_HOSTILE_TO_ALL);
    ASSERT_TRUE(MemberA->IsHostileTo(Leader));
    ASSERT_TRUE(Outsider->IsHostileTo(Leader));

    WorldPacket markMember = MakeSetTargetIconPacket(7, MemberA->GetGUID());
    Leader->GetSession()->HandleRaidTargetUpdateOpcode(markMember);
    EXPECT_EQ(party.GetTargetIcon(7), MemberA->GetGUID());

    WorldPacket markOutsider = MakeSetTargetIconPacket(6, Outsider->GetGUID());
    Leader->GetSession()->HandleRaidTargetUpdateOpcode(markOutsider);
    EXPECT_TRUE(party.GetTargetIcon(6).IsEmpty());
}

// An offline member of the group can still be assigned a target icon, while an offline non-member is rejected.
// cppcheck-suppress syntaxError
TEST_F(GroupTargetIconsAndDisbandTest, RaidTargetUpdateAllowsOfflineGroupMember)
{
    TestGroup party(GROUPTYPE_NORMAL, 90731, Leader);
    party.AddCurrentMember(Leader);

    ObjectGuid const offlineMember = ObjectGuid::Create<HighGuid::Player>(90790);
    ObjectGuid const offlineOutsider = ObjectGuid::Create<HighGuid::Player>(90791);
    party.AddOfflineMember(offlineMember, "OfflineMember");

    ASSERT_EQ(ObjectAccessor::FindConnectedPlayer(offlineMember), nullptr);
    ASSERT_EQ(ObjectAccessor::FindConnectedPlayer(offlineOutsider), nullptr);

    WorldPacket markMember = MakeSetTargetIconPacket(5, offlineMember);
    Leader->GetSession()->HandleRaidTargetUpdateOpcode(markMember);
    EXPECT_EQ(party.GetTargetIcon(5), offlineMember);

    WorldPacket markOutsider = MakeSetTargetIconPacket(4, offlineOutsider);
    Leader->GetSession()->HandleRaidTargetUpdateOpcode(markOutsider);
    EXPECT_TRUE(party.GetTargetIcon(4).IsEmpty());
}

// Leaving a battleground raid back to a normal party sends the party's target icon list right after the group list,
// while entering the battleground raid from a normal party sends no extra icon list.
// cppcheck-suppress syntaxError
TEST_F(GroupTargetIconsAndDisbandTest, LeavingBattlegroundRaidRestoresPartyTargetIcons)
{
    TestGroup origParty(GROUPTYPE_NORMAL, 90740, Leader);
    origParty.AddCurrentMember(Leader);
    origParty.AddCurrentMember(MemberA);
    origParty.AddCurrentMember(MemberB);

    ObjectGuid const markedUnit = ObjectGuid::Create<HighGuid::Unit>(1234, 90751);
    origParty.SetTargetIcon(0, Leader->GetGUID(), markedUnit);
    origParty.SetTargetIcon(7, Leader->GetGUID(), MemberA->GetGUID());

    TestGroup bgRaid(GROUPTYPE_BGRAID, 90741, Outsider, false, true);
    bgRaid.AddCurrentMember(Outsider);

    GroupPacketCapture::Packets.clear();
    ASSERT_TRUE(bgRaid.AddMember(Leader));

    auto const enterPkts = GroupPacketCapture::AllForSession(Leader->GetSession());
    ASSERT_EQ(enterPkts.size(), 1u);
    EXPECT_EQ(enterPkts[0].Opcode, SMSG_GROUP_LIST);

    GroupPacketCapture::Packets.clear();
    ASSERT_TRUE(bgRaid.RemoveMember(Leader->GetGUID()));

    EXPECT_EQ(Leader->GetGroup(), &origParty);
    EXPECT_EQ(Leader->GetOriginalGroup(), nullptr);

    auto const leavePkts = GroupPacketCapture::AllForSession(Leader->GetSession());
    ASSERT_EQ(leavePkts.size(), 2u);
    EXPECT_EQ(leavePkts[0].Opcode, SMSG_GROUP_LIST);
    EXPECT_EQ(leavePkts[1].Opcode, MSG_RAID_TARGET_UPDATE);

    auto const icons = DecodeTargetIconList(leavePkts[1]);
    ASSERT_EQ(icons.size(), 2u);
    EXPECT_EQ(icons[0].first, uint8(0));
    EXPECT_EQ(icons[0].second, markedUnit);
    EXPECT_EQ(icons[1].first, uint8(7));
    EXPECT_EQ(icons[1].second, MemberA->GetGUID());
    EXPECT_TRUE(GroupPacketCapture::AllForSession(MemberB->GetSession()).empty());
}

// Disbanding a battlefield raid sends the restored party's target icons right after the group list for members with
// an original group, and sends no icon list to solo members.
// cppcheck-suppress syntaxError
TEST_F(GroupTargetIconsAndDisbandTest, DisbandingBattlefieldRaidRestoresNormalGroupTargetIcons)
{
    TestGroup origParty(GROUPTYPE_NORMAL, 90742, Leader);
    origParty.AddCurrentMember(Leader);
    origParty.AddCurrentMember(MemberA);
    origParty.AddCurrentMember(MemberB);
    origParty.SetTargetIcon(7, Leader->GetGUID(), MemberB->GetGUID());

    // Disband deletes the group, so it has to be a plain Group. The battlefield pointer is never read.
    auto* bfRaid = new Group();
    bfRaid->SetBattlefieldGroup(reinterpret_cast<Battlefield*>(0x1));
    ASSERT_TRUE(bfRaid->Create(Leader));
    ASSERT_TRUE(bfRaid->AddMember(MemberA));
    ASSERT_TRUE(bfRaid->AddMember(Outsider));
    bfRaid->SetTargetIcon(0, Leader->GetGUID(), Outsider->GetGUID());

    GroupPacketCapture::Packets.clear();
    bfRaid->Disband();

    for (Player* member : { Leader, MemberA })
    {
        auto const pkts = GroupPacketCapture::AllForSession(member->GetSession());
        ASSERT_EQ(pkts.size(), 2u);
        EXPECT_EQ(pkts[0].Opcode, SMSG_GROUP_LIST);
        EXPECT_EQ(pkts[1].Opcode, MSG_RAID_TARGET_UPDATE);

        auto const icons = DecodeTargetIconList(pkts[1]);
        ASSERT_EQ(icons.size(), 1u);
        EXPECT_EQ(icons[0].first, uint8(7));
        EXPECT_EQ(icons[0].second, MemberB->GetGUID());
    }

    EXPECT_TRUE(GroupPacketCapture::ForSession(Outsider->GetSession(), MSG_RAID_TARGET_UPDATE).empty());
    EXPECT_TRUE(GroupPacketCapture::AllForSession(MemberB->GetSession()).empty());
}

// Entering a battleground raid from a normal raid sends the battleground's target icons right after the group list,
// while a solo player joining the same battleground raid receives no extra icon list.
// cppcheck-suppress syntaxError
TEST_F(GroupTargetIconsAndDisbandTest, NormalRaidEnteringBattlegroundRaidReceivesTargetIconList)
{
    TestGroup normalRaid(GROUPTYPE_RAID, 90743, Leader);
    normalRaid.AddCurrentMember(Leader);
    normalRaid.AddCurrentMember(MemberA);
    normalRaid.SetTargetIcon(7, Leader->GetGUID(), Leader->GetGUID());

    TestGroup bgRaid(GROUPTYPE_BGRAID, 90744, MemberB, false, true);
    bgRaid.AddCurrentMember(MemberB);
    bgRaid.SetTargetIcon(0, MemberB->GetGUID(), MemberB->GetGUID());

    GroupPacketCapture::Packets.clear();
    ASSERT_TRUE(bgRaid.AddMember(Leader));

    auto const raidPkts = GroupPacketCapture::AllForSession(Leader->GetSession());
    ASSERT_EQ(raidPkts.size(), 2u);
    EXPECT_EQ(raidPkts[0].Opcode, SMSG_GROUP_LIST);
    EXPECT_EQ(raidPkts[1].Opcode, MSG_RAID_TARGET_UPDATE);

    auto const icons = DecodeTargetIconList(raidPkts[1]);
    ASSERT_EQ(icons.size(), 1u);
    EXPECT_EQ(icons[0].first, uint8(0));
    EXPECT_EQ(icons[0].second, MemberB->GetGUID());

    GroupPacketCapture::Packets.clear();
    ASSERT_TRUE(bgRaid.AddMember(Outsider));

    auto const soloPkts = GroupPacketCapture::AllForSession(Outsider->GetSession());
    ASSERT_EQ(soloPkts.size(), 1u);
    EXPECT_EQ(soloPkts[0].Opcode, SMSG_GROUP_LIST);
}

// Entering an unmarked battleground/battlefield raid from a normal raid sends an empty full icon list to clear old
// marks, and being kicked back to the normal raid restores the normal raid's icons right after the group list.
// cppcheck-suppress syntaxError
TEST_F(GroupTargetIconsAndDisbandTest, NormalRaidEnteringEmptyBattlegroundRaidClearsTargetIcons)
{
    TestGroup normalRaid(GROUPTYPE_RAID, 90745, Leader);
    normalRaid.AddCurrentMember(Leader);
    normalRaid.AddCurrentMember(MemberA);
    normalRaid.SetTargetIcon(7, Leader->GetGUID(), Leader->GetGUID());

    auto* bfRaid = new Group();
    bfRaid->SetBattlefieldGroup(reinterpret_cast<Battlefield*>(0x1));

    GroupPacketCapture::Packets.clear();
    ASSERT_TRUE(bfRaid->Create(Leader));

    auto const createPkts = GroupPacketCapture::AllForSession(Leader->GetSession());
    ASSERT_EQ(createPkts.size(), 2u);
    EXPECT_EQ(createPkts[0].Opcode, SMSG_GROUP_LIST);
    EXPECT_EQ(createPkts[1].Opcode, MSG_RAID_TARGET_UPDATE);
    EXPECT_TRUE(DecodeTargetIconList(createPkts[1]).empty());

    GroupPacketCapture::Packets.clear();
    ASSERT_TRUE(bfRaid->AddMember(MemberA));

    auto const joinPkts = GroupPacketCapture::AllForSession(MemberA->GetSession());
    ASSERT_EQ(joinPkts.size(), 2u);
    EXPECT_EQ(joinPkts[0].Opcode, SMSG_GROUP_LIST);
    EXPECT_EQ(joinPkts[1].Opcode, MSG_RAID_TARGET_UPDATE);
    EXPECT_TRUE(DecodeTargetIconList(joinPkts[1]).empty());

    bfRaid->SetTargetIcon(0, Leader->GetGUID(), MemberA->GetGUID());

    GroupPacketCapture::Packets.clear();
    ASSERT_TRUE(bfRaid->RemoveMember(MemberA->GetGUID(), GROUP_REMOVEMETHOD_KICK, Leader->GetGUID()));

    auto const kickPkts = GroupPacketCapture::AllForSession(MemberA->GetSession());
    ASSERT_EQ(kickPkts.size(), 2u);
    EXPECT_EQ(kickPkts[0].Opcode, SMSG_GROUP_LIST);
    EXPECT_EQ(kickPkts[1].Opcode, MSG_RAID_TARGET_UPDATE);

    auto const icons = DecodeTargetIconList(kickPkts[1]);
    ASSERT_EQ(icons.size(), 1u);
    EXPECT_EQ(icons[0].first, uint8(7));
    EXPECT_EQ(icons[0].second, Leader->GetGUID());

    bfRaid->Disband();
}
