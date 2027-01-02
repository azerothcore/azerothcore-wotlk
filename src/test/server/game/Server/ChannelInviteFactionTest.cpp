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
#include "WorldConfig.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include <string>
#include <unordered_set>
#include <vector>

namespace
{
struct CapturedChannelPacket
{
    WorldSession* Session = nullptr;
    WorldPacket Packet;
};

class ChannelInviteCapture : public ServerScript
{
public:
    ChannelInviteCapture() : ServerScript("ChannelInviteCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (!Tracking)
            return;

        uint16 const opcode = packet.GetOpcode();
        if (opcode != SMSG_CHANNEL_NOTIFY && opcode != SMSG_CHANNEL_LIST)
            return;

        Sent.push_back(CapturedChannelPacket{ session, packet });
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new ChannelInviteCapture();
    }

    inline static ChannelInviteCapture* Instance = nullptr;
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

WorldPacket MakeChannelInvitePacket(std::string const& channelName, std::string const& targetName)
{
    WorldPacket pkt(CMSG_CHANNEL_INVITE, channelName.size() + 1 + targetName.size() + 1);
    pkt << channelName;
    pkt << targetName;
    return pkt;
}

WorldPacket MakeChannelListPacket(std::string const& channelName)
{
    WorldPacket pkt(CMSG_CHANNEL_LIST, channelName.size() + 1);
    pkt << channelName;
    return pkt;
}

class ChannelInviteFactionTest : public IntegrationTestFixture
{
protected:
    static void SetUpTestSuite()
    {
        ChannelInviteCapture::EnsureRegistered();
    }

    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        AlliancePlayer = CreateChannelMember(9911, "Allyinviter", TEAM_ALLIANCE, RACE_HUMAN);
        HordePlayer = CreateChannelMember(9912, "Hordeinvitee", TEAM_HORDE, RACE_ORC);

        ChannelInviteCapture::Sent.clear();
        ChannelInviteCapture::Tracking = true;
    }

    void TearDown() override
    {
        ChannelInviteCapture::Tracking = false;
        ChannelInviteCapture::Sent.clear();

        CleanupChannelMember(AlliancePlayer);
        CleanupChannelMember(HordePlayer);
        AlliancePlayer = nullptr;
        HordePlayer = nullptr;

        for (std::string const& name : ChannelsToCleanup)
        {
            if (ChannelMgr* mgr = ChannelMgr::forTeam(TEAM_ALLIANCE))
                mgr->LeftChannel(name);

            if (ChannelMgr* mgr = ChannelMgr::forTeam(TEAM_HORDE))
                mgr->LeftChannel(name);
        }

        ChannelsToCleanup.clear();
        IntegrationTestFixture::TearDown();
    }

    TestPlayer* CreateChannelMember(ObjectGuid::LowType guidLow, std::string const& name, TeamId team, Races race)
    {
        auto* session = new WorldSession(guidLow, std::string(name), 0, nullptr, SEC_PLAYER,
            EXPANSION_WRATH_OF_THE_LICH_KING, 0, LOCALE_enUS, 0, false, false, 0);
        session->InitRBACDataForTest();

        auto* player = new TestPlayer(session);
        player->ForceInitValues(guidLow);
        player->SetName(name);
        player->setTeamId(team);
        session->SetPlayer(player);
        player->SetSession(session);
        player->SetMap(GetTestMap());
        player->AddToWorld();

        PlayerSocial* social = sSocialMgr->LoadFromDB(nullptr, player->GetGUID());
        player->SetSocialForTest(social);

        sCharacterCache->AddCharacterCacheEntry(player->GetGUID(), guidLow, name, GENDER_MALE, race, CLASS_PRIEST, 80);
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
        for (CapturedChannelPacket const& entry : ChannelInviteCapture::Sent)
            if (entry.Session == session && entry.Packet.GetOpcode() == opcode)
                matches.push_back(entry);

        return matches;
    }

    TestPlayer* AlliancePlayer = nullptr;
    TestPlayer* HordePlayer = nullptr;
    std::vector<std::string> ChannelsToCleanup;
};
}

// With cross-faction channels enabled, inviting a player of the opposite faction succeeds and
// joining by the invited channel name places both players in the same channel.
// cppcheck-suppress syntaxError
TEST_F(ChannelInviteFactionTest, CrossFactionInviteAndJoinShareChannelWhenAllowed)
{
    ON_CALL(*GetWorldMock(), getBoolConfig(CONFIG_ALLOW_TWO_SIDE_INTERACTION_CHANNEL))
        .WillByDefault(Return(true));

    std::string const channelName = "crossfactioninvite";
    ChannelsToCleanup.push_back(channelName);

    WorldPacket joinAlly = MakeJoinCustomChannelPacket(channelName);
    AlliancePlayer->GetSession()->HandleJoinChannel(joinAlly);

    ChannelInviteCapture::Sent.clear();
    WorldPacket invitePkt = MakeChannelInvitePacket(channelName, HordePlayer->GetName());
    AlliancePlayer->GetSession()->HandleChannelInvite(invitePkt);

    auto const inviterNotifies = FindPackets(AlliancePlayer->GetSession(), SMSG_CHANNEL_NOTIFY);
    ASSERT_EQ(inviterNotifies.size(), 1u);
    {
        WorldPacket pkt(inviterNotifies[0].Packet);
        uint8 notifyType = 0;
        std::string notifiedChannel;
        std::string invitedName;
        pkt >> notifyType >> notifiedChannel >> invitedName;

        EXPECT_EQ(notifyType, uint8(CHAT_PLAYER_INVITED_NOTICE));
        EXPECT_EQ(notifiedChannel, channelName);
        EXPECT_EQ(invitedName, HordePlayer->GetName());
    }

    auto const inviteeNotifies = FindPackets(HordePlayer->GetSession(), SMSG_CHANNEL_NOTIFY);
    ASSERT_EQ(inviteeNotifies.size(), 1u);
    {
        WorldPacket pkt(inviteeNotifies[0].Packet);
        uint8 notifyType = 0;
        std::string notifiedChannel;
        ObjectGuid inviterGuid;
        pkt >> notifyType >> notifiedChannel >> inviterGuid;

        EXPECT_EQ(notifyType, uint8(CHAT_INVITE_NOTICE));
        EXPECT_EQ(notifiedChannel, channelName);
        EXPECT_EQ(inviterGuid, AlliancePlayer->GetGUID());
    }

    WorldPacket joinHorde = MakeJoinCustomChannelPacket(channelName);
    HordePlayer->GetSession()->HandleJoinChannel(joinHorde);

    ChannelInviteCapture::Sent.clear();
    WorldPacket listPkt = MakeChannelListPacket(channelName);
    AlliancePlayer->GetSession()->HandleChannelList(listPkt);

    auto const lists = FindPackets(AlliancePlayer->GetSession(), SMSG_CHANNEL_LIST);
    ASSERT_EQ(lists.size(), 1u);
    {
        WorldPacket pkt(lists[0].Packet);
        uint8 display = 0;
        std::string name;
        uint8 flags = 0;
        uint32 count = 0;
        pkt >> display >> name >> flags >> count;

        EXPECT_EQ(name, channelName);
        EXPECT_EQ(count, 2u);

        std::unordered_set<ObjectGuid> members;
        for (uint32 i = 0; i < count; ++i)
        {
            ObjectGuid guid;
            uint8 memberFlags = 0;
            pkt >> guid >> memberFlags;
            members.insert(guid);
        }

        EXPECT_TRUE(members.contains(AlliancePlayer->GetGUID()));
        EXPECT_TRUE(members.contains(HordePlayer->GetGUID()));
    }

    // With cross-faction channels disabled, opposite-faction invites remain rejected
    ON_CALL(*GetWorldMock(), getBoolConfig(CONFIG_ALLOW_TWO_SIDE_INTERACTION_CHANNEL))
        .WillByDefault(Return(false));

    std::string const separateChannel = "separatefactioninvite";
    ChannelsToCleanup.push_back(separateChannel);

    WorldPacket joinSeparate = MakeJoinCustomChannelPacket(separateChannel);
    AlliancePlayer->GetSession()->HandleJoinChannel(joinSeparate);

    ChannelInviteCapture::Sent.clear();
    WorldPacket blockedInvite = MakeChannelInvitePacket(separateChannel, HordePlayer->GetName());
    AlliancePlayer->GetSession()->HandleChannelInvite(blockedInvite);

    auto const blockedNotifies = FindPackets(AlliancePlayer->GetSession(), SMSG_CHANNEL_NOTIFY);
    ASSERT_EQ(blockedNotifies.size(), 1u);
    {
        WorldPacket pkt(blockedNotifies[0].Packet);
        uint8 notifyType = 0;
        std::string notifiedChannel;
        pkt >> notifyType >> notifiedChannel;

        EXPECT_EQ(notifyType, uint8(CHAT_INVITE_WRONG_FACTION_NOTICE));
        EXPECT_EQ(notifiedChannel, separateChannel);
    }

    EXPECT_TRUE(FindPackets(HordePlayer->GetSession(), SMSG_CHANNEL_NOTIFY).empty());
}
