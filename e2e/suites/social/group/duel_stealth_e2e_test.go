//go:build e2e

package group_test

import (
	"encoding/binary"
	"testing"
	"time"

	_ "github.com/go-sql-driver/mysql"

	"github.com/azerothcore/AzerothGhost/e2e/e2eharness"
	"github.com/azerothcore/azerothcore-wotlk/e2e/internal/meta"
)

const (
	opDuelRequested = 0x167 // SMSG_DUEL_REQUESTED
	opDuelComplete  = 0x16A // SMSG_DUEL_COMPLETE
	opDuelAccepted  = 0x16C // CMSG_DUEL_ACCEPTED
	opDuelCancelled = 0x16D // CMSG_DUEL_CANCELLED
	opDuelCountdown = 0x2B7 // SMSG_DUEL_COUNTDOWN

	spellDuel    = 7266
	spellStealth = 1784

	// Behind both observers, where stealth is only detected closer than 1.5 yards, and inside the duel's
	// 50 yard bounds.
	stealthFarYards = 25
)

// waitSeen waits until guid is (want=true) or is not (want=false) in the observer's object cache.
func waitSeen(observer *e2eharness.ScenarioBot, guid uint64, want bool, timeout time.Duration) bool {
	deadline := time.Now().Add(timeout)
	for {
		if (observer.World.GetObject(guid) != nil) == want {
			return true
		}
		if time.Now().After(deadline) {
			return false
		}
		time.Sleep(50 * time.Millisecond)
	}
}

// startDuel has challenger cast Duel on target and target accept it, returning the arbiter GUID
// once both duelists got the countdown.
func startDuel(t *testing.T, challenger, target *e2eharness.ScenarioBot) uint64 {
	t.Helper()
	requested := make(chan uint64, 1)
	cancelReq := target.World.AddPacketHook(func(op uint16, data []byte) {
		if op == opDuelRequested && len(data) >= 8 {
			select {
			case requested <- binary.LittleEndian.Uint64(data[:8]):
			default:
			}
		}
	})
	defer cancelReq()

	// No Face: Duel needs no facing, and turning toward a stale cached position would undo the
	// observers' explicit facing.
	if res := challenger.Cast(t, spellDuel, target.GUID, 5*time.Second); !res.Success {
		e2eharness.Preconditionf(t, "Duel cast failed: reason=%d (%s)", res.FailReason, e2eharness.SpellFailReasonName(res.FailReason))
	}
	var arbiter uint64
	select {
	case arbiter = <-requested:
	case <-time.After(5 * time.Second):
		e2eharness.Preconditionf(t, "%s never got SMSG_DUEL_REQUESTED", target.Name)
	}

	countdown := make(chan struct{}, 1)
	cancelCountdown := challenger.World.AddPacketHook(func(op uint16, _ []byte) {
		if op == opDuelCountdown {
			select {
			case countdown <- struct{}{}:
			default:
			}
		}
	})
	defer cancelCountdown()
	sendGUID(t, target, opDuelAccepted, arbiter)
	select {
	case <-countdown:
	case <-time.After(5 * time.Second):
		e2eharness.Preconditionf(t, "%s never got SMSG_DUEL_COUNTDOWN after %s accepted", challenger.Name, target.Name)
	}
	return arbiter
}

func sendGUID(t *testing.T, b *e2eharness.ScenarioBot, opcode uint16, guid uint64) {
	t.Helper()
	payload := make([]byte, 8)
	binary.LittleEndian.PutUint64(payload, guid)
	if err := b.World.SendPacketRaw(opcode, payload); err != nil {
		e2eharness.HarnessFailf(t, "%s opcode 0x%X: %v", b.Name, opcode, err)
	}
}

// Issue: https://github.com/azerothcore/azerothcore-wotlk/issues/27701
//
// Party members always see each other through stealth, but a duel opponent must not: once the
// duel is accepted, the opponent only detects a stealthed duelist by the normal stealth rules.
// A rogue stealths 25 yards behind two party members, one of whom then duels the rogue:
//   - before the duel, both members keep seeing the rogue (group visibility);
//   - during the duel, the opponent loses sight of the rogue while the other member keeps it;
//   - once the opponent forfeits, it sees the rogue again with nobody moving;
//   - once the rogue leaves the party, neither member sees it, again with nobody moving.
//
// Sight is read from each observer's object cache, which drops a unit the server stops
// showing (SMSG_DESTROY_OBJECT or an out-of-range update). Needs Visibility.GroupMode 0 or 1
// (the default): with 2, the three same-faction bots stay group-visible after the rogue leaves.
//
// Green on a fixed core; AC#27701 CONFIRMED BUG at the duel step on an unfixed one.
func TestAC_27701_DuelOpponentLosesGroupStealthSight(t *testing.T) {
	meta.Begin(t, meta.TestMeta{Tags: []string{"med", "social", "multi_bot", "issue", "serial"}, Runtime: "med", Issue: 27701, Category: "social/group"})

	bots := e2eharness.NewScenario(t, e2eharness.ScenarioOpts{
		Prefix: "DuelSt",
		Bots: []e2eharness.BotSpec{
			{Role: "rogue", Race: e2eharness.RaceHuman, Class: e2eharness.ClassRogue, Level: 80, LearnAllClass: true},
			{Role: "opponent", Race: e2eharness.RaceHuman, Class: e2eharness.ClassWarrior, Level: 80},
			{Role: "member", Race: e2eharness.RaceHuman, Class: e2eharness.ClassWarrior, Level: 80},
		},
	})
	rogue := e2eharness.ByRole(t, bots, "rogue")
	opponent := e2eharness.ByRole(t, bots, "opponent")
	member := e2eharness.ByRole(t, bots, "member")

	pad := e2eharness.PackagePad(t)
	e2eharness.FormPartyAtPad(t, pad, opponent, rogue, member)
	// GM mode detects every stealthed unit, so all three play as normal players.
	for _, b := range bots {
		b.GM(t, ".gm off")
		b.FlushWorld(t)
	}
	// Both observers face +X: the duel spot is in front of them, the far spot behind them.
	member.Teleport(t, pad.X, pad.Y+2, pad.Z, pad.Map)
	for _, o := range []*e2eharness.ScenarioBot{opponent, member} {
		if err := o.World.SetFacing(0); err != nil {
			e2eharness.HarnessFailf(t, "%s SetFacing: %v", o.Name, err)
		}
		o.FlushWorld(t)
	}
	near := func() { rogue.Teleport(t, pad.X+3, pad.Y, pad.Z, pad.Map) }
	// Each far spot differs: a teleport back onto the server's last visibility-notify position counts
	// as no movement and skips the relocation visibility pass.
	far := func(y float32) { rogue.Teleport(t, pad.X-stealthFarYards, pad.Y+y, pad.Z, pad.Map) }
	near()
	for _, o := range []*e2eharness.ScenarioBot{opponent, member} {
		if !waitSeen(o, rogue.GUID, true, 10*time.Second) {
			e2eharness.Preconditionf(t, "%s never saw the unstealthed rogue 3 yards away", o.Name)
		}
	}

	rogue.CastMust(t, spellStealth, 0, 5*time.Second)
	far(-6)
	rogue.FlushWorld(t)
	for _, o := range []*e2eharness.ScenarioBot{opponent, member} {
		if waitSeen(o, rogue.GUID, false, 3*time.Second) {
			e2eharness.Assertf(t, "%s lost sight of its stealthed party member at %d yards outside a duel", o.Name, stealthFarYards)
		}
	}
	t.Logf("before the duel both party members see the stealthed rogue at %d yards", stealthFarYards)

	near()
	arbiter := startDuel(t, opponent, rogue)
	far(6)
	if !rogue.HasAura(spellStealth) {
		e2eharness.Preconditionf(t, "rogue lost Stealth before the duel check")
	}
	if !waitSeen(opponent, rogue.GUID, false, 5*time.Second) {
		e2eharness.ConfirmedBugf(t, 27701, "duel opponent still sees the stealthed rogue at %d yards through group visibility", stealthFarYards)
	}
	if waitSeen(member, rogue.GUID, false, 3*time.Second) {
		e2eharness.Assertf(t, "party member outside the duel lost sight of the stealthed rogue at %d yards", stealthFarYards)
	}
	t.Logf("during the duel only the opponent lost sight of the stealthed rogue")

	complete := make(chan struct{}, 1)
	cancelComplete := opponent.World.AddPacketHook(func(op uint16, _ []byte) {
		if op == opDuelComplete {
			select {
			case complete <- struct{}{}:
			default:
			}
		}
	})
	defer cancelComplete()
	sendGUID(t, opponent, opDuelCancelled, arbiter)
	select {
	case <-complete:
	case <-time.After(5 * time.Second):
		e2eharness.Preconditionf(t, "%s never got SMSG_DUEL_COMPLETE after forfeiting", opponent.Name)
	}
	if !rogue.HasAura(spellStealth) {
		e2eharness.Preconditionf(t, "rogue lost Stealth when the duel ended")
	}
	if !waitSeen(opponent, rogue.GUID, true, 5*time.Second) {
		e2eharness.Assertf(t, "after the duel the opponent does not see its stealthed party member again until someone moves")
	}
	t.Logf("after the duel the opponent sees the stealthed rogue again without anyone moving")

	rogue.LeaveGroup(t)
	rogue.WaitNotInGroup(t, 10*time.Second)
	for _, o := range []*e2eharness.ScenarioBot{opponent, member} {
		if !waitSeen(o, rogue.GUID, false, 5*time.Second) {
			e2eharness.Assertf(t, "%s still sees the stealthed rogue at %d yards after it left the party", o.Name, stealthFarYards)
		}
	}
	t.Logf("PASS duel opponent loses group sight of a stealthed duelist, regains it after the duel, and leaving the party hides the rogue at once")
}
