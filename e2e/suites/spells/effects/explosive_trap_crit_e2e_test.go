//go:build e2e

package effects_test

import (
	"bytes"
	"encoding/binary"
	"fmt"
	"sync"
	"testing"
	"time"

	_ "github.com/go-sql-driver/mysql"

	"github.com/azerothcore/AzerothGhost/e2e/e2eharness"
	"github.com/azerothcore/azerothcore-wotlk/e2e/internal/meta"
)

const (
	spellExplosiveTrap       uint32 = 49067 // rank 6, places GO 189322
	spellExplosiveTrapEffect uint32 = 49065 // fire hit plus a 20s burn ticking every 2s
	explosiveTrapTicks              = 10

	spellGlyphExplosiveTrap uint32 = 63068 // the burn's ticks can crit
	// +50%, +30% and +30% spell crit (SPELL_AURA_MOD_SPELL_CRIT_CHANCE), which only spells of
	// the magic damage class roll. The school auras (23433) also add to ranged crit.
	spellSpellCrit50  uint32 = 23434
	spellSpellCrit30  uint32 = 54283
	spellSpellCrit30b uint32 = 54675
	// +1000% weapon crit with no weapon requirement, so melee and ranged crit both cap.
	spellPrimalInstinct uint32 = 24353

	// Pacified and takes no damage, so it never attacks the hunter, evades or runs out of
	// health before the burn ends. The combat log still reports each tick's damage.
	explosiveTrapDummy uint32 = 31144
	// Four levels below the hunter puts the trap's hit chance at the cap, so a resisted trap
	// cannot leave the dummy without a burn.
	explosiveTrapDummyLevel = 76

	smsgPeriodicAuraLog     uint16  = 0x24E
	auraTypePeriodicDamage  uint32  = 3
	explosiveTrapCaseSpread float32 = 40
)

// periodicTick is one SMSG_PERIODICAURALOG line of a periodic damage aura.
type periodicTick struct {
	amount uint32 // damage before absorb and resist
	crit   bool
	at     time.Duration // since the trap was laid
}

// Explosive Trap Effect is a ranged spell in the DBC. PR #24931 changed it to the magic
// damage class so its crits did 150% damage rather than 200%, which also made the glyphed
// burn ticks roll the hunter's spell crit chance rather than ranged crit chance.
//
// Oracle: with Glyph of Explosive Trap and over 100% spell crit, the burn ticks seldom crit
// for a hunter with no ranged crit gear; with ranged crit capped, every tick crits for 150%
// of a normal tick.
//
// Issue: https://github.com/azerothcore/azerothcore-wotlk/issues/26553
// Regression from: https://github.com/azerothcore/azerothcore-wotlk/pull/24931
func TestAC_26553_ExplosiveTrapTicksUseRangedCrit(t *testing.T) {
	meta.Begin(t, meta.TestMeta{
		Tags:     []string{"med", "spells", "issue", "multi_bot"},
		Runtime:  "med",
		Issue:    26553,
		Category: "spells/effects",
	})

	bots := e2eharness.NewScenario(t, e2eharness.ScenarioOpts{
		Prefix: "ExpTrap",
		Bots: []e2eharness.BotSpec{
			{Role: "hunter", Race: e2eharness.RaceDwarf, Class: e2eharness.ClassHunter, Level: 80, LearnAllClass: true},
			// Stays in GM mode, which traps ignore, to spawn the dummy and read its combat log.
			{Role: "placer", Race: e2eharness.RaceDwarf, Level: 80},
		},
	})
	hunter := e2eharness.ByRole(t, bots, "hunter")
	placer := e2eharness.ByRole(t, bots, "placer")

	// Spawn opens the world DB lazily and ties its Close to the calling subtest.
	worldDB, err := e2eharness.OpenWorldDB()
	if err != nil {
		e2eharness.HarnessFailf(t, "open world DB: %v", err)
	}
	t.Cleanup(func() { _ = worldDB.Close() })
	placer.WorldDB = worldDB

	pad := e2eharness.PackagePad(t)
	hunter.TeleportPad(t, pad)
	placer.TeleportPad(t, pad)

	hunter.Learn(t, spellExplosiveTrap)
	if !hunter.World.KnowsSpell(spellExplosiveTrap) {
		e2eharness.Preconditionf(t, "hunter does not know Explosive Trap %d", spellExplosiveTrap)
	}
	hunter.CombatReady(t)
	// The glyph and the spell crit auras are passive, so they get no client aura slot to wait on.
	auraSelf(t, hunter, spellGlyphExplosiveTrap, spellSpellCrit50, spellSpellCrit30, spellSpellCrit30b)

	var normal []periodicTick
	t.Run("SpellCritOnly", func(t *testing.T) {
		ticks := explosiveTrapTicksOnDummy(t, hunter, placer, pad.X, pad.Y)
		crits := 0
		for _, tick := range ticks {
			if tick.crit {
				crits++
			} else {
				normal = append(normal, tick)
			}
		}
		// A hunter with no gear has a few percent ranged crit; ticks rolling spell crit all crit.
		if crits > len(ticks)/2 {
			e2eharness.ConfirmedBugf(t, 26553, "%d of %d Explosive Trap ticks crit with 110%% spell crit and no ranged crit",
				crits, len(ticks))
		}
		t.Logf("PASS %d of %d ticks crit with 110%% spell crit only", crits, len(ticks))
	})
	if len(normal) == 0 {
		e2eharness.Preconditionf(t, "no non-critical tick to compare crit damage against")
	}

	t.Run("RangedCritCapped", func(t *testing.T) {
		auraSelf(t, hunter, spellPrimalInstinct)
		ticks := explosiveTrapTicksOnDummy(t, hunter, placer, pad.X+explosiveTrapCaseSpread, pad.Y)
		base := normal[0].amount
		for i, tick := range ticks {
			if !tick.crit {
				e2eharness.Assertf(t, "tick %d of %d did not crit with ranged crit capped", i+1, len(ticks))
			}
			// The normal tick comes from the first trap, whose burn ticks a few percent lower than
			// this one's, so the crit is compared with a margin: 150% passes, the 200% of a
			// ranged crit fails.
			if ratio := float64(tick.amount) / float64(base); ratio < 1.4 || ratio > 1.6 {
				e2eharness.Assertf(t, "tick %d crit for %d, %.2fx the %d normal tick, want 1.5x",
					i+1, tick.amount, ratio, base)
			}
		}
		t.Logf("PASS all %d ticks crit for %d, %.2fx the %d normal tick",
			len(ticks), ticks[0].amount, float64(ticks[0].amount)/float64(base), base)
	})
}

// auraSelf applies spells to bot through `.aura` on itself.
func auraSelf(t *testing.T, bot *e2eharness.ScenarioBot, spells ...uint32) {
	t.Helper()
	_ = bot.World.SetTarget(bot.World.CharGUID())
	for _, spell := range spells {
		bot.GM(t, fmt.Sprintf(".aura %d", spell))
	}
	bot.FlushWorld(t)
}

// explosiveTrapTicksOnDummy spawns a dummy at x, y, has the hunter lay Explosive Trap on it
// and returns the burn ticks the dummy took.
func explosiveTrapTicksOnDummy(t *testing.T, hunter, placer *e2eharness.ScenarioBot, x, y float32) []periodicTick {
	t.Helper()
	goGround(t, placer, x, y)
	dummy := placer.Spawn(t, explosiveTrapDummy, 15*time.Second)
	if dummy == 0 {
		e2eharness.Preconditionf(t, "failed to spawn dummy %d", explosiveTrapDummy)
	}
	_ = placer.World.SetTarget(dummy)
	placer.GM(t, fmt.Sprintf(".npc set level %d", explosiveTrapDummyLevel))
	placer.FlushWorld(t)

	var mu sync.Mutex
	var ticks []periodicTick
	var laid time.Time
	cancel := placer.World.AddPacketHook(func(opcode uint16, data []byte) {
		if opcode != smsgPeriodicAuraLog {
			return
		}
		if tick, ok := parsePeriodicDamage(data, dummy, spellExplosiveTrapEffect); ok {
			mu.Lock()
			tick.at = time.Since(laid).Round(10 * time.Millisecond)
			ticks = append(ticks, tick)
			mu.Unlock()
		}
	})
	defer cancel()

	goGround(t, hunter, x, y)
	hunter.GM(t, ".cooldown")
	mu.Lock()
	laid = time.Now()
	mu.Unlock()
	hunter.CastMust(t, spellExplosiveTrap, 0, 10*time.Second)

	count := func() int {
		mu.Lock()
		defer mu.Unlock()
		return len(ticks)
	}
	// The burn lasts 20s from when the trap fires.
	for deadline := time.Now().Add(30 * time.Second); count() < explosiveTrapTicks && time.Now().Before(deadline); {
		time.Sleep(100 * time.Millisecond)
	}
	mu.Lock()
	defer mu.Unlock()
	if len(ticks) < explosiveTrapTicks {
		e2eharness.Preconditionf(t, "dummy 0x%X took %d Explosive Trap ticks, want %d: %+v",
			dummy, len(ticks), explosiveTrapTicks, ticks)
	}
	t.Logf("dummy 0x%X took %d ticks: %+v", dummy, len(ticks), ticks)
	return append([]periodicTick(nil), ticks...)
}

// parsePeriodicDamage reads an SMSG_PERIODICAURALOG of spell's periodic damage on target:
// target and caster packed GUIDs, spell id, count, aura type, then damage, overkill, school
// mask, absorb, resist and the crit byte.
func parsePeriodicDamage(data []byte, target uint64, spell uint32) (periodicTick, bool) {
	r := bytes.NewReader(data)
	if guid, err := readPackedGUID(r); err != nil || guid != target {
		return periodicTick{}, false
	}
	if _, err := readPackedGUID(r); err != nil {
		return periodicTick{}, false
	}
	var log struct {
		Spell, Count, AuraType                   uint32
		Damage, Overkill, School, Absorb, Resist uint32
		Crit                                     uint8
	}
	if binary.Read(r, binary.LittleEndian, &log) != nil || log.Spell != spell || log.AuraType != auraTypePeriodicDamage {
		return periodicTick{}, false
	}
	return periodicTick{amount: log.Damage + log.Absorb + log.Resist, crit: log.Crit != 0}, true
}
