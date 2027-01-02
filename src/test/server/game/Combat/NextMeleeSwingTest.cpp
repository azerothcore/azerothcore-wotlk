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

#include "DBCStores.h"
#include "MovementGenerator.h"
#include "ObjectAccessor.h"
#include "Opcodes.h"
#include "Pet.h"
#include "PetAI.h"
#include "ScriptDefines/ServerScript.h"
#include "Spell.h"
#include "SpellHistory.h"
#include "SpellInfoTestHelper.h"
#include "SpellMgr.h"
#include "WorldConfig.h"
#include "WorldPacket.h"
// Last: the fixture opens the testing namespace, whose Optional and Field clash with those of the core headers
#include "IntegrationTestFixture.h"
#include <memory>
#include <vector>

/**
 * @file NextMeleeSwingTest.cpp
 * @brief Spells that go out with the next main hand swing
 *
 * SPELL_ATTR0_ON_NEXT_SWING_NO_DAMAGE (Heroic Strike) replaces the damage of the swing, SPELL_ATTR0_ON_NEXT_SWING
 * (Tendon Rip) leaves it. Both wait for the swing, and both tell the client the spell in the swing's
 * SMSG_ATTACKERSTATEUPDATE, right after SMSG_SPELL_GO. The second kind is cast at once if no swing at its target is
 * coming.
 */

namespace
{
constexpr uint32 NEXT_SWING_SPELL_ID = 907401;
constexpr uint32 CHANCE_AURA_SPELL_ID = 907402;
constexpr uint32 TEST_DISPLAY_ID = 907403;
constexpr uint32 VICTIM_ENTRY = 907404;
constexpr uint32 BYSTANDER_ENTRY = 907405;
constexpr uint32 OTHER_SPELL_ID = 907406;
constexpr uint32 SWINGS = 60;
constexpr uint32 ABSORB_FLAGS = HITINFO_FULL_ABSORB | HITINFO_PARTIAL_ABSORB;
constexpr uint32 RESIST_FLAGS = HITINFO_FULL_RESIST | HITINFO_PARTIAL_RESIST;

struct Swing
{
    bool AfterSpellGo = false;
    uint32 HitInfo = 0;
    ObjectGuid Victim;
    uint32 Damage = 0;
    uint8 State = 0;
    uint32 MeleeSpellId = 0;
};

class SwingCapture : public ServerScript
{
public:
    SwingCapture() : ServerScript("NextMeleeSwingCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (session != Session)
            return;

        if (packet.GetOpcode() == SMSG_SPELL_START)
            ++SpellStarts;
        else if (packet.GetOpcode() == SMSG_SPELL_GO)
            ++SpellGos;
        else if (packet.GetOpcode() == SMSG_ATTACKERSTATEUPDATE)
            Swings.push_back(Read(packet));

        LastOpcode = packet.GetOpcode();
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new SwingCapture();
    }

    static void Clear(WorldSession* session)
    {
        Session = session;
        Swings.clear();
        SpellStarts = 0;
        SpellGos = 0;
        LastOpcode = 0;
    }

    inline static SwingCapture* Instance = nullptr;
    inline static WorldSession* Session = nullptr;
    inline static std::vector<Swing> Swings;
    inline static uint32 SpellStarts = 0;
    inline static uint32 SpellGos = 0;
    inline static uint16 LastOpcode = 0;

private:
    // The fields in the order the client reads them
    static Swing Read(WorldPacket const& packet)
    {
        WorldPacket data(packet);
        Swing swing;
        swing.AfterSpellGo = LastOpcode == SMSG_SPELL_GO;
        ObjectGuid attacker;
        data >> swing.HitInfo >> attacker.ReadAsPacked() >> swing.Victim.ReadAsPacked() >> swing.Damage;
        data.read_skip<uint32>();                           // overkill
        uint8 const count = data.read<uint8>();
        data.read_skip(count * 12);
        if (swing.HitInfo & ABSORB_FLAGS)
            data.read_skip(count * 4);
        if (swing.HitInfo & RESIST_FLAGS)
            data.read_skip(count * 4);
        data >> swing.State;
        data.read_skip<uint32>();                           // attacker state
        data >> swing.MeleeSpellId;
        return swing;
    }
};

class TestAutocastPet : public Pet
{
public:
    explicit TestAutocastPet(Player* owner) : Pet(owner, HUNTER_PET) { }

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

class NextMeleeSwingTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        SwingCapture::EnsureRegistered();
        EnsureStores();

        Attacker = CreateTestPlayer(90741, "Attacker");
        Attacker->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
        Attacker->SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_WARRIOR);
        Attacker->SetPhaseMask(1, false);
        Attacker->SetLevel(80);
        Attacker->SetSkill(SKILL_UNARMED, 0, 400, 400);
        Attacker->SetMaxHealth(10000);
        Attacker->SetHealth(10000);
        Attacker->SetNativeDisplayId(TEST_DISPLAY_ID);
        Attacker->SetDisplayId(TEST_DISPLAY_ID);
        Attacker->SetBaseWeaponDamage(BASE_ATTACK, MINDAMAGE, 100.0f);
        Attacker->SetBaseWeaponDamage(BASE_ATTACK, MAXDAMAGE, 200.0f);
        Attacker->SetCanModifyStats(true);
        Attacker->UpdateDamagePhysical(BASE_ATTACK);
        Attacker->Relocate(0.0f, 0.0f, 0.0f, 0.0f);

        Victim = CreateTarget(90742, VICTIM_ENTRY, 0.0f);
        Bystander = CreateTarget(90744, BYSTANDER_ENTRY, 1.0f);
        ASSERT_TRUE(Attacker->Attack(Victim, true));

        _range.RangeMax[0] = _range.RangeMax[1] = 5.0f;
        _range.Flags = SPELL_RANGE_MELEE;
        SwingCapture::Clear(Attacker->GetSession());
    }

    void TearDown() override
    {
        SwingCapture::Clear(nullptr);
        for (Unit* unit : { static_cast<Unit*>(_pet.get()), static_cast<Unit*>(Attacker), static_cast<Unit*>(Victim),
            static_cast<Unit*>(Bystander) })
        {
            if (!unit)
                continue;

            unit->InterruptSpell(CURRENT_MELEE_SPELL);
            unit->InterruptNonMeleeSpells(true);
            unit->AttackStop();
            unit->m_Events.KillAllEvents(true);
            unit->RemoveAllAuras();
            unit->GetCombatManager().EndAllCombat();
        }

        if (Attacker)
            Attacker->duel.reset();

        if (_opponent)
        {
            _opponent->duel.reset();
            _opponent->AttackStop();
            _opponent->RemoveAllAttackers();
            _opponent->RemoveAllAuras();
            _opponent->GetCombatManager().EndAllCombat();
            ObjectAccessor::RemoveObject<Player>(_opponent);
        }

        if (_pet)
        {
            ObjectAccessor::RemoveObject<Player>(Attacker);
            Attacker->SetPetGUID(ObjectGuid::Empty);
            _pet->GetObjectVisibilityContainer().CleanVisibilityReferences();
            GetTestMap()->GetObjectsStore().Remove<Creature>(_pet->GetGUID());
            _pet->RemoveFromWorld();
            _pet.reset();
            for (uint32 spellId : { NEXT_SWING_SPELL_ID, OTHER_SPELL_ID })
                sSpellMgr->SetSpellInfoForTest(spellId, nullptr);
        }

        for (Creature* target : { Victim, Bystander })
            GetTestMap()->GetObjectsStore().Remove<Creature>(target->GetGUID());
        IntegrationTestFixture::TearDown();
    }

    TestCreature* CreateTarget(ObjectGuid::LowType guid, uint32 entry, float y)
    {
        TestCreature* target = CreateTestCreature(guid, entry, TEST_FACTION_HOSTILE_TO_ALL);
        target->SetNativeDisplayId(TEST_DISPLAY_ID);
        target->SetDisplayId(TEST_DISPLAY_ID);
        target->SetMaxHealth(100000000);
        target->SetHealth(100000000);
        target->Relocate(2.0f, y, 0.0f, float(M_PI));
        GetTestMap()->GetObjectsStore().Insert<Creature>(target->GetGUID(), target);
        return target;
    }

    static void EnsureStores()
    {
        if (!sMovementGeneratorRegistry->HasItem(IDLE_MOTION_TYPE))
            (new IdleMovementFactory())->RegisterSelf();

        if (!sSkillLineStore.LookupEntry(SKILL_UNARMED))
        {
            auto* skill = new SkillLineEntry{};
            skill->id = SKILL_UNARMED;
            sSkillLineStore.SetEntry(SKILL_UNARMED, skill);
        }

        if (sCreatureDisplayInfoStore.LookupEntry(TEST_DISPLAY_ID))
            return;

        auto* model = new CreatureModelDataEntry{};
        model->Id = TEST_DISPLAY_ID;
        model->Scale = 1.0f;
        model->CollisionWidth = 1.0f;
        model->CollisionHeight = 2.0f;
        sCreatureModelDataStore.SetEntry(TEST_DISPLAY_ID, model);

        auto* display = new CreatureDisplayInfoEntry{};
        display->Displayid = TEST_DISPLAY_ID;
        display->ModelId = TEST_DISPLAY_ID;
        display->scale = 1.0f;
        sCreatureDisplayInfoStore.SetEntry(TEST_DISPLAY_ID, display);
    }

    std::unique_ptr<SpellInfo> CreateNextSwingSpell(uint32 attribute) const
    {
        auto info = SpellInfoBuilder()
            .WithId(NEXT_SWING_SPELL_ID)
            .WithSchoolMask(SPELL_SCHOOL_MASK_NORMAL)
            .WithDmgClass(SPELL_DAMAGE_CLASS_MELEE)
            .WithAttributes(attribute | SPELL_ATTR0_IS_ABILITY)
            .WithEffect(EFFECT_0, SPELL_EFFECT_DUMMY)
            .WithEffectImplicitTargets(EFFECT_0, TARGET_UNIT_TARGET_ENEMY)
            .BuildUnique();
        info->AttributesCu = SPELL_ATTR0_CU_NEGATIVE_EFF0;
        info->AttributesEx2 |= SPELL_ATTR2_IGNORE_LINE_OF_SIGHT;
        info->ExplicitTargetMask = TARGET_FLAG_UNIT_ENEMY;
        info->RangeEntry = &_range;
        return info;
    }

    void ApplyChanceAura(Unit* unit, uint32 aura, int32 amount, Unit* caster = nullptr, int32 miscValue = 0)
    {
        _auraInfos.push_back(SpellInfoBuilder()
            .WithId(CHANCE_AURA_SPELL_ID + 100 * uint32(_auraInfos.size()))
            .WithEffect(EFFECT_0, SPELL_EFFECT_APPLY_AURA, aura)
            .WithEffectBasePoints(EFFECT_0, amount)
            .WithEffectMiscValue(EFFECT_0, miscValue)
            .BuildUnique());
        ASSERT_NE((caster ? caster : unit)->AddAura(_auraInfos.back().get(), 1, unit), nullptr);
    }

    // A pet that knows the spell of the second kind, next to the attacker
    Pet* CreatePet(ReactStates reactState)
    {
        std::unique_ptr<SpellInfo> info = CreateNextSwingSpell(SPELL_ATTR0_ON_NEXT_SWING);
        info->RecoveryTime = 20000;                         // pet spells without a cooldown get a global one
        // The spell store owns it until the end of the test
        sSpellMgr->SetSpellInfoForTest(NEXT_SWING_SPELL_ID, info.release());

        _pet = std::make_unique<TestAutocastPet>(Attacker);
        _petTemplate = std::make_unique<CreatureTemplate>();
        _pet->ForceInitValues(90743, _petTemplate.get());
        _pet->SetMap(GetTestMap());
        _pet->SetVisibilityDistanceOverride(VisibilityDistanceType::Normal);
        GetTestMap()->GetObjectsStore().Insert<Creature>(_pet->GetGUID(), _pet.get());
        _pet->AddToWorld();
        _pet->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
        _pet->SetPhaseMask(1, false);
        _pet->SetLevel(80);
        _pet->SetMaxHealth(10000);
        _pet->SetHealth(10000);
        _pet->SetNativeDisplayId(TEST_DISPLAY_ID);
        _pet->SetDisplayId(TEST_DISPLAY_ID);
        _pet->Relocate(1.0f, 0.0f, 0.0f, 0.0f);
        _pet->AIM_Initialize(new PetAI(_pet.get()));
        _pet->SetReactState(reactState);
        _pet->GetCharmInfo()->SetCommandState(COMMAND_FOLLOW);
        Attacker->GetObjectVisibilityContainer().LinkWorldObjectVisibility(_pet.get());
        _pet->setAttackTimer(BASE_ATTACK, 2000);
        Attacker->SetPetGUID(_pet->GetGUID());
        _pet->SetOwnerGUID(Attacker->GetGUID());
        ObjectAccessor::AddObject<Player>(Attacker);
        return _pet.get();
    }

    Spell* Queue(SpellInfo const* info, Unit* target)
    {
        SpellCastTargets targets;
        targets.SetUnitTarget(target);
        auto* spell = new Spell(Attacker, info, TRIGGERED_NONE);
        EXPECT_EQ(spell->prepare(&targets), SPELL_CAST_OK);
        EXPECT_EQ(Attacker->GetCurrentSpell(CURRENT_MELEE_SPELL), spell);
        return spell;
    }

    // A player on the spot of the victim, who can't avoid attacks from behind
    TestPlayer* CreateOpponent()
    {
        _opponent = CreateTestPlayer(90745, "Opponent");
        _opponent->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
        _opponent->SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_WARRIOR);
        _opponent->SetUnitFlag(UNIT_FLAG_PLAYER_CONTROLLED);
        _opponent->SetPhaseMask(1, false);
        _opponent->SetLevel(80);
        _opponent->SetMaxHealth(10000);
        _opponent->SetHealth(10000);
        _opponent->SetNativeDisplayId(TEST_DISPLAY_ID);
        _opponent->SetDisplayId(TEST_DISPLAY_ID);
        _opponent->Relocate(2.0f, 0.0f, 0.0f, 0.0f);
        ObjectAccessor::AddObject<Player>(_opponent);
        Attacker->SetUnitFlag(UNIT_FLAG_PLAYER_CONTROLLED);
        return _opponent;
    }

    void StartDuel(bool isMounted)
    {
        Attacker->duel = std::make_unique<DuelInfo>(_opponent, Attacker, isMounted);
        _opponent->duel = std::make_unique<DuelInfo>(Attacker, Attacker, isMounted);
        Attacker->duel->State = _opponent->duel->State = DUEL_STATE_IN_PROGRESS;
    }

    // Slows the victim, which always dodges a swing that rolls on its own
    std::unique_ptr<SpellInfo> CreateSnareAgainstDodge()
    {
        ApplyChanceAura(Attacker, SPELL_AURA_MOD_HIT_CHANCE, 100);
        ApplyChanceAura(Attacker, SPELL_AURA_MOD_COMBAT_RESULT_CHANCE, 200, nullptr, VICTIMSTATE_DODGE);
        std::unique_ptr<SpellInfo> spell = CreateNextSwingSpell(SPELL_ATTR0_ON_NEXT_SWING);
        spell->Mechanic = MECHANIC_SNARE;
        return spell;
    }

    // Each round is a duel that the spell of the swing ends. The swing itself can be avoided, so one is not enough
    bool SurvivesTheEndOfDuels(Unit* target, bool isMounted)
    {
        ApplyChanceAura(Attacker, SPELL_AURA_MOD_HIT_CHANCE, 100);
        std::unique_ptr<SpellInfo> spell = CreateNextSwingSpell(SPELL_ATTR0_ON_NEXT_SWING);
        spell->Effects[EFFECT_0].Effect = SPELL_EFFECT_SCHOOL_DAMAGE;
        spell->Effects[EFFECT_0].BasePoints = 1000;
        spell->AttributesEx3 |= SPELL_ATTR3_ALWAYS_HIT;

        for (uint32 i = 0; i < 10 && target->IsAlive(); ++i)
        {
            StartDuel(isMounted);
            target->SetHealth(50);
            Attacker->AttackStop();
            EXPECT_TRUE(Attacker->Attack(target, true));

            SpellCastTargets targets;
            targets.SetUnitTarget(target);
            EXPECT_EQ((new Spell(Attacker, spell.get(), TRIGGERED_NONE))->prepare(&targets), SPELL_CAST_OK);
            EXPECT_NE(Attacker->GetCurrentSpell(CURRENT_MELEE_SPELL), nullptr);
            if (HasFailure())
                return false;

            Attacker->AttackerStateUpdate(target);
            EXPECT_EQ(_opponent->duel, nullptr);

            Attacker->InterruptSpell(CURRENT_MELEE_SPELL);
            Attacker->m_Events.KillAllEvents(true);
        }

        return target->IsAlive();
    }

    // The spell waits, then goes out with the swing. Returns what the client is told about the swing.
    Swing QueueAndSwing(SpellInfo const* info, SpellMissInfo* spellResult = nullptr, Unit* target = nullptr)
    {
        if (!target)
            target = Victim;

        Spell* spell = Queue(info, target);
        if (Attacker->GetCurrentSpell(CURRENT_MELEE_SPELL) != spell)
            return {};

        SwingCapture::Swings.clear();
        Attacker->AttackerStateUpdate(target);
        EXPECT_EQ(SwingCapture::Swings.size(), 1u);

        if (spellResult)
        {
            std::list<TargetInfo> const& targets = *spell->GetUniqueTargetInfo();
            EXPECT_EQ(targets.size(), 1u);
            *spellResult = targets.empty() ? SPELL_MISS_NONE : targets.front().missCondition;
        }

        Attacker->InterruptSpell(CURRENT_MELEE_SPELL);      // clears the finished spell, as the next update does
        Attacker->m_Events.KillAllEvents(true);
        return SwingCapture::Swings.empty() ? Swing() : SwingCapture::Swings.front();
    }

    TestPlayer* Attacker = nullptr;
    TestCreature* Victim = nullptr;
    TestCreature* Bystander = nullptr;

private:
    TestPlayer* _opponent = nullptr;
    std::unique_ptr<CreatureTemplate> _petTemplate;         // reads the config that SetUp() mocks
    std::unique_ptr<TestAutocastPet> _pet;
    std::vector<std::unique_ptr<SpellInfo>> _auraInfos;
    SpellRangeEntry _range{};
};
}

// cppcheck-suppress syntaxError
TEST_F(NextMeleeSwingTest, CarriedSpellWaitsForTheSwingAndLeavesItsDamage)
{
    ApplyChanceAura(Attacker, SPELL_AURA_MOD_HIT_CHANCE, 100);
    std::unique_ptr<SpellInfo> spell = CreateNextSwingSpell(SPELL_ATTR0_ON_NEXT_SWING);

    uint32 withDamage = 0;
    for (uint32 i = 0; i < SWINGS && !HasFailure(); ++i)
    {
        Swing const swing = QueueAndSwing(spell.get());
        EXPECT_TRUE(swing.AfterSpellGo);
        EXPECT_EQ(swing.MeleeSpellId, NEXT_SWING_SPELL_ID);
        EXPECT_EQ(swing.Victim, Victim->GetGUID());
        EXPECT_TRUE(swing.HitInfo & HITINFO_NO_ANIMATION);
        EXPECT_FALSE(swing.HitInfo & HITINFO_NO_FLOATING_TEXT);
        if (swing.Damage)
            ++withDamage;
    }

    EXPECT_GT(withDamage, SWINGS / 2);
}

// cppcheck-suppress syntaxError
TEST_F(NextMeleeSwingTest, ReplacedSwingIsSentWithoutDamage)
{
    ApplyChanceAura(Attacker, SPELL_AURA_MOD_HIT_CHANCE, 100);
    std::unique_ptr<SpellInfo> spell = CreateNextSwingSpell(SPELL_ATTR0_ON_NEXT_SWING_NO_DAMAGE);

    constexpr uint32 flags = HITINFO_AFFECTS_VICTIM | HITINFO_NO_FLOATING_TEXT | HITINFO_NO_ANIMATION;
    for (uint32 i = 0; i < SWINGS && !HasFailure(); ++i)
    {
        SpellMissInfo result = SPELL_MISS_NONE;
        Swing const swing = QueueAndSwing(spell.get(), &result);
        EXPECT_TRUE(swing.AfterSpellGo);
        EXPECT_EQ(swing.MeleeSpellId, NEXT_SWING_SPELL_ID);
        EXPECT_EQ(swing.Victim, Victim->GetGUID());
        EXPECT_EQ(swing.HitInfo & ~HITINFO_CRITICALHIT, flags);
        EXPECT_EQ(swing.Damage, 0u);
        if (result == SPELL_MISS_NONE)
        {
            EXPECT_EQ(swing.State, VICTIMSTATE_HIT);
        }
    }
}

// cppcheck-suppress syntaxError
TEST_F(NextMeleeSwingTest, SwingIsAvoidedWithTheSpell)
{
    ApplyChanceAura(Attacker, SPELL_AURA_MOD_HIT_CHANCE, -30);

    for (uint32 attribute : { SPELL_ATTR0_ON_NEXT_SWING, SPELL_ATTR0_ON_NEXT_SWING_NO_DAMAGE })
    {
        std::unique_ptr<SpellInfo> spell = CreateNextSwingSpell(attribute);
        uint32 misses = 0;
        for (uint32 i = 0; i < SWINGS && !HasFailure(); ++i)
        {
            SpellMissInfo result = SPELL_MISS_NONE;
            Swing const swing = QueueAndSwing(spell.get(), &result);
            EXPECT_EQ(swing.MeleeSpellId, NEXT_SWING_SPELL_ID);
            EXPECT_EQ(swing.State == VICTIMSTATE_DODGE, result == SPELL_MISS_DODGE);
            EXPECT_EQ(swing.State == VICTIMSTATE_PARRY, result == SPELL_MISS_PARRY);
            EXPECT_EQ(swing.State == VICTIMSTATE_INTACT, result == SPELL_MISS_MISS);
            if (result == SPELL_MISS_MISS)
            {
                ++misses;
                EXPECT_EQ(swing.HitInfo, HITINFO_MISS | HITINFO_NO_ANIMATION);
                EXPECT_EQ(swing.Damage, 0u);
            }
        }

        EXPECT_GT(misses, 0u);
        EXPECT_LT(misses, SWINGS);
    }
}

// An immune spell has not rolled miss, dodge or parry
// cppcheck-suppress syntaxError
TEST_F(NextMeleeSwingTest, SwingRollsOnItsOwnWhenTheTargetIsImmune)
{
    std::unique_ptr<SpellInfo> spell = CreateSnareAgainstDodge();
    TestPlayer* opponent = CreateOpponent();
    opponent->SetOrientation(float(M_PI));
    StartDuel(false);
    for (Unit* target : { static_cast<Unit*>(Victim), static_cast<Unit*>(opponent) })
    {
        target->ApplySpellImmune(0, IMMUNITY_MECHANIC, MECHANIC_SNARE, true);
        Attacker->AttackStop();
        ASSERT_TRUE(Attacker->Attack(target, true));

        SpellMissInfo result = SPELL_MISS_NONE;
        Swing const swing = QueueAndSwing(spell.get(), &result, target);
        EXPECT_EQ(result, SPELL_MISS_IMMUNE);
        EXPECT_EQ(swing.MeleeSpellId, NEXT_SWING_SPELL_ID);
        EXPECT_EQ(swing.State, VICTIMSTATE_DODGE);
    }

    // A sitting player can't avoid the swing, only the dodge or parry of the spell itself would count
    opponent->SetStandState(UNIT_STAND_STATE_SIT);
    Swing const swing = QueueAndSwing(spell.get(), nullptr, opponent);
    EXPECT_EQ(swing.State, VICTIMSTATE_HIT);
    EXPECT_TRUE(swing.HitInfo & HITINFO_CRITICALHIT);
}

// A resisted spell has not rolled dodge or parry
// cppcheck-suppress syntaxError
TEST_F(NextMeleeSwingTest, SwingRollsOnItsOwnWhenTheSpellIsResisted)
{
    std::unique_ptr<SpellInfo> spell = CreateSnareAgainstDodge();
    ApplyChanceAura(Victim, SPELL_AURA_MOD_MECHANIC_RESISTANCE, 200, nullptr, MECHANIC_SNARE);

    SpellMissInfo result = SPELL_MISS_NONE;
    Swing const swing = QueueAndSwing(spell.get(), &result);
    EXPECT_EQ(result, SPELL_MISS_RESIST);
    EXPECT_EQ(swing.MeleeSpellId, NEXT_SWING_SPELL_ID);
    EXPECT_EQ(swing.State, VICTIMSTATE_DODGE);
}

// These spells hit without a roll for dodge and parry
// cppcheck-suppress syntaxError
TEST_F(NextMeleeSwingTest, SwingRollsOnItsOwnWhenTheSpellCannotBeAvoided)
{
    std::unique_ptr<SpellInfo> alwaysHits = CreateSnareAgainstDodge();
    std::unique_ptr<SpellInfo> noDefense = CreateNextSwingSpell(SPELL_ATTR0_ON_NEXT_SWING);
    alwaysHits->AttributesEx3 |= SPELL_ATTR3_ALWAYS_HIT;
    noDefense->Attributes |= SPELL_ATTR0_NO_ACTIVE_DEFENSE;

    for (SpellInfo const* spell : { alwaysHits.get(), noDefense.get() })
    {
        SpellMissInfo result = SPELL_MISS_MISS;
        Swing const swing = QueueAndSwing(spell, &result);
        EXPECT_EQ(result, SPELL_MISS_NONE);
        EXPECT_EQ(swing.MeleeSpellId, NEXT_SWING_SPELL_ID);
        EXPECT_EQ(swing.State, VICTIMSTATE_DODGE);
    }
}

// cppcheck-suppress syntaxError
TEST_F(NextMeleeSwingTest, SwingGoesOnWhenTheCarriedSpellFails)
{
    std::unique_ptr<SpellInfo> spell = CreateNextSwingSpell(SPELL_ATTR0_ON_NEXT_SWING);
    Queue(spell.get(), Victim);
    ASSERT_NE(Attacker->GetCurrentSpell(CURRENT_MELEE_SPELL), nullptr);
    spell->EquippedItemClass = ITEM_CLASS_WEAPON;           // the attacker has no weapon
    spell->EquippedItemSubClassMask = 1 << ITEM_SUBCLASS_WEAPON_SWORD;

    Attacker->AttackerStateUpdate(Victim);

    ASSERT_EQ(SwingCapture::Swings.size(), 1u);
    EXPECT_EQ(SwingCapture::Swings.front().MeleeSpellId, 0u);
    EXPECT_FALSE(SwingCapture::Swings.front().HitInfo & HITINFO_NO_ANIMATION);
}

// cppcheck-suppress syntaxError
TEST_F(NextMeleeSwingTest, PetSpellWaitsForTheSwing)
{
    Pet* pet = CreatePet(REACT_DEFENSIVE);
    ASSERT_TRUE(pet->Attack(Victim, true));
    pet->m_autospells.push_back(NEXT_SWING_SPELL_ID);

    for (uint32 i = 0; i < 5; ++i)
        pet->AI()->UpdateAI(100);

    EXPECT_NE(pet->GetCurrentSpell(CURRENT_MELEE_SPELL), nullptr);
    EXPECT_EQ(SwingCapture::SpellStarts, 1u);               // not cast again while it waits
}

// The other autocast spell would use the focus that the waiting one still needs
// cppcheck-suppress syntaxError
TEST_F(NextMeleeSwingTest, PetKeepsThePowerForTheWaitingSpell)
{
    Pet* pet = CreatePet(REACT_DEFENSIVE);
    pet->setPowerType(POWER_FOCUS);
    pet->SetMaxPower(POWER_FOCUS, 100);
    pet->SetPower(POWER_FOCUS, 40);
    ASSERT_TRUE(pet->Attack(Victim, true));

    SpellInfo* waiting = const_cast<SpellInfo*>(sSpellMgr->AssertSpellInfo(NEXT_SWING_SPELL_ID));
    waiting->PowerType = POWER_FOCUS;
    waiting->ManaCost = 20;
    pet->m_autospells.push_back(NEXT_SWING_SPELL_ID);
    pet->AI()->UpdateAI(100);

    std::unique_ptr<SpellInfo> other = CreateNextSwingSpell(0);
    other->Id = OTHER_SPELL_ID;
    other->PowerType = POWER_FOCUS;
    other->ManaCost = 25;
    sSpellMgr->SetSpellInfoForTest(OTHER_SPELL_ID, other.release());
    pet->m_autospells.push_back(OTHER_SPELL_ID);
    pet->AI()->UpdateAI(100);
    EXPECT_EQ(SwingCapture::SpellStarts, 1u);

    pet->AttackerStateUpdate(Victim);
    ASSERT_EQ(SwingCapture::Swings.size(), 1u);
    EXPECT_EQ(SwingCapture::Swings.front().MeleeSpellId, NEXT_SWING_SPELL_ID);

    // The finished spell has already used its power
    pet->SetPower(POWER_FOCUS, 40);
    pet->AI()->UpdateAI(100);
    EXPECT_EQ(SwingCapture::SpellStarts, 2u);
}

// With spell batching the spell of the last swing waits for its hit, but it has used its power
// cppcheck-suppress syntaxError
TEST_F(NextMeleeSwingTest, PetDoesNotKeepPowerForASpellThatWaitsForItsBatch)
{
    ON_CALL(*GetWorldMock(), getBoolConfig(CONFIG_SPELL_BATCHING_ENABLED)).WillByDefault(Return(true));
    ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_SPELL_BATCHING_WINDOW)).WillByDefault(Return(400));
    Pet* pet = CreatePet(REACT_DEFENSIVE);
    pet->setPowerType(POWER_FOCUS);
    pet->SetMaxPower(POWER_FOCUS, 100);
    pet->SetPower(POWER_FOCUS, 40);
    ASSERT_TRUE(pet->Attack(Victim, true));

    SpellInfo* waiting = const_cast<SpellInfo*>(sSpellMgr->AssertSpellInfo(NEXT_SWING_SPELL_ID));
    waiting->Effects[EFFECT_0].Effect = SPELL_EFFECT_SCHOOL_DAMAGE;
    waiting->PowerType = POWER_FOCUS;
    waiting->ManaCost = 20;
    pet->m_autospells.push_back(NEXT_SWING_SPELL_ID);
    pet->AI()->UpdateAI(100);
    pet->AttackerStateUpdate(Victim);
    Spell const* batched = pet->GetCurrentSpell(CURRENT_MELEE_SPELL);
    ASSERT_NE(batched, nullptr);
    ASSERT_TRUE(batched->IsBatched());

    std::unique_ptr<SpellInfo> other = CreateNextSwingSpell(0);
    other->Id = OTHER_SPELL_ID;
    other->PowerType = POWER_FOCUS;
    other->ManaCost = 25;
    sSpellMgr->SetSpellInfoForTest(OTHER_SPELL_ID, other.release());
    pet->m_autospells.push_back(OTHER_SPELL_ID);
    pet->SetPower(POWER_FOCUS, 40);
    pet->AI()->UpdateAI(100);
    EXPECT_EQ(SwingCapture::SpellStarts, 2u);
}

// cppcheck-suppress syntaxError
TEST_F(NextMeleeSwingTest, SwingOfTheSpellThatEndsTheDuelDoesNotKill)
{
    EXPECT_TRUE(SurvivesTheEndOfDuels(CreateOpponent(), false));
}

// A mounted duel ends when the mount has 1 health left
// cppcheck-suppress syntaxError
TEST_F(NextMeleeSwingTest, SwingOfTheSpellThatEndsTheMountedDuelDoesNotKillTheMount)
{
    TestPlayer* rider = CreateOpponent();
    Victim->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
    Victim->SetUnitFlag(UNIT_FLAG_PLAYER_CONTROLLED);
    Victim->SetControlledByPlayer(true);
    Victim->AddUnitTypeMask(UNIT_MASK_VEHICLE);
    Victim->SetCharmerGUID(rider->GetGUID());

    EXPECT_TRUE(SurvivesTheEndOfDuels(Victim, true));
    Victim->SetCharmerGUID(ObjectGuid::Empty);
}

// A passive pet stops the attack right after the cast, so no swing could carry the spell. Other pets go on
// cppcheck-suppress syntaxError
TEST_F(NextMeleeSwingTest, OnlyAPassivePetCastsAnOrderedSpellAtOnce)
{
    Pet* pet = CreatePet(REACT_DEFENSIVE);
    pet->GetCharmInfo()->SetIsCommandAttack(true);
    ASSERT_TRUE(pet->Attack(Victim, true));
    EXPECT_EQ(pet->CastSpell(Victim, NEXT_SWING_SPELL_ID, false), SPELL_CAST_OK);
    EXPECT_EQ(SwingCapture::SpellGos, 0u);
    pet->InterruptSpell(CURRENT_MELEE_SPELL);
    SwingCapture::SpellStarts = 0;

    pet->SetReactState(REACT_PASSIVE);
    pet->CastWhenWillAvailable(NEXT_SWING_SPELL_ID, Victim, ObjectGuid::Empty, false);
    pet->Update(100);

    EXPECT_EQ(SwingCapture::SpellStarts, 1u);
    EXPECT_EQ(SwingCapture::SpellGos, 1u);
    EXPECT_EQ(pet->GetVictim(), nullptr);
}

// The pet stops the attack after an order that is still pending while it casts, but not after an autocast spell
// cppcheck-suppress syntaxError
TEST_F(NextMeleeSwingTest, PassivePetSentToAttackWaitsWithoutAnOrder)
{
    Pet* pet = CreatePet(REACT_PASSIVE);
    pet->GetCharmInfo()->SetIsCommandAttack(true);
    ASSERT_TRUE(pet->Attack(Victim, true));

    pet->GetCharmInfo()->SetForcedSpell(NEXT_SWING_SPELL_ID);
    EXPECT_EQ(pet->CastSpell(Victim, NEXT_SWING_SPELL_ID, false), SPELL_CAST_OK);
    EXPECT_EQ(SwingCapture::SpellGos, 1u);

    pet->GetCharmInfo()->SetForcedSpell(0);
    pet->GetSpellHistory()->ResetAllCooldowns();
    EXPECT_EQ(pet->CastSpell(Victim, NEXT_SWING_SPELL_ID, false), SPELL_CAST_OK);
    EXPECT_EQ(SwingCapture::SpellGos, 1u);

    pet->AttackerStateUpdate(Victim);
    ASSERT_EQ(SwingCapture::Swings.size(), 1u);
    EXPECT_EQ(SwingCapture::Swings.front().MeleeSpellId, NEXT_SWING_SPELL_ID);
}

// Charmed creatures with SmartAI have a victim after a spell order, but swing only when sent to attack
// cppcheck-suppress syntaxError
TEST_F(NextMeleeSwingTest, CharmedCreatureWaitsOnlyWhenSentToAttack)
{
    Pet* charmed = CreatePet(REACT_DEFENSIVE);
    charmed->SetCharmerGUID(Attacker->GetGUID());
    ASSERT_TRUE(charmed->Attack(Victim, true));

    EXPECT_EQ(charmed->CastSpell(Victim, NEXT_SWING_SPELL_ID, false), SPELL_CAST_OK);
    EXPECT_EQ(SwingCapture::SpellGos, 1u);

    charmed->GetCharmInfo()->SetIsCommandAttack(true);
    charmed->GetSpellHistory()->ResetAllCooldowns();
    EXPECT_EQ(charmed->CastSpell(Victim, NEXT_SWING_SPELL_ID, false), SPELL_CAST_OK);
    EXPECT_EQ(SwingCapture::SpellGos, 1u);
    EXPECT_NE(charmed->GetCurrentSpell(CURRENT_MELEE_SPELL), nullptr);
    charmed->SetCharmerGUID(ObjectGuid::Empty);
}

// cppcheck-suppress syntaxError
TEST_F(NextMeleeSwingTest, OnlyASpellAtTheVictimWaits)
{
    std::unique_ptr<SpellInfo> spell = CreateNextSwingSpell(SPELL_ATTR0_ON_NEXT_SWING);
    SpellCastTargets targets;
    targets.SetUnitTarget(Bystander);
    EXPECT_EQ((new Spell(Attacker, spell.get(), TRIGGERED_NONE))->prepare(&targets), SPELL_CAST_OK);
    EXPECT_EQ(SwingCapture::SpellGos, 1u);

    Attacker->AttackerStateUpdate(Victim);
    ASSERT_EQ(SwingCapture::Swings.size(), 1u);
    EXPECT_EQ(SwingCapture::Swings.front().Victim, Victim->GetGUID());
    EXPECT_EQ(SwingCapture::Swings.front().MeleeSpellId, 0u);

    Attacker->InterruptNonMeleeSpells(true);                // clears the finished spell, as the next update does
    EXPECT_EQ(QueueAndSwing(spell.get()).MeleeSpellId, NEXT_SWING_SPELL_ID);
}

// Intervene moves the spell and the swing that carries it to the same unit
// cppcheck-suppress syntaxError
TEST_F(NextMeleeSwingTest, SwingIsRedirectedWithTheSpell)
{
    ApplyChanceAura(Victim, SPELL_AURA_ADD_CASTER_HIT_TRIGGER, 100, Bystander);
    std::unique_ptr<SpellInfo> spell = CreateNextSwingSpell(SPELL_ATTR0_ON_NEXT_SWING);

    Swing const swing = QueueAndSwing(spell.get());
    EXPECT_EQ(swing.Victim, Bystander->GetGUID());
    EXPECT_EQ(swing.MeleeSpellId, NEXT_SWING_SPELL_ID);
}
