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

#include "Channel.h"
#include "IntegrationTestFixture.h"
#include "Opcodes.h"
#include "ScriptDefines/ServerScript.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include <vector>

namespace
{
// Collects the SMSG_USERLIST_* packets sent to Session (the test sessions have no socket).
class UserListCapture : public ServerScript
{
public:
    UserListCapture() : ServerScript("UserListCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (session != Session)
            return;

        uint16 opcode = packet.GetOpcode();
        if (opcode == SMSG_USERLIST_ADD || opcode == SMSG_USERLIST_REMOVE || opcode == SMSG_USERLIST_UPDATE)
            Sent.push_back(opcode);
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new UserListCapture();
    }

    inline static UserListCapture* Instance = nullptr;
    inline static WorldSession* Session = nullptr;
    inline static std::vector<uint16> Sent;
};

class ClearChannelWatchTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        UserListCapture::EnsureRegistered();

        Watcher = CreateTestPlayer(1, "Watcher");
        Other = CreateTestPlayer(2, "Other");
        UserListCapture::Session = Watcher->GetSession();
        UserListCapture::Sent.clear();
    }

    void TearDown() override
    {
        UserListCapture::Session = nullptr;
        UserListCapture::Sent.clear();
        IntegrationTestFixture::TearDown();
    }

    TestPlayer* Watcher = nullptr;
    TestPlayer* Other = nullptr;
};
}

// The client sends CMSG_CLEAR_CHANNEL_WATCH with no body (it has no channel name to send): the server must stop the
// SMSG_USERLIST_* updates of the channel the player watches.
// cppcheck-suppress syntaxError
TEST_F(ClearChannelWatchTest, EmptyBodyClearsTheWatch)
{
    // A non-zero channel id keeps Join/LeaveChannel away from the database.
    Channel channel("dtestwatch", 1, 0, TEAM_ALLIANCE);
    channel.JoinChannel(Watcher, "");
    channel.AddWatching(Watcher);

    channel.JoinChannel(Other, "");
    channel.LeaveChannel(Other, true);
    EXPECT_EQ(UserListCapture::Sent, (std::vector<uint16>{ SMSG_USERLIST_ADD, SMSG_USERLIST_REMOVE }));
    UserListCapture::Sent.clear();

    WorldPacket clear(CMSG_CLEAR_CHANNEL_WATCH, 0);
    Watcher->GetSession()->HandleClearChannelWatch(clear);

    channel.JoinChannel(Other, "");
    channel.LeaveChannel(Other, true);
    EXPECT_TRUE(UserListCapture::Sent.empty());

    channel.LeaveChannel(Watcher, true);
}
