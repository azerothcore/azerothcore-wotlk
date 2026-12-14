//go:build e2e

package aura_test

import (
	"fmt"
	"testing"
	"time"

	_ "github.com/go-sql-driver/mysql"

	"github.com/azerothcore/AzerothGhost/e2e/e2eharness"
	"github.com/azerothcore/azerothcore-wotlk/e2e/internal/meta"
)

// Tricks of the Trade (57934) procs from melee and ranged damage class spells. Sap deals no
// damage but has the melee damage class, so it consumed the buff and started the redirect.
//
// Drive: a level 80 rogue in a party with a warrior casts Tricks of the Trade on the warrior,
// stealths and Saps an Unkillable Test Dummy, then hits it with Sinister Strike.
// Oracle: Tricks of the Trade stays on the rogue after Sap lands with no 59628 timer; Sinister
// Strike then consumes it, puts 59628 on the rogue and 57933 on the warrior.
// Expected: passes on a fixed core; on an unfixed one Sap consumes Tricks of the Trade and the
// test fails with AC#26432 CONFIRMED BUG.
//
// Issue: https://github.com/azerothcore/azerothcore-wotlk/issues/26432

const (
	totSpellTricks         = uint32(57934)
	totSpellTricksDmgBoost = uint32(57933)
	totSpellTricksTimer    = uint32(59628)
	totSpellStealth        = uint32(1784)
	totSpellSap            = uint32(51724)
	totSpellSinisterStrike = uint32(48638)
	// Unkillable Test Dummy 80 Warrior: humanoid, passive, no immunities, so it can be Sapped.
	totNpcSapTarget   = uint32(32171)
	totTricksKeptFor  = 1 * time.Second
	totAttackAttempts = 3
)

func TestAC_26432_SapKeepsTricksOfTheTrade(t *testing.T) {
	meta.Begin(t, meta.TestMeta{
		Tags:     []string{"short", "spells", "issue"},
		Runtime:  "short",
		Issue:    26432,
		Category: "spells/aura",
	})

	bots := e2eharness.NewScenario(t, e2eharness.ScenarioOpts{
		Prefix: "Tricks",
		Bots: []e2eharness.BotSpec{
			{Role: "rogue", Race: e2eharness.RaceHuman, Class: e2eharness.ClassRogue, Level: 80, LearnAllClass: true},
			{Role: "mate", Race: e2eharness.RaceHuman, Class: e2eharness.ClassWarrior, Level: 80},
		},
	})
	rogue := e2eharness.ByRole(t, bots, "rogue")
	mate := e2eharness.ByRole(t, bots, "mate")
	e2eharness.FormPartyAtPad(t, e2eharness.PackagePad(t), rogue, mate)

	// A character raised to 80 by GM keeps weapon skill 1, and the deficit makes most attacks miss.
	_ = rogue.World.SetTarget(rogue.GUID)
	rogue.FlushWorld(t)
	rogue.GM(t, ".maxskill")

	// The dummy takes the rogue's orientation; facing east and stepping 2 yards west puts the
	// rogue behind it, where Sap and Sinister Strike cannot be parried.
	x, y, z, mapID := rogue.Pos()
	e2eharness.MustGMTeleport(t, rogue.World, fmt.Sprintf(".go xyz %.2f %.2f %.2f %d 0", x, y, z, mapID))
	dummy := rogue.Spawn(t, totNpcSapTarget, 15*time.Second)
	if dummy == 0 {
		e2eharness.Preconditionf(t, "failed to spawn dummy %d", totNpcSapTarget)
	}
	e2eharness.MustGMTeleport(t, rogue.World, fmt.Sprintf(".go xyz %.2f %.2f", x-2, y))

	rogue.CombatReadyFull(t)
	// Spells reject a game master target with BAD_TARGETS.
	mate.CombatReady(t)

	rogue.CastMust(t, totSpellTricks, mate.GUID, 10*time.Second)
	if !waitForSelfAura(rogue, totSpellTricks, 5*time.Second) {
		e2eharness.Preconditionf(t, "Tricks of the Trade %d never applied to the rogue (auras=%v)",
			totSpellTricks, rogue.World.SelfAuras())
	}

	rogue.Face(t, dummy)
	sapped := false
	for attempt := 1; attempt <= totAttackAttempts && !sapped; attempt++ {
		// A missed Sap puts the dummy in combat and may break Stealth; reset both.
		rogue.GM(t, ".combatstop")
		rogue.GM(t, ".cooldown")
		rogue.FlushWorld(t)
		if !rogue.HasAura(totSpellStealth) {
			castPastGCD(t, rogue, totSpellStealth, 0)
			if !waitForSelfAura(rogue, totSpellStealth, 5*time.Second) {
				e2eharness.Preconditionf(t, "Stealth %d never applied (auras=%v)", totSpellStealth,
					rogue.World.SelfAuras())
			}
		}
		castPastGCD(t, rogue, totSpellSap, dummy)
		sapped = waitForUnitAura(rogue, dummy, totSpellSap, 3*time.Second)
		t.Logf("Sap attempt %d: landed=%v", attempt, sapped)
	}
	if !sapped {
		e2eharness.Preconditionf(t, "Sap %d never landed on dummy 0x%X", totSpellSap, dummy)
	}

	rogue.AssertAuraRemains(t, totSpellTricks, totTricksKeptFor, 26432)
	if rogue.HasAura(totSpellTricksTimer) {
		e2eharness.ConfirmedBugf(t, 26432, "Sap started the Tricks of the Trade redirect (%d on the rogue)",
			totSpellTricksTimer)
	}
	t.Logf("Tricks of the Trade %d kept after Sap on dummy 0x%X", totSpellTricks, dummy)

	for attempt := 1; attempt <= totAttackAttempts && !rogue.HasAura(totSpellTricksTimer); attempt++ {
		castPastGCD(t, rogue, totSpellSinisterStrike, dummy)
		waitForSelfAura(rogue, totSpellTricksTimer, 3*time.Second)
		t.Logf("Sinister Strike attempt %d: timer=%v", attempt, rogue.HasAura(totSpellTricksTimer))
	}
	if !rogue.HasAura(totSpellTricksTimer) {
		e2eharness.Assertf(t, "Sinister Strike on dummy 0x%X never triggered Tricks of the Trade (auras=%v)",
			dummy, rogue.World.SelfAuras())
	}
	if !rogue.TryWaitAuraGone(t, totSpellTricks, 3*time.Second) {
		e2eharness.Assertf(t, "Tricks of the Trade %d still on the rogue after it triggered", totSpellTricks)
	}
	if !waitForSelfAura(mate, totSpellTricksDmgBoost, 3*time.Second) {
		e2eharness.Assertf(t, "the party mate never got the damage buff %d (auras=%v)",
			totSpellTricksDmgBoost, mate.World.SelfAuras())
	}
	t.Logf("PASS Sap kept Tricks of the Trade; Sinister Strike consumed it and buffed the mate")
}

// castPastGCD retries a cast refused with NOT_READY while the previous cast's global cooldown runs.
func castPastGCD(t *testing.T, bot *e2eharness.ScenarioBot, spellID uint32, target uint64) {
	t.Helper()
	if res, ok := bot.CastRetries(t, spellID, target, 8, 10*time.Second); !ok {
		e2eharness.Preconditionf(t, "spell %d on 0x%X failed: %s", spellID, target,
			e2eharness.SpellFailReasonName(res.FailReason))
	}
}

// waitForUnitAura is a soft UnitHasAura poll, so a missed Sap can be retried.
func waitForUnitAura(bot *e2eharness.ScenarioBot, guid uint64, spellID uint32, timeout time.Duration) bool {
	deadline := time.Now().Add(timeout)
	for time.Now().Before(deadline) {
		if bot.UnitHasAura(guid, spellID) {
			return true
		}
		time.Sleep(50 * time.Millisecond)
	}
	return false
}
