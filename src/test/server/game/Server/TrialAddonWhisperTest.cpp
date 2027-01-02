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

// Game headers first: IntegrationTestFixture.h has using namespace testing, whose Field and Optional clash with them
#include "AccountFlags.h"
#include "ObjectAccessor.h"
#include "Opcodes.h"
#include "Player.h"
#include "ScriptDefines/ServerScript.h"
#include "SharedDefines.h"
#include "SocialMgr.h"
#include "WorldConfig.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include <string>
#include <vector>

namespace
{
struct CapturedWhisperPacket
{
    WorldSession* Session = nullptr;
    uint8 ChatType = 0;
    int32 Language = 0;
    ObjectGuid SenderGuid;
    std::string Text;
};

class TrialWhisperCapture : public ServerScript
{
public:
    TrialWhisperCapture() : ServerScript("TrialWhisperCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (!Active || packet.GetOpcode() != SMSG_MESSAGECHAT)
            return;

        WorldPacket copy(packet);
        CapturedWhisperPacket entry;
        entry.Session = session;
        uint32 unk = 0;
        ObjectGuid targetGuid;
        uint32 textLen = 0;
        uint8 chatTag = 0;
        copy >> entry.ChatType >> entry.Language >> entry.SenderGuid >> unk >> targetGuid >> textLen >> entry.Text
            >> chatTag;
        Packets.push_back(std::move(entry));
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new TrialWhisperCapture();
    }

    static std::vector<CapturedWhisperPacket> ForSession(WorldSession* session)
    {
        std::vector<CapturedWhisperPacket> result;
        for (CapturedWhisperPacket const& pkt : Packets)
            if (pkt.Session == session)
                result.push_back(pkt);

        return result;
    }

    inline static TrialWhisperCapture* Instance = nullptr;
    inline static bool Active = false;
    inline static std::vector<CapturedWhisperPacket> Packets;
};

WorldPacket MakeWhisperPacket(uint32 lang, std::string const& target, std::string const& text)
{
    WorldPacket pkt(CMSG_MESSAGECHAT, 8 + target.size() + 1 + text.size() + 1);
    pkt << uint32(CHAT_MSG_WHISPER);
    pkt << lang;
    pkt << target;
    pkt << text;
    return pkt;
}

class TrialAddonWhisperTest : public IntegrationTestFixture
{
protected:
    static void SetUpTestSuite()
    {
        TrialWhisperCapture::EnsureRegistered();
    }

    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        ON_CALL(*GetWorldMock(), getBoolConfig(CONFIG_TRIAL_RESTRICTION_CHAT)).WillByDefault(Return(true));
        ON_CALL(*GetWorldMock(), getBoolConfig(CONFIG_ADDON_CHANNEL)).WillByDefault(Return(true));
        ON_CALL(*GetWorldMock(), getBoolConfig(CONFIG_CHAT_MUTE_FIRST_LOGIN)).WillByDefault(Return(false));
        ON_CALL(*GetWorldMock(), getBoolConfig(CONFIG_CHAT_FILTER_WHISPER)).WillByDefault(Return(false));
        ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_CHAT_WHISPER_LEVEL_REQ)).WillByDefault(Return(1));

        TrialSender = CreateWhisperPlayer(9921, "Trialsender", ACCOUNT_FLAG_TRIAL);
        Receiver = CreateWhisperPlayer(9922, "Whisperrecv", 0);

        TrialWhisperCapture::Packets.clear();
        TrialWhisperCapture::Active = true;
    }

    void TearDown() override
    {
        TrialWhisperCapture::Active = false;
        TrialWhisperCapture::Packets.clear();

        CleanupWhisperPlayer(TrialSender);
        CleanupWhisperPlayer(Receiver);
        TrialSender = nullptr;
        Receiver = nullptr;

        IntegrationTestFixture::TearDown();
    }

    TestPlayer* CreateWhisperPlayer(ObjectGuid::LowType guidLow, std::string const& name, uint32 accountFlags)
    {
        auto* session = new WorldSession(guidLow, std::string(name), accountFlags, nullptr, SEC_PLAYER,
            EXPANSION_WRATH_OF_THE_LICH_KING, 0, LOCALE_enUS, 0, false, false, 0);
        session->InitRBACDataForTest();

        auto* player = new TestPlayer(session);
        player->ForceInitValues(guidLow);
        player->SetName(name);
        player->setTeamId(TEAM_ALLIANCE);
        player->SetLevel(80);
        session->SetPlayer(player);
        player->SetSession(session);
        player->SetMap(GetTestMap());
        player->AddToWorld();

        PlayerSocial* social = sSocialMgr->LoadFromDB(nullptr, player->GetGUID());
        player->SetSocialForTest(social);

        ObjectAccessor::AddObject<Player>(player);
        return player;
    }

    static void CleanupWhisperPlayer(TestPlayer* player)
    {
        if (!player)
            return;

        player->SetSocialForTest(nullptr);
        sSocialMgr->RemovePlayerSocial(player->GetGUID());
        ObjectAccessor::RemoveObject<Player>(player);
        if (player->IsInWorld())
            player->RemoveFromWorld();
    }

    TestPlayer* TrialSender = nullptr;
    TestPlayer* Receiver = nullptr;
};
}

// Addon whispers from a trial account to a non-friend are delivered without CHAT_MSG_RESTRICTED,
// while regular player whispers remain blocked by the trial restriction.
// cppcheck-suppress syntaxError
TEST_F(TrialAddonWhisperTest, TrialAccountAddonWhisperDeliveredWithoutRestrictedNotice)
{
    WorldPacket addonPkt = MakeWhisperPacket(LANG_ADDON, Receiver->GetName(), "SyncPrefix\tpayload");
    TrialSender->GetSession()->HandleMessagechatOpcode(addonPkt);

    EXPECT_TRUE(TrialWhisperCapture::ForSession(TrialSender->GetSession()).empty());

    auto const recvMsgs = TrialWhisperCapture::ForSession(Receiver->GetSession());
    ASSERT_EQ(recvMsgs.size(), 1u);
    EXPECT_EQ(recvMsgs[0].ChatType, uint8(CHAT_MSG_WHISPER));
    EXPECT_EQ(recvMsgs[0].Language, int32(LANG_ADDON));
    EXPECT_EQ(recvMsgs[0].SenderGuid, TrialSender->GetGUID());
    EXPECT_EQ(recvMsgs[0].Text, "SyncPrefix\tpayload");

    // Normal text whisper to the same non-friend is still restricted
    TrialWhisperCapture::Packets.clear();
    WorldPacket normalPkt = MakeWhisperPacket(LANG_ZOMBIE, Receiver->GetName(), "Hello there");
    TrialSender->GetSession()->HandleMessagechatOpcode(normalPkt);

    auto const senderMsgs = TrialWhisperCapture::ForSession(TrialSender->GetSession());
    ASSERT_EQ(senderMsgs.size(), 1u);
    EXPECT_EQ(senderMsgs[0].ChatType, uint8(CHAT_MSG_RESTRICTED));
    EXPECT_TRUE(TrialWhisperCapture::ForSession(Receiver->GetSession()).empty());
}

// An addon message does not count as a whisper: the trial account that receives it still can't write to the sender.
// cppcheck-suppress syntaxError
TEST_F(TrialAddonWhisperTest, AddonWhisperDoesNotAllowTrialReceiverToAnswer)
{
    WorldPacket addonPkt = MakeWhisperPacket(LANG_ADDON, TrialSender->GetName(), "SyncPrefix\tpayload");
    Receiver->GetSession()->HandleMessagechatOpcode(addonPkt);
    ASSERT_EQ(TrialWhisperCapture::ForSession(TrialSender->GetSession()).size(), 1u);
    EXPECT_FALSE(TrialSender->IsInWhisperWhiteList(Receiver->GetGUID()));

    WorldPacket whisperPkt = MakeWhisperPacket(LANG_ZOMBIE, TrialSender->GetName(), "Hello there");
    Receiver->GetSession()->HandleMessagechatOpcode(whisperPkt);
    EXPECT_TRUE(TrialSender->IsInWhisperWhiteList(Receiver->GetGUID()));
}
