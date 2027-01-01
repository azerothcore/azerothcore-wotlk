-- DB update 2026_12_31_02 -> 2026_12_31_03
-- Varedis (21178): Metamorphosis 37905 also makes him immune to all schools; 36298, cast by the other demon hunters, does not
DELETE FROM `smart_scripts` WHERE `entryorguid` = 21178 AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(21178, 0, 0, 0, 4, 0, 100, 1, 0, 0, 0, 0, 0, 0, 11, 38010, 32, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Varedis - On Aggro - Cast \'38010\' (No Repeat)'),
(21178, 0, 1, 0, 0, 0, 100, 0, 5000, 15000, 25000, 35000, 0, 0, 11, 39262, 0, 0, 0, 0, 0, 5, 0, 0, 0, 0, 0, 0, 0, 0, 'Varedis - In Combat - Cast \'39262\''),
(21178, 0, 2, 0, 2, 0, 100, 1, 20, 80, 0, 0, 0, 0, 11, 37683, 32, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Varedis - Between 20-80% Health - Cast \'37683\' (No Repeat)'),
(21178, 0, 3, 0, 0, 0, 100, 0, 25000, 35000, 55000, 75000, 0, 0, 11, 38608, 32, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 'Varedis - In Combat - Cast \'38608\''),
(21178, 0, 4, 0, 2, 0, 100, 1, 0, 50, 0, 0, 0, 0, 11, 37905, 32, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Varedis - Between 0-50% Health - Cast \'Metamorphosis\' (No Repeat)');
