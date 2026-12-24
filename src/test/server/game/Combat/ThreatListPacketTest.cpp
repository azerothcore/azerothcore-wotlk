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

#include "IntegrationTestFixture.h"
#include "ThreatManager.h"
#include "WorldPacket.h"
#include "gtest/gtest.h"
#include <limits>
#include <map>
#include <vector>

namespace
{
struct SentThreatList
{
    uint16 Opcode = 0;
    std::map<ObjectGuid, int32> Threat;
};

// Reads the threat lists the creature sends to the clients around it, with the value as the client reads it: signed
class ThreatListSenderCreature : public TestCreature
{
public:
    using TestCreature::SendMessageToSet;

    void SendMessageToSet(WorldPacket const* data, bool /*self*/) const override
    {
        if (data->GetOpcode() != SMSG_THREAT_UPDATE && data->GetOpcode() != SMSG_HIGHEST_THREAT_UPDATE)
            return;

        WorldPacket packet(*data);
        SentThreatList list;
        list.Opcode = packet.GetOpcode();

        ObjectGuid guid;
        packet >> guid.ReadAsPacked();
        if (list.Opcode == SMSG_HIGHEST_THREAT_UPDATE)
            packet >> guid.ReadAsPacked();

        uint32 count = 0;
        packet >> count;
        for (uint32 i = 0; i < count; ++i)
        {
            int32 threat = 0;
            packet >> guid.ReadAsPacked() >> threat;
            list.Threat[guid] = threat;
        }
        Sent.push_back(list);
    }

    mutable std::vector<SentThreatList> Sent;
};

class ThreatListPacketTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        Fixated = CreateTestPlayer(1, "Fixated");
        Tank = CreateTestPlayer(2, "Tank");
        Healer = CreateTestPlayer(3, "Healer");
        for (TestPlayer* player : { Fixated, Tank, Healer })
        {
            player->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
            player->SetMaxHealth(10000);
            player->SetHealth(10000);
        }
    }

    TestPlayer* Fixated = nullptr;
    TestPlayer* Tank = nullptr;
    TestPlayer* Healer = nullptr;
};
} // namespace

// The packets carry threat x 100 and the client reads it as a signed number: a value above its maximum turned negative,
// and every percentage calculated from it was wrong
TEST_F(ThreatListPacketTest, ThreatAboveTheClientMaximumIsSentAsTheMaximum)
{
    constexpr int32 clientMaximum = std::numeric_limits<int32>::max();

    ThreatListSenderCreature mob;
    mob.SetupForCombatTest(GetTestMap(), 100, 12345);
    mob.SetFaction(TEST_FACTION_HOSTILE_TO_ALL);

    ThreatManager& mgr = mob.TestGetThreatMgr();
    mgr.AddThreat(Fixated, 500000000.0f);
    mgr.AddThreat(Tank, 30000000.0f);
    mgr.AddThreat(Healer, 200000.0f);
    mgr.Update(ThreatManager::THREAT_UPDATE_INTERVAL);

    ASSERT_EQ(mob.Sent.size(), 2u);

    EXPECT_EQ(mob.Sent[0].Opcode, SMSG_HIGHEST_THREAT_UPDATE);
    EXPECT_EQ(mob.Sent[0].Threat[Fixated->GetGUID()], clientMaximum);

    EXPECT_EQ(mob.Sent[1].Opcode, SMSG_THREAT_UPDATE);
    EXPECT_EQ(mob.Sent[1].Threat[Fixated->GetGUID()], clientMaximum);
    EXPECT_EQ(mob.Sent[1].Threat[Tank->GetGUID()], clientMaximum);
    EXPECT_EQ(mob.Sent[1].Threat[Healer->GetGUID()], 20000000);

    mob.CleanupCombatState();
}
