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
#include "Arena.h"
#include "ArenaScore.h"
#include "Battleground.h"
#include "BattlegroundMgr.h"
#include "BattlegroundScore.h"
#include "Define.h"
#include "ObjectGuid.h"
#include "Opcodes.h"
#include "Player.h"
#include "ScriptDefines/AllBattlegroundScript.h"
#include "ScriptDefines/ServerScript.h"
#include "ScriptMgr.h"
#include "SharedDefines.h"
#include "SocialMgr.h"
#include "TestPlayer.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include "gtest/gtest.h"
#include <cstddef>
#include <string>
#include <utility>
#include <vector>

namespace
{
constexpr uint32 TEST_ARENA_INSTANCE_ID = 909501;
constexpr uint32 TEST_BG_INSTANCE_ID = 909502;
constexpr uint32 TEST_ARENA_MAP_ID = 559;
constexpr uint32 TEST_WSG_MAP_ID = 489;
constexpr uint32 TEST_END_TIME_MS = 60000;
constexpr uint32 TEST_START_TIME_MS = 120000;

struct CapturedPacket
{
    uint16 Opcode = 0;
    std::vector<uint8> Data;
};

class ReconnectScoreCapture : public ServerScript
{
public:
    ReconnectScoreCapture() : ServerScript("BgReconnectScoreCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (session != Session)
            return;

        uint16 const opcode = packet.GetOpcode();
        if (opcode != SMSG_UPDATE_OBJECT && opcode != SMSG_COMPRESSED_UPDATE_OBJECT &&
            opcode != SMSG_CLIENT_CONTROL_UPDATE && opcode != SMSG_BATTLEFIELD_STATUS &&
            opcode != MSG_PVP_LOG_DATA)
            return;

        CapturedPacket cap;
        cap.Opcode = opcode;
        if (!packet.empty())
            cap.Data.assign(packet.contents(), packet.contents() + packet.size());

        Packets.push_back(std::move(cap));
    }

    static void Start(WorldSession* session)
    {
        if (!Instance)
            Instance = new ReconnectScoreCapture();

        Session = session;
        Packets.clear();
    }

    static void Stop()
    {
        Session = nullptr;
        Packets.clear();
    }

    static WorldPacket ToPacket(CapturedPacket const& cap)
    {
        WorldPacket packet(cap.Opcode, cap.Data.size());
        if (!cap.Data.empty())
            packet.append(cap.Data.data(), cap.Data.size());

        return packet;
    }

    inline static ReconnectScoreCapture* Instance = nullptr;
    inline static WorldSession* Session = nullptr;
    inline static std::vector<CapturedPacket> Packets;
};

struct TestArenaScore : public ArenaScore
{
    TestArenaScore(ObjectGuid guid, TeamId team) : ArenaScore(guid, team) { }
};

struct TestBgScore : public BattlegroundScore
{
    explicit TestBgScore(ObjectGuid guid) : BattlegroundScore(guid) { }

    void BuildObjectivesBlock(WorldPacket& data) override { data << uint32(0); }
};

class TestArena : public Arena
{
public:
    ~TestArena() override { SetBgMap(nullptr); }

    void AddParticipant(Player* player)
    {
        m_Players[player->GetGUID()] = player;
        PlayerScores[player->GetGUID().GetCounter()] = new TestArenaScore(player->GetGUID(), player->GetBgTeamId());
    }
};

class TestBattleground : public Battleground
{
public:
    ~TestBattleground() override { SetBgMap(nullptr); }

    void AddParticipant(Player* player)
    {
        m_Players[player->GetGUID()] = player;
        PlayerScores[player->GetGUID().GetCounter()] = new TestBgScore(player->GetGUID());
    }

    void RemoveParticipant(Player* player)
    {
        m_Players.erase(player->GetGUID());
    }
};

struct ParsedPvPLogHeader
{
    uint8 IsArena = 0;
    uint8 Ended = 0;
    uint8 Winner = 0;
    uint32 ScoreCount = 0;
};

ParsedPvPLogHeader ParsePvPLogHeader(CapturedPacket const& cap)
{
    ParsedPvPLogHeader out;
    WorldPacket packet = ReconnectScoreCapture::ToPacket(cap);
    packet >> out.IsArena;
    if (out.IsArena)
    {
        for (uint8 i = 0; i < PVP_TEAMS_COUNT; ++i)
        {
            uint32 oldRating = 0, newRating = 0, mmr = 0;
            packet >> oldRating >> newRating >> mmr;
        }

        for (uint8 i = 0; i < PVP_TEAMS_COUNT; ++i)
        {
            std::string name;
            packet >> name;
        }
    }

    packet >> out.Ended;
    if (out.Ended)
        packet >> out.Winner;

    packet >> out.ScoreCount;
    return out;
}

class BattlegroundReconnectScoreTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        ScriptRegistry<BGScript>::InitEnabledHooksIfNeeded(ALLBATTLEGROUNDHOOK_END);

        Reconnecting = CreateTestPlayer(90951, "ArenaReconnect");
        Reconnecting->SetSocialForTest(&Social);
        ReconnectScoreCapture::Start(Reconnecting->GetSession());
    }

    void TearDown() override
    {
        ReconnectScoreCapture::Stop();

        for (auto const& [typeId, instanceId] : RegisteredBgs)
            sBattlegroundMgr->RemoveBattleground(typeId, instanceId);

        RegisteredBgs.clear();
        Reconnecting->SetSocialForTest(nullptr);
        IntegrationTestFixture::TearDown();
    }

    void ConfigureArena(TestArena& arena, BattlegroundStatus status)
    {
        arena.SetBgTypeID(BATTLEGROUND_NA);
        arena.SetInstanceID(TEST_ARENA_INSTANCE_ID);
        arena.SetMapId(TEST_ARENA_MAP_ID);
        arena.SetArenaType(ARENA_TYPE_2v2);
        arena.SetArenaorBGType(true);
        arena.SetLevelRange(80, 80);
        arena.SetStatus(status);
        arena.SetWinner(PVP_TEAM_ALLIANCE);
        arena.SetEndTime(TEST_END_TIME_MS);
        arena.SetStartTime(TEST_START_TIME_MS);
        arena.SetBgMap(reinterpret_cast<BattlegroundMap*>(GetTestMap()));
        sBattlegroundMgr->AddBattleground(&arena);
        RegisteredBgs.emplace_back(BATTLEGROUND_NA, TEST_ARENA_INSTANCE_ID);

        Reconnecting->SetBattlegroundId(TEST_ARENA_INSTANCE_ID, BATTLEGROUND_NA, 0, false, false, TEAM_ALLIANCE);
        arena.AddParticipant(Reconnecting);
    }

    void ConfigureBattleground(TestBattleground& bg, BattlegroundStatus status)
    {
        bg.SetBgTypeID(BATTLEGROUND_WS);
        bg.SetInstanceID(TEST_BG_INSTANCE_ID);
        bg.SetMapId(TEST_WSG_MAP_ID);
        bg.SetArenaorBGType(false);
        bg.SetLevelRange(80, 80);
        bg.SetStatus(status);
        bg.SetWinner(PVP_TEAM_HORDE);
        bg.SetEndTime(TEST_END_TIME_MS);
        bg.SetStartTime(TEST_START_TIME_MS);
        bg.SetBgMap(reinterpret_cast<BattlegroundMap*>(GetTestMap()));
        sBattlegroundMgr->AddBattleground(&bg);
        RegisteredBgs.emplace_back(BATTLEGROUND_WS, TEST_BG_INSTANCE_ID);

        Reconnecting->SetBattlegroundId(TEST_BG_INSTANCE_ID, BATTLEGROUND_WS, 0, false, false, TEAM_HORDE);
        bg.AddParticipant(Reconnecting);
    }

    static std::vector<std::size_t> FindOpcodeIndices(uint16 opcode)
    {
        std::vector<std::size_t> indices;
        for (std::size_t i = 0; i < ReconnectScoreCapture::Packets.size(); ++i)
            if (ReconnectScoreCapture::Packets[i].Opcode == opcode)
                indices.push_back(i);

        return indices;
    }

    PlayerSocial Social;
    TestPlayer* Reconnecting = nullptr;
    std::vector<std::pair<BattlegroundTypeId, uint32>> RegisteredBgs;
};
}

TEST_F(BattlegroundReconnectScoreTest, FinishedArenaReconnectSendsStatusBeforeLogData)
{
    TestArena arena;
    ConfigureArena(arena, STATUS_WAIT_LEAVE);

    Reconnecting->GetSession()->HandlePlayerLoginToCharInWorld(Reconnecting);

    std::vector<std::size_t> const statusIdx = FindOpcodeIndices(SMSG_BATTLEFIELD_STATUS);
    std::vector<std::size_t> const logIdx = FindOpcodeIndices(MSG_PVP_LOG_DATA);
    ASSERT_EQ(statusIdx.size(), 1u);
    ASSERT_EQ(logIdx.size(), 1u);
    EXPECT_LT(statusIdx[0], logIdx[0]);

    bool sawInitSelf = false;
    for (std::size_t i = 0; i < statusIdx[0]; ++i)
    {
        uint16 const opcode = ReconnectScoreCapture::Packets[i].Opcode;
        if (opcode == SMSG_UPDATE_OBJECT || opcode == SMSG_COMPRESSED_UPDATE_OBJECT)
            sawInitSelf = true;
    }

    EXPECT_TRUE(sawInitSelf);

    ParsedPvPLogHeader const log = ParsePvPLogHeader(ReconnectScoreCapture::Packets[logIdx[0]]);
    EXPECT_EQ(log.IsArena, 1u);
    EXPECT_EQ(log.Ended, 1u);
    EXPECT_EQ(log.Winner, static_cast<uint8>(PVP_TEAM_ALLIANCE));
    EXPECT_EQ(log.ScoreCount, 1u);

    // A still-running arena must not push status or score log during reconnect
    ReconnectScoreCapture::Packets.clear();
    arena.SetStatus(STATUS_IN_PROGRESS);
    Reconnecting->GetSession()->HandlePlayerLoginToCharInWorld(Reconnecting);

    EXPECT_TRUE(FindOpcodeIndices(SMSG_BATTLEFIELD_STATUS).empty());
    EXPECT_TRUE(FindOpcodeIndices(MSG_PVP_LOG_DATA).empty());
}

TEST_F(BattlegroundReconnectScoreTest, FinishedBattlegroundReconnectSendsStatusBeforeLogData)
{
    TestBattleground bg;
    ConfigureBattleground(bg, STATUS_WAIT_LEAVE);

    Reconnecting->GetSession()->HandlePlayerLoginToCharInWorld(Reconnecting);

    std::vector<std::size_t> const statusIdx = FindOpcodeIndices(SMSG_BATTLEFIELD_STATUS);
    std::vector<std::size_t> const logIdx = FindOpcodeIndices(MSG_PVP_LOG_DATA);
    ASSERT_EQ(statusIdx.size(), 1u);
    ASSERT_EQ(logIdx.size(), 1u);
    EXPECT_LT(statusIdx[0], logIdx[0]);

    ParsedPvPLogHeader const log = ParsePvPLogHeader(ReconnectScoreCapture::Packets[logIdx[0]]);
    EXPECT_EQ(log.IsArena, 0u);
    EXPECT_EQ(log.Ended, 1u);
    EXPECT_EQ(log.Winner, static_cast<uint8>(PVP_TEAM_HORDE));
    EXPECT_EQ(log.ScoreCount, 1u);

    // Non-participants on the map must not receive status or score log on reconnect
    ReconnectScoreCapture::Packets.clear();
    bg.RemoveParticipant(Reconnecting);
    Reconnecting->GetSession()->HandlePlayerLoginToCharInWorld(Reconnecting);

    EXPECT_TRUE(FindOpcodeIndices(SMSG_BATTLEFIELD_STATUS).empty());
    EXPECT_TRUE(FindOpcodeIndices(MSG_PVP_LOG_DATA).empty());
}

TEST_F(BattlegroundReconnectScoreTest, PlayerAddedToFinishedBattlegroundSendsStatusBeforeLogData)
{
    TestArena arena;
    ConfigureArena(arena, STATUS_WAIT_LEAVE);

    arena.PlayerAddedToBGCheckIfBGIsRunning(Reconnecting);

    std::vector<std::size_t> const controlIdx = FindOpcodeIndices(SMSG_CLIENT_CONTROL_UPDATE);
    std::vector<std::size_t> const statusIdx = FindOpcodeIndices(SMSG_BATTLEFIELD_STATUS);
    std::vector<std::size_t> const logIdx = FindOpcodeIndices(MSG_PVP_LOG_DATA);
    ASSERT_EQ(controlIdx.size(), 1u);
    ASSERT_EQ(statusIdx.size(), 1u);
    ASSERT_EQ(logIdx.size(), 1u);
    EXPECT_LT(statusIdx[0], logIdx[0]);
}

TEST_F(BattlegroundReconnectScoreTest, ArenaPvPLogDataRequestAnsweredOnlyWhenFinished)
{
    TestArena arena;
    ConfigureArena(arena, STATUS_WAIT_JOIN);

    WorldPacket req(MSG_PVP_LOG_DATA, 0);
    Reconnecting->GetSession()->HandlePVPLogDataOpcode(req);
    EXPECT_TRUE(FindOpcodeIndices(MSG_PVP_LOG_DATA).empty());

    arena.SetStatus(STATUS_IN_PROGRESS);
    Reconnecting->GetSession()->HandlePVPLogDataOpcode(req);
    EXPECT_TRUE(FindOpcodeIndices(MSG_PVP_LOG_DATA).empty());

    arena.SetStatus(STATUS_WAIT_LEAVE);
    Reconnecting->GetSession()->HandlePVPLogDataOpcode(req);

    std::vector<std::size_t> const logIdx = FindOpcodeIndices(MSG_PVP_LOG_DATA);
    ASSERT_EQ(logIdx.size(), 1u);

    ParsedPvPLogHeader const log = ParsePvPLogHeader(ReconnectScoreCapture::Packets[logIdx[0]]);
    EXPECT_EQ(log.IsArena, 1u);
    EXPECT_EQ(log.Ended, 1u);
    EXPECT_EQ(log.Winner, static_cast<uint8>(PVP_TEAM_ALLIANCE));
    EXPECT_EQ(log.ScoreCount, 1u);
}
