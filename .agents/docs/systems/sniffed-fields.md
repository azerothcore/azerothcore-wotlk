# Sniffed fields

The list behind the sniffed-column rule in `AGENTS.md`: columns holding a value the retail server sent to the client
in a packet, so a parsed sniff shows it. They are the fields WowPacketParser (WPP) reads for 3.3.5a/3.4.x, limited to
columns in the AC world DB. How to judge and stamp a change: "Sniffed template columns" in `templates.md`,
`../retail-evidence.md`, `VerifiedBuild` in `../sql-guidelines.md`.

The linter warns on writes to the columns of the first four sections (`SNIFFED_COLUMNS` in
`apps/codestyle/codestyle-sql.py`): change that list and this doc together. Left out there are the columns that only
say which row it is (`entry`, `guid`, `ID`, `item` of `npc_vendor`, ...) and the tables made of nothing else.

## Query responses: never change at runtime

Sent once per entry and cached by the client, the same for every player. Immutable.

- `creature_template` (`SMSG_CREATURE_QUERY_RESPONSE`): `name`, `subname`, `IconName`, `type_flags`, `type`, `family`,
  `rank`, `KillCredit1-2`, `HealthModifier`, `ManaModifier`, `RacialLeader`, `movementId`;
  `creature_template_model` `CreatureDisplayID` (`Probability`: `templates.md`); `creature_questitem` `ItemId`.
- `gameobject_template`: `type`, `displayId`, `name`, `IconName`, `castBarCaption`, `unk1`, `size`, `Data0`-`Data23`;
  `gameobject_questitem` `ItemId`.
- `item_template`: every column except `ScriptName`, `DisenchantID`, `FoodType`, `minMoneyLoot`, `maxMoneyLoot`,
  `flagsCustom`.
- `quest_template`: every column. `quest_poi`, `quest_poi_points`.
- `page_text` `Text`, `NextPageID`; `npc_text` texts, `lang*`, `Probability*`, `em*`.

## Object updates: runtime state

The value an object had while the sniffer saw it. Scripts, auras and combat change it, so one sniff is a snapshot, not
the template value: compare several captures of an idle spawn.

- `creature_template`: `minlevel`, `maxlevel`, `faction`, `npcflag`, `speed_walk`, `speed_run`, `BaseAttackTime`,
  `RangeAttackTime`, `unit_class`, `unit_flags`, `unit_flags2`, `dynamicflags`, `VehicleId`, `HoverHeight`. WPP edits
  some before writing them: player factions become 35, loot/tap bits and a set of "disallowed" unit flags are
  cleared, trainer npcflags are guessed from the subname. Read the flags from the parsed sniff, not from its SQL.
- `creature_template_model` `DisplayScale`; `creature_model_info` `BoundingRadius`, `CombatReach`;
  `creature_equip_template` `ItemID1-3`; `gameobject_template_addon` `faction`, `flags`.
- `creature_template_addon`, `creature_addon`: `mount`, `bytes1`, `bytes2`, `emote`, `auras`.
- `creature`: `id`, `map`, `position_*`, `orientation`, `npcflag`, `unit_flags`, `dynamicflags`, `CreateObject`.
- `gameobject`: `id`, `map`, `position_*`, `orientation`, `rotation0-3`, `animprogress`, `state`; `gameobject_addon`
  `parent_rotation0-3`.

## Interaction packets

Only present when the sniffer talked to, traded with or quested at the NPC.

- `creature_text` (`SMSG_MESSAGECHAT`): `Text`, `Type`, `Language`. Nothing else in the row is in that packet.
- Gossip (`SMSG_GOSSIP_MESSAGE`): `creature_template.gossip_menu_id`, `gossip_menu` `MenuID`, `TextID`,
  `gossip_menu_option` `OptionIcon`, `OptionText`, `BoxCoded`, `BoxMoney`, `BoxText`; `points_of_interest`.
- `npc_vendor` `item`, `slot`, `maxcount`, `ExtendedCost`; `trainer`, `trainer_spell` (`npc_trainer` is a leftover
  table the core no longer reads).
- Quest dialogs: `quest_details`, `quest_offer_reward`, `quest_request_items`, `quest_greeting`.

## Other packets

No NPC interaction involved, each needs its own situation.

- `playercreateinfo` position: the character list entry of a character flagged as first login (created, never
  logged in). It has no facing: WPP writes `orientation` as 0.
- `creature_template_spell` `Spell`: the action bar sent when the sniffer controls the creature (pet, charm, vehicle).
- `spell_target_position`: the destination of a spell cast the sniffer saw.

## Derived by the parser: not sent as such

WPP builds these from other packets or from the DB it is connected to. Check each against the parsed sniff itself.

- Broadcast text ids (`creature_text.BroadcastTextId`, `gossip_menu_option` `*BroadcastTextID`,
  `npc_text.BroadcastTextID*`): looked up by matching the sniffed text against `broadcast_text`. Exception: a 3.4.x
  text query response sends the `npc_text` ids and probabilities themselves, and no texts.
- `creature_text` `Emote` and `Sound`: an `SMSG_EMOTE` or `SMSG_PLAY_SOUND` from that creature within a second of the
  text (the emote usually comes ~200 ms earlier), so the pairing is a guess.
- `gossip_menu_option` `OptionType`, `OptionNpcFlag` (guessed from the NPC's flags), `ActionMenuID`, `ActionPoiID`
  (the menu or POI that followed the click).
- Spawn `zoneId`, `areaId`, `phaseMask`, `spawnMask`: the sniffing player's zone, area, phase and difficulty when the
  object appeared. `equipment_id`: an index WPP assigns.
- `*_queststarter`, `*_questender`, `vehicle_template_accessory`, `npc_spellclick_spells`, `waypoint_data` positions.

## Not held back for a sniff

- A row with `VerifiedBuild` 0 is not backed by a sniff: improving it needs a source, not a sniff. A row with a
  build number is sniffed data: the rules above apply, and replacing it follows `VerifiedBuild` in
  `../sql-guidelines.md`.
- `*_locale` tables: sniffed translations are not expected to arrive, so Wowhead and hand translations are accepted,
  and so is a reasonable improvement by a native speaker of a row with `VerifiedBuild` 0. The linter does not warn on
  them.

## Not sniffed

- Parser placeholders, never evidence: `guid`, `spawntimesecs`, `wander_distance`, `MovementType`, `currentwaypoint`,
  `curhealth`, `curmana`, `path_id`, `creature_text` `GroupID`, `ID`, `Probability`, `Duration`, `TextRange`, `comment`.
- Server-side: `AIName`, `ScriptName`, `flags_extra`, `exp`, `dmgschool`, damage, armor and experience modifiers,
  variances, `item_template.spellppmRate_*`, `detection_range`, loot ids, gold, `RegenHealth`, `CreatureImmunitiesId`,
  `difficulty_entry_*`, `npc_vendor.incrtime`, and whole tables such as `quest_template_addon`,
  `creature_template_movement`, `creature_movement_override`, `*_loot_template`, `smart_scripts`, `conditions`.
- `creature_template` `speed_swim`, `speed_flight`: object updates carry every movement speed, but as the runtime
  value; WPP writes only `speed_walk` and `speed_run`. Convert and check for active effects before using one.
- `broadcast_text`: client data (DBC/DB2) of later expansions, no 3.3.5 packet carries it. It stays in the linter
  list because its rows are still retail data.
