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
#include "Map.h"
#include "Opcodes.h"
#include "ScriptDefines/ServerScript.h"
#include "SpellAuras.h"
#include "WorldPacket.h"
#include "IntegrationTestFixture.h"
#include "SpellInfoTestHelper.h"
#include "gmock/gmock.h"
#include "gtest/gtest.h"
#include <memory>
#include <ostream>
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
        IntegrationTestFixture::TearDown();
    }

    SpellInfo const* BuildFeignDeath(uint32 spellId, int32 duration)
    {
        DurationEntries.push_back(std::make_unique<SpellDurationEntry>());
        SpellDurationEntry* entry = DurationEntries.back().get();
        entry->Duration[0] = entry->Duration[1] = entry->Duration[2] = duration;

        SpellInfos.push_back(SpellInfoBuilder()
            .WithId(spellId)
            .WithEffect(0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_FEIGN_DEATH)
            .BuildUnique());
        SpellInfos.back()->DurationEntry = entry;
        return SpellInfos.back().get();
    }

    TestPlayer* Hunter = nullptr;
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
