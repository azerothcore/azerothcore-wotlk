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
#include "CreatureAI.h"
#include "DBCStores.h"
#include "MotionMaster.h"
#include "MovementGenerator.h"
#include "MoveSpline.h"
#include "ObjectAccessor.h"
#include "Opcodes.h"
#include "PlayerMovementMgr.h"
#include "ScriptDefines/MovementHandlerScript.h"
#include "ScriptDefines/ServerScript.h"
#include "ScriptMgr.h"
#include "SharedDefines.h"
#include "SpellAuraDefines.h"
#include "SpellInfoTestHelper.h"
#include "UnitDefines.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include "gtest/gtest.h"
#include <memory>
#include <vector>

/*
 * Who gets the knockback and time-skipped messages of a unit that another player's client moves (Mind Control, Eyes of
 * the Beast): the order goes to the client that moves the unit, its answer to everyone who sees the unit.
 */

namespace
{
    constexpr uint32 TEST_DISPLAY_ID = 90160;
    constexpr uint32 TEST_MODEL_ID = 90160;
    constexpr uint32 TEST_CREATURE_ENTRY = 90161;
    constexpr uint32 TEST_FLY_SPELL_ID = 90162;
    constexpr uint32 TIME_SKIPPED = 750;

    Position const UnitPos(10.0f, 20.0f, 30.0f, 1.0f);
    Position const LaunchPos(11.0f, 20.0f, 30.0f, 1.0f);
    Position const FarPos(510.0f, 20.0f, 30.0f, 1.0f);

    class MovementInformSpyAI : public CreatureAI
    {
    public:
        explicit MovementInformSpyAI(Creature* creature) : CreatureAI(creature) { }

        void UpdateAI(uint32 /*diff*/) override { }

        void MovementInform(uint32 /*type*/, uint32 /*id*/) override
        {
            Informed = true;
        }

        bool Informed = false;
    };

    // Collects who gets the messages under test (the test sessions have no socket)
    class ControlledMoverRelayCapture : public ServerScript
    {
    public:
        ControlledMoverRelayCapture() : ServerScript("ControlledMoverRelayCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

        void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
        {
            uint16 const opcode = packet.GetOpcode();
            if (!Opcode || (opcode != Opcode && opcode != SecondOpcode))
                return;

            WorldPacket copy(packet);
            uint64 guid = 0;
            copy.readPackGUID(guid);
            uint32 flags = 0;
            if (opcode == MSG_MOVE_HEARTBEAT)
                copy >> flags;

            Opcodes.push_back(opcode);
            Units.push_back(ObjectGuid(guid));
            Receivers.push_back(session->GetPlayer());
            MoveFlags.push_back(flags);
        }

        static void Watch(uint16 opcode, uint16 secondOpcode = 0)
        {
            if (!Instance)
                Instance = new ControlledMoverRelayCapture();

            Opcode = opcode;
            SecondOpcode = secondOpcode;
            Opcodes.clear();
            Units.clear();
            Receivers.clear();
            MoveFlags.clear();
        }

        inline static ControlledMoverRelayCapture* Instance = nullptr;
        inline static uint16 Opcode = 0;
        inline static uint16 SecondOpcode = 0;
        inline static std::vector<uint16> Opcodes;
        inline static std::vector<ObjectGuid> Units;
        inline static std::vector<Player*> Receivers;
        inline static std::vector<uint32> MoveFlags;
    };

    class ControlledMoverRelayTest : public IntegrationTestFixture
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

            FlySpell = SpellInfoBuilder()
                .WithId(TEST_FLY_SPELL_ID)
                .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_FLY)
                .BuildUnique();

            Controller = CreatePlayer(9811, "Controller", FarPos);
            Victim = CreatePlayer(9812, "Victim", UnitPos);
            NearUnit = CreatePlayer(9813, "Nearunit", UnitPos);
            NearController = CreatePlayer(9814, "Nearcontroller", FarPos);

            Pet = CreateTestCreature(9815, TEST_CREATURE_ENTRY, TEST_FACTION_HOSTILE_TO_MONSTERS);
            Pet->SetUInt32Value(UNIT_FIELD_DISPLAYID, TEST_DISPLAY_ID);
            Pet->SetUInt32Value(UNIT_FIELD_NATIVEDISPLAYID, TEST_DISPLAY_ID);
            Pet->Relocate(UnitPos);

            // Who sees whom: the players near the unit don't see the player who controls it, and the other way round
            NearUnit->GetObjectVisibilityContainer().LinkWorldObjectVisibility(Victim);
            NearUnit->GetObjectVisibilityContainer().LinkWorldObjectVisibility(Pet);
            NearController->GetObjectVisibilityContainer().LinkWorldObjectVisibility(Controller);
            Controller->GetObjectVisibilityContainer().LinkWorldObjectVisibility(Victim);
            Controller->GetObjectVisibilityContainer().LinkWorldObjectVisibility(Pet);
        }

        void TearDown() override
        {
            ControlledMoverRelayCapture::Watch(0);
            Pet->RemoveAllAuras();
            Victim->RemoveCharmedBy(nullptr);
            Controller->SetMover(Controller);
            for (Unit* unit : std::vector<Unit*>{ Controller, Victim, NearUnit, NearController, Pet })
                unit->GetObjectVisibilityContainer().CleanVisibilityReferences();
            for (Player* player : { Controller, Victim, NearUnit, NearController })
                ObjectAccessor::RemoveObject<Player>(player);

            FlySpell.reset();

            IntegrationTestFixture::TearDown();
        }

        TestPlayer* CreatePlayer(ObjectGuid::LowType guidLow, std::string const& name, Position const& pos)
        {
            TestPlayer* player = CreateTestPlayer(guidLow, name);
            player->GetSession()->IncrementOrderCounter(); // a counter of 0 would be one from before the map change
            player->SetUnitFlag(UNIT_FLAG_PLAYER_CONTROLLED);
            player->SetUInt32Value(UNIT_FIELD_DISPLAYID, TEST_DISPLAY_ID);
            player->SetUInt32Value(UNIT_FIELD_NATIVEDISPLAYID, TEST_DISPLAY_ID);
            player->SetMaxHealth(10000);
            player->SetHealth(10000);
            player->setDeathState(DeathState::Alive);
            player->Relocate(pos);
            ObjectAccessor::AddObject<Player>(player);
            return player;
        }

        void MindControlVictim()
        {
            ASSERT_TRUE(Victim->SetCharmedBy(Controller, CHARM_TYPE_POSSESS));
            ASSERT_EQ(Controller->m_mover, Victim);
        }

        void PossessPet()
        {
            Pet->SetGuidValue(UNIT_FIELD_CHARMEDBY, Controller->GetGUID());
            Pet->SetUnitFlag(UNIT_FLAG_PLAYER_CONTROLLED | UNIT_FLAG_POSSESSED);
            Controller->SetMover(Pet);
        }

        // Knocks the unit back and returns the counter its controller has to answer with
        uint32 KnockBack(Unit* unit)
        {
            uint32 const counter = Controller->GetSession()->GetOrderCounter();
            unit->KnockbackFrom(UnitPos.GetPositionX() - 5.0f, UnitPos.GetPositionY(), 15.0f, 10.0f);
            return counter;
        }

        // The controller's client launches the unit and answers
        void SendKnockBackAck(Unit const* unit, uint32 counter)
        {
            WorldPacket packet(CMSG_MOVE_KNOCK_BACK_ACK, 64);
            packet << unit->GetPackGUID();
            packet << counter;
            packet << uint32(MOVEMENTFLAG_FALLING);
            packet << uint16(0);                                    // movement flags 2
            packet << uint32(1000);                                 // client time
            packet << LaunchPos.GetPositionX() << LaunchPos.GetPositionY() << LaunchPos.GetPositionZ()
                << LaunchPos.GetOrientation();
            packet << uint32(0);                                    // fall time
            packet << float(-10.0f) << float(1.0f) << float(0.0f) << float(15.0f); // vertical speed, direction, speed
            Controller->GetSession()->HandleMoveKnockBackAck(packet);
        }

        // The controller's client reports a heartbeat for its current mover
        void SendHeartbeat(Unit const* unit, uint32 moveFlags)
        {
            WorldPacket packet(MSG_MOVE_HEARTBEAT, 48);
            packet << unit->GetPackGUID();
            packet << moveFlags;
            packet << uint16(0);                                    // movement flags 2
            packet << uint32(1000);                                 // client time
            packet << unit->GetPositionX() << unit->GetPositionY() << unit->GetPositionZ() << unit->GetOrientation();
            if (moveFlags & (MOVEMENTFLAG_SWIMMING | MOVEMENTFLAG_FLYING))
                packet << float(0.0f);                              // pitch
            packet << uint32(0);                                    // fall time
            Controller->GetSession()->HandleMovementOpcodes(packet);
        }

        TestPlayer* Controller = nullptr;
        TestPlayer* Victim = nullptr;
        TestPlayer* NearUnit = nullptr;
        TestPlayer* NearController = nullptr;
        TestCreature* Pet = nullptr;
        std::unique_ptr<SpellInfo> FlySpell;
    };
}

// The victim's own client can't move it during Mind Control: only the controller's client can launch it
// cppcheck-suppress syntaxError
TEST_F(ControlledMoverRelayTest, KnockbackOfMindControlledPlayerGoesToTheController)
{
    MindControlVictim();
    ControlledMoverRelayCapture::Watch(SMSG_MOVE_KNOCK_BACK);
    KnockBack(Victim);

    EXPECT_EQ(ControlledMoverRelayCapture::Receivers, std::vector<Player*>{ Controller });
    EXPECT_EQ(ControlledMoverRelayCapture::Units, std::vector<ObjectGuid>{ Victim->GetGUID() });
}

// cppcheck-suppress syntaxError
TEST_F(ControlledMoverRelayTest, KnockbackOfMindControlledPlayerSeenByVictimAndPlayersAround)
{
    MindControlVictim();
    uint32 const counter = KnockBack(Victim);
    Victim->GetMovementMgr().SetCanTeleport(false);
    Controller->GetMovementMgr().SetCanTeleport(false);

    ControlledMoverRelayCapture::Watch(MSG_MOVE_KNOCK_BACK);
    SendKnockBackAck(Victim, counter);

    EXPECT_EQ(ControlledMoverRelayCapture::Receivers, (std::vector<Player*>{ Victim, NearUnit }));
    EXPECT_FLOAT_EQ(Victim->GetPositionX(), LaunchPos.GetPositionX());
    // The player that flies through the air is the one whose movement may look like a teleport
    EXPECT_TRUE(Victim->GetMovementMgr().CanTeleport());
    EXPECT_FALSE(Controller->GetMovementMgr().CanTeleport());
}

// cppcheck-suppress syntaxError
TEST_F(ControlledMoverRelayTest, KnockbackOfPossessedCreatureSeenAroundTheCreature)
{
    PossessPet();
    uint32 const counter = KnockBack(Pet);

    ControlledMoverRelayCapture::Watch(MSG_MOVE_KNOCK_BACK);
    SendKnockBackAck(Pet, counter);

    EXPECT_EQ(ControlledMoverRelayCapture::Receivers, std::vector<Player*>{ NearUnit });
    EXPECT_EQ(ControlledMoverRelayCapture::Units, std::vector<ObjectGuid>{ Pet->GetGUID() });
}

// cppcheck-suppress syntaxError
TEST_F(ControlledMoverRelayTest, KnockbackStopsPossessedCreatureChargeWithoutMovementInform)
{
    auto* spy = new MovementInformSpyAI(Pet);
    Pet->AIM_Initialize(spy);
    PossessPet();
    Pet->GetMotionMaster()->MoveCharge(UnitPos.GetPositionX() + 20.0f, UnitPos.GetPositionY(), UnitPos.GetPositionZ(),
        SPEED_CHARGE, EVENT_CHARGE);
    ASSERT_FALSE(Pet->movespline->Finalized());

    ControlledMoverRelayCapture::Watch(SMSG_MONSTER_MOVE, SMSG_MOVE_KNOCK_BACK);
    uint32 const counter = KnockBack(Pet);

    EXPECT_TRUE(Pet->movespline->Finalized());
    EXPECT_EQ(Pet->GetMotionMaster()->GetMotionSlotType(MOTION_SLOT_CONTROLLED), NULL_MOTION_TYPE);
    EXPECT_FALSE(Pet->HasUnitState(UNIT_STATE_CHARGING | UNIT_STATE_ROAMING | UNIT_STATE_ROAMING_MOVE));
    EXPECT_FALSE(spy->Informed);
    ASSERT_EQ(ControlledMoverRelayCapture::Opcodes,
        (std::vector<uint16>{ SMSG_MONSTER_MOVE, SMSG_MONSTER_MOVE, SMSG_MOVE_KNOCK_BACK }));
    EXPECT_EQ(ControlledMoverRelayCapture::Receivers.back(), Controller);

    ControlledMoverRelayCapture::Watch(MSG_MOVE_KNOCK_BACK);
    SendKnockBackAck(Pet, counter);

    EXPECT_EQ(ControlledMoverRelayCapture::Receivers, std::vector<Player*>{ NearUnit });
    EXPECT_EQ(ControlledMoverRelayCapture::Units, std::vector<ObjectGuid>{ Pet->GetGUID() });
}

// cppcheck-suppress syntaxError
TEST_F(ControlledMoverRelayTest, SkippedTimeOfPossessedCreatureSentAroundTheCreature)
{
    PossessPet();

    ControlledMoverRelayCapture::Watch(MSG_MOVE_TIME_SKIPPED);
    WorldPacket packet(CMSG_MOVE_TIME_SKIPPED, 16);
    packet << Pet->GetPackGUID();
    packet << TIME_SKIPPED;
    Controller->GetSession()->HandleMoveTimeSkippedOpcode(packet);

    EXPECT_EQ(ControlledMoverRelayCapture::Receivers, std::vector<Player*>{ NearUnit });
    EXPECT_EQ(ControlledMoverRelayCapture::Units, std::vector<ObjectGuid>{ Pet->GetGUID() });
}

// cppcheck-suppress syntaxError
TEST_F(ControlledMoverRelayTest, KnockbackOfFlyingCreatureRestoresFlightAfterRelay)
{
    Pet->SetCanFly(true);
    PossessPet();

    uint32 const counter = KnockBack(Pet);
    uint32 const expectedFlightCounter = Controller->GetSession()->GetOrderCounter();
    ControlledMoverRelayCapture::Watch(MSG_MOVE_KNOCK_BACK, SMSG_MOVE_SET_CAN_FLY);
    SendKnockBackAck(Pet, counter);

    EXPECT_EQ(ControlledMoverRelayCapture::Opcodes,
        (std::vector<uint16>{ MSG_MOVE_KNOCK_BACK, SMSG_MOVE_SET_CAN_FLY }));
    EXPECT_EQ(ControlledMoverRelayCapture::Receivers, (std::vector<Player*>{ NearUnit, Controller }));
    EXPECT_EQ(ControlledMoverRelayCapture::Units, (std::vector<ObjectGuid>{ Pet->GetGUID(), Pet->GetGUID() }));
    EXPECT_EQ(Controller->GetMovementMgr().GetPendingFlightChange(), expectedFlightCounter);

    // If the server revoked flight before the knockback ack arrives, flight is not restored
    uint32 const revokedCounter = KnockBack(Pet);
    Pet->SetCanFly(false);
    ControlledMoverRelayCapture::Watch(SMSG_MOVE_SET_CAN_FLY);
    SendKnockBackAck(Pet, revokedCounter);

    EXPECT_TRUE(ControlledMoverRelayCapture::Receivers.empty());
}

// cppcheck-suppress syntaxError
TEST_F(ControlledMoverRelayTest, KnockbackOfFlyAuraCreatureRestoresFlightToController)
{
    PossessPet();
    ASSERT_NE(Pet->AddAura(FlySpell.get(), MAX_EFFECT_MASK, Pet), nullptr);

    uint32 const counter = KnockBack(Pet);
    uint32 const expectedFlightCounter = Controller->GetSession()->GetOrderCounter();
    ControlledMoverRelayCapture::Watch(SMSG_MOVE_SET_CAN_FLY);
    SendKnockBackAck(Pet, counter);

    EXPECT_EQ(ControlledMoverRelayCapture::Receivers, std::vector<Player*>{ Controller });
    EXPECT_EQ(ControlledMoverRelayCapture::Units, std::vector<ObjectGuid>{ Pet->GetGUID() });
    EXPECT_EQ(Controller->GetMovementMgr().GetPendingFlightChange(), expectedFlightCounter);
}

// cppcheck-suppress syntaxError
TEST_F(ControlledMoverRelayTest, NormalPlayerMovementOnFlyingVehicleKeepsFlightFlagsForObservers)
{
    ASSERT_EQ(Controller->GetSession()->GetSecurity(), SEC_PLAYER);
    Pet->SetCanFly(true);
    PossessPet();

    uint32 const flightFlags = MOVEMENTFLAG_FLYING | MOVEMENTFLAG_CAN_FLY;
    ControlledMoverRelayCapture::Watch(MSG_MOVE_HEARTBEAT);
    SendHeartbeat(Pet, flightFlags);

    ASSERT_EQ(ControlledMoverRelayCapture::Receivers, std::vector<Player*>{ NearUnit });
    EXPECT_EQ(ControlledMoverRelayCapture::Units, std::vector<ObjectGuid>{ Pet->GetGUID() });
    EXPECT_EQ(ControlledMoverRelayCapture::MoveFlags[0] & flightFlags, flightFlags);

    // Moving the player themselves without a flight aura still strips the flight flags
    Controller->SetMover(Controller);
    ControlledMoverRelayCapture::Watch(MSG_MOVE_HEARTBEAT);
    SendHeartbeat(Controller, flightFlags);

    ASSERT_EQ(ControlledMoverRelayCapture::Receivers, std::vector<Player*>{ NearController });
    EXPECT_EQ(ControlledMoverRelayCapture::MoveFlags[0] & flightFlags, 0u);
}
