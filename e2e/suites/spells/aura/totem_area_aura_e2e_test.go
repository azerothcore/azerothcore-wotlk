//go:build e2e

package aura_test

import (
	"testing"
	"time"

	_ "github.com/go-sql-driver/mysql"

	"github.com/azerothcore/AzerothGhost/e2e/e2eharness"
	"github.com/azerothcore/azerothcore-wotlk/e2e/internal/meta"
)

const (
	spellStoneskinTotem   = uint32(58753)
	spellManaSpringTotem  = uint32(58774)
	spellWindfuryTotem    = uint32(8512)
	spellStoneclawTotem   = uint32(58582)
	spellStoneskinAura    = uint32(58754)
	spellManaSpringAura   = uint32(58777)
	spellWindfuryAura     = uint32(8515)
	spellStoneclawAbsorb  = uint32(55277)
	creatureStoneskin     = uint32(31176)
	creatureManaSpring    = uint32(31190)
	creatureWindfury      = uint32(6112)
	creatureStoneclaw     = uint32(31122)
	totemAuraSettleWindow = 2 * time.Second
)

// Issue: https://github.com/azerothcore/azerothcore-wotlk/issues/14552
//
// A totem's party/raid area aura reaches the shaman and the party, but no other totem: each of
// Stoneskin, Mana Spring and Windfury Totem carries only its own aura, and none picks up a
// grouped paladin's Devotion Aura. Stoneclaw Totem's absorb, cast straight on each of the
// shaman's totems rather than spread as an area aura, must still land on the other totems.
func TestAC_14552_TotemsSkipOtherAreaAuras(t *testing.T) {
	meta.Begin(t, meta.TestMeta{
		Tags:     []string{"short", "spells", "issue", "multi_bot"},
		Runtime:  "short",
		Issue:    14552,
		Category: "spells/aura",
	})

	bots := e2eharness.NewScenario(t, e2eharness.ScenarioOpts{
		Prefix: "TotAura",
		Bots: []e2eharness.BotSpec{
			{Role: "shaman", Race: e2eharness.RaceDraenei, Class: e2eharness.ClassShaman, Level: 80, LearnAllClass: true},
			{Role: "paladin", Race: e2eharness.RaceHuman, Class: e2eharness.ClassPaladin, Level: 80, LearnAllClass: true},
		},
	})
	shaman := e2eharness.ByRole(t, bots, "shaman")
	paladin := e2eharness.ByRole(t, bots, "paladin")

	pad := e2eharness.PackagePad(t)
	e2eharness.FormPartyAtPad(t, pad, shaman, paladin)
	defer e2eharness.DisbandParty(t, shaman, paladin)
	if !shaman.InGroup() || !paladin.InGroup() {
		e2eharness.Preconditionf(t, "bots not grouped shaman=%v paladin=%v", shaman.InGroup(), paladin.InGroup())
	}

	shaman.GiveTotems(t)
	for _, spellID := range []uint32{spellStoneskinTotem, spellManaSpringTotem, spellWindfuryTotem, spellStoneclawTotem} {
		shaman.Learn(t, spellID)
	}
	shaman.CheatPower(t)
	shaman.GM(t, ".cheat cooldown on")
	// Stoneclaw's shield goes through a spell its totem casts on the shaman, which a GM can't take.
	for _, b := range bots {
		b.GM(t, ".gm off")
		b.FlushWorld(t)
	}

	paladin.Learn(t, spellDevotionAura)
	paladin.CastMust(t, spellDevotionAura, 0, 10*time.Second)

	// Totems left on the pad by an earlier run are not ours.
	known := make(map[uint64]struct{})
	for _, u := range shaman.UnitsByEntry(120, creatureStoneskin, creatureManaSpring, creatureWindfury, creatureStoneclaw) {
		known[u.GUID] = struct{}{}
	}
	summon := func(spellID, entry uint32) uint64 {
		t.Helper()
		shaman.CastMust(t, spellID, 0, 10*time.Second)
		guid := shaman.WaitNewUnits(t, known, []uint32{entry}, 15*time.Second)[0].GUID
		known[guid] = struct{}{}
		return guid
	}

	type totem struct {
		name string
		guid uint64
		aura uint32
	}
	totems := []totem{
		{"Stoneskin", summon(spellStoneskinTotem, creatureStoneskin), spellStoneskinAura},
		{"Mana Spring", summon(spellManaSpringTotem, creatureManaSpring), spellManaSpringAura},
		{"Windfury", summon(spellWindfuryTotem, creatureWindfury), spellWindfuryAura},
	}

	for _, tm := range totems {
		if !waitForUnitAura(shaman, tm.guid, tm.aura, 8*time.Second) {
			e2eharness.Preconditionf(t, "%s Totem 0x%X never got its own aura %d", tm.name, tm.guid, tm.aura)
		}
		if !waitForSelfAura(shaman, tm.aura, 8*time.Second) {
			e2eharness.Assertf(t, "shaman never got %s Totem's aura %d", tm.name, tm.aura)
		}
	}
	if !waitForSelfAura(shaman, spellDevotionAura, 8*time.Second) {
		e2eharness.Preconditionf(t, "Devotion Aura %d never reached the grouped shaman", spellDevotionAura)
	}

	// Area auras refresh their targets every 500ms, so a leak shows up well inside this window.
	others := []uint32{spellDevotionAura}
	for _, tm := range totems {
		others = append(others, tm.aura)
	}
	deadline := time.Now().Add(totemAuraSettleWindow)
	for time.Now().Before(deadline) {
		for _, tm := range totems {
			for _, aura := range others {
				if aura != tm.aura && shaman.UnitHasAura(tm.guid, aura) {
					e2eharness.ConfirmedBugf(t, 14552, "%s Totem 0x%X carries area aura %d it did not cast",
						tm.name, tm.guid, aura)
				}
			}
		}
		time.Sleep(100 * time.Millisecond)
	}
	t.Logf("PASS totems carry only their own area aura: Stoneskin=0x%X Mana Spring=0x%X Windfury=0x%X",
		totems[0].guid, totems[1].guid, totems[2].guid)

	// Stoneclaw replaces Stoneskin in the earth slot and shields the shaman's other totems.
	stoneclaw := summon(spellStoneclawTotem, creatureStoneclaw)
	for _, tm := range totems[1:] {
		if !waitForUnitAura(shaman, tm.guid, spellStoneclawAbsorb, 5*time.Second) {
			e2eharness.Assertf(t, "Stoneclaw Totem 0x%X did not shield %s Totem 0x%X with %d",
				stoneclaw, tm.name, tm.guid, spellStoneclawAbsorb)
		}
	}
	t.Logf("PASS AC#14552 Stoneclaw Totem 0x%X shielded Mana Spring and Windfury Totems with %d",
		stoneclaw, spellStoneclawAbsorb)
}

// waitForUnitAura polls the bot's object cache until guid carries spellID or the timeout elapses.
func waitForUnitAura(bot *e2eharness.ScenarioBot, guid uint64, spellID uint32, timeout time.Duration) bool {
	deadline := time.Now().Add(timeout)
	for time.Now().Before(deadline) {
		if bot.UnitHasAura(guid, spellID) {
			return true
		}
		time.Sleep(50 * time.Millisecond)
	}
	return false
}
