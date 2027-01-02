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

// Game headers before IntegrationTestFixture.h (which pulls in using namespace testing).
#include "DBCStores.h"
#include "Define.h"
#include "Duration.h"
#include "GameTime.h"
#include "MotionMaster.h"
#include "MovementGenerator.h"
#include "Object.h"
#include "ObjectAccessor.h"
#include "ObjectVisibilityContainer.h"
#include "Opcodes.h"
#include "Player.h"
#include "ScriptDefines/PlayerScript.h"
#include "ScriptDefines/ServerScript.h"
#include "SharedDefines.h"
#include "UpdateFields.h"
#include "Vehicle.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include "SpellInfoTestHelper.h"
#include <gtest/gtest.h>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace
{
constexpr uint32 TEST_MAX_HEALTH = 10000;
constexpr uint32 TEST_DISPLAY_ID = 90130;
constexpr uint32 TEST_MODEL_ID = 90130;
constexpr uint32 TEST_VEHICLE_ID = 90130;
constexpr uint32 TEST_SEAT_ID = 90130;
constexpr uint32 RIDE_VEHICLE_SPELL_ID = 46598;

struct DuelWinnerPacket
{
    WorldSession* Receiver = nullptr;
    uint8 Flag = 0;
    std::string Winner;
    std::string Loser;
};

// Collects SMSG_DUEL_WINNER sent to each session
class DuelWinnerCapture : public ServerScript
{
public:
    DuelWinnerCapture() : ServerScript("DuelWinnerCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* session, WorldPacket const& packet) override
    {
        if (!Capturing || packet.GetOpcode() != SMSG_DUEL_WINNER)
            return;

        DuelWinnerPacket rec;
        rec.Receiver = session;
        WorldPacket copy(packet);
        copy.rpos(0);
        copy >> rec.Flag >> rec.Winner >> rec.Loser;
        Sent.push_back(std::move(rec));
    }

    static void Start()
    {
        if (!Instance)
            Instance = new DuelWinnerCapture();

        Sent.clear();
        Capturing = true;
    }

    static void Stop()
    {
        Capturing = false;
        Sent.clear();
    }

    static std::vector<DuelWinnerPacket> For(Player const* player)
    {
        std::vector<DuelWinnerPacket> out;
        for (DuelWinnerPacket const& rec : Sent)
            if (rec.Receiver == player->GetSession())
                out.push_back(rec);

        return out;
    }

    inline static DuelWinnerCapture* Instance = nullptr;
    inline static bool Capturing = false;
    inline static std::vector<DuelWinnerPacket> Sent;
};

void ExpectWinnerPacket(Player const* player, uint8 flag)
{
    std::vector<DuelWinnerPacket> packets = DuelWinnerCapture::For(player);
    ASSERT_EQ(packets.size(), 1u) << player->GetGUID().ToString();
    EXPECT_EQ(packets[0].Flag, flag);
    EXPECT_EQ(packets[0].Winner, "Opponent");
    EXPECT_EQ(packets[0].Loser, "Duelist");
}

// Keeps how the last duel ended
class DuelResultCapture : public PlayerScript
{
public:
    DuelResultCapture() : PlayerScript("DuelResultCapture", { PLAYERHOOK_ON_DUEL_END }) { }

    void OnPlayerDuelEnd(Player* /*winner*/, Player* /*loser*/, DuelCompleteType type) override
    {
        Result = type;
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new DuelResultCapture();
    }

    inline static DuelResultCapture* Instance = nullptr;
    inline static std::optional<DuelCompleteType> Result;
};

// Two players, a creature that takes no part in their duel, and a mount and a pet for mounted duels
class DuelValidationTest : public IntegrationTestFixture
{
protected:
    static void SetUpTestSuite()
    {
        // A dying creature reads its collision height
        auto* modelData = new CreatureModelDataEntry{};
        modelData->Id = TEST_MODEL_ID;
        modelData->Scale = 1.0f;
        modelData->CollisionHeight = 2.0f;
        sCreatureModelDataStore.SetEntry(TEST_MODEL_ID, modelData);

        auto* displayInfo = new CreatureDisplayInfoEntry{};
        displayInfo->Displayid = TEST_DISPLAY_ID;
        displayInfo->ModelId = TEST_MODEL_ID;
        displayInfo->scale = 1.0f;
        sCreatureDisplayInfoStore.SetEntry(TEST_DISPLAY_ID, displayInfo);

        auto* seat = new VehicleSeatEntry{};
        seat->m_ID = TEST_SEAT_ID;
        seat->m_flags = VEHICLE_SEAT_FLAG_CAN_ENTER_OR_EXIT;
        sVehicleSeatStore.SetEntry(TEST_SEAT_ID, seat);

        auto* vehicle = new VehicleEntry{};
        vehicle->m_ID = TEST_VEHICLE_ID;
        vehicle->m_seatID[0] = TEST_SEAT_ID;
        sVehicleStore.SetEntry(TEST_VEHICLE_ID, vehicle);
    }

    static void TearDownTestSuite()
    {
        sVehicleStore.SetEntry(TEST_VEHICLE_ID, nullptr);
        sVehicleSeatStore.SetEntry(TEST_SEAT_ID, nullptr);
        sCreatureDisplayInfoStore.SetEntry(TEST_DISPLAY_ID, nullptr);
        sCreatureModelDataStore.SetEntry(TEST_MODEL_ID, nullptr);
    }

    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        DuelResultCapture::EnsureRegistered();
        DuelResultCapture::Result.reset();

        if (!sMovementGeneratorRegistry->HasItem(IDLE_MOTION_TYPE))
            (new IdleMovementFactory())->RegisterSelf();

        _duelist = CreateDuelist(1, "Duelist");
        _opponent = CreateDuelist(2, "Opponent");
        _creature = AddCreature(10, 12345, TEST_FACTION_HOSTILE_TO_ALL);

        _mount = AddCreature(11, 12346, TEST_FACTION_HOSTILE_TO_MONSTERS);
        _mount->AddUnitTypeMask(UNIT_MASK_VEHICLE);
        _mount->SetControlledByPlayer(true);
        _mount->SetUInt32Value(UNIT_FIELD_DISPLAYID, TEST_DISPLAY_ID);
        _mount->SetUInt32Value(UNIT_FIELD_NATIVEDISPLAYID, TEST_DISPLAY_ID);
        _mount->SetCharmerGUID(_duelist->GetGUID());

        _opponentPet = AddCreature(12, 12347, TEST_FACTION_HOSTILE_TO_MONSTERS);
        _opponentPet->SetControlledByPlayer(true);
        _opponentPet->SetOwnerGUID(_opponent->GetGUID());
    }

    void TearDown() override
    {
        DuelWinnerCapture::Stop();
        if (_duelist->GetVehicle())
            _duelist->_ExitVehicle();

        if (_mount->GetVehicleKit())
            _mount->RemoveVehicleKit();

        for (TestPlayer* player : { _duelist, _opponent })
        {
            player->AttackStop();
            player->RemoveAllAttackers();
            player->GetCombatManager().EndAllCombat();
            player->duel.reset();
            ObjectAccessor::RemoveObject<Player>(player);
        }

        _mount->SetCharmerGUID(ObjectGuid::Empty);
        for (TestCreature* creature : { _creature, _mount, _opponentPet })
        {
            creature->CleanupCombatState();
            GetTestMap()->GetObjectsStore().Remove<Creature>(creature->GetGUID());
        }

        IntegrationTestFixture::TearDown();
    }

    TestPlayer* CreateDuelist(ObjectGuid::LowType guidLow, std::string const& name)
    {
        TestPlayer* player = CreateTestPlayer(guidLow, name);
        player->SetName(name);
        player->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
        player->SetUnitFlag(UNIT_FLAG_PLAYER_CONTROLLED);
        player->SetUInt32Value(UNIT_FIELD_DISPLAYID, TEST_DISPLAY_ID);
        player->SetUInt32Value(UNIT_FIELD_NATIVEDISPLAYID, TEST_DISPLAY_ID);
        player->SetPhaseMask(1, false);
        player->SetLevel(80);
        player->SetMaxHealth(TEST_MAX_HEALTH);
        player->SetHealth(TEST_MAX_HEALTH);
        ObjectAccessor::AddObject<Player>(player);
        return player;
    }

    TestCreature* AddCreature(ObjectGuid::LowType guidLow, uint32 entry, uint32 faction)
    {
        TestCreature* creature = CreateTestCreature(guidLow, entry, faction);
        GetTestMap()->GetObjectsStore().Insert<Creature>(creature->GetGUID(), creature);
        return creature;
    }

    void SetDuel(DuelState state, bool isMounted = false)
    {
        _duelist->duel = std::make_unique<DuelInfo>(_opponent, _opponent, isMounted);
        _opponent->duel = std::make_unique<DuelInfo>(_duelist, _opponent, isMounted);
        _duelist->duel->State = _opponent->duel->State = state;
    }

    // A weapon can deal two kinds of damage in one hit
    void HitWithTwoDamages(Unit* victim)
    {
        CalcDamageInfo hit{};
        hit.attacker = _opponent;
        hit.target = victim;
        hit.damages[0].damageSchoolMask = SPELL_SCHOOL_MASK_NORMAL;
        hit.damages[0].damage = TEST_MAX_HEALTH;
        hit.damages[1].damageSchoolMask = SPELL_SCHOOL_MASK_NATURE;
        hit.damages[1].damage = 20;
        hit.attackType = BASE_ATTACK;
        hit.TargetState = VICTIMSTATE_HIT;
        hit.hitOutCome = MELEE_HIT_NORMAL;
        _opponent->DealMeleeDamage(&hit, false);
    }

    // Seats the duelist on the mount with a CONTROL_VEHICLE aura, like a tournament mount does
    void RideMount()
    {
        _rideInfo = SpellInfoBuilder()
            .WithId(RIDE_VEHICLE_SPELL_ID)
            .WithEffect(0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_CONTROL_VEHICLE)
            .WithEffectBasePoints(0, 0)
            .WithEffectDieSides(0, 1)
            .BuildUnique();
        _rideDuration.Duration[0] = _rideDuration.Duration[1] = _rideDuration.Duration[2] = -1;
        _rideInfo->DurationEntry = &_rideDuration;

        ASSERT_TRUE(_mount->CreateVehicleKit(TEST_VEHICLE_ID, 12346));
        ASSERT_NE(_duelist->AddAura(_rideInfo.get(), 0x1, _mount), nullptr);
        ASSERT_EQ(_duelist->GetVehicleBase(), _mount);
    }

    // Players of two factions with PvP enabled, who can fight on after their duel
    void MakeEnemies()
    {
        _opponent->SetFaction(TEST_FACTION_HOSTILE_TO_ALL);
        _duelist->SetPvP(true);
        _opponent->SetPvP(true);
    }

    void SetSureHits()
    {
        _opponent->m_modMeleeHitChance = 100.0f;
        _opponent->SetBaseWeaponDamage(BASE_ATTACK, MINDAMAGE, 1000.0f);
        _opponent->SetBaseWeaponDamage(BASE_ATTACK, MAXDAMAGE, 1000.0f);
        _duelist->SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_PRIEST);
        _duelist->SetLevel(1);
    }

    static void Hit(Unit* attacker, Unit* victim, uint32 damage)
    {
        Unit::DealDamage(attacker, victim, damage, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
    }

    SpellDurationEntry _rideDuration{};
    std::unique_ptr<SpellInfo> _rideInfo;
    TestPlayer* _duelist = nullptr;
    TestPlayer* _opponent = nullptr;
    TestCreature* _creature = nullptr;
    TestCreature* _mount = nullptr;
    TestCreature* _opponentPet = nullptr;
};
}

// cppcheck-suppress syntaxError
TEST_F(DuelValidationTest, OtherAttackerLeavingOneHealthDoesNotEndDuel)
{
    SetDuel(DUEL_STATE_IN_PROGRESS);

    Hit(_creature, _duelist, TEST_MAX_HEALTH - 1);

    EXPECT_EQ(_duelist->GetHealth(), 1u);
    ASSERT_NE(_duelist->duel, nullptr);
    EXPECT_EQ(_duelist->duel->State, DUEL_STATE_IN_PROGRESS);

    // The opponent's next hit still decides the duel
    Hit(_opponent, _duelist, 100);

    EXPECT_EQ(_duelist->GetHealth(), 1u);
    EXPECT_EQ(_duelist->duel, nullptr);
    EXPECT_EQ(_opponent->duel, nullptr);
}

TEST_F(DuelValidationTest, OwnDamageLeavingOneHealthDoesNotEndDuel)
{
    SetDuel(DUEL_STATE_IN_PROGRESS);

    Hit(_duelist, _duelist, TEST_MAX_HEALTH - 1);

    EXPECT_EQ(_duelist->GetHealth(), 1u);
    ASSERT_NE(_duelist->duel, nullptr);
    EXPECT_EQ(_duelist->duel->State, DUEL_STATE_IN_PROGRESS);
}

TEST_F(DuelValidationTest, OtherAttackerLeavingMountOneHealthDoesNotEndMountedDuel)
{
    SetDuel(DUEL_STATE_IN_PROGRESS, true);

    Hit(_creature, _mount, TEST_MAX_HEALTH - 1);

    EXPECT_EQ(_mount->GetHealth(), 1u);
    ASSERT_NE(_duelist->duel, nullptr);
    EXPECT_EQ(_duelist->duel->State, DUEL_STATE_IN_PROGRESS);
}

TEST_F(DuelValidationTest, OpponentPetEndsMountedDuelWithoutKillingMount)
{
    SetDuel(DUEL_STATE_IN_PROGRESS, true);

    Hit(_opponentPet, _mount, TEST_MAX_HEALTH);

    EXPECT_TRUE(_mount->IsAlive());
    EXPECT_EQ(_mount->GetHealth(), 1u);
    EXPECT_EQ(DuelResultCapture::Result, DUEL_WON);
    EXPECT_EQ(_duelist->duel, nullptr);
    EXPECT_EQ(_opponent->duel, nullptr);
}

TEST_F(DuelValidationTest, LethalHitBeforeDuelStartsKills)
{
    for (DuelState state : { DUEL_STATE_CHALLENGED, DUEL_STATE_COUNTDOWN })
    {
        SCOPED_TRACE(state);
        _duelist->setDeathState(DeathState::Alive);
        _duelist->SetHealth(TEST_MAX_HEALTH);
        SetDuel(state);

        Hit(_opponent, _duelist, TEST_MAX_HEALTH);

        EXPECT_FALSE(_duelist->IsAlive());
        EXPECT_EQ(_duelist->GetHealth(), 0u);
        EXPECT_EQ(_duelist->duel, nullptr);
        EXPECT_EQ(_opponent->duel, nullptr);
    }
}

TEST_F(DuelValidationTest, SecondDamageOfDecidingHitDoesNotKillLoser)
{
    SetDuel(DUEL_STATE_IN_PROGRESS);

    HitWithTwoDamages(_duelist);

    EXPECT_EQ(DuelResultCapture::Result, DUEL_WON);
    EXPECT_TRUE(_duelist->IsAlive());
    EXPECT_EQ(_duelist->GetHealth(), 1u);
}

TEST_F(DuelValidationTest, SecondDamageOfDecidingHitDoesNotKillLoserOnPassengerMount)
{
    SetDuel(DUEL_STATE_IN_PROGRESS);
    _duelist->AddUnitTypeMask(UNIT_MASK_VEHICLE);

    HitWithTwoDamages(_duelist);

    EXPECT_EQ(DuelResultCapture::Result, DUEL_WON);
    EXPECT_TRUE(_duelist->IsAlive());
    EXPECT_EQ(_duelist->GetHealth(), 1u);
}

TEST_F(DuelValidationTest, SecondDamageOfDecidingHitDoesNotKillDuelMount)
{
    SetDuel(DUEL_STATE_IN_PROGRESS, true);

    HitWithTwoDamages(_mount);

    EXPECT_EQ(DuelResultCapture::Result, DUEL_WON);
    EXPECT_TRUE(_mount->IsAlive());
    EXPECT_EQ(_mount->GetHealth(), 1u);
}

TEST_F(DuelValidationTest, ExtraAttacksStopWithTheDuel)
{
    SetDuel(DUEL_STATE_IN_PROGRESS);
    _opponent->SetStatFloatValue(UNIT_FIELD_MINDAMAGE, 200.0f);
    _opponent->SetStatFloatValue(UNIT_FIELD_MAXDAMAGE, 200.0f);
    _duelist->SetByteValue(UNIT_FIELD_BYTES_0, 1, CLASS_PRIEST);
    _duelist->SetHealth(10);

    // Enough attacks that at least two of them hit
    _opponent->HandleProcExtraAttackFor(_duelist, 50);

    EXPECT_EQ(DuelResultCapture::Result, DUEL_WON);
    EXPECT_TRUE(_duelist->IsAlive());
    EXPECT_EQ(_duelist->GetHealth(), 1u);
}

TEST_F(DuelValidationTest, ExtraAttacksStopWithTheDuelOfEnemies)
{
    SetDuel(DUEL_STATE_IN_PROGRESS);
    MakeEnemies();
    SetSureHits();
    _duelist->SetHealth(10);

    _opponent->HandleProcExtraAttackFor(_duelist, 10);

    ASSERT_TRUE(_opponent->CanFightPlayerUnit(_duelist));
    EXPECT_EQ(DuelResultCapture::Result, DUEL_WON);
    EXPECT_TRUE(_duelist->IsAlive());
    EXPECT_EQ(_duelist->GetHealth(), 1u);
}

TEST_F(DuelValidationTest, ExtraAttacksGrantedByTheDecidingHitDoNotKillAnEnemy)
{
    SetDuel(DUEL_STATE_IN_PROGRESS);
    MakeEnemies();
    SetSureHits();

    _opponent->GetMotionMaster()->MoveIdle();

    // The attacks are granted after the damage and made in the next update
    Hit(_opponent, _duelist, TEST_MAX_HEALTH);
    ASSERT_EQ(_opponent->duel, nullptr);
    _opponent->SetLastDamagedTargetGuid(_duelist->GetGUID());
    _opponent->SetLastExtraAttackSpell(SPELL_SWORD_SPECIALIZATION);
    _opponent->AddExtraAttacks(10);
    _opponent->Unit::Update(1);

    ASSERT_TRUE(_opponent->CanFightPlayerUnit(_duelist));
    EXPECT_TRUE(_duelist->IsAlive());
    EXPECT_EQ(_duelist->GetHealth(), 1u);
}

TEST_F(DuelValidationTest, DeathOfMountCancelsDuelAndStopsFight)
{
    SetDuel(DUEL_STATE_COUNTDOWN, true);
    RideMount();
    _opponent->Attack(_duelist, false);
    ASSERT_EQ(_opponent->GetVictim(), _duelist);

    Hit(_opponent, _mount, TEST_MAX_HEALTH);

    EXPECT_FALSE(_mount->IsAlive());
    EXPECT_EQ(_duelist->GetVehicle(), nullptr);
    EXPECT_EQ(DuelResultCapture::Result, DUEL_INTERRUPTED);
    EXPECT_EQ(_duelist->duel, nullptr);
    EXPECT_EQ(_opponent->GetVictim(), nullptr);
}

TEST_F(DuelValidationTest, DeathOfRiderCancelsMountedDuel)
{
    SetDuel(DUEL_STATE_IN_PROGRESS, true);
    RideMount();

    // A dying rider is already dead before leaving the mount
    _duelist->setDeathState(DeathState::JustDied);
    ASSERT_NE(_duelist->duel, nullptr);
    _duelist->ExitVehicle();

    EXPECT_TRUE(_mount->IsAlive());
    EXPECT_EQ(DuelResultCapture::Result, DUEL_INTERRUPTED);
    EXPECT_EQ(_duelist->duel, nullptr);
}

TEST_F(DuelValidationTest, DuelBeginsOnlyWhenTheCountdownHasEnded)
{
    GameTime::UpdateGameTimers();
    _duelist->GetMotionMaster()->Initialize();
    _opponent->GetMotionMaster()->Initialize();
    SetDuel(DUEL_STATE_CHALLENGED);

    WorldPacket packet(CMSG_DUEL_ACCEPTED, 8);
    packet << _opponent->GetGuidValue(PLAYER_DUEL_ARBITER);
    _duelist->GetSession()->HandleDuelAcceptedOpcode(packet);
    ASSERT_EQ(_duelist->duel->State, DUEL_STATE_COUNTDOWN);
    EXPECT_EQ(_duelist->duel->CountdownEnd, GameTime::Now() + 3s);
    EXPECT_EQ(_opponent->duel->CountdownEnd, GameTime::Now() + 3s);

    // The second in which the countdown ends has begun, but the 3 seconds are not over
    time_t const now = GameTime::GetGameTime().count();
    _duelist->duel->StartTime = _opponent->duel->StartTime = now - 1;
    _duelist->Update(1);
    _opponent->Update(1);

    for (Player* player : { _duelist, _opponent })
    {
        ASSERT_NE(player->duel, nullptr);
        EXPECT_EQ(player->duel->State, DUEL_STATE_COUNTDOWN);
        EXPECT_EQ(player->GetUInt32Value(PLAYER_DUEL_TEAM), 0u);
    }

    _duelist->duel->CountdownEnd = _opponent->duel->CountdownEnd = GameTime::Now();
    _opponent->Update(1);

    for (Player* player : { _duelist, _opponent })
    {
        ASSERT_NE(player->duel, nullptr);
        EXPECT_EQ(player->duel->State, DUEL_STATE_IN_PROGRESS);
        EXPECT_EQ(player->duel->StartTime, now);
        EXPECT_NE(player->GetUInt32Value(PLAYER_DUEL_TEAM), 0u);
    }
}

TEST_F(DuelValidationTest, DuelWinnerReachesWinnerAndSpectatorWhenLoserHidden)
{
    SetDuel(DUEL_STATE_IN_PROGRESS);
    TestPlayer* spectator = CreateTestPlayer(3, "Spectator");
    spectator->GetObjectVisibilityContainer().LinkWorldObjectVisibility(_opponent);
    _duelist->GetObjectVisibilityContainer().LinkWorldObjectVisibility(_opponent);

    DuelWinnerCapture::Start();
    _duelist->DuelComplete(DUEL_WON);

    ExpectWinnerPacket(_duelist, 0u);
    ExpectWinnerPacket(_opponent, 0u);
    ExpectWinnerPacket(spectator, 0u);

    // When both duelists see each other, each still gets the message once
    SetDuel(DUEL_STATE_IN_PROGRESS);
    _opponent->GetObjectVisibilityContainer().LinkWorldObjectVisibility(_duelist);

    DuelWinnerCapture::Start();
    _duelist->DuelComplete(DUEL_WON);

    ExpectWinnerPacket(_duelist, 0u);
    ExpectWinnerPacket(_opponent, 0u);
    ExpectWinnerPacket(spectator, 0u);
}

TEST_F(DuelValidationTest, DuelFledReachesBothDuelistsAndWinnerSpectatorOnly)
{
    SetDuel(DUEL_STATE_IN_PROGRESS);
    TestPlayer* winnerSpectator = CreateTestPlayer(3, "WinnerSpectator");
    TestPlayer* loserSpectator = CreateTestPlayer(4, "LoserSpectator");

    winnerSpectator->GetObjectVisibilityContainer().LinkWorldObjectVisibility(_opponent);
    loserSpectator->GetObjectVisibilityContainer().LinkWorldObjectVisibility(_duelist);

    DuelWinnerCapture::Start();
    _duelist->DuelComplete(DUEL_FLED);

    ExpectWinnerPacket(_duelist, 1u);
    ExpectWinnerPacket(_opponent, 1u);
    ExpectWinnerPacket(winnerSpectator, 1u);
    EXPECT_TRUE(DuelWinnerCapture::For(loserSpectator).empty());
}
