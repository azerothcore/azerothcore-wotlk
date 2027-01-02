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
#include "Common.h"
#include "DBCEnums.h"
#include "DBCStores.h"
#include "DBCStructure.h"
#include "InstanceSaveMgr.h"
#include "Opcodes.h"
#include "ScriptDefines/ServerScript.h"
#include "TestPlayer.h"
#include "WorldConfig.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include <ctime>
#include <map>

using namespace testing;

namespace
{
constexpr uint32 RELATIVE_TIMESTAMP = 1135814400; // Thu, 29 Dec 2005, default of the config
constexpr uint32 RESET_HOUR         = 4;

class SendCalendarCapture : public ServerScript
{
public:
    SendCalendarCapture() : ServerScript("SendCalendarCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (session == TargetSession && packet.GetOpcode() == SMSG_CALENDAR_SEND_CALENDAR)
            Packet = packet;
    }

    inline static WorldSession* TargetSession = nullptr;
    inline static WorldPacket Packet;
};

class CalendarRaidResetTest : public IntegrationTestFixture
{
protected:
    struct RaidReset
    {
        int32 Period;
        int32 Offset;
    };

    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_INSTANCE_RESET_TIME_RELATIVE_TIMESTAMP))
            .WillByDefault(Return(RELATIVE_TIMESTAMP));
        ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_INSTANCE_RESET_TIME_HOUR))
            .WillByDefault(Return(RESET_HOUR));

        static SendCalendarCapture* capture = new SendCalendarCapture();
        (void)capture;

        for (uint32 mapId : { MAP_ZUL_GURUB, MAP_MOLTEN_CORE })
        {
            if (sMapStore.LookupEntry(mapId))
                continue;

            MapEntry* map = new MapEntry{};
            map->MapID = mapId;
            map->map_type = MAP_RAID;
            map->entrance_map = -1;
            sMapStore.SetEntry(mapId, map);
        }
    }

    void TearDown() override
    {
        SendCalendarCapture::TargetSession = nullptr;
        SendCalendarCapture::Packet.clear();
        IntegrationTestFixture::TearDown();
    }

    static void SetReset(uint32 mapId, time_t reset, uint32 period)
    {
        sInstanceSaveMgr->SetResetTimeFor(mapId, RAID_DIFFICULTY_10MAN_NORMAL, reset);
        sInstanceSaveMgr->SetExtendedResetTimeFor(mapId, RAID_DIFFICULTY_10MAN_NORMAL, reset + period);
    }

    // Opens the calendar and reads the raid resets the client gets
    void ReadResets(uint32& relationTime, std::map<int32, RaidReset>& resets)
    {
        TestPlayer* player = CreateTestPlayer(8201, "Calresets");
        SendCalendarCapture::TargetSession = player->GetSession();
        WorldPacket request(CMSG_CALENDAR_GET_CALENDAR, 0);
        player->GetSession()->HandleCalendarGetCalendar(request);

        WorldPacket& packet = SendCalendarCapture::Packet;
        ASSERT_EQ(packet.GetOpcode(), SMSG_CALENDAR_SEND_CALENDAR);
        ASSERT_EQ(packet.read<uint32>(), 0u); // invites
        ASSERT_EQ(packet.read<uint32>(), 0u); // events
        packet.read_skip<uint32>();           // server time
        packet.read_skip<uint32>();           // zone time
        ASSERT_EQ(packet.read<uint32>(), 0u); // lockouts
        packet >> relationTime;

        uint32 const count = packet.read<uint32>();
        for (uint32 i = 0; i < count; ++i)
        {
            int32 const mapId = packet.read<int32>();
            packet >> resets[mapId].Period;
            packet >> resets[mapId].Offset;
        }
    }
};
}

// The client shows a raid reset at relationTime + offset + N * period
TEST_F(CalendarRaidResetTest, OffsetLeadsToTheRealResetTime)
{
    time_t const zulGurub = 1798243200 + 4 * HOUR;   // Sat, 26 Dec 2026
    time_t const moltenCore = 1798502400 + 4 * HOUR; // Tue, 29 Dec 2026
    SetReset(MAP_ZUL_GURUB, zulGurub, 3 * DAY);
    SetReset(MAP_MOLTEN_CORE, moltenCore, 7 * DAY);

    uint32 relationTime = 0;
    std::map<int32, RaidReset> resets;
    ASSERT_NO_FATAL_FAILURE(ReadResets(relationTime, resets));
    ASSERT_TRUE(resets.contains(MAP_ZUL_GURUB));
    ASSERT_TRUE(resets.contains(MAP_MOLTEN_CORE));

    EXPECT_EQ(resets[MAP_ZUL_GURUB].Period, 3 * DAY);
    EXPECT_EQ((zulGurub - relationTime - resets[MAP_ZUL_GURUB].Offset) % (3 * DAY), 0);

    EXPECT_EQ(resets[MAP_MOLTEN_CORE].Period, 7 * DAY);
    EXPECT_EQ((moltenCore - relationTime - resets[MAP_MOLTEN_CORE].Offset) % (7 * DAY), 0);
}
