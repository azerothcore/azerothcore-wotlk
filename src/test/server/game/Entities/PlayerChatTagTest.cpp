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

#include "Chat.h"
#include "IntegrationTestFixture.h"
#include "Opcodes.h"
#include "Player.h"
#include "WorldPacket.h"
#include <string>

namespace
{
class PlayerChatTagTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        Sender = CreateTestPlayer(1, "Sender");
        Receiver = CreateTestPlayer(2, "Receiver");
    }

    TestPlayer* Sender = nullptr;
    TestPlayer* Receiver = nullptr;
};

uint8 ReadWhisperChatTag(WorldPacket& packet)
{
    uint8 chatType = 0;
    int32 language = 0;
    ObjectGuid senderGuid;
    uint32 unk = 0;
    ObjectGuid targetGuid;
    uint32 textLength = 0;
    std::string text;
    uint8 chatTag = 0;

    packet >> chatType >> language >> senderGuid >> unk >> targetGuid >> textLength >> text >> chatTag;
    EXPECT_EQ(chatType, uint8(CHAT_MSG_WHISPER));
    EXPECT_EQ(language, int32(LANG_UNIVERSAL));
    EXPECT_EQ(unk, 0u);
    EXPECT_EQ(textLength, text.size() + 1);
    EXPECT_EQ(packet.rpos(), packet.size());
    return chatTag;
}
}

// The client treats chat tag bit 0x08 (without CHAT_TAG_GM) as a restricted sender and drops whispers to non-friends
// with CMSG_CHAT_IGNORED; commentator mode must not set it.
TEST_F(PlayerChatTagTest, CommentatorDoesNotSetChatTagCom)
{
    Sender->SetCommentator(true);
    ASSERT_TRUE(Sender->IsCommentator());

    EXPECT_EQ(Sender->GetChatTag(), uint8(CHAT_TAG_NONE));

    WorldPacket data;
    ChatHandler::BuildChatPacket(data, CHAT_MSG_WHISPER, LANG_UNIVERSAL, Sender, Receiver, "Hello from commentator!");
    EXPECT_EQ(data.GetOpcode(), SMSG_MESSAGECHAT);
    EXPECT_EQ(ReadWhisperChatTag(data), uint8(CHAT_TAG_NONE));
}

TEST_F(PlayerChatTagTest, CommentatorPreservesOtherChatTags)
{
    Sender->SetCommentator(true);
    Sender->ToggleAFK();
    Sender->ToggleDND();
    Sender->SetGMChat(true);
    Sender->SetDeveloper(true);

    uint8 const expected = CHAT_TAG_AFK | CHAT_TAG_DND | CHAT_TAG_GM | CHAT_TAG_DEV;
    EXPECT_EQ(Sender->GetChatTag(), expected);

    WorldPacket data;
    ChatHandler::BuildChatPacket(data, CHAT_MSG_WHISPER, LANG_UNIVERSAL, Sender, Receiver, "Hello");
    EXPECT_EQ(data.GetOpcode(), SMSG_MESSAGECHAT);
    EXPECT_EQ(ReadWhisperChatTag(data), expected);
}
