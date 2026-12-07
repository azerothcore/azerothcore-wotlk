//go:build e2e

package cast_test

import (
	"encoding/binary"
	"fmt"
	"sync"
	"testing"
	"time"

	_ "github.com/go-sql-driver/mysql"

	"github.com/azerothcore/AzerothGhost/e2e/e2eharness"
	"github.com/azerothcore/azerothcore-wotlk/e2e/internal/meta"
)

// The harness has no dispatch case for SMSG_RESYNC_RUNES, so both packets are read
// through a raw packet hook, which sees every opcode in arrival order.
const (
	smsgSpellGo           uint16 = 0x0132
	smsgResyncRunes       uint16 = 0x0487
	castFlagPowerLeftSelf        = uint32(0x00000800)
	castFlagRuneList             = uint32(0x00200000)
	spellPathOfFrost             = uint32(3714) // self-cast, costs one frost rune
	runeBaseCooldownMs           = 10000
	runeSlots                    = 6
)

// Issue: https://github.com/azerothcore/azerothcore-wotlk/issues/22469
// PR: https://github.com/azerothcore/azerothcore-wotlk/pull/28352
//
// The client applies the SMSG_SPELL_GO rune list only to runes it has no timer on, so
// a Death Knight's rune bar drifts from the server and casts fail with "Not enough
// runes". The server sends SMSG_RESYNC_RUNES with every rune-list SPELL_GO, and it must
// arrive first: the client's resync handler rewrites the timers but not which runes it
// counts as ready, which only SPELL_GO sets.
//
// Two Path of Frost casts 3s apart spend frost runes 4 then 5. Each SPELL_GO must be
// preceded by a resync that matches it: the rune it spends at the SPELL_GO's own value,
// ready runes at 255, and on the second cast rune 4 at the share of its 10s cooldown
// that passed between the casts (the passed-time encoding the resync shares with the
// SPELL_GO rune list).
func TestAC_22469_RuneResyncBeforeSpellGo(t *testing.T) {
	meta.Begin(t, meta.TestMeta{
		Tags:     []string{"short", "spells", "issue"},
		Runtime:  "short",
		Issue:    22469,
		Category: "spells/cast",
	})

	bot := e2eharness.NewSolo(t, e2eharness.ScenarioOpts{
		Prefix:        "RuneRs",
		Class:         e2eharness.ClassDeathKnight,
		Level:         80,
		LearnAllClass: true,
	})
	bot.TeleportPad(t, e2eharness.PackagePad(t))
	bot.Learn(t, spellPathOfFrost)
	bot.FlushWorld(t)

	self := bot.World.CharGUID()
	if self == 0 {
		e2eharness.Preconditionf(t, "bot has no character GUID")
	}

	rec := &runePacketLog{self: self}
	cancel := bot.World.AddPacketHook(rec.hook)
	defer cancel()

	first := castPathOfFrost(t, bot, rec)
	if first.goRunes.spent != 1<<4 {
		e2eharness.Preconditionf(t, "first Path of Frost spent rune mask 0x%02X, want rune 4 only (all runes ready at login)", first.goRunes.spent)
	}
	checkResyncMatches(t, first, -1, 0)

	// The scenario needs rune 4 part way through its cooldown when rune 5 is spent.
	time.Sleep(3 * time.Second)

	second := castPathOfFrost(t, bot, rec)
	if second.goRunes.spent != 1<<5 {
		e2eharness.Preconditionf(t, "second Path of Frost spent rune mask 0x%02X, want rune 5 only", second.goRunes.spent)
	}
	elapsed := second.goAt.Sub(first.goAt)
	checkResyncMatches(t, second, 4, elapsed)

	bot.AssertWorldAlive(t)
	t.Logf("PASS resync precedes each rune SPELL_GO and matches it (rune 4 at %d after %v)", second.resync[4].passed, elapsed)
}

type runeEntry struct {
	runeType uint8
	passed   uint8
}

type spellGoRunes struct {
	before, after uint8
	spent         uint8
	passed        [runeSlots]uint8
}

type runeCast struct {
	goAt    time.Time
	goRunes spellGoRunes
	// resync is the last SMSG_RESYNC_RUNES that arrived after the previous own SPELL_GO
	// and before this one; nil when none did.
	resync []runeEntry
	// resyncAfter reports a resync that arrived after this SPELL_GO instead.
	resyncAfter bool
}

type runePacketLog struct {
	self uint64

	mu      sync.Mutex
	pending []runeEntry
	casts   []runeCast
	goCh    chan struct{}
	err     error
}

func (r *runePacketLog) hook(opcode uint16, data []byte) {
	switch opcode {
	case smsgResyncRunes:
		entries, err := parseResyncRunes(data)
		r.mu.Lock()
		defer r.mu.Unlock()
		if err != nil {
			r.err = err
			return
		}
		if n := len(r.casts); n > 0 && r.pending == nil && r.casts[n-1].resync == nil {
			r.casts[n-1].resyncAfter = true
		}
		r.pending = entries
	case smsgSpellGo:
		caster, spellID, runes, ok, err := parseOwnRuneSpellGo(data)
		if caster != r.self || spellID != spellPathOfFrost {
			return
		}
		r.mu.Lock()
		defer r.mu.Unlock()
		if err != nil {
			r.err = err
			return
		}
		if !ok {
			r.err = fmt.Errorf("Path of Frost SPELL_GO has no rune list")
			return
		}
		r.casts = append(r.casts, runeCast{goAt: time.Now(), goRunes: runes, resync: r.pending})
		r.pending = nil
		if r.goCh != nil {
			close(r.goCh)
			r.goCh = nil
		}
	}
}

// castPathOfFrost casts once and returns that cast's SPELL_GO with the resync that
// preceded it, after a world round trip so a resync sent behind the SPELL_GO is seen too.
func castPathOfFrost(t *testing.T, bot *e2eharness.ScenarioBot, rec *runePacketLog) runeCast {
	t.Helper()

	rec.mu.Lock()
	before := len(rec.casts)
	done := make(chan struct{})
	rec.goCh = done
	rec.mu.Unlock()

	bot.CastMust(t, spellPathOfFrost, 0, 10*time.Second)
	select {
	case <-done:
	case <-time.After(10 * time.Second):
		e2eharness.HarnessFailf(t, "Path of Frost succeeded but its SPELL_GO never reached the packet hook")
	}
	bot.FlushWorld(t)

	rec.mu.Lock()
	defer rec.mu.Unlock()
	if rec.err != nil {
		e2eharness.HarnessFailf(t, "parsing rune packets: %v", rec.err)
	}
	if len(rec.casts) != before+1 {
		e2eharness.HarnessFailf(t, "expected one Path of Frost SPELL_GO, got %d", len(rec.casts)-before)
	}
	return rec.casts[before]
}

// checkResyncMatches asserts the resync that preceded c describes the state its SPELL_GO
// leaves: every rune of its base type, spent runes at the SPELL_GO's own value, ready
// runes at 255. recharging is the one rune expected mid-cooldown, at elapsed of its 10s
// cooldown (-1 for none).
func checkResyncMatches(t *testing.T, c runeCast, recharging int, elapsed time.Duration) {
	t.Helper()

	if c.resync == nil {
		if c.resyncAfter {
			e2eharness.ConfirmedBugf(t, 22469, "SMSG_RESYNC_RUNES arrived after the Path of Frost SPELL_GO; the client marks runes ready from SPELL_GO, so the resync must come first")
		}
		e2eharness.ConfirmedBugf(t, 22469, "no SMSG_RESYNC_RUNES before the Path of Frost SPELL_GO")
	}
	if len(c.resync) != runeSlots {
		e2eharness.Assertf(t, "SMSG_RESYNC_RUNES lists %d runes, want %d", len(c.resync), runeSlots)
	}

	baseTypes := [runeSlots]uint8{0, 0, 1, 1, 2, 2}
	for i, e := range c.resync {
		bit := uint8(1) << uint(i)
		if e.runeType != baseTypes[i] {
			e2eharness.Assertf(t, "resync rune %d has type %d, want %d", i, e.runeType, baseTypes[i])
		}
		switch {
		case c.goRunes.spent&bit != 0:
			if e.passed != c.goRunes.passed[i] {
				e2eharness.ConfirmedBugf(t, 22469, "resync rune %d passed time %d, but the SPELL_GO spending it sends %d", i, e.passed, c.goRunes.passed[i])
			}
		case c.goRunes.after&bit != 0:
			if e.passed != 255 {
				e2eharness.ConfirmedBugf(t, 22469, "resync rune %d is ready on the server but sent as %d, want 255", i, e.passed)
			}
		case i == recharging:
			// Both SPELL_GOs are timed on arrival, so latency mostly cancels; 0.5s covers
			// server ticks and jitter.
			want := float64(elapsed.Milliseconds()) / runeBaseCooldownMs * 255
			if d := float64(e.passed) - want; d < -13 || d > 13 {
				e2eharness.ConfirmedBugf(t, 22469, "resync rune %d passed time %d, want about %.0f (%v of its %dms cooldown)", i, e.passed, want, elapsed, runeBaseCooldownMs)
			}
		default:
			e2eharness.Preconditionf(t, "rune %d is on cooldown before the cast (SPELL_GO before mask 0x%02X)", i, c.goRunes.before)
		}
	}
}

// parseResyncRunes reads SMSG_RESYNC_RUNES: uint32 count, then per rune its type and
// passed cooldown time (0 just spent, 255 ready).
func parseResyncRunes(b []byte) ([]runeEntry, error) {
	if len(b) < 4 {
		return nil, fmt.Errorf("SMSG_RESYNC_RUNES too short (%d bytes)", len(b))
	}
	n := int(binary.LittleEndian.Uint32(b))
	if len(b) != 4+2*n {
		return nil, fmt.Errorf("SMSG_RESYNC_RUNES count %d but %d bytes", n, len(b))
	}
	out := make([]runeEntry, n)
	for i := range out {
		out[i] = runeEntry{runeType: b[4+2*i], passed: b[5+2*i]}
	}
	return out, nil
}

// parseOwnRuneSpellGo reads an SMSG_SPELL_GO up to its rune list: cast-item and caster
// packed GUIDs, cast count, spell id, cast flags, time, hit and miss lists, targets,
// power left, then the rune states before and after and one passed time per spent rune.
func parseOwnRuneSpellGo(b []byte) (caster uint64, spellID uint32, runes spellGoRunes, ok bool, err error) {
	p := &byteReader{b: b}
	p.packedGUID()
	caster = p.packedGUID()
	p.u8()
	spellID = p.u32()
	flags := p.u32()
	p.u32()
	if p.bad || spellID != spellPathOfFrost {
		return caster, spellID, runes, false, nil
	}

	hits := int(p.u8())
	p.skip(8 * hits)
	misses := int(p.u8())
	for i := 0; i < misses; i++ {
		p.skip(8)
		if reason := p.u8(); reason == 11 { // SPELL_MISS_REFLECT
			p.u8()
		}
	}

	mask := p.u32()
	if mask&(0x2|0x200|0x800|0x8000|0x10000) != 0 {
		p.packedGUID()
	}
	if mask&(0x10|0x1000) != 0 {
		p.packedGUID()
	}
	if mask&0x20 != 0 {
		p.packedGUID()
		p.skip(12)
	}
	if mask&0x40 != 0 {
		p.packedGUID()
		p.skip(12)
	}
	if mask&0x2000 != 0 {
		return caster, spellID, runes, false, fmt.Errorf("unexpected string target in Path of Frost SPELL_GO")
	}

	if flags&castFlagPowerLeftSelf != 0 {
		p.u32()
	}
	if flags&castFlagRuneList == 0 {
		return caster, spellID, runes, false, nil
	}
	runes.before = p.u8()
	runes.after = p.u8()
	for i := 0; i < runeSlots; i++ {
		bit := uint8(1) << uint(i)
		if runes.before&bit != 0 && runes.after&bit == 0 {
			runes.spent |= bit
			runes.passed[i] = p.u8()
		}
	}
	if p.bad {
		return caster, spellID, runes, false, fmt.Errorf("Path of Frost SPELL_GO truncated (%d bytes)", len(b))
	}
	return caster, spellID, runes, true, nil
}

type byteReader struct {
	b   []byte
	off int
	bad bool
}

func (r *byteReader) skip(n int) {
	if r.off+n > len(r.b) {
		r.bad = true
		r.off = len(r.b)
		return
	}
	r.off += n
}

func (r *byteReader) u8() uint8 {
	if r.off+1 > len(r.b) {
		r.bad = true
		return 0
	}
	v := r.b[r.off]
	r.off++
	return v
}

func (r *byteReader) u32() uint32 {
	if r.off+4 > len(r.b) {
		r.bad = true
		return 0
	}
	v := binary.LittleEndian.Uint32(r.b[r.off:])
	r.off += 4
	return v
}

// packedGUID reads a WoW packed GUID: a mask byte, then one byte per set bit, low first.
func (r *byteReader) packedGUID() uint64 {
	mask := r.u8()
	var g uint64
	for i := 0; i < 8; i++ {
		if mask&(1<<uint(i)) != 0 {
			g |= uint64(r.u8()) << (8 * uint(i))
		}
	}
	return g
}
