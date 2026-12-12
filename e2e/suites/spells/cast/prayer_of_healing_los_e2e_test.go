//go:build e2e

package cast_test

import (
	"bytes"
	"encoding/binary"
	"fmt"
	"sync"
	"testing"
	"time"

	_ "github.com/go-sql-driver/mysql"

	"github.com/azerothcore/AzerothGhost/client"
	"github.com/azerothcore/AzerothGhost/e2e/e2eharness"
	"github.com/azerothcore/azerothcore-wotlk/e2e/internal/meta"
)

// Positions in and by Goldshire's Lion's Pride Inn, checked with `.debug los` before the cast: the priest
// sees the target and the target sees the hidden member, but the inn's walls hide that member from the
// priest. The far member stands outside, north of the inn, out of sight of both.
var (
	pohPriestSpot = e2eharness.Position3{X: -9462.66, Y: 16.19, Z: 57.3, Map: e2eharness.MapEasternKingdoms}
	pohTargetSpot = e2eharness.Position3{X: -9468.0, Y: 28.0, Z: 57.3, Map: e2eharness.MapEasternKingdoms}
	pohHiddenSpot = e2eharness.Position3{X: -9476.0, Y: 20.0, Z: 57.3, Map: e2eharness.MapEasternKingdoms}
	pohFarSpot    = e2eharness.Position3{X: -9466.0, Y: 48.1, Z: 57.3, Map: e2eharness.MapEasternKingdoms}
)

const (
	spellPrayerOfHealing           = uint32(48072)
	spellGlyphOfPrayerOfHealing    = uint32(55680)
	spellGlyphOfPrayerOfHealingHoT = uint32(56161)
)

// debugLoS reports whether `.debug los` from `from` to the unit `to` says the unit is in line of sight.
func debugLoS(t *testing.T, from *e2eharness.ScenarioBot, to uint64) bool {
	t.Helper()
	got := make(chan bool, 1)
	cancel := from.World.AddPacketHook(func(opcode uint16, data []byte) {
		if opcode != client.SmsgMessageChat {
			return
		}
		var los bool
		switch {
		case bytes.Contains(data, []byte(" is not in line of sight of ")):
		case bytes.Contains(data, []byte(" is in line of sight of ")):
			los = true
		default:
			return
		}
		select {
		case got <- los:
		default:
		}
	})
	defer cancel()
	if err := from.World.SetTarget(to); err != nil {
		e2eharness.HarnessFailf(t, "select 0x%X before .debug los: %v", to, err)
	}
	from.GM(t, ".debug los")
	select {
	case los := <-got:
		return los
	case <-time.After(5 * time.Second):
		e2eharness.HarnessFailf(t, "no reply to .debug los")
	}
	return false
}

// pohSpellGoHits reads an SMSG_SPELL_GO: packed caster item-or-unit GUID, packed caster unit GUID,
// cast count, spell id, cast flags, timestamp, then the hit GUID list (misses are left out).
func pohSpellGoHits(data []byte) (caster uint64, spellID uint32, hits []uint64, ok bool) {
	off := 0
	for i := 0; i < 2; i++ {
		if off >= len(data) {
			return 0, 0, nil, false
		}
		mask := data[off]
		off++
		var guid uint64
		for bit := 0; bit < 8; bit++ {
			if mask&(1<<uint(bit)) == 0 {
				continue
			}
			if off >= len(data) {
				return 0, 0, nil, false
			}
			guid |= uint64(data[off]) << (8 * uint(bit))
			off++
		}
		caster = guid
	}
	off++ // cast count
	if off+13 > len(data) {
		return 0, 0, nil, false
	}
	spellID = binary.LittleEndian.Uint32(data[off:])
	off += 4 + 4 + 4 // spell id, cast flags, timestamp
	hitCount := int(data[off])
	off++
	if off+8*hitCount > len(data) {
		return 0, 0, nil, false
	}
	for i := 0; i < hitCount; i++ {
		hits = append(hits, binary.LittleEndian.Uint64(data[off:]))
		off += 8
	}
	return caster, spellID, hits, true
}

// https://github.com/azerothcore/azerothcore-wotlk/pull/28816
// https://github.com/azerothcore/azerothcore-wotlk/issues/21976
// Prayer of Healing's party heal (TARGET_UNIT_LASTTARGET_AREA_PARTY) checked each member's line of sight
// from the priest, so a member the target could see but the priest could not was skipped. It is now
// checked from the target. The Glyph of Prayer of Healing HoT the priest casts on each member healed
// ignores line of sight, so that member gets it too. A member out of sight of both stays unhealed.
//
// Oracle: the hit list of the priest's Prayer of Healing SMSG_SPELL_GO, and the glyph HoT aura.
func TestAC_21976_PrayerOfHealingLoSFromTarget(t *testing.T) {
	meta.Begin(t, meta.TestMeta{
		Tags:     []string{"short", "spells", "cast", "issue"},
		Runtime:  "short",
		Category: "spells/cast",
		Issue:    21976,
	})

	bots := e2eharness.NewScenario(t, e2eharness.ScenarioOpts{
		Prefix: "PohLos",
		Bots: []e2eharness.BotSpec{
			{Role: "priest", Race: e2eharness.RaceHuman, Class: e2eharness.ClassPriest, Level: 80},
			{Role: "target", Race: e2eharness.RaceHuman, Class: e2eharness.ClassWarrior, Level: 80},
			{Role: "hidden", Race: e2eharness.RaceHuman, Class: e2eharness.ClassWarrior, Level: 80},
			{Role: "far", Race: e2eharness.RaceHuman, Class: e2eharness.ClassWarrior, Level: 80},
		},
	})
	priest := e2eharness.ByRole(t, bots, "priest")
	target := e2eharness.ByRole(t, bots, "target")
	hidden := e2eharness.ByRole(t, bots, "hidden")
	far := e2eharness.ByRole(t, bots, "far")

	e2eharness.FormParty(t, priest, target, hidden, far)
	t.Cleanup(func() { e2eharness.DisbandParty(t, bots...) })

	priest.Teleport(t, pohPriestSpot.X, pohPriestSpot.Y, pohPriestSpot.Z, pohPriestSpot.Map)
	target.Teleport(t, pohTargetSpot.X, pohTargetSpot.Y, pohTargetSpot.Z, pohTargetSpot.Map)
	hidden.Teleport(t, pohHiddenSpot.X, pohHiddenSpot.Y, pohHiddenSpot.Z, pohHiddenSpot.Map)
	far.Teleport(t, pohFarSpot.X, pohFarSpot.Y, pohFarSpot.Z, pohFarSpot.Map)

	targetGUID, hiddenGUID, farGUID := target.World.CharGUID(), hidden.World.CharGUID(), far.World.CharGUID()
	for _, c := range []struct {
		name    string
		from    *e2eharness.ScenarioBot
		to      uint64
		wantLoS bool
	}{
		{"priest -> target", priest, targetGUID, true},
		{"target -> hidden", target, hiddenGUID, true},
		{"priest -> hidden", priest, hiddenGUID, false},
		{"priest -> far", priest, farGUID, false},
		{"target -> far", target, farGUID, false},
	} {
		if got := debugLoS(t, c.from, c.to); got != c.wantLoS {
			e2eharness.Preconditionf(t, "fixture: line of sight %s is %v, want %v", c.name, got, c.wantLoS)
		}
	}

	// Game masters are no valid Prayer of Healing targets.
	for _, b := range bots {
		b.GM(t, ".gm off")
		b.FlushWorld(t)
	}

	// The glyph procs from the effective heal, so every member starts at half health.
	for _, b := range []*e2eharness.ScenarioBot{target, hidden, far} {
		self := b.World.CharGUID()
		_ = b.World.SetTarget(self)
		_, maxHP := b.UnitHP(self)
		b.GM(t, fmt.Sprintf(".damage %d", maxHP/2))
		// The health update reaches the client after the command's reply.
		deadline := time.Now().Add(3 * time.Second)
		for hp, _ := b.UnitHP(self); hp == 0 || hp >= maxHP; hp, _ = b.UnitHP(self) {
			if time.Now().After(deadline) {
				e2eharness.Preconditionf(t, "%s health %d/%d after .damage, cannot take a heal", b.Name, hp, maxHP)
			}
			time.Sleep(50 * time.Millisecond)
		}
	}

	// `.learn` and `.aura` act on the selection, still the far member from `.debug los`.
	_ = priest.World.SetTarget(priest.World.CharGUID())
	priest.Learn(t, spellPrayerOfHealing)
	priest.GM(t, fmt.Sprintf(".aura %d", spellGlyphOfPrayerOfHealing))
	priest.FlushWorld(t)

	var mu sync.Mutex
	var pohHits []uint64
	gotGo := make(chan struct{}, 1)
	priestGUID := priest.World.CharGUID()
	cancel := priest.World.AddPacketHook(func(opcode uint16, data []byte) {
		if opcode != client.SmsgSpellGo {
			return
		}
		caster, spellID, hits, ok := pohSpellGoHits(data)
		if !ok || caster != priestGUID || spellID != spellPrayerOfHealing {
			return
		}
		mu.Lock()
		pohHits = hits
		mu.Unlock()
		select {
		case gotGo <- struct{}{}:
		default:
		}
	})
	defer cancel()

	priest.CastMust(t, spellPrayerOfHealing, targetGUID, 10*time.Second)
	select {
	case <-gotGo:
	case <-time.After(5 * time.Second):
		e2eharness.HarnessFailf(t, "no SMSG_SPELL_GO for Prayer of Healing %d", spellPrayerOfHealing)
	}
	mu.Lock()
	hits := append([]uint64(nil), pohHits...)
	mu.Unlock()
	hit := func(guid uint64) bool {
		for _, h := range hits {
			if h == guid {
				return true
			}
		}
		return false
	}
	t.Logf("Prayer of Healing hits: %v (target 0x%X hidden 0x%X far 0x%X)", hits, targetGUID, hiddenGUID, farGUID)

	if !hit(targetGUID) {
		e2eharness.Assertf(t, "Prayer of Healing missed its own target 0x%X", targetGUID)
	}
	if !hit(hiddenGUID) {
		e2eharness.Assertf(t, "Prayer of Healing skipped 0x%X, in its target's sight but not the priest's", hiddenGUID)
	}
	if hit(farGUID) {
		e2eharness.Assertf(t, "Prayer of Healing healed 0x%X, out of sight of both the priest and its target", farGUID)
	}

	// The glyph aura is passive and never reaches the client; its HoT on the target, in the priest's
	// sight, shows it is active.
	deadline := time.Now().Add(3 * time.Second)
	for !target.HasAura(spellGlyphOfPrayerOfHealingHoT) {
		if time.Now().After(deadline) {
			e2eharness.Preconditionf(t, "glyph HoT %d never landed on the target 0x%X, glyph %d not active", spellGlyphOfPrayerOfHealingHoT, targetGUID, spellGlyphOfPrayerOfHealing)
		}
		time.Sleep(50 * time.Millisecond)
	}
	for !hidden.HasAura(spellGlyphOfPrayerOfHealingHoT) {
		if time.Now().After(deadline) {
			e2eharness.Assertf(t, "glyph HoT %d never landed on 0x%X, out of the priest's sight", spellGlyphOfPrayerOfHealingHoT, hiddenGUID)
		}
		time.Sleep(50 * time.Millisecond)
	}
	if far.HasAura(spellGlyphOfPrayerOfHealingHoT) {
		e2eharness.Assertf(t, "glyph HoT %d landed on 0x%X, which Prayer of Healing did not heal", spellGlyphOfPrayerOfHealingHoT, farGUID)
	}
	t.Logf("PASS Prayer of Healing on 0x%X healed 0x%X out of the priest's sight, with the glyph HoT, and skipped 0x%X out of both",
		targetGUID, hiddenGUID, farGUID)
}
