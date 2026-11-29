//go:build e2e

package pets_test

import (
	"bytes"
	"encoding/binary"
	"fmt"
	"testing"
	"time"

	_ "github.com/go-sql-driver/mysql"

	"github.com/azerothcore/AzerothGhost/client"
	"github.com/azerothcore/AzerothGhost/e2e/e2eharness"
	"github.com/azerothcore/azerothcore-wotlk/e2e/internal/meta"
)

const (
	spellSummonSuccubus     = 712
	spellSoulLink           = 19028
	spellSoulLinkSplit      = 25228
	spellLesserInvisibility = 7870
	spellGarrote            = 48676
	spellStealth            = 1784
	itemSoulShard           = 6265
	creatureSuccubus        = 1863

	petActReaction           uint8  = 0x06
	petReactPassive          uint32 = 0
	petReactDefensive        uint32 = 1
	cmsgPetSpellAutocast     uint16 = 0x2F3
	spellFailAffectingCombat uint8  = 1
	garroteDuration                 = 18 * time.Second
)

type soulLinkDuel struct {
	rogue, warlock *e2eharness.ScenarioBot
	pet            uint64
}

// setupSoulLinkDuel logs in a Human rogue and an Orc warlock with a passive Soul Linked Succubus,
// both flagged for PvP on the package pad.
func setupSoulLinkDuel(t *testing.T, prefix string, invisibilityAutocast bool) soulLinkDuel {
	t.Helper()
	bots := e2eharness.NewScenario(t, e2eharness.ScenarioOpts{
		Prefix: prefix,
		Bots: []e2eharness.BotSpec{
			{Role: "rogue", Race: e2eharness.RaceHuman, Class: e2eharness.ClassRogue, Level: 80, LearnAllClass: true},
			{Role: "warlock", Race: e2eharness.RaceOrc, Class: e2eharness.ClassWarlock, Level: 80, LearnAllClass: true},
		},
	})
	d := soulLinkDuel{rogue: e2eharness.ByRole(t, bots, "rogue"), warlock: e2eharness.ByRole(t, bots, "warlock")}
	e2eharness.TeleportAllPad(t, bots, e2eharness.PackagePad(t))

	d.warlock.AddItem(t, itemSoulShard, 1)
	d.warlock.Learn(t, spellSummonSuccubus)
	_ = d.warlock.CastOrGM(t, spellSummonSuccubus, 0, 20*time.Second)
	d.pet = d.warlock.WaitPlayerPet(t, 25*time.Second)
	if obj := d.warlock.World.GetObject(d.pet); obj == nil || obj.Value(client.UnitFieldEntry) != creatureSuccubus {
		e2eharness.Preconditionf(t, "pet 0x%X is not a Succubus", d.pet)
	}
	setPetReact(t, d.warlock, d.pet, petReactPassive)
	setPetAutocast(t, d.warlock, d.pet, spellLesserInvisibility, invisibilityAutocast)

	d.warlock.Learn(t, spellSoulLink)
	d.warlock.CastMust(t, spellSoulLink, 0, 10*time.Second)
	e2eharness.WaitAura(t, d.warlock.World, spellSoulLinkSplit, 5*time.Second)

	e2eharness.EnableHostilePvP(t, d.rogue, d.warlock)
	return d
}

func setPetReact(t *testing.T, owner *e2eharness.ScenarioBot, pet uint64, react uint32) {
	t.Helper()
	if err := owner.World.PetAction(pet, client.MakePetActionButton(react, petActReaction), 0); err != nil {
		e2eharness.HarnessFailf(t, "CMSG_PET_ACTION react=%d: %v", react, err)
	}
	owner.FlushWorld(t)
}

func setPetAutocast(t *testing.T, owner *e2eharness.ScenarioBot, pet uint64, spellID uint32, on bool) {
	t.Helper()
	buf := new(bytes.Buffer)
	_ = binary.Write(buf, binary.LittleEndian, pet)
	_ = binary.Write(buf, binary.LittleEndian, spellID)
	state := uint8(0)
	if on {
		state = 1
	}
	_ = binary.Write(buf, binary.LittleEndian, state)
	if err := owner.World.SendPacketRaw(cmsgPetSpellAutocast, buf.Bytes()); err != nil {
		e2eharness.HarnessFailf(t, "CMSG_PET_SPELL_AUTOCAST %d: %v", spellID, err)
	}
	owner.FlushWorld(t)
}

// applyGarrote puts the rogue behind the warlock and opens with Garrote from stealth.
func applyGarrote(t *testing.T, d soulLinkDuel) time.Time {
	t.Helper()
	wx, wy, wz, _, wmap := d.warlock.World.Position()
	if err := d.warlock.World.SetFacing(0); err != nil {
		e2eharness.HarnessFailf(t, "warlock SetFacing: %v", err)
	}
	d.warlock.FlushWorld(t)
	d.rogue.Teleport(t, wx-2, wy, wz, wmap)
	warlockGUID := d.warlock.World.CharGUID()
	d.rogue.Face(t, warlockGUID)
	d.rogue.CastMust(t, spellStealth, 0, 5*time.Second)
	d.rogue.CastMust(t, spellGarrote, warlockGUID, 5*time.Second)
	applied := time.Now()
	e2eharness.WaitUnitCombat(t, d.rogue.World, d.rogue.World.CharGUID(), 5*time.Second)
	e2eharness.WaitAura(t, d.warlock.World, spellGarrote, 5*time.Second)
	return applied
}

// restealth clears the Stealth category cooldown started by the opener, then casts Stealth
// through the client.
func restealth(t *testing.T, rogue *e2eharness.ScenarioBot) e2eharness.SpellCastResult {
	t.Helper()
	_ = rogue.World.SetTarget(rogue.World.CharGUID())
	rogue.GM(t, fmt.Sprintf(".cooldown %d", spellStealth))
	rogue.FlushWorld(t)
	return rogue.Cast(t, spellStealth, 0, 5*time.Second)
}

func selfInCombat(b *e2eharness.ScenarioBot) bool {
	return e2eharness.UnitInCombat(b.World, b.World.CharGUID())
}

// waitRogueOutOfCombat waits for the rogue's PvP combat to expire while the bleed still ticks.
func waitRogueOutOfCombat(t *testing.T, d soulLinkDuel, deadline time.Time) bool {
	t.Helper()
	for time.Now().Before(deadline) {
		if !selfInCombat(d.rogue) {
			return true
		}
		time.Sleep(50 * time.Millisecond)
	}
	return false
}

// PR 28396: a Soul Link transfer from a bleed tick must not keep the rogue in PvP combat.
// https://github.com/azerothcore/azerothcore-wotlk/pull/28396
func TestAC_28396_SoulLinkBleedLetsRogueRestealth(t *testing.T) {
	meta.Begin(t, meta.TestMeta{
		Tags:     []string{"med", "combat", "pets", "pvp", "issue"},
		Runtime:  "med",
		Issue:    28396,
		Category: "combat/pets",
	})

	d := setupSoulLinkDuel(t, "SlBleed", true)
	e2eharness.WaitUnitAura(t, d.warlock.World, d.pet, spellLesserInvisibility, 15*time.Second)
	petHP, _ := d.warlock.UnitHP(d.pet)

	applied := applyGarrote(t, d)
	bleedEnd := applied.Add(garroteDuration)

	// Count invisibility re-applications on the pet while the bleed ticks. The pet regenerates
	// out of combat faster than a transferred tick hurts it, so track its lowest HP.
	recasts, invisible, minPetHP := 0, d.warlock.UnitHasAura(d.pet, spellLesserInvisibility), petHP
	sample := func() {
		now := d.warlock.UnitHasAura(d.pet, spellLesserInvisibility)
		if now && !invisible {
			recasts++
		}
		invisible = now
		if hp, _ := d.warlock.UnitHP(d.pet); hp > 0 && hp < minPetHP {
			minPetHP = hp
		}
	}

	dropped := false
	for time.Now().Before(applied.Add(10 * time.Second)) {
		sample()
		if !selfInCombat(d.rogue) {
			dropped = true
			break
		}
		time.Sleep(50 * time.Millisecond)
	}
	if !dropped {
		e2eharness.Assertf(t, "rogue still in combat %v after Garrote while Soul Link transfers tick",
			time.Since(applied).Round(time.Millisecond))
	}
	droppedAfter := time.Since(applied)
	if !d.warlock.HasAura(spellGarrote) {
		e2eharness.Preconditionf(t, "Garrote expired before the rogue left combat")
	}

	res := restealth(t, d.rogue)
	if !res.Success {
		e2eharness.Assertf(t, "Stealth failed with Garrote ticking: reason=%d (%s)",
			res.FailReason, e2eharness.SpellFailReasonName(res.FailReason))
	}

	recastsBeforeDrop := recasts
	for time.Now().Before(bleedEnd) {
		sample()
		if selfInCombat(d.rogue) {
			e2eharness.Assertf(t, "a later bleed tick put the stealthed rogue back in combat")
		}
		time.Sleep(50 * time.Millisecond)
	}
	if minPetHP >= petHP {
		e2eharness.Preconditionf(t, "Succubus took no transferred damage (hp %d, lowest %d)", petHP, minPetHP)
	}

	t.Logf("PASS rogue left combat %v after Garrote and restealthed; Succubus invisibility recasts: %d before drop, %d during the rest of the bleed",
		droppedAfter.Round(time.Millisecond), recastsBeforeDrop, recasts-recastsBeforeDrop)
}

// PR 28396: a Defensive pet answers a transferred bleed tick by attacking the rogue (PetAI::AttackedBy).
// https://github.com/azerothcore/azerothcore-wotlk/pull/28396
func TestAC_28396_SoulLinkBleedDefensivePet(t *testing.T) {
	meta.Begin(t, meta.TestMeta{
		Tags:     []string{"med", "combat", "pets", "pvp", "issue"},
		Runtime:  "med",
		Issue:    28396,
		Category: "combat/pets",
	})

	d := setupSoulLinkDuel(t, "SlDef", false)
	applied := applyGarrote(t, d)

	if !waitRogueOutOfCombat(t, d, applied.Add(10*time.Second)) {
		e2eharness.Assertf(t, "rogue still in combat with a passive pet")
	}

	setPetReact(t, d.warlock, d.pet, petReactDefensive)
	rogueGUID := d.rogue.World.CharGUID()
	targeted, recombat := false, false
	for time.Now().Before(applied.Add(garroteDuration)) && !(targeted && recombat) {
		targeted = targeted || d.warlock.UnitTarget(d.pet) == rogueGUID
		recombat = recombat || selfInCombat(d.rogue)
		time.Sleep(50 * time.Millisecond)
	}

	if !targeted || !recombat {
		e2eharness.Assertf(t, "Defensive pet ignored the transferred ticks: targeted rogue=%v, rogue in combat=%v",
			targeted, recombat)
	}

	res := restealth(t, d.rogue)
	if res.Success || res.FailReason != spellFailAffectingCombat {
		e2eharness.Assertf(t, "Stealth while the Defensive pet attacks: success=%v reason=%d (%s), want AFFECTING_COMBAT",
			res.Success, res.FailReason, e2eharness.SpellFailReasonName(res.FailReason))
	}
	t.Logf("PASS Defensive pet attacked the rogue on a transferred tick; Stealth refused with AFFECTING_COMBAT")
}
