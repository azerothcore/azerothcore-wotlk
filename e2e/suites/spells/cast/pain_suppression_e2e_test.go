//go:build e2e

package cast_test

import (
	"fmt"
	"testing"
	"time"

	_ "github.com/go-sql-driver/mysql"

	"github.com/azerothcore/AzerothGhost/e2e/e2eharness"
	"github.com/azerothcore/azerothcore-wotlk/e2e/internal/meta"
)

// Issue: https://github.com/azerothcore/azerothcore-wotlk/issues/21975
//
// Glyph of Pain Suppression (63248) lets Pain Suppression (33206) be cast while stunned. Seduction (6358) is a
// stun aura with the charm mechanic, which the usable-while-stunned check rejected, so a glyphed priest still
// got "Can't do that while stunned".
// Oracle: Pain Suppression cast result while seduced: PREVENTED_BY_MECHANIC without the glyph (the client names the
// charm mechanic of Seduction), SMSG_SPELL_GO with it.

const (
	painSuppressionSpell     = uint32(33206)
	painSuppressionGlyph     = uint32(63248)
	painSuppressionSeduction = uint32(6358)

	failPreventedByMechanic = uint8(147) // SPELL_FAILED_PREVENTED_BY_MECHANIC
)

// painSuppressionWhileSeduced seduces the priest, casts Pain Suppression on itself and lifts the Seduction.
func painSuppressionWhileSeduced(t *testing.T, priest *e2eharness.ScenarioBot) e2eharness.SpellCastResult {
	t.Helper()
	priest.ApplyAura(t, painSuppressionSeduction)
	res := priest.Cast(t, painSuppressionSpell, priest.GUID, 5*time.Second)
	priest.GM(t, fmt.Sprintf(".unaura %d", painSuppressionSeduction))
	priest.WaitAuraGone(t, painSuppressionSeduction, 5*time.Second)
	return res
}

func TestAC_21975_GlyphedPainSuppressionWhileSeduced(t *testing.T) {
	meta.Begin(t, meta.TestMeta{
		Tags:     []string{"short", "spells", "cast", "issue"},
		Runtime:  "short",
		Category: "spells/cast",
		Issue:    21975,
	})

	priest := e2eharness.NewSolo(t, e2eharness.ScenarioOpts{
		Prefix: "PainSup",
		Race:   e2eharness.RaceHuman,
		Class:  e2eharness.ClassPriest,
		Level:  80,
	})
	priest.Learn(t, painSuppressionSpell)
	priest.GM(t, ".cheat cooldown on")
	_ = priest.World.SetTarget(priest.GUID)
	priest.FlushWorld(t)

	t.Run("WithoutGlyphPrevented", func(t *testing.T) {
		res := painSuppressionWhileSeduced(t, priest)
		reason := e2eharness.SpellFailReasonName(res.FailReason)
		t.Logf("Pain Suppression %d while seduced, no glyph: success=%v reason=%s",
			painSuppressionSpell, res.Success, reason)
		if res.Success || res.FailReason != failPreventedByMechanic {
			e2eharness.Assertf(t, "unglyphed Pain Suppression while seduced: success=%v reason=%s, want %s",
				res.Success, reason, e2eharness.SpellFailReasonName(failPreventedByMechanic))
		}
		t.Logf("PASS Seduction blocks Pain Suppression without the glyph")
	})

	t.Run("WithGlyphCasts", func(t *testing.T) {
		// The glyph aura is hidden from the client, so the harness can't wait for it; the subtest above shows the
		// cast fails without it.
		priest.GM(t, fmt.Sprintf(".aura %d", painSuppressionGlyph))
		priest.FlushWorld(t)
		res := painSuppressionWhileSeduced(t, priest)
		reason := e2eharness.SpellFailReasonName(res.FailReason)
		t.Logf("Pain Suppression %d while seduced, glyph %d: success=%v reason=%s",
			painSuppressionSpell, painSuppressionGlyph, res.Success, reason)
		if !res.Success {
			e2eharness.ConfirmedBugf(t, 21975, "glyphed Pain Suppression failed while seduced: %s", reason)
		}
		t.Logf("PASS glyphed Pain Suppression is cast while seduced")
	})
}
