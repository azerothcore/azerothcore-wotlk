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
#include "TcpSocket.h"
#include "World.h"
#include "WorldMock.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "WorldSocket.h"
#include "gmock/gmock.h"
#include "gtest/gtest.h"
#include <boost/asio/buffer.hpp>
#include <boost/asio/error.hpp>
#include <boost/asio/io_context.hpp>
#include <boost/asio/ip/address_v4.hpp>
#include <boost/asio/ip/tcp.hpp>
#include <boost/asio/read.hpp>
#include <boost/asio/socket_base.hpp>
#include <boost/system/error_code.hpp>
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

class LoopbackTestSocket final : public TcpSocket<LoopbackTestSocket>
{
public:
    explicit LoopbackTestSocket(IoContextTcpSocket&& socket) : TcpSocket<LoopbackTestSocket>(std::move(socket)) { }

    void Start() override { }

protected:
    SocketReadCallbackResult ReadHandler() override { return SocketReadCallbackResult::Stop; }

    // packets are never parsed: ReadHandler above stops reading first
    bool ReadHeaderHandler() override { return false; }
    ReadDataHandlerResult ReadDataHandler() override { return ReadDataHandlerResult::Error; }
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
        ON_CALL(*_worldMock, getBoolConfig(_)).WillByDefault(Return(false));
        ON_CALL(*_worldMock, getIntConfig(_)).WillByDefault(Return(0));
        ON_CALL(*_worldMock, getFloatConfig(_)).WillByDefault(Return(0.0f));
        ON_CALL(*_worldMock, getFloatConfig(AnyRate())).WillByDefault(Return(1.0f));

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

TEST(SessionQueueLimitTest, SocketWriteQueueAccountsAllocatedBufferCapacity)
{
    LoopbackPair pair;
    auto sock = std::make_shared<LoopbackTestSocket>(std::move(pair.ServerSocket));
    sock->SetMaxWriteQueueBytes(128 * 1024);

    auto makeOversizedBuffer = []()
    {
        MessageBuffer buf(65536);
        std::vector<uint8> payload(20, 0x33);
        buf.Write(payload.data(), payload.size());
        return buf;
    };

    // Two 64 KiB buffers fit within 128 KiB even though only 20 bytes are active in each.
    sock->QueuePacket(makeOversizedBuffer());
    sock->QueuePacket(makeOversizedBuffer());
    EXPECT_TRUE(sock->IsOpen());
    EXPECT_GE(sock->GetWriteQueueBytes(), 2u * 65536u);

    // A third 64 KiB buffer pushes allocated queue memory to 192 KiB > 128 KiB and must close.
    sock->QueuePacket(makeOversizedBuffer());
    EXPECT_FALSE(sock->IsOpen());
    EXPECT_TRUE(sock->IsClosed());
}

TEST(SessionQueueLimitTest, WorldSocketStalledSmallPacketsBoundAllocatedHeap)
{
    LoopbackPair pair;
    boost::system::error_code optEc;
    pair.ServerSocket.set_option(boost::asio::socket_base::send_buffer_size(4096), optEc);
    pair.ClientSocket.set_option(boost::asio::socket_base::receive_buffer_size(4096), optEc);

    auto sock = std::make_shared<WorldSocket>(std::move(pair.ServerSocket));
    constexpr std::size_t maxQueueBytes = 256 * 1024;
    sock->SetMaxSendQueueBytes(maxQueueBytes);

    // Latch _sendBufferSize near 64 KiB with one large packet, draining concurrently so
    // small kernel socket buffers on any platform cannot deadlock.
    WorldPacket largePkt(SMSG_PONG, 60000);
    std::vector<uint8> largePayload(60000, 0x5A);
    largePkt.append(largePayload.data(), largePayload.size());
    sock->SendPacket(largePkt);
    ASSERT_TRUE(sock->Update());

    pair.ClientSocket.non_blocking(true);
    std::vector<uint8> scratch(65536);
    std::size_t totalRead = 0;
    auto& ctx = static_cast<boost::asio::io_context&>(pair.IoContext);
    ctx.restart();
    while ((totalRead < 60005u || sock->GetWriteQueueBytes() > 0) && sock->IsOpen())
    {
        ctx.poll();
        boost::system::error_code readEc;
        std::size_t const n = pair.ClientSocket.read_some(boost::asio::buffer(scratch), readEc);
        if (n > 0)
            totalRead += n;
        else if (readEc && readEc != boost::asio::error::would_block && readEc != boost::asio::error::try_again)
            break;
    }

    ASSERT_EQ(totalRead, 60005u);
    ASSERT_EQ(sock->GetWriteQueueBytes(), 0u);

    // Stall the peer (stop reading) and fill kernel loopback buffers until writes queue in userspace.
    WorldPacket fillerPkt(SMSG_PONG, 4096);
    std::vector<uint8> fillerPayload(4096, 0x77);
    fillerPkt.append(fillerPayload.data(), fillerPayload.size());
    for (int i = 0; i < 128 && sock->GetWriteQueueBytes() == 0 && sock->IsOpen(); ++i)
    {
        sock->SendPacket(fillerPkt);
        sock->Update();
    }

    ASSERT_TRUE(sock->IsOpen());
    ASSERT_GT(sock->GetWriteQueueBytes(), 0u);

    // Send 1000 small 20-byte packets on separate Update() ticks (~24 KiB payload total).
    // On unfixed code, each tick pushes a 60 KiB MessageBuffer (~60 MiB heap) while charging only 24 B.
    WorldPacket smallPkt(SMSG_PONG, 20);
    std::vector<uint8> smallPayload(20, 0x11);
    smallPkt.append(smallPayload.data(), smallPayload.size());

    std::size_t const beforeWriteQueue = sock->GetWriteQueueBytes();
    std::size_t sentCount = 0;
    for (; sentCount < 1000 && sock->IsOpen(); ++sentCount)
    {
        sock->SendPacket(smallPkt);
        sock->Update();
    }

    // With properly sized buffers and capacity accounting, 1000 * 24 B fits well inside 256 KiB
    // and GetWriteQueueBytes() reflects the true allocated bytes (never 60 MiB hidden heap).
    EXPECT_TRUE(sock->IsOpen());
    EXPECT_EQ(sentCount, 1000u);
    EXPECT_LE(sock->GetWriteQueueBytes() - beforeWriteQueue, 40000u);
}

TEST(SessionQueueLimitTest, WorldSocketExactCapSinglePacketDoesNotClose)
{
    LoopbackPair pair;
    auto sock = std::make_shared<WorldSocket>(std::move(pair.ServerSocket));
    sock->SetMaxSendQueueBytes(256);

    WorldPacket pkt(SMSG_PONG, 252);
    std::vector<uint8> payload(252, 0x2B);
    pkt.append(payload.data(), payload.size());

    sock->SendPacket(pkt);
    ASSERT_TRUE(sock->Update());
    EXPECT_TRUE(sock->IsOpen());
    DrainWriteQueue(pair.IoContext, *sock);

    std::vector<uint8> received(256);
    ASSERT_EQ(boost::asio::read(pair.ClientSocket, boost::asio::buffer(received)), 256u);
    EXPECT_EQ(sock->GetWriteQueueBytes(), 0u);
}

TEST(SessionQueueLimitTest, WorldSocketSmallAndLargeFiveByteHeaderPacketsFitSingleBuffer)
{
    LoopbackPair pair;
    auto sock = std::make_shared<WorldSocket>(std::move(pair.ServerSocket));
    sock->SetSendBufferSize(65536);

    // Exact wire total: (20 + 4) + (35000 + 5) = 35029 bytes.
    constexpr std::size_t expectedTotal = 24u + 35005u;
    sock->SetMaxSendQueueBytes(expectedTotal);

    WorldPacket smallPkt(SMSG_PONG, 20);
    std::vector<uint8> smallPayload(20, 0x11);
    smallPkt.append(smallPayload.data(), smallPayload.size());

    WorldPacket largePkt(SMSG_PONG, 35000);
    std::vector<uint8> largePayload(35000, 0x22);
    largePkt.append(largePayload.data(), largePayload.size());

    sock->SendPacket(smallPkt);
    sock->SendPacket(largePkt);
    EXPECT_EQ(sock->GetBufferQueueBytes(), expectedTotal);

    ASSERT_TRUE(sock->Update());
    EXPECT_TRUE(sock->IsOpen());
    DrainWriteQueue(pair.IoContext, *sock);

    std::vector<uint8> received(expectedTotal);
    ASSERT_EQ(boost::asio::read(pair.ClientSocket, boost::asio::buffer(received)), expectedTotal);
    EXPECT_EQ(sock->GetWriteQueueBytes(), 0u);
}
