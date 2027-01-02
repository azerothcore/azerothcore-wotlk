//go:build e2e

package effects_test

import (
	"encoding/binary"
	"fmt"
	"math"
	"sync"
	"testing"
	"time"

	_ "github.com/go-sql-driver/mysql"

	"github.com/azerothcore/AzerothGhost/client"
	"github.com/azerothcore/AzerothGhost/e2e/e2eharness"
	"github.com/azerothcore/azerothcore-wotlk/e2e/internal/meta"
)

const (
	// What the Snake Trap GameObject's 45145 triggers: summons the snakes at the caster.
	spellSnakeTrapSummon uint32 = 57879

	// Grandmaster's Training Dummy: npc_training_dummy, neutral faction 7.
	snakeTrapTrainingDummy uint32 = 31144

	// How far the hunter goes from the summon point, well past the snakes' wander radius.
	snakeTrapWalkAway float32 = 25
	// The snakes wander within 5 yards of where they were summoned. That is up to 5 yards from
	// a point 2 yards (PET_FOLLOW_DIST) from the caster. The last yard is tolerance.
	snakeTrapStayRadius float32 = 13
)

// snakeTrapBots logs in a hunter and an observer on the package pad, with no creature
// spawned nearby for the snakes to attack.
func snakeTrapBots(t *testing.T, prefix string) (hunter, observer *e2eharness.ScenarioBot) {
	t.Helper()
	bots := e2eharness.NewScenario(t, e2eharness.ScenarioOpts{
		Prefix: prefix,
		Bots: []e2eharness.BotSpec{
			{Role: "hunter", Race: e2eharness.RaceDwarf, Class: e2eharness.ClassHunter, Level: 80},
			{Role: "observer", Race: e2eharness.RaceDwarf, Level: 80},
		},
	})
	hunter = e2eharness.ByRole(t, bots, "hunter")
	observer = e2eharness.ByRole(t, bots, "observer")

	worldDB, err := e2eharness.OpenWorldDB()
	if err != nil {
		e2eharness.HarnessFailf(t, "open world DB: %v", err)
	}
	t.Cleanup(func() { _ = worldDB.Close() })
	observer.WorldDB = worldDB

	pad := e2eharness.PackagePad(t)
	observer.TeleportPad(t, pad)
	clearSpot(t, observer)
	hunter.TeleportPad(t, pad)
	return hunter, observer
}

// hunterSnakes returns the snakes in observer's sight that hunter summoned. Snakes outlive
// the test that summoned them, so another test's snakes can still be on the pad.
func hunterSnakes(observer, hunter *e2eharness.ScenarioBot) map[uint64]struct{} {
	owner := hunter.World.CharGUID()
	snakes := map[uint64]struct{}{}
	for _, o := range observer.NearbyUnits(100) {
		if o.Entry != creatureViper && o.Entry != creatureVenomousSnake {
			continue
		}
		if o.GUIDField(client.UnitFieldSummonedBy) == owner {
			snakes[o.GUID] = struct{}{}
		}
	}
	return snakes
}

// Issue: https://github.com/azerothcore/azerothcore-wotlk/issues/25268
//
// Each snake casts Random Aggro (34701) when summoned and attacks an enemy near it. A trap
// tripped by an enemy also puts the hunter in combat with it (the trap's 45145 has initial
// aggro), which is enough for snakes to find that enemy through the hunter's combat, so the
// snakes are summoned here without a trap: only Random Aggro can give them a target.
//
// Oracle: snakes summoned next to a training dummy while the hunter is out of combat start a
// melee attack (SMSG_ATTACKSTART) on the dummy.
func TestAC_25268_SnakesAttackNearbyEnemy(t *testing.T) {
	meta.Begin(t, meta.TestMeta{
		Tags:     []string{"med", "spells", "issue", "multi_bot"},
		Runtime:  "med",
		Category: "spells/effects",
		Issue:    25268,
	})

	hunter, observer := snakeTrapBots(t, "SnkAtk")
	hunter.CombatReady(t)

	dummy := observer.Spawn(t, snakeTrapTrainingDummy, 15*time.Second)
	if dummy == 0 {
		e2eharness.Preconditionf(t, "failed to spawn training dummy %d", snakeTrapTrainingDummy)
	}
	if hunter.UnitInCombat(hunter.World.CharGUID()) {
		e2eharness.Preconditionf(t, "hunter is in combat before summoning the snakes")
	}

	var mu sync.Mutex
	attackers := map[uint64]uint64{} // attacker -> victim, from SMSG_ATTACKSTART
	cancel := observer.World.AddPacketHook(func(opcode uint16, data []byte) {
		if opcode != client.SmsgAttackStart || len(data) < 16 {
			return
		}
		mu.Lock()
		attackers[binary.LittleEndian.Uint64(data)] = binary.LittleEndian.Uint64(data[8:])
		mu.Unlock()
	})
	defer cancel()

	known := map[uint64]struct{}{}
	for _, u := range observer.UnitsByEntry(100, creatureViper, creatureVenomousSnake) {
		known[u.GUID] = struct{}{}
	}
	hunter.CastSelfGM(t, spellSnakeTrapSummon)

	observer.WaitNewUnits(t, known, []uint32{creatureViper, creatureVenomousSnake}, 8*time.Second)
	isSnake := hunterSnakes(observer, hunter)
	if len(isSnake) == 0 {
		e2eharness.Preconditionf(t, "%d summoned no snake of the hunter", spellSnakeTrapSummon)
	}

	for deadline := time.Now().Add(5 * time.Second); time.Now().Before(deadline); time.Sleep(100 * time.Millisecond) {
		mu.Lock()
		for attacker, victim := range attackers {
			if _, ok := isSnake[attacker]; ok && victim == dummy {
				mu.Unlock()
				t.Logf("PASS snake 0x%X attacked dummy 0x%X the hunter never fought", attacker, dummy)
				return
			}
		}
		mu.Unlock()
	}
	e2eharness.Assertf(t, "none of %d snakes attacked dummy 0x%X within 5s of appearing", len(isSnake), dummy)
}

// Issue: https://github.com/azerothcore/azerothcore-wotlk/issues/16365
//
// Idle snakes walk back to where they were summoned and wander within 5 yards of it instead
// of following their owner, as other guardians do.
//
// Oracle: snakes summoned with nothing to attack stay within snakeTrapStayRadius of the
// summon point while the hunter stands snakeTrapWalkAway yards from it, watched by an
// observer left at the summon point.
func TestAC_16365_IdleSnakesStayAtTrap(t *testing.T) {
	meta.Begin(t, meta.TestMeta{
		Tags:     []string{"med", "spells", "issue", "multi_bot"},
		Runtime:  "med",
		Category: "spells/effects",
		Issue:    16365,
	})

	hunter, observer := snakeTrapBots(t, "SnkIdle")
	x, y, _, _ := hunter.Pos()

	known := map[uint64]struct{}{}
	for _, u := range observer.UnitsByEntry(100, creatureViper, creatureVenomousSnake) {
		known[u.GUID] = struct{}{}
	}
	// A trap only fires on an enemy, which Random Aggro would then send the snakes after;
	// the trap's summon spell itself gives snakes with nothing to attack.
	hunter.CastSelfGM(t, spellSnakeTrapSummon)
	observer.WaitNewUnits(t, known, []uint32{creatureViper, creatureVenomousSnake}, 8*time.Second)
	snakes := hunterSnakes(observer, hunter)
	if len(snakes) == 0 {
		e2eharness.Preconditionf(t, "%d summoned no snake of the hunter", spellSnakeTrapSummon)
	}

	// No Z: the server places the hunter on the ground there.
	e2eharness.MustGMTeleport(t, hunter.World, fmt.Sprintf(".go xyz %.2f %.2f", x+snakeTrapWalkAway, y))
	hx, hy, _, _ := hunter.Pos()
	if d := float32(math.Hypot(float64(hx-x), float64(hy-y))); d < snakeTrapWalkAway-5 {
		e2eharness.Preconditionf(t, "hunter only moved %.1f yards from the summon point", d)
	}

	// Snakes last 15s, so they are all still up when the window ends.
	seen := 0
	for deadline := time.Now().Add(8 * time.Second); time.Now().Before(deadline); time.Sleep(200 * time.Millisecond) {
		seen = 0
		for _, o := range observer.NearbyUnits(100) {
			if _, ok := snakes[o.GUID]; !ok || !o.IsAlive() {
				continue
			}
			seen++
			sx, sy, _ := o.InterpolatedPosition()
			if d := float32(math.Hypot(float64(sx-x), float64(sy-y))); d > snakeTrapStayRadius {
				e2eharness.Assertf(t, "snake 0x%X is %.1f yards from its summon point (max %.0f), hunter %.1f yards away",
					o.GUID, d, snakeTrapStayRadius, snakeTrapWalkAway)
			}
		}
	}
	if seen == 0 {
		e2eharness.Assertf(t, "none of the hunter's %d snakes was in sight at the end of the 8s window", len(snakes))
	}
	t.Logf("PASS %d of %d snakes still within %.0f yards of their summon point after 8s", seen, len(snakes), snakeTrapStayRadius)
}
