-- DB update 2026_12_25_01 -> 2026_12_26_00
-- Loken, quest The Delicate Sound of Thunder (11495)
DELETE FROM `smart_scripts` WHERE (`source_type` = 9 AND `entryorguid` = 2484700);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(2484700, 9, 0, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Loken - Actionlist - Say Line 0'),
(2484700, 9, 1, 0, 0, 0, 100, 0, 2800, 2800, 0, 0, 0, 0, 4, 8434, 0, 1, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Loken - Actionlist - Play Sound 8434'),
(2484700, 9, 2, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 11, 44681, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Loken - Actionlist - Cast \'Camera Shake (No Sound)\''),
(2484700, 9, 3, 0, 0, 0, 100, 0, 100, 100, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Loken - Actionlist - Say Line 1'),
(2484700, 9, 4, 0, 0, 0, 100, 0, 6400, 6400, 0, 0, 0, 0, 4, 1969, 0, 1, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Loken - Actionlist - Play Sound 1969'),
(2484700, 9, 5, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 11, 44681, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Loken - Actionlist - Cast \'Camera Shake (No Sound)\''),
(2484700, 9, 6, 0, 0, 0, 100, 0, 100, 100, 0, 0, 0, 0, 1, 2, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Loken - Actionlist - Say Line 2'),
(2484700, 9, 7, 0, 0, 0, 100, 0, 8000, 8000, 0, 0, 0, 0, 4, 8434, 0, 1, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Loken - Actionlist - Play Sound 8434'),
(2484700, 9, 8, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 11, 44681, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Loken - Actionlist - Cast \'Camera Shake (No Sound)\''),
(2484700, 9, 9, 0, 0, 0, 100, 0, 100, 100, 0, 0, 0, 0, 1, 3, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Loken - Actionlist - Say Line 3'),
(2484700, 9, 10, 0, 0, 0, 100, 0, 6000, 6000, 0, 0, 0, 0, 4, 8434, 0, 1, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Loken - Actionlist - Play Sound 8434'),
(2484700, 9, 11, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 11, 44681, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Loken - Actionlist - Cast \'Camera Shake (No Sound)\''),
(2484700, 9, 12, 0, 0, 0, 100, 0, 6500, 6900, 0, 0, 0, 0, 4, 8433, 0, 1, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Loken - Actionlist - Play Sound 8433'),
(2484700, 9, 13, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 11, 44681, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Loken - Actionlist - Cast \'Camera Shake (No Sound)\''),
(2484700, 9, 14, 0, 0, 0, 100, 0, 100, 100, 0, 0, 0, 0, 1, 4, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Loken - Actionlist - Say Line 4'),
(2484700, 9, 15, 0, 0, 0, 100, 0, 4800, 5200, 0, 0, 0, 0, 4, 8433, 0, 1, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Loken - Actionlist - Play Sound 8433'),
(2484700, 9, 16, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 11, 44681, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Loken - Actionlist - Cast \'Camera Shake (No Sound)\''),
(2484700, 9, 17, 0, 0, 0, 100, 0, 6100, 6500, 0, 0, 0, 0, 4, 8436, 0, 1, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Loken - Actionlist - Play Sound 8436'),
(2484700, 9, 18, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 11, 44681, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Loken - Actionlist - Cast \'Camera Shake (No Sound)\''),
(2484700, 9, 19, 0, 0, 0, 100, 0, 100, 100, 0, 0, 0, 0, 1, 5, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Loken - Actionlist - Say Line 5'),
(2484700, 9, 20, 0, 0, 0, 100, 0, 6000, 6800, 0, 0, 0, 0, 11, 44682, 0, 0, 0, 0, 0, 21, 30, 0, 0, 0, 0, 0, 0, 0, 'Loken - Actionlist - Cast \'Delicate Sound of Thunder Credit\''),
(2484700, 9, 21, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 1, 6, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Loken - Actionlist - Say Line 6'),
(2484700, 9, 22, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 41, 0, 0, 0, 0, 0, 0, 11, 24846, 40, 0, 0, 0, 0, 0, 0, 'Loken - Actionlist - Despawn Iron Dwarfs'),
(2484700, 9, 23, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 41, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Loken - Actionlist - Despawn Instant');
