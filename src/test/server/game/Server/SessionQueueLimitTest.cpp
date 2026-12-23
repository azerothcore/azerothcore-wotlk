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

#include "IoContext.h"
#include "MessageBuffer.h"
#include "Opcodes.h"
#include "ServerPktHeader.h"
#include "Socket.h"
#include "WorldMock.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "WorldSocket.h"
#include "gmock/gmock.h"
#include "gtest/gtest.h"
#include <boost/asio/ip/address_v4.hpp>
#include <boost/asio/ip/tcp.hpp>
#include <boost/asio/read.hpp>
#include <cstddef>
#include <limits>
#include <memory>
#include <string>
#include <vector>

namespace
{
using ::testing::_;
using ::testing::NiceMock;
using ::testing::Return;
using ::testing::ReturnRef;

template<typename SocketType>
void DrainWriteQueue(Acore::Asio::IoContext& ioContext, SocketType& sock)
{
    auto& ctx = static_cast<boost::asio::io_context&>(ioContext);
    ctx.restart();
    while (sock.GetWriteQueueBytes() > 0 && sock.IsOpen())
    {
        if (ctx.run_one() == 0)
            break;
    }
}

class LoopbackTestSocket final : public Socket<LoopbackTestSocket>
{
public:
    explicit LoopbackTestSocket(IoContextTcpSocket&& socket) : Socket<LoopbackTestSocket>(std::move(socket)) { }

    void Start() override { }

protected:
    SocketReadCallbackResult ReadHandler() override { return SocketReadCallbackResult::Stop; }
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
};

MessageBuffer MakeFilledBuffer(std::size_t size)
{
    MessageBuffer buf(size);
    std::vector<uint8> data(size, 0x42);
    buf.Write(data.data(), data.size());
    return buf;
}

WorldPacket* MakeHeapPacket(uint16 opcode, std::size_t payloadSize)
{
    auto* pkt = new WorldPacket(opcode, payloadSize);
    if (payloadSize > 0)
    {
        std::vector<uint8> data(payloadSize, 0x11);
        pkt->append(data.data(), data.size());
    }

    return pkt;
}

class WorldSessionQueueLimitTest : public ::testing::Test
{
protected:
    void SetUp() override
    {
        _originalWorld = sWorld.release();
        _worldMock = new NiceMock<WorldMock>();
        sWorld.reset(_worldMock);

        static std::string emptyString;
        ON_CALL(*_worldMock, GetDataPath()).WillByDefault(ReturnRef(emptyString));
        ON_CALL(*_worldMock, GetRealmName()).WillByDefault(ReturnRef(emptyString));
        ON_CALL(*_worldMock, GetDefaultDbcLocale()).WillByDefault(Return(LOCALE_enUS));
        ON_CALL(*_worldMock, getRate(_)).WillByDefault(Return(1.0f));
        ON_CALL(*_worldMock, getBoolConfig(_)).WillByDefault(Return(false));
        ON_CALL(*_worldMock, getIntConfig(_)).WillByDefault(Return(0));
        ON_CALL(*_worldMock, getFloatConfig(_)).WillByDefault(Return(0.0f));

        _session = std::make_unique<WorldSession>(1, "queuetest", 0, nullptr, SEC_PLAYER,
            EXPANSION_WRATH_OF_THE_LICH_KING, 0, LOCALE_enUS, 0, false, false, 0);
    }

    void TearDown() override
    {
        _session.reset();

        IWorld* currentWorld = sWorld.release();
        delete currentWorld;
        sWorld.reset(_originalWorld);
    }

    IWorld* _originalWorld = nullptr;
    NiceMock<WorldMock>* _worldMock = nullptr;
    std::unique_ptr<WorldSession> _session;
};
}

// cppcheck-suppress syntaxError
TEST_F(WorldSessionQueueLimitTest, RecvQueueTracksCountAndBytesAcrossEnqueueAndDequeue)
{
    EXPECT_EQ(_session->GetRecvQueueCount(), 0u);
    EXPECT_EQ(_session->GetRecvQueueBytes(), 0u);

    _session->QueuePacket(MakeHeapPacket(CMSG_QUERY_TIME, 0));
    _session->QueuePacket(MakeHeapPacket(CMSG_PING, 100));
    _session->QueuePacket(MakeHeapPacket(CMSG_PING, 250));

    EXPECT_EQ(_session->GetRecvQueueCount(), 3u);
    EXPECT_EQ(_session->GetRecvQueueBytes(), 350u);

    std::unique_ptr<WorldPacket> p1 = _session->NextQueuedPacket();
    ASSERT_NE(p1, nullptr);
    EXPECT_EQ(_session->GetRecvQueueCount(), 2u);
    EXPECT_EQ(_session->GetRecvQueueBytes(), 350u);

    std::unique_ptr<WorldPacket> p2 = _session->NextQueuedPacket();
    ASSERT_NE(p2, nullptr);
    EXPECT_EQ(_session->GetRecvQueueCount(), 1u);
    EXPECT_EQ(_session->GetRecvQueueBytes(), 250u);

    std::unique_ptr<WorldPacket> p3 = _session->NextQueuedPacket();
    ASSERT_NE(p3, nullptr);
    EXPECT_EQ(_session->GetRecvQueueCount(), 0u);
    EXPECT_EQ(_session->GetRecvQueueBytes(), 0u);
    EXPECT_EQ(_session->NextQueuedPacket(), nullptr);
}

// cppcheck-suppress syntaxError
TEST_F(WorldSessionQueueLimitTest, RecvQueueLimitChecksPacketCountBytesAndOverflow)
{
    _session->QueuePacket(MakeHeapPacket(CMSG_QUERY_TIME, 0));
    _session->QueuePacket(MakeHeapPacket(CMSG_PING, 60));

    // Packet count boundary: 2 queued; cap 3 allows another, cap 2 rejects even a 0-byte packet.
    EXPECT_FALSE(_session->IsRecvQueueExceeded(3, 1000, 0));
    EXPECT_TRUE(_session->IsRecvQueueExceeded(2, 1000, 0));

    // Byte boundary: 60 queued; cap 100 allows +40 and rejects +41.
    EXPECT_FALSE(_session->IsRecvQueueExceeded(10, 100, 40));
    EXPECT_TRUE(_session->IsRecvQueueExceeded(10, 100, 41));

    // Overflow-safe check on incoming size.
    EXPECT_TRUE(_session->IsRecvQueueExceeded(10, 100, std::numeric_limits<std::size_t>::max()));

    // Zero disables each limit independently.
    EXPECT_FALSE(_session->IsRecvQueueExceeded(0, 100, 40));
    EXPECT_TRUE(_session->IsRecvQueueExceeded(0, 100, 41));
    EXPECT_FALSE(_session->IsRecvQueueExceeded(3, 0, 100000));
    EXPECT_TRUE(_session->IsRecvQueueExceeded(2, 0, 0));
    EXPECT_FALSE(_session->IsRecvQueueExceeded(0, 0, std::numeric_limits<std::size_t>::max()));
}

TEST(SessionQueueLimitTest, SocketWriteQueueTracksAndDrainsBytes)
{
    LoopbackPair pair;
    auto sock = std::make_shared<LoopbackTestSocket>(std::move(pair.ServerSocket));
    sock->SetMaxWriteQueueBytes(1024);

    sock->QueuePacket(MakeFilledBuffer(256));
    sock->QueuePacket(MakeFilledBuffer(256));
    EXPECT_TRUE(sock->IsOpen());
    EXPECT_EQ(sock->GetWriteQueueBytes(), 512u);

    EXPECT_TRUE(sock->Update());
    DrainWriteQueue(pair.IoContext, *sock);
    EXPECT_EQ(sock->GetWriteQueueBytes(), 0u);
    EXPECT_TRUE(sock->IsOpen());

    std::vector<uint8> received(512);
    std::size_t bytesRead = boost::asio::read(pair.ClientSocket, boost::asio::buffer(received));
    EXPECT_EQ(bytesRead, 512u);
}

TEST(SessionQueueLimitTest, SocketWriteQueueClosesAtConfiguredLimit)
{
    LoopbackPair pair;
    auto sock = std::make_shared<LoopbackTestSocket>(std::move(pair.ServerSocket));
    sock->SetMaxWriteQueueBytes(512);

    sock->QueuePacket(MakeFilledBuffer(512));
    EXPECT_TRUE(sock->IsOpen());
    EXPECT_EQ(sock->GetWriteQueueBytes(), 512u);

    sock->QueuePacket(MakeFilledBuffer(1));
    EXPECT_FALSE(sock->IsOpen());
    EXPECT_TRUE(sock->IsClosed());
    EXPECT_EQ(sock->GetWriteQueueBytes(), 512u);
}

TEST(SessionQueueLimitTest, SocketWriteQueueZeroDisablesLimit)
{
    LoopbackPair pair;
    auto sock = std::make_shared<LoopbackTestSocket>(std::move(pair.ServerSocket));
    sock->SetMaxWriteQueueBytes(0);

    sock->QueuePacket(MakeFilledBuffer(2048));
    sock->QueuePacket(MakeFilledBuffer(2048));
    EXPECT_TRUE(sock->IsOpen());
    EXPECT_EQ(sock->GetWriteQueueBytes(), 4096u);
}

TEST(SessionQueueLimitTest, SocketWriteQueueClosesWhenOverDefaultCap)
{
    LoopbackPair pair;
    auto sock = std::make_shared<LoopbackTestSocket>(std::move(pair.ServerSocket));

    // Queue 17 MiB without draining the write queue (default cap is 16 MiB).
    constexpr std::size_t chunkSize = 65536;
    constexpr std::size_t totalChunks = (17 * 1024 * 1024) / chunkSize;
    for (std::size_t i = 0; i < totalChunks && sock->IsOpen(); ++i)
        sock->QueuePacket(MakeFilledBuffer(chunkSize));

    EXPECT_FALSE(sock->IsOpen());
    EXPECT_TRUE(sock->IsClosed());
}

TEST(SessionQueueLimitTest, WorldSocketSendQueueClosesAtConfiguredLimit)
{
    LoopbackPair pair;
    auto sock = std::make_shared<WorldSocket>(std::move(pair.ServerSocket));
    sock->SetMaxSendQueueBytes(256);

    WorldPacket pkt(SMSG_PONG, 120);
    std::vector<uint8> payload(120, 0x2A);
    pkt.append(payload.data(), payload.size());

    // Each packet accounts for 120 + 4 = 124 bytes.
    sock->SendPacket(pkt);
    sock->SendPacket(pkt);
    EXPECT_TRUE(sock->IsOpen());
    EXPECT_EQ(sock->GetBufferQueueBytes(), 248u);

    // Next packet pushes total to 372 > 256 bytes and closes the socket.
    sock->SendPacket(pkt);
    EXPECT_FALSE(sock->IsOpen());
    EXPECT_TRUE(sock->IsClosed());
    EXPECT_EQ(sock->GetBufferQueueBytes(), 248u);
}

TEST(SessionQueueLimitTest, WorldSocketSendQueueDrainsToReadingPeer)
{
    LoopbackPair pair;
    auto sock = std::make_shared<WorldSocket>(std::move(pair.ServerSocket));
    sock->SetMaxSendQueueBytes(512);

    WorldPacket pkt(SMSG_PONG, 200);
    std::vector<uint8> payload(200, 0x3C);
    pkt.append(payload.data(), payload.size());

    std::vector<uint8> recvBuf(204);
    for (int i = 0; i < 20; ++i)
    {
        sock->SendPacket(pkt);
        ASSERT_TRUE(sock->Update());
        DrainWriteQueue(pair.IoContext, *sock);
        std::size_t bytesRead = boost::asio::read(pair.ClientSocket, boost::asio::buffer(recvBuf));
        ASSERT_EQ(bytesRead, 204u);
    }

    EXPECT_TRUE(sock->IsOpen());
    EXPECT_EQ(sock->GetBufferQueueBytes(), 0u);
    EXPECT_EQ(sock->GetWriteQueueBytes(), 0u);
}

TEST(SessionQueueLimitTest, WorldSocketSendQueueZeroDisablesLimit)
{
    LoopbackPair pair;
    auto sock = std::make_shared<WorldSocket>(std::move(pair.ServerSocket));
    sock->SetMaxSendQueueBytes(0);

    WorldPacket pkt(SMSG_PONG, 1024);
    std::vector<uint8> payload(1024, 0x5A);
    pkt.append(payload.data(), payload.size());

    for (int i = 0; i < 10; ++i)
        sock->SendPacket(pkt);

    EXPECT_TRUE(sock->IsOpen());
    EXPECT_EQ(sock->GetBufferQueueBytes(), 10u * 1028u);
}

TEST(SessionQueueLimitTest, WorldSocketSendQueueClosesWhenOverDefaultCap)
{
    LoopbackPair pair;
    auto sock = std::make_shared<WorldSocket>(std::move(pair.ServerSocket));

    WorldPacket pkt(SMSG_PONG, 16384);
    std::vector<uint8> payload(16384, 0x2A);
    pkt.append(payload.data(), payload.size());

    // Enqueue 17 MiB without calling Update() (default cap is 16 MiB).
    constexpr std::size_t totalPackets = (17 * 1024 * 1024) / 16384;
    for (std::size_t i = 0; i < totalPackets && sock->IsOpen(); ++i)
        sock->SendPacket(pkt);

    EXPECT_FALSE(sock->IsOpen());
    EXPECT_TRUE(sock->IsClosed());
}

TEST(SessionQueueLimitTest, FirstSendBufferIsSizedByQueuedBytesUpToTheSendBufferSize)
{
    std::size_t const headroom = WorldSocket::SEND_BUFFER_HEADROOM;

    EXPECT_EQ(WorldSocket::GetFirstSendBufferSize(0, 65536), headroom);
    EXPECT_EQ(WorldSocket::GetFirstSendBufferSize(124, 65536), 124u + headroom);
    EXPECT_EQ(WorldSocket::GetFirstSendBufferSize(65536 - headroom - 1, 65536), 65535u);
    EXPECT_EQ(WorldSocket::GetFirstSendBufferSize(65536 - headroom, 65536), 65536u);
    EXPECT_EQ(WorldSocket::GetFirstSendBufferSize(1024 * 1024, 65536), 65536u);

    // A configured size below the headroom still wins.
    EXPECT_EQ(WorldSocket::GetFirstSendBufferSize(124, 1024), 1024u);
}

TEST(SessionQueueLimitTest, WorldSocketDoesNotAllocateTheWholeSendBufferForASmallPacket)
{
    LoopbackPair pair;
    auto sock = std::make_shared<WorldSocket>(std::move(pair.ServerSocket));
    // Too large to allocate: Update() throws if it sizes the buffer by this.
    sock->SetSendBufferSize(std::numeric_limits<std::size_t>::max());

    std::unique_ptr<WorldPacket> pkt(MakeHeapPacket(SMSG_PONG, 120));
    sock->SendPacket(*pkt);

    ASSERT_NO_THROW(sock->Update());
    DrainWriteQueue(pair.IoContext, *sock);

    std::vector<uint8> received(124);
    EXPECT_EQ(boost::asio::read(pair.ClientSocket, boost::asio::buffer(received)), 124u);
}

TEST(SessionQueueLimitTest, WorldSocketSendsPacketsUnchangedAndInOrderAcrossBuffers)
{
    LoopbackPair pair;
    auto sock = std::make_shared<WorldSocket>(std::move(pair.ServerSocket));
    sock->SetSendBufferSize(32768);

    std::vector<uint8> expected;
    // Small ones, one over the send buffer size with a 5 byte header, and small ones after it.
    for (std::size_t const size : { 0u, 120u, 5000u, 40000u, 10u, 3000u })
    {
        WorldPacket pkt(SMSG_PONG, size);
        for (std::size_t i = 0; i < size; ++i)
            pkt << uint8(size + i);

        ServerPktHeader header(size + 2, SMSG_PONG);
        expected.insert(expected.end(), header.header, header.header + header.getHeaderLength());
        if (size > 0)
            expected.insert(expected.end(), pkt.contents(), pkt.contents() + size);

        sock->SendPacket(pkt);
    }

    ASSERT_TRUE(sock->Update());
    DrainWriteQueue(pair.IoContext, *sock);

    std::vector<uint8> received(expected.size());
    boost::asio::read(pair.ClientSocket, boost::asio::buffer(received));
    EXPECT_EQ(received, expected);
}
