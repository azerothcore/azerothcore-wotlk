//go:build e2e

package pets_test

import (
	"bytes"
	"encoding/binary"
	"sync"
	"testing"
	"time"

	_ "github.com/go-sql-driver/mysql"

	"github.com/azerothcore/AzerothGhost/client"
	"github.com/azerothcore/AzerothGhost/e2e/e2eharness"
	"github.com/azerothcore/azerothcore-wotlk/e2e/internal/meta"
)

// Issue: https://github.com/azerothcore/azerothcore-wotlk/issues/25690
//
// Army of the Dead Ghouls (24207) list Claw (47468) and Leap (47482) in creature_template_spell; their AI used to
// only melee. Drive: a death knight summons the army 15 yards from a Heroic Training Dummy, then Icy Touches it,
// which sends the ghouls at it. Oracle: an SMSG_SPELL_GO for each spell cast by a ghoul. Leap has a 5 yard minimum
// range, so it can only land while a ghoul is still closing in. Passes on a fixed core; an unfixed one reports
// AC#25690 CONFIRMED BUG.

const (
	aotdSpellArmyOfTheDead = uint32(42650)
	aotdSpellIcyTouch      = uint32(49909)
	aotdSpellClaw          = uint32(47468)
	aotdSpellLeap          = uint32(47482)
	aotdNpcGhoul           = uint32(24207)
	aotdNpcHeroicDummy     = uint32(31146)
	// The army lasts 40s from the last of its 8 summons, over a 4s channel.
	aotdObserveWindow = 30 * time.Second
)

// aotdCreatureEntry reads the entry from a creature GUID (HighGuid 0xF130, entry in bits 24-47).
func aotdCreatureEntry(guid uint64) uint32 {
	if guid>>48 != 0xF130 {
		return 0
	}
	return uint32(guid>>24) & 0xFFFFFF
}

func aotdReadPackedGUID(r *bytes.Reader) (uint64, bool) {
	mask, err := r.ReadByte()
	if err != nil {
		return 0, false
	}
	var guid uint64
	for i := uint(0); i < 8; i++ {
		if mask&(1<<i) == 0 {
			continue
		}
		b, err := r.ReadByte()
		if err != nil {
			return 0, false
		}
		guid |= uint64(b) << (i * 8)
	}
	return guid, true
}

func TestAC_25690_ArmyGhoulsCastClawAndLeap(t *testing.T) {
	meta.Begin(t, meta.TestMeta{
		Tags:     []string{"med", "combat", "pets", "issue"},
		Runtime:  "med",
		Issue:    25690,
		Category: "combat/pets",
	})

	dk := e2eharness.NewSolo(t, e2eharness.ScenarioOpts{
		Prefix:        "ArmyDK",
		Race:          e2eharness.RaceHuman,
		Class:         e2eharness.ClassDeathKnight,
		Level:         80,
		LearnAllClass: true,
	})
	dk.TeleportPad(t, e2eharness.PackagePad(t))
	dummy := dk.Spawn(t, aotdNpcHeroicDummy, 15*time.Second)
	x, y, z, mapID := dk.Pos()
	dk.Teleport(t, x+15, y, z, mapID)
	if dk.FindUnit(aotdNpcHeroicDummy, 40) != dummy {
		e2eharness.Preconditionf(t, "dummy 0x%X not in range after stepping away", dummy)
	}

	dk.AddItem(t, e2eharness.ItemCorpseDust, 5)
	dk.CombatReadyFull(t)
	dk.FlushWorld(t)

	var mu sync.Mutex
	casts := map[uint32]map[uint64]int{aotdSpellClaw: {}, aotdSpellLeap: {}}
	cancel := dk.World.AddPacketHook(func(opcode uint16, data []byte) {
		if opcode != client.SmsgSpellGo {
			return
		}
		r := bytes.NewReader(data)
		if _, ok := aotdReadPackedGUID(r); !ok { // cast item or caster
			return
		}
		caster, ok := aotdReadPackedGUID(r)
		if !ok || aotdCreatureEntry(caster) != aotdNpcGhoul {
			return
		}
		var castCount uint8
		var spell uint32
		if binary.Read(r, binary.LittleEndian, &castCount) != nil || binary.Read(r, binary.LittleEndian, &spell) != nil {
			return
		}
		mu.Lock()
		defer mu.Unlock()
		if byCaster, tracked := casts[spell]; tracked {
			byCaster[caster]++
		}
	})
	defer cancel()

	if res := dk.Cast(t, aotdSpellArmyOfTheDead, 0, 10*time.Second); !res.Success {
		e2eharness.Preconditionf(t, "Army of the Dead failed: %s", e2eharness.SpellFailReasonName(res.FailReason))
	}
	deadline := time.Now().Add(15 * time.Second)
	for len(dk.UnitsByEntry(40, aotdNpcGhoul)) < 8 && time.Now().Before(deadline) {
		time.Sleep(250 * time.Millisecond)
	}
	ghouls := len(dk.UnitsByEntry(40, aotdNpcGhoul))
	if ghouls == 0 {
		e2eharness.Preconditionf(t, "Army of the Dead summoned no ghoul")
	}

	dk.Face(t, dummy)
	if res := dk.Cast(t, aotdSpellIcyTouch, dummy, 10*time.Second); !res.Success {
		e2eharness.Preconditionf(t, "Icy Touch on the dummy failed: %s", e2eharness.SpellFailReasonName(res.FailReason))
	}

	counts := func() (claw, leap int) {
		mu.Lock()
		defer mu.Unlock()
		for _, n := range casts[aotdSpellClaw] {
			claw += n
		}
		for _, n := range casts[aotdSpellLeap] {
			leap += n
		}
		return
	}
	for deadline := time.Now().Add(aotdObserveWindow); time.Now().Before(deadline); time.Sleep(250 * time.Millisecond) {
		if claw, leap := counts(); claw > 0 && leap > 0 {
			break
		}
	}

	claw, leap := counts()
	t.Logf("%d ghouls: Claw %d casts, Leap %d casts", ghouls, claw, leap)
	if claw == 0 || leap == 0 {
		e2eharness.ConfirmedBugf(t, 25690, "ghouls cast Claw %d times and Leap %d times in %s, want both",
			claw, leap, aotdObserveWindow)
	}
	t.Logf("PASS AC#25690 Army of the Dead ghouls cast Claw (%d) and Leap (%d)", claw, leap)
}
