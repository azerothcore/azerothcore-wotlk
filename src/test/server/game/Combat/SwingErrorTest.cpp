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

#include "MovementGenerator.h"
#include "Opcodes.h"
#include "ScriptDefines/ServerScript.h"
#include "WorldPacket.h"
// Last: the fixture opens the testing namespace, whose Optional and Field clash with those of the core headers
#include "IntegrationTestFixture.h"
#include <cmath>

namespace
{
constexpr uint32 UPDATE_DIFF = 200;

class SwingErrorCapture : public ServerScript
{
public:
    SwingErrorCapture() : ServerScript("SwingErrorCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* /*session*/, WorldPacket const& packet) override
    {
        if (packet.GetOpcode() == SMSG_ATTACKSWING_NOTINRANGE)
            ++NotInRange;
        else if (packet.GetOpcode() == SMSG_ATTACKSWING_BADFACING)
            ++BadFacing;
    }

    static void Reset()
    {
        if (!Instance)
            Instance = new SwingErrorCapture();

        NotInRange = 0;
        BadFacing = 0;
    }

    inline static SwingErrorCapture* Instance = nullptr;
    inline static uint32 NotInRange = 0;
    inline static uint32 BadFacing = 0;
};

class SwingErrorTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        if (!sMovementGeneratorRegistry->HasItem(IDLE_MOTION_TYPE))
            (new IdleMovementFactory())->RegisterSelf();

        Attacker = CreateTestPlayer();
        Attacker->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
        Attacker->SetMaxHealth(10000);
        Attacker->SetHealth(10000);
        Attacker->Relocate(0.0f, 0.0f, 0.0f, 0.0f);
        Attacker->GetMotionMaster()->Initialize();

        First = CreateTestCreature(100, 90031, TEST_FACTION_HOSTILE_TO_ALL);
        Second = CreateTestCreature(101, 90032, TEST_FACTION_HOSTILE_TO_ALL);

        SwingErrorCapture::Reset();
    }

    void TearDown() override
    {
        Attacker->AttackStop();
        Attacker->GetCombatManager().EndAllCombat();
        IntegrationTestFixture::TearDown();
    }

    void PlaceTargets(float distance)
    {
        First->Relocate(distance, 0.0f, 0.0f);
        Second->Relocate(distance, 0.0f, 0.0f);
    }

    // The failed swing is tried again every 100 ms, but the client repeats the error on its own.
    void AttackFor2Updates(Unit* target)
    {
        ASSERT_TRUE(Attacker->Attack(target, true));
        Attacker->Update(UPDATE_DIFF);
        Attacker->Update(UPDATE_DIFF);
    }

    TestPlayer* Attacker = nullptr;
    TestCreature* First = nullptr;
    TestCreature* Second = nullptr;
};
}

// cppcheck-suppress syntaxError
TEST_F(SwingErrorTest, NewAttackSendsNotInRangeAgain)
{
    PlaceTargets(20.0f);

    AttackFor2Updates(First);
    ASSERT_EQ(SwingErrorCapture::NotInRange, 1u);

    ASSERT_TRUE(Attacker->AttackStop());
    AttackFor2Updates(Second);
    EXPECT_EQ(SwingErrorCapture::NotInRange, 2u);
}

TEST_F(SwingErrorTest, NewAttackSendsBadFacingAgain)
{
    PlaceTargets(3.0f);
    Attacker->SetOrientation(float(M_PI));

    AttackFor2Updates(First);
    ASSERT_EQ(SwingErrorCapture::BadFacing, 1u);

    ASSERT_TRUE(Attacker->AttackStop());
    AttackFor2Updates(Second);
    EXPECT_EQ(SwingErrorCapture::BadFacing, 2u);
}

// Fear and confusion end the melee attack but keep the victim.
TEST_F(SwingErrorTest, ResumedAttackSendsNotInRangeAgain)
{
    PlaceTargets(20.0f);

    AttackFor2Updates(First);
    ASSERT_EQ(SwingErrorCapture::NotInRange, 1u);

    Attacker->ClearUnitState(UNIT_STATE_MELEE_ATTACKING);
    ASSERT_EQ(Attacker->GetVictim(), First);
    AttackFor2Updates(First);
    EXPECT_EQ(SwingErrorCapture::NotInRange, 2u);
}
