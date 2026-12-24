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

#include "Battlefield.h"
#include "IntegrationTestFixture.h"
#include "Opcodes.h"
#include "ScriptDefines/ServerScript.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include <vector>

namespace
{
constexpr uint32 TEST_BATTLE_ID = 1;
constexpr uint32 TEST_ZONE_ID = 4197;

class BattlefieldQueueCapture : public ServerScript
{
public:
    BattlefieldQueueCapture() : ServerScript("BattlefieldQueueCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* /*session*/, WorldPacket const& packet) override
    {
        if (Active && (packet.GetOpcode() == SMSG_BATTLEFIELD_MGR_ENTRY_INVITE
            || packet.GetOpcode() == SMSG_BATTLEFIELD_MGR_QUEUE_INVITE
            || packet.GetOpcode() == SMSG_BATTLEFIELD_MGR_QUEUE_REQUEST_RESPONSE))
            Packets.push_back(packet);
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new BattlefieldQueueCapture();
    }

    inline static BattlefieldQueueCapture* Instance = nullptr;
    inline static bool Active = false;
    inline static std::vector<WorldPacket> Packets;
};

class TestBattlefield : public Battlefield
{
public:
    TestBattlefield()
    {
        BattleId = TEST_BATTLE_ID;
        ZoneId = TEST_ZONE_ID;
    }

    void SetWarTime(bool warTime) { Active = warTime; }
    void SetMaxPlayer(uint32 maxPlayer) { MaxPlayer = maxPlayer; }
    void SetMinLevel(uint32 minLevel) { MinLevel = minLevel; }

    void SendInitWorldStatesToAll() override { }
    void FillInitialWorldStates(WorldPackets::WorldState::InitWorldStates& /*packet*/) override { }
    void SendUpdateWorldStates(Player* /*player*/) override { }
};

class BattlefieldQueueTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        BattlefieldQueueCapture::EnsureRegistered();
        QueuedPlayer = CreateTestPlayer(90201, "Queued");
        QueuedPlayer->setTeamId(TEAM_ALLIANCE);
        BattlefieldQueueCapture::Packets.clear();
        BattlefieldQueueCapture::Active = true;
    }

    void TearDown() override
    {
        BattlefieldQueueCapture::Active = false;
        BattlefieldQueueCapture::Packets.clear();
        IntegrationTestFixture::TearDown();
    }

    static void ExpectInvite(bool warmup)
    {
        ASSERT_EQ(BattlefieldQueueCapture::Packets.size(), 1u);
        WorldPacket& data = BattlefieldQueueCapture::Packets[0];
        ASSERT_EQ(data.GetOpcode(), SMSG_BATTLEFIELD_MGR_QUEUE_INVITE);
        ASSERT_EQ(data.size(), 5u);
        EXPECT_EQ(data.read<uint32>(), TEST_BATTLE_ID);
        EXPECT_EQ(data.read<uint8>(), warmup ? 1u : 0u) << "warmup";
    }

    static void ExpectAnswer(bool accepted, bool loggingIn, bool warmup)
    {
        ASSERT_EQ(BattlefieldQueueCapture::Packets.size(), 1u);
        WorldPacket& data = BattlefieldQueueCapture::Packets[0];
        ASSERT_EQ(data.GetOpcode(), SMSG_BATTLEFIELD_MGR_QUEUE_REQUEST_RESPONSE);
        ASSERT_EQ(data.size(), 11u);
        EXPECT_EQ(data.read<uint32>(), TEST_BATTLE_ID);
        EXPECT_EQ(data.read<uint32>(), TEST_ZONE_ID);
        EXPECT_EQ(data.read<uint8>(), accepted ? 1u : 0u) << "accepted";
        EXPECT_EQ(data.read<uint8>(), loggingIn ? 1u : 0u) << "logging in";
        EXPECT_EQ(data.read<uint8>(), warmup ? 1u : 0u) << "warmup";
    }

    TestBattlefield Field;
    TestPlayer* QueuedPlayer = nullptr;
};
}

// The client hides the queue popup when the answer is marked as part of the login.
// cppcheck-suppress syntaxError
TEST_F(BattlefieldQueueTest, AcceptBeforeBattleIsNotALogin)
{
    Field.PlayerAcceptInviteToQueue(QueuedPlayer);
    ExpectAnswer(true, false, true);
}

// cppcheck-suppress syntaxError
TEST_F(BattlefieldQueueTest, AcceptDuringBattleWithRoomInvitesToTheBattle)
{
    Field.SetWarTime(true);
    Field.SetMaxPlayer(1);
    TeamId const team = QueuedPlayer->GetTeamId();

    // The second answer comes from the invited player, who took the last place.
    for (uint8 i = 0; i < 2; ++i)
    {
        Field.PlayerAcceptInviteToQueue(QueuedPlayer);
        EXPECT_EQ(Field.GetInvitedPlayersMap(team).count(QueuedPlayer->GetGUID()), 1u);
        EXPECT_TRUE(Field.GetPlayersQueueSet(team).empty());
        ASSERT_EQ(BattlefieldQueueCapture::Packets.size(), 1u);
        EXPECT_EQ(BattlefieldQueueCapture::Packets[0].GetOpcode(), SMSG_BATTLEFIELD_MGR_ENTRY_INVITE);
    }
}

// cppcheck-suppress syntaxError
TEST_F(BattlefieldQueueTest, AcceptDuringBattleIsRefusedBelowTheMinimumLevel)
{
    Field.SetWarTime(true);
    Field.SetMaxPlayer(1);
    Field.SetMinLevel(QueuedPlayer->GetLevel() + 1);
    TeamId const team = QueuedPlayer->GetTeamId();

    Field.PlayerAcceptInviteToQueue(QueuedPlayer);
    EXPECT_TRUE(Field.GetInvitedPlayersMap(team).empty());
    EXPECT_TRUE(Field.GetPlayersQueueSet(team).empty());
    ExpectAnswer(false, false, false);
}

// cppcheck-suppress syntaxError
TEST_F(BattlefieldQueueTest, AcceptDuringFullBattleIsNotWarmup)
{
    Field.SetWarTime(true);
    Field.PlayerAcceptInviteToQueue(QueuedPlayer);
    ExpectAnswer(true, false, false);
}

// cppcheck-suppress syntaxError
TEST_F(BattlefieldQueueTest, InviteDuringBattleIsNotWarmup)
{
    Field.SetWarTime(true);
    Field.InvitePlayerToQueue(QueuedPlayer);
    ExpectInvite(false);
}

// cppcheck-suppress syntaxError
TEST_F(BattlefieldQueueTest, LoginRestoresTheQueueStatusOnlyWhileQueued)
{
    Field.SendQueueStatusOnLogin(QueuedPlayer);
    EXPECT_TRUE(BattlefieldQueueCapture::Packets.empty());

    Field.PlayerAcceptInviteToQueue(QueuedPlayer);
    BattlefieldQueueCapture::Packets.clear();
    Field.SendQueueStatusOnLogin(QueuedPlayer);
    ExpectAnswer(true, true, true);
}

// Modules can change the team of a player inside the zone.
// cppcheck-suppress syntaxError
TEST_F(BattlefieldQueueTest, QueueIsFoundAfterATeamChange)
{
    Field.PlayerAcceptInviteToQueue(QueuedPlayer);
    BattlefieldQueueCapture::Packets.clear();
    QueuedPlayer->setTeamId(TEAM_HORDE);

    Field.SendQueueStatusOnLogin(QueuedPlayer);
    ExpectAnswer(true, true, true);

    Field.AskToLeaveQueue(QueuedPlayer);
    EXPECT_TRUE(Field.GetPlayersQueueSet(TEAM_ALLIANCE).empty());
}

// cppcheck-suppress syntaxError
TEST_F(BattlefieldQueueTest, BattleInviteTakesThePlayerOutOfTheQueue)
{
    TeamId const team = QueuedPlayer->GetTeamId();
    Field.PlayerAcceptInviteToQueue(QueuedPlayer);
    ASSERT_EQ(Field.GetPlayersQueueSet(team).count(QueuedPlayer->GetGUID()), 1u);

    Field.SetWarTime(true);
    Field.SetMaxPlayer(1);
    Field.InvitePlayerToWar(QueuedPlayer);
    EXPECT_EQ(Field.GetInvitedPlayersMap(team).count(QueuedPlayer->GetGUID()), 1u);
    EXPECT_TRUE(Field.GetPlayersQueueSet(team).empty());
}

// cppcheck-suppress syntaxError
TEST_F(BattlefieldQueueTest, AcceptIsRefusedWhileDisabled)
{
    Field.ToggleBattlefield(false);
    Field.PlayerAcceptInviteToQueue(QueuedPlayer);
    EXPECT_TRUE(Field.GetPlayersQueueSet(QueuedPlayer->GetTeamId()).empty());
    ExpectAnswer(false, false, false);
}
