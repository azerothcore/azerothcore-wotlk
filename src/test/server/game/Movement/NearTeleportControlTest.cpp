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

// Game headers first: IntegrationTestFixture.h pulls in using namespace testing
#include "Creature.h"
#include "CreatureData.h"
#include "DBCStores.h"
#include "DBCStructure.h"
#include "Define.h"
#include "Map.h"
#include "MotionMaster.h"
#include "MovementGenerator.h"
#include "Object.h"
#include "ObjectAccessor.h"
#include "ObjectGuid.h"
#include "ObjectMgr.h"
#include "ObjectVisibilityContainer.h"
#include "Opcodes.h"
#include "Player.h"
#include "PlayerMovementMgr.h"
#include "Position.h"
#include "ScriptDefines/MovementHandlerScript.h"
#include "ScriptDefines/ServerScript.h"
#include "ScriptMgr.h"
#include "SharedDefines.h"
#include "SpellAuraDefines.h"
#include "SpellInfo.h"
#include "SpellInfoTestHelper.h"
#include "Unit.h"
#include "UnitDefines.h"
#include "UpdateFields.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include "TestCreature.h"
#include "TestMap.h"
#include "TestPlayer.h"
#include "gtest/gtest.h"
#include <memory>
#include <string>
#include <vector>

namespace
{
    constexpr uint32 TEST_DISPLAY_ID = 99740;
    constexpr uint32 TEST_MODEL_ID = 99740;
    constexpr uint32 TEST_CREATURE_ENTRY = 99741;
    constexpr uint32 TEST_CASTER_ENTRY = 99742;
    constexpr uint32 FEAR_SPELL_ID = 99746;
    constexpr uint32 CONFUSE_SPELL_ID = 99747;

    Position const StartPos(10.0f, 20.0f, 30.0f, 1.0f);
    Position const DestPosA(20.0f, 20.0f, 30.0f, 1.0f);
    Position const DestPosB(30.0f, 20.0f, 30.0f, 1.0f);

    struct ControlUpdateEvent
    {
        Player* Receiver = nullptr;
        ObjectGuid UnitGuid;
        uint8 AllowMove = 0;
    };

    class NearTeleportControlPacketCapture : public ServerScript
    {
    public:
        NearTeleportControlPacketCapture()
            : ServerScript("NearTeleportControlPacketCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

        void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
        {
            if (!Capturing || packet.GetOpcode() != SMSG_CLIENT_CONTROL_UPDATE)
                return;

            WorldPacket copy(packet);
            ObjectGuid guid;
            copy >> guid.ReadAsPacked();
            uint8 const allowMove = copy.read<uint8>();
            ControlUpdates.push_back(ControlUpdateEvent{ session->GetPlayer(), guid, allowMove });
        }

        static void Start()
        {
            if (!Instance)
                Instance = new NearTeleportControlPacketCapture();

            Clear();
            Capturing = true;
        }

        static void Clear()
        {
            ControlUpdates.clear();
        }

        static void Stop()
        {
            Capturing = false;
            Clear();
        }

        inline static NearTeleportControlPacketCapture* Instance = nullptr;
        inline static bool Capturing = false;
        inline static std::vector<ControlUpdateEvent> ControlUpdates;
    };

    class NearTeleportControlTest : public IntegrationTestFixture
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

            FearSpell = BuildCcAura(FEAR_SPELL_ID, SPELL_AURA_MOD_FEAR, MECHANIC_FEAR);
            ConfuseSpell = BuildCcAura(CONFUSE_SPELL_ID, SPELL_AURA_MOD_CONFUSE, MECHANIC_POLYMORPH);

            Owner = CreatePlayer(99741, "Controller");

            Controlled = CreateTestCreature(99743, TEST_CREATURE_ENTRY, TEST_FACTION_HOSTILE_TO_MONSTERS);
            Controlled->SetEntry(TEST_CREATURE_ENTRY);
            Controlled->SetDisplayId(TEST_DISPLAY_ID);
            Controlled->SetNativeDisplayId(TEST_DISPLAY_ID);
            Controlled->Relocate(StartPos);
            GetTestMap()->GetObjectsStore().Insert<Creature>(Controlled->GetGUID(), Controlled);

            EnemyCaster = CreateTestCreature(99744, TEST_CASTER_ENTRY, TEST_FACTION_HOSTILE_TO_ALL);
            EnemyCaster->SetDisplayId(TEST_DISPLAY_ID);
            EnemyCaster->SetNativeDisplayId(TEST_DISPLAY_ID);
            EnemyCaster->Relocate(StartPos);
            GetTestMap()->GetObjectsStore().Insert<Creature>(EnemyCaster->GetGUID(), EnemyCaster);

            NearTeleportControlPacketCapture::Start();
        }

        void TearDown() override
        {
            NearTeleportControlPacketCapture::Stop();

            Controlled->RemoveAllAuras();
            Controlled->RemoveCharmedBy(nullptr);
            Controlled->AttackStop();
            Controlled->CombatStop();
            EnemyCaster->AttackStop();
            EnemyCaster->CombatStop();
            Owner->AttackStop();
            Owner->CombatStop();
            Owner->SetMover(Owner);
            Owner->SetViewpoint(Controlled, false);

            for (Unit* unit : std::vector<Unit*>{ Owner, Controlled, EnemyCaster })
                unit->GetObjectVisibilityContainer().CleanVisibilityReferences();

            GetTestMap()->GetObjectsStore().Remove<Creature>(Controlled->GetGUID());
            GetTestMap()->GetObjectsStore().Remove<Creature>(EnemyCaster->GetGUID());
            ObjectAccessor::RemoveObject<Player>(Owner);

            sObjectMgr->RemoveCreatureTemplateForTest(TEST_CREATURE_ENTRY);
            IntegrationTestFixture::TearDown();
        }

        static std::unique_ptr<SpellInfo> BuildCcAura(uint32 spellId, AuraType type, Mechanics mechanic)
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
            Controlled->AddUnitState(UNIT_STATE_CHARMED | UNIT_STATE_POSSESSED);
            Controlled->SetGuidValue(UNIT_FIELD_CHARMEDBY, Owner->GetGUID());
            Owner->SetGuidValue(UNIT_FIELD_CHARM, Controlled->GetGUID());
            Controlled->SetUnitFlag(UNIT_FLAG_PLAYER_CONTROLLED | UNIT_FLAG_POSSESSED);
            Owner->SetClientControl(Controlled, true);
            ASSERT_EQ(Owner->m_mover, Controlled);
            ASSERT_EQ(Controlled->m_movedByPlayer, Owner);
            NearTeleportControlPacketCapture::Clear();
        }

        static void SendTeleportAck(Player* player)
        {
            WorldPacket ack(MSG_MOVE_TELEPORT_ACK, 20);
            ack << player->GetPackGUID();
            ack << player->GetMovementMgr().GetNearTeleportAckCounter();
            ack << uint32(1000);
            player->GetSession()->HandleMoveTeleportAck(ack);
        }

        static void TeleportAndAck(Player* player, Position const& dest)
        {
            ASSERT_TRUE(player->GetMovementMgr().TeleportTo(0, dest.GetPositionX(), dest.GetPositionY(),
                dest.GetPositionZ(), dest.GetOrientation(), TELE_TO_NOT_UNSUMMON_PET));
            ASSERT_TRUE(player->GetMovementMgr().IsBeingTeleportedNear());
            SendTeleportAck(player);
            ASSERT_FALSE(player->GetMovementMgr().IsBeingTeleportedNear());
        }

        static std::vector<ControlUpdateEvent> ControlUpdatesFor(Player const* receiver)
        {
            std::vector<ControlUpdateEvent> result;
            for (ControlUpdateEvent const& ev : NearTeleportControlPacketCapture::ControlUpdates)
                if (ev.Receiver == receiver)
                    result.push_back(ev);

            return result;
        }

        std::unique_ptr<SpellInfo> FearSpell;
        std::unique_ptr<SpellInfo> ConfuseSpell;
        TestPlayer* Owner = nullptr;
        TestCreature* Controlled = nullptr;
        TestCreature* EnemyCaster = nullptr;
    };
}

// cppcheck-suppress syntaxError
TEST_F(NearTeleportControlTest, NearTeleportRestoresControlOfControlledUnit)
{
    // A player without a controlled unit gets no control packet
    TeleportAndAck(Owner, DestPosA);
    EXPECT_TRUE(ControlUpdatesFor(Owner).empty());

    // A player controlling another unit gets control of that unit back after the teleport
    PossessCreature();
    TeleportAndAck(Owner, DestPosB);

    std::vector<ControlUpdateEvent> const updates = ControlUpdatesFor(Owner);
    ASSERT_EQ(updates.size(), 1u);
    EXPECT_EQ(updates[0].UnitGuid, Controlled->GetGUID());
    EXPECT_EQ(updates[0].AllowMove, 1u);

    // No packet when the controlled unit is on another map
    TestMap otherMap;
    Controlled->SetInWorld(false);
    Controlled->ResetMap();
    Controlled->SetTestMap(&otherMap);
    Controlled->SetInWorld(true);
    NearTeleportControlPacketCapture::Clear();
    TeleportAndAck(Owner, DestPosA);
    EXPECT_TRUE(ControlUpdatesFor(Owner).empty());

    // Restore map before otherMap is destroyed, leaving the controlled unit out of world
    Controlled->SetInWorld(false);
    Controlled->ResetMap();
    Controlled->SetTestMap(GetTestMap());
    NearTeleportControlPacketCapture::Clear();
    TeleportAndAck(Owner, DestPosB);
    EXPECT_TRUE(ControlUpdatesFor(Owner).empty());

    Controlled->SetInWorld(true);
}

// cppcheck-suppress syntaxError
TEST_F(NearTeleportControlTest, NearTeleportClearsPlayerControlWhileControlledUnitIsFearedOrConfused)
{
    PossessCreature();

    EnemyCaster->AddAura(FearSpell.get(), 1, Controlled);
    ASSERT_TRUE(Controlled->HasAura(FEAR_SPELL_ID));
    NearTeleportControlPacketCapture::Clear();

    TeleportAndAck(Owner, DestPosA);

    std::vector<ControlUpdateEvent> const fearUpdates = ControlUpdatesFor(Owner);
    ASSERT_EQ(fearUpdates.size(), 2u);
    EXPECT_EQ(fearUpdates[0].UnitGuid, Owner->GetGUID());
    EXPECT_EQ(fearUpdates[0].AllowMove, 0u);
    EXPECT_EQ(fearUpdates[1].UnitGuid, Owner->GetGUID());
    EXPECT_EQ(fearUpdates[1].AllowMove, 1u);

    Controlled->RemoveAurasDueToSpell(FEAR_SPELL_ID);
    EnemyCaster->AddAura(ConfuseSpell.get(), 1, Controlled);
    ASSERT_TRUE(Controlled->HasAura(CONFUSE_SPELL_ID));
    NearTeleportControlPacketCapture::Clear();

    TeleportAndAck(Owner, DestPosB);

    std::vector<ControlUpdateEvent> const confuseUpdates = ControlUpdatesFor(Owner);
    ASSERT_EQ(confuseUpdates.size(), 2u);
    EXPECT_EQ(confuseUpdates[0].UnitGuid, Owner->GetGUID());
    EXPECT_EQ(confuseUpdates[0].AllowMove, 0u);
    EXPECT_EQ(confuseUpdates[1].UnitGuid, Owner->GetGUID());
    EXPECT_EQ(confuseUpdates[1].AllowMove, 1u);
}

// cppcheck-suppress syntaxError
TEST_F(NearTeleportControlTest, NearTeleportTimeoutRestoresControlOfControlledUnit)
{
    PossessCreature();

    ASSERT_TRUE(Owner->GetMovementMgr().TeleportTo(0, DestPosA.GetPositionX(), DestPosA.GetPositionY(),
        DestPosA.GetPositionZ(), DestPosA.GetOrientation(), TELE_TO_NOT_UNSUMMON_PET));
    ASSERT_TRUE(Owner->GetMovementMgr().IsBeingTeleportedNear());
    NearTeleportControlPacketCapture::Clear();

    Owner->GetMovementMgr().SetSemaphoreTeleportNear(
        Owner->GetMovementMgr().GetSemaphoreTeleportNear() - PlayerMovementMgr::NEAR_TELEPORT_ACK_TIMEOUT);
    Owner->GetMovementMgr().UpdateNearTeleportTimeout();

    EXPECT_FALSE(Owner->GetMovementMgr().IsBeingTeleportedNear());
    EXPECT_TRUE(Owner->GetMovementMgr().IsNearTeleportAckOverdue());

    std::vector<ControlUpdateEvent> const updates = ControlUpdatesFor(Owner);
    ASSERT_EQ(updates.size(), 1u);
    EXPECT_EQ(updates[0].UnitGuid, Controlled->GetGUID());
    EXPECT_EQ(updates[0].AllowMove, 1u);
}
