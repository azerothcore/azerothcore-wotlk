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
#include "GameTime.h"
#include "LFGMgr.h"
#include "ObjectAccessor.h"
#include "Opcodes.h"
#include "ScriptDefines/ServerScript.h"
#include "ScriptMgr.h"
#include "SharedDefines.h"
#include "UpdateFields.h"
#include "WorldPacket.h"
#include "IntegrationTestFixture.h"
#include <gtest/gtest.h>
#include <vector>

namespace
{
struct SentPacket
{
    uint16 Opcode;
    std::vector<uint8> Data;
};

// Collects the role check, join result and party update messages the server sends while Capturing is set (the test
// sessions have no socket).
class RoleCheckPacketCapture : public ServerScript
{
public:
    RoleCheckPacketCapture() : ServerScript("RoleCheckPacketCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* /*session*/, WorldPacket const& packet) override
    {
        if (!Capturing
            || (packet.GetOpcode() != SMSG_LFG_ROLE_CHECK_UPDATE && packet.GetOpcode() != SMSG_LFG_ROLE_CHOSEN
                && packet.GetOpcode() != SMSG_LFG_JOIN_RESULT && packet.GetOpcode() != SMSG_LFG_UPDATE_PARTY))
            return;

        SentPacket sent;
        sent.Opcode = packet.GetOpcode();
        if (packet.size())
            sent.Data.assign(packet.contents(), packet.contents() + packet.size());

        Sent.push_back(sent);
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new RoleCheckPacketCapture();
    }

    inline static RoleCheckPacketCapture* Instance = nullptr;
    inline static bool Capturing = false;
    inline static std::vector<SentPacket> Sent;
};

std::vector<SentPacket> SentWithOpcode(uint16 opcode)
{
    std::vector<SentPacket> sent;
    for (SentPacket const& packet : RoleCheckPacketCapture::Sent)
        if (packet.Opcode == opcode)
            sent.push_back(packet);

    return sent;
}

// SMSG_LFG_ROLE_CHECK_UPDATE starts with uint32 state, uint8 beginning
uint32 RoleCheckState(SentPacket const& packet)
{
    return uint32(packet.Data[0]) | uint32(packet.Data[1]) << 8 | uint32(packet.Data[2]) << 16
        | uint32(packet.Data[3]) << 24;
}

uint8 RoleCheckBeginning(SentPacket const& packet)
{
    return packet.Data[4];
}

// SMSG_LFG_ROLE_CHOSEN: ObjectGuid (8), uint8 ready (1), uint32 roles (4)
uint32 RoleChosenRoles(SentPacket const& packet)
{
    return uint32(packet.Data[9]) | uint32(packet.Data[10]) << 8 | uint32(packet.Data[11]) << 16
        | uint32(packet.Data[12]) << 24;
}

class LFGRoleCheckTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        RoleCheckPacketCapture::EnsureRegistered();

        Leader = CreateTestPlayer(9101, "Rolecheckleader");
        Leader->SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_MAGE);
        Tank = CreateTestPlayer(9102, "Rolechecktank");
        Tank->SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_WARRIOR);
        Healer = CreateTestPlayer(9103, "Rolecheckhealer");
        Healer->SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_PRIEST);
        for (Player* player : { Leader, Tank, Healer })
        {
            ObjectAccessor::AddObject(player);
            Members.insert(player->GetGUID());
        }

        RoleCheckPacketCapture::Sent.clear();
        RoleCheckPacketCapture::Capturing = true;
    }

    void TearDown() override
    {
        RoleCheckPacketCapture::Capturing = false;
        RoleCheckPacketCapture::Sent.clear();
        for (Player* player : { Leader, Tank, Healer })
            ObjectAccessor::RemoveObject(player);

        IntegrationTestFixture::TearDown();
    }

    Player* Leader = nullptr;
    Player* Tank = nullptr;
    Player* Healer = nullptr;
    lfg::LfgGuidSet Members;
    ObjectGuid GroupGuid = ObjectGuid::Create<HighGuid::Group>(9100);
    lfg::LfgDungeonSet Dungeons = { 6 };
};
}

// The client announces the role check (chat line and sound) and shows the roles picked so far for every update flagged
// as its beginning: only the first update may set the flag, and the leader's pick comes with it, not as a role chosen
TEST_F(LFGRoleCheckTest, OnlyTheFirstUpdateBegins)
{
    sLFGMgr->BeginRoleCheck(GroupGuid, Leader->GetGUID(), lfg::PLAYER_ROLE_LEADER | lfg::PLAYER_ROLE_DAMAGE, Members,
        Dungeons, 0);

    std::vector<SentPacket> updates = SentWithOpcode(SMSG_LFG_ROLE_CHECK_UPDATE);
    ASSERT_EQ(updates.size(), 3u);
    for (SentPacket const& update : updates)
    {
        ASSERT_GE(update.Data.size(), 5u);
        EXPECT_EQ(RoleCheckState(update), uint32(lfg::LFG_ROLECHECK_INITIALITING));
        EXPECT_EQ(RoleCheckBeginning(update), 1);
    }
    EXPECT_TRUE(SentWithOpcode(SMSG_LFG_ROLE_CHOSEN).empty());

    RoleCheckPacketCapture::Sent.clear();
    sLFGMgr->UpdateRoleCheck(GroupGuid, Tank->GetGUID(), lfg::PLAYER_ROLE_TANK);

    updates = SentWithOpcode(SMSG_LFG_ROLE_CHECK_UPDATE);
    ASSERT_EQ(updates.size(), 3u);
    for (SentPacket const& update : updates)
    {
        ASSERT_GE(update.Data.size(), 5u);
        EXPECT_EQ(RoleCheckState(update), uint32(lfg::LFG_ROLECHECK_INITIALITING));
        EXPECT_EQ(RoleCheckBeginning(update), 0);
    }
    EXPECT_EQ(SentWithOpcode(SMSG_LFG_ROLE_CHOSEN).size(), 3u);

    RoleCheckPacketCapture::Sent.clear();
    sLFGMgr->UpdateRoleCheck(GroupGuid, Healer->GetGUID(), lfg::PLAYER_ROLE_HEALER);

    updates = SentWithOpcode(SMSG_LFG_ROLE_CHECK_UPDATE);
    ASSERT_EQ(updates.size(), 3u);
    for (SentPacket const& update : updates)
    {
        ASSERT_GE(update.Data.size(), 5u);
        EXPECT_EQ(RoleCheckState(update), uint32(lfg::LFG_ROLECHECK_FINISHED));
        EXPECT_EQ(RoleCheckBeginning(update), 0);
    }
    EXPECT_EQ(SentWithOpcode(SMSG_LFG_ROLE_CHOSEN).size(), 3u);

    sLFGMgr->LeaveLfg(GroupGuid);
}

// A member leaving during the role check aborts it: that update doesn't begin anything either
TEST_F(LFGRoleCheckTest, AbortedUpdateDoesNotBegin)
{
    sLFGMgr->BeginRoleCheck(GroupGuid, Leader->GetGUID(), lfg::PLAYER_ROLE_LEADER | lfg::PLAYER_ROLE_DAMAGE, Members,
        Dungeons, 0);

    RoleCheckPacketCapture::Sent.clear();
    sLFGMgr->UpdateRoleCheck(GroupGuid);

    std::vector<SentPacket> updates = SentWithOpcode(SMSG_LFG_ROLE_CHECK_UPDATE);
    ASSERT_EQ(updates.size(), 3u);
    for (SentPacket const& update : updates)
    {
        ASSERT_GE(update.Data.size(), 5u);
        EXPECT_EQ(RoleCheckState(update), uint32(lfg::LFG_ROLECHECK_ABORTED));
        EXPECT_EQ(RoleCheckBeginning(update), 0);
    }
    EXPECT_TRUE(SentWithOpcode(SMSG_LFG_ROLE_CHOSEN).empty());
}

// A role check that ends on its first update (a group of one) isn't flagged as beginning, so the leader's pick still
// comes as a role chosen
TEST_F(LFGRoleCheckTest, FirstUpdateEndingTheRoleCheckSendsTheRoleChosen)
{
    sLFGMgr->BeginRoleCheck(GroupGuid, Leader->GetGUID(), lfg::PLAYER_ROLE_LEADER | lfg::PLAYER_ROLE_DAMAGE,
        { Leader->GetGUID() }, Dungeons, 0);

    std::vector<SentPacket> updates = SentWithOpcode(SMSG_LFG_ROLE_CHECK_UPDATE);
    ASSERT_EQ(updates.size(), 1u);
    ASSERT_GE(updates[0].Data.size(), 5u);
    EXPECT_EQ(RoleCheckState(updates[0]), uint32(lfg::LFG_ROLECHECK_FINISHED));
    EXPECT_EQ(RoleCheckBeginning(updates[0]), 0);
    EXPECT_EQ(SentWithOpcode(SMSG_LFG_ROLE_CHOSEN).size(), 1u);

    sLFGMgr->LeaveLfg(GroupGuid);
}

// A role check nobody answers fails LFG_TIME_ROLECHECK seconds (45) after it begins: every member gets the missing role
// update and the role check failed party update (which takes the party out of the queue in the client), the leader the
// join result, and the role check is gone
TEST_F(LFGRoleCheckTest, UnansweredRoleCheckFailsAfter45Seconds)
{
    time_t now = GameTime::GetGameTime().count();
    sLFGMgr->BeginRoleCheck(GroupGuid, Leader->GetGUID(), lfg::PLAYER_ROLE_LEADER | lfg::PLAYER_ROLE_DAMAGE, Members,
        Dungeons, 0);

    RoleCheckPacketCapture::Sent.clear();
    sLFGMgr->RemoveObsoleteRoleChecks(now + 44);
    EXPECT_TRUE(RoleCheckPacketCapture::Sent.empty());

    sLFGMgr->RemoveObsoleteRoleChecks(now + 45);

    std::vector<SentPacket> updates = SentWithOpcode(SMSG_LFG_ROLE_CHECK_UPDATE);
    ASSERT_EQ(updates.size(), 3u);
    for (SentPacket const& update : updates)
    {
        ASSERT_GE(update.Data.size(), 5u);
        EXPECT_EQ(RoleCheckState(update), uint32(lfg::LFG_ROLECHECK_MISSING_ROLE));
        EXPECT_EQ(RoleCheckBeginning(update), 0);
    }
    EXPECT_EQ(SentWithOpcode(SMSG_LFG_JOIN_RESULT).size(), 1u);

    std::vector<SentPacket> partyUpdates = SentWithOpcode(SMSG_LFG_UPDATE_PARTY);
    ASSERT_EQ(partyUpdates.size(), 3u);
    for (SentPacket const& partyUpdate : partyUpdates)
    {
        ASSERT_FALSE(partyUpdate.Data.empty());
        EXPECT_EQ(partyUpdate.Data[0], uint8(lfg::LFG_UPDATETYPE_ROLECHECK_FAILED)); // uint8 update type
    }

    RoleCheckPacketCapture::Sent.clear();
    sLFGMgr->RemoveObsoleteRoleChecks(now + 46);
    EXPECT_TRUE(RoleCheckPacketCapture::Sent.empty());
}

TEST_F(LFGRoleCheckTest, UpdateRoleCheckFiltersRolesByClass)
{
    sLFGMgr->BeginRoleCheck(GroupGuid, Leader->GetGUID(), lfg::PLAYER_ROLE_LEADER | lfg::PLAYER_ROLE_DAMAGE, Members,
        Dungeons, 0);

    // Warrior selecting healer + tank keeps tank only in the chosen-role broadcast.
    RoleCheckPacketCapture::Sent.clear();
    sLFGMgr->UpdateRoleCheck(GroupGuid, Tank->GetGUID(), lfg::PLAYER_ROLE_HEALER | lfg::PLAYER_ROLE_TANK);

    std::vector<SentPacket> chosen = SentWithOpcode(SMSG_LFG_ROLE_CHOSEN);
    ASSERT_EQ(chosen.size(), 3u);
    for (SentPacket const& packet : chosen)
    {
        ASSERT_GE(packet.Data.size(), 13u);
        EXPECT_EQ(RoleChosenRoles(packet), uint32(lfg::PLAYER_ROLE_TANK));
    }

    // Priest selecting tank alone leaves no valid role and ends the role check with NO_ROLE.
    RoleCheckPacketCapture::Sent.clear();
    sLFGMgr->UpdateRoleCheck(GroupGuid, Healer->GetGUID(), lfg::PLAYER_ROLE_TANK);

    std::vector<SentPacket> updates = SentWithOpcode(SMSG_LFG_ROLE_CHECK_UPDATE);
    ASSERT_EQ(updates.size(), 3u);
    for (SentPacket const& update : updates)
    {
        ASSERT_GE(update.Data.size(), 5u);
        EXPECT_EQ(RoleCheckState(update), uint32(lfg::LFG_ROLECHECK_NO_ROLE));
    }
}
