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
#include "Channel.h"
#include "ChannelMgr.h"
#include "CharacterCache.h"
#include "ObjectAccessor.h"
#include "Opcodes.h"
#include "ScriptDefines/ServerScript.h"
#include "SocialMgr.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include <string>
#include <unordered_map>
#include <vector>

namespace
{
struct CapturedChannelPacket
{
    WorldSession* Session = nullptr;
    WorldPacket Packet;
};

class ChannelModerationCapture : public ServerScript
{
public:
    ChannelModerationCapture() : ServerScript("ChannelModerationCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (!Tracking)
            return;

        uint16 const opcode = packet.GetOpcode();
        if (opcode != SMSG_CHANNEL_LIST && opcode != SMSG_CHANNEL_NOTIFY && opcode != SMSG_USERLIST_UPDATE)
            return;

        Sent.push_back(CapturedChannelPacket{ session, packet });
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new ChannelModerationCapture();
    }

    inline static ChannelModerationCapture* Instance = nullptr;
    inline static bool Tracking = false;
    inline static std::vector<CapturedChannelPacket> Sent;
};

WorldPacket MakeJoinCustomChannelPacket(std::string const& name)
{
    WorldPacket pkt(CMSG_JOIN_CHANNEL, 4 + 1 + 1 + name.size() + 1 + 1);
    pkt << uint32(0);
    pkt << uint8(0);
    pkt << uint8(0);
    pkt << name;
    pkt << std::string();
    return pkt;
}

WorldPacket MakeChannelNamePacket(Opcodes opcode, std::string const& channelName)
{
    WorldPacket pkt(opcode, channelName.size() + 1);
    pkt << channelName;
    return pkt;
}

WorldPacket MakeChannelTargetPacket(Opcodes opcode, std::string const& channelName, std::string const& targetName)
{
    WorldPacket pkt(opcode, channelName.size() + 1 + targetName.size() + 1);
    pkt << channelName;
    pkt << targetName;
    return pkt;
}

class ChannelModerationTest : public IntegrationTestFixture
{
protected:
    static void SetUpTestSuite()
    {
        ChannelModerationCapture::EnsureRegistered();
    }

    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        Owner = CreateChannelMember(9901, "Chanowner");
        Member = CreateChannelMember(9902, "Chanmember");

        ChannelModerationCapture::Sent.clear();
        ChannelModerationCapture::Tracking = true;
    }

    void TearDown() override
    {
        ChannelModerationCapture::Tracking = false;
        ChannelModerationCapture::Sent.clear();

        CleanupChannelMember(Owner);
        CleanupChannelMember(Member);
        Owner = nullptr;
        Member = nullptr;

        IntegrationTestFixture::TearDown();
    }

    TestPlayer* CreateChannelMember(ObjectGuid::LowType guidLow, std::string const& name)
    {
        auto* session = new WorldSession(guidLow, std::string(name), 0, nullptr, SEC_PLAYER,
            EXPANSION_WRATH_OF_THE_LICH_KING, 0, LOCALE_enUS, 0, false, false, 0);
        session->InitRBACDataForTest();

        auto* player = new TestPlayer(session);
        player->ForceInitValues(guidLow);
        player->SetName(name);
        player->setTeamId(TEAM_ALLIANCE);
        session->SetPlayer(player);
        player->SetSession(session);
        player->SetMap(GetTestMap());
        player->AddToWorld();

        PlayerSocial* social = sSocialMgr->LoadFromDB(nullptr, player->GetGUID());
        player->SetSocialForTest(social);

        sCharacterCache->AddCharacterCacheEntry(player->GetGUID(), guidLow, name, GENDER_MALE, RACE_HUMAN,
            CLASS_PRIEST, 80);
        ObjectAccessor::AddObject<Player>(player);
        return player;
    }

    static void CleanupChannelMember(TestPlayer* player)
    {
        if (!player)
            return;

        player->CleanupChannels();
        player->SetSocialForTest(nullptr);
        sSocialMgr->RemovePlayerSocial(player->GetGUID());
        sCharacterCache->DeleteCharacterCacheEntry(player->GetGUID(), player->GetName());
        ObjectAccessor::RemoveObject<Player>(player);
        if (player->IsInWorld())
            player->RemoveFromWorld();
    }

    static std::vector<CapturedChannelPacket> FindPackets(WorldSession* session, uint16 opcode)
    {
        std::vector<CapturedChannelPacket> matches;
        for (CapturedChannelPacket const& entry : ChannelModerationCapture::Sent)
            if (entry.Session == session && entry.Packet.GetOpcode() == opcode)
                matches.push_back(entry);

        return matches;
    }

    TestPlayer* Owner = nullptr;
    TestPlayer* Member = nullptr;
};
}

// cppcheck-suppress syntaxError
TEST_F(ChannelModerationTest, ChannelListSendsDisplayZeroAndDisplayListSendsDisplayOne)
{
    std::string const channelName = "modtestlist";
    WorldPacket joinOwner = MakeJoinCustomChannelPacket(channelName);
    Owner->GetSession()->HandleJoinChannel(joinOwner);

    WorldPacket joinMember = MakeJoinCustomChannelPacket(channelName);
    Member->GetSession()->HandleJoinChannel(joinMember);

    ChannelModerationCapture::Sent.clear();
    WorldPacket listPkt = MakeChannelNamePacket(CMSG_CHANNEL_LIST, channelName);
    Owner->GetSession()->HandleChannelList(listPkt);

    auto const chatLists = FindPackets(Owner->GetSession(), SMSG_CHANNEL_LIST);
    ASSERT_EQ(chatLists.size(), 1u);

    {
        WorldPacket pkt(chatLists[0].Packet);
        uint8 display = 0xFF;
        std::string name;
        uint8 channelFlags = 0;
        uint32 count = 0;
        pkt >> display >> name >> channelFlags >> count;

        EXPECT_EQ(display, 0u);
        EXPECT_EQ(name, channelName);
        EXPECT_EQ(count, 2u);

        std::unordered_map<ObjectGuid, uint8> memberFlags;
        for (uint32 i = 0; i < count; ++i)
        {
            ObjectGuid guid;
            uint8 flags = 0;
            pkt >> guid >> flags;
            memberFlags[guid] = flags;
        }

        EXPECT_EQ(pkt.rpos(), pkt.size());
        EXPECT_EQ(memberFlags[Owner->GetGUID()],
            uint8(MEMBER_FLAG_OWNER | MEMBER_FLAG_MODERATOR | MEMBER_FLAG_VOICED));
        EXPECT_EQ(memberFlags[Member->GetGUID()], uint8(MEMBER_FLAG_VOICED));
    }

    ChannelModerationCapture::Sent.clear();
    WorldPacket displayPkt = MakeChannelNamePacket(CMSG_CHANNEL_DISPLAY_LIST, channelName);
    Owner->GetSession()->HandleChannelDisplayListQuery(displayPkt);

    auto const displayLists = FindPackets(Owner->GetSession(), SMSG_CHANNEL_LIST);
    ASSERT_EQ(displayLists.size(), 1u);

    {
        WorldPacket pkt(displayLists[0].Packet);
        uint8 display = 0xFF;
        std::string name;
        uint8 channelFlags = 0;
        uint32 count = 0;
        pkt >> display >> name >> channelFlags >> count;

        EXPECT_EQ(display, 1u);
        EXPECT_EQ(name, channelName);
        EXPECT_EQ(count, 2u);
    }
}

// cppcheck-suppress syntaxError
TEST_F(ChannelModerationTest, ChannelMuteAndUnmuteToggleVoicedFlagAndNotifyWatchers)
{
    std::string const channelName = "modtestmute";
    WorldPacket joinOwner = MakeJoinCustomChannelPacket(channelName);
    Owner->GetSession()->HandleJoinChannel(joinOwner);

    WorldPacket joinMember = MakeJoinCustomChannelPacket(channelName);
    Member->GetSession()->HandleJoinChannel(joinMember);

    ChannelMgr* cMgr = ChannelMgr::forTeam(TEAM_ALLIANCE);
    ASSERT_NE(cMgr, nullptr);
    Channel* channel = cMgr->GetChannel(channelName, Owner, false);
    ASSERT_NE(channel, nullptr);
    channel->AddWatching(Owner);

    ChannelModerationCapture::Sent.clear();
    WorldPacket mutePkt = MakeChannelTargetPacket(CMSG_CHANNEL_MUTE, channelName, Member->GetName());
    Owner->GetSession()->HandleChannelMute(mutePkt);

    auto const muteNotices = FindPackets(Owner->GetSession(), SMSG_CHANNEL_NOTIFY);
    ASSERT_EQ(muteNotices.size(), 1u);
    {
        WorldPacket pkt(muteNotices[0].Packet);
        uint8 notifyType = 0;
        std::string name;
        ObjectGuid targetGuid;
        uint8 oldFlags = 0;
        uint8 newFlags = 0;
        pkt >> notifyType >> name >> targetGuid >> oldFlags >> newFlags;

        EXPECT_EQ(notifyType, uint8(CHAT_MODE_CHANGE_NOTICE));
        EXPECT_EQ(name, channelName);
        EXPECT_EQ(targetGuid, Member->GetGUID());
        EXPECT_EQ(oldFlags, uint8(MEMBER_FLAG_VOICED));
        EXPECT_EQ(newFlags, uint8(MEMBER_FLAG_NONE));
        EXPECT_EQ(pkt.rpos(), pkt.size());
    }

    auto const muteUpdates = FindPackets(Owner->GetSession(), SMSG_USERLIST_UPDATE);
    ASSERT_EQ(muteUpdates.size(), 1u);
    {
        WorldPacket pkt(muteUpdates[0].Packet);
        ObjectGuid targetGuid;
        uint8 flags = 0xFF;
        pkt >> targetGuid >> flags;
        EXPECT_EQ(targetGuid, Member->GetGUID());
        EXPECT_EQ(flags, uint8(MEMBER_FLAG_NONE));
    }

    ChannelModerationCapture::Sent.clear();
    channel->Say(Member->GetGUID(), "blocked", LANG_COMMON);
    auto const mutedReplies = FindPackets(Member->GetSession(), SMSG_CHANNEL_NOTIFY);
    ASSERT_EQ(mutedReplies.size(), 1u);
    {
        WorldPacket pkt(mutedReplies[0].Packet);
        uint8 notifyType = 0;
        std::string name;
        pkt >> notifyType >> name;
        EXPECT_EQ(notifyType, uint8(CHAT_MUTED_NOTICE));
    }

    ChannelModerationCapture::Sent.clear();
    WorldPacket unmutePkt = MakeChannelTargetPacket(CMSG_CHANNEL_UNMUTE, channelName, Member->GetName());
    Owner->GetSession()->HandleChannelUnmute(unmutePkt);

    auto const unmuteNotices = FindPackets(Owner->GetSession(), SMSG_CHANNEL_NOTIFY);
    ASSERT_EQ(unmuteNotices.size(), 1u);
    {
        WorldPacket pkt(unmuteNotices[0].Packet);
        uint8 notifyType = 0;
        std::string name;
        ObjectGuid targetGuid;
        uint8 oldFlags = 0;
        uint8 newFlags = 0;
        pkt >> notifyType >> name >> targetGuid >> oldFlags >> newFlags;

        EXPECT_EQ(notifyType, uint8(CHAT_MODE_CHANGE_NOTICE));
        EXPECT_EQ(name, channelName);
        EXPECT_EQ(targetGuid, Member->GetGUID());
        EXPECT_EQ(oldFlags, uint8(MEMBER_FLAG_NONE));
        EXPECT_EQ(newFlags, uint8(MEMBER_FLAG_VOICED));
        EXPECT_EQ(pkt.rpos(), pkt.size());
    }

    auto const unmuteUpdates = FindPackets(Owner->GetSession(), SMSG_USERLIST_UPDATE);
    ASSERT_EQ(unmuteUpdates.size(), 1u);
    {
        WorldPacket pkt(unmuteUpdates[0].Packet);
        ObjectGuid targetGuid;
        uint8 flags = 0;
        pkt >> targetGuid >> flags;
        EXPECT_EQ(targetGuid, Member->GetGUID());
        EXPECT_EQ(flags, uint8(MEMBER_FLAG_VOICED));
    }

    ChannelModerationCapture::Sent.clear();
    channel->Say(Member->GetGUID(), "allowed", LANG_COMMON);
    EXPECT_TRUE(FindPackets(Member->GetSession(), SMSG_CHANNEL_NOTIFY).empty());
}

// cppcheck-suppress syntaxError
TEST_F(ChannelModerationTest, ChannelKickSendsKickedThenYouLeftToVictim)
{
    std::string const channelName = "modtestkick";
    WorldPacket joinOwner = MakeJoinCustomChannelPacket(channelName);
    Owner->GetSession()->HandleJoinChannel(joinOwner);

    WorldPacket joinMember = MakeJoinCustomChannelPacket(channelName);
    Member->GetSession()->HandleJoinChannel(joinMember);

    ChannelModerationCapture::Sent.clear();
    WorldPacket kickPkt = MakeChannelTargetPacket(CMSG_CHANNEL_KICK, channelName, Member->GetName());
    Owner->GetSession()->HandleChannelKick(kickPkt);

    auto const victimNotices = FindPackets(Member->GetSession(), SMSG_CHANNEL_NOTIFY);
    ASSERT_EQ(victimNotices.size(), 2u);

    {
        WorldPacket pkt(victimNotices[0].Packet);
        uint8 notifyType = 0;
        std::string name;
        ObjectGuid badGuid;
        ObjectGuid goodGuid;
        pkt >> notifyType >> name >> badGuid >> goodGuid;

        EXPECT_EQ(notifyType, uint8(CHAT_PLAYER_KICKED_NOTICE));
        EXPECT_EQ(name, channelName);
        EXPECT_EQ(badGuid, Member->GetGUID());
        EXPECT_EQ(goodGuid, Owner->GetGUID());
        EXPECT_EQ(pkt.rpos(), pkt.size());
    }

    {
        WorldPacket pkt(victimNotices[1].Packet);
        uint8 notifyType = 0;
        std::string name;
        uint32 channelId = 1;
        uint8 suspended = 1;
        pkt >> notifyType >> name >> channelId >> suspended;

        EXPECT_EQ(notifyType, uint8(CHAT_YOU_LEFT_NOTICE));
        EXPECT_EQ(name, channelName);
        EXPECT_EQ(channelId, 0u);
        EXPECT_EQ(suspended, 0u);
        EXPECT_EQ(pkt.rpos(), pkt.size());
    }

    auto const ownerNotices = FindPackets(Owner->GetSession(), SMSG_CHANNEL_NOTIFY);
    ASSERT_EQ(ownerNotices.size(), 1u);
    {
        WorldPacket pkt(ownerNotices[0].Packet);
        uint8 notifyType = 0;
        pkt >> notifyType;
        EXPECT_EQ(notifyType, uint8(CHAT_PLAYER_KICKED_NOTICE));
    }
}

// cppcheck-suppress syntaxError
TEST_F(ChannelModerationTest, ChannelBanSendsBannedThenYouLeftToVictim)
{
    std::string const channelName = "modtestban";
    WorldPacket joinOwner = MakeJoinCustomChannelPacket(channelName);
    Owner->GetSession()->HandleJoinChannel(joinOwner);

    WorldPacket joinMember = MakeJoinCustomChannelPacket(channelName);
    Member->GetSession()->HandleJoinChannel(joinMember);

    ChannelModerationCapture::Sent.clear();
    WorldPacket banPkt = MakeChannelTargetPacket(CMSG_CHANNEL_BAN, channelName, Member->GetName());
    Owner->GetSession()->HandleChannelBan(banPkt);

    auto const victimNotices = FindPackets(Member->GetSession(), SMSG_CHANNEL_NOTIFY);
    ASSERT_EQ(victimNotices.size(), 2u);

    {
        WorldPacket pkt(victimNotices[0].Packet);
        uint8 notifyType = 0;
        std::string name;
        ObjectGuid badGuid;
        ObjectGuid goodGuid;
        pkt >> notifyType >> name >> badGuid >> goodGuid;

        EXPECT_EQ(notifyType, uint8(CHAT_PLAYER_BANNED_NOTICE));
        EXPECT_EQ(name, channelName);
        EXPECT_EQ(badGuid, Member->GetGUID());
        EXPECT_EQ(goodGuid, Owner->GetGUID());
        EXPECT_EQ(pkt.rpos(), pkt.size());
    }

    {
        WorldPacket pkt(victimNotices[1].Packet);
        uint8 notifyType = 0;
        std::string name;
        uint32 channelId = 1;
        uint8 suspended = 1;
        pkt >> notifyType >> name >> channelId >> suspended;

        EXPECT_EQ(notifyType, uint8(CHAT_YOU_LEFT_NOTICE));
        EXPECT_EQ(name, channelName);
        EXPECT_EQ(channelId, 0u);
        EXPECT_EQ(suspended, 0u);
        EXPECT_EQ(pkt.rpos(), pkt.size());
    }

    auto const ownerNotices = FindPackets(Owner->GetSession(), SMSG_CHANNEL_NOTIFY);
    ASSERT_EQ(ownerNotices.size(), 1u);
    {
        WorldPacket pkt(ownerNotices[0].Packet);
        uint8 notifyType = 0;
        pkt >> notifyType;
        EXPECT_EQ(notifyType, uint8(CHAT_PLAYER_BANNED_NOTICE));
    }
}

// cppcheck-suppress syntaxError
TEST_F(ChannelModerationTest, ChannelUnbanExistingUnbannedPlayerSendsNotBannedNotice)
{
    std::string const channelName = "modtestunban";
    WorldPacket joinOwner = MakeJoinCustomChannelPacket(channelName);
    Owner->GetSession()->HandleJoinChannel(joinOwner);

    ChannelModerationCapture::Sent.clear();
    WorldPacket unbanMember = MakeChannelTargetPacket(CMSG_CHANNEL_UNBAN, channelName, Member->GetName());
    Owner->GetSession()->HandleChannelUnban(unbanMember);

    auto const notBanned = FindPackets(Owner->GetSession(), SMSG_CHANNEL_NOTIFY);
    ASSERT_EQ(notBanned.size(), 1u);
    {
        WorldPacket pkt(notBanned[0].Packet);
        uint8 notifyType = 0;
        std::string name;
        std::string target;
        pkt >> notifyType >> name >> target;

        EXPECT_EQ(notifyType, uint8(CHAT_PLAYER_NOT_BANNED_NOTICE));
        EXPECT_EQ(name, channelName);
        EXPECT_EQ(target, Member->GetName());
        EXPECT_EQ(pkt.rpos(), pkt.size());
    }

    ChannelModerationCapture::Sent.clear();
    WorldPacket unbanUnknown = MakeChannelTargetPacket(CMSG_CHANNEL_UNBAN, channelName, "NoSuchChar");
    Owner->GetSession()->HandleChannelUnban(unbanUnknown);

    auto const notFound = FindPackets(Owner->GetSession(), SMSG_CHANNEL_NOTIFY);
    ASSERT_EQ(notFound.size(), 1u);
    {
        WorldPacket pkt(notFound[0].Packet);
        uint8 notifyType = 0;
        std::string name;
        std::string target;
        pkt >> notifyType >> name >> target;

        EXPECT_EQ(notifyType, uint8(CHAT_PLAYER_NOT_FOUND_NOTICE));
        EXPECT_EQ(name, channelName);
        EXPECT_EQ(target, "Nosuchchar");
        EXPECT_EQ(pkt.rpos(), pkt.size());
    }
}
