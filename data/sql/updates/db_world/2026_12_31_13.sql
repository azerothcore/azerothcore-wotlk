-- DB update 2026_12_31_12 -> 2026_12_31_13
--
-- Grizzly Hills and Ghostlands casters stood still when a cast failed, for example while silenced.
-- SMARTCAST_COMBAT_MOVE (64) on their main spell makes them close to melee when that spell is silenced, interrupted or
-- out of mana, and replaces their range and mana movement rows.
DELETE FROM `smart_scripts` WHERE `source_type` = 0 AND `entryorguid` IN (16204, 16307, 16308, 16311, 26428, 26681, 27259, 27615);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(16204, 0, 0, 0, 0, 0, 100, 0, 0, 0, 3400, 4800, 0, 0, 11, 20793, 64, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Magister Idonis - In Combat - Cast ''Fireball'''),
(16204, 0, 1, 0, 2, 0, 100, 513, 0, 15, 0, 0, 0, 0, 25, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Magister Idonis - Between 0-15% Health - Flee For Assist (No Repeat)'),
(16307, 0, 0, 0, 0, 0, 100, 0, 0, 0, 3400, 4800, 0, 0, 11, 20793, 64, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Deathcage Scryer - In Combat - Cast ''Fireball'''),
(16308, 0, 0, 0, 0, 0, 100, 0, 0, 0, 3400, 4800, 0, 0, 11, 20792, 64, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Deathcage Sorcerer - In Combat - Cast ''Frostbolt'''),
(16308, 0, 1, 0, 106, 0, 100, 0, 11000, 16000, 11000, 16000, 0, 8, 11, 12748, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Deathcage Sorcerer - Within 0-8 Range - Cast ''Frost Nova'''),
(16311, 0, 0, 0, 0, 0, 100, 0, 0, 0, 3400, 4800, 0, 0, 11, 9613, 64, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Phantasmal Watcher - In Combat - Cast ''Shadow Bolt'''),
(26428, 0, 0, 0, 0, 0, 100, 0, 0, 0, 6000, 7000, 0, 0, 11, 12058, 64, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Frostpaw Shaman - In Combat - Cast ''Chain Lightning'''),
(26428, 0, 1, 0, 14, 0, 100, 0, 2000, 40, 15000, 20000, 0, 0, 11, 25420, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Frostpaw Shaman - Friendly At 2000 Health - Cast ''Lesser Healing Wave'''),
(26428, 0, 2, 0, 6, 0, 100, 513, 0, 0, 0, 0, 0, 0, 11, 47033, 39, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Frostpaw Shaman - On Just Died - Cast ''Redfang Ally'' (No Repeat)'),
(26681, 0, 0, 0, 0, 0, 100, 0, 0, 0, 3400, 4800, 0, 0, 11, 51779, 64, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Grumbald One-Eye - In Combat - Cast ''Frostfire Bolt'''),
(26681, 0, 1, 0, 0, 0, 100, 0, 9000, 16000, 9000, 15000, 0, 0, 11, 13339, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Grumbald One-Eye - In Combat - Cast ''Fire Blast'''),
(26681, 0, 2, 0, 106, 0, 100, 0, 18000, 21000, 18000, 21000, 0, 8, 11, 11831, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Grumbald One-Eye - Within 0-8 Range - Cast ''Frost Nova'''),
(26681, 0, 3, 0, 2, 0, 100, 0, 0, 30, 120000, 130000, 0, 0, 11, 52495, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Grumbald One-Eye - Between 0-30% Health - Cast ''Elemental Enlightenment'''),
(27259, 0, 0, 0, 1, 0, 100, 0, 5000, 8000, 5000, 8000, 0, 0, 11, 48213, 0, 0, 0, 0, 0, 19, 26785, 25, 0, 0, 0, 0, 0, 0, 'Dragonflayer Flamebinder - Out of Combat - Cast ''Dragonflayer Crone Fire'''),
(27259, 0, 1, 0, 0, 0, 100, 0, 0, 0, 3400, 4800, 0, 0, 11, 52209, 64, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Dragonflayer Flamebinder - In Combat - Cast ''Incite Flames'''),
(27259, 0, 2, 0, 0, 0, 100, 0, 8000, 12000, 16000, 19000, 0, 0, 11, 52208, 0, 0, 0, 0, 0, 5, 0, 0, 0, 0, 0, 0, 0, 0, 'Dragonflayer Flamebinder - In Combat - Cast ''Flame Patch'''),
(27615, 0, 0, 0, 1, 0, 100, 513, 1000, 1000, 1000, 1000, 0, 0, 11, 49119, 2, 0, 0, 0, 0, 10, 101497, 27452, 0, 0, 0, 0, 0, 0, 'Scourge Deathspeaker - Out of Combat - Cast ''Fire Beam'' (No Repeat)'),
(27615, 0, 1, 0, 0, 0, 100, 0, 0, 0, 3400, 4800, 0, 0, 11, 52282, 64, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Scourge Deathspeaker - In Combat - Cast ''Fireball'''),
(27615, 0, 2, 0, 2, 0, 100, 1, 0, 30, 120000, 130000, 0, 0, 11, 52281, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Scourge Deathspeaker - Between 0-30% Health - Cast ''Flame of the Seer'' (No Repeat)'),
(27615, 0, 3, 0, 2, 0, 100, 1, 0, 15, 0, 0, 0, 0, 25, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Scourge Deathspeaker - Between 0-15% Health - Flee For Assist (No Repeat)');
