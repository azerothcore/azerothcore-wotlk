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
#include "DBCStores.h"
#include "MotionMaster.h"
#include "MovementGenerator.h"
#include "MoveSpline.h"
#include "MoveSplineInit.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Opcodes.h"
#include "PlayerMovementMgr.h"
#include "ScriptDefines/MovementHandlerScript.h"
#include "ScriptDefines/PlayerScript.h"
#include "ScriptDefines/ServerScript.h"
#include "ScriptMgr.h"
#include "SpellAuras.h"
#include "SpellInfoTestHelper.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include "gtest/gtest.h"
#include <cstddef>
#include <memory>
#include <vector>

/*
 * Non-player movers (vehicles, Mind-Controlled NPCs, Eyes of the Beast pets) and Mind-Controlled players:
 * - Speed and collision-height acks from the controlling client relay the server's value to other players, without
 *   running the controller's own anticheat hook or kick, and without inflating m_forced_speed_changes.
 * - Fear and confuse on a controlled creature revoke and restore client control without changing viewpoint/mover,
 *   and movement packets sent in between are dropped.
 */

namespace
{
    constexpr uint32 TEST_DISPLAY_ID = 90250;
    constexpr uint32 TEST_MODEL_ID = 90250;
    constexpr uint32 TEST_CREATURE_ENTRY = 90251;
    constexpr uint32 TEST_CASTER_ENTRY = 90252;
    constexpr uint32 FEAR_SPELL_ID = 90253;
    constexpr uint32 CONFUSE_SPELL_ID = 90254;
    constexpr uint32 STUN_SPELL_ID = 90255;

    Position const StartPos(10.0f, 20.0f, 30.0f, 1.0f);
    Position const MovedPos(15.0f, 20.0f, 30.0f, 1.0f);

    struct ControlUpdateEvent
    {
        Player* Receiver = nullptr;
        ObjectGuid UnitGuid;
        uint8 AllowMove = 0;
    };

    struct RelayFloatEvent
    {
        Player* Receiver = nullptr;
        uint16 Opcode = 0;
        ObjectGuid UnitGuid;
        float Value = 0.0f;
    };

    struct ForceRootEvent
    {
        ObjectGuid ReceiverGuid;
        ObjectGuid UnitGuid;
        uint32 Counter = 0;
        std::size_t ControlUpdateCount = 0;
    };

    class ControlledUnitPacketCapture : public ServerScript
    {
    public:
        ControlledUnitPacketCapture()
            : ServerScript("ControlledUnitPacketCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

        void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
        {
            if (!Capturing)
                return;

            uint16 const opcode = packet.GetOpcode();
            if (opcode == SMSG_CLIENT_CONTROL_UPDATE)
            {
                WorldPacket copy(packet);
                ObjectGuid guid;
                copy >> guid.ReadAsPacked();
                uint8 allowMove = copy.read<uint8>();
                ControlUpdates.push_back(ControlUpdateEvent{ session->GetPlayer(), guid, allowMove });
            }
            else if (opcode == MSG_MOVE_SET_RUN_SPEED || opcode == MSG_MOVE_SET_COLLISION_HGT)
            {
                WorldPacket copy(packet);
                ObjectGuid guid;
                copy >> guid.ReadAsPacked();
                MovementInfo mi;
                mi.guid = guid;
                session->ReadMovementInfo(copy, &mi);
                float value = 0.0f;
                copy >> value;
                RelayedValues.push_back(RelayFloatEvent{ session->GetPlayer(), opcode, guid, value });
            }
            else if (opcode == SMSG_SPLINE_SET_RUN_SPEED)
            {
                WorldPacket copy(packet);
                ObjectGuid guid;
                copy >> guid.ReadAsPacked();
                float value = 0.0f;
                copy >> value;
                RelayedValues.push_back(RelayFloatEvent{ session->GetPlayer(), opcode, guid, value });
            }
            else if (opcode == MSG_MOVE_HEARTBEAT)
            {
                WorldPacket copy(packet);
                ObjectGuid guid;
                copy >> guid.ReadAsPacked();
                RelayedHeartbeats.push_back(guid);
            }
            else if (opcode == SMSG_FORCE_MOVE_ROOT)
            {
                WorldPacket copy(packet);
                ObjectGuid guid;
                copy >> guid.ReadAsPacked();
                uint32 counter = copy.read<uint32>();
                ForceRoots.push_back(ForceRootEvent{ session->GetPlayer()->GetGUID(), guid, counter,
                    ControlUpdates.size() });
            }
        }

        static void Start()
        {
            if (!Instance)
                Instance = new ControlledUnitPacketCapture();

            Clear();
            Capturing = true;
        }

        static void Clear()
        {
            ControlUpdates.clear();
            RelayedValues.clear();
            RelayedHeartbeats.clear();
            ForceRoots.clear();
        }

        static void Stop()
        {
            Capturing = false;
            Clear();
        }

        inline static ControlledUnitPacketCapture* Instance = nullptr;
        inline static bool Capturing = false;
        inline static std::vector<ControlUpdateEvent> ControlUpdates;
        inline static std::vector<RelayFloatEvent> RelayedValues;
        inline static std::vector<ObjectGuid> RelayedHeartbeats;
        inline static std::vector<ForceRootEvent> ForceRoots;
    };

    class AckMountHookCapture : public PlayerScript
    {
    public:
        AckMountHookCapture()
            : PlayerScript("ControlledUnitAckMountHookCapture", { PLAYERHOOK_ANTICHEAT_SET_UNDER_ACK_MOUNT }) { }

        void AnticheatSetUnderACKmount(Player* player) override
        {
            if (Capturing)
                CalledFor.push_back(player);
        }

        static void Start()
        {
            if (!Instance)
                Instance = new AckMountHookCapture();

            CalledFor.clear();
            Capturing = true;
        }

        static void Stop()
        {
            Capturing = false;
            CalledFor.clear();
        }

        inline static AckMountHookCapture* Instance = nullptr;
        inline static bool Capturing = false;
        inline static std::vector<Player*> CalledFor;
    };

    class ControlledUnitSpeedFearTest : public IntegrationTestFixture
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
            modelData->CollisionHeight = 3.5f;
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

            CreatureTemplate vehicleTmpl{};
            vehicleTmpl.Entry = TEST_CREATURE_ENTRY;
            vehicleTmpl.faction = TEST_FACTION_HOSTILE_TO_ALL;
            sObjectMgr->AddCreatureTemplateForTest(vehicleTmpl);

            FearSpell = BuildAura(FEAR_SPELL_ID, SPELL_AURA_MOD_FEAR, MECHANIC_FEAR);
            ConfuseSpell = BuildAura(CONFUSE_SPELL_ID, SPELL_AURA_MOD_CONFUSE, MECHANIC_POLYMORPH);
            StunSpell = BuildAura(STUN_SPELL_ID, SPELL_AURA_MOD_STUN, MECHANIC_STUN);

            Controller = CreatePlayer(9841, "Controller");
            Victim = CreatePlayer(9842, "Victim");
            Observer = CreatePlayer(9843, "Observer");

            Vehicle = CreateTestCreature(9844, TEST_CREATURE_ENTRY, TEST_FACTION_HOSTILE_TO_MONSTERS);
            Vehicle->SetEntry(TEST_CREATURE_ENTRY);
            Vehicle->SetDisplayId(TEST_DISPLAY_ID);
            Vehicle->SetNativeDisplayId(TEST_DISPLAY_ID);
            Vehicle->Relocate(StartPos);
            GetTestMap()->GetObjectsStore().Insert<Creature>(Vehicle->GetGUID(), Vehicle);

            EnemyCaster = CreateTestCreature(9845, TEST_CASTER_ENTRY, TEST_FACTION_HOSTILE_TO_ALL);
            EnemyCaster->SetDisplayId(TEST_DISPLAY_ID);
            EnemyCaster->SetNativeDisplayId(TEST_DISPLAY_ID);
            EnemyCaster->Relocate(StartPos);
            GetTestMap()->GetObjectsStore().Insert<Creature>(EnemyCaster->GetGUID(), EnemyCaster);

            Observer->GetObjectVisibilityContainer().LinkWorldObjectVisibility(Vehicle);
            Observer->GetObjectVisibilityContainer().LinkWorldObjectVisibility(Victim);
            Observer->GetObjectVisibilityContainer().LinkWorldObjectVisibility(Controller);
            Controller->GetObjectVisibilityContainer().LinkWorldObjectVisibility(Vehicle);
            Controller->GetObjectVisibilityContainer().LinkWorldObjectVisibility(Victim);

            ControlledUnitPacketCapture::Start();
            AckMountHookCapture::Start();
        }

        void TearDown() override
        {
            ControlledUnitPacketCapture::Stop();
            AckMountHookCapture::Stop();

            Vehicle->RemoveAllAuras();
            Victim->RemoveAllAuras();
            Victim->RemoveCharmedBy(nullptr);
            Vehicle->RemoveCharmedBy(nullptr);
            Vehicle->AttackStop();
            Vehicle->CombatStop();
            EnemyCaster->AttackStop();
            EnemyCaster->CombatStop();
            Controller->AttackStop();
            Controller->CombatStop();
            Controller->SetMover(Controller);
            Controller->SetViewpoint(Vehicle, false);

            for (Unit* unit : std::vector<Unit*>{ Controller, Victim, Observer, Vehicle, EnemyCaster })
                unit->GetObjectVisibilityContainer().CleanVisibilityReferences();

            GetTestMap()->GetObjectsStore().Remove<Creature>(Vehicle->GetGUID());
            GetTestMap()->GetObjectsStore().Remove<Creature>(EnemyCaster->GetGUID());
            for (Player* player : { Controller, Victim, Observer })
                ObjectAccessor::RemoveObject<Player>(player);

            sObjectMgr->RemoveCreatureTemplateForTest(TEST_CREATURE_ENTRY);
            IntegrationTestFixture::TearDown();
        }

        static std::unique_ptr<SpellInfo> BuildAura(uint32 spellId, AuraType type, Mechanics mechanic)
        {
            std::unique_ptr<SpellInfo> info = SpellInfoBuilder()
                .WithId(spellId)
                .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, type)
                .BuildUnique();
            info->Mechanic = mechanic;
            info->AttributesCu |= SPELL_ATTR0_CU_NEGATIVE_EFF0;
            return info;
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

        void PossessCreature()
        {
            Vehicle->AddUnitState(UNIT_STATE_CHARMED | UNIT_STATE_POSSESSED);
            Vehicle->SetGuidValue(UNIT_FIELD_CHARMEDBY, Controller->GetGUID());
            Controller->SetGuidValue(UNIT_FIELD_CHARM, Vehicle->GetGUID());
            Vehicle->SetUnitFlag(UNIT_FLAG_PLAYER_CONTROLLED | UNIT_FLAG_POSSESSED);
            Controller->SetClientControl(Vehicle, true);
            ASSERT_EQ(Controller->m_mover, Vehicle);
            ASSERT_EQ(Vehicle->m_movedByPlayer, Controller);
            ControlledUnitPacketCapture::Clear();
            AckMountHookCapture::CalledFor.clear();
        }

        void SendSpeedOrHeightAck(Opcodes opcode, Unit const* unit, uint32 counter, float value,
            uint32 flags = MOVEMENTFLAG_NONE)
        {
            WorldPacket packet(opcode, 64);
            packet << unit->GetPackGUID();
            packet << counter;
            packet << flags;
            packet << uint16(0);
            packet << uint32(1000);
            packet << StartPos.GetPositionX() << StartPos.GetPositionY() << StartPos.GetPositionZ();
            packet << StartPos.GetOrientation();
            packet << uint32(0); // fallTime
            packet << value;
            Controller->GetSession()->HandleForceSpeedChangeAck(packet);
        }

        void SendRootAck(Player* sender, Unit const* unit, uint32 counter)
        {
            WorldPacket packet(CMSG_FORCE_MOVE_ROOT_ACK, 64);
            packet << unit->GetPackGUID();
            packet << counter;
            packet << uint32(MOVEMENTFLAG_NONE);
            packet << uint16(0);
            packet << uint32(1000);
            packet << StartPos.GetPositionX() << StartPos.GetPositionY() << StartPos.GetPositionZ();
            packet << StartPos.GetOrientation();
            packet << uint32(0); // fallTime
            sender->GetSession()->HandleMoveRootAck(packet);
        }

        void SendHeartbeat(Unit const* unit, Position const& pos, Player* sender = nullptr)
        {
            MovementInfo mi;
            mi.guid = unit->GetGUID();
            mi.flags = MOVEMENTFLAG_NONE;
            mi.time = 1000;
            mi.pos.Relocate(pos);

            Player* sessionOwner = sender ? sender : Controller;
            WorldPacket packet(MSG_MOVE_HEARTBEAT, 64);
            sessionOwner->GetSession()->WriteMovementInfo(&packet, &mi);
            sessionOwner->GetSession()->HandleMovementOpcodes(packet);
        }

        std::unique_ptr<SpellInfo> FearSpell;
        std::unique_ptr<SpellInfo> ConfuseSpell;
        std::unique_ptr<SpellInfo> StunSpell;
        TestPlayer* Controller = nullptr;
        TestPlayer* Victim = nullptr;
        TestPlayer* Observer = nullptr;
        TestCreature* Vehicle = nullptr;
        TestCreature* EnemyCaster = nullptr;
    };
}

// cppcheck-suppress syntaxError
TEST_F(ControlledUnitSpeedFearTest, ControlledCreatureSpeedAckRelaysServerSpeedWithoutHookOrKick)
{
    PossessCreature();

    uint32 const counter = Controller->GetSession()->GetOrderCounter();
    Vehicle->SetSpeed(MOVE_RUN, 2.0f, true);
    float const serverSpeed = Vehicle->GetSpeed(MOVE_RUN);

    // The others get the speed of the server
    SendSpeedOrHeightAck(CMSG_FORCE_RUN_SPEED_CHANGE_ACK, Vehicle, counter, serverSpeed + 50.0f);

    ASSERT_EQ(ControlledUnitPacketCapture::RelayedValues.size(), 1u);
    EXPECT_EQ(ControlledUnitPacketCapture::RelayedValues[0].Receiver, Observer);
    EXPECT_EQ(ControlledUnitPacketCapture::RelayedValues[0].Opcode, MSG_MOVE_SET_RUN_SPEED);
    EXPECT_EQ(ControlledUnitPacketCapture::RelayedValues[0].UnitGuid, Vehicle->GetGUID());
    EXPECT_FLOAT_EQ(ControlledUnitPacketCapture::RelayedValues[0].Value, serverSpeed);
    EXPECT_TRUE(AckMountHookCapture::CalledFor.empty());
    EXPECT_FALSE(Controller->GetSession()->IsKicked());
    EXPECT_EQ(Controller->m_forced_speed_changes[MOVE_RUN], 0u);
}

TEST_F(ControlledUnitSpeedFearTest, ControlledCreatureCollisionHeightAckRelaysServerHeight)
{
    PossessCreature();

    uint32 const counter = Controller->GetSession()->GetOrderCounter();
    SendSpeedOrHeightAck(CMSG_MOVE_SET_COLLISION_HGT_ACK, Vehicle, counter, 99.0f);

    ASSERT_EQ(ControlledUnitPacketCapture::RelayedValues.size(), 1u);
    EXPECT_EQ(ControlledUnitPacketCapture::RelayedValues[0].Receiver, Observer);
    EXPECT_EQ(ControlledUnitPacketCapture::RelayedValues[0].Opcode, MSG_MOVE_SET_COLLISION_HGT);
    EXPECT_EQ(ControlledUnitPacketCapture::RelayedValues[0].UnitGuid, Vehicle->GetGUID());
    EXPECT_FLOAT_EQ(ControlledUnitPacketCapture::RelayedValues[0].Value, Vehicle->GetCollisionHeight());
}

TEST_F(ControlledUnitSpeedFearTest, MindControlledPlayerSpeedAckRelaysServerSpeed)
{
    ASSERT_TRUE(Victim->SetCharmedBy(Controller, CHARM_TYPE_POSSESS));
    ControlledUnitPacketCapture::Clear();
    AckMountHookCapture::CalledFor.clear();

    uint32 const counter = Controller->GetSession()->GetOrderCounter();
    Victim->SetSpeed(MOVE_RUN, 1.5f, true);
    float const serverSpeed = Victim->GetSpeed(MOVE_RUN);

    SendSpeedOrHeightAck(CMSG_FORCE_RUN_SPEED_CHANGE_ACK, Victim, counter, serverSpeed + 25.0f);

    ASSERT_EQ(ControlledUnitPacketCapture::RelayedValues.size(), 2u);
    for (RelayFloatEvent const& ev : ControlledUnitPacketCapture::RelayedValues)
    {
        EXPECT_EQ(ev.Opcode, MSG_MOVE_SET_RUN_SPEED);
        EXPECT_EQ(ev.UnitGuid, Victim->GetGUID());
        EXPECT_FLOAT_EQ(ev.Value, serverSpeed);
    }

    EXPECT_TRUE(AckMountHookCapture::CalledFor.empty());
    EXPECT_FALSE(Controller->GetSession()->IsKicked());
    EXPECT_EQ(Controller->m_forced_speed_changes[MOVE_RUN], 0u);
}

TEST_F(ControlledUnitSpeedFearTest, MindControlledPlayerSpeedAckRelaysServerSpeedDuringTeleport)
{
    ASSERT_TRUE(Victim->SetCharmedBy(Controller, CHARM_TYPE_POSSESS));
    uint32 const counter = Controller->GetSession()->GetOrderCounter();
    Victim->SetSpeed(MOVE_RUN, 1.5f, true);
    float const serverSpeed = Victim->GetSpeed(MOVE_RUN);
    ASSERT_TRUE(Victim->GetMovementMgr().TeleportTo(Victim->GetMapId(), MovedPos.GetPositionX(), MovedPos.GetPositionY(),
        MovedPos.GetPositionZ(), MovedPos.GetOrientation(), TELE_TO_NOT_UNSUMMON_PET));
    ASSERT_TRUE(Victim->GetMovementMgr().IsBeingTeleportedNear());
    ASSERT_EQ(Controller->m_mover, Victim);
    ControlledUnitPacketCapture::Clear();

    SendSpeedOrHeightAck(CMSG_FORCE_RUN_SPEED_CHANGE_ACK, Victim, counter, serverSpeed + 25.0f);

    ASSERT_FALSE(ControlledUnitPacketCapture::RelayedValues.empty());
    for (RelayFloatEvent const& ev : ControlledUnitPacketCapture::RelayedValues)
    {
        EXPECT_EQ(ev.Opcode, MSG_MOVE_SET_RUN_SPEED);
        EXPECT_EQ(ev.UnitGuid, Victim->GetGUID());
        EXPECT_FLOAT_EQ(ev.Value, serverSpeed);
    }
}

TEST_F(ControlledUnitSpeedFearTest, SpeedAckAfterLeavingControlledUnitLeavesCounterZero)
{
    PossessCreature();

    uint32 const counter = Controller->GetSession()->GetOrderCounter();
    Vehicle->SetSpeed(MOVE_RUN, 2.0f, true);

    // Controller leaves the creature before its ack arrives
    Vehicle->RemoveCharmedBy(Controller);
    ControlledUnitPacketCapture::Clear();

    SendSpeedOrHeightAck(CMSG_FORCE_RUN_SPEED_CHANGE_ACK, Vehicle, counter, Vehicle->GetSpeed(MOVE_RUN));

    EXPECT_EQ(Controller->m_forced_speed_changes[MOVE_RUN], 0u);
    EXPECT_TRUE(ControlledUnitPacketCapture::RelayedValues.empty());
}

TEST_F(ControlledUnitSpeedFearTest, OwnSpeedAckAfterTakingControlOfUnitCountsPendingChange)
{
    uint32 const counter = Controller->GetSession()->GetOrderCounter();
    Controller->SetSpeed(MOVE_RUN, 2.0f, true);
    float const serverSpeed = Controller->GetSpeed(MOVE_RUN);
    ASSERT_EQ(Controller->m_forced_speed_changes[MOVE_RUN], 1u);

    // Controller switches mover to the creature before its own speed ack arrives
    PossessCreature();

    SendSpeedOrHeightAck(CMSG_FORCE_RUN_SPEED_CHANGE_ACK, Controller, counter, serverSpeed + 50.0f);

    EXPECT_EQ(Controller->m_forced_speed_changes[MOVE_RUN], 0u);
    ASSERT_EQ(ControlledUnitPacketCapture::RelayedValues.size(), 1u);
    EXPECT_EQ(ControlledUnitPacketCapture::RelayedValues[0].Receiver, Observer);
    EXPECT_EQ(ControlledUnitPacketCapture::RelayedValues[0].Opcode, SMSG_SPLINE_SET_RUN_SPEED);
    EXPECT_EQ(ControlledUnitPacketCapture::RelayedValues[0].UnitGuid, Controller->GetGUID());
    EXPECT_FLOAT_EQ(ControlledUnitPacketCapture::RelayedValues[0].Value, serverSpeed);
}

TEST_F(ControlledUnitSpeedFearTest, OwnSpeedAckWhileDrivingRelaysEvenWithExtraPendingCount)
{
    PossessCreature();

    uint32 const counter1 = Controller->GetSession()->GetOrderCounter();
    Controller->SetSpeed(MOVE_RUN, 2.0f, true);
    Controller->SetSpeed(MOVE_RUN, 1.0f, true);
    float const finalSpeed = Controller->GetSpeed(MOVE_RUN);
    ASSERT_EQ(Controller->m_forced_speed_changes[MOVE_RUN], 2u);
    ControlledUnitPacketCapture::Clear();

    SendSpeedOrHeightAck(CMSG_FORCE_RUN_SPEED_CHANGE_ACK, Controller, counter1, finalSpeed + 20.0f);

    EXPECT_EQ(Controller->m_forced_speed_changes[MOVE_RUN], 1u);
    ASSERT_EQ(ControlledUnitPacketCapture::RelayedValues.size(), 1u);
    EXPECT_EQ(ControlledUnitPacketCapture::RelayedValues[0].Receiver, Observer);
    EXPECT_EQ(ControlledUnitPacketCapture::RelayedValues[0].Opcode, SMSG_SPLINE_SET_RUN_SPEED);
    EXPECT_EQ(ControlledUnitPacketCapture::RelayedValues[0].UnitGuid, Controller->GetGUID());
    EXPECT_FLOAT_EQ(ControlledUnitPacketCapture::RelayedValues[0].Value, finalSpeed);
}

TEST_F(ControlledUnitSpeedFearTest, OwnSpeedAckDuringSplineRelaysServerSplineSpeedToObserver)
{
    uint32 const counter = Controller->GetSession()->GetOrderCounter();
    Controller->SetSpeed(MOVE_RUN, 2.0f, true);
    float const serverSpeed = Controller->GetSpeed(MOVE_RUN);

    Movement::MoveSplineInit init(Controller);
    init.MoveTo(MovedPos.GetPositionX(), MovedPos.GetPositionY(), MovedPos.GetPositionZ());
    init.Launch();
    ASSERT_FALSE(Controller->movespline->Finalized());
    ControlledUnitPacketCapture::Clear();

    SendSpeedOrHeightAck(CMSG_FORCE_RUN_SPEED_CHANGE_ACK, Controller, counter, serverSpeed + 50.0f);

    EXPECT_EQ(Controller->m_forced_speed_changes[MOVE_RUN], 0u);
    ASSERT_EQ(ControlledUnitPacketCapture::RelayedValues.size(), 1u);
    EXPECT_EQ(ControlledUnitPacketCapture::RelayedValues[0].Receiver, Observer);
    EXPECT_EQ(ControlledUnitPacketCapture::RelayedValues[0].Opcode, SMSG_SPLINE_SET_RUN_SPEED);
    EXPECT_EQ(ControlledUnitPacketCapture::RelayedValues[0].UnitGuid, Controller->GetGUID());
    EXPECT_FLOAT_EQ(ControlledUnitPacketCapture::RelayedValues[0].Value, serverSpeed);
    EXPECT_FALSE(Controller->movespline->Finalized());

    Movement::MoveSplineInit(Controller).Stop();
}

TEST_F(ControlledUnitSpeedFearTest, ControlledCreatureFearRevokesAndRestoresControlAndDropsMovement)
{
    PossessCreature();

    EnemyCaster->AddAura(FearSpell.get(), 1, Vehicle);
    ASSERT_TRUE(Vehicle->HasAura(FEAR_SPELL_ID));

    ASSERT_FALSE(ControlledUnitPacketCapture::ControlUpdates.empty());
    EXPECT_EQ(ControlledUnitPacketCapture::ControlUpdates.back().Receiver, Controller);
    EXPECT_EQ(ControlledUnitPacketCapture::ControlUpdates.back().UnitGuid, Vehicle->GetGUID());
    EXPECT_EQ(ControlledUnitPacketCapture::ControlUpdates.back().AllowMove, 0u);
    // packetOnly = true: mover and camera viewpoint stay on the controlled creature
    EXPECT_EQ(Controller->m_mover, Vehicle);
    EXPECT_EQ(Controller->m_seer, Vehicle);

    // Movement packets sent for the creature while feared are dropped
    ControlledUnitPacketCapture::Clear();
    SendHeartbeat(Vehicle, MovedPos);
    EXPECT_FLOAT_EQ(Vehicle->GetPositionX(), StartPos.GetPositionX());
    EXPECT_TRUE(ControlledUnitPacketCapture::RelayedHeartbeats.empty());

    // Fear ends: client regains control and movement packets work again
    Vehicle->RemoveAurasDueToSpell(FEAR_SPELL_ID);

    ASSERT_FALSE(ControlledUnitPacketCapture::ControlUpdates.empty());
    EXPECT_EQ(ControlledUnitPacketCapture::ControlUpdates.back().Receiver, Controller);
    EXPECT_EQ(ControlledUnitPacketCapture::ControlUpdates.back().UnitGuid, Vehicle->GetGUID());
    EXPECT_EQ(ControlledUnitPacketCapture::ControlUpdates.back().AllowMove, 1u);

    SendHeartbeat(Vehicle, MovedPos);
    EXPECT_FLOAT_EQ(Vehicle->GetPositionX(), MovedPos.GetPositionX());
    EXPECT_EQ(ControlledUnitPacketCapture::RelayedHeartbeats, std::vector<ObjectGuid>{ Vehicle->GetGUID() });
}

TEST_F(ControlledUnitSpeedFearTest, SpeedAckOfFearedCreatureKeepsServerPosition)
{
    PossessCreature();
    EnemyCaster->AddAura(FearSpell.get(), 1, Vehicle);
    Vehicle->Relocate(MovedPos);
    ControlledUnitPacketCapture::Clear();

    // The ack carries StartPos
    SendSpeedOrHeightAck(CMSG_FORCE_RUN_SPEED_CHANGE_ACK, Vehicle, Controller->GetSession()->GetOrderCounter(), 7.0f,
        MOVEMENTFLAG_FORWARD | MOVEMENTFLAG_LEFT);

    ASSERT_EQ(ControlledUnitPacketCapture::RelayedValues.size(), 1u);
    EXPECT_FLOAT_EQ(ControlledUnitPacketCapture::RelayedValues[0].Value, Vehicle->GetSpeed(MOVE_RUN));
    EXPECT_FLOAT_EQ(Vehicle->GetPositionX(), MovedPos.GetPositionX());
    EXPECT_FALSE(Vehicle->HasUnitMovementFlag(MOVEMENTFLAG_FORWARD | MOVEMENTFLAG_LEFT));
}

TEST_F(ControlledUnitSpeedFearTest, RootEndsWhileCreatureIsFeared)
{
    PossessCreature();
    Vehicle->SetControlled(true, UNIT_STATE_ROOT);
    Vehicle->AddUnitMovementFlag(MOVEMENTFLAG_ROOT); // the answer of the client sets it
    EnemyCaster->AddAura(FearSpell.get(), 1, Vehicle);

    Vehicle->SetControlled(false, UNIT_STATE_ROOT);

    EXPECT_FALSE(Vehicle->HasUnitMovementFlag(MOVEMENTFLAG_ROOT));
}

TEST_F(ControlledUnitSpeedFearTest, PlayerRootedDuringFearCanTurnAfterIt)
{
    EnemyCaster->AddAura(FearSpell.get(), 1, Controller);
    Controller->SetControlled(true, UNIT_STATE_ROOT);
    Controller->RemoveAurasDueToSpell(FEAR_SPELL_ID);
    ASSERT_TRUE(Controller->HasUnitState(UNIT_STATE_ROOT));

    Position turned = Controller->GetPosition();
    turned.SetOrientation(2.0f);
    SendHeartbeat(Controller, turned);

    EXPECT_FLOAT_EQ(Controller->GetOrientation(), 2.0f);
    Controller->SetControlled(false, UNIT_STATE_ROOT);
}

TEST_F(ControlledUnitSpeedFearTest, CharmerRootedDuringPossessCanTurnAfterIt)
{
    ASSERT_TRUE(Victim->SetCharmedBy(Controller, CHARM_TYPE_POSSESS));
    Controller->SetControlled(true, UNIT_STATE_ROOT);
    ASSERT_TRUE(Controller->HasUnitState(UNIT_STATE_ROOT));
    ASSERT_TRUE(Controller->HasUnitMovementFlag(MOVEMENTFLAG_ROOT));
    ControlledUnitPacketCapture::Clear();

    Victim->RemoveCharmedBy(Controller);

    ASSERT_TRUE(Controller->HasUnitState(UNIT_STATE_ROOT));
    EXPECT_FALSE(Controller->HasUnitMovementFlag(MOVEMENTFLAG_ROOT));
    ASSERT_EQ(ControlledUnitPacketCapture::ForceRoots.size(), 1u);
    ForceRootEvent const& root = ControlledUnitPacketCapture::ForceRoots[0];
    EXPECT_EQ(root.ReceiverGuid, Controller->GetGUID());
    EXPECT_EQ(root.UnitGuid, Controller->GetGUID());
    ASSERT_GE(root.ControlUpdateCount, 2u);
    EXPECT_EQ(ControlledUnitPacketCapture::ControlUpdates[root.ControlUpdateCount - 1].Receiver, Controller);
    EXPECT_EQ(ControlledUnitPacketCapture::ControlUpdates[root.ControlUpdateCount - 1].UnitGuid,
        Controller->GetGUID());
    EXPECT_EQ(ControlledUnitPacketCapture::ControlUpdates[root.ControlUpdateCount - 1].AllowMove, 1u);
    EXPECT_TRUE(Controller->GetMovementMgr().MatchesPendingRoot(root.Counter));

    SendRootAck(Controller, Controller, root.Counter);
    EXPECT_FALSE(Controller->GetMovementMgr().MatchesPendingRoot(root.Counter));

    ControlledUnitPacketCapture::Clear();
    Position turned = Controller->GetPosition();
    turned.SetOrientation(2.0f);
    SendHeartbeat(Controller, turned);

    EXPECT_FLOAT_EQ(Controller->GetOrientation(), 2.0f);
    EXPECT_EQ(ControlledUnitPacketCapture::RelayedHeartbeats, std::vector<ObjectGuid>{ Controller->GetGUID() });
    Controller->SetControlled(false, UNIT_STATE_ROOT);
}

TEST_F(ControlledUnitSpeedFearTest, CharmedPlayerRootedDuringCharmCanTurnAfterIt)
{
    ASSERT_TRUE(Victim->SetCharmedBy(EnemyCaster, CHARM_TYPE_CHARM));
    Victim->SetControlled(true, UNIT_STATE_ROOT);
    ASSERT_TRUE(Victim->HasUnitState(UNIT_STATE_ROOT));
    ASSERT_TRUE(Victim->HasUnitMovementFlag(MOVEMENTFLAG_ROOT));
    ControlledUnitPacketCapture::Clear();

    Victim->RemoveCharmedBy(EnemyCaster);

    ASSERT_TRUE(Victim->HasUnitState(UNIT_STATE_ROOT));
    EXPECT_FALSE(Victim->HasUnitMovementFlag(MOVEMENTFLAG_ROOT));
    ASSERT_EQ(ControlledUnitPacketCapture::ForceRoots.size(), 1u);
    ForceRootEvent const& root = ControlledUnitPacketCapture::ForceRoots[0];
    EXPECT_EQ(root.ReceiverGuid, Victim->GetGUID());
    EXPECT_EQ(root.UnitGuid, Victim->GetGUID());
    ASSERT_EQ(root.ControlUpdateCount, 1u);
    EXPECT_EQ(ControlledUnitPacketCapture::ControlUpdates[0].Receiver, Victim);
    EXPECT_EQ(ControlledUnitPacketCapture::ControlUpdates[0].UnitGuid, Victim->GetGUID());
    EXPECT_EQ(ControlledUnitPacketCapture::ControlUpdates[0].AllowMove, 1u);
    EXPECT_TRUE(Victim->GetMovementMgr().MatchesPendingRoot(root.Counter));

    SendRootAck(Victim, Victim, root.Counter);
    EXPECT_FALSE(Victim->GetMovementMgr().MatchesPendingRoot(root.Counter));

    ControlledUnitPacketCapture::Clear();
    Position turned = Victim->GetPosition();
    turned.SetOrientation(2.0f);
    SendHeartbeat(Victim, turned, Victim);

    EXPECT_FLOAT_EQ(Victim->GetOrientation(), 2.0f);
    EXPECT_EQ(ControlledUnitPacketCapture::RelayedHeartbeats,
        std::vector<ObjectGuid>({ Victim->GetGUID(), Victim->GetGUID() }));
    Victim->SetControlled(false, UNIT_STATE_ROOT);
}

TEST_F(ControlledUnitSpeedFearTest, FearStopsTurningOfRootedCreature)
{
    PossessCreature();
    Vehicle->SetControlled(true, UNIT_STATE_ROOT);
    Vehicle->AddUnitMovementFlag(MOVEMENTFLAG_ROOT | MOVEMENTFLAG_LEFT); // the answer of the client sets the root flag

    EnemyCaster->AddAura(FearSpell.get(), 1, Vehicle);

    EXPECT_FALSE(Vehicle->HasUnitMovementFlag(MOVEMENTFLAG_LEFT));
    EXPECT_TRUE(Vehicle->HasUnitMovementFlag(MOVEMENTFLAG_ROOT));
}

TEST_F(ControlledUnitSpeedFearTest, ControlledCreatureConfuseRevokesAndRestoresControlAndDropsMovement)
{
    PossessCreature();

    EnemyCaster->AddAura(ConfuseSpell.get(), 1, Vehicle);
    ASSERT_TRUE(Vehicle->HasAura(CONFUSE_SPELL_ID));

    ASSERT_FALSE(ControlledUnitPacketCapture::ControlUpdates.empty());
    EXPECT_EQ(ControlledUnitPacketCapture::ControlUpdates.back().UnitGuid, Vehicle->GetGUID());
    EXPECT_EQ(ControlledUnitPacketCapture::ControlUpdates.back().AllowMove, 0u);

    ControlledUnitPacketCapture::Clear();
    SendHeartbeat(Vehicle, MovedPos);
    EXPECT_FLOAT_EQ(Vehicle->GetPositionX(), StartPos.GetPositionX());
    EXPECT_TRUE(ControlledUnitPacketCapture::RelayedHeartbeats.empty());

    Vehicle->RemoveAurasDueToSpell(CONFUSE_SPELL_ID);

    ASSERT_FALSE(ControlledUnitPacketCapture::ControlUpdates.empty());
    EXPECT_EQ(ControlledUnitPacketCapture::ControlUpdates.back().UnitGuid, Vehicle->GetGUID());
    EXPECT_EQ(ControlledUnitPacketCapture::ControlUpdates.back().AllowMove, 1u);
}

TEST_F(ControlledUnitSpeedFearTest, ControlledCreatureWaitingFearWhileStunnedRevokesControl)
{
    PossessCreature();

    EnemyCaster->AddAura(StunSpell.get(), 1, Vehicle);
    ASSERT_TRUE(Vehicle->HasUnitState(UNIT_STATE_STUNNED));
    ControlledUnitPacketCapture::Clear();

    // Fear applied while stunned takes the waiting branch in Unit::SetControlled
    EnemyCaster->AddAura(FearSpell.get(), 1, Vehicle);
    ASSERT_TRUE(Vehicle->HasAura(FEAR_SPELL_ID));

    ASSERT_FALSE(ControlledUnitPacketCapture::ControlUpdates.empty());
    EXPECT_EQ(ControlledUnitPacketCapture::ControlUpdates.back().Receiver, Controller);
    EXPECT_EQ(ControlledUnitPacketCapture::ControlUpdates.back().UnitGuid, Vehicle->GetGUID());
    EXPECT_EQ(ControlledUnitPacketCapture::ControlUpdates.back().AllowMove, 0u);

    ControlledUnitPacketCapture::Clear();
    Vehicle->RemoveAurasDueToSpell(FEAR_SPELL_ID);

    ASSERT_FALSE(ControlledUnitPacketCapture::ControlUpdates.empty());
    EXPECT_EQ(ControlledUnitPacketCapture::ControlUpdates.back().UnitGuid, Vehicle->GetGUID());
    EXPECT_EQ(ControlledUnitPacketCapture::ControlUpdates.back().AllowMove, 1u);
}

TEST_F(ControlledUnitSpeedFearTest, ControlledCreatureOverlappingFearAndConfuseRestoresControlOnlyAtEnd)
{
    PossessCreature();

    EnemyCaster->AddAura(FearSpell.get(), 1, Vehicle);
    EnemyCaster->AddAura(ConfuseSpell.get(), 1, Vehicle);
    ControlledUnitPacketCapture::Clear();

    // Confuse ends while fear is still active: never send allowMove = 1 yet
    Vehicle->RemoveAurasDueToSpell(CONFUSE_SPELL_ID);
    for (ControlUpdateEvent const& ev : ControlledUnitPacketCapture::ControlUpdates)
        EXPECT_EQ(ev.AllowMove, 0u);

    ControlledUnitPacketCapture::Clear();
    Vehicle->RemoveAurasDueToSpell(FEAR_SPELL_ID);

    ASSERT_FALSE(ControlledUnitPacketCapture::ControlUpdates.empty());
    EXPECT_EQ(ControlledUnitPacketCapture::ControlUpdates.back().UnitGuid, Vehicle->GetGUID());
    EXPECT_EQ(ControlledUnitPacketCapture::ControlUpdates.back().AllowMove, 1u);
}

TEST_F(ControlledUnitSpeedFearTest, ControlEndingDuringFearNeverGrantsControlToFormerController)
{
    PossessCreature();

    EnemyCaster->AddAura(FearSpell.get(), 1, Vehicle);
    ASSERT_FALSE(ControlledUnitPacketCapture::ControlUpdates.empty());
    EXPECT_EQ(ControlledUnitPacketCapture::ControlUpdates.back().AllowMove, 0u);

    // Control ends while the creature is still feared
    Vehicle->RemoveCharmedBy(Controller);
    ASSERT_EQ(Controller->m_mover, Controller);
    ASSERT_EQ(Vehicle->m_movedByPlayer, nullptr);

    ControlledUnitPacketCapture::Clear();
    Vehicle->RemoveAurasDueToSpell(FEAR_SPELL_ID);

    EXPECT_TRUE(ControlledUnitPacketCapture::ControlUpdates.empty());
}

TEST_F(ControlledUnitSpeedFearTest, ControlledCreatureDyingDuringFearDoesNotGrantControlOnFearRemoval)
{
    PossessCreature();

    EnemyCaster->AddAura(FearSpell.get(), 1, Vehicle);
    ASSERT_FALSE(ControlledUnitPacketCapture::ControlUpdates.empty());
    EXPECT_EQ(ControlledUnitPacketCapture::ControlUpdates.back().AllowMove, 0u);

    // Simulate RemoveAllAurasOnDeath removing fear before the charm/vehicle aura while death state is JustDied
    Vehicle->SetAlive(false);
    ControlledUnitPacketCapture::Clear();
    Vehicle->RemoveAurasDueToSpell(FEAR_SPELL_ID);

    for (ControlUpdateEvent const& ev : ControlledUnitPacketCapture::ControlUpdates)
        EXPECT_EQ(ev.AllowMove, 0u);
    EXPECT_TRUE(ControlledUnitPacketCapture::ControlUpdates.empty());
}
