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
#include "ObjectAccessor.h"
#include "Opcodes.h"
#include "ScriptDefines/MovementHandlerScript.h"
#include "ScriptMgr.h"
#include "Spell.h"
#include "SpellInfoTestHelper.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include "gtest/gtest.h"
#include <memory>
#include <vector>

namespace
{
    constexpr uint32 TEST_MISSILE_SPELL_ID = 99401;
    constexpr uint32 TEST_DISPLAY_ID = 90020;
    constexpr uint32 TEST_MODEL_ID = 90020;

    class MovementCapturePlayer : public TestPlayer
    {
    public:
        using TestPlayer::SendMessageToSet;
        using TestPlayer::TestPlayer;

        void SendMessageToSet(WorldPacket const* data, Player const* /*skipped_rcvr*/) const override
        {
            _sent.push_back(*data);
        }

        bool HasBroadcastRecipients(Player const* /*skipped_rcvr*/) const override { return true; }

        void SetCurrentSpellForTest(CurrentSpellTypes type, Spell* spell)
        {
            m_currentSpells[type] = spell;
        }

        std::vector<WorldPacket> const& SentPackets() const { return _sent; }

    private:
        mutable std::vector<WorldPacket> _sent;
    };

    class EmbeddedMovementTest : public IntegrationTestFixture
    {
    protected:
        static void SetUpTestSuite()
        {
            ScriptRegistry<MovementHandlerScript>::InitEnabledHooksIfNeeded(MOVEMENTHOOK_END);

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

            auto* session = new WorldSession(9601, "Caster", 0, nullptr, SEC_PLAYER,
                EXPANSION_WRATH_OF_THE_LICH_KING, 0, LOCALE_enUS, 0, false, false, 0);
            session->InitRBACDataForTest();

            Caster = new MovementCapturePlayer(session);
            Caster->ForceInitValues(9601);
            Caster->SetUInt32Value(UNIT_FIELD_DISPLAYID, TEST_DISPLAY_ID);
            Caster->SetUInt32Value(UNIT_FIELD_NATIVEDISPLAYID, TEST_DISPLAY_ID);
            session->SetPlayer(Caster);
            Caster->SetSession(session);
            Caster->SetMap(GetTestMap());
            Caster->Relocate(10.0f, 20.0f, 30.0f, 1.0f);
            Caster->AddToWorld();
            ObjectAccessor::AddObject(static_cast<Player*>(Caster));
        }

        void TearDown() override
        {
            if (Caster)
            {
                Caster->SetCurrentSpellForTest(CURRENT_GENERIC_SPELL, nullptr);
                ObjectAccessor::RemoveObject(static_cast<Player*>(Caster));
                if (Caster->IsInWorld())
                    Caster->RemoveFromWorld();
            }

            _spell.reset();
            _spellInfo.reset();
            IntegrationTestFixture::TearDown();
        }

        void AppendEmbeddedMovement(WorldPacket& packet, uint32 embeddedOpcode, Position const& pos)
        {
            MovementInfo mi;
            mi.guid = Caster->GetGUID();
            mi.flags = 0;
            mi.flags2 = 0;
            mi.time = 1000;
            mi.pos.Relocate(pos);
            mi.fallTime = 0;

            packet << embeddedOpcode;
            Caster->GetSession()->WriteMovementInfo(&packet, &mi);
        }

        WorldPacket BuildCastFlagsPacket(uint32 embeddedOpcode, Position const& pos)
        {
            WorldPacket packet(CMSG_CAST_SPELL, 64);
            packet << float(0.5f);   // elevation
            packet << float(25.0f);  // speed
            packet << uint8(1);      // hasMovementData
            AppendEmbeddedMovement(packet, embeddedOpcode, pos);
            return packet;
        }

        WorldPacket BuildMissileTrajectoryPacket(uint32 embeddedOpcode, Position const& pos)
        {
            WorldPacket packet(CMSG_UPDATE_MISSILE_TRAJECTORY, 96);
            packet << Caster->GetGUID();
            packet << TEST_MISSILE_SPELL_ID;
            packet << float(0.4f);   // elevation
            packet << float(30.0f);  // speed
            packet << float(11.0f) << float(21.0f) << float(31.0f); // src
            packet << float(15.0f) << float(25.0f) << float(30.0f); // dst
            packet << uint8(1);      // moveStop
            AppendEmbeddedMovement(packet, embeddedOpcode, pos);
            return packet;
        }

        void InstallActiveMissileSpell()
        {
            _spellInfo = std::unique_ptr<SpellInfo>(SpellInfoBuilder()
                .WithId(TEST_MISSILE_SPELL_ID)
                .Build());
            _spell = std::make_unique<Spell>(Caster, _spellInfo.get(), TRIGGERED_NONE);
            _spell->m_targets.SetSrc(10.0f, 20.0f, 30.0f);
            _spell->m_targets.SetDst(14.0f, 24.0f, 30.0f, 0.0f);
            _spell->m_targets.SetElevation(0.5f);
            _spell->m_targets.SetSpeed(20.0f);
            _spell->setState(SPELL_STATE_PREPARING);
            Caster->SetCurrentSpellForTest(CURRENT_GENERIC_SPELL, _spell.get());
        }

        MovementCapturePlayer* Caster = nullptr;

    private:
        std::unique_ptr<SpellInfo> _spellInfo;
        std::unique_ptr<Spell> _spell;
    };
}

// The client only embeds MSG_MOVE_STOP in cast and missile-trajectory packets.
// cppcheck-suppress syntaxError
TEST_F(EmbeddedMovementTest, CastFlagsRelaysMsgMoveStop)
{
    Position const targetPos(12.0f, 22.0f, 30.0f, 1.5f);
    WorldPacket packet = BuildCastFlagsPacket(MSG_MOVE_STOP, targetPos);
    SpellCastTargets targets;

    Caster->GetSession()->HandleClientCastFlags(packet, 0x02, targets);

    EXPECT_EQ(packet.rpos(), packet.size());
    ASSERT_EQ(Caster->SentPackets().size(), 1u);
    EXPECT_EQ(Caster->SentPackets()[0].GetOpcode(), MSG_MOVE_STOP);
    EXPECT_FLOAT_EQ(Caster->GetPositionX(), targetPos.GetPositionX());
    EXPECT_FLOAT_EQ(Caster->GetPositionY(), targetPos.GetPositionY());
    EXPECT_FLOAT_EQ(Caster->GetPositionZ(), targetPos.GetPositionZ());
}

// cppcheck-suppress syntaxError
TEST_F(EmbeddedMovementTest, CastFlagsDiscardsServerOpcode)
{
    Position const targetPos(12.0f, 22.0f, 30.0f, 1.5f);
    WorldPacket packet = BuildCastFlagsPacket(SMSG_QUERY_TIME_RESPONSE, targetPos);
    SpellCastTargets targets;

    Caster->GetSession()->HandleClientCastFlags(packet, 0x02, targets);

    EXPECT_EQ(packet.rpos(), packet.size());
    EXPECT_TRUE(Caster->SentPackets().empty());
    EXPECT_FLOAT_EQ(Caster->GetPositionX(), 10.0f);
    EXPECT_FLOAT_EQ(Caster->GetPositionY(), 20.0f);
    EXPECT_FLOAT_EQ(Caster->GetPositionZ(), 30.0f);
}

// cppcheck-suppress syntaxError
TEST_F(EmbeddedMovementTest, CastFlagsDiscardsOtherMovementOpcode)
{
    Position const targetPos(12.0f, 22.0f, 30.0f, 1.5f);
    WorldPacket packet = BuildCastFlagsPacket(MSG_MOVE_HEARTBEAT, targetPos);
    SpellCastTargets targets;

    Caster->GetSession()->HandleClientCastFlags(packet, 0x02, targets);

    EXPECT_EQ(packet.rpos(), packet.size());
    EXPECT_TRUE(Caster->SentPackets().empty());
    EXPECT_FLOAT_EQ(Caster->GetPositionX(), 10.0f);
    EXPECT_FLOAT_EQ(Caster->GetPositionY(), 20.0f);
    EXPECT_FLOAT_EQ(Caster->GetPositionZ(), 30.0f);
}

// cppcheck-suppress syntaxError
TEST_F(EmbeddedMovementTest, MissileTrajectoryRelaysMsgMoveStop)
{
    InstallActiveMissileSpell();

    Position const targetPos(12.0f, 22.0f, 30.0f, 1.5f);
    WorldPacket packet = BuildMissileTrajectoryPacket(MSG_MOVE_STOP, targetPos);

    Caster->GetSession()->HandleUpdateMissileTrajectory(packet);

    EXPECT_EQ(packet.rpos(), packet.size());
    ASSERT_EQ(Caster->SentPackets().size(), 1u);
    EXPECT_EQ(Caster->SentPackets()[0].GetOpcode(), MSG_MOVE_STOP);
    EXPECT_FLOAT_EQ(Caster->GetPositionX(), targetPos.GetPositionX());
    EXPECT_FLOAT_EQ(Caster->GetPositionY(), targetPos.GetPositionY());
    EXPECT_FLOAT_EQ(Caster->GetPositionZ(), targetPos.GetPositionZ());
}

// cppcheck-suppress syntaxError
TEST_F(EmbeddedMovementTest, MissileTrajectoryDiscardsServerOpcode)
{
    InstallActiveMissileSpell();

    Position const targetPos(12.0f, 22.0f, 30.0f, 1.5f);
    WorldPacket packet = BuildMissileTrajectoryPacket(SMSG_QUERY_TIME_RESPONSE, targetPos);

    Caster->GetSession()->HandleUpdateMissileTrajectory(packet);

    EXPECT_EQ(packet.rpos(), packet.size());
    EXPECT_TRUE(Caster->SentPackets().empty());
    EXPECT_FLOAT_EQ(Caster->GetPositionX(), 10.0f);
    EXPECT_FLOAT_EQ(Caster->GetPositionY(), 20.0f);
    EXPECT_FLOAT_EQ(Caster->GetPositionZ(), 30.0f);
}

// cppcheck-suppress syntaxError
TEST_F(EmbeddedMovementTest, MissileTrajectoryDiscardsOtherMovementOpcode)
{
    InstallActiveMissileSpell();

    Position const targetPos(12.0f, 22.0f, 30.0f, 1.5f);
    WorldPacket packet = BuildMissileTrajectoryPacket(MSG_MOVE_HEARTBEAT, targetPos);

    Caster->GetSession()->HandleUpdateMissileTrajectory(packet);

    EXPECT_EQ(packet.rpos(), packet.size());
    EXPECT_TRUE(Caster->SentPackets().empty());
    EXPECT_FLOAT_EQ(Caster->GetPositionX(), 10.0f);
    EXPECT_FLOAT_EQ(Caster->GetPositionY(), 20.0f);
    EXPECT_FLOAT_EQ(Caster->GetPositionZ(), 30.0f);
}
