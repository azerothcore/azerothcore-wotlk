//go:build e2e

package cast_test

import (
	"testing"
	"time"

	_ "github.com/go-sql-driver/mysql"

	"github.com/azerothcore/AzerothGhost/e2e/e2eharness"
	"github.com/azerothcore/azerothcore-wotlk/e2e/internal/meta"
)

// Issue: https://github.com/azerothcore/azerothcore-wotlk/issues/27695
//
// A powershift (`/use !Cat Form` in Cat Form) makes the client send CMSG_CANCEL_AURA for the form, then the recast,
// as soon as its own GCD runs out; the client times that GCD from its own send and never resyncs it. The recast
// reaches the server just before the server's GCD ends, so it goes to the spell queue. If the queued cast starts its
// GCD at the update that picks it up instead of where the old GCD ended, the server falls a little further behind the
// client on every shift, until a recast lands outside SpellQueue.Window and fails NOT_READY after the cancel already
// removed the form.
// Drive: a druid in Cat Form sends cancel + recast every 1500ms (its unhasted GCD), on a fixed schedule from its own
// first send, the way the client does.
// Oracle: every recast succeeds (SMSG_SPELL_GO). The send-to-SPELL_GO delay of each shift is logged: it must stay
// bounded, and grows by a fraction of an update per shift on an unfixed core.

const (
	powershiftCatForm = uint32(768)
	powershiftGCD     = 1500 * time.Millisecond
	// Unfixed, the drift grows by about half a map update per shift (5ms at the stock MapUpdateInterval of 10ms),
	// so it would cross the 400ms queue window after about 80 shifts.
	powershiftShifts = 120
)

func TestAC_27695_PowershiftNeverDropsForm(t *testing.T) {
	meta.Begin(t, meta.TestMeta{
		Tags:     []string{"med", "spells", "cast", "issue"},
		Runtime:  "med",
		Category: "spells/cast",
		Issue:    27695,
	})

	druid := e2eharness.NewSolo(t, e2eharness.ScenarioOpts{
		Prefix:        "PwrShf",
		Race:          e2eharness.RaceNightElf,
		Class:         e2eharness.ClassDruid,
		Level:         80,
		LearnAllClass: true,
	})
	druid.TeleNamed(t, "Moonglade")
	// Cat Form costs 35% of base mana; without this the druid runs dry after a few shifts.
	druid.GM(t, ".cheat power on")
	druid.FlushWorld(t)

	druid.ArmSpellWaiter()
	start := time.Now()
	if err := druid.World.CastSpell(powershiftCatForm, 0); err != nil {
		e2eharness.HarnessFailf(t, "send Cat Form: %v", err)
	}
	if res, err := druid.WaitSpellID(powershiftCatForm, 2*time.Second); err != nil || !res.Success {
		e2eharness.Preconditionf(t, "first Cat Form failed: err=%v reason=%s", err,
			e2eharness.SpellFailReasonName(res.FailReason))
	}

	var maxDelay time.Duration
	for i := 1; i <= powershiftShifts; i++ {
		time.Sleep(time.Until(start.Add(time.Duration(i) * powershiftGCD)))

		druid.ArmSpellWaiter()
		sent := time.Now()
		if err := druid.World.CancelAura(powershiftCatForm); err != nil {
			e2eharness.HarnessFailf(t, "shift %d: send cancel: %v", i, err)
		}
		if err := druid.World.CastSpell(powershiftCatForm, 0); err != nil {
			e2eharness.HarnessFailf(t, "shift %d: send Cat Form: %v", i, err)
		}
		res, err := druid.WaitSpellID(powershiftCatForm, time.Second)
		delay := time.Since(sent)
		if err != nil {
			e2eharness.HarnessFailf(t, "shift %d: no cast result for Cat Form within 1s", i)
		}
		if delay > maxDelay {
			maxDelay = delay
		}
		if i%10 == 0 {
			t.Logf("shift %d: send-to-result %v (max so far %v)", i, delay.Round(time.Millisecond),
				maxDelay.Round(time.Millisecond))
		}
		if !res.Success {
			reason := e2eharness.SpellFailReasonName(res.FailReason)
			if reason == "NOT_READY" {
				e2eharness.ConfirmedBugf(t, 27695, "shift %d: recast failed NOT_READY after the cancel, druid "+
					"dropped out of Cat Form (send-to-result %v, max %v)", i, delay.Round(time.Millisecond),
					maxDelay.Round(time.Millisecond))
			}
			e2eharness.Assertf(t, "shift %d: recast failed with %s", i, reason)
		}
	}

	// The aura update can trail the last SMSG_SPELL_GO.
	for deadline := time.Now().Add(2 * time.Second); !druid.HasAura(powershiftCatForm) && time.Now().Before(deadline); {
		time.Sleep(20 * time.Millisecond)
	}
	if !druid.HasAura(powershiftCatForm) {
		e2eharness.Assertf(t, "druid not in Cat Form after %d shifts", powershiftShifts)
	}
	t.Logf("PASS druid 0x%X powershifted %d times on a %v client GCD without a failure; max send-to-result %v",
		druid.GUID, powershiftShifts, powershiftGCD, maxDelay.Round(time.Millisecond))
}
