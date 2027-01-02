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
#include "Battlefield.h"
#include "Battleground.h"
#include "BattlegroundMgr.h"
#include "Duration.h"
#include "ObjectGuid.h"
#include "Opcodes.h"
#include "Player.h"
#include "ScriptDefines/AllBattlegroundScript.h"
#include "ScriptDefines/ServerScript.h"
#include "ScriptMgr.h"
#include "TaskScheduler.h"
#include "WorldConfig.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include <vector>

namespace
{
class AreaSpiritHealerTimeCapture : public ServerScript
{
public:
    AreaSpiritHealerTimeCapture()
        : ServerScript("AreaSpiritHealerTimeCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (session == Session && packet.GetOpcode() == SMSG_AREA_SPIRIT_HEALER_TIME)
            Packets.push_back(packet);
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new AreaSpiritHealerTimeCapture();
    }

    static void Reset(WorldSession* session)
    {
        Session = session;
        Packets.clear();
    }

    inline static AreaSpiritHealerTimeCapture* Instance = nullptr;
    inline static WorldSession* Session = nullptr;
    inline static std::vector<WorldPacket> Packets;
};

class TestSpiritGuideBattlefield : public Battlefield
{
public:
    void ScheduleResurrect(Milliseconds delay)
    {
        _scheduler.CancelGroup(BATTLEFIELD_TIMER_GROUP_RESURRECT);
        _scheduler.Schedule(delay, BATTLEFIELD_TIMER_GROUP_RESURRECT, [](TaskContext) { });
    }

    void SendInitWorldStatesToAll() override { }
    void FillInitialWorldStates(WorldPackets::WorldState::InitWorldStates& /*packet*/) override { }
    void SendUpdateWorldStates(Player* /*player*/) override { }
};

class AreaSpiritHealerTimeTest : public IntegrationTestFixture
{
protected:
    static void SetUpTestSuite()
    {
        ScriptRegistry<AllBattlegroundScript>::InitEnabledHooksIfNeeded(ALLBATTLEGROUNDHOOK_END);
        AreaSpiritHealerTimeCapture::EnsureRegistered();
    }

    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_BATTLEGROUND_PLAYER_RESPAWN)).WillByDefault(Return(30));

        Actor = CreateTestPlayer(90891, "SpiritTimeActor");
        AreaSpiritHealerTimeCapture::Reset(Actor->GetSession());
    }

    void TearDown() override
    {
        AreaSpiritHealerTimeCapture::Reset(nullptr);
        IntegrationTestFixture::TearDown();
    }

    static uint32 ReadSingleRemainingTime(ObjectGuid expectedGuide)
    {
        EXPECT_EQ(AreaSpiritHealerTimeCapture::Packets.size(), 1u);
        if (AreaSpiritHealerTimeCapture::Packets.empty())
            return 0;

        WorldPacket packet = AreaSpiritHealerTimeCapture::Packets[0];
        AreaSpiritHealerTimeCapture::Packets.clear();
        EXPECT_EQ(packet.size(), 12u);

        ObjectGuid guid;
        uint32 time = 0;
        packet >> guid >> time;
        EXPECT_EQ(guid, expectedGuide);
        return time;
    }

    TestPlayer* Actor = nullptr;
};
}

// cppcheck-suppress syntaxError
TEST_F(AreaSpiritHealerTimeTest, BattlefieldOverdueResurrectTimerSendsOneMillisecond)
{
    ObjectGuid const guideGuid = ObjectGuid::Create<HighGuid::Unit>(31842, 88321);
    TestSpiritGuideBattlefield field;

    field.ScheduleResurrect(Milliseconds(-500));
    field.SendAreaSpiritHealerQueryOpcode(Actor, guideGuid);
    EXPECT_EQ(ReadSingleRemainingTime(guideGuid), 1u);

    field.ScheduleResurrect(Milliseconds(15000));
    field.SendAreaSpiritHealerQueryOpcode(Actor, guideGuid);
    uint32 const remaining = ReadSingleRemainingTime(guideGuid);
    EXPECT_GT(remaining, 1000u);
    EXPECT_LE(remaining, 15000u);
}

// cppcheck-suppress syntaxError
TEST_F(AreaSpiritHealerTimeTest, BattlegroundResurrectTimerAtIntervalSendsOneMillisecond)
{
    ObjectGuid const guideGuid = ObjectGuid::Create<HighGuid::Unit>(13116, 1001);
    Battleground bg;

    bg.SetLastResurrectTime(30000);
    sBattlegroundMgr->SendAreaSpiritHealerQueryOpcode(Actor, &bg, guideGuid);
    EXPECT_EQ(ReadSingleRemainingTime(guideGuid), 1u);

    bg.SetLastResurrectTime(30001);
    sBattlegroundMgr->SendAreaSpiritHealerQueryOpcode(Actor, &bg, guideGuid);
    EXPECT_EQ(ReadSingleRemainingTime(guideGuid), 1u);
}

// cppcheck-suppress syntaxError
TEST_F(AreaSpiritHealerTimeTest, BattlegroundResurrectTimerPastIntervalAvoidsUnderflow)
{
    ObjectGuid const guideGuid = ObjectGuid::Create<HighGuid::Unit>(13116, 1002);
    Battleground bg;

    bg.SetLastResurrectTime(35000);
    sBattlegroundMgr->SendAreaSpiritHealerQueryOpcode(Actor, &bg, guideGuid);
    EXPECT_EQ(ReadSingleRemainingTime(guideGuid), 1u);

    bg.SetLastResurrectTime(10000);
    sBattlegroundMgr->SendAreaSpiritHealerQueryOpcode(Actor, &bg, guideGuid);
    EXPECT_EQ(ReadSingleRemainingTime(guideGuid), 20000u);
}
