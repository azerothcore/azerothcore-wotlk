//go:build e2e

package pets_test

import (
	"testing"
	"time"

	_ "github.com/go-sql-driver/mysql"

	"github.com/azerothcore/AzerothGhost/e2e/e2eharness"
	"github.com/azerothcore/azerothcore-wotlk/e2e/internal/meta"
)

// Player pets heal out of combat by the spirit ratios of their creature template's class, the
// formula players use (gtOCTRegenHP for the first 50 spirit, gtRegenHPPerSpt past it). The
// Voidwalker is paladin class, so a level 10 one with 27 spirit heals 13 health per 2s tick.
// The old flat formula gave a pet with mana a quarter of its spirit per tick: 6.
//
// Drive: a level 10 warlock summons a Voidwalker with Summon Voidwalker, damages it to half
// health, then waits for the pet to leave combat.
// Oracle: the first out-of-combat health gain that does not reach max health matches the
// paladin level 10 ratios applied to the pet's UNIT_FIELD_STAT4 (spirit), within 1 for rounding.
// Expected: passes on a fixed core; on an unfixed one the gain is a quarter of the spirit and
// the test fails with AC#25038 CONFIRMED BUG.
//
// Issue: https://github.com/azerothcore/azerothcore-wotlk/issues/25038

const (
	petRegenLevel               = 10
	petRegenSpellSummonVoidwalk = uint32(697)
	petRegenItemSoulShard       = uint32(6265)
	petRegenUnitFieldStat4      = uint16(0x0058)
	// Paladin rows of gtOCTRegenHP and gtRegenHPPerSpt at level 10.
	petRegenPaladinBaseRatio = 0.255254
	petRegenPaladinMoreRatio = 0.185059
)

// petRegenExpectedTick mirrors Unit::OCTRegenHPPerSpirit for a paladin-class unit at level 10.
func petRegenExpectedTick(spirit uint32) uint32 {
	baseSpirit := float64(spirit)
	if baseSpirit > 50 {
		baseSpirit = 50
	}
	moreSpirit := float64(spirit) - baseSpirit
	return uint32((baseSpirit*petRegenPaladinBaseRatio + moreSpirit*petRegenPaladinMoreRatio) * 2)
}

func TestAC_25038_VoidwalkerRegenUsesClassSpiritRatio(t *testing.T) {
	meta.Begin(t, meta.TestMeta{
		Tags:     []string{"short", "combat", "pets", "issue"},
		Runtime:  "short",
		Issue:    25038,
		Category: "combat/pets",
	})

	warlock := e2eharness.NewSolo(t, e2eharness.ScenarioOpts{
		Prefix:        "PetRgn",
		Race:          e2eharness.RaceHuman,
		Class:         e2eharness.ClassWarlock,
		Level:         petRegenLevel,
		LearnAllClass: true,
	})
	warlock.TeleportPad(t, e2eharness.PackagePad(t))
	warlock.AddItemWait(t, petRegenItemSoulShard, 1)
	warlock.GM(t, ".cheat casttime on")

	warlock.CastMust(t, petRegenSpellSummonVoidwalk, 0, 15*time.Second)
	pet := warlock.WaitPlayerPet(t, 15*time.Second)

	var spirit uint32
	deadline := time.Now().Add(10 * time.Second)
	for spirit == 0 {
		if obj := warlock.World.GetObject(pet); obj != nil {
			spirit = obj.Value(petRegenUnitFieldStat4)
		}
		if spirit == 0 && time.Now().After(deadline) {
			e2eharness.Preconditionf(t, "spirit of Voidwalker 0x%X never reached the client", pet)
		}
		time.Sleep(50 * time.Millisecond)
	}
	want := petRegenExpectedTick(spirit)
	t.Logf("Voidwalker 0x%X: spirit %d, expected %d health per tick", pet, spirit, want)

	warlock.DamageToFraction(t, pet, 0.5, 10*time.Second)

	deadline = time.Now().Add(15 * time.Second)
	for warlock.UnitInCombat(pet) {
		if time.Now().After(deadline) {
			e2eharness.Preconditionf(t, "Voidwalker 0x%X still in combat after being damaged", pet)
		}
		time.Sleep(50 * time.Millisecond)
	}

	// A tick lands every 2 seconds; one that fills the pet is capped, so skip it.
	prev, maxHP := warlock.UnitHP(pet)
	deadline = time.Now().Add(10 * time.Second)
	for {
		if time.Now().After(deadline) {
			e2eharness.Preconditionf(t, "no regeneration tick on Voidwalker 0x%X (at %d/%d)", pet, prev, maxHP)
		}
		hp, curMax := warlock.UnitHP(pet)
		if hp >= curMax {
			e2eharness.Preconditionf(t, "Voidwalker 0x%X refilled before a partial tick (%d/%d)", pet, hp, curMax)
		}
		if hp > prev {
			gain := hp - prev
			t.Logf("Voidwalker 0x%X healed %d (%d -> %d of %d)", pet, gain, prev, hp, curMax)
			if gain+1 < want || gain > want+1 {
				e2eharness.ConfirmedBugf(t, 25038, "Voidwalker 0x%X with %d spirit healed %d per tick, want %d",
					pet, spirit, gain, want)
			}
			t.Logf("PASS Voidwalker 0x%X with %d spirit healed %d per tick (want %d)", pet, spirit, gain, want)
			return
		}
		prev, maxHP = hp, curMax
		time.Sleep(50 * time.Millisecond)
	}
}
