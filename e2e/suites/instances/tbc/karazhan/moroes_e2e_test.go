//go:build e2e

package karazhan_test

import (
	"encoding/binary"
	"math"
	"sync"
	"testing"
	"time"

	_ "github.com/go-sql-driver/mysql"

	"github.com/azerothcore/AzerothGhost/client"
	"github.com/azerothcore/AzerothGhost/e2e/e2eharness"
	"github.com/azerothcore/azerothcore-wotlk/e2e/internal/meta"
)

const (
	karazhanMap = uint32(532)

	npcMoroes         = uint32(15687)
	npcPhantomGuest   = uint32(16409)
	npcSkeletalWaiter = uint32(16415)
	npcGhostlySteward = uint32(16414)

	spellMoroesVanish = uint32(29448)
	spellMoroesGouge  = uint32(29425)
	spellShootWand    = uint32(5019)

	// 500ms wand: a 20 yd/s bolt from 25 yards flies longer than the gap between two shots.
	itemChiltonWand = uint32(12468)
	wandBoltSpeed   = float32(20)
)

var moroesGuests = []uint32{17007, 19872, 19873, 19874, 19875, 19876}

// spellGoHits reads the caster guid, spell id and hit guids of a 3.3.5 SMSG_SPELL_GO.
func spellGoHits(data []byte) (caster uint64, spellID uint32, hits []uint64, ok bool) {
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

type wandShot struct {
	at     time.Time
	travel time.Duration
}

// sighting brackets one object cache read that found Moroes.
type sighting struct {
	from, to time.Time
}

// Issue: https://github.com/azerothcore/azerothcore-wotlk/issues/28835
//
// Moroes' Vanish (29448) stealths him and makes him invisible, but has no Sanctuary effect, so a
// projectile already in flight used to land on him and strip the whole aura. He then stood visible
// and immune to players until his Garrote teleport 5-7s later.
//
// Drive: a warrior holds Moroes after the trash and his guests are cleared. A mage 25 yards away
// leaves GM mode only after Gouge's window, so Moroes' combat pulse cannot hand her the fight while
// the warrior is stunned, then fires a 500ms wand so a bolt is always flying when he vanishes at 30s.
// Precondition: a wand bolt that hit Moroes is still in flight at his Vanish SMSG_SPELL_GO.
// Oracle: Moroes stays out of the mage's object cache until the earliest Garrote teleport.
// Green on a fixed core; AC#28835 CONFIRMED BUG on an unfixed one.
func TestAC_28835_MoroesVanishSurvivesInFlightProjectile(t *testing.T) {
	meta.Begin(t, meta.TestMeta{
		Tags:     []string{"med", "instances", "multi_bot", "issue"},
		Runtime:  "med",
		Category: "instances/tbc/karazhan",
		Issue:    28835,
	})

	const (
		// In front of Moroes' spawn, inside his melee reach.
		tankX, tankY, tankZ = float32(-10982.7), float32(-1874.5), float32(81.81)
		// Banquet hall floor, 25 yards south of Moroes and in his line of sight.
		wandX, wandY, wandZ = float32(-10982.7), float32(-1903.0), float32(78.9)

		trashRange = float32(70)
		// Gouge is cast 13s in and stuns for 6s; a non-GM mage would draw Moroes while the warrior is stunned.
		gougeDeadline = 20 * time.Second
		gougeStun     = 7 * time.Second
		gougeAuraShow = 1500 * time.Millisecond
		// Vanish is scheduled 30s after the pull.
		vanishDeadline = 40 * time.Second
		// The Garrote teleport that removes Vanish runs 5-7s after it.
		hiddenUntil = 4500 * time.Millisecond
		// The longest bolt from 30 yards lands 1.5s after launch.
		hiddenFrom   = 1700 * time.Millisecond
		travelMargin = 100 * time.Millisecond
		sampleEvery  = 20 * time.Millisecond
	)

	bots := e2eharness.NewScenario(t, e2eharness.ScenarioOpts{
		Prefix: "KzMoro",
		Bots: []e2eharness.BotSpec{
			{Role: "tank", Race: e2eharness.RaceHuman, Class: e2eharness.ClassWarrior, Level: 80},
			{Role: "wand", Race: e2eharness.RaceHuman, Class: e2eharness.ClassMage, Level: 80, LearnAllClass: true},
		},
	})
	tank := e2eharness.ByRole(t, bots, "tank")
	wand := e2eharness.ByRole(t, bots, "wand")

	// Grouped so the summon lands the mage in the warrior's copy of Karazhan; GM mode stays on
	// through the raid entry.
	e2eharness.FormParty(t, tank, wand)
	tank.Teleport(t, tankX, tankY, tankZ, karazhanMap)
	if _, _, _, m := tank.Pos(); m != karazhanMap {
		e2eharness.Preconditionf(t, "warrior not in Karazhan (map %d)", m)
	}
	before := wand.World.TeleportSeq()
	tank.GM(t, ".summon "+wand.Name)
	if err := wand.World.WaitForTeleportAfter(before, 15*time.Second); err != nil {
		e2eharness.Preconditionf(t, "mage .summon into Karazhan: %v", err)
	}
	wand.Teleport(t, wandX, wandY, wandZ, karazhanMap)
	if _, _, _, m := wand.Pos(); m != karazhanMap {
		e2eharness.Preconditionf(t, "mage not in Karazhan after the summon (map %d)", m)
	}

	moroes := tank.WaitUnit(t, npcMoroes, 15*time.Second)
	if wand.World.GetObject(moroes) == nil {
		wand.WaitUnit(t, npcMoroes, 10*time.Second)
	}
	if trash := e2eharness.LivingByEntries(tank.World, trashRange, npcPhantomGuest, npcSkeletalWaiter, npcGhostlySteward); len(trash) > 0 {
		tank.DamageKill(t, trash, 0, 30*time.Second)
	}

	wand.Learn(t, spellShootWand)
	wand.EquipEntry(t, itemChiltonWand, 1)
	wand.WaitEquippedSlot(t, itemChiltonWand, client.EquipmentSlotRanged, 5*time.Second)
	wand.GM(t, ".maxskill")

	var (
		mu       sync.Mutex
		shots    []wandShot
		vanishAt time.Time
		gougeAt  time.Time
		gougeHit bool
		seen     []sighting
	)
	cancelGougeHook := tank.World.AddPacketHook(func(opcode uint16, data []byte) {
		if opcode != client.SmsgSpellGo {
			return
		}
		// Sent whether Gouge lands or is dodged or parried; only a landed one lists the warrior as hit.
		if caster, spellID, hits, ok := spellGoHits(data); ok && caster == moroes && spellID == spellMoroesGouge {
			mu.Lock()
			if gougeAt.IsZero() {
				gougeAt = time.Now()
				for _, h := range hits {
					gougeHit = gougeHit || h == tank.GUID
				}
			}
			mu.Unlock()
		}
	})
	defer cancelGougeHook()
	waitStamp := func(stamp *time.Time, deadline time.Time) time.Time {
		for {
			mu.Lock()
			at := *stamp
			mu.Unlock()
			if !at.IsZero() || time.Now().After(deadline) {
				return at
			}
			time.Sleep(sampleEvery)
		}
	}
	cancelHook := wand.World.AddPacketHook(func(opcode uint16, data []byte) {
		if opcode != client.SmsgSpellGo {
			return
		}
		now := time.Now()
		caster, spellID, hits, ok := spellGoHits(data)
		if !ok {
			return
		}
		switch {
		case caster == moroes && spellID == spellMoroesVanish:
			mu.Lock()
			if vanishAt.IsZero() {
				vanishAt = now
			}
			mu.Unlock()
		case caster == wand.GUID && spellID == spellShootWand:
			hit := false
			for _, h := range hits {
				hit = hit || h == moroes
			}
			o := wand.World.GetObject(moroes)
			if !hit || o == nil {
				return
			}
			x, y, z, _ := wand.Pos()
			dist := float32(math.Sqrt(float64((o.PosX-x)*(o.PosX-x) + (o.PosY-y)*(o.PosY-y) + (o.PosZ-z)*(o.PosZ-z))))
			// The core times the flight on the distance between both combat reaches, about 3 yards less.
			travel := time.Duration(float64(max(dist-3, 0)/wandBoltSpeed) * float64(time.Second))
			mu.Lock()
			shots = append(shots, wandShot{at: now, travel: travel})
			mu.Unlock()
		}
	})
	defer cancelHook()

	stop := make(chan struct{})
	sampled := make(chan struct{})
	go func() {
		defer close(sampled)
		ticker := time.NewTicker(sampleEvery)
		defer ticker.Stop()
		for {
			select {
			case <-stop:
				return
			case <-ticker.C:
				// A delayed tick carries a stale time, so stamp the read itself.
				from := time.Now()
				present := wand.World.GetObject(moroes) != nil
				to := time.Now()
				if present {
					mu.Lock()
					seen = append(seen, sighting{from: from, to: to})
					mu.Unlock()
				}
			}
		}
	}()
	defer func() {
		close(stop)
		<-sampled
	}()

	tank.CombatReady(t)
	tank.Engage(t, moroes, 15*time.Second)
	pull := time.Now()
	// Enough threat that the mage's zero-damage bolts never pull Moroes off the warrior.
	tank.Damage(t, moroes, 50_000)
	if guests := e2eharness.LivingByEntries(tank.World, 60, moroesGuests...); len(guests) > 0 {
		tank.DamageKill(t, guests, 0, 20*time.Second)
	}

	gouged := waitStamp(&gougeAt, pull.Add(gougeDeadline))
	if gouged.IsZero() {
		e2eharness.Preconditionf(t, "Moroes cast no Gouge within %v of the pull", gougeDeadline)
	}
	mu.Lock()
	landed := gougeHit
	mu.Unlock()
	t.Logf("Moroes cast Gouge %v after the pull, landed=%v", gouged.Sub(pull).Round(time.Millisecond), landed)
	if landed {
		// The aura reaches the client on the warrior's next update, after the SPELL_GO.
		for shown := time.Now().Add(gougeAuraShow); !tank.HasAura(spellMoroesGouge) && time.Now().Before(shown); {
			time.Sleep(sampleEvery)
		}
		if !tank.TryWaitAuraGone(t, spellMoroesGouge, gougeStun) {
			e2eharness.Preconditionf(t, "warrior still Gouged %v after the cast", time.Since(gouged))
		}
	}
	wand.CombatReady(t)
	wand.Face(t, moroes)
	wand.CastMust(t, spellShootWand, moroes, 5*time.Second)

	vanished := waitStamp(&vanishAt, pull.Add(vanishDeadline))
	if vanished.IsZero() {
		e2eharness.Preconditionf(t, "Moroes cast no Vanish within %v of the pull", vanishDeadline)
	}
	t.Logf("Moroes cast Vanish %v after the pull", vanished.Sub(pull).Round(time.Millisecond))

	// Sample past the window, then judge it.
	time.Sleep(time.Until(vanished.Add(hiddenUntil + 2*sampleEvery)))

	mu.Lock()
	var inFlight *wandShot
	for i := range shots {
		s := shots[i]
		if s.at.Before(vanished) && vanished.Sub(s.at) < s.travel-travelMargin {
			inFlight = &s
		}
	}
	var reappeared time.Time
	for _, s := range seen {
		if s.from.After(vanished.Add(hiddenFrom)) && s.to.Before(vanished.Add(hiddenUntil)) {
			reappeared = s.from
			break
		}
	}
	shotCount := len(shots)
	mu.Unlock()

	if inFlight == nil {
		e2eharness.Preconditionf(t, "none of the mage's %d wand hits was still in flight when Moroes vanished", shotCount)
	}
	t.Logf("wand bolt launched %v before Vanish, flight %v", vanished.Sub(inFlight.at).Round(time.Millisecond), inFlight.travel.Round(time.Millisecond))

	if !reappeared.IsZero() {
		e2eharness.ConfirmedBugf(t, 28835, "Moroes was visible to the mage again %v after Vanish, before his Garrote teleport: the in-flight wand bolt broke his stealth",
			reappeared.Sub(vanished).Round(time.Millisecond))
	}
	t.Logf("PASS Moroes stayed hidden from %v to %v after Vanish with a wand bolt landing in between", hiddenFrom, hiddenUntil)
}
