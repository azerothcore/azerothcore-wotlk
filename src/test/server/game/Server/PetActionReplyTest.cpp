/*
 * This file is part of the AzerothCore Project. See AUTHORS file for Copyright information
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS
 * FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program. If not, see <http://www.gnu.org/licenses/>.
 */

#include "CharmInfo.h"
#include "MovementGenerator.h"
#include "ObjectAccessor.h"
#include "Opcodes.h"
#include "PassiveAI.h"
#include "PetDefines.h"
#include "PetPackets.h"
#include "ScriptDefines/ServerScript.h"
#include "SpellHistory.h"
#include "SpellInfoTestHelper.h"
#include "SpellMgr.h"
#include "WorldPacket.h"
#include "WorldSession.h"
// Last: the fixture opens the testing namespace, whose Optional and Field clash with those of the core headers
#include "IntegrationTestFixture.h"
#include <vector>

/**
 * @file PetActionReplyTest.cpp
 * @brief Spells ordered from the pet bar (CMSG_PET_ACTION)
 *
 * The client starts the global cooldown of the spell when it sends the order. Without an answer the player sees that
 * cooldown and nothing else.
 */

namespace
{
constexpr uint32 PET_SPELL_ID = 908101;
constexpr uint32 PET_SPELL_COOLDOWN_MS = 10000;
constexpr uint32 PET_ENTRY = 90812;
constexpr uint32 TARGET_ENTRY = 90813;

class PetReplyCapture : public ServerScript
{
public:
    PetReplyCapture() : ServerScript("PetActionReplyCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (Session && session == Session
            && (packet.GetOpcode() == SMSG_PET_ACTION_FEEDBACK || packet.GetOpcode() == SMSG_PET_CAST_FAILED))
            Sent.push_back(packet);
    }

    static void Start(WorldSession const* session)
    {
        if (!Instance)
            Instance = new PetReplyCapture();

        Sent.clear();
        Session = session;
    }

    inline static PetReplyCapture* Instance = nullptr;
    inline static WorldSession const* Session = nullptr;
    inline static std::vector<WorldPacket> Sent;
};

class PetActionReplyTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        if (!sMovementGeneratorRegistry->HasItem(IDLE_MOTION_TYPE))
            (new IdleMovementFactory())->RegisterSelf();

        Owner = CreateTestPlayer(90811, "PetOwner");
        Owner->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
        Owner->SetMaxHealth(10000);
        Owner->SetHealth(10000);
        ObjectAccessor::AddObject<Player>(Owner);

        OrderedPet = CreateTestCreature(90812, PET_ENTRY, TEST_FACTION_HOSTILE_TO_MONSTERS);
        OrderedPet->m_spells[0] = PET_SPELL_ID;
        OrderedPet->InitCharmInfo();
        OrderedPet->AIM_Initialize(new NullCreatureAI(OrderedPet));
        Owner->m_Controlled.insert(OrderedPet);

        Target = CreateTestCreature(90813, TARGET_ENTRY, TEST_FACTION_HOSTILE_TO_ALL);
        Target->Relocate(2.0f, 0.0f, 0.0f, 0.0f);

        for (TestCreature* creature : { OrderedPet, Target })
            GetTestMap()->GetObjectsStore().Insert<Creature>(creature->GetGUID(), creature);

        PetReplyCapture::Start(Owner->GetSession());
    }

    void TearDown() override
    {
        PetReplyCapture::Start(nullptr);
        for (TestCreature* creature : { OrderedPet, Target })
        {
            creature->InterruptNonMeleeSpells(true);
            creature->AttackStop();
            creature->m_Events.KillAllEvents(true);
            creature->GetCombatManager().EndAllCombat();
            GetTestMap()->GetObjectsStore().Remove<Creature>(creature->GetGUID());
        }

        Owner->GetCombatManager().EndAllCombat();
        Owner->m_Controlled.clear();
        Owner->SetGuidValue(UNIT_FIELD_CHARM, ObjectGuid::Empty);
        Owner->SetGuidValue(UNIT_FIELD_SUMMON, ObjectGuid::Empty);
        ObjectAccessor::RemoveObject<Player>(Owner);
        sSpellMgr->SetSpellInfoForTest(PET_SPELL_ID, nullptr);  // deletes the spell
        IntegrationTestFixture::TearDown();
    }

    void MakeOwnPet()
    {
        Owner->SetMinionGUID(OrderedPet->GetGUID());
        OrderedPet->SetOwnerGUID(Owner->GetGUID());
    }

    void MakeCharmed()
    {
        Owner->SetGuidValue(UNIT_FIELD_CHARM, OrderedPet->GetGUID());
        OrderedPet->SetCharmerGUID(Owner->GetGUID());
    }

    void AddHostileSpell(Targets targetA, Targets targetB = Targets(0), Targets secondTargetA = Targets(0))
    {
        SpellInfoBuilder builder;
        builder.WithId(PET_SPELL_ID)
            .WithSchoolMask(SPELL_SCHOOL_MASK_NATURE)
            .WithEffect(EFFECT_0, SPELL_EFFECT_DUMMY)
            .WithEffectImplicitTargets(EFFECT_0, targetA, targetB);
        if (secondTargetA)
            builder.WithEffect(EFFECT_1, SPELL_EFFECT_DUMMY).WithEffectImplicitTargets(EFFECT_1, secondTargetA);

        SpellInfo* spell = builder.Build();
        spell->AttributesCu |= SPELL_ATTR0_CU_NEGATIVE;
        spell->AttributesEx2 |= SPELL_ATTR2_IGNORE_LINE_OF_SIGHT;
        spell->RecoveryTime = PET_SPELL_COOLDOWN_MS;
        _range.RangeMax[0] = _range.RangeMax[1] = 30.0f;
        spell->RangeEntry = &_range;
        spell->_InitializeExplicitTargetMask();
        sSpellMgr->SetSpellInfoForTest(PET_SPELL_ID, spell);
    }

    void OrderSpell(ObjectGuid target = ObjectGuid::Empty, uint8 type = ACT_ENABLED)
    {
        WorldPacket packet(CMSG_PET_ACTION, 8 + 4 + 8);
        packet << OrderedPet->GetGUID();
        packet << uint32(MAKE_UNIT_ACTION_BUTTON(PET_SPELL_ID, type));
        packet << target;
        Owner->GetSession()->HandlePetAction(packet);
    }

    static void ExpectNothingToAttack()
    {
        ASSERT_EQ(PetReplyCapture::Sent.size(), 1u);
        WorldPacket reply(PetReplyCapture::Sent[0]);
        EXPECT_EQ(reply.GetOpcode(), SMSG_PET_ACTION_FEEDBACK);
        ASSERT_EQ(reply.size(), 5u);
        EXPECT_EQ(reply.read<uint8>(), uint8(FEEDBACK_NOTHING_TO_ATT));
        EXPECT_EQ(reply.read<uint32>(), PET_SPELL_ID);
    }

    bool PetHasCast() const { return OrderedPet->GetSpellHistory()->HasCooldown(PET_SPELL_ID); }

    TestPlayer* Owner = nullptr;
    TestCreature* OrderedPet = nullptr;
    TestCreature* Target = nullptr;

private:
    SpellRangeEntry _range{};
};
}

// The client reads a spell id after the two target errors only
// cppcheck-suppress syntaxError
TEST(PetPacketsTest, PetActionFeedbackWritesSpellForTargetErrors)
{
    for (uint8 response : { FEEDBACK_NOTHING_TO_ATT, FEEDBACK_CANT_ATT_TARGET })
    {
        WorldPackets::Pet::PetActionFeedback feedback;
        feedback.Response = response;
        feedback.SpellID = 14919;
        WorldPacket data(*feedback.Write());
        EXPECT_EQ(data.GetOpcode(), SMSG_PET_ACTION_FEEDBACK);
        ASSERT_EQ(data.size(), 5u);
        EXPECT_EQ(data.read<uint8>(), response);
        EXPECT_EQ(data.read<uint32>(), 14919u);
    }

    WorldPackets::Pet::PetActionFeedback dead;
    dead.Response = FEEDBACK_PET_DEAD;
    WorldPacket data(*dead.Write());
    ASSERT_EQ(data.size(), 1u);
    EXPECT_EQ(data.read<uint8>(), uint8(FEEDBACK_PET_DEAD));
}

// cppcheck-suppress syntaxError
TEST_F(PetActionReplyTest, PetSpellWithoutTargetIsAnswered)
{
    MakeOwnPet();
    AddHostileSpell(TARGET_UNIT_TARGET_ENEMY);

    OrderSpell();

    ExpectNothingToAttack();
    EXPECT_FALSE(PetHasCast());
}

// An enslaved demon has a charmer and no owner
// cppcheck-suppress syntaxError
TEST_F(PetActionReplyTest, CharmedUnitSpellWithoutTargetIsAnswered)
{
    MakeCharmed();
    AddHostileSpell(TARGET_UNIT_TARGET_ENEMY);

    OrderSpell();

    ExpectNothingToAttack();
}

// Two spirit wolves share one bar, the client shows every reply it gets
// cppcheck-suppress syntaxError
TEST_F(PetActionReplyTest, TwoPetsWithoutTargetGetOneAnswer)
{
    MakeOwnPet();
    TestCreature* secondPet = CreateTestCreature(90814, PET_ENTRY, TEST_FACTION_HOSTILE_TO_MONSTERS);
    secondPet->m_spells[0] = PET_SPELL_ID;
    secondPet->InitCharmInfo();
    secondPet->SetOwnerGUID(Owner->GetGUID());
    Owner->m_Controlled.insert(secondPet);
    AddHostileSpell(TARGET_UNIT_TARGET_ENEMY);

    OrderSpell();

    ExpectNothingToAttack();
}

// Targets of Spore Cloud: the area lies at the ordered target
// cppcheck-suppress syntaxError
TEST_F(PetActionReplyTest, AreaSpellAtTheTargetIsCast)
{
    MakeOwnPet();
    AddHostileSpell(TARGET_DEST_TARGET_ENEMY, TARGET_UNIT_DEST_AREA_ENEMY, TARGET_DEST_DYNOBJ_ENEMY);

    OrderSpell(Target->GetGUID());

    EXPECT_TRUE(PetHasCast());
}

// Targets of Suffering and Twin Howl: the area lies around the pet
// cppcheck-suppress syntaxError
TEST_F(PetActionReplyTest, AreaSpellAroundThePetNeedsNoTarget)
{
    MakeOwnPet();
    AddHostileSpell(TARGET_SRC_CASTER, TARGET_UNIT_SRC_AREA_ENEMY);

    OrderSpell();

    EXPECT_TRUE(PetHasCast());
    EXPECT_TRUE(PetReplyCapture::Sent.empty());
}

// The bar of a chess piece in Karazhan: the spells have the types 8 to 17, one for each slot
// cppcheck-suppress syntaxError
TEST_F(PetActionReplyTest, SpellWithTheTypeOfItsSlotIsCast)
{
    MakeCharmed();
    AddHostileSpell(TARGET_UNIT_TARGET_ENEMY);

    OrderSpell(Target->GetGUID(), 10);

    EXPECT_TRUE(PetHasCast());
}
