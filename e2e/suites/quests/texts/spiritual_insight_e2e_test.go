//go:build e2e

package texts_test

import (
	"bytes"
	"encoding/binary"
	"fmt"
	"testing"
	"time"

	_ "github.com/go-sql-driver/mysql"

	"github.com/azerothcore/AzerothGhost/client"
	"github.com/azerothcore/AzerothGhost/e2e/e2eharness"
	"github.com/azerothcore/azerothcore-wotlk/e2e/internal/meta"
)

const (
	questSpiritualInsight uint32 = 12028
	itemSpiritualIncense  uint32 = 35907 // the quest's start item, sends the spirit on taxi path 811
	spellSpiritualIncense uint32 = 47190
	npcToaluu             uint32 = 26595

	cmsgUseItem           uint16  = 0x0AB
	chatMsgMonsterWhisper uint8   = 0x0F
	toaluuX, toaluuY      float32 = 2740.16, 881.92
	toaluuZ               float32 = 6.69
	mapNorthrend          uint32  = 571
	flightWhisperTimeout          = 3 * time.Minute
)

// Spoken in this order at the path's event nodes, 17604 to 17609.
var flightBroadcastTexts = []uint32{25811, 25813, 25815, 25817, 25818, 25819}

type monsterWhisper struct {
	sender uint64
	name   string
	text   string
}

// Issue: https://github.com/azerothcore/azerothcore-wotlk/issues/27876
// Using Toalu'u's Spiritual Incense sends the spirit on its flight, and Toalu'u the Mystic
// whispers the player six times on the way. Each whisper comes from Toalu'u's own creature,
// so the client gets his name and text in its locale, not from the transform NPC under a
// hardcoded English name. The harness logs in as enUS only, so the oracle is the sender.
func TestAC_27876_SpiritualInsightWhispersFromToaluu(t *testing.T) {
	meta.Begin(t, meta.TestMeta{
		Tags:     []string{"med", "quests", "issue"},
		Runtime:  "med",
		Issue:    27876,
		Category: "quests/texts",
	})

	worldDB, err := e2eharness.OpenWorldDB()
	if err != nil {
		e2eharness.HarnessFailf(t, "open world DB: %v", err)
	}
	defer worldDB.Close()
	wantTexts := make([]string, len(flightBroadcastTexts))
	for i, id := range flightBroadcastTexts {
		if err := worldDB.QueryRow(`SELECT MaleText FROM broadcast_text WHERE ID = ?`, id).Scan(&wantTexts[i]); err != nil {
			e2eharness.Preconditionf(t, "broadcast_text %d: %v", id, err)
		}
	}
	var wantName string
	if err := worldDB.QueryRow(`SELECT name FROM creature_template WHERE entry = ?`, npcToaluu).Scan(&wantName); err != nil {
		e2eharness.Preconditionf(t, "creature_template %d: %v", npcToaluu, err)
	}

	bot := e2eharness.NewSolo(t, e2eharness.ScenarioOpts{
		Prefix: "SpInsi",
		Race:   e2eharness.RaceHuman,
		Class:  e2eharness.ClassWarrior,
		Level:  80,
	})
	bot.Teleport(t, toaluuX, toaluuY, toaluuZ, mapNorthrend)
	e2eharness.AddQuest(t, bot.World, questSpiritualInsight)
	// The quest and its incense are read from the character DB, which a logout always writes.
	bot.Relog(t)
	if status, ok := bot.QuestStatus(t, questSpiritualInsight); !ok || status != e2eharness.QuestStatusIncomplete {
		e2eharness.Preconditionf(t, "quest %d not taken: status=%d found=%v", questSpiritualInsight, status, ok)
	}
	incenseGUID, incenseSlot := spiritualIncense(t, bot)

	whispers := make(chan monsterWhisper, 16)
	cancelChat := bot.World.AddPacketHook(func(opcode uint16, data []byte) {
		if opcode != client.SmsgMessageChat {
			return
		}
		if w, ok := parseMonsterWhisper(data); ok {
			select {
			case whispers <- w:
			default:
			}
		}
	})
	defer cancelChat()

	useIncense(t, bot, incenseGUID, incenseSlot)
	t.Logf("used Toalu'u's Spiritual Incense (spell %d), waiting for the flight whispers", spellSpiritualIncense)

	deadline := time.After(flightWhisperTimeout)
	for i, want := range wantTexts {
		var got monsterWhisper
		select {
		case got = <-whispers:
		case <-deadline:
			e2eharness.Assertf(t, "got %d of %d flight whispers within %s", i, len(wantTexts), flightWhisperTimeout)
		}
		entry := creatureEntry(got.sender)
		t.Logf("whisper %d: sender=0x%X entry=%d name=%q text=%q", i, got.sender, entry, got.name, got.text)
		if entry != npcToaluu || got.name != wantName {
			e2eharness.ConfirmedBugf(t, 27876, "flight whisper %d came from entry %d named %q, want Toalu'u the Mystic (%d, %q)",
				i, entry, got.name, npcToaluu, wantName)
		}
		if got.text != want {
			e2eharness.Assertf(t, "flight whisper %d text %q, want broadcast_text %d %q", i, got.text, flightBroadcastTexts[i], want)
		}
	}
	t.Logf("PASS AC#27876 Toalu'u the Mystic whispered all %d Spiritual Insight flight lines himself", len(wantTexts))
}

// spiritualIncense reads the incense's item guid and backpack slot from the character DB.
func spiritualIncense(t *testing.T, bot *e2eharness.ScenarioBot) (guid uint64, slot uint8) {
	t.Helper()
	var low, bag uint32
	err := bot.CharDB.QueryRow(`
		SELECT ci.item, ci.bag, ci.slot FROM character_inventory ci
		INNER JOIN item_instance ii ON ii.guid = ci.item
		WHERE ci.guid = ? AND ii.itemEntry = ?`, bot.GUID, itemSpiritualIncense).Scan(&low, &bag, &slot)
	if err != nil {
		e2eharness.Preconditionf(t, "Toalu'u's Spiritual Incense (%d) from quest %d not in CharDB after relog: %v",
			itemSpiritualIncense, questSpiritualInsight, err)
	}
	if bag != 0 {
		e2eharness.Preconditionf(t, "Toalu'u's Spiritual Incense is in bag %d, not the backpack", bag)
	}
	return e2eharness.ItemGUID(low), slot
}

// useIncense sends CMSG_USE_ITEM for the backpack incense on the player itself.
func useIncense(t *testing.T, bot *e2eharness.ScenarioBot, itemGUID uint64, slot uint8) {
	t.Helper()
	buf := new(bytes.Buffer)
	buf.Write([]byte{255, slot, 1}) // INVENTORY_SLOT_BAG_0, slot, cast count
	_ = binary.Write(buf, binary.LittleEndian, spellSpiritualIncense)
	_ = binary.Write(buf, binary.LittleEndian, itemGUID)
	_ = binary.Write(buf, binary.LittleEndian, uint32(0)) // glyph index
	buf.WriteByte(0)                                      // cast flags
	_ = binary.Write(buf, binary.LittleEndian, uint32(0)) // TARGET_FLAG_NONE: self
	if err := bot.World.SendPacketRaw(cmsgUseItem, buf.Bytes()); err != nil {
		e2eharness.HarnessFailf(t, "CMSG_USE_ITEM Toalu'u's Spiritual Incense: %v", err)
	}
}

// parseMonsterWhisper decodes a CHAT_MSG_MONSTER_WHISPER SMSG_MESSAGECHAT sent to a player.
func parseMonsterWhisper(data []byte) (w monsterWhisper, ok bool) {
	r := bytes.NewReader(data)
	var head struct {
		Type     uint8
		Language int32
		Sender   uint64
		Flags    uint32
	}
	if binary.Read(r, binary.LittleEndian, &head) != nil || head.Type != chatMsgMonsterWhisper {
		return w, false
	}
	name, err := readSizedString(r)
	if err != nil {
		return w, false
	}
	var receiver uint64
	if binary.Read(r, binary.LittleEndian, &receiver) != nil {
		return w, false
	}
	text, err := readSizedString(r)
	if err != nil {
		return w, false
	}
	return monsterWhisper{sender: head.Sender, name: name, text: text}, true
}

// readSizedString reads a uint32 length (NUL included) followed by that many bytes.
func readSizedString(r *bytes.Reader) (string, error) {
	var n uint32
	if err := binary.Read(r, binary.LittleEndian, &n); err != nil {
		return "", err
	}
	if n == 0 || int(n) > r.Len() {
		return "", fmt.Errorf("bad string length %d", n)
	}
	b := make([]byte, n)
	if _, err := r.Read(b); err != nil {
		return "", err
	}
	return string(bytes.TrimRight(b, "\x00")), nil
}

// creatureEntry extracts the entry from a 3.3.5 creature GUID (high 0xF130).
func creatureEntry(guid uint64) uint32 {
	if guid>>48 != 0xF130 {
		return 0
	}
	return uint32(guid>>24) & 0xFFFFFF
}
