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
#include "ObjectAccessor.h"
#include "Opcodes.h"
#include "ScriptDefines/ServerScript.h"
#include "SocialMgr.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include <string>
#include <vector>

namespace
{
struct CapturedPacket
{
    WorldSession* Session;
    WorldPacket Packet;
};

class FriendStatusCapture : public ServerScript
{
public:
    FriendStatusCapture() : ServerScript("FriendStatusCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (!Capturing || packet.GetOpcode() != SMSG_FRIEND_STATUS)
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

        Viewer->SetSocialForTest(nullptr);
        sSocialMgr->RemovePlayerSocial(Viewer->GetGUID());

        IntegrationTestFixture::TearDown();
    }

    TestPlayer* Viewer = nullptr;
    PlayerSocial* ViewerSocial = nullptr;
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
