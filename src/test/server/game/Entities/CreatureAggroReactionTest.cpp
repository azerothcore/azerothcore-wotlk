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

#include "CreatureAI.h"
#include "IntegrationTestFixture.h"
#include "MovementGenerator.h"
#include "Opcodes.h"
#include "ScriptDefines/ServerScript.h"
#include "WorldPacket.h"
#include "gtest/gtest.h"
#include <vector>

namespace
{
class AIReactionCapture : public ServerScript
{
public:
    AIReactionCapture() : ServerScript("AIReactionCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* /*session*/, WorldPacket const& packet) override
    {
        if (!Capturing || packet.GetOpcode() != SMSG_AI_REACTION)
            return;

        WorldPacket copy(packet);
        copy.read_skip<uint64>();
        if (copy.read<uint32>() == AI_REACTION_HOSTILE)
            ++Count;
    }

    static void EnsureRegistered()
    {
        static AIReactionCapture* instance = new AIReactionCapture();
        (void)instance;
    }

    inline static bool Capturing = false;
    inline static uint32 Count = 0;
};

class FighterAI : public CreatureAI
{
public:
    explicit FighterAI(Creature* creature) : CreatureAI(creature) { }

    void UpdateAI(uint32 /*diff*/) override { }
};

class CreatureAggroReactionTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        AIReactionCapture::EnsureRegistered();
        if (!sMovementGeneratorRegistry->HasItem(IDLE_MOTION_TYPE))
            (new IdleMovementFactory())->RegisterSelf();

        _observer = CreateTestPlayer(1, "Observer");
        _creature = CreateFighter(2, TEST_FACTION_HOSTILE_TO_ALL);
        _first = CreateFighter(3, TEST_FACTION_HOSTILE_TO_MONSTERS);
        _second = CreateFighter(4, TEST_FACTION_HOSTILE_TO_MONSTERS);
        _ai = new FighterAI(_creature);
        _creature->AIM_Initialize(_ai);
        _observer->GetObjectVisibilityContainer().LinkWorldObjectVisibility(_creature);

        AIReactionCapture::Count = 0;
        AIReactionCapture::Capturing = true;
    }

    void TearDown() override
    {
        AIReactionCapture::Capturing = false;
        _observer->GetObjectVisibilityContainer().UnlinkWorldObjectVisibility(_creature);
        _creature->AttackStop();
        IntegrationTestFixture::TearDown();
    }

    TestCreature* CreateFighter(ObjectGuid::LowType guidLow, uint32 faction)
    {
        TestCreature* creature = CreateTestCreature(guidLow, 12345, faction);
        creature->SetIsCombatDisallowed(false);
        return creature;
    }

    TestPlayer* _observer = nullptr;
    TestCreature* _creature = nullptr;
    TestCreature* _first = nullptr;
    TestCreature* _second = nullptr;
    FighterAI* _ai = nullptr;
};
}

// cppcheck-suppress syntaxError
TEST_F(CreatureAggroReactionTest, TargetSwitchSendsNoReaction)
{
    ASSERT_TRUE(_creature->Attack(_first, true));
    ASSERT_TRUE(_creature->IsEngaged());
    ASSERT_EQ(AIReactionCapture::Count, 1u);

    ASSERT_TRUE(_creature->Attack(_second, true));
    ASSERT_TRUE(_creature->Attack(_first, true));
    EXPECT_EQ(AIReactionCapture::Count, 1u);
}

TEST_F(CreatureAggroReactionTest, AttackAfterAPauseSendsNoReaction)
{
    ASSERT_TRUE(_creature->Attack(_first, true));
    ASSERT_TRUE(_creature->AttackStop());
    ASSERT_TRUE(_creature->IsEngaged());

    ASSERT_TRUE(_creature->Attack(_first, true));
    EXPECT_EQ(AIReactionCapture::Count, 1u);
}

TEST_F(CreatureAggroReactionTest, FightStartedByThePlayerSendsOneReaction)
{
    _creature->EngageWithTarget(_first);
    ASSERT_TRUE(_creature->IsEngaged());
    ASSERT_EQ(AIReactionCapture::Count, 0u);

    ASSERT_TRUE(_creature->Attack(_first, true));
    ASSERT_TRUE(_creature->Attack(_second, true));
    EXPECT_EQ(AIReactionCapture::Count, 1u);
}

TEST_F(CreatureAggroReactionTest, NextFightSendsAReactionAgain)
{
    ASSERT_TRUE(_creature->Attack(_first, true));
    ASSERT_TRUE(_creature->Attack(_second, true));

    _creature->CombatStop();
    _ai->EngagementOver();
    ASSERT_FALSE(_creature->IsEngaged());

    ASSERT_TRUE(_creature->Attack(_first, true));
    ASSERT_TRUE(_creature->Attack(_second, true));
    EXPECT_EQ(AIReactionCapture::Count, 2u);
}
