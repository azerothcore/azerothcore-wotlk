-- DB update 2026_12_30_08 -> 2026_12_30_09
-- other creatures start the scripts of these two, that only works with SmartAI
UPDATE `creature_template` SET `AIName` = 'SmartAI' WHERE `entry` IN (11327, 24717);

-- Stanwad
DELETE FROM `smart_scripts` WHERE `source_type` = 0 AND `entryorguid` = 24717;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(24717, 0, 0, 0, 72, 0, 100, 0, 1, 0, 0, 0, 0, 0, 80, 2471700, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Stanwad - On Action 1 Done - Run Script');

-- Iron Rune Construct
DELETE FROM `smart_scripts` WHERE `source_type` = 0 AND `entryorguid` = 24806;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(24806, 0, 0, 1, 25, 0, 100, 512, 0, 0, 0, 0, 0, 0, 22, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Iron Rune Construct - Just Summoned - Set phase 1'),
(24806, 0, 1, 0, 61, 0, 100, 512, 0, 0, 0, 0, 0, 0, 50, 186952, 60, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Iron Rune Construct - Just Summoned - SummonGob'),
(24806, 0, 2, 3, 8, 1, 100, 512, 44498, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Iron Rune Construct - spell hit - Say text'),
(24806, 0, 3, 4, 61, 0, 100, 512, 0, 0, 0, 0, 0, 0, 22, 2, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Iron Rune Construct - spell hit - Set phase 2'),
(24806, 0, 4, 5, 61, 0, 100, 512, 0, 0, 0, 0, 0, 0, 60, 1, 0, 1, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Iron Rune Construct - spell hit - Set fly'),
(24806, 0, 5, 6, 61, 0, 100, 512, 0, 0, 0, 0, 0, 0, 53, 2, 24806, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Iron Rune Construct - spell hit - WP start'),
(24806, 0, 6, 7, 61, 0, 100, 512, 0, 0, 0, 0, 0, 0, 9, 0, 0, 0, 0, 0, 0, 14, 65653, 186956, 0, 0, 0, 0, 0, 0, 'Iron Rune Construct - spell hit - Activate Gobject'),
(24806, 0, 7, 0, 61, 0, 100, 512, 0, 0, 0, 0, 0, 0, 223, 1, 0, 0, 0, 0, 0, 19, 24717, 30, 0, 0, 0, 0, 0, 0, 'Iron Rune Construct - spell hit - Do Action ID 1'),
(24806, 0, 8, 9, 40, 0, 100, 512, 5, 24806, 0, 0, 0, 0, 11, 44499, 0, 0, 0, 0, 0, 23, 0, 0, 0, 0, 0, 0, 0, 0, 'Iron Rune Construct - Waypoint reached - cast credit spell'),
(24806, 0, 9, 10, 61, 0, 100, 512, 0, 0, 0, 0, 0, 0, 22, 3, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Iron Rune Construct - Waypoint reached - Set phase 3'),
(24806, 0, 10, 0, 61, 0, 100, 512, 0, 0, 0, 0, 0, 0, 9, 0, 0, 0, 0, 0, 0, 14, 65654, 186957, 0, 0, 0, 0, 0, 0, 'Iron Rune Construct - Just Summoned - Activate gob'),
(24806, 0, 11, 0, 1, 4, 100, 513, 7000, 7000, 0, 0, 0, 0, 28, 46598, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Iron Rune Construct - OOC (phase 3) - Remove Vehicle aura');

-- Zergling
DELETE FROM `smart_scripts` WHERE `source_type` = 0 AND `entryorguid` = 11327;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(11327, 0, 0, 0, 72, 0, 100, 0, 1, 0, 0, 0, 0, 0, 87, 1132700, 1132701, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Zergling - On Action 1 Done - Run Random Script');

-- Grunty
DELETE FROM `smart_scripts` WHERE `source_type` = 0 AND `entryorguid` = 34694;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(34694, 0, 0, 0, 1, 0, 100, 512, 5500, 5500, 5500, 5500, 0, 0, 223, 1, 0, 0, 0, 0, 0, 19, 11327, 15, 0, 0, 0, 0, 0, 0, 'Grunty - OOC - Do Action ID 1');
