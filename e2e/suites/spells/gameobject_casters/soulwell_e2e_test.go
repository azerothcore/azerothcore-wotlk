//go:build e2e

package gameobjectcasters_test

import (
	"fmt"
	"testing"
	"time"

	"github.com/azerothcore/AzerothGhost/e2e/e2eharness"
	"github.com/azerothcore/azerothcore-wotlk/e2e/internal/meta"
)

const (
	spellCreateSoulwell       uint32 = 58889
	goSoulwell                uint32 = 193169
	spellCreateFelHealthstone uint32 = 58890
	itemFelHealthstone        uint32 = 36892

	spellInvisibility uint32 = 32612
	// An invisibility aura RemoveAurasByType can't remove. Outside an arena its script ends it within
	// about 3 seconds.
	spellArenaPreparation uint32 = 32727

	// The healthstone spell reaches 5 yards plus the combat reach of both players.
	warlockDistance float32 = 25
)

// A Soulwell casts the healthstone spell itself, so a group member who can reach it gets a stone
// however far away the warlock stands, and even while the Soulwell can't detect them.
// Issue: https://github.com/azerothcore/azerothcore-wotlk/issues/29328
func TestAC_29328_SoulwellCastsHealthstone(t *testing.T) {
	meta.Begin(t, meta.TestMeta{
		Tags:     []string{"short", "spells", "issue", "multi_bot"},
		Runtime:  "short",
		Issue:    29328,
		Category: "spells/gameobject_casters",
	})

	bots := e2eharness.NewScenario(t, e2eharness.ScenarioOpts{
		Prefix: "GoSoulw",
		Bots: []e2eharness.BotSpec{
			{Role: "warlock", Race: e2eharness.RaceHuman, Class: e2eharness.ClassWarlock, Level: 80},
			{Role: "clicker", Race: e2eharness.RaceHuman, Class: e2eharness.ClassMage, Level: 80},
		},
	})
	warlock, clicker := bots[0], bots[1]
	pad := e2eharness.PackagePad(t)
	e2eharness.FormPartyAtPad(t, pad, warlock, clicker)
	gmOff(t, warlock)
	gmOff(t, clicker)

	watch := watchSpells(t, clicker)
	warlock.CastSelfGM(t, spellCreateSoulwell)
	// A Soulwell stays for 3 minutes and gives nothing once its warlock is gone, so one left by an
	// earlier run may still be here: take the one this cast summoned.
	soulwell := watch.waitSummoned(spellCreateSoulwell, goSoulwell, 10*time.Second)
	if soulwell == 0 {
		e2eharness.Preconditionf(t, "Create Soulwell (%d) summoned no Soulwell (%d)", spellCreateSoulwell, goSoulwell)
	}

	warlock.Teleport(t, pad.X+warlockDistance, pad.Y, pad.Z, pad.Map)
	warlock.FlushWorld(t)

	clicker.ArmAllWaiters()
	for _, tc := range []struct {
		name string
		aura uint32
	}{
		{name: "warlock out of range"},
		{name: "clicker invisible", aura: spellInvisibility},
		{name: "clicker in arena preparation", aura: spellArenaPreparation},
	} {
		t.Run(tc.name, func(t *testing.T) {
			if err := clicker.World.SetTarget(clicker.World.CharGUID()); err != nil {
				e2eharness.HarnessFailf(t, "target self: %v", err)
			}
			e2eharness.MustGM(t, clicker.World, fmt.Sprintf(".additem %d -1", itemFelHealthstone))
			if tc.aura != 0 {
				e2eharness.MustGM(t, clicker.World, fmt.Sprintf(".aura %d", tc.aura))
				defer e2eharness.MustGM(t, clicker.World, fmt.Sprintf(".unaura %d", tc.aura))
				e2eharness.WaitAura(t, clicker.World, tc.aura, 5*time.Second)
			}
			clicker.FlushWorld(t)
			clicker.DrainItemPushes()
			watch.forgetCasts(spellCreateFelHealthstone)

			clicker.GameObjectUse(t, soulwell)
			if _, err := clicker.WaitItemPushEntry(itemFelHealthstone, 5*time.Second); err != nil {
				e2eharness.ConfirmedBugf(t, 29328, "clicking the Soulwell 0x%X gave no Fel Healthstone (%d): %v",
					soulwell, itemFelHealthstone, err)
			}
			if tc.aura != 0 && !clicker.HasAura(tc.aura) {
				e2eharness.Preconditionf(t, "aura %d was gone by the time the stone arrived, so the click may "+
					"have been judged without it", tc.aura)
			}
			if !watch.waitCast(spellCreateFelHealthstone, 2*time.Second) {
				e2eharness.HarnessFailf(t, "got a stone but saw no SMSG_SPELL_GO for %d", spellCreateFelHealthstone)
			}
			if caster := watch.lastCaster(spellCreateFelHealthstone); caster != soulwell {
				e2eharness.Assertf(t, "0x%X cast the healthstone spell %d, not the Soulwell 0x%X",
					caster, spellCreateFelHealthstone, soulwell)
			}
			t.Logf("PASS the Soulwell 0x%X gave a Fel Healthstone", soulwell)
		})
	}
}
