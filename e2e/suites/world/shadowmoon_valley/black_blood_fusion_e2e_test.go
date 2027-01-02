//go:build e2e

package shadowmoon_valley_test

import (
	"fmt"
	"math"
	"testing"
	"time"

	_ "github.com/go-sql-driver/mysql"

	"github.com/azerothcore/AzerothGhost/e2e/e2eharness"
	"github.com/azerothcore/azerothcore-wotlk/e2e/internal/meta"
)

const (
	npcBlackBlood  uint32 = 23286
	npcBloodTerror uint32 = 23290
)

// moveToLevelSpotNear puts the bot on the ground dist yards from the pad, trying eight directions
// for one within 2 yards of the pad's height: the two Black Bloods must stand on the same floor.
func moveToLevelSpotNear(t *testing.T, bot *e2eharness.ScenarioBot, pad e2eharness.Position3, dist float64) {
	t.Helper()
	for i := 0; i < 8; i++ {
		angle := float64(i) * math.Pi / 4
		x := pad.X + float32(dist*math.Cos(angle))
		y := pad.Y + float32(dist*math.Sin(angle))
		// Without a z, `.go xyz` puts the player on the ground at x, y.
		e2eharness.MustGMTeleport(t, bot.World, fmt.Sprintf(".go xyz %.2f %.2f", x, y))
		if _, _, z, _ := bot.Pos(); math.Abs(float64(z-pad.Z)) <= 2 {
			return
		}
	}
	e2eharness.Preconditionf(t, "no spot %.0f yards from the pad at its height", dist)
}

// runnerBack reports whether a living Black Blood other than the partner is in the object cache. It
// never fails the test, since cleanup also runs when the runner is still alive. A dead runner's corpse
// stays cached while `.respawn` replaces it, so it must not count.
func runnerBack(bot *e2eharness.ScenarioBot, partner uint64) bool {
	for _, u := range bot.World.GetNearbyUnits(60) {
		if u.Entry != npcBlackBlood || u.GUID == partner {
			continue
		}
		if hp, _ := bot.UnitHP(u.GUID); hp > 0 {
			return true
		}
	}
	return false
}

// Issue: https://github.com/chromiecraft/chromiecraft/issues/10460
//
// A Black Blood of Draenor (23286) at 25% health runs to an idle, full-health Black Blood and
// despawns there, and the idle one becomes a Draenor Blood Terror (23290).
//
// Drive: two Black Bloods spawned 15 yards apart; a warrior pulls one and damages it to 20%.
// Oracle: the hurt one leaves the object cache within a few yards of its partner, and the partner's
// entry turns to 23290 at full health.
func TestShadowmoon_BlackBloodsFuseIntoTerror(t *testing.T) {
	meta.Begin(t, meta.TestMeta{
		Tags:     []string{"short", "world"},
		Runtime:  "short",
		Category: "world/shadowmoon_valley",
	})
	bot := e2eharness.NewSolo(t, e2eharness.ScenarioOpts{
		Prefix: "BBlood", Race: e2eharness.RaceHuman, Class: e2eharness.ClassWarrior, Level: 80,
	})

	pad := e2eharness.PackagePad(t)
	bot.TeleportPad(t, pad)
	partner, partnerSid := bot.SpawnPersistent(t, npcBlackBlood, 15*time.Second)

	// bot.Spawn would delete the partner: its pre-clean removes every Black Blood within 100 yards.
	moveToLevelSpotNear(t, bot, pad, 15)
	known := map[uint64]struct{}{partner: {}}
	e2eharness.MustGM(t, bot.World, fmt.Sprintf(".npc add %d", npcBlackBlood))
	// The new row can commit after the lookup, which then returns the partner's row instead.
	var sid uint32
	for deadline := time.Now().Add(5 * time.Second); time.Now().Before(deadline); time.Sleep(250 * time.Millisecond) {
		if sid = bot.CaptureCreatureSpawnID(t, npcBlackBlood); sid != 0 && sid != partnerSid {
			break
		}
	}
	if sid == 0 || sid == partnerSid {
		e2eharness.Preconditionf(t, "no spawn id for the second Black Blood (got %d, partner %d)", sid, partnerSid)
	}
	t.Cleanup(func() {
		// The despawned runner is off the map with a queued respawn, so `.npc delete` can't reach it and
		// its in-memory spawn would come back. Respawn it first so the delete finds it; maps process
		// forced respawns on a 5 s timer.
		_ = bot.World.SendGMCommand(fmt.Sprintf(".respawn creature guid %d", sid))
		back := false
		for deadline := time.Now().Add(10 * time.Second); !back && time.Now().Before(deadline); {
			if back = runnerBack(bot, partner); !back {
				time.Sleep(250 * time.Millisecond)
			}
		}
		t.Logf("runner back for cleanup: %v", back)
		bot.DespawnCreatureSpawn(t, sid)
	})
	fresh := bot.WaitNewUnits(t, known, []uint32{npcBlackBlood}, 15*time.Second)
	if len(fresh) == 0 {
		e2eharness.Preconditionf(t, "second Black Blood not in the object cache")
	}
	runner := fresh[0].GUID

	partnerObj := bot.World.GetObject(partner)
	if partnerObj == nil || partnerObj.Entry != npcBlackBlood {
		e2eharness.Preconditionf(t, "partner 0x%X missing or not a Black Blood before the pull", partner)
	}
	if hp, max := bot.UnitHP(partner); max == 0 || hp != max {
		e2eharness.Preconditionf(t, "partner not at full health before the pull (%d/%d)", hp, max)
	}
	px, py, pz := partnerObj.InterpolatedPosition()
	if r := bot.World.GetObject(runner); r != nil {
		rx, ry, rz := r.InterpolatedPosition()
		t.Logf("runner=0x%X partner=0x%X distance=%.1f", runner, partner, e2eharness.Distance3D(rx, ry, rz, px, py, pz))
	}

	bot.CombatReady(t)
	bot.Engage(t, runner, 15*time.Second)
	bot.DamageToFraction(t, runner, 0.20, 20*time.Second)
	hp, max := bot.UnitHP(runner)
	t.Logf("runner at %d/%d after damage", hp, max)

	closest := float32(1e9)
	deadline := time.Now().Add(20 * time.Second)
	runnerGone, fused := false, false
	for time.Now().Before(deadline) && !(runnerGone && fused) {
		if r := bot.World.GetObject(runner); r == nil {
			runnerGone = true
		} else {
			rx, ry, rz := r.InterpolatedPosition()
			if d := e2eharness.Distance3D(rx, ry, rz, px, py, pz); d < closest {
				closest = d
			}
		}
		if p := bot.World.GetObject(partner); p != nil && p.Entry == npcBloodTerror {
			fused = true
		}
		time.Sleep(100 * time.Millisecond)
	}

	terrorHP, terrorMax := bot.UnitHP(partner)
	t.Logf("runnerGone=%v closestToPartner=%.1f fused=%v terrorHP=%d/%d partnerInCombat=%v",
		runnerGone, closest, fused, terrorHP, terrorMax, bot.UnitInCombat(partner))

	if !runnerGone {
		e2eharness.Assertf(t, "the hurt Black Blood never despawned (closest %.1f yd to its partner)", closest)
	}
	if closest > 8 {
		e2eharness.Assertf(t, "the hurt Black Blood despawned %.1f yd from its partner instead of reaching it", closest)
	}
	if !fused {
		e2eharness.Assertf(t, "the partner never became a Draenor Blood Terror")
	}
	if terrorMax == 0 || terrorHP != terrorMax {
		e2eharness.Assertf(t, "the Draenor Blood Terror is not at full health (%d/%d)", terrorHP, terrorMax)
	}
	t.Logf("PASS: hurt Black Blood reached its partner and despawned; partner became a Draenor Blood Terror at %d/%d", terrorHP, terrorMax)
}
