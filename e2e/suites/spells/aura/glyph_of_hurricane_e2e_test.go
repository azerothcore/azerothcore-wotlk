//go:build e2e

package aura_test

import (
	"bytes"
	"encoding/binary"
	"math"
	"strconv"
	"sync"
	"testing"
	"time"

	_ "github.com/go-sql-driver/mysql"

	"github.com/azerothcore/AzerothGhost/e2e/e2eharness"
	"github.com/azerothcore/azerothcore-wotlk/e2e/internal/meta"
)

// Issue: https://github.com/azerothcore/azerothcore-wotlk/issues/26877
//
// Glyph of Hurricane (54831) adds a flat -20 SPELLMOD_EFFECT1 to Hurricane, which turns on the 0-point slow in
// the channel's first effect. The damage spells Hurricane triggers share its family flags and deal their damage
// in their first effect, so each tick lost 20 damage too: 20% at rank 1, whose tick deals 100.
// Drive: a level 80 druid with no gear channels Hurricane rank 1 (16914) on a Heroic Training Dummy, then again
// with the glyph put on by `.aura`.
// Oracle: non-crit, unresisted ticks (42231) in SMSG_SPELLNONMELEEDAMAGELOG deal the same damage with and without
// the glyph, and with the glyph the dummy's run speed in SMSG_SPLINE_SET_RUN_SPEED drops to 80% of the speed it
// gets back once the channel ends.

const (
	hurricaneSpellRank1    = uint32(16914)
	hurricaneSpellTick     = uint32(42231)
	hurricaneSpellGlyph    = uint32(54831)
	hurricaneOpDamageLog   = uint16(0x0250)
	hurricaneOpRunSpeed    = uint16(0x02FE)
	hurricaneOpCancelChan  = uint16(0x013B)
	hurricaneHitCrit       = uint32(0x2)
	hurricaneWantTicks     = 3
	hurricaneChannelLength = 10 * time.Second
	// The L83 dummy resists or dodges some ticks: 3 clean ticks out of a 10-tick channel almost always land.
	hurricaneMaxChannels = 3
	hurricaneSlowedRatio = 0.8
)

type hurricaneLog struct {
	mu     sync.Mutex
	ticks  []uint32
	speeds []float32
}

func (l *hurricaneLog) cleanTicks() []uint32 {
	l.mu.Lock()
	defer l.mu.Unlock()
	return append([]uint32(nil), l.ticks...)
}

func (l *hurricaneLog) runSpeeds() []float32 {
	l.mu.Lock()
	defer l.mu.Unlock()
	return append([]float32(nil), l.speeds...)
}

// watchHurricane records the damage of the druid's non-crit, unresisted Hurricane ticks on the dummy, and every
// run speed the server sends for the dummy.
func watchHurricane(t *testing.T, druid *e2eharness.ScenarioBot, dummy uint64) *hurricaneLog {
	t.Helper()
	l := &hurricaneLog{}
	cancel := druid.World.AddPacketHook(func(opcode uint16, data []byte) {
		r := bytes.NewReader(data)
		switch opcode {
		case hurricaneOpRunSpeed:
			var speed float32
			if guid, ok := readPackedGUID(r); !ok || guid != dummy || binary.Read(r, binary.LittleEndian, &speed) != nil {
				return
			}
			l.mu.Lock()
			l.speeds = append(l.speeds, speed)
			l.mu.Unlock()
		case hurricaneOpDamageLog:
			if target, ok := readPackedGUID(r); !ok || target != dummy {
				return
			}
			if caster, ok := readPackedGUID(r); !ok || caster != druid.GUID {
				return
			}
			var spellID, damage, overkill, absorb, resist, blocked, hitInfo uint32
			var school, physicalLog, unused uint8
			for _, v := range []any{&spellID, &damage, &overkill, &school, &absorb, &resist, &physicalLog, &unused,
				&blocked, &hitInfo} {
				if binary.Read(r, binary.LittleEndian, v) != nil {
					return
				}
			}
			if spellID != hurricaneSpellTick || hitInfo&hurricaneHitCrit != 0 || absorb != 0 || resist != 0 {
				return
			}
			l.mu.Lock()
			l.ticks = append(l.ticks, damage)
			l.mu.Unlock()
		}
	})
	t.Cleanup(cancel)
	return l
}

// stopHurricane cancels the channel through a raw CMSG_CANCEL_CHANNELLING: the harness CancelCast omits the
// spell id, so the server drops it.
func stopHurricane(t *testing.T, druid *e2eharness.ScenarioBot) {
	t.Helper()
	buf := new(bytes.Buffer)
	_ = binary.Write(buf, binary.LittleEndian, hurricaneSpellRank1)
	if err := druid.World.SendPacketRaw(hurricaneOpCancelChan, buf.Bytes()); err != nil {
		e2eharness.HarnessFailf(t, "cancel Hurricane channel: %v", err)
	}
	druid.WaitNotChanneling(t, 5*time.Second)
}

// channelHurricane channels Hurricane on the dummy until it has dealt hurricaneWantTicks clean ticks and, when
// waitSlow is set, the dummy's run speed has changed. It returns those ticks.
func channelHurricane(t *testing.T, druid *e2eharness.ScenarioBot, log *hurricaneLog, x, y, z float32,
	waitSlow bool) []uint32 {
	t.Helper()
	ticks0, speeds0 := len(log.cleanTicks()), len(log.runSpeeds())
	done := func() bool {
		return len(log.cleanTicks())-ticks0 >= hurricaneWantTicks && (!waitSlow || len(log.runSpeeds()) > speeds0)
	}
	for channel := 1; channel <= hurricaneMaxChannels; channel++ {
		if res := druid.CastAtPosition(t, hurricaneSpellRank1, x, y, z, 5*time.Second); !res.Success {
			e2eharness.Preconditionf(t, "Hurricane at the dummy failed: %s", e2eharness.SpellFailReasonName(res.FailReason))
		}
		for deadline := time.Now().Add(hurricaneChannelLength); time.Now().Before(deadline) && !done(); {
			time.Sleep(100 * time.Millisecond)
		}
		stopHurricane(t, druid)
		if done() {
			return log.cleanTicks()[ticks0:]
		}
	}
	e2eharness.Preconditionf(t, "%d channels gave %d clean Hurricane ticks and %d dummy speed changes, want %d and %v",
		hurricaneMaxChannels, len(log.cleanTicks())-ticks0, len(log.runSpeeds())-speeds0, hurricaneWantTicks, waitSlow)
	return nil
}

func TestAC_26877_GlyphOfHurricaneKeepsTickDamage(t *testing.T) {
	meta.Begin(t, meta.TestMeta{
		Tags:     []string{"short", "spells", "aura", "issue"},
		Runtime:  "short",
		Category: "spells/aura",
		Issue:    26877,
	})

	druid := e2eharness.NewSolo(t, e2eharness.ScenarioOpts{
		Prefix: "HurGly",
		Race:   e2eharness.RaceNightElf,
		Class:  e2eharness.ClassDruid,
		Level:  80,
	})
	druid.TeleportPad(t, e2eharness.PackagePad(t))
	druid.Learn(t, hurricaneSpellRank1)
	dummy := druid.Spawn(t, e2eharness.CreatureHeroicTrainingDummy, 15*time.Second)
	log := watchHurricane(t, druid, dummy)
	druid.CombatReadyFull(t)
	druid.GM(t, ".cheat cooldown on")
	druid.GM(t, ".cheat power on")
	druid.FlushWorld(t)
	x, y, z, _ := druid.Pos()

	base := channelHurricane(t, druid, log, x, y, z, false)
	for _, damage := range base {
		if damage != base[0] {
			e2eharness.Preconditionf(t, "clean Hurricane ticks without the glyph vary: %v", base)
		}
	}
	t.Logf("Hurricane ticks without the glyph: %v", base)

	// The glyph's aura is hidden from the client, so its slow on the dummy is what proves it landed.
	_ = druid.World.SetTarget(druid.GUID)
	druid.GM(t, ".aura "+strconv.FormatUint(uint64(hurricaneSpellGlyph), 10))
	druid.FlushWorld(t)
	speeds0 := len(log.runSpeeds())
	glyphed := channelHurricane(t, druid, log, x, y, z, true)
	t.Logf("Hurricane ticks with the glyph: %v", glyphed)
	for _, damage := range glyphed {
		if damage != base[0] {
			e2eharness.ConfirmedBugf(t, 26877, "Hurricane ticks for %d with Glyph of Hurricane, %d without", damage,
				base[0])
		}
	}

	// The channel's end removes the slow, sending the dummy's own speed back.
	deadline := time.Now().Add(5 * time.Second)
	for time.Now().Before(deadline) && len(log.runSpeeds())-speeds0 < 2 {
		time.Sleep(100 * time.Millisecond)
	}
	speeds := log.runSpeeds()[speeds0:]
	if len(speeds) < 2 {
		e2eharness.Preconditionf(t, "dummy run speeds after the glyphed channel: %v, want the slowed and restored speed",
			speeds)
	}
	slowed, restored := speeds[0], speeds[len(speeds)-1]
	t.Logf("dummy run speed %.3f under the glyphed Hurricane, %.3f after it", slowed, restored)
	if restored <= 0 || math.Abs(float64(slowed/restored)-hurricaneSlowedRatio) > 0.01 {
		e2eharness.Assertf(t, "dummy run speed %.3f under the glyphed Hurricane is not %.0f%% of its %.3f", slowed,
			hurricaneSlowedRatio*100, restored)
	}
	t.Logf("PASS Glyph of Hurricane slows the dummy to %.0f%% and leaves the %d tick damage intact",
		hurricaneSlowedRatio*100, base[0])
}
