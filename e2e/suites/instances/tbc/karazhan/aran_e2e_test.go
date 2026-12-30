//go:build e2e

package karazhan_test

import (
	"sync"
	"testing"
	"time"

	_ "github.com/go-sql-driver/mysql"

	"github.com/azerothcore/AzerothGhost/client"
	"github.com/azerothcore/AzerothGhost/e2e/e2eharness"
	"github.com/azerothcore/azerothcore-wotlk/e2e/internal/meta"
)

const (
	npcShadeOfAran = uint32(16524)

	spellAranMassPolymorph = uint32(29963)
	spellAranConjureWater  = uint32(29975)
	spellAranDrink         = uint32(30024)
	spellAranManaPotion    = uint32(32453)
	spellAranPyroblast     = uint32(29978)

	// 4500 mana per cast, with no cost.
	spellBurnMana = uint32(54338)
	// Deals no damage, but as a hostile spell with initial aggro it stands a sitting target up.
	spellCurseOfWeakness = uint32(702)
)

// aranCast is one SMSG_SPELL_START or SMSG_SPELL_GO Shade of Aran sent.
type aranCast struct {
	spell uint32
	start bool
	at    time.Time
	hits  []uint64
}

// spellStartHeader reads the caster guid and spell id of a 3.3.5 SMSG_SPELL_START.
func spellStartHeader(data []byte) (caster uint64, spellID uint32, ok bool) {
	off := 0
	for i := 0; i < 2; i++ {
		if off >= len(data) {
			return 0, 0, false
		}
		mask := data[off]
		off++
		var guid uint64
		for bit := 0; bit < 8; bit++ {
			if mask&(1<<uint(bit)) == 0 {
				continue
			}
			if off >= len(data) {
				return 0, 0, false
			}
			guid |= uint64(data[off]) << (8 * uint(bit))
			off++
		}
		caster = guid
	}
	off++ // cast count
	if off+4 > len(data) {
		return 0, 0, false
	}
	return caster, uint32(data[off]) | uint32(data[off+1])<<8 | uint32(data[off+2])<<16 | uint32(data[off+3])<<24, true
}

// PR: https://github.com/azerothcore/azerothcore-wotlk/pull/29076
// Refs: https://github.com/chromiecraft/chromiecraft/issues/4892
//
// Below 20% mana Shade of Aran casts Dispel Blizzard and Mass Polymorph, conjures water at 3s, drinks
// (30024, 5s, 20% mana per tick) at 6s and Pyroblasts at 12s. Hits before the drink must not abort the
// phase. Anything that ends the drink early (a hit, or a hostile spell, which stands him up) makes him
// drink a Mana Potion and Pyroblast 1s later. Either way he leaves the phase at full mana.
//
// Drive: a warrior holds Aran. A mage in GM mode, which Mass Polymorph skips, burns his mana with
// Mana Burn (54338), cast with the cast-time and cooldown cheats. The mage's Curse of Weakness or a hit
// from the warrior interrupts the drink. He drinks once per fight, so each case is its own pull; the
// warrior turning GM mode on makes him evade and reset in between.
// Oracle: Aran's spell sequence (SMSG_SPELL_START / SMSG_SPELL_GO) and his mana (UNIT_FIELD_POWER1)
// after the Pyroblast. Dispel Blizzard is not checked: a triggered spell without a visual sends no
// SMSG_SPELL_GO, and its effect only shows when a Blizzard is up as the phase starts.
func TestKarazhan_AranDrinkPhase(t *testing.T) {
	meta.Begin(t, meta.TestMeta{
		Tags:     []string{"med", "instances", "multi_bot"},
		Runtime:  "med",
		Category: "instances/tbc/karazhan",
	})

	const (
		// Guardian's Library floor: the warrior 7 yards from Aran's spawn, the mage 20 yards from it,
		// both well inside the 45 yards he may stray from the room's center.
		tankX, tankY, tankZ = float32(-11160.0), float32(-1916.0), float32(232.0)
		mageX, mageY, mageZ = float32(-11150.0), float32(-1925.0), float32(232.0)

		maxBurns       = 60
		burnSettle     = 1500 * time.Millisecond
		polyStartWait  = 3 * time.Second
		polyLand       = 3 * time.Second  // 2s cast
		drinkBy        = 8 * time.Second  // 6s after the cast starts
		pyroFrom       = 11 * time.Second // 12s after the cast starts
		pyroBy         = 15 * time.Second
		interruptReact = 3 * time.Second // potion, then Pyroblast 1s later
		manaSettle     = 1500 * time.Millisecond
		resetWait      = 40 * time.Second
		sampleEvery    = 50 * time.Millisecond
	)

	bots := e2eharness.NewScenario(t, e2eharness.ScenarioOpts{
		Prefix: "KzAran",
		Bots: []e2eharness.BotSpec{
			{Role: "tank", Race: e2eharness.RaceHuman, Class: e2eharness.ClassWarrior, Level: 80},
			{Role: "mage", Race: e2eharness.RaceHuman, Class: e2eharness.ClassMage, Level: 80},
		},
	})
	tank := e2eharness.ByRole(t, bots, "tank")
	mage := e2eharness.ByRole(t, bots, "mage")

	// Grouped so the summon lands the mage in the warrior's copy of Karazhan.
	e2eharness.FormParty(t, tank, mage)
	tank.Teleport(t, tankX, tankY, tankZ, karazhanMap)
	if _, _, _, m := tank.Pos(); m != karazhanMap {
		e2eharness.Preconditionf(t, "warrior not in Karazhan (map %d)", m)
	}
	before := mage.World.TeleportSeq()
	tank.GM(t, ".summon "+mage.Name)
	if err := mage.World.WaitForTeleportAfter(before, 15*time.Second); err != nil {
		e2eharness.Preconditionf(t, "mage .summon into Karazhan: %v", err)
	}
	mage.Teleport(t, mageX, mageY, mageZ, karazhanMap)
	if _, _, _, m := mage.Pos(); m != karazhanMap {
		e2eharness.Preconditionf(t, "mage not in Karazhan after the summon (map %d)", m)
	}

	aran := tank.WaitUnit(t, npcShadeOfAran, 15*time.Second)
	if mage.World.GetObject(aran) == nil {
		mage.WaitUnit(t, npcShadeOfAran, 10*time.Second)
	}

	// `.cast … triggered` sets TRIGGERED_IGNORE_EFFECTS, so the mage casts for real, with no cast times
	// or cooldowns.
	mage.Learn(t, spellBurnMana)
	mage.Learn(t, spellCurseOfWeakness)
	mage.GM(t, ".cheat casttime on")
	mage.GM(t, ".cheat cooldown on")
	mage.FlushWorld(t)
	// Aran can kill the warrior before his mana is low enough, and then he evades.
	tank.GM(t, ".cheat god on")

	var (
		mu    sync.Mutex
		casts []aranCast
	)
	cancelHook := tank.World.AddPacketHook(func(opcode uint16, data []byte) {
		now := time.Now()
		switch opcode {
		case client.SmsgSpellStart:
			if caster, spellID, ok := spellStartHeader(data); ok && caster == aran {
				mu.Lock()
				casts = append(casts, aranCast{spell: spellID, start: true, at: now})
				mu.Unlock()
			}
		case client.SmsgSpellGo:
			if caster, spellID, hits, ok := spellGoHits(data); ok && caster == aran {
				mu.Lock()
				casts = append(casts, aranCast{spell: spellID, at: now, hits: hits})
				mu.Unlock()
			}
		}
	})
	defer cancelHook()

	// findCast returns Aran's first cast of spell (start or go) at or after from.
	findCast := func(spell uint32, start bool, from time.Time) (aranCast, bool) {
		mu.Lock()
		defer mu.Unlock()
		for _, c := range casts {
			if c.spell == spell && c.start == start && !c.at.Before(from) {
				return c, true
			}
		}
		return aranCast{}, false
	}
	waitCast := func(spell uint32, start bool, from, deadline time.Time) (aranCast, bool) {
		for {
			if c, ok := findCast(spell, start, from); ok {
				return c, true
			}
			if time.Now().After(deadline) {
				return aranCast{}, false
			}
			time.Sleep(sampleEvery)
		}
	}
	aranMana := func() (cur, max uint32) {
		o := tank.World.GetObject(aran)
		if o == nil {
			return 0, 0
		}
		return o.Value(client.UnitFieldPower1), o.Value(client.UnitFieldMaxPower1)
	}
	castOnAran := func(spell uint32) {
		mage.Face(t, aran)
		mage.CastMust(t, spell, aran, 5*time.Second)
	}

	// pull engages Aran and burns his mana until he starts Mass Polymorph; returns that cast's start.
	pull := func(name string) time.Time {
		t.Helper()
		if !tank.TryWaitAuraGone(t, spellAranMassPolymorph, 12*time.Second) {
			e2eharness.Preconditionf(t, "%s: warrior still polymorphed from the last pull", name)
		}
		tank.CombatReady(t)
		tank.Engage(t, aran, 15*time.Second)
		// Threat well above anything the mage's Mana Burns add.
		tank.Damage(t, aran, 20_000)

		began := time.Now()
		for i := 0; i < maxBurns; i++ {
			if c, ok := findCast(spellAranMassPolymorph, true, began); ok {
				cur, max := aranMana()
				t.Logf("%s: Aran started Mass Polymorph after %d Mana Burns, mana %d/%d", name, i, cur, max)
				return c.at
			}
			cur, max := aranMana()
			if max > 0 && cur*5 < max {
				// Below 20%: the phase starts on this update; give the cast time to show up.
				if c, ok := waitCast(spellAranMassPolymorph, true, began, time.Now().Add(polyStartWait)); ok {
					t.Logf("%s: Aran started Mass Polymorph after %d Mana Burns, mana %d/%d", name, i, cur, max)
					return c.at
				}
				e2eharness.Assertf(t, "%s: Aran at %d/%d mana (below 20%%) started no Mass Polymorph within %v", name, cur, max, polyStartWait)
			}
			castOnAran(spellBurnMana)
			// One burn at a time, read back before the next, so the 20% crossing is never overshot.
			for settle := time.Now().Add(burnSettle); time.Now().Before(settle); time.Sleep(sampleEvery) {
				if now, _ := aranMana(); now < cur {
					break
				}
			}
		}
		cur, max := aranMana()
		e2eharness.Preconditionf(t, "%s: %d Mana Burns left Aran at %d/%d mana without a Mass Polymorph", name, maxBurns, cur, max)
		return time.Time{}
	}

	// reset makes Aran evade, then waits for his reset (out of combat, full mana).
	reset := func(name string) {
		t.Helper()
		tank.GM(t, ".gm on")
		tank.FlushWorld(t)
		for deadline := time.Now().Add(resetWait); ; time.Sleep(sampleEvery) {
			cur, max := aranMana()
			if !tank.UnitInCombat(aran) && max > 0 && cur == max {
				return
			}
			if time.Now().After(deadline) {
				e2eharness.Preconditionf(t, "%s: Aran did not reset within %v (in combat=%v, mana %d/%d)", name, resetWait, tank.UnitInCombat(aran), cur, max)
			}
		}
	}

	// assertFullAfterPyro checks Aran's mana once the Pyroblast went out.
	assertFullAfterPyro := func(name string, pyro aranCast) {
		t.Helper()
		time.Sleep(time.Until(pyro.at.Add(manaSettle)))
		cur, max := aranMana()
		// One regular spell (at most 2850 mana) may go out in between.
		if max == 0 || cur*100 < max*97 {
			e2eharness.Assertf(t, "%s: Aran left the drink phase at %d/%d mana, not full", name, cur, max)
		}
		t.Logf("%s: Aran at %d/%d mana %v after the Pyroblast", name, cur, max, manaSettle)
	}

	{
		polyStart := pull("NormalFinish")
		// A hit during the Mass Polymorph cast must not end the phase.
		tank.Damage(t, aran, 1_000)

		poly, ok := waitCast(spellAranMassPolymorph, false, polyStart, polyStart.Add(polyLand))
		if !ok {
			e2eharness.Assertf(t, "Mass Polymorph started but never went out after a hit during its cast")
		}
		sheeped := false
		for _, h := range poly.hits {
			sheeped = sheeped || h == tank.GUID
		}
		if !sheeped {
			e2eharness.Assertf(t, "Mass Polymorph went out without hitting the warrior (hits %v)", poly.hits)
		}
		if _, ok := waitCast(spellAranConjureWater, false, polyStart, polyStart.Add(drinkBy)); !ok {
			e2eharness.Assertf(t, "Aran conjured no water within %v of Mass Polymorph", drinkBy)
		}
		drink, ok := waitCast(spellAranDrink, false, polyStart, polyStart.Add(drinkBy))
		if !ok {
			e2eharness.Assertf(t, "Aran did not drink within %v of Mass Polymorph", drinkBy)
		}
		pyro, ok := waitCast(spellAranPyroblast, false, polyStart, polyStart.Add(pyroBy))
		if !ok {
			e2eharness.Assertf(t, "Aran cast no Pyroblast within %v of Mass Polymorph", pyroBy)
		}
		if pyro.at.Before(polyStart.Add(pyroFrom)) {
			e2eharness.Assertf(t, "uninterrupted drink ended early: Pyroblast %v after Mass Polymorph started", pyro.at.Sub(polyStart).Round(time.Millisecond))
		}
		if potion, ok := findCast(spellAranManaPotion, false, polyStart); ok && potion.at.Before(pyro.at) {
			e2eharness.Assertf(t, "Aran drank a Mana Potion %v after Mass Polymorph though nothing interrupted his drink", potion.at.Sub(polyStart).Round(time.Millisecond))
		}
		t.Logf("NormalFinish: drink %v, Pyroblast %v after Mass Polymorph started", drink.at.Sub(polyStart).Round(time.Millisecond), pyro.at.Sub(polyStart).Round(time.Millisecond))
		assertFullAfterPyro("NormalFinish", pyro)
		reset("NormalFinish")
		t.Logf("PASS NormalFinish")
	}

	interrupted := func(name string, interrupt func()) {
		polyStart := pull(name)
		drink, ok := waitCast(spellAranDrink, false, polyStart, polyStart.Add(drinkBy))
		if !ok {
			e2eharness.Assertf(t, "%s: Aran did not drink within %v of Mass Polymorph", name, drinkBy)
		}
		// One mana tick in, well before the drink's 5s run out.
		time.Sleep(time.Until(drink.at.Add(1200 * time.Millisecond)))
		at := time.Now()
		interrupt()

		potion, ok := waitCast(spellAranManaPotion, false, at, at.Add(interruptReact))
		if !ok {
			e2eharness.Assertf(t, "%s: interrupted drink, but Aran drank no Mana Potion within %v", name, interruptReact)
		}
		pyro, ok := waitCast(spellAranPyroblast, false, at, at.Add(interruptReact))
		if !ok {
			e2eharness.Assertf(t, "%s: interrupted drink, but Aran cast no Pyroblast within %v", name, interruptReact)
		}
		if !pyro.at.Before(polyStart.Add(pyroFrom)) {
			e2eharness.Assertf(t, "%s: Pyroblast only %v after Mass Polymorph, at the normal finish", name, pyro.at.Sub(polyStart).Round(time.Millisecond))
		}
		t.Logf("%s: interrupted %v into the drink; potion +%v, Pyroblast +%v", name, at.Sub(drink.at).Round(time.Millisecond),
			potion.at.Sub(at).Round(time.Millisecond), pyro.at.Sub(at).Round(time.Millisecond))
		assertFullAfterPyro(name, pyro)
		reset(name)
		t.Logf("PASS %s", name)
	}

	interrupted("InterruptedByHostileSpell", func() { castOnAran(spellCurseOfWeakness) })
	interrupted("InterruptedByHit", func() { tank.Damage(t, aran, 1_000) })
	t.Logf("PASS Aran drink phase: normal finish, hostile-spell and hit interrupts")
}
