//go:build e2e

package effects_test

import (
	"bytes"
	"encoding/binary"
	"slices"
	"sync"
	"testing"
	"time"

	_ "github.com/go-sql-driver/mysql"

	"github.com/azerothcore/AzerothGhost/e2e/e2eharness"
	"github.com/azerothcore/azerothcore-wotlk/e2e/internal/meta"
)

const (
	spellChainLightningR8 uint32 = 49271
	smsgSpellGo           uint16 = 0x0132
	spellMissReflect      uint8  = 11
)

// Issue: https://github.com/azerothcore/azerothcore-wotlk/issues/21627
//
// Chain Lightning redirected into Grounding Totem must be consumed by the totem: no jump to
// the grounded shaman or to anyone else around the totem. A second cast once the totem is
// gone must still chain, so the first cast's single target can only come from the redirect.
func TestAC_21627_GroundingTotemConsumesChainLightning(t *testing.T) {
	meta.Begin(t, meta.TestMeta{
		Tags:     []string{"short", "spells", "issue", "multi_bot"},
		Runtime:  "short",
		Issue:    21627,
		Category: "spells/effects",
	})

	bots := e2eharness.NewScenario(t, e2eharness.ScenarioOpts{
		Prefix: "GrdCL",
		Bots: []e2eharness.BotSpec{
			{Role: "caster", Race: e2eharness.RaceDraenei, Class: e2eharness.ClassShaman, Level: 80, LearnAllClass: true},
			{Role: "grounder", Race: e2eharness.RaceOrc, Class: e2eharness.ClassShaman, Level: 80, LearnAllClass: true},
			{Role: "bystander", Race: e2eharness.RaceOrc, Class: e2eharness.ClassWarrior, Level: 80},
		},
	})
	caster := e2eharness.ByRole(t, bots, "caster")
	grounder := e2eharness.ByRole(t, bots, "grounder")
	bystander := e2eharness.ByRole(t, bots, "bystander")
	t.Cleanup(func() { logOutOfWorld(t, bots) })

	pad := e2eharness.PackagePad(t)
	grounder.TeleportPad(t, pad)
	bystander.Teleport(t, pad.X+3, pad.Y, pad.Z, pad.Map)
	caster.Teleport(t, pad.X+20, pad.Y, pad.Z, pad.Map)

	grounder.GiveTotems(t)
	for _, b := range bots {
		b.CombatReady(t)
	}
	caster.CheatPower(t)
	caster.GM(t, ".cheat cooldown on")
	e2eharness.EnableHostilePvP(t, caster, grounder)
	bystander.EnablePvP(t)

	// A totem takes its owner's faction when summoned, so it is dropped with GM mode off:
	// a GM's totem is friendly to everyone and can't take the caster's spell.
	// Totems left on the pad by an earlier run live for 45s, so only a new one is ours.
	known := make(map[uint64]struct{})
	for _, u := range grounder.UnitsByEntry(120, e2eharness.CreatureGroundingTotem) {
		known[u.GUID] = struct{}{}
	}
	grounder.CastMust(t, e2eharness.SpellGroundingTotem, 0, 10*time.Second)
	totem := grounder.WaitNewUnits(t, known, []uint32{e2eharness.CreatureGroundingTotem}, 15*time.Second)[0].GUID
	caster.WaitUnitGUID(t, grounder.GUID, 10*time.Second)
	caster.WaitUnitGUID(t, bystander.GUID, 10*time.Second)
	caster.WaitUnitGUID(t, totem, 10*time.Second)

	e2eharness.WaitAura(t, grounder.World, e2eharness.SpellGroundingTotemEffect, 5*time.Second)

	grounded := castChainLightning(t, caster, grounder.GUID)
	t.Logf("grounded Chain Lightning targets: %#x (totem=0x%X grounder=0x%X bystander=0x%X)",
		grounded, totem, grounder.GUID, bystander.GUID)
	if !slices.Contains(grounded, totem) {
		e2eharness.Preconditionf(t, "Chain Lightning was not redirected to the totem (targets %#x)", grounded)
	}
	if len(grounded) != 1 {
		e2eharness.ConfirmedBugf(t, 21627, "grounded Chain Lightning jumped on from the totem: targets %#x", grounded)
	}

	if !grounder.TryWaitAuraGone(t, e2eharness.SpellGroundingTotemEffect, 5*time.Second) {
		e2eharness.Preconditionf(t, "Grounding Totem Effect still up after the totem took a spell")
	}

	free := castChainLightning(t, caster, grounder.GUID)
	t.Logf("ungrounded Chain Lightning targets: %#x", free)
	// Players of an earlier run still logging out may take the jumps instead of the bystander.
	if !slices.Contains(free, grounder.GUID) || len(free) < 2 {
		e2eharness.Assertf(t, "Chain Lightning without Grounding Totem did not chain: targets %#x", free)
	}

	t.Logf("PASS AC#21627 Grounding Totem took the whole Chain Lightning, which chains again once the totem is gone")
}

// logOutOfWorld logs bots out instead of leaving them to the harness, which only closes the
// socket: the server then keeps each character in the world for DisconnectToleranceInterval
// (60s by default), and these stay PvP-flagged in combat on the package pad, where the next
// test's hunter traps fire on them instead of on its dummy.
func logOutOfWorld(t *testing.T, bots []*e2eharness.ScenarioBot) {
	t.Helper()
	for _, b := range bots {
		// .combatstop acts on the selected player, so select self first.
		_ = b.World.SetTarget(b.GUID)
		b.CombatStop(t)
	}
	for _, b := range bots {
		if err := b.World.SendLogout(); err != nil {
			e2eharness.HarnessFailf(t, "%s logout request: %v", b.Name, err)
		}
	}
	// Not in combat, a logout takes at most the 20s countdown.
	for _, b := range bots {
		if err := b.World.WaitForLogout(30 * time.Second); err != nil {
			e2eharness.HarnessFailf(t, "%s did not log out: %v", b.Name, err)
		}
	}
}

// castChainLightning casts Chain Lightning at target and returns every target of the
// caster's SMSG_SPELL_GO for it, hit or missed: a resist must not pose as a missing jump.
func castChainLightning(t *testing.T, caster *e2eharness.ScenarioBot, target uint64) []uint64 {
	t.Helper()
	var (
		mu      sync.Mutex
		targets []uint64
		seen    = make(chan struct{}, 1)
	)
	cancel := caster.World.AddPacketHook(func(opcode uint16, data []byte) {
		if opcode != smsgSpellGo {
			return
		}
		got, ok := parseSpellGoTargets(data, caster.GUID, spellChainLightningR8)
		if !ok {
			return
		}
		mu.Lock()
		targets = got
		mu.Unlock()
		select {
		case seen <- struct{}{}:
		default:
		}
	})
	defer cancel()

	if err := caster.World.SetTarget(target); err != nil {
		e2eharness.Preconditionf(t, "SetTarget 0x%X: %v", target, err)
	}
	caster.Face(t, target)
	res := caster.Cast(t, spellChainLightningR8, target, 10*time.Second)
	if !res.Success {
		e2eharness.Preconditionf(t, "Chain Lightning failed: %s", e2eharness.SpellFailReasonName(res.FailReason))
	}
	select {
	case <-seen:
	case <-time.After(5 * time.Second):
		e2eharness.HarnessFailf(t, "no SMSG_SPELL_GO for Chain Lightning")
	}
	mu.Lock()
	defer mu.Unlock()
	return targets
}

// parseSpellGoTargets reads the hit and miss target lists of an SMSG_SPELL_GO cast by
// caster: packed caster, packed caster unit, castCount u8, spellId u32, castFlags u32,
// time u32, hitCount u8 and a raw u64 per hit, then missCount u8 and per miss a raw u64,
// the miss condition u8 and, for SPELL_MISS_REFLECT, the reflect result u8.
func parseSpellGoTargets(data []byte, caster uint64, spellID uint32) ([]uint64, bool) {
	r := bytes.NewReader(data)
	if guid, err := readPackedGUID(r); err != nil || guid != caster {
		return nil, false
	}
	if _, err := readPackedGUID(r); err != nil {
		return nil, false
	}
	var head struct {
		CastCount uint8
		SpellID   uint32
		CastFlags uint32
		Time      uint32
		HitCount  uint8
	}
	if err := binary.Read(r, binary.LittleEndian, &head); err != nil || head.SpellID != spellID {
		return nil, false
	}
	targets := make([]uint64, head.HitCount)
	if err := binary.Read(r, binary.LittleEndian, targets); err != nil {
		return nil, false
	}
	missCount, err := r.ReadByte()
	if err != nil {
		return nil, false
	}
	for range missCount {
		var miss struct {
			GUID      uint64
			Condition uint8
		}
		if err := binary.Read(r, binary.LittleEndian, &miss); err != nil {
			return nil, false
		}
		if miss.Condition == spellMissReflect {
			if _, err := r.ReadByte(); err != nil {
				return nil, false
			}
		}
		targets = append(targets, miss.GUID)
	}
	return targets, true
}
