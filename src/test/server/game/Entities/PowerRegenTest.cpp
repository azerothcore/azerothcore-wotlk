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
#include "Creature.h"
#include "CreatureData.h"
#include "Map.h"
#include "ObjectGuid.h"
#include "Pet.h"
#include "Player.h"
#include "SharedDefines.h"
#include "SpellAuraDefines.h"
#include "SpellAuras.h"
#include "SpellInfo.h"
#include "SpellInfoTestHelper.h"
#include "Unit.h"
#include "UpdateFields.h"
#include "Util.h"
#include "WorldConfig.h"
#include "IntegrationTestFixture.h"
#include <gmock/gmock.h>
#include <gtest/gtest.h>
#include <memory>
#include <vector>

namespace
{
std::unique_ptr<SpellInfo> BuildAuraSpell(uint32 id, AuraType auraType, int32 basePoints, int32 miscValue)
{
    return SpellInfoBuilder()
        .WithId(id)
        .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, auraType)
        .WithEffectBasePoints(EFFECT_0, basePoints)
        .WithEffectMiscValue(EFFECT_0, miscValue)
        .BuildUnique();
}

class TestFocusPet : public Pet
{
public:
    TestFocusPet(Player* owner, PetType type) : Pet(owner, type) { }
    ~TestFocusPet() override { RemoveAllAuras(); }

    void UpdateObjectVisibility(bool /*forced*/ = true, bool /*fromUpdate*/ = false) override { }
    void AddToWorld() override { Object::AddToWorld(); }
    void RemoveFromWorld() override { Object::RemoveFromWorld(); }
    void CleanupsBeforeDelete(bool /*finalCleanup*/ = true) override { }

    void InitForTest(ObjectGuid::LowType guidLow, CreatureTemplate const* tmpl)
    {
        Object::_Create(guidLow, 0, HighGuid::Pet);
        m_objectType |= TYPEMASK_UNIT;
        m_objectTypeId = TYPEID_UNIT;
        m_creatureInfo = tmpl;
        SetCanModifyStats(true);
        SetUnitFlag2(UNIT_FLAG2_REGENERATE_POWER);
    }

    void RegenerateFocusForTest() { Regenerate(POWER_FOCUS); }
};

class PowerRegenTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        _petTemplate = std::make_unique<CreatureTemplate>();
    }

    void TearDown() override
    {
        for (TestFocusPet* pet : _pets)
        {
            DetachFromMap(pet);
            delete pet;
        }
        _pets.clear();

        _petTemplate.reset();
        IntegrationTestFixture::TearDown();
    }

    static void DetachFromMap(Creature* creature)
    {
        if (!creature->IsInWorld())
            return;

        if (Map* map = creature->GetMap())
            map->GetObjectsStore().Remove<Creature>(creature->GetGUID());

        creature->RemoveFromWorld();
    }

    TestFocusPet* CreateTestPet(Player* owner, ObjectGuid::LowType guidLow, PetType type)
    {
        auto* pet = new TestFocusPet(owner, type);
        pet->InitForTest(guidLow, _petTemplate.get());
        pet->SetMap(owner->GetMap());
        owner->GetMap()->GetObjectsStore().Insert<Creature>(pet->GetGUID(), pet);
        pet->AddToWorld();
        _pets.push_back(pet);
        return pet;
    }

    std::unique_ptr<CreatureTemplate> _petTemplate;
    std::vector<TestFocusPet*> _pets;
};
} // namespace

TEST_F(PowerRegenTest, RageOutOfCombatDecayAndFlatModifier)
{
    TestPlayer* player = CreateTestPlayer();
    player->SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_WARRIOR);
    player->SetByteValue(UNIT_FIELD_BYTES_0, 3, POWER_RAGE);
    player->SetLevel(80);
    player->SetCanModifyStats(true);
    player->SetMaxPower(POWER_RAGE, 1000);
    player->SetPower(POWER_RAGE, 1000);

    uint16 const rageFlatField = UNIT_FIELD_POWER_REGEN_FLAT_MODIFIER + AsUnderlyingType(POWER_RAGE);
    uint16 const rageIntField = UNIT_FIELD_POWER_REGEN_INTERRUPTED_FLAT_MODIFIER + AsUnderlyingType(POWER_RAGE);

    player->UpdateAllStats();
    EXPECT_FLOAT_EQ(player->GetFloatValue(rageFlatField), 0.0f);
    EXPECT_FLOAT_EQ(player->GetFloatValue(rageIntField), 0.0f);

    player->Regenerate(POWER_RAGE);
    EXPECT_EQ(player->GetPower(POWER_RAGE), 975u);
    player->Regenerate(POWER_RAGE);
    EXPECT_EQ(player->GetPower(POWER_RAGE), 950u);

    ON_CALL(*GetWorldMock(), getFloatConfig(RATE_POWER_RAGE_LOSS)).WillByDefault(Return(2.0f));
    player->UpdateAllStats();
    EXPECT_FLOAT_EQ(player->GetFloatValue(rageFlatField), -12.5f);
    EXPECT_FLOAT_EQ(player->GetFloatValue(rageIntField), 0.0f);
    player->Regenerate(POWER_RAGE);
    EXPECT_EQ(player->GetPower(POWER_RAGE), 900u);

    ON_CALL(*GetWorldMock(), getFloatConfig(RATE_POWER_RAGE_LOSS)).WillByDefault(Return(1.0f));
    auto slowRageInfo = BuildAuraSpell(9051001, SPELL_AURA_MOD_POWER_REGEN_PERCENT, -50, POWER_RAGE);
    Aura* slowRage = player->AddAura(slowRageInfo.get(), MAX_EFFECT_MASK, player);
    ASSERT_NE(slowRage, nullptr);
    EXPECT_FLOAT_EQ(player->GetFloatValue(rageFlatField), 6.25f);
    EXPECT_FLOAT_EQ(player->GetFloatValue(rageIntField), 0.0f);

    slowRage->Remove();
    EXPECT_FLOAT_EQ(player->GetFloatValue(rageFlatField), 0.0f);
}

TEST_F(PowerRegenTest, RunicPowerOutOfCombatDecayAndFlatModifier)
{
    TestPlayer* player = CreateTestPlayer();
    player->SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_DEATH_KNIGHT);
    player->SetByteValue(UNIT_FIELD_BYTES_0, 3, POWER_RUNIC_POWER);
    player->SetLevel(80);
    player->SetCanModifyStats(true);
    player->SetMaxPower(POWER_RUNIC_POWER, 1000);
    player->SetPower(POWER_RUNIC_POWER, 1000);

    uint16 const rpFlatField = UNIT_FIELD_POWER_REGEN_FLAT_MODIFIER + AsUnderlyingType(POWER_RUNIC_POWER);
    uint16 const rpIntField = UNIT_FIELD_POWER_REGEN_INTERRUPTED_FLAT_MODIFIER + AsUnderlyingType(POWER_RUNIC_POWER);

    player->UpdateAllStats();
    EXPECT_FLOAT_EQ(player->GetFloatValue(rpFlatField), 0.0f);
    EXPECT_FLOAT_EQ(player->GetFloatValue(rpIntField), 0.0f);

    player->Regenerate(POWER_RUNIC_POWER);
    EXPECT_EQ(player->GetPower(POWER_RUNIC_POWER), 975u);
    player->Regenerate(POWER_RUNIC_POWER);
    EXPECT_EQ(player->GetPower(POWER_RUNIC_POWER), 950u);

    ON_CALL(*GetWorldMock(), getFloatConfig(RATE_POWER_RUNICPOWER_LOSS)).WillByDefault(Return(0.5f));
    player->UpdateAllStats();
    EXPECT_FLOAT_EQ(player->GetFloatValue(rpFlatField), 6.25f);
    EXPECT_FLOAT_EQ(player->GetFloatValue(rpIntField), 0.0f);

    ON_CALL(*GetWorldMock(), getFloatConfig(RATE_POWER_RUNICPOWER_LOSS)).WillByDefault(Return(1.0f));
    auto butcheryInfo = BuildAuraSpell(9051002, SPELL_AURA_MOD_POWER_REGEN, 20, POWER_RUNIC_POWER);
    Aura* butchery = player->AddAura(butcheryInfo.get(), MAX_EFFECT_MASK, player);
    ASSERT_NE(butchery, nullptr);
    EXPECT_FLOAT_EQ(player->GetFloatValue(rpFlatField), 0.0f);
    EXPECT_FLOAT_EQ(player->GetFloatValue(rpIntField), 4.0f);

    butchery->Remove();
    EXPECT_FLOAT_EQ(player->GetFloatValue(rpIntField), 0.0f);
}

TEST_F(PowerRegenTest, PetFocusRegenAndFlatModifier)
{
    TestPlayer* owner = CreateTestPlayer();
    TestFocusPet* pet = CreateTestPet(owner, 90511, HUNTER_PET);
    pet->setPowerType(POWER_FOCUS);
    pet->SetMaxPower(POWER_FOCUS, 100);
    pet->SetPower(POWER_FOCUS, 20);

    uint16 const focusFlatField = UNIT_FIELD_POWER_REGEN_FLAT_MODIFIER + AsUnderlyingType(POWER_FOCUS);
    uint16 const focusIntField = UNIT_FIELD_POWER_REGEN_INTERRUPTED_FLAT_MODIFIER + AsUnderlyingType(POWER_FOCUS);

    pet->UpdateAllStats();
    EXPECT_FLOAT_EQ(pet->GetFloatValue(focusFlatField), 0.0f);
    EXPECT_FLOAT_EQ(pet->GetFloatValue(focusIntField), 0.0f);

    pet->RegenerateFocusForTest();
    EXPECT_EQ(pet->GetPower(POWER_FOCUS), 40u);

    auto bestialInfo = BuildAuraSpell(9051003, SPELL_AURA_MOD_POWER_REGEN_PERCENT, 100, POWER_FOCUS);
    Aura* bestial = pet->AddAura(bestialInfo.get(), MAX_EFFECT_MASK, pet);
    ASSERT_NE(bestial, nullptr);
    EXPECT_FLOAT_EQ(pet->GetFloatValue(focusFlatField), 5.0f);
    EXPECT_FLOAT_EQ(pet->GetFloatValue(focusIntField), 5.0f);

    pet->RegenerateFocusForTest();
    EXPECT_EQ(pet->GetPower(POWER_FOCUS), 80u);

    bestial->Remove();
    EXPECT_FLOAT_EQ(pet->GetFloatValue(focusFlatField), 0.0f);
    EXPECT_FLOAT_EQ(pet->GetFloatValue(focusIntField), 0.0f);

    ON_CALL(*GetWorldMock(), getFloatConfig(RATE_POWER_FOCUS)).WillByDefault(Return(2.0f));
    pet->UpdateAllStats();
    EXPECT_FLOAT_EQ(pet->GetFloatValue(focusFlatField), 5.0f);
    EXPECT_FLOAT_EQ(pet->GetFloatValue(focusIntField), 5.0f);
}
