-- DB update 2026_12_30_04 -> 2026_12_30_05
--
CREATE TABLE IF NOT EXISTS `event_script_names` (
  `Id` int unsigned NOT NULL COMMENT 'Event id, SmartEventTrigger runs its smart_scripts rows with source_type 3',
  `ScriptName` varchar(64) NOT NULL,
  PRIMARY KEY (`Id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

-- Loose Dirt Mound (5759) and Igniting Kroshius (8328)
DELETE FROM `event_scripts` WHERE `id` IN (5759, 8328);

DELETE FROM `event_script_names` WHERE `Id` IN (5759, 8328);
INSERT INTO `event_script_names` (`Id`, `ScriptName`) VALUES
(5759, 'SmartEventTrigger'),
(8328, 'SmartEventTrigger');

DELETE FROM `smart_scripts` WHERE (`source_type` = 3 AND `entryorguid` IN (5759, 8328));
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(5759, 3, 0, 0, 87, 0, 100, 0, 2000, 0, 0, 0, 0, 0, 12, 11886, 1, 600000, 0, 0, 2, 8, 0, 0, 0, 0, 1571.63, -3276, 88.88, 6.05, 'Loose Dirt Mound - On Event 5759 (2s) - Summon Creature \'Mercutio Filthgorger\''),
(5759, 3, 1, 0, 87, 0, 100, 0, 6000, 0, 0, 0, 0, 0, 12, 11887, 1, 600000, 0, 0, 2, 8, 0, 0, 0, 0, 1569.4, -3272, 88.15, 0.28, 'Loose Dirt Mound - On Event 5759 (6s) - Summon Creature \'Crypt Robber\''),
(5759, 3, 2, 0, 87, 0, 100, 0, 6000, 0, 0, 0, 0, 0, 12, 11887, 1, 600000, 0, 0, 2, 8, 0, 0, 0, 0, 1572.08, -3278, 89.31, 0.34, 'Loose Dirt Mound - On Event 5759 (6s) - Summon Creature \'Crypt Robber\''),
(5759, 3, 3, 0, 87, 0, 100, 0, 6000, 0, 0, 0, 0, 0, 12, 11887, 1, 600000, 0, 0, 2, 8, 0, 0, 0, 0, 1576.6, -3275, 89.08, 0.16, 'Loose Dirt Mound - On Event 5759 (6s) - Summon Creature \'Crypt Robber\''),
(8328, 3, 0, 0, 87, 0, 100, 0, 0, 0, 0, 0, 0, 0, 12, 14467, 1, 180000, 0, 0, 2, 8, 0, 0, 0, 0, 5780.34, -964.844, 412.695, 3.08, 'Kroshius\' Remains - On Event 8328 - Summon Creature \'Kroshius\'');
