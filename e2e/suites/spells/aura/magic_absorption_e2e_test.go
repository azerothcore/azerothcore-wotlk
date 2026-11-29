//go:build e2e

package aura_test

import (
	"testing"
	"time"

	_ "github.com/go-sql-driver/mysql"

	"github.com/azerothcore/AzerothGhost/e2e/e2eharness"
	"github.com/azerothcore/azerothcore-wotlk/e2e/internal/meta"
)

// PR: https://github.com/azerothcore/azerothcore-wotlk/pull/28608
// Issue: https://github.com/chromiecraft/chromiecraft/issues/10103
//
// Magic Absorption rank 2 (29444) raises the fire, nature, frost, shadow and arcane resistances by 1 per level.
// The amount was only computed when the passive was applied, so a level up kept the old value until relog.
//
// Drive: a level 70 mage learns the talent, then `.levelup 1` (Player::GiveLevel, as an XP level up).
// Oracle: UNIT_FIELD_RESISTANCES for each of those schools reads 70 before and 71 after, without a relog.

const (
	magicAbsorptionSpellRank2 = uint32(29444)
	// UNIT_FIELD_RESISTANCES (OBJECT_END + 0x5D), indexed by spell school.
	magicAbsorptionFieldResistances = uint16(0x0063)
)

var magicAbsorptionSchools = []struct {
	name   string
	school uint16
}{
	{"fire", 2},
	{"nature", 3},
	{"frost", 4},
	{"shadow", 5},
	{"arcane", 6},
}

func magicAbsorptionResistances(t *testing.T, bot *e2eharness.ScenarioBot) []uint32 {
	t.Helper()
	self := bot.World.GetObject(bot.GUID)
	if self == nil {
		e2eharness.HarnessFailf(t, "player 0x%X missing from its own object cache", bot.GUID)
	}
	values := make([]uint32, len(magicAbsorptionSchools))
	for i, s := range magicAbsorptionSchools {
		values[i] = self.Value(magicAbsorptionFieldResistances + s.school)
	}
	return values
}

// magicAbsorptionWaitResistances waits until every magic school reads want and returns the last values seen.
func magicAbsorptionWaitResistances(t *testing.T, bot *e2eharness.ScenarioBot, want uint32,
	timeout time.Duration) ([]uint32, bool) {
	t.Helper()
	var values []uint32
	for deadline := time.Now().Add(timeout); time.Now().Before(deadline); {
		values = magicAbsorptionResistances(t, bot)
		all := true
		for _, v := range values {
			all = all && v == want
		}
		if all {
			return values, true
		}
		time.Sleep(50 * time.Millisecond)
	}
	return values, false
}

func TestSpells_MagicAbsorptionScalesOnLevelUp(t *testing.T) {
	meta.Begin(t, meta.TestMeta{
		Tags:     []string{"short", "spells", "aura", "issue"},
		Runtime:  "short",
		Category: "spells/aura",
	})

	mage := e2eharness.NewSolo(t, e2eharness.ScenarioOpts{
		Prefix: "MagAbs",
		Race:   e2eharness.RaceHuman,
		Class:  e2eharness.ClassMage,
		Level:  70,
	})
	if lvl := mage.World.PlayerLevel(); lvl != 70 {
		e2eharness.Preconditionf(t, "mage is level %d, want 70", lvl)
	}
	mage.Learn(t, magicAbsorptionSpellRank2)
	if values, ok := magicAbsorptionWaitResistances(t, mage, 70, 10*time.Second); !ok {
		e2eharness.Preconditionf(t, "resistances %v at level 70 after learning Magic Absorption, want 70", values)
	}

	_ = mage.World.SetTarget(mage.GUID)
	mage.FlushWorld(t)
	mage.GM(t, ".levelup 1")
	for deadline := time.Now().Add(10 * time.Second); mage.World.PlayerLevel() != 71; {
		if time.Now().After(deadline) {
			e2eharness.Preconditionf(t, "mage still level %d 10s after .levelup 1", mage.World.PlayerLevel())
		}
		time.Sleep(50 * time.Millisecond)
	}

	values, ok := magicAbsorptionWaitResistances(t, mage, 71, 5*time.Second)
	for i, s := range magicAbsorptionSchools {
		t.Logf("level 71 %s resistance: %d", s.name, values[i])
	}
	if !ok {
		e2eharness.Assertf(t, "resistances %v after leveling to 71 without a relog, want 71 in every magic school",
			values)
	}
	t.Logf("PASS Magic Absorption resistances follow the new level without a relog")
}
