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
#include "BattlefieldMgr.h"
#include "Group.h"
#include "ObjectAccessor.h"
#include "Opcodes.h"
#include "Player.h"
#include "PlayerMovementMgr.h"
#include "Position.h"
#include "ScriptDefines/BattlefieldScript.h"
#include "ScriptDefines/ServerScript.h"
#include "SharedDefines.h"
#include "Unit.h"
#include "UnitDefines.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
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
        if (Active && (packet.GetOpcode() == SMSG_BATTLEFIELD_MGR_EJECT_PENDING
            || packet.GetOpcode() == SMSG_BATTLEFIELD_MGR_EJECTED
            || packet.GetOpcode() == SMSG_BATTLEFIELD_MGR_ENTERED
            || packet.GetOpcode() == SMSG_BATTLEFIELD_MGR_ENTRY_INVITE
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

class BattlefieldJoinWarCapture : public BattlefieldScript
{
public:
    BattlefieldJoinWarCapture()
        : BattlefieldScript("BattlefieldJoinWarCapture", { BATTLEFIELDHOOK_ON_PLAYER_JOIN_WAR }) { }

    void OnBattlefieldPlayerJoinWar(Battlefield* /*bf*/, Player* /*player*/) override
    {
        if (Active)
            ++JoinWarCalls;
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new BattlefieldJoinWarCapture();
    }

    inline static BattlefieldJoinWarCapture* Instance = nullptr;
    inline static bool Active = false;
    inline static uint32 JoinWarCalls = 0;
};

class ScopedSpecialGroup
{
public:
    ScopedSpecialGroup(Player* player, bool bgGroup) : _player(player)
    {
        if (bgGroup)
            _group.SetBattlegroundGroup(reinterpret_cast<Battleground*>(0x1));
        else
            _group.SetBattlefieldGroup(reinterpret_cast<Battlefield*>(0x1));

        _player->SetGroup(&_group, 0);
    }

    ~ScopedSpecialGroup()
    {
        _player->SetGroup(nullptr);
        _group.SetBattlegroundGroup(nullptr);
        _group.SetBattlefieldGroup(nullptr);
    }

private:
    Player* _player;
    Group _group;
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
    void SetKickPosition(WorldLocation const& pos) { KickPosition = pos; }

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
        BattlefieldJoinWarCapture::EnsureRegistered();
        QueuedPlayer = CreateTestPlayer(90201, "Queued");
        QueuedPlayer->setTeamId(TEAM_ALLIANCE);
        ObjectAccessor::AddObject(static_cast<Player*>(QueuedPlayer));
        BattlefieldQueueCapture::Packets.clear();
        BattlefieldQueueCapture::Active = true;
        BattlefieldJoinWarCapture::JoinWarCalls = 0;
        BattlefieldJoinWarCapture::Active = true;
    }

    void TearDown() override
    {
        GetRegisteredBattlefield().ToggleBattlefield(false);
        BattlefieldJoinWarCapture::Active = false;
        BattlefieldJoinWarCapture::JoinWarCalls = 0;
        BattlefieldQueueCapture::Active = false;
        BattlefieldQueueCapture::Packets.clear();
        ObjectAccessor::RemoveObject(static_cast<Player*>(QueuedPlayer));
        IntegrationTestFixture::TearDown();
    }

    static TestBattlefield& GetRegisteredBattlefield()
    {
        static TestBattlefield field;
        return field;
    }

    static void ExpectEjected(uint8 reason)
    {
        ASSERT_EQ(BattlefieldQueueCapture::Packets.size(), 1u);
        WorldPacket& data = BattlefieldQueueCapture::Packets[0];
        ASSERT_EQ(data.GetOpcode(), SMSG_BATTLEFIELD_MGR_EJECTED);
        ASSERT_EQ(data.size(), 7u);
        EXPECT_EQ(data.read<uint32>(), TEST_BATTLE_ID);
        EXPECT_EQ(data.read<uint8>(), reason) << "reason";
        EXPECT_EQ(data.read<uint8>(), 2u) << "battle status";
        EXPECT_EQ(data.read<uint8>(), 0u) << "relocated";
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

// cppcheck-suppress syntaxError
TEST_F(BattlefieldQueueTest, LowLevelKickSendsLowLevelEjectReason)
{
    Field.SetWarTime(true);
    Field.SetMaxPlayer(1);
    Field.SetMinLevel(QueuedPlayer->GetLevel() + 1);
    QueuedPlayer->SetZoneAndAreaForTest(TEST_ZONE_ID, TEST_ZONE_ID);

    Field.InvitePlayerToWar(QueuedPlayer);
    Field.KickPlayerFromBattlefield(QueuedPlayer->GetGUID());
    ExpectEjected(10u);
}

// cppcheck-suppress syntaxError
TEST_F(BattlefieldQueueTest, FullBattleSendsEjectPendingAfterQueueInviteOnce)
{
    Field.SetWarTime(true);
    Field.SetMaxPlayer(0);
    Field.HandlePlayerEnterZone(QueuedPlayer, TEST_ZONE_ID);

    ASSERT_EQ(BattlefieldQueueCapture::Packets.size(), 2u);
    EXPECT_EQ(BattlefieldQueueCapture::Packets[0].GetOpcode(), SMSG_BATTLEFIELD_MGR_QUEUE_INVITE);
    WorldPacket& pending = BattlefieldQueueCapture::Packets[1];
    ASSERT_EQ(pending.GetOpcode(), SMSG_BATTLEFIELD_MGR_EJECT_PENDING);
    ASSERT_EQ(pending.size(), 5u);
    EXPECT_EQ(pending.read<uint32>(), TEST_BATTLE_ID);
    EXPECT_EQ(pending.read<uint8>(), 0u);

    Field.InvitePlayersInZoneToWar();
    EXPECT_EQ(BattlefieldQueueCapture::Packets.size(), 2u);

    Field.SetWarTime(false);
    Field.HandlePlayerEnterZone(QueuedPlayer, TEST_ZONE_ID);
    BattlefieldQueueCapture::Packets.clear();
    Field.SetWarTime(true);
    Field.InvitePlayersInZoneToWar();
    ASSERT_EQ(BattlefieldQueueCapture::Packets.size(), 1u);
    EXPECT_EQ(BattlefieldQueueCapture::Packets[0].GetOpcode(), SMSG_BATTLEFIELD_MGR_EJECT_PENDING);

    Field.InvitePlayersInZoneToWar();
    EXPECT_EQ(BattlefieldQueueCapture::Packets.size(), 1u);

    // The teleport is refused here, as the test has no kick position
    QueuedPlayer->SetZoneAndAreaForTest(TEST_ZONE_ID, TEST_ZONE_ID);
    Field.KickPlayerFromBattlefield(QueuedPlayer->GetGUID());
    EXPECT_EQ(Field.GetPlayersInZoneCount(TEAM_ALLIANCE), 1u);
}

// cppcheck-suppress syntaxError
TEST_F(BattlefieldQueueTest, LowLevelPlayerIsNotQueuedForAFullBattle)
{
    Field.SetWarTime(true);
    Field.SetMaxPlayer(0);
    Field.SetMinLevel(QueuedPlayer->GetLevel() + 1);

    Field.HandlePlayerEnterZone(QueuedPlayer, TEST_ZONE_ID);
    Field.InvitePlayersInZoneToWar();
    EXPECT_TRUE(BattlefieldQueueCapture::Packets.empty());
}

// cppcheck-suppress syntaxError
TEST_F(BattlefieldQueueTest, EndOfTheBattleClosesOpenInvites)
{
    Field.SetWarTime(true);
    Field.SetMaxPlayer(1);
    TeamId const team = QueuedPlayer->GetTeamId();
    Field.InvitePlayerToWar(QueuedPlayer);
    ASSERT_EQ(Field.GetPlayersInWarCount(team), 1u);
    BattlefieldQueueCapture::Packets.clear();

    Field.EndBattle(true);
    EXPECT_EQ(Field.GetPlayersInWarCount(team), 0u);
    ExpectEjected(BF_LEAVE_REASON_CLOSE);
}

// cppcheck-suppress syntaxError
TEST_F(BattlefieldQueueTest, DecliningWarInviteFreesSlotAndClosesStatus)
{
    Field.SetWarTime(true);
    Field.SetMaxPlayer(1);
    TeamId const team = QueuedPlayer->GetTeamId();

    Field.PlayerDeclineInviteToWar(QueuedPlayer);
    EXPECT_TRUE(BattlefieldQueueCapture::Packets.empty());

    Field.InvitePlayerToWar(QueuedPlayer);
    ASSERT_EQ(Field.GetPlayersInWarCount(team), 1u);
    BattlefieldQueueCapture::Packets.clear();

    Field.PlayerDeclineInviteToWar(QueuedPlayer);
    EXPECT_TRUE(Field.GetInvitedPlayersMap(team).empty());
    EXPECT_EQ(Field.GetPlayersInWarCount(team), 0u);
    ExpectEjected(BF_LEAVE_REASON_CLOSE);
}

// cppcheck-suppress syntaxError
TEST_F(BattlefieldQueueTest, HearthAndResurrectRevivesDeadPlayerInBattlefield)
{
    TestBattlefield& field = GetRegisteredBattlefield();
    field.ToggleBattlefield(true);
    sBattlefieldMgr->AddZone(TEST_ZONE_ID, &field);

    QueuedPlayer->SetZoneAndAreaForTest(TEST_ZONE_ID, TEST_ZONE_ID);
    QueuedPlayer->m_homebindMapId = 0;
    QueuedPlayer->m_homebindX = 10.0f;
    QueuedPlayer->m_homebindY = 20.0f;
    QueuedPlayer->m_homebindZ = 30.0f;
    QueuedPlayer->SetMaxHealth(1000);
    QueuedPlayer->SetHealth(1);
    QueuedPlayer->setDeathState(DeathState::Dead);
    QueuedPlayer->SetPlayerFlag(PLAYER_FLAGS_GHOST);

    WorldPacket data(CMSG_HEARTH_AND_RESURRECT, 0);
    QueuedPlayer->GetSession()->HandleHearthAndResurrect(data);
    EXPECT_TRUE(QueuedPlayer->IsAlive());
    EXPECT_EQ(QueuedPlayer->GetHealth(), 1000u);
    EXPECT_TRUE(QueuedPlayer->GetMovementMgr().IsBeingTeleportedNear());

    QueuedPlayer->SetHealth(500);
    QueuedPlayer->GetSession()->HandleHearthAndResurrect(data);
    EXPECT_TRUE(QueuedPlayer->IsAlive());
    EXPECT_EQ(QueuedPlayer->GetHealth(), 500u);
}

// cppcheck-suppress syntaxError
TEST_F(BattlefieldQueueTest, EnteringZoneWhileQueuedKeepsQueueWithoutDuplicateInvite)
{
    Field.PlayerAcceptInviteToQueue(QueuedPlayer);
    BattlefieldQueueCapture::Packets.clear();

    Field.HandlePlayerEnterZone(QueuedPlayer, TEST_ZONE_ID);
    EXPECT_EQ(Field.GetPlayersQueueSet(TEAM_ALLIANCE).count(QueuedPlayer->GetGUID()), 1u);
    EXPECT_TRUE(BattlefieldQueueCapture::Packets.empty());

    QueuedPlayer->setTeamId(TEAM_HORDE);
    Field.InvitePlayerToQueue(QueuedPlayer);
    EXPECT_TRUE(BattlefieldQueueCapture::Packets.empty());

    QueuedPlayer->setTeamId(TEAM_ALLIANCE);
    QueuedPlayer->AddUnitState(UNIT_STATE_IN_FLIGHT);
    Field.HandlePlayerEnterZone(QueuedPlayer, TEST_ZONE_ID);
    EXPECT_EQ(Field.GetPlayersQueueSet(TEAM_ALLIANCE).count(QueuedPlayer->GetGUID()), 1u);
    EXPECT_TRUE(BattlefieldQueueCapture::Packets.empty());

    QueuedPlayer->ClearUnitState(UNIT_STATE_IN_FLIGHT);
    Field.SetMaxPlayer(1);
    Field.StartBattle();
    ASSERT_EQ(BattlefieldQueueCapture::Packets.size(), 1u);
    EXPECT_EQ(BattlefieldQueueCapture::Packets[0].GetOpcode(), SMSG_BATTLEFIELD_MGR_ENTRY_INVITE);
    EXPECT_EQ(Field.GetInvitedPlayersMap(TEAM_ALLIANCE).count(QueuedPlayer->GetGUID()), 1u);
    EXPECT_TRUE(Field.GetPlayersQueueSet(TEAM_ALLIANCE).empty());
    EXPECT_TRUE(Field.GetPlayersQueueSet(TEAM_HORDE).empty());
}

// cppcheck-suppress syntaxError
TEST_F(BattlefieldQueueTest, LeavingZoneWhileInvitedClosesInvite)
{
    Field.SetWarTime(true);
    Field.SetMaxPlayer(1);
    Field.HandlePlayerEnterZone(QueuedPlayer, TEST_ZONE_ID);
    ASSERT_EQ(Field.GetInvitedPlayersMap(TEAM_ALLIANCE).count(QueuedPlayer->GetGUID()), 1u);
    BattlefieldQueueCapture::Packets.clear();

    Field.HandlePlayerLeaveZone(QueuedPlayer, TEST_ZONE_ID);
    EXPECT_TRUE(Field.GetInvitedPlayersMap(TEAM_ALLIANCE).empty());
    ExpectEjected(BF_LEAVE_REASON_CLOSE);

    BattlefieldQueueCapture::Packets.clear();
    Field.HandlePlayerEnterZone(QueuedPlayer, TEST_ZONE_ID);
    ASSERT_EQ(Field.GetInvitedPlayersMap(TEAM_ALLIANCE).count(QueuedPlayer->GetGUID()), 1u);
    BattlefieldQueueCapture::Packets.clear();

    QueuedPlayer->setTeamId(TEAM_HORDE);
    Field.HandlePlayerLeaveZone(QueuedPlayer, TEST_ZONE_ID);
    EXPECT_TRUE(Field.GetInvitedPlayersMap(TEAM_ALLIANCE).empty());
    ExpectEjected(BF_LEAVE_REASON_CLOSE);
}

// cppcheck-suppress syntaxError
TEST_F(BattlefieldQueueTest, StartDropsUninvitedQueuedPlayersWithCloseReason)
{
    Field.PlayerAcceptInviteToQueue(QueuedPlayer);
    QueuedPlayer->AddUnitState(UNIT_STATE_IN_FLIGHT);
    BattlefieldQueueCapture::Packets.clear();
    Field.SetWarTime(true);
    Field.SetMaxPlayer(1);

    Field.InvitePlayersInQueueToWar();
    EXPECT_TRUE(Field.GetPlayersQueueSet(TEAM_ALLIANCE).empty());
    ExpectEjected(BF_LEAVE_REASON_CLOSE);
    QueuedPlayer->ClearUnitState(UNIT_STATE_IN_FLIGHT);

    Field.SetWarTime(false);
    Field.PlayerAcceptInviteToQueue(QueuedPlayer);
    QueuedPlayer->SetBattlegroundId(1, BATTLEGROUND_WS, 0, false, false, TEAM_ALLIANCE);
    BattlefieldQueueCapture::Packets.clear();
    Field.SetWarTime(true);

    Field.InvitePlayersInQueueToWar();
    EXPECT_TRUE(Field.GetPlayersQueueSet(TEAM_ALLIANCE).empty());
    ExpectEjected(BF_LEAVE_REASON_CLOSE);
    QueuedPlayer->SetBattlegroundId(0, BATTLEGROUND_TYPE_NONE, 0, false, false, TEAM_NEUTRAL);

    TestPlayer* secondPlayer = CreateTestPlayer(90202, "Second");
    secondPlayer->setTeamId(TEAM_ALLIANCE);
    ObjectAccessor::AddObject(static_cast<Player*>(secondPlayer));

    Field.SetWarTime(false);
    Field.PlayerAcceptInviteToQueue(QueuedPlayer);
    Field.PlayerAcceptInviteToQueue(secondPlayer);
    BattlefieldQueueCapture::Packets.clear();
    Field.SetWarTime(true);
    Field.SetMaxPlayer(1);

    Field.InvitePlayersInQueueToWar();
    ObjectAccessor::RemoveObject(static_cast<Player*>(secondPlayer));
    EXPECT_EQ(Field.GetInvitedPlayersMap(TEAM_ALLIANCE).size(), 1u);
    EXPECT_TRUE(Field.GetPlayersQueueSet(TEAM_ALLIANCE).empty());
    ASSERT_EQ(BattlefieldQueueCapture::Packets.size(), 2u);
    uint32 invites = 0;
    uint32 closes = 0;
    for (WorldPacket& packet : BattlefieldQueueCapture::Packets)
    {
        if (packet.GetOpcode() == SMSG_BATTLEFIELD_MGR_ENTRY_INVITE)
            ++invites;
        else if (packet.GetOpcode() == SMSG_BATTLEFIELD_MGR_EJECTED)
        {
            ASSERT_EQ(packet.size(), 7u);
            EXPECT_EQ(packet.read<uint32>(), TEST_BATTLE_ID);
            EXPECT_EQ(packet.read<uint8>(), BF_LEAVE_REASON_CLOSE);
            ++closes;
        }
    }
    EXPECT_EQ(invites, 1u);
    EXPECT_EQ(closes, 1u);

    Field.EndBattle(true);
    Field.PlayerAcceptInviteToQueue(QueuedPlayer);
    QueuedPlayer->SetGameMaster(true);
    Field.SetMinLevel(QueuedPlayer->GetLevel() + 1);
    BattlefieldQueueCapture::Packets.clear();
    Field.SetWarTime(true);
    Field.SetMaxPlayer(1);

    Field.InvitePlayersInQueueToWar();
    EXPECT_TRUE(Field.GetPlayersQueueSet(TEAM_ALLIANCE).empty());
    ExpectEjected(BF_LEAVE_REASON_CLOSE);
}

// cppcheck-suppress syntaxError
TEST_F(BattlefieldQueueTest, StartOfFullBattleEndsTheQueueBeforeTheWarning)
{
    Field.HandlePlayerEnterZone(QueuedPlayer, TEST_ZONE_ID);
    Field.PlayerAcceptInviteToQueue(QueuedPlayer);
    Field.SetMaxPlayer(0);
    BattlefieldQueueCapture::Packets.clear();

    Field.StartBattle();

    ASSERT_EQ(BattlefieldQueueCapture::Packets.size(), 2u);
    EXPECT_EQ(BattlefieldQueueCapture::Packets[0].GetOpcode(), SMSG_BATTLEFIELD_MGR_EJECTED);
    EXPECT_EQ(BattlefieldQueueCapture::Packets[1].GetOpcode(), SMSG_BATTLEFIELD_MGR_EJECT_PENDING);
}

// cppcheck-suppress syntaxError
TEST_F(BattlefieldQueueTest, StartDropsLowLevelQueuedPlayerWithLowLevelReason)
{
    Field.PlayerAcceptInviteToQueue(QueuedPlayer);
    BattlefieldQueueCapture::Packets.clear();
    Field.SetWarTime(true);
    Field.SetMaxPlayer(1);
    Field.SetMinLevel(QueuedPlayer->GetLevel() + 1);

    Field.InvitePlayersInQueueToWar();
    EXPECT_TRUE(Field.GetInvitedPlayersMap(TEAM_ALLIANCE).empty());
    EXPECT_TRUE(Field.GetPlayersQueueSet(TEAM_ALLIANCE).empty());
    ExpectEjected(BF_LEAVE_REASON_LOW_LEVEL);
}

// cppcheck-suppress syntaxError
TEST_F(BattlefieldQueueTest, EndOfTheBattleClearsAndNotifiesQueuedPlayers)
{
    Field.SetWarTime(true);
    Field.SetMaxPlayer(0);
    Field.PlayerAcceptInviteToQueue(QueuedPlayer);
    ASSERT_EQ(Field.GetPlayersQueueSet(TEAM_ALLIANCE).count(QueuedPlayer->GetGUID()), 1u);
    BattlefieldQueueCapture::Packets.clear();

    Field.EndBattle(true);
    EXPECT_TRUE(Field.GetPlayersQueueSet(TEAM_ALLIANCE).empty());
    ExpectEjected(BF_LEAVE_REASON_CLOSE);

    BattlefieldQueueCapture::Packets.clear();
    Field.SendQueueStatusOnLogin(QueuedPlayer);
    EXPECT_TRUE(BattlefieldQueueCapture::Packets.empty());
}

// cppcheck-suppress syntaxError
TEST_F(BattlefieldQueueTest, LeavingQueueWhileInvitedFreesSlotAndKicksFromZone)
{
    Field.SetWarTime(true);
    Field.SetMaxPlayer(1);
    Field.InvitePlayerToWar(QueuedPlayer);
    ASSERT_EQ(Field.GetInvitedPlayersMap(TEAM_ALLIANCE).count(QueuedPlayer->GetGUID()), 1u);
    BattlefieldQueueCapture::Packets.clear();

    Field.AskToLeaveQueue(QueuedPlayer);
    EXPECT_TRUE(Field.GetInvitedPlayersMap(TEAM_ALLIANCE).empty());
    EXPECT_EQ(Field.GetPlayersInWarCount(TEAM_ALLIANCE), 0u);
    ExpectEjected(BF_LEAVE_REASON_CLOSE);
    EXPECT_FALSE(QueuedPlayer->GetMovementMgr().IsBeingTeleportedNear());

    // Freed slot allows an immediate new invite.
    BattlefieldQueueCapture::Packets.clear();
    Field.InvitePlayerToWar(QueuedPlayer);
    ASSERT_EQ(Field.GetInvitedPlayersMap(TEAM_ALLIANCE).count(QueuedPlayer->GetGUID()), 1u);
    ASSERT_EQ(BattlefieldQueueCapture::Packets.size(), 1u);
    EXPECT_EQ(BattlefieldQueueCapture::Packets[0].GetOpcode(), SMSG_BATTLEFIELD_MGR_ENTRY_INVITE);

    // Leaving while invited inside the zone clears the invite across a team change and kicks out.
    Field.SetKickPosition(WorldLocation(0, 10.0f, 20.0f, 30.0f, 0.0f));
    QueuedPlayer->SetZoneAndAreaForTest(TEST_ZONE_ID, TEST_ZONE_ID);
    QueuedPlayer->setTeamId(TEAM_HORDE);
    BattlefieldQueueCapture::Packets.clear();

    Field.AskToLeaveQueue(QueuedPlayer);
    EXPECT_TRUE(Field.GetInvitedPlayersMap(TEAM_ALLIANCE).empty());
    ExpectEjected(BF_LEAVE_REASON_CLOSE);
    EXPECT_TRUE(QueuedPlayer->GetMovementMgr().IsBeingTeleportedNear());
}

// cppcheck-suppress syntaxError
TEST_F(BattlefieldQueueTest, AcceptingWarInviteInBattlegroundClosesInviteWithoutJoinHook)
{
    Field.SetWarTime(true);
    Field.SetMaxPlayer(1);
    Field.InvitePlayerToWar(QueuedPlayer);
    ASSERT_EQ(Field.GetInvitedPlayersMap(TEAM_ALLIANCE).count(QueuedPlayer->GetGUID()), 1u);

    QueuedPlayer->SetBattlegroundId(1, BATTLEGROUND_WS, 0, false, false, TEAM_ALLIANCE);
    {
        ScopedSpecialGroup bgGroup(QueuedPlayer, true);
        BattlefieldQueueCapture::Packets.clear();
        BattlefieldJoinWarCapture::JoinWarCalls = 0;

        Field.PlayerAcceptInviteToWar(QueuedPlayer);
    }

    EXPECT_EQ(BattlefieldJoinWarCapture::JoinWarCalls, 0u);
    EXPECT_TRUE(Field.GetInvitedPlayersMap(TEAM_ALLIANCE).empty());
    EXPECT_TRUE(Field.GetPlayersInWarSet(TEAM_ALLIANCE).empty());
    ExpectEjected(BF_LEAVE_REASON_CLOSE);

    // Also reject when flagged as in a battleground without a battleground group yet.
    QueuedPlayer->SetBattlegroundId(0, BATTLEGROUND_TYPE_NONE, 0, false, false, TEAM_NEUTRAL);
    Field.InvitePlayerToWar(QueuedPlayer);
    ASSERT_EQ(Field.GetInvitedPlayersMap(TEAM_ALLIANCE).count(QueuedPlayer->GetGUID()), 1u);
    QueuedPlayer->SetBattlegroundId(1, BATTLEGROUND_WS, 0, false, false, TEAM_ALLIANCE);
    BattlefieldQueueCapture::Packets.clear();
    BattlefieldJoinWarCapture::JoinWarCalls = 0;

    Field.PlayerAcceptInviteToWar(QueuedPlayer);
    QueuedPlayer->SetBattlegroundId(0, BATTLEGROUND_TYPE_NONE, 0, false, false, TEAM_NEUTRAL);

    EXPECT_EQ(BattlefieldJoinWarCapture::JoinWarCalls, 0u);
    EXPECT_TRUE(Field.GetInvitedPlayersMap(TEAM_ALLIANCE).empty());
    EXPECT_TRUE(Field.GetPlayersInWarSet(TEAM_ALLIANCE).empty());
    ExpectEjected(BF_LEAVE_REASON_CLOSE);

    // Also close the invite when the player's team changed after the invite.
    Field.InvitePlayerToWar(QueuedPlayer);
    ASSERT_EQ(Field.GetInvitedPlayersMap(TEAM_ALLIANCE).count(QueuedPlayer->GetGUID()), 1u);
    QueuedPlayer->setTeamId(TEAM_HORDE);
    QueuedPlayer->SetBattlegroundId(1, BATTLEGROUND_WS, 0, false, false, TEAM_HORDE);
    BattlefieldQueueCapture::Packets.clear();
    BattlefieldJoinWarCapture::JoinWarCalls = 0;

    Field.PlayerAcceptInviteToWar(QueuedPlayer);
    QueuedPlayer->SetBattlegroundId(0, BATTLEGROUND_TYPE_NONE, 0, false, false, TEAM_NEUTRAL);

    EXPECT_EQ(BattlefieldJoinWarCapture::JoinWarCalls, 0u);
    EXPECT_TRUE(Field.GetInvitedPlayersMap(TEAM_ALLIANCE).empty());
    EXPECT_TRUE(Field.GetPlayersInWarSet(TEAM_ALLIANCE).empty());
    EXPECT_TRUE(Field.GetPlayersInWarSet(TEAM_HORDE).empty());
    ExpectEjected(BF_LEAVE_REASON_CLOSE);
}

// cppcheck-suppress syntaxError
TEST_F(BattlefieldQueueTest, AcceptingWarInviteInBfGroupOrOutOfWorldClosesInvite)
{
    Field.SetWarTime(true);
    Field.SetMaxPlayer(1);
    Field.InvitePlayerToWar(QueuedPlayer);
    ASSERT_EQ(Field.GetInvitedPlayersMap(TEAM_ALLIANCE).count(QueuedPlayer->GetGUID()), 1u);

    {
        ScopedSpecialGroup bfGroup(QueuedPlayer, false);
        BattlefieldQueueCapture::Packets.clear();
        BattlefieldJoinWarCapture::JoinWarCalls = 0;

        Field.PlayerAcceptInviteToWar(QueuedPlayer);
    }

    EXPECT_EQ(BattlefieldJoinWarCapture::JoinWarCalls, 0u);
    EXPECT_TRUE(Field.GetInvitedPlayersMap(TEAM_ALLIANCE).empty());
    EXPECT_TRUE(Field.GetPlayersInWarSet(TEAM_ALLIANCE).empty());
    ExpectEjected(BF_LEAVE_REASON_CLOSE);

    Field.InvitePlayerToWar(QueuedPlayer);
    ASSERT_EQ(Field.GetInvitedPlayersMap(TEAM_ALLIANCE).count(QueuedPlayer->GetGUID()), 1u);
    QueuedPlayer->RemoveFromWorld();
    BattlefieldQueueCapture::Packets.clear();
    BattlefieldJoinWarCapture::JoinWarCalls = 0;

    Field.PlayerAcceptInviteToWar(QueuedPlayer);
    QueuedPlayer->AddToWorld();

    EXPECT_EQ(BattlefieldJoinWarCapture::JoinWarCalls, 0u);
    EXPECT_TRUE(Field.GetInvitedPlayersMap(TEAM_ALLIANCE).empty());
    EXPECT_TRUE(Field.GetPlayersInWarSet(TEAM_ALLIANCE).empty());
    ExpectEjected(BF_LEAVE_REASON_CLOSE);
}
