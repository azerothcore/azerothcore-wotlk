-- DB update 2027_01_01_11 -> 2027_01_01_12
-- Correct German translations that drop or shift the arguments the core passes, by entry and locale.
-- 101 deDE: .gps position output drops the map navigation mesh availability flag.
UPDATE `acore_string_locale`
SET `content` = 'Karte: {} ({}) Zone: {} ({}) Gebiet: {} ({}) Phase: {}\nX: {} Y: {} Z: {} Orientierung: {}\ngrid[{},{}]Zelle[{},{}] InstanzID: {}\n ZoneX: {} ZoneY: {}\nGroundZ: {} FloorZ: {} Have height data (Map: {} VMap: {}) MMap: {}'
WHERE `entry` = 101 AND `locale` = 'deDE';
-- 175 deDE: Liquid status drops the flags, so the flags value is shown as the status.
UPDATE `acore_string_locale`
SET `content` = 'Wasserspiegel: {}, Boden: {}, Art: {}, Flags: {}, Status: {}.'
WHERE `entry` = 175 AND `locale` = 'deDE';
-- 283 deDE: Delayed mute notice for GMs omits the muting GM, so every value after it is shifted (the player name is shown as the duration).
UPDATE `acore_string_locale`
SET `content` = '{} hat den Chat von {} für {} gesperrt, gültig ab dem nächsten Login des Spielers. Grund: {}.'
WHERE `entry` = 283 AND `locale` = 'deDE';
-- 542 deDE: NPC info omits Unit Flags 2, so dynamic flags and faction template show the wrong values.
UPDATE `acore_string_locale`
SET `content` = 'Unit Flags: {}.\nUnit Flags 2: {}.\nDynamic Flags: {}.\nFaction Template: {}.'
WHERE `entry` = 542 AND `locale` = 'deDE';
-- 545 deDE: NPC info vendor line drops the NPC flag value and does not match the other flag lines.
UPDATE `acore_string_locale`
SET `content` = '* ist Händler ({})'
WHERE `entry` = 545 AND `locale` = 'deDE';
-- 546 deDE: NPC info trainer line drops the NPC flag value and does not match the other flag lines.
UPDATE `acore_string_locale`
SET `content` = '* ist Trainer ({})'
WHERE `entry` = 546 AND `locale` = 'deDE';
