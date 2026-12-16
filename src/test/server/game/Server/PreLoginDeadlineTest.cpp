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
#include "TcpSocket.h"
#include "WorldSocket.h"
#include "gtest/gtest.h"
#include <boost/asio/ip/address_v4.hpp>
#include <boost/asio/ip/tcp.hpp>
#include <boost/asio/write.hpp>
#include <chrono>
#include <cstddef>
#include <memory>
#include <openssl/provider.h>
#include <thread>

namespace
{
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

class LoopbackTestSocket final : public TcpSocket<LoopbackTestSocket>
{
public:
    explicit LoopbackTestSocket(IoContextTcpSocket&& socket) : TcpSocket<LoopbackTestSocket>(std::move(socket)) { }

    void Start() override { }

    [[nodiscard]] bool WasReadHandlerCalled() const { return _readHandlerCalled; }

protected:
    SocketReadCallbackResult ReadHandler() override
    {
        _readHandlerCalled = true;
        return SocketReadCallbackResult::Stop;
    }

    // packets are never parsed: ReadHandler above stops reading first
    bool ReadHeaderHandler() override { return false; }
    ReadDataHandlerResult ReadDataHandler() override { return ReadDataHandlerResult::Error; }

private:
    bool _readHandlerCalled = false;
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
}

TEST(PreLoginDeadlineTest, SocketPreAuthTimeoutDisabledByDefaultAndConfigurable)
{
    LoopbackPair pair;
    auto sock = std::make_shared<LoopbackTestSocket>(std::move(pair.ServerSocket));
    auto const now = std::chrono::steady_clock::now();

    EXPECT_FALSE(sock->IsPreAuthTimedOut(now + std::chrono::hours(1)));

    sock->SetPreAuthTimeout(std::chrono::milliseconds(50));
    EXPECT_FALSE(sock->IsPreAuthTimedOut(now));
    EXPECT_TRUE(sock->IsPreAuthTimedOut(now + std::chrono::milliseconds(60)));

    sock->SetPreAuthTimeout(std::chrono::milliseconds(0));
    EXPECT_FALSE(sock->IsPreAuthTimedOut(now + std::chrono::hours(1)));
}

TEST(PreLoginDeadlineTest, SocketDelayedCloseWithEmptyWriteQueueClosesOnUpdate)
{
    LoopbackPair pair;
    auto sock = std::make_shared<LoopbackTestSocket>(std::move(pair.ServerSocket));
    std::weak_ptr<LoopbackTestSocket> weakSock = sock;

    sock->AsyncRead();
    sock->DelayedCloseSocket();
    EXPECT_FALSE(sock->Update());
    EXPECT_TRUE(sock->IsClosed());

    sock.reset();
    static_cast<boost::asio::io_context&>(pair.IoContext).run();

    // Pending AsyncRead must have been cancelled so the socket destroys without the peer closing.
    EXPECT_TRUE(weakSock.expired());
}

TEST(PreLoginDeadlineTest, ClosedSocketSkipsReadHandlerOnQueuedCompletion)
{
    LoopbackPair pair;
    auto sock = std::make_shared<LoopbackTestSocket>(std::move(pair.ServerSocket));

    uint8 const payload = 0x42;
    boost::asio::write(pair.ClientSocket, boost::asio::buffer(&payload, 1));
    sock->AsyncRead();
    sock->CloseSocket();

    static_cast<boost::asio::io_context&>(pair.IoContext).run();

    EXPECT_FALSE(sock->WasReadHandlerCalled());
}

TEST(PreLoginDeadlineTest, WorldSocketDefaultPreAuthTimeoutIs30Seconds)
{
    EXPECT_EQ(WorldSocket::DEFAULT_PRE_AUTH_TIMEOUT, 30u);
}

TEST(PreLoginDeadlineTest, UnauthedWorldSocketClosesOnPreAuthTimeoutAndReleasesPendingRead)
{
    OpenSSLLegacyProviderGuard osslGuard;
    if (!osslGuard.IsLoaded())
        GTEST_SKIP() << "OpenSSL legacy provider unavailable";

    LoopbackPair pair;
    auto sock = std::make_shared<WorldSocket>(std::move(pair.ServerSocket));
    std::weak_ptr<WorldSocket> weakSock = sock;

    sock->SetPreAuthTimeout(std::chrono::milliseconds(50));
    sock->AsyncRead();
    EXPECT_TRUE(sock->Update());
    EXPECT_TRUE(sock->IsOpen());

    std::this_thread::sleep_for(std::chrono::milliseconds(70));

    EXPECT_FALSE(sock->Update());
    EXPECT_TRUE(sock->IsClosed());

    // Drop our reference while ClientSocket stays open; Cancel() must release the pending read.
    sock.reset();
    static_cast<boost::asio::io_context&>(pair.IoContext).run();
    EXPECT_TRUE(weakSock.expired());

    // Peer must observe EOF on read.
    uint8 byte = 0;
    boost::system::error_code readErr;
    std::size_t bytesRead = pair.ClientSocket.read_some(boost::asio::buffer(&byte, 1), readErr);
    EXPECT_EQ(bytesRead, 0u);
    EXPECT_EQ(readErr, boost::asio::error::eof);
}

TEST(PreLoginDeadlineTest, UnauthedWorldSocketWithDisabledTimeoutStaysOpen)
{
    OpenSSLLegacyProviderGuard osslGuard;
    if (!osslGuard.IsLoaded())
        GTEST_SKIP() << "OpenSSL legacy provider unavailable";

    LoopbackPair pair;
    auto sock = std::make_shared<WorldSocket>(std::move(pair.ServerSocket));

    sock->SetPreAuthTimeout(std::chrono::milliseconds(0));
    EXPECT_TRUE(sock->Update());

    std::this_thread::sleep_for(std::chrono::milliseconds(60));

    EXPECT_TRUE(sock->Update());
    EXPECT_TRUE(sock->IsOpen());
}
