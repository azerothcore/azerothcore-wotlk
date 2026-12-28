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

// Game headers before IntegrationTestFixture.h (which pulls in using namespace testing).
#include "Group.h"
#include "KillRewarder.h"
#include "Opcodes.h"
#include "ScriptDefines/ServerScript.h"
#include "ScriptMgr.h"
#include "WorldConfig.h"
#include "WorldPacket.h"
#include "IntegrationTestFixture.h"
#include "gtest/gtest.h"
#include <vector>

namespace
{
constexpr uint8 TEST_LEVEL = 10;
constexpr uint32 TEST_CREATURE_ENTRY = 900701;

// Collects the SMSG_LOG_XPGAIN packets sent to Session (the test session has no socket).
class XPGainCapture : public ServerScript
{
public:
    XPGainCapture() : ServerScript("XPGainCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (session == Session && packet.GetOpcode() == SMSG_LOG_XPGAIN)
            Sent.push_back(packet);
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new XPGainCapture();
    }

    inline static XPGainCapture* Instance = nullptr;
    inline static WorldSession* Session = nullptr;
    inline static std::vector<WorldPacket> Sent;
};

class KillExperienceTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        XPGainCapture::EnsureRegistered();
        XPGainCapture::Sent.clear();

        ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_MAX_PLAYER_LEVEL)).WillByDefault(Return(80));
        ON_CALL(*GetWorldMock(), getFloatConfig(CONFIG_GROUP_XP_DISTANCE)).WillByDefault(Return(74.0f));
    }

    void TearDown() override
    {
        XPGainCapture::Session = nullptr;
        XPGainCapture::Sent.clear();
        IntegrationTestFixture::TearDown();
    }

    TestPlayer* CreateMember(ObjectGuid::LowType guidLow)
    {
        TestPlayer* player = CreateTestPlayer(guidLow, "KillMember");
        player->SetLevel(TEST_LEVEL);
        player->SetMaxHealth(1000);
        player->SetHealth(1000);
        player->SetUInt32Value(PLAYER_NEXT_LEVEL_XP, 100000);
        player->SetZoneAndAreaForTest(1, 1);
        return player;
    }

    TestCreature* CreateVictim(Player* killer)
    {
        TestCreature* victim = CreateTestCreature(1, TEST_CREATURE_ENTRY, TEST_FACTION_HOSTILE_TO_ALL);
        victim->SetLevel(TEST_LEVEL);
        victim->SetLootRecipient(killer);
        return victim;
    }
};
}

// The XP line of a kill in a group of three or more: the amount includes the group bonus, and the client works the
// bonus out of the rate in the packet.
TEST_F(KillExperienceTest, GroupKillSendsTheGroupRate)
{
    struct Case
    {
        uint32 members;
        uint32 xp;
        float rate;
    };

    // A level 10 creature gives a level 10 player 95 XP: 95 * rate / members.
    for (Case const& test : { Case{ 3, 36, 1.166f }, Case{ 4, 30, 1.3f }, Case{ 5, 26, 1.4f } })
    {
        SCOPED_TRACE(test.members);
        Group group;
        std::vector<TestPlayer*> members;
        for (uint32 i = 0; i < test.members; ++i)
        {
            members.push_back(CreateMember(test.members * 10 + i));
            members.back()->SetGroup(&group, 0);
        }

        XPGainCapture::Session = members.front()->GetSession();
        XPGainCapture::Sent.clear();
        TestCreature* victim = CreateVictim(members.front());

        KillRewarder(members.front(), victim, false).Reward();

        ASSERT_EQ(XPGainCapture::Sent.size(), 1u);
        WorldPacket& packet = XPGainCapture::Sent.front();
        EXPECT_EQ(packet.size(), 22u);
        EXPECT_EQ(packet.read<uint64>(), victim->GetGUID().GetRawValue());
        EXPECT_EQ(packet.read<uint32>(), test.xp);
        EXPECT_EQ(packet.read<uint8>(), 0);
        EXPECT_EQ(packet.read<uint32>(), test.xp);
        EXPECT_FLOAT_EQ(packet.read<float>(), test.rate);
        EXPECT_EQ(packet.read<uint8>(), 0);
        EXPECT_EQ(members.front()->GetUInt32Value(PLAYER_XP), test.xp);

        for (TestPlayer* member : members)
            member->SetGroup(nullptr);
    }
}
