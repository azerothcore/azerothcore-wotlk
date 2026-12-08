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

// Issue: https://github.com/azerothcore/azerothcore-wotlk/issues/26529
//
// Rake's initial hit is a SCHOOL_DAMAGE effect with the bleed mechanic, so armor must not reduce it.
// Drive: a level 80 druid with no gear or talents, in Cat Form, Rakes a Heroic Training Dummy (L83, boss armor)
// from behind, so the hit can't be blocked or parried.
// Oracle: every non-crit Rake hit in SMSG_SPELLNONMELEEDAMAGELOG deals at least Rake's 176 base damage
// (176 + 1% AP). Against the dummy's armor that hit lands around 106.

const (
	bleedArmorSpellCatForm = uint32(768)
	bleedArmorSpellRake    = uint32(48574)
	bleedArmorRakeBase     = uint32(176)
	bleedArmorOpDamageLog  = uint16(0x0250)
	bleedArmorHitCrit      = uint32(0x2)
	bleedArmorWantHits     = 3
	// The L83 dummy still dodges or misses a level 80 druid now and then.
	bleedArmorMaxCasts = 20
)

type bleedArmorHit struct {
	damage, absorb, resist, blocked, hitInfo uint32
}

func watchRakeHits(t *testing.T, bot *e2eharness.ScenarioBot, dummy uint64) func() []bleedArmorHit {
	t.Helper()
	var mu sync.Mutex
	var hits []bleedArmorHit
	cancel := bot.World.AddPacketHook(func(opcode uint16, data []byte) {
		if opcode != bleedArmorOpDamageLog {
			return
		}
		r := bytes.NewReader(data)
		target, err := readPackedGUID(r)
		if err != nil || target != dummy {
			return
		}
		caster, err := readPackedGUID(r)
		if err != nil || caster != bot.GUID {
			return
		}
		var spellID, overkill uint32
		var school, physicalLog, unused uint8
		var h bleedArmorHit
		for _, v := range []any{&spellID, &h.damage, &overkill, &school, &h.absorb, &h.resist, &physicalLog, &unused,
			&h.blocked, &h.hitInfo} {
			if binary.Read(r, binary.LittleEndian, v) != nil {
				return
			}
		}
		if spellID != bleedArmorSpellRake {
			return
		}
		mu.Lock()
		hits = append(hits, h)
		mu.Unlock()
	})
	t.Cleanup(cancel)
	return func() []bleedArmorHit {
		mu.Lock()
		defer mu.Unlock()
		return append([]bleedArmorHit(nil), hits...)
	}
}

func TestAC_26529_RakeInitialHitIgnoresArmor(t *testing.T) {
	meta.Begin(t, meta.TestMeta{
		Tags:     []string{"short", "spells", "effects", "issue"},
		Runtime:  "short",
		Category: "spells/effects",
		Issue:    26529,
	})

	druid := e2eharness.NewSolo(t, e2eharness.ScenarioOpts{
		Prefix: "RakeAr",
		Race:   e2eharness.RaceNightElf,
		Class:  e2eharness.ClassDruid,
		Level:  80,
	})
	druid.Learn(t, bleedArmorSpellCatForm)
	druid.Learn(t, bleedArmorSpellRake)
	// A character raised to 80 by GM keeps its weapon skills at 1, so most attacks would miss.
	_ = druid.World.SetTarget(druid.GUID)
	druid.FlushWorld(t)
	druid.GM(t, ".maxskill")

	// The dummy spawns with the druid's facing (orientation 0, +X), so 1.5 yd back along X is its back.
	pad := e2eharness.PackagePad(t)
	e2eharness.MustGMTeleport(t, druid.World, fmt.Sprintf(".go xyz %.2f %.2f %.2f %d 0", pad.X, pad.Y, pad.Z, pad.Map))
	dummy := druid.Spawn(t, e2eharness.CreatureHeroicTrainingDummy, 15*time.Second)
	e2eharness.MustGMTeleport(t, druid.World,
		fmt.Sprintf(".go xyz %.2f %.2f %.2f %d 0", pad.X-1.5, pad.Y, pad.Z, pad.Map))
	dummy = druid.WaitUnit(t, e2eharness.CreatureHeroicTrainingDummy, 10*time.Second)
	rakeHits := watchRakeHits(t, druid, dummy)
	druid.CombatReadyFull(t)
	druid.GM(t, ".cheat cooldown on")
	druid.FlushWorld(t)
	druid.CastMust(t, bleedArmorSpellCatForm, 0, 5*time.Second)

	var normal []bleedArmorHit
	for casts := 0; len(normal) < bleedArmorWantHits; casts++ {
		if casts == bleedArmorMaxCasts {
			e2eharness.Preconditionf(t, "only %d non-crit Rake hits on dummy 0x%X in %d casts", len(normal), dummy,
				bleedArmorMaxCasts)
		}
		before := len(rakeHits())
		res := druid.Cast(t, bleedArmorSpellRake, dummy, 5*time.Second)
		if !res.Success {
			e2eharness.Preconditionf(t, "Rake at dummy 0x%X failed: %s", dummy,
				e2eharness.SpellFailReasonName(res.FailReason))
		}
		for deadline := time.Now().Add(time.Second); time.Now().Before(deadline) && len(rakeHits()) == before; {
			time.Sleep(20 * time.Millisecond)
		}
		all := rakeHits()
		if len(all) == before {
			continue // dodged or missed
		}
		h := all[len(all)-1]
		t.Logf("Rake hit: damage=%d absorb=%d resist=%d blocked=%d hitInfo=0x%X", h.damage, h.absorb, h.resist,
			h.blocked, h.hitInfo)
		if h.hitInfo&bleedArmorHitCrit != 0 || h.absorb != 0 || h.resist != 0 || h.blocked != 0 {
			continue
		}
		normal = append(normal, h)
	}

	for _, h := range normal {
		if h.damage < bleedArmorRakeBase {
			e2eharness.ConfirmedBugf(t, 26529, "Rake's initial hit dealt %d, below its %d base damage: armor reduced it",
				h.damage, bleedArmorRakeBase)
		}
	}
	t.Logf("PASS %d non-crit Rake hits on dummy 0x%X all dealt at least %d", len(normal), dummy, bleedArmorRakeBase)
}
