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
#include "CharacterCache.h"
#include "DatabaseEnv.h"
#include "ObjectAccessor.h"
#include "Opcodes.h"
#include "ScriptDefines/ServerScript.h"
#include "SocialMgr.h"
#include "WorldConfig.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include <string>
#include <utility>
#include <vector>

namespace
{
struct CapturedPacket
{
    WorldSession* Session;
    WorldPacket Packet;
};

size_t DrainQueuedCharacterOperations()
{
    size_t count = 0;
    while (SQLOperation* op = CharacterDatabase.PopQueuedOperationForTest())
    {
        ++count;
        delete op;
    }

    return count;
}

class FriendStatusCapture : public ServerScript
{
public:
    FriendStatusCapture() : ServerScript("FriendStatusCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (!Capturing || (packet.GetOpcode() != SMSG_FRIEND_STATUS && packet.GetOpcode() != SMSG_CONTACT_LIST))
            return;

        Sent.push_back(CapturedPacket{ session, packet });
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new FriendStatusCapture();
    }

    inline static FriendStatusCapture* Instance = nullptr;
    inline static bool Capturing = false;
    inline static std::vector<CapturedPacket> Sent;
};

class FriendStatusTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        FriendStatusCapture::EnsureRegistered();

        CharacterDatabase.InitPreparedStatementSizesForTest(MAX_CHARACTERDATABASE_STATEMENTS, 32);
        DrainQueuedCharacterOperations();

        Viewer = CreateTestPlayer(9251, "FriendViewer");
        ViewerSocial = sSocialMgr->LoadFromDB(nullptr, Viewer->GetGUID());
        Viewer->SetSocialForTest(ViewerSocial);

        FriendStatusCapture::Sent.clear();
        FriendStatusCapture::Capturing = true;
    }

    void TearDown() override
    {
        FriendStatusCapture::Capturing = false;
        FriendStatusCapture::Sent.clear();

        for (TestPlayer* player : _addedPlayers)
            ObjectAccessor::RemoveObject<Player>(player);
        _addedPlayers.clear();

        for (TestPlayer* player : _socialPlayers)
        {
            player->SetSocialForTest(nullptr);
            sSocialMgr->RemovePlayerSocial(player->GetGUID());
            if (player->IsInWorld())
                player->RemoveFromWorld();
        }
        _socialPlayers.clear();

        for (auto const& [guid, name] : _cachedChars)
            sCharacterCache->DeleteCharacterCacheEntry(guid, name);
        _cachedChars.clear();

        Viewer->SetSocialForTest(nullptr);
        sSocialMgr->RemovePlayerSocial(Viewer->GetGUID());

        DrainQueuedCharacterOperations();

        IntegrationTestFixture::TearDown();
    }

    TestPlayer* CreateSocialTestPlayer(ObjectGuid::LowType guidLow, std::string const& name,
                                       uint32 accountId, uint32 recruiterId, bool isRecruiter,
                                       AccountTypes security = SEC_PLAYER)
    {
        auto* session = new WorldSession(accountId, std::string(name), 0, nullptr, security,
            EXPANSION_WRATH_OF_THE_LICH_KING, 0, LOCALE_enUS, recruiterId, isRecruiter, false, 0);
        session->InitRBACDataForTest();

        auto* player = new TestPlayer(session);
        player->ForceInitValues(guidLow);
        session->SetPlayer(player);
        player->SetSession(session);
        player->SetMap(GetTestMap());
        player->setTeamId(TEAM_ALLIANCE);
        player->AddToWorld();

        PlayerSocial* social = sSocialMgr->LoadFromDB(nullptr, player->GetGUID());
        player->SetSocialForTest(social);
        _socialPlayers.push_back(player);

        ObjectAccessor::AddObject<Player>(player);
        _addedPlayers.push_back(player);

        return player;
    }

    void RegisterCharacterCache(ObjectGuid const& guid, uint32 accountId, std::string const& name, uint8 race)
    {
        sCharacterCache->AddCharacterCacheEntry(guid, accountId, name, GENDER_MALE, race, CLASS_PRIEST, 80);
        _cachedChars.emplace_back(guid, name);
    }

    static std::vector<CapturedPacket> FindPackets(WorldSession* session, uint16 opcode)
    {
        std::vector<CapturedPacket> matches;
        for (CapturedPacket const& entry : FriendStatusCapture::Sent)
            if (entry.Session == session && entry.Packet.GetOpcode() == opcode)
                matches.push_back(entry);

        return matches;
    }

    TestPlayer* Viewer = nullptr;
    PlayerSocial* ViewerSocial = nullptr;

private:
    std::vector<TestPlayer*> _addedPlayers;
    std::vector<TestPlayer*> _socialPlayers;
    std::vector<std::pair<ObjectGuid, std::string>> _cachedChars;
};
}

// cppcheck-suppress syntaxError
TEST_F(FriendStatusTest, OfflineFriendAddedStatusIncludesNote)
{
    ObjectGuid const offlineGuid = ObjectGuid::Create<HighGuid::Player>(9252);
    ViewerSocial->SetSocialEntryForTest(offlineGuid, SOCIAL_FLAG_FRIEND, "Raid healer");

    sSocialMgr->SendFriendStatus(Viewer, FRIEND_ADDED_OFFLINE, offlineGuid, false);

    ASSERT_EQ(FriendStatusCapture::Sent.size(), 1u);
    EXPECT_EQ(FriendStatusCapture::Sent[0].Session, Viewer->GetSession());

    WorldPacket response(FriendStatusCapture::Sent[0].Packet);
    uint8 status = 0;
    ObjectGuid guid;
    std::string note;
    response >> status >> guid >> note;

    EXPECT_EQ(status, uint8(FRIEND_ADDED_OFFLINE));
    EXPECT_EQ(guid, offlineGuid);
    EXPECT_EQ(note, "Raid healer");
    EXPECT_EQ(response.rpos(), response.size());
}

// cppcheck-suppress syntaxError
TEST_F(FriendStatusTest, OnlineGMFriendAddedOfflineStatusIncludesNote)
{
    TestPlayer* gmFriend = CreateTestPlayer(9253, "GmFriend", SEC_GAMEMASTER);
    ObjectAccessor::AddObject<Player>(gmFriend);
    ViewerSocial->SetSocialEntryForTest(gmFriend->GetGUID(), SOCIAL_FLAG_FRIEND, "GM contact");

    sSocialMgr->SendFriendStatus(Viewer, FRIEND_ADDED_OFFLINE, gmFriend->GetGUID(), false);

    ObjectAccessor::RemoveObject<Player>(gmFriend);

    ASSERT_EQ(FriendStatusCapture::Sent.size(), 1u);
    EXPECT_EQ(FriendStatusCapture::Sent[0].Session, Viewer->GetSession());

    WorldPacket response(FriendStatusCapture::Sent[0].Packet);
    uint8 status = 0;
    ObjectGuid guid;
    std::string note;
    response >> status >> guid >> note;

    EXPECT_EQ(status, uint8(FRIEND_ADDED_OFFLINE));
    EXPECT_EQ(guid, gmFriend->GetGUID());
    EXPECT_EQ(note, "GM contact");
    EXPECT_EQ(response.rpos(), response.size());
}

// cppcheck-suppress syntaxError
TEST_F(FriendStatusTest, AddFriendUnknownNameSendsNotFound)
{
    WorldPacket recv(CMSG_ADD_FRIEND, 32);
    recv << std::string("NoSuchFriend") << std::string("note");

    Viewer->GetSession()->HandleAddFriendOpcode(recv);

    ASSERT_EQ(FriendStatusCapture::Sent.size(), 1u);
    EXPECT_EQ(FriendStatusCapture::Sent[0].Session, Viewer->GetSession());

    WorldPacket response(FriendStatusCapture::Sent[0].Packet);
    EXPECT_EQ(response.size(), 9u);

    uint8 status = 0;
    ObjectGuid guid;
    response >> status >> guid;

    EXPECT_EQ(status, uint8(FRIEND_NOT_FOUND));
    EXPECT_EQ(guid, ObjectGuid::Empty);
    EXPECT_EQ(response.rpos(), response.size());
}

// cppcheck-suppress syntaxError
TEST_F(FriendStatusTest, AddFriendInvalidNameSendsNotFound)
{
    WorldPacket recv(CMSG_ADD_FRIEND, 32);
    recv << std::string("Bad Name") << std::string("");

    Viewer->GetSession()->HandleAddFriendOpcode(recv);

    ASSERT_EQ(FriendStatusCapture::Sent.size(), 1u);
    EXPECT_EQ(FriendStatusCapture::Sent[0].Session, Viewer->GetSession());

    WorldPacket response(FriendStatusCapture::Sent[0].Packet);
    EXPECT_EQ(response.size(), 9u);

    uint8 status = 0;
    ObjectGuid guid;
    response >> status >> guid;

    EXPECT_EQ(status, uint8(FRIEND_NOT_FOUND));
    EXPECT_EQ(guid, ObjectGuid::Empty);
    EXPECT_EQ(response.rpos(), response.size());
}

// cppcheck-suppress syntaxError
TEST_F(FriendStatusTest, AddIgnoreUnknownNameSendsNotFound)
{
    WorldPacket recv(CMSG_ADD_IGNORE, 32);
    recv << std::string("NoSuchIgnore");

    Viewer->GetSession()->HandleAddIgnoreOpcode(recv);

    ASSERT_EQ(FriendStatusCapture::Sent.size(), 1u);
    EXPECT_EQ(FriendStatusCapture::Sent[0].Session, Viewer->GetSession());

    WorldPacket response(FriendStatusCapture::Sent[0].Packet);
    EXPECT_EQ(response.size(), 9u);

    uint8 status = 0;
    ObjectGuid guid;
    response >> status >> guid;

    EXPECT_EQ(status, uint8(FRIEND_IGNORE_NOT_FOUND));
    EXPECT_EQ(guid, ObjectGuid::Empty);
    EXPECT_EQ(response.rpos(), response.size());
}

// cppcheck-suppress syntaxError
TEST_F(FriendStatusTest, AddIgnoreInvalidNameSendsNotFound)
{
    WorldPacket recv(CMSG_ADD_IGNORE, 32);
    recv << std::string("Bad Name");

    Viewer->GetSession()->HandleAddIgnoreOpcode(recv);

    ASSERT_EQ(FriendStatusCapture::Sent.size(), 1u);
    EXPECT_EQ(FriendStatusCapture::Sent[0].Session, Viewer->GetSession());

    WorldPacket response(FriendStatusCapture::Sent[0].Packet);
    EXPECT_EQ(response.size(), 9u);

    uint8 status = 0;
    ObjectGuid guid;
    response >> status >> guid;

    EXPECT_EQ(status, uint8(FRIEND_IGNORE_NOT_FOUND));
    EXPECT_EQ(guid, ObjectGuid::Empty);
    EXPECT_EQ(response.rpos(), response.size());
}

// cppcheck-suppress syntaxError
TEST_F(FriendStatusTest, AddFriendAlreadyFriendPreservesNote)
{
    ON_CALL(*GetWorldMock(), getBoolConfig(CONFIG_ALLOW_GM_FRIEND)).WillByDefault(Return(true));
    Viewer->setTeamId(TEAM_ALLIANCE);

    ObjectGuid const friendGuid = ObjectGuid::Create<HighGuid::Player>(9260);
    RegisterCharacterCache(friendGuid, 9260, "Alreadyfriend", RACE_HUMAN);
    ViewerSocial->SetSocialEntryForTest(friendGuid, SOCIAL_FLAG_FRIEND, "keep");

    DrainQueuedCharacterOperations();

    WorldPacket recv(CMSG_ADD_FRIEND, 32);
    recv << std::string("Alreadyfriend") << std::string("");

    Viewer->GetSession()->HandleAddFriendOpcode(recv);

    auto const statusPackets = FindPackets(Viewer->GetSession(), SMSG_FRIEND_STATUS);
    ASSERT_EQ(statusPackets.size(), 1u);

    WorldPacket response(statusPackets[0].Packet);
    uint8 status = 0;
    ObjectGuid guid;
    response >> status >> guid;

    EXPECT_EQ(status, uint8(FRIEND_ALREADY));
    EXPECT_EQ(guid, friendGuid);
    EXPECT_EQ(response.rpos(), response.size());

    EXPECT_EQ(DrainQueuedCharacterOperations(), 0u);

    FriendInfo fi;
    sSocialMgr->GetFriendInfo(Viewer, friendGuid, fi);
    EXPECT_EQ(fi.Note, "keep");
}

// cppcheck-suppress syntaxError
TEST_F(FriendStatusTest, RafFlagSetForOnlineLinkedAccountsOnly)
{
    TestPlayer* recruiter = CreateSocialTestPlayer(9261, "RafRecruiter", 1001, 0, true);
    TestPlayer* recruit = CreateSocialTestPlayer(9262, "RafRecruit", 1002, 1001, false);
    TestPlayer* other = CreateSocialTestPlayer(9263, "NonRafFriend", 1003, 0, false);

    FriendInfo fi;
    sSocialMgr->GetFriendInfo(recruiter, recruit->GetGUID(), fi);
    EXPECT_EQ(uint8(fi.Status), uint8(FRIEND_STATUS_ONLINE | FRIEND_STATUS_RAF));

    sSocialMgr->GetFriendInfo(recruit, recruiter->GetGUID(), fi);
    EXPECT_EQ(uint8(fi.Status), uint8(FRIEND_STATUS_ONLINE | FRIEND_STATUS_RAF));

    sSocialMgr->GetFriendInfo(other, recruit->GetGUID(), fi);
    EXPECT_EQ(uint8(fi.Status), uint8(FRIEND_STATUS_ONLINE));

    // RAF bit stays set when the friend is AFK or DND
    recruit->ToggleAFK();
    sSocialMgr->GetFriendInfo(recruiter, recruit->GetGUID(), fi);
    EXPECT_EQ(uint8(fi.Status), uint8(FRIEND_STATUS_AFK | FRIEND_STATUS_RAF));

    recruit->ToggleAFK();
    recruit->ToggleDND();
    sSocialMgr->GetFriendInfo(recruiter, recruit->GetGUID(), fi);
    EXPECT_EQ(uint8(fi.Status), uint8(FRIEND_STATUS_DND | FRIEND_STATUS_RAF));

    // Offline RAF friend must stay FRIEND_STATUS_OFFLINE (0), never 0x08
    ObjectAccessor::RemoveObject<Player>(recruit);
    sSocialMgr->GetFriendInfo(recruiter, recruit->GetGUID(), fi);
    EXPECT_EQ(uint8(fi.Status), uint8(FRIEND_STATUS_OFFLINE));
    ObjectAccessor::AddObject<Player>(recruit);
}

// cppcheck-suppress syntaxError
TEST_F(FriendStatusTest, ContactListIncludesRafFlagWhenOnlineAndZeroWhenOffline)
{
    TestPlayer* recruiter = CreateSocialTestPlayer(9264, "ListRecruiter", 1004, 0, true);
    TestPlayer* recruit = CreateSocialTestPlayer(9265, "ListRecruit", 1005, 1004, false);
    recruiter->GetSocial()->SetSocialEntryForTest(recruit->GetGUID(), SOCIAL_FLAG_FRIEND, "raf");

    FriendStatusCapture::Sent.clear();
    recruiter->GetSocial()->SendSocialList(recruiter, SOCIAL_FLAG_FRIEND);

    auto const onlineLists = FindPackets(recruiter->GetSession(), SMSG_CONTACT_LIST);
    ASSERT_EQ(onlineLists.size(), 1u);

    {
        WorldPacket pkt(onlineLists[0].Packet);
        uint32 flags = 0;
        uint32 count = 0;
        ObjectGuid guid;
        uint32 contactFlags = 0;
        std::string note;
        uint8 status = 0;
        uint32 area = 0;
        uint32 level = 0;
        uint32 cls = 0;
        pkt >> flags >> count >> guid >> contactFlags >> note >> status >> area >> level >> cls;

        EXPECT_EQ(count, 1u);
        EXPECT_EQ(guid, recruit->GetGUID());
        EXPECT_EQ(status, uint8(FRIEND_STATUS_ONLINE | FRIEND_STATUS_RAF));
        EXPECT_EQ(pkt.rpos(), pkt.size());
    }

    ObjectAccessor::RemoveObject<Player>(recruit);
    FriendStatusCapture::Sent.clear();
    recruiter->GetSocial()->SendSocialList(recruiter, SOCIAL_FLAG_FRIEND);
    ObjectAccessor::AddObject<Player>(recruit);

    auto const offlineLists = FindPackets(recruiter->GetSession(), SMSG_CONTACT_LIST);
    ASSERT_EQ(offlineLists.size(), 1u);

    {
        WorldPacket pkt(offlineLists[0].Packet);
        uint32 flags = 0;
        uint32 count = 0;
        ObjectGuid guid;
        uint32 contactFlags = 0;
        std::string note;
        uint8 status = 0;
        pkt >> flags >> count >> guid >> contactFlags >> note >> status;

        EXPECT_EQ(count, 1u);
        EXPECT_EQ(guid, recruit->GetGUID());
        EXPECT_EQ(status, uint8(FRIEND_STATUS_OFFLINE));
        EXPECT_EQ(pkt.rpos(), pkt.size());
    }
}

// cppcheck-suppress syntaxError
TEST_F(FriendStatusTest, BroadcastFriendOnlineSetsRafPerRecipient)
{
    TestPlayer* recruiter = CreateSocialTestPlayer(9266, "OnlRecruiter", 1006, 0, true);
    TestPlayer* recruit = CreateSocialTestPlayer(9267, "OnlRecruit", 1007, 1006, false);
    TestPlayer* other = CreateSocialTestPlayer(9268, "OnlOther", 1008, 0, false);

    recruiter->GetSocial()->SetSocialEntryForTest(recruit->GetGUID(), SOCIAL_FLAG_FRIEND, "");
    other->GetSocial()->SetSocialEntryForTest(recruit->GetGUID(), SOCIAL_FLAG_FRIEND, "");

    FriendStatusCapture::Sent.clear();
    sSocialMgr->SendFriendStatus(recruit, FRIEND_ONLINE, recruit->GetGUID(), true);

    auto const recruiterPkts = FindPackets(recruiter->GetSession(), SMSG_FRIEND_STATUS);
    auto const otherPkts = FindPackets(other->GetSession(), SMSG_FRIEND_STATUS);
    ASSERT_EQ(recruiterPkts.size(), 1u);
    ASSERT_EQ(otherPkts.size(), 1u);

    {
        WorldPacket pkt(recruiterPkts[0].Packet);
        uint8 result = 0;
        ObjectGuid guid;
        uint8 status = 0;
        uint32 area = 0;
        uint32 level = 0;
        uint32 cls = 0;
        pkt >> result >> guid >> status >> area >> level >> cls;
        EXPECT_EQ(result, uint8(FRIEND_ONLINE));
        EXPECT_EQ(guid, recruit->GetGUID());
        EXPECT_EQ(status, uint8(FRIEND_STATUS_ONLINE | FRIEND_STATUS_RAF));
        EXPECT_EQ(pkt.rpos(), pkt.size());
    }

    {
        WorldPacket pkt(otherPkts[0].Packet);
        uint8 result = 0;
        ObjectGuid guid;
        uint8 status = 0;
        uint32 area = 0;
        uint32 level = 0;
        uint32 cls = 0;
        pkt >> result >> guid >> status >> area >> level >> cls;
        EXPECT_EQ(result, uint8(FRIEND_ONLINE));
        EXPECT_EQ(guid, recruit->GetGUID());
        EXPECT_EQ(status, uint8(FRIEND_STATUS_ONLINE));
        EXPECT_EQ(pkt.rpos(), pkt.size());
    }
}

// cppcheck-suppress syntaxError
TEST_F(FriendStatusTest, ToggleAfkAndDndBroadcastFlagsChangedWithPerRecipientRaf)
{
    TestPlayer* recruiter = CreateSocialTestPlayer(9269, "FlagRecruiter", 1009, 0, true);
    TestPlayer* recruit = CreateSocialTestPlayer(9270, "FlagRecruit", 1010, 1009, false);
    TestPlayer* other = CreateSocialTestPlayer(9271, "FlagOther", 1011, 0, false);

    recruiter->GetSocial()->SetSocialEntryForTest(recruit->GetGUID(), SOCIAL_FLAG_FRIEND, "");
    other->GetSocial()->SetSocialEntryForTest(recruit->GetGUID(), SOCIAL_FLAG_FRIEND, "");

    FriendStatusCapture::Sent.clear();
    recruit->ToggleAFK();

    {
        auto const recruiterPkts = FindPackets(recruiter->GetSession(), SMSG_FRIEND_STATUS);
        auto const otherPkts = FindPackets(other->GetSession(), SMSG_FRIEND_STATUS);
        ASSERT_EQ(recruiterPkts.size(), 1u);
        ASSERT_EQ(otherPkts.size(), 1u);

        WorldPacket pktR(recruiterPkts[0].Packet);
        uint8 result = 0;
        ObjectGuid guid;
        uint8 flags = 0;
        pktR >> result >> guid >> flags;
        EXPECT_EQ(result, uint8(FRIEND_FLAGS_CHANGED));
        EXPECT_EQ(guid, recruit->GetGUID());
        EXPECT_EQ(flags, uint8(FRIEND_STATUS_AFK | FRIEND_STATUS_RAF));
        EXPECT_EQ(pktR.rpos(), pktR.size());

        WorldPacket pktO(otherPkts[0].Packet);
        pktO >> result >> guid >> flags;
        EXPECT_EQ(result, uint8(FRIEND_FLAGS_CHANGED));
        EXPECT_EQ(guid, recruit->GetGUID());
        EXPECT_EQ(flags, uint8(FRIEND_STATUS_AFK));
        EXPECT_EQ(pktO.rpos(), pktO.size());
    }

    FriendStatusCapture::Sent.clear();
    recruit->ToggleAFK();
    recruit->ToggleDND();

    {
        auto const recruiterPkts = FindPackets(recruiter->GetSession(), SMSG_FRIEND_STATUS);
        auto const otherPkts = FindPackets(other->GetSession(), SMSG_FRIEND_STATUS);
        ASSERT_EQ(recruiterPkts.size(), 2u);
        ASSERT_EQ(otherPkts.size(), 2u);

        WorldPacket pktClear(recruiterPkts[0].Packet);
        uint8 result = 0;
        ObjectGuid guid;
        uint8 flags = 0;
        pktClear >> result >> guid >> flags;
        EXPECT_EQ(result, uint8(FRIEND_FLAGS_CHANGED));
        EXPECT_EQ(flags, uint8(FRIEND_STATUS_ONLINE | FRIEND_STATUS_RAF));

        WorldPacket pktDnd(otherPkts[1].Packet);
        pktDnd >> result >> guid >> flags;
        EXPECT_EQ(result, uint8(FRIEND_FLAGS_CHANGED));
        EXPECT_EQ(flags, uint8(FRIEND_STATUS_DND));
        EXPECT_EQ(pktDnd.rpos(), pktDnd.size());
    }
}

// cppcheck-suppress syntaxError
TEST_F(FriendStatusTest, UpdateZoneBroadcastsAreaChangedOnlyOnZoneChange)
{
    TestPlayer* lister = CreateSocialTestPlayer(9272, "ZoneLister", 1012, 0, false);
    TestPlayer* mover = CreateSocialTestPlayer(9273, "ZoneMover", 1013, 0, false);

    lister->GetSocial()->SetSocialEntryForTest(mover->GetGUID(), SOCIAL_FLAG_FRIEND, "");

    // Initial login zone load (m_zoneUpdateId was uint32(-1)): must not broadcast AREA_CHANGED
    FriendStatusCapture::Sent.clear();
    mover->SetZoneAndAreaForTest(12, 12);
    mover->UpdateZone(12, 12);
    EXPECT_TRUE(FindPackets(lister->GetSession(), SMSG_FRIEND_STATUS).empty());

    // Sub-area change inside the same zone: must not broadcast AREA_CHANGED
    mover->SetZoneAndAreaForTest(12, 87);
    mover->UpdateZone(12, 87);
    EXPECT_TRUE(FindPackets(lister->GetSession(), SMSG_FRIEND_STATUS).empty());

    // Actual zone change: must broadcast FRIEND_AREA_CHANGED with the new zone id
    mover->SetZoneAndAreaForTest(1519, 1519);
    mover->UpdateZone(1519, 1519);

    auto const pkts = FindPackets(lister->GetSession(), SMSG_FRIEND_STATUS);
    ASSERT_EQ(pkts.size(), 1u);

    WorldPacket pkt(pkts[0].Packet);
    uint8 result = 0;
    ObjectGuid guid;
    uint32 area = 0;
    pkt >> result >> guid >> area;

    EXPECT_EQ(result, uint8(FRIEND_AREA_CHANGED));
    EXPECT_EQ(guid, mover->GetGUID());
    EXPECT_EQ(area, 1519u);
    EXPECT_EQ(pkt.rpos(), pkt.size());

    // Removing the lister's social data stops further broadcasts
    sSocialMgr->RemovePlayerSocial(lister->GetGUID());
    lister->SetSocialForTest(nullptr);
    FriendStatusCapture::Sent.clear();
    mover->SetZoneAndAreaForTest(1537, 1537);
    mover->UpdateZone(1537, 1537);
    EXPECT_TRUE(FindPackets(lister->GetSession(), SMSG_FRIEND_STATUS).empty());
}

// cppcheck-suppress syntaxError
TEST_F(FriendStatusTest, AddAndRemoveFriendUpdateBroadcastIndexAndSkipGMAccount)
{
    TestPlayer* lister = CreateSocialTestPlayer(9274, "IdxLister", 1014, 0, false);
    TestPlayer* friendPlayer = CreateSocialTestPlayer(9275, "IdxFriend", 1015, 0, false);
    TestPlayer* gmFriend = CreateSocialTestPlayer(9276, "IdxGm", 1016, 0, false, SEC_GAMEMASTER);

    ASSERT_TRUE(lister->GetSocial()->AddToSocialList(friendPlayer->GetGUID(), SOCIAL_FLAG_FRIEND));
    ASSERT_TRUE(lister->GetSocial()->AddToSocialList(gmFriend->GetGUID(), SOCIAL_FLAG_FRIEND));
    DrainQueuedCharacterOperations();

    // Online normal friend broadcasts via index populated by AddToSocialList
    FriendStatusCapture::Sent.clear();
    friendPlayer->ToggleAFK();
    EXPECT_EQ(FindPackets(lister->GetSession(), SMSG_FRIEND_STATUS).size(), 1u);

    // Unfriending removes the lister from the broadcast index
    lister->GetSocial()->RemoveFromSocialList(friendPlayer->GetGUID(), SOCIAL_FLAG_FRIEND);
    DrainQueuedCharacterOperations();
    FriendStatusCapture::Sent.clear();
    friendPlayer->ToggleAFK();
    EXPECT_TRUE(FindPackets(lister->GetSession(), SMSG_FRIEND_STATUS).empty());

    // GM account shown offline by GetFriendInfo does not broadcast flag/area changes
    FriendStatusCapture::Sent.clear();
    gmFriend->ToggleAFK();
    gmFriend->SetZoneAndAreaForTest(12, 12);
    gmFriend->UpdateZone(12, 12);
    gmFriend->SetZoneAndAreaForTest(1519, 1519);
    gmFriend->UpdateZone(1519, 1519);
    EXPECT_TRUE(FindPackets(lister->GetSession(), SMSG_FRIEND_STATUS).empty());
}

// cppcheck-suppress syntaxError
TEST_F(FriendStatusTest, GMAccountLoginAndLogoutDoNotBroadcastFriendStatus)
{
    ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_GM_LEVEL_IN_WHO_LIST)).WillByDefault(Return(SEC_ADMINISTRATOR));

    TestPlayer* playerLister = CreateSocialTestPlayer(9277, "GmListerPlr", 1017, 0, false, SEC_PLAYER);
    TestPlayer* gmLister = CreateSocialTestPlayer(9278, "GmListerGm", 1018, 0, false, SEC_GAMEMASTER);
    TestPlayer* gmTarget = CreateSocialTestPlayer(9279, "GmTarget", 1019, 0, false, SEC_GAMEMASTER);

    playerLister->GetSocial()->SetSocialEntryForTest(gmTarget->GetGUID(), SOCIAL_FLAG_FRIEND, "");
    gmLister->GetSocial()->SetSocialEntryForTest(gmTarget->GetGUID(), SOCIAL_FLAG_FRIEND, "");

    FriendStatusCapture::Sent.clear();
    sSocialMgr->SendFriendStatus(gmTarget, FRIEND_ONLINE, gmTarget->GetGUID(), true);
    EXPECT_TRUE(FindPackets(playerLister->GetSession(), SMSG_FRIEND_STATUS).empty());
    EXPECT_TRUE(FindPackets(gmLister->GetSession(), SMSG_FRIEND_STATUS).empty());

    FriendStatusCapture::Sent.clear();
    sSocialMgr->SendFriendStatus(gmTarget, FRIEND_OFFLINE, gmTarget->GetGUID(), true);
    EXPECT_TRUE(FindPackets(playerLister->GetSession(), SMSG_FRIEND_STATUS).empty());
    EXPECT_TRUE(FindPackets(gmLister->GetSession(), SMSG_FRIEND_STATUS).empty());
}

// cppcheck-suppress syntaxError
TEST_F(FriendStatusTest, AddHiddenModeratorFriendSendsAddedOffline)
{
    ON_CALL(*GetWorldMock(), getBoolConfig(CONFIG_ALLOW_GM_FRIEND)).WillByDefault(Return(true));
    ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_GM_LEVEL_IN_WHO_LIST)).WillByDefault(Return(SEC_PLAYER));
    Viewer->setTeamId(TEAM_ALLIANCE);

    TestPlayer* modFriend = CreateSocialTestPlayer(9280, "Hiddenmod", 1020, 0, false, SEC_MODERATOR);
    RegisterCharacterCache(modFriend->GetGUID(), 1020, "Hiddenmod", RACE_HUMAN);

    FriendStatusCapture::Sent.clear();
    WorldPacket recv(CMSG_ADD_FRIEND, 32);
    recv << std::string("Hiddenmod") << std::string("mod note");

    Viewer->GetSession()->HandleAddFriendOpcode(recv);

    auto const pkts = FindPackets(Viewer->GetSession(), SMSG_FRIEND_STATUS);
    ASSERT_EQ(pkts.size(), 1u);

    WorldPacket response(pkts[0].Packet);
    uint8 status = 0;
    ObjectGuid guid;
    std::string note;
    response >> status >> guid >> note;

    EXPECT_EQ(status, uint8(FRIEND_ADDED_OFFLINE));
    EXPECT_EQ(guid, modFriend->GetGUID());
    EXPECT_EQ(note, "mod note");
    EXPECT_EQ(response.rpos(), response.size());
}
