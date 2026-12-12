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

// Game headers before IntegrationTestFixture.h (which pulls in using namespace testing).
#include "DatabaseEnv.h"
#include "IoContext.h"
#include "Opcodes.h"
#include "ScriptDefines/ServerScript.h"
#include "ScriptDefines/SessionScript.h"
#include "ScriptMgr.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "WorldSocket.h"
#include "IntegrationTestFixture.h"
#include "gtest/gtest.h"
#include <array>
#include <boost/asio/ip/address_v4.hpp>
#include <boost/asio/ip/tcp.hpp>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <openssl/provider.h>

namespace
{
constexpr time_t TELEPORT_START = 1000;

constexpr std::array<uint16, 12> CACHE_QUERY_OPCODES =
{
    CMSG_NAME_QUERY, CMSG_PET_NAME_QUERY, CMSG_ITEM_QUERY_SINGLE, CMSG_ITEM_NAME_QUERY,
    CMSG_ITEM_TEXT_QUERY, CMSG_PAGE_TEXT_QUERY, CMSG_QUEST_QUERY, CMSG_GAMEOBJECT_QUERY,
    CMSG_CREATURE_QUERY, CMSG_NPC_TEXT_QUERY, CMSG_PETITION_QUERY, CMSG_ARENA_TEAM_QUERY
};

constexpr std::array<uint16, 5> OLD_MAP_OPCODES =
{
    MSG_MOVE_START_FORWARD, CMSG_CAST_SPELL, CMSG_MESSAGECHAT, CMSG_SET_SELECTION, CMSG_GOSSIP_HELLO
};

class OpenSSLLegacyProviderGuard
{
public:
    OpenSSLLegacyProviderGuard() : _legacy(OSSL_PROVIDER_try_load(nullptr, "legacy", 1)) { }

    ~OpenSSLLegacyProviderGuard()
    {
        if (_legacy)
            OSSL_PROVIDER_unload(_legacy);
    }

    [[nodiscard]] bool IsLoaded() const { return _legacy != nullptr; }

private:
    OSSL_PROVIDER* _legacy;
};

struct LoopbackPair
{
    Acore::Asio::IoContext IoContext;
    IoContextTcpSocket ServerSocket;
    IoContextTcpSocket ClientSocket;

    LoopbackPair() : IoContext(1), ServerSocket(IoContext.get_executor()), ClientSocket(IoContext.get_executor())
    {
        boost::asio::ip::tcp::endpoint listenEp(boost::asio::ip::address_v4::loopback(), 0);
        boost::asio::ip::tcp::acceptor acceptor(IoContext.get_executor(), listenEp);
        boost::asio::ip::tcp::endpoint boundEp = acceptor.local_endpoint();

        ClientSocket.connect(boundEp);
        acceptor.accept(ServerSocket);
        ServerSocket.non_blocking(true);
    }

    ~LoopbackPair()
    {
        boost::system::error_code ec;
        ClientSocket.close(ec);
        ServerSocket.close(ec);
    }
};

void DrainQueuedLoginOperations()
{
    while (SQLOperation* op = LoginDatabase.PopQueuedOperationForTest())
        delete op;
}

WorldPacket* MakeHeapPacket(uint16 opcode, std::size_t payloadSize, uint32 tag = 0)
{
    auto* pkt = new WorldPacket(opcode, payloadSize);
    if (payloadSize >= sizeof(uint32))
    {
        *pkt << tag;
        for (std::size_t i = sizeof(uint32); i < payloadSize; ++i)
            *pkt << uint8(0);
    }
    else
    {
        for (std::size_t i = 0; i < payloadSize; ++i)
            *pkt << uint8(0);
    }

    return pkt;
}

class FarTeleportSessionTest : public IntegrationTestFixture
{
protected:
    static void SetUpTestSuite()
    {
        if (!opcodeTable[CMSG_NAME_QUERY])
            opcodeTable.Initialize();

        ScriptRegistry<ServerScript>::InitEnabledHooksIfNeeded(SERVERHOOK_END);
        ScriptRegistry<SessionScript>::InitEnabledHooksIfNeeded(SESSIONHOOK_END);
    }

    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_SOCKET_TIMEOUTTIME)).WillByDefault(Return(60000));
    }

    void TearDown() override
    {
        DrainQueuedLoginOperations();
        IntegrationTestFixture::TearDown();
    }

    TestPlayer* CreateFarTeleportingPlayer()
    {
        TestPlayer* player = CreateTestPlayer();
        player->RemoveFromWorld();
        player->SetSemaphoreTeleportFar(TELEPORT_START);
        return player;
    }

    std::unique_ptr<WorldSession> CreateSocketSession(std::shared_ptr<WorldSocket> sock, TestPlayer*& outPlayer)
    {
        auto session = std::make_unique<WorldSession>(10, "farporttest", 0, std::move(sock), SEC_PLAYER,
            EXPANSION_WRATH_OF_THE_LICH_KING, 0, LOCALE_enUS, 0, false, false, 0);
        session->InitRBACDataForTest();

        outPlayer = CreateTestPlayer(10, "FarPortTest");
        outPlayer->RemoveFromWorld();
        outPlayer->SetSemaphoreTeleportFar(TELEPORT_START);
        outPlayer->SetSession(session.get());
        session->SetPlayer(outPlayer);
        return session;
    }
};
}

TEST_F(FarTeleportSessionTest, CacheQueriesWaitForWorldportAck)
{
    WorldSession* session = CreateFarTeleportingPlayer()->GetSession();

    for (uint16 opcode : CACHE_QUERY_OPCODES)
        EXPECT_TRUE(session->ShouldRequeueDuringFarTeleport(opcode)) << "opcode " << opcode;
}

TEST_F(FarTeleportSessionTest, OldMapPacketsAreNotKept)
{
    WorldSession* session = CreateFarTeleportingPlayer()->GetSession();

    for (uint16 opcode : OLD_MAP_OPCODES)
        EXPECT_FALSE(session->ShouldRequeueDuringFarTeleport(opcode)) << "opcode " << opcode;

    // handled during a transfer already (STATUS_TRANSFER / STATUS_AUTHED)
    EXPECT_FALSE(session->ShouldRequeueDuringFarTeleport(MSG_MOVE_WORLDPORT_ACK));
    EXPECT_FALSE(session->ShouldRequeueDuringFarTeleport(CMSG_GUILD_QUERY));
}

TEST_F(FarTeleportSessionTest, CacheQueriesRunNormallyOutsideFarTeleport)
{
    TestPlayer* player = CreateTestPlayer();
    WorldSession* session = player->GetSession();

    // in world: handled right away
    EXPECT_FALSE(session->ShouldRequeueDuringFarTeleport(CMSG_NAME_QUERY));

    // delayed teleport: still in world until the end of its update
    player->SetSemaphoreTeleportFar(TELEPORT_START);
    EXPECT_FALSE(session->ShouldRequeueDuringFarTeleport(CMSG_NAME_QUERY));

    // out of world without a far teleport (e.g. still loading at login)
    player->SetSemaphoreTeleportFar(0);
    player->RemoveFromWorld();
    EXPECT_FALSE(session->ShouldRequeueDuringFarTeleport(CMSG_NAME_QUERY));
}

TEST_F(FarTeleportSessionTest, NoPlayerNeverRequeues)
{
    WorldSession session(2, "noplayer", 0, nullptr, SEC_PLAYER, EXPANSION_WRATH_OF_THE_LICH_KING, 0, LOCALE_enUS, 0,
        false, false, 0);

    EXPECT_FALSE(session.ShouldRequeueDuringFarTeleport(CMSG_NAME_QUERY));
}

TEST_F(FarTeleportSessionTest, FarTeleportTimesOutAtTheLimit)
{
    WorldSession* session = CreateFarTeleportingPlayer()->GetSession();

    EXPECT_FALSE(session->IsFarTeleportTimedOut(TELEPORT_START, 60));
    EXPECT_FALSE(session->IsFarTeleportTimedOut(TELEPORT_START + 59, 60));
    EXPECT_TRUE(session->IsFarTeleportTimedOut(TELEPORT_START + 60, 60));
    EXPECT_TRUE(session->IsFarTeleportTimedOut(TELEPORT_START + 3600, 60));

    // 0 disables the limit
    EXPECT_FALSE(session->IsFarTeleportTimedOut(TELEPORT_START + 3600, 0));
}

TEST_F(FarTeleportSessionTest, NoTimeoutWithoutPendingTransfer)
{
    TestPlayer* player = CreateFarTeleportingPlayer();
    WorldSession* session = player->GetSession();

    // acknowledged
    player->SetSemaphoreTeleportFar(0);
    EXPECT_FALSE(session->IsFarTeleportTimedOut(TELEPORT_START + 3600, 60));

    WorldSession noPlayer(2, "noplayer", 0, nullptr, SEC_PLAYER, EXPANSION_WRATH_OF_THE_LICH_KING, 0, LOCALE_enUS, 0,
        false, false, 0);
    EXPECT_FALSE(noPlayer.IsFarTeleportTimedOut(TELEPORT_START + 3600, 60));
}

// cppcheck-suppress syntaxError
TEST_F(FarTeleportSessionTest, InWorldPlayerNeverTimesOut)
{
    TestPlayer* player = CreateTestPlayer();
    WorldSession* session = player->GetSession();

    // Still in world with a stale far-teleport semaphore (e.g. rejected delayed-teleport retry)
    ASSERT_TRUE(player->IsInWorld());
    player->SetSemaphoreTeleportFar(TELEPORT_START);
    EXPECT_FALSE(session->IsFarTeleportTimedOut(TELEPORT_START + 3600, 60));
}

// cppcheck-suppress syntaxError
TEST_F(FarTeleportSessionTest, DeferredQueriesKeepRecvQueueCountersAndRestoreInOrder)
{
    OpenSSLLegacyProviderGuard osslGuard;
    if (!osslGuard.IsLoaded())
        GTEST_SKIP() << "OpenSSL legacy provider unavailable";

    LoopbackPair pair;
    auto sock = std::make_shared<WorldSocket>(std::move(pair.ServerSocket));
    TestPlayer* player = nullptr;
    std::unique_ptr<WorldSession> session = CreateSocketSession(sock, player);

    session->QueuePacket(MakeHeapPacket(CMSG_ITEM_QUERY_SINGLE, 4, 101));
    session->QueuePacket(MakeHeapPacket(CMSG_CREATURE_QUERY, 12, 202));
    session->QueuePacket(MakeHeapPacket(CMSG_GAMEOBJECT_QUERY, 16, 303));
    ASSERT_EQ(session->GetRecvQueueCount(), 3u);
    ASSERT_EQ(session->GetRecvQueueBytes(), 32u);

    WorldSessionFilter updater(session.get());
    EXPECT_TRUE(session->Update(50, updater));

    // Deferred out of _recvQueue, but still counted against queue admission limits
    EXPECT_EQ(session->GetRecvQueueCount(), 3u);
    EXPECT_EQ(session->GetRecvQueueBytes(), 32u);
    EXPECT_TRUE(session->IsRecvQueueExceeded(3, 1000, 0));
    EXPECT_TRUE(session->IsRecvQueueExceeded(10, 32, 1));
    EXPECT_EQ(session->NextQueuedPacket(), nullptr);

    // Finish far teleport: next update restores deferred packets to _recvQueue without double-counting
    player->SetSemaphoreTeleportFar(0);
    player->AddToWorld();
    EXPECT_TRUE(session->Update(50, updater));

    EXPECT_EQ(session->GetRecvQueueCount(), 3u);
    EXPECT_EQ(session->GetRecvQueueBytes(), 32u);

    std::unique_ptr<WorldPacket> p1 = session->NextQueuedPacket();
    ASSERT_NE(p1, nullptr);
    EXPECT_EQ(p1->GetOpcode(), CMSG_ITEM_QUERY_SINGLE);
    uint32 tag1 = 0;
    *p1 >> tag1;
    EXPECT_EQ(tag1, 101u);

    std::unique_ptr<WorldPacket> p2 = session->NextQueuedPacket();
    ASSERT_NE(p2, nullptr);
    EXPECT_EQ(p2->GetOpcode(), CMSG_CREATURE_QUERY);
    uint32 tag2 = 0;
    *p2 >> tag2;
    EXPECT_EQ(tag2, 202u);

    std::unique_ptr<WorldPacket> p3 = session->NextQueuedPacket();
    ASSERT_NE(p3, nullptr);
    EXPECT_EQ(p3->GetOpcode(), CMSG_GAMEOBJECT_QUERY);
    uint32 tag3 = 0;
    *p3 >> tag3;
    EXPECT_EQ(tag3, 303u);

    EXPECT_EQ(session->NextQueuedPacket(), nullptr);
    EXPECT_EQ(session->GetRecvQueueCount(), 0u);
    EXPECT_EQ(session->GetRecvQueueBytes(), 0u);

    session->SetPlayer(nullptr);
    session.reset();
}

// cppcheck-suppress syntaxError
TEST_F(FarTeleportSessionTest, DeferredQueriesRespectPerUpdateBudgetWithoutStarvingLaterPackets)
{
    OpenSSLLegacyProviderGuard osslGuard;
    if (!osslGuard.IsLoaded())
        GTEST_SKIP() << "OpenSSL legacy provider unavailable";

    LoopbackPair pair;
    auto sock = std::make_shared<WorldSocket>(std::move(pair.ServerSocket));
    TestPlayer* player = nullptr;
    std::unique_ptr<WorldSession> session = CreateSocketSession(sock, player);

    constexpr uint32 queryCount = 200;
    for (uint32 i = 0; i < queryCount; ++i)
        session->QueuePacket(MakeHeapPacket(CMSG_ITEM_QUERY_SINGLE, 4, i));

    // Non-deferred packet behind the burst of cache queries
    session->QueuePacket(MakeHeapPacket(CMSG_CAST_SPELL, 8, 999));
    ASSERT_EQ(session->GetRecvQueueCount(), queryCount + 1);
    ASSERT_EQ(session->GetRecvQueueBytes(), queryCount * 4u + 8u);

    WorldSessionFilter updater(session.get());

    // First update hits the per-update packet budget (151) before reaching CMSG_CAST_SPELL
    EXPECT_TRUE(session->Update(50, updater));
    EXPECT_EQ(session->GetRecvQueueCount(), queryCount + 1);
    EXPECT_EQ(session->GetRecvQueueBytes(), queryCount * 4u + 8u);

    // Second update defers the rest and reaches/drops CMSG_CAST_SPELL without starvation
    EXPECT_TRUE(session->Update(50, updater));
    EXPECT_EQ(session->GetRecvQueueCount(), queryCount);
    EXPECT_EQ(session->GetRecvQueueBytes(), queryCount * 4u);
    EXPECT_EQ(session->NextQueuedPacket(), nullptr);

    // Detaching player discards deferred packets and releases their receive queue counters
    session->SetPlayer(nullptr);
    EXPECT_TRUE(session->Update(50, updater));
    EXPECT_EQ(session->GetRecvQueueCount(), 0u);
    EXPECT_EQ(session->GetRecvQueueBytes(), 0u);

    session.reset();
}
