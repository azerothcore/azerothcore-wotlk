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

#include "IntegrationTestFixture.h"
#include "MoveSpline.h"
#include "MoveSplineInit.h"
#include "MovementPackets.h"
#include "Opcodes.h"
#include "TestCreature.h"
#include "WorldPacket.h"
#include "gtest/gtest.h"
#include <vector>

namespace
{
    // Keeps the packets the creature sends to its viewers.
    class SplineSyncCaptureCreature : public TestCreature
    {
    public:
        using TestCreature::SendMessageToSet;

        void SendMessageToSet(WorldPacket const* data, bool /*self*/) const override { _sent.push_back(*data); }

        std::vector<WorldPacket> SentWithOpcode(uint16 opcode) const
        {
            std::vector<WorldPacket> packets;
            for (WorldPacket const& packet : _sent)
                if (packet.GetOpcode() == opcode)
                    packets.push_back(packet);

            return packets;
        }

    private:
        mutable std::vector<WorldPacket> _sent;
    };

    G3D::Vector3 const Start(-2017.3f, 7119.58f, 22.75f);

    // A small flying loop, the unit's position first as the leg into the cycle.
    std::vector<G3D::Vector3> Loop()
    {
        return {
            Start, { -2017.3f, 7123.58f, 22.75f }, { -2021.3f, 7123.58f, 22.75f }, { -2021.3f, 7119.58f, 22.75f }
        };
    }

    class FlightSplineSyncTest : public IntegrationTestFixture
    {
    protected:
        void SetUp() override
        {
            IntegrationTestFixture::SetUp();

            _creature = new SplineSyncCaptureCreature();
            _creature->ForceInitValues(1, 18582);
            _creature->SetTestMap(GetTestMap());
            _creature->SetInWorld(true);
            _creature->SetAlive(true);
            _creature->SetPhase(1);
            _creature->Relocate(Start.x, Start.y, Start.z, 0.0f);
        }

        void TearDown() override
        {
            _creature->SetInWorld(false);
            delete _creature;
            IntegrationTestFixture::TearDown();
        }

        void Launch(bool cyclic)
        {
            Movement::MoveSplineInit init(_creature);
            for (G3D::Vector3 const& point : Loop())
                init.Path().push_back(point);
            init.SetFly();
            if (cyclic)
                init.SetCyclic();

            init.Launch();
        }

        SplineSyncCaptureCreature* _creature = nullptr;
    };
}

// SMSG_FLIGHT_SPLINE_SYNC is the fraction of its cycle the unit has run, then its packed guid
// (CGUnit_C::OnSplineSyncEvent reads a float, then a packed guid).
TEST(FlightSplineSyncPacketTest, WritesProgressThenPackedGuid)
{
    WorldPackets::Movement::FlightSplineSync sync;
    sync.Guid = ObjectGuid::Create<HighGuid::Unit>(29802, 0x1E2B);
    sync.SplineDist = 0.4136f;

    WorldPacket const* packet = sync.Write();

    EXPECT_EQ(packet->GetOpcode(), SMSG_FLIGHT_SPLINE_SYNC);
    // float, then the packed guid: a mask byte and the guid's 6 non-zero bytes, 11 bytes as the client logged them
    ASSERT_EQ(packet->size(), 4u + 1u + 6u);
    WorldPacket data = *packet;
    EXPECT_FLOAT_EQ(data.read<float>(), 0.4136f);
    uint64 guid = 0;
    data.readPackGUID(guid);
    EXPECT_EQ(guid, sync.Guid.GetRawValue());
    EXPECT_EQ(data.rpos(), data.size());
}

TEST_F(FlightSplineSyncTest, HeartbeatSendsCycleProgress)
{
    Launch(true);
    int32 const duration = _creature->movespline->Duration();
    ASSERT_GT(duration, 0);
    _creature->movespline->updateState(duration / 4);

    _creature->Heartbeat();

    std::vector<WorldPacket> sync = _creature->SentWithOpcode(SMSG_FLIGHT_SPLINE_SYNC);
    ASSERT_EQ(sync.size(), 1u);
    WorldPacket packet = sync.front();
    float progress = packet.read<float>();
    uint64 guid = 0;
    packet.readPackGUID(guid);

    EXPECT_FLOAT_EQ(progress, float(duration / 4) / duration);
    EXPECT_EQ(guid, _creature->GetGUID().GetRawValue());
    EXPECT_EQ(packet.rpos(), packet.size());
}

// The client only resynchronises cyclic splines: a unit on a spline that ends sends nothing.
TEST_F(FlightSplineSyncTest, HeartbeatSendsNothingForASplineThatEnds)
{
    Launch(false);
    _creature->movespline->updateState(100);

    _creature->Heartbeat();

    EXPECT_TRUE(_creature->SentWithOpcode(SMSG_FLIGHT_SPLINE_SYNC).empty());
}

TEST_F(FlightSplineSyncTest, HeartbeatSendsNothingWithoutASpline)
{
    _creature->Heartbeat();

    EXPECT_TRUE(_creature->SentWithOpcode(SMSG_FLIGHT_SPLINE_SYNC).empty());
}
