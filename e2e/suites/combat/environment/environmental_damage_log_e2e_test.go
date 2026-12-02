//go:build e2e

// SMSG_ENVIRONMENTAL_DAMAGE_LOG: the 3.3.5a client reads victim guid, uint8 type, uint32 damage,
// uint32 absorbed, uint32 resisted. It prints "(N absorbed)" and shows "Absorb" from the first of
// the two, "(N resisted)" and "Resist" from the second.
package environment_test

import (
	"encoding/binary"
	"fmt"
	"testing"
	"time"

	_ "github.com/go-sql-driver/mysql"

	"github.com/azerothcore/AzerothGhost/e2e/e2eharness"
	"github.com/azerothcore/azerothcore-wotlk/e2e/internal/meta"
)

const (
	smsgEnvironmentalDamageLog uint16 = 0x1FC
	damageTypeLava             uint8  = 3

	spellFireResistanceAura = 48947 // +130 fire resistance
	spellPowerWordShield    = 48066 // absorbs 2230, more than three lava ticks
)

// Lava over Firewatch Ridge, Searing Gorge: surface 334.81, ground 333.58.
var lavaPool = e2eharness.Position3{X: -6489.6, Y: -977.1, Z: 334.0, Map: e2eharness.MapEasternKingdoms}

type envDamageLog struct {
	raw      []byte
	victim   uint64
	kind     uint8
	damage   uint32
	absorbed uint32
	resisted uint32
}

// ENVDMG-01: lava damage reports the absorbed and the resisted part each in its own field.
//
// Lava deals 600-700 fire damage every 2 s, put through the player's resistances and absorbs.
// At level 80, 130 fire resistance is an average resist of 130/530 = 24.5%, and above 20% the
// server never rolls a 0% resist: every tick resists 10% to 40% of the hit. So each tick has a
// known resist share, and with Power Word: Shield up the rest (60% to 90%) is absorbed.
func TestEnvironmentalDamage_LavaLogsAbsorbedAndResisted(t *testing.T) {
	meta.Begin(t, meta.TestMeta{Tags: []string{"short", "combat"}, Runtime: "short", Category: "combat/environment"})

	bot := e2eharness.NewSolo(t, e2eharness.ScenarioOpts{
		Prefix: "LavaLog",
		Race:   e2eharness.RaceHuman,
		Class:  e2eharness.ClassWarrior,
		Level:  80,
	})
	pad := e2eharness.PackagePad(t)
	bot.TeleportPad(t, pad)
	// A game master takes no environmental damage.
	bot.GM(t, ".gm off")
	bot.ApplyAura(t, spellFireResistanceAura)
	bot.FlushWorld(t)

	w := bot.World
	logs := make(chan envDamageLog, 16)
	cancel := w.AddPacketHook(func(op uint16, data []byte) {
		if op != smsgEnvironmentalDamageLog || len(data) < 9 {
			return
		}
		l := envDamageLog{raw: append([]byte(nil), data...), victim: binary.LittleEndian.Uint64(data[0:8]), kind: data[8]}
		if l.victim != w.CharGUID() || l.kind != damageTypeLava {
			return
		}
		if len(data) == 21 {
			l.damage = binary.LittleEndian.Uint32(data[9:13])
			l.absorbed = binary.LittleEndian.Uint32(data[13:17])
			l.resisted = binary.LittleEndian.Uint32(data[17:21])
		}
		select {
		case logs <- l:
		default:
		}
	})
	defer cancel()
	defer bot.TeleportPad(t, pad)

	e2eharness.MustGMTeleport(t, w, fmt.Sprintf(".go xyz %f %f %f %d", lavaPool.X, lavaPool.Y, lavaPool.Z, lavaPool.Map))
	bot.AssertNear(t, lavaPool.X, lavaPool.Y, lavaPool.Z, 3)

	nextTick := func(t *testing.T) envDamageLog {
		t.Helper()
		for {
			select {
			case <-logs:
				continue
			default:
			}
			break
		}
		select {
		case l := <-logs:
			if len(l.raw) != 21 {
				e2eharness.Assertf(t, "SMSG_ENVIRONMENTAL_DAMAGE_LOG is %d bytes (% x), want 21", len(l.raw), l.raw)
			}
			return l
		case <-time.After(10 * time.Second):
			e2eharness.Preconditionf(t, "no lava SMSG_ENVIRONMENTAL_DAMAGE_LOG within 10s at (%.1f, %.1f, %.1f)",
				lavaPool.X, lavaPool.Y, lavaPool.Z)
		}
		return envDamageLog{}
	}

	// resistShare checks the resisted part is the 10%-40% roll of the whole hit.
	resistShare := func(t *testing.T, l envDamageLog) {
		t.Helper()
		total := l.damage + l.absorbed + l.resisted
		if total < 600 || total > 700 {
			e2eharness.Preconditionf(t, "lava hit of %d (damage %d + absorbed %d + resisted %d), want 600-700",
				total, l.damage, l.absorbed, l.resisted)
		}
		if l.resisted*10 < total || l.resisted*10 > total*4 {
			e2eharness.Assertf(t, "resisted field %d is %.0f%% of the %d hit, want the 10%%-40%% resist roll "+
				"(damage %d, absorbed field %d)", l.resisted, 100*float64(l.resisted)/float64(total), total, l.damage, l.absorbed)
		}
	}

	t.Run("resist_only", func(t *testing.T) {
		l := nextTick(t)
		if l.absorbed != 0 {
			e2eharness.Assertf(t, "absorbed field %d with no absorb aura, want 0 (damage %d, resisted field %d)",
				l.absorbed, l.damage, l.resisted)
		}
		resistShare(t, l)
		t.Logf("PASS damage %d, absorbed %d, resisted %d", l.damage, l.absorbed, l.resisted)
	})

	t.Run("resist_and_absorb", func(t *testing.T) {
		bot.ApplyAura(t, spellPowerWordShield)
		l := nextTick(t)
		if l.damage != 0 {
			e2eharness.Preconditionf(t, "Power Word: Shield let %d damage through (absorbed field %d, resisted field %d)",
				l.damage, l.absorbed, l.resisted)
		}
		resistShare(t, l)
		if l.absorbed == 0 || l.absorbed < l.resisted {
			e2eharness.Assertf(t, "absorbed field %d, want the shield's 60%%-90%% of the hit (resisted field %d)",
				l.absorbed, l.resisted)
		}
		t.Logf("PASS damage %d, absorbed %d, resisted %d", l.damage, l.absorbed, l.resisted)
	})

	bot.AssertWorldAlive(t)
}
