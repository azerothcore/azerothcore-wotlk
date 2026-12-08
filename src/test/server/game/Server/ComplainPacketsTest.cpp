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

#include "CalendarPackets.h"
#include "MiscPackets.h"
#include "Opcodes.h"
#include "WorldPacket.h"
#include "gtest/gtest.h"

namespace
{
uint64 const TestInviter = UI64LIT(0x000000000000002A);
uint64 const TestEvent = UI64LIT(0x0000000100000007);
uint64 const TestInvite = UI64LIT(0x0000000200000011);
}

// The client sends CMSG_CALENDAR_COMPLAIN as the inviter guid, the event id, then the invite id.
TEST(ComplainPacketsTest, CalendarComplainReadsClientOrder)
{
    WorldPacket data(CMSG_CALENDAR_COMPLAIN, 8 + 8 + 8);
    data << TestInviter;
    data << TestEvent;
    data << TestInvite;

    WorldPackets::Calendar::CalendarComplain packet(std::move(data));
    packet.Read();

    EXPECT_EQ(packet.InviterGuid.GetRawValue(), TestInviter);
    EXPECT_EQ(packet.EventId, TestEvent);
    EXPECT_EQ(packet.InviteId, TestInvite);
    EXPECT_EQ(packet.GetRawPacket()->rpos(), packet.GetRawPacket()->size());
}

// The client reads SMSG_COMPLAIN_RESULT as a uint8 status, then a uint8 result.
TEST(ComplainPacketsTest, ResultWritesStatusAndResult)
{
    WorldPackets::Misc::ComplainResult packet;
    WorldPacket const* data = packet.Write();

    EXPECT_EQ(data->GetOpcode(), SMSG_COMPLAIN_RESULT);
    ASSERT_EQ(data->size(), 2u);
    EXPECT_EQ(data->read<uint8>(0), 0);
    EXPECT_EQ(data->read<uint8>(1), WorldPackets::Misc::COMPLAIN_RESULT_CHAT);
}

// Result 0x0C makes the client show the complaint in the calendar and clear its pending calendar action.
TEST(ComplainPacketsTest, ResultWritesCalendarResult)
{
    WorldPackets::Misc::ComplainResult packet;
    packet.Result = WorldPackets::Misc::COMPLAIN_RESULT_CALENDAR;
    WorldPacket const* data = packet.Write();

    ASSERT_EQ(data->size(), 2u);
    EXPECT_EQ(data->read<uint8>(0), 0);
    EXPECT_EQ(data->read<uint8>(1), 0x0C);
}
