//go:build e2e

package objectives_test

import (
	"bytes"
	"encoding/binary"
	"fmt"
	"io"
	"testing"
	"time"

	_ "github.com/go-sql-driver/mysql"

	"github.com/azerothcore/AzerothGhost/client"
	"github.com/azerothcore/AzerothGhost/e2e/e2eharness"
	"github.com/azerothcore/azerothcore-wotlk/e2e/internal/meta"
)

const (
	questRaptorCaptor     uint32 = 11146
	itemSturdyRope        uint32 = 33069 // the quest's start item, casts Capture Raptor
	spellCaptureRaptor    uint32 = 42325 // 2s channel, triggers Complete Raptor Capture (44875) every 0.5s
	npcRaptorCredit       uint32 = 23727 // Invis Raptor Credit, the quest's kill objective
	npcBloodfenRaptor     uint32 = 4351
	npcBloodfenScreecher  uint32 = 4352
	spellBonfiresBlessing uint32 = 45444

	cmsgUseItem            uint16 = 0x0AB
	smsgQuestupdateAddKill uint16 = 0x199
	targetFlagUnit         uint32 = 0x0002

	// Complete Raptor Capture first lands on the channel's first tick, 500ms after it starts.
	// A credit sooner than this came from the rope hitting, not from the capture completing.
	minCaptureDelay = 300 * time.Millisecond
)

type ropeCast struct {
	failed bool
	reason uint8
	at     time.Time
}

// Issue: https://github.com/azerothcore/azerothcore-wotlk/issues/28899
// Sturdy Rope used on a Bloodfen Raptor or Bloodfen Screecher under 20% health captures it:
// the raptor despawns and Raptors Captured goes up by exactly one, once the capture
// completes rather than when the rope first hits.
func TestAC_28899_RaptorCaptorCreditOnCapture(t *testing.T) {
	meta.Begin(t, meta.TestMeta{
		Tags:     []string{"med", "quests", "issue"},
		Runtime:  "med",
		Issue:    28899,
		Category: "quests/objectives",
	})

	bot := e2eharness.NewSolo(t, e2eharness.ScenarioOpts{
		Prefix: "RapCap",
		Race:   e2eharness.RaceHuman,
		Class:  e2eharness.ClassWarrior,
		Level:  80,
	})
	bot.TeleportPad(t, e2eharness.PackagePad(t))
	bot.GM(t, ".gm on")
	e2eharness.AddQuest(t, bot.World, questRaptorCaptor)
	// The quest and its rope are read from the character DB, which a logout always writes
	// (`.save` depends on the realm's RBAC setup).
	bot.Relog(t)
	if status, ok := bot.QuestStatus(t, questRaptorCaptor); !ok || status != e2eharness.QuestStatusIncomplete {
		e2eharness.Preconditionf(t, "quest %d not taken: status=%d found=%v", questRaptorCaptor, status, ok)
	}
	ropeGUID, ropeSlot := sturdyRope(t, bot)
	// During Midsummer, logging in to a zone with a lit bonfire grants Bonfire's Blessing, whose
	// damage proc on the rope's hit can kill the raptor before the capture completes.
	_ = bot.World.SetTarget(bot.World.CharGUID())
	bot.GM(t, fmt.Sprintf(".unaura %d", spellBonfiresBlessing))

	credits := make(chan uint32, 8)
	cancelCredit := bot.World.AddPacketHook(func(opcode uint16, data []byte) {
		if opcode != smsgQuestupdateAddKill || len(data) < 12 {
			return
		}
		quest := binary.LittleEndian.Uint32(data[0:4])
		entry := binary.LittleEndian.Uint32(data[4:8])
		if quest == questRaptorCaptor && entry == npcRaptorCredit {
			select {
			case credits <- binary.LittleEndian.Uint32(data[8:12]):
			default:
			}
		}
	})
	defer cancelCredit()

	casts := make(chan ropeCast, 8)
	sendCast := func(c ropeCast) {
		select {
		case casts <- c:
		default:
		}
	}
	cancelFail := bot.World.AddSpellCastResultHook(func(id uint32, success bool, reason uint8) {
		if id == spellCaptureRaptor && !success {
			sendCast(ropeCast{failed: true, reason: reason, at: time.Now()})
		}
	})
	defer cancelFail()
	// An item cast's SMSG_SPELL_GO names the item as caster, so its success is read here.
	cancelGo := bot.World.AddPacketHook(func(opcode uint16, data []byte) {
		if opcode != client.SmsgSpellGo {
			return
		}
		if caster, id, ok := spellGoCasterAndSpell(data); ok && caster == ropeGUID && id == spellCaptureRaptor {
			sendCast(ropeCast{at: time.Now()})
		}
	})
	defer cancelGo()

	for i, entry := range []uint32{npcBloodfenRaptor, npcBloodfenScreecher} {
		raptor := bot.Spawn(t, entry, 15*time.Second)
		bot.CombatReady(t)
		bot.DamageToFraction(t, raptor, 0.15, 20*time.Second)
		// The rope has a 10s cooldown; `.cooldown` acts on the selected player.
		_ = bot.World.SetTarget(bot.World.CharGUID())
		bot.GM(t, ".cooldown")
		bot.FlushWorld(t)
		bot.Face(t, raptor)

		// The previous capture's channel ends when its raptor despawns, which may report a late failure.
		drain(casts)
		useRopeOn(t, bot, ropeGUID, ropeSlot, raptor)
		var cast ropeCast
		select {
		case cast = <-casts:
		case <-time.After(10 * time.Second):
			e2eharness.HarnessFailf(t, "no cast result for Sturdy Rope on %d within 10s", entry)
		}
		if cast.failed {
			e2eharness.Preconditionf(t, "Sturdy Rope on %d failed: %s", entry, e2eharness.SpellFailReasonName(cast.reason))
		}

		want := uint32(i + 1)
		select {
		case got := <-credits:
			delay := time.Since(cast.at)
			if got != want {
				e2eharness.Assertf(t, "Raptors Captured after capturing %d: got %d, want %d", entry, got, want)
			}
			if delay < minCaptureDelay {
				e2eharness.Assertf(t, "credit for %d came %s after the rope landed, before the capture could complete", entry, delay)
			}
			t.Logf("%d captured: Raptors Captured %d/6, %s after the rope landed", entry, got, delay)
		case <-time.After(5 * time.Second):
			e2eharness.ConfirmedBugf(t, 28899, "no Raptors Captured credit within 5s of capturing %d", entry)
		}

		waitUnitGone(t, bot, raptor, 5*time.Second)
		// The channel runs 2s; a second credit for this raptor would land inside it.
		select {
		case extra := <-credits:
			e2eharness.Assertf(t, "second credit (count %d) for one captured %d", extra, entry)
		case <-time.After(3 * time.Second):
		}
	}

	// A logout in combat is denied and would skip the save.
	_ = bot.World.SetTarget(bot.World.CharGUID())
	bot.GM(t, ".combatstop")
	bot.FlushWorld(t)
	bot.Relog(t)
	var captured uint32
	if err := bot.CharDB.QueryRow(`SELECT mobcount1 FROM character_queststatus WHERE guid = ? AND quest = ?`,
		bot.GUID, questRaptorCaptor).Scan(&captured); err != nil {
		e2eharness.HarnessFailf(t, "quest %d status not in CharDB after relog: %v", questRaptorCaptor, err)
	}
	if captured != 2 {
		e2eharness.Assertf(t, "saved Raptors Captured %d, want 2", captured)
	}
	t.Logf("PASS AC#28899 a captured Bloodfen Raptor and Bloodfen Screecher each gave one Raptors Captured credit once the capture completed")
}

// sturdyRope reads the rope's item guid and backpack slot from the character DB.
func sturdyRope(t *testing.T, bot *e2eharness.ScenarioBot) (guid uint64, slot uint8) {
	t.Helper()
	var low, bag uint32
	err := bot.CharDB.QueryRow(`
		SELECT ci.item, ci.bag, ci.slot FROM character_inventory ci
		INNER JOIN item_instance ii ON ii.guid = ci.item
		WHERE ci.guid = ? AND ii.itemEntry = ?`, bot.GUID, itemSturdyRope).Scan(&low, &bag, &slot)
	if err != nil {
		e2eharness.Preconditionf(t, "Sturdy Rope (%d) from quest %d not in CharDB after relog: %v", itemSturdyRope, questRaptorCaptor, err)
	}
	if bag != 0 {
		e2eharness.Preconditionf(t, "Sturdy Rope is in bag %d, not the backpack", bag)
	}
	return e2eharness.ItemGUID(low), slot
}

// useRopeOn sends CMSG_USE_ITEM for the backpack rope with the raptor as unit target.
func useRopeOn(t *testing.T, bot *e2eharness.ScenarioBot, ropeGUID uint64, slot uint8, target uint64) {
	t.Helper()
	buf := new(bytes.Buffer)
	buf.Write([]byte{255, slot, 1}) // INVENTORY_SLOT_BAG_0, slot, cast count
	_ = binary.Write(buf, binary.LittleEndian, spellCaptureRaptor)
	_ = binary.Write(buf, binary.LittleEndian, ropeGUID)
	_ = binary.Write(buf, binary.LittleEndian, uint32(0)) // glyph index
	buf.WriteByte(0)                                      // cast flags
	_ = binary.Write(buf, binary.LittleEndian, targetFlagUnit)
	writePackedGUID(buf, target)
	if err := bot.World.SendPacketRaw(cmsgUseItem, buf.Bytes()); err != nil {
		e2eharness.HarnessFailf(t, "CMSG_USE_ITEM Sturdy Rope target=0x%X: %v", target, err)
	}
}

func drain[T any](ch chan T) {
	for {
		select {
		case <-ch:
		default:
			return
		}
	}
}

// waitUnitGone waits for the unit to leave the bot's object cache.
func waitUnitGone(t *testing.T, bot *e2eharness.ScenarioBot, guid uint64, timeout time.Duration) {
	t.Helper()
	deadline := time.Now().Add(timeout)
	for time.Now().Before(deadline) {
		if bot.World.GetObject(guid) == nil {
			return
		}
		time.Sleep(50 * time.Millisecond)
	}
	e2eharness.Assertf(t, "captured raptor 0x%X still present %s after the capture", guid, timeout)
}

// spellGoCasterAndSpell reads the caster guid (the item for an item cast) and spell id of an SMSG_SPELL_GO.
func spellGoCasterAndSpell(data []byte) (caster uint64, spellID uint32, ok bool) {
	r := bytes.NewReader(data)
	var err error
	if caster, err = readPackedGUID(r); err != nil {
		return
	}
	if _, err = readPackedGUID(r); err != nil { // casting unit
		return
	}
	if _, err = r.ReadByte(); err != nil { // cast count
		return
	}
	if err = binary.Read(r, binary.LittleEndian, &spellID); err != nil {
		return
	}
	return caster, spellID, true
}

func readPackedGUID(r io.ByteReader) (uint64, error) {
	mask, err := r.ReadByte()
	if err != nil {
		return 0, err
	}
	var guid uint64
	for bit := uint(0); bit < 8; bit++ {
		if mask&(1<<bit) == 0 {
			continue
		}
		b, err := r.ReadByte()
		if err != nil {
			return 0, err
		}
		guid |= uint64(b) << (8 * bit)
	}
	return guid, nil
}

func writePackedGUID(buf *bytes.Buffer, guid uint64) {
	var mask byte
	var packed [8]byte
	n := 0
	for i := uint(0); i < 8; i++ {
		if b := byte(guid >> (8 * i)); b != 0 {
			mask |= 1 << i
			packed[n] = b
			n++
		}
	}
	buf.WriteByte(mask)
	buf.Write(packed[:n])
}
