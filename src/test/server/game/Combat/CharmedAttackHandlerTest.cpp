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

// Game headers before IntegrationTestFixture.h (which opens using namespace testing).
#include "CharmInfo.h"
#include "CombatManager.h"
#include "Creature.h"
#include "Define.h"
#include "Map.h"
#include "MotionMaster.h"
#include "MovementGenerator.h"
#include "ObjectAccessor.h"
#include "ObjectGuid.h"
#include "ObjectVisibilityContainer.h"
#include "Opcodes.h"
#include "Player.h"
#include "ScriptDefines/ServerScript.h"
#include "Unit.h"
#include "UnitDefines.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include "gtest/gtest.h"
#include <initializer_list>
#include <string>
#include <vector>

namespace
{
struct AttackStopEntry
{
    ObjectGuid Attacker;
    ObjectGuid Victim;
};

class CharmedAttackStopCapture : public ServerScript
{
public:
    CharmedAttackStopCapture() : ServerScript("CharmedAttackStopCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (!Session || session != Session || packet.GetOpcode() != SMSG_ATTACKSTOP)
            return;

        WorldPacket copy(packet);
        AttackStopEntry entry;
        copy >> entry.Attacker.ReadAsPacked() >> entry.Victim.ReadAsPacked();
        Packets.push_back(entry);
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new CharmedAttackStopCapture();
    }

    inline static CharmedAttackStopCapture* Instance = nullptr;
    inline static WorldSession* Session = nullptr;
    inline static std::vector<AttackStopEntry> Packets;
};

class CharmedAttackHandlerTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        if (!sMovementGeneratorRegistry->HasItem(IDLE_MOTION_TYPE))
            (new IdleMovementFactory())->RegisterSelf();

        CharmedAttackStopCapture::EnsureRegistered();

        Charmed = CreateConfiguredPlayer(9901, "Charmed");
        Charmer = CreateConfiguredPlayer(9902, "Charmer");
        Target = CreateConfiguredCreature(9903, 90201);
        OtherTarget = CreateConfiguredCreature(9904, 90202);
        Boss = CreateConfiguredCreature(9905, 90203);

        CharmedAttackStopCapture::Session = Charmed->GetSession();
        CharmedAttackStopCapture::Packets.clear();
    }

    void TearDown() override
    {
        CharmedAttackStopCapture::Session = nullptr;
        CharmedAttackStopCapture::Packets.clear();

        if (Charmed)
            Charmed->RemoveCharmedBy(nullptr);

        if (Charmed)
            Charmed->SetMover(Charmed);

        if (Charmer)
            Charmer->SetMover(Charmer);

        for (Unit* unit : std::initializer_list<Unit*>{ Charmed, Charmer, Target, OtherTarget, Boss })
        {
            if (!unit)
                continue;

            unit->AttackStop();
            unit->GetCombatManager().EndAllCombat();
            unit->GetObjectVisibilityContainer().CleanVisibilityReferences();
        }

        for (Player* player : std::initializer_list<Player*>{ Charmed, Charmer })
        {
            if (player)
                ObjectAccessor::RemoveObject<Player>(player);
        }

        for (Creature* creature : std::initializer_list<Creature*>{ Target, OtherTarget, Boss })
        {
            if (creature)
                GetTestMap()->GetObjectsStore().Remove<Creature>(creature->GetGUID());
        }

        IntegrationTestFixture::TearDown();
    }

    TestPlayer* CreateConfiguredPlayer(ObjectGuid::LowType guidLow, std::string const& name)
    {
        TestPlayer* player = CreateTestPlayer(guidLow, name);
        player->SetLevel(80);
        player->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
        player->SetUnitFlag(UNIT_FLAG_PLAYER_CONTROLLED);
        player->SetMaxHealth(10000);
        player->SetHealth(10000);
        player->SetPhaseMask(1, false);
        player->setDeathState(DeathState::Alive);
        ObjectAccessor::AddObject<Player>(player);
        return player;
    }

    TestCreature* CreateConfiguredCreature(ObjectGuid::LowType guidLow, uint32 entry)
    {
        TestCreature* creature = CreateTestCreature(guidLow, entry, TEST_FACTION_HOSTILE_TO_ALL);
        creature->SetIsCombatDisallowed(false);
        GetTestMap()->GetObjectsStore().Insert<Creature>(creature->GetGUID(), creature);
        return creature;
    }

    static void SendAttackStop(Player* player)
    {
        WorldPacket packet(CMSG_ATTACKSTOP, 0);
        player->GetSession()->HandleAttackStopOpcode(packet);
    }

    static void SendAttackSwing(Player* player, ObjectGuid targetGuid)
    {
        WorldPacket packet(CMSG_ATTACKSWING, 8);
        packet << targetGuid;
        player->GetSession()->HandleAttackSwingOpcode(packet);
    }

    TestPlayer* Charmed = nullptr;
    TestPlayer* Charmer = nullptr;
    TestCreature* Target = nullptr;
    TestCreature* OtherTarget = nullptr;
    TestCreature* Boss = nullptr;
};
}

// cppcheck-suppress syntaxError
TEST_F(CharmedAttackHandlerTest, PossessedPlayerAttackStopKeepsCharmerAttack)
{
    ASSERT_TRUE(Charmed->SetCharmedBy(Charmer, CHARM_TYPE_POSSESS));
    ASSERT_TRUE(Charmed->Attack(Target, true));
    CharmedAttackStopCapture::Packets.clear();

    SendAttackStop(Charmed);

    EXPECT_EQ(Charmed->GetVictim(), Target);
    EXPECT_TRUE(Charmed->HasUnitState(UNIT_STATE_MELEE_ATTACKING));
    EXPECT_TRUE(CharmedAttackStopCapture::Packets.empty());

    // The charmer can still stop their own melee attack
    ASSERT_TRUE(Charmer->Attack(OtherTarget, true));
    SendAttackStop(Charmer);
    EXPECT_EQ(Charmer->GetVictim(), nullptr);

    // Ending possession stops the attack and notifies the charmed player's client
    Charmed->RemoveCharmedBy(Charmer);
    EXPECT_EQ(Charmed->GetVictim(), nullptr);
    EXPECT_FALSE(Charmed->HasUnitState(UNIT_STATE_MELEE_ATTACKING));
    ASSERT_EQ(CharmedAttackStopCapture::Packets.size(), 1u);
    EXPECT_EQ(CharmedAttackStopCapture::Packets[0].Attacker, Charmed->GetGUID());
    EXPECT_EQ(CharmedAttackStopCapture::Packets[0].Victim, Target->GetGUID());

    // Once control returns, the player can stop their own attack again
    ASSERT_TRUE(Charmed->Attack(Target, true));
    SendAttackStop(Charmed);
    EXPECT_EQ(Charmed->GetVictim(), nullptr);
}

// cppcheck-suppress syntaxError
TEST_F(CharmedAttackHandlerTest, CreatureCharmedPlayerAttackStopKeepsAttack)
{
    ASSERT_TRUE(Charmed->SetCharmedBy(Boss, CHARM_TYPE_CHARM));
    ASSERT_TRUE(Charmed->Attack(Charmer, true));
    CharmedAttackStopCapture::Packets.clear();

    SendAttackStop(Charmed);

    EXPECT_EQ(Charmed->GetVictim(), Charmer);
    EXPECT_TRUE(Charmed->HasUnitState(UNIT_STATE_MELEE_ATTACKING));
    EXPECT_TRUE(CharmedAttackStopCapture::Packets.empty());
}

// cppcheck-suppress syntaxError
TEST_F(CharmedAttackHandlerTest, CharmedPlayerAttackSwingDoesNotChangeActiveAttack)
{
    ASSERT_TRUE(Charmed->SetCharmedBy(Charmer, CHARM_TYPE_POSSESS));
    ASSERT_TRUE(Charmed->Attack(Target, true));
    CharmedAttackStopCapture::Packets.clear();

    SendAttackSwing(Charmed, OtherTarget->GetGUID());
    SendAttackSwing(Charmed, ObjectGuid::Empty);

    EXPECT_EQ(Charmed->GetVictim(), Target);
    EXPECT_TRUE(Charmed->HasUnitState(UNIT_STATE_MELEE_ATTACKING));
    EXPECT_TRUE(CharmedAttackStopCapture::Packets.empty());
}

// cppcheck-suppress syntaxError
TEST_F(CharmedAttackHandlerTest, CharmedPlayerIdleAttackSwingResetsClientWithoutStarting)
{
    ASSERT_TRUE(Charmed->SetCharmedBy(Charmer, CHARM_TYPE_POSSESS));
    ASSERT_EQ(Charmed->GetVictim(), nullptr);
    CharmedAttackStopCapture::Packets.clear();

    SendAttackSwing(Charmed, Target->GetGUID());

    EXPECT_EQ(Charmed->GetVictim(), nullptr);
    EXPECT_FALSE(Charmed->HasUnitState(UNIT_STATE_MELEE_ATTACKING));
    ASSERT_EQ(CharmedAttackStopCapture::Packets.size(), 1u);
    EXPECT_EQ(CharmedAttackStopCapture::Packets[0].Attacker, Charmed->GetGUID());
    EXPECT_EQ(CharmedAttackStopCapture::Packets[0].Victim, ObjectGuid::Empty);
}
