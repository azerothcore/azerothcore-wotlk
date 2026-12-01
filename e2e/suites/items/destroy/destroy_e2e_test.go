//go:build e2e

// CMSG_DESTROYITEM: deleting a split stack destroys exactly the count on the
// cursor. The 3.3.5a client (DeleteCursorItem) sends uint8 bag, uint8 slot,
// uint32 count, where count is the split size or 0 for the whole stack. Ammo
// stacks to 1000, so counts above 255 come from normal play.
package destroy_test

import (
	"bytes"
	"encoding/binary"
	"testing"

	_ "github.com/go-sql-driver/mysql"

	"github.com/azerothcore/AzerothGhost/e2e/e2eharness"
	"github.com/azerothcore/azerothcore-wotlk/e2e/internal/meta"
)

const (
	opDestroyItem = 0x111 // CMSG_DESTROYITEM

	ammoStack = 1000

	itemRoughArrow = 2512
	itemSharpArrow = 2515
	itemLightShot  = 2516
	itemHeavyShot  = 2519
	itemRazorArrow = 3030
)

type destroyCase struct {
	name   string
	entry  uint32
	stacks int    // full stacks of ammoStack granted
	count  uint32 // count sent; 0 = whole stack
	want   int    // total of entry left in the inventory
}

func TestDestroy_SplitStackDestroysExactCount(t *testing.T) {
	meta.Begin(t, meta.TestMeta{Tags: []string{"short", "items"}, Runtime: "short", Category: "items/destroy"})

	cases := []destroyCase{
		{name: "300 of 1000", entry: itemRoughArrow, stacks: 1, count: 300, want: 700},
		{name: "256 of 1000", entry: itemSharpArrow, stacks: 1, count: 256, want: 744},
		{name: "20 of 1000", entry: itemLightShot, stacks: 1, count: 20, want: 980},
		{name: "whole stack", entry: itemHeavyShot, stacks: 1, count: 0, want: 0},
		// More than the stack holds removes that stack only, never the second one.
		{name: "5000 of one of two stacks", entry: itemRazorArrow, stacks: 2, count: 5000, want: ammoStack},
	}

	bot := e2eharness.NewSolo(t, e2eharness.ScenarioOpts{
		Prefix: "DsSplt",
		Race:   e2eharness.RaceHuman,
		Class:  e2eharness.ClassWarrior,
		Level:  80,
	})
	bot.TeleportPad(t, e2eharness.PackagePad(t))

	// One full stack per .additem: ".additem <entry> 2000" parses as player <entry>, item 2000.
	for _, c := range cases {
		for i := 0; i < c.stacks; i++ {
			bot.AddItem(t, c.entry, ammoStack)
		}
	}
	bot.FlushWorld(t)
	bot.Relog(t)

	slots := make(map[uint32]uint8, len(cases))
	for _, c := range cases {
		stacks := backpackStacks(t, bot, c.entry)
		if len(stacks) != c.stacks {
			e2eharness.Preconditionf(t, "entry %d: %d backpack stacks %v, want %d", c.entry, len(stacks), stacks, c.stacks)
		}
		for _, s := range stacks {
			if s.count != ammoStack {
				e2eharness.Preconditionf(t, "entry %d slot %d holds %d, want %d", c.entry, s.slot, s.count, ammoStack)
			}
		}
		slots[c.entry] = stacks[0].slot
	}

	for _, c := range cases {
		destroyItem(t, bot, e2eharness.InventoryBagBackpack, slots[c.entry], c.count)
	}
	bot.FlushWorld(t)
	bot.Relog(t)

	for _, c := range cases {
		t.Run(c.name, func(t *testing.T) {
			got := bot.InventoryCountNoSave(t, c.entry)
			if got != c.want {
				e2eharness.Assertf(t, "destroy count=%d from slot %d of entry %d (%d x %d): %d left, want %d",
					c.count, slots[c.entry], c.entry, c.stacks, ammoStack, got, c.want)
			}
			t.Logf("PASS destroy count=%d of entry %d left %d", c.count, c.entry, got)
		})
	}
}

type stack struct {
	slot  uint8
	count int
}

func backpackStacks(t *testing.T, bot *e2eharness.ScenarioBot, entry uint32) []stack {
	t.Helper()
	rows, err := bot.CharDB.Query(`
		SELECT ci.slot, ii.count FROM character_inventory ci
		INNER JOIN item_instance ii ON ii.guid = ci.item
		WHERE ci.guid = ? AND ci.bag = 0 AND ci.slot BETWEEN 23 AND 38 AND ii.itemEntry = ?
		ORDER BY ci.slot`, bot.GUID, entry)
	if err != nil {
		e2eharness.HarnessFailf(t, "inventory query: %v", err)
	}
	defer rows.Close()
	var out []stack
	for rows.Next() {
		var s stack
		if err := rows.Scan(&s.slot, &s.count); err != nil {
			e2eharness.HarnessFailf(t, "inventory scan: %v", err)
		}
		out = append(out, s)
	}
	return out
}

// destroyItem sends CMSG_DESTROYITEM as the client builds it.
func destroyItem(t *testing.T, bot *e2eharness.ScenarioBot, bag, slot uint8, count uint32) {
	t.Helper()
	buf := new(bytes.Buffer)
	buf.Write([]byte{bag, slot})
	_ = binary.Write(buf, binary.LittleEndian, count)
	if err := bot.World.SendPacketRaw(opDestroyItem, buf.Bytes()); err != nil {
		e2eharness.HarnessFailf(t, "send CMSG_DESTROYITEM: %v", err)
	}
}
