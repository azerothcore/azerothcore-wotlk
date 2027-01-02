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
#include "Common.h"
#include "DBCStructure.h"
#include "GridTerrainData.h"
#include "IdleMovementGenerator.h"
#include "MotionMaster.h"
#include "MovementGenerator.h"
#include "Opcodes.h"
#include "Player.h"
#include "ScriptDefines/ServerScript.h"
#include "SharedDefines.h"
#include "SpellAuraDefines.h"
#include "SpellAuras.h"
#include "SpellInfo.h"
#include "Unit.h"
#include "WorldConfig.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include "IntegrationTestFixture.h"
#include "SpellInfoTestHelper.h"
#include "TestPlayer.h"
#include "WorldMock.h"
#include "gmock/gmock.h"
#include "gtest/gtest.h"
#include <memory>
#include <ostream>
#include <string>
#include <vector>

/*
 * Mirror timer bars. SMSG_START_MIRROR_TIMER: uint32 timer, uint32 value, uint32 max value, int32 scale, uint8 paused,
 * uint32 spell. SMSG_STOP_MIRROR_TIMER: uint32 timer. The client knows the timers 0 (fatigue), 1 (breath) and
 * 2 (Feign Death); it runs the bar by itself and labels it with the name of the spell.
 */

namespace
{
constexpr uint32 CLIENT_TIMER_FEIGN_DEATH = 2;
constexpr uint32 SPELL_FEIGN_DEATH = 5384;
constexpr uint32 SPELL_PERMANENT_FEIGN = 66804;
constexpr int32 FEIGN_DEATH_DURATION = 360000;
constexpr uint32 FATIGUE_DURATION = MINUTE * IN_MILLISECONDS;
constexpr uint32 BREATH_DURATION = 4000;
constexpr uint32 SPELL_WATER_BREATHING_TEST = 90901;
constexpr uint32 SPELL_SPIRIT_OF_REDEMPTION_TEST = 90902;

struct TimerMessage
{
    uint16 Opcode = 0;
    uint32 Timer = 0;
    uint32 Value = 0;
    uint32 MaxValue = 0;
    int32 Scale = 0;
    uint8 Paused = 0;
    uint32 SpellId = 0;

    bool operator==(TimerMessage const& other) const = default;

    friend void PrintTo(TimerMessage const& message, std::ostream* os)
    {
        *os << (message.Opcode == SMSG_START_MIRROR_TIMER ? "start" : "stop") << " timer " << message.Timer << " value "
            << message.Value << "/" << message.MaxValue << " scale " << message.Scale << " paused "
            << uint32(message.Paused) << " spell " << message.SpellId;
    }
};

TimerMessage Start(uint32 value, uint32 maxValue, uint32 spellId)
{
    return TimerMessage{ SMSG_START_MIRROR_TIMER, CLIENT_TIMER_FEIGN_DEATH, value, maxValue, -1, 0, spellId };
}

TimerMessage Stop()
{
    return TimerMessage{ SMSG_STOP_MIRROR_TIMER, CLIENT_TIMER_FEIGN_DEATH, 0, 0, 0, 0, 0 };
}

TimerMessage Start(MirrorTimerType timer, uint32 value, uint32 maxValue)
{
    return TimerMessage{ SMSG_START_MIRROR_TIMER, uint32(timer), value, maxValue, -1, 0, 0 };
}

TimerMessage Stop(MirrorTimerType timer)
{
    return TimerMessage{ SMSG_STOP_MIRROR_TIMER, uint32(timer), 0, 0, 0, 0, 0 };
}

class MirrorTimerCapture : public ServerScript
{
public:
    MirrorTimerCapture() : ServerScript("MirrorTimerCapture", { SERVERHOOK_ON_PACKET_SENT }) { }

    void OnPacketSent(WorldSession* /*session*/, WorldPacket const& packet) override
    {
        uint16 const opcode = packet.GetOpcode();
        if (!Capturing || (opcode != SMSG_START_MIRROR_TIMER && opcode != SMSG_STOP_MIRROR_TIMER))
            return;

        TimerMessage message;
        message.Opcode = opcode;
        WorldPacket data(packet);
        data >> message.Timer;
        if (message.Opcode == SMSG_START_MIRROR_TIMER)
            data >> message.Value >> message.MaxValue >> message.Scale >> message.Paused >> message.SpellId;
        Sent.push_back(message);
    }

    static void EnsureRegistered()
    {
        if (!Instance)
            Instance = new MirrorTimerCapture();
    }

    inline static MirrorTimerCapture* Instance = nullptr;
    inline static bool Capturing = false;
    inline static std::vector<TimerMessage> Sent;
};

class SwimmingTestPlayer : public TestPlayer
{
public:
    using Player::HandleDrowning;
    using Player::getMaxTimer;
    using TestPlayer::TestPlayer;

    void SetLiquidForTest(uint32 flags, LiquidStatus status)
    {
        _updatePositionData = false;
        _liquidData.Flags = flags;
        _liquidData.Status = status;
        ProcessTerrainStatusUpdate();
    }
};

class PlayerMirrorTimerTest : public IntegrationTestFixture
{
protected:
    void SetUp() override
    {
        IntegrationTestFixture::SetUp();
        MirrorTimerCapture::EnsureRegistered();

        Hunter = CreateTestPlayer(90801, "Hunter");
        Hunter->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
        Hunter->SetLevel(80);
        Hunter->SetMaxHealth(10000);
        Hunter->SetHealth(10000);

        MirrorTimerCapture::Sent.clear();
        MirrorTimerCapture::Capturing = true;
    }

    void TearDown() override
    {
        MirrorTimerCapture::Capturing = false;
        Hunter->RemoveAllAuras();
        if (Swimmer)
        {
            Swimmer->RemoveAllAuras();
            if (Swimmer->IsInWorld())
                Swimmer->RemoveFromWorld();
        }

        IntegrationTestFixture::TearDown();
    }

    SwimmingTestPlayer* CreateSwimmer()
    {
        // The death of a player needs the idle movement
        if (!sMovementGeneratorRegistry->HasItem(IDLE_MOTION_TYPE))
            (new IdleMovementFactory())->RegisterSelf();

        ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_DISABLE_BREATHING)).WillByDefault(Return(SEC_CONSOLE));
        ON_CALL(*GetWorldMock(), getIntConfig(CONFIG_WATER_BREATH_TIMER)).WillByDefault(Return(BREATH_DURATION));

        auto* session = new WorldSession(90901, "Swimmer", 0, nullptr, SEC_PLAYER,
            EXPANSION_WRATH_OF_THE_LICH_KING, 0, LOCALE_enUS, 0, false, false, 0);
        session->InitRBACDataForTest();

        auto* player = new SwimmingTestPlayer(session);
        player->ForceInitValues(90901);
        session->SetPlayer(player);
        player->SetSession(session);
        player->SetMap(GetTestMap());
        player->AddToWorld();
        player->SetFaction(TEST_FACTION_HOSTILE_TO_MONSTERS);
        player->SetLevel(80);
        player->SetMaxHealth(10000);
        player->SetHealth(10000);
        Swimmer = player;
        return player;
    }

    SpellInfo const* BuildAuraSpell(uint32 spellId, AuraType auraType, int32 duration)
    {
        DurationEntries.push_back(std::make_unique<SpellDurationEntry>());
        SpellDurationEntry* entry = DurationEntries.back().get();
        entry->Duration[0] = entry->Duration[1] = entry->Duration[2] = duration;

        SpellInfos.push_back(SpellInfoBuilder()
            .WithId(spellId)
            .WithEffect(0, SPELL_EFFECT_APPLY_AURA, auraType)
            .BuildUnique());
        SpellInfos.back()->DurationEntry = entry;
        return SpellInfos.back().get();
    }

    SpellInfo const* BuildFeignDeath(uint32 spellId, int32 duration)
    {
        return BuildAuraSpell(spellId, SPELL_AURA_FEIGN_DEATH, duration);
    }

    TestPlayer* Hunter = nullptr;
    SwimmingTestPlayer* Swimmer = nullptr;
    // The auras keep pointers to these until TearDown
    std::vector<std::unique_ptr<SpellDurationEntry>> DurationEntries;
    std::vector<std::unique_ptr<SpellInfo>> SpellInfos;
};
} // namespace

TEST_F(PlayerMirrorTimerTest, FeignDeathShowsAndRemovesItsBar)
{
    SpellInfo const* feignDeath = BuildFeignDeath(SPELL_FEIGN_DEATH, FEIGN_DEATH_DURATION);

    ASSERT_NE(Hunter->AddAura(feignDeath, 0x1, Hunter), nullptr);
    EXPECT_THAT(MirrorTimerCapture::Sent,
        ElementsAre(Start(FEIGN_DEATH_DURATION, FEIGN_DEATH_DURATION, SPELL_FEIGN_DEATH)));

    MirrorTimerCapture::Sent.clear();
    Hunter->RemoveAurasDueToSpell(SPELL_FEIGN_DEATH);
    EXPECT_THAT(MirrorTimerCapture::Sent, ElementsAre(Stop()));
}

// The bar can't show an aura without an end, and it has to stay while a second aura still runs
TEST_F(PlayerMirrorTimerTest, FeignDeathBarFollowsTheAuraThatRunsOut)
{
    SpellInfo const* permanent = BuildFeignDeath(SPELL_PERMANENT_FEIGN, -1);
    SpellInfo const* feignDeath = BuildFeignDeath(SPELL_FEIGN_DEATH, FEIGN_DEATH_DURATION);

    Aura* aura = Hunter->AddAura(feignDeath, 0x1, Hunter);
    ASSERT_NE(aura, nullptr);
    aura->SetDuration(200000);
    MirrorTimerCapture::Sent.clear();

    ASSERT_NE(Hunter->AddAura(permanent, 0x1, Hunter), nullptr);
    Hunter->RemoveAurasDueToSpell(SPELL_PERMANENT_FEIGN);
    EXPECT_THAT(MirrorTimerCapture::Sent, ElementsAre(Start(200000, FEIGN_DEATH_DURATION, SPELL_FEIGN_DEATH),
        Start(200000, FEIGN_DEATH_DURATION, SPELL_FEIGN_DEATH)));
}

// The client refuses the dungeon teleport while the fatigue bar runs down, not while it fills up again
TEST_F(PlayerMirrorTimerTest, FatigueIsActiveOnlyWhileItRunsDown)
{
    SwimmingTestPlayer* swimmer = new SwimmingTestPlayer(Hunter->GetSession());
    swimmer->ForceInitValues(90802);
    swimmer->SetMap(GetTestMap());
    swimmer->SetMaxHealth(10000);
    swimmer->SetHealth(10000);

    swimmer->SetLiquidForTest(MAP_LIQUID_TYPE_OCEAN | MAP_LIQUID_TYPE_DARK_WATER, LIQUID_MAP_WATER_WALK);
    swimmer->HandleDrowning(100);
    swimmer->HandleDrowning(100);
    EXPECT_TRUE(swimmer->IsMirrorTimerActive(FATIGUE_TIMER));

    swimmer->HandleDrowning(20000);
    EXPECT_TRUE(swimmer->IsMirrorTimerActive(FATIGUE_TIMER));

    swimmer->SetLiquidForTest(MAP_LIQUID_TYPE_OCEAN, LIQUID_MAP_WATER_WALK);
    swimmer->HandleDrowning(100);
    EXPECT_FALSE(swimmer->IsMirrorTimerActive(FATIGUE_TIMER));
}

TEST_F(PlayerMirrorTimerTest, DeadCorpseInDarkWaterDoesNotRestartFatigue)
{
    SwimmingTestPlayer* swimmer = CreateSwimmer();
    swimmer->SetLiquidForTest(MAP_LIQUID_TYPE_OCEAN | MAP_LIQUID_TYPE_DARK_WATER, LIQUID_MAP_WATER_WALK);
    swimmer->HandleDrowning(100);
    ASSERT_TRUE(swimmer->IsMirrorTimerActive(FATIGUE_TIMER));

    swimmer->SetHealth(0);
    swimmer->setDeathState(DeathState::JustDied);
    swimmer->KillPlayer();
    MirrorTimerCapture::Sent.clear();

    swimmer->HandleDrowning(100);
    EXPECT_THAT(MirrorTimerCapture::Sent, IsEmpty());
    EXPECT_FALSE(swimmer->IsMirrorTimerActive(FATIGUE_TIMER));

    // Releasing spirit to ghost in dark water still runs the fatigue bar
    swimmer->setDeathState(DeathState::Dead);
    swimmer->SetPlayerFlag(PLAYER_FLAGS_GHOST);
    swimmer->HandleDrowning(100);
    EXPECT_THAT(MirrorTimerCapture::Sent,
        ElementsAre(Start(FATIGUE_TIMER, FATIGUE_DURATION, FATIGUE_DURATION)));
    EXPECT_TRUE(swimmer->IsMirrorTimerActive(FATIGUE_TIMER));
}

TEST_F(PlayerMirrorTimerTest, SpiritOfRedemptionDoesNotRestartMirrorTimers)
{
    SwimmingTestPlayer* swimmer = CreateSwimmer();
    swimmer->SetLiquidForTest(MAP_LIQUID_TYPE_OCEAN | MAP_LIQUID_TYPE_DARK_WATER, LIQUID_MAP_UNDER_WATER);
    swimmer->HandleDrowning(100);
    ASSERT_TRUE(swimmer->IsMirrorTimerActive(BREATH_TIMER));
    ASSERT_TRUE(swimmer->IsMirrorTimerActive(FATIGUE_TIMER));

    SpellInfo const* spirit = BuildAuraSpell(SPELL_SPIRIT_OF_REDEMPTION_TEST, SPELL_AURA_SPIRIT_OF_REDEMPTION, 60000);
    ASSERT_NE(swimmer->AddAura(spirit, 0x1, swimmer), nullptr);
    MirrorTimerCapture::Sent.clear();

    swimmer->HandleDrowning(100);
    EXPECT_THAT(MirrorTimerCapture::Sent, IsEmpty());
    EXPECT_FALSE(swimmer->IsMirrorTimerActive(BREATH_TIMER));
    EXPECT_FALSE(swimmer->IsMirrorTimerActive(FATIGUE_TIMER));
    EXPECT_EQ(swimmer->getMaxTimer(FIRE_TIMER), DISABLED_MIRROR_TIMER);
}

TEST_F(PlayerMirrorTimerTest, WaterBreathingOnDrowningTickStopsBreathWithoutDamage)
{
    SwimmingTestPlayer* swimmer = CreateSwimmer();
    swimmer->SetLiquidForTest(MAP_LIQUID_TYPE_WATER, LIQUID_MAP_UNDER_WATER);
    swimmer->HandleDrowning(100);
    swimmer->HandleDrowning(BREATH_DURATION);

    uint32 const healthBefore = swimmer->GetHealth();
    SpellInfo const* waterBreathing = BuildAuraSpell(SPELL_WATER_BREATHING_TEST, SPELL_AURA_WATER_BREATHING, 60000);
    ASSERT_NE(swimmer->AddAura(waterBreathing, 0x1, swimmer), nullptr);
    MirrorTimerCapture::Sent.clear();

    swimmer->HandleDrowning(500);
    EXPECT_THAT(MirrorTimerCapture::Sent, ElementsAre(Stop(BREATH_TIMER)));
    EXPECT_FALSE(swimmer->IsMirrorTimerActive(BREATH_TIMER));
    EXPECT_EQ(swimmer->GetHealth(), healthBefore);

    swimmer->HandleDrowning(1000);
    EXPECT_EQ(swimmer->GetHealth(), healthBefore);
}

TEST_F(PlayerMirrorTimerTest, ResyncOnDamageTickSendsBreathAndFatigueBars)
{
    SwimmingTestPlayer* swimmer = CreateSwimmer();

    // Fatigue bar resync on a damage tick
    swimmer->SetLiquidForTest(MAP_LIQUID_TYPE_OCEAN | MAP_LIQUID_TYPE_DARK_WATER, LIQUID_MAP_WATER_WALK);
    swimmer->HandleDrowning(100);
    swimmer->HandleDrowning(FATIGUE_DURATION - 200);

    uint32 const healthBeforeFatigue = swimmer->GetHealth();
    swimmer->UpdateMirrorTimers();
    MirrorTimerCapture::Sent.clear();

    swimmer->HandleDrowning(500);
    EXPECT_THAT(MirrorTimerCapture::Sent, ElementsAre(Start(FATIGUE_TIMER, 200, FATIGUE_DURATION)));
    EXPECT_LT(swimmer->GetHealth(), healthBeforeFatigue);

    // Breath bar resync on a damage tick
    swimmer->StopMirrorTimers();
    swimmer->SetHealth(swimmer->GetMaxHealth());
    swimmer->SetLiquidForTest(MAP_LIQUID_TYPE_WATER, LIQUID_MAP_UNDER_WATER);
    swimmer->HandleDrowning(100);
    swimmer->HandleDrowning(BREATH_DURATION - 200);

    uint32 const healthBeforeBreath = swimmer->GetHealth();
    swimmer->UpdateMirrorTimers();
    MirrorTimerCapture::Sent.clear();

    swimmer->HandleDrowning(500);
    EXPECT_THAT(MirrorTimerCapture::Sent, ElementsAre(Start(BREATH_TIMER, 200, BREATH_DURATION)));
    EXPECT_LT(swimmer->GetHealth(), healthBeforeBreath);
}
