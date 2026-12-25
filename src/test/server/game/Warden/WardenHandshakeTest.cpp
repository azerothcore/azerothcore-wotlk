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

#include "ARC4.h"
#include "AuthDefines.h"
#include "CryptoConstants.h"
#include "CryptoHash.h"
#include "DatabaseEnv.h"
#include "gmock/gmock.h"
#include "gtest/gtest.h"
#include "IoContext.h"
#include "Opcodes.h"
#include "ScriptDefines/ServerScript.h"
#include "ScriptDefines/SessionScript.h"
#include "ScriptMgr.h"
#include "SessionKeyGenerator.h"
#include "StringFormat.h"
#include "Warden.h"
#include "WardenCheckMgr.h"
#include "WorldMock.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "WorldSocket.h"
#include <algorithm>
#include <array>
#include <boost/asio/ip/address_v4.hpp>
#include <boost/asio/ip/tcp.hpp>
#include <memory>
#include <openssl/provider.h>
#include <string>
#include <vector>

namespace
{
using ::testing::_;
using ::testing::NiceMock;
using ::testing::Return;
using ::testing::ReturnRef;

constexpr std::array<uint8, Acore::Crypto::Constants::SHA1_DIGEST_LENGTH_BYTES> ValidWinClientKeySeedHash =
{
    0x56, 0x8C, 0x05, 0x4C, 0x78, 0x1A, 0x97, 0x2A, 0x60, 0x37,
    0xA2, 0x29, 0x0C, 0x22, 0xB5, 0x25, 0x71, 0xA0, 0x6F, 0x4E
};

constexpr std::array<uint8, 16> WinClientKeySeed =
{
    0x7F, 0x96, 0xEE, 0xFD, 0xA5, 0xB6, 0x3D, 0x20, 0xA4, 0xDF, 0x8E, 0x00, 0xCB, 0xF4, 0x83, 0x04
};

constexpr std::array<uint8, 16> WinServerKeySeed =
{
    0xC2, 0xB7, 0xAD, 0xED, 0xFC, 0xCC, 0xA9, 0xC2, 0xBF, 0xB3, 0xF8, 0x56, 0x02, 0xBA, 0x80, 0x9B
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

    bool IsLoaded() const { return _legacy != nullptr; }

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
};

class WardenPacketCapture : public ServerScript
{
public:
    WardenPacketCapture() : ServerScript("WardenPacketCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (session != Session)
            return;

        std::vector<uint8> payload;
        if (!packet.empty())
            payload.assign(packet.contents(), packet.contents() + packet.size());

        Sent.emplace_back(packet.GetOpcode(), std::move(payload));
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new WardenPacketCapture();
    }

    inline static WardenPacketCapture* Instance = nullptr;
    inline static WorldSession* Session = nullptr;
    inline static std::vector<std::pair<uint16, std::vector<uint8>>> Sent;
};

class WardenClientCrypto
{
public:
    explicit WardenClientCrypto(SessionKey const& key)
    {
        SessionKeyGenerator<Acore::Crypto::SHA1> wk(key);
        std::array<uint8, 16> clientKey{};
        std::array<uint8, 16> serverKey{};
        wk.Generate(clientKey.data(), clientKey.size());
        wk.Generate(serverKey.data(), serverKey.size());
        _sendCrypto.Init(clientKey);
        _recvCrypto.Init(serverKey);
    }

    void SwitchToModuleKeys()
    {
        _sendCrypto.Init(WinClientKeySeed);
        _recvCrypto.Init(WinServerKeySeed);
    }

    WorldPacket MakeClientPacket(std::vector<uint8> plaintext)
    {
        _sendCrypto.UpdateData(plaintext.data(), plaintext.size());
        WorldPacket pkt(CMSG_WARDEN_DATA, plaintext.size());
        if (!plaintext.empty())
            pkt.append(plaintext.data(), plaintext.size());

        return pkt;
    }

    std::vector<uint8> DecryptServerPayload(std::vector<uint8> payload)
    {
        if (!payload.empty())
            _recvCrypto.UpdateData(payload.data(), payload.size());

        return payload;
    }

private:
    Acore::Crypto::ARC4 _sendCrypto;
    Acore::Crypto::ARC4 _recvCrypto;
};

// Wraps check results (timing result, client ticks, then one result per check) in a WARDEN_CMSG_CHEAT_CHECKS_RESULT.
std::vector<uint8> MakeCheckReply(ByteBuffer const& payload)
{
    uint32 const checksum = Warden::BuildChecksum(payload.contents(), static_cast<uint32>(payload.size()));

    ByteBuffer body;
    body << uint8(WARDEN_CMSG_CHEAT_CHECKS_RESULT);
    body << uint16(payload.size());
    body << uint32(checksum);
    body.append(payload);

    return std::vector<uint8>(body.contents(), body.contents() + body.size());
}

std::vector<uint8> MakeValidTimingOnlyCheckReply()
{
    // Timing-only payload: result = 1 (pass), clientTicks = 1000.
    ByteBuffer payload;
    payload << uint8(1) << uint32(1000);
    return MakeCheckReply(payload);
}

void DrainQueuedLoginOperations()
{
    while (SQLOperation* op = LoginDatabase.PopQueuedOperationForTest())
        delete op;
}

class WardenHandshakeTest : public ::testing::Test
{
protected:
    static void SetUpTestSuite()
    {
        if (!opcodeTable[CMSG_WARDEN_DATA])
            opcodeTable.Initialize();

        ScriptRegistry<ServerScript>::InitEnabledHooksIfNeeded(SERVERHOOK_END);
        ScriptRegistry<SessionScript>::InitEnabledHooksIfNeeded(SESSIONHOOK_END);
    }

    void SetUp() override
    {
        _osslGuard = std::make_unique<OpenSSLLegacyProviderGuard>();
        if (!_osslGuard->IsLoaded())
            GTEST_SKIP() << "OpenSSL legacy provider unavailable";

        WardenPacketCapture::EnsureRegistered();

        _originalWorld = sWorld.release();
        World = new NiceMock<WorldMock>();
        sWorld.reset(World);

        static std::string emptyString;
        ON_CALL(*World, GetDataPath()).WillByDefault(ReturnRef(emptyString));
        ON_CALL(*World, GetRealmName()).WillByDefault(ReturnRef(emptyString));
        ON_CALL(*World, GetDefaultDbcLocale()).WillByDefault(Return(LOCALE_enUS));
        ON_CALL(*World, GetAvailableDbcLocale(_)).WillByDefault(Return(LOCALE_enUS));
        ON_CALL(*World, getRate(_)).WillByDefault(Return(1.0f));
        ON_CALL(*World, getBoolConfig(_)).WillByDefault(Return(false));
        ON_CALL(*World, getIntConfig(_)).WillByDefault(Return(0));
        ON_CALL(*World, getIntConfig(CONFIG_SOCKET_TIMEOUTTIME)).WillByDefault(Return(60000));
        ON_CALL(*World, getIntConfig(CONFIG_WARDEN_CLIENT_RESPONSE_DELAY)).WillByDefault(Return(60));
        ON_CALL(*World, getIntConfig(CONFIG_WARDEN_CLIENT_CHECK_HOLDOFF)).WillByDefault(Return(30));
        ON_CALL(*World, getIntConfig(CONFIG_WARDEN_CLIENT_FAIL_ACTION)).WillByDefault(Return(WARDEN_ACTION_LOG));
        ON_CALL(*World, getFloatConfig(_)).WillByDefault(Return(0.0f));
        ON_CALL(*World, GetPlayerSecurityLimit()).WillByDefault(Return(SEC_PLAYER));

        SessionKeyBytes.fill(0x5A);
        Crypto = std::make_unique<WardenClientCrypto>(SessionKeyBytes);

        Session = std::make_unique<WorldSession>(1, "wardentest", 0, nullptr, SEC_PLAYER,
            EXPANSION_WRATH_OF_THE_LICH_KING, 0, LOCALE_enUS, 0, false, false, 0);
        WardenPacketCapture::Session = Session.get();
        WardenPacketCapture::Sent.clear();

        Session->InitWarden(SessionKeyBytes, "Win");
        ASSERT_NE(Session->GetWarden(), nullptr);

        // Decrypt the initial WARDEN_SMSG_MODULE_USE so the client RC4 receive stream stays aligned.
        ASSERT_EQ(WardenPacketCapture::Sent.size(), 1u);
        ASSERT_EQ(WardenPacketCapture::Sent[0].first, SMSG_WARDEN_DATA);
        std::vector<uint8> moduleUse = Crypto->DecryptServerPayload(WardenPacketCapture::Sent[0].second);
        ASSERT_FALSE(moduleUse.empty());
        ASSERT_EQ(moduleUse[0], WARDEN_SMSG_MODULE_USE);
        WardenPacketCapture::Sent.clear();
    }

    void TearDown() override
    {
        WardenPacketCapture::Session = nullptr;
        WardenPacketCapture::Sent.clear();
        Session.reset();
        Crypto.reset();
        DrainQueuedLoginOperations();

        if (World)
        {
            IWorld* currentWorld = sWorld.release();
            delete currentWorld;
            World = nullptr;
            sWorld.reset(_originalWorld);
            _originalWorld = nullptr;
        }

        _osslGuard.reset();
    }

    std::vector<uint8> MakeValidHashReply() const
    {
        std::vector<uint8> body;
        body.reserve(1 + ValidWinClientKeySeedHash.size());
        body.push_back(WARDEN_CMSG_HASH_RESULT);
        body.insert(body.end(), ValidWinClientKeySeedHash.begin(), ValidWinClientKeySeedHash.end());
        return body;
    }

    void CompleteWarmCacheHandshake()
    {
        WorldPacket moduleOk = Crypto->MakeClientPacket({ WARDEN_CMSG_MODULE_OK });
        Session->HandleWardenDataOpcode(moduleOk);
        ASSERT_EQ(WardenPacketCapture::Sent.size(), 1u);
        std::vector<uint8> hashReq = Crypto->DecryptServerPayload(WardenPacketCapture::Sent[0].second);
        ASSERT_FALSE(hashReq.empty());
        ASSERT_EQ(hashReq[0], WARDEN_SMSG_HASH_REQUEST);
        WardenPacketCapture::Sent.clear();

        WorldPacket hashReply = Crypto->MakeClientPacket(MakeValidHashReply());
        Session->HandleWardenDataOpcode(hashReply);
        ASSERT_TRUE(Session->GetWarden()->IsInitialized());
        Crypto->SwitchToModuleKeys();
        ASSERT_EQ(WardenPacketCapture::Sent.size(), 1u);
        std::vector<uint8> initMod = Crypto->DecryptServerPayload(WardenPacketCapture::Sent[0].second);
        ASSERT_FALSE(initMod.empty());
        ASSERT_EQ(initMod[0], WARDEN_SMSG_MODULE_INITIALIZE);
        WardenPacketCapture::Sent.clear();
    }

    NiceMock<WorldMock>* World = nullptr;
    SessionKey SessionKeyBytes{};
    std::unique_ptr<WardenClientCrypto> Crypto;
    std::unique_ptr<WorldSession> Session;

private:
    std::unique_ptr<OpenSSLLegacyProviderGuard> _osslGuard;
    IWorld* _originalWorld = nullptr;
};
}

// cppcheck-suppress syntaxError
TEST_F(WardenHandshakeTest, QueuedSessionProcessesWardenDataWhileBlockingOtherAuthedOpcodes)
{
    LoopbackPair pair;
    auto sock = std::make_shared<WorldSocket>(std::move(pair.ServerSocket));
    auto queuedSession = std::make_unique<WorldSession>(2, "queuedwarden", 0, sock, SEC_PLAYER,
        EXPANSION_WRATH_OF_THE_LICH_KING, 0, LOCALE_enUS, 0, false, false, 0);

    WardenClientCrypto queuedCrypto(SessionKeyBytes);
    WardenPacketCapture::Session = queuedSession.get();
    WardenPacketCapture::Sent.clear();

    queuedSession->InitWarden(SessionKeyBytes, "Win");
    ASSERT_NE(queuedSession->GetWarden(), nullptr);
    ASSERT_EQ(WardenPacketCapture::Sent.size(), 1u);
    (void)queuedCrypto.DecryptServerPayload(WardenPacketCapture::Sent[0].second);
    WardenPacketCapture::Sent.clear();

    queuedSession->SetInQueue(true);

    // Enqueue both a Warden handshake packet and another STATUS_AUTHED opcode while queued.
    auto* realmSplit = new WorldPacket(CMSG_REALM_SPLIT, 4);
    *realmSplit << uint32(0xFFFFFFFF);
    queuedSession->QueuePacket(realmSplit);

    WorldPacket moduleOk = queuedCrypto.MakeClientPacket({ WARDEN_CMSG_MODULE_OK });
    queuedSession->QueuePacket(new WorldPacket(std::move(moduleOk)));

    WorldSessionFilter updater(queuedSession.get());
    ASSERT_TRUE(queuedSession->Update(100, updater));

    // Only Warden data should have been processed while queued; CMSG_REALM_SPLIT must stay blocked.
    ASSERT_EQ(WardenPacketCapture::Sent.size(), 1u);
    EXPECT_EQ(WardenPacketCapture::Sent[0].first, SMSG_WARDEN_DATA);
    std::vector<uint8> hashReq = queuedCrypto.DecryptServerPayload(WardenPacketCapture::Sent[0].second);
    ASSERT_FALSE(hashReq.empty());
    EXPECT_EQ(hashReq[0], WARDEN_SMSG_HASH_REQUEST);
    WardenPacketCapture::Sent.clear();

    // Finish the handshake while still queued.
    WorldPacket hashReply = queuedCrypto.MakeClientPacket(MakeValidHashReply());
    queuedSession->QueuePacket(new WorldPacket(std::move(hashReply)));

    ASSERT_TRUE(queuedSession->Update(100, updater));
    EXPECT_TRUE(queuedSession->GetWarden()->IsInitialized());
    ASSERT_EQ(WardenPacketCapture::Sent.size(), 1u);
    EXPECT_EQ(WardenPacketCapture::Sent[0].first, SMSG_WARDEN_DATA);

    WardenPacketCapture::Session = Session.get();
    queuedSession.reset();
    DrainQueuedLoginOperations();
}

TEST_F(WardenHandshakeTest, HandshakeTimeoutKicksAfterClientResponseDelay)
{
    Warden* warden = Session->GetWarden();
    ASSERT_FALSE(warden->IsInitialized());
    ASSERT_FALSE(Session->IsKicked());

    warden->Update(30000);
    EXPECT_FALSE(Session->IsKicked());

    warden->Update(30000);
    EXPECT_FALSE(Session->IsKicked());

    warden->Update(1);
    EXPECT_TRUE(Session->IsKicked());
}

TEST_F(WardenHandshakeTest, HandshakeTimeoutDisabledWhenDelayZero)
{
    ON_CALL(*World, getIntConfig(CONFIG_WARDEN_CLIENT_RESPONSE_DELAY)).WillByDefault(Return(0));

    Session->GetWarden()->Update(1200000);
    EXPECT_FALSE(Session->IsKicked());
}

TEST_F(WardenHandshakeTest, HandshakeTimeoutDoesNotCountWhileQueued)
{
    Warden* warden = Session->GetWarden();
    Session->SetInQueue(true);

    warden->Update(120000);
    EXPECT_FALSE(Session->IsKicked());

    Session->SetInQueue(false);
    warden->Update(60000);
    EXPECT_FALSE(Session->IsKicked());

    warden->Update(1);
    EXPECT_TRUE(Session->IsKicked());
}

TEST_F(WardenHandshakeTest, CompletedHandshakeResetsResponseTimerAndDoesNotTimeout)
{
    Warden* warden = Session->GetWarden();
    warden->Update(55000);
    ASSERT_FALSE(Session->IsKicked());

    CompleteWarmCacheHandshake();

    // Advance past the initial 10s check timer so RequestChecks() runs, then wait 50s + 1ms (< 60s).
    // The follow-up tick checks _clientResponseTimer > 60000, which would kick if the 55s handshake
    // elapsed time had not been cleared on completion.
    warden->Update(10000);
    EXPECT_FALSE(Session->IsKicked());
    warden->Update(50000);
    EXPECT_FALSE(Session->IsKicked());
    warden->Update(1);
    EXPECT_FALSE(Session->IsKicked());
}

TEST_F(WardenHandshakeTest, BadHashSkipsInitializeAndEventuallyTimesOut)
{
    WorldPacket moduleOk = Crypto->MakeClientPacket({ WARDEN_CMSG_MODULE_OK });
    Session->HandleWardenDataOpcode(moduleOk);
    ASSERT_EQ(WardenPacketCapture::Sent.size(), 1u);
    (void)Crypto->DecryptServerPayload(WardenPacketCapture::Sent[0].second);
    WardenPacketCapture::Sent.clear();

    std::vector<uint8> badHash(1 + Acore::Crypto::Constants::SHA1_DIGEST_LENGTH_BYTES, 0x00);
    badHash[0] = WARDEN_CMSG_HASH_RESULT;
    WorldPacket hashReply = Crypto->MakeClientPacket(badHash);
    Session->HandleWardenDataOpcode(hashReply);

    EXPECT_FALSE(Session->GetWarden()->IsInitialized());
    EXPECT_TRUE(WardenPacketCapture::Sent.empty());
    EXPECT_FALSE(Session->IsKicked());

    // A second HASH_RESULT (even with the valid hash) must be ignored.
    WorldPacket validRetry = Crypto->MakeClientPacket(MakeValidHashReply());
    Session->HandleWardenDataOpcode(validRetry);
    EXPECT_FALSE(Session->GetWarden()->IsInitialized());
    EXPECT_TRUE(WardenPacketCapture::Sent.empty());

    // With default log-only fail action, the handshake timeout still disconnects the session.
    Session->GetWarden()->Update(60001);
    EXPECT_TRUE(Session->IsKicked());
}

TEST_F(WardenHandshakeTest, ColdCacheTransferSucceedsAndOutOfStateOpcodesAreDropped)
{
    // Cold cache: first MODULE_MISSING transfers the module once.
    WorldPacket missing1 = Crypto->MakeClientPacket({ WARDEN_CMSG_MODULE_MISSING });
    Session->HandleWardenDataOpcode(missing1);
    ASSERT_GT(WardenPacketCapture::Sent.size(), 1u);
    for (auto const& [opcode, payload] : WardenPacketCapture::Sent)
    {
        EXPECT_EQ(opcode, SMSG_WARDEN_DATA);
        std::vector<uint8> dec = Crypto->DecryptServerPayload(payload);
        ASSERT_FALSE(dec.empty());
        EXPECT_EQ(dec[0], WARDEN_SMSG_MODULE_CACHE);
    }
    WardenPacketCapture::Sent.clear();

    // Repeated MODULE_MISSING while transferring must not resend the module.
    WorldPacket missing2 = Crypto->MakeClientPacket({ WARDEN_CMSG_MODULE_MISSING });
    Session->HandleWardenDataOpcode(missing2);
    EXPECT_TRUE(WardenPacketCapture::Sent.empty());

    // HASH_RESULT before MODULE_OK must be ignored.
    WorldPacket earlyHash = Crypto->MakeClientPacket(MakeValidHashReply());
    Session->HandleWardenDataOpcode(earlyHash);
    EXPECT_FALSE(Session->GetWarden()->IsInitialized());
    EXPECT_TRUE(WardenPacketCapture::Sent.empty());

    // MODULE_OK advances to hash request.
    WorldPacket moduleOk = Crypto->MakeClientPacket({ WARDEN_CMSG_MODULE_OK });
    Session->HandleWardenDataOpcode(moduleOk);
    ASSERT_EQ(WardenPacketCapture::Sent.size(), 1u);
    std::vector<uint8> hashReq = Crypto->DecryptServerPayload(WardenPacketCapture::Sent[0].second);
    ASSERT_FALSE(hashReq.empty());
    EXPECT_EQ(hashReq[0], WARDEN_SMSG_HASH_REQUEST);
    WardenPacketCapture::Sent.clear();

    // MODULE_MISSING and duplicate MODULE_OK while waiting for hash must be ignored.
    WorldPacket missingWaitHash = Crypto->MakeClientPacket({ WARDEN_CMSG_MODULE_MISSING });
    Session->HandleWardenDataOpcode(missingWaitHash);
    WorldPacket okWaitHash = Crypto->MakeClientPacket({ WARDEN_CMSG_MODULE_OK });
    Session->HandleWardenDataOpcode(okWaitHash);
    EXPECT_TRUE(WardenPacketCapture::Sent.empty());

    // Valid HASH_RESULT completes handshake and sends MODULE_INITIALIZE.
    WorldPacket hashReply = Crypto->MakeClientPacket(MakeValidHashReply());
    Session->HandleWardenDataOpcode(hashReply);
    EXPECT_TRUE(Session->GetWarden()->IsInitialized());
    Crypto->SwitchToModuleKeys();
    ASSERT_EQ(WardenPacketCapture::Sent.size(), 1u);
    std::vector<uint8> initMod = Crypto->DecryptServerPayload(WardenPacketCapture::Sent[0].second);
    ASSERT_FALSE(initMod.empty());
    EXPECT_EQ(initMod[0], WARDEN_SMSG_MODULE_INITIALIZE);
    WardenPacketCapture::Sent.clear();

    // After Ready, handshake opcodes must trigger no resends.
    WorldPacket lateMissing = Crypto->MakeClientPacket({ WARDEN_CMSG_MODULE_MISSING });
    Session->HandleWardenDataOpcode(lateMissing);
    WorldPacket lateOk = Crypto->MakeClientPacket({ WARDEN_CMSG_MODULE_OK });
    Session->HandleWardenDataOpcode(lateOk);
    WorldPacket lateHash = Crypto->MakeClientPacket(MakeValidHashReply());
    Session->HandleWardenDataOpcode(lateHash);
    EXPECT_TRUE(WardenPacketCapture::Sent.empty());
}

TEST_F(WardenHandshakeTest, ShortHashResultIsRejectedWithoutOverreadOrInitialize)
{
    WorldPacket moduleOk = Crypto->MakeClientPacket({ WARDEN_CMSG_MODULE_OK });
    Session->HandleWardenDataOpcode(moduleOk);
    WardenPacketCapture::Sent.clear();

    // 1-byte HASH_RESULT (opcode only, no 20-byte digest).
    WorldPacket shortHash = Crypto->MakeClientPacket({ WARDEN_CMSG_HASH_RESULT });
    Session->HandleWardenDataOpcode(shortHash);

    EXPECT_FALSE(Session->GetWarden()->IsInitialized());
    EXPECT_TRUE(WardenPacketCapture::Sent.empty());

    // A subsequent valid HASH_RESULT must also be rejected (HASH_RESULT accepted at most once).
    WorldPacket validRetry = Crypto->MakeClientPacket(MakeValidHashReply());
    Session->HandleWardenDataOpcode(validRetry);

    EXPECT_FALSE(Session->GetWarden()->IsInitialized());
    EXPECT_TRUE(WardenPacketCapture::Sent.empty());
}

TEST_F(WardenHandshakeTest, TwentyByteHashResultBoundaryIsRejected)
{
    WorldPacket moduleOk = Crypto->MakeClientPacket({ WARDEN_CMSG_MODULE_OK });
    Session->HandleWardenDataOpcode(moduleOk);
    WardenPacketCapture::Sent.clear();

    // 20-byte packet (opcode + 19 hash bytes, 1 byte short of the required 1 + 20 bytes).
    std::vector<uint8> truncated = MakeValidHashReply();
    truncated.pop_back();
    ASSERT_EQ(truncated.size(), Acore::Crypto::Constants::SHA1_DIGEST_LENGTH_BYTES);

    WorldPacket truncatedHash = Crypto->MakeClientPacket(truncated);
    Session->HandleWardenDataOpcode(truncatedHash);

    EXPECT_FALSE(Session->GetWarden()->IsInitialized());
    EXPECT_TRUE(WardenPacketCapture::Sent.empty());
}

TEST_F(WardenHandshakeTest, HashResultBeforeModuleOkIsDropped)
{
    WorldPacket earlyHash = Crypto->MakeClientPacket(MakeValidHashReply());
    Session->HandleWardenDataOpcode(earlyHash);

    EXPECT_FALSE(Session->GetWarden()->IsInitialized());
    EXPECT_TRUE(WardenPacketCapture::Sent.empty());
}

TEST_F(WardenHandshakeTest, CheatChecksResultDroppedWhenNotReadyOrNoRequestPending)
{
    ON_CALL(*World, getIntConfig(CONFIG_WARDEN_CLIENT_FAIL_ACTION)).WillByDefault(Return(WARDEN_ACTION_KICK));

    // Malformed check result (length=1, checksum=0, 0 trailing bytes -> would trigger penalty if handled).
    std::vector<uint8> malformedResult = { WARDEN_CMSG_CHEAT_CHECKS_RESULT, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00 };

    // Before handshake completes: must be dropped, no kick.
    WorldPacket preReady = Crypto->MakeClientPacket(malformedResult);
    Session->HandleWardenDataOpcode(preReady);
    EXPECT_FALSE(Session->IsKicked());

    // Complete handshake, but no check request has been sent yet (_dataSent == false): must be dropped.
    CompleteWarmCacheHandshake();
    WorldPacket unsolicited = Crypto->MakeClientPacket(malformedResult);
    Session->HandleWardenDataOpcode(unsolicited);
    EXPECT_FALSE(Session->IsKicked());
}

TEST_F(WardenHandshakeTest, InterruptedForceChecksReplyKeepsDataSentAndClearsAfterSecondReply)
{
    ON_CALL(*World, getIntConfig(CONFIG_WARDEN_CLIENT_FAIL_ACTION)).WillByDefault(Return(WARDEN_ACTION_KICK));
    CompleteWarmCacheHandshake();

    Warden* warden = Session->GetWarden();
    warden->RequestChecks();
    warden->ForceChecks();

    // Reply 1 (interrupted) fails size check and returns early: must not penalize, must decrement
    // _interruptCounter, and must leave _dataSent true for Reply 2.
    std::vector<uint8> malformedResult = { WARDEN_CMSG_CHEAT_CHECKS_RESULT, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00 };
    WorldPacket interruptedReply = Crypto->MakeClientPacket(malformedResult);
    Session->HandleWardenDataOpcode(interruptedReply);
    EXPECT_FALSE(Session->IsKicked());

    // Reply 2 (valid timing-only response for the forced request) must be accepted and clear _dataSent.
    WorldPacket forcedReply = Crypto->MakeClientPacket(MakeValidTimingOnlyCheckReply());
    Session->HandleWardenDataOpcode(forcedReply);
    EXPECT_FALSE(Session->IsKicked());

    // An unsolicited Reply 3 after _dataSent cleared must be dropped (not penalized).
    WorldPacket unsolicited = Crypto->MakeClientPacket(malformedResult);
    Session->HandleWardenDataOpcode(unsolicited);
    EXPECT_FALSE(Session->IsKicked());

    // _dataSent is false, so advancing past the 30s hold-off sends the next check request rather than timing out.
    WardenPacketCapture::Sent.clear();
    warden->Update(30000);
    EXPECT_FALSE(Session->IsKicked());
    EXPECT_EQ(WardenPacketCapture::Sent.size(), 1u);
}

namespace
{
// Registers checks in sWardenCheckMgr for one test and removes them afterwards.
class WardenTestChecks
{
public:
    WardenTestChecks() = default;
    ~WardenTestChecks() { sWardenCheckMgr->ClearChecksForTest(); }

    WardenTestChecks(WardenTestChecks const&) = delete;
    WardenTestChecks& operator=(WardenTestChecks const&) = delete;

    static void Add(uint16 id, uint8 type, std::string const& str)
    {
        WardenCheck check{};
        check.Type = type;
        check.CheckId = id;
        check.Data.SetHexStr("BDFEE5DCDD37FC5B2A1B3E42FBE5F7997CFED35E86062EB6");
        check.Address = 28920;
        check.Length = 23;
        check.Str = str;
        // As LoadWardenChecks() does for rows without an override
        check.Action = sWorld->getIntConfig(CONFIG_WARDEN_CLIENT_FAIL_ACTION);

        WardenCheckTypes pool = WARDEN_CHECK_OTHER_TYPE;
        if (type == LUA_EVAL_CHECK)
        {
            std::string const idStr = Acore::StringFormat("{:04}", id);
            std::copy(idStr.begin(), idStr.end(), check.IdStr.begin());
            pool = WARDEN_CHECK_LUA_TYPE;
        }

        sWardenCheckMgr->AddCheckForTest(check, pool);
    }
};

// Sends one WARDEN_SMSG_CHEAT_CHECKS_REQUEST and returns it decrypted (empty when nothing or more was sent).
std::vector<uint8> RequestChecksAndDecrypt(Warden* warden, WardenClientCrypto& crypto)
{
    std::vector<uint8> request;
    WardenPacketCapture::Sent.clear();
    warden->RequestChecks();
    if (WardenPacketCapture::Sent.size() == 1)
        request = crypto.DecryptServerPayload(WardenPacketCapture::Sent[0].second);

    return request;
}

// Reads the check types of a decrypted check request holding only Lua, PAGE_CHECK_A/B and DRIVER_CHECK entries, in
// order. False when the request holds anything else or does not end where its last check does.
bool ReadCheckTypes(std::vector<uint8> const& request, std::vector<uint8>& types)
{
    types.clear();
    if (request.size() < 4 || request[0] != WARDEN_SMSG_CHEAT_CHECKS_REQUEST)
        return false;

    std::size_t pos = 1;
    while (pos < request.size() && request[pos] != 0)
        pos += 1 + request[pos];

    uint8 const xorByte = request.back();
    ++pos;
    if (pos >= request.size() || uint8(request[pos] ^ xorByte) != TIMING_CHECK)
        return false;

    ++pos;
    while (pos < request.size() - 1)
    {
        uint8 const type = request[pos] ^ xorByte;
        if (type == LUA_EVAL_CHECK)
            pos += 1 + 1;
        else if (type == PAGE_CHECK_A || type == PAGE_CHECK_B)
            pos += 1 + 24 + 4 + 1;
        else if (type == DRIVER_CHECK)
            pos += 1 + 24 + 1;
        else
            return false;

        types.push_back(type);
    }

    return pos == request.size() - 1;
}
}

TEST_F(WardenHandshakeTest, CheatChecksRequestStaysWithinClientReadLimit)
{
    // One cycle of 18 page checks (30 bytes each) and 6 driver checks (26 bytes plus an 11-byte name) is 766 bytes;
    // the client's module reads at most 512.
    ON_CALL(*World, getIntConfig(CONFIG_WARDEN_NUM_OTHER_CHECKS)).WillByDefault(Return(24));
    WardenTestChecks checks;
    for (uint16 id = 1; id <= 24; ++id)
    {
        if (id <= 9)
            checks.Add(id, PAGE_CHECK_A, "");
        else if (id <= 18)
            checks.Add(id, PAGE_CHECK_B, "");
        else
            checks.Add(id, DRIVER_CHECK, "WPESPY.DLL");
    }

    CompleteWarmCacheHandshake();
    Warden* warden = Session->GetWarden();

    // The checks that don't fit are sent with the next request.
    std::size_t sentChecks = 0;
    for (uint8 i = 0; i < 2; ++i)
    {
        std::vector<uint8> const request = RequestChecksAndDecrypt(warden, *Crypto);
        EXPECT_LE(request.size(), 512u);

        std::vector<uint8> types;
        ASSERT_TRUE(ReadCheckTypes(request, types));
        sentChecks += types.size();
    }

    EXPECT_EQ(sentChecks, 24u);
}

TEST_F(WardenHandshakeTest, PendingCheckIsNotDeferredAgainByNewLuaChecks)
{
    // Two 150-character Lua checks take 484 bytes, so a page check (30 bytes) never fits next to both of them.
    ON_CALL(*World, getIntConfig(CONFIG_WARDEN_NUM_LUA_CHECKS)).WillByDefault(Return(2));
    ON_CALL(*World, getIntConfig(CONFIG_WARDEN_NUM_OTHER_CHECKS)).WillByDefault(Return(1));
    WardenTestChecks checks;
    checks.Add(1, LUA_EVAL_CHECK, std::string(150, 'a'));
    checks.Add(2, LUA_EVAL_CHECK, std::string(150, 'b'));
    checks.Add(3, PAGE_CHECK_A, "");

    CompleteWarmCacheHandshake();
    Warden* warden = Session->GetWarden();

    // The first request has both Lua checks and leaves the page check for the next one.
    std::vector<uint8> types;
    std::vector<uint8> request = RequestChecksAndDecrypt(warden, *Crypto);
    EXPECT_LE(request.size(), 512u);
    ASSERT_TRUE(ReadCheckTypes(request, types));
    EXPECT_EQ(types, std::vector<uint8>({ LUA_EVAL_CHECK, LUA_EVAL_CHECK }));

    // The next request sends the page check, with only the Lua check that still fits.
    request = RequestChecksAndDecrypt(warden, *Crypto);
    EXPECT_LE(request.size(), 512u);
    ASSERT_TRUE(ReadCheckTypes(request, types));
    EXPECT_EQ(types, std::vector<uint8>({ LUA_EVAL_CHECK, PAGE_CHECK_A }));
}

TEST_F(WardenHandshakeTest, FailedTimingCheckStillJudgesTheOtherResults)
{
    ON_CALL(*World, getIntConfig(CONFIG_WARDEN_CLIENT_FAIL_ACTION)).WillByDefault(Return(WARDEN_ACTION_KICK));
    ON_CALL(*World, getIntConfig(CONFIG_WARDEN_NUM_OTHER_CHECKS)).WillByDefault(Return(1));
    WardenTestChecks checks;
    checks.Add(1, PAGE_CHECK_A, "");

    CompleteWarmCacheHandshake();
    std::vector<uint8> types;
    ASSERT_TRUE(ReadCheckTypes(RequestChecksAndDecrypt(Session->GetWarden(), *Crypto), types));
    ASSERT_EQ(types, std::vector<uint8>({ PAGE_CHECK_A }));

    // Timing result 0 and the client ticks, then a page check result other than 0xE9 (failed).
    ByteBuffer payload;
    payload << uint8(0) << uint32(1000) << uint8(0);
    WorldPacket reply = Crypto->MakeClientPacket(MakeCheckReply(payload));
    Session->HandleWardenDataOpcode(reply);

    EXPECT_TRUE(Session->IsKicked());
}

TEST_F(WardenHandshakeTest, FailedTimingCheckWaitsForHoldOffBeforeNextRequest)
{
    CompleteWarmCacheHandshake();
    Warden* warden = Session->GetWarden();
    ASSERT_FALSE(RequestChecksAndDecrypt(warden, *Crypto).empty());
    ASSERT_TRUE(warden->IsCheckInProgress());

    // Timing result 0 and the client ticks, no other checks.
    ByteBuffer payload;
    payload << uint8(0) << uint32(1000);
    WorldPacket reply = Crypto->MakeClientPacket(MakeCheckReply(payload));
    Session->HandleWardenDataOpcode(reply);

    EXPECT_FALSE(warden->IsCheckInProgress());
    EXPECT_FALSE(Session->IsKicked());

    // The next request waits for Warden.ClientCheckHoldOff (30 s here).
    WardenPacketCapture::Sent.clear();
    warden->Update(29999);
    EXPECT_TRUE(WardenPacketCapture::Sent.empty());
    warden->Update(1);
    EXPECT_EQ(WardenPacketCapture::Sent.size(), 1u);
}

TEST_F(WardenHandshakeTest, LongestLuaCheckFitsItsLengthByte)
{
    ON_CALL(*World, getIntConfig(CONFIG_WARDEN_NUM_LUA_CHECKS)).WillByDefault(Return(1));
    WardenTestChecks checks;
    checks.Add(1, LUA_EVAL_CHECK, std::string(WARDEN_MAX_LUA_CHECK_LENGTH, 'a'));

    CompleteWarmCacheHandshake();
    std::vector<uint8> const request = RequestChecksAndDecrypt(Session->GetWarden(), *Crypto);
    ASSERT_GT(request.size(), 2u);

    // The string table's only entry, with its length byte: prefix 39, check, midfix 34, id 4 and postfix 12 bytes.
    std::size_t const luaLength = 39 + WARDEN_MAX_LUA_CHECK_LENGTH + 34 + 4 + 12;
    EXPECT_LE(luaLength, 255u);
    EXPECT_EQ(std::size_t(request[1]), luaLength);

    std::vector<uint8> types;
    ASSERT_TRUE(ReadCheckTypes(request, types));
    EXPECT_EQ(types, std::vector<uint8>({ LUA_EVAL_CHECK }));
}
