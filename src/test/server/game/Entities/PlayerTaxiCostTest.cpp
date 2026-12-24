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

#include "DBCStores.h"
#include "MoveSpline.h"
#include "MoveSplineInitArgs.h"
#include "Opcodes.h"
#include "Player.h"
#include "ScriptDefines/PlayerScript.h"
#include "ScriptDefines/ServerScript.h"
#include "ScriptMgr.h"
#include "WaypointMovementGenerator.h"
#include "WorldPacket.h"
// After game headers: IntegrationTestFixture.h pulls in using namespace testing (clashes with Field).
#include "IntegrationTestFixture.h"
#include <algorithm>
#include <array>
#include <cstddef>
#include <vector>

namespace
{
// Test-only taxi nodes A -> B -> C; each hop costs 110c, like Stormwind to Sentinel Hill
constexpr uint32 TEST_NODE_A = 21;
constexpr uint32 TEST_NODE_B = 22;
constexpr uint32 TEST_NODE_C = 23;
constexpr uint32 TEST_PATH_AB = 21;
constexpr uint32 TEST_PATH_BC = 22;
constexpr uint32 TEST_HOP_PRICE = 110;
constexpr uint32 TEST_MOUNT_ENTRY = 541;

// Friendly with the flight master: 110c * 0.95 = 104.5c, shown by the client as 104c
constexpr float TEST_FRIENDLY_DISCOUNT = 1.0f - 0.05f * (REP_FRIENDLY - REP_NEUTRAL);

class TaxiReplyCapture : public ServerScript
{
public:
    TaxiReplyCapture() : ServerScript("TaxiCostTestReplyCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (session != Session || packet.GetOpcode() != SMSG_ACTIVATETAXIREPLY)
            return;

        WorldPacket copy(packet);
        uint32 reply = 0;
        copy >> reply;
        Replies.push_back(reply);
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new TaxiReplyCapture();
    }

    inline static TaxiReplyCapture* Instance = nullptr;
    inline static WorldSession* Session = nullptr;
    inline static std::vector<uint32> Replies;
};

// Gives the test player the Friendly flight master discount (a test player has no reputation list)
class TaxiDiscountScript : public PlayerScript
{
public:
    TaxiDiscountScript() : PlayerScript("TaxiCostTestDiscount", { PLAYERHOOK_ON_GET_REPUTATION_PRICE_DISCOUNT }) { }

    void OnPlayerGetReputationPriceDiscount(Player const* player, Creature const* /*creature*/,
                                            float& discount) override
    {
        if (player == Target)
            discount = TEST_FRIENDLY_DISCOUNT;
    }

    // The later hops of a route ask with the faction of the flight master
    void OnPlayerGetReputationPriceDiscount(Player const* player, FactionTemplateEntry const* /*factionTemplate*/,
                                            float& discount) override
    {
        if (player == Target)
            discount = TEST_FRIENDLY_DISCOUNT;
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new TaxiDiscountScript();
    }

    inline static TaxiDiscountScript* Instance = nullptr;
    inline static Player const* Target = nullptr;
};

class PlayerTaxiCostTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        // the flight master stands at node A, the only node a flight may start from
        _savedNodesMask = sTaxiNodesMask;
        AddNode(TEST_NODE_A, 0.0f);
        AddNode(TEST_NODE_B, 1000.0f);
        AddNode(TEST_NODE_C, 2000.0f);
        sTaxiPathSetBySource[TEST_NODE_A][TEST_NODE_B] = &_pathAB;
        sTaxiPathSetBySource[TEST_NODE_B][TEST_NODE_C] = &_pathBC;

        _savedPathNodes = sTaxiPathNodesByPath;
        sTaxiPathNodesByPath.resize(std::max<std::size_t>(sTaxiPathNodesByPath.size(), TEST_PATH_BC + 1));
        AddPathNodes(TEST_PATH_AB, _nodesAB, 0.0f);
        AddPathNodes(TEST_PATH_BC, _nodesBC, 300.0f);

        TaxiReplyCapture::EnsureRegistered();
        TaxiDiscountScript::EnsureRegistered();

        Tester = CreateTestPlayer(9801, "TaxiTester");
        FlightMaster = CreateTestCreature(9801, 9801, TEST_FACTION_HOSTILE_TO_MONSTERS);

        TaxiReplyCapture::Session = Tester->GetSession();
        TaxiReplyCapture::Replies.clear();
        TaxiDiscountScript::Target = Tester;
    }

    void TearDown() override
    {
        TaxiReplyCapture::Session = nullptr;
        TaxiReplyCapture::Replies.clear();
        TaxiDiscountScript::Target = nullptr;

        sTaxiPathSetBySource.erase(TEST_NODE_A);
        sTaxiPathSetBySource.erase(TEST_NODE_B);
        for (uint32 nodeId : { TEST_NODE_A, TEST_NODE_B, TEST_NODE_C })
            sTaxiNodesStore.SetEntry(nodeId, nullptr);
        sTaxiNodesMask = _savedNodesMask;
        sTaxiPathNodesByPath = _savedPathNodes;

        IntegrationTestFixture::TearDown();
    }

    static void AddNode(uint32 id, float x)
    {
        auto* node = new TaxiNodesEntry{};
        node->ID = id;
        node->x = x;
        node->MountCreatureID[0] = TEST_MOUNT_ENTRY;
        node->MountCreatureID[1] = TEST_MOUNT_ENTRY;
        sTaxiNodesStore.SetEntry(id, node);
        sTaxiNodesMask[(id - 1) / 32] |= 1 << ((id - 1) % 32);
    }

    static void AddPathNodes(uint32 pathId, std::array<TaxiPathNodeEntry, 4>& nodes, float x)
    {
        sTaxiPathNodesByPath[pathId].clear();
        for (TaxiPathNodeEntry& node : nodes)
        {
            node.path = pathId;
            node.x = x;
            node.z = 50.0f;
            x += 100.0f;
            sTaxiPathNodesByPath[pathId].push_back(&node);
        }
    }

    // The mount creature has no template here, so the flight goes through the spell case's mount check
    bool Fly(std::vector<uint32> const& nodes)
    {
        return Tester->ActivateTaxiPathTo(nodes, FlightMaster, 1);
    }

    TestPlayer* Tester = nullptr;
    TestCreature* FlightMaster = nullptr;

private:
    TaxiMask _savedNodesMask{};
    TaxiPathEntry _pathAB{ TEST_PATH_AB, TEST_NODE_A, TEST_NODE_B, TEST_HOP_PRICE };
    TaxiPathEntry _pathBC{ TEST_PATH_BC, TEST_NODE_B, TEST_NODE_C, TEST_HOP_PRICE };
    TaxiPathNodesByPath _savedPathNodes;
    std::array<TaxiPathNodeEntry, 4> _nodesAB{};
    std::array<TaxiPathNodeEntry, 4> _nodesBC{};
};
}

TEST_F(PlayerTaxiCostTest, ShownPriceIsEnough)
{
    Tester->SetMoney(104);

    EXPECT_TRUE(Fly({ TEST_NODE_A, TEST_NODE_B }));
    ASSERT_EQ(TaxiReplyCapture::Replies.size(), 1u);
    EXPECT_EQ(TaxiReplyCapture::Replies[0], uint32(ERR_TAXIOK));
    EXPECT_EQ(Tester->GetMoney(), 0u);
}

TEST_F(PlayerTaxiCostTest, ChargesTheShownPrice)
{
    Tester->SetMoney(1000);

    EXPECT_TRUE(Fly({ TEST_NODE_A, TEST_NODE_B }));
    EXPECT_EQ(Tester->GetMoney(), 1000u - 104u);
}

TEST_F(PlayerTaxiCostTest, ExpressRouteCostsTheSumOfRoundedHops)
{
    // The client shows 104c + 104c; the first hop is paid at the start
    Tester->SetMoney(208);

    EXPECT_TRUE(Fly({ TEST_NODE_A, TEST_NODE_B, TEST_NODE_C }));
    ASSERT_EQ(TaxiReplyCapture::Replies.size(), 1u);
    EXPECT_EQ(TaxiReplyCapture::Replies[0], uint32(ERR_TAXIOK));
    EXPECT_EQ(Tester->GetMoney(), 104u);
}

TEST_F(PlayerTaxiCostTest, LaterHopsCostTheShownPriceToo)
{
    Tester->SetMoney(1000);
    ASSERT_TRUE(Fly({ TEST_NODE_A, TEST_NODE_B, TEST_NODE_C }));
    ASSERT_EQ(Tester->m_taxi.GetPath().size(), 3u);
    Tester->SetMoney(1000);

    // fly the whole route: the second hop is paid on the way
    FlightPathMovementGenerator flight;
    ASSERT_TRUE(flight.LoadPath(Tester));

    Movement::MoveSplineInitArgs spline;
    spline.path.emplace_back(0.0f, 0.0f, 0.0f);     // a flight's spline starts at the player
    for (TaxiPathNodeEntry const* node : flight.GetPath())
        spline.path.emplace_back(node->x, node->y, node->z);
    spline.velocity = 32.0f;
    Tester->movespline->Initialize(spline);
    Tester->movespline->updateState(10 * MINUTE * IN_MILLISECONDS);
    flight.DoUpdate(Tester, 0);

    EXPECT_EQ(Tester->GetMoney(), 1000u - 104u);
}

TEST(PlayerTaxiHopCostTest, RoundsEachHopToTheNearestCopper)
{
    struct Case
    {
        uint32 Cost;
        ReputationRank Rank;
        uint32 Expected;
    };

    // Prices from TaxiPath.dbc and what the client shows for them
    Case const cases[] = {
        { 110, REP_NEUTRAL, 110 },
        { 110, REP_FRIENDLY, 104 },     // 104.5
        { 875, REP_FRIENDLY, 831 },     // 831.25
        { 5, REP_HONORED, 4 },          // 4.5
        { 50, REP_REVERED, 42 },        // 42.5
        { 330, REP_REVERED, 280 },      // 280.5
        { 630, REP_REVERED, 536 },      // 535.5
        { 6000, REP_EXALTED, 4800 },
    };

    for (Case const& c : cases)
    {
        float const discount = 1.0f - 0.05f * (c.Rank - REP_NEUTRAL);
        EXPECT_EQ(PlayerTaxi::GetDiscountedHopCost(c.Cost, discount), c.Expected)
            << "cost " << c.Cost << " rank " << c.Rank;
    }
}
