//go:build e2e

package threat_test

import (
	"fmt"
	"testing"
	"time"

	_ "github.com/go-sql-driver/mysql"

	"github.com/azerothcore/AzerothGhost/client"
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

// PR: https://github.com/azerothcore/azerothcore-wotlk/pull/29399 (issue #19492)
//
// The dummy tracks a pet and its owner separately. While a pet channeled on the dummy only the pet's 5s were
// held, so the owner left combat before the pet did.
//
// Drive: a hunter that never attacks has its passive crab channel one Pin (4s) on an idle dummy.
// Oracle: the hunter's UNIT_FLAG_IN_COMBAT never clears during the channel, and both the hunter and the crab
// leave combat about 5s after it ends. With only the crab's 5s held, the hunter leaves about 1s after it.
func TestAC_19492_DummyHoldsOwnerWhilePetChannels(t *testing.T) {
	const issue = 19492
	meta.Begin(t, meta.TestMeta{
		Tags:     []string{"short", "combat", "pets", "issue"},
		Runtime:  "short",
		Category: "combat/threat",
		Issue:    issue,
	})

	const (
		npcFjordCrawler = uint32(24478) // tameable crab
		// Far below the crab's level, so Pin rarely misses.
		initiateDummy   = uint32(32541)
		petActReaction  = uint8(0x06)
		petActDisabled  = uint8(0x81) // a spell button with autocast off
		petReactPassive = uint32(0)
		// Pin lasts 4s.
		minChannel = 3 * time.Second
		maxChannel = 8 * time.Second
		// The dummy's 5s, with slack for its update and the combat flag reaching the client.
		minLeave    = 4 * time.Second
		leaveWindow = 8 * time.Second
	)
	// Rank 5, which a crab of this level knows, then rank 6. A Pin that does not land still goes on its 40s
	// cooldown, but each rank has its own.
	pinRanks := []uint32{53547, 53548}

	hunter := e2eharness.NewSolo(t, e2eharness.ScenarioOpts{
		Prefix: "DumPet",
		Race:   e2eharness.RaceDwarf,
		Class:  e2eharness.ClassHunter,
		Level:  80,
	})
	hunter.TeleportPad(t, e2eharness.PackagePad(t))
	crab := hunter.Spawn(t, npcFjordCrawler, 15*time.Second)
	if err := hunter.World.SetTarget(crab); err != nil {
		e2eharness.HarnessFailf(t, "select crab 0x%X: %v", crab, err)
	}
	hunter.GM(t, ".pet create")
	pet := hunter.WaitPlayerPet(t, 15*time.Second)
	// A passive crab only casts what it is told to. Its melee would restart both timers.
	passive := client.MakePetActionButton(petReactPassive, petActReaction)
	if err := hunter.World.PetAction(pet, passive, 0); err != nil {
		e2eharness.HarnessFailf(t, "set crab 0x%X passive: %v", pet, err)
	}

	// Spawns at the hunter's feet, where the following crab is within Pin's 5 yd.
	dummy := hunter.Spawn(t, initiateDummy, 15*time.Second)
	hunter.CombatReady(t)

	var spellPin uint32
	var channelStart time.Time
	for _, rank := range pinRanks {
		// A Pin that did not land can leave the hunter in combat without a timer on the dummy.
		hunter.CombatStop(t)
		for wait := time.Now().Add(leaveWindow); hunter.UnitInCombat(hunter.GUID) || hunter.UnitInCombat(pet); {
			if time.Now().After(wait) {
				e2eharness.Preconditionf(t, "hunter 0x%X or crab 0x%X in combat before Pin", hunter.GUID, pet)
			}
			time.Sleep(20 * time.Millisecond)
		}

		hunter.GM(t, fmt.Sprintf(".pet learn %d", rank))
		hunter.FlushWorld(t)
		pin := client.MakePetActionButton(rank, petActDisabled)
		if err := hunter.World.PetAction(pet, pin, dummy); err != nil {
			e2eharness.HarnessFailf(t, "order crab 0x%X to cast Pin %d: %v", pet, rank, err)
		}
		for wait := time.Now().Add(2 * time.Second); time.Now().Before(wait); time.Sleep(20 * time.Millisecond) {
			if hunter.UnitHasAura(dummy, rank) {
				spellPin, channelStart = rank, time.Now()
				break
			}
		}
		if spellPin != 0 {
			break
		}
		t.Logf("Pin %d did not land on dummy 0x%X, trying the next rank", rank, dummy)
	}
	if spellPin == 0 {
		e2eharness.Preconditionf(t, "no rank of Pin landed on dummy 0x%X", dummy)
	}
	hunter.WaitUnitCombat(t, hunter.GUID, 2*time.Second)
	for hunter.UnitHasAura(dummy, spellPin) {
		if !hunter.UnitInCombat(hunter.GUID) {
			e2eharness.ConfirmedBugf(t, issue, "hunter left combat with dummy 0x%X %s into its crab's Pin", dummy,
				time.Since(channelStart).Round(time.Millisecond))
		}
		if time.Since(channelStart) > maxChannel {
			e2eharness.HarnessFailf(t, "Pin still on dummy 0x%X after %s", dummy, maxChannel)
		}
		time.Sleep(20 * time.Millisecond)
	}
	channeled := time.Since(channelStart).Round(time.Millisecond)
	if channeled < minChannel {
		e2eharness.Preconditionf(t, "Pin ended after %s, want at least %s", channeled, minChannel)
	}

	stopped := time.Now()
	leave := func(who string, guid uint64) time.Duration {
		for hunter.UnitInCombat(guid) {
			if time.Since(stopped) > leaveWindow {
				e2eharness.Assertf(t, "%s still in combat with dummy 0x%X %s after Pin ended", who, dummy, leaveWindow)
			}
			time.Sleep(20 * time.Millisecond)
		}
		return time.Since(stopped).Round(time.Millisecond)
	}
	ownerLeft := leave("hunter", hunter.GUID)
	if ownerLeft < minLeave {
		e2eharness.ConfirmedBugf(t, issue, "hunter left dummy 0x%X %s after Pin ended, want at least %s",
			dummy, ownerLeft, minLeave)
	}
	petLeft := leave("crab", pet)
	t.Logf("PASS hunter stayed in combat through its crab's %s Pin on dummy 0x%X, hunter left %s after it and crab by %s",
		channeled, dummy, ownerLeft, petLeft)
}
