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

#ifndef AuthSocketMgr_h__
#define AuthSocketMgr_h__

#include "AuthSession.h"
#include "Config.h"
#include "SocketMgr.h"
#include <chrono>
#include <memory>

// no data members: SocketMgr deletes the threads as NetworkThread<AuthSession>[]
class AuthSocketThread : public NetworkThread<AuthSession>
{
protected:
    // runs under AddSocket's lock, before the network thread can see the socket
    void SocketAdded(std::shared_ptr<AuthSession> const& sock) override;
};

class AuthSocketMgr : public SocketMgr<AuthSession>
{
    typedef SocketMgr<AuthSession> BaseSocketMgr;

public:
    static AuthSocketMgr& Instance()
    {
        static AuthSocketMgr instance;
        return instance;
    }

    bool StartNetwork(Acore::Asio::IoContext& ioContext, std::string const& bindIp, uint16 port, int threadCount = 1) override
    {
        _preAuthTimeout = sConfigMgr->GetOption<uint32>("Network.PreAuthTimeout",
            AuthSession::DEFAULT_PRE_AUTH_TIMEOUT);

        if (!BaseSocketMgr::StartNetwork(ioContext, bindIp, port, threadCount))
            return false;

        _acceptor->AsyncAcceptWithCallback<&AuthSocketMgr::OnSocketAccept>();
        return true;
    }

    [[nodiscard]] uint32 GetPreAuthTimeout() const { return _preAuthTimeout; }

protected:
    NetworkThread<AuthSession>* CreateThreads() const override
    {
        NetworkThread<AuthSession>* threads = new AuthSocketThread[1];

        bool proxyProtocolEnabled = sConfigMgr->GetOption<bool>("EnableProxyProtocol", false, true);
        if (proxyProtocolEnabled)
            threads[0].EnableProxyProtocol();

        return threads;
    }

    static void OnSocketAccept(IoContextTcpSocket&& sock, uint32 threadIndex)
    {
        Instance().OnSocketOpen(std::move(sock), threadIndex);
    }

private:
    uint32 _preAuthTimeout = AuthSession::DEFAULT_PRE_AUTH_TIMEOUT;
};

#define sAuthSocketMgr AuthSocketMgr::Instance()

inline void AuthSocketThread::SocketAdded(std::shared_ptr<AuthSession> const& sock)
{
    sock->SetPreAuthTimeout(std::chrono::seconds(sAuthSocketMgr.GetPreAuthTimeout()));
}

#endif // AuthSocketMgr_h__
