-- DB update 2026_12_31_03 -> 2026_12_31_04
--
-- Blood elf casters stood still when silenced or interrupted. SMARTCAST_COMBAT_MOVE (64) on Fireball
-- makes them close to melee when a cast fails and replaces their range and mana movement rows.
DELETE FROM `smart_scripts` WHERE `source_type` = 0 AND `entryorguid` IN (15281, 15401, 15405, 15416, 15417, 15418, 15970, 15971, 16362, 16397);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(15281, 0, 0, 0, 0, 0, 100, 0, 0, 0, 3400, 4800, 0, 0, 11, 20811, 64, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Lanthan Perilon - In Combat - Cast ''Fireball'''),
(15281, 0, 1, 0, 2, 0, 100, 513, 0, 15, 0, 0, 0, 0, 25, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Lanthan Perilon - Between 0-15% Health - Flee For Assist (No Repeat)'),
(15401, 0, 0, 0, 0, 0, 100, 0, 0, 0, 3400, 4800, 0, 0, 11, 20811, 64, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Ley-Keeper Velania - In Combat - Cast ''Fireball'''),
(15401, 0, 1, 0, 2, 0, 100, 513, 0, 15, 0, 0, 0, 0, 25, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Ley-Keeper Velania - Between 0-15% Health - Flee For Assist (No Repeat)'),
(15405, 0, 0, 0, 0, 0, 100, 0, 0, 0, 3400, 4800, 0, 0, 11, 20811, 64, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Ley-Keeper Caidanis - In Combat - Cast ''Fireball'''),
(15405, 0, 1, 0, 2, 0, 100, 513, 0, 15, 0, 0, 0, 0, 25, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Ley-Keeper Caidanis - Between 0-15% Health - Flee For Assist (No Repeat)'),
(15416, 0, 0, 0, 0, 0, 100, 0, 0, 0, 1500, 3000, 0, 0, 11, 20811, 64, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Ranger Jaela - In Combat - Cast ''Fireball'''),
(15417, 0, 0, 0, 0, 0, 100, 0, 0, 0, 3400, 4800, 0, 0, 11, 20811, 64, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Velan Brightoak - In Combat - Cast ''Fireball'''),
(15417, 0, 1, 0, 2, 0, 100, 513, 0, 15, 0, 0, 0, 0, 25, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Velan Brightoak - Between 0-15% Health - Flee For Assist (No Repeat)'),
(15418, 0, 0, 0, 0, 0, 100, 0, 0, 0, 3400, 4800, 0, 0, 11, 20811, 64, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Magister Jaronis - In Combat - Cast ''Fireball'''),
(15418, 0, 1, 0, 2, 0, 100, 513, 0, 15, 0, 0, 0, 0, 25, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Magister Jaronis - Between 0-15% Health - Flee For Assist (No Repeat)'),
(15970, 0, 0, 0, 0, 0, 100, 0, 0, 0, 3400, 4800, 0, 0, 11, 20811, 64, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Instructor Antheol - In Combat - Cast ''Fireball'''),
(15970, 0, 1, 0, 2, 0, 100, 513, 0, 15, 0, 0, 0, 0, 25, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Instructor Antheol - Between 0-15% Health - Flee For Assist (No Repeat)'),
(15971, 0, 0, 0, 0, 0, 100, 0, 0, 0, 3400, 4800, 0, 0, 11, 20811, 64, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Silvermoon Apprentice - In Combat - Cast ''Fireball'''),
(15971, 0, 1, 0, 2, 0, 100, 513, 0, 15, 0, 0, 0, 0, 25, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Silvermoon Apprentice - Between 0-15% Health - Flee For Assist (No Repeat)'),
(16362, 0, 0, 0, 0, 0, 100, 0, 0, 0, 3400, 4800, 0, 0, 11, 20811, 64, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Runewarden Deryan - In Combat - Cast ''Fireball'''),
(16362, 0, 1, 0, 2, 0, 100, 513, 0, 15, 0, 0, 0, 0, 25, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Runewarden Deryan - Between 0-15% Health - Flee For Assist (No Repeat)'),
(16397, 0, 0, 0, 0, 0, 100, 0, 0, 0, 3400, 4800, 0, 0, 11, 20811, 64, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Ardeyn Riverwind - In Combat - Cast ''Fireball'''),
(16397, 0, 1, 0, 2, 0, 100, 513, 0, 15, 0, 0, 0, 0, 25, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Ardeyn Riverwind - Between 0-15% Health - Flee For Assist (No Repeat)');
