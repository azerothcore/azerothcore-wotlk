//go:build e2e

package aura_test

import (
	"testing"
	"time"

	_ "github.com/go-sql-driver/mysql"

	"github.com/azerothcore/AzerothGhost/e2e/e2eharness"
	"github.com/azerothcore/azerothcore-wotlk/e2e/internal/meta"
)

// Beast Lore (1462) has SpellLevel 24 and SPELL_ATTR2_ALLOW_LOW_LEVEL_BUFF. Aura scaling ignored
// the attribute and dropped every target below level 14, failing the cast with "too low level".
//
// Drive: a level 80 hunter casts Beast Lore on a level 1 Diseased Young Wolf.
// Oracle: the cast succeeds and the Beast Lore aura lands on the wolf.
// Expected: passes on a fixed core; on an unfixed one the cast fails and the test reports
// AC#5788 CONFIRMED BUG.
//
// Issue: https://github.com/azerothcore/azerothcore-wotlk/issues/5788

const (
	blSpellBeastLore = uint32(1462)
	blNpcLevel1Beast = uint32(299)
	// SPELL_FAILED_LOWLEVEL, which the harness has no name for.
	blSpellFailedLowLevel = uint8(48)
)

func TestAC_5788_BeastLoreOnLowLevelBeast(t *testing.T) {
	meta.Begin(t, meta.TestMeta{
		Tags:     []string{"short", "spells", "issue"},
		Runtime:  "short",
		Issue:    5788,
		Category: "spells/aura",
	})

	hunter := e2eharness.NewSolo(t, e2eharness.ScenarioOpts{
		Prefix:        "BstLore",
		Race:          e2eharness.RaceDwarf,
		Class:         e2eharness.ClassHunter,
		Level:         80,
		LearnAllClass: true,
	})
	hunter.TeleportPad(t, e2eharness.PackagePad(t))

	wolf := hunter.Spawn(t, blNpcLevel1Beast, 15*time.Second)
	if wolf == 0 {
		e2eharness.Preconditionf(t, "failed to spawn beast %d", blNpcLevel1Beast)
	}

	res := hunter.Cast(t, blSpellBeastLore, wolf, 10*time.Second)
	if !res.Success && res.FailReason == blSpellFailedLowLevel {
		e2eharness.ConfirmedBugf(t, 5788, "Beast Lore %d on level 1 beast 0x%X failed: target too low level",
			blSpellBeastLore, wolf)
	}
	if !res.Success {
		e2eharness.Assertf(t, "Beast Lore %d on level 1 beast 0x%X failed: %s",
			blSpellBeastLore, wolf, e2eharness.SpellFailReasonName(res.FailReason))
	}
	hunter.WaitUnitAura(t, wolf, blSpellBeastLore, 5*time.Second)
	t.Logf("PASS Beast Lore %d applied to level 1 beast 0x%X", blSpellBeastLore, wolf)
}
