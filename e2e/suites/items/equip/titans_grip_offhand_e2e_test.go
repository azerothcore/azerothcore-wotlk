//go:build e2e

package equip_test

import (
	"database/sql"
	"errors"
	"testing"
	"time"

	_ "github.com/go-sql-driver/mysql"

	"github.com/azerothcore/AzerothGhost/e2e/e2eharness"
	"github.com/azerothcore/azerothcore-wotlk/e2e/internal/meta"
)

const (
	cmsgDestroyItem            = 0x111
	cmsgSwapInvItem            = 0x10D
	smsgInventoryChangeFailure = 0x112

	slotMainHand = 15
	slotOffHand  = 16

	spellDualWield    = 674
	spellTitansGrip   = 46917
	itemWornBattleaxe = 12282 // two-handed axe
)

// Issue: https://github.com/azerothcore/azerothcore-wotlk/issues/24479
//
// With Titan's Grip and an empty main hand, a two-handed axe dragged from the
// backpack onto the off-hand slot is equipped there, and it is still there after
// a relog instead of being mailed back by _LoadInventory.
func TestAC_24479_TitansGripOffHandWithEmptyMainHand(t *testing.T) {
	meta.Begin(t, meta.TestMeta{
		Tags:     []string{"short", "items", "issue"},
		Runtime:  "short",
		Category: "items/equip",
		Issue:    24479,
	})

	bot := e2eharness.NewSolo(t, e2eharness.ScenarioOpts{
		Prefix:        "TGOff",
		Race:          e2eharness.RaceHuman,
		Class:         e2eharness.ClassWarrior,
		Level:         80,
		LearnAllClass: true,
	})
	bot.TeleportPad(t, e2eharness.PackagePad(t))
	bot.FlushWorld(t)

	for _, spell := range []uint32{spellDualWield, spellTitansGrip} {
		if !bot.World.KnowsSpell(spell) {
			e2eharness.Preconditionf(t, "warrior does not know spell %d after .learn all my class", spell)
		}
	}

	// Starting gear can occupy either hand; the bug needs both empty.
	for _, slot := range []uint8{slotMainHand, slotOffHand} {
		if equippedEntry(t, bot, slot) == 0 {
			continue
		}
		if err := bot.World.SendPacketRaw(cmsgDestroyItem, []byte{e2eharness.InventoryBagBackpack, slot, 0, 0, 0, 0}); err != nil {
			e2eharness.HarnessFailf(t, "CMSG_DESTROYITEM slot %d: %v", slot, err)
		}
		bot.FlushWorld(t)
		// .save only queues the character transaction, so poll until the delete is committed.
		destroyDeadline := time.Now().Add(5 * time.Second)
		for entry := equippedEntry(t, bot, slot); entry != 0; entry = equippedEntry(t, bot, slot) {
			if time.Now().After(destroyDeadline) {
				e2eharness.Preconditionf(t, "equipment slot %d still holds item %d after CMSG_DESTROYITEM", slot, entry)
			}
			time.Sleep(100 * time.Millisecond)
		}
	}

	_, bagSlot := bot.AddItemWait(t, itemWornBattleaxe, 1)

	failures := make(chan byte, 1)
	cancel := bot.World.AddPacketHook(func(op uint16, data []byte) {
		if op == smsgInventoryChangeFailure && len(data) > 0 {
			select {
			case failures <- data[0]:
			default:
			}
		}
	})
	defer cancel()

	// CMSG_SWAP_INV_ITEM: destination slot, then source slot, both in the backpack container.
	if err := bot.World.SendPacketRaw(cmsgSwapInvItem, []byte{slotOffHand, bagSlot}); err != nil {
		e2eharness.HarnessFailf(t, "CMSG_SWAP_INV_ITEM %d -> %d: %v", bagSlot, slotOffHand, err)
	}

	deadline := time.After(5 * time.Second)
	for bot.VisibleItemEntry(slotOffHand) != itemWornBattleaxe {
		select {
		case reason := <-failures:
			e2eharness.ConfirmedBugf(t, 24479, "moving the two-handed axe %d from backpack slot %d to the off-hand "+
				"with Titan's Grip and an empty main hand was refused with InventoryResult %d", itemWornBattleaxe, bagSlot, reason)
		case <-deadline:
			e2eharness.Assertf(t, "two-handed axe %d never showed in the off-hand (visible=%d) and no "+
				"SMSG_INVENTORY_CHANGE_FAILURE came back", itemWornBattleaxe, bot.VisibleItemEntry(slotOffHand))
		case <-time.After(40 * time.Millisecond):
		}
	}
	t.Logf("two-handed axe %d equipped in the off-hand from backpack slot %d", itemWornBattleaxe, bagSlot)

	bot.Relog(t)
	relogDeadline := time.Now().Add(10 * time.Second)
	for bot.VisibleItemEntry(slotOffHand) != itemWornBattleaxe {
		if time.Now().After(relogDeadline) {
			e2eharness.ConfirmedBugf(t, 24479, "after relog the off-hand shows item %d, want %d; "+
				"_LoadInventory refused the axe and mailed it back", bot.VisibleItemEntry(slotOffHand), itemWornBattleaxe)
		}
		time.Sleep(40 * time.Millisecond)
	}
	t.Logf("PASS Titan's Grip two-handed axe stays in the off-hand with an empty main hand across a relog")
}

// equippedEntry saves the character and reads the item entry in an equipment slot (0 if empty).
func equippedEntry(t *testing.T, bot *e2eharness.ScenarioBot, slot uint8) uint32 {
	t.Helper()
	bot.Save(t)
	var entry uint32
	err := bot.CharDB.QueryRow("SELECT ii.itemEntry FROM character_inventory ci "+
		"JOIN item_instance ii ON ii.guid = ci.item WHERE ci.guid = ? AND ci.bag = 0 AND ci.slot = ?",
		bot.GUID, slot).Scan(&entry)
	if errors.Is(err, sql.ErrNoRows) {
		return 0
	}
	if err != nil {
		e2eharness.HarnessFailf(t, "character_inventory slot %d: %v", slot, err)
	}
	return entry
}
