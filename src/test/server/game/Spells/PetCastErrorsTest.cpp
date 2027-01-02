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

// Game headers first: IntegrationTestFixture.h has using namespace testing, whose Field and Optional clash with them
#include "CharmInfo.h"
#include "Creature.h"
#include "CreatureData.h"
#include "DBCStores.h"
#include "DBCStructure.h"
#include "GameTime.h"
#include "MovementGenerator.h"
#include "ObjectAccessor.h"
#include "ObjectGuid.h"
#include "Opcodes.h"
#include "PassiveAI.h"
#include "Pet.h"
#include "PetDefines.h"
#include "Player.h"
#include "ScriptDefines/ServerScript.h"
#include "SharedDefines.h"
#include "Spell.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "Unit.h"
#include "UnitDefines.h"
#include "UpdateFields.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include "SpellInfoTestHelper.h"
#include "gtest/gtest.h"
#include <memory>
#include <vector>

namespace
{
constexpr uint32 PET_CAST_SPELL_ID = 908401;
constexpr uint32 POSSESSED_ENTRY = 90841;
constexpr uint32 PET_ENTRY = 90842;
constexpr uint32 TARGET_ENTRY = 90843;
constexpr uint32 TEST_DISPLAY_ID = 908499;
constexpr uint8 TEST_CAST_COUNT = 5;
constexpr int32 TEST_CAST_TIME_MS = 2000;

class PetCastErrorCapture : public ServerScript
{
public:
    PetCastErrorCapture() : ServerScript("PetCastErrorCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (!Session || session != Session)
            return;

        uint16 const opcode = packet.GetOpcode();
        if (opcode == SMSG_CAST_FAILED || opcode == SMSG_PET_CAST_FAILED)
            Sent.push_back(packet);
    }

    static void Start(WorldSession const* session)
    {
        if (!Instance)
            Instance = new PetCastErrorCapture();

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

    inline static PetCastErrorCapture* Instance = nullptr;
    inline static WorldSession const* Session = nullptr;
    inline static std::vector<WorldPacket> Sent;
};

class TestErrorCastPet : public Pet
{
public:
    explicit TestErrorCastPet(Player* owner) : Pet(owner, SUMMON_PET) { }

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

class PetCastErrorsTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        GameTime::UpdateGameTimers();
        EnsureDisplayInfo();
        if (!sMovementGeneratorRegistry->HasItem(IDLE_MOTION_TYPE))
            (new IdleMovementFactory())->RegisterSelf();

        Owner = CreateTestPlayer(90840, "PetErrOwner");
        Owner->SetLevel(80);
        Owner->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
        Owner->SetMaxHealth(10000);
        Owner->SetHealth(10000);
        Owner->SetNativeDisplayId(TEST_DISPLAY_ID);
        Owner->SetDisplayId(TEST_DISPLAY_ID);
        Owner->Relocate(0.0f, 0.0f, 0.0f, 0.0f);
        ObjectAccessor::AddObject<Player>(Owner);

        Target = CreateTestCreature(90849, TARGET_ENTRY, TEST_FACTION_HOSTILE_TO_ALL);
        Target->SetNativeDisplayId(TEST_DISPLAY_ID);
        Target->SetDisplayId(TEST_DISPLAY_ID);
        Target->SetMaxHealth(10000);
        Target->SetHealth(10000);
        Target->SetFloatValue(UNIT_FIELD_COMBATREACH, 1.5f);
        Target->SetFloatValue(UNIT_FIELD_BOUNDINGRADIUS, 0.4f);
        Target->Relocate(5.0f, 0.0f, 0.0f, 0.0f);
        GetTestMap()->GetObjectsStore().Insert<Creature>(Target->GetGUID(), Target);

        _castTime.CastTime = TEST_CAST_TIME_MS;
        _rangedRange.ID = 4;
        _rangedRange.RangeMax[0] = _rangedRange.RangeMax[1] = 30.0f;

        _petTemplate = std::make_unique<CreatureTemplate>();
        _petTemplate->Entry = PET_ENTRY;

        AddCastTimeSpell();
        PetCastErrorCapture::Start(Owner->GetSession());
    }

    void TearDown() override
    {
        PetCastErrorCapture::Start(nullptr);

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

        if (Possessed)
        {
            Owner->m_Controlled.erase(Possessed);
            Possessed->InterruptNonMeleeSpells(true);
            Possessed->AttackStop();
            Possessed->m_Events.KillAllEvents(true);
            Possessed->GetCombatManager().EndAllCombat();
            GetTestMap()->GetObjectsStore().Remove<Creature>(Possessed->GetGUID());
            Possessed = nullptr;
        }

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

        sSpellMgr->SetSpellInfoForTest(PET_CAST_SPELL_ID, nullptr);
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

    void AddCastTimeSpell()
    {
        SpellInfo* spell = SpellInfoBuilder()
            .WithId(PET_CAST_SPELL_ID)
            .WithSchoolMask(SPELL_SCHOOL_MASK_FIRE)
            .WithEffect(EFFECT_0, SPELL_EFFECT_DUMMY)
            .WithEffectImplicitTargets(EFFECT_0, TARGET_UNIT_TARGET_ENEMY, Targets(0))
            .Build();
        spell->AttributesCu |= SPELL_ATTR0_CU_NEGATIVE;
        spell->AttributesEx2 |= SPELL_ATTR2_IGNORE_LINE_OF_SIGHT;
        spell->CastTimeEntry = &_castTime;
        spell->RangeEntry = &_rangedRange;
        spell->_InitializeExplicitTargetMask();
        sSpellMgr->SetSpellInfoForTest(PET_CAST_SPELL_ID, spell);
    }

    TestCreature* CreatePossessedCreature()
    {
        Possessed = CreateTestCreature(90845, POSSESSED_ENTRY, TEST_FACTION_HOSTILE_TO_MONSTERS);
        Possessed->SetNativeDisplayId(TEST_DISPLAY_ID);
        Possessed->SetDisplayId(TEST_DISPLAY_ID);
        Possessed->SetFloatValue(UNIT_FIELD_COMBATREACH, 1.5f);
        Possessed->SetFloatValue(UNIT_FIELD_BOUNDINGRADIUS, 0.4f);
        Possessed->Relocate(0.0f, 0.0f, 0.0f, 0.0f);
        Possessed->InitCharmInfo();
        Possessed->AIM_Initialize(new NullCreatureAI(Possessed));
        Possessed->SetCharmerGUID(Owner->GetGUID());
        Possessed->AddUnitState(UNIT_STATE_POSSESSED);
        Possessed->m_spells[0] = PET_CAST_SPELL_ID;
        Owner->SetGuidValue(UNIT_FIELD_CHARM, Possessed->GetGUID());
        Owner->m_Controlled.insert(Possessed);
        GetTestMap()->GetObjectsStore().Insert<Creature>(Possessed->GetGUID(), Possessed);
        return Possessed;
    }

    TestErrorCastPet* CreateControlledPet()
    {
        ActivePet = new TestErrorCastPet(Owner);
        ActivePet->ForceInitValues(90846, _petTemplate.get());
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
        ActivePet->m_spells[PET_CAST_SPELL_ID] = { ACT_ENABLED, PETSPELL_UNCHANGED, PETSPELL_NORMAL };
        Owner->SetPetGUID(ActivePet->GetGUID());
        Owner->SetMinionGUID(ActivePet->GetGUID());
        Owner->m_Controlled.insert(ActivePet);
        return ActivePet;
    }

    void SendPetCastSpell(ObjectGuid casterGuid, uint8 castCount, uint32 spellId, ObjectGuid targetGuid)
    {
        WorldPacket packet(CMSG_PET_CAST_SPELL, 8 + 1 + 4 + 1 + 4 + 9);
        packet << casterGuid << castCount << spellId << uint8(0);
        packet << uint32(TARGET_FLAG_UNIT);
        packet << targetGuid.WriteAsPacked();
        Owner->GetSession()->HandlePetCastSpellOpcode(packet);
    }

    void SendPetAction(ObjectGuid petGuid, uint32 spellId, ActiveStates flag, ObjectGuid targetGuid)
    {
        WorldPacket packet(CMSG_PET_ACTION, 8 + 4 + 8);
        packet << petGuid << uint32(MAKE_UNIT_ACTION_BUTTON(spellId, flag)) << targetGuid;
        Owner->GetSession()->HandlePetAction(packet);
    }

    TestPlayer* Owner = nullptr;
    TestCreature* Target = nullptr;
    TestCreature* Possessed = nullptr;
    TestErrorCastPet* ActivePet = nullptr;

private:
    SpellCastTimesEntry _castTime{};
    SpellRangeEntry _rangedRange{};
    std::unique_ptr<CreatureTemplate> _petTemplate;
};
}

// cppcheck-suppress syntaxError
TEST_F(PetCastErrorsTest, PossessedCreatureOutOfRangeAtCastEndSendsPetCastFailed)
{
    TestCreature* possessed = CreatePossessedCreature();

    SendPetCastSpell(possessed->GetGUID(), TEST_CAST_COUNT, PET_CAST_SPELL_ID, Target->GetGUID());
    Spell* current = possessed->GetCurrentSpell(CURRENT_GENERIC_SPELL);
    ASSERT_NE(current, nullptr);

    PetCastErrorCapture::Sent.clear();
    Target->Relocate(50.0f, 0.0f, 0.0f, 0.0f);
    current->update(TEST_CAST_TIME_MS);

    auto const petCastFailed = PetCastErrorCapture::ByOpcode(SMSG_PET_CAST_FAILED);
    ASSERT_EQ(petCastFailed.size(), 1u);
    EXPECT_TRUE(PetCastErrorCapture::ByOpcode(SMSG_CAST_FAILED).empty());

    WorldPacket failPkt(petCastFailed[0]);
    EXPECT_EQ(failPkt.read<uint8>(), TEST_CAST_COUNT);
    EXPECT_EQ(failPkt.read<uint32>(), PET_CAST_SPELL_ID);
    EXPECT_EQ(failPkt.read<uint8>(), uint8(SPELL_FAILED_OUT_OF_RANGE));
}

// cppcheck-suppress syntaxError
TEST_F(PetCastErrorsTest, NormalPetOutOfRangeAtCastEndSendsPetCastFailed)
{
    TestErrorCastPet* pet = CreateControlledPet();

    SendPetAction(pet->GetGUID(), PET_CAST_SPELL_ID, ACT_ENABLED, Target->GetGUID());
    Spell* current = pet->GetCurrentSpell(CURRENT_GENERIC_SPELL);
    ASSERT_NE(current, nullptr);

    PetCastErrorCapture::Sent.clear();
    Target->Relocate(50.0f, 0.0f, 0.0f, 0.0f);
    current->update(TEST_CAST_TIME_MS);

    auto const petCastFailed = PetCastErrorCapture::ByOpcode(SMSG_PET_CAST_FAILED);
    ASSERT_EQ(petCastFailed.size(), 1u);
    EXPECT_TRUE(PetCastErrorCapture::ByOpcode(SMSG_CAST_FAILED).empty());

    WorldPacket failPkt(petCastFailed[0]);
    EXPECT_EQ(failPkt.read<uint8>(), 0u);
    EXPECT_EQ(failPkt.read<uint32>(), PET_CAST_SPELL_ID);
    EXPECT_EQ(failPkt.read<uint8>(), uint8(SPELL_FAILED_OUT_OF_RANGE));
}

// cppcheck-suppress syntaxError
TEST_F(PetCastErrorsTest, InterruptedPossessedCreatureCastSendsPetCastFailed)
{
    TestCreature* possessed = CreatePossessedCreature();

    SendPetCastSpell(possessed->GetGUID(), TEST_CAST_COUNT, PET_CAST_SPELL_ID, Target->GetGUID());
    ASSERT_NE(possessed->GetCurrentSpell(CURRENT_GENERIC_SPELL), nullptr);

    PetCastErrorCapture::Sent.clear();
    possessed->InterruptNonMeleeSpells(false);

    auto const petCastFailed = PetCastErrorCapture::ByOpcode(SMSG_PET_CAST_FAILED);
    ASSERT_EQ(petCastFailed.size(), 1u);
    EXPECT_TRUE(PetCastErrorCapture::ByOpcode(SMSG_CAST_FAILED).empty());

    WorldPacket failPkt(petCastFailed[0]);
    EXPECT_EQ(failPkt.read<uint8>(), TEST_CAST_COUNT);
    EXPECT_EQ(failPkt.read<uint32>(), PET_CAST_SPELL_ID);
    EXPECT_EQ(failPkt.read<uint8>(), uint8(SPELL_FAILED_INTERRUPTED));
}

// cppcheck-suppress syntaxError
TEST_F(PetCastErrorsTest, DelayedOrderOutOfRangeAtCastEndSendsPetCastFailed)
{
    TestErrorCastPet* pet = CreateControlledPet();

    // The pet got the order out of range and casts once the target is in reach
    pet->CastWhenWillAvailable(PET_CAST_SPELL_ID, Target, ObjectGuid::Empty, false);
    pet->Update(100);
    Spell* current = pet->GetCurrentSpell(CURRENT_GENERIC_SPELL);
    ASSERT_NE(current, nullptr);

    PetCastErrorCapture::Sent.clear();
    Target->Relocate(50.0f, 0.0f, 0.0f, 0.0f);
    current->update(TEST_CAST_TIME_MS);

    auto const petCastFailed = PetCastErrorCapture::ByOpcode(SMSG_PET_CAST_FAILED);
    ASSERT_EQ(petCastFailed.size(), 1u);

    WorldPacket failPkt(petCastFailed[0]);
    failPkt.read_skip<uint8>();
    EXPECT_EQ(failPkt.read<uint32>(), PET_CAST_SPELL_ID);
    EXPECT_EQ(failPkt.read<uint8>(), uint8(SPELL_FAILED_OUT_OF_RANGE));
}
