//go:build e2e

package cast_test

import (
	"testing"
	"time"

	_ "github.com/go-sql-driver/mysql"

	"github.com/azerothcore/AzerothGhost/e2e/e2eharness"
	"github.com/azerothcore/azerothcore-wotlk/e2e/internal/meta"
)

// Issue: https://github.com/azerothcore/azerothcore-wotlk/issues/20340
//
// Clicking Flight Form in Cat Form makes the client cancel Cat Form, then send the cast. Losing Cat Form drops
// Prowl and Feral Instinct, and the stealth removal made nearby creatures aggro inside that cancel, so the
// Flight Form cast arrived in combat and failed with AFFECTING_COMBAT, leaving the druid in caster form.
// Drive: a prowling druid with Feral Instinct stands out of a hostile dummy's stealth detection but inside its
// aggro radius, then sends CMSG_CANCEL_AURA for Cat Form and the Flight Form cast back to back.
// Oracle: the Flight Form cast succeeds and its aura lands; the dummy still aggroes the druid afterwards.

const (
	prowlFlightCatForm       = uint32(768)
	prowlFlightProwl         = uint32(5215)
	prowlFlightFlightForm    = uint32(33943)
	prowlFlightColdWeather   = uint32(54197) // Cold Weather Flying, needed to fly in Northrend
	prowlFlightFeralInstinct = uint32(16949) // rank 3; its stealth level aura also drops with Cat Form
	prowlFlightHostileDummy  = uint32(30888) // QA Test Dummy 80 Hostile Low Damage, aggressive, aggro radius 20yd
	// Outside a level 80 creature's detection of a level 80 Prowl, inside its 20yd aggro radius.
	prowlFlightDistance = float32(12)
)

func TestAC_20340_ProwlToFlightFormNearEnemies(t *testing.T) {
	meta.Begin(t, meta.TestMeta{
		Tags:     []string{"short", "spells", "cast", "issue"},
		Runtime:  "short",
		Category: "spells/cast",
		Issue:    20340,
	})

	druid := e2eharness.NewSolo(t, e2eharness.ScenarioOpts{
		Prefix:        "PrwFly",
		Race:          e2eharness.RaceNightElf,
		Class:         e2eharness.ClassDruid,
		Level:         80,
		LearnAllClass: true,
	})
	for _, s := range []uint32{prowlFlightFlightForm, prowlFlightColdWeather, prowlFlightFeralInstinct} {
		druid.Learn(t, s)
	}
	if !druid.World.KnowsSpell(prowlFlightFeralInstinct) {
		e2eharness.Preconditionf(t, "druid does not know Feral Instinct %d", prowlFlightFeralInstinct)
	}
	druid.GM(t, ".cheat cooldown on")

	// Still in GM mode, so the dummy can't aggro while the druid steps away from it.
	druid.TeleNamed(t, "BoreanTundra")
	x, y, z, mapID := druid.Pos()
	druid.Spawn(t, prowlFlightHostileDummy, 15*time.Second)
	druid.Teleport(t, x+prowlFlightDistance, y, z, mapID)
	dummy := druid.WaitUnit(t, prowlFlightHostileDummy, 15*time.Second)
	t.Logf("dummy 0x%X spawned at (%.1f, %.1f, %.1f), druid %.0fyd east", dummy, x, y, z, prowlFlightDistance)

	// Flight Form must work here out of combat, or a failure below says nothing about the stealth break.
	if res := druid.Cast(t, prowlFlightFlightForm, 0, 5*time.Second); !res.Success {
		e2eharness.Preconditionf(t, "Flight Form out of combat failed: %s",
			e2eharness.SpellFailReasonName(res.FailReason))
	}
	druid.CancelAura(t, prowlFlightFlightForm)
	druid.WaitAuraGone(t, prowlFlightFlightForm, 5*time.Second)

	druid.CastMust(t, prowlFlightCatForm, 0, 5*time.Second)
	druid.CastMust(t, prowlFlightProwl, 0, 5*time.Second)
	druid.CombatReady(t)
	druid.FlushWorld(t)

	// Long enough for several AI relocation passes: the dummy must not see the prowling druid.
	time.Sleep(2 * time.Second)
	if druid.UnitInCombat(druid.GUID) || druid.UnitInCombat(dummy) {
		e2eharness.Preconditionf(t, "dummy 0x%X detected the prowling druid %.0fyd away", dummy, prowlFlightDistance)
	}
	if !druid.HasAura(prowlFlightProwl) {
		e2eharness.Preconditionf(t, "druid lost Prowl %d before the shift", prowlFlightProwl)
	}

	druid.CancelAura(t, prowlFlightCatForm)
	res := druid.Cast(t, prowlFlightFlightForm, 0, 5*time.Second)
	reason := e2eharness.SpellFailReasonName(res.FailReason)
	t.Logf("Flight Form %d right after cancelling Cat Form: success=%v reason=%s", prowlFlightFlightForm,
		res.Success, reason)

	// The dummy must still notice the druid, or the shift was never contested.
	inCombat := func() bool { return druid.UnitInCombat(druid.GUID) }
	for deadline := time.Now().Add(3 * time.Second); !inCombat() && time.Now().Before(deadline); {
		time.Sleep(20 * time.Millisecond)
	}
	if !inCombat() {
		e2eharness.Preconditionf(t, "dummy 0x%X never aggroed the druid after Prowl dropped", dummy)
	}

	if !res.Success {
		if reason == "AFFECTING_COMBAT" {
			e2eharness.ConfirmedBugf(t, 20340, "Flight Form failed with %s: the dummy aggroed on the stealth break, "+
				"before the cast", reason)
		}
		e2eharness.Assertf(t, "Flight Form failed with %s", reason)
	}
	for deadline := time.Now().Add(2 * time.Second); !druid.HasAura(prowlFlightFlightForm) && time.Now().Before(deadline); {
		time.Sleep(20 * time.Millisecond)
	}
	if !druid.HasAura(prowlFlightFlightForm) {
		e2eharness.Assertf(t, "Flight Form %d cast succeeded but its aura is missing", prowlFlightFlightForm)
	}
	t.Logf("PASS druid 0x%X shifted from Prowl into Flight Form next to the dummy 0x%X and entered combat after",
		druid.GUID, dummy)
}
