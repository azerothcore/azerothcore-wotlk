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
#include "DBCStores.h"
#include "MotionMaster.h"
#include "MovementGenerator.h"
#include "Opcodes.h"
#include "PlayerMovementMgr.h"
#include "ScriptDefines/ServerScript.h"
#include "Spell.h"
#include "SpellAuras.h"
#include "SpellInfoTestHelper.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include "gtest/gtest.h"
#include <memory>
#include <vector>

/*
 * The client reads UNIT_FLAG_STUNNED, UNIT_FLAG_FLEEING and UNIT_FLAG_CONFUSED one by one before it casts. It greys out
 * the action bar for fear and confuse once SMSG_CLIENT_CONTROL_UPDATE (packed guid, uint8 allowed) took control away.
 */

namespace
{
    constexpr uint32 STUN_SPELL_ID    = 8983;
    constexpr uint32 FEAR_SPELL_ID    = 6215;
    constexpr uint32 FEAR_SPELL_ID_2  = 5782;
    constexpr uint32 CONFUSE_SPELL_ID = 12826;
    constexpr uint32 CAST_SPELL_ID    = 1044;
    constexpr uint32 TEST_MODEL_ID    = 99601;
    constexpr uint32 CC_FLAGS         = UNIT_FLAG_STUNNED | UNIT_FLAG_FLEEING | UNIT_FLAG_CONFUSED;

    class ClientControlCapture : public ServerScript
    {
    public:
        ClientControlCapture() : ServerScript("ClientControlCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

        void OnPacketSent(WorldSession* /*session*/, WorldPacket const& packet) override
        {
            if (!Capturing || packet.GetOpcode() != SMSG_CLIENT_CONTROL_UPDATE)
                return;

            WorldPacket copy(packet);
            ObjectGuid guid;
            copy >> guid.ReadAsPacked();
            Sent.push_back(copy.read<uint8>());
        }

        static void EnsureRegistered()
        {
            if (!Instance)
                Instance = new ClientControlCapture();
        }

        inline static ClientControlCapture* Instance = nullptr;
        inline static bool Capturing = false;
        inline static std::vector<uint8> Sent;
    };

    class CasterCCOverlapTest : public IntegrationTestFixture
    {
    protected:
        // the fear and confuse movement reads the collision height and falls back to the idle movement when it ends
        static void SetUpTestSuite()
        {
            if (!sMovementGeneratorRegistry->HasItem(IDLE_MOTION_TYPE))
                (new IdleMovementFactory())->RegisterSelf();

            auto* modelData = new CreatureModelDataEntry{};
            modelData->Id = TEST_MODEL_ID;
            modelData->Scale = 1.0f;
            modelData->CollisionWidth = 1.0f;
            modelData->CollisionHeight = 2.0f;
            sCreatureModelDataStore.SetEntry(TEST_MODEL_ID, modelData);

            auto* displayInfo = new CreatureDisplayInfoEntry{};
            displayInfo->Displayid = TEST_MODEL_ID;
            displayInfo->ModelId = TEST_MODEL_ID;
            displayInfo->scale = 1.0f;
            sCreatureDisplayInfoStore.SetEntry(TEST_MODEL_ID, displayInfo);
        }

        static void TearDownTestSuite()
        {
            sCreatureDisplayInfoStore.SetEntry(TEST_MODEL_ID, nullptr);
            sCreatureModelDataStore.SetEntry(TEST_MODEL_ID, nullptr);
        }

        void SetUp() override
        {
            IntegrationTestFixture::SetUp();
            ClientControlCapture::EnsureRegistered();

            Stun = BuildAura(STUN_SPELL_ID, SPELL_AURA_MOD_STUN, MECHANIC_STUN);
            Fear = BuildAura(FEAR_SPELL_ID, SPELL_AURA_MOD_FEAR, MECHANIC_FEAR);
            SecondFear = BuildAura(FEAR_SPELL_ID_2, SPELL_AURA_MOD_FEAR, MECHANIC_FEAR);
            Confuse = BuildAura(CONFUSE_SPELL_ID, SPELL_AURA_MOD_CONFUSE, MECHANIC_POLYMORPH);

            Victim = CreateTestPlayer(9601, "Overlapped");
            Victim->SetUnitFlag(UNIT_FLAG_PLAYER_CONTROLLED);
            Victim->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
            Victim->SetMaxHealth(5000);
            Victim->SetHealth(5000);
            Victim->SetDisplayId(TEST_MODEL_ID);
            Victim->SetNativeDisplayId(TEST_MODEL_ID);

            Caster = CreateTestCreature(9602, 6, TEST_FACTION_HOSTILE_TO_ALL);
            Caster->SetDisplayId(TEST_MODEL_ID);
            Caster->SetNativeDisplayId(TEST_MODEL_ID);
            GetTestMap()->GetObjectsStore().Insert<Creature>(Caster->GetGUID(), Caster);

            // away from 0, so that the counter of a movement packet can be told from "none pending"
            Victim->GetSession()->IncrementOrderCounter();

            ClientControlCapture::Sent.clear();
            ClientControlCapture::Capturing = true;
        }

        void TearDown() override
        {
            Victim->RemoveAllAuras();
            Caster->GetObjectVisibilityContainer().CleanVisibilityReferences();
            GetTestMap()->GetObjectsStore().Remove<Creature>(Caster->GetGUID());
            ClientControlCapture::Capturing = false;
            ClientControlCapture::Sent.clear();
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

        void Apply(std::unique_ptr<SpellInfo> const& info)
        {
            Caster->AddAura(info.get(), 1, Victim);
            EXPECT_TRUE(Victim->HasAura(info->Id));
        }

        uint32 ControlFlags() const { return Victim->GetUnitFlags() & CC_FLAGS; }

        // What the client was last told: 1 = in control, 0 = not in control
        static int LastClientControl()
        {
            return ClientControlCapture::Sent.empty() ? -1 : int(ClientControlCapture::Sent.back());
        }

        SpellCastResult CheckCast(uint32 attributesEx5, uint32 preventionType = SPELL_PREVENTION_TYPE_NONE)
        {
            std::unique_ptr<SpellInfo> info = SpellInfoBuilder()
                .WithId(CAST_SPELL_ID)
                .WithEffect(EFFECT_0, SPELL_EFFECT_DUMMY)
                .BuildUnique();
            info->AttributesEx5 = attributesEx5;
            info->PreventionType = preventionType;
            return Spell(Victim, info.get(), TRIGGERED_NONE).CheckCasterAuras(false);
        }

        std::unique_ptr<SpellInfo> Stun;
        std::unique_ptr<SpellInfo> Fear;
        std::unique_ptr<SpellInfo> SecondFear;
        std::unique_ptr<SpellInfo> Confuse;
        TestPlayer* Victim = nullptr;
        TestCreature* Caster = nullptr;
    };
}

// cppcheck-suppress syntaxError
TEST_F(CasterCCOverlapTest, FearDuringStunIsShownAtOnceButDoesNotMove)
{
    Apply(Stun);
    Apply(Fear);

    EXPECT_EQ(ControlFlags(), uint32(UNIT_FLAG_STUNNED | UNIT_FLAG_FLEEING));
    EXPECT_EQ(LastClientControl(), 0);
    EXPECT_NE(Victim->GetMotionMaster()->GetCurrentMovementGeneratorType(), FLEEING_MOTION_TYPE);

    Victim->RemoveAurasDueToSpell(STUN_SPELL_ID);
    EXPECT_EQ(ControlFlags(), uint32(UNIT_FLAG_FLEEING));
    EXPECT_EQ(LastClientControl(), 0);
    EXPECT_EQ(Victim->GetMotionMaster()->GetCurrentMovementGeneratorType(), FLEEING_MOTION_TYPE);

    Victim->RemoveAurasDueToSpell(FEAR_SPELL_ID);
    EXPECT_EQ(ControlFlags(), 0u);
    EXPECT_EQ(LastClientControl(), 1);
}

TEST_F(CasterCCOverlapTest, ConfuseDuringStunIsShownAtOnceButDoesNotMove)
{
    Apply(Stun);
    Apply(Confuse);

    EXPECT_EQ(ControlFlags(), uint32(UNIT_FLAG_STUNNED | UNIT_FLAG_CONFUSED));
    EXPECT_EQ(LastClientControl(), 0);
    EXPECT_NE(Victim->GetMotionMaster()->GetCurrentMovementGeneratorType(), CONFUSED_MOTION_TYPE);

    Victim->RemoveAurasDueToSpell(STUN_SPELL_ID);
    EXPECT_EQ(ControlFlags(), uint32(UNIT_FLAG_CONFUSED));
    EXPECT_EQ(LastClientControl(), 0);
    EXPECT_EQ(Victim->GetMotionMaster()->GetCurrentMovementGeneratorType(), CONFUSED_MOTION_TYPE);

    Victim->RemoveAurasDueToSpell(CONFUSE_SPELL_ID);
    EXPECT_EQ(ControlFlags(), 0u);
    EXPECT_EQ(LastClientControl(), 1);
}

TEST_F(CasterCCOverlapTest, FearEndingDuringStunLeavesOnlyTheStun)
{
    Apply(Stun);
    Apply(Fear);
    ASSERT_EQ(ControlFlags(), uint32(UNIT_FLAG_STUNNED | UNIT_FLAG_FLEEING));

    Victim->RemoveAurasDueToSpell(FEAR_SPELL_ID);
    EXPECT_EQ(ControlFlags(), uint32(UNIT_FLAG_STUNNED));
    EXPECT_EQ(LastClientControl(), 1);

    Victim->RemoveAurasDueToSpell(STUN_SPELL_ID);
    EXPECT_EQ(ControlFlags(), 0u);
}

TEST_F(CasterCCOverlapTest, SecondFearKeepsTheFlagWhenTheFirstEnds)
{
    Apply(Stun);
    Apply(Fear);
    Apply(SecondFear);

    Victim->RemoveAurasDueToSpell(FEAR_SPELL_ID);
    EXPECT_EQ(ControlFlags(), uint32(UNIT_FLAG_STUNNED | UNIT_FLAG_FLEEING));
    EXPECT_EQ(LastClientControl(), 0);

    Victim->RemoveAurasDueToSpell(FEAR_SPELL_ID_2);
    EXPECT_EQ(ControlFlags(), uint32(UNIT_FLAG_STUNNED));
    EXPECT_EQ(LastClientControl(), 1);
}

TEST_F(CasterCCOverlapTest, ConfuseDuringFearKeepsTheFear)
{
    Apply(Fear);
    Apply(Confuse);
    EXPECT_EQ(ControlFlags(), uint32(UNIT_FLAG_FLEEING | UNIT_FLAG_CONFUSED));

    // the fear is still there, so the client must not get control back in between
    ClientControlCapture::Sent.clear();
    Victim->RemoveAurasDueToSpell(CONFUSE_SPELL_ID);
    EXPECT_EQ(ControlFlags(), uint32(UNIT_FLAG_FLEEING));
    for (uint8 allowed : ClientControlCapture::Sent)
        EXPECT_EQ(int(allowed), 0);

    Victim->RemoveAurasDueToSpell(FEAR_SPELL_ID);
    EXPECT_EQ(ControlFlags(), 0u);
    EXPECT_EQ(LastClientControl(), 1);
}

TEST_F(CasterCCOverlapTest, FearDuringConfuseIsShownAtOnce)
{
    Apply(Confuse);
    Apply(Fear);
    EXPECT_EQ(ControlFlags(), uint32(UNIT_FLAG_FLEEING | UNIT_FLAG_CONFUSED));
    EXPECT_EQ(Victim->GetMotionMaster()->GetCurrentMovementGeneratorType(), CONFUSED_MOTION_TYPE);

    Victim->RemoveAurasDueToSpell(FEAR_SPELL_ID);
    EXPECT_EQ(ControlFlags(), uint32(UNIT_FLAG_CONFUSED));
    EXPECT_EQ(LastClientControl(), 0);

    Victim->RemoveAurasDueToSpell(CONFUSE_SPELL_ID);
    EXPECT_EQ(ControlFlags(), 0u);
    EXPECT_EQ(LastClientControl(), 1);
}

// All three at once, ended in every order: each end clears its own flag only, and the client is back in control only
// when no fear or confuse is left.
TEST_F(CasterCCOverlapTest, AllThreeEndInAnyOrder)
{
    struct Ending
    {
        uint32 SpellId;
        uint32 Flag;
    };

    Ending const stun{ STUN_SPELL_ID, UNIT_FLAG_STUNNED };
    Ending const fear{ FEAR_SPELL_ID, UNIT_FLAG_FLEEING };
    Ending const confuse{ CONFUSE_SPELL_ID, UNIT_FLAG_CONFUSED };
    std::vector<std::vector<Ending>> const orders =
    {
        { stun, fear, confuse }, { stun, confuse, fear }, { fear, stun, confuse },
        { fear, confuse, stun }, { confuse, stun, fear }, { confuse, fear, stun }
    };

    for (std::vector<Ending> const& applyOrder : orders)
    {
        for (std::vector<Ending> const& endOrder : orders)
        {
            for (Ending const& applied : applyOrder)
                Apply(applied.SpellId == STUN_SPELL_ID ? Stun : applied.SpellId == FEAR_SPELL_ID ? Fear : Confuse);

            uint32 expected = CC_FLAGS;
            EXPECT_EQ(ControlFlags(), expected);
            for (Ending const& ended : endOrder)
            {
                Victim->RemoveAurasDueToSpell(ended.SpellId);
                expected &= ~ended.Flag;
                EXPECT_EQ(ControlFlags(), expected);
                EXPECT_EQ(LastClientControl(), (expected & (UNIT_FLAG_FLEEING | UNIT_FLAG_CONFUSED)) ? 0 : 1);
            }
        }
    }
}

// The client ignores a can-fly change while it is not in control: it has to be sent again once the fear ends.
TEST_F(CasterCCOverlapTest, CanFlyChangedDuringStunAndFearIsReplayed)
{
    WorldSession* session = Victim->GetSession();
    Victim->AddUnitMovementFlag(MOVEMENTFLAG_CAN_FLY);
    Apply(Stun);
    Apply(Fear);

    Victim->SetCanFly(false);
    ASSERT_TRUE(Victim->GetMovementMgr().GetPendingCanFlyResync().has_value());

    uint32 const counter = session->GetOrderCounter();
    Victim->RemoveAurasDueToSpell(FEAR_SPELL_ID);
    EXPECT_FALSE(Victim->GetMovementMgr().GetPendingCanFlyResync().has_value());
    EXPECT_EQ(Victim->GetMovementMgr().GetPendingFlightChange(), counter);
}

TEST_F(CasterCCOverlapTest, SpellUsableWhileStunnedIsStillStoppedByFear)
{
    Apply(Stun);
    EXPECT_EQ(CheckCast(SPELL_ATTR5_ALLOW_WHILE_STUNNED), SPELL_CAST_OK);

    Apply(Fear);
    EXPECT_EQ(CheckCast(SPELL_ATTR5_ALLOW_WHILE_STUNNED), SPELL_FAILED_FLEEING);
    EXPECT_EQ(CheckCast(SPELL_ATTR5_ALLOW_WHILE_STUNNED | SPELL_ATTR5_ALLOW_WHILE_FLEEING), SPELL_CAST_OK);
}

TEST_F(CasterCCOverlapTest, SpellUsableWhileStunnedIsStillStoppedByConfuse)
{
    Apply(Stun);
    EXPECT_EQ(CheckCast(SPELL_ATTR5_ALLOW_WHILE_STUNNED), SPELL_CAST_OK);

    Apply(Confuse);
    EXPECT_EQ(CheckCast(SPELL_ATTR5_ALLOW_WHILE_STUNNED | SPELL_ATTR5_ALLOW_WHILE_FLEEING), SPELL_FAILED_CONFUSED);
    EXPECT_EQ(CheckCast(SPELL_ATTR5_ALLOW_WHILE_STUNNED | SPELL_ATTR5_ALLOW_WHILE_CONFUSED), SPELL_CAST_OK);
}

// The client's order: stunned, silenced, pacified, fleeing, confused.
TEST_F(CasterCCOverlapTest, FirstReasonFollowsTheClientOrder)
{
    Apply(Confuse);
    Apply(Fear);
    Victim->SetUnitFlag(UnitFlags(UNIT_FLAG_SILENCED | UNIT_FLAG_PACIFIED));
    EXPECT_EQ(CheckCast(0, SPELL_PREVENTION_TYPE_SILENCE), SPELL_FAILED_SILENCED);
    EXPECT_EQ(CheckCast(0, SPELL_PREVENTION_TYPE_PACIFY), SPELL_FAILED_PACIFIED);
    EXPECT_EQ(CheckCast(0), SPELL_FAILED_FLEEING);

    Victim->RemoveAurasDueToSpell(FEAR_SPELL_ID);
    EXPECT_EQ(CheckCast(0), SPELL_FAILED_CONFUSED);

    Apply(Stun);
    EXPECT_EQ(CheckCast(0, SPELL_PREVENTION_TYPE_SILENCE), SPELL_FAILED_STUNNED);
}
