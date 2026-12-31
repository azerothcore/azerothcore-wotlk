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

#include "ByteBuffer.h"
#include "Chat.h"
#include "IntegrationTestFixture.h"
#include "ObjectAccessor.h"
#include "Opcodes.h"
#include "Player.h"
#include "ScriptDefines/ServerScript.h"
#include "WorldConfig.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include <string>
#include <vector>

namespace
{
struct CapturedChatPacket
{
    WorldSession* Session = nullptr;
    uint16 Opcode = 0;
    std::vector<uint8> Body;
};

struct DecodedChatPacket
{
    uint8 ChatType = 0;
    int32 Language = 0;
    ObjectGuid SenderGuid;
    uint32 Unk = 0;
    ObjectGuid TargetGuid;
    std::string Text;
    uint8 ChatTag = 0;
};

class ChatUtf8PacketCapture : public ServerScript
{
public:
    ChatUtf8PacketCapture() : ServerScript("ChatUtf8PacketCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (!Active)
            return;

        uint16 const opcode = packet.GetOpcode();
        if (opcode != SMSG_MESSAGECHAT && opcode != SMSG_GM_MESSAGECHAT)
            return;

        CapturedChatPacket entry;
        entry.Session = session;
        entry.Opcode = opcode;
        if (!packet.empty())
            entry.Body.assign(packet.contents(), packet.contents() + packet.size());

        Packets.push_back(std::move(entry));
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new ChatUtf8PacketCapture();
    }

    static std::vector<CapturedChatPacket> ForSession(WorldSession* session, uint16 opcode)
    {
        std::vector<CapturedChatPacket> result;
        for (auto const& pkt : Packets)
        {
            if (pkt.Session == session && pkt.Opcode == opcode)
                result.push_back(pkt);
        }

        return result;
    }

    inline static ChatUtf8PacketCapture* Instance = nullptr;
    inline static bool Active = false;
    inline static std::vector<CapturedChatPacket> Packets;
};

DecodedChatPacket DecodeChatPacket(CapturedChatPacket const& pkt)
{
    ByteBuffer buf(pkt.Body.size());
    if (!pkt.Body.empty())
        buf.append(pkt.Body.data(), pkt.Body.size());

    DecodedChatPacket decoded;
    uint32 textLen = 0;
    buf >> decoded.ChatType >> decoded.Language >> decoded.SenderGuid >> decoded.Unk
        >> decoded.TargetGuid >> textLen;
    decoded.Text = buf.ReadCString(false);
    buf >> decoded.ChatTag;
    EXPECT_EQ(textLen, decoded.Text.size() + 1);
    EXPECT_EQ(buf.rpos(), buf.size());
    return decoded;
}

std::string RepeatStr(std::string const& s, std::size_t count)
{
    std::string out;
    out.reserve(s.size() * count);
    for (std::size_t i = 0; i < count; ++i)
        out += s;

    return out;
}

WorldPacket MakeRawChatPacket(uint32 chatType, uint32 lang, std::string const& rawText)
{
    WorldPacket pkt(CMSG_MESSAGECHAT, 8 + rawText.size() + 1);
    pkt << chatType;
    pkt << lang;
    pkt.append(rawText.data(), rawText.size());
    pkt << uint8(0);
    return pkt;
}

WorldPacket MakeRawWhisperPacket(uint32 lang, std::string const& target, std::string const& rawText)
{
    WorldPacket pkt(CMSG_MESSAGECHAT, 8 + target.size() + 1 + rawText.size() + 1);
    pkt << uint32(CHAT_MSG_WHISPER);
    pkt << lang;
    pkt << target;
    pkt.append(rawText.data(), rawText.size());
    pkt << uint8(0);
    return pkt;
}

class ChatUtf8TruncationTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        ChatUtf8PacketCapture::EnsureRegistered();

        Sender = CreateTestPlayer(1, "Chatsender");
        Sender->SetName("Chatsender");
        ObjectAccessor::AddObject<Player>(Sender);

        Receiver = CreateTestPlayer(2, "Chatreceiver");
        Receiver->SetName("Chatreceiver");
        ObjectAccessor::AddObject<Player>(Receiver);

        ON_CALL(*GetWorldMock(), getBoolConfig(CONFIG_ADDON_CHANNEL)).WillByDefault(Return(true));
        ON_CALL(*GetWorldMock(), getBoolConfig(CONFIG_ALLOW_TWO_SIDE_INTERACTION_CHAT)).WillByDefault(Return(true));

        ChatUtf8PacketCapture::Packets.clear();
        ChatUtf8PacketCapture::Active = true;
    }

    void TearDown() override
    {
        ChatUtf8PacketCapture::Active = false;
        ChatUtf8PacketCapture::Packets.clear();

        ObjectAccessor::RemoveObject<Player>(Receiver);
        ObjectAccessor::RemoveObject<Player>(Sender);

        IntegrationTestFixture::TearDown();
    }

    TestPlayer* Sender = nullptr;
    TestPlayer* Receiver = nullptr;
};
}

// cppcheck-suppress syntaxError
TEST(ChatUtf8TrimHelperTest, ValidStringsStayUnchanged)
{
    std::vector<std::string> const cases = {
        "",
        "hello world",
        RepeatStr("\xD0\xB6", 127),      // 254 bytes Cyrillic
        RepeatStr("\xE4\xB8\xAD", 85),   // 255 bytes CJK
        "\xF0\x9F\x98\x80" "ok",         // 4-byte UTF-8 + ASCII
    };

    for (std::string const& input : cases)
    {
        std::string s = input;
        EXPECT_TRUE(ChatHandler::TrimTrailingIncompleteUtf8(s));
        EXPECT_EQ(s, input);
    }
}

TEST(ChatUtf8TrimHelperTest, TrailingIncompleteMultibyteSequencesTrimmed)
{
    // 2-byte Cyrillic cut at 255 bytes (lone lead byte D0)
    std::string const cyr254 = RepeatStr("\xD0\xB6", 127);
    std::string s = cyr254 + "\xD0";
    EXPECT_TRUE(ChatHandler::TrimTrailingIncompleteUtf8(s));
    EXPECT_EQ(s, cyr254);

    // 3-byte CJK cut after 1 byte (E4) and 2 bytes (E4 B8)
    std::string const cjkBase = RepeatStr("\xE4\xB8\xAD", 84);
    s = "ab" + cjkBase + "\xE4";
    EXPECT_TRUE(ChatHandler::TrimTrailingIncompleteUtf8(s));
    EXPECT_EQ(s, "ab" + cjkBase);

    s = "a" + cjkBase + "\xE4\xB8";
    EXPECT_TRUE(ChatHandler::TrimTrailingIncompleteUtf8(s));
    EXPECT_EQ(s, "a" + cjkBase);

    // 4-byte UTF-8 cut after 1, 2, and 3 bytes
    std::string const fourBase = RepeatStr("\xF0\x9F\x98\x80", 63);
    s = "abc" + fourBase + "\xF0";
    EXPECT_TRUE(ChatHandler::TrimTrailingIncompleteUtf8(s));
    EXPECT_EQ(s, "abc" + fourBase);

    s = "ab" + fourBase + "\xF0\x9F";
    EXPECT_TRUE(ChatHandler::TrimTrailingIncompleteUtf8(s));
    EXPECT_EQ(s, "ab" + fourBase);

    s = "a" + fourBase + "\xF0\x9F\x98";
    EXPECT_TRUE(ChatHandler::TrimTrailingIncompleteUtf8(s));
    EXPECT_EQ(s, "a" + fourBase);

    // RFC 3629 boundary prefixes that can still complete a valid code point
    std::vector<std::string> const validPrefixes = {
        "\xC2", "\xDF", "\xE0\xA0", "\xED\x9F", "\xF0\x90", "\xF4\x8F"
    };
    for (std::string const& prefix : validPrefixes)
    {
        s = "ok" + prefix;
        EXPECT_TRUE(ChatHandler::TrimTrailingIncompleteUtf8(s));
        EXPECT_EQ(s, "ok");
    }
}

TEST(ChatUtf8TrimHelperTest, InvalidUtf8MidOrTailRejectedWithoutModifying)
{
    std::vector<std::string> const badCases = {
        std::string("hello") + "\xFF" + "world",      // invalid byte in middle
        std::string("\xD0\xB6\xD0") + " trailing",    // truncated char in middle
        std::string("ok") + "\xFF",                   // invalid lead at end
        std::string("ok") + "\xF5",                   // > U+10FFFF lead at end
        std::string("ok") + "\x80",                   // lone continuation at end
        std::string("ok") + "\xC0",                   // overlong 2-byte lead
        std::string("ok") + "\xC1",                   // overlong 2-byte lead
        std::string("ok") + "\xE0\x80",               // overlong 3-byte prefix
        std::string("ok") + "\xED\xA0",               // UTF-16 surrogate prefix
        std::string("ok") + "\xF0\x80",               // overlong 4-byte prefix
        std::string("ok") + "\xF4\x90",               // > U+10FFFF 4-byte prefix
        std::string("ok") + "\xD0" + "a",             // 2-byte lead followed by ASCII
        std::string("ok") + "\xE4" + " ",             // 3-byte lead followed by ASCII
        std::string("ok") + "\xE4\xB8" + "a",         // 3-byte prefix followed by ASCII
        std::string("ok") + "\xF0\x9F" + " ",         // 4-byte prefix followed by ASCII
    };

    for (std::string const& bad : badCases)
    {
        std::string s = bad;
        EXPECT_FALSE(ChatHandler::TrimTrailingIncompleteUtf8(s));
        EXPECT_EQ(s, bad);
    }
}

TEST_F(ChatUtf8TruncationTest, SayCyrillic255CutMidCharacterTrimsTrailingLeadByte)
{
    std::string const expected = RepeatStr("\xD0\xB6", 127); // 254 bytes
    std::string const wire = expected + "\xD0";              // 255 bytes, lone Cyrillic lead byte

    WorldPacket pkt = MakeRawChatPacket(CHAT_MSG_SAY, LANG_ZOMBIE, wire);
    EXPECT_NO_THROW(Sender->GetSession()->HandleMessagechatOpcode(pkt));

    auto const echoed = ChatUtf8PacketCapture::ForSession(Sender->GetSession(), SMSG_MESSAGECHAT);
    ASSERT_EQ(echoed.size(), 1u);
    DecodedChatPacket const decoded = DecodeChatPacket(echoed[0]);
    EXPECT_EQ(decoded.ChatType, uint8(CHAT_MSG_SAY));
    EXPECT_EQ(decoded.Text, expected);
}

TEST_F(ChatUtf8TruncationTest, SayCjk255CutAfterOneAndTwoBytesTrimsTrailingPrefix)
{
    // 3-byte CJK U+4E2D (E4 B8 AD) cut after 1 byte: 2 + 84*3 + 1 = 255
    std::string const expected1 = "ab" + RepeatStr("\xE4\xB8\xAD", 84);
    WorldPacket pkt1 = MakeRawChatPacket(CHAT_MSG_SAY, LANG_ZOMBIE, expected1 + "\xE4");
    EXPECT_NO_THROW(Sender->GetSession()->HandleMessagechatOpcode(pkt1));

    auto const echoed1 = ChatUtf8PacketCapture::ForSession(Sender->GetSession(), SMSG_MESSAGECHAT);
    ASSERT_EQ(echoed1.size(), 1u);
    EXPECT_EQ(DecodeChatPacket(echoed1[0]).Text, expected1);

    ChatUtf8PacketCapture::Packets.clear();

    // 3-byte CJK U+4E2D (E4 B8 AD) cut after 2 bytes: 1 + 84*3 + 2 = 255
    std::string const expected2 = "a" + RepeatStr("\xE4\xB8\xAD", 84);
    WorldPacket pkt2 = MakeRawChatPacket(CHAT_MSG_SAY, LANG_ZOMBIE, expected2 + "\xE4\xB8");
    EXPECT_NO_THROW(Sender->GetSession()->HandleMessagechatOpcode(pkt2));

    auto const echoed2 = ChatUtf8PacketCapture::ForSession(Sender->GetSession(), SMSG_MESSAGECHAT);
    ASSERT_EQ(echoed2.size(), 1u);
    EXPECT_EQ(DecodeChatPacket(echoed2[0]).Text, expected2);
}

TEST_F(ChatUtf8TruncationTest, SayInvalidUtf8InMiddleStillRejected)
{
    std::string const badMid = std::string("hello") + "\xFF" + "world";
    WorldPacket pkt = MakeRawChatPacket(CHAT_MSG_SAY, LANG_ZOMBIE, badMid);
    EXPECT_THROW(Sender->GetSession()->HandleMessagechatOpcode(pkt), ByteBufferInvalidValueException);
    EXPECT_TRUE(ChatUtf8PacketCapture::ForSession(Sender->GetSession(), SMSG_MESSAGECHAT).empty());
}

TEST_F(ChatUtf8TruncationTest, SayInvalidTrailingBytesStillRejected)
{
    std::vector<std::string> const badCases = {
        RepeatStr("a", 254) + "\xFF",        // invalid lead
        RepeatStr("a", 254) + "\x80",        // lone continuation byte
        RepeatStr("a", 254) + "\xC0",        // overlong 2-byte lead
        RepeatStr("a", 253) + "\xED\xA0",    // UTF-16 surrogate prefix
        RepeatStr("a", 253) + "\xE4 ",       // lead followed by ASCII
    };

    for (std::string const& bad : badCases)
    {
        ChatUtf8PacketCapture::Packets.clear();
        WorldPacket pkt = MakeRawChatPacket(CHAT_MSG_SAY, LANG_ZOMBIE, bad);
        EXPECT_THROW(Sender->GetSession()->HandleMessagechatOpcode(pkt), ByteBufferInvalidValueException);
        EXPECT_TRUE(ChatUtf8PacketCapture::ForSession(Sender->GetSession(), SMSG_MESSAGECHAT).empty());
    }
}

TEST_F(ChatUtf8TruncationTest, SayOver255BytesEndingInLeadByteStillRejected)
{
    std::string const tooLong = RepeatStr("a", 255) + "\xD0"; // 256 bytes
    WorldPacket pkt = MakeRawChatPacket(CHAT_MSG_SAY, LANG_ZOMBIE, tooLong);
    Sender->GetSession()->HandleMessagechatOpcode(pkt);
    EXPECT_TRUE(ChatUtf8PacketCapture::ForSession(Sender->GetSession(), SMSG_MESSAGECHAT).empty());
}

TEST_F(ChatUtf8TruncationTest, WhisperAndDndCutMidCharacterTrimsTrailingLeadByte)
{
    std::string const expected = RepeatStr("\xD0\xB6", 127);
    std::string const wire = expected + "\xD0";

    WorldPacket dndPkt = MakeRawChatPacket(CHAT_MSG_DND, LANG_UNIVERSAL, wire);
    EXPECT_NO_THROW(Sender->GetSession()->HandleMessagechatOpcode(dndPkt));
    EXPECT_TRUE(Sender->isDND());
    EXPECT_EQ(Sender->autoReplyMsg, expected);

    WorldPacket whisperPkt = MakeRawWhisperPacket(LANG_ZOMBIE, Receiver->GetName(), wire);
    EXPECT_NO_THROW(Sender->GetSession()->HandleMessagechatOpcode(whisperPkt));

    auto const recvMsgs = ChatUtf8PacketCapture::ForSession(Receiver->GetSession(), SMSG_MESSAGECHAT);
    ASSERT_EQ(recvMsgs.size(), 1u);
    DecodedChatPacket const decoded = DecodeChatPacket(recvMsgs[0]);
    EXPECT_EQ(decoded.ChatType, uint8(CHAT_MSG_WHISPER));
    EXPECT_EQ(decoded.Text, expected);
}

TEST_F(ChatUtf8TruncationTest, AddonMessageNonUtf8RemainsUntouched)
{
    std::string const addonPayload = std::string("PREFIX\t") + "\xFF\xFE\xD0";
    WorldPacket pkt = MakeRawWhisperPacket(LANG_ADDON, Receiver->GetName(), addonPayload);
    EXPECT_NO_THROW(Sender->GetSession()->HandleMessagechatOpcode(pkt));

    auto const recvMsgs = ChatUtf8PacketCapture::ForSession(Receiver->GetSession(), SMSG_MESSAGECHAT);
    ASSERT_EQ(recvMsgs.size(), 1u);
    DecodedChatPacket const decoded = DecodeChatPacket(recvMsgs[0]);
    EXPECT_EQ(decoded.ChatType, uint8(CHAT_MSG_WHISPER));
    EXPECT_EQ(decoded.Language, int32(LANG_ADDON));
    EXPECT_EQ(decoded.Text, addonPayload);
}
