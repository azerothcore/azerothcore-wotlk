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

/** \addtogroup u2w User to World Communication
 *  @{
 *  \file WorldSocketMgr.h
 */

#ifndef __WORLDSOCKETMGR_H
#define __WORLDSOCKETMGR_H

#include "SocketMgr.h"
#include <cstddef>

class WorldSocket;

/// Manages all sockets connected to peers and network threads
class AC_GAME_API WorldSocketMgr : public SocketMgr<WorldSocket>
{
    typedef SocketMgr<WorldSocket> BaseSocketMgr;

public:
    static WorldSocketMgr& Instance();

    /// Start network, listen at address:port .
    bool StartWorldNetwork(Acore::Asio::IoContext& ioContext, std::string const& bindIp, uint16 port, int networkThreads);

    /// Stops all network threads, It will wait for all running threads .
    void StopNetwork() override;

    std::shared_ptr<WorldSocket> OnWorldSocketOpen(IoContextTcpSocket&& sock, uint32 threadIndex);

    std::size_t GetApplicationSendBufferSize() const { return _socketApplicationSendBufferSize; }
    [[nodiscard]] uint32 GetMaxRecvQueuePackets() const { return _maxRecvQueuePackets; }
    [[nodiscard]] std::size_t GetMaxRecvQueueBytes() const { return _maxRecvQueueBytes; }
    [[nodiscard]] std::size_t GetMaxSendQueueBytes() const { return _maxSendQueueBytes; }
    [[nodiscard]] uint32 GetPreAuthTimeout() const { return _preAuthTimeout; }

protected:
    WorldSocketMgr();

    NetworkThread<WorldSocket>* CreateThreads() const override;

    static void OnSocketAccept(IoContextTcpSocket&& sock, uint32 threadIndex)
    {
        Instance().OnWorldSocketOpen(std::move(sock), threadIndex);
    }

private:
    int32 _socketSystemSendBufferSize;
    int32 _socketApplicationSendBufferSize;
    uint32 _maxRecvQueuePackets;
    std::size_t _maxRecvQueueBytes;
    std::size_t _maxSendQueueBytes;
    uint32 _preAuthTimeout;
    bool _tcpNoDelay;
};

#define sWorldSocketMgr WorldSocketMgr::Instance()

#endif
/// @}
