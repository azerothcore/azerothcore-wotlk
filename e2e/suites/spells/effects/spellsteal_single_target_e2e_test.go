//go:build e2e

package effects_test

import (
	"testing"
	"time"

	_ "github.com/go-sql-driver/mysql"

	"github.com/azerothcore/AzerothGhost/e2e/e2eharness"
	"github.com/azerothcore/azerothcore-wotlk/e2e/internal/meta"
)

const (
	spellEarthShieldR5 uint32 = 49284
	spellSpellsteal    uint32 = 30449
	// Precision rank 5: +5% spell hit. Between two level 80 players a spell misses 4% of the time.
	spellPrecisionR5 uint32 = 13845
)

// Issue: https://github.com/azerothcore/azerothcore-wotlk/issues/28038
//
// A Spellsteal that makes no copy must leave the victim's single-target aura registered to
// its caster. The mage already holds another shaman's Earth Shield with more than the
// stolen copy's 2 minutes left, so stealing shaman A's Earth Shield from X only takes a
// charge. When A then shields Y, X's shield must go: one Earth Shield per caster.
func TestAC_28038_SpellstealWithoutCopyKeepsSingleTarget(t *testing.T) {
	meta.Begin(t, meta.TestMeta{
		Tags:     []string{"short", "spells", "issue", "multi_bot"},
		Runtime:  "short",
		Issue:    28038,
		Category: "spells/effects",
	})

	bots := e2eharness.NewScenario(t, e2eharness.ScenarioOpts{
		Prefix: "Stl2803",
		Bots: []e2eharness.BotSpec{
			{Role: "mage", Race: e2eharness.RaceHuman, Class: e2eharness.ClassMage, Level: 80},
			{Role: "mageShaman", Race: e2eharness.RaceDraenei, Class: e2eharness.ClassShaman, Level: 80},
			{Role: "shaman", Race: e2eharness.RaceOrc, Class: e2eharness.ClassShaman, Level: 80},
			{Role: "first", Race: e2eharness.RaceOrc, Class: e2eharness.ClassWarrior, Level: 80},
			{Role: "second", Race: e2eharness.RaceOrc, Class: e2eharness.ClassWarrior, Level: 80},
		},
	})
	mage := e2eharness.ByRole(t, bots, "mage")
	mageShaman := e2eharness.ByRole(t, bots, "mageShaman")
	shaman := e2eharness.ByRole(t, bots, "shaman")
	first := e2eharness.ByRole(t, bots, "first")
	second := e2eharness.ByRole(t, bots, "second")
	t.Cleanup(func() { logOutOfWorld(t, bots) })

	pad := e2eharness.PackagePad(t)
	shaman.TeleportPad(t, pad)
	first.Teleport(t, pad.X+3, pad.Y, pad.Z, pad.Map)
	second.Teleport(t, pad.X-3, pad.Y, pad.Z, pad.Map)
	mage.Teleport(t, pad.X+15, pad.Y, pad.Z, pad.Map)
	mageShaman.Teleport(t, pad.X+15, pad.Y+3, pad.Z, pad.Map)

	mage.Learn(t, spellSpellsteal)
	mage.Learn(t, spellPrecisionR5)
	mageShaman.Learn(t, spellEarthShieldR5)
	shaman.Learn(t, spellEarthShieldR5)
	for _, b := range bots {
		b.CombatReady(t)
	}
	mage.CheatPower(t)
	mageShaman.CheatPower(t)
	shaman.CheatPower(t)
	shaman.GM(t, ".cheat cooldown on")
	shaman.FlushWorld(t)

	mageShaman.CastMust(t, spellEarthShieldR5, mage.GUID, 10*time.Second)
	e2eharness.WaitAura(t, mage.World, spellEarthShieldR5, 5*time.Second)
	shaman.CastMust(t, spellEarthShieldR5, first.GUID, 10*time.Second)
	e2eharness.WaitAura(t, first.World, spellEarthShieldR5, 5*time.Second)
	charges := first.AuraStacks(spellEarthShieldR5)

	e2eharness.EnableHostilePvP(t, mage, first)
	mage.WaitUnitGUID(t, first.GUID, 10*time.Second)
	if err := mage.World.SetTarget(first.GUID); err != nil {
		e2eharness.Preconditionf(t, "SetTarget 0x%X: %v", first.GUID, err)
	}
	mage.Face(t, first.GUID)
	mage.CastMust(t, spellSpellsteal, first.GUID, 10*time.Second)
	waitAuraCharges(t, first, spellEarthShieldR5, charges-1)
	if !mage.HasAura(spellEarthShieldR5) {
		e2eharness.Preconditionf(t, "mage lost the other shaman's Earth Shield to the steal")
	}

	shaman.CastMust(t, spellEarthShieldR5, second.GUID, 10*time.Second)
	e2eharness.WaitAura(t, second.World, spellEarthShieldR5, 5*time.Second)
	if !first.TryWaitAuraGone(t, spellEarthShieldR5, 5*time.Second) {
		e2eharness.ConfirmedBugf(t, 28038,
			"shaman 0x%X has Earth Shield on both 0x%X and 0x%X after a Spellsteal that made no copy",
			shaman.GUID, first.GUID, second.GUID)
	}

	t.Logf("PASS AC#28038 recasting Earth Shield moved it off the target the mage stole a charge from")
}

// waitAuraCharges waits until bot's own spellID aura shows want charges, so a stolen charge
// is told apart from a resisted or missed Spellsteal.
func waitAuraCharges(t *testing.T, bot *e2eharness.ScenarioBot, spellID uint32, want int) {
	t.Helper()
	deadline := time.Now().Add(5 * time.Second)
	for time.Now().Before(deadline) {
		if bot.AuraStacks(spellID) == want {
			return
		}
		time.Sleep(40 * time.Millisecond)
	}
	e2eharness.Preconditionf(t, "%s spell %d charges=%d, want %d after Spellsteal",
		bot.Name, spellID, bot.AuraStacks(spellID), want)
}
