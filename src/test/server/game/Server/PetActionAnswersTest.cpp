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
#include "Creature.h"
#include "CreatureData.h"
#include "DBCEnums.h"
#include "DBCStores.h"
#include "DBCStructure.h"
#include "DatabaseEnv.h"
#include "MotionMaster.h"
#include "MovementGenerator.h"
#include "ObjectAccessor.h"
#include "ObjectGuid.h"
#include "Opcodes.h"
#include "Pet.h"
#include "PetAI.h"
#include "PetDefines.h"
#include "Player.h"
#include "SQLOperation.h"
#include "ScriptDefines/ServerScript.h"
#include "SharedDefines.h"
#include "SpellHistory.h"
#include "SpellInfo.h"
#include "SpellInfoTestHelper.h"
#include "SpellMgr.h"
#include "Unit.h"
#include "UpdateFields.h"
#include "WorldPacket.h"
#include "WorldSession.h"
// Last: the fixture opens the testing namespace, whose Optional and Field clash with those of the core headers
#include "IntegrationTestFixture.h"
#include <memory>
#include <vector>

/**
 * @file PetActionAnswersTest.cpp
 * @brief Pet action replies for dead pets, multiple guardians, and Passive stance; autocast set on the pet bar
 */

namespace
{
constexpr uint32 PET_HOSTILE_SPELL_ID = 908301;
constexpr uint32 PET_SUMMON_SPELL_ID = 908302;
constexpr uint32 PET_SUMMON_PROPERTIES_ID = 908303;
constexpr uint32 PET_ENTRY = 90831;
constexpr uint32 GUARDIAN_ENTRY = 90832;
constexpr uint32 TARGET_ENTRY = 90834;
constexpr uint32 TEST_DISPLAY_ID = 908399;
constexpr uint32 SPELL_COOLDOWN_MS = 10000;

class PetActionAnswerCapture : public ServerScript
{
public:
    PetActionAnswerCapture() : ServerScript("PetActionAnswerCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (!Session || session != Session)
            return;

        uint16 const opcode = packet.GetOpcode();
        if (opcode == SMSG_PET_CAST_FAILED || opcode == SMSG_PET_ACTION_FEEDBACK
            || opcode == SMSG_PET_MODE || opcode == SMSG_CLEAR_COOLDOWN)
            Sent.push_back(packet);
    }

    static void Start(WorldSession const* session)
    {
        if (!Instance)
            Instance = new PetActionAnswerCapture();

        Sent.clear();
        Session = session;
    }

    static std::vector<WorldPacket> ByOpcode(uint16 opcode)
    {
        std::vector<WorldPacket> result;
        for (WorldPacket const& pkt : Sent)
            if (pkt.GetOpcode() == opcode)
                result.push_back(pkt);

        return result;
    }

    inline static PetActionAnswerCapture* Instance = nullptr;
    inline static WorldSession const* Session = nullptr;
    inline static std::vector<WorldPacket> Sent;
};

class TestActionPet : public Pet
{
public:
    explicit TestActionPet(Player* owner) : Pet(owner, HUNTER_PET) { }

    void UpdateObjectVisibility(bool /*forced*/ = true, bool /*fromUpdate*/ = false) override { }
    void AddToWorld() override { Object::AddToWorld(); }
    void RemoveFromWorld() override { Object::RemoveFromWorld(); }
    void CleanupsBeforeDelete(bool /*finalCleanup*/ = true) override { }

    void ForceInitValues(ObjectGuid::LowType guidLow, CreatureTemplate const* tmpl)
    {
        Object::_Create(guidLow, 0, HighGuid::Pet);
        m_objectType |= TYPEMASK_UNIT;
        m_objectTypeId = TYPEID_UNIT;
        SetEntry(tmpl->Entry);
        m_creatureInfo = tmpl;
        SetLevel(80);
        SetMaxHealth(10000);
        SetHealth(10000);
        SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
        SetFloatValue(UNIT_FIELD_COMBATREACH, 1.5f);
        SetFloatValue(UNIT_FIELD_BOUNDINGRADIUS, 0.4f);
        GetCharmInfo()->SetPetNumber(guidLow, false);
    }
};

class PetActionAnswersTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        EnsureDisplayInfo();
        if (!sMovementGeneratorRegistry->HasItem(IDLE_MOTION_TYPE))
            (new IdleMovementFactory())->RegisterSelf();

        Owner = CreateTestPlayer(90830, "PetAnswerOwner");
        Owner->SetLevel(80);
        Owner->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
        Owner->SetMaxHealth(10000);
        Owner->SetHealth(10000);
        ObjectAccessor::AddObject<Player>(Owner);

        Target = CreateTestCreature(90839, TARGET_ENTRY, TEST_FACTION_HOSTILE_TO_ALL);
        Target->SetNativeDisplayId(TEST_DISPLAY_ID);
        Target->SetDisplayId(TEST_DISPLAY_ID);
        Target->SetMaxHealth(10000);
        Target->SetHealth(10000);
        Target->SetFloatValue(UNIT_FIELD_COMBATREACH, 1.5f);
        Target->SetFloatValue(UNIT_FIELD_BOUNDINGRADIUS, 0.4f);
        Target->Relocate(5.0f, 0.0f, 0.0f, 0.0f);
        GetTestMap()->GetObjectsStore().Insert<Creature>(Target->GetGUID(), Target);

        _shortRange.ID = 4;
        _shortRange.RangeMax[0] = _shortRange.RangeMax[1] = 10.0f;

        _petTemplate = std::make_unique<CreatureTemplate>();
        _petTemplate->Entry = PET_ENTRY;

        AddHostileSpell();
        PetActionAnswerCapture::Start(Owner->GetSession());
    }

    void TearDown() override
    {
        PetActionAnswerCapture::Start(nullptr);

        if (ActivePet)
        {
            Owner->m_Controlled.erase(ActivePet);
            ActivePet->InterruptNonMeleeSpells(true);
            ActivePet->AttackStop();
            ActivePet->m_Events.KillAllEvents(true);
            ActivePet->GetCombatManager().EndAllCombat();
            GetTestMap()->GetObjectsStore().Remove<Creature>(ActivePet->GetGUID());
            ActivePet->RemoveFromWorld();
            delete ActivePet;
            ActivePet = nullptr;
        }

        for (TestCreature* creature : _extraCreatures)
        {
            creature->InterruptNonMeleeSpells(true);
            creature->AttackStop();
            creature->m_Events.KillAllEvents(true);
            creature->GetCombatManager().EndAllCombat();
            GetTestMap()->GetObjectsStore().Remove<Creature>(creature->GetGUID());
        }
        _extraCreatures.clear();

        if (Target)
        {
            Target->InterruptNonMeleeSpells(true);
            Target->AttackStop();
            Target->m_Events.KillAllEvents(true);
            Target->GetCombatManager().EndAllCombat();
            GetTestMap()->GetObjectsStore().Remove<Creature>(Target->GetGUID());
        }

        Owner->GetCombatManager().EndAllCombat();
        Owner->m_Controlled.clear();
        Owner->SetPetGUID(ObjectGuid::Empty);
        Owner->SetGuidValue(UNIT_FIELD_CHARM, ObjectGuid::Empty);
        Owner->SetGuidValue(UNIT_FIELD_SUMMON, ObjectGuid::Empty);
        ObjectAccessor::RemoveObject<Player>(Owner);

        sSpellMgr->SetSpellInfoForTest(PET_HOSTILE_SPELL_ID, nullptr);
        sSpellMgr->SetSpellInfoForTest(PET_SUMMON_SPELL_ID, nullptr);
        sSummonPropertiesStore.SetEntry(PET_SUMMON_PROPERTIES_ID, nullptr);

        while (SQLOperation* operation = CharacterDatabase.PopQueuedOperationForTest())
            delete operation;

        IntegrationTestFixture::TearDown();
    }

    static void EnsureDisplayInfo()
    {
        if (sCreatureDisplayInfoStore.LookupEntry(TEST_DISPLAY_ID))
            return;

        auto* modelData = new CreatureModelDataEntry{};
        modelData->Id = TEST_DISPLAY_ID;
        modelData->Scale = 1.0f;
        modelData->CollisionWidth = 1.0f;
        modelData->CollisionHeight = 2.0f;
        sCreatureModelDataStore.SetEntry(TEST_DISPLAY_ID, modelData);

        auto* displayInfo = new CreatureDisplayInfoEntry{};
        displayInfo->Displayid = TEST_DISPLAY_ID;
        displayInfo->ModelId = TEST_DISPLAY_ID;
        displayInfo->scale = 1.0f;
        sCreatureDisplayInfoStore.SetEntry(TEST_DISPLAY_ID, displayInfo);
    }

    void AddHostileSpell()
    {
        SpellInfoBuilder builder;
        builder.WithId(PET_HOSTILE_SPELL_ID)
            .WithSchoolMask(SPELL_SCHOOL_MASK_NORMAL)
            .WithEffect(EFFECT_0, SPELL_EFFECT_DUMMY)
            .WithEffectImplicitTargets(EFFECT_0, TARGET_UNIT_TARGET_ENEMY, Targets(0));

        SpellInfo* spell = builder.Build();
        spell->AttributesCu |= SPELL_ATTR0_CU_NEGATIVE;
        spell->AttributesEx2 |= SPELL_ATTR2_IGNORE_LINE_OF_SIGHT;
        spell->RecoveryTime = SPELL_COOLDOWN_MS;
        spell->RangeEntry = &_shortRange;
        spell->_InitializeExplicitTargetMask();
        sSpellMgr->SetSpellInfoForTest(PET_HOSTILE_SPELL_ID, spell);
    }

    // Makes the pet one of those whose autocast is kept for the next summon, like a Water Elemental
    static void MakePetKeepAutocast(Pet* pet)
    {
        auto* properties = new SummonPropertiesEntry{};
        properties->Id = PET_SUMMON_PROPERTIES_ID;
        properties->Flags = SUMMON_PROP_FLAG_SAVE_PET_AUTOCAST;
        sSummonPropertiesStore.SetEntry(PET_SUMMON_PROPERTIES_ID, properties);

        SpellInfoBuilder builder;
        builder.WithId(PET_SUMMON_SPELL_ID)
            .WithEffect(EFFECT_0, SPELL_EFFECT_SUMMON_PET);

        SpellInfo* spell = builder.Build();
        spell->Effects[EFFECT_0].MiscValueB = PET_SUMMON_PROPERTIES_ID;
        sSpellMgr->SetSpellInfoForTest(PET_SUMMON_SPELL_ID, spell);
        pet->SetUInt32Value(UNIT_CREATED_BY_SPELL, PET_SUMMON_SPELL_ID);
    }

    void SendPetSetAction(ObjectGuid petGuid, uint32 slot, uint32 action, ActiveStates state)
    {
        WorldPacket packet(CMSG_PET_SET_ACTION, 8 + 4 + 4);
        packet << petGuid << slot << uint32(MAKE_UNIT_ACTION_BUTTON(action, state));
        Owner->GetSession()->HandlePetSetAction(packet);
    }

    TestActionPet* CreateControlledPet()
    {
        ActivePet = new TestActionPet(Owner);
        ActivePet->ForceInitValues(90836, _petTemplate.get());
        ActivePet->SetNativeDisplayId(TEST_DISPLAY_ID);
        ActivePet->SetDisplayId(TEST_DISPLAY_ID);
        ActivePet->SetMap(GetTestMap());
        ActivePet->Relocate(0.0f, 0.0f, 0.0f, 0.0f);
        GetTestMap()->GetObjectsStore().Insert<Creature>(ActivePet->GetGUID(), ActivePet);
        ActivePet->AddToWorld();
        ActivePet->SetOwnerGUID(Owner->GetGUID());
        ActivePet->SetReactState(REACT_DEFENSIVE);
        ActivePet->GetCharmInfo()->SetCommandState(COMMAND_FOLLOW);
        ActivePet->GetMotionMaster()->Initialize();
        ActivePet->AIM_Initialize(new PetAI(ActivePet));
        ActivePet->m_spells[PET_HOSTILE_SPELL_ID] = { ACT_ENABLED, PETSPELL_UNCHANGED, PETSPELL_NORMAL };
        Owner->SetPetGUID(ActivePet->GetGUID());
        Owner->SetMinionGUID(ActivePet->GetGUID());
        Owner->m_Controlled.insert(ActivePet);
        return ActivePet;
    }

    TestCreature* CreateControlledGuardian(ObjectGuid::LowType guidLow, float x, bool primary)
    {
        TestCreature* guardian = CreateTestCreature(guidLow, GUARDIAN_ENTRY, TEST_FACTION_HOSTILE_TO_MONSTERS);
        guardian->SetNativeDisplayId(TEST_DISPLAY_ID);
        guardian->SetDisplayId(TEST_DISPLAY_ID);
        guardian->SetMaxHealth(10000);
        guardian->SetHealth(10000);
        guardian->SetFloatValue(UNIT_FIELD_COMBATREACH, 1.5f);
        guardian->SetFloatValue(UNIT_FIELD_BOUNDINGRADIUS, 0.4f);
        guardian->Relocate(x, 0.0f, 0.0f, 0.0f);
        guardian->m_spells[0] = PET_HOSTILE_SPELL_ID;
        guardian->InitCharmInfo();
        guardian->SetOwnerGUID(Owner->GetGUID());
        guardian->SetReactState(REACT_DEFENSIVE);
        guardian->GetCharmInfo()->SetCommandState(COMMAND_FOLLOW);
        guardian->GetMotionMaster()->Initialize();
        guardian->AIM_Initialize(new PetAI(guardian));
        Owner->m_Controlled.insert(guardian);
        if (primary)
            Owner->SetMinionGUID(guardian->GetGUID());

        GetTestMap()->GetObjectsStore().Insert<Creature>(guardian->GetGUID(), guardian);
        _extraCreatures.push_back(guardian);
        return guardian;
    }

    void SendPetAction(ObjectGuid petGuid, uint32 action, ActiveStates flag, ObjectGuid targetGuid = ObjectGuid::Empty)
    {
        WorldPacket packet(CMSG_PET_ACTION, 8 + 4 + 8);
        packet << petGuid << uint32(MAKE_UNIT_ACTION_BUTTON(action, flag)) << targetGuid;
        Owner->GetSession()->HandlePetAction(packet);
    }

    void SendPetCastSpell(ObjectGuid casterGuid, uint8 castCount, uint32 spellId,
        ObjectGuid targetGuid = ObjectGuid::Empty)
    {
        WorldPacket packet(CMSG_PET_CAST_SPELL, 8 + 1 + 4 + 1 + 4 + 9);
        packet << casterGuid << castCount << spellId << uint8(0);
        if (targetGuid)
        {
            packet << uint32(TARGET_FLAG_UNIT);
            packet << targetGuid.WriteAsPacked();
        }
        else
            packet << uint32(0);

        Owner->GetSession()->HandlePetCastSpellOpcode(packet);
    }

    TestPlayer* Owner = nullptr;
    TestCreature* Target = nullptr;
    TestActionPet* ActivePet = nullptr;

private:
    SpellRangeEntry _shortRange{};
    std::unique_ptr<CreatureTemplate> _petTemplate;
    std::vector<TestCreature*> _extraCreatures;
};
}

// cppcheck-suppress syntaxError
TEST_F(PetActionAnswersTest, DeadPetSpellRefusedRepliesWithCasterDead)
{
    TestActionPet* pet = CreateControlledPet();
    pet->setDeathState(DeathState::Corpse);

    SendPetAction(pet->GetGUID(), PET_HOSTILE_SPELL_ID, ACT_PASSIVE, Target->GetGUID());

    auto const castFailed = PetActionAnswerCapture::ByOpcode(SMSG_PET_CAST_FAILED);
    ASSERT_EQ(castFailed.size(), 1u);
    EXPECT_TRUE(PetActionAnswerCapture::ByOpcode(SMSG_PET_ACTION_FEEDBACK).empty());
    EXPECT_TRUE(PetActionAnswerCapture::ByOpcode(SMSG_PET_MODE).empty());

    WorldPacket failPkt(castFailed[0]);
    EXPECT_EQ(failPkt.read<uint8>(), 0u);
    EXPECT_EQ(failPkt.read<uint32>(), PET_HOSTILE_SPELL_ID);
    EXPECT_EQ(failPkt.read<uint8>(), uint8(SPELL_FAILED_CASTER_DEAD));
}

// cppcheck-suppress syntaxError
TEST_F(PetActionAnswersTest, DeadPetStanceAndCommandRefusedSendFeedbackAndMode)
{
    TestActionPet* pet = CreateControlledPet();
    pet->setDeathState(DeathState::Corpse);

    SendPetAction(pet->GetGUID(), REACT_PASSIVE, ACT_REACTION);

    EXPECT_TRUE(pet->HasReactState(REACT_DEFENSIVE));
    EXPECT_TRUE(PetActionAnswerCapture::ByOpcode(SMSG_PET_CAST_FAILED).empty());

    auto const reactionFeedback = PetActionAnswerCapture::ByOpcode(SMSG_PET_ACTION_FEEDBACK);
    auto const reactionModes = PetActionAnswerCapture::ByOpcode(SMSG_PET_MODE);
    ASSERT_EQ(reactionFeedback.size(), 1u);
    ASSERT_EQ(reactionModes.size(), 1u);

    WorldPacket fb1(reactionFeedback[0]);
    ASSERT_EQ(fb1.size(), 1u);
    EXPECT_EQ(fb1.read<uint8>(), uint8(FEEDBACK_PET_DEAD));

    WorldPacket mode1(reactionModes[0]);
    EXPECT_EQ(mode1.read<uint64>(), pet->GetGUID().GetRawValue());
    EXPECT_EQ(mode1.read<uint8>(), uint8(REACT_DEFENSIVE));
    EXPECT_EQ(mode1.read<uint8>(), uint8(COMMAND_FOLLOW));
    EXPECT_EQ(mode1.read<uint16>(), 0u);

    PetActionAnswerCapture::Sent.clear();
    SendPetAction(pet->GetGUID(), COMMAND_STAY, ACT_COMMAND);

    EXPECT_TRUE(pet->GetCharmInfo()->HasCommandState(COMMAND_FOLLOW));
    EXPECT_TRUE(PetActionAnswerCapture::ByOpcode(SMSG_PET_CAST_FAILED).empty());

    auto const cmdFeedback = PetActionAnswerCapture::ByOpcode(SMSG_PET_ACTION_FEEDBACK);
    auto const cmdModes = PetActionAnswerCapture::ByOpcode(SMSG_PET_MODE);
    ASSERT_EQ(cmdFeedback.size(), 1u);
    ASSERT_EQ(cmdModes.size(), 1u);

    WorldPacket fb2(cmdFeedback[0]);
    ASSERT_EQ(fb2.size(), 1u);
    EXPECT_EQ(fb2.read<uint8>(), uint8(FEEDBACK_PET_DEAD));

    WorldPacket mode2(cmdModes[0]);
    EXPECT_EQ(mode2.read<uint64>(), pet->GetGUID().GetRawValue());
    EXPECT_EQ(mode2.read<uint8>(), uint8(REACT_DEFENSIVE));
    EXPECT_EQ(mode2.read<uint8>(), uint8(COMMAND_FOLLOW));
    EXPECT_EQ(mode2.read<uint16>(), 0u);
}

// cppcheck-suppress syntaxError
TEST_F(PetActionAnswersTest, TwoGuardiansBothOutOfRangeSendOneFailureAndOneClearCooldown)
{
    TestCreature* first = CreateControlledGuardian(90837, 0.0f, true);
    CreateControlledGuardian(90838, 0.0f, false);
    Target->Relocate(40.0f, 0.0f, 0.0f, 0.0f);

    SendPetAction(first->GetGUID(), PET_HOSTILE_SPELL_ID, ACT_ENABLED, Target->GetGUID());

    auto const castFailed = PetActionAnswerCapture::ByOpcode(SMSG_PET_CAST_FAILED);
    auto const clearCooldown = PetActionAnswerCapture::ByOpcode(SMSG_CLEAR_COOLDOWN);
    ASSERT_EQ(castFailed.size(), 1u);
    ASSERT_EQ(clearCooldown.size(), 1u);

    WorldPacket failPkt(castFailed[0]);
    EXPECT_EQ(failPkt.read<uint8>(), 0u);
    EXPECT_EQ(failPkt.read<uint32>(), PET_HOSTILE_SPELL_ID);
    EXPECT_EQ(failPkt.read<uint8>(), uint8(SPELL_FAILED_OUT_OF_RANGE));

    WorldPacket clearPkt(clearCooldown[0]);
    EXPECT_EQ(clearPkt.read<uint32>(), PET_HOSTILE_SPELL_ID);
    EXPECT_EQ(clearPkt.read<uint64>(), first->GetGUID().GetRawValue());
}

// cppcheck-suppress syntaxError
TEST_F(PetActionAnswersTest, UnclickedGuardianFailureSendsNothing)
{
    TestCreature* first = CreateControlledGuardian(90837, 38.0f, true);
    CreateControlledGuardian(90838, 0.0f, false);
    Target->Relocate(40.0f, 0.0f, 0.0f, 0.0f);

    SendPetAction(first->GetGUID(), PET_HOSTILE_SPELL_ID, ACT_ENABLED, Target->GetGUID());

    EXPECT_TRUE(first->GetSpellHistory()->HasCooldown(PET_HOSTILE_SPELL_ID));
    EXPECT_TRUE(PetActionAnswerCapture::ByOpcode(SMSG_PET_CAST_FAILED).empty());
    EXPECT_TRUE(PetActionAnswerCapture::ByOpcode(SMSG_CLEAR_COOLDOWN).empty());
}

// cppcheck-suppress syntaxError
TEST_F(PetActionAnswersTest, PassiveReactionCancelsQueuedForcedSpell)
{
    TestCreature* guardian = CreateControlledGuardian(90837, 0.0f, true);
    Target->Relocate(40.0f, 0.0f, 0.0f, 0.0f);

    SendPetAction(guardian->GetGUID(), PET_HOSTILE_SPELL_ID, ACT_ENABLED, Target->GetGUID());
    ASSERT_EQ(guardian->GetCharmInfo()->GetForcedSpell(), int32(PET_HOSTILE_SPELL_ID));
    ASSERT_EQ(guardian->GetCharmInfo()->GetForcedTarget(), Target->GetGUID());

    SendPetAction(guardian->GetGUID(), REACT_PASSIVE, ACT_REACTION);

    EXPECT_TRUE(guardian->HasReactState(REACT_PASSIVE));
    EXPECT_EQ(guardian->GetCharmInfo()->GetForcedSpell(), 0);
    EXPECT_TRUE(guardian->GetCharmInfo()->GetForcedTarget().IsEmpty());

    Target->Relocate(2.0f, 0.0f, 0.0f, 0.0f);
    guardian->AI()->UpdateAI(0);
    EXPECT_FALSE(guardian->GetSpellHistory()->HasCooldown(PET_HOSTILE_SPELL_ID));

    Owner->m_Controlled.erase(guardian);
    Owner->SetMinionGUID(ObjectGuid::Empty);

    TestActionPet* pet = CreateControlledPet();
    Target->Relocate(40.0f, 0.0f, 0.0f, 0.0f);

    SendPetCastSpell(pet->GetGUID(), 1, PET_HOSTILE_SPELL_ID, Target->GetGUID());
    ASSERT_EQ(pet->GetCharmInfo()->GetForcedSpell(), int32(PET_HOSTILE_SPELL_ID));
    ASSERT_EQ(pet->GetCharmInfo()->GetForcedTarget(), Target->GetGUID());

    SendPetAction(pet->GetGUID(), REACT_PASSIVE, ACT_REACTION);

    EXPECT_TRUE(pet->HasReactState(REACT_PASSIVE));
    EXPECT_EQ(pet->GetCharmInfo()->GetForcedSpell(), 0);
    EXPECT_TRUE(pet->GetCharmInfo()->GetForcedTarget().IsEmpty());

    Target->Relocate(2.0f, 0.0f, 0.0f, 0.0f);
    pet->AI()->UpdateAI(0);
    EXPECT_FALSE(pet->GetSpellHistory()->HasCooldown(PET_HOSTILE_SPELL_ID));
}

TEST_F(PetActionAnswersTest, AutocastSetOnPetBarIsKeptForNextSummon)
{
    CharacterDatabase.InitPreparedStatementSizesForTest(MAX_CHARACTERDATABASE_STATEMENTS);
    TestActionPet* pet = CreateControlledPet();
    MakePetKeepAutocast(pet);
    std::vector<PetAutocastState> const& states = Owner->GetPetAutocastPreferences().GetStates();

    SendPetSetAction(pet->GetGUID(), 3, PET_HOSTILE_SPELL_ID, ACT_DISABLED);
    ASSERT_EQ(states.size(), 1u);
    EXPECT_EQ(states[0].Entry, PET_ENTRY);
    EXPECT_EQ(states[0].Spell, PET_HOSTILE_SPELL_ID);
    EXPECT_FALSE(states[0].Autocast);

    SendPetSetAction(pet->GetGUID(), 3, PET_HOSTILE_SPELL_ID, ACT_ENABLED);
    ASSERT_EQ(states.size(), 1u);
    EXPECT_TRUE(states[0].Autocast);
}
