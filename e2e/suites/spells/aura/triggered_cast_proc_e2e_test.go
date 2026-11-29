//go:build e2e

package aura_test

import (
	"bytes"
	"database/sql"
	"encoding/binary"
	"strconv"
	"sync"
	"testing"
	"time"

	_ "github.com/go-sql-driver/mysql"

	"github.com/azerothcore/AzerothGhost/client"
	"github.com/azerothcore/AzerothGhost/e2e/e2eharness"
	"github.com/azerothcore/azerothcore-wotlk/e2e/internal/meta"
)

// Issue: https://github.com/azerothcore/azerothcore-wotlk/issues/25969
// Also: https://github.com/chromiecraft/chromiecraft/issues/10423
//
// Black Magic (59630) only procs from the CAST phase, and triggered spells never fired a CAST-phase proc,
// so the harmful spells a script or weapon imbue casts as triggered never procced it: Death Coil's damage
// spell (47632) and Flametongue Attack (10444). Flametongue Attack lacks SPELL_ATTR3_NOT_A_PROC, so it
// only procs once the CAST phase fires for every triggered spell and the aura's own CAN_PROC_FROM_PROCS
// lets it through.
//
// Drive: Black Magic is put on the player with `.aura`; `.cheat cooldown` lifts its 35s proc cooldown. The
// aura is hidden from the client, so a directly cast harmful spell (Icy Touch, Lightning Bolt) first proves
// it procs at all. Then a death knight casts Death Coil on a Heroic Training Dummy, and a shaman with
// Flametongue Weapon on its main hand only auto-attacks the dummy, casting nothing itself.
// Oracle: SMSG_SPELL_GO from the player for Black Magic's haste buff (59626) after the control proc, once
// the triggered damage spell has been seen. On a core without the fix, only the control procs.
//
// Fingers of Frost (74396) has 2 charges and accepts triggered spells. Firing both a CAST and a HIT event
// for a triggered spell took a charge in each, so one Blizzard tick used both.
// Drive: a mage with the buff put on by `.aura` channels Blizzard on the dummy.
// Oracle: both charges left after the channel starts, one after a first tick (42938) that hits the dummy.

const (
	trigProcSpellBlackMagic      = uint32(59630)
	trigProcSpellBlackMagicHaste = uint32(59626)
	trigProcSpellDeathCoil       = uint32(47541)
	trigProcSpellDeathCoilDmg    = uint32(47632)
	trigProcSpellIcyTouch        = uint32(45477)
	trigProcSpellLightningBolt   = uint32(403)
	trigProcSpellFlametongue     = uint32(58790)
	trigProcSpellFlametongueAtk  = uint32(10444)
	trigProcSpellBlizzard        = uint32(42940)
	trigProcSpellBlizzardTick    = uint32(42938)
	trigProcSpellFingersOfFrost  = uint32(74396)
	// Not starting gear, so the main-hand wait can't match the starting weapon before the swap lands.
	trigProcItemFlangedMace = uint32(766)
	trigProcSkillMaces      = uint32(54)
	trigProcSlotMainHand    = 15
	// PLAYER_FIELD_INV_SLOT_HEAD: one ObjectGuid (two fields) per equipment slot.
	trigProcFieldInvSlotHead    = uint16(0x0144)
	trigProcTargetFlagItem      = uint32(0x10)
	trigProcOpCancelChannelling = uint16(0x013B)
	// 35% per triggered hit: 40 hits without a proc is ~3e-8 once triggered spells can proc it.
	trigProcMaxHits = 40
	// 17% of first ticks miss the level 83 dummy: 10 missed channels in a row is ~2e-8.
	trigProcBlizzardAttempts = 10
)

// trigProcLog counts the player's SMSG_SPELL_GO per spell id, with the hit targets of each spell's latest
// cast, and melee swing results and errors per opcode.
type trigProcLog struct {
	mu       sync.Mutex
	casts    map[uint32]int
	lastHits map[uint32][]uint64
	// "guid:SpellMissInfo" per missed target of each spell's latest cast.
	lastMisses map[uint32][]string
	melee      map[uint16]int
}

func (l *trigProcLog) lastCastMisses(spellID uint32) []string {
	l.mu.Lock()
	defer l.mu.Unlock()
	return l.lastMisses[spellID]
}

func (l *trigProcLog) count(spellID uint32) int {
	l.mu.Lock()
	defer l.mu.Unlock()
	return l.casts[spellID]
}

func (l *trigProcLog) lastCastHit(spellID uint32, guid uint64) bool {
	l.mu.Lock()
	defer l.mu.Unlock()
	for _, hit := range l.lastHits[spellID] {
		if hit == guid {
			return true
		}
	}
	return false
}

func (l *trigProcLog) meleeCount(opcode uint16) int {
	l.mu.Lock()
	defer l.mu.Unlock()
	return l.melee[opcode]
}

func watchTrigProcCasts(t *testing.T, bot *e2eharness.ScenarioBot) *trigProcLog {
	t.Helper()
	l := &trigProcLog{casts: map[uint32]int{}, lastHits: map[uint32][]uint64{}, lastMisses: map[uint32][]string{},
		melee: map[uint16]int{}}
	cancel := bot.World.AddPacketHook(func(opcode uint16, data []byte) {
		switch opcode {
		case client.SmsgAttackerStateUpdate, client.SmsgAttackSwingNotInRange, client.SmsgAttackSwingBadFacing,
			client.SmsgAttackSwingCantAttack, client.SmsgAttackStop:
			l.mu.Lock()
			l.melee[opcode]++
			l.mu.Unlock()
			return
		case client.SmsgSpellGo:
		default:
			return
		}
		r := bytes.NewReader(data)
		if _, ok := readPackedGUID(r); !ok { // cast item or caster
			return
		}
		caster, ok := readPackedGUID(r)
		var castCount uint8
		var spellID uint32
		if !ok || caster != bot.GUID || binary.Read(r, binary.LittleEndian, &castCount) != nil ||
			binary.Read(r, binary.LittleEndian, &spellID) != nil {
			return
		}
		// castFlags, timestamp, then the hit count and one raw ObjectGuid per hit target.
		var castFlags, timestamp uint32
		var hitCount uint8
		var hits []uint64
		if binary.Read(r, binary.LittleEndian, &castFlags) == nil && binary.Read(r, binary.LittleEndian, &timestamp) == nil &&
			binary.Read(r, binary.LittleEndian, &hitCount) == nil {
			hits = make([]uint64, hitCount)
			if binary.Read(r, binary.LittleEndian, hits) != nil {
				hits = nil
			}
		}
		var missCount uint8
		var misses []string
		if hits != nil && binary.Read(r, binary.LittleEndian, &missCount) == nil {
			for range missCount {
				var guid uint64
				var reason uint8
				if binary.Read(r, binary.LittleEndian, &guid) != nil || binary.Read(r, binary.LittleEndian, &reason) != nil {
					break
				}
				misses = append(misses, "0x"+strconv.FormatUint(guid, 16)+":"+strconv.Itoa(int(reason)))
			}
		}
		l.mu.Lock()
		l.lastMisses[spellID] = misses
		l.lastHits[spellID] = hits
		l.casts[spellID]++
		l.mu.Unlock()
	})
	t.Cleanup(cancel)
	return l
}

func newTrigProcBot(t *testing.T, db *sql.DB, prefix string, race, class uint8) *e2eharness.ScenarioBot {
	t.Helper()
	bot := e2eharness.NewSolo(t, e2eharness.ScenarioOpts{
		Prefix: prefix,
		Race:   race,
		Class:  class,
		Level:  80,
	})
	bot.WorldDB = db
	bot.TeleportPad(t, e2eharness.PackagePad(t))
	return bot
}

// imbueMainHand casts a weapon imbue on the main-hand weapon, as the client does. The weapon's GUID comes
// from the player's own inventory update field, since `.save` is delayed for accounts without the
// save-without-delay permission.
func imbueMainHand(t *testing.T, bot *e2eharness.ScenarioBot, entry, spellID uint32) {
	t.Helper()
	bot.WaitEquippedSlot(t, entry, trigProcSlotMainHand, 10*time.Second)
	itemGUID := bot.World.GetObject(bot.GUID).GUIDField(trigProcFieldInvSlotHead + 2*trigProcSlotMainHand)
	if itemGUID == 0 {
		e2eharness.Preconditionf(t, "no main-hand item GUID in the update fields of player 0x%X", bot.GUID)
	}
	buf := new(bytes.Buffer)
	buf.WriteByte(0) // cast count
	_ = binary.Write(buf, binary.LittleEndian, spellID)
	buf.WriteByte(0) // cast flags
	_ = binary.Write(buf, binary.LittleEndian, trigProcTargetFlagItem)
	writeTrigProcPackedGUID(buf, itemGUID)
	bot.ArmSpellWaiter()
	if err := bot.World.SendPacketRaw(client.CmsgCastSpell, buf.Bytes()); err != nil {
		e2eharness.HarnessFailf(t, "send spell %d on item 0x%X: %v", spellID, itemGUID, err)
	}
	res, err := bot.WaitSpellID(spellID, 10*time.Second)
	if err != nil {
		e2eharness.HarnessFailf(t, "spell %d on item 0x%X: %v", spellID, itemGUID, err)
	}
	if !res.Success {
		e2eharness.Preconditionf(t, "spell %d on item 0x%X failed: %s", spellID, itemGUID,
			e2eharness.SpellFailReasonName(res.FailReason))
	}
}

func writeTrigProcPackedGUID(buf *bytes.Buffer, guid uint64) {
	var mask byte
	var bytesOut []byte
	for i := range 8 {
		if b := byte(guid >> (8 * i)); b != 0 {
			mask |= 1 << i
			bytesOut = append(bytesOut, b)
		}
	}
	buf.WriteByte(mask)
	buf.Write(bytesOut)
}

// applyBlackMagic puts Black Magic on the bot and casts the non-triggered control spell at the dummy until
// it procs. It returns the haste buff's cast count once that proc is in.
func applyBlackMagic(t *testing.T, bot *e2eharness.ScenarioBot, log *trigProcLog, control uint32, dummy uint64) int {
	t.Helper()
	_ = bot.World.SetTarget(bot.GUID)
	bot.GM(t, ".aura "+strconv.FormatUint(uint64(trigProcSpellBlackMagic), 10))
	bot.FlushWorld(t)
	bot.Face(t, dummy)
	for range trigProcMaxHits {
		bot.CastMust(t, control, dummy, 5*time.Second)
		time.Sleep(300 * time.Millisecond)
		if procs := log.count(trigProcSpellBlackMagicHaste); procs > 0 {
			t.Logf("control spell %d procced Black Magic", control)
			return procs
		}
	}
	e2eharness.Preconditionf(t, "Black Magic never cast %d from %d casts of control spell %d",
		trigProcSpellBlackMagicHaste, trigProcMaxHits, control)
	return 0
}

func TestAC_25969_BlackMagicProcsFromTriggeredSpells(t *testing.T) {
	meta.Begin(t, meta.TestMeta{
		Tags:     []string{"med", "spells", "aura", "proc", "issue"},
		Runtime:  "med",
		Category: "spells/aura",
		Issue:    25969,
	})

	// Subtests close the harness's cached world DB after the first one; spawns need their own.
	db, err := e2eharness.OpenWorldDB()
	if err != nil {
		e2eharness.Preconditionf(t, "world DB: %v", err)
	}
	t.Cleanup(func() { _ = db.Close() })

	t.Run("DeathCoil", func(t *testing.T) {
		dk := newTrigProcBot(t, db, "BMagDK", e2eharness.RaceHuman, e2eharness.ClassDeathKnight)
		dk.Learn(t, trigProcSpellDeathCoil)
		dk.Learn(t, trigProcSpellIcyTouch)
		log := watchTrigProcCasts(t, dk)
		dummy := dk.Spawn(t, e2eharness.CreatureHeroicTrainingDummy, 15*time.Second)
		dk.CombatReadyFull(t)
		dk.GM(t, ".cheat cooldown on")
		dk.GM(t, ".cheat power on")
		procs0 := applyBlackMagic(t, dk, log, trigProcSpellIcyTouch, dummy)

		tries := 0
		for tries < trigProcMaxHits && log.count(trigProcSpellBlackMagicHaste) == procs0 {
			tries++
			dk.CastMust(t, trigProcSpellDeathCoil, dummy, 5*time.Second)
			time.Sleep(300 * time.Millisecond)
		}
		hits, procs := log.count(trigProcSpellDeathCoilDmg), log.count(trigProcSpellBlackMagicHaste)-procs0
		t.Logf("%d Death Coil casts: %d casts of %d, %d casts of %d", tries, hits, trigProcSpellDeathCoilDmg,
			procs, trigProcSpellBlackMagicHaste)
		if hits == 0 {
			e2eharness.Preconditionf(t, "Death Coil never cast its damage spell %d on dummy 0x%X",
				trigProcSpellDeathCoilDmg, dummy)
		}
		if procs == 0 {
			e2eharness.ConfirmedBugf(t, 25969, "Black Magic never cast %d from %d Death Coil hits",
				trigProcSpellBlackMagicHaste, hits)
		}
		t.Logf("PASS Black Magic procs from Death Coil's triggered damage spell")
	})

	t.Run("FlametongueAttack", func(t *testing.T) {
		sham := newTrigProcBot(t, db, "BMagSh", e2eharness.RaceDraenei, e2eharness.ClassShaman)
		sham.Learn(t, trigProcSpellFlametongue)
		sham.Learn(t, trigProcSpellLightningBolt)
		// A fresh level 80 has mace skill 1 and misses the level 83 dummy on most swings.
		sham.SetSkill(t, trigProcSkillMaces, 400, 400)
		sham.EquipEntry(t, trigProcItemFlangedMace, 1)
		// Turned on before the imbue: the cheat skips new global cooldowns but doesn't clear a running one.
		sham.GM(t, ".cheat cooldown on")
		sham.GM(t, ".cheat power on")
		sham.FlushWorld(t)
		imbueMainHand(t, sham, trigProcItemFlangedMace, trigProcSpellFlametongue)
		log := watchTrigProcCasts(t, sham)
		dummy := sham.Spawn(t, e2eharness.CreatureHeroicTrainingDummy, 15*time.Second)
		sham.CombatReadyFull(t)
		procs0 := applyBlackMagic(t, sham, log, trigProcSpellLightningBolt, dummy)

		sham.Attack(t, dummy)
		for deadline := time.Now().Add(3 * time.Minute); time.Now().Before(deadline); {
			if log.count(trigProcSpellBlackMagicHaste) > procs0 || log.count(trigProcSpellFlametongueAtk) >= trigProcMaxHits {
				break
			}
			time.Sleep(200 * time.Millisecond)
		}
		_ = sham.World.AttackStop()
		hits, procs := log.count(trigProcSpellFlametongueAtk), log.count(trigProcSpellBlackMagicHaste)-procs0
		t.Logf("%d casts of %d, %d casts of %d", hits, trigProcSpellFlametongueAtk, procs, trigProcSpellBlackMagicHaste)
		if hits == 0 {
			e2eharness.Preconditionf(t, "auto-attack never cast Flametongue Attack %d on dummy 0x%X (%d swing results, "+
				"%d not in range, %d bad facing, %d can't attack, %d attack stops)", trigProcSpellFlametongueAtk, dummy,
				log.meleeCount(client.SmsgAttackerStateUpdate), log.meleeCount(client.SmsgAttackSwingNotInRange),
				log.meleeCount(client.SmsgAttackSwingBadFacing), log.meleeCount(client.SmsgAttackSwingCantAttack),
				log.meleeCount(client.SmsgAttackStop))
		}
		if procs == 0 {
			e2eharness.ConfirmedBugf(t, 25969, "Black Magic never cast %d from %d Flametongue Attack hits",
				trigProcSpellBlackMagicHaste, hits)
		}
		t.Logf("PASS Black Magic procs from Flametongue Attack")
	})
}

func TestAura_FingersOfFrostTriggeredTickTakesOneCharge(t *testing.T) {
	meta.Begin(t, meta.TestMeta{
		Tags:     []string{"short", "spells", "aura", "proc"},
		Runtime:  "short",
		Category: "spells/aura",
	})

	mage := e2eharness.NewSolo(t, e2eharness.ScenarioOpts{
		Prefix: "FoFrst",
		Race:   e2eharness.RaceHuman,
		Class:  e2eharness.ClassMage,
		Level:  80,
	})
	mage.TeleportPad(t, e2eharness.PackagePad(t))
	mage.Learn(t, trigProcSpellBlizzard)
	log := watchTrigProcCasts(t, mage)
	dummy := mage.Spawn(t, e2eharness.CreatureHeroicTrainingDummy, 15*time.Second)
	mage.CombatReadyFull(t)
	mage.GM(t, ".cheat power on")
	mage.FlushWorld(t)
	x, y, z, _ := mage.Pos()

	// A missed tick fires no HIT-phase proc, so it would hide a charge taken in both phases: retry the
	// channel until its first tick hits the dummy.
	for attempt := 1; ; attempt++ {
		if attempt > trigProcBlizzardAttempts {
			e2eharness.Preconditionf(t, "the first Blizzard tick missed dummy 0x%X in %d channels", dummy,
				trigProcBlizzardAttempts)
		}
		if mage.HasAura(trigProcSpellFingersOfFrost) {
			mage.CancelAura(t, trigProcSpellFingersOfFrost)
			mage.WaitAuraGone(t, trigProcSpellFingersOfFrost, 5*time.Second)
		}
		mage.ApplyAura(t, trigProcSpellFingersOfFrost)
		if charges := mage.AuraStacks(trigProcSpellFingersOfFrost); charges != 2 {
			e2eharness.Preconditionf(t, "Fingers of Frost has %d charges after .aura, want 2", charges)
		}

		ticks0 := log.count(trigProcSpellBlizzardTick)
		if res := mage.CastAtPosition(t, trigProcSpellBlizzard, x, y, z, 5*time.Second); !res.Success {
			e2eharness.Preconditionf(t, "Blizzard on dummy 0x%X failed: %s", dummy,
				e2eharness.SpellFailReasonName(res.FailReason))
		}
		time.Sleep(300 * time.Millisecond)
		if log.count(trigProcSpellBlizzardTick) != ticks0 {
			e2eharness.Preconditionf(t, "Blizzard ticked before its charges could be read after the channel start")
		}
		if charges := mage.AuraStacks(trigProcSpellFingersOfFrost); charges != 2 {
			e2eharness.Assertf(t, "Fingers of Frost has %d charges after the Blizzard channel start, want 2", charges)
		}

		deadline := time.Now().Add(3 * time.Second)
		for log.count(trigProcSpellBlizzardTick) == ticks0 && time.Now().Before(deadline) {
			time.Sleep(50 * time.Millisecond)
		}
		if log.count(trigProcSpellBlizzardTick) == ticks0 {
			e2eharness.Preconditionf(t, "Blizzard never cast its tick %d", trigProcSpellBlizzardTick)
		}
		time.Sleep(400 * time.Millisecond)
		if ticks := log.count(trigProcSpellBlizzardTick) - ticks0; ticks != 1 {
			e2eharness.Preconditionf(t, "%d Blizzard ticks before the charges were read, want 1", ticks)
		}
		hit := log.lastCastHit(trigProcSpellBlizzardTick, dummy)
		charges := mage.AuraStacks(trigProcSpellFingersOfFrost)
		// The harness CancelCast omits the spell id CMSG_CANCEL_CAST carries, so the server drops it; a still
		// running channel would tick into the next attempt.
		cancel := new(bytes.Buffer)
		_ = binary.Write(cancel, binary.LittleEndian, trigProcSpellBlizzard)
		if err := mage.World.SendPacketRaw(trigProcOpCancelChannelling, cancel.Bytes()); err != nil {
			e2eharness.HarnessFailf(t, "cancel Blizzard channel: %v", err)
		}
		mage.WaitNotChanneling(t, 5*time.Second)
		if !hit {
			t.Logf("channel %d: first tick missed dummy 0x%X (misses %v), %d charges left; retrying", attempt, dummy,
				log.lastCastMisses(trigProcSpellBlizzardTick), charges)
			continue
		}
		if charges != 1 {
			e2eharness.Assertf(t, "Fingers of Frost has %d charges after one Blizzard tick, want 1", charges)
		}
		break
	}
	t.Logf("PASS one Blizzard tick takes one Fingers of Frost charge")
}
