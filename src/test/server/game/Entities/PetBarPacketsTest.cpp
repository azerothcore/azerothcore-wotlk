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
#include "DBCStores.h"
#include "MovementGenerator.h"
#include "ObjectAccessor.h"
#include "Opcodes.h"
#include "Pet.h"
#include "PetPackets.h"
#include "ScriptDefines/ServerScript.h"
#include "Spell.h"
#include "SpellInfo.h"
#include "SpellInfoTestHelper.h"
#include "TemporarySummon.h"
#include "WorldPacket.h"
#include "WorldSession.h"
// Last: the fixture opens the testing namespace, whose Optional and Field clash with those of the core headers
#include "IntegrationTestFixture.h"
#include <algorithm>
#include <memory>
#include <vector>

/**
 * @file PetBarPacketsTest.cpp
 * @brief SMSG_PET_GUIDS, SMSG_PET_MODE for server-side command changes and SMSG_PET_RENAMEABLE
 */

namespace
{
constexpr uint32 TEST_WOLF_ENTRY = 29264;
constexpr uint32 TEST_TOTEM_ENTRY = 3527;
constexpr uint32 TEST_ELEMENTAL_ENTRY = 510;
constexpr uint32 TEST_PET_ENTRY = 90731;
constexpr uint32 TEST_SPELL_ID = 90732;
constexpr uint32 TEST_DISPLAY_ID = 90733;

struct CapturedPetMode
{
    uint64 Guid = 0;
    uint8 ReactState = 0;
    uint8 CommandState = 0;
    uint16 Flags = 0;
};

class PetBarPacketCapture : public ServerScript
{
public:
    PetBarPacketCapture() : ServerScript("PetBarPacketCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* /*session*/, WorldPacket const& packet) override
    {
        if (!Capturing)
            return;

        if (packet.GetOpcode() == SMSG_PET_GUIDS || packet.GetOpcode() == SMSG_PET_SPELLS)
            BarOpcodes.push_back(packet.GetOpcode());

        if (packet.GetOpcode() == SMSG_PET_GUIDS)
        {
            WorldPacket copy(packet);
            uint32 count = 0;
            copy >> count;

            std::vector<uint64> guids;
            guids.reserve(count);
            for (uint32 i = 0; i < count; ++i)
            {
                uint64 rawGuid = 0;
                copy >> rawGuid;
                guids.push_back(rawGuid);
            }

            EXPECT_EQ(copy.rpos(), copy.size());
            PetGUIDs.push_back(std::move(guids));
        }
        else if (packet.GetOpcode() == SMSG_PET_MODE)
        {
            WorldPacket copy(packet);
            CapturedPetMode mode;
            copy >> mode.Guid >> mode.ReactState >> mode.CommandState >> mode.Flags;
            EXPECT_EQ(copy.rpos(), copy.size());
            PetModes.push_back(mode);
        }
        else if (packet.GetOpcode() == SMSG_PET_SPELLS)
        {
            WorldPacket copy(packet);
            uint64 guid = 0;
            copy >> guid;
            PetSpellGuids.push_back(guid);
        }
        else if (packet.GetOpcode() == SMSG_PET_RENAMEABLE)
        {
            EXPECT_TRUE(packet.empty());
            ++RenameWindows;
        }
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new PetBarPacketCapture();
    }

    static void Clear()
    {
        PetGUIDs.clear();
        PetModes.clear();
        PetSpellGuids.clear();
        BarOpcodes.clear();
        RenameWindows = 0;
    }

    inline static PetBarPacketCapture* Instance = nullptr;
    inline static bool Capturing = false;
    inline static std::vector<std::vector<uint64>> PetGUIDs;
    inline static std::vector<CapturedPetMode> PetModes;
    inline static std::vector<uint64> PetSpellGuids;
    inline static std::vector<uint16> BarOpcodes;
    inline static uint32 RenameWindows = 0;
};

class TestGuardian : public Guardian
{
public:
    TestGuardian(SummonPropertiesEntry const* properties, ObjectGuid owner)
        : Guardian(properties, owner) { }

    void UpdateObjectVisibility(bool /*forced*/ = true, bool /*fromUpdate*/ = false) override { }
    void AddToWorld() override { Object::AddToWorld(); }
    void RemoveFromWorld() override { Object::RemoveFromWorld(); }
    void CleanupsBeforeDelete(bool /*finalCleanup*/ = true) override { }
    using WorldObject::SendMessageToSet;
    void SendMessageToSet(WorldPacket const* /*data*/, bool /*self*/) const override { }

    using Unit::UpdatePosition;
    bool UpdatePosition(float x, float y, float z, float ang, bool /*teleport*/ = false) override
    {
        Relocate(x, y, z, ang);
        return true;
    }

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

class TestHunterPet : public Pet
{
public:
    explicit TestHunterPet(Player* owner) : Pet(owner, HUNTER_PET) { }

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

class PetBarPacketsTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        PetBarPacketCapture::EnsureRegistered();
        EnsureDisplayInfo();
        if (!sMovementGeneratorRegistry->HasItem(IDLE_MOTION_TYPE))
            (new IdleMovementFactory())->RegisterSelf();

        _controllableProps.Id = 1161;
        _controllableProps.Category = SUMMON_CATEGORY_PET;
        _controllableProps.Type = SUMMON_TYPE_PET;

        _nonControllableProps.Id = 121;
        _nonControllableProps.Category = SUMMON_CATEGORY_ALLY;
        _nonControllableProps.Type = SUMMON_TYPE_GUARDIAN;

        Owner = CreateTestPlayer(90730, "PetBarOwner");
        Owner->SetNativeDisplayId(TEST_DISPLAY_ID);
        Owner->SetDisplayId(TEST_DISPLAY_ID);
        Owner->Relocate(0.0f, 0.0f, 0.0f, 0.0f);
        ObjectAccessor::AddObject<Player>(Owner);

        PetBarPacketCapture::Clear();
        PetBarPacketCapture::Capturing = true;
    }

    void TearDown() override
    {
        PetBarPacketCapture::Capturing = false;
        PetBarPacketCapture::Clear();

        for (TestGuardian* guardian : _guardians)
        {
            if (guardian->GetOwnerGUID() == Owner->GetGUID())
                Owner->SetMinion(guardian, false);

            Owner->GetMap()->GetObjectsStore().Remove<Creature>(guardian->GetGUID());
            if (guardian->IsInWorld())
                guardian->RemoveFromWorld();

            delete guardian;
        }
        _guardians.clear();

        if (_pet)
        {
            if (_pet->GetOwnerGUID() == Owner->GetGUID())
                Owner->SetMinion(_pet, false);

            Owner->SetPetGUID(ObjectGuid::Empty);
            Owner->SetMinionGUID(ObjectGuid::Empty);
            Owner->GetMap()->GetObjectsStore().Remove<Creature>(_pet->GetGUID());
            if (_pet->IsInWorld())
                _pet->RemoveFromWorld();

            delete _pet;
            _pet = nullptr;
        }

        ObjectAccessor::RemoveObject<Player>(Owner);
        IntegrationTestFixture::TearDown();
    }

    TestGuardian* SpawnGuardian(ObjectGuid::LowType guidLow, uint32 entry, bool controllable = true)
    {
        auto tmpl = std::make_unique<CreatureTemplate>();
        tmpl->Entry = entry;
        CreatureTemplate const* rawTmpl = tmpl.get();
        _templates.push_back(std::move(tmpl));

        SummonPropertiesEntry const* props = controllable ? &_controllableProps : &_nonControllableProps;
        auto* guardian = new TestGuardian(props, Owner->GetGUID());
        guardian->ForceInitValues(guidLow, entry, rawTmpl);
        guardian->SetMap(Owner->GetMap());
        guardian->SetNativeDisplayId(TEST_DISPLAY_ID);
        guardian->SetDisplayId(TEST_DISPLAY_ID);
        guardian->Relocate(0.0f, 0.0f, 0.0f, 0.0f);
        Owner->GetMap()->GetObjectsStore().Insert<Creature>(guardian->GetGUID(), guardian);
        guardian->AddToWorld();
        Owner->SetMinion(guardian, true);
        if (controllable && guardian->GetCharmInfo())
            guardian->GetCharmInfo()->InitCharmCreateSpells();

        guardian->InitSummon();
        _guardians.push_back(guardian);
        return guardian;
    }

    TestHunterPet* SpawnPet(ObjectGuid::LowType guidLow, uint32 entry)
    {
        auto tmpl = std::make_unique<CreatureTemplate>();
        tmpl->Entry = entry;
        CreatureTemplate const* rawTmpl = tmpl.get();
        _templates.push_back(std::move(tmpl));

        _pet = new TestHunterPet(Owner);
        _pet->ForceInitValues(guidLow, entry, rawTmpl);
        _pet->SetMap(Owner->GetMap());
        _pet->SetNativeDisplayId(TEST_DISPLAY_ID);
        _pet->SetDisplayId(TEST_DISPLAY_ID);
        _pet->Relocate(0.0f, 0.0f, 0.0f, 0.0f);
        Owner->GetMap()->GetObjectsStore().Insert<Creature>(_pet->GetGUID(), _pet);
        _pet->AddToWorld();
        Owner->SetMinion(_pet, true);
        return _pet;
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

    TestPlayer* Owner = nullptr;

private:
    SummonPropertiesEntry _controllableProps{};
    SummonPropertiesEntry _nonControllableProps{};
    std::vector<std::unique_ptr<CreatureTemplate>> _templates;
    std::vector<TestGuardian*> _guardians;
    TestHunterPet* _pet = nullptr;
};
}

// cppcheck-suppress syntaxError
TEST(PetPacketsTest, PetGUIDsWritesCountAndAllGUIDs)
{
    ObjectGuid const wolf1 = ObjectGuid::Create<HighGuid::Unit>(TEST_WOLF_ENTRY, 101);
    ObjectGuid const wolf2 = ObjectGuid::Create<HighGuid::Unit>(TEST_WOLF_ENTRY, 102);

    WorldPackets::Pet::PetGUIDs packet;
    packet.GUIDs.push_back(wolf1);
    packet.GUIDs.push_back(wolf2);

    WorldPacket data(*packet.Write());
    EXPECT_EQ(data.GetOpcode(), SMSG_PET_GUIDS);
    ASSERT_EQ(data.size(), 4u + 8u * 2u);

    uint32 count = 0;
    uint64 first = 0;
    uint64 second = 0;
    data >> count >> first >> second;
    EXPECT_EQ(count, 2u);
    EXPECT_EQ(first, wolf1.GetRawValue());
    EXPECT_EQ(second, wolf2.GetRawValue());
    EXPECT_EQ(data.rpos(), data.size());

    WorldPackets::Pet::PetGUIDs emptyPacket;
    WorldPacket emptyData(*emptyPacket.Write());
    EXPECT_EQ(emptyData.GetOpcode(), SMSG_PET_GUIDS);
    ASSERT_EQ(emptyData.size(), 4u);
    uint32 emptyCount = 1;
    emptyData >> emptyCount;
    EXPECT_EQ(emptyCount, 0u);
}

// cppcheck-suppress syntaxError
TEST_F(PetBarPacketsTest, SecondSameEntryGuardianSendsPetGUIDsWithFirstAtIndexZero)
{
    TestGuardian* wolf1 = SpawnGuardian(90731, TEST_WOLF_ENTRY);
    // An unrelated non-controllable summon must not appear in SMSG_PET_GUIDS
    SpawnGuardian(90732, TEST_TOTEM_ENTRY, false);

    PetBarPacketCapture::Clear();
    TestGuardian* wolf2 = SpawnGuardian(90733, TEST_WOLF_ENTRY);

    ASSERT_EQ(PetBarPacketCapture::PetGUIDs.size(), 1u);
    std::vector<uint64> const& guids = PetBarPacketCapture::PetGUIDs[0];
    ASSERT_EQ(guids.size(), 2u);
    EXPECT_EQ(guids[0], wolf1->GetGUID().GetRawValue());
    EXPECT_EQ(guids[1], wolf2->GetGUID().GetRawValue());
}

// cppcheck-suppress syntaxError
TEST_F(PetBarPacketsTest, NonFirstGuardianDeathAndDespawnShrinkPetGUIDs)
{
    TestGuardian* wolf1 = SpawnGuardian(90734, TEST_WOLF_ENTRY);
    TestGuardian* wolf2 = SpawnGuardian(90735, TEST_WOLF_ENTRY);
    TestGuardian* wolf3 = SpawnGuardian(90736, TEST_WOLF_ENTRY);

    PetBarPacketCapture::Clear();
    wolf2->setDeathState(DeathState::JustDied);

    ASSERT_EQ(PetBarPacketCapture::PetGUIDs.size(), 1u);
    std::vector<uint64> const& afterDeath = PetBarPacketCapture::PetGUIDs[0];
    ASSERT_EQ(afterDeath.size(), 2u);
    EXPECT_EQ(afterDeath[0], wolf1->GetGUID().GetRawValue());
    EXPECT_EQ(afterDeath[1], wolf3->GetGUID().GetRawValue());

    PetBarPacketCapture::Clear();
    Owner->SetMinion(wolf3, false);

    ASSERT_EQ(PetBarPacketCapture::PetGUIDs.size(), 1u);
    std::vector<uint64> const& afterDespawn = PetBarPacketCapture::PetGUIDs[0];
    ASSERT_EQ(afterDespawn.size(), 1u);
    EXPECT_EQ(afterDespawn[0], wolf1->GetGUID().GetRawValue());
}

// cppcheck-suppress syntaxError
TEST_F(PetBarPacketsTest, FirstGuardianDeathPromotesSiblingAndUpdatesPetGUIDs)
{
    TestGuardian* treant1 = SpawnGuardian(90737, TEST_WOLF_ENTRY);
    TestGuardian* treant2 = SpawnGuardian(90738, TEST_WOLF_ENTRY);
    TestGuardian* treant3 = SpawnGuardian(90739, TEST_WOLF_ENTRY);

    PetBarPacketCapture::Clear();
    treant1->setDeathState(DeathState::JustDied);

    ASSERT_EQ(PetBarPacketCapture::PetSpellGuids.size(), 1u);
    uint64 const promoted = PetBarPacketCapture::PetSpellGuids[0];
    EXPECT_TRUE(promoted == treant2->GetGUID().GetRawValue() || promoted == treant3->GetGUID().GetRawValue());

    ASSERT_EQ(PetBarPacketCapture::PetGUIDs.size(), 1u);
    std::vector<uint64> const& guids = PetBarPacketCapture::PetGUIDs[0];
    ASSERT_EQ(guids.size(), 2u);
    EXPECT_EQ(guids[0], promoted);
    EXPECT_EQ(std::find(guids.begin(), guids.end(), treant1->GetGUID().GetRawValue()), guids.end());
    EXPECT_NE(std::find(guids.begin(), guids.end(), treant2->GetGUID().GetRawValue()), guids.end());
    EXPECT_NE(std::find(guids.begin(), guids.end(), treant3->GetGUID().GetRawValue()), guids.end());
}

// cppcheck-suppress syntaxError
TEST_F(PetBarPacketsTest, PetGUIDsComeBeforeTheBarAndAreEmptyWhenItGoes)
{
    std::vector<uint16> const listThenBar = { SMSG_PET_GUIDS, SMSG_PET_SPELLS };

    TestHunterPet* pet = SpawnPet(90743, TEST_PET_ENTRY);
    PetBarPacketCapture::Clear();
    Owner->PetSpellInitialize();

    EXPECT_EQ(PetBarPacketCapture::BarOpcodes, listThenBar);
    ASSERT_EQ(PetBarPacketCapture::PetGUIDs.size(), 1u);
    ASSERT_EQ(PetBarPacketCapture::PetGUIDs[0].size(), 1u);
    EXPECT_EQ(PetBarPacketCapture::PetGUIDs[0][0], pet->GetGUID().GetRawValue());

    PetBarPacketCapture::Clear();
    Owner->SetMinion(pet, false);

    EXPECT_EQ(PetBarPacketCapture::BarOpcodes, listThenBar);
    ASSERT_EQ(PetBarPacketCapture::PetGUIDs.size(), 1u);
    EXPECT_TRUE(PetBarPacketCapture::PetGUIDs[0].empty());
}

// cppcheck-suppress syntaxError
TEST_F(PetBarPacketsTest, BarGoesWithTheLastGuardianWhileATotemStays)
{
    std::vector<uint16> const listThenBar = { SMSG_PET_GUIDS, SMSG_PET_SPELLS };

    TestGuardian* wolf = SpawnGuardian(90745, TEST_WOLF_ENTRY);
    SpawnGuardian(90746, TEST_TOTEM_ENTRY, false);

    PetBarPacketCapture::Clear();
    Owner->SetMinion(wolf, false);

    EXPECT_EQ(PetBarPacketCapture::BarOpcodes, listThenBar);
    ASSERT_EQ(PetBarPacketCapture::PetGUIDs.size(), 1u);
    EXPECT_TRUE(PetBarPacketCapture::PetGUIDs[0].empty());
    ASSERT_EQ(PetBarPacketCapture::PetSpellGuids.size(), 1u);
    EXPECT_EQ(PetBarPacketCapture::PetSpellGuids[0], 0u);
}

// cppcheck-suppress syntaxError
TEST_F(PetBarPacketsTest, TeleportingGuardianAtStaySendsPetModeFollow)
{
    TestGuardian* elemental = SpawnGuardian(90740, TEST_ELEMENTAL_ENTRY);
    elemental->SetReactState(REACT_DEFENSIVE);
    elemental->GetCharmInfo()->SetCommandState(COMMAND_STAY);

    // Move owner past visibility range so TeleportControllableGuardiansToSelf switches Stay to Follow
    Owner->Relocate(200.0f, 0.0f, 0.0f, 0.0f);

    PetBarPacketCapture::Clear();
    Owner->TeleportControllableGuardiansToSelf();

    EXPECT_EQ(elemental->GetCharmInfo()->GetCommandState(), COMMAND_FOLLOW);
    ASSERT_EQ(PetBarPacketCapture::PetModes.size(), 1u);
    EXPECT_EQ(PetBarPacketCapture::PetModes[0].Guid, elemental->GetGUID().GetRawValue());
    EXPECT_EQ(PetBarPacketCapture::PetModes[0].ReactState, uint8(REACT_DEFENSIVE));
    EXPECT_EQ(PetBarPacketCapture::PetModes[0].CommandState, uint8(COMMAND_FOLLOW));
    EXPECT_EQ(PetBarPacketCapture::PetModes[0].Flags, 0u);

    // Teleporting again when already at Follow must not send a redundant SMSG_PET_MODE
    Owner->Relocate(400.0f, 0.0f, 0.0f, 0.0f);
    PetBarPacketCapture::Clear();
    Owner->TeleportControllableGuardiansToSelf();
    EXPECT_TRUE(PetBarPacketCapture::PetModes.empty());
}

// cppcheck-suppress syntaxError
TEST_F(PetBarPacketsTest, RenamePetEffectSendsPetRenameable)
{
    TestHunterPet* pet = SpawnPet(90741, TEST_PET_ENTRY);
    TestSpellEntryHelper entry;
    entry.WithId(TEST_SPELL_ID).WithEffect(EFFECT_0, SPELL_EFFECT_ALLOW_RENAME_PET);
    SpellInfo const spellInfo(entry.Get());

    PetBarPacketCapture::Clear();
    Spell spell(Owner, &spellInfo, TRIGGERED_NONE);
    spell.HandleEffects(pet, nullptr, nullptr, EFFECT_0, SPELL_EFFECT_HANDLE_HIT_TARGET);

    EXPECT_TRUE(pet->HasByteFlag(UNIT_FIELD_BYTES_2, 2, UNIT_CAN_BE_RENAMED));
    EXPECT_EQ(PetBarPacketCapture::RenameWindows, 1u);
}
