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
#include "ObjectGuid.h"
#include "Opcodes.h"
#include "RBAC.h"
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
struct CapturedOwnerPacket
{
    WorldSession* Session = nullptr;
    WorldPacket Packet;
};

class ChannelOwnerCapture : public ServerScript
{
public:
    ChannelOwnerCapture() : ServerScript("ChannelOwnerCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (!Tracking)
            return;

        uint16 const opcode = packet.GetOpcode();
        if (opcode != SMSG_CHANNEL_NOTIFY && opcode != SMSG_USERLIST_UPDATE)
            return;

        Sent.push_back(CapturedOwnerPacket{ session, packet });
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new ChannelOwnerCapture();
    }

    inline static ChannelOwnerCapture* Instance = nullptr;
    inline static bool Tracking = false;
    inline static std::vector<CapturedOwnerPacket> Sent;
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

WorldPacket MakeChannelTargetPacket(Opcodes opcode, std::string const& channelName, std::string const& targetName)
{
    WorldPacket pkt(opcode, channelName.size() + 1 + targetName.size() + 1);
    pkt << channelName;
    pkt << targetName;
    return pkt;
}

void ExpectModeChange(WorldPacket const& raw, std::string const& expectedChannel, ObjectGuid expectedGuid,
    uint8 expectedOldFlags, uint8 expectedNewFlags)
{
    ASSERT_EQ(raw.GetOpcode(), SMSG_CHANNEL_NOTIFY);
    WorldPacket pkt(raw);
    uint8 notifyType = 0;
    std::string channelName;
    ObjectGuid guid;
    uint8 oldFlags = 0;
    uint8 newFlags = 0;
    pkt >> notifyType >> channelName >> guid >> oldFlags >> newFlags;

    EXPECT_EQ(notifyType, uint8(CHAT_MODE_CHANGE_NOTICE));
    EXPECT_EQ(channelName, expectedChannel);
    EXPECT_EQ(guid, expectedGuid);
    EXPECT_EQ(oldFlags, expectedOldFlags);
    EXPECT_EQ(newFlags, expectedNewFlags);
    EXPECT_EQ(pkt.rpos(), pkt.size());
}

void ExpectOwnerChanged(WorldPacket const& raw, std::string const& expectedChannel, ObjectGuid expectedGuid)
{
    ASSERT_EQ(raw.GetOpcode(), SMSG_CHANNEL_NOTIFY);
    WorldPacket pkt(raw);
    uint8 notifyType = 0;
    std::string channelName;
    ObjectGuid guid;
    pkt >> notifyType >> channelName >> guid;

    EXPECT_EQ(notifyType, uint8(CHAT_OWNER_CHANGED_NOTICE));
    EXPECT_EQ(channelName, expectedChannel);
    EXPECT_EQ(guid, expectedGuid);
    EXPECT_EQ(pkt.rpos(), pkt.size());
}

void ExpectUserListUpdate(WorldPacket const& raw, std::string const& expectedChannel, ObjectGuid expectedGuid,
    uint8 expectedFlags)
{
    ASSERT_EQ(raw.GetOpcode(), SMSG_USERLIST_UPDATE);
    WorldPacket pkt(raw);
    ObjectGuid guid;
    uint8 flags = 0;
    uint8 channelFlags = 0;
    uint32 count = 0;
    std::string channelName;
    pkt >> guid >> flags >> channelFlags >> count >> channelName;

    EXPECT_EQ(guid, expectedGuid);
    EXPECT_EQ(flags, expectedFlags);
    EXPECT_EQ(channelName, expectedChannel);
    EXPECT_EQ(pkt.rpos(), pkt.size());
}

class ChannelOwnerChangeTest : public IntegrationTestFixture
{
protected:
    static void SetUpTestSuite()
    {
        ChannelOwnerCapture::EnsureRegistered();
    }

    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        OldOwner = CreateChannelMember(9981, "Ownerold");
        NewOwner = CreateChannelMember(9982, "Ownernew");
        ThirdMember = CreateChannelMember(9983, "Ownerthird");

        ChannelOwnerCapture::Sent.clear();
        ChannelOwnerCapture::Tracking = true;
    }

    void TearDown() override
    {
        ChannelOwnerCapture::Tracking = false;
        ChannelOwnerCapture::Sent.clear();

        CleanupChannelMember(OldOwner);
        CleanupChannelMember(NewOwner);
        CleanupChannelMember(ThirdMember);
        OldOwner = nullptr;
        NewOwner = nullptr;
        ThirdMember = nullptr;

        for (std::string const& name : ChannelsToCleanup)
            if (ChannelMgr* mgr = ChannelMgr::forTeam(TEAM_ALLIANCE))
                mgr->LeftChannel(name);

        ChannelsToCleanup.clear();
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

    static void GrantPermission(TestPlayer* player, uint32 permission)
    {
        auto& perms = const_cast<rbac::RBACPermissionContainer&>(player->GetSession()->GetRBACData()->GetPermissions());
        perms.insert(permission);
    }

    static std::vector<WorldPacket> PacketsFor(WorldSession* session)
    {
        std::vector<WorldPacket> result;
        for (CapturedOwnerPacket const& entry : ChannelOwnerCapture::Sent)
            if (entry.Session == session)
                result.push_back(entry.Packet);

        return result;
    }

    TestPlayer* OldOwner = nullptr;
    TestPlayer* NewOwner = nullptr;
    TestPlayer* ThirdMember = nullptr;
    std::vector<std::string> ChannelsToCleanup;
};
}

// cppcheck-suppress syntaxError
TEST_F(ChannelOwnerChangeTest, OwnerTransferSendsModeChangesUserListUpdatesAndOwnerChangedInOrder)
{
    std::string const channelName = "ownerchangeorder";
    ChannelsToCleanup.push_back(channelName);

    WorldPacket joinOld = MakeJoinCustomChannelPacket(channelName);
    OldOwner->GetSession()->HandleJoinChannel(joinOld);

    WorldPacket joinNew = MakeJoinCustomChannelPacket(channelName);
    NewOwner->GetSession()->HandleJoinChannel(joinNew);

    WorldPacket joinThird = MakeJoinCustomChannelPacket(channelName);
    ThirdMember->GetSession()->HandleJoinChannel(joinThird);

    ChannelMgr* cMgr = ChannelMgr::forTeam(TEAM_ALLIANCE);
    ASSERT_NE(cMgr, nullptr);
    Channel* channel = cMgr->GetChannel(channelName, OldOwner, false);
    ASSERT_NE(channel, nullptr);
    channel->AddWatching(OldOwner);
    channel->AddWatching(NewOwner);
    channel->AddWatching(ThirdMember);

    ChannelOwnerCapture::Sent.clear();
    WorldPacket setOwner = MakeChannelTargetPacket(CMSG_CHANNEL_SET_OWNER, channelName, NewOwner->GetName());
    OldOwner->GetSession()->HandleChannelSetOwner(setOwner);

    uint8 const voiced = MEMBER_FLAG_VOICED;
    uint8 const modVoiced = MEMBER_FLAG_MODERATOR | MEMBER_FLAG_VOICED;
    uint8 const ownerModVoiced = MEMBER_FLAG_OWNER | MEMBER_FLAG_MODERATOR | MEMBER_FLAG_VOICED;

    for (TestPlayer* recipient : { OldOwner, NewOwner, ThirdMember })
    {
        auto const packets = PacketsFor(recipient->GetSession());
        ASSERT_EQ(packets.size(), 6u) << recipient->GetName();

        ExpectModeChange(packets[0], channelName, NewOwner->GetGUID(), voiced, modVoiced);
        ExpectModeChange(packets[1], channelName, OldOwner->GetGUID(), ownerModVoiced, modVoiced);
        ExpectUserListUpdate(packets[2], channelName, OldOwner->GetGUID(), modVoiced);
        ExpectModeChange(packets[3], channelName, NewOwner->GetGUID(), modVoiced, ownerModVoiced);
        ExpectUserListUpdate(packets[4], channelName, NewOwner->GetGUID(), ownerModVoiced);
        ExpectOwnerChanged(packets[5], channelName, NewOwner->GetGUID());
    }
}

// cppcheck-suppress syntaxError
TEST_F(ChannelOwnerChangeTest, OwnerTransferToExistingModeratorSkipsModeratorModeChange)
{
    std::string const channelName = "ownerchangemod";
    ChannelsToCleanup.push_back(channelName);

    WorldPacket joinOld = MakeJoinCustomChannelPacket(channelName);
    OldOwner->GetSession()->HandleJoinChannel(joinOld);

    WorldPacket joinNew = MakeJoinCustomChannelPacket(channelName);
    NewOwner->GetSession()->HandleJoinChannel(joinNew);

    WorldPacket joinThird = MakeJoinCustomChannelPacket(channelName);
    ThirdMember->GetSession()->HandleJoinChannel(joinThird);

    WorldPacket promoteNew = MakeChannelTargetPacket(CMSG_CHANNEL_MODERATOR, channelName, NewOwner->GetName());
    OldOwner->GetSession()->HandleChannelModerator(promoteNew);

    ChannelMgr* cMgr = ChannelMgr::forTeam(TEAM_ALLIANCE);
    ASSERT_NE(cMgr, nullptr);
    Channel* channel = cMgr->GetChannel(channelName, OldOwner, false);
    ASSERT_NE(channel, nullptr);
    channel->AddWatching(OldOwner);
    channel->AddWatching(NewOwner);
    channel->AddWatching(ThirdMember);

    ChannelOwnerCapture::Sent.clear();
    WorldPacket setOwner = MakeChannelTargetPacket(CMSG_CHANNEL_SET_OWNER, channelName, NewOwner->GetName());
    OldOwner->GetSession()->HandleChannelSetOwner(setOwner);

    uint8 const modVoiced = MEMBER_FLAG_MODERATOR | MEMBER_FLAG_VOICED;
    uint8 const ownerModVoiced = MEMBER_FLAG_OWNER | MEMBER_FLAG_MODERATOR | MEMBER_FLAG_VOICED;

    for (TestPlayer* recipient : { OldOwner, NewOwner, ThirdMember })
    {
        auto const packets = PacketsFor(recipient->GetSession());
        ASSERT_EQ(packets.size(), 5u) << recipient->GetName();

        ExpectModeChange(packets[0], channelName, OldOwner->GetGUID(), ownerModVoiced, modVoiced);
        ExpectUserListUpdate(packets[1], channelName, OldOwner->GetGUID(), modVoiced);
        ExpectModeChange(packets[2], channelName, NewOwner->GetGUID(), modVoiced, ownerModVoiced);
        ExpectUserListUpdate(packets[3], channelName, NewOwner->GetGUID(), ownerModVoiced);
        ExpectOwnerChanged(packets[4], channelName, NewOwner->GetGUID());
    }
}

// cppcheck-suppress syntaxError
TEST_F(ChannelOwnerChangeTest, OwnerTransferToSilentGmNotifiesOldOwnerWithoutLeakingGm)
{
    ON_CALL(*GetWorldMock(), getBoolConfig(CONFIG_SILENTLY_GM_JOIN_TO_CHANNEL)).WillByDefault(Return(true));
    GrantPermission(NewOwner, rbac::RBAC_PERM_SILENTLY_JOIN_CHANNEL);

    std::string const channelName = "ownerchangesilentgm";
    ChannelsToCleanup.push_back(channelName);

    WorldPacket joinOld = MakeJoinCustomChannelPacket(channelName);
    OldOwner->GetSession()->HandleJoinChannel(joinOld);

    WorldPacket joinNew = MakeJoinCustomChannelPacket(channelName);
    NewOwner->GetSession()->HandleJoinChannel(joinNew);

    WorldPacket joinThird = MakeJoinCustomChannelPacket(channelName);
    ThirdMember->GetSession()->HandleJoinChannel(joinThird);

    ChannelMgr* cMgr = ChannelMgr::forTeam(TEAM_ALLIANCE);
    ASSERT_NE(cMgr, nullptr);
    Channel* channel = cMgr->GetChannel(channelName, OldOwner, false);
    ASSERT_NE(channel, nullptr);
    channel->AddWatching(OldOwner);
    channel->AddWatching(NewOwner);
    channel->AddWatching(ThirdMember);

    ChannelOwnerCapture::Sent.clear();
    WorldPacket setOwner = MakeChannelTargetPacket(CMSG_CHANNEL_SET_OWNER, channelName, NewOwner->GetName());
    OldOwner->GetSession()->HandleChannelSetOwner(setOwner);

    uint8 const modVoiced = MEMBER_FLAG_MODERATOR | MEMBER_FLAG_VOICED;
    uint8 const ownerModVoiced = MEMBER_FLAG_OWNER | MEMBER_FLAG_MODERATOR | MEMBER_FLAG_VOICED;

    for (TestPlayer* recipient : { OldOwner, NewOwner, ThirdMember })
    {
        auto const packets = PacketsFor(recipient->GetSession());
        ASSERT_EQ(packets.size(), 2u) << recipient->GetName();

        ExpectModeChange(packets[0], channelName, OldOwner->GetGUID(), ownerModVoiced, modVoiced);
        ExpectUserListUpdate(packets[1], channelName, OldOwner->GetGUID(), modVoiced);
    }
}

// cppcheck-suppress syntaxError
TEST_F(ChannelOwnerChangeTest, SilentGmOwnerHandoverOnJoinKeepsGmHiddenAndOrdersModeChangeFirst)
{
    ON_CALL(*GetWorldMock(), getBoolConfig(CONFIG_SILENTLY_GM_JOIN_TO_CHANNEL)).WillByDefault(Return(true));
    GrantPermission(OldOwner, rbac::RBAC_PERM_SILENTLY_JOIN_CHANNEL);
    GrantPermission(OldOwner, rbac::RBAC_PERM_CHANGE_CHANNEL_NOT_MODERATOR);

    std::string const channelName = "ownersilentgmhandover";
    ChannelsToCleanup.push_back(channelName);

    WorldPacket joinGm = MakeJoinCustomChannelPacket(channelName);
    OldOwner->GetSession()->HandleJoinChannel(joinGm);

    ChannelMgr* cMgr = ChannelMgr::forTeam(TEAM_ALLIANCE);
    ASSERT_NE(cMgr, nullptr);
    Channel* channel = cMgr->GetChannel(channelName, OldOwner, false);
    ASSERT_NE(channel, nullptr);
    channel->AddWatching(OldOwner);

    ChannelOwnerCapture::Sent.clear();
    WorldPacket joinNew = MakeJoinCustomChannelPacket(channelName);
    NewOwner->GetSession()->HandleJoinChannel(joinNew);

    uint8 const modVoiced = MEMBER_FLAG_MODERATOR | MEMBER_FLAG_VOICED;
    uint8 const ownerModVoiced = MEMBER_FLAG_OWNER | MEMBER_FLAG_MODERATOR | MEMBER_FLAG_VOICED;

    auto const gmPackets = PacketsFor(OldOwner->GetSession());
    ASSERT_EQ(gmPackets.size(), 3u);
    {
        WorldPacket pkt(gmPackets[0]);
        uint8 notifyType = 0;
        std::string name;
        ObjectGuid joinedGuid;
        pkt >> notifyType >> name >> joinedGuid;
        EXPECT_EQ(notifyType, uint8(CHAT_JOINED_NOTICE));
        EXPECT_EQ(name, channelName);
        EXPECT_EQ(joinedGuid, NewOwner->GetGUID());
    }
    ExpectModeChange(gmPackets[1], channelName, NewOwner->GetGUID(), modVoiced, ownerModVoiced);
    ExpectUserListUpdate(gmPackets[2], channelName, NewOwner->GetGUID(), ownerModVoiced);

    auto const newOwnerPackets = PacketsFor(NewOwner->GetSession());
    ASSERT_EQ(newOwnerPackets.size(), 2u);
    {
        WorldPacket pkt(newOwnerPackets[0]);
        uint8 notifyType = 0;
        std::string name;
        pkt >> notifyType >> name;
        EXPECT_EQ(notifyType, uint8(CHAT_YOU_JOINED_NOTICE));
        EXPECT_EQ(name, channelName);
    }
    ExpectModeChange(newOwnerPackets[1], channelName, NewOwner->GetGUID(), modVoiced, ownerModVoiced);
}
