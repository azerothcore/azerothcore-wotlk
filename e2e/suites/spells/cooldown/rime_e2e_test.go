//go:build e2e

package cooldown_test

import (
	"encoding/binary"
	"fmt"
	"sync"
	"testing"
	"time"

	_ "github.com/go-sql-driver/mysql"

	"github.com/azerothcore/AzerothGhost/client"
	"github.com/azerothcore/AzerothGhost/e2e/e2eharness"
	"github.com/azerothcore/azerothcore-wotlk/e2e/internal/meta"
)

const (
	spellObliterate       = uint32(51425) // rank 4
	spellHowlingBlast     = uint32(51411) // rank 4, 8s cooldown
	spellRime             = uint32(59057) // rank 3, 15% on Obliterate hits
	spellFreezingFog      = uint32(59052) // Rime's proc: -100% Howling Blast cost
	opSetPctSpellModifier = uint16(0x0267)
	spellModCost          = uint8(14)     // SPELLMOD_COST
	itemEbonBladeSword    = uint32(38632) // death knight starting two-hander, for Obliterate
	slotMainHand          = uint8(15)

	// Rime rolls 15% only on an Obliterate that hits: 57 hits without a proc is 0.85^57 ~ 1e-4.
	rimeObliterateHits = 57
	// With max weapon skill the level-83 dummy avoids at most ~29% (8% miss, 6.5% dodge, 14% parry),
	// so 120 casts average 86 hits and fall short of 57 only beyond 5 standard deviations.
	rimeMaxObliterateCasts = 120
	// Obliterates that fit inside Howling Blast's 8s cooldown, one per global cooldown.
	rimeObliteratesPerCooldown = 4
	// At >= 10.7% per cast (15% of >= 71% hits), a cycle procs >= 36%: 20 cycles without one is ~1e-4.
	rimeMaxCooldownCycles = 20
	howlingBlastCooldown  = 8 * time.Second
)

var howlingBlastRanks = map[uint32]bool{49184: true, 51409: true, 51410: true, 51411: true}

type rimeEventKind uint8

const (
	rimeHowlingClear rimeEventKind = iota
	rimeCostModifier
	rimeObliterate
)

// rimeEvent is a Howling Blast cooldown clear, a cost modifier update with its new total, or an
// Obliterate SMSG_SPELL_GO with whether it hit.
type rimeEvent struct {
	kind  rimeEventKind
	spell uint32
	cost  int32
	hit   bool
}

type rimeLog struct {
	mu     sync.Mutex
	events []rimeEvent
}

func watchRimePackets(t *testing.T, bot *e2eharness.ScenarioBot) *rimeLog {
	t.Helper()
	l := &rimeLog{}
	cancel := bot.World.AddPacketHook(func(opcode uint16, data []byte) {
		var ev rimeEvent
		switch {
		case opcode == client.SmsgClearCooldown && len(data) >= 12:
			spell := binary.LittleEndian.Uint32(data[0:4])
			if !howlingBlastRanks[spell] || binary.LittleEndian.Uint64(data[4:12]) != bot.GUID {
				return
			}
			ev = rimeEvent{kind: rimeHowlingClear, spell: spell}
		case opcode == opSetPctSpellModifier && len(data) >= 6:
			if data[1] != spellModCost {
				return
			}
			ev = rimeEvent{kind: rimeCostModifier, cost: int32(binary.LittleEndian.Uint32(data[2:6]))}
		case opcode == client.SmsgSpellGo:
			caster, spell, hits, ok := spellGoHitCount(data)
			if !ok || caster != bot.GUID || spell != spellObliterate {
				return
			}
			ev = rimeEvent{kind: rimeObliterate, spell: spell, hit: hits > 0}
		default:
			return
		}
		l.mu.Lock()
		l.events = append(l.events, ev)
		l.mu.Unlock()
	})
	t.Cleanup(cancel)
	return l
}

func (l *rimeLog) mark() int {
	l.mu.Lock()
	defer l.mu.Unlock()
	return len(l.events)
}

// find returns the index of the first event from `from` on that matches.
func (l *rimeLog) find(from int, match func(rimeEvent) bool) int {
	l.mu.Lock()
	defer l.mu.Unlock()
	for i := from; i < len(l.events); i++ {
		if match(l.events[i]) {
			return i
		}
	}
	return -1
}

func (l *rimeLog) waitFor(from int, timeout time.Duration, match func(rimeEvent) bool) int {
	idx := -1
	pollUntil(timeout, func() bool {
		idx = l.find(from, match)
		return idx >= 0
	})
	return idx
}

func isFogApplied(ev rimeEvent) bool   { return ev.kind == rimeCostModifier && ev.cost < 0 }
func isFogRemoved(ev rimeEvent) bool   { return ev.kind == rimeCostModifier && ev.cost == 0 }
func isHowlingClear(ev rimeEvent) bool { return ev.kind == rimeHowlingClear }
func isObliterateHit(ev rimeEvent) bool {
	return ev.kind == rimeObliterate && ev.hit
}

// spellGoHitCount reads an SMSG_SPELL_GO's caster, spell and number of targets hit.
func spellGoHitCount(data []byte) (caster uint64, spell uint32, hits int, ok bool) {
	off := 0
	for range 2 { // cast item or caster, then caster
		if caster, off, ok = readPackedGUID(data, off); !ok {
			return 0, 0, 0, false
		}
	}
	off++ // cast count
	if off+13 > len(data) {
		return 0, 0, 0, false
	}
	spell = binary.LittleEndian.Uint32(data[off:])
	off += 12 // spell id, cast flags, timestamp
	return caster, spell, int(data[off]), true
}

func readPackedGUID(data []byte, off int) (uint64, int, bool) {
	if off >= len(data) {
		return 0, off, false
	}
	mask := data[off]
	off++
	var guid uint64
	for bit := range 8 {
		if mask&(1<<bit) == 0 {
			continue
		}
		if off >= len(data) {
			return 0, off, false
		}
		guid |= uint64(data[off]) << (8 * bit)
		off++
	}
	return guid, off, true
}

// obliterateOnce casts Obliterate at the dummy and waits out the global cooldown for a Rime proc.
// It returns the index of Freezing Fog's cost modifier, or -1 without a proc, and whether Obliterate hit.
func obliterateOnce(t *testing.T, bot *e2eharness.ScenarioBot, log *rimeLog, dummy uint64) (int, bool) {
	t.Helper()
	from := log.mark()
	res := bot.Cast(t, spellObliterate, dummy, 5*time.Second)
	if !res.Success && res.FailReason != failNotReady {
		e2eharness.Preconditionf(t, "Obliterate at dummy 0x%X failed: %s", dummy, e2eharness.SpellFailReasonName(res.FailReason))
	}
	fog := log.waitFor(from, gcdWait, isFogApplied)
	return fog, log.find(from, isObliterateHit) >= 0
}

// assertClearAfterFog checks that a Howling Blast cooldown clear arrived after Freezing Fog's cost
// modifier: the client redraws the sweep only on the clear, and needs the modifier to drop the rune wait.
func assertClearAfterFog(t *testing.T, log *rimeLog, from, fog int, when string) {
	t.Helper()
	if log.waitFor(fog+1, 2*time.Second, isHowlingClear) < 0 {
		before := log.find(from, isHowlingClear)
		e2eharness.Assertf(t, "Rime proc %s: no Howling Blast cooldown clear after Freezing Fog's cost modifier (clear before it: %v)",
			when, before >= 0 && before < fog)
	}
	t.Logf("PASS Rime proc %s: Howling Blast cooldown clear followed Freezing Fog's cost modifier", when)
}

func dropFreezingFog(t *testing.T, bot *e2eharness.ScenarioBot, log *rimeLog) {
	t.Helper()
	from := log.mark()
	_ = bot.World.SetTarget(bot.GUID)
	bot.GM(t, fmt.Sprintf(".unaura %d", spellFreezingFog))
	if log.waitFor(from, 5*time.Second, isFogRemoved) < 0 {
		e2eharness.Preconditionf(t, "Freezing Fog's cost modifier was not removed")
	}
}

// PR: https://github.com/azerothcore/azerothcore-wotlk/pull/28347
// Rime resets Howling Blast's cooldown and triggers Freezing Fog, which makes it free. The client
// draws a rune-recharge sweep on an unaffordable rune spell, and redraws it only on cooldown
// packets, not on spell modifier updates. A Howling Blast cooldown clear must therefore follow
// Freezing Fog's cost modifier on every proc, whether or not Howling Blast was on cooldown.
// `.cheat power` keeps the runes up so Obliterate can be cast every global cooldown; the order the
// server sends the packets in does not depend on rune state.
func TestCooldown_RimeClearsHowlingBlastAfterFreezingFog(t *testing.T) {
	meta.Begin(t, meta.TestMeta{Tags: []string{"med", "spells", "proc"}, Runtime: "med", Category: "spells/cooldown"})

	bot := e2eharness.NewSolo(t, e2eharness.ScenarioOpts{
		Prefix:        "CdRime",
		Race:          e2eharness.RaceHuman,
		Class:         e2eharness.ClassDeathKnight,
		Level:         80,
		LearnAllClass: true,
	})
	// A death knight raised to 80 by GM keeps its level-55 weapon skill of 270; against the level-83
	// dummy's 415 defense that caps Obliterate's miss chance at 60%.
	_ = bot.World.SetTarget(bot.GUID)
	bot.FlushWorld(t)
	bot.GM(t, ".maxskill")
	bot.TeleportPad(t, e2eharness.PackagePad(t))
	for _, spell := range []uint32{spellObliterate, spellHowlingBlast, spellRime} {
		bot.Learn(t, spell)
	}
	bot.EquipEntry(t, itemEbonBladeSword, 1)
	bot.WaitEquippedSlot(t, itemEbonBladeSword, slotMainHand, 10*time.Second)
	log := watchRimePackets(t, bot)
	dummy := bot.Spawn(t, e2eharness.CreatureHeroicTrainingDummy, 15*time.Second)
	bot.CombatReadyFull(t)
	bot.GM(t, ".cheat power on")
	bot.FlushWorld(t)
	bot.Face(t, dummy)

	t.Run("HowlingBlastReady", func(t *testing.T) {
		from := log.mark()
		hits, casts := 0, 0
		for hits < rimeObliterateHits && casts < rimeMaxObliterateCasts {
			fog, hit := obliterateOnce(t, bot, log, dummy)
			casts++
			if hit {
				hits++
			}
			if fog >= 0 {
				t.Logf("Rime proc after %d Obliterates, %d of them hits", casts, hits)
				assertClearAfterFog(t, log, from, fog, "with Howling Blast ready")
				return
			}
		}
		e2eharness.Preconditionf(t, "no Rime proc from %d Obliterates, %d of them hits", casts, hits)
	})

	if bot.HasAura(spellFreezingFog) {
		dropFreezingFog(t, bot, log)
	}

	t.Run("HowlingBlastOnCooldown", func(t *testing.T) {
		time.Sleep(gcdWait)
		for range rimeMaxCooldownCycles {
			res := bot.Cast(t, spellHowlingBlast, dummy, 5*time.Second)
			if !res.Success {
				e2eharness.Preconditionf(t, "Howling Blast at dummy 0x%X failed: %s", dummy, e2eharness.SpellFailReasonName(res.FailReason))
			}
			castAt := time.Now()
			from := log.mark()
			time.Sleep(gcdWait)
			for range rimeObliteratesPerCooldown {
				fog, _ := obliterateOnce(t, bot, log, dummy)
				if fog < 0 {
					continue
				}
				if since := time.Since(castAt); since < howlingBlastCooldown-time.Second {
					assertClearAfterFog(t, log, from, fog, "with Howling Blast on cooldown")
					return
				}
				// Too close to the cooldown's end to know it was still running on the server.
				if bot.HasAura(spellFreezingFog) {
					dropFreezingFog(t, bot, log)
				}
				break
			}
			time.Sleep(time.Until(castAt.Add(howlingBlastCooldown + 200*time.Millisecond)))
		}
		e2eharness.Preconditionf(t, "no Rime proc inside Howling Blast's cooldown in %d cycles", rimeMaxCooldownCycles)
	})
}
