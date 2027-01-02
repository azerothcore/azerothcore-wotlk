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
#include "DBCStores.h"
#include "DBCStructure.h"
#include "MovementGenerator.h"
#include "ObjectAccessor.h"
#include "ObjectGuid.h"
#include "Opcodes.h"
#include "PassiveAI.h"
#include "Pet.h"
#include "PetAI.h"
#include "PetDefines.h"
#include "Player.h"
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
 * @file PetCastRepliesTest.cpp
 * @brief Pet and vehicle cast replies and dead pet casts
 */

namespace
{
constexpr uint32 CONTROLLER_SPELL_ID = 908201;
constexpr uint32 PET_CAST_SPELL_ID = 908202;
constexpr uint32 FORCED_SPELL_ID = 908203;
constexpr uint32 DEAD_CAST_SPELL_ID = 908204;
constexpr uint32 VEHICLE_ENTRY = 90821;
constexpr uint32 PET_ENTRY = 90822;
constexpr uint32 GUARDIAN_ENTRY = 90823;
constexpr uint32 TARGET_ENTRY = 90824;
constexpr uint32 TEST_DISPLAY_ID = 908299;
constexpr uint32 SPELL_COOLDOWN_MS = 10000;

class PetCastPacketCapture : public ServerScript
{
public:
    PetCastPacketCapture() : ServerScript("PetCastPacketCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (!Session || session != Session)
            return;

        uint16 const opcode = packet.GetOpcode();
        if (opcode == SMSG_CAST_FAILED || opcode == SMSG_PET_CAST_FAILED || opcode == SMSG_CLEAR_COOLDOWN)
            Sent.push_back(packet);
    }

    static void Start(WorldSession const* session)
    {
        if (!Instance)
            Instance = new PetCastPacketCapture();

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

    inline static PetCastPacketCapture* Instance = nullptr;
    inline static WorldSession const* Session = nullptr;
    inline static std::vector<WorldPacket> Sent;
};

class TestCastPet : public Pet
{
public:
    explicit TestCastPet(Player* owner) : Pet(owner, SUMMON_PET) { }

    void UpdateObjectVisibility(bool /*forced*/ = true, bool /*fromUpdate*/ = false) override { }
    void AddToWorld() override { Object::AddToWorld(); }
    void RemoveFromWorld() override { Object::RemoveFromWorld(); }
    void CleanupsBeforeDelete(bool /*finalCleanup*/ = true) override { }

    void ForceInitValues(ObjectGuid::LowType guidLow, CreatureTemplate const* tmpl)
    {
        Object::_Create(guidLow, 0, HighGuid::Pet);
        m_objectType |= TYPEMASK_UNIT;
        m_objectTypeId = TYPEID_UNIT;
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

class PetCastRepliesTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        EnsureDisplayInfo();
        if (!sMovementGeneratorRegistry->HasItem(IDLE_MOTION_TYPE))
            (new IdleMovementFactory())->RegisterSelf();

        Owner = CreateTestPlayer(90820, "PetCastOwner");
        Owner->SetLevel(80);
        Owner->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
        Owner->SetMaxHealth(10000);
        Owner->SetHealth(10000);
        ObjectAccessor::AddObject<Player>(Owner);

        Target = CreateTestCreature(90829, TARGET_ENTRY, TEST_FACTION_HOSTILE_TO_ALL);
        Target->SetNativeDisplayId(TEST_DISPLAY_ID);
        Target->SetDisplayId(TEST_DISPLAY_ID);
        Target->SetMaxHealth(10000);
        Target->SetHealth(10000);
        Target->SetFloatValue(UNIT_FIELD_COMBATREACH, 1.5f);
        Target->SetFloatValue(UNIT_FIELD_BOUNDINGRADIUS, 0.4f);
        Target->Relocate(5.0f, 0.0f, 0.0f, 0.0f);
        GetTestMap()->GetObjectsStore().Insert<Creature>(Target->GetGUID(), Target);

        _rangedRange.ID = 4;
        _rangedRange.RangeMax[0] = _rangedRange.RangeMax[1] = 30.0f;

        _selfRange.ID = 1;

        _petTemplate = std::make_unique<CreatureTemplate>();
        _petTemplate->Entry = PET_ENTRY;

        PetCastPacketCapture::Start(Owner->GetSession());
    }

    void TearDown() override
    {
        PetCastPacketCapture::Start(nullptr);

        if (ActivePet)
        {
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

        for (uint32 spellId : _registeredSpells)
            sSpellMgr->SetSpellInfoForTest(spellId, nullptr);

        _registeredSpells.clear();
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

    TestCreature* CreateControlledVehicle()
    {
        TestCreature* vehicle = CreateTestCreature(90825, VEHICLE_ENTRY, TEST_FACTION_HOSTILE_TO_MONSTERS);
        vehicle->InitCharmInfo();
        vehicle->AIM_Initialize(new NullCreatureAI(vehicle));
        vehicle->SetCharmerGUID(Owner->GetGUID());
        Owner->SetGuidValue(UNIT_FIELD_CHARM, vehicle->GetGUID());
        Owner->m_Controlled.insert(vehicle);
        GetTestMap()->GetObjectsStore().Insert<Creature>(vehicle->GetGUID(), vehicle);
        _extraCreatures.push_back(vehicle);
        return vehicle;
    }

    TestCastPet* CreateControlledPet()
    {
        ActivePet = new TestCastPet(Owner);
        ActivePet->ForceInitValues(90826, _petTemplate.get());
        ActivePet->SetNativeDisplayId(TEST_DISPLAY_ID);
        ActivePet->SetDisplayId(TEST_DISPLAY_ID);
        ActivePet->SetMap(GetTestMap());
        ActivePet->Relocate(0.0f, 0.0f, 0.0f, 0.0f);
        GetTestMap()->GetObjectsStore().Insert<Creature>(ActivePet->GetGUID(), ActivePet);
        ActivePet->AddToWorld();
        ActivePet->AIM_Initialize(new NullCreatureAI(ActivePet));
        ActivePet->SetOwnerGUID(Owner->GetGUID());
        ActivePet->SetReactState(REACT_DEFENSIVE);
        ActivePet->GetCharmInfo()->SetCommandState(COMMAND_FOLLOW);
        Owner->SetPetGUID(ActivePet->GetGUID());
        Owner->SetMinionGUID(ActivePet->GetGUID());
        Owner->m_Controlled.insert(ActivePet);
        return ActivePet;
    }

    void RegisterSpell(uint32 spellId, SpellInfo* spell)
    {
        spell->_InitializeExplicitTargetMask();
        sSpellMgr->SetSpellInfoForTest(spellId, spell);
        _registeredSpells.push_back(spellId);
    }

    void AddControllerSpell()
    {
        SpellInfoBuilder builder;
        builder.WithId(CONTROLLER_SPELL_ID)
            .WithSchoolMask(SPELL_SCHOOL_MASK_NORMAL)
            .WithEffect(EFFECT_0, SPELL_EFFECT_DUMMY)
            .WithEffectImplicitTargets(EFFECT_0, TARGET_UNIT_TARGET_ENEMY, Targets(0));

        SpellInfo* spell = builder.Build();
        spell->AttributesEx2 |= SPELL_ATTR2_IGNORE_LINE_OF_SIGHT;
        spell->AttributesEx6 |= SPELL_ATTR6_ORIGINATE_FROM_CONTROLLER;
        spell->RecoveryTime = SPELL_COOLDOWN_MS;
        spell->RangeEntry = &_rangedRange;
        RegisterSpell(CONTROLLER_SPELL_ID, spell);
    }

    void AddPetCastSpell()
    {
        SpellInfoBuilder builder;
        builder.WithId(PET_CAST_SPELL_ID)
            .WithSchoolMask(SPELL_SCHOOL_MASK_FROST)
            .WithEffect(EFFECT_0, SPELL_EFFECT_DUMMY)
            .WithEffectImplicitTargets(EFFECT_0, TARGET_UNIT_TARGET_ENEMY, Targets(0));

        SpellInfo* spell = builder.Build();
        spell->AttributesCu |= SPELL_ATTR0_CU_NEGATIVE;
        spell->AttributesEx2 |= SPELL_ATTR2_IGNORE_LINE_OF_SIGHT;
        spell->RecoveryTime = SPELL_COOLDOWN_MS;
        spell->RangeEntry = &_rangedRange;
        RegisterSpell(PET_CAST_SPELL_ID, spell);
    }

    void AddCastWhileDeadSpell()
    {
        SpellInfoBuilder builder;
        builder.WithId(DEAD_CAST_SPELL_ID)
            .WithSchoolMask(SPELL_SCHOOL_MASK_FIRE)
            .WithEffect(EFFECT_0, SPELL_EFFECT_DUMMY)
            .WithEffectImplicitTargets(EFFECT_0, TARGET_UNIT_CASTER, Targets(0));

        SpellInfo* spell = builder.Build();
        spell->Attributes |= SPELL_ATTR0_ALLOW_CAST_WHILE_DEAD;
        spell->RecoveryTime = SPELL_COOLDOWN_MS;
        spell->RangeEntry = &_selfRange;
        RegisterSpell(DEAD_CAST_SPELL_ID, spell);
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

    void SendPetAction(ObjectGuid petGuid, uint32 spellId, ActiveStates flag, ObjectGuid targetGuid = ObjectGuid::Empty)
    {
        WorldPacket packet(CMSG_PET_ACTION, 8 + 4 + 8);
        packet << petGuid << uint32(MAKE_UNIT_ACTION_BUTTON(spellId, flag)) << targetGuid;
        Owner->GetSession()->HandlePetAction(packet);
    }

    TestPlayer* Owner = nullptr;
    TestCreature* Target = nullptr;
    TestCastPet* ActivePet = nullptr;

private:
    SpellRangeEntry _rangedRange{};
    SpellRangeEntry _selfRange{};
    std::unique_ptr<CreatureTemplate> _petTemplate;
    std::vector<TestCreature*> _extraCreatures;
    std::vector<uint32> _registeredSpells;
};
}

// cppcheck-suppress syntaxError
TEST_F(PetCastRepliesTest, OriginateFromControllerFailedCastRepliesToController)
{
    TestCreature* vehicle = CreateControlledVehicle();
    AddControllerSpell();
    vehicle->m_spells[0] = CONTROLLER_SPELL_ID;

    SendPetCastSpell(vehicle->GetGUID(), 7, CONTROLLER_SPELL_ID);

    auto const castFailed = PetCastPacketCapture::ByOpcode(SMSG_CAST_FAILED);
    auto const petCastFailed = PetCastPacketCapture::ByOpcode(SMSG_PET_CAST_FAILED);
    auto const clearCooldown = PetCastPacketCapture::ByOpcode(SMSG_CLEAR_COOLDOWN);

    ASSERT_EQ(castFailed.size(), 1u);
    EXPECT_TRUE(petCastFailed.empty());
    ASSERT_EQ(clearCooldown.size(), 1u);

    WorldPacket failPkt(castFailed[0]);
    EXPECT_EQ(failPkt.read<uint8>(), 7u);
    EXPECT_EQ(failPkt.read<uint32>(), CONTROLLER_SPELL_ID);
    EXPECT_EQ(failPkt.read<uint8>(), uint8(SPELL_FAILED_BAD_IMPLICIT_TARGETS));

    WorldPacket clearPkt(clearCooldown[0]);
    EXPECT_EQ(clearPkt.read<uint32>(), CONTROLLER_SPELL_ID);
    EXPECT_EQ(clearPkt.read<uint64>(), Owner->GetGUID().GetRawValue());
}

// cppcheck-suppress syntaxError
TEST_F(PetCastRepliesTest, OriginateFromControllerCooldownFailurePreservesControllerCooldown)
{
    TestCreature* vehicle = CreateControlledVehicle();
    AddControllerSpell();
    vehicle->m_spells[0] = CONTROLLER_SPELL_ID;
    Owner->GetSpellHistory()->StartCooldown(sSpellMgr->GetSpellInfo(CONTROLLER_SPELL_ID), 0);

    SendPetCastSpell(vehicle->GetGUID(), 3, CONTROLLER_SPELL_ID, Target->GetGUID());

    auto const castFailed = PetCastPacketCapture::ByOpcode(SMSG_CAST_FAILED);
    auto const clearCooldown = PetCastPacketCapture::ByOpcode(SMSG_CLEAR_COOLDOWN);

    ASSERT_EQ(castFailed.size(), 1u);
    EXPECT_TRUE(clearCooldown.empty());

    WorldPacket failPkt(castFailed[0]);
    EXPECT_EQ(failPkt.read<uint8>(), 3u);
    EXPECT_EQ(failPkt.read<uint32>(), CONTROLLER_SPELL_ID);
    EXPECT_EQ(failPkt.read<uint8>(), uint8(SPELL_FAILED_NOT_READY));
}

// cppcheck-suppress syntaxError
TEST_F(PetCastRepliesTest, OriginateFromControllerUnlearnedCastRepliesWithCastFailed)
{
    TestCreature* vehicle = CreateControlledVehicle();
    AddControllerSpell();

    SendPetCastSpell(vehicle->GetGUID(), 9, CONTROLLER_SPELL_ID);

    auto const castFailed = PetCastPacketCapture::ByOpcode(SMSG_CAST_FAILED);
    auto const petCastFailed = PetCastPacketCapture::ByOpcode(SMSG_PET_CAST_FAILED);

    ASSERT_EQ(castFailed.size(), 1u);
    EXPECT_TRUE(petCastFailed.empty());

    WorldPacket failPkt(castFailed[0]);
    EXPECT_EQ(failPkt.read<uint8>(), 9u);
    EXPECT_EQ(failPkt.read<uint32>(), CONTROLLER_SPELL_ID);
    EXPECT_EQ(failPkt.read<uint8>(), uint8(SPELL_FAILED_DONT_REPORT));
}

// cppcheck-suppress syntaxError
TEST_F(PetCastRepliesTest, OriginateFromControllerFailedCastDoesNotRunPetSpellFail)
{
    TestCastPet* pet = CreateControlledPet();
    AddControllerSpell();
    pet->m_spells[CONTROLLER_SPELL_ID] = { ACT_ENABLED, PETSPELL_UNCHANGED, PETSPELL_NORMAL };
    pet->GetCharmInfo()->SetForcedSpell(FORCED_SPELL_ID);
    Owner->GetSpellHistory()->StartCooldown(sSpellMgr->GetSpellInfo(CONTROLLER_SPELL_ID), 0);

    SendPetCastSpell(pet->GetGUID(), 4, CONTROLLER_SPELL_ID, Target->GetGUID());

    auto const castFailed = PetCastPacketCapture::ByOpcode(SMSG_CAST_FAILED);
    auto const petCastFailed = PetCastPacketCapture::ByOpcode(SMSG_PET_CAST_FAILED);
    auto const clearCooldown = PetCastPacketCapture::ByOpcode(SMSG_CLEAR_COOLDOWN);

    ASSERT_EQ(castFailed.size(), 1u);
    EXPECT_TRUE(petCastFailed.empty());
    EXPECT_TRUE(clearCooldown.empty());

    WorldPacket failPkt(castFailed[0]);
    EXPECT_EQ(failPkt.read<uint8>(), 4u);
    EXPECT_EQ(failPkt.read<uint32>(), CONTROLLER_SPELL_ID);
    EXPECT_EQ(failPkt.read<uint8>(), uint8(SPELL_FAILED_NOT_READY));

    EXPECT_EQ(pet->GetCharmInfo()->GetForcedSpell(), int32(FORCED_SPELL_ID));
    EXPECT_FALSE(pet->GetCharmInfo()->IsCommandAttack());
}

// cppcheck-suppress syntaxError
TEST_F(PetCastRepliesTest, PetCastSpellFailureIsAnsweredWhileForcedSpellQueued)
{
    TestCastPet* pet = CreateControlledPet();
    AddPetCastSpell();
    pet->m_spells[PET_CAST_SPELL_ID] = { ACT_ENABLED, PETSPELL_UNCHANGED, PETSPELL_NORMAL };
    pet->GetCharmInfo()->SetForcedSpell(FORCED_SPELL_ID);

    SendPetCastSpell(pet->GetGUID(), 5, PET_CAST_SPELL_ID);

    auto const petCastFailed = PetCastPacketCapture::ByOpcode(SMSG_PET_CAST_FAILED);
    ASSERT_EQ(petCastFailed.size(), 1u);

    WorldPacket failPkt(petCastFailed[0]);
    EXPECT_EQ(failPkt.read<uint8>(), 5u);
    EXPECT_EQ(failPkt.read<uint32>(), PET_CAST_SPELL_ID);
    EXPECT_EQ(failPkt.read<uint8>(), uint8(SPELL_FAILED_BAD_IMPLICIT_TARGETS));
}

// cppcheck-suppress syntaxError
TEST_F(PetCastRepliesTest, PetActionFailedCastIsAnsweredWhileForcedSpellQueued)
{
    TestCastPet* pet = CreateControlledPet();
    AddPetCastSpell();
    pet->m_spells[PET_CAST_SPELL_ID] = { ACT_ENABLED, PETSPELL_UNCHANGED, PETSPELL_NORMAL };
    pet->GetCharmInfo()->SetForcedSpell(FORCED_SPELL_ID);
    pet->GetSpellHistory()->StartCooldown(sSpellMgr->GetSpellInfo(PET_CAST_SPELL_ID), 0);

    SendPetAction(pet->GetGUID(), PET_CAST_SPELL_ID, ACT_ENABLED, Target->GetGUID());

    auto const petCastFailed = PetCastPacketCapture::ByOpcode(SMSG_PET_CAST_FAILED);
    auto const clearCooldown = PetCastPacketCapture::ByOpcode(SMSG_CLEAR_COOLDOWN);

    ASSERT_EQ(petCastFailed.size(), 1u);
    EXPECT_TRUE(clearCooldown.empty());

    WorldPacket failPkt(petCastFailed[0]);
    EXPECT_EQ(failPkt.read<uint8>(), 0u);
    EXPECT_EQ(failPkt.read<uint32>(), PET_CAST_SPELL_ID);
    EXPECT_EQ(failPkt.read<uint8>(), uint8(SPELL_FAILED_NOT_READY));
}

// cppcheck-suppress syntaxError
TEST_F(PetCastRepliesTest, DeadPetCastWhileDeadWorksWithAutocastDisabled)
{
    TestCastPet* pet = CreateControlledPet();
    AddCastWhileDeadSpell();
    pet->m_spells[DEAD_CAST_SPELL_ID] = { ACT_DISABLED, PETSPELL_UNCHANGED, PETSPELL_NORMAL };
    pet->setDeathState(DeathState::Dead);

    SendPetAction(pet->GetGUID(), DEAD_CAST_SPELL_ID, ACT_DISABLED);

    EXPECT_TRUE(pet->GetSpellHistory()->HasCooldown(DEAD_CAST_SPELL_ID));
}

// cppcheck-suppress syntaxError
TEST_F(PetCastRepliesTest, DeadPetCastWhileDeadWorksWithMultipleControlledUnits)
{
    TestCastPet* pet = CreateControlledPet();
    AddCastWhileDeadSpell();
    pet->m_spells[DEAD_CAST_SPELL_ID] = { ACT_ENABLED, PETSPELL_UNCHANGED, PETSPELL_NORMAL };
    pet->setDeathState(DeathState::Dead);

    TestCreature* extraGuardian = CreateTestCreature(90827, GUARDIAN_ENTRY, TEST_FACTION_HOSTILE_TO_MONSTERS);
    extraGuardian->SetOwnerGUID(Owner->GetGUID());
    Owner->m_Controlled.insert(extraGuardian);

    SendPetAction(pet->GetGUID(), DEAD_CAST_SPELL_ID, ACT_ENABLED);

    EXPECT_TRUE(pet->GetSpellHistory()->HasCooldown(DEAD_CAST_SPELL_ID));
}

// cppcheck-suppress syntaxError
TEST_F(PetCastRepliesTest, ForcedSpellRetryFromAISendsNoFailureOrClearCooldown)
{
    TestCastPet* pet = CreateControlledPet();
    pet->AIM_Initialize(new PetAI(pet));
    AddPetCastSpell();
    pet->m_spells[PET_CAST_SPELL_ID] = { ACT_ENABLED, PETSPELL_UNCHANGED, PETSPELL_NORMAL };
    pet->GetCharmInfo()->SetCommandState(COMMAND_STAY);

    // Out-of-range pet retry branch
    Target->Relocate(50.0f, 0.0f, 0.0f, 0.0f);
    pet->GetCharmInfo()->SetForcedSpell(PET_CAST_SPELL_ID);
    pet->GetCharmInfo()->SetForcedTargetGUID(Target->GetGUID());
    pet->AI()->UpdateAI(0);

    EXPECT_TRUE(PetCastPacketCapture::ByOpcode(SMSG_PET_CAST_FAILED).empty());
    EXPECT_TRUE(PetCastPacketCapture::ByOpcode(SMSG_CAST_FAILED).empty());
    EXPECT_TRUE(PetCastPacketCapture::ByOpcode(SMSG_CLEAR_COOLDOWN).empty());

    // Generic failure retry branch (target dead, spell not on cooldown)
    PetCastPacketCapture::Sent.clear();
    Target->Relocate(5.0f, 0.0f, 0.0f, 0.0f);
    Target->setDeathState(DeathState::Dead);
    pet->GetCharmInfo()->SetForcedSpell(PET_CAST_SPELL_ID);
    pet->GetCharmInfo()->SetForcedTargetGUID(Target->GetGUID());
    pet->AI()->UpdateAI(0);

    EXPECT_TRUE(PetCastPacketCapture::ByOpcode(SMSG_PET_CAST_FAILED).empty());
    EXPECT_TRUE(PetCastPacketCapture::ByOpcode(SMSG_CAST_FAILED).empty());
    EXPECT_TRUE(PetCastPacketCapture::ByOpcode(SMSG_CLEAR_COOLDOWN).empty());
}
