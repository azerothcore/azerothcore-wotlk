-- DB update 2027_01_01_04 -> 2027_01_01_05
--
-- Dark Rune Theurgist, Dark Rune Shaper and High Elf Mage-Priest stood still when a cast failed, for example while
-- silenced. SMARTCAST_COMBAT_MOVE (64) on their main spell makes them close to melee when that spell is silenced,
-- interrupted or out of mana, and replaces their range and mana movement rows.
DELETE FROM `smart_scripts` WHERE `source_type` = 0 AND `entryorguid` IN (27747, 27963, 27965);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(27747, 0, 0, 0, 0, 0, 100, 0, 0, 0, 3400, 4800, 0, 0, 11, 34232, 64, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'High Elf Mage-Priest - In Combat - Cast ''Holy Bolt'''),
(27747, 0, 1, 0, 14, 0, 100, 0, 5000, 40, 12000, 18000, 0, 0, 11, 15586, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'High Elf Mage-Priest - Friendly At 5000 Health - Cast ''Heal'''),
(27963, 0, 0, 0, 0, 0, 100, 2, 0, 0, 3400, 4800, 0, 0, 11, 15801, 64, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Dark Rune Theurgist - In Combat - Cast ''Lightning Bolt'' (Normal Dungeon)'),
(27963, 0, 1, 0, 0, 0, 100, 4, 0, 0, 3400, 4800, 0, 0, 11, 35010, 64, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Dark Rune Theurgist - In Combat - Cast ''Lightning Bolt'' (Heroic Dungeon)'),
(27963, 0, 2, 0, 0, 0, 100, 2, 9000, 12000, 9000, 12000, 0, 0, 11, 53167, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Dark Rune Theurgist - In Combat - Cast ''Forked Lightning'' (Normal Dungeon)'),
(27963, 0, 3, 0, 0, 0, 100, 4, 9000, 12000, 9000, 12000, 0, 0, 11, 59152, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Dark Rune Theurgist - In Combat - Cast ''Forked Lightning'' (Heroic Dungeon)'),
(27963, 0, 4, 0, 9, 0, 100, 1, 0, 0, 0, 0, 0, 5, 11, 51484, 32, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Dark Rune Theurgist - Within 0-5 Range - Cast ''Iron Might'' (No Repeat)'),
(27965, 0, 0, 0, 1, 0, 100, 0, 2000, 2000, 4000, 4000, 0, 0, 11, 50563, 0, 0, 0, 0, 0, 19, 28055, 50, 0, 0, 0, 0, 0, 0, 'Dark Rune Shaper - Out of Combat - Cast ''Carve Stone'''),
(27965, 0, 1, 0, 0, 0, 100, 2, 0, 0, 6000, 9000, 0, 0, 11, 51496, 64, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Dark Rune Shaper - In Combat - Cast ''Chiseling Ray'' (Normal Dungeon)'),
(27965, 0, 2, 0, 0, 0, 100, 4, 0, 0, 6000, 9000, 0, 0, 11, 59034, 64, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Dark Rune Shaper - In Combat - Cast ''Chiseling Ray'' (Heroic Dungeon)');
