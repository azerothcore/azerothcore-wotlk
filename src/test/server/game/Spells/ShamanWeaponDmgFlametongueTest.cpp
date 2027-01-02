/*
 * This file is part of the AzerothCore Project. See AUTHORS file for Copyright information
 *
 * This program is free software; you can redistribute it and/or modify it under
 * the terms of the GNU General Public License as published by the Free Software
 * Foundation; either version 2 of the License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for
 * more details.
 *
 * You should have received a copy of the GNU General Public License along with
 * this program. If not, see <http://www.gnu.org/licenses/>.
 */

// Game headers first: IntegrationTestFixture.h has using namespace testing, whose Field and Optional clash with them
#include "Creature.h"
#include "DBCStructure.h"
#include "gtest/gtest.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "SharedDefines.h"
#include "Spell.h"
#include "SpellAuraDefines.h"
#include "SpellDefines.h"
#include "SpellInfo.h"
#include "SpellInfoTestHelper.h"
#include "SpellMgr.h"
#include "UpdateFields.h"
#include "IntegrationTestFixture.h"
#include <cmath>
#include <vector>

namespace
{
constexpr uint32 SPELL_FLAMETONGUE_PASSIVE_R10 = 58792;
constexpr uint32 SPELL_STORMSTRIKE_MH = 32175;
constexpr uint32 SPELL_WINDFURY_ATTACK_MH = 25504;
constexpr uint32 ICON_FLAMETONGUE_WEAPON = 688;
constexpr uint32 INITIAL_HEALTH = 10000;
constexpr float WEAPON_DAMAGE = 200.0f;

class ShamanWeaponDmgFlametongueTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        _permanentDuration.Duration[0] = -1;
        _permanentDuration.Duration[1] = -1;
        _permanentDuration.Duration[2] = -1;

        _meleeRange.RangeMax[0] = 5.0f;
        _meleeRange.RangeMax[1] = 5.0f;

        _shaman = CreateTestPlayer(1, "Shaman");
        _shaman->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
        _shaman->SetLevel(80);
        _shaman->SetMaxHealth(INITIAL_HEALTH);
        _shaman->SetHealth(INITIAL_HEALTH);
        _shaman->SetFloatValue(UNIT_FIELD_MINDAMAGE, WEAPON_DAMAGE);
        _shaman->SetFloatValue(UNIT_FIELD_MAXDAMAGE, WEAPON_DAMAGE);
        _shaman->Relocate(0.0f, 0.0f, 0.0f, 0.0f);
        ObjectAccessor::AddObject<Player>(_shaman);

        _target = CreateTestCreature(100, 12345, TEST_FACTION_HOSTILE_TO_ALL);
        _target->SetLevel(80);
        _target->SetMaxHealth(INITIAL_HEALTH);
        _target->SetHealth(INITIAL_HEALTH);
        _target->SetArmor(0);
        _target->Relocate(1.0f, 0.0f, 0.0f, float(M_PI));
        GetTestMap()->GetObjectsStore().Insert<Creature>(_target->GetGUID(), _target);
        _shaman->GetObjectVisibilityContainer().LinkWorldObjectVisibility(_target);

        SpellInfo* flametongue = RegisterSpell(SPELL_FLAMETONGUE_PASSIVE_R10, SpellInfoBuilder()
            .WithId(SPELL_FLAMETONGUE_PASSIVE_R10)
            .WithAttributes(SPELL_ATTR0_PASSIVE)
            .WithSpellFamilyName(SPELLFAMILY_SHAMAN)
            .WithSpellFamilyFlags(0x200000, 0, 0)
            .WithEffect(0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_DUMMY));
        flametongue->SpellIconID = ICON_FLAMETONGUE_WEAPON;
        flametongue->DurationEntry = &_permanentDuration;

        ASSERT_NE(_shaman->AddAura(flametongue, 0x1, _shaman), nullptr);
    }

    void TearDown() override
    {
        _shaman->RemoveAllAuras();
        _target->RemoveAllAuras();
        _target->CleanupCombatState();
        _shaman->GetObjectVisibilityContainer().UnlinkWorldObjectVisibility(_target);
        GetTestMap()->GetObjectsStore().Remove<Creature>(_target->GetGUID());
        ObjectAccessor::RemoveObject<Player>(_shaman);

        for (uint32 spellId : _registeredSpells)
            sSpellMgr->SetSpellInfoForTest(spellId, nullptr);

        _registeredSpells.clear();
        IntegrationTestFixture::TearDown();
    }

    SpellInfo* RegisterSpell(uint32 spellId, SpellInfoBuilder& builder)
    {
        SpellInfo* spellInfo = builder.Build();
        sSpellMgr->SetSpellInfoForTest(spellId, spellInfo);
        _registeredSpells.push_back(spellId);
        return spellInfo;
    }

    uint32 CastWeaponDamageSpell(uint32 spellId, uint32 familyFlag0, uint32 familyFlag1, uint32 familyFlag2)
    {
        SpellInfo* spellInfo = RegisterSpell(spellId, SpellInfoBuilder()
            .WithId(spellId)
            .WithSpellFamilyName(SPELLFAMILY_SHAMAN)
            .WithSpellFamilyFlags(familyFlag0, familyFlag1, familyFlag2)
            .WithSchoolMask(SPELL_SCHOOL_MASK_NORMAL)
            .WithDmgClass(SPELL_DAMAGE_CLASS_MELEE)
            .WithAttributesEx3(SPELL_ATTR3_ALWAYS_HIT)
            .WithEffect(0, SPELL_EFFECT_WEAPON_DAMAGE)
            .WithEffectImplicitTargets(0, TARGET_UNIT_TARGET_ENEMY));
        spellInfo->AttributesEx2 = SPELL_ATTR2_IGNORE_LINE_OF_SIGHT | SPELL_ATTR2_CANT_CRIT;
        spellInfo->ExplicitTargetMask = TARGET_FLAG_UNIT;
        spellInfo->RangeEntry = &_meleeRange;

        uint32 healthBefore = _target->GetHealth();
        SpellCastTargets targets;
        targets.SetUnitTarget(_target);
        Spell* spell = new Spell(_shaman, spellInfo, TRIGGERED_FULL_MASK);
        EXPECT_EQ(spell->prepare(&targets), SPELL_CAST_OK);
        _shaman->m_Events.Update(1);
        return healthBefore - _target->GetHealth();
    }

private:
    SpellDurationEntry _permanentDuration{};
    SpellRangeEntry _meleeRange{};
    std::vector<uint32> _registeredSpells;
    TestPlayer* _shaman = nullptr;
    TestCreature* _target = nullptr;
};
} // namespace

// cppcheck-suppress syntaxError
TEST_F(ShamanWeaponDmgFlametongueTest, StormstrikeDoesNotGainFlametongueWeaponBonus)
{
    uint32 damage = CastWeaponDamageSpell(SPELL_STORMSTRIKE_MH, 0, 0x10, 0x1400);
    EXPECT_EQ(damage, uint32(WEAPON_DAMAGE));
}

// cppcheck-suppress syntaxError
TEST_F(ShamanWeaponDmgFlametongueTest, WindfuryAttackDoesNotGainFlametongueWeaponBonus)
{
    uint32 damage = CastWeaponDamageSpell(SPELL_WINDFURY_ATTACK_MH, 0x800000, 0, 0);
    EXPECT_EQ(damage, uint32(WEAPON_DAMAGE));
}
