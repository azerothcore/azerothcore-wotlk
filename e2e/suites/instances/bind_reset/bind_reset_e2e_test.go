//go:build e2e

package bind_reset_test

import (
	"encoding/binary"
	"math"
	"testing"
	"time"

	_ "github.com/go-sql-driver/mysql"

	"github.com/azerothcore/AzerothGhost/client"
	"github.com/azerothcore/AzerothGhost/e2e/e2eharness"
	"github.com/azerothcore/azerothcore-wotlk/e2e/internal/meta"
)

// BIND-* : instance party baselines + ritual summon (3 roles) + #10708 + #19515.

// game_tele name on this realm (not "Stockades"). Exterior entrance on map 0.
const teleTheStockade = "TheStockade"

// Stockade interior (map 34) — real dungeon instance, not PackagePad / outdoor isolation pads.
// Coords match areatrigger "Stormwind Stockades Entrance" (quieter than deeper hall packs).
// Used for ritual summon, bind soft checks, and co-located .summon into one instance copy.
var stockadeInterior = e2eharness.Position3{
	X: 54.23, Y: 0.28, Z: -18.34, Map: 34,
}

// teleDungeonOrPrecondition runs a named tele and fails as precondition if position/map did not move.
func teleDungeonOrPrecondition(t *testing.T, bot *e2eharness.ScenarioBot, name string) (mapID uint32) {
	t.Helper()
	x0, y0, z0, m0 := bot.Pos()
	bot.TeleNamed(t, name)
	x1, y1, z1, m1 := bot.Pos()
	moved := m1 != m0 || e2eharness.Distance3D(x0, y0, z0, x1, y1, z1) > 5
	if !moved {
		e2eharness.Preconditionf(t,
			"named tele %q did not move player (still map=%d pos=%.1f,%.1f,%.1f) — missing game_tele?",
			name, m1, x1, y1, z1)
	}
	return m1
}

// BIND-01: party of 2 formed (instance group precondition).
func TestBind_PartyFormedForInstance(t *testing.T) {
	meta.Begin(t, meta.TestMeta{Tags: []string{"short", "instance", "multi_bot"}, Runtime: "short", Category: "instances/bind_reset"})

	bots := e2eharness.NewScenario(t, e2eharness.ScenarioOpts{Prefix: "BindPty", Count: 2, Level: 80})
	e2eharness.FormParty(t, bots[0], bots[1])
	if !bots[0].InGroup() || !bots[1].InGroup() {
		e2eharness.Assertf(t, "party not formed in0=%v in1=%v", bots[0].InGroup(), bots[1].InGroup())
	}
	t.Logf("PASS instance party formed")
}

// BIND-02: named dungeon tele (TheStockade) world alive.
func TestBind_NamedDungeonTele(t *testing.T) {
	meta.Begin(t, meta.TestMeta{Tags: []string{"med", "instance"}, Runtime: "med", Category: "instances/bind_reset"})

	bot := e2eharness.NewSolo(t, e2eharness.ScenarioOpts{Prefix: "BindStk", Level: 80})
	// AC game_tele is "TheStockade" (not "Stockades"); wrong name hangs TeleNamed ~60s.
	m := teleDungeonOrPrecondition(t, bot, teleTheStockade)
	bot.AssertWorldAlive(t)
	t.Logf("PASS named dungeon tele map=%d", m)
}

// BIND-03: group shared tele attempt.
func TestBind_GroupTeleTogether(t *testing.T) {
	meta.Begin(t, meta.TestMeta{Tags: []string{"med", "instance", "multi_bot"}, Runtime: "med", Category: "instances/bind_reset"})

	bots := e2eharness.NewScenario(t, e2eharness.ScenarioOpts{Prefix: "BindGrp", Count: 2, Level: 80})
	e2eharness.FormParty(t, bots[0], bots[1])
	var maps []uint32
	for _, b := range bots {
		maps = append(maps, teleDungeonOrPrecondition(t, b, teleTheStockade))
	}
	if maps[0] != maps[1] {
		e2eharness.Assertf(t, "group not on same map after named tele leader=%d mate=%d", maps[0], maps[1])
	}
	if !bots[0].InGroup() || !bots[1].InGroup() {
		e2eharness.Assertf(t, "party split after tele in0=%v in1=%v", bots[0].InGroup(), bots[1].InGroup())
	}
	t.Logf("PASS group tele together map=%d", maps[0])
}

// partyInStockadeForRitual places all three bots in the same Stockade instance.
// Separate .go xyz into map 34 can open different instance IDs — leader enters first, then
// GM .summon pulls helper and far into that copy.
//
// EffectSummonPlayer CheckCast requires a selectable same-raid target; casting while the
// far player is on another map fails under GM .cast and often under dungeon access checks.
// Issue the ritual / summon request while co-located in the instance, then send far outside
// before AcceptSummon when the test needs the exterior.
func partyInStockadeForRitual(t *testing.T, initiator, helper, far *e2eharness.ScenarioBot) {
	t.Helper()
	e2eharness.FormParty(t, initiator, helper, far)

	// Initiator enters Stockade interior (real instance map 34) — not PackagePad.
	initiator.Teleport(t, stockadeInterior.X, stockadeInterior.Y, stockadeInterior.Z, stockadeInterior.Map)
	_, _, _, im := initiator.Pos()
	if im != stockadeInterior.Map {
		e2eharness.Preconditionf(t, "initiator not on Stockade map %d (got %d)", stockadeInterior.Map, im)
	}

	for _, mate := range []*e2eharness.ScenarioBot{helper, far} {
		before := mate.World.TeleportSeq()
		initiator.GM(t, ".summon "+mate.Name)
		if err := mate.World.WaitForTeleportAfter(before, 15*time.Second); err != nil {
			e2eharness.Preconditionf(t, "%s .summon into Stockade: %v", mate.Name, err)
		}
		_, _, _, mm := mate.Pos()
		if mm != stockadeInterior.Map {
			e2eharness.Preconditionf(t, "%s not on Stockade map after .summon (map=%d)", mate.Name, mm)
		}
	}

	// Trash near the entrance can peel selection / break portal completion cast 7720.
	for _, b := range []*e2eharness.ScenarioBot{initiator, helper, far} {
		b.CombatStop(t)
		b.FlushWorld(t)
	}
}

// sendOutsideStockade moves bot to the exterior entrance (map 0); a pending summon stays
// intact (do this only after SMSG_SUMMON_REQUEST).
func sendOutsideStockade(t *testing.T, bot *e2eharness.ScenarioBot) {
	t.Helper()
	teleDungeonOrPrecondition(t, bot, teleTheStockade)
	_, _, _, m := bot.Pos()
	if m == stockadeInterior.Map {
		e2eharness.Preconditionf(t, "%s still on instance map %d after exterior tele", bot.Name, m)
	}
}

// BIND-04: 3-role ritual summon inside Stockade, then far accepts from exterior.
//
// Flow (portal GO 179944, reqParticipants=2):
//  1. all three enter the same Stockade instance
//  2. initiator + helper run the portal; far receives SMSG_SUMMON_REQUEST
//  3. far leaves to exterior, then AcceptSummon back into the instance
func TestBind_RitualSummonAccept(t *testing.T) {
	meta.Begin(t, meta.TestMeta{
		Tags:     []string{"short", "instance", "multi_bot", "serial"},
		Runtime:  "short",
		Category: "instances/bind_reset",
	})

	bots := e2eharness.NewScenario(t, e2eharness.ScenarioOpts{Prefix: "BindRt", Count: 3, Level: 80})
	initiator, helper, far := bots[0], bots[1], bots[2]
	partyInStockadeForRitual(t, initiator, helper, far)

	waitSummon, cancelSummon := far.ArmSummonRequest()
	defer cancelSummon()
	e2eharness.RitualSummon(t, initiator, helper, far)
	req, err := waitSummon(25 * time.Second)
	if err != nil {
		e2eharness.Preconditionf(t, "no SMSG_SUMMON_REQUEST after ritual: %v", err)
	}

	// Leave instance while summon is pending, then accept back in.
	sendOutsideStockade(t, far)

	far.AcceptSummon(t, req.SummonerGUID)
	far.AssertWorldAlive(t)
	initiator.AssertWorldAlive(t)

	_, _, _, farMap := far.Pos()
	if farMap != stockadeInterior.Map {
		e2eharness.Assertf(t, "after AcceptSummon expected Stockade map %d, far map=%d",
			stockadeInterior.Map, farMap)
	}
	fx, fy, fz, _ := far.Pos()
	ix, iy, iz, _ := initiator.Pos()
	if e2eharness.Distance3D(fx, fy, fz, ix, iy, iz) > 40 {
		e2eharness.Assertf(t, "after AcceptSummon far still far from initiator (d=%.1f)",
			e2eharness.Distance3D(fx, fy, fz, ix, iy, iz))
	}
	t.Logf("PASS ritual summon accept into instance summoner=0x%X farMap=%d", req.SummonerGUID, farMap)
}

// 3.3.5a opcodes the harness has no constant for, and TRANSFER_ABORT_NOT_FOUND.
const (
	smsgTransferAborted   uint16 = 0x040
	smsgSummonCancel      uint16 = 0x424
	transferAbortNotFound uint8  = 0x03
)

// A summon pending into a dungeon copy must not land its target in the fresh copy a reset
// leaves behind: everyone takes the summon, leaves, the leader resets, then the target
// accepts. Unfixed, the target arrives at the summoner's old spot in a new Stockade.
// Issue: https://github.com/azerothcore/azerothcore-wotlk/issues/10708
func TestAC_10708_ResetCancelsPendingSummon(t *testing.T) {
	meta.Begin(t, meta.TestMeta{
		Tags:     []string{"med", "instance", "issue", "multi_bot", "serial"},
		Runtime:  "med",
		Issue:    10708,
		Category: "instances/bind_reset",
	})

	// The reset closes a party member's summon popup with SMSG_SUMMON_CANCEL.
	t.Run("PartyMember", func(t *testing.T) { resetWithPendingSummon(t, "RstPty", false) })
	// A target who left the party gets no cancel, so the accept itself must be refused.
	t.Run("LeftParty", func(t *testing.T) { resetWithPendingSummon(t, "RstLft", true) })
}

func resetWithPendingSummon(t *testing.T, prefix string, farLeavesParty bool) {
	bots := e2eharness.NewScenario(t, e2eharness.ScenarioOpts{Prefix: prefix, Count: 3, Level: 80})
	initiator, helper, far := bots[0], bots[1], bots[2]
	partyInStockadeForRitual(t, initiator, helper, far)

	waitSummon, cancelSummon := far.ArmSummonRequest()
	defer cancelSummon()
	e2eharness.RitualSummon(t, initiator, helper, far)
	req, err := waitSummon(25 * time.Second)
	if err != nil {
		e2eharness.Preconditionf(t, "no SMSG_SUMMON_REQUEST after ritual: %v", err)
	}

	// The reset fails while anyone is inside, so all three leave with the summon pending.
	for _, b := range []*e2eharness.ScenarioBot{far, helper, initiator} {
		sendOutsideStockade(t, b)
	}

	type transfer struct {
		mapID   uint32
		x, y, z float32
	}
	cancelled := make(chan struct{}, 1)
	aborted := make(chan uint8, 1)
	transfers := make(chan transfer, 1)
	cancelHook := far.World.AddPacketHook(func(opcode uint16, data []byte) {
		switch {
		case opcode == smsgSummonCancel:
			select {
			case cancelled <- struct{}{}:
			default:
			}
		case opcode == smsgTransferAborted && len(data) >= 5 &&
			binary.LittleEndian.Uint32(data[:4]) == stockadeInterior.Map:
			select {
			case aborted <- data[4]:
			default:
			}
		case opcode == client.SmsgNewWorld && len(data) >= 16:
			f := func(i int) float32 { return math.Float32frombits(binary.LittleEndian.Uint32(data[i : i+4])) }
			select {
			case transfers <- transfer{binary.LittleEndian.Uint32(data[:4]), f(4), f(8), f(12)}:
			default:
			}
		}
	})
	defer cancelHook()

	if farLeavesParty {
		far.LeaveGroup(t)
		deadline := time.Now().Add(5 * time.Second)
		for far.InGroup() && time.Now().Before(deadline) {
			time.Sleep(50 * time.Millisecond)
		}
		if far.InGroup() {
			e2eharness.Preconditionf(t, "%s still in the party 5s after leaving", far.Name)
		}
	}

	resetOK := make(chan bool, 1)
	cancelReset := initiator.World.AddInstanceResetHook(func(mapID uint32, ok bool) {
		if mapID != stockadeInterior.Map {
			return
		}
		select {
		case resetOK <- ok:
		default:
		}
	})
	initiator.LeaderResetInstances(t, 5*time.Second)
	select {
	case ok := <-resetOK:
		if !ok {
			e2eharness.Preconditionf(t, "leader's reset of the Stockade (map %d) failed", stockadeInterior.Map)
		}
	case <-time.After(5 * time.Second):
		e2eharness.Preconditionf(t, "no SMSG_INSTANCE_RESET for the Stockade (map %d)", stockadeInterior.Map)
	}
	cancelReset()

	gotCancel := false
	if !farLeavesParty {
		select {
		case <-cancelled:
			gotCancel = true
		case <-time.After(5 * time.Second):
		}
	}

	// Accept anyway, as a client that missed or ignored the cancel would.
	if err := far.World.SummonResponse(req.SummonerGUID, true); err != nil {
		e2eharness.HarnessFailf(t, "SummonResponse(agree): %v", err)
	}
	// The accept and .gps run in order on the world thread, so a transfer the accept starts
	// arrives first; a player in transfer gets no .gps reply at all.
	chatAck := make(chan struct{}, 1)
	cancelChat := far.World.AddPacketHook(func(opcode uint16, _ []byte) {
		if opcode != client.SmsgMessageChat {
			return
		}
		select {
		case chatAck <- struct{}{}:
		default:
		}
	})
	defer cancelChat()
	far.GM(t, ".gps")

	select {
	case tr := <-transfers:
		e2eharness.ConfirmedBugf(t, 10708,
			"%s accepted a summon after the Stockade reset and was sent to map %d at %.1f,%.1f,%.1f (summoner 0x%X)",
			far.Name, tr.mapID, tr.x, tr.y, tr.z, req.SummonerGUID)
	case <-chatAck:
	case <-time.After(5 * time.Second):
		e2eharness.HarnessFailf(t, "%s: no transfer and no .gps reply within 5s of accepting", far.Name)
	}
	if _, _, _, m := far.Pos(); m == stockadeInterior.Map {
		e2eharness.ConfirmedBugf(t, 10708, "%s is on the Stockade map %d after accepting the stale summon", far.Name, m)
	}

	if farLeavesParty {
		select {
		case reason := <-aborted:
			if reason != transferAbortNotFound {
				e2eharness.Assertf(t, "%s accept refused with abort reason %d, want %d (instance not found)",
					far.Name, reason, transferAbortNotFound)
			}
		default:
			e2eharness.ConfirmedBugf(t, 10708, "%s got no SMSG_TRANSFER_ABORTED for the Stockade on accepting the stale summon",
				far.Name)
		}
	} else if !gotCancel {
		e2eharness.ConfirmedBugf(t, 10708, "%s got no SMSG_SUMMON_CANCEL within 5s of the leader resetting the Stockade",
			far.Name)
	}

	far.AssertWorldAlive(t)
	initiator.AssertWorldAlive(t)
	t.Logf("PASS #10708 stale summon refused after reset leftParty=%v cancel=%v summoner=0x%X",
		farLeavesParty, gotCancel, req.SummonerGUID)
}

// SMSG_RAID_GROUP_ONLY starts (ms > 0) or hides (ms == 0) the client's instance kick timer.
const (
	smsgRaidGroupOnly uint16 = 0x286
	kickTimerMs       uint32 = 60000
)

// armKickTimer delivers the milliseconds of every SMSG_RAID_GROUP_ONLY w receives.
func armKickTimer(w *client.WorldClient) (ch <-chan uint32, cancel func()) {
	c := make(chan uint32, 8)
	cancel = w.AddPacketHook(func(opcode uint16, data []byte) {
		if opcode != smsgRaidGroupOnly || len(data) < 4 {
			return
		}
		select {
		case c <- binary.LittleEndian.Uint32(data[:4]):
		default:
		}
	})
	return c, cancel
}

// relogArmed is ScenarioBot.Relog with the kick timer hook armed before the connection opens:
// the server sends the timer right after the login, before Relog returns.
func relogArmed(t *testing.T, bot *e2eharness.ScenarioBot) (timer <-chan uint32) {
	t.Helper()
	if err := bot.World.SendLogout(); err != nil {
		e2eharness.HarnessFailf(t, "%s logout: %v", bot.Name, err)
	}
	if err := bot.World.WaitForLogout(30 * time.Second); err != nil {
		e2eharness.Preconditionf(t, "%s did not log out: %v", bot.Name, err)
	}
	bot.Close()

	// A logon proof read can time out under load; the harness's own login retries the same way.
	var auth *client.AuthClient
	var realms []client.RealmInfo
	var err error
	for attempt := 1; attempt <= 3; attempt++ {
		auth = client.NewAuthClient(bot.User, e2eharness.DefaultPassword)
		if realms, err = auth.Authenticate(e2eharness.AuthAddr); err == nil && len(realms) > 0 {
			break
		}
		time.Sleep(time.Duration(attempt) * 300 * time.Millisecond)
	}
	if err != nil || len(realms) == 0 {
		e2eharness.HarnessFailf(t, "%s relog auth: %d realms, err=%v", bot.Name, len(realms), err)
	}

	w := client.NewWorldClient(bot.User, auth.SessionKey(), func(string, ...interface{}) {})
	t.Cleanup(w.Close)
	w.SetCharRace(bot.Ident.Race)
	timer, _ = armKickTimer(w)
	// The server only lets a session log in characters it has listed.
	listed := make(chan struct{}, 1)
	w.OnCharList = func([]client.CharEnumEntry) {
		select {
		case listed <- struct{}{}:
		default:
		}
	}
	if err := w.Connect(realms[0].Address); err != nil {
		e2eharness.HarnessFailf(t, "%s relog connect: %v", bot.Name, err)
	}
	go func() { _ = w.Run() }()
	if err := w.WaitForSessionPhase(client.PhaseAuthed, 20*time.Second); err != nil {
		e2eharness.HarnessFailf(t, "%s relog world auth: %v", bot.Name, err)
	}
	for _, send := range []func() error{w.SendReadyForAccountDataTimes, w.SendRealmSplit, w.RequestCharList} {
		if err := send(); err != nil {
			e2eharness.HarnessFailf(t, "%s relog character list: %v", bot.Name, err)
		}
	}
	select {
	case <-listed:
	case <-time.After(15 * time.Second):
		e2eharness.HarnessFailf(t, "%s relog: no character list within 15s", bot.Name)
	}
	if err := w.LoginCharacter(bot.GUID); err != nil {
		e2eharness.HarnessFailf(t, "%s relog login: %v", bot.Name, err)
	}
	if err := w.WaitForLogin(60 * time.Second); err != nil {
		e2eharness.HarnessFailf(t, "%s relog login: %v", bot.Name, err)
	}
	bot.Session = &e2eharness.Session{World: w, GUID: bot.GUID, Name: bot.Name, User: bot.User}
	return timer
}

// Logging out while the instance kick timer runs must keep the player in the instance with
// the timer running again. Unfixed, the logout itself moves them to the graveyard.
// Issue: https://github.com/azerothcore/azerothcore-wotlk/issues/19515
func TestAC_19515_RelogKeepsKickTimer(t *testing.T) {
	meta.Begin(t, meta.TestMeta{
		Tags:     []string{"med", "instance", "issue", "multi_bot", "serial"},
		Runtime:  "med",
		Issue:    19515,
		Category: "instances/bind_reset",
	})

	// The party disbands and nobody else is inside: the relog must not cancel the timer.
	t.Run("Alone", func(t *testing.T) {
		bots := e2eharness.NewScenario(t, e2eharness.ScenarioOpts{Prefix: "KickAl", Count: 2, Level: 80})
		leaver, mate := bots[0], bots[1]
		e2eharness.FormParty(t, leaver, mate)
		leaver.Teleport(t, stockadeInterior.X, stockadeInterior.Y, stockadeInterior.Z, stockadeInterior.Map)
		relogDuringKickTimer(t, leaver, mate)
	})
	// The rest of the party stays inside: the login must not eject the former member.
	t.Run("PartyInside", func(t *testing.T) {
		bots := e2eharness.NewScenario(t, e2eharness.ScenarioOpts{Prefix: "KickPt", Count: 3, Level: 80})
		leader, mate, leaver := bots[0], bots[1], bots[2]
		partyInStockadeForRitual(t, leader, mate, leaver)
		// GMs don't count as players inside.
		for _, b := range []*e2eharness.ScenarioBot{leader, mate} {
			b.GM(t, ".gm off")
			b.FlushWorld(t)
		}
		relogDuringKickTimer(t, leaver, leader)
	})
}

// relogDuringKickTimer has leaver, inside the Stockade, leave the party and relog, then lets
// inviter take them back. The new session must get a full timer, and the re-invite must hide
// it, which the server does only if leaver is still in the copy they are bound to.
func relogDuringKickTimer(t *testing.T, leaver, inviter *e2eharness.ScenarioBot) {
	t.Helper()
	if _, _, _, m := leaver.Pos(); m != stockadeInterior.Map {
		e2eharness.Preconditionf(t, "%s not on Stockade map %d (got %d)", leaver.Name, stockadeInterior.Map, m)
	}
	// GMs never get the timer; the relog keeps GM mode off.
	leaver.GM(t, ".gm off")
	leaver.FlushWorld(t)

	started, cancelStarted := armKickTimer(leaver.World)
	defer cancelStarted()
	leaver.LeaveGroup(t)
	select {
	case ms := <-started:
		if ms != kickTimerMs {
			e2eharness.Preconditionf(t, "%s kick timer is %d ms after leaving the party, want %d", leaver.Name, ms, kickTimerMs)
		}
	case <-time.After(10 * time.Second):
		e2eharness.Preconditionf(t, "%s got no kick timer within 10s of leaving the party", leaver.Name)
	}

	leaver.CombatStop(t) // combat refuses the logout
	timer := relogArmed(t, leaver)
	if _, _, _, m := leaver.Pos(); m != stockadeInterior.Map {
		e2eharness.ConfirmedBugf(t, 19515, "%s logged out during the kick timer and logged in on map %d, want Stockade map %d",
			leaver.Name, m, stockadeInterior.Map)
	}

	select {
	case ms := <-timer:
		if ms != kickTimerMs {
			e2eharness.ConfirmedBugf(t, 19515, "%s kick timer restarted at %d ms after the relog, want %d", leaver.Name, ms, kickTimerMs)
		}
	case <-time.After(10 * time.Second):
		e2eharness.ConfirmedBugf(t, 19515, "%s got no kick timer within 10s of the relog", leaver.Name)
	}

	e2eharness.FormParty(t, inviter, leaver)
	select {
	case ms := <-timer:
		if ms != 0 {
			e2eharness.Assertf(t, "%s got a %d ms kick timer on re-invite, want it hidden", leaver.Name, ms)
		}
	case <-time.After(10 * time.Second):
		e2eharness.Assertf(t, "%s kick timer still running 10s after the re-invite", leaver.Name)
	}
	if _, _, _, m := leaver.Pos(); m != stockadeInterior.Map {
		e2eharness.ConfirmedBugf(t, 19515, "%s is on map %d after the re-invite, want Stockade map %d", leaver.Name, m, stockadeInterior.Map)
	}
	leaver.AssertWorldAlive(t)
	t.Logf("PASS #19515 %s kept the instance and the kick timer over a relog", leaver.Name)
}

// BIND-05: character_instance row present after instance map enter + save.
func TestBind_CharacterInstanceAfterEnter(t *testing.T) {
	meta.Begin(t, meta.TestMeta{Tags: []string{"med", "instance"}, Runtime: "med", Category: "instances/bind_reset"})

	bot := e2eharness.NewSolo(t, e2eharness.ScenarioOpts{Prefix: "BindDB", Level: 80})
	bot.Teleport(t, stockadeInterior.X, stockadeInterior.Y, stockadeInterior.Z, stockadeInterior.Map)
	_, _, _, m := bot.Pos()
	if m != stockadeInterior.Map {
		e2eharness.Preconditionf(t, "expected Stockade map %d after .go xyz, got %d", stockadeInterior.Map, m)
	}
	bot.Save(t)
	var n int
	var lastErr error
	deadline := time.Now().Add(5 * time.Second)
	for time.Now().Before(deadline) {
		lastErr = bot.CharDB.QueryRow(
			`SELECT COUNT(*) FROM character_instance WHERE guid=?`, bot.GUID,
		).Scan(&n)
		if lastErr == nil && n > 0 {
			break
		}
		time.Sleep(50 * time.Millisecond)
	}
	if lastErr != nil {
		e2eharness.HarnessFailf(t, "character_instance query: %v", lastErr)
	}
	if n <= 0 {
		e2eharness.Assertf(t, "expected character_instance row after Stockade enter+save, got count=%d map=%d", n, m)
	}
	bot.AssertWorldAlive(t)
	t.Logf("PASS character_instance rows=%d map=%d", n, m)
}
