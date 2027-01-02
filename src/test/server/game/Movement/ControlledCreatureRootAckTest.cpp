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

// Game headers first: IntegrationTestFixture.h pulls in using namespace testing
#include "Creature.h"
#include "CreatureData.h"
#include "DBCStores.h"
#include "DBCStructure.h"
#include "MovementGenerator.h"
#include "MoveSpline.h"
#include "MoveSplineInit.h"
#include "ObjectAccessor.h"
#include "ObjectGuid.h"
#include "ObjectMgr.h"
#include "Opcodes.h"
#include "Player.h"
#include "PlayerMovementMgr.h"
#include "Position.h"
#include "ScriptDefines/MovementHandlerScript.h"
#include "ScriptDefines/ServerScript.h"
#include "ScriptMgr.h"
#include "Unit.h"
#include "UnitDefines.h"
#include "UpdateFields.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include "gtest/gtest.h"
#include <string>
#include <vector>

namespace
{
    constexpr uint32 TEST_DISPLAY_ID = 90270;
    constexpr uint32 TEST_MODEL_ID = 90270;
    constexpr uint32 TEST_CREATURE_ENTRY = 90271;

    Position const StartPos(10.0f, 20.0f, 30.0f, 1.0f);

    struct RootPacketEvent
    {
        Player* Receiver = nullptr;
        uint16 Opcode = 0;
        ObjectGuid UnitGuid;
        uint32 Counter = 0;
    };

    class ControlledCreatureRootCapture : public ServerScript
    {
    public:
        ControlledCreatureRootCapture()
            : ServerScript("ControlledCreatureRootCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

        void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
        {
            if (!Capturing)
                return;

            uint16 const opcode = packet.GetOpcode();
            if (opcode != SMSG_FORCE_MOVE_ROOT && opcode != SMSG_FORCE_MOVE_UNROOT &&
                opcode != MSG_MOVE_ROOT && opcode != MSG_MOVE_UNROOT &&
                opcode != SMSG_SPLINE_MOVE_ROOT && opcode != SMSG_SPLINE_MOVE_UNROOT)
                return;

            WorldPacket copy(packet);
            ObjectGuid guid;
            copy >> guid.ReadAsPacked();

            uint32 counter = 0;
            if (opcode == SMSG_FORCE_MOVE_ROOT || opcode == SMSG_FORCE_MOVE_UNROOT)
                copy >> counter;

            Events.push_back(RootPacketEvent{ session->GetPlayer(), opcode, guid, counter });
        }

        static void Start()
        {
            if (!Instance)
                Instance = new ControlledCreatureRootCapture();

            Events.clear();
            Capturing = true;
        }

        static void Clear()
        {
            Events.clear();
        }

        static void Stop()
        {
            Capturing = false;
            Events.clear();
        }

        static std::vector<RootPacketEvent> EventsFor(Player const* receiver, uint16 opcode, ObjectGuid unitGuid)
        {
            std::vector<RootPacketEvent> matched;
            for (RootPacketEvent const& ev : Events)
                if (ev.Receiver == receiver && ev.Opcode == opcode && ev.UnitGuid == unitGuid)
                    matched.push_back(ev);

            return matched;
        }

        inline static ControlledCreatureRootCapture* Instance = nullptr;
        inline static bool Capturing = false;
        inline static std::vector<RootPacketEvent> Events;
    };

    class ControlledCreatureRootAckTest : public IntegrationTestFixture
    {
    protected:
        static void SetUpTestSuite()
        {
            ScriptRegistry<MovementHandlerScript>::InitEnabledHooksIfNeeded(MOVEMENTHOOK_END);
            if (!sMovementGeneratorRegistry->HasItem(IDLE_MOTION_TYPE))
                (new IdleMovementFactory())->RegisterSelf();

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

            CreatureTemplate tmpl{};
            tmpl.Entry = TEST_CREATURE_ENTRY;
            tmpl.faction = TEST_FACTION_HOSTILE_TO_MONSTERS;
            sObjectMgr->AddCreatureTemplateForTest(tmpl);

            Controller = CreatePlayer(9861, "Controller");
            Observer = CreatePlayer(9862, "Observer");
            Victim = CreatePlayer(9865, "Victim");

            CreatureA = CreateCreature(9863);
            CreatureB = CreateCreature(9864);

            for (Unit* unit : std::vector<Unit*>{ Victim, CreatureA, CreatureB })
            {
                Observer->GetObjectVisibilityContainer().LinkWorldObjectVisibility(unit);
                Controller->GetObjectVisibilityContainer().LinkWorldObjectVisibility(unit);
            }

            ControlledCreatureRootCapture::Start();
        }

        void TearDown() override
        {
            ControlledCreatureRootCapture::Stop();

            for (TestCreature* creature : { CreatureA, CreatureB })
            {
                creature->RemoveAllAuras();
                creature->RemoveCharmedBy(nullptr);
                creature->AttackStop();
                creature->CombatStop();
                if (creature->IsInWorld())
                    GetTestMap()->GetObjectsStore().Remove<Creature>(creature->GetGUID());
            }

            Victim->RemoveAllAuras();
            Victim->RemoveCharmedBy(nullptr);
            Victim->SetMover(Victim);

            Controller->SetMover(Controller);
            Controller->SetViewpoint(Victim, false);
            Controller->SetViewpoint(CreatureA, false);
            Controller->SetViewpoint(CreatureB, false);

            for (Unit* unit : std::vector<Unit*>{ Controller, Observer, Victim, CreatureA, CreatureB })
                unit->GetObjectVisibilityContainer().CleanVisibilityReferences();

            for (Player* player : { Controller, Observer, Victim })
                ObjectAccessor::RemoveObject<Player>(player);

            sObjectMgr->RemoveCreatureTemplateForTest(TEST_CREATURE_ENTRY);
            IntegrationTestFixture::TearDown();
        }

        TestPlayer* CreatePlayer(ObjectGuid::LowType guidLow, std::string const& name)
        {
            TestPlayer* player = CreateTestPlayer(guidLow, name);
            player->GetSession()->IncrementOrderCounter();
            player->SetUnitFlag(UNIT_FLAG_PLAYER_CONTROLLED);
            player->SetDisplayId(TEST_DISPLAY_ID);
            player->SetNativeDisplayId(TEST_DISPLAY_ID);
            player->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
            player->SetMaxHealth(10000);
            player->SetHealth(10000);
            player->setDeathState(DeathState::Alive);
            player->Relocate(StartPos);
            ObjectAccessor::AddObject<Player>(player);
            return player;
        }

        TestCreature* CreateCreature(ObjectGuid::LowType guidLow)
        {
            TestCreature* creature = CreateTestCreature(guidLow, TEST_CREATURE_ENTRY, TEST_FACTION_HOSTILE_TO_MONSTERS);
            creature->SetEntry(TEST_CREATURE_ENTRY);
            creature->SetDisplayId(TEST_DISPLAY_ID);
            creature->SetNativeDisplayId(TEST_DISPLAY_ID);
            creature->Relocate(StartPos);
            GetTestMap()->GetObjectsStore().Insert<Creature>(creature->GetGUID(), creature);
            return creature;
        }

        void PossessCreature(TestCreature* creature, bool clearCapture = true)
        {
            creature->AddUnitState(UNIT_STATE_CHARMED | UNIT_STATE_POSSESSED);
            creature->SetGuidValue(UNIT_FIELD_CHARMEDBY, Controller->GetGUID());
            Controller->SetGuidValue(UNIT_FIELD_CHARM, creature->GetGUID());
            creature->SetUnitFlag(UNIT_FLAG_PLAYER_CONTROLLED | UNIT_FLAG_POSSESSED);
            Controller->SetClientControl(creature, true);
            ASSERT_EQ(Controller->m_mover, creature);
            if (clearCapture)
                ControlledCreatureRootCapture::Clear();
        }

        void SendRootAck(Opcodes opcode, Unit const* unit, uint32 counter, uint32 flags, Player* sender = nullptr)
        {
            WorldPacket packet(opcode, 64);
            packet << unit->GetPackGUID();
            packet << counter;
            packet << flags;
            packet << uint16(0);
            packet << uint32(1000);
            packet << StartPos.GetPositionX() << StartPos.GetPositionY() << StartPos.GetPositionZ();
            packet << StartPos.GetOrientation();
            packet << uint32(0);
            (sender ? sender : Controller)->GetSession()->HandleMoveRootAck(packet);
        }

        uint32 LastForceCounter(uint16 opcode, ObjectGuid unitGuid)
        {
            auto const events = ControlledCreatureRootCapture::EventsFor(Controller, opcode, unitGuid);
            EXPECT_FALSE(events.empty());
            return events.empty() ? 0 : events.back().Counter;
        }

        TestPlayer* Controller = nullptr;
        TestPlayer* Observer = nullptr;
        TestPlayer* Victim = nullptr;
        TestCreature* CreatureA = nullptr;
        TestCreature* CreatureB = nullptr;
    };
}

// cppcheck-suppress syntaxError
TEST_F(ControlledCreatureRootAckTest, ControlledCreatureRootAndUnrootRelayToObserver)
{
    PossessCreature(CreatureA);

    CreatureA->SetControlled(true, UNIT_STATE_ROOT);
    uint32 const rootCounter = LastForceCounter(SMSG_FORCE_MOVE_ROOT, CreatureA->GetGUID());

    ControlledCreatureRootCapture::Clear();
    SendRootAck(CMSG_FORCE_MOVE_ROOT_ACK, CreatureA, rootCounter, MOVEMENTFLAG_ROOT);
    EXPECT_EQ(ControlledCreatureRootCapture::EventsFor(Observer, MSG_MOVE_ROOT, CreatureA->GetGUID()).size(), 1u);

    ControlledCreatureRootCapture::Clear();
    CreatureA->SetControlled(false, UNIT_STATE_ROOT);
    uint32 const unrootCounter = LastForceCounter(SMSG_FORCE_MOVE_UNROOT, CreatureA->GetGUID());

    ControlledCreatureRootCapture::Clear();
    SendRootAck(CMSG_FORCE_MOVE_UNROOT_ACK, CreatureA, unrootCounter, MOVEMENTFLAG_NONE);
    EXPECT_EQ(ControlledCreatureRootCapture::EventsFor(Observer, MSG_MOVE_UNROOT, CreatureA->GetGUID()).size(), 1u);

    // Repeating the same unroot counter is ignored
    ControlledCreatureRootCapture::Clear();
    SendRootAck(CMSG_FORCE_MOVE_UNROOT_ACK, CreatureA, unrootCounter, MOVEMENTFLAG_NONE);
    EXPECT_TRUE(ControlledCreatureRootCapture::EventsFor(Observer, MSG_MOVE_UNROOT, CreatureA->GetGUID()).empty());
}

// cppcheck-suppress syntaxError
TEST_F(ControlledCreatureRootAckTest, ControlledCreatureRapidRootChangesAcceptOnlyLatestCounter)
{
    PossessCreature(CreatureA);

    CreatureA->SetControlled(true, UNIT_STATE_ROOT);
    uint32 const firstRootCounter = LastForceCounter(SMSG_FORCE_MOVE_ROOT, CreatureA->GetGUID());

    CreatureA->SetControlled(false, UNIT_STATE_ROOT);
    uint32 const unrootCounter = LastForceCounter(SMSG_FORCE_MOVE_UNROOT, CreatureA->GetGUID());

    CreatureA->SetControlled(true, UNIT_STATE_ROOT);
    uint32 const latestRootCounter = LastForceCounter(SMSG_FORCE_MOVE_ROOT, CreatureA->GetGUID());

    ControlledCreatureRootCapture::Clear();
    SendRootAck(CMSG_FORCE_MOVE_ROOT_ACK, CreatureA, firstRootCounter, MOVEMENTFLAG_ROOT);
    SendRootAck(CMSG_FORCE_MOVE_UNROOT_ACK, CreatureA, unrootCounter, MOVEMENTFLAG_NONE);
    EXPECT_TRUE(ControlledCreatureRootCapture::EventsFor(Observer, MSG_MOVE_ROOT, CreatureA->GetGUID()).empty());
    EXPECT_TRUE(ControlledCreatureRootCapture::EventsFor(Observer, MSG_MOVE_UNROOT, CreatureA->GetGUID()).empty());

    SendRootAck(CMSG_FORCE_MOVE_ROOT_ACK, CreatureA, latestRootCounter, MOVEMENTFLAG_ROOT);
    EXPECT_EQ(ControlledCreatureRootCapture::EventsFor(Observer, MSG_MOVE_ROOT, CreatureA->GetGUID()).size(), 1u);

    ControlledCreatureRootCapture::Clear();
    SendRootAck(CMSG_FORCE_MOVE_ROOT_ACK, CreatureA, latestRootCounter, MOVEMENTFLAG_ROOT);
    EXPECT_TRUE(ControlledCreatureRootCapture::EventsFor(Observer, MSG_MOVE_ROOT, CreatureA->GetGUID()).empty());
}

// cppcheck-suppress syntaxError
TEST_F(ControlledCreatureRootAckTest, ControlledCreatureUnaskedRootAckIsIgnored)
{
    PossessCreature(CreatureA);

    uint32 const unusedCounter = Controller->GetSession()->GetOrderCounter();
    SendRootAck(CMSG_FORCE_MOVE_ROOT_ACK, CreatureA, unusedCounter, MOVEMENTFLAG_ROOT);
    EXPECT_TRUE(ControlledCreatureRootCapture::EventsFor(Observer, MSG_MOVE_ROOT, CreatureA->GetGUID()).empty());

    CreatureA->SetControlled(true, UNIT_STATE_ROOT);
    uint32 const rootCounter = LastForceCounter(SMSG_FORCE_MOVE_ROOT, CreatureA->GetGUID());

    ControlledCreatureRootCapture::Clear();
    SendRootAck(CMSG_FORCE_MOVE_ROOT_ACK, CreatureA, rootCounter + 1, MOVEMENTFLAG_ROOT);
    EXPECT_TRUE(ControlledCreatureRootCapture::EventsFor(Observer, MSG_MOVE_ROOT, CreatureA->GetGUID()).empty());

    SendRootAck(CMSG_FORCE_MOVE_ROOT_ACK, CreatureA, rootCounter, MOVEMENTFLAG_ROOT);
    EXPECT_EQ(ControlledCreatureRootCapture::EventsFor(Observer, MSG_MOVE_ROOT, CreatureA->GetGUID()).size(), 1u);
}

// cppcheck-suppress syntaxError
TEST_F(ControlledCreatureRootAckTest, ControlEndBeforeUnrootAckClearsStateAndUnrootsForObservers)
{
    PossessCreature(CreatureA);

    CreatureA->SetControlled(true, UNIT_STATE_ROOT);
    uint32 const rootCounter = LastForceCounter(SMSG_FORCE_MOVE_ROOT, CreatureA->GetGUID());
    SendRootAck(CMSG_FORCE_MOVE_ROOT_ACK, CreatureA, rootCounter, MOVEMENTFLAG_ROOT);

    CreatureA->SetControlled(false, UNIT_STATE_ROOT);
    uint32 const unrootCounter = LastForceCounter(SMSG_FORCE_MOVE_UNROOT, CreatureA->GetGUID());

    ControlledCreatureRootCapture::Clear();
    CreatureA->RemoveCharmedBy(Controller);

    EXPECT_FALSE(Controller->GetMovementMgr().MatchesPendingControlledRoot(CreatureA->GetGUID(), unrootCounter, false));
    EXPECT_EQ(ControlledCreatureRootCapture::EventsFor(Observer, SMSG_SPLINE_MOVE_UNROOT, CreatureA->GetGUID()).size(),
        1u);

    ControlledCreatureRootCapture::Clear();
    SendRootAck(CMSG_FORCE_MOVE_UNROOT_ACK, CreatureA, unrootCounter, MOVEMENTFLAG_NONE);
    EXPECT_TRUE(ControlledCreatureRootCapture::EventsFor(Observer, MSG_MOVE_UNROOT, CreatureA->GetGUID()).empty());
}

// cppcheck-suppress syntaxError
TEST_F(ControlledCreatureRootAckTest, MoverSwitchUnrootsPreviousCreature)
{
    PossessCreature(CreatureA);

    CreatureA->SetControlled(true, UNIT_STATE_ROOT);
    uint32 const rootCounterA = LastForceCounter(SMSG_FORCE_MOVE_ROOT, CreatureA->GetGUID());
    SendRootAck(CMSG_FORCE_MOVE_ROOT_ACK, CreatureA, rootCounterA, MOVEMENTFLAG_ROOT);

    CreatureA->SetControlled(false, UNIT_STATE_ROOT);
    uint32 const unrootCounterA = LastForceCounter(SMSG_FORCE_MOVE_UNROOT, CreatureA->GetGUID());

    ControlledCreatureRootCapture::Clear();
    PossessCreature(CreatureB, false);

    EXPECT_FALSE(Controller->GetMovementMgr().MatchesPendingControlledRoot(CreatureA->GetGUID(), unrootCounterA,
        false));
    EXPECT_EQ(ControlledCreatureRootCapture::EventsFor(Observer, SMSG_SPLINE_MOVE_UNROOT, CreatureA->GetGUID()).size(),
        1u);
}

// cppcheck-suppress syntaxError
TEST_F(ControlledCreatureRootAckTest, RootedCannonUnrootsOnlyForMatchingServerCounter)
{
    CreatureA->SetControlled(true, UNIT_STATE_ROOT);
    ASSERT_TRUE(CreatureA->HasUnitMovementFlag(MOVEMENTFLAG_ROOT));

    PossessCreature(CreatureA);
    CreatureA->ClearUnitState(UNIT_STATE_ROOT);

    uint32 const unaskedCounter = Controller->GetSession()->GetOrderCounter();
    SendRootAck(CMSG_FORCE_MOVE_UNROOT_ACK, CreatureA, unaskedCounter, MOVEMENTFLAG_NONE);
    EXPECT_TRUE(CreatureA->HasUnitMovementFlag(MOVEMENTFLAG_ROOT));
    EXPECT_TRUE(ControlledCreatureRootCapture::EventsFor(Observer, MSG_MOVE_UNROOT, CreatureA->GetGUID()).empty());

    CreatureA->AddUnitState(UNIT_STATE_ROOT);
    CreatureA->SetControlled(false, UNIT_STATE_ROOT);
    uint32 const unrootCounter = LastForceCounter(SMSG_FORCE_MOVE_UNROOT, CreatureA->GetGUID());

    ControlledCreatureRootCapture::Clear();
    SendRootAck(CMSG_FORCE_MOVE_UNROOT_ACK, CreatureA, unrootCounter, MOVEMENTFLAG_NONE);
    EXPECT_FALSE(CreatureA->HasUnitMovementFlag(MOVEMENTFLAG_ROOT));
    EXPECT_EQ(ControlledCreatureRootCapture::EventsFor(Observer, MSG_MOVE_UNROOT, CreatureA->GetGUID()).size(), 1u);
}

// cppcheck-suppress syntaxError
TEST_F(ControlledCreatureRootAckTest, UnrootedCreatureKeepsNoRootFlag)
{
    CreatureA->SetControlled(true, UNIT_STATE_ROOT);
    PossessCreature(CreatureA);
    CreatureA->SetControlled(false, UNIT_STATE_ROOT);
    uint32 const unrootCounter = LastForceCounter(SMSG_FORCE_MOVE_UNROOT, CreatureA->GetGUID());

    SendRootAck(CMSG_FORCE_MOVE_UNROOT_ACK, CreatureA, unrootCounter, MOVEMENTFLAG_ROOT);
    EXPECT_FALSE(CreatureA->HasUnitMovementFlag(MOVEMENTFLAG_ROOT));
    EXPECT_EQ(ControlledCreatureRootCapture::EventsFor(Observer, MSG_MOVE_UNROOT, CreatureA->GetGUID()).size(), 1u);
}

// cppcheck-suppress syntaxError
TEST_F(ControlledCreatureRootAckTest, VehicleRootAndUnrootRelayWhileExpectingChangeTransport)
{
    PossessCreature(CreatureA);
    Controller->GetMovementMgr().SetExpectingChangeTransport(true);

    CreatureA->SetControlled(true, UNIT_STATE_ROOT);
    uint32 const rootCounter = LastForceCounter(SMSG_FORCE_MOVE_ROOT, CreatureA->GetGUID());

    ControlledCreatureRootCapture::Clear();
    SendRootAck(CMSG_FORCE_MOVE_ROOT_ACK, CreatureA, rootCounter, MOVEMENTFLAG_ROOT);
    EXPECT_EQ(ControlledCreatureRootCapture::EventsFor(Observer, MSG_MOVE_ROOT, CreatureA->GetGUID()).size(), 1u);

    ControlledCreatureRootCapture::Clear();
    CreatureA->SetControlled(false, UNIT_STATE_ROOT);
    uint32 const unrootCounter = LastForceCounter(SMSG_FORCE_MOVE_UNROOT, CreatureA->GetGUID());

    ControlledCreatureRootCapture::Clear();
    SendRootAck(CMSG_FORCE_MOVE_UNROOT_ACK, CreatureA, unrootCounter, MOVEMENTFLAG_NONE);
    EXPECT_EQ(ControlledCreatureRootCapture::EventsFor(Observer, MSG_MOVE_UNROOT, CreatureA->GetGUID()).size(), 1u);
}

// cppcheck-suppress syntaxError
TEST_F(ControlledCreatureRootAckTest, MapChangeWithPendingUnrootUnrootsCreatureWhenControlEnds)
{
    CreatureA->SetControlled(true, UNIT_STATE_ROOT);
    ASSERT_TRUE(CreatureA->HasUnitMovementFlag(MOVEMENTFLAG_ROOT));

    PossessCreature(CreatureA);

    CreatureA->SetControlled(false, UNIT_STATE_ROOT);
    uint32 const unrootCounter = LastForceCounter(SMSG_FORCE_MOVE_UNROOT, CreatureA->GetGUID());

    ControlledCreatureRootCapture::Clear();
    Controller->GetMovementMgr().SetMapChangeOrderCounter();
    CreatureA->RemoveCharmedBy(Controller);

    EXPECT_FALSE(Controller->GetMovementMgr().MatchesPendingControlledRoot(CreatureA->GetGUID(), unrootCounter, false));
    EXPECT_FALSE(CreatureA->HasUnitMovementFlag(MOVEMENTFLAG_ROOT));
    EXPECT_EQ(ControlledCreatureRootCapture::EventsFor(Observer, SMSG_SPLINE_MOVE_UNROOT, CreatureA->GetGUID()).size(),
        1u);
}

// cppcheck-suppress syntaxError
TEST_F(ControlledCreatureRootAckTest, ControlEndWhileStunnedRootsCreatureForObservers)
{
    PossessCreature(CreatureA);

    CreatureA->SetControlled(true, UNIT_STATE_STUNNED);
    uint32 const rootCounter = LastForceCounter(SMSG_FORCE_MOVE_ROOT, CreatureA->GetGUID());
    SendRootAck(CMSG_FORCE_MOVE_ROOT_ACK, CreatureA, rootCounter, MOVEMENTFLAG_ROOT);
    ASSERT_FALSE(CreatureA->HasUnitMovementFlag(MOVEMENTFLAG_ROOT));

    ControlledCreatureRootCapture::Clear();
    CreatureA->RemoveCharmedBy(Controller);

    EXPECT_TRUE(CreatureA->HasUnitMovementFlag(MOVEMENTFLAG_ROOT));
    EXPECT_EQ(ControlledCreatureRootCapture::EventsFor(Observer, SMSG_SPLINE_MOVE_ROOT, CreatureA->GetGUID()).size(),
        1u);
}

// cppcheck-suppress syntaxError
TEST_F(ControlledCreatureRootAckTest, RejectedUnrootAckDuringSplineStillUnrootsControlledCreature)
{
    CreatureA->SetControlled(true, UNIT_STATE_ROOT);
    ASSERT_TRUE(CreatureA->HasUnitMovementFlag(MOVEMENTFLAG_ROOT));

    PossessCreature(CreatureA);

    CreatureA->SetControlled(false, UNIT_STATE_ROOT);
    uint32 const unrootCounter = LastForceCounter(SMSG_FORCE_MOVE_UNROOT, CreatureA->GetGUID());

    Movement::MoveSplineInit init(CreatureA);
    init.MoveTo(StartPos.GetPositionX() + 5.0f, StartPos.GetPositionY(), StartPos.GetPositionZ());
    init.Launch();
    ASSERT_FALSE(CreatureA->movespline->Finalized());

    ControlledCreatureRootCapture::Clear();
    SendRootAck(CMSG_FORCE_MOVE_UNROOT_ACK, CreatureA, unrootCounter, MOVEMENTFLAG_NONE);

    EXPECT_FALSE(CreatureA->HasUnitMovementFlag(MOVEMENTFLAG_ROOT));
    EXPECT_EQ(ControlledCreatureRootCapture::EventsFor(Observer, SMSG_SPLINE_MOVE_UNROOT, CreatureA->GetGUID()).size(),
        1u);
}

// cppcheck-suppress syntaxError
TEST_F(ControlledCreatureRootAckTest, AlreadyRootedControlledCreatureSendsNoSecondRootOnControlEnd)
{
    CreatureA->SetUnitFlag(UNIT_FLAG_DISABLE_MOVE);
    CreatureA->SetControlled(true, UNIT_STATE_ROOT);
    ASSERT_TRUE(CreatureA->HasUnitMovementFlag(MOVEMENTFLAG_ROOT));

    ControlledCreatureRootCapture::Clear();
    PossessCreature(CreatureA, false);
    uint32 const rootCounter = LastForceCounter(SMSG_FORCE_MOVE_ROOT, CreatureA->GetGUID());

    ControlledCreatureRootCapture::Clear();
    SendRootAck(CMSG_FORCE_MOVE_ROOT_ACK, CreatureA, rootCounter, MOVEMENTFLAG_ROOT);
    EXPECT_FALSE(Controller->GetMovementMgr().MatchesPendingControlledRoot(CreatureA->GetGUID(), rootCounter, true));
    EXPECT_TRUE(ControlledCreatureRootCapture::EventsFor(Observer, MSG_MOVE_ROOT, CreatureA->GetGUID()).empty());

    ControlledCreatureRootCapture::Clear();
    CreatureA->RemoveCharmedBy(Controller);

    EXPECT_TRUE(CreatureA->HasUnitMovementFlag(MOVEMENTFLAG_ROOT));
    EXPECT_TRUE(ControlledCreatureRootCapture::EventsFor(Observer, SMSG_SPLINE_MOVE_ROOT,
        CreatureA->GetGUID()).empty());
    EXPECT_TRUE(ControlledCreatureRootCapture::EventsFor(Observer, SMSG_SPLINE_MOVE_UNROOT,
        CreatureA->GetGUID()).empty());
}

// cppcheck-suppress syntaxError
TEST_F(ControlledCreatureRootAckTest, ControlEndBeforeUnrootAckUnrootsControlledPlayer)
{
    ASSERT_TRUE(Victim->SetCharmedBy(Controller, CHARM_TYPE_POSSESS));
    ASSERT_EQ(Controller->m_mover, Victim);
    ControlledCreatureRootCapture::Clear();

    Victim->SetControlled(true, UNIT_STATE_ROOT);
    uint32 const rootCounter = LastForceCounter(SMSG_FORCE_MOVE_ROOT, Victim->GetGUID());

    ControlledCreatureRootCapture::Clear();
    SendRootAck(CMSG_FORCE_MOVE_ROOT_ACK, Victim, rootCounter, MOVEMENTFLAG_ROOT);
    ASSERT_EQ(ControlledCreatureRootCapture::EventsFor(Victim, MSG_MOVE_ROOT, Victim->GetGUID()).size(), 1u);
    ASSERT_EQ(ControlledCreatureRootCapture::EventsFor(Observer, MSG_MOVE_ROOT, Victim->GetGUID()).size(), 1u);

    ControlledCreatureRootCapture::Clear();
    Victim->SetControlled(false, UNIT_STATE_ROOT);
    ASSERT_EQ(ControlledCreatureRootCapture::EventsFor(Controller, SMSG_FORCE_MOVE_UNROOT, Victim->GetGUID()).size(),
        1u);

    ControlledCreatureRootCapture::Clear();
    Victim->RemoveCharmedBy(Controller);

    auto const unroots = ControlledCreatureRootCapture::EventsFor(Victim, SMSG_FORCE_MOVE_UNROOT, Victim->GetGUID());
    ASSERT_EQ(unroots.size(), 1u);

    ControlledCreatureRootCapture::Clear();
    SendRootAck(CMSG_FORCE_MOVE_UNROOT_ACK, Victim, unroots.back().Counter, MOVEMENTFLAG_NONE, Victim);
    EXPECT_EQ(ControlledCreatureRootCapture::EventsFor(Observer, MSG_MOVE_UNROOT, Victim->GetGUID()).size(), 1u);
}
