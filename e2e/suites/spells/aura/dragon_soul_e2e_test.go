//go:build e2e

package aura_test

import (
	"bytes"
	"encoding/binary"
	"slices"
	"sync"
	"testing"
	"time"

	_ "github.com/go-sql-driver/mysql"

	"github.com/azerothcore/AzerothGhost/client"
	"github.com/azerothcore/AzerothGhost/e2e/e2eharness"
	"github.com/azerothcore/azerothcore-wotlk/e2e/internal/meta"
)

const (
	dragonSoulItem       = uint32(40432)
	dragonSoulBuff       = uint32(60486)
	dragonSoulMead       = uint32(2594) // Flagon of Mead
	dragonSoulAlcohol    = uint32(11009)
	dragonSoulGift       = uint32(48470) // Gift of the Wild (Rank 4)
	dragonSoulSpineleaf  = uint32(44605) // its reagent
	dragonSoulTotem      = uint32(58757) // Healing Stream Totem (Rank 9)
	dragonSoulTotemNPC   = uint32(31185)
	dragonSoulTotemHeal  = uint32(52042)
	dragonSoulOpUseItem  = uint16(0x0AB)
	dragonSoulBackpack   = uint8(255)
	dragonSoulPulses     = 3
	dragonSoulHoldWindow = time.Second
)

// dragonSoulCast is one SMSG_SPELL_GO: who cast what, and which units it hit.
type dragonSoulCast struct {
	caster uint64
	spell  uint32
	hits   []uint64
}

type dragonSoulLog struct {
	mu    sync.Mutex
	casts []dragonSoulCast
}

// count returns how many casts of spell by caster hit target; target 0 counts every cast.
func (l *dragonSoulLog) count(caster uint64, spell uint32, target uint64) int {
	l.mu.Lock()
	defer l.mu.Unlock()
	n := 0
	for _, c := range l.casts {
		if c.caster == caster && c.spell == spell && (target == 0 || slices.Contains(c.hits, target)) {
			n++
		}
	}
	return n
}

func (l *dragonSoulLog) wait(caster uint64, spell uint32, target uint64, timeout time.Duration) bool {
	for deadline := time.Now().Add(timeout); time.Now().Before(deadline); time.Sleep(20 * time.Millisecond) {
		if l.count(caster, spell, target) > 0 {
			return true
		}
	}
	return false
}

func watchDragonSoulCasts(t *testing.T, bot *e2eharness.ScenarioBot) *dragonSoulLog {
	t.Helper()
	l := &dragonSoulLog{}
	cancel := bot.World.AddPacketHook(func(opcode uint16, data []byte) {
		if opcode != client.SmsgSpellGo {
			return
		}
		r := bytes.NewReader(data)
		if _, ok := readPackedGUID(r); !ok { // cast item or caster
			return
		}
		caster, ok := readPackedGUID(r)
		var head struct {
			CastCount uint8
			SpellID   uint32
			Flags     uint32
			Timestamp uint32
			Hits      uint8
		}
		if !ok || binary.Read(r, binary.LittleEndian, &head) != nil {
			return
		}
		hits := make([]uint64, head.Hits)
		if binary.Read(r, binary.LittleEndian, hits) != nil {
			return
		}
		l.mu.Lock()
		l.casts = append(l.casts, dragonSoulCast{caster, head.SpellID, hits})
		l.mu.Unlock()
	})
	t.Cleanup(cancel)
	return l
}

// Issue: https://github.com/azerothcore/azerothcore-wotlk/issues/29462
//
// Illustration of the Dragon Soul gains a stack when its wearer casts a spell. It gained one from vendor
// alcohol too, and one per target a spell hit.
//
// Drive: a druid and a shaman in one party both wear the trinket. The druid drinks a Flagon of Mead, then
// casts Gift of the Wild on the party. The shaman drops a Healing Stream Totem and lets it heal the shaman
// dragonSoulPulses times, 2s apart, inside the buff's 10s duration.
// Oracle: stacks of 60486, from SMSG_AURA_UPDATE: none after the drink, one after the group buff though it
// hits both players, one after the totem cast and no more from its pulses.
func TestAC_29462_DragonSoulStacksPerCast(t *testing.T) {
	meta.Begin(t, meta.TestMeta{
		Tags:     []string{"short", "spells", "aura", "proc", "items", "issue", "multi_bot"},
		Runtime:  "short",
		Issue:    29462,
		Category: "spells/aura",
	})

	bots := e2eharness.NewScenario(t, e2eharness.ScenarioOpts{
		Prefix: "DrgSoul",
		Bots: []e2eharness.BotSpec{
			{Role: "druid", Race: e2eharness.RaceNightElf, Class: e2eharness.ClassDruid, Level: 80},
			{Role: "shaman", Race: e2eharness.RaceDraenei, Class: e2eharness.ClassShaman, Level: 80},
		},
	})
	druid := e2eharness.ByRole(t, bots, "druid")
	shaman := e2eharness.ByRole(t, bots, "shaman")

	e2eharness.FormPartyAtPad(t, e2eharness.PackagePad(t), druid, shaman)
	defer e2eharness.DisbandParty(t, druid, shaman)
	if !druid.InGroup() || !shaman.InGroup() {
		e2eharness.Preconditionf(t, "bots not grouped druid=%v shaman=%v", druid.InGroup(), shaman.InGroup())
	}

	druid.Learn(t, dragonSoulGift)
	druid.AddItemWait(t, dragonSoulSpineleaf, 1)
	shaman.Learn(t, dragonSoulTotem)
	shaman.GiveTotems(t)
	for _, b := range bots {
		bag, slot := b.AddItemWait(t, dragonSoulItem, 1)
		if err := b.World.AutoEquipItem(bag, slot); err != nil {
			e2eharness.HarnessFailf(t, "auto-equip item %d from %d/%d: %v", dragonSoulItem, bag, slot, err)
		}
		b.WaitEquipped(t, dragonSoulItem, 10*time.Second)
		b.CheatPower(t)
	}
	meadBag, meadSlot := druid.AddItemWait(t, dragonSoulMead, 1)
	for _, b := range bots {
		b.GM(t, ".gm off")
		b.FlushWorld(t)
		if n := b.AuraStacks(dragonSoulBuff); n != 0 {
			e2eharness.Preconditionf(t, "player 0x%X already has %d stacks before the drive", b.GUID, n)
		}
	}

	// Stacks from one cast land together, so a wrong count shows up well inside the window.
	maxStacks := func(b *e2eharness.ScenarioBot) int {
		t.Helper()
		b.FlushWorld(t)
		most := 0
		for deadline := time.Now().Add(dragonSoulHoldWindow); time.Now().Before(deadline); time.Sleep(20 * time.Millisecond) {
			most = max(most, b.AuraStacks(dragonSoulBuff))
		}
		return most
	}

	druidLog := watchDragonSoulCasts(t, druid)
	drinkDragonSoulMead(t, druid, meadBag, meadSlot)
	if !druidLog.wait(druid.GUID, dragonSoulAlcohol, 0, 10*time.Second) {
		e2eharness.Preconditionf(t, "no SMSG_SPELL_GO for alcohol %d within 10s", dragonSoulAlcohol)
	}
	if n := maxStacks(druid); n != 0 {
		e2eharness.ConfirmedBugf(t, 29462, "Flagon of Mead gave %d stacks of %d, want none", n, dragonSoulBuff)
	}
	t.Logf("no stack from alcohol")

	druid.CastMust(t, dragonSoulGift, druid.GUID, 10*time.Second)
	for _, b := range bots {
		if !druidLog.wait(druid.GUID, dragonSoulGift, b.GUID, 5*time.Second) {
			e2eharness.Preconditionf(t, "Gift of the Wild did not hit party member 0x%X", b.GUID)
		}
	}
	if n := maxStacks(druid); n != 1 {
		e2eharness.Assertf(t, "Gift of the Wild on 2 players gave %d stacks of %d, want 1", n, dragonSoulBuff)
	}
	t.Logf("one stack from Gift of the Wild on 2 players")

	if n := shaman.AuraStacks(dragonSoulBuff); n != 0 {
		e2eharness.Preconditionf(t, "shaman has %d stacks before casting anything", n)
	}
	shamanLog := watchDragonSoulCasts(t, shaman)
	// Totems left on the pad by an earlier run are not ours.
	known := make(map[uint64]struct{})
	for _, u := range shaman.UnitsByEntry(120, dragonSoulTotemNPC) {
		known[u.GUID] = struct{}{}
	}
	shaman.CastMust(t, dragonSoulTotem, 0, 10*time.Second)
	castAt := time.Now()
	totem := shaman.WaitNewUnits(t, known, []uint32{dragonSoulTotemNPC}, 5*time.Second)[0].GUID
	if n := maxStacks(shaman); n != 1 {
		e2eharness.Assertf(t, "casting Healing Stream Totem gave %d stacks of %d, want 1", n, dragonSoulBuff)
	}

	pulses := 0
	for pulses < dragonSoulPulses {
		pulses = shamanLog.count(totem, dragonSoulTotemHeal, shaman.GUID)
		if time.Since(castAt) > 9*time.Second {
			e2eharness.Preconditionf(t, "totem 0x%X healed the shaman %d times in 9s, want %d", totem, pulses,
				dragonSoulPulses)
		}
		time.Sleep(20 * time.Millisecond)
	}
	if n := maxStacks(shaman); n != 1 {
		e2eharness.Assertf(t, "%d stacks of %d after %d totem pulses, want the 1 from the cast", n, dragonSoulBuff,
			pulses)
	}
	t.Logf("PASS no stack from alcohol, one from a group buff on 2 players, one from a totem and its %d pulses", pulses)
}

// drinkDragonSoulMead sends CMSG_USE_ITEM for the backpack drink, as the client does. The item's GUID comes
// from the player's own inventory update fields, which run on from the equipment slots into the backpack.
func drinkDragonSoulMead(t *testing.T, bot *e2eharness.ScenarioBot, bag, slot uint8) {
	t.Helper()
	if bag != dragonSoulBackpack {
		e2eharness.Preconditionf(t, "item %d is in bag %d, not the backpack", dragonSoulMead, bag)
	}
	var itemGUID uint64
	deadline := time.Now().Add(5 * time.Second)
	for itemGUID == 0 && time.Now().Before(deadline) {
		itemGUID = bot.World.GetObject(bot.GUID).GUIDField(trigProcFieldInvSlotHead + 2*uint16(slot))
		time.Sleep(20 * time.Millisecond)
	}
	if itemGUID == 0 {
		e2eharness.Preconditionf(t, "no item GUID in backpack slot %d of player 0x%X", slot, bot.GUID)
	}
	buf := new(bytes.Buffer)
	buf.Write([]byte{bag, slot, 1}) // cast count
	_ = binary.Write(buf, binary.LittleEndian, dragonSoulAlcohol)
	_ = binary.Write(buf, binary.LittleEndian, itemGUID)
	_ = binary.Write(buf, binary.LittleEndian, uint32(0)) // glyph index
	buf.WriteByte(0)                                      // cast flags
	_ = binary.Write(buf, binary.LittleEndian, uint32(0)) // target: self
	if err := bot.World.SendPacketRaw(dragonSoulOpUseItem, buf.Bytes()); err != nil {
		e2eharness.HarnessFailf(t, "CMSG_USE_ITEM item %d: %v", dragonSoulMead, err)
	}
}
