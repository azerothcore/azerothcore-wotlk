//go:build e2e

package aura_test

import (
	"bytes"
	"encoding/binary"
	"fmt"
	"sync/atomic"
	"testing"
	"time"

	_ "github.com/go-sql-driver/mysql"

	"github.com/azerothcore/AzerothGhost/e2e/e2eharness"
	"github.com/azerothcore/azerothcore-wotlk/e2e/internal/meta"
)

// Kill Command (34026) makes the hunter cast 34027 on itself, which triggers 58914 on the pet.
// Both have the ranged damage class, and Misdirection (34477) can proc from triggered spells,
// so the self-buff consumed Misdirection before any attack landed. Misdirection now ignores
// positive spells.
//
// Drive: a level 80 hunter tames a wolf with `.pet create`, casts Misdirection on it, then
// Kill Command; then it forces 2653 "Damage 100 (TEST)" on an Unkillable Test Dummy with `.cast`.
// Oracle: Misdirection (34477) is still on the hunter after Kill Command's 34027 lands, and the
// damaging hit on the dummy consumes it.
//
// Issue: https://github.com/azerothcore/azerothcore-wotlk/issues/27142

const (
	mdSpellMisdirection    = uint32(34477)
	mdSpellKillCommand     = uint32(34026)
	mdSpellKillCommandBuff = uint32(34027)
	mdNpcTameableWolf      = uint32(299)
	// Unkillable Test Dummy: takes real damage (training dummies zero it); the hunter's god
	// mode absorbs its swings.
	mdNpcAttackTarget       = uint32(32171)
	mdMisdirectionKeptAfter = 1 * time.Second
	// Damage 100 (TEST): instant magic-class damage on an enemy, no weapon or cost.
	mdSpellTestDamage  = uint32(2653)
	mdOpSpellDamageLog = uint16(0x0250) // SMSG_SPELLNONMELEEDAMAGELOG
)

func TestAC_27142_KillCommandKeepsMisdirection(t *testing.T) {
	meta.Begin(t, meta.TestMeta{
		Tags:     []string{"short", "spells", "issue"},
		Runtime:  "short",
		Issue:    27142,
		Category: "spells/aura",
	})

	hunter := e2eharness.NewSolo(t, e2eharness.ScenarioOpts{
		Prefix:        "MisDir",
		Race:          e2eharness.RaceDwarf,
		Class:         e2eharness.ClassHunter,
		Level:         80,
		LearnAllClass: true,
	})
	hunter.TeleportPad(t, e2eharness.PackagePad(t))

	wolf := hunter.Spawn(t, mdNpcTameableWolf, 15*time.Second)
	if wolf == 0 {
		e2eharness.Preconditionf(t, "failed to spawn wolf %d", mdNpcTameableWolf)
	}
	if err := hunter.World.SetTarget(wolf); err != nil {
		e2eharness.HarnessFailf(t, "select wolf 0x%X: %v", wolf, err)
	}
	hunter.GM(t, ".pet create")
	pet := hunter.WaitPlayerPet(t, 15*time.Second)

	dummy := hunter.Spawn(t, mdNpcAttackTarget, 15*time.Second)
	if dummy == 0 {
		e2eharness.Preconditionf(t, "failed to spawn dummy %d", mdNpcAttackTarget)
	}

	hunter.CombatReadyFull(t)
	hunter.GM(t, ".cooldown")

	hunter.CastMust(t, mdSpellMisdirection, pet, 10*time.Second)
	hunter.AssertHasAura(t, mdSpellMisdirection)

	hunter.CastMust(t, mdSpellKillCommand, 0, 10*time.Second)
	if !waitSelfAura(hunter, mdSpellKillCommandBuff, 5*time.Second) {
		e2eharness.Preconditionf(t, "Kill Command never applied %d to the hunter (auras=%v)",
			mdSpellKillCommandBuff, hunter.World.SelfAuras())
	}
	hunter.AssertAuraRemains(t, mdSpellMisdirection, mdMisdirectionKeptAfter, 27142)
	t.Logf("Misdirection %d kept after Kill Command (pet=0x%X)", mdSpellMisdirection, pet)

	var hits atomic.Int32
	cancel := hunter.World.AddPacketHook(func(opcode uint16, data []byte) {
		if opcode != mdOpSpellDamageLog {
			return
		}
		r := bytes.NewReader(data)
		if _, ok := readPackedGUID(r); !ok { // target
			return
		}
		caster, ok := readPackedGUID(r)
		var spellID uint32
		if ok && caster == hunter.GUID && binary.Read(r, binary.LittleEndian, &spellID) == nil &&
			spellID == mdSpellTestDamage {
			hits.Add(1)
		}
	})
	t.Cleanup(cancel)

	if err := hunter.World.SetTarget(dummy); err != nil {
		e2eharness.HarnessFailf(t, "select dummy 0x%X: %v", dummy, err)
	}
	for attempt := 0; attempt < 3 && hits.Load() == 0; attempt++ {
		hunter.GM(t, fmt.Sprintf(".cast %d", mdSpellTestDamage))
		hunter.TryWaitAuraGone(t, mdSpellMisdirection, 3*time.Second)
	}
	if hits.Load() == 0 {
		e2eharness.Preconditionf(t, "spell %d never hit dummy 0x%X", mdSpellTestDamage, dummy)
	}
	if !hunter.TryWaitAuraGone(t, mdSpellMisdirection, 3*time.Second) {
		e2eharness.Assertf(t, "spell %d hit dummy 0x%X but never consumed Misdirection %d (auras=%v)",
			mdSpellTestDamage, dummy, mdSpellMisdirection, hunter.World.SelfAuras())
	}
	t.Logf("PASS Kill Command kept Misdirection; spell %d on dummy 0x%X consumed it", mdSpellTestDamage, dummy)
}

func waitSelfAura(bot *e2eharness.ScenarioBot, spellID uint32, timeout time.Duration) bool {
	deadline := time.Now().Add(timeout)
	for time.Now().Before(deadline) {
		if bot.HasAura(spellID) {
			return true
		}
		time.Sleep(50 * time.Millisecond)
	}
	return false
}
