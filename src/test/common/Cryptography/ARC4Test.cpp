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
#include "AuthCrypt.h"
#include "gtest/gtest.h"
#include <algorithm>
#include <array>
#include <cstddef>

namespace
{
    void VerifyKeystreamVector(uint8 const* key, std::size_t keyLen,
        std::array<uint8, 16> const& expectedOff0,
        std::array<uint8, 16> const& expectedOff1024)
    {
        Acore::Crypto::ARC4 rc4;
        rc4.Init(key, keyLen);

        std::array<uint8, 1040> buf{};
        rc4.UpdateData(buf);

        std::array<uint8, 16> off0{};
        std::array<uint8, 16> off1024{};
        for (std::size_t i = 0; i < 16; ++i)
        {
            off0[i] = buf[i];
            off1024[i] = buf[1024 + i];
        }

        EXPECT_EQ(off0, expectedOff0);
        EXPECT_EQ(off1024, expectedOff1024);
    }
}

TEST(ARC4Test, Rfc6229KeystreamVectors)
{
    std::array<uint8, 5> const key40 = { 0x01, 0x02, 0x03, 0x04, 0x05 };
    std::array<uint8, 16> const exp40Off0 = {
        0xb2, 0x39, 0x63, 0x05, 0xf0, 0x3d, 0xc0, 0x27,
        0xcc, 0xc3, 0x52, 0x4a, 0x0a, 0x11, 0x18, 0xa8
    };
    std::array<uint8, 16> const exp40Off1024 = {
        0x30, 0xab, 0xbc, 0xc7, 0xc2, 0x0b, 0x01, 0x60,
        0x9f, 0x23, 0xee, 0x2d, 0x5f, 0x6b, 0xb7, 0xdf
    };
    VerifyKeystreamVector(key40.data(), key40.size(), exp40Off0, exp40Off1024);

    std::array<uint8, 16> const key128 = {
        0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08,
        0x09, 0x0a, 0x0b, 0x0c, 0x0d, 0x0e, 0x0f, 0x10
    };
    std::array<uint8, 16> const exp128Off0 = {
        0x9a, 0xc7, 0xcc, 0x9a, 0x60, 0x9d, 0x1e, 0xf7,
        0xb2, 0x93, 0x28, 0x99, 0xcd, 0xe4, 0x1b, 0x97
    };
    std::array<uint8, 16> const exp128Off1024 = {
        0xbd, 0xf0, 0x32, 0x4e, 0x60, 0x83, 0xdc, 0xc6,
        0xd3, 0xce, 0xdd, 0x3c, 0xa8, 0xc5, 0x3c, 0x16
    };
    VerifyKeystreamVector(key128.data(), key128.size(), exp128Off0, exp128Off1024);

    std::array<uint8, 20> const key160 = {
        0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0a,
        0x0b, 0x0c, 0x0d, 0x0e, 0x0f, 0x10, 0x11, 0x12, 0x13, 0x14
    };
    std::array<uint8, 16> const exp160Off0 = {
        0xf6, 0x44, 0xd3, 0xaa, 0x1f, 0x24, 0x2c, 0x35,
        0xf5, 0x1b, 0x71, 0xd4, 0xfa, 0xf5, 0x53, 0x83
    };
    std::array<uint8, 16> const exp160Off1024 = {
        0xd0, 0xef, 0x0c, 0x6b, 0x23, 0xf1, 0x28, 0x21,
        0x9c, 0x35, 0x2c, 0x15, 0x88, 0x1d, 0x52, 0xc1
    };
    VerifyKeystreamVector(key160.data(), key160.size(), exp160Off0, exp160Off1024);

    std::array<uint8, 32> const key256 = {
        0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08,
        0x09, 0x0a, 0x0b, 0x0c, 0x0d, 0x0e, 0x0f, 0x10,
        0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18,
        0x19, 0x1a, 0x1b, 0x1c, 0x1d, 0x1e, 0x1f, 0x20
    };
    std::array<uint8, 16> const exp256Off0 = {
        0xea, 0xa6, 0xbd, 0x25, 0x88, 0x0b, 0xf9, 0x3d,
        0x3f, 0x5d, 0x1e, 0x4c, 0xa2, 0x61, 0x1d, 0x91
    };
    std::array<uint8, 16> const exp256Off1024 = {
        0x7f, 0xec, 0x5b, 0xfd, 0x9f, 0x9b, 0x89, 0xce,
        0x65, 0x48, 0x30, 0x90, 0x92, 0xd7, 0xe9, 0x58
    };
    VerifyKeystreamVector(key256.data(), key256.size(), exp256Off0, exp256Off1024);
}

TEST(ARC4Test, ChunkedStreamingAndRoundTrip)
{
    std::array<uint8, 20> const key = {
        0x10, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 0x88, 0x99, 0xaa,
        0xbb, 0xcc, 0xdd, 0xee, 0xff, 0x01, 0x23, 0x45, 0x67, 0x89
    };

    std::array<uint8, 64> plain{};
    for (std::size_t i = 0; i < plain.size(); ++i)
        plain[i] = static_cast<uint8>(i * 7 + 3);

    std::array<uint8, 64> oneshot = plain;
    Acore::Crypto::ARC4 encOneShot;
    encOneShot.Init(key);
    encOneShot.UpdateData(oneshot);

    // Stream in WoW header-sized (4-byte, 5-byte, 6-byte) and 0-byte chunks
    std::array<uint8, 64> chunked = plain;
    Acore::Crypto::ARC4 encChunked;
    encChunked.Init(key);
    encChunked.UpdateData(nullptr, 0);
    std::size_t pos = 0;
    std::array<std::size_t, 5> const sizes = { 4, 5, 6, 1, 7 };
    std::size_t step = 0;
    while (pos < chunked.size())
    {
        std::size_t const n = std::min(sizes[step % sizes.size()], chunked.size() - pos);
        encChunked.UpdateData(chunked.data() + pos, n);
        pos += n;
        ++step;
    }

    EXPECT_EQ(chunked, oneshot);

    // Re-init on same instance must reset state and decrypt back to plaintext
    encChunked.Init(key);
    encChunked.UpdateData(chunked);
    EXPECT_EQ(chunked, plain);

    // Re-init with a different key (as Warden does on module key switch) must match a fresh instance
    std::array<uint8, 16> const key2 = {
        0x7F, 0x96, 0xEE, 0xFD, 0xA5, 0xB6, 0x3D, 0x20,
        0xA4, 0xDF, 0x8E, 0x00, 0xCB, 0xF4, 0x83, 0x04
    };
    std::array<uint8, 32> reusedOut = {};
    std::array<uint8, 32> freshOut = {};
    encChunked.Init(key2);
    encChunked.UpdateData(reusedOut);
    Acore::Crypto::ARC4 fresh;
    fresh.Init(key2);
    fresh.UpdateData(freshOut);
    EXPECT_EQ(reusedOut, freshOut);
}

TEST(ARC4Test, AuthCryptDrop1024RoundTrip)
{
    SessionKey sessionKey{};
    for (std::size_t i = 0; i < sessionKey.size(); ++i)
        sessionKey[i] = static_cast<uint8>(0xA5 ^ i);

    AuthCrypt server;
    server.Init(sessionKey);
    ASSERT_TRUE(server.IsInitialized());

    AuthCrypt peer;
    peer.Init(sessionKey);

    // Pinned HMAC-SHA1 + ARC4-drop1024 outputs for both server-send and client-recv directions.
    std::array<uint8, 4> const sendPlain = { 0x00, 0x1A, 0xED, 0x01 };
    std::array<uint8, 4> const expectedSend = { 0x70, 0x6a, 0x62, 0x00 };
    std::array<uint8, 4> sendBuf = sendPlain;
    server.EncryptSend(sendBuf.data(), sendBuf.size());
    EXPECT_EQ(sendBuf, expectedSend);

    peer.EncryptSend(sendBuf.data(), sendBuf.size());
    EXPECT_EQ(sendBuf, sendPlain);

    std::array<uint8, 6> const recvPlain = { 0x00, 0x06, 0xDC, 0x01, 0x00, 0x00 };
    std::array<uint8, 6> const expectedRecv = { 0xbc, 0x87, 0xad, 0x44, 0x0b, 0x27 };
    std::array<uint8, 6> recvBuf = recvPlain;
    server.DecryptRecv(recvBuf.data(), recvBuf.size());
    EXPECT_EQ(recvBuf, expectedRecv);

    peer.DecryptRecv(recvBuf.data(), recvBuf.size());
    EXPECT_EQ(recvBuf, recvPlain);

    // Verify send and recv keystreams are distinct for the same input.
    AuthCrypt distinct;
    distinct.Init(sessionKey);
    std::array<uint8, 4> recvSamePlain = sendPlain;
    distinct.DecryptRecv(recvSamePlain.data(), recvSamePlain.size());
    EXPECT_NE(recvSamePlain, expectedSend);
}
