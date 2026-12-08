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
 * FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License
 * more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program. If not, see <http://www.gnu.org/licenses/>.
 */

#include "AccountMgr.h"
#include "GameTime.h"
#include "IntegrationTestFixture.h"
#include "Opcodes.h"
#include "Player.h"
#include "RBAC.h"
#include "ScriptDefines/ServerScript.h"
#include "SharedDefines.h"
#include "WorldConfig.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include <string>
#include <vector>

namespace
{
class ChatFloodPacketCapture : public ServerScript
{
public:
    ChatFloodPacketCapture() : ServerScript("ChatFloodPacketCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (session != Session)
            return;

        uint16 opcode = packet.GetOpcode();
        if (opcode == SMSG_MESSAGECHAT || opcode == SMSG_NOTIFICATION)
            SentOpcodes.push_back(opcode);
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new ChatFloodPacketCapture();
    }

    inline static ChatFloodPacketCapture* Instance = nullptr;
    inline static WorldSession* Session = nullptr;
    inline static std::vector<uint16> SentOpcodes;
};

class PlayerChatFloodTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        ChatFloodPacketCapture::EnsureRegistered();
        GameTime::UpdateGameTimers();

        ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_CHATFLOOD_MESSAGE_COUNT)).WillByDefault(Return(10));
        ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_CHATFLOOD_MESSAGE_DELAY)).WillByDefault(Return(1));
        ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_CHATFLOOD_ADDON_MESSAGE_COUNT)).WillByDefault(Return(100));
        ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_CHATFLOOD_ADDON_MESSAGE_DELAY)).WillByDefault(Return(1));
        ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_CHATFLOOD_MUTE_TIME)).WillByDefault(Return(10));

        Speaker = CreateTestPlayer(1, "Speaker");
        Speaker->SetLevel(80);
        ChatFloodPacketCapture::Session = Speaker->GetSession();
        ChatFloodPacketCapture::SentOpcodes.clear();
    }

    void TearDown() override
    {
        ChatFloodPacketCapture::Session = nullptr;
        ChatFloodPacketCapture::SentOpcodes.clear();
        sAccountMgr->ClearPermissionsForTest();
        IntegrationTestFixture::TearDown();
    }

    void SendSayPacket(std::string const& message)
    {
        WorldPacket pkt(CMSG_MESSAGECHAT, 8 + message.size() + 1);
        pkt << uint32(CHAT_MSG_SAY);
        pkt << uint32(LANG_ZOMBIE);
        pkt << message;
        Speaker->GetSession()->HandleMessagechatOpcode(pkt);
    }

    void SendTextEmotePacket(uint32 textEmote)
    {
        WorldPacket pkt(CMSG_TEXT_EMOTE, 16);
        pkt << textEmote;
        pkt << uint32(0);
        pkt << ObjectGuid::Empty;
        Speaker->GetSession()->HandleTextEmoteOpcode(pkt);
    }

    uint32 CountSentOpcode(uint16 opcode) const
    {
        uint32 count = 0;
        for (uint16 sent : ChatFloodPacketCapture::SentOpcodes)
        {
            if (sent == opcode)
                ++count;
        }

        return count;
    }

    TestPlayer* Speaker = nullptr;
};
}

TEST_F(PlayerChatFloodTest, RegularChatMutesAtConfiguredLimit)
{
    for (uint32 i = 0; i < 9; ++i)
    {
        Speaker->UpdateSpeakTime(Player::ChatFloodThrottle::REGULAR);
        EXPECT_TRUE(Speaker->CanSpeak()) << "Muted early on message " << (i + 1);
        EXPECT_EQ(Speaker->GetSession()->m_muteTime, 0);
    }

    Speaker->UpdateSpeakTime(Player::ChatFloodThrottle::REGULAR);
    EXPECT_FALSE(Speaker->CanSpeak());
    EXPECT_EQ(Speaker->GetSession()->m_muteTime, GameTime::GetGameTime().count() + 10);
}

TEST_F(PlayerChatFloodTest, RegularChatDisabledWhenMessageCountIsZero)
{
    ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_CHATFLOOD_MESSAGE_COUNT)).WillByDefault(Return(0));

    for (uint32 i = 0; i < 20; ++i)
    {
        Speaker->UpdateSpeakTime(Player::ChatFloodThrottle::REGULAR);
        EXPECT_TRUE(Speaker->CanSpeak());
        EXPECT_EQ(Speaker->GetSession()->m_muteTime, 0);
    }
}

TEST_F(PlayerChatFloodTest, AddonChatDisabledWhenMessageCountIsZero)
{
    ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_CHATFLOOD_ADDON_MESSAGE_COUNT)).WillByDefault(Return(0));

    for (uint32 i = 0; i < 20; ++i)
    {
        Speaker->UpdateSpeakTime(Player::ChatFloodThrottle::ADDON);
        EXPECT_TRUE(Speaker->CanSpeak());
        EXPECT_EQ(Speaker->GetSession()->m_muteTime, 0);
    }
}

TEST_F(PlayerChatFloodTest, SkipPermissionBypassesRegularFloodProtection)
{
    sAccountMgr->AddPermissionForTest(rbac::RBAC_PERM_SKIP_CHECK_CHAT_SPAM, "Skip check chat spam");
    ASSERT_EQ(Speaker->GetSession()->GetRBACData()->GrantPermission(rbac::RBAC_PERM_SKIP_CHECK_CHAT_SPAM),
              rbac::RBAC_OK);
    Speaker->GetSession()->GetRBACData()->RecalculatePermissions();
    ASSERT_TRUE(Speaker->GetSession()->HasPermission(rbac::RBAC_PERM_SKIP_CHECK_CHAT_SPAM));

    for (uint32 i = 0; i < 20; ++i)
        Speaker->UpdateSpeakTime(Player::ChatFloodThrottle::REGULAR);

    EXPECT_TRUE(Speaker->CanSpeak());
    EXPECT_EQ(Speaker->GetSession()->m_muteTime, 0);
}

TEST_F(PlayerChatFloodTest, FloodMuteDoesNotShortenLongerExistingMute)
{
    time_t const existingMute = GameTime::GetGameTime().count() + 300;
    Speaker->GetSession()->m_muteTime = existingMute;

    for (uint32 i = 0; i < 10; ++i)
        Speaker->UpdateSpeakTime(Player::ChatFloodThrottle::REGULAR);

    EXPECT_EQ(Speaker->GetSession()->m_muteTime, existingMute);
}

TEST_F(PlayerChatFloodTest, HandleMessagechatSayBurstMutesFromTenthMessage)
{
    for (uint32 i = 0; i < 12; ++i)
        SendSayPacket("flood " + std::to_string(i + 1));

    EXPECT_EQ(CountSentOpcode(SMSG_MESSAGECHAT), 9u);
    EXPECT_EQ(CountSentOpcode(SMSG_NOTIFICATION), 3u);
    EXPECT_FALSE(Speaker->CanSpeak());

    // Once the mute expires, regular chat succeeds again.
    ChatFloodPacketCapture::SentOpcodes.clear();
    Speaker->GetSession()->m_muteTime = GameTime::GetGameTime().count() - 1;
    SendSayPacket("after mute");

    EXPECT_EQ(CountSentOpcode(SMSG_MESSAGECHAT), 1u);
    EXPECT_EQ(CountSentOpcode(SMSG_NOTIFICATION), 0u);
    EXPECT_TRUE(Speaker->CanSpeak());
}

TEST_F(PlayerChatFloodTest, HandleTextEmoteBurstMutesFromTenthEmote)
{
    for (uint32 i = 0; i < 12; ++i)
        SendTextEmotePacket(0);

    EXPECT_EQ(CountSentOpcode(SMSG_NOTIFICATION), 3u);
    EXPECT_FALSE(Speaker->CanSpeak());
}
