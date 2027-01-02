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
#include "MovementGenerator.h"
#include "Object.h"
#include "ObjectAccessor.h"
#include "Opcodes.h"
#include "Pet.h"
#include "PetPackets.h"
#include "ScriptDefines/ServerScript.h"
#include "SocialMgr.h"
#include "SpellHistory.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "TemporarySummon.h"
#include "WorldPacket.h"
#include "WorldSession.h"
// Last: the fixture opens the testing namespace, whose Optional and Field clash with those of the core headers
#include "IntegrationTestFixture.h"
#include "SpellInfoTestHelper.h"
#include <array>
#include <initializer_list>
#include <memory>
#include <vector>

/**
 * @file CharmBarTest.cpp
 * @brief The bar of a possessed or charmed unit
 *
 * The client drops every pet cooldown it knows on SMSG_PET_SPELLS and takes the cooldowns, the reaction and the command
 * from that packet, so the possess and charm bars have to carry them as the normal pet bar does.
 */

namespace
{
constexpr uint32 COOLDOWN_SPELL_ID = 61684;
constexpr uint32 COOLDOWN_MS = 32000;
constexpr uint32 TEST_AUTOCAST_SPELL_ID = 90721;
constexpr uint32 TEST_NO_AUTOCAST_SPELL_ID = 90722;
constexpr uint32 TEST_POSSESS_SPELL_1 = 90724;
constexpr uint32 TEST_POSSESS_SPELL_2 = 90725;
constexpr uint32 TEST_POSSESS_PASSIVE_SPELL = 90726;
constexpr uint32 TEST_GUARDIAN_ENTRY = 510;
constexpr uint32 TEST_PUPPET_ENTRY = 4277;
constexpr uint32 TEST_PET_ENTRY = 90723;
constexpr uint32 TEST_PET_FAMILY = 1;
constexpr uint32 TEST_SUMMON_DURATION_MS = 32100;
constexpr uint32 TEST_PUPPET_DURATION_MS = 45000;

class CharmBarCapture : public ServerScript
{
public:
    CharmBarCapture() : ServerScript("CharmBarCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* /*session*/, WorldPacket const& packet) override
    {
        if (Capturing && packet.GetOpcode() == SMSG_PET_SPELLS)
            Sent.push_back(packet);
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new CharmBarCapture();
    }

    inline static CharmBarCapture* Instance = nullptr;
    inline static bool Capturing = false;
    inline static std::vector<WorldPacket> Sent;
};

struct BarCooldown
{
    uint32 SpellId = 0;
    uint16 Category = 0;
    uint32 Cooldown = 0;
    uint32 CategoryCooldown = 0;
};

struct Bar
{
    uint64 Guid = 0;
    uint16 Family = 0;
    uint32 Duration = 0;
    uint8 ReactState = 0;
    uint8 CommandState = 0;
    uint16 Flags = 0;
    std::array<uint32, MAX_UNIT_ACTION_BAR_INDEX> ActionBar{};
    std::vector<uint32> Spells;
    std::vector<BarCooldown> Cooldowns;
};

class TestCharmGuardian : public Guardian
{
public:
    TestCharmGuardian(SummonPropertiesEntry const* properties, ObjectGuid owner)
        : Guardian(properties, owner) { }

    void UpdateObjectVisibility(bool /*forced*/ = true, bool /*fromUpdate*/ = false) override { }
    void AddToWorld() override { Object::AddToWorld(); }
    void RemoveFromWorld() override { Object::RemoveFromWorld(); }
    void CleanupsBeforeDelete(bool /*finalCleanup*/ = true) override { }
    using WorldObject::SendMessageToSet;
    void SendMessageToSet(WorldPacket const* /*data*/, bool /*self*/) const override { }

    void ForceInitValues(ObjectGuid::LowType guidLow, uint32 entry, CreatureTemplate const* tmpl)
    {
        Object::_Create(guidLow, entry, HighGuid::Unit);
        m_objectType |= TYPEMASK_UNIT;
        m_objectTypeId = TYPEID_UNIT;
        m_creatureInfo = tmpl;
        SetUInt32Value(OBJECT_FIELD_ENTRY, entry);
        SetMaxHealth(10000);
        SetHealth(10000);
        m_deathState = DeathState::Alive;
    }
};

class TestCharmPuppet : public Puppet
{
public:
    TestCharmPuppet(SummonPropertiesEntry const* properties, ObjectGuid owner)
        : Puppet(properties, owner) { }

    void UpdateObjectVisibility(bool /*forced*/ = true, bool /*fromUpdate*/ = false) override { }
    void AddToWorld() override { Object::AddToWorld(); }
    void RemoveFromWorld() override { Object::RemoveFromWorld(); }
    void CleanupsBeforeDelete(bool /*finalCleanup*/ = true) override { }
    using WorldObject::SendMessageToSet;
    void SendMessageToSet(WorldPacket const* /*data*/, bool /*self*/) const override { }

    void ForceInitValues(ObjectGuid::LowType guidLow, uint32 entry, CreatureTemplate const* tmpl)
    {
        Object::_Create(guidLow, entry, HighGuid::Unit);
        m_objectType |= TYPEMASK_UNIT;
        m_objectTypeId = TYPEID_UNIT;
        m_creatureInfo = tmpl;
        SetUInt32Value(OBJECT_FIELD_ENTRY, entry);
        SetMaxHealth(10000);
        SetHealth(10000);
        m_deathState = DeathState::Alive;
    }
};

class TestCharmPet : public Pet
{
public:
    explicit TestCharmPet(Player* owner) : Pet(owner, HUNTER_PET) { }

    void UpdateObjectVisibility(bool /*forced*/ = true, bool /*fromUpdate*/ = false) override { }
    void AddToWorld() override { Object::AddToWorld(); }
    void RemoveFromWorld() override { Object::RemoveFromWorld(); }
    void CleanupsBeforeDelete(bool /*finalCleanup*/ = true) override { }
    using WorldObject::SendMessageToSet;
    void SendMessageToSet(WorldPacket const* /*data*/, bool /*self*/) const override { }

    void ForceInitValues(ObjectGuid::LowType guidLow, uint32 entry, CreatureTemplate const* tmpl)
    {
        Object::_Create(guidLow, entry, HighGuid::Pet);
        m_objectType |= TYPEMASK_UNIT;
        m_objectTypeId = TYPEID_UNIT;
        m_creatureInfo = tmpl;
        SetUInt32Value(OBJECT_FIELD_ENTRY, entry);
        SetMaxHealth(10000);
        SetHealth(10000);
        m_deathState = DeathState::Alive;
        GetCharmInfo()->SetPetNumber(guidLow, false);
    }
};

class CharmBarTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        if (!sMovementGeneratorRegistry->HasItem(IDLE_MOTION_TYPE))
            (new IdleMovementFactory())->RegisterSelf();

        CharmBarCapture::EnsureRegistered();

        _guardianProps.Id = 1561;
        _guardianProps.Category = SUMMON_CATEGORY_PET;
        _guardianProps.Type = SUMMON_TYPE_PET;

        _puppetProps.Id = 65;
        _puppetProps.Category = SUMMON_CATEGORY_PUPPET;
        _puppetProps.Type = SUMMON_TYPE_NONE;

        Controller = CreateTestPlayer(90711, "Controller");
        Controller->SetSocialForTest(&_social);
        ObjectAccessor::AddObject<Player>(Controller);
        Charm = CreateTestCreature(90712, 90712, TEST_FACTION_HOSTILE_TO_MONSTERS);
        GetTestMap()->GetObjectsStore().Insert<Creature>(Charm->GetGUID(), Charm);
        Charm->InitCharmInfo();

        CharmBarCapture::Sent.clear();
        CharmBarCapture::Capturing = true;
    }

    void TearDown() override
    {
        CharmBarCapture::Capturing = false;
        CharmBarCapture::Sent.clear();

        Charm->AttackStop();
        Charm->CombatStop();
        Controller->SetGuidValue(UNIT_FIELD_CHARM, ObjectGuid::Empty);
        Controller->SetSocialForTest(nullptr);

        for (TestCharmGuardian* guardian : _guardians)
        {
            if (guardian->GetOwnerGUID() == Controller->GetGUID())
                Controller->SetMinion(guardian, false);

            GetTestMap()->GetObjectsStore().Remove<Creature>(guardian->GetGUID());
            if (guardian->IsInWorld())
                guardian->RemoveFromWorld();

            delete guardian;
        }
        _guardians.clear();

        for (TestCharmPuppet* puppet : _puppets)
        {
            GetTestMap()->GetObjectsStore().Remove<Creature>(puppet->GetGUID());
            if (puppet->IsInWorld())
                puppet->RemoveFromWorld();

            delete puppet;
        }
        _puppets.clear();

        if (_pet)
        {
            if (_pet->GetOwnerGUID() == Controller->GetGUID())
                Controller->SetMinion(_pet, false);

            Controller->SetPetGUID(ObjectGuid::Empty);
            Controller->SetMinionGUID(ObjectGuid::Empty);
            GetTestMap()->GetObjectsStore().Remove<Creature>(_pet->GetGUID());
            if (_pet->IsInWorld())
                _pet->RemoveFromWorld();

            delete _pet;
            _pet = nullptr;
        }

        sSpellMgr->SetSpellInfoForTest(TEST_AUTOCAST_SPELL_ID, nullptr);
        sSpellMgr->SetSpellInfoForTest(TEST_NO_AUTOCAST_SPELL_ID, nullptr);
        sSpellMgr->SetSpellInfoForTest(TEST_POSSESS_SPELL_1, nullptr);
        sSpellMgr->SetSpellInfoForTest(TEST_POSSESS_SPELL_2, nullptr);
        sSpellMgr->SetSpellInfoForTest(TEST_POSSESS_PASSIVE_SPELL, nullptr);

        ObjectAccessor::RemoveObject<Player>(Controller);
        GetTestMap()->GetObjectsStore().Remove<Creature>(Charm->GetGUID());
        IntegrationTestFixture::TearDown();
    }

    TestCharmGuardian* SpawnGuardian(ObjectGuid::LowType guidLow, uint32 entry, TempSummonType summonType, uint32 timer)
    {
        auto tmpl = std::make_unique<CreatureTemplate>();
        tmpl->Entry = entry;
        CreatureTemplate const* rawTmpl = tmpl.get();
        _templates.push_back(std::move(tmpl));

        auto* guardian = new TestCharmGuardian(&_guardianProps, Controller->GetGUID());
        guardian->ForceInitValues(guidLow, entry, rawTmpl);
        guardian->SetMap(Controller->GetMap());
        guardian->SetTempSummonType(summonType);
        guardian->SetTimer(timer);
        GetTestMap()->GetObjectsStore().Insert<Creature>(guardian->GetGUID(), guardian);
        guardian->AddToWorld();
        Controller->SetMinion(guardian, true);
        guardian->GetCharmInfo()->InitCharmCreateSpells();
        _guardians.push_back(guardian);
        return guardian;
    }

    TestCharmPuppet* SpawnPuppet(ObjectGuid::LowType guidLow, uint32 entry, TempSummonType summonType, uint32 timer)
    {
        auto tmpl = std::make_unique<CreatureTemplate>();
        tmpl->Entry = entry;
        CreatureTemplate const* rawTmpl = tmpl.get();
        _templates.push_back(std::move(tmpl));

        auto* puppet = new TestCharmPuppet(&_puppetProps, Controller->GetGUID());
        puppet->ForceInitValues(guidLow, entry, rawTmpl);
        puppet->SetMap(Controller->GetMap());
        puppet->SetTempSummonType(summonType);
        puppet->SetTimer(timer);
        puppet->InitCharmInfo();
        GetTestMap()->GetObjectsStore().Insert<Creature>(puppet->GetGUID(), puppet);
        puppet->AddToWorld();
        _puppets.push_back(puppet);
        return puppet;
    }

    TestCharmPet* SpawnPet(ObjectGuid::LowType guidLow, uint32 entry)
    {
        auto tmpl = std::make_unique<CreatureTemplate>();
        tmpl->Entry = entry;
        tmpl->family = TEST_PET_FAMILY;
        CreatureTemplate const* rawTmpl = tmpl.get();
        _templates.push_back(std::move(tmpl));

        _pet = new TestCharmPet(Controller);
        _pet->ForceInitValues(guidLow, entry, rawTmpl);
        _pet->SetMap(Controller->GetMap());
        GetTestMap()->GetObjectsStore().Insert<Creature>(_pet->GetGUID(), _pet);
        _pet->AddToWorld();
        Controller->SetMinion(_pet, true);
        return _pet;
    }

    static Bar ReadBar()
    {
        Bar bar;
        EXPECT_EQ(CharmBarCapture::Sent.size(), 1u);
        if (CharmBarCapture::Sent.size() != 1)
            return bar;

        WorldPacket packet(CharmBarCapture::Sent.front());
        packet >> bar.Guid;
        if (!bar.Guid)
        {
            EXPECT_EQ(packet.rpos(), packet.size());
            return bar;
        }

        packet >> bar.Family;
        packet >> bar.Duration;
        packet >> bar.ReactState >> bar.CommandState >> bar.Flags;
        for (uint32 i = 0; i < MAX_UNIT_ACTION_BAR_INDEX; ++i)
            packet >> bar.ActionBar[i];

        uint8 spells = 0;
        packet >> spells;
        bar.Spells.reserve(spells);
        for (uint8 i = 0; i < spells; ++i)
        {
            uint32 spellData = 0;
            packet >> spellData;
            bar.Spells.push_back(spellData);
        }

        uint8 cooldowns = 0;
        packet >> cooldowns;
        for (uint8 i = 0; i < cooldowns; ++i)
        {
            BarCooldown cooldown;
            packet >> cooldown.SpellId >> cooldown.Category >> cooldown.Cooldown >> cooldown.CategoryCooldown;
            bar.Cooldowns.push_back(cooldown);
        }

        EXPECT_EQ(packet.rpos(), packet.size());
        return bar;
    }

    void ExpectCooldownOnBar(Bar const& bar) const
    {
        EXPECT_EQ(bar.Guid, Charm->GetGUID().GetRawValue());
        ASSERT_EQ(bar.Cooldowns.size(), 1u);
        EXPECT_EQ(bar.Cooldowns[0].SpellId, COOLDOWN_SPELL_ID);
        EXPECT_GT(bar.Cooldowns[0].Cooldown, 0u);
        EXPECT_LE(bar.Cooldowns[0].Cooldown, COOLDOWN_MS);
    }

    TestPlayer* Controller = nullptr;
    TestCreature* Charm = nullptr;

private:
    PlayerSocial _social;
    SummonPropertiesEntry _guardianProps{};
    SummonPropertiesEntry _puppetProps{};
    std::vector<std::unique_ptr<CreatureTemplate>> _templates;
    std::vector<TestCharmGuardian*> _guardians;
    std::vector<TestCharmPuppet*> _puppets;
    TestCharmPet* _pet = nullptr;
};
}

// Eyes of the Beast: the pet's running cooldowns stay on the possess bar
// cppcheck-suppress syntaxError
TEST_F(CharmBarTest, PossessBarCarriesCooldowns)
{
    Controller->SetGuidValue(UNIT_FIELD_CHARM, Charm->GetGUID());
    Charm->GetSpellHistory()->AddCooldown(COOLDOWN_SPELL_ID, 0, Milliseconds(COOLDOWN_MS));

    Controller->PossessSpellInitialize();

    ExpectCooldownOnBar(ReadBar());
}

// Eyes of the Beast: the pet keeps its reaction and command, and the possess bar shows them
// cppcheck-suppress syntaxError
TEST_F(CharmBarTest, PossessBarCarriesModes)
{
    Controller->SetGuidValue(UNIT_FIELD_CHARM, Charm->GetGUID());
    Charm->SetReactState(REACT_DEFENSIVE);
    Charm->GetCharmInfo()->SetCommandState(COMMAND_FOLLOW);

    Controller->PossessSpellInitialize();

    Bar const bar = ReadBar();
    EXPECT_EQ(bar.ReactState, uint8(REACT_DEFENSIVE));
    EXPECT_EQ(bar.CommandState, uint8(COMMAND_FOLLOW));
    EXPECT_EQ(bar.Flags, 0u);
}

// Charmed creatures and guardians such as Feral Spirit
// cppcheck-suppress syntaxError
TEST_F(CharmBarTest, CharmBarCarriesCooldowns)
{
    Controller->SetGuidValue(UNIT_FIELD_CHARM, Charm->GetGUID());
    Charm->GetSpellHistory()->AddCooldown(COOLDOWN_SPELL_ID, 0, Milliseconds(COOLDOWN_MS));

    Controller->CharmSpellInitialize();

    ExpectCooldownOnBar(ReadBar());
}

// A charmed player follows the charmer and keeps the reaction chosen on the bar
// cppcheck-suppress syntaxError
TEST_F(CharmBarTest, CharmedPlayerBarCarriesModes)
{
    TestPlayer* charmed = CreateTestPlayer(90713, "Charmed");
    ObjectAccessor::AddObject<Player>(charmed);
    charmed->InitCharmInfo();
    charmed->GetCharmInfo()->SetPlayerReactState(REACT_DEFENSIVE);
    Controller->SetGuidValue(UNIT_FIELD_CHARM, charmed->GetGUID());

    Controller->CharmSpellInitialize();

    Bar const bar = ReadBar();
    EXPECT_EQ(bar.Guid, charmed->GetGUID().GetRawValue());
    EXPECT_EQ(bar.ReactState, uint8(REACT_DEFENSIVE));
    EXPECT_EQ(bar.CommandState, uint8(COMMAND_FOLLOW));

    ObjectAccessor::RemoveObject<Player>(charmed);
}

// Controllable guardians (Water Elemental, Spirit Wolves, Shadowfiend, ...) must get their bar back on /reload
// cppcheck-suppress syntaxError
TEST_F(CharmBarTest, RequestPetInfoRestoresControllableGuardianBar)
{
    TestCharmGuardian* guardian = SpawnGuardian(90714, TEST_GUARDIAN_ENTRY, TEMPSUMMON_TIMED_DESPAWN,
        TEST_SUMMON_DURATION_MS);

    CharmBarCapture::Sent.clear();
    WorldPacket raw(CMSG_REQUEST_PET_INFO, 0);
    WorldPackets::Pet::RequestPetInfo packet(std::move(raw));
    Controller->GetSession()->HandleRequestPetInfo(packet);

    Bar const bar = ReadBar();
    EXPECT_EQ(bar.Guid, guardian->GetGUID().GetRawValue());
}

// When both a pet and a charm/possess are active, CMSG_REQUEST_PET_INFO follows the charm first
// cppcheck-suppress syntaxError
TEST_F(CharmBarTest, RequestPetInfoPrefersCharmOverPet)
{
    SpawnPet(90715, TEST_PET_ENTRY);
    Charm->AddUnitState(UNIT_STATE_POSSESSED);
    Controller->SetGuidValue(UNIT_FIELD_CHARM, Charm->GetGUID());

    CharmBarCapture::Sent.clear();
    WorldPacket raw(CMSG_REQUEST_PET_INFO, 0);
    WorldPackets::Pet::RequestPetInfo packet(std::move(raw));
    Controller->GetSession()->HandleRequestPetInfo(packet);

    Bar const bar = ReadBar();
    EXPECT_EQ(bar.Guid, Charm->GetGUID().GetRawValue());
    EXPECT_EQ(bar.Family, 0u);
}

// Reconnecting while a charm/possess is active must not send the underlying pet bar first
// cppcheck-suppress syntaxError
TEST_F(CharmBarTest, ReconnectWhileCharmingDoesNotSendPetBar)
{
    SpawnPet(90716, TEST_PET_ENTRY);
    Charm->AddUnitState(UNIT_STATE_POSSESSED);
    Controller->SetGuidValue(UNIT_FIELD_CHARM, Charm->GetGUID());

    CharmBarCapture::Sent.clear();
    Controller->GetSession()->HandlePlayerLoginToCharInWorld(Controller);

    EXPECT_TRUE(CharmBarCapture::Sent.empty());
}

// Non-autocastable guardian/charm spells (such as Freeze or Huddle) must not carry the autocast bit in the spell book
// cppcheck-suppress syntaxError
TEST_F(CharmBarTest, InitCharmCreateSpellsOmitsAutocastFlagForNonAutocastableSpell)
{
    SpellInfo* autoSpell = SpellInfoBuilder().WithId(TEST_AUTOCAST_SPELL_ID).Build();
    SpellInfo* noAutoSpell = SpellInfoBuilder().WithId(TEST_NO_AUTOCAST_SPELL_ID)
        .WithAttributesEx(SPELL_ATTR1_NO_AUTOCAST_AI).Build();
    sSpellMgr->SetSpellInfoForTest(TEST_AUTOCAST_SPELL_ID, autoSpell);
    sSpellMgr->SetSpellInfoForTest(TEST_NO_AUTOCAST_SPELL_ID, noAutoSpell);

    Charm->m_spells[0] = TEST_AUTOCAST_SPELL_ID;
    Charm->m_spells[1] = TEST_NO_AUTOCAST_SPELL_ID;
    Charm->GetCharmInfo()->InitCharmCreateSpells();

    EXPECT_EQ(uint32(Charm->GetCharmInfo()->GetCharmSpell(0)->GetType()), uint32(ACT_ENABLED));
    EXPECT_EQ(uint32(Charm->GetCharmInfo()->GetCharmSpell(1)->GetType()), uint32(ACT_PASSIVE));
    EXPECT_EQ(uint32(Charm->GetCharmInfo()->GetActionBarEntry(ACTION_BAR_INDEX_PET_SPELL_START)->GetType()),
        uint32(ACT_ENABLED));
    EXPECT_EQ(uint32(Charm->GetCharmInfo()->GetActionBarEntry(ACTION_BAR_INDEX_PET_SPELL_START + 1)->GetType()),
        uint32(ACT_PASSIVE));

    Controller->SetGuidValue(UNIT_FIELD_CHARM, Charm->GetGUID());
    CharmBarCapture::Sent.clear();
    Controller->CharmSpellInitialize();

    Bar const bar = ReadBar();
    ASSERT_EQ(bar.Spells.size(), 2u);
    EXPECT_EQ(bar.Spells[0], MAKE_UNIT_ACTION_BUTTON(TEST_AUTOCAST_SPELL_ID, ACT_ENABLED));
    EXPECT_EQ(bar.Spells[1], MAKE_UNIT_ACTION_BUTTON(TEST_NO_AUTOCAST_SPELL_ID, ACT_PASSIVE));
}

// Only a summon with a fixed time has one, the timer of the other types starts again in combat or counts for the corpse
// cppcheck-suppress syntaxError
TEST_F(CharmBarTest, CharmBarCarriesRemainingSummonDuration)
{
    TestCharmGuardian* guardian = SpawnGuardian(90717, TEST_GUARDIAN_ENTRY, TEMPSUMMON_TIMED_DESPAWN,
        TEST_SUMMON_DURATION_MS);

    CharmBarCapture::Sent.clear();
    Controller->CharmSpellInitialize();

    Bar const timedBar = ReadBar();
    EXPECT_EQ(timedBar.Guid, guardian->GetGUID().GetRawValue());
    EXPECT_EQ(timedBar.Duration, TEST_SUMMON_DURATION_MS);

    for (TempSummonType type : { TEMPSUMMON_CORPSE_TIMED_DESPAWN, TEMPSUMMON_TIMED_DESPAWN_OUT_OF_COMBAT })
    {
        guardian->SetTempSummonType(type);
        CharmBarCapture::Sent.clear();
        Controller->CharmSpellInitialize();
        EXPECT_EQ(ReadBar().Duration, 0u);
    }
}

// Timed possessed puppets (such as Eye of Kilrogg) report their remaining summon time
// cppcheck-suppress syntaxError
TEST_F(CharmBarTest, PossessBarCarriesRemainingSummonDuration)
{
    TestCharmPuppet* puppet = SpawnPuppet(90718, TEST_PUPPET_ENTRY, TEMPSUMMON_TIMED_DESPAWN,
        TEST_PUPPET_DURATION_MS);
    Controller->SetGuidValue(UNIT_FIELD_CHARM, puppet->GetGUID());

    CharmBarCapture::Sent.clear();
    Controller->PossessSpellInitialize();

    Bar const bar = ReadBar();
    EXPECT_EQ(bar.Guid, puppet->GetGUID().GetRawValue());
    EXPECT_EQ(bar.Duration, TEST_PUPPET_DURATION_MS);
}

// Possessed creatures pack active spells with slot types 8..15, skip passive spells, and keep Attack on an empty slot 0
// cppcheck-suppress syntaxError
TEST_F(CharmBarTest, PossessCreateSpellsUsesSlotActionTypesAndSkipsPassives)
{
    SpellInfo* activeSpell1 = SpellInfoBuilder().WithId(TEST_POSSESS_SPELL_1).Build();
    SpellInfo* activeSpell2 = SpellInfoBuilder().WithId(TEST_POSSESS_SPELL_2).Build();
    SpellInfo* passiveSpell = SpellInfoBuilder().WithId(TEST_POSSESS_PASSIVE_SPELL)
        .WithAttributes(SPELL_ATTR0_PASSIVE).Build();
    sSpellMgr->SetSpellInfoForTest(TEST_POSSESS_SPELL_1, activeSpell1);
    sSpellMgr->SetSpellInfoForTest(TEST_POSSESS_SPELL_2, activeSpell2);
    sSpellMgr->SetSpellInfoForTest(TEST_POSSESS_PASSIVE_SPELL, passiveSpell);

    Charm->m_spells[0] = 0;
    Charm->m_spells[1] = TEST_POSSESS_SPELL_1;
    Charm->m_spells[2] = TEST_POSSESS_PASSIVE_SPELL;
    Charm->m_spells[3] = TEST_POSSESS_SPELL_2;
    Charm->GetCharmInfo()->InitPossessCreateSpells();

    EXPECT_EQ(Charm->GetCharmInfo()->GetActionBarEntry(0)->GetAction(), uint32(COMMAND_ATTACK));
    EXPECT_EQ(Charm->GetCharmInfo()->GetActionBarEntry(0)->GetType(), ACT_COMMAND);
    EXPECT_EQ(Charm->GetCharmInfo()->GetActionBarEntry(1)->GetAction(), TEST_POSSESS_SPELL_1);
    EXPECT_EQ(uint32(Charm->GetCharmInfo()->GetActionBarEntry(1)->GetType()), 9u);
    EXPECT_TRUE(Charm->GetCharmInfo()->GetActionBarEntry(1)->IsActionBarForSpell());
    EXPECT_EQ(Charm->GetCharmInfo()->GetActionBarEntry(2)->GetAction(), 0u);
    EXPECT_EQ(Charm->GetCharmInfo()->GetActionBarEntry(3)->GetAction(), TEST_POSSESS_SPELL_2);
    EXPECT_EQ(uint32(Charm->GetCharmInfo()->GetActionBarEntry(3)->GetType()), 11u);
    EXPECT_TRUE(Charm->GetCharmInfo()->GetActionBarEntry(3)->IsActionBarForSpell());
    EXPECT_TRUE(Charm->GetCharmInfo()->RemoveSpellFromActionBar(TEST_POSSESS_SPELL_2));
    EXPECT_EQ(Charm->GetCharmInfo()->GetActionBarEntry(3)->GetAction(), 0u);

    Charm->m_spells[0] = TEST_POSSESS_SPELL_1;
    Charm->m_spells[1] = TEST_POSSESS_PASSIVE_SPELL;
    Charm->m_spells[2] = TEST_POSSESS_SPELL_2;
    Charm->m_spells[3] = 0;
    Charm->GetCharmInfo()->InitPossessCreateSpells();

    Controller->SetGuidValue(UNIT_FIELD_CHARM, Charm->GetGUID());
    CharmBarCapture::Sent.clear();
    Controller->PossessSpellInitialize();

    Bar const bar = ReadBar();
    EXPECT_EQ(bar.ActionBar[0], MAKE_UNIT_ACTION_BUTTON(TEST_POSSESS_SPELL_1, 8));
    EXPECT_EQ(UNIT_ACTION_BUTTON_ACTION(bar.ActionBar[1]), 0u);
    EXPECT_EQ(bar.ActionBar[2], MAKE_UNIT_ACTION_BUTTON(TEST_POSSESS_SPELL_2, 10));
}

// Ending a charm or possession restores the active pet bar instead of clearing it
// cppcheck-suppress syntaxError
TEST_F(CharmBarTest, RemoveCharmedByRestoresPetBarWhenPetRemains)
{
    TestCharmPet* pet = SpawnPet(90719, TEST_PET_ENTRY);
    Controller->SetCharm(Charm, true);

    CharmBarCapture::Sent.clear();
    Charm->RemoveCharmedBy(Controller);

    Bar const bar = ReadBar();
    EXPECT_EQ(bar.Guid, pet->GetGUID().GetRawValue());
    EXPECT_EQ(bar.Family, TEST_PET_FAMILY);
}

// Ending a charm or possession restores a controllable guardian bar instead of clearing it
// cppcheck-suppress syntaxError
TEST_F(CharmBarTest, RemoveCharmedByRestoresGuardianBarWhenGuardianRemains)
{
    TestCharmGuardian* guardian = SpawnGuardian(90720, TEST_GUARDIAN_ENTRY, TEMPSUMMON_TIMED_DESPAWN,
        TEST_SUMMON_DURATION_MS);
    Controller->SetCharm(Charm, true);

    CharmBarCapture::Sent.clear();
    Charm->RemoveCharmedBy(Controller);

    Bar const bar = ReadBar();
    EXPECT_EQ(bar.Guid, guardian->GetGUID().GetRawValue());
    EXPECT_EQ(bar.Duration, TEST_SUMMON_DURATION_MS);
}

// A pet that finishes loading during a possession, for example after the dismount, does not replace the possess bar
// cppcheck-suppress syntaxError
TEST_F(CharmBarTest, PetBarIsNotSentWhileAnotherUnitIsCharmed)
{
    TestCharmPet* pet = SpawnPet(90727, TEST_PET_ENTRY);
    Controller->SetGuidValue(UNIT_FIELD_CHARM, Charm->GetGUID());

    CharmBarCapture::Sent.clear();
    Controller->PetSpellInitialize();
    EXPECT_TRUE(CharmBarCapture::Sent.empty());

    Controller->SetGuidValue(UNIT_FIELD_CHARM, ObjectGuid::Empty);
    Controller->PetSpellInitialize();
    EXPECT_EQ(ReadBar().Guid, pet->GetGUID().GetRawValue());
}
