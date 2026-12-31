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
#include "Opcodes.h"
#include "ScriptDefines/ServerScript.h"
#include "World.h"
#include "WorldMock.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "gmock/gmock.h"
#include "gtest/gtest.h"
#include <string>
#include <vector>

using namespace testing;

namespace
{
// Collects the SMSG_NOTIFICATION / SMSG_AREA_TRIGGER_MESSAGE packets sent to Session (the test session has no socket).
class NotificationCapture : public ServerScript
{
public:
    NotificationCapture() : ServerScript("NotificationCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (session != Session
            || (packet.GetOpcode() != SMSG_NOTIFICATION && packet.GetOpcode() != SMSG_AREA_TRIGGER_MESSAGE))
            return;

        Sent.push_back(packet);
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new NotificationCapture();
    }

    inline static NotificationCapture* Instance = nullptr;
    inline static WorldSession* Session = nullptr;
    inline static std::vector<WorldPacket> Sent;
};

std::vector<std::string> const Lines = { "First line", "Second, longer line", "Third" };
std::string const Text = "First line\nSecond, longer line\nThird";

class MultiLineNotificationTest : public ::testing::Test
{
protected:
    void SetUp() override
    {
        NotificationCapture::EnsureRegistered();

        originalWorld = sWorld.release();
        worldMock = new NiceMock<WorldMock>();
        sWorld.reset(worldMock);

        static std::string emptyString;
        ON_CALL(*worldMock, GetDataPath()).WillByDefault(ReturnRef(emptyString));
        ON_CALL(*worldMock, GetRealmName()).WillByDefault(ReturnRef(emptyString));
        ON_CALL(*worldMock, GetDefaultDbcLocale()).WillByDefault(Return(LOCALE_enUS));
        ON_CALL(*worldMock, getBoolConfig(_)).WillByDefault(Return(false));
        ON_CALL(*worldMock, getIntConfig(_)).WillByDefault(Return(0));
        ON_CALL(*worldMock, getFloatConfig(_)).WillByDefault(Return(0.0f));
        ON_CALL(*worldMock, getFloatConfig(AnyRate())).WillByDefault(Return(1.0f));

        session = new WorldSession(1, "notify", 0, nullptr, SEC_PLAYER, EXPANSION_WRATH_OF_THE_LICH_KING,
            0, LOCALE_enUS, 0, false, false, 0);

        NotificationCapture::Session = session;
        NotificationCapture::Sent.clear();
    }

    void TearDown() override
    {
        NotificationCapture::Session = nullptr;
        NotificationCapture::Sent.clear();

        // Intentional leak of the session to avoid database access in its destructor.
        IWorld* currentWorld = sWorld.release();
        delete currentWorld;
        worldMock = nullptr;

        sWorld.reset(originalWorld);
        originalWorld = nullptr;
        session = nullptr;
    }

    IWorld* originalWorld = nullptr;
    NiceMock<WorldMock>* worldMock = nullptr;
    WorldSession* session = nullptr;
};
}

// The client reads SMSG_NOTIFICATION as one C string: each line's packet holds that line and its NUL, nothing more.
// cppcheck-suppress syntaxError
TEST_F(MultiLineNotificationTest, NotificationSendsEachLineOnce)
{
    ChatHandler(session).SendNotification(Text);

    ASSERT_EQ(NotificationCapture::Sent.size(), Lines.size());
    for (std::size_t i = 0; i < Lines.size(); ++i)
    {
        WorldPacket& packet = NotificationCapture::Sent[i];
        EXPECT_EQ(packet.GetOpcode(), SMSG_NOTIFICATION);
        EXPECT_EQ(packet.size(), Lines[i].size() + 1) << "line " << i;

        std::string text;
        packet >> text;
        EXPECT_EQ(text, Lines[i]);
        EXPECT_EQ(packet.rpos(), packet.size()) << "line " << i;
    }
}

// The client reads SMSG_AREA_TRIGGER_MESSAGE as a uint32 length and that many bytes, printed up to the first NUL:
// the bytes after the length must be exactly the line and its NUL.
TEST_F(MultiLineNotificationTest, AreaTriggerMessageLengthMatchesEachLine)
{
    session->SendAreaTriggerMessage(Text);

    ASSERT_EQ(NotificationCapture::Sent.size(), Lines.size());
    for (std::size_t i = 0; i < Lines.size(); ++i)
    {
        WorldPacket& packet = NotificationCapture::Sent[i];
        EXPECT_EQ(packet.GetOpcode(), SMSG_AREA_TRIGGER_MESSAGE);

        uint32 length = packet.read<uint32>();
        EXPECT_EQ(length, Lines[i].size() + 1) << "line " << i;
        EXPECT_EQ(packet.size(), 4 + length) << "line " << i;

        std::string text;
        packet >> text;
        EXPECT_EQ(text, Lines[i]);
        EXPECT_EQ(packet.rpos(), packet.size()) << "line " << i;
    }
}
