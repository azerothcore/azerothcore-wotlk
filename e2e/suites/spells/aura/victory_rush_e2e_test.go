//go:build e2e

package aura_test

import (
	"testing"
	"time"

	_ "github.com/go-sql-driver/mysql"

	"github.com/azerothcore/AzerothGhost/e2e/e2eharness"
	"github.com/azerothcore/azerothcore-wotlk/e2e/internal/meta"
)

// A killing blow dealt with Victory Rush (34428) must grant Victorious (32216) again, since the
// kill yields experience like any other. The script removes Victorious on cast, then the kill
// re-applies it; a Victorious charge dropped on the same Victory Rush hit takes the fresh aura away.
//
// Drive: a level 80 warrior kills a level 80 primer mob with `.damage` to gain Victorious, brings
// a second level 80 mob down to a sliver of health, then finishes it with Victory Rush.
// Oracle: Victorious is on the warrior after the Victory Rush kill and stays there.
// Expected: passes on a fixed core; on an unfixed one the test fails with AC#5156 CONFIRMED BUG.
//
// Issue: https://github.com/azerothcore/azerothcore-wotlk/issues/5156

const (
	vrSpellVictoryRush = uint32(34428)
	vrSpellVictorious  = uint32(32216)
	// Plain level 80 hostile humanoids without scripts; level 80 keeps them above the
	// warrior's grey level, which the kill proc requires.
	vrNpcPrimer = uint32(27434)
	vrNpcTarget = uint32(29921)
	// Low enough that a naked level 80 Victory Rush finishes the target.
	vrTargetHealthFraction = 0.005
	vrVictoriousKeptAfter  = 1500 * time.Millisecond
	vrAttempts             = 5
)

func TestAC_5156_VictoryRushKillGrantsVictorious(t *testing.T) {
	meta.Begin(t, meta.TestMeta{
		Tags:     []string{"short", "spells", "issue"},
		Runtime:  "short",
		Issue:    5156,
		Category: "spells/aura",
	})

	warrior := e2eharness.NewSolo(t, e2eharness.ScenarioOpts{
		Prefix:        "VicRush",
		Race:          e2eharness.RaceHuman,
		Class:         e2eharness.ClassWarrior,
		Level:         80,
		LearnAllClass: true,
	})
	// A levelled-up bot keeps level 1 weapon skills, so nearly every Victory Rush would miss.
	warrior.GM(t, ".maxskill")
	warrior.TeleportPad(t, e2eharness.PackagePad(t))

	target := warrior.Spawn(t, vrNpcTarget, 15*time.Second)
	if target == 0 {
		e2eharness.Preconditionf(t, "failed to spawn target %d", vrNpcTarget)
	}

	// A Victory Rush that misses, is dodged or parried still spends Victorious, so each attempt
	// earns a fresh one from a new primer kill.
	for attempt := 1; attempt <= vrAttempts; attempt++ {
		primer := warrior.Spawn(t, vrNpcPrimer, 15*time.Second)
		if primer == 0 {
			e2eharness.Preconditionf(t, "failed to spawn primer %d", vrNpcPrimer)
		}
		warrior.CombatReadyFull(t)

		warrior.DamageToFraction(t, target, vrTargetHealthFraction, 20*time.Second)
		warrior.DamageKill(t, []uint64{primer}, 100000, 10*time.Second)
		if !waitForSelfAura(warrior, vrSpellVictorious, 5*time.Second) {
			e2eharness.Preconditionf(t, "killing primer 0x%X never granted Victorious %d (auras=%v)",
				primer, vrSpellVictorious, warrior.World.SelfAuras())
		}

		warrior.Face(t, target)
		res := warrior.Cast(t, vrSpellVictoryRush, target, 10*time.Second)
		if !res.Success {
			e2eharness.Preconditionf(t, "Victory Rush %d failed on target 0x%X: %s", vrSpellVictoryRush, target,
				e2eharness.SpellFailReasonName(res.FailReason))
		}

		hp, maxHP := warrior.UnitHP(target)
		deadline := time.Now().Add(3 * time.Second)
		for hp > 0 && time.Now().Before(deadline) {
			time.Sleep(50 * time.Millisecond)
			hp, maxHP = warrior.UnitHP(target)
		}
		if hp > 0 {
			t.Logf("attempt %d: Victory Rush left target 0x%X at %d/%d, retrying", attempt, target, hp, maxHP)
			continue
		}
		t.Logf("attempt %d: Victory Rush killed target 0x%X", attempt, target)

		if !waitForSelfAura(warrior, vrSpellVictorious, 2*time.Second) {
			e2eharness.ConfirmedBugf(t, 5156, "Victory Rush killing blow on 0x%X did not grant Victorious %d (auras=%v)",
				target, vrSpellVictorious, warrior.World.SelfAuras())
		}
		warrior.AssertAuraRemains(t, vrSpellVictorious, vrVictoriousKeptAfter, 5156)
		t.Logf("PASS Victory Rush killing blow on 0x%X granted Victorious %d", target, vrSpellVictorious)
		return
	}
	e2eharness.Preconditionf(t, "Victory Rush never landed a killing blow in %d attempts", vrAttempts)
}
