//go:build e2e

package trade_test

import (
	"bytes"
	"encoding/binary"
	"testing"
	"time"

	"github.com/azerothcore/AzerothGhost/e2e/e2eharness"
	"github.com/azerothcore/azerothcore-wotlk/e2e/internal/meta"
)

const (
	opSmsgTradeStatusExtended uint16 = 0x121
	opCmsgCastSpell           uint16 = 0x12E

	// Enchant Bracer - Minor Health: reagent Strange Dust, needs a Runed Copper Rod.
	spellEnchantBracerMinorHealth uint32 = 7418
	itemStrangeDust               uint32 = 10940
	itemRunedCopperRod            uint32 = 6218
	itemDirtyLeatherBracers       uint32 = 1836

	targetFlagTradeItem uint32 = 0x1000
	tradeSlotNonTraded  uint8  = 6
)

// tradeUpdate is the head of SMSG_TRADE_STATUS_EXTENDED, in the order the client reads it.
type tradeUpdate struct {
	trader    uint8
	tradeID   uint32
	updateSeq uint32
	acceptSeq uint32
	money     uint32
	spell     uint32
}

func parseTradeUpdate(data []byte) (tradeUpdate, bool) {
	var u tradeUpdate
	if len(data) < 21 {
		return u, false
	}
	u.trader = data[0]
	u.tradeID = binary.LittleEndian.Uint32(data[1:])
	u.updateSeq = binary.LittleEndian.Uint32(data[5:])
	u.acceptSeq = binary.LittleEndian.Uint32(data[9:])
	u.money = binary.LittleEndian.Uint32(data[13:])
	u.spell = binary.LittleEndian.Uint32(data[17:])
	return u, true
}

// castOnTradeSlot sends CMSG_CAST_SPELL the way the client does after ClickTargetTradeButton(7):
// TARGET_FLAG_TRADE_ITEM with the trade slot (6) in place of an item guid.
func castOnTradeSlot(spellID uint32) []byte {
	buf := new(bytes.Buffer)
	buf.WriteByte(1) // castCount
	_ = binary.Write(buf, binary.LittleEndian, spellID)
	buf.WriteByte(0) // castFlags
	_ = binary.Write(buf, binary.LittleEndian, targetFlagTradeItem)
	buf.WriteByte(0x01) // packed guid mask: low byte only
	buf.WriteByte(tradeSlotNonTraded)
	return buf.Bytes()
}

// The client sets its update sequence to 1 when the trade window opens and adds 1 for every
// CMSG_SET_TRADE_ITEM / CMSG_CLEAR_TRADE_ITEM / CMSG_SET_TRADE_GOLD it sends. It drops an
// SMSG_TRADE_STATUS_EXTENDED about its own side (trader == 0) whose sequence is below that.
// After 8 changes the server must send at least 9, or the enchanter's own view (the spell it
// put on the other player's "will not be traded" item) is never applied.
func TestTrade_OwnSideUpdateSequenceCountsChanges(t *testing.T) {
	meta.Begin(t, meta.TestMeta{Tags: []string{"short", "trade", "multi_bot"}, Runtime: "short", Category: "social/trade"})

	a, b := tradePair(t, "TrdSeq")

	a.Learn(t, spellEnchantBracerMinorHealth)
	a.AddItemWait(t, itemStrangeDust, 1)
	a.AddItemWait(t, itemRunedCopperRod, 1)
	a.SetMoney(t, 10_000)
	bag, slot := a.AddItemWait(t, itemLinenCloth, 1)
	bBag, bSlot := b.AddItemWait(t, itemDirtyLeatherBracers, 1)

	own := make(chan tradeUpdate, 32)
	cancel := a.World.AddPacketHook(func(op uint16, data []byte) {
		if op != opSmsgTradeStatusExtended {
			return
		}
		if u, ok := parseTradeUpdate(data); ok && u.trader == 0 {
			select {
			case own <- u:
			default:
			}
		}
	})
	defer cancel()

	e2eharness.OpenTrade(t, a, b)
	b.SetTradeItem(t, tradeSlotNonTraded, bBag, bSlot)

	// 8 changes on A's side: 3x (place, clear) the linen, then gold 100 and back to 0.
	const changes = 8
	for i := 0; i < 3; i++ {
		a.SetTradeItem(t, 0, bag, slot)
		if err := a.World.ClearTradeItem(0); err != nil {
			e2eharness.HarnessFailf(t, "ClearTradeItem: %v", err)
		}
		time.Sleep(150 * time.Millisecond)
	}
	a.SetTradeGold(t, 100)
	a.SetTradeGold(t, 0)

	// Drain anything about A's side sent before the cast.
	for len(own) > 0 {
		<-own
	}

	if err := a.World.SendPacketRaw(opCmsgCastSpell, castOnTradeSlot(spellEnchantBracerMinorHealth)); err != nil {
		e2eharness.HarnessFailf(t, "cast on trade slot: %v", err)
	}

	// The enchant has a cast time; the server stores it on A's trade (TradeData::SetSpell) once
	// the cast bar completes and sends both sides an update.
	var got tradeUpdate
	deadline := time.After(15 * time.Second)
wait:
	for {
		select {
		case u := <-own:
			if u.spell == spellEnchantBracerMinorHealth {
				got = u
				break wait
			}
		case <-deadline:
			e2eharness.Preconditionf(t, "no own-side SMSG_TRADE_STATUS_EXTENDED carrying spell %d (enchant not set on the trade)",
				spellEnchantBracerMinorHealth)
		}
	}

	const want = 1 + changes
	if got.updateSeq != want {
		e2eharness.Assertf(t, "own-side update sequence %d, want %d (1 + %d changes): the client drops it when below %d",
			got.updateSeq, want, changes, want)
	}
	a.CancelTrade(t)
	_ = a.WaitTradeCancelled(t, 5*time.Second)
	t.Logf("PASS own-side update seq=%d acceptSeq=%d spell=%d after %d changes", got.updateSeq, got.acceptSeq, got.spell, changes)
}
