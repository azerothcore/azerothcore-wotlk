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

// Game headers first: IntegrationTestFixture.h has using namespace testing
#include "DBCStores.h"
#include "Define.h"
#include "GridNotifiers.h"
#include "SharedDefines.h"
#include "Spell.h"
#include "SpellAuraDefines.h"
#include "SpellAuraEffects.h"
#include "SpellAuras.h"
#include "SpellInfo.h"
#include "SpellScript.h"
#include "Unit.h"
#include "IntegrationTestFixture.h"
#include "SpellInfoTestHelper.h"
#include "TestCreature.h"
#include "gtest/gtest.h"
#include <algorithm>
#include <cstddef>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace
{
constexpr uint32 TEST_BASE_SPELL_ID = 91500;
constexpr uint32 TEST_DISPLAY_ID = 91590;
constexpr uint32 TEST_MODEL_ID = 91590;

class FastpathTestCreature : public TestCreature
{
public:
    void RunUpdateSpells(uint32 diff) { _UpdateSpells(diff); }
};

class FastpathTestSpell : public Spell
{
public:
    using Spell::Spell;
    using Spell::AddUnitTarget;
};

class CountingPeriodicScript : public AuraScript
{
    PrepareAuraScript(CountingPeriodicScript);

public:
    CountingPeriodicScript(uint32* tickCount, bool removeOnFirstTick = false)
        : _tickCount(tickCount), _removeOnFirstTick(removeOnFirstTick)
    {
    }

    void HandlePeriodic(AuraEffect const* /*aurEff*/)
    {
        ++(*_tickCount);
        if (_removeOnFirstTick)
            Remove();
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(CountingPeriodicScript::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }

private:
    uint32* _tickCount;
    bool _removeOnFirstTick;
};

class AuraUpdateFastpathTest : public IntegrationTestFixture
{
protected:
    static void SetUpTestSuite()
    {
        if (!sCreatureModelDataStore.LookupEntry(TEST_MODEL_ID))
        {
            auto* modelData = new CreatureModelDataEntry{};
            modelData->Id = TEST_MODEL_ID;
            modelData->Scale = 1.0f;
            modelData->CollisionWidth = 1.0f;
            modelData->CollisionHeight = 2.0f;
            sCreatureModelDataStore.SetEntry(TEST_MODEL_ID, modelData);
        }

        if (!sCreatureDisplayInfoStore.LookupEntry(TEST_DISPLAY_ID))
        {
            auto* displayInfo = new CreatureDisplayInfoEntry{};
            displayInfo->Displayid = TEST_DISPLAY_ID;
            displayInfo->ModelId = TEST_MODEL_ID;
            displayInfo->scale = 1.0f;
            sCreatureDisplayInfoStore.SetEntry(TEST_DISPLAY_ID, displayInfo);
        }
    }

    void SetUp() override
    {
        IntegrationTestFixture::SetUp();

        Owner = std::make_unique<FastpathTestCreature>();
        Owner->SetupForCombatTest(GetTestMap(), 91501, 91501);
        Owner->SetDisplayId(TEST_DISPLAY_ID);
        Owner->SetNativeDisplayId(TEST_DISPLAY_ID);
        Owner->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
        Owner->SetMaxHealth(10000);
        Owner->SetHealth(10000);
        Owner->SetMaxPower(POWER_MANA, 5000);
        Owner->SetPower(POWER_MANA, 5000);
        Owner->Relocate(0.0f, 0.0f, 0.0f, 0.0f);

        Attacker = std::make_unique<FastpathTestCreature>();
        Attacker->SetupForCombatTest(GetTestMap(), 91502, 91502);
        Attacker->SetDisplayId(TEST_DISPLAY_ID);
        Attacker->SetNativeDisplayId(TEST_DISPLAY_ID);
        Attacker->SetFaction(TEST_FACTION_HOSTILE_TO_ALL);
        Attacker->SetMaxHealth(10000);
        Attacker->SetHealth(10000);
        Attacker->Relocate(5.0f, 0.0f, 0.0f, 0.0f);
    }

    void TearDown() override
    {
        for (auto& extra : _extraCreatures)
        {
            extra->RemoveAllAuras();
            extra->RunUpdateSpells(50);
            if (extra->IsInWorld())
                extra->RemoveFromWorld();
        }
        _extraCreatures.clear();

        if (Owner)
        {
            Owner->RemoveAllAuras();
            Owner->RunUpdateSpells(50);
            if (Owner->IsInWorld())
                Owner->RemoveFromWorld();

            Owner.reset();
        }

        if (Attacker)
        {
            if (AttackerRegisteredInMap)
            {
                GetTestMap()->GetObjectsStore().Remove<Creature>(Attacker->GetGUID());
                AttackerRegisteredInMap = false;
            }

            Attacker->RemoveAllAuras();
            Attacker->RunUpdateSpells(50);
            if (Attacker->IsInWorld())
                Attacker->RemoveFromWorld();

            Attacker.reset();
        }

        _ownedSpells.clear();
        IntegrationTestFixture::TearDown();
    }

    FastpathTestCreature* SpawnExtraCreature(uint32 lowGuid, uint32 faction, float x, float y, float z = 0.0f)
    {
        auto creature = std::make_unique<FastpathTestCreature>();
        creature->SetupForCombatTest(GetTestMap(), lowGuid, lowGuid);
        creature->SetFaction(faction);
        creature->SetMaxHealth(10000);
        creature->SetHealth(10000);
        creature->Relocate(x, y, z, 0.0f);
        _extraCreatures.push_back(std::move(creature));
        return _extraCreatures.back().get();
    }

    SpellInfo* OwnSpell(std::unique_ptr<SpellInfo> spell)
    {
        _ownedSpells.push_back(std::move(spell));
        return _ownedSpells.back().get();
    }

    SpellInfo* BuildPeriodicDummySpell(uint32 id, uint32 amplitudeMs, uint32 attributesEx = 0)
    {
        auto spell = SpellInfoBuilder()
            .WithId(id)
            .WithAttributesEx(attributesEx)
            .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_PERIODIC_DUMMY)
            .BuildUnique();
        spell->Effects[EFFECT_0].Amplitude = amplitudeMs;
        spell->_spellSpecific = SPELL_SPECIFIC_NORMAL;
        return OwnSpell(std::move(spell));
    }

    SpellInfo* BuildSchoolAbsorbSpell(uint32 id, int32 amount, uint32 schoolMask, uint32 familyName = SPELLFAMILY_GENERIC,
                                      uint32 category = 0, uint32 iconId = 0)
    {
        auto spell = SpellInfoBuilder()
            .WithId(id)
            .WithSpellFamilyName(familyName)
            .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_SCHOOL_ABSORB)
            .WithEffectBasePoints(EFFECT_0, amount - 1)
            .WithEffectDieSides(EFFECT_0, 1)
            .WithEffectMiscValue(EFFECT_0, static_cast<int32>(schoolMask))
            .BuildUnique();
        spell->CategoryEntry = nullptr;
        spell->SpellIconID = iconId;
        spell->_spellSpecific = SPELL_SPECIFIC_NORMAL;

        if (category != 0)
        {
            _ownedCategories.push_back(std::make_unique<SpellCategoryEntry>());
            _ownedCategories.back()->Id = category;
            spell->CategoryEntry = _ownedCategories.back().get();
        }

        return OwnSpell(std::move(spell));
    }

    void AttachPeriodicScript(Aura* aura, uint32* tickCount, bool removeOnFirstTick = false)
    {
        static std::string scriptName = "CountingPeriodicScript";
        auto* script = new CountingPeriodicScript(tickCount, removeOnFirstTick);
        script->_Init(&scriptName, aura->GetId());
        script->Register();
        ASSERT_TRUE(script->_Load(aura));
        aura->m_loadedScripts.push_back(script);
    }

    std::unique_ptr<FastpathTestCreature> Owner;
    std::unique_ptr<FastpathTestCreature> Attacker;
    bool AttackerRegisteredInMap = false;

private:
    std::vector<std::unique_ptr<FastpathTestCreature>> _extraCreatures;
    std::vector<std::unique_ptr<SpellInfo>> _ownedSpells;
    std::vector<std::unique_ptr<SpellCategoryEntry>> _ownedCategories;
};
}

// cppcheck-suppress syntaxError
TEST_F(AuraUpdateFastpathTest, NonPeriodicAuraExpiresAndSupportsDynamicSetPeriodic)
{
    SpellInfo* nonPeriodicSpell = OwnSpell(SpellInfoBuilder()
        .WithId(TEST_BASE_SPELL_ID + 1)
        .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_DUMMY)
        .BuildUnique());
    nonPeriodicSpell->_spellSpecific = SPELL_SPECIFIC_NORMAL;

    Aura* aura = Owner->AddAura(nonPeriodicSpell, 1, Owner.get());
    ASSERT_NE(aura, nullptr);
    EXPECT_FALSE(aura->IsChanneled());
    aura->SetMaxDuration(2000);
    aura->SetDuration(2000);

    // Advance without expiring
    Owner->RunUpdateSpells(1000);
    ASSERT_FALSE(aura->IsRemoved());
    EXPECT_EQ(aura->GetDuration(), 1000);

    // Advance to expiry
    Owner->RunUpdateSpells(1000);
    EXPECT_FALSE(Owner->HasAura(nonPeriodicSpell->Id));

    // Periodic aura with dynamic SetPeriodic(false) stops ticking and SetPeriodic(true) resumes ticking
    SpellInfo* periodicSpell = BuildPeriodicDummySpell(TEST_BASE_SPELL_ID + 2, 1000);
    Aura* periodicAura = Owner->AddAura(periodicSpell, 1, Owner.get());
    ASSERT_NE(periodicAura, nullptr);
    periodicAura->SetMaxDuration(5000);
    periodicAura->SetDuration(5000);

    uint32 ticks = 0;
    AttachPeriodicScript(periodicAura, &ticks);

    Owner->RunUpdateSpells(1000);
    EXPECT_EQ(ticks, 1u);

    AuraEffect* eff = periodicAura->GetEffect(EFFECT_0);
    ASSERT_NE(eff, nullptr);
    eff->SetPeriodic(false);
    Owner->RunUpdateSpells(1000);
    EXPECT_EQ(ticks, 1u);

    eff->SetPeriodic(true);
    Owner->RunUpdateSpells(1000);
    EXPECT_EQ(ticks, 2u);
}

TEST_F(AuraUpdateFastpathTest, ChanneledAuraFlagAndMissingCasterCancel)
{
    SpellInfo* channeledSpell = BuildPeriodicDummySpell(TEST_BASE_SPELL_ID + 3, 1000, SPELL_ATTR1_IS_CHANNELED);
    GetTestMap()->GetObjectsStore().Insert<Creature>(Attacker->GetGUID(), Attacker.get());
    AttackerRegisteredInMap = true;

    Aura* aura = Attacker->AddAura(channeledSpell, 1, Owner.get());
    ASSERT_NE(aura, nullptr);
    EXPECT_TRUE(aura->IsChanneled());
    aura->SetMaxDuration(5000);
    aura->SetDuration(5000);

    // While caster is present in the map object store, channeled aura stays active
    Owner->RunUpdateSpells(200);
    EXPECT_TRUE(Owner->HasAura(channeledSpell->Id));

    // When remote caster leaves the map, _UpdateSpells cancels the channeled aura via Aura::IsChanneled()
    GetTestMap()->GetObjectsStore().Remove<Creature>(Attacker->GetGUID());
    AttackerRegisteredInMap = false;
    Owner->RunUpdateSpells(200);
    EXPECT_FALSE(Owner->HasAura(channeledSpell->Id));
}

TEST_F(AuraUpdateFastpathTest, SingleTargetPeriodicTickAndSelfRemovalReentrancy)
{
    SpellInfo* periodicSpell = BuildPeriodicDummySpell(TEST_BASE_SPELL_ID + 4, 1000);
    Aura* aura = Owner->AddAura(periodicSpell, 1, Owner.get());
    ASSERT_NE(aura, nullptr);
    aura->SetMaxDuration(3000);
    aura->SetDuration(3000);

    uint32 ticks = 0;
    AttachPeriodicScript(aura, &ticks);

    // Non-ticking updates advance timer cleanly without firing
    Owner->RunUpdateSpells(400);
    EXPECT_EQ(ticks, 0u);
    Owner->RunUpdateSpells(500);
    EXPECT_EQ(ticks, 0u);

    // First tick fires at 1000ms
    Owner->RunUpdateSpells(100);
    EXPECT_EQ(ticks, 1u);

    // Large diff triggers remaining 2 ticks up to totalTicks (3)
    Owner->RunUpdateSpells(2000);
    EXPECT_EQ(ticks, 3u);
    EXPECT_FALSE(Owner->HasAura(periodicSpell->Id));

    // Re-entrancy: single-target periodic tick removes its own aura during PeriodicTick
    SpellInfo* selfRemoveSpell = BuildPeriodicDummySpell(TEST_BASE_SPELL_ID + 5, 1000);
    Aura* selfRemoveAura = Owner->AddAura(selfRemoveSpell, 1, Owner.get());
    ASSERT_NE(selfRemoveAura, nullptr);
    selfRemoveAura->SetMaxDuration(5000);
    selfRemoveAura->SetDuration(5000);

    uint32 removeTicks = 0;
    AttachPeriodicScript(selfRemoveAura, &removeTicks, true);

    Owner->RunUpdateSpells(2500);
    EXPECT_EQ(removeTicks, 1u);
    EXPECT_FALSE(Owner->HasAura(selfRemoveSpell->Id));
}

TEST_F(AuraUpdateFastpathTest, MultiTargetPeriodicTickStackAndHeapPaths)
{
    // Test stack snapshot path (2..32 targets)
    SpellInfo* spellSmall = BuildPeriodicDummySpell(TEST_BASE_SPELL_ID + 6, 1000);
    Aura* auraSmall = Aura::TryCreate(spellSmall, 1, Owner.get(), Owner.get());
    ASSERT_NE(auraSmall, nullptr);
    auraSmall->SetMaxDuration(5000);
    auraSmall->SetDuration(5000);
    auraSmall->ApplyForTargets();

    FastpathTestCreature* extra1 = SpawnExtraCreature(91510, TEST_FACTION_HOSTILE_TO_MONSTERS, 2.0f, 0.0f);
    FastpathTestCreature* extra2 = SpawnExtraCreature(91511, TEST_FACTION_HOSTILE_TO_MONSTERS, 3.0f, 0.0f);
    extra1->_CreateAuraApplication(auraSmall, 1);
    extra1->_ApplyAura(auraSmall->GetApplicationOfTarget(extra1->GetGUID()), 1);
    // extra2 has the application created with effect mask 0 (must not tick)
    extra2->_CreateAuraApplication(auraSmall, 0);

    uint32 smallTicks = 0;
    AttachPeriodicScript(auraSmall, &smallTicks);

    auraSmall->GetEffect(EFFECT_0)->Update(1000, Owner.get());
    EXPECT_EQ(smallTicks, 2u);

    // Test heap fallback path (>32 targets)
    SpellInfo* spellLarge = BuildPeriodicDummySpell(TEST_BASE_SPELL_ID + 7, 1000);
    Aura* auraLarge = Aura::TryCreate(spellLarge, 1, Owner.get(), Owner.get());
    ASSERT_NE(auraLarge, nullptr);
    auraLarge->SetMaxDuration(5000);
    auraLarge->SetDuration(5000);
    auraLarge->ApplyForTargets();

    for (uint32 i = 0; i < 35; ++i)
    {
        FastpathTestCreature* target = SpawnExtraCreature(91600 + i, TEST_FACTION_HOSTILE_TO_MONSTERS, float(i + 1), 1.0f);
        target->_CreateAuraApplication(auraLarge, 1);
        target->_ApplyAura(auraLarge->GetApplicationOfTarget(target->GetGUID()), 1);
    }

    uint32 largeTicks = 0;
    AttachPeriodicScript(auraLarge, &largeTicks);

    auraLarge->GetEffect(EFFECT_0)->Update(1000, Owner.get());
    EXPECT_EQ(largeTicks, 36u);
}

TEST_F(AuraUpdateFastpathTest, AbsorbAuraOrderPredSatisfiesStrictWeakOrdering)
{
    // Build spells covering all 7 priority tiers plus duplicates within each tier
    SpellInfo* mageWard1 = BuildSchoolAbsorbSpell(TEST_BASE_SPELL_ID + 10, 100, SPELL_SCHOOL_MASK_ALL, SPELLFAMILY_MAGE, 56);
    SpellInfo* warlockWard = BuildSchoolAbsorbSpell(TEST_BASE_SPELL_ID + 11, 100, SPELL_SCHOOL_MASK_ALL, SPELLFAMILY_WARLOCK, 56);
    SpellInfo* sacredShield1 = BuildSchoolAbsorbSpell(58597, 100, SPELL_SCHOOL_MASK_ALL);
    SpellInfo* sacredShield2 = BuildSchoolAbsorbSpell(58597, 100, SPELL_SCHOOL_MASK_ALL);
    SpellInfo* felBlossom = BuildSchoolAbsorbSpell(28527, 100, SPELL_SCHOOL_MASK_ALL);
    SpellInfo* divineAegis1 = BuildSchoolAbsorbSpell(47753, 100, SPELL_SCHOOL_MASK_ALL);
    SpellInfo* divineAegis2 = BuildSchoolAbsorbSpell(47753, 100, SPELL_SCHOOL_MASK_ALL);
    SpellInfo* iceBarrier = BuildSchoolAbsorbSpell(TEST_BASE_SPELL_ID + 12, 100, SPELL_SCHOOL_MASK_ALL, SPELLFAMILY_MAGE, 471);
    SpellInfo* sacrifice = BuildSchoolAbsorbSpell(TEST_BASE_SPELL_ID + 13, 100, SPELL_SCHOOL_MASK_ALL, SPELLFAMILY_WARLOCK, 0, 693);
    SpellInfo* genericShield1 = BuildSchoolAbsorbSpell(TEST_BASE_SPELL_ID + 14, 100, SPELL_SCHOOL_MASK_ALL);
    SpellInfo* genericShield2 = BuildSchoolAbsorbSpell(TEST_BASE_SPELL_ID + 15, 100, SPELL_SCHOOL_MASK_ALL);

    std::vector<SpellInfo*> spells = {
        genericShield1, sacrifice, iceBarrier, divineAegis1, felBlossom, sacredShield1,
        mageWard1, warlockWard, sacredShield2, divineAegis2, genericShield2
    };

    std::vector<AuraEffect*> effects;
    for (SpellInfo* spell : spells)
    {
        Aura* aura = Aura::TryCreate(spell, 1, Owner.get(), Owner.get());
        ASSERT_NE(aura, nullptr);
        aura->ApplyForTargets();
        effects.push_back(aura->GetEffect(EFFECT_0));
    }

    Acore::AbsorbAuraOrderPred pred;

    // 1. Irreflexivity & asymmetry
    for (std::size_t i = 0; i < effects.size(); ++i)
    {
        EXPECT_FALSE(pred(effects[i], effects[i]));

        for (std::size_t j = 0; j < effects.size(); ++j)
        {
            if (pred(effects[i], effects[j]))
            {
                EXPECT_FALSE(pred(effects[j], effects[i]));
            }
        }
    }

    // 2. Transitivity and transitivity of equivalence
    auto equiv = [&](AuraEffect const* a, AuraEffect const* b) { return !pred(a, b) && !pred(b, a); };
    for (AuraEffect const* a : effects)
    {
        for (AuraEffect const* b : effects)
        {
            for (AuraEffect const* c : effects)
            {
                if (pred(a, b) && pred(b, c))
                {
                    EXPECT_TRUE(pred(a, c));
                }

                if (equiv(a, b) && equiv(b, c))
                {
                    EXPECT_TRUE(equiv(a, c));
                }
            }
        }
    }

    // 3. std::sort produces exact tier order without UB
    std::sort(effects.begin(), effects.end(), pred);
    EXPECT_TRUE(std::is_sorted(effects.begin(), effects.end(), pred));
    EXPECT_EQ(effects[0]->GetSpellInfo()->GetCategory(), 56u);
    EXPECT_EQ(effects[1]->GetSpellInfo()->GetCategory(), 56u);
    EXPECT_EQ(effects[2]->GetId(), 58597u);
    EXPECT_EQ(effects[3]->GetId(), 58597u);
    EXPECT_EQ(effects[4]->GetId(), 28527u);
    EXPECT_EQ(effects[5]->GetId(), 47753u);
    EXPECT_EQ(effects[6]->GetId(), 47753u);
    EXPECT_EQ(effects[7]->GetSpellInfo()->GetCategory(), 471u);
    EXPECT_EQ(effects[8]->GetSpellInfo()->SpellIconID, 693u);
}

TEST_F(AuraUpdateFastpathTest, CalcAbsorbResistZeroSingleMultiAndOverflowShields)
{
    // 0 shields: damage untouched
    DamageInfo dmgZero(Attacker.get(), Owner.get(), 500, nullptr, SPELL_SCHOOL_MASK_NORMAL, DIRECT_DAMAGE);
    Unit::CalcAbsorbResist(dmgZero);
    EXPECT_EQ(dmgZero.GetDamage(), 500u);
    EXPECT_EQ(dmgZero.GetAbsorb(), 0u);

    // 1 shield: fast path partial absorb then full depletion & removal
    SpellInfo* singleShield = BuildSchoolAbsorbSpell(TEST_BASE_SPELL_ID + 20, 300, SPELL_SCHOOL_MASK_NORMAL);
    Aura* singleAura = Owner->AddAura(singleShield, 1, Owner.get());
    ASSERT_NE(singleAura, nullptr);

    DamageInfo dmgPart(Attacker.get(), Owner.get(), 100, nullptr, SPELL_SCHOOL_MASK_NORMAL, DIRECT_DAMAGE);
    Unit::CalcAbsorbResist(dmgPart);
    EXPECT_EQ(dmgPart.GetAbsorb(), 100u);
    EXPECT_EQ(dmgPart.GetDamage(), 0u);
    EXPECT_TRUE(Owner->HasAura(singleShield->Id));
    EXPECT_EQ(singleAura->GetEffect(EFFECT_0)->GetAmount(), 200);

    DamageInfo dmgBreak(Attacker.get(), Owner.get(), 350, nullptr, SPELL_SCHOOL_MASK_NORMAL, DIRECT_DAMAGE);
    Unit::CalcAbsorbResist(dmgBreak);
    EXPECT_EQ(dmgBreak.GetAbsorb(), 200u);
    EXPECT_EQ(dmgBreak.GetDamage(), 150u);
    EXPECT_FALSE(Owner->HasAura(singleShield->Id));

    // Multi-shield stack path (3 shields): consumed in strict priority order (Ward -> Sacred Shield -> Generic)
    SpellInfo* genericShield = BuildSchoolAbsorbSpell(TEST_BASE_SPELL_ID + 21, 100, SPELL_SCHOOL_MASK_NORMAL);
    SpellInfo* sacredShield = BuildSchoolAbsorbSpell(58597, 100, SPELL_SCHOOL_MASK_NORMAL);
    SpellInfo* wardShield = BuildSchoolAbsorbSpell(TEST_BASE_SPELL_ID + 22, 100, SPELL_SCHOOL_MASK_NORMAL, SPELLFAMILY_MAGE, 56);

    Owner->AddAura(genericShield, 1, Owner.get());
    Owner->AddAura(sacredShield, 1, Owner.get());
    Owner->AddAura(wardShield, 1, Owner.get());

    DamageInfo dmgOrder(Attacker.get(), Owner.get(), 150, nullptr, SPELL_SCHOOL_MASK_NORMAL, DIRECT_DAMAGE);
    Unit::CalcAbsorbResist(dmgOrder);
    EXPECT_EQ(dmgOrder.GetAbsorb(), 150u);
    EXPECT_EQ(dmgOrder.GetDamage(), 0u);
    EXPECT_FALSE(Owner->HasAura(wardShield->Id));
    EXPECT_TRUE(Owner->HasAura(sacredShield->Id));
    EXPECT_EQ(Owner->GetAuraEffect(sacredShield->Id, EFFECT_0)->GetAmount(), 50);
    EXPECT_TRUE(Owner->HasAura(genericShield->Id));
    EXPECT_EQ(Owner->GetAuraEffect(genericShield->Id, EFFECT_0)->GetAmount(), 100);

    Owner->RemoveAllAuras();
    Owner->RunUpdateSpells(50);

    // >8 shields (heap fallback path): 10 generic shields of 50 each = 500 absorb
    for (uint32 i = 0; i < 10; ++i)
    {
        SpellInfo* shield = BuildSchoolAbsorbSpell(TEST_BASE_SPELL_ID + 30 + i, 50, SPELL_SCHOOL_MASK_NORMAL);
        ASSERT_NE(Owner->AddAura(shield, 1, Owner.get()), nullptr);
    }

    DamageInfo dmgMany(Attacker.get(), Owner.get(), 475, nullptr, SPELL_SCHOOL_MASK_NORMAL, DIRECT_DAMAGE);
    Unit::CalcAbsorbResist(dmgMany);
    EXPECT_EQ(dmgMany.GetAbsorb(), 475u);
    EXPECT_EQ(dmgMany.GetDamage(), 0u);
}

TEST_F(AuraUpdateFastpathTest, GridNotifierDistanceFirstParity)
{
    FastpathTestCreature* nearEnemy = SpawnExtraCreature(91520, TEST_FACTION_HOSTILE_TO_ALL, 8.0f, 0.0f);
    FastpathTestCreature* farEnemy = SpawnExtraCreature(91521, TEST_FACTION_HOSTILE_TO_ALL, 40.0f, 0.0f);
    FastpathTestCreature* deadEnemy = SpawnExtraCreature(91522, TEST_FACTION_HOSTILE_TO_ALL, 4.0f, 0.0f);
    deadEnemy->SetAlive(false);

    FastpathTestCreature* nearAlly = SpawnExtraCreature(91523, TEST_FACTION_HOSTILE_TO_MONSTERS, 6.0f, 0.0f);
    FastpathTestCreature* farAlly = SpawnExtraCreature(91524, TEST_FACTION_HOSTILE_TO_MONSTERS, 35.0f, 0.0f);

    Acore::AnyAoETargetUnitInObjectRangeCheck aoeCheck(Owner.get(), Owner.get(), 15.0f);
    EXPECT_TRUE(aoeCheck(nearEnemy));
    EXPECT_FALSE(aoeCheck(farEnemy));
    EXPECT_FALSE(aoeCheck(deadEnemy));
    EXPECT_FALSE(aoeCheck(nearAlly));

    Acore::AnyGroupedUnitInObjectRangeCheck groupCheck(Owner.get(), Owner.get(), 15.0f, true);
    EXPECT_FALSE(groupCheck(nearEnemy));
    EXPECT_FALSE(groupCheck(farAlly));
    EXPECT_FALSE(groupCheck(deadEnemy));
    // Uncontrolled same-faction creatures are treated as grouped in range by Unit::IsInRaidWith
    EXPECT_TRUE(groupCheck(nearAlly));
}

TEST_F(AuraUpdateFastpathTest, AddUnitTargetMultiEffectParity)
{
    SpellInfo* multiEffectSpell = OwnSpell(SpellInfoBuilder()
        .WithId(TEST_BASE_SPELL_ID + 50)
        .WithAttributesEx3(SPELL_ATTR3_ALWAYS_HIT)
        .WithEffect(EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE, SPELL_AURA_NONE)
        .WithEffect(EFFECT_1, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_DUMMY)
        .WithEffect(EFFECT_2, SPELL_EFFECT_SCHOOL_DAMAGE, SPELL_AURA_NONE)
        .BuildUnique());
    multiEffectSpell->_spellSpecific = SPELL_SPECIFIC_NORMAL;

    // Adding with full 3-effect mask selects all 3 valid effects with single default LOS evaluation
    FastpathTestSpell spellAll(Owner.get(), multiEffectSpell, TRIGGERED_NONE);
    spellAll.AddUnitTarget(Attacker.get(), MAX_EFFECT_MASK, false, true);
    TargetInfo const* infoAll = spellAll.GetTargetInfo(Attacker->GetGUID());
    ASSERT_NE(infoAll, nullptr);
    EXPECT_EQ(infoAll->effectMask, uint8(MAX_EFFECT_MASK));

    // Adding with partial effect mask (only effect 0 and 2) preserves exact bitmask without touching effect 1
    FastpathTestSpell spellPartial(Owner.get(), multiEffectSpell, TRIGGERED_NONE);
    spellPartial.AddUnitTarget(Attacker.get(), (1u << EFFECT_0) | (1u << EFFECT_2), false, true);
    TargetInfo const* infoPartial = spellPartial.GetTargetInfo(Attacker->GetGUID());
    ASSERT_NE(infoPartial, nullptr);
    EXPECT_EQ(infoPartial->effectMask, uint8((1u << EFFECT_0) | (1u << EFFECT_2)));
}
