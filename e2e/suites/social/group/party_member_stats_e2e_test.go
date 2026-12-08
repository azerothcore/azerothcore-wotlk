//go:build e2e

// SMSG_PARTY_MEMBER_STATS: a member out of range gets each changed aura slot as
// uint32 spell + uint8 flags. The 3.3.5a client keeps those flags for party and
// raid frames: 0x80 makes the aura harmful (UnitDebuff, dispel highlights),
// 0x10 cancelable, 0x08 cast by the member. They must be the aura's own flags
// (same as SMSG_PARTY_MEMBER_STATS_FULL, and SMSG_AURA_UPDATE minus AFLAG_DURATION).
package group_test

import (
	"bytes"
	"encoding/binary"
	"sync"
	"testing"
	"time"

	_ "github.com/go-sql-driver/mysql"

	"github.com/azerothcore/AzerothGhost/e2e/e2eharness"
	"github.com/azerothcore/azerothcore-wotlk/e2e/internal/meta"
)

const (
	opPartyMemberStats = 0x07E // SMSG_PARTY_MEMBER_STATS
	opAuraUpdate       = 0x496 // SMSG_AURA_UPDATE

	groupUpdateFlagAuras = 0x200 // GROUP_UPDATE_FLAG_AURAS

	aflagDuration = 0x20 // SMSG_AURA_UPDATE only
	aflagPositive = 0x10
	aflagNegative = 0x80

	spellCurseOfWeakness = 702  // harmful, curse
	spellFortitude       = 1243 // helpful
)

// GRP-07: an out-of-range member's aura flags reach the party.
func TestGroup_OutOfRangeMemberAuraFlags(t *testing.T) {
	meta.Begin(t, meta.TestMeta{Tags: []string{"short", "social", "multi_bot", "serial"}, Runtime: "short", Category: "social/group"})

	bots := e2eharness.NewScenario(t, e2eharness.ScenarioOpts{Prefix: "GrpAur", Count: 2, Level: 80})
	leader, mate := bots[0], bots[1]
	pad := e2eharness.PackagePad(t)
	e2eharness.FormPartyAtPad(t, pad, leader, mate)

	// Another map: the leader only hears about the mate through SMSG_PARTY_MEMBER_STATS.
	far := otherMapPad(t, pad.Map)
	mate.TeleportPad(t, far)

	party := newAuraFlagLog()
	cancelParty := leader.World.AddPacketHook(func(op uint16, data []byte) {
		if op == opPartyMemberStats {
			party.addPartyStats(mate.GUID, data)
		}
	})
	defer cancelParty()
	own := newAuraFlagLog()
	cancelOwn := mate.World.AddPacketHook(func(op uint16, data []byte) {
		if op == opAuraUpdate {
			own.addAuraUpdate(mate.GUID, data)
		}
	})
	defer cancelOwn()

	cases := []struct {
		name     string
		spell    uint32
		harmful  bool
		wantBits uint8
	}{
		{name: "debuff", spell: spellCurseOfWeakness, harmful: true, wantBits: aflagNegative},
		{name: "buff", spell: spellFortitude, harmful: false, wantBits: aflagPositive},
	}
	for _, c := range cases {
		mate.ApplyAura(t, c.spell)
	}

	for _, c := range cases {
		t.Run(c.name, func(t *testing.T) {
			ownFlags, ok := own.wait(c.spell, 10*time.Second)
			if !ok {
				e2eharness.Preconditionf(t, "mate got no SMSG_AURA_UPDATE for spell %d", c.spell)
			}
			if ownFlags&(aflagNegative|aflagPositive) != c.wantBits {
				e2eharness.Preconditionf(t, "spell %d: own aura flags 0x%02x, want harmful=%v", c.spell, ownFlags, c.harmful)
			}
			got, ok := party.wait(c.spell, 10*time.Second)
			if !ok {
				e2eharness.Assertf(t, "leader got no SMSG_PARTY_MEMBER_STATS aura entry for spell %d of the out-of-range mate", c.spell)
			}
			want := ownFlags &^ aflagDuration
			if got != want {
				e2eharness.Assertf(t, "spell %d (harmful=%v): party stats aura flags 0x%02x, want 0x%02x (the aura's own flags)",
					c.spell, c.harmful, got, want)
			}
			t.Logf("PASS spell %d party stats aura flags 0x%02x", c.spell, got)
		})
	}
}

func otherMapPad(t *testing.T, mapID uint32) e2eharness.Position3 {
	t.Helper()
	for _, p := range e2eharness.IsolationPads {
		if p.Pos.Map != mapID {
			return p.Pos
		}
	}
	e2eharness.HarnessFailf(t, "no isolation pad off map %d", mapID)
	return e2eharness.Position3{}
}

// auraFlagLog keeps the last flags byte seen per spell.
type auraFlagLog struct {
	mu    sync.Mutex
	flags map[uint32]uint8
	added chan struct{}
}

func newAuraFlagLog() *auraFlagLog {
	return &auraFlagLog{flags: map[uint32]uint8{}, added: make(chan struct{}, 1)}
}

func (l *auraFlagLog) set(spell uint32, flags uint8) {
	l.mu.Lock()
	l.flags[spell] = flags
	l.mu.Unlock()
	select {
	case l.added <- struct{}{}:
	default:
	}
}

func (l *auraFlagLog) wait(spell uint32, timeout time.Duration) (uint8, bool) {
	deadline := time.After(timeout)
	for {
		l.mu.Lock()
		f, ok := l.flags[spell]
		l.mu.Unlock()
		if ok {
			return f, true
		}
		select {
		case <-l.added:
		case <-deadline:
			return 0, false
		}
	}
}

// addPartyStats decodes SMSG_PARTY_MEMBER_STATS for guid up to its aura block:
// packed guid, uint32 mask, then each field the mask selects, in this order.
func (l *auraFlagLog) addPartyStats(guid uint64, data []byte) {
	r := bytes.NewReader(data)
	g, ok := readPackedGUID(r)
	if !ok || g != guid {
		return
	}
	var mask uint32
	if binary.Read(r, binary.LittleEndian, &mask) != nil || mask&groupUpdateFlagAuras == 0 {
		return
	}
	sizes := []struct {
		flag uint32
		size int64
	}{
		{0x001, 2}, // status
		{0x002, 4}, // cur hp
		{0x004, 4}, // max hp
		{0x008, 1}, // power type
		{0x010, 2}, // cur power
		{0x020, 2}, // max power
		{0x040, 2}, // level
		{0x080, 2}, // zone
		{0x100, 4}, // position x, y
	}
	for _, s := range sizes {
		if mask&s.flag != 0 {
			if _, err := r.Seek(s.size, 1); err != nil {
				return
			}
		}
	}
	var auraMask uint64
	if binary.Read(r, binary.LittleEndian, &auraMask) != nil {
		return
	}
	for i := 0; i < 64; i++ {
		if auraMask&(uint64(1)<<i) == 0 {
			continue
		}
		var spell uint32
		var flags uint8
		if binary.Read(r, binary.LittleEndian, &spell) != nil || binary.Read(r, binary.LittleEndian, &flags) != nil {
			return
		}
		if spell != 0 {
			l.set(spell, flags)
		}
	}
}

// addAuraUpdate decodes SMSG_AURA_UPDATE for guid: packed guid, then slot,
// spell, flags (the rest of the entry is not needed).
func (l *auraFlagLog) addAuraUpdate(guid uint64, data []byte) {
	r := bytes.NewReader(data)
	g, ok := readPackedGUID(r)
	if !ok || g != guid {
		return
	}
	var slot uint8
	var spell uint32
	var flags uint8
	if binary.Read(r, binary.LittleEndian, &slot) != nil || binary.Read(r, binary.LittleEndian, &spell) != nil ||
		binary.Read(r, binary.LittleEndian, &flags) != nil {
		return
	}
	if spell != 0 {
		l.set(spell, flags)
	}
}

func readPackedGUID(r *bytes.Reader) (uint64, bool) {
	m, err := r.ReadByte()
	if err != nil {
		return 0, false
	}
	var g uint64
	for i := 0; i < 8; i++ {
		if m&(1<<i) == 0 {
			continue
		}
		b, err := r.ReadByte()
		if err != nil {
			return 0, false
		}
		g |= uint64(b) << (8 * i)
	}
	return g, true
}
