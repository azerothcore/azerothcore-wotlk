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
#include "MoveSpline.h"
#include "MoveSplineInit.h"
#include "Opcodes.h"
#include "PlayerMovementMgr.h"
#include "ScriptDefines/ServerScript.h"
#include "Timer.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include "gtest/gtest.h"
#include <vector>

namespace
{
    struct SentRelay
    {
        WorldSession* Session;
        uint16 Opcode;
        WorldPacket Packet;
    };

    // Collects the MSG_MOVE_ROOT / MSG_MOVE_UNROOT messages the server sends while Capturing is set (the test sessions
    // have no socket).
    class MoveRootRelayCapture : public ServerScript
    {
    public:
        MoveRootRelayCapture() : ServerScript("MoveRootRelayCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

        void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
        {
            if (!Capturing || (packet.GetOpcode() != MSG_MOVE_ROOT && packet.GetOpcode() != MSG_MOVE_UNROOT))
                return;

            Sent.push_back(SentRelay{ session, packet.GetOpcode(), packet });
        }

        static void EnsureRegistered()
        {
            if (!Instance)
                Instance = new MoveRootRelayCapture();
        }

        inline static MoveRootRelayCapture* Instance = nullptr;
        inline static bool Capturing = false;
        inline static std::vector<SentRelay> Sent;
    };

    Position const SplineEnd(-1374.33f, 445.73f, 84.0f, 1.5f);
    // Off the map: Position::IsPositionValid() fails
    Position const InvalidEnd(100000.0f, 445.73f, 84.0f, 1.5f);
    // A passenger's offset on its vehicle
    Position const SeatOffset(0.5f, -0.25f, 2.0f, 0.0f);
    // An implausible seat offset: added to SplineEnd, it fails the map sanity bound
    Position const InvalidSeatOffset(100000.0f, 0.0f, 0.0f, 0.0f);
    ObjectGuid const VehicleGuid = ObjectGuid::Create<HighGuid::Vehicle>(34812, 9303);

    class MoveSplineDoneRelayTest : public IntegrationTestFixture
    {
    protected:
        void SetUp() override
        {
            IntegrationTestFixture::SetUp();
            MoveRootRelayCapture::EnsureRegistered();

            Mover = CreateTestPlayer(9301, "Splinemover");
            // A logged-in player's client moves it: roots go to that client, not into the server's movement flags
            Mover->SetUnitFlag(UNIT_FLAG_PLAYER_CONTROLLED);
            Observer = CreateTestPlayer(9302, "Splineobserver");
            Mover->Relocate(-1372.0f, 445.73f, 84.0f, 0.0f);
            Observer->Relocate(-1370.0f, 445.73f, 84.0f, 0.0f);
            // The observer sees the mover, so it is one of the players the mover's messages go to
            Observer->GetObjectVisibilityContainer().LinkWorldObjectVisibility(Mover);

            MoveRootRelayCapture::Sent.clear();
            MoveRootRelayCapture::Capturing = true;
        }

        void TearDown() override
        {
            MoveRootRelayCapture::Capturing = false;
            MoveRootRelayCapture::Sent.clear();
            Observer->GetObjectVisibilityContainer().UnlinkWorldObjectVisibility(Mover);

            IntegrationTestFixture::TearDown();
        }

        // Boarding or leaving a vehicle: a spline the client has to report done, after which the server tells the
        // players around about the mover's root state
        void LaunchTransportChangeSpline(bool boarding = false)
        {
            // Vehicle::AddPassenger roots the passenger before its boarding spline
            if (boarding)
                Mover->SetControlled(true, UNIT_STATE_ROOT);

            Movement::MoveSplineInit init(Mover);
            init.MoveTo(SplineEnd.GetPositionX(), SplineEnd.GetPositionY(), SplineEnd.GetPositionZ(), false, true);
            if (boarding)
                init.SetTransportEnter();
            else
                init.SetTransportExit();
            init.Launch();
            Mover->GetMovementMgr().SetExpectingChangeTransport(true);
        }

        // CMSG_MOVE_SPLINE_DONE as the client sends it: packed mover guid, movement info, spline id. A passenger
        // (seatOffset given) adds the vehicle and its seat offset to the movement info.
        void SendSplineDone(uint32 splineId, Position const& end = SplineEnd, Position const* seatOffset = nullptr,
            uint32 movementFlags = 0)
        {
            if (seatOffset)
                movementFlags |= MOVEMENTFLAG_ONTRANSPORT;

            WorldPacket packet(CMSG_MOVE_SPLINE_DONE, 64);
            packet << Mover->GetPackGUID();
            packet << movementFlags;
            packet << uint16(0);                                    // movement flags 2
            packet << uint32(1234);                                 // client time
            packet << end.GetPositionX() << end.GetPositionY() << end.GetPositionZ() << end.GetOrientation();
            if (seatOffset)
            {
                packet << VehicleGuid.WriteAsPacked();
                packet << seatOffset->GetPositionX() << seatOffset->GetPositionY() << seatOffset->GetPositionZ()
                    << seatOffset->GetOrientation();
                packet << uint32(0);                                // transport time
                packet << int8(0);                                  // seat
            }
            packet << uint32(0);                                    // fall time
            packet << splineId;

            _sendTimeBefore = getMSTime();
            Mover->GetSession()->HandleMoveSplineDoneOpcode(packet);
            _sendTimeAfter = getMSTime();
        }

        // MSG_MOVE_ROOT / MSG_MOVE_UNROOT starts with the packed guid of the unit it is about, then its movement info.
        // A passenger's (seatOffset given) carries its vehicle and seat offset.
        void ExpectRelayAboutMover(Opcodes opcode, Position const* seatOffset = nullptr)
        {
            ASSERT_EQ(MoveRootRelayCapture::Sent.size(), 1u);
            SentRelay relay = MoveRootRelayCapture::Sent.front();
            EXPECT_EQ(relay.Session, Observer->GetSession());
            EXPECT_EQ(relay.Opcode, opcode);

            uint64 guid = 0;
            relay.Packet.readPackGUID(guid);
            EXPECT_EQ(ObjectGuid(guid), Mover->GetGUID());
            EXPECT_EQ(relay.Packet.read<uint32>(), uint32(seatOffset ? MOVEMENTFLAG_ONTRANSPORT : 0)); // movement flags
            EXPECT_EQ(relay.Packet.read<uint16>(), 0u);             // movement flags 2
            // Server time, not the client's: the test session has no time sync, so the handler falls back to now
            uint32 time = relay.Packet.read<uint32>();
            EXPECT_GE(time, _sendTimeBefore);
            EXPECT_LE(time, _sendTimeAfter);
            EXPECT_FLOAT_EQ(relay.Packet.read<float>(), SplineEnd.GetPositionX());
            EXPECT_FLOAT_EQ(relay.Packet.read<float>(), SplineEnd.GetPositionY());
            EXPECT_FLOAT_EQ(relay.Packet.read<float>(), SplineEnd.GetPositionZ());
            EXPECT_FLOAT_EQ(relay.Packet.read<float>(), SplineEnd.GetOrientation());
            if (seatOffset)
            {
                uint64 transportGuid = 0;
                relay.Packet.readPackGUID(transportGuid);
                EXPECT_EQ(ObjectGuid(transportGuid), VehicleGuid);
                EXPECT_FLOAT_EQ(relay.Packet.read<float>(), seatOffset->GetPositionX());
                EXPECT_FLOAT_EQ(relay.Packet.read<float>(), seatOffset->GetPositionY());
                EXPECT_FLOAT_EQ(relay.Packet.read<float>(), seatOffset->GetPositionZ());
                EXPECT_FLOAT_EQ(relay.Packet.read<float>(), seatOffset->GetOrientation());
                EXPECT_EQ(relay.Packet.read<uint32>(), 0u);         // transport time
                EXPECT_EQ(relay.Packet.read<int8>(), 0);            // seat
            }
            EXPECT_EQ(relay.Packet.read<uint32>(), 0u);             // fall time
            EXPECT_EQ(relay.Packet.rpos(), relay.Packet.size());
        }

        TestPlayer* Mover = nullptr;
        TestPlayer* Observer = nullptr;

    private:
        uint32 _sendTimeBefore = 0;
        uint32 _sendTimeAfter = 0;
    };
}

// cppcheck-suppress syntaxError
TEST_F(MoveSplineDoneRelayTest, UnrootRelayNamesTheMover)
{
    LaunchTransportChangeSpline();
    SendSplineDone(Mover->movespline->GetId());

    EXPECT_FALSE(Mover->GetMovementMgr().IsExpectingChangeTransport());
    ExpectRelayAboutMover(MSG_MOVE_UNROOT);
}

// A boarding passenger is rooted: the observer gets the root with the passenger's seat
TEST_F(MoveSplineDoneRelayTest, PassengerRootRelayNamesTheMover)
{
    LaunchTransportChangeSpline(true);
    ASSERT_TRUE(Mover->HasUnitState(UNIT_STATE_ROOT));
    ASSERT_FALSE(Mover->HasUnitMovementFlag(MOVEMENTFLAG_ROOT));
    SendSplineDone(Mover->movespline->GetId(), SplineEnd, &SeatOffset);

    EXPECT_FALSE(Mover->GetMovementMgr().IsExpectingChangeTransport());
    ExpectRelayAboutMover(MSG_MOVE_ROOT, &SeatOffset);
}

// A rooted unit doesn't move: the root relay carries no moving flags
TEST_F(MoveSplineDoneRelayTest, RootRelayDropsMovingFlags)
{
    LaunchTransportChangeSpline(true);
    SendSplineDone(Mover->movespline->GetId(), SplineEnd, &SeatOffset, MOVEMENTFLAG_FORWARD | MOVEMENTFLAG_STRAFE_LEFT);

    ExpectRelayAboutMover(MSG_MOVE_ROOT, &SeatOffset);
}

// A spline done for another spline is not the transport change: nothing is relayed
TEST_F(MoveSplineDoneRelayTest, OtherSplineRelaysNothing)
{
    LaunchTransportChangeSpline();
    SendSplineDone(Mover->movespline->GetId() + 1);

    EXPECT_TRUE(Mover->GetMovementMgr().IsExpectingChangeTransport());
    EXPECT_TRUE(MoveRootRelayCapture::Sent.empty());
}

// The relay passes the client's position on: an invalid one is not relayed, and the transport change is still done
TEST_F(MoveSplineDoneRelayTest, InvalidPositionRelaysNothing)
{
    LaunchTransportChangeSpline();
    SendSplineDone(Mover->movespline->GetId(), InvalidEnd);

    EXPECT_FALSE(Mover->GetMovementMgr().IsExpectingChangeTransport());
    EXPECT_TRUE(MoveRootRelayCapture::Sent.empty());
}

// A passenger whose seat offset fails the map sanity bound is not relayed either
TEST_F(MoveSplineDoneRelayTest, InvalidSeatOffsetRelaysNothing)
{
    LaunchTransportChangeSpline();
    SendSplineDone(Mover->movespline->GetId(), SplineEnd, &InvalidSeatOffset);

    EXPECT_FALSE(Mover->GetMovementMgr().IsExpectingChangeTransport());
    EXPECT_TRUE(MoveRootRelayCapture::Sent.empty());
}
