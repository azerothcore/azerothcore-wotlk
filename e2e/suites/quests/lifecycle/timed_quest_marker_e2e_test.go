//go:build e2e

package lifecycle_test

import (
	"encoding/binary"
	"fmt"
	"testing"
	"time"

	_ "github.com/go-sql-driver/mysql"

	"github.com/azerothcore/AzerothGhost/e2e/e2eharness"
	"github.com/azerothcore/azerothcore-wotlk/e2e/internal/meta"
)

const (
	questALessonToLearn  uint32 = 26
	questTrialOfTheLake  uint32 = 29
	questTheKesselRun    uint32 = 9663
	creatureDendrite     uint32 = 11802
	cmsgQuestgiverStatus uint16 = 0x182 // CMSG_QUESTGIVER_STATUS_QUERY
	smsgQuestgiverStatus uint16 = 0x183 // SMSG_QUESTGIVER_STATUS
	cmsgQuestlogRemove   uint16 = 0x194 // CMSG_QUESTLOG_REMOVE_QUEST

	dialogStatusNone      uint8 = 0
	dialogStatusAvailable uint8 = 8
)

// A player can hold one timed quest at a time, so a quest giver whose only offer is
// another timed quest has nothing to give while one runs: the gossip menu already
// leaves it out, and the "!" over the giver must go too.
// Issue: https://github.com/azerothcore/azerothcore-wotlk/issues/14637
//
// A Night Elf druid with A Lesson to Learn turned in has exactly one offer at
// Dendrite Starblaze, the timed Trial of the Lake. His marker is read from
// SMSG_QUESTGIVER_STATUS before, during and after a running Kessel Run, which is
// abandoned through CMSG_QUESTLOG_REMOVE_QUEST like the client does.
func TestAC_14637_TimedQuestHidesOtherTimedMarker(t *testing.T) {
	meta.Begin(t, meta.TestMeta{
		Tags:     []string{"short", "quests", "issue", "serial"},
		Runtime:  "short",
		Issue:    14637,
		Category: "quests/lifecycle",
	})

	bot := e2eharness.NewSolo(t, e2eharness.ScenarioOpts{
		Prefix: "Timed",
		Race:   e2eharness.RaceNightElf,
		Class:  e2eharness.ClassDruid,
		Level:  16,
	})
	bot.TeleportPad(t, e2eharness.PackagePad(t))

	bot.GM(t, fmt.Sprintf(".quest add %d", questALessonToLearn))
	bot.GM(t, fmt.Sprintf(".quest complete %d", questALessonToLearn))
	bot.GM(t, fmt.Sprintf(".quest reward %d", questALessonToLearn))
	if !waitQuestRewarded(t, bot, questALessonToLearn, 10*time.Second) {
		e2eharness.Preconditionf(t, "quest %d was not rewarded by GM setup", questALessonToLearn)
	}

	dendriteGUID := bot.Spawn(t, creatureDendrite, 10*time.Second)
	bot.FlushWorld(t)

	if status := questgiverStatus(t, bot, dendriteGUID); status != dialogStatusAvailable {
		e2eharness.Preconditionf(t, "Dendrite shows status=%d before any timed quest; want %d (quest %d available)",
			status, dialogStatusAvailable, questTrialOfTheLake)
	}

	bot.GM(t, fmt.Sprintf(".quest add %d", questTheKesselRun))
	bot.FlushWorld(t)
	// .save is throttled to once per 20s on accounts without RBAC "save without delay";
	// the logout save in Relog always runs, and login reloads the running timer.
	bot.Relog(t)
	if _, inLog := bot.QuestStatus(t, questTheKesselRun); !inLog {
		e2eharness.Preconditionf(t, "timed quest %d was not added", questTheKesselRun)
	}

	if status := questgiverStatus(t, bot, dendriteGUID); status != dialogStatusNone {
		e2eharness.ConfirmedBugf(t, 14637,
			"Dendrite shows status=%d while timed quest %d runs; quest %d cannot be taken, want %d",
			status, questTheKesselRun, questTrialOfTheLake, dialogStatusNone)
	}

	// Kessel Run is the only quest in the fresh character's log, so it sits in slot 0.
	if err := bot.World.SendPacketRaw(cmsgQuestlogRemove, []byte{0}); err != nil {
		e2eharness.HarnessFailf(t, "abandon quest %d: %v", questTheKesselRun, err)
	}
	bot.FlushWorld(t)

	if status := questgiverStatus(t, bot, dendriteGUID); status != dialogStatusAvailable {
		e2eharness.Assertf(t, "Dendrite shows status=%d after abandoning quest %d from slot 0; want %d",
			status, questTheKesselRun, dialogStatusAvailable)
	}
	t.Logf("PASS Dendrite hides quest %d only while timed quest %d runs", questTrialOfTheLake, questTheKesselRun)
}

// questgiverStatus asks for one quest giver's marker. The harness has no dispatch case
// for SMSG_QUESTGIVER_STATUS, so it is read through a raw packet hook: guid, then status.
func questgiverStatus(t *testing.T, bot *e2eharness.ScenarioBot, guid uint64) uint8 {
	t.Helper()

	got := make(chan uint8, 1)
	cancel := bot.World.AddPacketHook(func(opcode uint16, data []byte) {
		if opcode != smsgQuestgiverStatus || len(data) < 9 || binary.LittleEndian.Uint64(data[:8]) != guid {
			return
		}
		select {
		case got <- data[8]:
		default:
		}
	})
	defer cancel()

	query := make([]byte, 8)
	binary.LittleEndian.PutUint64(query, guid)
	if err := bot.World.SendPacketRaw(cmsgQuestgiverStatus, query); err != nil {
		e2eharness.HarnessFailf(t, "questgiver status query %#x: %v", guid, err)
	}

	select {
	case status := <-got:
		t.Logf("questgiver %#x status=%d", guid, status)
		return status
	case <-time.After(10 * time.Second):
		e2eharness.HarnessFailf(t, "no SMSG_QUESTGIVER_STATUS for %#x within 10s", guid)
	}
	return 0
}
