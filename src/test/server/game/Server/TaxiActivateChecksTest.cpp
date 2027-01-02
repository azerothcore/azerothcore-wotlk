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
#include "DBCStores.h"
#include "MovementGenerator.h"
#include "ObjectAccessor.h"
#include "Opcodes.h"
#include "PlayerMovementMgr.h"
#include "ScriptDefines/ServerScript.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include <initializer_list>
#include <vector>

namespace
{
constexpr uint32 TEST_FLIGHT_MASTER_ENTRY = 352;
constexpr uint32 TEST_MOUNT_ENTRY = 541;

// The flight master stands at its own node; the other start node and the destination are far away.
constexpr uint32 NODE_HERE = 4;
constexpr uint32 NODE_ELSEWHERE = 6;
constexpr uint32 NODE_DESTINATION = 2;
constexpr uint32 PATH_FROM_HERE = 9001;
constexpr uint32 PATH_FROM_ELSEWHERE = 9002;
constexpr uint32 COST_FROM_HERE = 110;
constexpr uint32 COST_FROM_ELSEWHERE = 50;

class TaxiReplyCapture : public ServerScript
{
public:
    TaxiReplyCapture() : ServerScript("TaxiActivateChecksReplyCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* /*session*/, WorldPacket const& packet) override
    {
        if (!Capturing || packet.GetOpcode() != SMSG_ACTIVATETAXIREPLY)
            return;

        WorldPacket copy(packet);
        Replies.push_back(copy.read<uint32>());
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new TaxiReplyCapture();
    }

    inline static TaxiReplyCapture* Instance = nullptr;
    inline static bool Capturing = false;
    inline static std::vector<uint32> Replies;
};

class TestFlightMaster : public TestCreature
{
public:
    void Init(Map* map, ObjectGuid::LowType guidLow)
    {
        ForceInitValues(guidLow, TEST_FLIGHT_MASTER_ENTRY);

        _template.Entry = TEST_FLIGHT_MASTER_ENTRY;
        _template.faction = TEST_FACTION_HOSTILE_TO_MONSTERS;
        _template.minlevel = 80;
        _template.maxlevel = 80;
        _template.unit_class = CLASS_WARRIOR;
        _template.DamageModifier = 1.0f;
        _template.BaseAttackTime = 2000;
        _template.RangeAttackTime = 2000;
        _template.BaseVariance = 1.0f;
        _template.RangeVariance = 1.0f;
        _template.ModHealth = 1.0f;
        m_creatureInfo = &_template;

        SetTestMap(map);
        SetInWorld(true);
        SetAlive(true);
        SetPhase(1);
        SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
        SetLevel(80);
        SetMaxHealth(10000);
        SetHealth(10000);
        ReplaceAllNpcFlags(UNIT_NPC_FLAG_FLIGHTMASTER);
    }

private:
    CreatureTemplate _template{};
};

class TaxiActivateChecksTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        if (!sMovementGeneratorRegistry->HasItem(IDLE_MOTION_TYPE))
            (new IdleMovementFactory())->RegisterSelf();

        TaxiReplyCapture::EnsureRegistered();
        TaxiReplyCapture::Replies.clear();

        _savedNodesMask = sTaxiNodesMask;
        AddNode(NODE_HERE, 101.0f, 100.0f);
        AddNode(NODE_ELSEWHERE, 5000.0f, 5000.0f);
        AddNode(NODE_DESTINATION, -3000.0f, 0.0f);

        _pathFromHere = { PATH_FROM_HERE, NODE_HERE, NODE_DESTINATION, COST_FROM_HERE };
        _pathFromElsewhere = { PATH_FROM_ELSEWHERE, NODE_ELSEWHERE, NODE_DESTINATION, COST_FROM_ELSEWHERE };
        sTaxiPathSetBySource[NODE_HERE][NODE_DESTINATION] = &_pathFromHere;
        sTaxiPathSetBySource[NODE_ELSEWHERE][NODE_DESTINATION] = &_pathFromElsewhere;

        Actor = CreateTestPlayer(9901, "TaxiActor");
        Actor->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
        Actor->SetMaxHealth(1000);
        Actor->SetHealth(1000);
        Actor->SetLevel(30);
        Actor->Relocate(100.0f, 100.0f, 0.0f, 0.0f);
        Actor->GetMovementMgr().SetCanTeleport(false);
        for (uint32 node : { NODE_HERE, NODE_ELSEWHERE, NODE_DESTINATION })
            Actor->m_taxi.SetTaximaskNode(node);

        ObjectAccessor::AddObject<Player>(Actor);

        FlightMaster = new TestFlightMaster();
        FlightMaster->Init(GetTestMap(), 9910);
        FlightMaster->Relocate(102.0f, 100.0f, 0.0f, 0.0f);
        GetTestMap()->GetObjectsStore().Insert<Creature>(FlightMaster->GetGUID(), FlightMaster);

        TaxiReplyCapture::Capturing = true;
    }

    void TearDown() override
    {
        TaxiReplyCapture::Capturing = false;
        TaxiReplyCapture::Replies.clear();

        ObjectAccessor::RemoveObject<Player>(Actor);

        GetTestMap()->GetObjectsStore().Remove<Creature>(FlightMaster->GetGUID());
        delete FlightMaster;
        FlightMaster = nullptr;

        sTaxiPathSetBySource.erase(NODE_HERE);
        sTaxiPathSetBySource.erase(NODE_ELSEWHERE);
        for (uint32 node : { NODE_HERE, NODE_ELSEWHERE, NODE_DESTINATION })
            sTaxiNodesStore.SetEntry(node, nullptr);

        sTaxiNodesMask = _savedNodesMask;

        IntegrationTestFixture::TearDown();
    }

    static void AddNode(uint32 id, float x, float y)
    {
        auto* node = new TaxiNodesEntry{};
        node->ID = id;
        node->map_id = 0;
        node->x = x;
        node->y = y;
        node->z = 0.0f;
        node->MountCreatureID[0] = TEST_MOUNT_ENTRY;
        node->MountCreatureID[1] = TEST_MOUNT_ENTRY;
        sTaxiNodesStore.SetEntry(id, node);
        sTaxiNodesMask[(id - 1) / 32] |= 1 << ((id - 1) % 32);
    }

    void SendActivateTaxi(ObjectGuid guid, uint32 from, uint32 to)
    {
        WorldPacket pkt(CMSG_ACTIVATETAXI, 8 + 4 + 4);
        pkt << guid << from << to;
        Actor->GetSession()->HandleActivateTaxiOpcode(pkt);
    }

    void SendActivateTaxiExpress(ObjectGuid guid, std::vector<uint32> const& nodes)
    {
        WorldPacket pkt(CMSG_ACTIVATETAXIEXPRESS, 8 + 4 + 4 * nodes.size());
        pkt << guid << uint32(nodes.size());
        for (uint32 node : nodes)
            pkt << node;

        Actor->GetSession()->HandleActivateTaxiExpressOpcode(pkt);
    }

    static std::vector<uint32> const& Replies() { return TaxiReplyCapture::Replies; }

    TestPlayer* Actor = nullptr;
    TestFlightMaster* FlightMaster = nullptr;

private:
    TaxiMask _savedNodesMask{};
    TaxiPathEntry _pathFromHere{};
    TaxiPathEntry _pathFromElsewhere{};
};
}

// The fixture has no taxi mount creature, so through the packet handlers a request that passes the start node check
// stops at the mount lookup with ERR_TAXIUNSPECIFIEDSERVERERROR. A refused start node gets ERR_TAXINOSUCHPATH first.
TEST_F(TaxiActivateChecksTest, ActivateTaxiStartsOnlyAtTheFlightMastersNode)
{
    SendActivateTaxi(FlightMaster->GetGUID(), NODE_ELSEWHERE, NODE_DESTINATION);
    SendActivateTaxi(FlightMaster->GetGUID(), NODE_HERE, NODE_DESTINATION);

    ASSERT_EQ(Replies().size(), 2u);
    EXPECT_EQ(Replies()[0], uint32(ERR_TAXINOSUCHPATH));
    EXPECT_EQ(Replies()[1], uint32(ERR_TAXIUNSPECIFIEDSERVERERROR));
}

TEST_F(TaxiActivateChecksTest, ActivateTaxiExpressStartsOnlyAtTheFlightMastersNode)
{
    SendActivateTaxiExpress(FlightMaster->GetGUID(), { NODE_ELSEWHERE, NODE_DESTINATION });
    SendActivateTaxiExpress(FlightMaster->GetGUID(), { NODE_HERE, NODE_DESTINATION });

    ASSERT_EQ(Replies().size(), 2u);
    EXPECT_EQ(Replies()[0], uint32(ERR_TAXINOSUCHPATH));
    EXPECT_EQ(Replies()[1], uint32(ERR_TAXIUNSPECIFIEDSERVERERROR));
}

// A spell id lets the flight start without a mount model, so these flights go as far as the fare and the take-off.
TEST_F(TaxiActivateChecksTest, OnlyTheFlightMastersNodeStartsAFlight)
{
    Actor->SetMoney(10000);

    EXPECT_FALSE(Actor->ActivateTaxiPathTo({ NODE_ELSEWHERE, NODE_DESTINATION }, FlightMaster, 1));
    EXPECT_EQ(Actor->GetMoney(), 10000u);

    EXPECT_TRUE(Actor->ActivateTaxiPathTo({ NODE_HERE, NODE_DESTINATION }, FlightMaster, 1));
    EXPECT_EQ(Actor->GetMoney(), 10000u - COST_FROM_HERE); // no reputation with the flight master: no discount

    ASSERT_EQ(Replies().size(), 2u);
    EXPECT_EQ(Replies()[0], uint32(ERR_TAXINOSUCHPATH));
    EXPECT_EQ(Replies()[1], uint32(ERR_TAXIOK));
}

// Refused requests leave the player's teleport allowance alone; a flight that starts sets it.
TEST_F(TaxiActivateChecksTest, OnlyAStartedFlightAllowsTeleport)
{
    Actor->SetMoney(10000);

    SendActivateTaxi(ObjectGuid::Empty, NODE_HERE, NODE_DESTINATION);
    SendActivateTaxi(FlightMaster->GetGUID(), NODE_ELSEWHERE, NODE_DESTINATION);

    ASSERT_EQ(Replies().size(), 2u);
    EXPECT_EQ(Replies()[0], uint32(ERR_TAXITOOFARAWAY));
    EXPECT_FALSE(Actor->GetMovementMgr().CanTeleport());

    EXPECT_TRUE(Actor->ActivateTaxiPathTo({ NODE_HERE, NODE_DESTINATION }, FlightMaster, 1));
    EXPECT_TRUE(Actor->GetMovementMgr().CanTeleport());
}
