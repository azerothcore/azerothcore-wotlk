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
#include "CharmInfo.h"
#include "DBCStores.h"
#include "GameTime.h"
#include "MovementGenerator.h"
#include "ObjectAccessor.h"
#include "Pet.h"
#include "PetAI.h"
#include "Spell.h"
#include "SpellAuras.h"
#include "SpellHistory.h"
#include "SpellInfoTestHelper.h"
#include "SpellMgr.h"
#include "IntegrationTestFixture.h"
#include "gtest/gtest.h"
#include <initializer_list>
#include <memory>
#include <utility>
#include <vector>

namespace
{
constexpr uint32 TEST_DISPLAY_ID = 907302;
constexpr uint32 TEST_BUFF_ID = 907303;
constexpr uint32 TEST_DEBUFF_ID = 907304;
constexpr uint32 TEST_VICTIM_ENTRY = 907305;
constexpr uint32 TEST_SPELL_GROUP = 9201;

// Line of sight and collision checks need a model
void SetTestModel(Unit* unit)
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

    unit->SetNativeDisplayId(TEST_DISPLAY_ID);
    unit->SetDisplayId(TEST_DISPLAY_ID);
}

class TestAutoCastPet : public Pet
{
public:
    explicit TestAutoCastPet(Player* owner) : Pet(owner, SUMMON_PET) { }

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
        GetCharmInfo()->SetPetNumber(guidLow, false);
    }
};

class PetAutoCastAITest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        GameTime::UpdateGameTimers(); // a cancelled global cooldown must lie in the past
        if (!sMovementGeneratorRegistry->HasItem(IDLE_MOTION_TYPE))
            (new IdleMovementFactory())->RegisterSelf();

        _range.RangeMax[0] = _range.RangeMax[1] = 30.0f;
        _duration.Duration[0] = _duration.Duration[1] = _duration.Duration[2] = -1;

        Owner = CreateTestPlayer(90731, "AutoCaster");
        SetTestModel(Owner);
        Owner->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
        Owner->SetMaxHealth(1000);
        Owner->SetHealth(1000);

        _petTemplate = std::make_unique<CreatureTemplate>();
        CastingPet = new TestAutoCastPet(Owner);
        CastingPet->ForceInitValues(90732, _petTemplate.get());
        CastingPet->SetMap(GetTestMap());
        GetTestMap()->GetObjectsStore().Insert<Creature>(CastingPet->GetGUID(), CastingPet);
        CastingPet->AddToWorld();
        SetTestModel(CastingPet);
        CastingPet->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
        CastingPet->SetMaxHealth(1000);
        CastingPet->SetHealth(1000);
        CastingPet->SetOwnerGUID(Owner->GetGUID());
        CastingPet->SetReactState(REACT_DEFENSIVE);
        CastingPet->GetCharmInfo()->SetCommandState(COMMAND_FOLLOW);
        Owner->SetPetGUID(CastingPet->GetGUID());
        ObjectAccessor::AddObject<Player>(Owner);
        CastingPet->GetMotionMaster()->Initialize();
        CastingPet->AIM_Initialize(new PetAI(CastingPet));
    }

    void TearDown() override
    {
        CastingPet->AttackStop();
        CastingPet->GetCombatManager().EndAllCombat();
        CastingPet->RemoveAllAuras();
        Owner->RemoveAllAuras();
        CastingPet->InterruptSpell(CURRENT_GENERIC_SPELL);
        CastingPet->m_Events.KillAllEvents(true);
        ObjectAccessor::RemoveObject<Player>(Owner);
        Owner->SetPetGUID(ObjectGuid::Empty);
        GetTestMap()->GetObjectsStore().Remove<Creature>(CastingPet->GetGUID());
        CastingPet->RemoveFromWorld();
        delete CastingPet;
        CastingPet = nullptr;

        sSpellMgr->SetSpellInfoForTest(TEST_BUFF_ID, nullptr);
        sSpellMgr->SetSpellInfoForTest(TEST_DEBUFF_ID, nullptr);

        IntegrationTestFixture::TearDown();
    }

    SpellInfo const* AddAutoSpell(uint32 spellId, Targets target, bool positive)
    {
        SpellInfo* info = SpellInfoBuilder()
            .WithId(spellId)
            .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_DUMMY)
            .WithEffectImplicitTargets(EFFECT_0, target)
            .Build();
        info->RangeEntry = &_range;
        info->DurationEntry = &_duration;
        info->ExplicitTargetMask = TARGET_FLAG_UNIT;
        if (!positive)
        {
            info->AttributesCu |= SPELL_ATTR0_CU_NEGATIVE_EFF0;
            info->AttributesEx3 |= SPELL_ATTR3_ALWAYS_HIT;
        }

        sSpellMgr->SetSpellInfoForTest(spellId, info);
        CastingPet->m_autospells.push_back(spellId);
        return info;
    }

    void Tick()
    {
        // The last instant spell stays referenced until a unit update, which these tests do not run
        CastingPet->InterruptSpell(CURRENT_GENERIC_SPELL);
        CastingPet->AI()->UpdateAI(1);
        CastingPet->m_Events.Update(1);

        // Game time stands still in tests, the pet's global cooldown would never end
        for (uint32 spellId : CastingPet->m_autospells)
            CastingPet->GetSpellHistory()->CancelGlobalCooldown(sSpellMgr->GetSpellInfo(spellId));
    }

    TestPlayer* Owner = nullptr;
    TestAutoCastPet* CastingPet = nullptr;

private:
    std::unique_ptr<CreatureTemplate> _petTemplate;
    SpellRangeEntry _range{};
    SpellDurationEntry _duration{};
};

// The check made before a Spell is built must give the same answer as CanAutoCast
class PetAutoCastCheckTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        _range.RangeMax[0] = _range.RangeMax[1] = 30.0f;
        _duration.Duration[0] = _duration.Duration[1] = _duration.Duration[2] = -1;

        Caster = CreateAutoCaster(90741);
        Caster->AddUnitTypeMask(UNIT_MASK_MINION);
        Ally = CreateAutoCaster(90742);
    }

    void TearDown() override
    {
        for (TestCreature* creature : _creatures)
        {
            creature->RemoveAllAuras();
            GetTestMap()->GetObjectsStore().Remove<Creature>(creature->GetGUID());
        }

        _creatures.clear();
        sSpellMgr->LoadSpellGroupStackRulesForTest({});
        sSpellMgr->LoadSpellGroupsForTest({});
        for (uint32 spellId : _spellIds)
            sSpellMgr->SetSpellInfoForTest(spellId, nullptr);

        _spellIds.clear();
        IntegrationTestFixture::TearDown();
    }

    TestCreature* CreateAutoCaster(ObjectGuid::LowType guidLow)
    {
        TestCreature* creature = CreateTestCreature(guidLow, guidLow, TEST_FACTION_HOSTILE_TO_MONSTERS);
        GetTestMap()->GetObjectsStore().Insert<Creature>(creature->GetGUID(), creature);
        SetTestModel(creature);
        _creatures.push_back(creature);
        return creature;
    }

    SpellInfo* BuildSpell(uint32 spellId, Targets target = TARGET_UNIT_TARGET_ANY,
                          SpellEffects effect = SPELL_EFFECT_APPLY_AURA, int32 amount = 0)
    {
        SpellInfo* info = SpellInfoBuilder()
            .WithId(spellId)
            .WithEffect(EFFECT_0, effect, SPELL_AURA_DUMMY)
            .WithEffectImplicitTargets(EFFECT_0, target)
            .Build();
        info->Effects[EFFECT_0].BasePoints = amount;
        info->RangeEntry = &_range;
        info->DurationEntry = &_duration;
        if (target != TARGET_UNIT_CASTER)
            info->ExplicitTargetMask = TARGET_FLAG_UNIT;

        sSpellMgr->SetSpellInfoForTest(spellId, info);
        _spellIds.push_back(spellId);
        return info;
    }

    static void GroupSpells(SpellGroupStackRule rule, std::initializer_list<uint32> spellIds)
    {
        std::vector<std::pair<uint32, int32>> entries;
        for (uint32 spellId : spellIds)
            entries.emplace_back(TEST_SPELL_GROUP, int32(spellId));

        sSpellMgr->LoadSpellGroupsForTest(entries);
        sSpellMgr->LoadSpellGroupStackRulesForTest({ { TEST_SPELL_GROUP, uint8(rule) } });
    }

    void ExpectAutoCast(SpellInfo const* info, Unit* target, bool expected)
    {
        EXPECT_EQ(Spell::PreCheckAutoCast(info, Caster, target), expected);

        Spell spell(Caster, info, TRIGGERED_NONE);
        EXPECT_EQ(spell.CanAutoCast(target), expected);
    }

    TestCreature* Caster = nullptr;
    TestCreature* Ally = nullptr;

private:
    std::vector<TestCreature*> _creatures;
    std::vector<uint32> _spellIds;
    SpellRangeEntry _range{};
    SpellDurationEntry _duration{};
};
}

TEST_F(PetAutoCastAITest, BuffsTheNextAllyThatLacksTheAura)
{
    AddAutoSpell(TEST_BUFF_ID, TARGET_UNIT_TARGET_ALLY, true);

    Tick();
    EXPECT_TRUE(Owner->HasAura(TEST_BUFF_ID));
    EXPECT_FALSE(CastingPet->HasAura(TEST_BUFF_ID));

    Tick();
    EXPECT_TRUE(CastingPet->HasAura(TEST_BUFF_ID));

    Owner->RemoveAurasDueToSpell(TEST_BUFF_ID);
    Tick();
    EXPECT_TRUE(Owner->HasAura(TEST_BUFF_ID));
}

TEST_F(PetAutoCastAITest, CastsNothingWhileEveryAllyHasTheBuff)
{
    SpellInfo const* buff = AddAutoSpell(TEST_BUFF_ID, TARGET_UNIT_TARGET_ALLY, true);
    ASSERT_NE(Owner->AddAura(buff, MAX_EFFECT_MASK, Owner), nullptr);
    ASSERT_NE(Owner->AddAura(buff, MAX_EFFECT_MASK, CastingPet), nullptr);

    Tick();
    EXPECT_EQ(CastingPet->GetCurrentSpell(CURRENT_GENERIC_SPELL), nullptr);
}

TEST_F(PetAutoCastAITest, DebuffsTheVictimOnlyWhileItLacksTheAura)
{
    TestCreature* victim = CreateTestCreature(90733, TEST_VICTIM_ENTRY, TEST_FACTION_HOSTILE_TO_ALL);
    SetTestModel(victim);
    GetTestMap()->GetObjectsStore().Insert<Creature>(victim->GetGUID(), victim);
    AddAutoSpell(TEST_DEBUFF_ID, TARGET_UNIT_TARGET_ENEMY, false);
    // A staying pet neither chases nor swings here, only the autocast runs
    CastingPet->GetCharmInfo()->SetCommandState(COMMAND_STAY);
    ASSERT_TRUE(CastingPet->Attack(victim, false));

    Tick();
    EXPECT_TRUE(victim->HasAura(TEST_DEBUFF_ID));

    Tick();
    EXPECT_EQ(CastingPet->GetCurrentSpell(CURRENT_GENERIC_SPELL), nullptr);

    victim->RemoveAurasDueToSpell(TEST_DEBUFF_ID);
    Tick();
    EXPECT_TRUE(victim->HasAura(TEST_DEBUFF_ID));

    CastingPet->AttackStop();
    victim->RemoveAllAuras();
    GetTestMap()->GetObjectsStore().Remove<Creature>(victim->GetGUID());
}

TEST_F(PetAutoCastCheckTest, AuraAlreadyOnTheTargetIsNotCastAgain)
{
    SpellInfo* buff = BuildSpell(907310);
    ExpectAutoCast(buff, Ally, true);

    ASSERT_NE(Caster->AddAura(buff, MAX_EFFECT_MASK, Ally), nullptr);
    ExpectAutoCast(buff, Ally, false);
}

TEST_F(PetAutoCastCheckTest, StackingAuraIsCastUpToItsMaximum)
{
    SpellInfo* debuff = BuildSpell(907311);
    debuff->StackAmount = 2;
    Aura* aura = Caster->AddAura(debuff, MAX_EFFECT_MASK, Ally);
    ASSERT_NE(aura, nullptr);
    ExpectAutoCast(debuff, Ally, true);

    aura->SetStackAmount(2);
    ExpectAutoCast(debuff, Ally, false);
}

TEST_F(PetAutoCastCheckTest, DirectDamageIsNotHeldBackByItsOwnOrAStrongerDebuff)
{
    SpellInfo* spit = BuildSpell(907312);
    spit->Effects[EFFECT_1].Effect = SPELL_EFFECT_SCHOOL_DAMAGE;
    spit->Effects[EFFECT_1].TargetA = SpellImplicitTargetInfo(TARGET_UNIT_TARGET_ANY);
    SpellInfo* sunder = BuildSpell(907313, TARGET_UNIT_TARGET_ANY, SPELL_EFFECT_APPLY_AURA, 20);
    SpellInfo* weak = BuildSpell(907320);
    GroupSpells(SPELL_GROUP_STACK_RULE_EXCLUSIVE_HIGHEST, { spit->Id, sunder->Id, weak->Id });

    ASSERT_NE(Caster->AddAura(spit, MAX_EFFECT_MASK, Ally), nullptr);
    ExpectAutoCast(spit, Ally, true);

    ASSERT_NE(Caster->AddAura(sunder, MAX_EFFECT_MASK, Ally), nullptr);
    ExpectAutoCast(spit, Ally, true);

    // The same group does hold back a weaker spell without direct damage
    ExpectAutoCast(weak, Ally, false);
}

TEST_F(PetAutoCastCheckTest, ExclusiveGroupBlocksTheCast)
{
    SpellInfo* buff = BuildSpell(907314);
    SpellInfo* other = BuildSpell(907315);
    GroupSpells(SPELL_GROUP_STACK_RULE_EXCLUSIVE, { buff->Id, other->Id });
    ExpectAutoCast(buff, Ally, true);

    ASSERT_NE(Ally->AddAura(other, MAX_EFFECT_MASK, Ally), nullptr);
    ExpectAutoCast(buff, Ally, false);
}

// Fel Intelligence: a stronger buff on the pet must not keep it from buffing the party
TEST_F(PetAutoCastCheckTest, StrongerBuffOnThePetDoesNotBlockItsAreaAura)
{
    SpellInfo* intelligence = BuildSpell(907316, TARGET_UNIT_CASTER, SPELL_EFFECT_APPLY_AREA_AURA_PARTY, 10);
    SpellInfo* spirit = BuildSpell(907317, TARGET_UNIT_TARGET_ANY, SPELL_EFFECT_APPLY_AURA, 20);
    GroupSpells(SPELL_GROUP_STACK_RULE_EXCLUSIVE_SAME_EFFECT, { intelligence->Id, spirit->Id });
    ASSERT_NE(Caster->AddAura(spirit, MAX_EFFECT_MASK, Caster), nullptr);
    ASSERT_NE(Ally->AddAura(spirit, MAX_EFFECT_MASK, Ally), nullptr);

    ExpectAutoCast(intelligence, Caster, true);
    ExpectAutoCast(intelligence, Ally, false);
}

TEST_F(PetAutoCastCheckTest, SameCasterRuleUsesTheControllerForSpellsItOriginates)
{
    TestCreature* owner = CreateAutoCaster(90743);
    Caster->SetOwnerGUID(owner->GetGUID());
    SpellInfo* buff = BuildSpell(907318);
    SpellInfo* other = BuildSpell(907319);
    GroupSpells(SPELL_GROUP_STACK_RULE_EXCLUSIVE_FROM_SAME_CASTER, { buff->Id, other->Id });
    ASSERT_NE(owner->AddAura(other, MAX_EFFECT_MASK, Ally), nullptr);
    ExpectAutoCast(buff, Ally, true);

    buff->AttributesEx6 |= SPELL_ATTR6_ORIGINATE_FROM_CONTROLLER;
    ExpectAutoCast(buff, Ally, false);
}

TEST_F(PetAutoCastCheckTest, LickYourWoundsWaitsForHalfHealth)
{
    SpellInfo* lick = BuildSpell(53426, TARGET_UNIT_CASTER);
    ExpectAutoCast(lick, Caster, false);

    Caster->SetHealth(Caster->GetMaxHealth() / 2);
    ExpectAutoCast(lick, Caster, true);
}

TEST_F(PetAutoCastCheckTest, RoarOfRecoveryWaitsForLowMana)
{
    SpellInfo* roar = BuildSpell(53517);
    Ally->setPowerType(POWER_MANA);
    Ally->SetMaxPower(POWER_MANA, 100);
    Ally->SetPower(POWER_MANA, 50);
    ExpectAutoCast(roar, Ally, false);

    Ally->SetPower(POWER_MANA, 20);
    ExpectAutoCast(roar, Ally, true);
}

TEST_F(PetAutoCastCheckTest, RoarOfSacrificeIsNotCastOutOfCombat)
{
    SpellInfo* roar = BuildSpell(53480);
    Ally->SetHealth(Ally->GetMaxHealth() / 10);
    ExpectAutoCast(roar, Ally, false);
}
