//go:build e2e

package loot_test

import (
	"testing"
	"time"

	_ "github.com/go-sql-driver/mysql"

	"github.com/azerothcore/AzerothGhost/client"
	"github.com/azerothcore/AzerothGhost/e2e/e2eharness"
	"github.com/azerothcore/azerothcore-wotlk/e2e/internal/meta"
)

// pollUntil checks condition every 40ms until it holds or timeout passes.
func pollUntil(timeout time.Duration, condition func() bool) bool {
	deadline := time.Now().Add(timeout)
	for {
		if condition() {
			return true
		}
		if time.Now().After(deadline) {
			return false
		}
		time.Sleep(40 * time.Millisecond)
	}
}

// corpseLootable reads the lootable bit from the viewer's object cache.
func corpseLootable(viewer *e2eharness.ScenarioBot, guid uint64) bool {
	obj := viewer.World.GetObject(guid)
	return obj != nil && obj.Value(client.UnitDynamicFlags)&client.UnitDynflagLootable != 0
}

// freeLoot opens the corpse and returns the items that are not being rolled for.
// The window is released again before returning.
func freeLoot(t *testing.T, bot *e2eharness.ScenarioBot, guid uint64, rollSlots map[uint32]bool) []client.LootItem {
	t.Helper()
	items := bot.OpenLoot(t, guid, 10*time.Second)
	var free []client.LootItem
	for _, it := range items {
		if !rollSlots[uint32(it.Index)] {
			free = append(free, it)
		}
	}
	bot.LootRelease(t, guid)
	bot.FlushWorld(t)
	return free
}

// takeFreeLoot has whichever member can see the below-threshold items take them,
// since they belong to the round-robin owner.
func takeFreeLoot(t *testing.T, guid uint64, rollSlots map[uint32]bool, bots ...*e2eharness.ScenarioBot) {
	t.Helper()
	for _, bot := range bots {
		free := freeLoot(t, bot, guid, rollSlots)
		if len(free) == 0 {
			continue
		}
		bot.OpenLoot(t, guid, 10*time.Second)
		for _, it := range free {
			before := bot.InventoryCount(t, it.ItemID)
			bot.LootTakeItem(t, it.Index)
			if !pollUntil(5*time.Second, func() bool { return bot.InventoryCount(t, it.ItemID) >= before+int(it.Quantity) }) {
				e2eharness.Assertf(t, "free item %d (slot %d) not credited to 0x%X", it.ItemID, it.Index, bot.GUID)
			}
		}
		bot.LootRelease(t, guid)
		bot.FlushWorld(t)
	}
	for _, bot := range bots {
		if left := freeLoot(t, bot, guid, rollSlots); len(left) != 0 {
			e2eharness.Preconditionf(t, "free loot still on corpse for 0x%X after taking it: %v", bot.GUID, left)
		}
	}
}

// TestAC_28386_FinalRollAwardClearsCorpse covers a group loot corpse whose last
// item is handed out by a roll while nobody has the loot window open. The
// corpse must stop sparkling as soon as that award lands, without anyone
// opening it again. While other loot is still on it, it must stay lootable
// until that loot is taken.
//
// Crimson Templar (15209) always drops one Uncommon Abyssal Crest, so every
// kill starts at least one roll. Its other drops are random: the "nothing left"
// case takes any below-threshold items before voting, and the "loot left" case
// respawns until a kill leaves one.
//
// PR: https://github.com/azerothcore/azerothcore-wotlk/pull/28386
func TestAC_28386_FinalRollAwardClearsCorpse(t *testing.T) {
	meta.Begin(t, meta.TestMeta{Tags: []string{"med", "loot", "multi_bot", "serial", "issue"}, Runtime: "med", Issue: 28386, Category: "social/loot"})

	bots := e2eharness.NewScenario(t, e2eharness.ScenarioOpts{
		Prefix: "LootSpk",
		Bots: []e2eharness.BotSpec{
			{Role: "leader", Class: e2eharness.ClassWarrior, Level: 80, LearnAllClass: true},
			{Role: "mate", Class: e2eharness.ClassWarrior, Level: 80, LearnAllClass: true},
		},
	})
	leader := e2eharness.ByRole(t, bots, "leader")
	mate := e2eharness.ByRole(t, bots, "mate")
	e2eharness.FormPartyAtPad(t, e2eharness.PackagePad(t), leader, mate)
	leader.SetLootMethod(t, client.LootMethodGroupLoot, 0, e2eharness.LootThresholdUncommon)
	leader.WaitLootMethod(t, client.LootMethodGroupLoot, 10*time.Second)

	// killAndStartRolls kills a fixture, opens it to start the rolls, and closes the window.
	killAndStartRolls := func(t *testing.T) (uint64, []client.LootStartRoll, map[uint32]bool) {
		t.Helper()
		mate.CombatReady(t)
		leader.World.ClearActiveLootRolls()
		mate.World.ClearActiveLootRolls()
		guid := leader.SpawnKillLootable(t, e2eharness.CreatureGroupLootFixture, 45*time.Second)
		waitRoll, cancelRoll := leader.ArmLootStartRoll()
		defer cancelRoll()
		if _, ok := leader.TryOpenLoot(t, guid, 8*time.Second); !ok {
			e2eharness.Preconditionf(t, "fixture %d corpse not lootable guid=0x%X", e2eharness.CreatureGroupLootFixture, guid)
		}
		if _, ok := waitRoll(0, 12*time.Second); !ok {
			e2eharness.Preconditionf(t, "no SMSG_LOOT_START_ROLL on fixture %d", e2eharness.CreatureGroupLootFixture)
		}
		leader.LootRelease(t, guid)
		leader.FlushWorld(t)
		rolls := leader.World.ActiveLootRolls()
		slots := map[uint32]bool{}
		for _, r := range rolls {
			slots[r.ItemSlot] = true
		}
		t.Logf("corpse guid=0x%X rolls=%d", guid, len(rolls))
		return guid, rolls, slots
	}

	// greedAll has both members vote Greed on every roll and waits for each award.
	greedAll := func(t *testing.T, rolls []client.LootStartRoll) {
		t.Helper()
		won, allPassed, cancel := leader.ArmLootRollOutcome(0)
		defer cancel()
		type key struct {
			bot  *e2eharness.ScenarioBot
			item uint32
		}
		base := map[key]int{}
		want := map[key]int{}
		for _, r := range rolls {
			for _, b := range []*e2eharness.ScenarioBot{leader, mate} {
				k := key{b, r.ItemID}
				if _, ok := base[k]; !ok {
					base[k] = b.InventoryCount(t, r.ItemID)
					want[k] = base[k]
				}
			}
		}
		for _, r := range rolls {
			mate.RollGreed(t, r)
			leader.RollGreed(t, r)
		}
		for range rolls {
			select {
			case w := <-won:
				winner := leader
				if w.WinnerGUID == mate.GUID {
					winner = mate
				} else if w.WinnerGUID != leader.GUID {
					e2eharness.Assertf(t, "unexpected roll winner 0x%X item=%d", w.WinnerGUID, w.ItemID)
				}
				want[key{winner, w.ItemID}]++
				t.Logf("roll won item=%d slot=%d winner=0x%X", w.ItemID, w.ItemSlot, w.WinnerGUID)
			case p := <-allPassed:
				e2eharness.Assertf(t, "Greed votes ended in all-passed item=%d", p.ItemID)
			case <-time.After(30 * time.Second):
				e2eharness.Assertf(t, "roll outcome missing after Greed votes (%d rolls)", len(rolls))
			}
		}
		for k, n := range want {
			if n == base[k] {
				continue
			}
			if !pollUntil(10*time.Second, func() bool { return k.bot.InventoryCount(t, k.item) >= n }) {
				e2eharness.Assertf(t, "roll winner 0x%X never received item %d (bag %d, want %d)", k.bot.GUID, k.item, base[k], n)
			}
		}
	}

	t.Run("NothingLeft", func(t *testing.T) {
		guid, rolls, slots := killAndStartRolls(t)
		takeFreeLoot(t, guid, slots, leader, mate)
		if !corpseLootable(leader, guid) {
			e2eharness.Preconditionf(t, "corpse stopped being lootable while rolls were pending")
		}

		greedAll(t, rolls)

		// Nobody opens the corpse again: the award alone must finish it.
		if !pollUntil(5*time.Second, func() bool { return !corpseLootable(leader, guid) && !corpseLootable(mate, guid) }) {
			e2eharness.ConfirmedBugf(t, 28386, "corpse 0x%X still lootable after its last item was won by roll", guid)
		}
		t.Logf("PASS corpse 0x%X stopped sparkling after the final roll award", guid)
	})

	t.Run("LootLeft", func(t *testing.T) {
		var guid uint64
		var rolls []client.LootStartRoll
		var slots map[uint32]bool
		var owner *e2eharness.ScenarioBot
		var left []client.LootItem
		for attempt := 1; attempt <= 5 && owner == nil; attempt++ {
			guid, rolls, slots = killAndStartRolls(t)
			for _, bot := range []*e2eharness.ScenarioBot{leader, mate} {
				if free := freeLoot(t, bot, guid, slots); len(free) != 0 {
					owner, left = bot, free
					break
				}
			}
			if owner == nil {
				t.Logf("kill %d dropped nothing below the threshold, respawning", attempt)
			}
		}
		if owner == nil {
			e2eharness.Preconditionf(t, "no kill of fixture %d left below-threshold loot in 5 tries", e2eharness.CreatureGroupLootFixture)
		}

		greedAll(t, rolls)

		if pollUntil(time.Second, func() bool { return !corpseLootable(leader, guid) }) {
			e2eharness.ConfirmedBugf(t, 28386, "corpse 0x%X stopped being lootable with %d items still on it", guid, len(left))
		}

		owner.OpenLoot(t, guid, 10*time.Second)
		for _, it := range left {
			before := owner.InventoryCount(t, it.ItemID)
			owner.LootTakeItem(t, it.Index)
			if !pollUntil(5*time.Second, func() bool { return owner.InventoryCount(t, it.ItemID) >= before+int(it.Quantity) }) {
				e2eharness.Assertf(t, "remaining item %d (slot %d) not credited to 0x%X", it.ItemID, it.Index, owner.GUID)
			}
		}
		owner.LootRelease(t, guid)
		owner.FlushWorld(t)

		if !pollUntil(5*time.Second, func() bool { return !corpseLootable(leader, guid) }) {
			e2eharness.Assertf(t, "corpse 0x%X still lootable after the remaining loot was taken", guid)
		}
		t.Logf("PASS corpse 0x%X stayed lootable until %d remaining items were taken", guid, len(left))
	})
}
