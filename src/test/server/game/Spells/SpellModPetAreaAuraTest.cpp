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

#include "CharmInfo.h"
#include "Creature.h"
#include "CreatureData.h"
#include "DBCStructure.h"
#include "Define.h"
#include "IntegrationTestFixture.h"
#include "Map.h"
#include "Object.h"
#include "ObjectGuid.h"
#include "Pet.h"
#include "PetDefines.h"
#include "Player.h"
#include "SharedDefines.h"
#include "SpellAuraDefines.h"
#include "SpellAuraEffects.h"
#include "SpellAuras.h"
#include "SpellDefines.h"
#include "SpellInfo.h"
#include "SpellInfoTestHelper.h"
#include "SpellMgr.h"
#include "TestPlayer.h"
#include "Util.h"
#include "gtest/gtest.h"

namespace
{
constexpr uint32 TEST_PET_AURA_ID = 99322;
constexpr uint32 TEST_GLYPH_ID = 99323;
constexpr uint32 TEST_FAMILY_FLAG = 0x40;
constexpr ObjectGuid::LowType TEST_PET_GUID = 99324;

class TestDemon : public Pet
{
public:
    explicit TestDemon(Player* owner) : Pet(owner, SUMMON_PET) { }

    void UpdateObjectVisibility(bool /*forced*/ = true, bool /*fromUpdate*/ = false) override { }
    void AddToWorld() override { Object::AddToWorld(); }
    void RemoveFromWorld() override { Object::RemoveFromWorld(); }
    void CleanupsBeforeDelete(bool /*finalCleanup*/ = true) override { }

    void ForceInitValues(ObjectGuid::LowType guidLow)
    {
        Object::_Create(guidLow, 0, HighGuid::Pet);
        m_objectType |= TYPEMASK_UNIT;
        m_objectTypeId = TYPEID_UNIT;
        m_creatureInfo = &_template;
        SetLevel(80);
        SetMaxHealth(1000);
        SetHealth(1000);
        GetCharmInfo()->SetPetNumber(guidLow, false);
    }

private:
    CreatureTemplate _template{};
};

class SpellModPetAreaAuraTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        // Soul Link, an aura of the pet that is applied to the owner only
        SpellInfo* petAura = SpellInfoBuilder().WithId(TEST_PET_AURA_ID).WithSpellFamilyName(SPELLFAMILY_WARLOCK)
            .WithSpellFamilyFlags(TEST_FAMILY_FLAG)
            .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AREA_AURA_OWNER, SPELL_AURA_DUMMY)
            .WithEffectBasePoints(EFFECT_0, 19).WithEffectDieSides(EFFECT_0, 1).Build();
        petAura->Effects[EFFECT_0].RadiusEntry = &_radius;
        sSpellMgr->SetSpellInfoForTest(TEST_PET_AURA_ID, petAura);

        // Glyph of Soul Link
        SpellInfo* glyph = SpellInfoBuilder().WithId(TEST_GLYPH_ID).WithSpellFamilyName(SPELLFAMILY_WARLOCK)
            .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_ADD_FLAT_MODIFIER)
            .WithEffectBasePoints(EFFECT_0, 4).WithEffectDieSides(EFFECT_0, 1)
            .WithEffectMiscValue(EFFECT_0, SPELLMOD_ALL_EFFECTS).Build();
        glyph->Effects[EFFECT_0].SpellClassMask = flag96(TEST_FAMILY_FLAG);
        sSpellMgr->SetSpellInfoForTest(TEST_GLYPH_ID, glyph);

        _warlock = CreateTestPlayer();
        _demon = new TestDemon(_warlock);
        _demon->ForceInitValues(TEST_PET_GUID);
        _demon->SetMap(GetTestMap());
        GetTestMap()->GetObjectsStore().Insert<Creature>(_demon->GetGUID(), _demon);
        _demon->AddToWorld();
        _warlock->SetMinion(_demon, true);
        ASSERT_EQ(_warlock->GetPet(), _demon);

        _petAura = _demon->AddAura(petAura, 1, _demon);
        ASSERT_NE(_petAura, nullptr);
        _petAura->SetMaxDuration(-1);
        _petAura->SetDuration(-1);
        ASSERT_TRUE(_warlock->HasAura(TEST_PET_AURA_ID));
        ASSERT_FALSE(_demon->HasAura(TEST_PET_AURA_ID));
    }

    void TearDown() override
    {
        _demon->RemoveAllAuras();
        _warlock->RemoveAllAuras();
        _warlock->SetMinion(_demon, false);
        GetTestMap()->GetObjectsStore().Remove<Creature>(_demon->GetGUID());
        _demon->RemoveFromWorld();
        delete _demon;
        sSpellMgr->SetSpellInfoForTest(TEST_PET_AURA_ID, nullptr);
        sSpellMgr->SetSpellInfoForTest(TEST_GLYPH_ID, nullptr);
        IntegrationTestFixture::TearDown();
    }

    int32 Amount() const { return _petAura->GetEffect(EFFECT_0)->GetAmount(); }

    TestPlayer* _warlock = nullptr;

private:
    SpellRadiusEntry _radius{ .ID = 12, .RadiusMin = 100.0f, .RadiusPerLevel = 0.0f, .RadiusMax = 100.0f };
    TestDemon* _demon = nullptr;
    Aura* _petAura = nullptr;
};
}

TEST_F(SpellModPetAreaAuraTest, ModifierChangesAPetAuraThatIsOnlyOnTheOwner)
{
    ASSERT_EQ(Amount(), 20);

    ASSERT_NE(_warlock->AddAura(TEST_GLYPH_ID, _warlock), nullptr);
    EXPECT_EQ(Amount(), 25);

    _warlock->RemoveAurasDueToSpell(TEST_GLYPH_ID);
    EXPECT_EQ(Amount(), 20);
}
