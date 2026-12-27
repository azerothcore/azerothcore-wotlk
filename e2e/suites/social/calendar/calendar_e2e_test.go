//go:build e2e

package calendar_test

import (
	"bytes"
	"encoding/binary"
	"testing"
	"time"

	_ "github.com/go-sql-driver/mysql"

	"github.com/azerothcore/AzerothGhost/e2e/e2eharness"
	"github.com/azerothcore/azerothcore-wotlk/e2e/internal/meta"
)

const (
	issuePendingCount = 29383

	opGetCalendar      = 0x429 // CMSG_CALENDAR_GET_CALENDAR
	opAddEvent         = 0x42D // CMSG_CALENDAR_ADD_EVENT
	opUpdateEvent      = 0x42E // CMSG_CALENDAR_UPDATE_EVENT
	opRemoveEvent      = 0x42F // CMSG_CALENDAR_REMOVE_EVENT
	opEventRsvp        = 0x432 // CMSG_CALENDAR_EVENT_RSVP
	opSendCalendar     = 0x436 // SMSG_CALENDAR_SEND_CALENDAR
	opSendEvent        = 0x437 // SMSG_CALENDAR_SEND_EVENT
	opEventStatus      = 0x43C // SMSG_CALENDAR_EVENT_STATUS
	opInviteAlert      = 0x440 // SMSG_CALENDAR_EVENT_INVITE_ALERT
	opEventRemoved     = 0x443 // SMSG_CALENDAR_EVENT_REMOVED_ALERT
	opEventUpdated     = 0x444 // SMSG_CALENDAR_EVENT_UPDATED_ALERT
	opGetNumPending    = 0x447 // CMSG_CALENDAR_GET_NUM_PENDING
	opSendNumPending   = 0x448 // SMSG_CALENDAR_SEND_NUM_PENDING
	calendarReplyLimit = 5 * time.Second

	statusInvited   = uint8(0)  // CALENDAR_STATUS_INVITED
	statusConfirmed = uint8(3)  // CALENDAR_STATUS_CONFIRMED
	statusTentative = uint32(8) // CALENDAR_STATUS_TENTATIVE

	rankPlayer = uint8(0) // CALENDAR_RANK_PLAYER
	rankOwner  = uint8(2) // CALENDAR_RANK_OWNER

	flagAllAllowed    = uint32(0x01) // CALENDAR_FLAG_ALL_ALLOWED
	flagInvitesLocked = uint32(0x10) // CALENDAR_FLAG_INVITES_LOCKED

	eventTitle = "E2E pending count"
)

// arm listens for the next opcode on bot; the returned func waits for its payload.
func arm(t *testing.T, bot *e2eharness.ScenarioBot, opcode uint16) (wait func() []byte) {
	t.Helper()
	got := make(chan []byte, 1)
	cancel := bot.World.AddPacketHook(func(op uint16, data []byte) {
		if op != opcode {
			return
		}
		select {
		case got <- bytes.Clone(data):
		default:
		}
	})
	return func() []byte {
		t.Helper()
		defer cancel()
		select {
		case data := <-got:
			return data
		case <-time.After(calendarReplyLimit):
			e2eharness.HarnessFailf(t, "%s: no opcode 0x%X within %s", bot.Name, opcode, calendarReplyLimit)
			return nil
		}
	}
}

func send(t *testing.T, bot *e2eharness.ScenarioBot, opcode uint16, fields ...any) {
	t.Helper()
	buf := new(bytes.Buffer)
	for _, field := range fields {
		if text, ok := field.(string); ok {
			buf.WriteString(text)
			buf.WriteByte(0)
			continue
		}
		if err := binary.Write(buf, binary.LittleEndian, field); err != nil {
			e2eharness.HarnessFailf(t, "encode opcode 0x%X: %v", opcode, err)
		}
	}
	if err := bot.World.SendPacketRaw(opcode, buf.Bytes()); err != nil {
		e2eharness.HarnessFailf(t, "send opcode 0x%X: %v", opcode, err)
	}
}

func packGUID(guid uint64) []byte {
	out := []byte{0}
	for i := range 8 {
		if b := byte(guid >> (8 * i)); b != 0 {
			out[0] |= 1 << i
			out = append(out, b)
		}
	}
	return out
}

// packTime encodes a wall clock time the way ByteBuffer::ReadPackedTime reads it.
func packTime(at time.Time) uint32 {
	return uint32(at.Year()-2000)<<24 | uint32(at.Month()-1)<<20 | uint32(at.Day()-1)<<14 |
		uint32(at.Weekday())<<11 | uint32(at.Hour())<<6 | uint32(at.Minute())
}

// serverTime returns the server's wall clock, which it reads event times in. bot must have an empty calendar.
func serverTime(t *testing.T, bot *e2eharness.ScenarioBot) time.Time {
	t.Helper()
	wait := arm(t, bot, opSendCalendar)
	send(t, bot, opGetCalendar)
	data := wait()

	// invite count, event count, Unix time, packed local time
	if len(data) < 4*4 {
		e2eharness.HarnessFailf(t, "short calendar reply: % X", data)
	}
	if binary.LittleEndian.Uint64(data) != 0 {
		e2eharness.Preconditionf(t, "%s: calendar is not empty", bot.Name)
	}
	packed := binary.LittleEndian.Uint32(data[12:])
	return time.Date(int(packed>>24&0x1F)+2000, time.Month(packed>>20&0xF)+1, int(packed>>14&0x3F)+1,
		int(packed>>6&0x1F), int(packed&0x3F), 0, 0, time.UTC)
}

// numPending asks for the count the client uses to light up the calendar button at login.
func numPending(t *testing.T, bot *e2eharness.ScenarioBot) uint32 {
	t.Helper()
	wait := arm(t, bot, opSendNumPending)
	send(t, bot, opGetNumPending)
	data := wait()
	if len(data) < 4 {
		e2eharness.HarnessFailf(t, "short pending count reply: % X", data)
	}
	return binary.LittleEndian.Uint32(data)
}

// createEvent has owner create an event that invites guest, and returns the event id and guest's invite id.
func createEvent(t *testing.T, owner, guest *e2eharness.ScenarioBot, at time.Time) (eventID, inviteID uint64) {
	t.Helper()
	waitAlert := arm(t, guest, opInviteAlert)
	waitCreated := arm(t, owner, opSendEvent) // sent last, once the event is stored
	send(t, owner, opAddEvent,
		eventTitle, "", uint8(4), uint8(0), uint32(100), int32(-1), // other, never repeats, max invites, no dungeon
		packTime(at), packTime(at), flagAllAllowed, uint32(2),
		packGUID(owner.GUID), statusConfirmed, rankOwner,
		packGUID(guest.GUID), statusInvited, rankPlayer)
	alert := waitAlert()
	waitCreated()

	// event id, title, time, flags, type, dungeon, invite id
	inviteAt := 8 + len(eventTitle) + 1 + 4*4
	if len(alert) < inviteAt+8 {
		e2eharness.HarnessFailf(t, "short invite alert: % X", alert)
	}
	return binary.LittleEndian.Uint64(alert), binary.LittleEndian.Uint64(alert[inviteAt:])
}

// updateEvent has owner change the event's time and flags, and waits until guest is told.
func updateEvent(t *testing.T, owner, guest *e2eharness.ScenarioBot, eventID uint64, at time.Time, flags uint32) {
	t.Helper()
	wait := arm(t, guest, opEventUpdated)
	send(t, owner, opUpdateEvent, eventID, uint64(0),
		eventTitle, "", uint8(4), uint8(0), uint32(100), int32(-1),
		packTime(at), packTime(at), flags)
	wait()
}

// Issue: https://github.com/azerothcore/azerothcore-wotlk/issues/29383
//
// The pending count lights up the calendar button at login. Only an unanswered invite to an upcoming,
// unlocked event needs an answer; tentative answers and locked or past events must not count.
func TestAC_29383_PendingCountOnlyOpenInvites(t *testing.T) {
	meta.Begin(t, meta.TestMeta{
		Tags:     []string{"short", "issue", "multi_bot"},
		Runtime:  "short",
		Category: "social/calendar",
		Issue:    issuePendingCount,
	})

	bots := e2eharness.NewScenario(t, e2eharness.ScenarioOpts{
		Prefix: "CalPend",
		Bots: []e2eharness.BotSpec{
			{Role: "owner", Race: e2eharness.RaceHuman, Class: e2eharness.ClassWarrior, Level: 20},
			{Role: "guest", Race: e2eharness.RaceHuman, Class: e2eharness.ClassWarrior, Level: 20},
		},
	})
	owner := e2eharness.ByRole(t, bots, "owner")
	guest := e2eharness.ByRole(t, bots, "guest")

	if got := numPending(t, guest); got != 0 {
		e2eharness.Preconditionf(t, "new character already has %d pending invites", got)
	}

	// Set by the server's clock, so the test machine's time zone doesn't matter.
	// The server refuses events over a day old.
	now := serverTime(t, guest)
	future := now.AddDate(0, 0, 7)
	past := now.Add(-12 * time.Hour)

	eventID, inviteID := createEvent(t, owner, guest, future)
	t.Cleanup(func() {
		wait := arm(t, owner, opEventRemoved)
		send(t, owner, opRemoveEvent, eventID, uint64(0), uint32(0))
		wait()
	})
	t.Logf("event=%d invite=%d guest=%d", eventID, inviteID, guest.GUID)

	// The invite must count while it is open, or the zero counts below would prove nothing.
	if got := numPending(t, guest); got != 1 {
		e2eharness.Assertf(t, "unanswered invite to an upcoming event: pending = %d, want 1", got)
	}

	t.Run("locked", func(t *testing.T) {
		updateEvent(t, owner, guest, eventID, future, flagAllAllowed|flagInvitesLocked)
		if got := numPending(t, guest); got != 0 {
			e2eharness.ConfirmedBugf(t, issuePendingCount, "invite to a locked event: pending = %d, want 0", got)
		}
	})

	t.Run("past", func(t *testing.T) {
		updateEvent(t, owner, guest, eventID, past, flagAllAllowed)
		if got := numPending(t, guest); got != 0 {
			e2eharness.ConfirmedBugf(t, issuePendingCount, "invite to a past event: pending = %d, want 0", got)
		}
	})

	t.Run("reopened", func(t *testing.T) {
		updateEvent(t, owner, guest, eventID, future, flagAllAllowed)
		if got := numPending(t, guest); got != 1 {
			e2eharness.Assertf(t, "invite to a reopened event: pending = %d, want 1", got)
		}
	})

	t.Run("tentative", func(t *testing.T) {
		wait := arm(t, guest, opEventStatus)
		send(t, guest, opEventRsvp, eventID, inviteID, statusTentative)
		wait()
		guest.Relog(t) // the client asks at login
		if got := numPending(t, guest); got != 0 {
			e2eharness.ConfirmedBugf(t, issuePendingCount, "invite answered Tentative: pending = %d, want 0", got)
		}
	})

	if !t.Failed() {
		t.Logf("PASS only the open invite counted as pending")
	}
}
