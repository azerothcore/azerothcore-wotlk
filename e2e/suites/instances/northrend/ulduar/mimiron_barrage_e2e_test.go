//go:build e2e

package ulduar_test

import (
	"encoding/binary"
	"math"
	"sync"
	"testing"
	"time"

	"github.com/azerothcore/AzerothGhost/client"
	"github.com/azerothcore/AzerothGhost/e2e/e2eharness"
	"github.com/azerothcore/azerothcore-wotlk/e2e/internal/meta"
)

const (
	mimironEntry           = uint32(33350)
	mimironMkIIEntry       = uint32(33432)
	mimironVX001Entry      = uint32(33651)
	mimironACUEntry        = uint32(33670)
	mimironDBTargetEntry   = uint32(33576)
	mimironAssaultBotEntry = uint32(34057)
	mimironSpinningUp      = uint32(63414)

	unitFlagNotSelectable = uint32(0x02000000)

	splineFlagParabolic  = uint32(0x00000800)
	splineFlagFlying     = uint32(0x00002000)
	splineFlagCatmullrom = uint32(0x00040000)
	splineFlagCyclic     = uint32(0x00080000)
	splineFlagAnimation  = uint32(0x00200000)
)

// barrageSpline is one SMSG_MONSTER_MOVE(_TRANSPORT) as the client decodes it. Positions of a
// transport move are relative to the transport.
type barrageSpline struct {
	at           time.Time
	guid         uint64
	sx, sy       float32
	moveType     uint8 // 0 normal, 1 stop, 2 facing spot, 3 facing target, 4 facing angle
	angle        float32
	faceX, faceY float32
	dur, flags   uint32
	pts          [][2]float32
}

func (s barrageSpline) end() (float32, float32) {
	if len(s.pts) == 0 {
		return s.sx, s.sy
	}
	p := s.pts[len(s.pts)-1]
	return p[0], p[1]
}

// parseBarrageSpline decodes the monster move body that starts at off (the byte after the mover
// and, for transport moves, the transport guid and seat).
func parseBarrageSpline(b []byte, off int, guid uint64, at time.Time) (barrageSpline, bool) {
	s := barrageSpline{at: at, guid: guid}
	f32 := func() (float32, bool) {
		if off+4 > len(b) {
			return 0, false
		}
		v := math.Float32frombits(binary.LittleEndian.Uint32(b[off:]))
		off += 4
		return v, true
	}
	u32 := func() (uint32, bool) {
		if off+4 > len(b) {
			return 0, false
		}
		v := binary.LittleEndian.Uint32(b[off:])
		off += 4
		return v, true
	}
	off++ // unused toggle byte
	var ok bool
	if s.sx, ok = f32(); !ok {
		return s, false
	}
	if s.sy, ok = f32(); !ok {
		return s, false
	}
	if _, ok = f32(); !ok {
		return s, false
	}
	if _, ok = u32(); !ok { // spline id
		return s, false
	}
	if off >= len(b) {
		return s, false
	}
	s.moveType = b[off]
	off++
	switch s.moveType {
	case 1:
		return s, true
	case 2:
		s.faceX, _ = f32()
		s.faceY, _ = f32()
		if _, ok = f32(); !ok {
			return s, false
		}
	case 3:
		off += 8
	case 4:
		if s.angle, ok = f32(); !ok {
			return s, false
		}
	}
	if s.flags, ok = u32(); !ok {
		return s, false
	}
	if s.flags&splineFlagAnimation != 0 {
		off += 5
	}
	if s.dur, ok = u32(); !ok {
		return s, false
	}
	if s.flags&splineFlagParabolic != 0 {
		off += 8
	}
	count, ok := u32()
	if !ok || count == 0 {
		return s, ok
	}
	if s.flags&(splineFlagCatmullrom|splineFlagFlying) != 0 {
		for i := uint32(0); i < count; i++ {
			x, ok1 := f32()
			y, ok2 := f32()
			z, ok3 := f32()
			if !ok1 || !ok2 || !ok3 {
				return s, false
			}
			if x == 0 && y == 0 && z == 0 { // cyclic placeholder point
				continue
			}
			s.pts = append(s.pts, [2]float32{x, y})
		}
		return s, true
	}
	dx, ok1 := f32()
	dy, ok2 := f32()
	_, ok3 := f32()
	if !ok1 || !ok2 || !ok3 {
		return s, false
	}
	midX, midY := (s.sx+dx)/2, (s.sy+dy)/2
	for i := uint32(1); i < count; i++ {
		packed, ok := u32()
		if !ok {
			return s, false
		}
		ox := float32(int32(packed<<21)>>21) * 0.25
		oy := float32(int32((packed>>11)<<21)>>21) * 0.25
		s.pts = append(s.pts, [2]float32{midX - ox, midY - oy})
	}
	s.pts = append(s.pts, [2]float32{dx, dy})
	return s, true
}

// barrageRecorder keeps the MK II and DB Target splines, VX-001's seat-relative facing and the
// Spinning Up casts, all as the client receives them.
type barrageRecorder struct {
	mu       sync.Mutex
	vx       uint64
	mk       []barrageSpline
	db       []barrageSpline
	vxFacing []barrageSpline
	spins    []time.Time
}

func (r *barrageRecorder) setVX(guid uint64) {
	r.mu.Lock()
	r.vx = guid
	r.mu.Unlock()
}

func (r *barrageRecorder) hook(opcode uint16, data []byte) {
	now := time.Now()
	switch opcode {
	case client.SmsgMonsterMove, client.SmsgMonsterMoveTransport:
		guid, off := readPackedGUID(data, 0)
		if off <= 0 {
			return
		}
		if opcode == client.SmsgMonsterMoveTransport {
			if _, off = readPackedGUID(data, off); off <= 0 {
				return
			}
			off++ // seat
		}
		entry := uint32((guid >> 24) & 0xFFFFFF)
		if entry != mimironMkIIEntry && entry != mimironDBTargetEntry && entry != mimironVX001Entry {
			return
		}
		s, ok := parseBarrageSpline(data, off, guid, now)
		if !ok {
			return
		}
		r.mu.Lock()
		defer r.mu.Unlock()
		switch {
		case entry == mimironMkIIEntry && opcode == client.SmsgMonsterMove:
			r.mk = append(r.mk, s)
		case entry == mimironDBTargetEntry && len(s.pts) > 0:
			r.db = append(r.db, s)
		case entry == mimironVX001Entry && opcode == client.SmsgMonsterMoveTransport && s.moveType == 4:
			r.vxFacing = append(r.vxFacing, s)
		}
	case client.SmsgSpellGo:
		caster, _, spell, ok := spellGoCaster(data)
		if !ok || spell != mimironSpinningUp {
			return
		}
		r.mu.Lock()
		if caster == r.vx {
			r.spins = append(r.spins, now)
		}
		r.mu.Unlock()
	}
}

func (r *barrageRecorder) waitSpin(since time.Time, timeout time.Duration) (time.Time, bool) {
	deadline := time.Now().Add(timeout)
	for time.Now().Before(deadline) {
		r.mu.Lock()
		for _, at := range r.spins {
			if at.After(since) {
				r.mu.Unlock()
				return at, true
			}
		}
		r.mu.Unlock()
		time.Sleep(50 * time.Millisecond)
	}
	return time.Time{}, false
}

// mkFacingAt is the MK II facing the client holds at `at`: the last facing angle or facing spot it
// was sent, else the heading of its last path segment, else its create orientation.
func (r *barrageRecorder) mkFacingAt(at time.Time, createO float64) (o float64, x, y float32, ok bool) {
	o = createO
	for _, s := range r.mk {
		if s.at.After(at) {
			break
		}
		ex, ey := s.end()
		x, y, ok = ex, ey, true
		switch s.moveType {
		case 4:
			o = float64(s.angle)
		case 2:
			o = math.Atan2(float64(s.faceY-ey), float64(s.faceX-ex))
		case 0:
			px, py := s.sx, s.sy
			if len(s.pts) > 1 {
				px, py = s.pts[len(s.pts)-2][0], s.pts[len(s.pts)-2][1]
			}
			if math.Hypot(float64(ex-px), float64(ey-py)) > 0.1 {
				o = math.Atan2(float64(ey-py), float64(ex-px))
			}
		}
	}
	return o, x, y, ok
}

// dbTargetAt walks the DB Target's current spline at constant speed (catmullrom taken as linear).
func (r *barrageRecorder) dbTargetAt(at time.Time) (float64, float64, bool) {
	var last *barrageSpline
	for i := range r.db {
		if !r.db[i].at.After(at) {
			last = &r.db[i]
		}
	}
	if last == nil || last.dur == 0 {
		return 0, 0, false
	}
	path := append([][2]float32{{last.sx, last.sy}}, last.pts...)
	if last.flags&splineFlagCyclic != 0 {
		path = append(path, path[1])
	}
	total := 0.0
	for i := 1; i < len(path); i++ {
		total += math.Hypot(float64(path[i][0]-path[i-1][0]), float64(path[i][1]-path[i-1][1]))
	}
	f := float64(at.Sub(last.at).Milliseconds()) / float64(last.dur)
	if last.flags&splineFlagCyclic != 0 {
		f -= math.Floor(f)
	} else if f > 1 {
		f = 1
	}
	want := f * total
	for i := 1; i < len(path); i++ {
		seg := math.Hypot(float64(path[i][0]-path[i-1][0]), float64(path[i][1]-path[i-1][1]))
		if want <= seg || i == len(path)-1 {
			k := 0.0
			if seg > 0 {
				k = math.Min(want/seg, 1)
			}
			return float64(path[i-1][0]) + k*float64(path[i][0]-path[i-1][0]),
				float64(path[i-1][1]) + k*float64(path[i][1]-path[i-1][1]), true
		}
		want -= seg
	}
	return 0, 0, false
}

func wrapAngle(d float64) float64 {
	for d > math.Pi {
		d -= 2 * math.Pi
	}
	for d < -math.Pi {
		d += 2 * math.Pi
	}
	return d
}

func degrees(r float64) float64 { return r * 180 / math.Pi }

// strafeAroundUntil walks the bot back and forth along an arc around (cx, cy) at run speed with
// movement packets, never a teleport, which would drop the encounter out of combat.
func strafeAroundUntil(bot *e2eharness.ScenarioBot, cx, cy float32, radius, sweep float64, until time.Time) float64 {
	bx, by, z, _ := bot.Pos()
	start := math.Atan2(float64(by-cy), float64(bx-cx))
	const step = 0.6 // yards per 100ms, under run speed
	dTheta := step / radius
	theta, dir := start, 1.0
	minT, maxT := start, start
	pos := func(a float64) (float32, float32) {
		return cx + float32(radius*math.Cos(a)), cy + float32(radius*math.Sin(a))
	}
	x, y := pos(theta)
	_ = bot.World.MoveForwardAt(x, y, z, float32(theta+dir*math.Pi/2))
	for time.Now().Before(until) {
		theta += dir * dTheta
		if math.Abs(theta-start) >= sweep/2 {
			dir = -dir
		}
		minT, maxT = math.Min(minT, theta), math.Max(maxT, theta)
		x, y = pos(theta)
		_ = bot.World.SendMovementHeartbeatAt(x, y, z, float32(theta+dir*math.Pi/2))
		time.Sleep(100 * time.Millisecond)
	}
	_ = bot.World.MoveStopAt(x, y, z, float32(theta+dir*math.Pi/2))
	return maxT - minT
}

// PR: https://github.com/azerothcore/azerothcore-wotlk/pull/28765
// In phase 4 VX-001 rides the Leviathan MK II and its Laser Barrage facing is sent relative to the
// MK II, while the damage cone (63293) follows VX-001's world facing, aimed at the Mimiron DB
// Target. The client draws the beam at the MK II facing it was last told plus that seat-relative
// angle, so the MK II must not turn on the server without the client knowing. A bot circles the
// rooted MK II through a whole barrage, which makes it turn to its victim when nothing stops it,
// and every seat-relative facing VX-001 is sent must still put the drawn beam on the DB Target.
func TestUlduar_MimironPhase4BarrageBeamFollowsDBTarget(t *testing.T) {
	meta.Begin(t, meta.TestMeta{
		Tags:     []string{"long", "instances"},
		Runtime:  "long",
		Category: "instances/northrend/ulduar",
	})

	bot := e2eharness.NewSolo(t, e2eharness.ScenarioOpts{
		Prefix: "MimBar", Race: e2eharness.RaceHuman, Class: e2eharness.ClassWarrior, Level: 80,
	})
	rec := &barrageRecorder{}
	cancel := bot.World.AddPacketHook(rec.hook)
	defer cancel()

	bot.TeleNamed(t, "BossMimiron")
	bot.GoCreatureID(t, mimironEntry)
	bot.CheatGod(t)
	mimiron := bot.WaitUnit(t, mimironEntry, 30*time.Second)
	mk := bot.WaitUnit(t, mimironMkIIEntry, 30*time.Second)
	if bot.UnitInCombat(mimiron) {
		e2eharness.Preconditionf(t, "Mimiron is still in combat before the pull")
	}

	bot.CombatReady(t)
	bot.Engage(t, mimiron, 20*time.Second)
	bot.WaitUnitCombat(t, mk, 60*time.Second)
	bot.WaitUnitTarget(t, mk, bot.World.CharGUID(), 60*time.Second)
	t.Logf("phase 1 running, forcing the MK II down")
	bot.Damage(t, mk, 50_000_000)

	vx := bot.WaitUnit(t, mimironVX001Entry, 90*time.Second)
	rec.setVX(vx)
	// VX-001 arrives during the transition unselectable and ignores damage until phase 2 starts.
	deadline := time.Now().Add(90 * time.Second)
	for unitFlags(bot, vx)&unitFlagNotSelectable != 0 || !bot.UnitInCombat(vx) {
		if time.Now().After(deadline) {
			e2eharness.Preconditionf(t, "VX-001 0x%X never became selectable in combat (flags 0x%X)", vx, unitFlags(bot, vx))
		}
		time.Sleep(250 * time.Millisecond)
	}
	t.Logf("phase 2 VX-001=0x%X, forcing it down", vx)
	bot.Damage(t, vx, 50_000_000)
	acu := bot.WaitUnit(t, mimironACUEntry, 60*time.Second)
	bot.WaitUnitCombat(t, acu, 60*time.Second)
	// The ACU only counts as defeated once phase 3 runs; its first Assault Bot proves that.
	bot.WaitUnit(t, mimironAssaultBotEntry, 90*time.Second)
	t.Logf("phase 3 running, forcing the ACU down")
	bot.Damage(t, acu, 50_000_000)

	spin, ok := rec.waitSpin(time.Now(), 180*time.Second)
	if !ok {
		e2eharness.Preconditionf(t, "no phase 4 Spinning Up (%d) from VX-001 within 180s of the ACU going down", mimironSpinningUp)
	}
	createO := 0.0
	if o := bot.World.GetObject(mk); o != nil {
		createO = float64(o.Orientation)
	}
	rec.mu.Lock()
	_, mkX, mkY, havePos := rec.mkFacingAt(spin, createO)
	rec.mu.Unlock()
	if !havePos {
		if o := bot.World.GetObject(mk); o != nil {
			mkX, mkY = o.PosX, o.PosY
		} else {
			e2eharness.Preconditionf(t, "MK II 0x%X has no known position at Spinning Up", mk)
		}
	}
	t.Logf("phase 4 Spinning Up, MK II at (%.1f,%.1f); circling it through the barrage", mkX, mkY)

	// Spinning Up winds up for 4s and the barrage lasts 10s.
	end := spin.Add(14 * time.Second)
	swept := strafeAroundUntil(bot, mkX, mkY, 8, 160*math.Pi/180, end)
	time.Sleep(500 * time.Millisecond)
	if degrees(swept) < 90 {
		e2eharness.Preconditionf(t, "bot only covered %.0f deg around the MK II", degrees(swept))
	}

	rec.mu.Lock()
	defer rec.mu.Unlock()
	mkMoves := 0
	for _, s := range rec.mk {
		if s.at.After(spin.Add(500*time.Millisecond)) && !s.at.After(end) {
			mkMoves++
		}
	}
	samples, worst := 0, 0.0
	for _, f := range rec.vxFacing {
		if f.at.Before(spin.Add(500*time.Millisecond)) || f.at.After(end) {
			continue
		}
		mkO, _, _, _ := rec.mkFacingAt(f.at, createO)
		dbX, dbY, ok := rec.dbTargetAt(f.at)
		if !ok {
			continue
		}
		drawn := mkO + float64(f.angle)
		want := math.Atan2(dbY-float64(mkY), dbX-float64(mkX))
		off := degrees(wrapAngle(drawn - want))
		samples++
		worst = math.Max(worst, math.Abs(off))
		t.Logf("  +%5.2fs MK II facing %6.1f + seat facing %6.1f = beam %6.1f, DB Target %6.1f, off %+6.1f deg",
			f.at.Sub(spin).Seconds(), degrees(mkO), degrees(float64(f.angle)), degrees(wrapAngle(drawn)), degrees(want), off)
	}
	if samples < 8 {
		e2eharness.Preconditionf(t, "only %d VX-001 seat facings with a known DB Target position during the barrage", samples)
	}
	t.Logf("bot swept %.0f deg around the MK II; %d MK II moves sent during the barrage; worst beam offset %.1f deg over %d facings",
		degrees(swept), mkMoves, worst, samples)
	if worst > 15 {
		e2eharness.Assertf(t, "the beam drawn from the MK II facing the client holds is %.1f deg off the DB Target: the MK II turned on the server without telling the client", worst)
	}
	t.Logf("PASS the phase 4 barrage beam stays on the DB Target while the MK II's victim circles it")
}
