//go:build e2e

package effects_test

import (
	"bytes"
	"encoding/binary"
	"sync"
	"testing"
	"time"

	_ "github.com/go-sql-driver/mysql"

	"github.com/azerothcore/AzerothGhost/e2e/e2eharness"
	"github.com/azerothcore/azerothcore-wotlk/e2e/internal/meta"
)

const (
	ohSpellDualWield          uint32 = 674
	ohSpellThreatOfThassarian uint32 = 66192 // rank 3: every Frost Strike also strikes with the off-hand
	ohSpellFrostStrike        uint32 = 55268 // rank 6, main hand: 55% weapon damage + 250 Frost
	ohSpellFrostStrikeOffHand uint32 = 66962 // rank 6, off-hand: 55% weapon damage + 125 Frost
	ohSpellNervesOfColdSteel  uint32 = 50138 // rank 3: +25% off-hand damage

	// Shimmering Sabre: one-hand sword with no stats, procs or uniqueness, so two copies fit both hands.
	ohItemSabre uint32 = 36521
	ohSlotMain  uint8  = 15
	ohSlotOff   uint8  = 16

	// Unkillable Test Dummy: level 80, no resistances, takes real damage.
	ohNpcDummy uint32 = 32171

	ohOpSpellDamageLog = uint16(0x0250)
	ohHitTypeCrit      = uint32(0x02)

	ohSamplesPerHand = 12
	ohMaxCasts       = 60
)

// ohDamageLog collects non-crit Frost Strike hits from the Death Knight, per hand, before absorbs and resists.
type ohDamageLog struct {
	mu        sync.Mutex
	main, off []uint32
}

func (l *ohDamageLog) counts() (main, off int) {
	l.mu.Lock()
	defer l.mu.Unlock()
	return len(l.main), len(l.off)
}

func (l *ohDamageLog) reset() {
	l.mu.Lock()
	l.main, l.off = nil, nil
	l.mu.Unlock()
}

func (l *ohDamageLog) averages() (main, off float64) {
	l.mu.Lock()
	defer l.mu.Unlock()
	avg := func(v []uint32) float64 {
		var sum float64
		for _, d := range v {
			sum += float64(d)
		}
		return sum / float64(len(v))
	}
	return avg(l.main), avg(l.off)
}

func watchFrostStrikes(t *testing.T, dk *e2eharness.ScenarioBot) *ohDamageLog {
	t.Helper()
	log := &ohDamageLog{}
	cancel := dk.World.AddPacketHook(func(opcode uint16, data []byte) {
		if opcode != ohOpSpellDamageLog {
			return
		}
		r := bytes.NewReader(data)
		if _, err := readPackedGUID(r); err != nil { // target
			return
		}
		caster, err := readPackedGUID(r)
		if err != nil || caster != dk.GUID {
			return
		}
		var fields struct {
			SpellID, Damage, Overkill uint32
			School                    uint8
			Absorb, Resist            uint32
			PhysicalLog, Unused       uint8
			Blocked, HitInfo          uint32
		}
		if binary.Read(r, binary.LittleEndian, &fields) != nil || fields.HitInfo&ohHitTypeCrit != 0 {
			return
		}
		total := fields.Damage + fields.Absorb + fields.Resist
		if total == 0 {
			return
		}
		log.mu.Lock()
		switch fields.SpellID {
		case ohSpellFrostStrike:
			log.main = append(log.main, total)
		case ohSpellFrostStrikeOffHand:
			log.off = append(log.off, total)
		}
		log.mu.Unlock()
	})
	t.Cleanup(cancel)
	return log
}

// frostStrikeRatio casts Frost Strike at the dummy until each hand has ohSamplesPerHand non-crit hits and
// returns the off-hand average over the main-hand one.
func frostStrikeRatio(t *testing.T, dk *e2eharness.ScenarioBot, dummy uint64, log *ohDamageLog) float64 {
	t.Helper()
	log.reset()
	casts := 0
	for ; casts < ohMaxCasts; casts++ {
		if main, off := log.counts(); main >= ohSamplesPerHand && off >= ohSamplesPerHand {
			break
		}
		dk.Cast(t, ohSpellFrostStrike, dummy, 5*time.Second)
		time.Sleep(300 * time.Millisecond)
	}
	// The off-hand strike is a triggered cast that can trail the main hand's log.
	time.Sleep(500 * time.Millisecond)

	main, off := log.counts()
	if main < ohSamplesPerHand || off < ohSamplesPerHand {
		e2eharness.Preconditionf(t, "after %d Frost Strikes only %d main-hand and %d off-hand non-crit hits "+
			"(want %d each)", casts, main, off, ohSamplesPerHand)
	}
	mainAvg, offAvg := log.averages()
	ratio := offAvg / mainAvg
	t.Logf("Frost Strike over %d casts: main hand %.0f avg (%d hits), off-hand %.0f avg (%d hits), ratio %.3f",
		casts, mainAvg, main, offAvg, off, ratio)
	return ratio
}

// The off-hand deals half damage (UNIT_MOD_DAMAGE_OFFHAND starts at 50%, and off-hand damage auras such as
// Nerves of Cold Steel scale it), but EffectWeaponDmg skipped that modifier for non-physical spells, so Threat
// of Thassarian's off-hand Frost Strike rolled full weapon damage and ignored Nerves of Cold Steel.
//
// Drive: a level 80 Death Knight with only Threat of Thassarian rank 3 among its talents and the same sword in
// both hands casts Frost Strike at an Unkillable Test Dummy until it has 12 non-crit hits from each hand; then
// it learns Nerves of Cold Steel rank 3 and does it again.
// Oracle: SMSG_SPELLNONMELEEDAMAGELOG, damage + absorb + resist per hit. Both hands share the weapon, attack
// power and Frost modifiers, and the off-hand spell's flat bonus is half the main hand's, so the off-hand
// average is 0.5 of the main-hand one, and 0.625 with Nerves of Cold Steel. Without the penalty the off-hand
// keeps the full weapon part and lands around 77% of the main hand.
// Expected: passes on a fixed core; an unfixed one fails with AC#22565 CONFIRMED BUG.
//
// Issue: https://github.com/azerothcore/azerothcore-wotlk/issues/22565
func TestAC_22565_OffHandFrostStrikeTakesPenalty(t *testing.T) {
	meta.Begin(t, meta.TestMeta{
		Tags:     []string{"short", "spells", "issue"},
		Runtime:  "short",
		Issue:    22565,
		Category: "spells/effects",
	})

	// `.learn all my class` would also teach Nerves of Cold Steel, so only the spells the drive needs are learned.
	dk := e2eharness.NewSolo(t, e2eharness.ScenarioOpts{
		Prefix: "OffHnd",
		Race:   e2eharness.RaceHuman,
		Class:  e2eharness.ClassDeathKnight,
		Level:  80,
	})
	dk.TeleportPad(t, e2eharness.PackagePad(t))
	dk.Learn(t, ohSpellDualWield)
	dk.Learn(t, ohSpellThreatOfThassarian)
	dk.Learn(t, ohSpellFrostStrike)
	dk.EquipEntry(t, ohItemSabre, 2)
	dk.WaitEquippedSlot(t, ohItemSabre, ohSlotMain, 10*time.Second)
	dk.WaitEquippedSlot(t, ohItemSabre, ohSlotOff, 10*time.Second)

	dummy := dk.Spawn(t, ohNpcDummy, 15*time.Second)
	if dummy == 0 {
		e2eharness.Preconditionf(t, "failed to spawn dummy %d", ohNpcDummy)
	}
	log := watchFrostStrikes(t, dk)

	dk.CombatReadyFull(t)
	dk.GM(t, ".cheat cooldown on")
	dk.Face(t, dummy)

	t.Run("Penalty", func(t *testing.T) {
		const minRatio, maxRatio = 0.44, 0.56
		if ratio := frostStrikeRatio(t, dk, dummy, log); ratio < minRatio || ratio > maxRatio {
			e2eharness.ConfirmedBugf(t, 22565, "off-hand Frost Strike (%d) averages %.3f of the main hand's "+
				"(%d), want %.2f-%.2f", ohSpellFrostStrikeOffHand, ratio, ohSpellFrostStrike, minRatio, maxRatio)
		}
		t.Logf("PASS off-hand Frost Strike deals half the main hand's damage")
	})

	t.Run("NervesOfColdSteel", func(t *testing.T) {
		const minRatio, maxRatio = 0.57, 0.68
		// `.learn` applies to the selected player, and the casts left the dummy selected.
		if err := dk.World.SetTarget(dk.GUID); err != nil {
			e2eharness.HarnessFailf(t, "select self 0x%X: %v", dk.GUID, err)
		}
		dk.Learn(t, ohSpellNervesOfColdSteel)
		if ratio := frostStrikeRatio(t, dk, dummy, log); ratio < minRatio || ratio > maxRatio {
			e2eharness.ConfirmedBugf(t, 22565, "with Nerves of Cold Steel (%d) off-hand Frost Strike (%d) "+
				"averages %.3f of the main hand's (%d), want %.2f-%.2f", ohSpellNervesOfColdSteel,
				ohSpellFrostStrikeOffHand, ratio, ohSpellFrostStrike, minRatio, maxRatio)
		}
		t.Logf("PASS Nerves of Cold Steel raises off-hand Frost Strike to 62.5%% of the main hand's damage")
	})
}
