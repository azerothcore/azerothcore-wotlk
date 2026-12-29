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

#include "AreaDefines.h"
#include "DBCEnums.h"
#include "Define.h"
#include "Opcodes.h"
#include "Player.h"
#include "ScriptDefines/ServerScript.h"
#include "TestPlayer.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "gtest/gtest.h"
#include "IntegrationTestFixture.h"

namespace
{
class RaidInstanceMessageCapture : public ServerScript
{
public:
    RaidInstanceMessageCapture() : ServerScript("RaidInstanceMessageCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (session == TargetSession && packet.GetOpcode() == SMSG_RAID_INSTANCE_MESSAGE)
            Packet = packet;
    }

    inline static WorldSession* TargetSession = nullptr;
    inline static WorldPacket Packet;
};

class RaidInstanceMessageTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        static RaidInstanceMessageCapture* capture = new RaidInstanceMessageCapture();
        (void)capture;

        _player = CreateTestPlayer(8301, "Raidlock");
        RaidInstanceMessageCapture::TargetSession = _player->GetSession();
    }

    void TearDown() override
    {
        RaidInstanceMessageCapture::TargetSession = nullptr;
        RaidInstanceMessageCapture::Packet = WorldPacket();
        IntegrationTestFixture::TearDown();
    }

    // Sends the message and checks everything behind the type
    void SendMessage(uint32 timeLeft, bool onEnterMap, uint32& type)
    {
        RaidInstanceMessageCapture::Packet = WorldPacket();
        _player->SendInstanceResetWarning(MAP_NAXXRAMAS, RAID_DIFFICULTY_10MAN_NORMAL, timeLeft, onEnterMap);

        WorldPacket& packet = RaidInstanceMessageCapture::Packet;
        ASSERT_EQ(packet.GetOpcode(), SMSG_RAID_INSTANCE_MESSAGE);
        packet >> type;
        EXPECT_EQ(packet.read<uint32>(), uint32(MAP_NAXXRAMAS));
        EXPECT_EQ(packet.read<uint32>(), uint32(RAID_DIFFICULTY_10MAN_NORMAL));
        EXPECT_EQ(packet.read<uint32>(), timeLeft);
        if (type == RAID_INSTANCE_WELCOME)
        {
            EXPECT_EQ(packet.read<uint8>(), 0); // locked
            EXPECT_EQ(packet.read<uint8>(), 0); // extended
        }
        EXPECT_EQ(packet.rpos(), packet.size());
    }

private:
    TestPlayer* _player = nullptr;
};
}

// Only the welcome tells the player about the lock
TEST_F(RaidInstanceMessageTest, EnteringSendsTheWelcomeInTheLastHour)
{
    for (uint32 timeLeft : { 3599, 1800, 600, 30 })
    {
        uint32 type = 0;
        ASSERT_NO_FATAL_FAILURE(SendMessage(timeLeft, true, type));
        EXPECT_EQ(type, uint32(RAID_INSTANCE_WELCOME)) << timeLeft;
    }
}

// The client rounds down: less than one hour must be a number of minutes
TEST_F(RaidInstanceMessageTest, WarningInTheLastHourIsInMinutes)
{
    for (uint32 timeLeft : { 3599, 901 })
    {
        uint32 type = 0;
        ASSERT_NO_FATAL_FAILURE(SendMessage(timeLeft, false, type));
        EXPECT_EQ(type, uint32(RAID_INSTANCE_WARNING_MIN)) << timeLeft;
    }
}
