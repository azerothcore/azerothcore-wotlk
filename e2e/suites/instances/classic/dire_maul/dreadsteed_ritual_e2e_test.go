//go:build e2e

// Warlock Dreadsteed ritual in Dire Maul West (quest 7631).
package dire_maul_test

import (
	"bytes"
	"encoding/binary"
	"io"
	"testing"
	"time"

	_ "github.com/go-sql-driver/mysql"

	"github.com/azerothcore/AzerothGhost/client"
	"github.com/azerothcore/AzerothGhost/e2e/e2eharness"
	"github.com/azerothcore/azerothcore-wotlk/e2e/internal/meta"
)

const (
	direMaulMap = uint32(429)

	itemJeeveesJar        = uint32(18663)
	itemXorothianGlyphs   = uint32(18670)
	spellReleaseJeevee    = uint32(23136)
	spellSummonDreadsteed = uint32(23152)

	npcImmolthar     = uint32(11496)
	npcJeevee        = uint32(14500)
	npcXorothianImp  = uint32(14482)
	npcDreadGuard    = uint32(14483)
	goRitualCircle   = uint32(179668)
	goWheel          = uint32(179672)
	goDoomsdayCandle = uint32(179673)
	goBell           = uint32(179674)

	opUseItem           = 0x0AB // CMSG_USE_ITEM
	spellFailedNotReady = 67    // SPELL_FAILED_NOT_READY

	gameObjectFlags = 9   // GAMEOBJECT_FLAGS
	goFlagInUse     = 0x1 // GO_FLAG_IN_USE, set while a button is used
)

// Ritual circle center; the Circle Loc spell focus the jar needs stands here.
var circleCenter = [3]float32{-38.6, 812.6, -29.5}

type ritualItem struct {
	guid      uint64
	bag, slot uint8
}

// Issue: https://github.com/azerothcore/azerothcore-wotlk/issues/9880
// J'eevee's Jar starts the ritual in Dire Maul: J'eevee stays at the circle and lights the
// Bell, Wheel and Candle instead of running her Scholomance path, the circle opens and the
// first demon wave comes. The Xorothian Glyphs are refused until the ritual completes.
func TestAC_9880_DreadsteedRitualStarts(t *testing.T) {
	meta.Begin(t, meta.TestMeta{
		Tags:     []string{"med", "instances", "issue", "serial"},
		Runtime:  "med",
		Issue:    9880,
		Category: "instances/classic/dire_maul",
	})

	bot := e2eharness.NewSolo(t, e2eharness.ScenarioOpts{
		Prefix: "Dread",
		Race:   e2eharness.RaceHuman,
		Class:  e2eharness.ClassWarlock,
		Level:  60,
	})
	bot.TeleportPad(t, e2eharness.PackagePad(t))
	jarBag, jarSlot := bot.AddItemWait(t, itemJeeveesJar, 1)
	glyphBag, glyphSlot := bot.AddItemWait(t, itemXorothianGlyphs, 1)
	// The item guids are read from the character DB, which a logout always writes.
	bot.Relog(t)
	jar := ritualItem{guid: itemGUID(t, bot, itemJeeveesJar), bag: jarBag, slot: jarSlot}
	glyphs := ritualItem{guid: itemGUID(t, bot, itemXorothianGlyphs), bag: glyphBag, slot: glyphSlot}

	// NewSolo leaves the bot in GM mode, which keeps Immolthar off it on arrival; CombatReady drops it once he is dead.
	bot.Teleport(t, circleCenter[0], circleCenter[1]-6, circleCenter[2], direMaulMap)
	immolthar := bot.WaitUnit(t, npcImmolthar, 20*time.Second)
	bot.DamageKill(t, []uint64{immolthar}, 10_000_000, 10*time.Second)
	// The ritual fails while J'eevee is out if no player outside GM mode is in the instance.
	bot.CombatReady(t)

	if failReason, ok := useItem(t, bot, glyphs, spellSummonDreadsteed); ok || failReason != spellFailedNotReady {
		e2eharness.ConfirmedBugf(t, 9880, "Xorothian Glyphs before the ritual: success=%v reason=%s, want SPELL_FAILED_NOT_READY",
			ok, e2eharness.SpellFailReasonName(failReason))
	}

	if failReason, ok := useItem(t, bot, jar, spellReleaseJeevee); !ok {
		e2eharness.ConfirmedBugf(t, 9880, "J'eevee's Jar failed: %s", e2eharness.SpellFailReasonName(failReason))
	}
	jeevee := bot.WaitUnit(t, npcJeevee, 10*time.Second)

	// J'eevee reaches the Bell about 15s after release and the Candle about 50s after.
	for _, object := range []struct {
		entry uint32
		name  string
	}{{goBell, "Bell of Dethmoora"}, {goWheel, "Wheel of the Black March"}, {goDoomsdayCandle, "Doomsday Candle"}} {
		guid := waitLitObject(t, bot, jeevee, object.entry, object.name, 40*time.Second)
		t.Logf("%s 0x%X lit", object.name, guid)
	}

	bot.WaitGameObject(t, goRitualCircle, 20*time.Second)
	demons := waitDemonWave(t, bot, 15*time.Second)
	bot.AssertWorldAlive(t)
	t.Logf("PASS AC#9880 J'eevee lit the Bell, Wheel and Candle at the circle, the circle opened and %d demons came", demons)
}

// itemGUID reads the item guid of the bot's only item of entry from the character DB.
func itemGUID(t *testing.T, bot *e2eharness.ScenarioBot, entry uint32) uint64 {
	t.Helper()
	var low uint32
	err := bot.CharDB.QueryRow(`
		SELECT ci.item FROM character_inventory ci
		INNER JOIN item_instance ii ON ii.guid = ci.item
		WHERE ci.guid = ? AND ii.itemEntry = ?`, bot.GUID, entry).Scan(&low)
	if err != nil {
		e2eharness.Preconditionf(t, "item %d not in CharDB after relog: %v", entry, err)
	}
	return e2eharness.ItemGUID(low)
}

// useItem sends CMSG_USE_ITEM with no explicit target and returns the server's cast result for spellID.
func useItem(t *testing.T, bot *e2eharness.ScenarioBot, item ritualItem, spellID uint32) (failReason uint8, ok bool) {
	t.Helper()
	type result struct {
		success bool
		reason  uint8
	}
	results := make(chan result, 1)
	send := func(r result) {
		select {
		case results <- r:
		default:
		}
	}
	// Failures only: the harness reports a success from SMSG_SPELL_GO's caster guid, which for an
	// item cast is the item, so an item cast that lands never reaches this hook.
	cancelFail := bot.World.AddSpellCastResultHook(func(id uint32, success bool, reason uint8) {
		if id == spellID && !success {
			send(result{false, reason})
		}
	})
	defer cancelFail()
	cancelGo := bot.World.AddPacketHook(func(opcode uint16, data []byte) {
		if opcode != client.SmsgSpellGo {
			return
		}
		if caster, unit, id, ok := spellGoCaster(data); ok && caster == item.guid && unit == bot.World.CharGUID() && id == spellID {
			send(result{true, 0})
		}
	})
	defer cancelGo()

	buf := new(bytes.Buffer)
	buf.Write([]byte{item.bag, item.slot, 1})
	_ = binary.Write(buf, binary.LittleEndian, spellID)
	_ = binary.Write(buf, binary.LittleEndian, item.guid)
	_ = binary.Write(buf, binary.LittleEndian, uint32(0)) // glyph index
	buf.WriteByte(0)                                      // cast flags
	_ = binary.Write(buf, binary.LittleEndian, uint32(0)) // target mask: self
	if err := bot.World.SendPacketRaw(opUseItem, buf.Bytes()); err != nil {
		e2eharness.HarnessFailf(t, "CMSG_USE_ITEM spell=%d: %v", spellID, err)
	}

	select {
	case r := <-results:
		t.Logf("use item 0x%X spell=%d success=%v reason=%s", item.guid, spellID, r.success, e2eharness.SpellFailReasonName(r.reason))
		return r.reason, r.success
	case <-time.After(10 * time.Second):
		e2eharness.HarnessFailf(t, "no cast result for spell %d within 10s", spellID)
		return 0, false
	}
}

// spellGoCaster reads the caster (the item for an item cast), the casting unit and the spell id of an SMSG_SPELL_GO.
func spellGoCaster(data []byte) (caster, unit uint64, spellID uint32, ok bool) {
	r := bytes.NewReader(data)
	var err error
	if caster, err = readPackedGUID(r); err != nil {
		return
	}
	if unit, err = readPackedGUID(r); err != nil {
		return
	}
	if _, err = r.ReadByte(); err != nil { // cast count
		return
	}
	if err = binary.Read(r, binary.LittleEndian, &spellID); err != nil {
		return
	}
	return caster, unit, spellID, true
}

func readPackedGUID(r io.ByteReader) (uint64, error) {
	mask, err := r.ReadByte()
	if err != nil {
		return 0, err
	}
	var guid uint64
	for bit := 0; bit < 8; bit++ {
		if mask&(1<<uint(bit)) == 0 {
			continue
		}
		b, err := r.ReadByte()
		if err != nil {
			return 0, err
		}
		guid |= uint64(b) << (8 * uint(bit))
	}
	return guid, nil
}

// waitLitObject waits for J'eevee to spawn and light a ritual object, failing if she leaves the circle meanwhile.
func waitLitObject(t *testing.T, bot *e2eharness.ScenarioBot, jeevee uint64, entry uint32, name string, timeout time.Duration) uint64 {
	t.Helper()
	ticker := time.NewTicker(100 * time.Millisecond)
	defer ticker.Stop()
	timer := time.NewTimer(timeout)
	defer timer.Stop()

	for {
		if imp := bot.World.GetObject(jeevee); imp != nil && imp.HasKnownPosition() {
			dist := e2eharness.Distance3D(imp.PosX, imp.PosY, imp.PosZ, circleCenter[0], circleCenter[1], circleCenter[2])
			if dist > 30 {
				e2eharness.ConfirmedBugf(t, 9880, "J'eevee left the circle (%.1f yd away) before lighting the %s", dist, name)
			}
		}
		if guid := bot.World.FindGameObjectByEntry(entry, 60); guid != 0 {
			if obj := bot.World.GetObject(guid); obj != nil && obj.Value(gameObjectFlags)&goFlagInUse != 0 {
				return guid
			}
		}

		select {
		case <-ticker.C:
		case <-timer.C:
			e2eharness.ConfirmedBugf(t, 9880, "J'eevee did not light the %s within %s", name, timeout)
			return 0
		}
	}
}

// waitDemonWave waits for the first wave of Xorothian Imps and Dread Guards.
func waitDemonWave(t *testing.T, bot *e2eharness.ScenarioBot, timeout time.Duration) int {
	t.Helper()
	deadline := time.Now().Add(timeout)
	for time.Now().Before(deadline) {
		if demons := e2eharness.LivingByEntries(bot.World, 100, npcXorothianImp, npcDreadGuard); len(demons) > 0 {
			return len(demons)
		}
		time.Sleep(100 * time.Millisecond)
	}
	e2eharness.ConfirmedBugf(t, 9880, "no demon wave within %s of the circle opening", timeout)
	return 0
}
