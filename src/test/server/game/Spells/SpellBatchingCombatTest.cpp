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

#include "CombatManager.h"
#include "DBCStores.h"
#include "GameTime.h"
#include "IntegrationTestFixture.h"
#include "MovementGenerator.h"
#include "ObjectAccessor.h"
#include "Spell.h"
#include "SpellBatching.h"
#include "SpellInfoTestHelper.h"
#include "SpellMgr.h"
#include "TemporarySummon.h"
#include "WorldConfig.h"
#include "gtest/gtest.h"
#include <memory>
#include <thread>

namespace
{
constexpr uint32 MAX_TEST_HEALTH = 10000;
constexpr uint32 TEST_DISPLAY_ID = 90400;
constexpr uint32 SPELL_TEST_DOT = 90401;

// a summon that can expire without a database
class TestSummon : public TempSummon
{
public:
    explicit TestSummon(ObjectGuid ownerGuid) : TempSummon(nullptr, ownerGuid) { }
    ~TestSummon() override
    {
        m_threatManager.ClearAllThreat();
        m_combatManager.EndAllCombat();
        Object::RemoveFromWorld();
    }

    void UpdateObjectVisibility(bool /*forced*/ = true, bool /*fromUpdate*/ = false) override { }
    void AddToWorld() override { }
    void RemoveFromWorld() override { }
    void UnSummon(Milliseconds msTime = 0ms) override
    {
        if (msTime > 0ms)
            TempSummon::UnSummon(msTime);
        else
            Expired = true;
    }

    void Init(Map* map, CreatureTemplate const* creatureTemplate)
    {
        Object::_Create(20, 90020, HighGuid::Unit);
        m_creatureInfo = creatureTemplate;
        SetMap(map);
        Object::AddToWorld();
        m_deathState = DeathState::Alive;
        SetUInt32Value(UNIT_FIELD_FACTIONTEMPLATE, TEST_FACTION_HOSTILE_TO_MONSTERS);
        SetLevel(80);
        SetMaxHealth(MAX_TEST_HEALTH);
        SetHealth(MAX_TEST_HEALTH);
        SetNativeDisplayId(TEST_DISPLAY_ID);
        SetDisplayId(TEST_DISPLAY_ID);
        GetMotionMaster()->MoveIdle();
        m_threatManager.Initialize();
    }

    bool Expired = false;
};

// Players, creatures and synthetic spells; the batch window is 400 ms when batching is on.
class SpellBatchingCombatTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        NextGameTime();

        if (!sMovementGeneratorRegistry->HasItem(IDLE_MOTION_TYPE))
            (new IdleMovementFactory())->RegisterSelf();

        // line of sight checks use the collision height
        if (!sCreatureModelDataStore.LookupEntry(TEST_DISPLAY_ID))
        {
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

        _player = CreateTestPlayer(1, "Attacker");
        _player->SetNativeDisplayId(TEST_DISPLAY_ID);
        _player->SetDisplayId(TEST_DISPLAY_ID);
        _player->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
        _player->SetUnitFlag(UNIT_FLAG_PLAYER_CONTROLLED);
        _player->SetPhaseMask(1, false);
        _player->SetFloatValue(UNIT_MOD_CAST_SPEED, 1.0f);
        _player->SetLevel(80);
        _player->SetMaxHealth(MAX_TEST_HEALTH);
        _player->SetHealth(MAX_TEST_HEALTH);
        _player->SetIsCombatDisallowed(false);
        ObjectAccessor::AddObject<Player>(_player);

        _victim = CreateCreature(10, TEST_FACTION_HOSTILE_TO_ALL);
        _controlled = CreateCreature(11, TEST_FACTION_HOSTILE_TO_MONSTERS);
        _controlled->SetOwnerGUID(_player->GetGUID());

        // the player has no weapon skill: a victim of a high level would avoid nearly every swing
        _player->m_modMeleeHitChance = 100.0f;
        _victim->SetLevel(1);

        _range.RangeMax[0] = 40.0f;
        _range.RangeMax[1] = 40.0f;
        _damage = HostileSpell(90402, SPELL_EFFECT_SCHOOL_DAMAGE, 0);
        _gouge = HostileSpell(90403, SPELL_EFFECT_SCHOOL_DAMAGE, SPELL_ATTR0_CANCELS_AUTO_ATTACK_COMBAT);
        _gouge->Effects[0].BasePoints = 0;
        _vanish = SpellInfoBuilder().WithId(90404).WithEffect(0, SPELL_EFFECT_SANCTUARY)
            .WithEffectImplicitTargets(0, TARGET_UNIT_CASTER).BuildUnique();
        _vanish->RangeEntry = &_range;
        _heroicStrike = HostileSpell(90405, SPELL_EFFECT_WEAPON_DAMAGE, SPELL_ATTR0_ON_NEXT_SWING_NO_DAMAGE);
    }

    void TearDown() override
    {
        for (Unit* unit : std::initializer_list<Unit*>{ _player, _victim, _controlled })
        {
            unit->InterruptSpell(CURRENT_MELEE_SPELL);
            unit->m_Events.KillAllEvents(false);
            unit->AttackStop();
            unit->RemoveAllAttackers();
            unit->GetCombatManager().EndAllCombat();
        }

        ObjectAccessor::RemoveObject<Player>(_player);
        for (TestCreature* creature : { _victim, _controlled })
        {
            creature->RemoveAllAuras();
            creature->CleanupCombatState();
            GetTestMap()->GetObjectsStore().Remove<Creature>(creature->GetGUID());
        }

        IntegrationTestFixture::TearDown();
    }

    // the clock the batches count on is the real one; two hits of one unit need different times
    static void NextGameTime()
    {
        std::this_thread::sleep_for(2ms);
        GameTime::UpdateGameTimers();
    }

    void EnableBatching()
    {
        ON_CALL(*GetWorldMock(), getBoolConfig(CONFIG_SPELL_BATCHING_ENABLED)).WillByDefault(Return(true));
        ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_SPELL_BATCHING_WINDOW)).WillByDefault(Return(400));
    }

    TestCreature* CreateCreature(ObjectGuid::LowType guidLow, uint32 faction)
    {
        TestCreature* creature = CreateTestCreature(guidLow, 90000 + guidLow, faction);
        creature->SetIsCombatDisallowed(false);
        creature->SetFloatValue(UNIT_MOD_CAST_SPEED, 1.0f);
        creature->SetNativeDisplayId(TEST_DISPLAY_ID);
        creature->SetDisplayId(TEST_DISPLAY_ID);
        GetTestMap()->GetObjectsStore().Insert<Creature>(creature->GetGUID(), creature);
        return creature;
    }

    std::unique_ptr<SpellInfo> HostileSpell(uint32 id, uint32 effect, uint32 attributes)
    {
        auto spellInfo = SpellInfoBuilder().WithId(id).WithSchoolMask(SPELL_SCHOOL_MASK_FIRE)
            .WithDmgClass(SPELL_DAMAGE_CLASS_MAGIC).WithAttributes(attributes).WithEffect(0, effect)
            .WithEffectBasePoints(0, 500).WithEffectImplicitTargets(0, TARGET_UNIT_TARGET_ENEMY).BuildUnique();
        spellInfo->AttributesEx2 |= SPELL_ATTR2_IGNORE_LINE_OF_SIGHT;
        spellInfo->AttributesEx3 |= SPELL_ATTR3_ALWAYS_HIT;
        spellInfo->AttributesCu |= SPELL_ATTR0_CU_NEGATIVE;
        spellInfo->RangeEntry = &_range;
        spellInfo->ExplicitTargetMask = TARGET_FLAG_UNIT_ENEMY;
        return spellInfo;
    }

    static void Cast(Unit* caster, SpellInfo const* spellInfo, Unit* target)
    {
        SpellCastTargets targets;
        targets.SetUnitTarget(target);
        ASSERT_EQ((new Spell(caster, spellInfo, TRIGGERED_NONE))->prepare(&targets), SPELL_CAST_OK);
    }

    // past the next batch boundary; the first update starts the delay of a batched spell
    static void PassBoundary(Unit* unit)
    {
        unit->m_Events.Update(1);
        unit->m_Events.Update(450);
        NextGameTime();
        unit->m_Events.Update(1);
    }

    // a swing or cast made now has at least 50 ms until its boundary
    static void WaitForAnEarlyBatch()
    {
        do
            NextGameTime();
        while (SpellBatching::GetDelayToNextBatch() < 50);
    }

    void Swing()
    {
        ASSERT_TRUE(_player->Attack(_victim, true));
        _player->m_modMeleeHitChance = 100.0f;
        _player->SetBaseWeaponDamage(BASE_ATTACK, MINDAMAGE, 1000.0f);
        _player->SetBaseWeaponDamage(BASE_ATTACK, MAXDAMAGE, 1000.0f);
        _player->AttackerStateUpdate(_victim, BASE_ATTACK);
    }

    std::unique_ptr<TestSummon> CreateGuardian()
    {
        auto summon = std::make_unique<TestSummon>(_player->GetGUID());
        summon->Init(GetTestMap(), _controlled->GetCreatureTemplate());
        summon->AddUnitTypeMask(UNIT_MASK_GUARDIAN);
        summon->SetOwnerGUID(_player->GetGUID());
        summon->SetFloatValue(UNIT_MOD_CAST_SPEED, 1.0f);
        summon->SetIsCombatDisallowed(false);
        GetTestMap()->GetObjectsStore().Insert<Creature>(summon->GetGUID(), summon.get());
        return summon;
    }

    // after its cast and with its time up: it stays until the hit has landed
    void ExpectHitsBeforeItIsGone(TestSummon* summon)
    {
        EXPECT_FALSE(VictimWasHit());
        EXPECT_FALSE(summon->Expired);
        summon->Update(20);
        EXPECT_FALSE(summon->Expired);
        for (uint32 i = 0; i < 20 && !summon->Expired; ++i)
            summon->Update(50);

        EXPECT_TRUE(summon->Expired);
        EXPECT_TRUE(VictimWasHit());

        summon->m_Events.KillAllEvents(false);
        GetTestMap()->GetObjectsStore().Remove<Creature>(summon->GetGUID());
    }

    bool VictimWasHit() const { return _victim->GetHealth() < MAX_TEST_HEALTH; }

    // swings can miss, so a swing that must land is repeated
    template <typename BeforeBoundary>
    uint32 DamageOfASwing(BeforeBoundary beforeBoundary)
    {
        for (uint32 i = 0; i < 100 && !VictimWasHit(); ++i)
        {
            NextGameTime();
            _player->SetBaseWeaponDamage(BASE_ATTACK, MINDAMAGE, 1000.0f);
            _player->SetBaseWeaponDamage(BASE_ATTACK, MAXDAMAGE, 1000.0f);
            _player->AttackerStateUpdate(_victim, BASE_ATTACK);
            beforeBoundary();
            PassBoundary(_player);
        }

        return MAX_TEST_HEALTH - _victim->GetHealth();
    }

    TestPlayer* _player = nullptr;
    TestCreature* _victim = nullptr;
    TestCreature* _controlled = nullptr;
    SpellRangeEntry _range{};
    std::unique_ptr<SpellInfo> _damage;
    std::unique_ptr<SpellInfo> _gouge;
    std::unique_ptr<SpellInfo> _vanish;
    std::unique_ptr<SpellInfo> _heroicStrike;
};
}

// ---- batching off: as without the feature

// cppcheck-suppress syntaxError
TEST_F(SpellBatchingCombatTest, OffSanctuaryAbsorbsInstantHitsFor400Ms)
{
    while (GameTime::GetGameTimeMS() < 500ms) // it starts at 0
        NextGameTime();

    uint64 const now = GameTime::GetGameTimeMS().count();
    _victim->m_lastSanctuaryTime = now - 390;
    Cast(_player, _damage.get(), _victim);
    EXPECT_FALSE(VictimWasHit());

    _victim->m_lastSanctuaryTime = now - 410;
    Cast(_player, _damage.get(), _victim);
    EXPECT_TRUE(VictimWasHit());
}

TEST_F(SpellBatchingCombatTest, OffMunchingDelaysTheDot)
{
    ON_CALL(*GetWorldMock(), getBoolConfig(CONFIG_MUNCHING_BLIZZLIKE)).WillByDefault(Return(true));
    SpellInfo* dot = SpellInfoBuilder().WithId(SPELL_TEST_DOT)
        .WithEffect(0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_PERIODIC_DAMAGE)
        .WithEffectImplicitTargets(0, TARGET_UNIT_TARGET_ENEMY).Build();
    dot->AttributesEx3 |= SPELL_ATTR3_ALWAYS_HIT;
    dot->AttributesCu |= SPELL_ATTR0_CU_NEGATIVE;
    dot->RangeEntry = &_range;
    dot->ExplicitTargetMask = TARGET_FLAG_UNIT_ENEMY;
    sSpellMgr->SetSpellInfoForTest(SPELL_TEST_DOT, dot);

    _victim->CastDelayedSpellWithPeriodicAmount(_player, SPELL_TEST_DOT, SPELL_AURA_PERIODIC_DAMAGE, 100);
    EXPECT_FALSE(_victim->HasAura(SPELL_TEST_DOT));
    _player->m_Events.Update(399);
    EXPECT_FALSE(_victim->HasAura(SPELL_TEST_DOT));
    _player->m_Events.Update(1);
    EXPECT_TRUE(_victim->HasAura(SPELL_TEST_DOT));

    _victim->RemoveAllAuras();
    _player->m_Events.KillAllEvents(false);
    sSpellMgr->SetSpellInfoForTest(SPELL_TEST_DOT, nullptr);
}

TEST_F(SpellBatchingCombatTest, OffANextSwingSpellCountsInAnyState)
{
    auto* spell = new Spell(_player, _heroicStrike.get(), TRIGGERED_NONE);
    _player->SetCurrentCastedSpell(spell);
    spell->setState(SPELL_STATE_CASTING);
    EXPECT_TRUE(_player->HasQueuedNextSwingSpell());

    spell->finish(false);
    _player->InterruptSpell(CURRENT_MELEE_SPELL);
}

TEST_F(SpellBatchingCombatTest, OffDeathLeavesTheNextSwingSpell)
{
    auto* spell = new Spell(_controlled, _heroicStrike.get(), TRIGGERED_NONE);
    _controlled->SetCurrentCastedSpell(spell);
    _controlled->setDeathState(DeathState::JustDied);
    EXPECT_EQ(_controlled->GetCurrentSpell(CURRENT_MELEE_SPELL), spell);

    spell->finish(false);
    _controlled->InterruptSpell(CURRENT_MELEE_SPELL);
}

// ---- batching on: which casters wait

TEST_F(SpellBatchingCombatTest, UnitsAPlayerOnlyControlsHitAtOnce)
{
    EnableBatching();

    // an owned unit that is no pet or guardian
    Cast(_controlled, _damage.get(), _victim);
    EXPECT_TRUE(VictimWasHit());

    // a vehicle, also when the player summoned it
    _victim->SetHealth(MAX_TEST_HEALTH);
    _controlled->AddUnitTypeMask(UNIT_MASK_GUARDIAN | UNIT_MASK_VEHICLE);
    Cast(_controlled, _damage.get(), _victim);
    EXPECT_TRUE(VictimWasHit());
}

TEST_F(SpellBatchingCombatTest, ACharmedPetHitsAtOnce)
{
    EnableBatching();
    _controlled->AddUnitTypeMask(UNIT_MASK_GUARDIAN);
    _controlled->SetOwnerGUID(_victim->GetGUID());
    _controlled->SetCharmerGUID(_player->GetGUID());

    Cast(_controlled, _damage.get(), _victim);
    EXPECT_TRUE(VictimWasHit());
    _controlled->SetCharmerGUID(ObjectGuid::Empty);
}

TEST_F(SpellBatchingCombatTest, AVehicleThatDiesAfterItsCastStillHits)
{
    // Refurbished Shredder: Self Destruct damages, then kills the vehicle
    EnableBatching();
    _controlled->AddUnitTypeMask(UNIT_MASK_VEHICLE);
    Cast(_controlled, _damage.get(), _victim);
    _controlled->SetAlive(false);
    _controlled->SetOwnerGUID(ObjectGuid::Empty);
    EXPECT_TRUE(VictimWasHit());
}

TEST_F(SpellBatchingCombatTest, AnExpiringGuardianWaitsForItsHits)
{
    EnableBatching();
    auto summon = CreateGuardian();
    summon->SetTempSummonType(TEMPSUMMON_TIMED_DESPAWN);
    summon->SetTimer(10);

    Cast(summon.get(), _damage.get(), _victim);
    ExpectHitsBeforeItIsGone(summon.get());
}

TEST_F(SpellBatchingCombatTest, AGuardianDespawnedByItsScriptWaitsForItsHits)
{
    // a script that casts and despawns its unit at once or 1 ms later
    EnableBatching();
    for (Milliseconds const delay : { 0ms, 1ms })
    {
        _victim->SetHealth(MAX_TEST_HEALTH);
        auto summon = CreateGuardian();
        Cast(summon.get(), _damage.get(), _victim);
        summon->DespawnOrUnsummon(delay);
        ExpectHitsBeforeItIsGone(summon.get());
    }
}

// ---- batching on: hits that no longer land

TEST_F(SpellBatchingCombatTest, ASpellThatStopsTheAttackDropsTheSwingsBeforeIt)
{
    EnableBatching();

    // most swings miss here, so one is not enough
    for (uint32 i = 0; i < 20; ++i)
    {
        NextGameTime();
        ASSERT_TRUE(_player->Attack(_victim, true));
        _player->SetBaseWeaponDamage(BASE_ATTACK, MINDAMAGE, 1000.0f);
        _player->SetBaseWeaponDamage(BASE_ATTACK, MAXDAMAGE, 1000.0f);
        _player->AttackerStateUpdate(_victim, BASE_ATTACK);

        Cast(_player, _gouge.get(), _victim);
        EXPECT_EQ(_player->GetVictim(), nullptr); // at the cast, not at the hit
        PassBoundary(_player);
        ASSERT_GT(_victim->GetHealth(), MAX_TEST_HEALTH - 100) << "swing " << i;
        _victim->SetHealth(MAX_TEST_HEALTH);
    }
}

TEST_F(SpellBatchingCombatTest, AProjectileThatStopsTheAttackDropsTheSwingsAroundIt)
{
    // Scatter Shot, Wyvern Sting
    EnableBatching();
    auto shot = HostileSpell(90406, SPELL_EFFECT_APPLY_AURA, SPELL_ATTR0_CANCELS_AUTO_ATTACK_COMBAT);
    shot->Effects[0].ApplyAuraName = SPELL_AURA_DUMMY;
    shot->Speed = 1000.0f; // arrives after 5 ms, before the boundary

    auto damageAroundTheShot = [&](bool swingFirst, bool immuneOnArrival = false)
    {
        WaitForAnEarlyBatch();
        _player->AttackStop(); // the shot only stops the attack at its cast
        _victim->SetHealth(MAX_TEST_HEALTH);
        if (swingFirst)
            Swing();

        Cast(_player, shot.get(), _victim);
        if (!swingFirst)
            Swing();

        _victim->ApplySpellImmune(0, IMMUNITY_ID, shot->Id, immuneOnArrival);
        PassBoundary(_player);
        _victim->ApplySpellImmune(0, IMMUNITY_ID, shot->Id, false);
        return MAX_TEST_HEALTH - _victim->GetHealth();
    };

    // most swings miss here, so one is not enough
    for (uint32 i = 0; i < 20; ++i)
    {
        ASSERT_EQ(damageAroundTheShot(i % 2), 0u) << "swing " << i;
        ASSERT_TRUE(_victim->HasAura(shot->Id));
        _victim->RemoveAllAuras();
    }

    // a shot that does nothing on arrival leaves the swings alone; most swings miss here, so they are repeated
    for (bool const swingFirst : { false, true })
    {
        uint32 damage = 0;
        for (uint32 i = 0; i < 100 && !damage; ++i)
            damage = damageAroundTheShot(swingFirst, true);

        EXPECT_GT(damage, 0u) << "swing first " << swingFirst;
    }
}

TEST_F(SpellBatchingCombatTest, ASpellThatStopsTheAttackDropsANextSwingSpell)
{
    // Raptor Strike, then a crowd control that waits for the batch or a projectile
    EnableBatching();
    auto shot = HostileSpell(90407, SPELL_EFFECT_APPLY_AURA, SPELL_ATTR0_CANCELS_AUTO_ATTACK_COMBAT);
    shot->Effects[0].ApplyAuraName = SPELL_AURA_DUMMY;
    shot->Speed = 1000.0f;

    for (SpellInfo const* crowdControl : { _gouge.get(), shot.get() })
    {
        for (uint32 i = 0; i < 5; ++i)
        {
            WaitForAnEarlyBatch();
            Cast(_player, _heroicStrike.get(), _victim);
            Swing();
            Cast(_player, crowdControl, _victim);
            PassBoundary(_player);
            ASSERT_GT(_victim->GetHealth(), MAX_TEST_HEALTH - 100) << "spell " << crowdControl->Id;
            _victim->SetHealth(MAX_TEST_HEALTH);
        }
    }
}

TEST_F(SpellBatchingCombatTest, AVanishDropsTheAttackersOwnHits)
{
    EnableBatching();

    for (uint32 i = 0; i < 20; ++i)
    {
        NextGameTime();
        _player->SetBaseWeaponDamage(BASE_ATTACK, MINDAMAGE, 1000.0f);
        _player->SetBaseWeaponDamage(BASE_ATTACK, MAXDAMAGE, 1000.0f);
        _player->AttackerStateUpdate(_victim, BASE_ATTACK);

        Cast(_player, _damage.get(), _victim);
        Cast(_player, _vanish.get(), _player);
        PassBoundary(_player);
        ASSERT_FALSE(VictimWasHit()) << "swing " << i;
    }
}

// Players of the two factions stay hostile to each other after their duel
TEST_F(SpellBatchingCombatTest, TheEndOfADuelDropsTheSwingsOfIt)
{
    EnableBatching();
    TestPlayer* opponent = CreateTestPlayer(2, "Opponent");
    opponent->SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_WARRIOR);
    opponent->SetNativeDisplayId(TEST_DISPLAY_ID);
    opponent->SetDisplayId(TEST_DISPLAY_ID);
    opponent->SetFaction(TEST_FACTION_HOSTILE_TO_ALL);
    opponent->SetUnitFlag(UNIT_FLAG_PLAYER_CONTROLLED);
    opponent->SetPhaseMask(1, false);
    opponent->SetLevel(1);
    opponent->SetMaxHealth(MAX_TEST_HEALTH);
    opponent->SetHealth(MAX_TEST_HEALTH);
    opponent->SetIsCombatDisallowed(false);
    opponent->SetPvP(true);
    opponent->m_Controlled.insert(_victim);
    ObjectAccessor::AddObject<Player>(opponent);
    _player->duel = std::make_unique<DuelInfo>(opponent, _player, false);
    opponent->duel = std::make_unique<DuelInfo>(_player, _player, false);
    _player->duel->State = opponent->duel->State = DUEL_STATE_IN_PROGRESS;

    WaitForAnEarlyBatch();
    Swing();
    _player->AttackerStateUpdate(opponent, BASE_ATTACK);
    opponent->DuelComplete(DUEL_FLED);
    EXPECT_EQ(_player->duel, nullptr);
    EXPECT_TRUE(_player->CanFightPlayerUnit(opponent));
    PassBoundary(_player);
    PassBoundary(_player);

    EXPECT_FALSE(VictimWasHit());
    EXPECT_EQ(opponent->GetHealth(), MAX_TEST_HEALTH);

    opponent->m_Controlled.clear();
    opponent->GetCombatManager().EndAllCombat();
    ObjectAccessor::RemoveObject<Player>(opponent);
}

TEST_F(SpellBatchingCombatTest, ASwingKeepsTheWeaponItWasMadeWith)
{
    EnableBatching();

    uint32 const damage = DamageOfASwing([this]()
    {
        _player->SetBaseWeaponDamage(BASE_ATTACK, MINDAMAGE, 100.0f);
        _player->SetBaseWeaponDamage(BASE_ATTACK, MAXDAMAGE, 100.0f);
    });
    EXPECT_GT(damage, 500u);
}

// Shadowfury: the hit waits for the batch, and a Vanish of the target in that batch absorbs it
TEST_F(SpellBatchingCombatTest, AGroundSpellWaitsForTheBatch)
{
    EnableBatching();
    _damage->ExplicitTargetMask |= TARGET_FLAG_DEST_LOCATION;

    for (bool const vanish : { true, false })
    {
        WaitForAnEarlyBatch();
        SpellCastTargets targets;
        targets.SetUnitTarget(_victim);
        targets.SetDst(*_victim);
        ASSERT_EQ((new Spell(_player, _damage.get(), TRIGGERED_NONE))->prepare(&targets), SPELL_CAST_OK);
        EXPECT_FALSE(VictimWasHit());
        if (vanish)
            Cast(_victim, _vanish.get(), _victim);

        PassBoundary(_player);
        EXPECT_EQ(VictimWasHit(), !vanish);
        _victim->m_lastSanctuaryTime = 0;
    }
}

// A missile with a trajectory keeps its own travel time
TEST_F(SpellBatchingCombatTest, ATrajectorySpellDoesNotWaitForTheBatch)
{
    EnableBatching();
    _damage->ExplicitTargetMask |= TARGET_FLAG_DEST_LOCATION;

    WaitForAnEarlyBatch();
    SpellCastTargets targets;
    targets.SetUnitTarget(_victim);
    targets.SetDst(*_victim);
    targets.SetSpeed(10.0f);
    ASSERT_EQ((new Spell(_player, _damage.get(), TRIGGERED_NONE))->prepare(&targets), SPELL_CAST_OK);
    EXPECT_TRUE(VictimWasHit());
}
