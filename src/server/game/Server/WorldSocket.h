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

#ifndef __WORLDSOCKET_H__
#define __WORLDSOCKET_H__

#include "AuthCrypt.h"
#include "Common.h"
#include "MPSCQueue.h"
#include "Socket.h"
#include "Util.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include <algorithm>
#include <atomic>
#include <boost/asio/ip/tcp.hpp>
#include <cstddef>

using boost::asio::ip::tcp;

// zlib stream of src at CONFIG_COMPRESSION. *dst_size: capacity of dst in, bytes written out, 0 on error
AC_GAME_API void compressBuff(void* dst, uint32* dst_size, void* src, int src_size);

class EncryptableAndCompressiblePacket : public WorldPacket
{
public:
    EncryptableAndCompressiblePacket(WorldPacket const& packet, bool encrypt) : WorldPacket(packet), _encrypt(encrypt)
    {
        SocketQueueLink.store(nullptr, std::memory_order_relaxed);
    }

    bool NeedsEncryption() const { return _encrypt; }

    bool NeedsCompression() const { return GetOpcode() == SMSG_UPDATE_OBJECT && size() > 100; }

    void CompressIfNeeded();

    std::atomic<EncryptableAndCompressiblePacket*> SocketQueueLink;

private:
    bool _encrypt;
};

namespace WorldPackets
{
    class ServerPacket;
}

#pragma pack(push, 1)
struct ClientPktHeader
{
    uint16 size;
    uint32 cmd;

    bool IsValidSize() const { return size >= 4 && size < 10240; }
    bool IsValidOpcode() const { return cmd < NUM_OPCODE_HANDLERS; }
};
#pragma pack(pop)

struct ClientAuthSession;

class AC_GAME_API WorldSocket final : public Socket<WorldSocket>
{
    typedef Socket<WorldSocket> BaseSocket;

public:
    static constexpr uint32 DEFAULT_MAX_RECV_QUEUE_PACKETS = 2000;
    static constexpr std::size_t DEFAULT_MAX_RECV_QUEUE_BYTES = 1024 * 1024;
    static constexpr std::size_t DEFAULT_MAX_SEND_QUEUE_BYTES = BaseSocket::DEFAULT_MAX_WRITE_QUEUE_BYTES;
    static constexpr uint32 DEFAULT_PRE_AUTH_TIMEOUT = 30;
    static constexpr std::size_t SEND_BUFFER_HEADROOM = 4096;

    // Every buffer is zero filled, so no larger than the queue needs plus room for packets queued while it is drained
    [[nodiscard]] static std::size_t GetFirstSendBufferSize(std::size_t queuedBytes, std::size_t sendBufferSize)
    {
        return std::min(queuedBytes + SEND_BUFFER_HEADROOM, sendBufferSize);
    }

    WorldSocket(IoContextTcpSocket&& socket);
    ~WorldSocket();

    WorldSocket(WorldSocket const& right) = delete;
    WorldSocket& operator=(WorldSocket const& right) = delete;

    void Start() override;
    bool Update() final;

    void SendPacket(WorldPacket const& packet);

    void SetSendBufferSize(std::size_t sendBufferSize) { _sendBufferSize = sendBufferSize; }
    void SetMaxRecvQueuePackets(uint32 maxRecvQueuePackets) { _maxRecvQueuePackets = maxRecvQueuePackets; }
    void SetMaxRecvQueueBytes(std::size_t maxRecvQueueBytes) { _maxRecvQueueBytes = maxRecvQueueBytes; }
    void SetMaxSendQueueBytes(std::size_t maxSendQueueBytes)
    {
        _maxSendQueueBytes = maxSendQueueBytes;
        SetMaxWriteQueueBytes(maxSendQueueBytes);
    }

    [[nodiscard]] std::size_t GetBufferQueueBytes() const { return _bufferQueueBytes.load(std::memory_order_relaxed); }

    bool IsLoggingPackets() const { return _loggingPackets; }
    void SetPacketLogging(bool state) { _loggingPackets = state; }

protected:
    void OnClose() override;
    SocketReadCallbackResult ReadHandler() final;
    bool ReadHeaderHandler();

    enum class ReadDataHandlerResult
    {
        Ok = 0,
        Error = 1,
        WaitingForQuery = 2
    };

    ReadDataHandlerResult ReadDataHandler();

private:
    void CheckIpCallback(PreparedQueryResult result);

    /// writes network.opcode log
    /// accessing WorldSession is not threadsafe, only do it when holding _worldSessionLock
    void LogOpcodeText(OpcodeClient opcode, std::unique_lock<std::mutex> const& guard) const;

    /// sends and logs network.opcode without accessing WorldSession
    void SendPacketAndLogOpcode(WorldPacket const& packet);
    void HandleSendAuthSession();
    void HandleAuthSession(WorldPacket& recvPacket);
    void HandleAuthSessionCallback(std::shared_ptr<ClientAuthSession> authSession, PreparedQueryResult result);
    void LoadSessionPermissionsCallback(PreparedQueryResult result);
    void SendAuthResponseError(uint8 code);

    bool HandlePing(WorldPacket& recvPacket);

    std::array<uint8, 4> _authSeed;
    AuthCrypt _authCrypt;

    TimePoint _LastPingTime;
    uint32 _OverSpeedPings;

    std::mutex _worldSessionLock;
    WorldSession* _worldSession;
    bool _authed;

    MessageBuffer _headerBuffer;
    MessageBuffer _packetBuffer;
    MPSCQueue<EncryptableAndCompressiblePacket, &EncryptableAndCompressiblePacket::SocketQueueLink> _bufferQueue;
    std::atomic<std::size_t> _bufferQueueBytes{0};
    std::size_t _sendBufferSize;
    uint32 _maxRecvQueuePackets;
    std::size_t _maxRecvQueueBytes;
    std::size_t _maxSendQueueBytes;
    std::atomic<bool> _sendQueueLimitLogged{false};

    QueryCallbackProcessor _queryProcessor;
    std::string _ipCountry;

    bool _loggingPackets;
};

#endif
