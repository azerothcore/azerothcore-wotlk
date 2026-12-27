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
	questDonationOfWool    uint32 = 7791 // RewardFactionFlags 1, SpecialFlags 64 (no spillover)
	questBountyOnMurlocs   uint32 = 46   // RewardFactionFlags 1
	questTheKillingFields  uint32 = 9    // RewardFactionFlags 0
	creatureClavicus       uint32 = 14722
	creatureGuardThomas    uint32 = 261
	creatureFarmerSaldean  uint32 = 233
	factionStormwind       uint32 = 72
	cmsgQuestQuery         uint16 = 0x05C // CMSG_QUEST_QUERY
	smsgQuestQueryResponse uint16 = 0x05D // SMSG_QUEST_QUERY_RESPONSE
	cmsgRequestReward      uint16 = 0x18C // CMSG_QUESTGIVER_REQUEST_REWARD
	smsgOfferReward        uint16 = 0x18D // SMSG_QUESTGIVER_OFFER_REWARD
)

// shownReputation is what a quest message tells the client about the reputation reward.
type shownReputation struct {
	mask    uint32 // bit i: list reward faction i without its allies
	faction uint32 // first reward faction
}

// The client adds the allies of a reward faction to the quest's reputation rewards, unless
// the message sets the bit of that faction. The default 3.3.5a interface never shows that
// list, but addons read it with GetQuestLogRewardFactionInfo. The mask is
// quest_template.RewardFactionFlags, captured from the original server: set for the Stormwind
// reputation of A Donation of Wool and Bounty on Murlocs, empty for The Killing Fields. It must
// reach the client in the quest info and in the reward window. The quest details window is
// not driven; unit tests cover it.
// Issue: https://github.com/azerothcore/azerothcore-wotlk/issues/29381
func TestAC_29381_QuestReputationMask(t *testing.T) {
	meta.Begin(t, meta.TestMeta{
		Tags:     []string{"short", "quests", "issue", "serial"},
		Runtime:  "short",
		Issue:    29381,
		Category: "quests/lifecycle",
	})

	bot := e2eharness.NewSolo(t, e2eharness.ScenarioOpts{
		Prefix: "RepMask",
		Race:   e2eharness.RaceHuman,
		Class:  e2eharness.ClassWarrior,
		Level:  20,
	})
	bot.TeleportPad(t, e2eharness.PackagePad(t))

	tests := []struct {
		name     string
		questID  uint32
		giver    uint32
		wantMask uint32
	}{
		{"MarkedHandIn", questDonationOfWool, creatureClavicus, 1},
		{"MarkedQuest", questBountyOnMurlocs, creatureGuardThomas, 1},
		{"Unmarked", questTheKillingFields, creatureFarmerSaldean, 0},
	}
	for _, tc := range tests {
		// Spawned on the parent test: the cleanup needs the world DB handle, which the harness
		// closes with the test that opened it.
		giverGUID := bot.Spawn(t, tc.giver, 10*time.Second)
		t.Run(tc.name, func(t *testing.T) {
			bot.GM(t, fmt.Sprintf(".quest add %d", tc.questID))
			bot.GM(t, fmt.Sprintf(".quest complete %d", tc.questID))
			bot.FlushWorld(t)

			assertReputationMask(t, "quest info", tc.questID, questInfoReputation(t, bot, tc.questID), tc.wantMask)
			assertReputationMask(t, "reward window", tc.questID,
				rewardWindowReputation(t, bot, giverGUID, tc.questID), tc.wantMask)
			t.Logf("PASS quest %d sends reputation mask %#x in quest info and reward window", tc.questID, tc.wantMask)
		})
	}
}

func assertReputationMask(t *testing.T, message string, questID uint32, got shownReputation, want uint32) {
	t.Helper()
	t.Logf("quest %d %s: mask=%#x faction=%d", questID, message, got.mask, got.faction)
	// Also proves that the message was read at the right offset.
	if got.faction != factionStormwind {
		e2eharness.Preconditionf(t, "quest %d %s has reward faction %d, want Stormwind (%d)",
			questID, message, got.faction, factionStormwind)
	}
	if got.mask != want {
		e2eharness.ConfirmedBugf(t, 29381, "quest %d %s has reputation mask %#x, want %#x",
			questID, message, got.mask, want)
	}
}

// questInfoReputation asks for the quest info, which GetQuestLogRewardFactionInfo reads from.
func questInfoReputation(t *testing.T, bot *e2eharness.ScenarioBot, questID uint32) shownReputation {
	t.Helper()

	query := binary.LittleEndian.AppendUint32(nil, questID)
	r := questMessage(t, bot, cmsgQuestQuery, query, smsgQuestQueryResponse, 0, questID)
	r.skip(25 * 4) // quest id to arena points
	shown := shownReputation{mask: r.uint32()}
	r.skip((4 + 6) * 8) // reward items and choices: id, count
	shown.faction = r.uint32()
	r.check(t)
	return shown
}

// rewardWindowReputation opens the reward window of a completed quest.
func rewardWindowReputation(t *testing.T, bot *e2eharness.ScenarioBot, giverGUID uint64, questID uint32) shownReputation {
	t.Helper()

	request := binary.LittleEndian.AppendUint64(nil, giverGUID)
	request = binary.LittleEndian.AppendUint32(request, questID)
	r := questMessage(t, bot, cmsgRequestReward, request, smsgOfferReward, 8, questID)
	r.skip(8 + 4) // quest giver, quest id
	r.skipString()
	r.skipString()
	r.skip(1 + 4 + 4)            // auto finish, flags, suggested players
	r.skip(int(r.uint32()) * 8)  // emotes: delay, id
	r.skip(int(r.uint32()) * 12) // choices: id, count, display
	r.skip(int(r.uint32()) * 12) // items: id, count, display
	r.skip(10 * 4)               // money to arena points
	shown := shownReputation{mask: r.uint32(), faction: r.uint32()}
	r.check(t)
	return shown
}

// questMessage sends a request and returns the answer for the quest, whose id is at idOffset.
// The harness does not decode either answer, so they are read through a raw packet hook.
func questMessage(t *testing.T, bot *e2eharness.ScenarioBot, request uint16, body []byte,
	answer uint16, idOffset int, questID uint32) *questReader {
	t.Helper()

	got := make(chan []byte, 1)
	cancel := bot.World.AddPacketHook(func(opcode uint16, data []byte) {
		if opcode != answer || len(data) < idOffset+4 || binary.LittleEndian.Uint32(data[idOffset:]) != questID {
			return
		}
		select {
		case got <- append([]byte(nil), data...):
		default:
		}
	})
	defer cancel()

	if err := bot.World.SendPacketRaw(request, body); err != nil {
		e2eharness.HarnessFailf(t, "request %#x for quest %d: %v", request, questID, err)
	}

	select {
	case data := <-got:
		return &questReader{data: data}
	case <-time.After(10 * time.Second):
		e2eharness.Preconditionf(t, "no answer %#x for quest %d within 10s", answer, questID)
	}
	return nil
}

// questReader walks a quest message and remembers when it ran past the end.
type questReader struct {
	data  []byte
	short bool
}

func (r *questReader) skip(n int) {
	if n < 0 || n > len(r.data) {
		r.data, r.short = nil, true
		return
	}
	r.data = r.data[n:]
}

func (r *questReader) uint32() uint32 {
	if len(r.data) < 4 {
		r.data, r.short = nil, true
		return 0
	}
	v := binary.LittleEndian.Uint32(r.data)
	r.data = r.data[4:]
	return v
}

func (r *questReader) skipString() {
	for i, b := range r.data {
		if b == 0 {
			r.data = r.data[i+1:]
			return
		}
	}
	r.data, r.short = nil, true
}

func (r *questReader) check(t *testing.T) {
	t.Helper()
	if r.short {
		e2eharness.HarnessFailf(t, "quest message is shorter than expected")
	}
}
