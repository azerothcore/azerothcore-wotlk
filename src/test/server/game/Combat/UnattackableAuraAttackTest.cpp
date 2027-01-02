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

// Game headers before IntegrationTestFixture.h: its using namespace testing clashes with core types
#include "CombatManager.h"
#include "Creature.h"
#include "Define.h"
#include "Map.h"
#include "MovementGenerator.h"
#include "ObjectAccessor.h"
#include "ObjectGuid.h"
#include "ObjectVisibilityContainer.h"
#include "Opcodes.h"
#include "Player.h"
#include "ScriptDefines/ServerScript.h"
#include "SharedDefines.h"
#include "SpellAuraDefines.h"
#include "SpellInfo.h"
#include "SpellInfoTestHelper.h"
#include "Unit.h"
#include "UnitDefines.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include "gtest/gtest.h"
#include <initializer_list>
#include <memory>
#include <vector>

namespace
{
constexpr uint32 TEST_UNATTACKABLE_SPELL = 99751;
constexpr uint32 TEST_STUN_SPELL = 99752;

class UnattackablePacketCapture : public ServerScript
{
public:
    UnattackablePacketCapture() : ServerScript("UnattackablePacketCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (!Session || session != Session)
            return;

        if (packet.GetOpcode() == SMSG_CANCEL_COMBAT)
            ++CancelCombatCount;

        if (packet.GetOpcode() != SMSG_ATTACKSTOP)
            return;

        WorldPacket copy(packet);
        ObjectGuid attacker;
        ObjectGuid victim;
        copy >> attacker.ReadAsPacked() >> victim.ReadAsPacked();
        AttackStops.push_back(victim);
    }

    static void Reset(WorldSession* session)
    {
        if (!Instance)
            Instance = new UnattackablePacketCapture();

        Session = session;
        AttackStops.clear();
        CancelCombatCount = 0;
    }

    inline static UnattackablePacketCapture* Instance = nullptr;
    inline static WorldSession* Session = nullptr;
    inline static std::vector<ObjectGuid> AttackStops;
    inline static uint32 CancelCombatCount = 0;
};

class UnattackableAuraAttackTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        if (!sMovementGeneratorRegistry->HasItem(IDLE_MOTION_TYPE))
            (new IdleMovementFactory())->RegisterSelf();

        Attacker = CreateTestPlayer(9751, "Protected");
        Attacker->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
        Attacker->SetUnitFlag(UNIT_FLAG_PLAYER_CONTROLLED);
        Attacker->SetMaxHealth(10000);
        Attacker->SetHealth(10000);
        Attacker->SetPhaseMask(1, false);
        ObjectAccessor::AddObject<Player>(Attacker);

        OtherEnemy = CreateEnemy(9752, 12345);
        Enemy = CreateEnemy(9753, 12346);

        UnattackableSpell = SpellInfoBuilder()
            .WithId(TEST_UNATTACKABLE_SPELL)
            .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_MOD_UNATTACKABLE)
            .WithEffectImplicitTargets(EFFECT_0, TARGET_UNIT_CASTER)
            .BuildUnique();

        StunSpell = SpellInfoBuilder()
            .WithId(TEST_STUN_SPELL)
            .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_MOD_STUN)
            .WithEffectImplicitTargets(EFFECT_0, TARGET_UNIT_CASTER)
            .BuildUnique();

        UnattackablePacketCapture::Reset(Attacker->GetSession());
    }

    void TearDown() override
    {
        UnattackablePacketCapture::Reset(nullptr);
        for (Unit* unit : { static_cast<Unit*>(Attacker), static_cast<Unit*>(OtherEnemy), static_cast<Unit*>(Enemy) })
        {
            unit->RemoveAllAuras();
            unit->AttackStop();
            unit->GetCombatManager().EndAllCombat();
            unit->GetObjectVisibilityContainer().CleanVisibilityReferences();
        }

        GetTestMap()->GetObjectsStore().Remove<Creature>(OtherEnemy->GetGUID());
        GetTestMap()->GetObjectsStore().Remove<Creature>(Enemy->GetGUID());
        ObjectAccessor::RemoveObject<Player>(Attacker);
        IntegrationTestFixture::TearDown();
    }

    TestCreature* CreateEnemy(ObjectGuid::LowType guidLow, uint32 entry)
    {
        TestCreature* enemy = CreateTestCreature(guidLow, entry, TEST_FACTION_HOSTILE_TO_ALL);
        enemy->SetIsCombatDisallowed(false);
        GetTestMap()->GetObjectsStore().Insert<Creature>(enemy->GetGUID(), enemy);
        return enemy;
    }

    void SendAttackSwing(ObjectGuid targetGuid)
    {
        WorldPacket packet(CMSG_ATTACKSWING, 8);
        packet << targetGuid;
        Attacker->GetSession()->HandleAttackSwingOpcode(packet);
    }

    TestPlayer* Attacker = nullptr;
    TestCreature* OtherEnemy = nullptr;
    TestCreature* Enemy = nullptr;
    std::unique_ptr<SpellInfo> UnattackableSpell;
    std::unique_ptr<SpellInfo> StunSpell;
};
} // namespace

// cppcheck-suppress syntaxError
TEST_F(UnattackableAuraAttackTest, AttackSwingWhileStunnedPreservesUnattackableAura)
{
    ASSERT_NE(Attacker->AddAura(UnattackableSpell.get(), 0x1, Attacker), nullptr);
    ASSERT_NE(Attacker->AddAura(StunSpell.get(), 0x1, Attacker), nullptr);
    ASSERT_TRUE(Attacker->HasUnitState(UNIT_STATE_STUNNED));
    ASSERT_TRUE(Attacker->HasUnattackableAura());
    UnattackablePacketCapture::Reset(Attacker->GetSession());

    SendAttackSwing(Enemy->GetGUID());

    EXPECT_TRUE(Attacker->HasUnattackableAura());
    EXPECT_TRUE(Attacker->HasUnitFlag(UNIT_FLAG_NON_ATTACKABLE));
    EXPECT_EQ(Attacker->GetVictim(), nullptr);
    EXPECT_EQ(UnattackablePacketCapture::AttackStops, std::vector<ObjectGuid>{ Enemy->GetGUID() });
    EXPECT_EQ(UnattackablePacketCapture::CancelCombatCount, 1u);

    // Once no longer stunned, starting an attack still removes the unattackable aura
    Attacker->RemoveAurasByType(SPELL_AURA_MOD_STUN);
    ASSERT_FALSE(Attacker->HasUnitState(UNIT_STATE_STUNNED));
    UnattackablePacketCapture::Reset(Attacker->GetSession());

    SendAttackSwing(Enemy->GetGUID());

    EXPECT_FALSE(Attacker->HasUnattackableAura());
    EXPECT_EQ(Attacker->GetVictim(), Enemy);
}

// cppcheck-suppress syntaxError
TEST_F(UnattackableAuraAttackTest, ControlledPlayerKeepsUnattackableAuraOnAttack)
{
    ASSERT_NE(Attacker->AddAura(UnattackableSpell.get(), 0x1, Attacker), nullptr);
    // UNIT_FLAG_DISABLE_MOVE avoids terrain lookup during confuse and fear movement
    Attacker->SetUnitFlag(UNIT_FLAG_DISABLE_MOVE);

    for (UnitState state : { UNIT_STATE_CONFUSED, UNIT_STATE_FLEEING })
    {
        Attacker->SetControlled(true, state, OtherEnemy, true);

        EXPECT_FALSE(Attacker->Attack(Enemy, true));
        EXPECT_TRUE(Attacker->HasUnattackableAura());
        EXPECT_EQ(Attacker->GetVictim(), nullptr);

        Attacker->SetControlled(false, state);
    }
}
