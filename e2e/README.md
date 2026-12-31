# AzerothCore live-stack e2e

Protocol-level regression tests for this repository. They import
[`github.com/azerothcore/AzerothGhost/e2e/e2eharness`](https://github.com/azerothcore/AzerothGhost)
and run against a **live** authserver + worldserver + MySQL.

Offline `go test ./...` (without `-tags=e2e`) skips these packages.

Authoring rules for the existing suite live in the harness:

| Doc | Audience |
|-----|----------|
| [LLM_GUIDE.md](https://github.com/azerothcore/AzerothGhost/blob/4d481dd/e2e/LLM_GUIDE.md) | Compact MUST/NEVER + APIs |
| [EXAMPLES.md](https://github.com/azerothcore/AzerothGhost/blob/4d481dd/e2e/EXAMPLES.md) | Full recipes and skeletons |
| `.agents/docs/e2e-policy.md` | Do not add e2e unless asked; suite conventions |

---

## Prerequisites

1. Running AzerothCore **3.3.5a** authserver + worldserver.
2. MySQL with `acore_auth`, `acore_characters`, and `acore_world` (world DB is required for spawn cleanup and many fixtures).
3. Go **1.26+** and network reachability to auth (default `127.0.0.1:3724`).
4. `Warden.Enabled = 0` on the worldserver, until the harness bug below is fixed upstream.
   Symptom: every login fails with `attempted to log in using invalid client OS ()`.
   `WorldSocket::HandleAuthSession` reads `account.os` from the database and, when Warden is
   active, rejects anything that is not `Win` or `OSX`. That column is written by the
   *authserver* from the AUTH_LOGON_CHALLENGE FourCC, and AzerothGhost sends it leading-NUL
   first (`client/auth.go`: `os := [4]byte{0, 'n', 'i', 'W'}`), so AC's `_os = os.data()`
   builds an empty string and stores it. Docker stacks can set `AC_WARDEN_ENABLED=0` on the
   worldserver service.

Accounts are created by the harness (GM level 3, password `test`). Do not reuse real player accounts.

### Local harness (optional)

For co-development against a local AzerothGhost checkout:

```bash
cd e2e
cp go.work.example go.work   # gitignored; edit the replace path
# replace github.com/azerothcore/AzerothGhost => /path/to/AzerothGhost
```

`e2e/go.mod` pins `github.com/azerothcore/AzerothGhost` at `4d481dd` (see `go.sum`).
`go test` / `go mod download` fetch that module.

---

## Environment

Copy and adjust [`e2e/.env.example`](./.env.example). Stock AC and CI use `acore:acore`.

| Variable | Default (harness) | Meaning |
|----------|-------------------|---------|
| `E2E_AUTH_ADDR` | `127.0.0.1:3724` | Auth / realm-list address clients use |
| `E2E_AUTH_DSN` | `acore:acore@tcp(127.0.0.1:3306)/acore_auth` | Auth DB |
| `E2E_CHAR_DSN` | `acore:acore@tcp(127.0.0.1:3306)/acore_characters` | Characters DB |
| `E2E_WORLD_DSN` | `acore:acore@tcp(127.0.0.1:3306)/acore_world` | World DB (spawns, tele names, cleanup) |

Optional filters (`internal/meta`):

| Variable | Effect |
|----------|--------|
| `E2E_TAGS` | Comma list; test must include **all** listed tags (AND) |
| `E2E_SKIP_TAGS` | Skip if test has **any** listed tag |
| `E2E_ISSUE` | Run only tests with matching `TestMeta.Issue` |
| `E2E_RUNTIME` | Run only `short` / `med` / `long` |
| `E2E_ALLOW_SOFT_PASS` | **`1` only for local debug.** SoftPass is fail-closed by default |

Export vars in your shell (or `set -a; source .env; set +a`) before `go test`.

---

## How to run

**Recommended full suite** (pad-safe defaults: serial tests **and** packages):

```bash
cd e2e
# export E2E_* from .env.example first
go test -tags=e2e ./... -count=1 -v -timeout 120m -parallel 1 -p 1
# or:
make e2e-full
```

`-parallel 1` keeps in-package tests serial (`meta.Begin` is serial by default). `-p 1` runs one package at a time so IsolationPads never hash-share. Raising either without a unique preferred pad per concurrent package causes thrash.

### Make targets

```bash
make e2e-smoke                          # smoke/ + suites tagged smoke
make e2e-category C=quests              # one category tree
make e2e-sub C=spells/aura              # one leaf suite
make e2e-issue N=26549                  # TestAC_26549_* anywhere
make e2e-tags TAGS_FILTER=smoke,short
make e2e-full                           # ./... long timeout
make e2e-list                           # list tests
```

Override parallel / timeout:

```bash
make e2e-full PARALLEL=1 P=1 TIMEOUT=120m
# P = go test -p (packages). Keep 1 unless every concurrent suite has a unique preferred pad.
```

### Single test / package

```bash
go test -tags=e2e ./suites/combat/pets -count=1 -v -timeout 30m -parallel 1
go test -tags=e2e ./suites/... -run TestPets_SummonWaitDismiss -count=1 -v -timeout 15m
```

---

## Layout

| Path | Role |
|------|------|
| `smoke/` | Fast login / tele / relog guards |
| `suites/<category>/…` | Hierarchical scenarios (directory = category) |
| `suites/<category>/` | Suites by domain; issue guards named `TestAC_<n>_…` live beside related tests |
| `local/` | **Scratch/debug only** — gitignored (except `local/README.md`); never commit throwaways |
| `internal/meta` | `TestMeta` + env tag filters + `Begin` (Parallel policy) |
| `internal/fixtures` | Re-exports pads / `PackagePad` for suites that prefer fixtures |

Every live test uses `//go:build e2e` and should call `meta.Begin(t, meta.TestMeta{…})` before expensive setup.

### Scratch (`local/`)

`e2e/local/` is gitignored except `local/README.md`. Do not add tests there unless asked. If something is already there:

```bash
make e2e-local
# or:
go test -tags=e2e ./local/... -count=1 -v -timeout 30m -parallel 1
```

### Inventory

| Category | Oracle | Pri | Coverage | Issue |
|----------|--------|-----|----------|-------|
| smoke | login / pad tele / relog / world alive | P0 | covered (`TestSmoke_*`) | — |
| combat/charm | apply/cancel aura | P1 | covered; Yogg MC logout `blocked-harness` (no Yogg-Saron MC drive) | #25506 |
| combat/charm | a priest Blinded while channeling Mind Control loses the possess and gets UNIT_FLAG_CONFUSED, which the client needs to allow the PvP trinket | P1 | covered (`TestAC_23388_BlindOnMindControlFlagsConfused`) | #23388 |
| combat/death | die → ghost → release → reclaim; a player raised by a Death Knight's Raise Ally who releases spirit loses the Raise Ally aura and the ghoul despawns | P1 | covered (`TestAC_2605_RaiseAllyReleaseSpiritRemovesGhoul`) | #2605 |
| combat/pets | summon / GUID / attack / dismiss | P1 | covered; dungeon Raise Dead `blocked-harness` (ready-check / instance summon) | #27081 |
| combat/pets | Army of the Dead ghouls sent at a target 15 yards away cast both Leap and Claw on it, each read from a ghoul's SMSG_SPELL_GO | P1 | covered (`TestAC_25690_ArmyGhoulsCastClawAndLeap`) | #25690 |
| combat/pets | the ghoul from an untalented Raise Dead takes 70% of its owner's strength at summon: a ghoul raised with Horn of Winter on the death knight has 70% of the buff's strength more than one raised without it, read from UNIT_FIELD_STAT0 | P1 | covered (`TestAC_28907_TempGhoulInheritsStrength`) | #28907 [chromiecraft#10459](https://github.com/chromiecraft/chromiecraft/issues/10459) |
| combat/pets | a hunter pet dismissed at full health with a saved max-health aura (Commanding Shout) comes back from Call Pet with at least the health it had once the aura is restored | P1 | covered (`TestAC_25733_CalledPetKeepsHealthAfterDismiss`) | #25733 |
| combat/pets | a level 10 Voidwalker (paladin class) hurt out of combat heals per 2s tick by the paladin gtOCTRegenHP/gtRegenHPPerSpt ratios applied to its spirit, read from UNIT_FIELD_STAT4 | P1 | covered (`TestAC_25038_VoidwalkerRegenUsesClassSpiritRatio`) | #25038 [chromiecraft#5769](https://github.com/chromiecraft/chromiecraft/issues/5769) |
| combat/pets | a rogue bleeding a Soul Linked warlock leaves PvP combat and restealths while the ticks transfer to a passive Succubus; a Defensive Succubus attacks the rogue on a transferred tick and keeps it in combat | P1 | covered (`TestAC_28396_SoulLinkBleedLetsRogueRestealth`, `TestAC_28396_SoulLinkBleedDefensivePet`) | #28396 |
| combat/threat | engage / taunt switch / kill clears combat; a tank's Thunder Clap turns a mob another player pulled at once, not on the next 1s threat tick; in a dungeon, a rogue's Vanish within 1.5 yards of the mob, where it still detects the rogue, turns it to the next player at once, not on the next tick; a warlock that keeps casting Curse of Agony on a training dummy, or channels a full Drain Soul on it, stays in combat, and leaves it about 5s after the channel ends; so does a hunter whose crab channels Pin on the dummy | P1 | covered (`TestAC_28289_*`, `TestThreat_VanishInDungeonDropsAggroWithoutTick`, `TestAC_19492_*`) | #28289 #28301 #19492 |
| instances/trial_of_the_crusader | spike retains protected target on arrival; full immunity releases target; reacquire without speed reset | P1 | covered (`TestAC_14076_PursuingSpikesImmunity`); [fixture and scenarios](suites/instances/trial_of_the_crusader/spikes.md) | #14076 |
| instances/trial_of_the_crusader | the spike idles 1.6s after spawning; a pursuit, first or restarted after breaking on a Permafrost sphere, casts the Pursuing Spikes target search (67470) on every eligible player, then holds the spike still with no target until it marks a player 1.6s later, emoting at that player; a target lost mid-pursuit is re-marked at once without 67470 | P2 | covered (`TestToC_PursuingSpikesTargetSearch`) | |
| instances/trial_of_the_crusader | the whole gossip gate of the Trial of the Grand Crusader, six cases: on 10 player and 25 player heroic, a character with no Call of the Crusade is offered only the refusal line, while one with either the 10 player or the 25 player Call of the Crusade is offered the "completed" line, whatever the instance size, and pulling that chain ("We are prepared", then "bring forth the first challenge") starts the encounter (Gormok is summoned). Gossip and raid difficulty are driven with raw packets, since the harness has no helper for either | P1 | covered (`TestAC_28443_ToGCStartUnlockedByEitherCallOfTheCrusade`) | #28443 |
| combat/vehicles | spellclick steed enter/exit; leaving a Pilgrim's Bounty chair that stands under the ground (as many chairs do, keeping their table's Z beside it) puts the player on the floor, read from the server's own `.gps` position and floor height. A standalone chair is used: chairs seated on a table are created mid-boarding and never get a position in the harness object cache; the Traveler's Tundra Mammoth keeps both of its vendors seated across an instance-portal map change, read from each vendor's entry reappearing in the destination map's object cache (wiped on transfer, so an old-map GUID cannot stand in for a re-seated one) plus the ride aura on the mounted player, which is the vehicle base | P2 | covered (`TestVehicles_EnterExitStormwindSteed`, `TestVehicles_MultiBotColocated`, `TestVehicles_RelogAfterTeleBaseline`, `TestVehicles_HardDisconnectWorldAlive`, `TestVehicles_ChairExitUnderFloorLandsOnFloor`, `TestAC_3778_MammothMerchantsSurviveMapChange`) | #3778 |
| spells/aura | apply/query; CC broken by damage; mount persist; paladin same-aura per-caster + Aura Mastery; Beacon applies its target's Improved Devotion Aura healing bonus exactly once for Holy Light, Flash of Light, Holy Shock and Lay on Hands; Glyph of Shadowfiend restores mana once when the Shadowfiend is killed, not on hits it takes or when it expires; eating from a Bountiful Feast grants Well Fed once Refreshment ticks at 10s, and it stays; Flare of the Heavens, Sundial of the Exiled and Pendulum of Telluric Currents proc from a Corruption application stripped before its first tick, and not from Fel Armor; Glyph of Backstab adds a Rupture tick per Backstab hit up to 3 (6s), and a refreshed Rupture takes 3 more; Kill Command leaves a hunter's Misdirection up and a damaging spell hit on an enemy consumes it; Magic Absorption's per-level resistances read the new level right after a level up, without a relog; Black Magic procs from triggered harmful spells, Death Coil's damage and Flametongue Attack from an imbued weapon's auto-attacks; one triggered Blizzard tick takes one Fingers of Frost charge, and the channel start none; Beast Lore lands on a level 1 beast though the spell is level 24; a Victory Rush that lands the killing blow on a non-grey mob grants Victorious again; a death knight's Rune Strike, queued after a dodge or parry, procs Necrosis on every hit and Blood-Caked Blade; Glyph of Hurricane slows Hurricane's targets to 80% run speed and leaves its tick damage as it is without the glyph; a shaman's totems each carry only their own party/raid area aura, none from another totem or a grouped paladin's Devotion Aura, and Stoneclaw Totem still shields the other totems; Sap leaves a rogue's Tricks of the Trade up, and Sinister Strike then consumes it, starting the 59628 timer on the rogue and buffing the party member; one Sunder Armor cast with Glyph of Sunder Armor adds one stack to its target and one to a second dummy beside it; Illustration of the Dragon Soul gains no stack from vendor alcohol, one from Gift of the Wild on two players, and one from casting Healing Stream Totem with none from its pulses | P1 | covered (`TestAC_26130_*`, `TestAC_25765_*`, `TestAC_27756_*`, `TestAura_GlyphOfShadowfiendOnlyOnDeath`, `TestAura_BountifulFeastGrantsWellFed`, `TestAC_27820_*`, `TestSpells_GlyphOfBackstabExtendsRuptureTicks`, `TestAC_27142_*`, `TestSpells_MagicAbsorptionScalesOnLevelUp`, `TestAC_25969_BlackMagicProcsFromTriggeredSpells`, `TestAura_FingersOfFrostTriggeredTickTakesOneCharge`, `TestAC_5788_*`, `TestAC_5156_VictoryRushKillGrantsVictorious`, `TestAC_28700_RuneStrikeProcsNecrosisAndBloodCakedBlade`, `TestAC_26877_GlyphOfHurricaneKeepsTickDamage`, `TestAC_14552_TotemsSkipOtherAreaAuras`, `TestAC_26432_SapKeepsTricksOfTheTrade`, `TestAC_25766_GlyphOfSunderArmorOneStackPerTarget`, `TestAC_29462_DragonSoulStacksPerCast`) | #5156 #26130 #25765 #27756 #28299 #27820 #28332 #27142 #28608 #25969 #5788 #28700 #26877 #14552 #26432 #25766 #29462 [chromiecraft#10416](https://github.com/chromiecraft/chromiecraft/issues/10416) [chromiecraft#10103](https://github.com/chromiecraft/chromiecraft/issues/10103) [chromiecraft#10423](https://github.com/chromiecraft/chromiecraft/issues/10423) |
| spells/cast | Charge on dummy; fail path; stance; Raise Dead + ghoul; Seduction blocks Pain Suppression as stunned, unless the priest has its glyph; a Death Knight rune spell sends SMSG_RESYNC_RUNES before its SPELL_GO, matching it: the spent rune at the SPELL_GO's own value, ready runes at 255, a recharging rune at the share of its cooldown that has passed; Prayer of Healing cast on a party member heals another member that member can see but the priest cannot, who also gets the Glyph of Prayer of Healing HoT, read from the hit list of its SMSG_SPELL_GO; a prowling druid next to an unaware hostile mob who cancels Cat Form and casts Flight Form right after lands in Flight Form, and the mob aggroes only afterwards; a druid powershifting into Cat Form every 1.5s (cancel plus recast, timed from its own sends like the client) never gets a recast refused, read from each SMSG_SPELL_GO over 120 shifts | P1 | covered (`TestAC_27061_*`, `TestAC_21975_GlyphedPainSuppressionWhileSeduced`, `TestAC_22469_RuneResyncBeforeSpellGo`, `TestAC_21976_PrayerOfHealingPartyIgnoresLoS`, `TestAC_20340_ProwlToFlightFormNearEnemies`, `TestAC_27695_PowershiftNeverDropsForm`) | #27061 #21975 #22469 #21976 #20340 #27695 |
| spells/cooldown | a spell cooldown is saved with its end time and still blocks the spell after a relog (Heroism); a category cooldown blocks only the same spell family, so Earth Shock holds Frost Shock but not Fire Blast, Fire Blast's own category 19 cooldown leaves the shaman block in place, and Frost Shock is free once the 6s category recovery ends; Raise Dead stays blocked while its ghoul is up, and the ghoul's death sends Raise Dead's own cooldown event, for the guardian ghoul and for a Master of Ghouls pet ghoul resummoned after a mount, whose death also frees Raise Dead after the 30s the talents leave; every Rime proc sends a Howling Blast cooldown clear after Freezing Fog's cost modifier, with Howling Blast ready or on cooldown, so the client redraws a sweep the free cast no longer needs | P1 | covered (`TestCooldown_SurvivesRelog`, `TestCooldown_CategoryBlocksOwnSpellFamilyOnly`, `TestAC_25337_RaiseDeadCooldownStartsWhenGhoulDies`, `TestAC_25337_RaiseDeadCooldownAfterGhoulResummon`, `TestCooldown_RimeClearsHowlingBlastAfterFreezingFog`); cooldowns sent on hold after long uptime `manual-only` (needs 34.7 days of uptime) | #28429 #25337 #28347 |
| spells/effects | Charge / grounding totem / Sweeping Strikes Execute; forced cast summons at the forced caster, not at the unit that forced it; a tripped Gordunni Trap rolls out both dirt mounds; every hunter trap (Freezing, Frost, Immolation, Explosive, Snake) affects its victim on terrain, on a WMO floor and at spread-out spots of Deadmines, Utgarde Keep and Utgarde Pinnacle; a tripped Frost Trap roots its victim through Entrapment whether the hunter stands on the trap or away from it; each battleground buff (Speed, Restoration, Berserking) walked into puts its aura on the player, visible, in Stealth or after Vanish, on terrain and on a floor that blocks line of sight from the buff's own position, and Restoration heals a tenth of the player's health; Rake's initial bleed hit on a boss-armored dummy is not reduced by armor; Chain Lightning redirected into Grounding Totem hits only the totem, read from the hit and miss lists of its SMSG_SPELL_GO, and chains again once the totem is gone; a Threat of Thassarian off-hand Frost Strike, Frost school, averages half the main-hand one with the same weapon in both hands, and 62.5% with Nerves of Cold Steel; a Spellsteal that only takes a charge of a single-target aura (the mage already holds another shaman's longer Earth Shield) leaves it tracked, so its caster's next Earth Shield moves it off the victim | P1 | covered (`TestAC_26997_*`, `TestEffects_ForceCastDestination`, `TestEffects_GordunniTrapRollsBothMounds`, `TestTrap_EveryTrapAffectsItsVictimOnAnyFloor`, `TestBattlegroundBuff_AppliesToPlayerOnAnyFloor`, `TestAC_17825_*`, `TestAC_26529_RakeInitialHitIgnoresArmor`, `TestAC_21627_GroundingTotemConsumesChainLightning`, `TestAC_22565_OffHandFrostStrikeTakesPenalty`, `TestAC_28038_SpellstealWithoutCopyKeepsSingleTarget`); dummy-summon `blocked-harness` (engineering dummy lifetime) | #26774 #26997 #27621 #17825 #26529 #21627 #22565 #28038 |
| spells/effects | Snake Trap snakes summoned next to an enemy the hunter never fought attack it through Random Aggro (34701); snakes with nothing to attack stay within 10 yards of their summon point while the hunter stands 25 yards away, instead of following the hunter | P1 | covered (`TestAC_25268_SnakesAttackNearbyEnemy`, `TestAC_16365_IdleSnakesStayAtTrap`) | #25268 #16365 |
| spells/effects | Glyphed Explosive Trap burn ticks roll ranged crit, not spell crit: with 110% spell crit and no ranged crit they seldom crit, and with ranged crit capped every tick crits for 1.5x a normal tick, read from SMSG_PERIODICAURALOG | P1 | covered (`TestAC_26553_ExplosiveTrapTicksUseRangedCrit`) | #26553 |
| spells/gameobject_casters | a trap without an owner still lands the parts of its spell that used to need a unit caster: the Repair-o-matic Station refills a Salvaged Chopper's energy, gathering Mana Thistle restores the herbalist's mana, and a Land Mine summons its Land Mine Bunny | P1 | covered (`TestGameObjectCaster_*`) | #26152 |
| spells/gameobject_casters | a Soulwell casts the healthstone spell itself: a group member gets a Fel Healthstone with the warlock 25 yards away, while invisible, and during Arena Preparation, and the caster in SMSG_SPELL_GO is the Soulwell | P1 | covered (`TestAC_29328_SoulwellCastsHealthstone`) | #29328 |
| social/group | form / leave / leader / loot method / disband; a member out of range (another map) sends each aura with its own flags in SMSG_PARTY_MEMBER_STATS, so a debuff stays a debuff (UnitDebuff, party frame icon) and a buff stays cancelable; party members see a stealthed rogue 25 yards behind them, but once one of them duels the rogue that opponent loses sight of it while the other member keeps it, the opponent sees it again as soon as the duel ends, and both lose it as soon as the rogue leaves the party, nobody moving in either case (read from each observer's object cache; the duel is driven with raw CMSG_DUEL_ACCEPTED / CMSG_DUEL_CANCELLED, since the harness has no duel helper). Needs `Visibility.GroupMode` 0 or 1 (the default) | P2 | covered (`TestGroup_OutOfRangeMemberAuraFlags`, `TestAC_27701_DuelOpponentLosesGroupStealthSight`) | #27701 |
| social/loot | need/greed / master loot; below-half kill; a roll that ends on the timer names the roll in its terminating packet, and the member who never voted gets one PASS | P1 | covered (`TestAC_26862_*`, `TestAC_27299_*`); chest mid-roll `blocked-harness` (GO 194821 UseGameObject); pass-on-loot delete `blocked-harness` (item-survive after ALL_PASSED) | #26894 #26862 #27299 #22000 |
| social/trade | item+gold accept; cancel; walk-OOR TARGET_TO_FAR; after 8 changes to a trade (items placed and removed, gold set), the update about the player's own side that carries an enchant cast on the other player's "will not be traded" item counts those changes in its update sequence (9), which the client needs to apply it | P1 | covered (`TestTrade_OwnSideUpdateSequenceCountsChanges`) | #25723 |
| social/calendar | the pending invite count that lights up the calendar button at login (`SMSG_CALENDAR_SEND_NUM_PENDING`) counts an unanswered invite to an upcoming event, and stops counting it while the event is locked or in the past, and once it is answered Tentative (checked after a relog). Calendar packets are sent raw, since the harness has no calendar helpers | P3 | covered (`TestAC_29383_PendingCountOnlyOpenInvites`) | #29383 |
| quests/lifecycle | STAY_ALIVE fail on death; status after save/relog; questgiver accept gating; with Don't Kill the Fat One turned in and Success! not taken, Unkor the Ruthless submits again and offers Success!; while The Kessel Run runs, Dendrite Starblaze shows no marker for the timed Trial of the Lake, and shows it again once Kessel Run is abandoned, read from SMSG_QUESTGIVER_STATUS through a raw packet hook | P1 | covered (`TestAC_26549_*`, `TestAC_27417_*`, `TestAC_26277_*`, `TestAC_14637_TimedQuestHidesOtherTimedMarker`) | #26549 #27417 #26277 #14637 |
| quests/lifecycle | the quest info and the reward window carry the quest's reputation mask (`quest_template.RewardFactionFlags`), which tells the client whose allies not to add to the reputation rewards that addons read: set for A Donation of Wool and Bounty on Murlocs, empty for The Killing Fields. Both are read through a raw packet hook | P3 | covered (`TestAC_29381_QuestReputationMask`) | #29381 |
| quests/escort | find spawned unit; follow-NPC despawns on logout | P2 | covered (`TestAC_24450_*`) | #24450 |
| quests/frostmourne | scrying-orb vision runs; Muradin leaves the cavern and despawns; quest 12478 COMPLETE | P2 | covered (`TestAC_25760_*`); dialogue order and duplicate line `blocked-harness` (no monster-say capture) | #25760 |
| quests/objectives | a mob that drops a quest item advertises it, so the client shows the objective on hover (`creature_questitem` -> `SMSG_CREATURE_QUERY_RESPONSE.questItems`) | P2 | covered (`TestAC_27553_*`), decoding the response through a raw packet hook since the harness has no dispatch case for it | #27553 |
| quests/objectives | Sturdy Rope used on a Bloodfen Raptor or Bloodfen Screecher under 20% health captures it: the raptor despawns and Raptors Captured goes up by exactly one, about 0.5s after the rope lands (when Complete Raptor Capture fires, not on the rope's hit), read from SMSG_QUESTUPDATE_ADD_KILL and saved across a relog. The rope is used through a raw CMSG_USE_ITEM, since the harness has no item-use helper | P1 | covered (`TestAC_28899_RaptorCaptorCreditOnCapture`) | #28899 [chromiecraft#10458](https://github.com/chromiecraft/chromiecraft/issues/10458) |
| quests/texts | Toalu'u's Spiritual Incense sends the spirit on its flight, and each of the six Spiritual Insight whispers comes from Toalu'u the Mystic's own creature (entry 26595) under his name, with its broadcast text, read from a raw SMSG_MESSAGECHAT. The incense is used through a raw CMSG_USE_ITEM | P3 | covered (`TestAC_27876_SpiritualInsightWhispersFromToaluu`); localized text `blocked-harness` (the logon challenge always sends enUS, and the core has no player-facing way to change a session's locale) | #27876 |
| quests/summons | using the Serpent Statue on Ranazjar Isle summons Lord Kragaru, the only source of the Book of the Ancients (quest 6027). Beam and summon are asserted separately so a failure names which script broke, and the activation is repeated because the regression it guards was probabilistic, not absolute | P2 | covered (`TestQuest6027_*`) | — |
| items/equip | visible-item slot after EquipEntry; additem; survives relog; a warrior with Titan's Grip and an empty main hand drags a two-handed axe from the backpack into the off-hand, and it is still there after a relog instead of being mailed | P2 | covered (`TestEquip_*`, `TestAC_24479_TitansGripOffHandWithEmptyMainHand`) | #24479 |
| items/recovery | destroying, selling and disenchanting record `recovery_item` rows: a destroyed item comes back from `.item restore` with its random suffix, enchant, gem, socket bonus and soulbound flag; a sale stores the copper received; buyback deletes only the row of the item bought back, and a restore of an item still in buyback is refused until relog; a partial destroy or sale records only that count; a disenchant records exactly the looted materials, none when the window is released. Needs `ItemDelete.Method`, `ItemDelete.Vendor` and `ItemDelete.Disenchant` = 1 (CI sets them) | P2 | covered (`TestRecovery_*`); KeepDays cleanup and item guid reuse `manual-only` (need a worldserver restart) | — |
| items/obtain | a conjured item deleted on login after more than 15 minutes offline takes its on obtain aura with it (Water Bucket, Has Water Bucket), while a non-conjured item held through the same login keeps its own (Haunted Memento) | P1 | covered (`TestAC_28469_*`) | #28469 |
| items/refund | an item bought for an extended cost loses its `item_refund_instance` row when it is destroyed, and a permanently deleted character leaves no refund rows behind. Needs `CharDelete.Method` = 0 (the default) | P2 | covered (`TestRefund_DestroyDeletesRefundRow`, `TestRefund_CharacterDeleteDeletesRefundRows`) | — |
| protocol/session | pos; item/quest load; money save/relog | P1 | covered; GM vis persist `blocked-harness` (extra_flags after relog) | #25793 |
| protocol/movement | a client-reported fall start 70 yards up that lands 300 ms later deals no fall damage, while a 40 yard drop with a matching fall time still deals the full formula damage | P1 | covered (`TestFallDamage_CappedByFallTime`) | [chromiecraft#8033](https://github.com/chromiecraft/chromiecraft/issues/8033) |
| protocol/teleport | cross-map; named; GoCreatureID | P1 | covered | — |
| pvp/isle_of_conquest | Initial objective/gate icons clear stale states while preserving the current match | P3 | blocked-harness: no battleground queue/entry API (`CMSG_BATTLEMASTER_JOIN`, `CMSG_BATTLEFIELD_PORT`); packet-builder unit tests in `BattlegroundICWorldStatesTest` | #24438 |
| guild/charter_bank | charter buy+turn-in | P2 | covered | — |
| instances/bind_reset | party tele; ritual summon; a ritual summon pending into the Stockade while everyone leaves and the leader resets it does not send its target into the fresh copy on accept: a party member gets SMSG_SUMMON_CANCEL at the reset, and a target who left the party first gets SMSG_TRANSFER_ABORTED (instance not found) on accepting; a player who relogs during the instance kick timer is still in the instance with the timer restarted at 60 seconds, alone or with the old party inside | P2 | covered (`TestBind_RitualSummonAccept`, `TestAC_10708_ResetCancelsPendingSummon`, `TestAC_19515_RelogKeepsKickTimer`) | #10708, #19515 |
| instances/classic/stratholme | Timmy remains hidden while a relevant Square Scarlet lives, then emerges after the area is clear | P2 | covered (`TestAC_26363_TimmyEmergesAfterSquareCleared`) | #26363 |
| instances/classic/dire_maul | J'eevee's Jar starts the Warlock Dreadsteed ritual: J'eevee stays at the summoning circle and lights the Bell of Dethmoora, Wheel of the Black March and Doomsday Candle (GO_FLAG_IN_USE), the circle opens and the first demon wave comes; the Xorothian Glyphs are refused with SPELL_FAILED_NOT_READY until the ritual completes. Both items are used through a raw CMSG_USE_ITEM, since the harness has no item-use helper, and the jar's success is read from a raw SMSG_SPELL_GO, since the harness's cast-result hook drops item casts that land ([AzerothGhost#7](https://github.com/azerothcore/AzerothGhost/pull/7)) | P2 | covered (`TestAC_9880_DreadsteedRitualStarts`); the full nine waves and the Dreadsteed summon `manual-only` (seven minutes of waves); relighting with the Black Lodestone `blocked-harness` (CMSG_CAST_SPELL carries no TARGET_FLAG_GAMEOBJECT) | #9880 |
| instances/classic/onyxias_lair | Onyxia's phase 2 whelps follow a retail sniff: 19 at liftoff (ten rookery points, a liftoff-only point, and the eight back-row eggs each new whelp hatches, 2s later), then each point respawns 30-60s after its own whelp dies and the eggs hatch again, 18 in wave two; no whelp casts Teleport Self at a bot it can walk to; at 40% she lands straight down in about 10s, first Bellowing Roar 2s after touchdown, and each landing Roar sets off the Lava Fissures near her, each fissure casting Eruption itself, and only a fissure above the lair floor passing it on to its neighbours in the same tick, so a Roar erupts a cluster around her and never the whole floor, with a crack animation per hit, never before a Roar lands and never twice inside a fissure's 10s cooldown | P2 | covered (`TestOnyxia_WhelpCadence`, `TestOnyxia_EruptionFollowsBellowingRoar`) | — |
| instances/ulduar | named tele; Freya wave interval; a Laughing Skull's Lunatic Gaze stops at the brain room's geometry instead of draining sanity through it; a wave of Elder Brightleaf's Unstable Sun Beams stays capped however many players stand in range; Algalon holds still for 3s once his Big Bang cast lands instead of resuming melee and Quantum Strike on the next tick; a Writhing Lasher stays up past 62947's own 10s summon duration, because the despawn type its AI sets in `IsSummonedBy` is no longer overwritten on the way out of the summon call; a wipe to Thorim's melee with a death-persistent damage shield on the last victim spawns no Cache of Storms while his hard-reset despawn runs, and a lethal hit on the respawned Thorim still yields, runs the outro to his teleport-out without an evade and leaves the saved encounter DONE; an Ancient Water Spirit whose Tidal Wave is kicked casts no damage-and-knockback follow-up; one Elder left alive spawns the one-Elder Freya's Gift, which is the chest whose emblem count the fix corrects; Ignis dying kills every Iron Construct including the dormant ones, and his Kill All Constructs instakill spares the player and every other creature in range; after a wipe exactly one Algalon comes back through his hard-reset respawn, arriving from the sky flagged immune before he lands, even when a player re-enters the raid inside the 20s respawn window, and it stays one past the 30s reload fallback; a Kick that lands on Flame Leviathan stops his Flame Vents channel; picking a destination at the Ulduar Teleporters players reported (Prison of Yogg-Saron, Shattered Walkway, Antechamber) teleports the player, though the teleporter casts the spell itself; while a player circles Mimiron's rooted Leviathan MK II through a phase 4 Laser Barrage, the MK II facing the client was last sent plus every seat-relative facing VX-001 gets still points the drawn beam at the Mimiron DB Target, so the MK II never turns on the server alone; a Salvaged Demolisher passenger who loads into the catapult while a Grab Crate missile is still in the air keeps the mechanic seat, and the Liquid Pyrite boards that seat instead of the Demolisher | P2 | covered (`TestAC_27095_*`, `TestAC_27602_*`, `TestAC_27539_*`, `TestAC_27455_*`, `TestUlduar_BrightleafSunBeamsCappedPerWave`, `TestUlduar_FreyaWardLasherOutlivesSummonDuration`, `TestUlduar_ThorimEvadeDespawnDoesNotYield`, `TestUlduar_FreyaGiftMatchesElderCount`, `TestAC_27736_IgnisKillsAllConstructs`, `TestUlduar_AlgalonWipeRespawnsOnce`, `TestUlduar_FlameVentsInterruptedByKick`, `TestUlduar_TeleporterGossipTeleportsPlayer`, `TestUlduar_MimironPhase4BarrageBeamFollowsDBTarget`, `TestAC_28023_LateCrateGrabKeepsMechanicSeat`); Kologarn Charge `blocked-harness` (bridge Z after Charge); Freya's Gift emblem counts `blocked-harness` (a chest's loot opens only through SPELL_EFFECT_OPEN_LOCK, and CMSG_CAST_SPELL carries no TARGET_FLAG_GAMEOBJECT); Ignis constructs on 25-man `blocked-harness` (no way to set a bot's raid difficulty: CMSG_SET_RAID_DIFFICULTY is unexported and a `characters`.`instance_mode_mask` write is overwritten by the save on Relog's logout) | #26266 #27095 #27455 #27539 #27602 #27736 #28023 |
| instances/tbc/karazhan | Moroes stays hidden after Vanish when a wand bolt launched before it lands on him: he leaves a mage's object cache and does not come back before his Garrote teleport, 5s later; Shade of Aran's drink phase starts below 20% mana with a Mass Polymorph that a hit during its cast doesn't stop, drinks and Pyroblasts 12s in at full mana, and when a hit or a damage-free hostile spell (which stands him up) ends the drink early he drinks a Mana Potion and Pyroblasts within 3s, again at full mana, read from his SMSG_SPELL_START / SMSG_SPELL_GO and UNIT_FIELD_POWER1 | P1 | covered (`TestAC_28835_MoroesVanishSurvivesInFlightProjectile`, `TestKarazhan_AranDrinkPhase`) | #28835 [PR 29076](https://github.com/azerothcore/azerothcore-wotlk/pull/29076) [chromiecraft#4892](https://github.com/chromiecraft/chromiecraft/issues/4892) |
| instances/northrend/trial_of_the_crusader | the Snobold Vassals riding Gormok outlive him, each engages the raid within seconds of his death, and they despawn once the raid wipes | P2 | covered (`TestToC_GormokSnoboldsFightAfterDeath`) | #27942 |
| instances/northrend/trial_of_the_crusader | a Snobold thrown at a player who can't carry it casts Jump to Hand, is released when its 2.5s aura expires, lands 23 yards ahead of Gormok, then walks back and heals to full on a free seat | P2 | covered (`TestToC_GormokSnoboldMissedThrowReturns`) | |
| instances/northrend/trial_of_the_crusader | the Val'kyr twins share one health pool: each carries her sister's Twin Empathy from spawn, the pull and a hit on either twin take the same health off both, and Twin's Pact heals both by the same amount | P2 | covered (`TestToC_TwinValkyrShareHealth`) | |
| instances/northrend/trial_of_the_crusader | a Concentrated Light or Darkness that a Bullet Stalker summons onto a player casts Unleashed Light or Dark on that player within seconds, hits neither twin standing in reach, and dies to its own Quiet Suicide | P2 | covered (`TestToC_TwinValkyrOrbsExplodeOnPlayers`) | |
| instances/northrend/trial_of_the_crusader | the Twin Val'kyr control spells: both twins cast Hittin' Ya (66073) after spawning; on the pull Fjola casts Uber Spell Controller and Aura State Raid Encounter (aura state 22 in UNIT_FIELD_AURASTATE) and Eydis Aura State Vulnerable (aura state 19); every vortex or Twin's Pact starts on a 45s controller tick, and the twin not casting a vortex casts Creature Special 2 Dummy Cooldown (66061) as it starts, never on a pact | P2 | covered (`TestToC_TwinValkyrControlSpells`); the Touch of Light/Darkness lock 66061 applies `gap` (server-side cooldown, heroic only); the 66072 melee mark `gap` (temp twins stay passive and never melee) | #28539 |
| instances/northrend/trial_of_the_crusader | a submerged Anub'arak casts Summon Scarab once, on all four Nerubian Burrows; scarabs come out of more than one burrow and stop when its 50s aura expires, before he emerges; every scarab and burrower despawns on a wipe | P2 | covered (`TestToC_AnubarakScarabsFromAllBurrows`) | |
| instances/northrend/trial_of_the_crusader | a mage's Spellsteal on Lord Jaraxxus goes through the core steal effect: each landed cast sends a steal log naming Nether Power, takes exactly one stack (5 -> 4 -> 3 on 10 player) and adds one to the mage's stolen copy (1 -> 2), whose duration and max duration are both set to what Jaraxxus had left | P2 | covered (`TestToC_JaraxxusNetherPowerSpellsteal`) | #28653 |
| instances/northrend/trial_of_the_crusader | a Nerubian Burrower stays up above 80% health, starts Submerge within one health check of dropping below it, goes unselectable and back to full health under Submerge Burrower, and emerges 31s later with the flag and aura gone | P2 | covered (`TestToC_AnubarakBurrowerSubmerge`) | |
| instances/northrend/trial_of_the_crusader | the Faction Champions Death Knight's Death Grip pulls only on a hit: a hit target jumps to a point in front of him, a Divine Shielded target is not pulled and nobody jumps, and a grip reflected by Spell Reflection makes the Death Knight jump to the reflecting player instead, each jump read from its parabolic monster-move spline since the triggered grip spells send no SMSG_SPELL_GO | P2 | covered (`TestToC_ChampionDeathGripPullsOnlyOnHit`) | |
| professions/trainers | every Engineering trainer group offers a visitor exactly the twelve TBC master-tier recipes its class can learn — and none of the others, so a broken class filter fails too. Eleven are class-restricted goggles: four classes cover all twelve across the eight groups, two characters per class cover the Horde/Alliance and Aldor/Scryer interaction splits, and the remaining five classes pin the armour-type sharing at Technician Mihila. Why a hidden recipe is hidden is pinned too: either the class cannot wear the goggle at all — the refusal read from SMSG_INVENTORY_CHANGE_FAILURE, which must be EQUIP_ERR_NO_REQUIRED_PROFICIENCY — or the goggle is another class's within the same armour type, which is why armour proficiency would be the wrong filter to gate on | P2 | covered (`TestAC_27146_*`) | #27146 |
| world/dalaran | Dalaran's faction guards eject a hostile player from the Silver Enclave and Sunreaver's Sanctuary, and from nowhere else — public mailboxes, the street, the sewers and the neutral inn are left alone. Both directions are asserted: only checking public ground would pass a build where the guards never fire. One case parks a pet inside a quarter with its owner outside, since every other case is a lone player and would not notice the guard reading the owner's position instead of the trespasser's | P2 | covered (`TestAC_4467_*`) | #4467 |
| world/netherstorm | Phase Hunter casts Mana Burn inside its first-cast window, and with a warrior and a mage on its threat list it targets the mage only | P2 | covered (`TestAC_18785_*`) | #18785 |
| world/shadowmoon_valley | a Black Blood of Draenor brought to 25% health runs to an idle, full-health Black Blood 15 yards away and despawns there, and the idle one becomes a Draenor Blood Terror at full health, read from the object cache (the hurt one's destroy and the partner's entry and health) | P2 | covered (`TestShadowmoon_BlackBloodsFuseIntoTerror`) | [chromiecraft#10460](https://github.com/chromiecraft/chromiecraft/issues/10460) |
| world/spawns | a spawn point that lists several entries holds one object of its list, some points hold an entry other than their spawn's own id, and a forced respawn brings it back on the same point as a listed entry that changes over a few respawns (Rocket Car Rubble looted through the Opening spell, Injured Warsong killed). Spawn lists are read from the world DB; needs the spawn entry SQL applied | P2 | covered (`TestSpawnEntry_GameObjectRollsItsEntry`, `TestSpawnEntry_CreatureRollsItsEntry`); spawn group entry limits (`spawn_group_entry`, the Zul'Gurub entrance snake pack) `manual-only` | [PR 28488](https://github.com/azerothcore/azerothcore-wotlk/pull/28488) |
| world/gameevents | Call to Arms banners at the Dalaran portals belong to the side they stand on, and the already-correct Warsong set is unchanged. **Wants an exclusive realm**: starting a holiday re-anchors its schedule in the running worldserver until restart; holidays already running are left alone | P2 | covered (`TestAC_24380_*`); Shattrath's 23 positions `gap` | #24380 |

---

### Chest regression checks (PR #27381)

`world/chests` covers Cat Figurine reopening, Ice Chest party rolls and reward attribution,
and both Shallow Grave variants: inert graves summon nothing; trapped graves do not summon
again on reopening. Grave checks include full bags, another looter, consuming all loot,
and replaying an opening request after despawn. Live execution is still pending.

```bash
go test -tags=e2e ./suites/world/chests -count=2 -v -p 1 -parallel 1 -timeout 20m
```

Use a disposable realm with the pending migrations applied. Tests create temporary fixtures
through cleanup-enabled spawn helpers, not the dungeon's real graves. They sample up to
48 fresh graves for item loot and a positive summon from the trapped variant; inability to
obtain that fixture fails as a precondition. Initial empty-loot coverage is not claimed:
the grave money range is now nonzero. Exact summon/drop probabilities and the dungeon's
pool selection are not asserted by these lifecycle tests.

## Parallelism and isolation

### Model

| Layer | Behaviour |
|-------|-----------|
| **Packages** | `go test -p N` runs packages concurrently. Default **`P=1`** in the Makefile — IsolationPads has 27 unique pads; more packages than pads **hash-share** and can thrash. Raise `P` only when every concurrent package has a unique preferred pad. |
| **Tests in a package** | `meta.Begin` is **serial by default** (no `t.Parallel`). Tag `parallel` only if pad-safe. Makefile `PARALLEL=1`. |
| **Pads** | `e2eharness.PackagePad(t)` is **sticky per suite folder** for the process lifetime. |

Use **`PackagePad`** for combat/social placement — not a shared Stormwind cell for every suite.

```go
pad := e2eharness.PackagePad(t)
bot.TeleportPad(t, pad)
// multi-bot:
e2eharness.FormPartyAtPad(t, pad, leader, mate)
e2eharness.TeleportAllPad(t, bots, pad)
```

`PadStormwindOutskirts` is a **legacy alias** of the AbandonHouse pad. Prefer `PackagePad(t)`.

### Isolation pads

Far-apart world locations (operator-captured). Combat-heavy packages have preferred 1:1 assignments; other packages take free pads or a stable hash share when the pool is exhausted.

| Pad name | Map | Notes |
|----------|-----|--------|
| `Tower1` | Eastern Kingdoms (0) | Preferred: `combat/threat` |
| `Tower2` | Eastern Kingdoms (0) | Preferred: `combat/death` |
| `AbandonHouse` | Eastern Kingdoms (0) | Preferred: `combat/pets`; legacy SW outskirts alias |
| `NagrandArena` | Outland (530) | Preferred: `combat/charm` |
| `FloatingIsland1` | Outland (530) | Preferred: `combat/vehicles` |
| `FloatingIsland2` | Outland (530) | Preferred: `social/loot` |
| `FloatingIsland3` | Outland (530) | Preferred: `social/group` |
| `InMountains1` | Kalimdor (1) | Preferred: `social/trade` |
| `InMountains2` | Kalimdor (1) | Preferred: `spells/cast` |
| `InMountains3` | Kalimdor (1) | Preferred: `spells/effects` |
| `ElwynnRidge` | Eastern Kingdoms (0) | Elwynn cliff |
| `BurningSteppes` | Eastern Kingdoms (0) | ~300y from ElwynnRidge |
| `Mulgore1` | Kalimdor (1) | Preferred: `quests/escort` (plains, spawn-safe) |
| `Mulgore3`–`Mulgore5`, `MulgoreNorth` | Kalimdor (1) | Mulgore / Thunder Bluff mesa |
| `Boulderslide` | Kalimdor (1) | Stonetalon Boulderslide Ravine |
| `Stonetalon1`, `Stonetalon2` | Kalimdor (1) | Stonetalon Mountains |
| `Talondeep` | Kalimdor (1) | Talondeep Path (near Ashenvale1) |
| `Ashenvale1` | Kalimdor (1) | Ashenvale |
| `FelwoodSouth`, `MorlosAran` | Kalimdor (1) | Felwood |
| `HyjalApproach`, `Hyjal1`, `Hyjal2` | Kalimdor (1) | Hyjal |

Unlisted suites (`smoke`, `spells/aura`, protocol, quests, items, instances, guild, …) receive the first free pad, then hash-share if needed. Logs include `PackagePad suite=… pad=…`.

**Do not** hardcode one shared coordinate for every new combat test. Content that *must* use a fixed world location (tabard designer, instance entrance, named tele) still may — then return to the package pad when possible.

---

## Cleanup rules

Live e2e mutates a real realm. Cleanup is mandatory.

### Persistent spawns (`.npc add` / `.gobject add`)

These write **DB rows**. Bare add without cleanup litters pads (e.g. Crimson Templar 15209, Gift of the Observer GO 194821).

| Do | Do not |
|----|--------|
| `bot.Spawn` / `SpawnKillLootable` / `SpawnGameObject` (register cleanup) | Bare `.npc add` / `.gobject add` |
| `DespawnCreatureSpawn` / `DespawnGameObjectSpawn` by **DB spawn id** | Assume process exit cleans world DB |
| Rely on SQL DELETE + soft live despawn (harness does both) | Only live delete after socket already closed |

Despawn path: **SQL DELETE always** (survives session close) + optional soft `.npc delete` / `.gobject delete` while the socket is open.

**Loot:** do not use `.npc add temp` for loot tests (`TEMPSUMMON_CORPSE_DESPAWN` removes the corpse; use `Spawn` / `SpawnKillLootable`).

### Pets, ghouls, guardians, totems

`NewScenario` / `NewSolo` register `CleanupOwnedSummons` on `t.Cleanup` (dismiss pet + despawn units with SUMMONEDBY/CREATEDBY = player).

After Raise Dead / heavy summon use, also call while still InWorld:

```go
bot.CleanupOwnedSummons(t)
```

### SoftPass (fail-closed)

`SoftPass` / `SoftPassf` **fail the test by default** so unjudgeable fixtures cannot greenwash CI. Only local debug:

```bash
E2E_ALLOW_SOFT_PASS=1 go test -tags=e2e …
```

Prefer `Preconditionf` (setup blocked), `Assertf` / `ConfirmedBugf` (oracle), or `HarnessFailf` (infra).

---

## Writing a test (short)

```go
//go:build e2e

package pets_test

import (
	"testing"

	_ "github.com/go-sql-driver/mysql"

	"github.com/azerothcore/azerothcore-wotlk/e2e/internal/meta"
	"github.com/azerothcore/AzerothGhost/e2e/e2eharness"
)

func TestPets_Example(t *testing.T) {
	meta.Begin(t, meta.TestMeta{
		Tags:     []string{"med", "combat", "pets"},
		Runtime:  "med",
		Category: "combat/pets",
	})

	bot := e2eharness.NewSolo(t, e2eharness.ScenarioOpts{
		Prefix: "PetEx",
		Class:  e2eharness.ClassWarlock,
		Level:  80,
		LearnAllClass: true,
	})
	bot.TeleportPad(t, e2eharness.PackagePad(t))
	// setup (GM ok) → CombatReady before pulls → drive → assert
	t.Logf("PASS …")
}
```

Checklist:

1. `//go:build e2e` + MySQL blank import + `e2eharness`.
2. `meta.Begin` (tag filters; **serial by default** — tag `parallel` only if pad-safe).
3. Unique short `Prefix` (**≤ 7 chars**: account = Prefix + 2 digits + 8 hex, auth max 17);
   place with **`PackagePad`**.
4. Flow: fixture → place → setup → `CombatReady` if pull → drive → assert.
5. Waiters (**Arm → Send → Wait**), not fixed long sleeps.
6. Severity helpers for fatals; quest DB only after `Save`.
7. Spawn helpers with cleanup; summons cleaned via `CleanupOwnedSummons`.

Full API surface: harness `LLM_GUIDE.md` / `EXAMPLES.md`.

---

## Common flakes and fixes

| Symptom | Likely cause | Fix |
|---------|--------------|-----|
| NPC ignores bot / no aggro | GM mode still on | `CombatReady` / `CombatReadyFull` before pull |
| Boss resets mid-fight | `.gm on` for `.damage` | `Damage` / `DamageKill` (mode off) |
| Melee out of range after `.tele` | Named tele short of target | `GoCreatureID` after `TeleNamed` |
| Unit not in cache after tele | Cache clear on transfer | Re-`WaitUnit` after tele / `WaitInWorld` |
| Random combat on pad | Leftover spawns / pets / other package thrash | Cleanup helpers; `-parallel 1`; PackagePad |
| Cast fails “in combat” on empty pad | Contested pad / leftover temp | `CombatStop`; despawn litter; unique pad |
| Loot roll never starts | Wrong creature or threshold | `CreatureGroupLootFixture` (15209) + `LootThresholdUncommon` |
| Quest status wrong in DB | Asserted before save | `Save` / `QuestStatusAfterSave` |
| GM commands silently ignored | Wrong race language | Set `Race` on bot (harness uses racial language) |
| `SOFT-PASS disabled` fatal | SoftPass without opt-in | Use real severity helpers, or `E2E_ALLOW_SOFT_PASS=1` locally only |
| `precondition:` spam | Stack/DB/env mismatch | Check `E2E_*`, world up, DSN DB names |
| Intermittent pass without code change | Sleeps / races | Replace sleeps with waiters; fix Arm→Send→Wait |
| Trap / single-target spell hits something other than the dummy on a shared pad | An earlier test's bots stay in world 60s (`DisconnectToleranceInterval`): the harness closes sockets without logging out | Log out hostile or PvP-flagged bots in `t.Cleanup` (`.combatstop`, `SendLogout`, `WaitForLogout`) |
| `.combatstop` / `.save` hit the wrong character | Both act on the selected player | `SetTarget` own GUID first |
| On-hit proc rarely rolls | `.character level` keeps the creation weapon skill: misses, dodges | `.maxskill`; count hits from `SMSG_SPELL_GO` |
| Looted / assigned item count stays `0 -> 0` | `.save` commits async; CharDB can lag >10s | Oracle on the bot's own `SMSG_ITEM_PUSH_RESULT` (`ArmAllWaiters` → act → `WaitItemPush`) |
| Mob in combat but never targets the bot after `Engage` | `Engage` starts with `.combatstop`, dropping a mob that already aggroed after `.gm off` | Add threat with `Damage` |

A test that fails intermittently on a **correct** core is a test/harness bug until proven otherwise. Do not hide flakes with longer sleeps or SoftPass.

---

## Severity markers

| Helper | Meaning |
|--------|---------|
| `Preconditionf` | Setup never reached a judgeable state |
| `ConfirmedBugf(t, issue, …)` | Core wrong for tracked AC issue/PR |
| `HarnessFailf` | Infra: timeout, SQL, empty cache, send error |
| `Assertf` / `AssertBugf` | Post-drive product oracle |
| `SoftWarnf` | Non-fatal note |
| `SoftPass` | **Fail-closed** unless `E2E_ALLOW_SOFT_PASS=1` |

---

## Policy

Do not add e2e tests unless asked. Do not mention missing coverage unless the user asked about it.
`.agents/docs/e2e-policy.md` is suite convention when changing existing tests. This README is
**how to run and structure** the suite.

---

## CI

Details live in the workflow files only:
[`.github/workflows/e2e-live.yml`](../.github/workflows/e2e-live.yml),
[`.github/workflows/core-build-nopch.yml`](../.github/workflows/core-build-nopch.yml).

| How | Effect |
|-----|--------|
| Non-draft PR in **azerothcore/azerothcore-wotlk** | nopch `ubuntu-24.04`/clang-18 compiles + dry-run, then **full** e2e reuses those binaries |
| Merge to `master` | same clang-18 nopch build, then **full** e2e again (flake + merge-base drift) |
| Actions → **e2e-live** → Run workflow (official repo; needs workflow on default branch, or `gh workflow run … --ref e2e`) | Compiles on the runner; choose scope (smoke/full) |

Day-to-day development should use a **local** stack and the committed suites, not CI setup docs.

Greppable failure prefixes: `precondition:`, `AC#N CONFIRMED BUG:`, `harness:`, `WARNING:`.
