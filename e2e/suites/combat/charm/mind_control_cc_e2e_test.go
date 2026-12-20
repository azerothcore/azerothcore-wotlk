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

	// Set on the caster while it possesses a unit.
	unitFlagDisableMove uint32 = 0x00000004
	// UNIT_FLAG_CONFUSED: with client control lost, the 3.3.5a client only lets an item such
	// as the PvP trinket be used while this (or FLEEING) is set on the player.
	unitFlagConfused uint32 = 0x00400000

	// Mind Control and Blind can miss between level 80 players; recast until one lands.
	castsPerSpell = 3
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
	e2eharness.CombatReady(t, rogue.World, e2eharness.CombatReadyOpts{Power: true})
	rogue.GM(t, ".cheat cooldown on")
	rogue.FlushWorld(t)
	e2eharness.EnableHostilePvP(t, priest, victim)
	rogue.EnablePvP(t)

	priest.WaitUnitGUID(t, victim.GUID, 10*time.Second)
	priest.Face(t, victim.GUID)
	possessed := false
	for attempt := 0; attempt < castsPerSpell && !possessed; attempt++ {
		priest.CastMust(t, spellMindControl, victim.GUID, 10*time.Second)
		possessed = waitSelfFlags(priest, unitFlagDisableMove, 2*time.Second)
		if !possessed {
			t.Logf("attempt %d: Mind Control did not possess 0x%X, casting again", attempt, victim.GUID)
		}
	}
	if !possessed {
		e2eharness.Preconditionf(t, "Mind Control never possessed 0x%X in %d casts", victim.GUID, castsPerSpell)
	}

	rogue.WaitUnitGUID(t, priest.GUID, 10*time.Second)
	rogue.Face(t, priest.GUID)
	blinded := false
	for attempt := 0; attempt < castsPerSpell && !blinded; attempt++ {
		if selfUnitFlags(priest)&unitFlagDisableMove == 0 {
			e2eharness.Preconditionf(t, "priest lost the possess before Blind attempt %d (flags=0x%08X)",
				attempt, selfUnitFlags(priest))
		}
		rogue.CastMust(t, spellBlind, priest.GUID, 10*time.Second)
		blinded = waitSelfAura(priest, spellBlind, 2*time.Second)
		if !blinded {
			t.Logf("attempt %d: Blind did not land on 0x%X, casting again", attempt, priest.GUID)
		}
	}
	if !blinded {
		e2eharness.Preconditionf(t, "Blind never landed on 0x%X in %d casts", priest.GUID, castsPerSpell)
	}
	for deadline := time.Now().Add(2 * time.Second); priest.IsChanneling() && time.Now().Before(deadline); {
		time.Sleep(40 * time.Millisecond)
	}
	if priest.IsChanneling() {
		e2eharness.Preconditionf(t, "priest still channels %d after Blind", priest.ChannelSpell())
	}

	// Product oracle: the confused flag the client checks before allowing the trinket.
	if !waitSelfFlags(priest, unitFlagConfused, 3*time.Second) {
		e2eharness.ConfirmedBugf(t, 23388,
			"priest 0x%X blinded while channeling Mind Control has no UNIT_FLAG_CONFUSED (flags=0x%08X)",
			priest.GUID, selfUnitFlags(priest))
	}

	t.Logf("PASS AC#23388 priest 0x%X blinded out of Mind Control is flagged confused (flags=0x%08X)",
		priest.GUID, selfUnitFlags(priest))
}

// selfUnitFlags reads UNIT_FIELD_FLAGS from the bot's own player object, or 0 if not cached.
func selfUnitFlags(bot *e2eharness.ScenarioBot) uint32 {
	obj := bot.World.GetObject(bot.World.CharGUID())
	if obj == nil {
		return 0
	}
	return obj.Value(client.UnitFieldFlags)
}

func waitSelfFlags(bot *e2eharness.ScenarioBot, flags uint32, timeout time.Duration) bool {
	for deadline := time.Now().Add(timeout); time.Now().Before(deadline); {
		if selfUnitFlags(bot)&flags == flags {
			return true
		}
		time.Sleep(40 * time.Millisecond)
	}
	return selfUnitFlags(bot)&flags == flags
}

func waitSelfAura(bot *e2eharness.ScenarioBot, spellID uint32, timeout time.Duration) bool {
	for deadline := time.Now().Add(timeout); time.Now().Before(deadline); {
		if bot.HasAura(spellID) {
			return true
		}
		time.Sleep(40 * time.Millisecond)
	}
	return bot.HasAura(spellID)
}
