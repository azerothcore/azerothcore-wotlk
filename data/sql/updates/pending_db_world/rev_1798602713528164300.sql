-- ----------------------------------------------------------------------------
-- Naxxramas, Arachnid Quarter: Anub'Rekhan's Crypt Guards
-- Timers and the Frenzy health come from sniffs, 10-man and 25-man apart.
-- ----------------------------------------------------------------------------

-- Crypt Guard (16573): spells and timers
DELETE FROM `smart_scripts` WHERE `entryorguid` = 16573 AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(16573, 0, 0, 0, 0, 0, 100, 2, 3700, 11300, 6000, 8100, 0, 0, 11, 40504, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Crypt Guard - In Combat - Cast ''Cleave'' (10-man)'),
(16573, 0, 1, 0, 0, 0, 100, 4, 3400, 8400, 6000, 8500, 0, 0, 11, 40504, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Crypt Guard - In Combat - Cast ''Cleave'' (25-man)'),
(16573, 0, 2, 0, 0, 0, 100, 2, 3200, 3200, 2200, 4900, 0, 0, 11, 28969, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Crypt Guard - In Combat - Cast ''Acid Spit'' (10-man)'),
(16573, 0, 3, 0, 0, 0, 100, 4, 1900, 3100, 2300, 4800, 0, 0, 11, 56098, 0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Crypt Guard - In Combat - Cast ''Acid Spit'' (25-man)'),
(16573, 0, 4, 0, 2, 0, 100, 0, 0, 50, 120000, 120000, 0, 0, 11, 8269, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Crypt Guard - Between 0-50% Health - Cast ''Frenzy'''),
(16573, 0, 5, 0, 2, 0, 100, 0, 0, 50, 120000, 120000, 0, 0, 1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Crypt Guard - Between 0-50% Health - Say Line 0'),
(16573, 0, 6, 0, 5, 0, 100, 512, 0, 0, 1, 0, 0, 0, 34, 119, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Crypt Guard - On Killed Unit - Set Instance Data 119 to 0'),
(16573, 0, 7, 0, 4, 0, 100, 0, 0, 0, 0, 0, 0, 0, 39, 60, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Crypt Guard - On Aggro - Call For Help');
