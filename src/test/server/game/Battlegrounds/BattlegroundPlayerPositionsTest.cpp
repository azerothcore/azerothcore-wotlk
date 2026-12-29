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

#include "Battleground.h"
#include "BattlegroundEY.h"
#include "BattlegroundMgr.h"
#include "BattlegroundWS.h"
#include "DBCEnums.h"
#include "Define.h"
#include "gtest/gtest.h"
#include "Map.h"
#include "ObjectAccessor.h"
#include "ObjectGuid.h"
#include "Opcodes.h"
#include "Player.h"
#include "ScriptDefines/AllBattlegroundScript.h"
#include "ScriptDefines/ServerScript.h"
#include "ScriptMgr.h"
#include "SharedDefines.h"
#include "TestPlayer.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h" // last: it has a using namespace testing
#include <memory>
#include <vector>

namespace
{
class PositionPacketCapture : public ServerScript
{
public:
    PositionPacketCapture() : ServerScript("BgPlayerPositionsCapture", { SERVERHOOK_ON_PACKET_SENT }) { }
    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (session == Session && packet.GetOpcode() == MSG_BATTLEGROUND_PLAYER_POSITIONS)
            Packets.push_back(packet);
    }
    inline static WorldSession* Session = nullptr;
    inline static std::vector<WorldPacket> Packets;
};

class BattlegroundPlayerPositionsTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        ScriptRegistry<BGScript>::InitEnabledHooksIfNeeded(ALLBATTLEGROUNDHOOK_END);
        static auto* capture = new PositionPacketCapture();
        (void)capture;
        _bgMap = std::make_unique<BattlegroundMap>(0, 900101, nullptr, REGULAR_DIFFICULTY);
    }

    void TearDown() override
    {
        PositionPacketCapture::Session = nullptr;
        PositionPacketCapture::Packets.clear();
        for (TestPlayer* player : Carriers)
            HashMapHolder<Player>::Remove(player);
        Carriers.clear();
        _bgMap.reset();
        IntegrationTestFixture::TearDown();
    }

    std::vector<ObjectGuid> QueryFlags(TestPlayer* viewer, Battleground& bg, uint32 id, BattlegroundTypeId type)
    {
        bg.SetBgTypeID(type);
        bg.SetInstanceID(id);
        bg.SetBgMap(_bgMap.get());
        sBattlegroundMgr->AddBattleground(&bg);
        viewer->SetBattlegroundId(id, type, 0, false, false, TEAM_ALLIANCE);
        PositionPacketCapture::Session = viewer->GetSession();
        PositionPacketCapture::Packets.clear();
        WorldPacket req(MSG_BATTLEGROUND_PLAYER_POSITIONS, 0);
        viewer->GetSession()->HandleBattlegroundPlayerPositionsOpcode(req);
        bg.SetBgMap(nullptr);
        std::vector<ObjectGuid> guids;
        if (PositionPacketCapture::Packets.size() != 1u)
            return guids;

        WorldPacket& pkt = PositionPacketCapture::Packets[0];
        uint32 players = 0, flags = 0;
        pkt >> players >> flags;
        EXPECT_EQ(players, 0u);
        for (uint32 i = 0; i < flags; ++i)
        {
            ObjectGuid guid;
            float x = 0.0f, y = 0.0f;
            pkt >> guid >> x >> y;
            guids.push_back(guid);
        }
        EXPECT_EQ(pkt.rpos(), pkt.size());
        return guids;
    }

    std::vector<TestPlayer*> Carriers;

private:
    std::unique_ptr<BattlegroundMap> _bgMap;
};
}

TEST_F(BattlegroundPlayerPositionsTest, SingleFlagCarrierReportedOnce)
{
    TestPlayer* viewer = CreateTestPlayer(900101);
    Carriers = { CreateTestPlayer(900102), CreateTestPlayer(900103) };
    for (TestPlayer* carrier : Carriers)
        HashMapHolder<Player>::Insert(carrier);
    BattlegroundEY ey;
    ey.SetFlagPicker(Carriers[0]->GetGUID());
    EXPECT_EQ(QueryFlags(viewer, ey, 900101, BATTLEGROUND_EY), std::vector<ObjectGuid>({ Carriers[0]->GetGUID() }));
    BattlegroundWS ws;
    ws.SetFlagPicker(Carriers[0]->GetGUID(), TEAM_ALLIANCE);
    ws.SetFlagPicker(Carriers[1]->GetGUID(), TEAM_HORDE);
    EXPECT_EQ(QueryFlags(viewer, ws, 900102, BATTLEGROUND_WS),
        std::vector<ObjectGuid>({ Carriers[0]->GetGUID(), Carriers[1]->GetGUID() }));
}
