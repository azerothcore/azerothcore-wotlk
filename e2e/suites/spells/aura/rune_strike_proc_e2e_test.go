//go:build e2e

package aura_test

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

// Issue: https://github.com/azerothcore/azerothcore-wotlk/issues/28700
//
// Patch 3.3.3: "Rune Strike: This ability can now proc Necrosis and Blood-Caked Blade." Rune Strike is an
// on-next-swing spell, so its hit raises PROC_FLAG_DONE_SPELL_MELEE_DMG_CLASS, not the auto-attack flag both
// talents' spell_proc rows were limited to.
//
// Drive: a death knight with Necrosis and Blood-Caked Blade stands idle while a hostile QA dummy swings at it.
// On each dodge or parry (AURA_STATE_DEFENSE in UNIT_FIELD_AURASTATE) it queues Rune Strike from the client
// and starts auto-attack, so the first swing is Rune Strike; it stops attacking once Rune Strike lands.
// Oracle: each talent's proc between a Rune Strike that hit and the player's next auto attack: Blood-Caked
// Strike's SMSG_SPELL_GO, and Necrosis's SMSG_SPELLNONMELEEDAMAGELOG, since a triggered spell with no visual
// sends no SMSG_SPELL_GO. The swing that Rune Strike replaces sends an SMSG_ATTACKERSTATEUPDATE with Rune
// Strike's spell id right after its SMSG_SPELL_GO, which doesn't end the window. An auto attack sends its own,
// without a spell id, before its procs fire, so a proc in that window can only come from Rune Strike. Necrosis
// procs on every hit; Blood-Caked Blade on 30%.

const (
	rsSpellRuneStrike       = uint32(56815)
	rsSpellNecrosis         = uint32(51465) // rank 5, 20%
	rsSpellNecrosisDamage   = uint32(51460)
	rsSpellBloodCakedBlade  = uint32(49628) // rank 3, 30%
	rsSpellBloodCakedStrike = uint32(50463)
	rsNpcHostileDummy       = uint32(30888) // QA Test Dummy 80 Hostile Low Damage
	rsItemEbonBladeSword    = uint32(38632)
	rsSlotMainHand          = uint8(15)
	rsSpellBonusDodge       = uint32(8273) // +35% dodge, permanent
	rsSkillDefense          = uint32(95)
	rsSkillTwoHandedSwords  = uint32(172)
	// UNIT_FIELD_AURASTATE (OBJECT_END + 0x37); AURA_STATE_DEFENSE (1) is bit 0.
	rsUnitFieldAuraState = uint16(0x3D)
	rsAuraStateDefense   = uint32(1)
	rsOpSpellDamageLog   = uint16(0x0250)
	// 30% per Rune Strike hit: 30 hits without a Blood-Caked Blade proc is ~2e-5.
	rsMaxStrikes = 30
	// Dodges and parries that may pass without a Rune Strike hit before the test gives up: about half of the
	// Rune Strikes miss, and a stale AURA_STATE_DEFENSE read wastes a window.
	rsMaxDefenseWindows = 4 * rsMaxStrikes
)

// rsEvent is one of the player's SMSG_SPELL_GO or Necrosis damage logs (spell set), or the
// SMSG_ATTACKERSTATEUPDATE of an auto attack (swing).
type rsEvent struct {
	swing bool
	spell uint32
	hit   bool
	// SpellMissInfo of a Rune Strike that did not hit the target.
	miss uint8
}

type rsLog struct {
	mu     sync.Mutex
	events []rsEvent
	// The target's swings at the player by VictimState, for a stalled drive.
	targetSwings map[uint8]int
}

func (l *rsLog) swingsTaken() map[uint8]int {
	l.mu.Lock()
	defer l.mu.Unlock()
	out := map[uint8]int{}
	for state, n := range l.targetSwings {
		out[state] = n
	}
	return out
}

// readSwingResult skips an SMSG_ATTACKERSTATEUPDATE from its total damage to its VictimState, and returns that and
// the spell that went out with the swing (0 for an auto attack).
func readSwingResult(r *bytes.Reader, hitInfo uint32) (state uint8, spell uint32, ok bool) {
	var damage, overkill uint32
	var count uint8
	if binary.Read(r, binary.LittleEndian, &damage) != nil || binary.Read(r, binary.LittleEndian, &overkill) != nil ||
		binary.Read(r, binary.LittleEndian, &count) != nil {
		return 0, 0, false
	}
	skip := 12 * int(count)       // school mask, float damage, damage
	if hitInfo&(0x20|0x40) != 0 { // HITINFO_FULL_ABSORB | HITINFO_PARTIAL_ABSORB
		skip += 4 * int(count)
	}
	if hitInfo&(0x80|0x100) != 0 { // HITINFO_FULL_RESIST | HITINFO_PARTIAL_RESIST
		skip += 4 * int(count)
	}
	if _, err := r.Seek(int64(skip), 1); err != nil {
		return 0, 0, false
	}
	var attackerState uint32
	if binary.Read(r, binary.LittleEndian, &state) != nil ||
		binary.Read(r, binary.LittleEndian, &attackerState) != nil ||
		binary.Read(r, binary.LittleEndian, &spell) != nil {
		return 0, 0, false
	}
	return state, spell, true
}

func (l *rsLog) mark() int {
	l.mu.Lock()
	defer l.mu.Unlock()
	return len(l.events)
}

// waitRuneStrike returns the index of the first Rune Strike SMSG_SPELL_GO from `from` on, or -1.
func (l *rsLog) waitRuneStrike(from int, timeout time.Duration) int {
	for deadline := time.Now().Add(timeout); ; {
		l.mu.Lock()
		for i := from; i < len(l.events); i++ {
			if l.events[i].spell == rsSpellRuneStrike {
				l.mu.Unlock()
				return i
			}
		}
		l.mu.Unlock()
		if time.Now().After(deadline) {
			return -1
		}
		time.Sleep(50 * time.Millisecond)
	}
}

// waitProc waits for spell between the Rune Strike at idx and the next auto attack. A strike's procs arrive in the
// same server update, so once one is in, the others are too.
func (l *rsLog) waitProc(idx int, spell uint32, timeout time.Duration) {
	for deadline := time.Now().Add(timeout); time.Now().Before(deadline); time.Sleep(20 * time.Millisecond) {
		if _, _, procs := l.strike(idx); procs[spell] {
			return
		}
	}
}

// strike returns whether the Rune Strike at idx hit the target, its miss reason if not, and the spells cast
// before the next auto attack.
func (l *rsLog) strike(idx int) (hit bool, miss uint8, procs map[uint32]bool) {
	l.mu.Lock()
	defer l.mu.Unlock()
	procs = map[uint32]bool{}
	for _, ev := range l.events[idx+1:] {
		if ev.swing || ev.spell == rsSpellRuneStrike {
			break
		}
		procs[ev.spell] = true
	}
	return l.events[idx].hit, l.events[idx].miss, procs
}

func watchRuneStrikeProcs(t *testing.T, bot *e2eharness.ScenarioBot, target uint64) *rsLog {
	t.Helper()
	l := &rsLog{targetSwings: map[uint8]int{}}
	cancel := bot.World.AddPacketHook(func(opcode uint16, data []byte) {
		r := bytes.NewReader(data)
		var ev rsEvent
		switch opcode {
		case client.SmsgAttackerStateUpdate:
			var hitInfo uint32
			if binary.Read(r, binary.LittleEndian, &hitInfo) != nil {
				return
			}
			attacker, ok := readPackedGUID(r)
			if !ok || (attacker != target && attacker != bot.GUID) {
				return
			}
			if _, ok := readPackedGUID(r); !ok { // victim
				return
			}
			state, spell, ok := readSwingResult(r, hitInfo)
			if !ok {
				return
			}
			if attacker == target {
				l.mu.Lock()
				l.targetSwings[state]++
				l.mu.Unlock()
				return
			}
			if spell == rsSpellRuneStrike { // the swing that Rune Strike replaced
				return
			}
			ev.swing = true
		case client.SmsgSpellGo:
			if _, ok := readPackedGUID(r); !ok { // cast item or caster
				return
			}
			caster, ok := readPackedGUID(r)
			var castCount uint8
			var castFlags, timestamp uint32
			var hitCount uint8
			if !ok || caster != bot.GUID || binary.Read(r, binary.LittleEndian, &castCount) != nil ||
				binary.Read(r, binary.LittleEndian, &ev.spell) != nil {
				return
			}
			switch ev.spell {
			case rsSpellRuneStrike, rsSpellBloodCakedStrike:
			default:
				return
			}
			if binary.Read(r, binary.LittleEndian, &castFlags) == nil && binary.Read(r, binary.LittleEndian, &timestamp) == nil &&
				binary.Read(r, binary.LittleEndian, &hitCount) == nil {
				hits := make([]uint64, hitCount)
				var missCount uint8
				if binary.Read(r, binary.LittleEndian, hits) == nil {
					for _, hit := range hits {
						ev.hit = ev.hit || hit == target
					}
					if binary.Read(r, binary.LittleEndian, &missCount) == nil && missCount > 0 {
						var guid uint64
						if binary.Read(r, binary.LittleEndian, &guid) == nil && guid == target {
							_ = binary.Read(r, binary.LittleEndian, &ev.miss)
						}
					}
				}
			}
		case rsOpSpellDamageLog:
			if _, ok := readPackedGUID(r); !ok { // target
				return
			}
			if caster, ok := readPackedGUID(r); !ok || caster != bot.GUID ||
				binary.Read(r, binary.LittleEndian, &ev.spell) != nil || ev.spell != rsSpellNecrosisDamage {
				return
			}
		default:
			return
		}
		l.mu.Lock()
		l.events = append(l.events, ev)
		l.mu.Unlock()
	})
	t.Cleanup(cancel)
	return l
}

// waitDefenseState waits for a dodge or parry to set AURA_STATE_DEFENSE on the player. A player can't dodge or
// parry an attack from behind, so it keeps facing the attacker, which may shift around it.
func waitDefenseState(t *testing.T, bot *e2eharness.ScenarioBot, attacker uint64, timeout time.Duration) bool {
	t.Helper()
	var faced time.Time
	for deadline := time.Now().Add(timeout); time.Now().Before(deadline); time.Sleep(50 * time.Millisecond) {
		if o := bot.World.GetObject(bot.GUID); o != nil && o.Value(rsUnitFieldAuraState)&rsAuraStateDefense != 0 {
			return true
		}
		if time.Since(faced) > time.Second {
			bot.Face(t, attacker)
			faced = time.Now()
		}
	}
	return false
}

func TestAC_28700_RuneStrikeProcsNecrosisAndBloodCakedBlade(t *testing.T) {
	meta.Begin(t, meta.TestMeta{
		Tags:     []string{"med", "spells", "aura", "proc", "issue"},
		Runtime:  "med",
		Category: "spells/aura",
		Issue:    28700,
	})

	dk := e2eharness.NewSolo(t, e2eharness.ScenarioOpts{
		Prefix: "RStrik",
		Race:   e2eharness.RaceHuman,
		Class:  e2eharness.ClassDeathKnight,
		Level:  80,
	})
	dk.TeleportPad(t, e2eharness.PackagePad(t))
	for _, spell := range []uint32{rsSpellRuneStrike, rsSpellNecrosis, rsSpellBloodCakedBlade} {
		dk.Learn(t, spell)
	}
	// A fresh level 80 has defense and sword skill 1: the dummy is almost never dodged or parried, and Rune
	// Strike misses it often. Even at 400, a minute of swings can pass without one, hence the dodge buff.
	dk.SetSkill(t, rsSkillDefense, 400, 400)
	dk.SetSkill(t, rsSkillTwoHandedSwords, 400, 400)
	// Passive and hidden from the client, so applied without waiting to see it.
	_ = dk.World.SetTarget(dk.GUID)
	dk.GM(t, fmt.Sprintf(".aura %d", rsSpellBonusDodge))
	dk.EquipEntry(t, rsItemEbonBladeSword, 1)
	dk.WaitEquippedSlot(t, rsItemEbonBladeSword, rsSlotMainHand, 10*time.Second)
	mob := dk.Spawn(t, rsNpcHostileDummy, 15*time.Second)
	log := watchRuneStrikeProcs(t, dk, mob)
	// The dummy spawns on the player, at no defined angle to its facing; a player can't dodge or parry an attack
	// from behind. Stepping away makes it walk up, so the player can face it. The step is taken in GM mode: a
	// same-map teleport stops combat, so one after the dummy aggroed would send it evading, and an evading
	// dummy ignores the .damage below.
	x, y, z, mapID := dk.Pos()
	dk.Teleport(t, x+5, y, z, mapID)
	dk.WaitUnitGUID(t, mob, 15*time.Second)
	dk.CombatReadyFull(t)
	// The dummy may already have aggroed the player out of GM mode. Engage would start with .combatstop, which
	// drops the player from its threat list and sends it evading, so threat is added with .damage instead.
	dk.Damage(t, mob, 1)
	dk.WaitUnitTarget(t, mob, dk.GUID, 15*time.Second)

	strikes, bloodCaked := 0, false
	for window := 0; strikes < rsMaxStrikes && !bloodCaked; window++ {
		if window >= rsMaxDefenseWindows {
			e2eharness.Preconditionf(t, "only %d Rune Strike hits from %d dodges and parries", strikes, window)
		}
		if !waitDefenseState(t, dk, mob, time.Minute) {
			x, y, _, _ := dk.Pos()
			var mx, my float32
			if o := dk.World.GetObject(mob); o != nil {
				mx, my = o.PosX, o.PosY
			}
			e2eharness.Preconditionf(t, "no dodge or parry against dummy 0x%X within a minute (swings at the player by "+
				"VictimState: %v; player at %.1f,%.1f, dummy cached at %.1f,%.1f)", mob, log.swingsTaken(), x, y, mx, my)
		}
		from := log.mark()
		_ = dk.World.SetTarget(mob)
		if err := dk.World.CastSpell(rsSpellRuneStrike, mob); err != nil {
			e2eharness.HarnessFailf(t, "send Rune Strike: %v", err)
		}
		dk.Attack(t, mob)
		idx := log.waitRuneStrike(from, 5*time.Second)
		_ = dk.World.AttackStop()
		if idx < 0 {
			t.Logf("dodge or parry %d: Rune Strike never went off", window+1)
			continue
		}
		log.waitProc(idx, rsSpellNecrosisDamage, 500*time.Millisecond)
		hit, miss, procs := log.strike(idx)
		if !hit {
			t.Logf("dodge or parry %d: Rune Strike missed dummy 0x%X (SpellMissInfo %d)", window+1, mob, miss)
			continue
		}
		strikes++
		t.Logf("Rune Strike hit %d: Necrosis %v, Blood-Caked Strike %v", strikes, procs[rsSpellNecrosisDamage],
			procs[rsSpellBloodCakedStrike])
		if !procs[rsSpellNecrosisDamage] {
			e2eharness.ConfirmedBugf(t, 28700, "Rune Strike hit %d on dummy 0x%X cast no Necrosis %d", strikes, mob,
				rsSpellNecrosisDamage)
		}
		bloodCaked = procs[rsSpellBloodCakedStrike]
	}
	if !bloodCaked {
		e2eharness.ConfirmedBugf(t, 28700, "%d Rune Strike hits on dummy 0x%X cast no Blood-Caked Strike %d", strikes,
			mob, rsSpellBloodCakedStrike)
	}
	t.Logf("PASS Rune Strike procs Necrosis on every hit and Blood-Caked Blade within %d hits", strikes)
}
