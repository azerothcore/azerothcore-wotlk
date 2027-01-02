/*
 * This file is part of the AzerothCore Project. See AUTHORS file for Copyright information
 *
 * This program is free software; you can redistribute it and/or modify it under
 * the terms of the GNU General Public License as published by the Free Software
 * Foundation; either version 2 of the License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS
 * FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License along with
 * this program. If not, see <http://www.gnu.org/licenses/>.
 */

#include "AreaDefines.h"
#include "gtest/gtest.h"
#include "Opcodes.h"
#include "ScriptDefines/ServerScript.h"
#include "TestMap.h"
#include "TestPlayer.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include <vector>

namespace
{
class PlayMusicPacketCapture : public ServerScript
{
public:
    PlayMusicPacketCapture() : ServerScript("PlayMusicPacketCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (session != Session || packet.GetOpcode() != SMSG_PLAY_MUSIC)
            return;

        WorldPacket copy(packet);
        uint32 soundKitId = 0;
        copy >> soundKitId;
        MusicIds.push_back(soundKitId);
    }

    static void Reset(WorldSession* session)
    {
        if (session && !Instance)
            Instance = new PlayMusicPacketCapture();

        Session = session;
        MusicIds.clear();
    }

    inline static PlayMusicPacketCapture* Instance = nullptr;
    inline static WorldSession* Session = nullptr;
    inline static std::vector<uint32> MusicIds;
};

class ZoneMusicTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        Listener = CreateTestPlayer(1, "MusicListener");
        Listener->SetZoneAndAreaForTest(AREA_ICECROWN_CITADEL, AREA_THE_FROZEN_THRONE);
        Listener->GetMapRef().link(GetTestMap(), Listener);
        PlayMusicPacketCapture::Reset(Listener->GetSession());
    }

    void TearDown() override
    {
        PlayMusicPacketCapture::Reset(nullptr);
        if (Listener)
        {
            Listener->GetMapRef().unlink();
            Listener = nullptr;
        }
        IntegrationTestFixture::TearDown();
    }

    TestPlayer* Listener = nullptr;
};
}

TEST_F(ZoneMusicTest, ClearingZoneMusicSendsNegativeIdAndStopsReplay)
{
    uint32 const battleMusicId = 17458;

    GetTestMap()->SetZoneMusic(AREA_ICECROWN_CITADEL, battleMusicId);
    ASSERT_EQ(PlayMusicPacketCapture::MusicIds.size(), 1u);
    EXPECT_EQ(PlayMusicPacketCapture::MusicIds[0], battleMusicId);

    PlayMusicPacketCapture::MusicIds.clear();
    GetTestMap()->SendZoneDynamicInfo(AREA_ICECROWN_CITADEL, Listener);
    ASSERT_EQ(PlayMusicPacketCapture::MusicIds.size(), 1u);
    EXPECT_EQ(PlayMusicPacketCapture::MusicIds[0], battleMusicId);

    PlayMusicPacketCapture::MusicIds.clear();
    GetTestMap()->SetZoneMusic(AREA_ICECROWN_CITADEL, 0);
    ASSERT_EQ(PlayMusicPacketCapture::MusicIds.size(), 1u);
    EXPECT_EQ(PlayMusicPacketCapture::MusicIds[0], uint32(-1));

    PlayMusicPacketCapture::MusicIds.clear();
    GetTestMap()->SendZoneDynamicInfo(AREA_ICECROWN_CITADEL, Listener);
    EXPECT_TRUE(PlayMusicPacketCapture::MusicIds.empty());
}
