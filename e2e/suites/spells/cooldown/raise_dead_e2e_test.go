//go:build e2e

package cooldown_test

import (
	"encoding/binary"
	"fmt"
	"sync"
	"testing"
	"time"

	_ "github.com/go-sql-driver/mysql"

	"github.com/azerothcore/AzerothGhost/client"
	"github.com/azerothcore/AzerothGhost/e2e/e2eharness"
	"github.com/azerothcore/azerothcore-wotlk/e2e/internal/meta"
)

const (
	spellMasterOfGhouls     = uint32(52143) // ghoul becomes a permanent pet (52150), Raise Dead -60s
	spellNightOfTheDead     = uint32(55623) // rank 2, Raise Dead -90s
	spellAcherusDeathcharge = uint32(48778) // mount aura; mounting unsummons the pet temporarily

	// 3 min Raise Dead category recovery, less Master of Ghouls and Night of the Dead.
	raiseDeadMasterCooldown = 30 * time.Second
)

// cooldownEventLog records SMSG_COOLDOWN_EVENT packets naming one spell on the bot.
type cooldownEventLog struct {
	mu    sync.Mutex
	times []time.Time
}

func watchCooldownEvents(t *testing.T, bot *e2eharness.ScenarioBot, spellID uint32) *cooldownEventLog {
	t.Helper()
	log := &cooldownEventLog{}
	cancel := bot.World.AddPacketHook(func(opcode uint16, data []byte) {
		if opcode != client.SmsgCooldownEvent || len(data) < 12 {
			return
		}
		if binary.LittleEndian.Uint32(data[0:4]) != spellID || binary.LittleEndian.Uint64(data[4:12]) != bot.GUID {
			return
		}
		log.mu.Lock()
		log.times = append(log.times, time.Now())
		log.mu.Unlock()
	})
	t.Cleanup(cancel)
	return log
}

func (l *cooldownEventLog) reset() {
	l.mu.Lock()
	l.times = nil
	l.mu.Unlock()
}

func (l *cooldownEventLog) count() int {
	l.mu.Lock()
	defer l.mu.Unlock()
	return len(l.times)
}

func (l *cooldownEventLog) wait(timeout time.Duration) (time.Time, bool) {
	deadline := time.Now().Add(timeout)
	for time.Now().Before(deadline) {
		l.mu.Lock()
		if len(l.times) > 0 {
			at := l.times[0]
			l.mu.Unlock()
			return at, true
		}
		l.mu.Unlock()
		time.Sleep(50 * time.Millisecond)
	}
	return time.Time{}, false
}

func pollUntil(timeout time.Duration, done func() bool) bool {
	deadline := time.Now().Add(timeout)
	for time.Now().Before(deadline) {
		if done() {
			return true
		}
		time.Sleep(50 * time.Millisecond)
	}
	return done()
}

func newRaiseDeadKnight(t *testing.T, prefix string, talents ...uint32) *e2eharness.ScenarioBot {
	t.Helper()
	bot := e2eharness.NewSolo(t, e2eharness.ScenarioOpts{
		Prefix:        prefix,
		Race:          e2eharness.RaceHuman,
		Class:         e2eharness.ClassDeathKnight,
		Level:         80,
		LearnAllClass: true,
	})
	bot.TeleportPad(t, e2eharness.PackagePad(t))
	bot.AddItem(t, e2eharness.ItemCorpseDust, 5)
	bot.Learn(t, e2eharness.SpellRaiseDead)
	for _, talent := range talents {
		bot.Learn(t, talent)
	}
	bot.CombatReady(t)
	return bot
}

// assertRaiseDeadNotReady checks the server still blocks Raise Dead, then clears the event log.
// A rejected cast sends its own cooldown event right after SMSG_CAST_FAILED; waiting for it keeps
// that event from landing in the log after the reset and passing for a later one.
func assertRaiseDeadNotReady(t *testing.T, bot *e2eharness.ScenarioBot, events *cooldownEventLog, when string) {
	t.Helper()
	time.Sleep(gcdWait)
	events.reset()
	res := bot.Cast(t, e2eharness.SpellRaiseDead, 0, 10*time.Second)
	if res.Success || res.FailReason != failNotReady {
		e2eharness.Assertf(t, "Raise Dead %s: success=%v reason=%s, want NOT_READY",
			when, res.Success, e2eharness.SpellFailReasonName(res.FailReason))
	}
	if _, ok := events.wait(5 * time.Second); !ok {
		e2eharness.HarnessFailf(t, "no cooldown event after the rejected Raise Dead %s", when)
	}
	events.reset()
}

// PR: https://github.com/azerothcore/azerothcore-wotlk/pull/28612
// Issue: https://github.com/azerothcore/azerothcore-wotlk/issues/25337
// Raise Dead starts its cooldown on an event that fires for the ghoul's summon spell. The client
// learns that Raise Dead's cooldown has started only from SMSG_COOLDOWN_EVENT for Raise Dead itself,
// which must arrive when the guardian ghoul dies.
func TestAC_25337_RaiseDeadCooldownStartsWhenGhoulDies(t *testing.T) {
	meta.Begin(t, meta.TestMeta{Tags: []string{"med", "spells", "issue"}, Runtime: "med", Issue: 25337, Category: "spells/cooldown"})

	bot := newRaiseDeadKnight(t, "CdGhoul", spellNightOfTheDead)
	events := watchCooldownEvents(t, bot, e2eharness.SpellRaiseDead)

	bot.CastMust(t, e2eharness.SpellRaiseDead, 0, 15*time.Second)
	ghoul := bot.WaitUnit(t, e2eharness.CreatureRisenGhoul, 10*time.Second)
	t.Cleanup(func() { bot.CleanupOwnedSummons(t) })
	if n := events.count(); n > 0 {
		e2eharness.Assertf(t, "%d Raise Dead cooldown events sent while the ghoul 0x%X is up", n, ghoul)
	}

	assertRaiseDeadNotReady(t, bot, events, "with the ghoul up")

	killedAt := time.Now()
	bot.DamageKill(t, []uint64{ghoul}, 100000, 10*time.Second)
	at, ok := events.wait(10 * time.Second)
	if !ok {
		e2eharness.ConfirmedBugf(t, 25337, "no SMSG_COOLDOWN_EVENT for Raise Dead after the ghoul 0x%X died", ghoul)
	}
	t.Logf("PASS Raise Dead cooldown event arrived %s after killing the guardian ghoul 0x%X", at.Sub(killedAt).Round(time.Millisecond), ghoul)
}

// PR: https://github.com/azerothcore/azerothcore-wotlk/pull/28612
// Issue: https://github.com/azerothcore/azerothcore-wotlk/issues/25337
// With Master of Ghouls the ghoul is a pet, which mounting unsummons and dismounting resummons.
// The resummoned ghoul must hold Raise Dead again: its death sends Raise Dead's cooldown event,
// and the server releases Raise Dead after the same 30s the client is told about.
func TestAC_25337_RaiseDeadCooldownAfterGhoulResummon(t *testing.T) {
	meta.Begin(t, meta.TestMeta{Tags: []string{"med", "spells", "issue"}, Runtime: "med", Issue: 25337, Category: "spells/cooldown"})

	bot := newRaiseDeadKnight(t, "CdGhRes", spellMasterOfGhouls, spellNightOfTheDead)
	events := watchCooldownEvents(t, bot, e2eharness.SpellRaiseDead)

	bot.CastMust(t, e2eharness.SpellRaiseDead, 0, 15*time.Second)
	first := bot.WaitPlayerPet(t, 10*time.Second)
	t.Cleanup(func() { bot.CleanupOwnedSummons(t) })

	_ = bot.World.SetTarget(bot.GUID)
	bot.GM(t, fmt.Sprintf(".aura %d", spellAcherusDeathcharge))
	if !pollUntil(10*time.Second, func() bool { return bot.World.GetObject(first) == nil }) {
		e2eharness.Preconditionf(t, "ghoul 0x%X was not unsummoned by the mount", first)
	}
	bot.GM(t, fmt.Sprintf(".unaura %d", spellAcherusDeathcharge))
	var pet uint64
	if !pollUntil(15*time.Second, func() bool {
		for _, ghoul := range bot.UnitsByEntry(40, e2eharness.CreatureRisenGhoul) {
			if ghoul.GUID != first {
				pet = ghoul.GUID
				return true
			}
		}
		return false
	}) {
		e2eharness.Preconditionf(t, "no ghoul resummoned within 15s of dismounting")
	}
	t.Logf("ghoul 0x%X resummoned as 0x%X after the mount", first, pet)

	assertRaiseDeadNotReady(t, bot, events, "with the resummoned ghoul up")

	bot.DamageKill(t, []uint64{pet}, 100000, 10*time.Second)
	diedAt, ok := events.wait(10 * time.Second)
	if !ok {
		e2eharness.ConfirmedBugf(t, 25337, "no SMSG_COOLDOWN_EVENT for Raise Dead after the resummoned ghoul 0x%X died", pet)
	}

	time.Sleep(time.Until(diedAt.Add(raiseDeadMasterCooldown - 5*time.Second)))
	assertRaiseDeadNotReady(t, bot, events, "5s before its cooldown ends")

	time.Sleep(time.Until(diedAt.Add(raiseDeadMasterCooldown + time.Second)))
	bot.CastMust(t, e2eharness.SpellRaiseDead, 0, 15*time.Second)
	t.Logf("PASS resummoned ghoul held Raise Dead; its death sent the event and freed Raise Dead after %s", raiseDeadMasterCooldown)
}
