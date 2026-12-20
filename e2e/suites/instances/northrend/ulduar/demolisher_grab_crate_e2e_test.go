//go:build e2e

package ulduar_test

import (
	"encoding/binary"
	"fmt"
	"strings"
	"sync"
	"testing"
	"time"

	_ "github.com/go-sql-driver/mysql"

	"github.com/azerothcore/AzerothGhost/client"
	"github.com/azerothcore/AzerothGhost/e2e/e2eharness"
	"github.com/azerothcore/azerothcore-wotlk/e2e/internal/meta"
)

// Issue: https://github.com/azerothcore/azerothcore-wotlk/issues/28023
// A Salvaged Demolisher passenger who uses Grab Crate and then Load into Catapult while the crate
// missile is still in the air must keep the mechanic seat. The missile is cast by the passenger
// (SPELL_ATTR6_ORIGINATE_FROM_CONTROLLER), so a late hit that resolved the grabbing vehicle from
// the passenger's current seat found the Demolisher: it ejected the mechanic seat accessory, which
// unsummons itself, and seated the Liquid Pyrite on the Demolisher instead.
//
// Drive: a temp Demolisher and a Liquid Pyrite 30 yards apart; the bot boards the mechanic seat,
// casts Grab Crate, and sends Load into Catapult once the 40 yd/s missile has launched. The bot
// skips the client's 1s global cooldown the two spells share, which the server does not enforce
// here; a real client only gets Load into Catapult in before the hit from 40+ yards.
// Oracle: the crate's own Ride Vehicle, which marks the hit and must land after the seat switch,
// boards the mechanic seat and not the Demolisher; the mechanic seat is still in the object cache
// once its 2s unsummon would have run, and the bot can board it again.
func TestAC_28023_LateCrateGrabKeepsMechanicSeat(t *testing.T) {
	meta.Begin(t, meta.TestMeta{
		Tags:     []string{"short", "instances", "issue"},
		Runtime:  "short",
		Issue:    28023,
		Category: "instances/northrend/ulduar",
	})

	const (
		issue = 28023

		npcDemolisher   = uint32(33109)
		npcMechanicSeat = uint32(33167)
		npcLiquidPyrite = uint32(33189)

		spellGrabCrate    = uint32(62479) // cast by the mechanic seat
		spellGrabMissile  = uint32(62482)
		spellLoadCatapult = uint32(64414)
		spellRidePyrite   = uint32(67390) // the crate boarding the vehicle the grab picked
		spellLiquidPyrite = uint32(62494)
		spellGrabbable    = uint32(62495)

		// Flame Leviathan's arena floor, west of his home position: 750ms of missile flight.
		demoX, crateX, padY, padZ = float32(312.0), float32(282.0), float32(-14.5), float32(409.8)
	)

	bot := e2eharness.NewSolo(t, e2eharness.ScenarioOpts{
		Prefix: "DemCrat", Race: e2eharness.RaceHuman,
		Class: e2eharness.ClassWarrior, Level: 80,
	})

	// Stay GM through the raid enter (.go xyz onto 603 is ignored after .gm off).
	bot.Teleport(t, crateX, padY, padZ, e2eharness.MapUlduar)
	if _, _, _, m := bot.Pos(); m != e2eharness.MapUlduar {
		e2eharness.Preconditionf(t, "not in Ulduar after tele map=%d", m)
	}
	bot.GM(t, ".cheat god on")

	known := map[uint64]struct{}{}
	for _, u := range bot.UnitsByEntry(0, npcLiquidPyrite, npcDemolisher) {
		known[u.GUID] = struct{}{}
	}
	e2eharness.SpawnNPC(t, bot.World, npcLiquidPyrite)
	crates := bot.WaitNewUnits(t, known, []uint32{npcLiquidPyrite}, 15*time.Second)
	if len(crates) == 0 {
		e2eharness.Preconditionf(t, "no Liquid Pyrite after .npc add temp")
	}
	crate := crates[0].GUID
	known[crate] = struct{}{}
	// A dropped crate casts Liquid Pyrite on itself, whose linked Grabbable aura the crate
	// missile requires on its target.
	if err := bot.World.SetTarget(crate); err != nil {
		e2eharness.Preconditionf(t, "select crate: %v", err)
	}
	bot.GM(t, fmt.Sprintf(".cast self %d", spellLiquidPyrite))
	bot.WaitUnitAura(t, crate, spellGrabbable, 5*time.Second)

	bot.Teleport(t, demoX, padY, padZ, e2eharness.MapUlduar)
	bot.Face(t, crate)
	bot.FlushWorld(t)
	e2eharness.SpawnNPC(t, bot.World, npcDemolisher)
	demos := bot.WaitNewUnits(t, known, []uint32{npcDemolisher}, 15*time.Second)
	if len(demos) == 0 {
		e2eharness.Preconditionf(t, "no Salvaged Demolisher after .npc add temp")
	}
	demo := demos[0].GUID
	t.Cleanup(func() {
		for _, g := range []uint64{demo, crate} {
			if bot.World.GetObject(g) != nil && bot.World.SetTarget(g) == nil {
				bot.GM(t, ".npc delete")
			}
		}
	})

	var seat uint64
	for deadline := time.Now().Add(10 * time.Second); seat == 0; {
		seat = bot.FindUnit(npcMechanicSeat, 0)
		if seat == 0 && time.Now().After(deadline) {
			e2eharness.Preconditionf(t, "the Demolisher's mechanic seat accessory never appeared")
		}
		time.Sleep(100 * time.Millisecond)
	}
	t.Logf("crate=0x%X demolisher=0x%X mechanicSeat=0x%X", crate, demo, seat)

	if got := bot.EnterVehicle(t, seat, 0); got != seat {
		e2eharness.Preconditionf(t, "boarded 0x%X, not the mechanic seat 0x%X", got, seat)
	}

	type spellGoRec struct {
		at    time.Time
		spell uint32
		hits  []uint64
	}
	var (
		mu     sync.Mutex
		events []spellGoRec
		fails  []string
	)
	watched := map[uint32]bool{spellGrabCrate: true, spellGrabMissile: true, spellLoadCatapult: true,
		spellRidePyrite: true}
	cancel := bot.World.AddPacketHook(func(opcode uint16, data []byte) {
		switch opcode {
		case client.SmsgSpellGo:
			if id, hits, _, ok := spellGoTargets(data); ok && watched[id] {
				mu.Lock()
				events = append(events, spellGoRec{at: time.Now(), spell: id, hits: hits})
				mu.Unlock()
			}
		case client.SmsgCastFailed:
			if len(data) >= 6 {
				mu.Lock()
				fails = append(fails, fmt.Sprintf("spell=%d reason=%d", binary.LittleEndian.Uint32(data[1:]), data[5]))
				mu.Unlock()
			}
		}
	})
	defer cancel()

	// Sent in the same tick as Grab Crate, Load into Catapult would move the bot before the
	// missile is cast, and the catapult seat refuses the missile.
	if err := bot.World.SetTarget(crate); err != nil {
		e2eharness.Preconditionf(t, "select crate: %v", err)
	}
	sent := time.Now()
	if err := bot.World.CastSpell(spellGrabCrate, crate); err != nil {
		e2eharness.HarnessFailf(t, "send Grab Crate: %v", err)
	}
	launched := false
	for deadline := time.Now().Add(2 * time.Second); !launched && time.Now().Before(deadline); {
		mu.Lock()
		for _, e := range events {
			launched = launched || e.spell == spellGrabMissile
		}
		mu.Unlock()
		time.Sleep(5 * time.Millisecond)
	}
	if !launched {
		mu.Lock()
		defer mu.Unlock()
		e2eharness.Preconditionf(t, "the crate missile %d never launched (failures %v)", spellGrabMissile, fails)
	}
	if err := bot.World.CastSpell(spellLoadCatapult, 0); err != nil {
		e2eharness.HarnessFailf(t, "send Load into Catapult: %v", err)
	}

	// The crate's own Ride Vehicle marks the hit: Add Pyrite is triggered without a visual and
	// sends no SMSG_SPELL_GO.
	landed := false
	for deadline := time.Now().Add(3 * time.Second); !landed && time.Now().Before(deadline); {
		mu.Lock()
		for _, e := range events {
			landed = landed || e.spell == spellRidePyrite
		}
		mu.Unlock()
		time.Sleep(20 * time.Millisecond)
	}
	// A mechanic seat ejected by the hit unsummons itself 2s later; give it that long to go.
	if landed {
		time.Sleep(2500 * time.Millisecond)
	}

	mu.Lock()
	evs := append([]spellGoRec(nil), events...)
	castFails := append([]string(nil), fails...)
	mu.Unlock()
	idx := map[uint32]int{}
	var lines []string
	for i, e := range evs {
		if _, seen := idx[e.spell]; !seen {
			idx[e.spell] = i
		}
		lines = append(lines, fmt.Sprintf("+%dms %d hits=%X", e.at.Sub(sent).Milliseconds(), e.spell, e.hits))
	}
	t.Logf("SMSG_SPELL_GO:\n  %s\ncast failures: %v", strings.Join(lines, "\n  "), castFails)

	load, ok := idx[spellLoadCatapult]
	if !ok {
		e2eharness.Preconditionf(t, "Load into Catapult never went out (failures %v)", castFails)
	}
	ride, ok := idx[spellRidePyrite]
	if !ok {
		e2eharness.Assertf(t, "the crate missile landed nowhere (no Ride Vehicle %d from the crate)", spellRidePyrite)
	}
	if ride < load {
		e2eharness.Preconditionf(t, "the crate landed before Load into Catapult; the late hit was not exercised")
	}

	onSeat := false
	for _, h := range evs[ride].hits {
		if h == demo {
			e2eharness.ConfirmedBugf(t, issue, "Liquid Pyrite boarded the Demolisher (0x%X) itself instead of the mechanic seat", demo)
		}
		onSeat = onSeat || h == seat
	}
	if bot.World.GetObject(seat) == nil {
		e2eharness.ConfirmedBugf(t, issue, "the mechanic seat 0x%X despawned after a crate grab that landed in the catapult seat", seat)
	}
	if !onSeat {
		e2eharness.Assertf(t, "the crate's Ride Vehicle hit %X, not the mechanic seat 0x%X", evs[ride].hits, seat)
	}

	// A plain spellclick: EnterVehicle would fall back to a GM ride cast and board a seat that
	// refuses passengers.
	bot.ExitVehicle(t, 0)
	bot.GM(t, ".gm on")
	bot.Teleport(t, demoX, padY, padZ, e2eharness.MapUlduar)
	bot.GM(t, ".gm off")
	bot.FlushWorld(t)
	if err := bot.World.SetTarget(seat); err != nil {
		e2eharness.Preconditionf(t, "select mechanic seat: %v", err)
	}
	bot.SpellClick(t, seat)
	if got, err := bot.World.WaitOnVehicle(10 * time.Second); err != nil || got != seat {
		e2eharness.ConfirmedBugf(t, issue, "could not board the mechanic seat 0x%X again (on 0x%X, %v)", seat, got, err)
	}
	t.Logf("PASS AC#%d late crate grab loaded the mechanic seat, which stayed and still boards", issue)
}
