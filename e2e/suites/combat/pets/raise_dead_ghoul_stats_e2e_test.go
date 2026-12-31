//go:build e2e

package pets_test

import (
	"fmt"
	"testing"
	"time"

	_ "github.com/go-sql-driver/mysql"

	"github.com/azerothcore/AzerothGhost/e2e/e2eharness"
	"github.com/azerothcore/azerothcore-wotlk/e2e/internal/meta"
)

// Issue: https://github.com/azerothcore/azerothcore-wotlk/issues/28907
//
// The guardian ghoul from an untalented Raise Dead takes 70% of its owner's strength through Death Knight Pet
// Scaling 01 (54566), fixed at summon. Drive: summon a ghoul, kill it, reset cooldowns, put Horn of Winter on the
// death knight and summon another. Oracle: UNIT_FIELD_STAT0 (strength), sent to the owner, rises on the second
// ghoul by 70% of what the death knight gained. Passes on a fixed core; an unfixed one reports AC#28907 CONFIRMED
// BUG.

const (
	ghoulStatsSpellHornOfWinter = uint32(57623) // rank 2, +155 strength and agility
	ghoulStatsUnitFieldStat0    = uint16(0x0054)
	ghoulStatsInheritPct        = 70
)

func ghoulStatsStrength(bot *e2eharness.ScenarioBot, guid uint64) uint32 {
	if obj := bot.World.GetObject(guid); obj != nil {
		return obj.Value(ghoulStatsUnitFieldStat0)
	}
	return 0
}

func ghoulStatsPoll(timeout time.Duration, done func() bool) bool {
	deadline := time.Now().Add(timeout)
	for time.Now().Before(deadline) {
		if done() {
			return true
		}
		time.Sleep(50 * time.Millisecond)
	}
	return done()
}

// ghoulStatsSummon casts Raise Dead and returns a living ghoul other than skip, with its strength.
func ghoulStatsSummon(t *testing.T, bot *e2eharness.ScenarioBot, skip uint64) (uint64, uint32) {
	t.Helper()
	bot.CastMust(t, e2eharness.SpellRaiseDead, 0, 15*time.Second)
	var ghoul uint64
	var strength uint32
	if !ghoulStatsPoll(10*time.Second, func() bool {
		for _, unit := range bot.UnitsByEntry(40, e2eharness.CreatureRisenGhoul) {
			if unit.GUID == skip {
				continue
			}
			if strength = ghoulStatsStrength(bot, unit.GUID); strength != 0 {
				ghoul = unit.GUID
				return true
			}
		}
		return false
	}) {
		e2eharness.Preconditionf(t, "no new ghoul with a strength value within 10s of Raise Dead")
	}
	return ghoul, strength
}

func TestAC_28907_TempGhoulInheritsStrength(t *testing.T) {
	meta.Begin(t, meta.TestMeta{
		Tags:     []string{"med", "combat", "pets", "issue"},
		Runtime:  "med",
		Issue:    28907,
		Category: "combat/pets",
	})

	dk := e2eharness.NewSolo(t, e2eharness.ScenarioOpts{
		Prefix: "GhStr",
		Race:   e2eharness.RaceHuman,
		Class:  e2eharness.ClassDeathKnight,
		Level:  80,
	})
	dk.TeleportPad(t, e2eharness.PackagePad(t))
	dk.AddItem(t, e2eharness.ItemCorpseDust, 5)
	dk.Learn(t, e2eharness.SpellRaiseDead)
	dk.CombatReady(t)
	t.Cleanup(func() { dk.CleanupOwnedSummons(t) })

	baseOwner := ghoulStatsStrength(dk, dk.GUID)
	if baseOwner == 0 {
		e2eharness.HarnessFailf(t, "no strength value on the death knight 0x%X", dk.GUID)
	}
	first, baseGhoul := ghoulStatsSummon(t, dk, 0)
	t.Logf("first ghoul 0x%X strength %d, death knight strength %d", first, baseGhoul, baseOwner)

	dk.DamageKill(t, []uint64{first}, 100000, 10*time.Second)
	_ = dk.World.SetTarget(dk.GUID)
	dk.GM(t, ".cooldown")
	dk.GM(t, fmt.Sprintf(".aura %d", ghoulStatsSpellHornOfWinter))
	var buffedOwner uint32
	if !ghoulStatsPoll(5*time.Second, func() bool {
		buffedOwner = ghoulStatsStrength(dk, dk.GUID)
		return buffedOwner > baseOwner
	}) {
		e2eharness.Preconditionf(t, "Horn of Winter left the death knight's strength at %d", baseOwner)
	}
	time.Sleep(1500 * time.Millisecond) // Raise Dead's global cooldown

	second, buffedGhoul := ghoulStatsSummon(t, dk, first)
	ownerGain := int(buffedOwner) - int(baseOwner)
	ghoulGain := int(buffedGhoul) - int(baseGhoul)
	want := ownerGain * ghoulStatsInheritPct / 100
	t.Logf("second ghoul 0x%X strength %d, death knight strength %d", second, buffedGhoul, buffedOwner)

	// Each summon truncates its own 70% share, so the difference may be off by one.
	if ghoulGain < want-1 || ghoulGain > want+1 {
		e2eharness.ConfirmedBugf(t, 28907, "ghoul strength rose by %d after the death knight gained %d, want %d (%d%%)",
			ghoulGain, ownerGain, want, ghoulStatsInheritPct)
	}
	t.Logf("PASS ghoul strength rose by %d after the death knight gained %d", ghoulGain, ownerGain)
}
