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

// Game headers before the fixture: its `using namespace testing` makes Field and Optional ambiguous in them
#include "CharacterDatabase.h"
#include "CharmInfo.h"
#include "CreatureData.h"
#include "DBCStructure.h"
#include "DatabaseEnv.h"
#include "Pet.h"
#include "Player.h"
#include "PreparedStatement.h"
#include "SpellAuraDefines.h"
#include "SpellAuras.h"
#include "SpellDefines.h"
#include "SpellInfo.h"
#include "SpellInfoTestHelper.h"
#include "Transaction.h"
#include "IntegrationTestFixture.h"
#include "gtest/gtest.h"
#include <algorithm>
#include <cstdint>
#include <memory>
#include <variant>
#include <vector>

namespace
{
constexpr uint32 TEST_OWNER_GUID = 90851;
constexpr uint32 TEST_PET_GUID = 90852;
constexpr uint32 TEST_PET_NUMBER = 90852;

constexpr uint32 SPELL_PERMANENT_PHASE_SHIFT = 908601;
constexpr uint32 SPELL_PERMANENT_PROWL = 908602;
constexpr uint32 SPELL_PERMANENT_NEGATIVE = 908603;
constexpr uint32 SPELL_PERMANENT_NO_CANCEL = 908604;
constexpr uint32 SPELL_PERMANENT_HIDDEN = 908605;
constexpr uint32 SPELL_PERMANENT_TRANSFORM = 908606;
constexpr uint32 SPELL_PERMANENT_CHANGE_MAP = 908607;
constexpr uint32 SPELL_PERMANENT_PASSIVE = 908608;
constexpr uint32 SPELL_PERMANENT_EXPIRED = 908609;
constexpr uint32 SPELL_SHORT_BUFF = 908610;
constexpr uint32 SPELL_LONG_BUFF = 908611;

SpellDurationEntry const PermanentDuration{ 1, { -1, 0, -1 } };
SpellDurationEntry const ShortDuration{ 2, { 30 * IN_MILLISECONDS, 0, 30 * IN_MILLISECONDS } };
SpellDurationEntry const LongDuration{ 3, { 120 * IN_MILLISECONDS, 0, 120 * IN_MILLISECONDS } };

struct SavedPetAuraRow
{
    uint32 PetNumber = 0;
    uint64 CasterGuid = 0;
    uint32 SpellId = 0;
    int32 MaxDuration = 0;
    int32 RemainTime = 0;
};

class SaveAurasTestPet : public Pet
{
public:
    explicit SaveAurasTestPet(Player* owner) : Pet(owner, HUNTER_PET) { }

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
        SetMaxHealth(1000);
        SetHealth(1000);
        GetCharmInfo()->SetPetNumber(TEST_PET_NUMBER, false);
    }
};

std::vector<SavedPetAuraRow> ExtractSavedPetAuras(CharacterDatabaseTransaction const& trans)
{
    std::vector<SavedPetAuraRow> rows;
    for (SQLElementData const& elem : trans->GetQueriesForTest())
    {
        if (elem.type != SQL_ELEMENT_PREPARED)
            continue;

        PreparedStatementBase const* stmt = std::get<PreparedStatementBase*>(elem.element);
        if (!stmt || stmt->GetIndex() != static_cast<uint32>(CHAR_INS_PET_AURA))
            continue;

        auto const& params = stmt->GetParameters();
        SavedPetAuraRow row;
        row.PetNumber = std::get<uint32>(params[0].data);
        row.CasterGuid = std::get<uint64>(params[1].data);
        row.SpellId = std::get<uint32>(params[2].data);
        row.MaxDuration = std::get<int32>(params[12].data);
        row.RemainTime = std::get<int32>(params[13].data);
        rows.push_back(row);
    }

    return rows;
}

class PetSaveAurasTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        CharacterDatabase.InitPreparedStatementSizesForTest(MAX_CHARACTERDATABASE_STATEMENTS, 80);

        Owner = CreateTestPlayer(TEST_OWNER_GUID, "PetAuraOwner");
        Owner->SetLevel(80);

        _petTemplate = std::make_unique<CreatureTemplate>();
        TestPet = new SaveAurasTestPet(Owner);
        TestPet->ForceInitValues(TEST_PET_GUID, _petTemplate.get());
        TestPet->SetMap(Owner->GetMap());
        Owner->GetMap()->GetObjectsStore().Insert<Creature>(TestPet->GetGUID(), TestPet);
        TestPet->AddToWorld();
        Owner->SetPetGUID(TestPet->GetGUID());
    }

    void TearDown() override
    {
        TestPet->RemoveAllAuras();
        Owner->SetPetGUID(ObjectGuid::Empty);
        Owner->GetMap()->GetObjectsStore().Remove<Creature>(TestPet->GetGUID());
        TestPet->RemoveFromWorld();
        delete TestPet;
        TestPet = nullptr;

        _spells.clear();
        _petTemplate.reset();

        IntegrationTestFixture::TearDown();
    }

    Aura* AddTestAura(uint32 spellId, SpellDurationEntry const* durationEntry, uint32 auraType = SPELL_AURA_DUMMY,
        uint32 attr0 = 0, uint32 attr1 = 0, uint32 attrCu = 0, uint32 auraInterruptFlags = 0)
    {
        std::unique_ptr<SpellInfo> spellInfo = SpellInfoBuilder()
            .WithId(spellId)
            .WithAttributes(attr0)
            .WithAttributesEx(attr1)
            .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, auraType)
            .BuildUnique();

        spellInfo->DurationEntry = durationEntry;
        spellInfo->AttributesCu |= attrCu;
        spellInfo->AuraInterruptFlags |= auraInterruptFlags;

        SpellInfo const* raw = spellInfo.get();
        _spells.push_back(std::move(spellInfo));

        return Aura::TryCreate(raw, 1, TestPet, TestPet);
    }

    TestPlayer* Owner = nullptr;
    SaveAurasTestPet* TestPet = nullptr;

private:
    std::unique_ptr<CreatureTemplate> _petTemplate;
    std::vector<std::unique_ptr<SpellInfo>> _spells;
};
} // namespace

TEST_F(PetSaveAurasTest, SavesPermanentPositiveAuras)
{
    Aura* phaseShift = AddTestAura(SPELL_PERMANENT_PHASE_SHIFT, &PermanentDuration, SPELL_AURA_MOD_UNATTACKABLE);
    ASSERT_NE(phaseShift, nullptr);
    ASSERT_TRUE(phaseShift->IsPermanent());
    ASSERT_EQ(phaseShift->GetDuration(), -1);

    Aura* prowl = AddTestAura(SPELL_PERMANENT_PROWL, &PermanentDuration, SPELL_AURA_MOD_STEALTH);
    ASSERT_NE(prowl, nullptr);
    ASSERT_TRUE(prowl->IsPermanent());
    ASSERT_EQ(prowl->GetDuration(), -1);

    CharacterDatabaseTransaction trans = CharacterDatabase.BeginTransaction();
    TestPet->_SaveAuras(trans);

    std::vector<SavedPetAuraRow> rows = ExtractSavedPetAuras(trans);
    ASSERT_EQ(rows.size(), 2u);

    std::sort(rows.begin(), rows.end(), [](SavedPetAuraRow const& a, SavedPetAuraRow const& b)
    {
        return a.SpellId < b.SpellId;
    });

    EXPECT_EQ(rows[0].PetNumber, TEST_PET_NUMBER);
    EXPECT_EQ(rows[0].CasterGuid, 0u);
    EXPECT_EQ(rows[0].SpellId, SPELL_PERMANENT_PHASE_SHIFT);
    EXPECT_EQ(rows[0].MaxDuration, -1);
    EXPECT_EQ(rows[0].RemainTime, -1);

    EXPECT_EQ(rows[1].PetNumber, TEST_PET_NUMBER);
    EXPECT_EQ(rows[1].CasterGuid, 0u);
    EXPECT_EQ(rows[1].SpellId, SPELL_PERMANENT_PROWL);
    EXPECT_EQ(rows[1].MaxDuration, -1);
    EXPECT_EQ(rows[1].RemainTime, -1);
}

TEST_F(PetSaveAurasTest, FiltersExcludedPermanentAndShortAuras)
{
    ASSERT_NE(AddTestAura(SPELL_PERMANENT_PROWL, &PermanentDuration, SPELL_AURA_MOD_STEALTH), nullptr);
    ASSERT_NE(AddTestAura(SPELL_LONG_BUFF, &LongDuration), nullptr);

    ASSERT_NE(AddTestAura(SPELL_PERMANENT_NEGATIVE, &PermanentDuration, SPELL_AURA_DUMMY,
        0, 0, SPELL_ATTR0_CU_NEGATIVE), nullptr);
    ASSERT_NE(AddTestAura(SPELL_PERMANENT_NO_CANCEL, &PermanentDuration, SPELL_AURA_DUMMY,
        SPELL_ATTR0_NO_AURA_CANCEL), nullptr);
    ASSERT_NE(AddTestAura(SPELL_PERMANENT_HIDDEN, &PermanentDuration, SPELL_AURA_DUMMY,
        0, SPELL_ATTR1_NO_AURA_ICON), nullptr);
    ASSERT_NE(AddTestAura(SPELL_PERMANENT_TRANSFORM, &PermanentDuration, SPELL_AURA_TRANSFORM), nullptr);
    ASSERT_NE(AddTestAura(SPELL_PERMANENT_CHANGE_MAP, &PermanentDuration, SPELL_AURA_DUMMY,
        0, 0, 0, AURA_INTERRUPT_FLAG_CHANGE_MAP), nullptr);
    ASSERT_NE(AddTestAura(SPELL_PERMANENT_PASSIVE, &PermanentDuration, SPELL_AURA_DUMMY,
        SPELL_ATTR0_PASSIVE), nullptr);
    ASSERT_NE(AddTestAura(SPELL_SHORT_BUFF, &ShortDuration), nullptr);

    Aura* expiredPermanent = AddTestAura(SPELL_PERMANENT_EXPIRED, &PermanentDuration);
    ASSERT_NE(expiredPermanent, nullptr);
    expiredPermanent->SetDuration(0);

    CharacterDatabaseTransaction trans = CharacterDatabase.BeginTransaction();
    TestPet->_SaveAuras(trans);

    std::vector<SavedPetAuraRow> rows = ExtractSavedPetAuras(trans);
    std::vector<uint32> savedSpellIds;
    savedSpellIds.reserve(rows.size());
    for (SavedPetAuraRow const& row : rows)
        savedSpellIds.push_back(row.SpellId);

    std::sort(savedSpellIds.begin(), savedSpellIds.end());

    std::vector<uint32> expected = { SPELL_PERMANENT_PROWL, SPELL_LONG_BUFF };
    EXPECT_EQ(savedSpellIds, expected);
}
