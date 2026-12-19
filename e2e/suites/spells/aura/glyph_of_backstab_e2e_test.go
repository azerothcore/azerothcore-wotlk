//go:build e2e

package aura_test

import (
	"bytes"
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

// PR: https://github.com/azerothcore/azerothcore-wotlk/pull/28332
//
// Glyph of Backstab (56800): each Backstab hit adds 2s to the rogue's Rupture on the target, up to 6s per
// Rupture application. Raising only the remaining duration kept the aura up for the extra time, but a periodic
// aura stops ticking after max duration / amplitude ticks, so the extension never dealt damage.
//
// Drive: a level 80 rogue with a dagger and the glyph aura stands behind a Heroic Training Dummy. One Backstab
// hit gives a combo point for a 1-point Rupture (8s, 4 ticks of 2s), then four more Backstab hits land at once.
// A second Rupture, spending the leftover combo points, gets three Backstab hits and is then refreshed with
// their three combo points (12s, 6 ticks) before three more hits. `.cheat cooldown` lifts the GCD, `.cheat power` the energy cost.
// Oracle: SMSG_PERIODICAURALOG Rupture ticks counted from each landed Rupture's SMSG_SPELL_GO until the aura
// fades: 7 for the first (only three of the four hits extend it), 9 after the refresh (its 6s cap starts over).

const (
	glyphBackstabSpellBackstab = uint32(48657)
	glyphBackstabSpellRupture  = uint32(48672)
	glyphBackstabSpellGlyph    = uint32(56800)
	glyphBackstabItemDagger    = uint32(2092)
	glyphBackstabOpPeriodicLog = uint16(0x024E)
	glyphBackstabOpDamageLog   = uint16(0x0250)
	// The L83 dummy dodges or misses Backstab and Rupture now and then, even from behind; each try is retried.
	glyphBackstabMaxTries = 20
)

// glyphBackstabLog counts the rogue's Backstabs and Ruptures that hit the dummy, and the Rupture ticks since
// the last Rupture hit.
type glyphBackstabLog struct {
	dummy     uint64
	mu        sync.Mutex
	backstabs int
	ruptures  int
	ticks     int
}

func (l *glyphBackstabLog) counts() (backstabs, ruptures, ticks int) {
	l.mu.Lock()
	defer l.mu.Unlock()
	return l.backstabs, l.ruptures, l.ticks
}

func watchGlyphOfBackstab(t *testing.T, bot *e2eharness.ScenarioBot, dummy uint64) *glyphBackstabLog {
	t.Helper()
	l := &glyphBackstabLog{dummy: dummy}
	cancel := bot.World.AddPacketHook(func(opcode uint16, data []byte) {
		r := bytes.NewReader(data)
		switch opcode {
		case client.SmsgSpellGo:
			if _, ok := readPackedGUID(r); !ok { // cast item or caster
				return
			}
			caster, ok := readPackedGUID(r)
			var castCount, hitCount uint8
			var spellID, castFlags, timestamp uint32
			if !ok || caster != bot.GUID || binary.Read(r, binary.LittleEndian, &castCount) != nil ||
				binary.Read(r, binary.LittleEndian, &spellID) != nil ||
				binary.Read(r, binary.LittleEndian, &castFlags) != nil ||
				binary.Read(r, binary.LittleEndian, &timestamp) != nil ||
				binary.Read(r, binary.LittleEndian, &hitCount) != nil {
				return
			}
			// Rupture also lists the rogue as hit; a dodged or missed dummy is only in the miss list.
			hitDummy := false
			for range hitCount {
				var hit uint64
				if binary.Read(r, binary.LittleEndian, &hit) != nil {
					return
				}
				hitDummy = hitDummy || hit == l.dummy
			}
			if !hitDummy {
				return
			}
			if spellID == glyphBackstabSpellRupture {
				l.mu.Lock()
				l.ruptures++
				l.ticks = 0
				l.mu.Unlock()
			}
		case glyphBackstabOpDamageLog:
			// A Backstab counts once it has hit: with spell batching its combo point comes on the batch boundary,
			// after the SMSG_SPELL_GO.
			target, ok := readPackedGUID(r)
			if !ok || target != l.dummy {
				return
			}
			caster, ok := readPackedGUID(r)
			var spellID uint32
			if ok && caster == bot.GUID && binary.Read(r, binary.LittleEndian, &spellID) == nil &&
				spellID == glyphBackstabSpellBackstab {
				l.mu.Lock()
				l.backstabs++
				l.mu.Unlock()
			}
		case glyphBackstabOpPeriodicLog:
			if _, ok := readPackedGUID(r); !ok { // target
				return
			}
			caster, ok := readPackedGUID(r)
			var spellID uint32
			if ok && caster == bot.GUID && binary.Read(r, binary.LittleEndian, &spellID) == nil &&
				spellID == glyphBackstabSpellRupture {
				l.mu.Lock()
				l.ticks++
				l.mu.Unlock()
			}
		}
	})
	t.Cleanup(cancel)
	return l
}

// glyphBackstabLand casts spellID at the dummy until it hits, read from the counter landed returns.
func glyphBackstabLand(t *testing.T, bot *e2eharness.ScenarioBot, dummy uint64, spellID uint32, landed func() int) {
	t.Helper()
	for range glyphBackstabMaxTries {
		before := landed()
		res := bot.Cast(t, spellID, dummy, 5*time.Second)
		if !res.Success {
			e2eharness.Preconditionf(t, "spell %d at dummy 0x%X failed: %s", spellID, dummy,
				e2eharness.SpellFailReasonName(res.FailReason))
		}
		for deadline := time.Now().Add(time.Second); time.Now().Before(deadline); {
			if landed() > before {
				return
			}
			time.Sleep(20 * time.Millisecond)
		}
	}
	e2eharness.Preconditionf(t, "spell %d never landed on dummy 0x%X in %d casts", spellID, dummy, glyphBackstabMaxTries)
}

func glyphBackstabHits(t *testing.T, bot *e2eharness.ScenarioBot, log *glyphBackstabLog, dummy uint64, n int) {
	t.Helper()
	for range n {
		glyphBackstabLand(t, bot, dummy, glyphBackstabSpellBackstab, func() int { b, _, _ := log.counts(); return b })
	}
}

func glyphBackstabRupture(t *testing.T, bot *e2eharness.ScenarioBot, log *glyphBackstabLog, dummy uint64) {
	t.Helper()
	glyphBackstabLand(t, bot, dummy, glyphBackstabSpellRupture, func() int { _, r, _ := log.counts(); return r })
}

// glyphBackstabTicksUntilFaded waits for the Rupture to fade and returns its ticks since it last landed.
func glyphBackstabTicksUntilFaded(t *testing.T, bot *e2eharness.ScenarioBot, log *glyphBackstabLog, dummy uint64) int {
	t.Helper()
	bot.WaitUnitAura(t, dummy, glyphBackstabSpellRupture, 5*time.Second)
	for deadline := time.Now().Add(25 * time.Second); time.Now().Before(deadline); {
		// The last tick is sent before the aura update that removes the expired Rupture.
		if !bot.UnitHasAura(dummy, glyphBackstabSpellRupture) {
			_, _, ticks := log.counts()
			return ticks
		}
		time.Sleep(50 * time.Millisecond)
	}
	e2eharness.HarnessFailf(t, "Rupture still on dummy 0x%X 25s after it landed", dummy)
	return 0
}

func TestSpells_GlyphOfBackstabExtendsRuptureTicks(t *testing.T) {
	meta.Begin(t, meta.TestMeta{
		Tags:     []string{"med", "spells", "aura", "proc"},
		Runtime:  "med",
		Category: "spells/aura",
	})

	rogue := e2eharness.NewSolo(t, e2eharness.ScenarioOpts{
		Prefix: "GlyBs",
		Race:   e2eharness.RaceHuman,
		Class:  e2eharness.ClassRogue,
		Level:  80,
	})
	rogue.Learn(t, glyphBackstabSpellBackstab)
	rogue.Learn(t, glyphBackstabSpellRupture)
	bag, bagSlot := rogue.AddItemWait(t, glyphBackstabItemDagger, 1)
	if err := rogue.World.AutoEquipItem(bag, bagSlot); err != nil {
		e2eharness.HarnessFailf(t, "auto-equip dagger %d from %d/%d: %v", glyphBackstabItemDagger, bag, bagSlot, err)
	}
	rogue.WaitEquipped(t, glyphBackstabItemDagger, 10*time.Second)
	// A character raised to 80 by GM keeps dagger skill 1, and the weapon skill deficit makes most attacks miss.
	_ = rogue.World.SetTarget(rogue.GUID)
	rogue.FlushWorld(t)
	rogue.GM(t, ".maxskill")
	// The glyph aura is hidden from the client, so the harness can't wait for it; the tick counts show it works.
	rogue.GM(t, fmt.Sprintf(".aura %d", glyphBackstabSpellGlyph))

	// The dummy spawns with the rogue's facing (orientation 0, +X), so 1.5 yd back along X puts the rogue at its back.
	pad := e2eharness.PackagePad(t)
	e2eharness.MustGMTeleport(t, rogue.World, fmt.Sprintf(".go xyz %.2f %.2f %.2f %d 0", pad.X, pad.Y, pad.Z, pad.Map))
	dummy := rogue.Spawn(t, e2eharness.CreatureHeroicTrainingDummy, 15*time.Second)
	e2eharness.MustGMTeleport(t, rogue.World, fmt.Sprintf(".go xyz %.2f %.2f %.2f %d 0", pad.X-1.5, pad.Y, pad.Z, pad.Map))
	dummy = rogue.WaitUnit(t, e2eharness.CreatureHeroicTrainingDummy, 10*time.Second)
	log := watchGlyphOfBackstab(t, rogue, dummy)
	rogue.CombatReadyFull(t)
	rogue.GM(t, ".cheat cooldown on")

	t.Run("ExtensionTicksUpToSixSeconds", func(t *testing.T) {
		glyphBackstabHits(t, rogue, log, dummy, 1)
		glyphBackstabRupture(t, rogue, log, dummy)
		glyphBackstabHits(t, rogue, log, dummy, 4)
		ticks := glyphBackstabTicksUntilFaded(t, rogue, log, dummy)
		t.Logf("1-point Rupture extended by 4 Backstab hits: %d ticks", ticks)
		if ticks != 7 {
			e2eharness.Assertf(t, "Rupture ticked %d times, want 7: 4 from its 8s plus 3 from the 6s glyph cap", ticks)
		}
		t.Logf("PASS Glyph of Backstab adds 3 Rupture ticks, then stops at its 6s cap")
	})

	t.Run("RefreshRestartsCap", func(t *testing.T) {
		glyphBackstabHits(t, rogue, log, dummy, 1)
		glyphBackstabRupture(t, rogue, log, dummy)
		glyphBackstabHits(t, rogue, log, dummy, 3)
		glyphBackstabRupture(t, rogue, log, dummy)
		glyphBackstabHits(t, rogue, log, dummy, 3)
		ticks := glyphBackstabTicksUntilFaded(t, rogue, log, dummy)
		t.Logf("3-point Rupture refreshed over a capped one, extended by 3 Backstab hits: %d ticks", ticks)
		if ticks != 9 {
			e2eharness.Assertf(t, "refreshed Rupture ticked %d times, want 9: 6 from its 12s plus 3 from a new 6s cap",
				ticks)
		}
		t.Logf("PASS a refreshed Rupture takes a fresh 6s of Glyph of Backstab extension")
	})
}
