/*
 * This file is part of the AzerothCore Project. See AUTHORS file for Copyright information
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by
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
#include "DBCStore.h"
#include "DBCStores.h"
#include "DBCStructure.h"
#include "Define.h"
#include "MotionMaster.h"
#include "MovementGenerator.h"
#include "MoveSpline.h"
#include "MoveSplineInit.h"
#include "Object.h"
#include "ObjectGuid.h"
#include "Position.h"
#include "Spline.h"
#include "Transport.h"
#include "Unit.h"
#include "UnitDefines.h"
#include "IntegrationTestFixture.h"
#include "TestCreature.h"
#include "gtest/gtest.h"
#include <G3D/Vector3.h>
#include <cmath>
#include <memory>

namespace
{
    constexpr uint32 TEST_DISPLAY_ID = 99640;
    constexpr uint32 TEST_MODEL_ID = 99640;

    class DummyTransport : public Transport
    {
    public:
        void InitForTest(ObjectGuid guid, Position const& pos)
        {
            Object::_Create(guid);
            Relocate(pos);
        }

        void AddPassenger(WorldObject* /*passenger*/, bool /*withAll*/) override { }
        void RemovePassenger(WorldObject* /*passenger*/, bool /*withAll*/) override { }
    };

    class TransportSplineOrientationTest : public IntegrationTestFixture
    {
    protected:
        static void SetUpTestSuite()
        {
            auto* modelData = new CreatureModelDataEntry{};
            modelData->Id = TEST_MODEL_ID;
            modelData->Scale = 1.0f;
            modelData->CollisionWidth = 1.0f;
            modelData->CollisionHeight = 2.0f;
            sCreatureModelDataStore.SetEntry(TEST_MODEL_ID, modelData);

            auto* displayInfo = new CreatureDisplayInfoEntry{};
            displayInfo->Displayid = TEST_DISPLAY_ID;
            displayInfo->ModelId = TEST_MODEL_ID;
            displayInfo->scale = 1.0f;
            sCreatureDisplayInfoStore.SetEntry(TEST_DISPLAY_ID, displayInfo);
        }

        static void TearDownTestSuite()
        {
            sCreatureDisplayInfoStore.SetEntry(TEST_DISPLAY_ID, nullptr);
            sCreatureModelDataStore.SetEntry(TEST_MODEL_ID, nullptr);
        }

        void SetUp() override
        {
            IntegrationTestFixture::SetUp();

            if (!sMovementGeneratorRegistry->HasItem(IDLE_MOTION_TYPE))
                (new IdleMovementFactory())->RegisterSelf();

            _creature = new TestCreature();
            _creature->ForceInitValues(9870, 18582);
            _creature->SetTestMap(GetTestMap());
            _creature->SetInWorld(true);
            _creature->SetAlive(true);
            _creature->SetPhase(1);
            _creature->SetNativeDisplayId(TEST_DISPLAY_ID);
            _creature->GetMotionMaster()->MoveIdle();
        }

        void TearDown() override
        {
            _creature->SetTransport(nullptr);
            _transport.reset();
            _creature->SetInWorld(false);
            delete _creature;
            IntegrationTestFixture::TearDown();
        }

        void AttachToTransport(float transportO, float localO, float localZ = 1.0f)
        {
            _transport = std::make_unique<DummyTransport>();
            _transport->InitForTest(ObjectGuid::Create<HighGuid::Mo_Transport>(1),
                Position(100.0f, 200.0f, 50.0f, transportO));

            float wx = 2.0f;
            float wy = 0.0f;
            float wz = localZ;
            float wo = localO;
            _transport->CalculatePassengerPosition(wx, wy, wz, &wo);

            _creature->SetTransport(_transport.get());
            _creature->AddUnitMovementFlag(MOVEMENTFLAG_ONTRANSPORT);
            _creature->m_movementInfo.transport.guid = _transport->GetGUID();
            _creature->m_movementInfo.transport.pos.Relocate(2.0f, 0.0f, localZ, localO);
            _creature->Relocate(wx, wy, wz, wo);
        }

        TestCreature* GetCreature() const { return _creature; }

    private:
        TestCreature* _creature = nullptr;
        std::unique_ptr<DummyTransport> _transport;
    };
}

TEST_F(TransportSplineOrientationTest, TransportOrientationFixedSplineDoesNotDoubleRotate)
{
    TestCreature* creature = GetCreature();
    float const transportO = float(M_PI) / 2.0f;
    float const localO = 0.25f;
    AttachToTransport(transportO, localO);

    Movement::MoveSplineInit init(creature);
    init.DisableTransportPathTransformations();
    init.MoveTo(6.0f, 0.0f, 1.0f, false, true);
    init.SetOrientationFixed(true);
    init.SetVelocity(4.0f);
    ASSERT_GT(init.Launch(), 0);

    creature->Unit::Update(250);

    EXPECT_NEAR(creature->movespline->ComputePosition().orientation, localO, 0.001f);
    EXPECT_NEAR(creature->GetTransOffsetO(), localO, 0.001f);
    EXPECT_NEAR(creature->GetOrientation(), Position::NormalizeOrientation(transportO + localO), 0.001f);

    // Stop the move, turn on the stationary transport, and start a new move that keeps the facing.
    Movement::MoveSplineInit(creature).Stop();
    ASSERT_TRUE(creature->movespline->Finalized());

    float const turnedLocalO = float(M_PI);
    creature->SetInFront(creature->GetTransport());

    Movement::MoveSplineInit turnedInit(creature);
    turnedInit.DisableTransportPathTransformations();
    turnedInit.MoveTo(6.0f, 0.0f, 1.0f, false, true);
    turnedInit.SetOrientationFixed(true);
    turnedInit.SetVelocity(4.0f);
    ASSERT_GT(turnedInit.Launch(), 0);

    creature->Unit::Update(250);

    EXPECT_NEAR(creature->movespline->ComputePosition().orientation, turnedLocalO, 0.001f);
    EXPECT_NEAR(creature->GetTransOffsetO(), turnedLocalO, 0.001f);
    EXPECT_NEAR(creature->GetOrientation(), Position::NormalizeOrientation(transportO + turnedLocalO), 0.001f);
}

TEST_F(TransportSplineOrientationTest, TransportFallingSplineDoesNotDoubleRotate)
{
    TestCreature* creature = GetCreature();
    float const transportO = float(M_PI) / 2.0f;
    float const localO = 0.4f;
    AttachToTransport(transportO, localO, 10.0f);

    Movement::MoveSplineInit init(creature);
    init.DisableTransportPathTransformations();
    init.MoveTo(2.0f, 0.0f, 1.0f, false, true);
    init.SetFall();
    ASSERT_GT(init.Launch(), 0);

    creature->Unit::Update(250);

    EXPECT_NEAR(creature->movespline->ComputePosition().orientation, localO, 0.001f);
    EXPECT_NEAR(creature->GetTransOffsetO(), localO, 0.001f);
    EXPECT_NEAR(creature->GetOrientation(), Position::NormalizeOrientation(transportO + localO), 0.001f);
}

TEST_F(TransportSplineOrientationTest, TransportCatmullRomSplineUsesLocalFacingForLeadIn)
{
    TestCreature* creature = GetCreature();
    float const transportO = float(M_PI) / 2.0f;
    float const localO = 0.0f;
    AttachToTransport(transportO, localO);

    Movement::MoveSplineInit init(creature);
    init.DisableTransportPathTransformations();
    init.Path().push_back(G3D::Vector3(2.0f, 0.0f, 1.0f));
    init.Path().push_back(G3D::Vector3(6.0f, 0.0f, 1.0f));
    init.Path().push_back(G3D::Vector3(10.0f, 2.0f, 1.0f));
    init.SetSmooth();
    init.SetVelocity(4.0f);
    ASSERT_GT(init.Launch(), 0);

    G3D::Vector3 const leadIn = creature->movespline->_Spline().getPoint(0);
    EXPECT_NEAR(leadIn.x, 1.0f, 0.001f);
    EXPECT_NEAR(leadIn.y, 0.0f, 0.001f);
    EXPECT_NEAR(leadIn.z, 1.0f, 0.001f);
}
