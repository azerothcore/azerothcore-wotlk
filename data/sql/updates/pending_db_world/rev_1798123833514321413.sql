--
DELETE FROM `smart_scripts` WHERE (`entryorguid` IN (33738, 33739, 33740, 33743, 33744, 33745, 33746, 33747, 33748, 33749)) AND (`source_type` = 0) AND (`id` = 10);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(33738, 0, 10, 11, 2, 0, 100, 513, 0, 6, 60000, 60000, 0, 0, 2, 35, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0.0, 0.0, 0.0, 0.0, 'Darn Champion - On HP% between 0% and 6% - Change faction to 35'),
(33739, 0, 10, 11, 2, 0, 100, 513, 0, 6, 60000, 60000, 0, 0, 2, 35, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0.0, 0.0, 0.0, 0.0, 'Exo Champion - On HP% between 0% and 6% - Change faction to 35'),
(33740, 0, 10, 11, 2, 0, 100, 513, 0, 6, 60000, 60000, 0, 0, 2, 35, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0.0, 0.0, 0.0, 0.0, 'GR Champion - On HP% between 0% and 6% - Change faction to 35'),
(33743, 0, 10, 11, 2, 0, 100, 513, 0, 6, 60000, 60000, 0, 0, 2, 35, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0.0, 0.0, 0.0, 0.0, 'IF Champion - On HP% between 0% and 6% - Change faction to 35'),
(33744, 0, 10, 11, 2, 0, 100, 513, 0, 6, 60000, 60000, 0, 0, 2, 35, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0.0, 0.0, 0.0, 0.0, 'Orgri Champion - On HP% between 0% and 6% - Change faction to 35'),
(33745, 0, 10, 11, 2, 0, 100, 513, 0, 6, 60000, 60000, 0, 0, 2, 35, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0.0, 0.0, 0.0, 0.0, 'Sen Champion - On HP% between 0% and 6% - Change faction to 35'),
(33746, 0, 10, 11, 2, 0, 100, 513, 0, 6, 60000, 60000, 0, 0, 2, 35, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0.0, 0.0, 0.0, 0.0, 'SM Champion - On HP% between 0% and 6% - Change faction to 35'),
(33747, 0, 10, 11, 2, 0, 100, 513, 0, 6, 60000, 60000, 0, 0, 2, 35, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0.0, 0.0, 0.0, 0.0, 'SW Champion - On HP% between 0% and 6% - Change faction to 35'),
(33748, 0, 10, 11, 2, 0, 100, 513, 0, 6, 60000, 60000, 0, 0, 2, 35, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0.0, 0.0, 0.0, 0.0, 'TB Champion - On HP% between 0% and 6% - Change faction to 35'),
(33749, 0, 10, 11, 2, 0, 100, 513, 0, 6, 60000, 60000, 0, 0, 2, 35, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0.0, 0.0, 0.0, 0.0, 'UC Champion - On HP% between 0% and 6% - Change faction to 35');
