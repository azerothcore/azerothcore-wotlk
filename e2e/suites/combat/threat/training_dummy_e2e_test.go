//go:build e2e

package threat_test

import (
	"fmt"
	"testing"
	"time"

	_ "github.com/go-sql-driver/mysql"

	"github.com/azerothcore/AzerothGhost/e2e/e2eharness"
	"github.com/azerothcore/azerothcore-wotlk/e2e/internal/meta"
)

// Issue: https://github.com/azerothcore/azerothcore-wotlk/issues/19492
//
// Training dummies end combat with an attacker 5s after its last hit, but only direct damage counted as
// a hit. A warlock that kept casting spells that only deal periodic damage dropped combat, and so did one
// that channeled a single Drain Soul to the end.
//
// Drive: a level 80 warlock recasts Curse of Agony on a level 80 dummy every 1.4s for 15s, then channels one
// Drain Soul for its full 15s. The curse is not a channel, so only its casts landing can hold combat.
// Oracle: the warlock's UNIT_FLAG_IN_COMBAT never clears during either, and clears about 5s after the channel
// ends, while the curse still ticks.
func TestAC_19492_DummyKeepsCombatOnPeriodicSpells(t *testing.T) {
	const issue = 19492
	meta.Begin(t, meta.TestMeta{
		Tags:     []string{"short", "combat", "issue"},
		Runtime:  "short",
		Category: "combat/threat",
		Issue:    issue,
	})

	const (
		spellCurseOfAgony = uint32(980)  // rank 1
		spellDrainSoul    = uint32(1120) // rank 1
		// Level 80, so few casts miss. A miss does not restart the dummy's timer, and at this interval
		// it takes several in a row to let the 5s run out.
		grandmasterDummy = uint32(31144)
		// Must not divide the dummy's 5s: a recast landing as combat drops would hide the drop.
		castInterval = 1400 * time.Millisecond
		castFor      = 15 * time.Second
		// Drain Soul lasts 15s; a channel cut short of this would not outlast the dummy's 5s by enough.
		minChannel   = 12 * time.Second
		maxChannel   = 20 * time.Second
		channelTries = 5
		// The dummy's 5s plus slack for its update and the combat flag reaching the client.
		leaveWindow = 8 * time.Second
		// The 5s start when the channel ends, not at its last tick before that, 3s earlier.
		minLeave = 4 * time.Second
	)

	lock := e2eharness.NewSolo(t, e2eharness.ScenarioOpts{
		Prefix: "DumDS",
		Race:   e2eharness.RaceHuman,
		Class:  e2eharness.ClassWarlock,
		Level:  80,
	})
	lock.Learn(t, spellCurseOfAgony)
	lock.Learn(t, spellDrainSoul)

	// Orientation 0 is +X, so 5 yd back along X leaves the warlock facing the dummy.
	pad := e2eharness.PackagePad(t)
	e2eharness.MustGMTeleport(t, lock.World, fmt.Sprintf(".go xyz %.2f %.2f %.2f %d 0", pad.X, pad.Y, pad.Z, pad.Map))
	lock.Spawn(t, grandmasterDummy, 15*time.Second)
	e2eharness.MustGMTeleport(t, lock.World, fmt.Sprintf(".go xyz %.2f %.2f %.2f %d 0", pad.X-5, pad.Y, pad.Z, pad.Map))
	dummy := lock.WaitUnit(t, grandmasterDummy, 10*time.Second)
	lock.CombatReadyFull(t)
	lock.GM(t, ".cheat cooldown on")
	lock.FlushWorld(t)

	if lock.UnitInCombat(lock.GUID) {
		e2eharness.Preconditionf(t, "warlock 0x%X already in combat before the first Curse of Agony", lock.GUID)
	}
	lock.CastMust(t, spellCurseOfAgony, dummy, 5*time.Second)
	lock.WaitUnitCombat(t, lock.GUID, 5*time.Second)

	start := time.Now()
	casts := 1
	for next := start.Add(castInterval); time.Since(start) < castFor; next = next.Add(castInterval) {
		for time.Now().Before(next) {
			if !lock.UnitInCombat(lock.GUID) {
				e2eharness.ConfirmedBugf(t, issue, "warlock left combat with dummy 0x%X %s after the pull, while recasting Curse of Agony every %s",
					dummy, time.Since(start).Round(time.Millisecond), castInterval)
			}
			time.Sleep(20 * time.Millisecond)
		}
		lock.CastMust(t, spellCurseOfAgony, dummy, 5*time.Second)
		casts++
	}

	// A missed Drain Soul ends its channel at once, so retry until one is still up after a moment.
	var channelStart time.Time
	for try := 0; ; try++ {
		if try == channelTries {
			e2eharness.Preconditionf(t, "Drain Soul never stayed on dummy 0x%X in %d casts", dummy, channelTries)
		}
		lock.CastMust(t, spellDrainSoul, dummy, 5*time.Second)
		channelStart = time.Now()
		time.Sleep(500 * time.Millisecond)
		if lock.UnitHasAura(dummy, spellDrainSoul) {
			break
		}
	}
	for lock.UnitHasAura(dummy, spellDrainSoul) {
		if !lock.UnitInCombat(lock.GUID) {
			e2eharness.ConfirmedBugf(t, issue, "warlock left combat with dummy 0x%X %s into one Drain Soul channel",
				dummy, time.Since(channelStart).Round(time.Millisecond))
		}
		if time.Since(channelStart) > maxChannel {
			e2eharness.HarnessFailf(t, "Drain Soul still on dummy 0x%X after %s", dummy, maxChannel)
		}
		time.Sleep(20 * time.Millisecond)
	}
	channeled := time.Since(channelStart).Round(time.Millisecond)
	if channeled < minChannel {
		e2eharness.Preconditionf(t, "Drain Soul channel ended after %s, want at least %s", channeled, minChannel)
	}

	stopped := time.Now()
	for lock.UnitInCombat(lock.GUID) && time.Since(stopped) < leaveWindow {
		time.Sleep(20 * time.Millisecond)
	}
	if lock.UnitInCombat(lock.GUID) {
		e2eharness.Assertf(t, "warlock still in combat with dummy 0x%X %s after its Drain Soul channel ended", dummy, leaveWindow)
	}
	left := time.Since(stopped).Round(time.Millisecond)
	if left < minLeave {
		e2eharness.Assertf(t, "warlock left combat with dummy 0x%X %s after its Drain Soul channel ended, want at least %s",
			dummy, left, minLeave)
	}
	t.Logf("PASS stayed in combat through %d Curses of Agony and a %s Drain Soul channel on dummy 0x%X, left %s after it ended",
		casts, channeled, dummy, left)
}
