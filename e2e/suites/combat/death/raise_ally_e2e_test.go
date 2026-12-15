//go:build e2e

package death_test

import (
	"testing"
	"time"

	_ "github.com/go-sql-driver/mysql"

	"github.com/azerothcore/AzerothGhost/e2e/e2eharness"
	"github.com/azerothcore/azerothcore-wotlk/e2e/internal/meta"
)

const (
	spellRaiseAlly     = 61999
	spellRaiseAllyAura = 46619
	npcRisenAlly       = 30230
)

// Issue: https://github.com/azerothcore/azerothcore-wotlk/issues/2605
// A dead player raised as a Risen Ally who releases spirit loses the Raise Ally aura, and the
// ghoul they controlled despawns. Green on a fixed core; AC#2605 CONFIRMED BUG on an unfixed one.
func TestAC_2605_RaiseAllyReleaseSpiritRemovesGhoul(t *testing.T) {
	meta.Begin(t, meta.TestMeta{
		Tags:     []string{"short", "combat", "serial", "issue"},
		Runtime:  "short",
		Category: "combat/death",
		Issue:    2605,
	})

	bots := e2eharness.NewScenario(t, e2eharness.ScenarioOpts{
		Prefix: "RAlly",
		Bots: []e2eharness.BotSpec{
			{Role: "dk", Race: e2eharness.RaceHuman, Class: e2eharness.ClassDeathKnight, Level: 80, LearnAllClass: true},
			{Role: "ally", Race: e2eharness.RaceHuman, Class: e2eharness.ClassWarrior, Level: 80},
		},
	})
	dk := e2eharness.ByRole(t, bots, "dk")
	ally := e2eharness.ByRole(t, bots, "ally")

	e2eharness.FormPartyAtPad(t, e2eharness.PackagePad(t), dk, ally)
	dk.Learn(t, spellRaiseAlly)

	ally.DieMust(t, 20*time.Second)
	dk.CastMust(t, spellRaiseAlly, ally.GUID, 15*time.Second)

	e2eharness.WaitAura(t, ally.World, spellRaiseAllyAura, 10*time.Second)
	ghoul := dk.WaitUnit(t, npcRisenAlly, 10*time.Second)
	t.Logf("ally 0x%X raised, ghoul 0x%X", ally.GUID, ghoul)

	ally.ReleaseSpirit(t)

	if !ally.TryWaitAuraGone(t, spellRaiseAllyAura, 5*time.Second) {
		e2eharness.ConfirmedBugf(t, 2605, "Raise Ally aura %d still on ally after release (auras=%v)",
			spellRaiseAllyAura, ally.World.SelfAuras())
	}

	ghoulGone := false
	deadline := time.Now().Add(5 * time.Second)
	for !ghoulGone && time.Now().Before(deadline) {
		ghoulGone = true
		for _, u := range dk.UnitsByEntry(200, npcRisenAlly) {
			if u.GUID == ghoul {
				ghoulGone = false
				break
			}
		}
		if !ghoulGone {
			time.Sleep(40 * time.Millisecond)
		}
	}
	if !ghoulGone {
		e2eharness.ConfirmedBugf(t, 2605, "Risen Ally 0x%X still in the world after its controller released spirit", ghoul)
	}

	t.Logf("PASS release spirit removed Raise Ally aura %d and despawned ghoul 0x%X", spellRaiseAllyAura, ghoul)
}
