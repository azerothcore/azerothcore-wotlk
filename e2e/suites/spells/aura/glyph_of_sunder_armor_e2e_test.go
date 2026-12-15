//go:build e2e

package aura_test

import (
	"bytes"
	"encoding/binary"
	"fmt"
	"slices"
	"testing"
	"time"

	_ "github.com/go-sql-driver/mysql"

	"github.com/azerothcore/AzerothGhost/client"
	"github.com/azerothcore/AzerothGhost/e2e/e2eharness"
	"github.com/azerothcore/azerothcore-wotlk/e2e/internal/meta"
)

// Issue: https://github.com/azerothcore/azerothcore-wotlk/issues/25766
//
// Glyph of Sunder Armor (58387) makes Sunder Armor hit a second nearby target. Its jump-target spellmod matches both
// the Sunder Armor cast (7386) and the armor debuff it triggers (58567), so the cast used to jump and each hit's
// debuff jumped again, putting two stacks on each target per cast.
//
// Drive: a level 80 warrior with a dagger and the glyph aura stands behind one training dummy, with a second dummy
// 2.5 yd to its side, and casts Sunder Armor at the first until one cast lands on both.
// Oracle: the targets of each cast's 7386 SMSG_SPELL_GO, hit or missed, hold only the main dummy (with the bug they
// also hold the side one), and the cast that lands on both adds one 58567 stack to each: two each with the bug. The
// target list catches the bug even when one of the two 7386 hits misses, which leaves one stack on each dummy.

const (
	glyphSunderSpellSunder = uint32(7386)
	glyphSunderSpellDebuff = uint32(58567)
	glyphSunderSpellGlyph  = uint32(58387)
	glyphSunderItemDagger  = uint32(2092)
	// Two dummy entries, since Spawn clears other spawns of the entry it adds.
	glyphSunderDummyMain = uint32(31144) // Grandmaster's Training Dummy, L80
	glyphSunderDummySide = uint32(32667) // Master's Training Dummy, L70
	// Sunder Armor or its jump is dodged, parried or missed now and then; each cast is judged on its own.
	glyphSunderMaxCasts    = 4
	glyphSunderMissReflect = uint8(11)
)

// watchSunderTargets returns a channel that receives the hit and miss targets of each of the warrior's Sunder Armor
// SMSG_SPELL_GO packets: packed caster item/caster, packed caster, castCount u8, spellId u32, castFlags u32, time u32,
// hitCount u8 and a u64 per hit, then missCount u8 and per miss a u64, the miss condition u8 and, for a reflect, the
// reflect result u8.
func watchSunderTargets(t *testing.T, bot *e2eharness.ScenarioBot) <-chan []uint64 {
	t.Helper()
	casts := make(chan []uint64, glyphSunderMaxCasts)
	cancel := bot.World.AddPacketHook(func(opcode uint16, data []byte) {
		if opcode != client.SmsgSpellGo {
			return
		}
		r := bytes.NewReader(data)
		if _, ok := readPackedGUID(r); !ok {
			return
		}
		caster, ok := readPackedGUID(r)
		var head struct {
			CastCount uint8
			SpellID   uint32
			CastFlags uint32
			Time      uint32
			HitCount  uint8
		}
		if !ok || caster != bot.GUID || binary.Read(r, binary.LittleEndian, &head) != nil ||
			head.SpellID != glyphSunderSpellSunder {
			return
		}
		targets := make([]uint64, head.HitCount)
		if binary.Read(r, binary.LittleEndian, targets) != nil {
			return
		}
		missCount, err := r.ReadByte()
		if err != nil {
			return
		}
		for range missCount {
			var miss struct {
				GUID      uint64
				Condition uint8
			}
			if binary.Read(r, binary.LittleEndian, &miss) != nil {
				return
			}
			if miss.Condition == glyphSunderMissReflect {
				if _, err := r.ReadByte(); err != nil {
					return
				}
			}
			targets = append(targets, miss.GUID)
		}
		select {
		case casts <- targets:
		default:
		}
	})
	t.Cleanup(cancel)
	return casts
}

func TestAC_25766_GlyphOfSunderArmorOneStackPerTarget(t *testing.T) {
	meta.Begin(t, meta.TestMeta{
		Tags:     []string{"short", "spells", "aura", "issue"},
		Runtime:  "short",
		Category: "spells/aura",
		Issue:    25766,
	})

	warrior := e2eharness.NewSolo(t, e2eharness.ScenarioOpts{
		Prefix: "GlySun",
		Race:   e2eharness.RaceHuman,
		Class:  e2eharness.ClassWarrior,
		Level:  80,
	})
	warrior.Learn(t, glyphSunderSpellSunder)
	bag, bagSlot := warrior.AddItemWait(t, glyphSunderItemDagger, 1)
	if err := warrior.World.AutoEquipItem(bag, bagSlot); err != nil {
		e2eharness.HarnessFailf(t, "auto-equip dagger %d from %d/%d: %v", glyphSunderItemDagger, bag, bagSlot, err)
	}
	warrior.WaitEquipped(t, glyphSunderItemDagger, 10*time.Second)
	// A character raised to 80 by GM keeps weapon skill 1, and the skill deficit makes most attacks miss.
	_ = warrior.World.SetTarget(warrior.GUID)
	warrior.FlushWorld(t)
	warrior.GM(t, ".maxskill")
	// The glyph aura is hidden from the client; the second dummy's debuff shows it works.
	warrior.GM(t, fmt.Sprintf(".aura %d", glyphSunderSpellGlyph))

	// Dummies spawn with the warrior's facing (orientation 0, +X), so 1.5 yd back along X is the main dummy's back.
	pad := e2eharness.PackagePad(t)
	e2eharness.MustGMTeleport(t, warrior.World,
		fmt.Sprintf(".go xyz %.2f %.2f %.2f %d 0", pad.X, pad.Y+2.5, pad.Z, pad.Map))
	warrior.Spawn(t, glyphSunderDummySide, 15*time.Second)
	e2eharness.MustGMTeleport(t, warrior.World, fmt.Sprintf(".go xyz %.2f %.2f %.2f %d 0", pad.X, pad.Y, pad.Z, pad.Map))
	warrior.Spawn(t, glyphSunderDummyMain, 15*time.Second)
	e2eharness.MustGMTeleport(t, warrior.World,
		fmt.Sprintf(".go xyz %.2f %.2f %.2f %d 0", pad.X-1.5, pad.Y, pad.Z, pad.Map))
	// Teleporting clears the object cache.
	mainDummy := warrior.WaitUnit(t, glyphSunderDummyMain, 10*time.Second)
	sideDummy := warrior.WaitUnit(t, glyphSunderDummySide, 10*time.Second)
	t.Logf("main dummy=0x%X side dummy=0x%X", mainDummy, sideDummy)

	warrior.CombatReadyFull(t)
	warrior.CheatPower(t)
	warrior.GM(t, ".cheat cooldown on")
	warrior.FlushWorld(t)
	sunderCasts := watchSunderTargets(t, warrior)

	for range glyphSunderMaxCasts {
		mainBefore := warrior.UnitAuraStacks(mainDummy, glyphSunderSpellDebuff)
		sideBefore := warrior.UnitAuraStacks(sideDummy, glyphSunderSpellDebuff)
		res := warrior.Cast(t, glyphSunderSpellSunder, mainDummy, 5*time.Second)
		if !res.Success {
			e2eharness.Preconditionf(t, "Sunder Armor at dummy 0x%X failed: %s", mainDummy,
				e2eharness.SpellFailReasonName(res.FailReason))
		}
		var targets []uint64
		select {
		case targets = <-sunderCasts:
		case <-time.After(5 * time.Second):
			e2eharness.HarnessFailf(t, "no SMSG_SPELL_GO for Sunder Armor")
		}
		t.Logf("Sunder Armor SMSG_SPELL_GO targets: %#x", targets)
		if slices.Contains(targets, sideDummy) {
			e2eharness.ConfirmedBugf(t, 25766, "the Sunder Armor cast jumped to the side dummy 0x%X: targets %#x",
				sideDummy, targets)
		}
		// Every stack of one cast lands in the same server update, so the first change plus a short settle shows it.
		for deadline := time.Now().Add(1500 * time.Millisecond); time.Now().Before(deadline); {
			if warrior.UnitAuraStacks(mainDummy, glyphSunderSpellDebuff) != mainBefore ||
				warrior.UnitAuraStacks(sideDummy, glyphSunderSpellDebuff) != sideBefore {
				break
			}
			time.Sleep(20 * time.Millisecond)
		}
		time.Sleep(400 * time.Millisecond)
		mainGain := warrior.UnitAuraStacks(mainDummy, glyphSunderSpellDebuff) - mainBefore
		sideGain := warrior.UnitAuraStacks(sideDummy, glyphSunderSpellDebuff) - sideBefore
		t.Logf("Sunder Armor cast: main %d -> +%d, side %d -> +%d", mainBefore, mainGain, sideBefore, sideGain)

		if mainGain > 1 || sideGain > 1 {
			e2eharness.ConfirmedBugf(t, 25766, "one Sunder Armor cast added %d stacks to the main dummy and %d to the side one",
				mainGain, sideGain)
		}
		if mainGain == 1 && sideGain == 1 {
			t.Logf("PASS AC#25766 one glyphed Sunder Armor cast added one stack to each dummy")
			return
		}
	}
	e2eharness.Preconditionf(t, "no Sunder Armor cast landed on both dummies in %d casts", glyphSunderMaxCasts)
}
