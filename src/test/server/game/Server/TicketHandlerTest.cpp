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
#include "CharacterDatabase.h"
#include "DatabaseEnv.h"
#include "DBCStores.h"
#include "GridDefines.h"
#include "ObjectAccessor.h"
#include "Opcodes.h"
#include "PreparedStatement.h"
#include "ScriptDefines/ServerScript.h"
#include "ScriptDefines/TicketScript.h"
#include "ScriptMgr.h"
#include "SQLOperation.h"
#include "TicketMgr.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include "TestPlayer.h"
#include <string>
#include <variant>
#include <vector>

namespace
{
class TicketPacketCapture : public ServerScript
{
public:
    TicketPacketCapture() : ServerScript("TicketPacketCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (session != Session || packet.GetOpcode() != SMSG_GMTICKET_CREATE)
            return;

        WorldPacket copy(packet);
        uint32 response = 0;
        copy >> response;
        CreateResponses.push_back(response);
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new TicketPacketCapture();
    }

    static void Clear()
    {
        CreateResponses.clear();
    }

    inline static TicketPacketCapture* Instance = nullptr;
    inline static WorldSession* Session = nullptr;
    inline static std::vector<uint32> CreateResponses;
};

struct QueuedLagReport
{
    uint32 LagType = 0;
    uint32 MapId = 0;
};

std::vector<QueuedLagReport> DrainLagReports()
{
    std::vector<QueuedLagReport> reports;
    while (SQLOperation* op = CharacterDatabase.PopQueuedOperationForTest())
    {
        if (auto* stmtTask = dynamic_cast<PreparedStatementTask*>(op))
        {
            if (PreparedStatementBase const* stmt = stmtTask->GetStatementForTest())
            {
                if (stmt->GetIndex() == CHAR_INS_LAG_REPORT)
                {
                    QueuedLagReport report;
                    report.LagType = std::get<uint32>(stmt->GetParameters()[1].data);
                    report.MapId = std::get<uint32>(stmt->GetParameters()[2].data);
                    reports.push_back(report);
                }
            }
        }

        delete op;
    }

    return reports;
}

class TicketHandlerTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        ScriptRegistry<TicketScript>::InitEnabledHooksIfNeeded(TICKETHOOK_END);
        TicketPacketCapture::EnsureRegistered();
        CharacterDatabase.InitPreparedStatementSizesForTest(MAX_CHARACTERDATABASE_STATEMENTS, 32);
        DrainLagReports();

        sTicketMgr->SetStatus(true);

        Player = CreateTestPlayer(9971, "Ticketplayer");
        Player->SetName("Ticketplayer");
        Player->SetLevel(80);
        ObjectAccessor::AddObject<::Player>(Player);

        TicketPacketCapture::Session = Player->GetSession();
        TicketPacketCapture::Clear();
    }

    void TearDown() override
    {
        TicketPacketCapture::Session = nullptr;
        TicketPacketCapture::Clear();

        for (uint32 ticketId : CreatedTicketIds)
        {
            if (GmTicket* ticket = sTicketMgr->GetTicket(ticketId))
            {
                if (!ticket->IsClosed())
                    sTicketMgr->CloseTicket(ticketId, Player->GetGUID());

                sTicketMgr->RemoveTicket(ticketId);
            }
        }

        CreatedTicketIds.clear();

        if (Player)
            ObjectAccessor::RemoveObject<::Player>(Player);

        DrainLagReports();
        IntegrationTestFixture::TearDown();
    }

    WorldPacket SendCreateTicket(std::string const& message, uint32 needResponse = 17, bool needMoreHelp = false)
    {
        WorldPacket pkt(CMSG_GMTICKET_CREATE);
        pkt << uint32(0) << 0.0f << 0.0f << 0.0f;
        pkt << message;
        pkt << needResponse;
        pkt << uint8(needMoreHelp ? 1 : 0);
        pkt << uint32(0); // chat line count
        pkt << uint32(0); // decompressed size
        Player->GetSession()->HandleGMTicketCreateOpcode(pkt);

        if (GmTicket* ticket = sTicketMgr->GetTicketByPlayer(Player->GetGUID()))
            CreatedTicketIds.push_back(ticket->GetId());

        return pkt;
    }

    void SendLagReport(uint32 lagType, uint32 mapId, float x, float y, float z)
    {
        WorldPacket pkt(CMSG_GM_REPORT_LAG, 20);
        pkt << lagType << mapId << x << y << z;
        Player->GetSession()->HandleReportLag(pkt);
    }

    TestPlayer* Player = nullptr;
    std::vector<uint32> CreatedTicketIds;
};
}

TEST_F(TicketHandlerTest, SecondOpenTicketRepliesAlreadyExist)
{
    SendCreateTicket("First issue");
    ASSERT_EQ(TicketPacketCapture::CreateResponses.size(), 1u);
    EXPECT_EQ(TicketPacketCapture::CreateResponses[0], uint32(GMTICKET_RESPONSE_CREATE_SUCCESS));

    GmTicket* firstTicket = sTicketMgr->GetTicketByPlayer(Player->GetGUID());
    ASSERT_NE(firstTicket, nullptr);
    uint32 const firstId = firstTicket->GetId();

    TicketPacketCapture::Clear();
    WorldPacket second = SendCreateTicket("Second issue");

    EXPECT_EQ(second.rpos(), second.size());
    ASSERT_EQ(TicketPacketCapture::CreateResponses.size(), 1u);
    EXPECT_EQ(TicketPacketCapture::CreateResponses[0], uint32(GMTICKET_RESPONSE_ALREADY_EXIST));

    GmTicket* current = sTicketMgr->GetTicketByPlayer(Player->GetGUID());
    ASSERT_NE(current, nullptr);
    EXPECT_EQ(current->GetId(), firstId);
    EXPECT_EQ(current->GetMessage(), "First issue");

    // Once the first ticket is completed, a follow-up ticket closes it and succeeds.
    firstTicket->SetCompleted();
    TicketPacketCapture::Clear();
    SendCreateTicket("Follow-up issue", 17, true);

    ASSERT_EQ(TicketPacketCapture::CreateResponses.size(), 1u);
    EXPECT_EQ(TicketPacketCapture::CreateResponses[0], uint32(GMTICKET_RESPONSE_CREATE_SUCCESS));
    GmTicket* followUp = sTicketMgr->GetTicketByPlayer(Player->GetGUID());
    ASSERT_NE(followUp, nullptr);
    EXPECT_NE(followUp->GetId(), firstId);
    EXPECT_EQ(followUp->GetMessage(), "Follow-up issue");
}

TEST_F(TicketHandlerTest, LagReportValidatesTypeMapAndCoordinates)
{
    ASSERT_NE(sMapStore.LookupEntry(0), nullptr);

    // Every client lag report type on a valid map with finite coordinates is stored.
    for (uint32 lagType = 0; lagType <= 5; ++lagType)
    {
        SendLagReport(lagType, 0, 10.0f, -20.0f, 5.0f);
        std::vector<QueuedLagReport> reports = DrainLagReports();
        ASSERT_EQ(reports.size(), 1u);
        EXPECT_EQ(reports[0].LagType, lagType);
        EXPECT_EQ(reports[0].MapId, 0u);
    }

    // Values outside the client's lag report types are refused.
    for (uint32 badType : { 6u, 256u, 0xFFFFFFFFu })
    {
        SendLagReport(badType, 0, 10.0f, -20.0f, 5.0f);
        EXPECT_TRUE(DrainLagReports().empty());
    }

    // Unknown or out-of-range map IDs are refused.
    uint32 const unknownMap = sMapStore.GetNumRows() + 100;
    for (uint32 badMap : { unknownMap, 70000u, 0xFFFFFFFFu })
    {
        ASSERT_EQ(sMapStore.LookupEntry(badMap), nullptr);
        SendLagReport(0, badMap, 10.0f, -20.0f, 5.0f);
        EXPECT_TRUE(DrainLagReports().empty());
    }

    // Out-of-bounds map coordinates are refused.
    float const farCoord = MAP_HALFSIZE + 100.0f;

    SendLagReport(0, 0, farCoord, 0.0f, 0.0f);
    EXPECT_TRUE(DrainLagReports().empty());

    SendLagReport(0, 0, 0.0f, -farCoord, 0.0f);
    EXPECT_TRUE(DrainLagReports().empty());

    SendLagReport(0, 0, 0.0f, 0.0f, farCoord);
    EXPECT_TRUE(DrainLagReports().empty());
}
