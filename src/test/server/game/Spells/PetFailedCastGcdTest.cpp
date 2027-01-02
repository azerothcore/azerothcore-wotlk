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
#include "CombatManager.h"
#include "Creature.h"
#include "CreatureData.h"
#include "DBCStores.h"
#include "DBCStructure.h"
#include "Define.h"
#include "EventProcessor.h"
#include "GameTime.h"
#include "Map.h"
#include "MovementGenerator.h"
#include "Object.h"
#include "ObjectAccessor.h"
#include "ObjectGuid.h"
#include "ObjectVisibilityContainer.h"
#include "Opcodes.h"
#include "PassiveAI.h"
#include "Pet.h"
#include "PetDefines.h"
#include "Player.h"
#include "ScriptDefines/ServerScript.h"
#include "SharedDefines.h"
#include "Spell.h"
#include "SpellAuraDefines.h"
#include "SpellDefines.h"
#include "SpellHistory.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "Unit.h"
#include "UnitDefines.h"
#include "UpdateFields.h"
#include "VehicleDefines.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include "SpellInfoTestHelper.h"
#include "gtest/gtest.h"
#include <memory>
#include <vector>

namespace
{
constexpr uint32 CAST_TIME_SPELL_ID = 908501;
constexpr uint32 CHANNELED_SPELL_ID = 908502;
constexpr uint32 INSTANT_BUFF_SPELL_ID = 908503;
constexpr uint32 FOLLOWUP_SPELL_ID = 908504;
constexpr uint32 RIDE_VEHICLE_SPELL_ID = 908505;
constexpr uint32 VEHICLE_ENTRY = 90851;
constexpr uint32 PET_ENTRY = 90852;
constexpr uint32 TARGET_ENTRY = 90853;
constexpr uint32 TEST_DISPLAY_ID = 908599;
constexpr uint32 TEST_VEHICLE_ID = 908598;
constexpr uint32 TEST_SEAT_ID = 908597;
constexpr uint32 GCD_CATEGORY = 133;
constexpr uint32 GCD_DURATION_MS = 1500;
constexpr int32 SHORT_CAST_MS = 500;
constexpr uint8 TEST_CAST_COUNT = 7;

class PetGcdErrorCapture : public ServerScript
{
public:
    PetGcdErrorCapture() : ServerScript("PetGcdErrorCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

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
            Instance = new PetGcdErrorCapture();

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

    inline static PetGcdErrorCapture* Instance = nullptr;
    inline static WorldSession const* Session = nullptr;
    inline static std::vector<WorldPacket> Sent;
};

class TestGcdPet : public Pet
{
public:
    explicit TestGcdPet(Player* owner) : Pet(owner, SUMMON_PET) { }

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

class PetFailedCastGcdTest : public IntegrationTestFixture
{
protected:
    static void SetUpTestSuite()
    {
        if (!sCreatureDisplayInfoStore.LookupEntry(TEST_DISPLAY_ID))
        {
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

        if (!sVehicleSeatStore.LookupEntry(TEST_SEAT_ID))
        {
            auto* seat = new VehicleSeatEntry{};
            seat->m_ID = TEST_SEAT_ID;
            seat->m_flags = VEHICLE_SEAT_FLAG_CAN_ENTER_OR_EXIT | VEHICLE_SEAT_FLAG_CAN_CONTROL;
            sVehicleSeatStore.SetEntry(TEST_SEAT_ID, seat);
        }

        if (!sVehicleStore.LookupEntry(TEST_VEHICLE_ID))
        {
            auto* vehicle = new VehicleEntry{};
            vehicle->m_ID = TEST_VEHICLE_ID;
            vehicle->m_seatID[0] = TEST_SEAT_ID;
            sVehicleStore.SetEntry(TEST_VEHICLE_ID, vehicle);
        }
    }

    static void TearDownTestSuite()
    {
        sVehicleStore.SetEntry(TEST_VEHICLE_ID, nullptr);
        sVehicleSeatStore.SetEntry(TEST_SEAT_ID, nullptr);
        sCreatureDisplayInfoStore.SetEntry(TEST_DISPLAY_ID, nullptr);
        sCreatureModelDataStore.SetEntry(TEST_DISPLAY_ID, nullptr);
    }

    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        GameTime::UpdateGameTimers();
        if (!sMovementGeneratorRegistry->HasItem(IDLE_MOTION_TYPE))
            (new IdleMovementFactory())->RegisterSelf();

        _shortCastTime.ID = CAST_TIME_SPELL_ID;
        _shortCastTime.CastTime = SHORT_CAST_MS;
        _shortCastTime.MinCastTime = SHORT_CAST_MS;

        _rangedRange.ID = 4;
        _rangedRange.RangeMax[0] = _rangedRange.RangeMax[1] = 30.0f;

        _channelDuration.ID = CHANNELED_SPELL_ID;
        _channelDuration.Duration[0] = _channelDuration.Duration[2] = 3000;

        _buffDuration.ID = INSTANT_BUFF_SPELL_ID;
        _buffDuration.Duration[0] = _buffDuration.Duration[2] = 60000;

        _rideDuration.ID = RIDE_VEHICLE_SPELL_ID;
        _rideDuration.Duration[0] = _rideDuration.Duration[1] = _rideDuration.Duration[2] = -1;

        BuildSpells();

        Owner = CreateTestPlayer(90850, "PetGcdOwner");
        Owner->SetLevel(80);
        Owner->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
        Owner->SetMaxHealth(10000);
        Owner->SetHealth(10000);
        Owner->SetNativeDisplayId(TEST_DISPLAY_ID);
        Owner->SetDisplayId(TEST_DISPLAY_ID);
        Owner->SetUnitFlag(UNIT_FLAG_PLAYER_CONTROLLED);
        Owner->Relocate(0.0f, 0.0f, 0.0f, 0.0f);
        ObjectAccessor::AddObject<Player>(Owner);

        Target = CreateTestCreature(90859, TARGET_ENTRY, TEST_FACTION_HOSTILE_TO_ALL);
        Target->SetNativeDisplayId(TEST_DISPLAY_ID);
        Target->SetDisplayId(TEST_DISPLAY_ID);
        Target->SetMaxHealth(10000);
        Target->SetHealth(10000);
        Target->SetFloatValue(UNIT_FIELD_COMBATREACH, 1.5f);
        Target->SetFloatValue(UNIT_FIELD_BOUNDINGRADIUS, 0.4f);
        Target->Relocate(5.0f, 0.0f, 0.0f, 0.0f);
        GetTestMap()->GetObjectsStore().Insert<Creature>(Target->GetGUID(), Target);

        _petTemplate = std::make_unique<CreatureTemplate>();
        _petTemplate->Entry = PET_ENTRY;

        PetGcdErrorCapture::Start(Owner->GetSession());
    }

    void TearDown() override
    {
        PetGcdErrorCapture::Start(nullptr);

        if (ActivePet)
        {
            Owner->m_Controlled.erase(ActivePet);
            ActivePet->InterruptNonMeleeSpells(true);
            ActivePet->AttackStop();
            ActivePet->m_Events.KillAllEvents(true);
            ActivePet->GetCombatManager().EndAllCombat();
            ActivePet->GetObjectVisibilityContainer().CleanVisibilityReferences();
            GetTestMap()->GetObjectsStore().Remove<Creature>(ActivePet->GetGUID());
            ActivePet->RemoveFromWorld();
            delete ActivePet;
            ActivePet = nullptr;
        }

        if (VehicleUnit)
        {
            if (Owner->GetVehicle())
                Owner->_ExitVehicle();

            Owner->SetMover(Owner);
            Owner->m_Controlled.erase(VehicleUnit);
            VehicleUnit->InterruptNonMeleeSpells(true);
            VehicleUnit->AttackStop();
            VehicleUnit->m_Events.KillAllEvents(true);
            VehicleUnit->GetCombatManager().EndAllCombat();
            if (VehicleUnit->GetVehicleKit())
                VehicleUnit->RemoveVehicleKit();

            VehicleUnit->GetObjectVisibilityContainer().CleanVisibilityReferences();
            GetTestMap()->GetObjectsStore().Remove<Creature>(VehicleUnit->GetGUID());
            VehicleUnit = nullptr;
        }

        if (Target)
        {
            Target->InterruptNonMeleeSpells(true);
            Target->AttackStop();
            Target->m_Events.KillAllEvents(true);
            Target->GetCombatManager().EndAllCombat();
            Target->GetObjectVisibilityContainer().CleanVisibilityReferences();
            GetTestMap()->GetObjectsStore().Remove<Creature>(Target->GetGUID());
        }

        Owner->GetCombatManager().EndAllCombat();
        Owner->m_Controlled.clear();
        Owner->SetPetGUID(ObjectGuid::Empty);
        Owner->SetGuidValue(UNIT_FIELD_CHARM, ObjectGuid::Empty);
        Owner->SetGuidValue(UNIT_FIELD_SUMMON, ObjectGuid::Empty);
        Owner->GetObjectVisibilityContainer().CleanVisibilityReferences();
        ObjectAccessor::RemoveObject<Player>(Owner);

        sSpellMgr->SetSpellInfoForTest(CAST_TIME_SPELL_ID, nullptr);
        sSpellMgr->SetSpellInfoForTest(CHANNELED_SPELL_ID, nullptr);
        sSpellMgr->SetSpellInfoForTest(INSTANT_BUFF_SPELL_ID, nullptr);
        sSpellMgr->SetSpellInfoForTest(FOLLOWUP_SPELL_ID, nullptr);
        IntegrationTestFixture::TearDown();
    }

    void BuildSpells()
    {
        CastTimeSpell = SpellInfoBuilder()
            .WithId(CAST_TIME_SPELL_ID)
            .WithSchoolMask(SPELL_SCHOOL_MASK_FIRE)
            .WithEffect(EFFECT_0, SPELL_EFFECT_DUMMY)
            .WithEffectImplicitTargets(EFFECT_0, TARGET_UNIT_TARGET_ENEMY, Targets(0))
            .Build();
        CastTimeSpell->AttributesCu |= SPELL_ATTR0_CU_NEGATIVE;
        CastTimeSpell->AttributesEx2 |= SPELL_ATTR2_IGNORE_LINE_OF_SIGHT;
        CastTimeSpell->CastTimeEntry = &_shortCastTime;
        CastTimeSpell->RangeEntry = &_rangedRange;
        CastTimeSpell->StartRecoveryCategory = GCD_CATEGORY;
        CastTimeSpell->StartRecoveryTime = GCD_DURATION_MS;
        CastTimeSpell->_InitializeExplicitTargetMask();
        sSpellMgr->SetSpellInfoForTest(CAST_TIME_SPELL_ID, CastTimeSpell);

        ChanneledSpell = SpellInfoBuilder()
            .WithId(CHANNELED_SPELL_ID)
            .WithSchoolMask(SPELL_SCHOOL_MASK_SHADOW)
            .WithAttributesEx(SPELL_ATTR1_IS_CHANNELED)
            .WithEffect(EFFECT_0, SPELL_EFFECT_DUMMY)
            .WithEffectImplicitTargets(EFFECT_0, TARGET_UNIT_TARGET_ENEMY, Targets(0))
            .Build();
        ChanneledSpell->AttributesCu |= SPELL_ATTR0_CU_NEGATIVE;
        ChanneledSpell->AttributesEx2 |= SPELL_ATTR2_IGNORE_LINE_OF_SIGHT;
        ChanneledSpell->DurationEntry = &_channelDuration;
        ChanneledSpell->RangeEntry = &_rangedRange;
        ChanneledSpell->StartRecoveryCategory = GCD_CATEGORY;
        ChanneledSpell->StartRecoveryTime = GCD_DURATION_MS;
        ChanneledSpell->_InitializeExplicitTargetMask();
        sSpellMgr->SetSpellInfoForTest(CHANNELED_SPELL_ID, ChanneledSpell);

        InstantBuffSpell = SpellInfoBuilder()
            .WithId(INSTANT_BUFF_SPELL_ID)
            .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_MOD_STAT)
            .WithEffectImplicitTargets(EFFECT_0, TARGET_UNIT_TARGET_ALLY, Targets(0))
            .WithEffectBasePoints(EFFECT_0, 10)
            .Build();
        InstantBuffSpell->AttributesEx2 |= SPELL_ATTR2_IGNORE_LINE_OF_SIGHT;
        InstantBuffSpell->SpellLevel = 20;
        InstantBuffSpell->DurationEntry = &_buffDuration;
        InstantBuffSpell->RangeEntry = &_rangedRange;
        InstantBuffSpell->StartRecoveryCategory = GCD_CATEGORY;
        InstantBuffSpell->StartRecoveryTime = GCD_DURATION_MS;
        InstantBuffSpell->_InitializeExplicitTargetMask();
        sSpellMgr->SetSpellInfoForTest(INSTANT_BUFF_SPELL_ID, InstantBuffSpell);

        FollowupSpell = SpellInfoBuilder()
            .WithId(FOLLOWUP_SPELL_ID)
            .WithEffect(EFFECT_0, SPELL_EFFECT_DUMMY)
            .WithEffectImplicitTargets(EFFECT_0, TARGET_UNIT_CASTER, Targets(0))
            .Build();
        FollowupSpell->RangeEntry = &_rangedRange;
        FollowupSpell->StartRecoveryCategory = GCD_CATEGORY;
        FollowupSpell->StartRecoveryTime = GCD_DURATION_MS;
        FollowupSpell->_InitializeExplicitTargetMask();
        sSpellMgr->SetSpellInfoForTest(FOLLOWUP_SPELL_ID, FollowupSpell);

        _rideVehicleInfo = SpellInfoBuilder()
            .WithId(RIDE_VEHICLE_SPELL_ID)
            .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_CONTROL_VEHICLE)
            .WithEffectBasePoints(EFFECT_0, 0)
            .WithEffectDieSides(EFFECT_0, 1)
            .BuildUnique();
        _rideVehicleInfo->DurationEntry = &_rideDuration;
    }

    TestCreature* BoardControlledVehicle()
    {
        VehicleUnit = CreateTestCreature(90855, VEHICLE_ENTRY, TEST_FACTION_HOSTILE_TO_MONSTERS);
        VehicleUnit->SetNativeDisplayId(TEST_DISPLAY_ID);
        VehicleUnit->SetDisplayId(TEST_DISPLAY_ID);
        VehicleUnit->SetFloatValue(UNIT_FIELD_COMBATREACH, 1.5f);
        VehicleUnit->SetFloatValue(UNIT_FIELD_BOUNDINGRADIUS, 0.4f);
        VehicleUnit->Relocate(0.0f, 0.0f, 0.0f, 0.0f);
        VehicleUnit->AIM_Initialize(new NullCreatureAI(VehicleUnit));
        VehicleUnit->m_spells[0] = CAST_TIME_SPELL_ID;
        VehicleUnit->m_spells[1] = CHANNELED_SPELL_ID;
        VehicleUnit->m_spells[2] = FOLLOWUP_SPELL_ID;
        GetTestMap()->GetObjectsStore().Insert<Creature>(VehicleUnit->GetGUID(), VehicleUnit);

        EXPECT_TRUE(VehicleUnit->CreateVehicleKit(TEST_VEHICLE_ID, VEHICLE_ENTRY));
        EXPECT_NE(Owner->AddAura(_rideVehicleInfo.get(), 0x1, VehicleUnit), nullptr);
        EXPECT_EQ(Owner->GetVehicleBase(), VehicleUnit);
        EXPECT_NE(VehicleUnit->GetCharmInfo(), nullptr);
        return VehicleUnit;
    }

    TestGcdPet* CreateControlledPet()
    {
        ActivePet = new TestGcdPet(Owner);
        ActivePet->ForceInitValues(90856, _petTemplate.get());
        ActivePet->SetNativeDisplayId(TEST_DISPLAY_ID);
        ActivePet->SetDisplayId(TEST_DISPLAY_ID);
        ActivePet->SetMap(GetTestMap());
        ActivePet->Relocate(0.0f, 0.0f, 0.0f, 0.0f);
        GetTestMap()->GetObjectsStore().Insert<Creature>(ActivePet->GetGUID(), ActivePet);
        ActivePet->AddToWorld();
        ActivePet->AIM_Initialize(new NullCreatureAI(ActivePet));
        ActivePet->SetOwnerGUID(Owner->GetGUID());
        ActivePet->m_ControlledByPlayer = true;
        ActivePet->SetUnitFlag(UNIT_FLAG_PLAYER_CONTROLLED);
        ActivePet->SetReactState(REACT_DEFENSIVE);
        ActivePet->GetCharmInfo()->SetCommandState(COMMAND_FOLLOW);
        ActivePet->m_spells[CAST_TIME_SPELL_ID] = { ACT_ENABLED, PETSPELL_UNCHANGED, PETSPELL_NORMAL };
        ActivePet->m_spells[INSTANT_BUFF_SPELL_ID] = { ACT_ENABLED, PETSPELL_UNCHANGED, PETSPELL_NORMAL };
        ActivePet->m_spells[FOLLOWUP_SPELL_ID] = { ACT_ENABLED, PETSPELL_UNCHANGED, PETSPELL_NORMAL };
        Owner->SetPetGUID(ActivePet->GetGUID());
        Owner->SetMinionGUID(ActivePet->GetGUID());
        Owner->m_Controlled.insert(ActivePet);
        return ActivePet;
    }

    void SendPetCastSpell(ObjectGuid casterGuid, uint8 castCount, uint32 spellId, ObjectGuid targetGuid)
    {
        WorldPacket packet(CMSG_PET_CAST_SPELL, 8 + 1 + 4 + 1 + 4 + 9);
        packet << casterGuid << castCount << spellId << uint8(0);
        if (targetGuid)
        {
            packet << uint32(TARGET_FLAG_UNIT);
            packet << targetGuid.WriteAsPacked();
        }
        else
            packet << uint32(TARGET_FLAG_NONE);

        Owner->GetSession()->HandlePetCastSpellOpcode(packet);
    }

    void SendPetAction(ObjectGuid petGuid, uint32 spellId, ActiveStates flag, ObjectGuid targetGuid)
    {
        WorldPacket packet(CMSG_PET_ACTION, 8 + 4 + 8);
        packet << petGuid << uint32(MAKE_UNIT_ACTION_BUTTON(spellId, flag)) << targetGuid;
        Owner->GetSession()->HandlePetAction(packet);
    }

    SpellInfo* CastTimeSpell = nullptr;
    SpellInfo* ChanneledSpell = nullptr;
    SpellInfo* InstantBuffSpell = nullptr;
    SpellInfo* FollowupSpell = nullptr;
    TestPlayer* Owner = nullptr;
    TestCreature* Target = nullptr;
    TestCreature* VehicleUnit = nullptr;
    TestGcdPet* ActivePet = nullptr;

private:
    SpellCastTimesEntry _shortCastTime{};
    SpellRangeEntry _rangedRange{};
    SpellDurationEntry _channelDuration{};
    SpellDurationEntry _buffDuration{};
    SpellDurationEntry _rideDuration{};
    std::unique_ptr<SpellInfo> _rideVehicleInfo;
    std::unique_ptr<CreatureTemplate> _petTemplate;
};
} // namespace

// cppcheck-suppress syntaxError
TEST_F(PetFailedCastGcdTest, VehicleCastTimeFailureDropsGlobalCooldown)
{
    TestCreature* vehicle = BoardControlledVehicle();

    SendPetCastSpell(vehicle->GetGUID(), TEST_CAST_COUNT, CAST_TIME_SPELL_ID, Target->GetGUID());
    Spell* current = vehicle->GetCurrentSpell(CURRENT_GENERIC_SPELL);
    ASSERT_NE(current, nullptr);
    ASSERT_TRUE(vehicle->GetSpellHistory()->HasGlobalCooldown(FollowupSpell));

    PetGcdErrorCapture::Sent.clear();
    Target->Relocate(50.0f, 0.0f, 0.0f, 0.0f);
    current->update(SHORT_CAST_MS);

    EXPECT_EQ(current->getState(), SPELL_STATE_FINISHED);
    auto const failed = PetGcdErrorCapture::ByOpcode(SMSG_PET_CAST_FAILED);
    ASSERT_EQ(failed.size(), 1u);
    EXPECT_FALSE(vehicle->GetSpellHistory()->HasGlobalCooldown(FollowupSpell));

    PetGcdErrorCapture::Sent.clear();
    SendPetCastSpell(vehicle->GetGUID(), TEST_CAST_COUNT + 1, FOLLOWUP_SPELL_ID, ObjectGuid::Empty);
    EXPECT_TRUE(PetGcdErrorCapture::ByOpcode(SMSG_PET_CAST_FAILED).empty());
    EXPECT_TRUE(vehicle->GetSpellHistory()->HasGlobalCooldown(FollowupSpell));

    // A cast that does not report errors to the controller keeps its global cooldown on failure
    vehicle->GetSpellHistory()->CancelGlobalCooldown(FollowupSpell);
    Target->Relocate(5.0f, 0.0f, 0.0f, 0.0f);
    SpellCastTargets targets;
    targets.SetUnitTarget(Target);

    auto* silentCast = new Spell(vehicle, CastTimeSpell, TRIGGERED_DONT_REPORT_CAST_ERROR);
    silentCast->SetFromController();
    ASSERT_EQ(silentCast->prepare(&targets), SPELL_CAST_OK);
    ASSERT_TRUE(vehicle->GetSpellHistory()->HasGlobalCooldown(FollowupSpell));

    PetGcdErrorCapture::Sent.clear();
    Target->Relocate(50.0f, 0.0f, 0.0f, 0.0f);
    silentCast->update(SHORT_CAST_MS);

    EXPECT_TRUE(PetGcdErrorCapture::ByOpcode(SMSG_PET_CAST_FAILED).empty());
    EXPECT_TRUE(vehicle->GetSpellHistory()->HasGlobalCooldown(FollowupSpell));
}

// A spell without a start cooldown gets a minimum one
// cppcheck-suppress syntaxError
TEST_F(PetFailedCastGcdTest, VehicleCastTimeFailureDropsMinimumGlobalCooldown)
{
    CastTimeSpell->StartRecoveryCategory = 0;
    CastTimeSpell->StartRecoveryTime = 0;
    TestCreature* vehicle = BoardControlledVehicle();

    SendPetCastSpell(vehicle->GetGUID(), TEST_CAST_COUNT, CAST_TIME_SPELL_ID, Target->GetGUID());
    Spell* current = vehicle->GetCurrentSpell(CURRENT_GENERIC_SPELL);
    ASSERT_NE(current, nullptr);
    ASSERT_TRUE(vehicle->GetSpellHistory()->HasGlobalCooldown(CastTimeSpell));

    PetGcdErrorCapture::Sent.clear();
    Target->Relocate(50.0f, 0.0f, 0.0f, 0.0f);
    current->update(SHORT_CAST_MS);

    ASSERT_EQ(PetGcdErrorCapture::ByOpcode(SMSG_PET_CAST_FAILED).size(), 1u);
    EXPECT_FALSE(vehicle->GetSpellHistory()->HasGlobalCooldown(CastTimeSpell));
}

// cppcheck-suppress syntaxError
TEST_F(PetFailedCastGcdTest, VehicleInterruptedCastDropsMinimumGlobalCooldown)
{
    CastTimeSpell->StartRecoveryCategory = 0;
    CastTimeSpell->StartRecoveryTime = 0;
    TestCreature* vehicle = BoardControlledVehicle();

    SendPetCastSpell(vehicle->GetGUID(), TEST_CAST_COUNT, CAST_TIME_SPELL_ID, Target->GetGUID());
    ASSERT_NE(vehicle->GetCurrentSpell(CURRENT_GENERIC_SPELL), nullptr);
    ASSERT_TRUE(vehicle->GetSpellHistory()->HasGlobalCooldown(CastTimeSpell));

    PetGcdErrorCapture::Sent.clear();
    vehicle->InterruptNonMeleeSpells(false);

    ASSERT_EQ(PetGcdErrorCapture::ByOpcode(SMSG_PET_CAST_FAILED).size(), 1u);
    EXPECT_FALSE(vehicle->GetSpellHistory()->HasGlobalCooldown(CastTimeSpell));

    PetGcdErrorCapture::Sent.clear();
    SendPetCastSpell(vehicle->GetGUID(), TEST_CAST_COUNT + 1, CAST_TIME_SPELL_ID, Target->GetGUID());
    EXPECT_TRUE(PetGcdErrorCapture::ByOpcode(SMSG_PET_CAST_FAILED).empty());
    EXPECT_NE(vehicle->GetCurrentSpell(CURRENT_GENERIC_SPELL), nullptr);
    EXPECT_TRUE(vehicle->GetSpellHistory()->HasGlobalCooldown(CastTimeSpell));
}

// cppcheck-suppress syntaxError
TEST_F(PetFailedCastGcdTest, VehicleChanneledFailureDropsGlobalCooldown)
{
    TestCreature* vehicle = BoardControlledVehicle();

    SendPetCastSpell(vehicle->GetGUID(), TEST_CAST_COUNT, CHANNELED_SPELL_ID, Target->GetGUID());
    Spell* current = vehicle->GetCurrentSpell(CURRENT_CHANNELED_SPELL);
    ASSERT_NE(current, nullptr);
    ASSERT_TRUE(vehicle->GetSpellHistory()->HasGlobalCooldown(FollowupSpell));

    // Target dies before the 0 ms channeled spell selects its targets on the next update
    PetGcdErrorCapture::Sent.clear();
    Target->setDeathState(DeathState::JustDied);
    current->update(1);

    EXPECT_EQ(current->getState(), SPELL_STATE_FINISHED);
    auto const failed = PetGcdErrorCapture::ByOpcode(SMSG_PET_CAST_FAILED);
    ASSERT_EQ(failed.size(), 1u);
    EXPECT_FALSE(vehicle->GetSpellHistory()->HasGlobalCooldown(FollowupSpell));

    PetGcdErrorCapture::Sent.clear();
    SendPetCastSpell(vehicle->GetGUID(), TEST_CAST_COUNT + 1, FOLLOWUP_SPELL_ID, ObjectGuid::Empty);
    EXPECT_TRUE(PetGcdErrorCapture::ByOpcode(SMSG_PET_CAST_FAILED).empty());
    EXPECT_TRUE(vehicle->GetSpellHistory()->HasGlobalCooldown(FollowupSpell));
}

// cppcheck-suppress syntaxError
TEST_F(PetFailedCastGcdTest, PetCastTimeFailureDropsGlobalCooldownAndAiCastKeepsIt)
{
    TestGcdPet* pet = CreateControlledPet();

    SendPetAction(pet->GetGUID(), CAST_TIME_SPELL_ID, ACT_ENABLED, Target->GetGUID());
    Spell* current = pet->GetCurrentSpell(CURRENT_GENERIC_SPELL);
    ASSERT_NE(current, nullptr);
    ASSERT_TRUE(pet->GetSpellHistory()->HasGlobalCooldown(FollowupSpell));

    PetGcdErrorCapture::Sent.clear();
    Target->Relocate(50.0f, 0.0f, 0.0f, 0.0f);
    current->update(SHORT_CAST_MS);

    EXPECT_EQ(current->getState(), SPELL_STATE_FINISHED);
    auto const failed = PetGcdErrorCapture::ByOpcode(SMSG_PET_CAST_FAILED);
    ASSERT_EQ(failed.size(), 1u);
    EXPECT_FALSE(pet->GetSpellHistory()->HasGlobalCooldown(FollowupSpell));

    PetGcdErrorCapture::Sent.clear();
    SendPetAction(pet->GetGUID(), FOLLOWUP_SPELL_ID, ACT_ENABLED, ObjectGuid::Empty);
    EXPECT_TRUE(PetGcdErrorCapture::ByOpcode(SMSG_PET_CAST_FAILED).empty());
    EXPECT_TRUE(pet->GetSpellHistory()->HasGlobalCooldown(FollowupSpell));

    // AI-initiated casts never set _fromController and keep their global cooldown so PetAI does not retry every tick
    pet->GetSpellHistory()->CancelGlobalCooldown(FollowupSpell);
    Target->Relocate(5.0f, 0.0f, 0.0f, 0.0f);
    SpellCastTargets targets;
    targets.SetUnitTarget(Target);

    auto* aiCast = new Spell(pet, CastTimeSpell, TRIGGERED_NONE);
    ASSERT_EQ(aiCast->prepare(&targets), SPELL_CAST_OK);
    ASSERT_TRUE(pet->GetSpellHistory()->HasGlobalCooldown(FollowupSpell));

    PetGcdErrorCapture::Sent.clear();
    Target->Relocate(50.0f, 0.0f, 0.0f, 0.0f);
    aiCast->update(SHORT_CAST_MS);

    EXPECT_EQ(aiCast->getState(), SPELL_STATE_FINISHED);
    EXPECT_TRUE(PetGcdErrorCapture::ByOpcode(SMSG_PET_CAST_FAILED).empty());
    EXPECT_TRUE(pet->GetSpellHistory()->HasGlobalCooldown(FollowupSpell));
}

// cppcheck-suppress syntaxError
TEST_F(PetFailedCastGcdTest, PetInstantFailureDropsGlobalCooldown)
{
    TestGcdPet* pet = CreateControlledPet();
    Owner->SetLevel(1);

    // Owner is level 1 for a level 20 buff: target selection fails with SPELL_FAILED_LOWLEVEL during direct cast
    PetGcdErrorCapture::Sent.clear();
    SendPetAction(pet->GetGUID(), INSTANT_BUFF_SPELL_ID, ACT_ENABLED, Owner->GetGUID());

    EXPECT_FALSE(Owner->HasAura(INSTANT_BUFF_SPELL_ID));
    auto const failed = PetGcdErrorCapture::ByOpcode(SMSG_PET_CAST_FAILED);
    ASSERT_EQ(failed.size(), 1u);
    EXPECT_FALSE(pet->GetSpellHistory()->HasGlobalCooldown(FollowupSpell));

    PetGcdErrorCapture::Sent.clear();
    SendPetAction(pet->GetGUID(), FOLLOWUP_SPELL_ID, ACT_ENABLED, ObjectGuid::Empty);
    EXPECT_TRUE(PetGcdErrorCapture::ByOpcode(SMSG_PET_CAST_FAILED).empty());
    EXPECT_TRUE(pet->GetSpellHistory()->HasGlobalCooldown(FollowupSpell));
}
