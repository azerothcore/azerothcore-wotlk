-- DB update 2026_12_31_09 -> 2026_12_31_10
--
-- Dragonblight Scourge casters stood still when a cast failed, for example while silenced. SMARTCAST_COMBAT_MOVE (64)
-- on their main spell makes them close to melee when a cast fails and replaces their range and mana movement rows.
DELETE FROM `smart_scripts` WHERE `source_type` = 0 AND `entryorguid` IN (26413, 26493, 26942, 27283, 27289, 27508, 27603, 27680, 27805, 27826);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(26413, 0, 0, 0, 0, 0, 100, 0, 0, 0, 3400, 4800, 0, 0, 11, 9613, 64, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Anub''ar Dreadweaver - In Combat - Cast ''Shadow Bolt'''),
(26413, 0, 1, 0, 0, 0, 100, 0, 6000, 9000, 9000, 14000, 0, 0, 11, 32063, 32, 0, 0, 0, 0, 5, 0, 0, 0, 32063, 0, 0, 0, 0, 'Anub''ar Dreadweaver - In Combat - Cast ''Corruption'''),
(26493, 0, 0, 0, 0, 0, 100, 0, 0, 0, 3400, 4800, 0, 0, 11, 16583, 64, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Wastes Taskmaster - In Combat - Cast ''Shadow Shock'''),
(26493, 0, 1, 0, 106, 0, 100, 0, 12000, 15000, 12000, 15000, 0, 8, 11, 32712, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Wastes Taskmaster - Within 0-8 Range - Cast ''Shadow Nova'''),
(26942, 0, 0, 0, 1, 0, 100, 1, 0, 0, 0, 0, 0, 0, 11, 45491, 0, 0, 0, 0, 0, 19, 27180, 10, 0, 0, 0, 0, 0, 0, 'Decrepit Necromancer - Out of Combat - Cast ''Necrotic Purple Beam'' (No Repeat)'),
(26942, 0, 1, 0, 0, 0, 100, 0, 0, 0, 3400, 4800, 0, 0, 11, 9613, 64, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Decrepit Necromancer - In Combat - Cast ''Shadow Bolt'''),
(26942, 0, 2, 0, 0, 0, 100, 0, 7000, 10000, 16000, 20000, 0, 0, 11, 50659, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Decrepit Necromancer - In Combat - Cast ''Conversion Beam'''),
(27283, 0, 0, 0, 0, 0, 100, 0, 0, 0, 3400, 4800, 0, 0, 11, 9672, 64, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Risen Wintergarde Mage - In Combat - Cast ''Frostbolt'''),
(27283, 0, 1, 0, 0, 0, 100, 0, 8000, 12000, 9000, 14000, 0, 0, 11, 13339, 0, 0, 0, 0, 0, 5, 0, 0, 0, 0, 0, 0, 0, 0, 'Risen Wintergarde Mage - In Combat - Cast ''Fire Blast'''),
(27289, 0, 0, 0, 0, 0, 100, 0, 0, 0, 3400, 4800, 0, 0, 11, 51287, 64, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Naxxramas Necrolord - In Combat - Cast ''Chaos Bolt'''),
(27508, 0, 0, 0, 0, 0, 100, 0, 0, 0, 3800, 4500, 0, 0, 11, 51339, 64, 0, 0, 0, 0, 5, 0, 0, 0, 0, 0, 0, 0, 0, 'Necrolord Amarion - In Combat - Cast ''Decimate'''),
(27603, 0, 0, 0, 0, 0, 100, 0, 0, 0, 3400, 4800, 0, 0, 11, 9613, 64, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Angrathar Necrolord - In Combat - Cast ''Shadow Bolt'''),
(27680, 0, 0, 0, 0, 0, 100, 0, 0, 0, 3400, 4800, 0, 0, 11, 28993, 64, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Dahlia Suntouch - In Combat - Cast ''Banshee Wail'''),
(27680, 0, 1, 0, 0, 0, 100, 0, 6000, 11000, 9000, 12000, 0, 0, 11, 51899, 32, 0, 0, 0, 0, 5, 0, 0, 0, 51899, 0, 0, 0, 0, 'Dahlia Suntouch - In Combat - Cast ''Banshee Curse'''),
(27680, 0, 2, 0, 0, 0, 100, 0, 5000, 6000, 15000, 18000, 0, 0, 11, 51897, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Dahlia Suntouch - In Combat - Cast ''Banshee Screech'''),
(27680, 0, 3, 0, 6, 0, 100, 0, 0, 0, 0, 0, 0, 0, 12, 27683, 1, 60000, 0, 0, 0, 8, 0, 0, 0, 0, 3712.01, 938.06, 55.066, 0.46723, 'Dahlia Suntouch - On Death - Summon Creature ''Remnant of Dahlia Suntouch'''),
(27805, 0, 0, 0, 0, 0, 100, 0, 0, 0, 3400, 4800, 0, 0, 11, 20298, 64, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Necrolord Horus - In Combat - Cast ''Shadow Bolt'''),
(27805, 0, 1, 0, 0, 0, 100, 0, 4000, 8000, 9000, 12000, 0, 0, 11, 51340, 32, 0, 0, 0, 0, 5, 0, 0, 0, 51340, 0, 0, 0, 0, 'Necrolord Horus - In Combat - Cast ''Curse of Impotence'''),
(27826, 0, 0, 0, 0, 0, 100, 0, 0, 0, 3400, 4800, 0, 0, 11, 20298, 64, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Necrolord X''avius - In Combat - Cast ''Shadow Bolt'''),
(27826, 0, 1, 0, 0, 0, 100, 0, 9000, 12000, 15000, 18000, 0, 0, 11, 51337, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Necrolord X''avius - In Combat - Cast ''Shadowflame''');
