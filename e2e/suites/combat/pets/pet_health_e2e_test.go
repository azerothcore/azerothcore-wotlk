//go:build e2e

package pets_test

import (
	"fmt"
	"testing"
	"time"

	_ "github.com/go-sql-driver/mysql"

	"github.com/azerothcore/AzerothGhost/e2e/e2eharness"
	"github.com/azerothcore/azerothcore-wotlk/e2e/internal/meta"
)

// Dismissing or stabling a hunter pet strips its auras before the pet's health is cached for
// the next summon, so the lowered max health clamped the cached value and Call Pet brought a
// pet dismissed at full health back short of it.
//
// Drive: a level 80 hunter tames a wolf with `.pet create` and runs one Dismiss Pet / Call Pet
// cycle so the pet is built by the regular load path. It puts Commanding Shout (+2255 max
// health, saved with the pet's auras) on the pet, has it cast Full Heal on itself, then casts
// Dismiss Pet and Call Pet again.
// Oracle: once Commanding Shout is back on the called pet, its health is at least what it had
// when dismissed.
// Expected: passes on a fixed core; on an unfixed one the pet comes back short and the test
// fails with AC#25733 CONFIRMED BUG.
//
// Issue: https://github.com/azerothcore/azerothcore-wotlk/issues/25733

const (
	petHpNpcTameableWolf   = uint32(299)
	petHpSpellCommandShout = uint32(47440)
	petHpSpellDismissPet   = uint32(2641)
	petHpSpellCallPet      = uint32(883)
	petHpSpellFullHeal     = uint32(17683)
	petHpWaitTimeout       = 10 * time.Second
)

// waitPetHealth polls the pet's cached health until met(hp, max) holds or the timeout ends.
func waitPetHealth(bot *e2eharness.ScenarioBot, pet uint64, timeout time.Duration,
	met func(hp, maxHP uint32) bool) (hp, maxHP uint32, ok bool) {
	deadline := time.Now().Add(timeout)
	for {
		hp, maxHP = bot.UnitHP(pet)
		if maxHP != 0 && met(hp, maxHP) {
			return hp, maxHP, true
		}
		if time.Now().After(deadline) {
			return hp, maxHP, false
		}
		time.Sleep(50 * time.Millisecond)
	}
}

func dismissAndCallPet(t *testing.T, hunter *e2eharness.ScenarioBot, pet uint64) uint64 {
	t.Helper()
	hunter.CastMust(t, petHpSpellDismissPet, pet, 15*time.Second)
	hunter.WaitNoPlayerPet(t, 15*time.Second)
	hunter.CastMust(t, petHpSpellCallPet, 0, 15*time.Second)
	return hunter.WaitPlayerPet(t, 15*time.Second)
}

func TestAC_25733_CalledPetKeepsHealthAfterDismiss(t *testing.T) {
	meta.Begin(t, meta.TestMeta{
		Tags:     []string{"short", "combat", "pets", "issue"},
		Runtime:  "short",
		Issue:    25733,
		Category: "combat/pets",
	})

	hunter := e2eharness.NewSolo(t, e2eharness.ScenarioOpts{
		Prefix:        "PetHp",
		Race:          e2eharness.RaceDwarf,
		Class:         e2eharness.ClassHunter,
		Level:         80,
		LearnAllClass: true,
	})
	hunter.TeleportPad(t, e2eharness.PackagePad(t))
	// Lifts the global cooldown between the back-to-back Dismiss Pet and Call Pet casts.
	hunter.GM(t, ".cheat cooldown on")

	wolf := hunter.Spawn(t, petHpNpcTameableWolf, 15*time.Second)
	if wolf == 0 {
		e2eharness.Preconditionf(t, "failed to spawn wolf %d", petHpNpcTameableWolf)
	}
	if err := hunter.World.SetTarget(wolf); err != nil {
		e2eharness.HarnessFailf(t, "select wolf 0x%X: %v", wolf, err)
	}
	hunter.GM(t, ".pet create")
	pet := hunter.WaitPlayerPet(t, 15*time.Second)
	hp, maxHP := hunter.UnitHP(pet)
	t.Logf("pet 0x%X after .pet create: %d/%d", pet, hp, maxHP)

	// A `.pet create` pet misses part of the regular load, so its max health is not a called pet's.
	pet = dismissAndCallPet(t, hunter, pet)
	hp, maxHP = hunter.UnitHP(pet)
	t.Logf("pet 0x%X after the first call: %d/%d", pet, hp, maxHP)

	if err := hunter.World.SetTarget(pet); err != nil {
		e2eharness.HarnessFailf(t, "select pet 0x%X: %v", pet, err)
	}
	hunter.GM(t, fmt.Sprintf(".aura %d", petHpSpellCommandShout))
	hunter.WaitUnitAura(t, pet, petHpSpellCommandShout, petHpWaitTimeout)
	hunter.GM(t, fmt.Sprintf(".cast self %d", petHpSpellFullHeal))

	hpBefore, maxBefore, full := waitPetHealth(hunter, pet, petHpWaitTimeout, func(hp, maxHP uint32) bool {
		return hp == maxHP
	})
	if !full {
		e2eharness.Preconditionf(t, "pet 0x%X not at full health before dismiss (%d/%d)", pet, hpBefore, maxBefore)
	}
	t.Logf("pet 0x%X at %d/%d with Commanding Shout %d", pet, hpBefore, maxBefore, petHpSpellCommandShout)

	called := dismissAndCallPet(t, hunter, pet)

	// The saved auras and the saved health are applied in the same load callback, so the
	// restored shout marks the point where the called pet's health is final.
	deadline := time.Now().Add(petHpWaitTimeout)
	for !hunter.UnitHasAura(called, petHpSpellCommandShout) {
		if time.Now().After(deadline) {
			e2eharness.Preconditionf(t, "Commanding Shout %d not restored on called pet 0x%X",
				petHpSpellCommandShout, called)
		}
		time.Sleep(50 * time.Millisecond)
	}

	// Kept short so out-of-combat regeneration cannot refill a pet that came back short.
	hpAfter, maxAfter, kept := waitPetHealth(hunter, called, 2*time.Second, func(hp, maxHP uint32) bool {
		return hp >= hpBefore
	})
	if !kept {
		e2eharness.ConfirmedBugf(t, 25733, "pet 0x%X dismissed at %d/%d came back at %d/%d",
			called, hpBefore, maxBefore, hpAfter, maxAfter)
	}
	t.Logf("PASS pet 0x%X dismissed at %d/%d came back at %d/%d", called, hpBefore, maxBefore, hpAfter, maxAfter)
}
