//go:build e2e

package charm_test

import (
	"testing"
	"time"

	_ "github.com/go-sql-driver/mysql"

	"github.com/azerothcore/AzerothGhost/client"
	"github.com/azerothcore/AzerothGhost/e2e/e2eharness"
	"github.com/azerothcore/azerothcore-wotlk/e2e/internal/meta"
)

const (
	spellMindControl uint32 = 605
	spellBlind       uint32 = 2094

	// UNIT_FLAG_CONFUSED: with client control lost, the 3.3.5a client only lets an item such
	// as the PvP trinket be used while this (or FLEEING) is set on the player.
	unitFlagConfused uint32 = 0x00400000
)

// Issue: https://github.com/azerothcore/azerothcore-wotlk/issues/23388
//
// Blind landing on a priest channeling Mind Control must leave the priest flagged confused.
// The interrupt ends the possess; if the confuse starts before that, the priest still has
// UNIT_FLAG_DISABLE_MOVE from the possess, no confused movement starts and the flag never
// gets set, so the client refuses the PvP trinket ("You can't do that right now.").
func TestAC_23388_BlindOnMindControlFlagsConfused(t *testing.T) {
	meta.Begin(t, meta.TestMeta{
		Tags:     []string{"short", "combat", "issue", "multi_bot"},
		Runtime:  "short",
		Issue:    23388,
		Category: "combat/charm",
	})

	bots := e2eharness.NewScenario(t, e2eharness.ScenarioOpts{
		Prefix: "Mc23388",
		Bots: []e2eharness.BotSpec{
			{Role: "priest", Race: e2eharness.RaceHuman, Class: e2eharness.ClassPriest, Level: 80},
			{Role: "victim", Race: e2eharness.RaceOrc, Class: e2eharness.ClassWarrior, Level: 80},
			{Role: "rogue", Race: e2eharness.RaceOrc, Class: e2eharness.ClassRogue, Level: 80},
		},
	})
	priest := e2eharness.ByRole(t, bots, "priest")
	victim := e2eharness.ByRole(t, bots, "victim")
	rogue := e2eharness.ByRole(t, bots, "rogue")

	pad := e2eharness.PackagePad(t)
	priest.TeleportPad(t, pad)
	victim.Teleport(t, pad.X+8, pad.Y, pad.Z, pad.Map)
	rogue.Teleport(t, pad.X-4, pad.Y, pad.Z, pad.Map)

	priest.Learn(t, spellMindControl)
	rogue.Learn(t, spellBlind)
	e2eharness.CombatReady(t, priest.World, e2eharness.CombatReadyOpts{Power: true})
	e2eharness.CombatReady(t, victim.World, e2eharness.CombatReadyOpts{})
	e2eharness.CombatReady(t, rogue.World, e2eharness.CombatReadyOpts{Power: true})
	e2eharness.EnableHostilePvP(t, priest, victim)
	rogue.EnablePvP(t)

	priest.WaitUnitGUID(t, victim.GUID, 10*time.Second)
	if err := priest.World.SetTarget(victim.GUID); err != nil {
		e2eharness.Preconditionf(t, "priest SetTarget 0x%X: %v", victim.GUID, err)
	}
	priest.Face(t, victim.GUID)
	priest.CastMust(t, spellMindControl, victim.GUID, 10*time.Second)
	priest.WaitChanneling(t, spellMindControl, 5*time.Second)

	rogue.WaitUnitGUID(t, priest.GUID, 10*time.Second)
	if err := rogue.World.SetTarget(priest.GUID); err != nil {
		e2eharness.Preconditionf(t, "rogue SetTarget 0x%X: %v", priest.GUID, err)
	}
	rogue.Face(t, priest.GUID)
	rogue.CastMust(t, spellBlind, priest.GUID, 10*time.Second)
	e2eharness.WaitAura(t, priest.World, spellBlind, 5*time.Second)
	if priest.IsChanneling() {
		e2eharness.Preconditionf(t, "priest still channels %d after Blind", priest.ChannelSpell())
	}

	// Product oracle: the confused flag the client checks before allowing the trinket.
	var flags uint32
	deadline := time.Now().Add(3 * time.Second)
	for time.Now().Before(deadline) {
		if obj := priest.World.GetObject(priest.World.CharGUID()); obj != nil {
			flags = obj.Value(client.UnitFieldFlags)
			if flags&unitFlagConfused != 0 {
				break
			}
		}
		time.Sleep(40 * time.Millisecond)
	}
	if flags&unitFlagConfused == 0 {
		e2eharness.ConfirmedBugf(t, 23388,
			"priest 0x%X blinded while channeling Mind Control has no UNIT_FLAG_CONFUSED (flags=0x%08X)",
			priest.GUID, flags)
	}

	t.Logf("PASS AC#23388 priest 0x%X blinded out of Mind Control is flagged confused (flags=0x%08X)",
		priest.GUID, flags)
}
