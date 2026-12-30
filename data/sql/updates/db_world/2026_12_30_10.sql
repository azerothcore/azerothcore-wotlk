-- DB update 2026_12_30_09 -> 2026_12_30_10
-- the figures of the vision run their scripts themselves, that only works with SmartAI
UPDATE `creature_template` SET `AIName` = 'SmartAI' WHERE `entry` IN (18075, 18076, 19647);

DELETE FROM `smart_scripts` WHERE `source_type` = 0 AND `entryorguid` IN (18075, 18076, 19647);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(18075, 0, 0, 0, 54, 0, 100, 0, 0, 0, 0, 0, 0, 0, 80, 1807500, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Mannoroth - On Just Summoned - Run Script'),
(18076, 0, 0, 0, 54, 0, 100, 0, 0, 0, 0, 0, 0, 0, 80, 1807600, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Grom Hellscream - On Just Summoned - Run Script'),
(19647, 0, 0, 0, 54, 0, 100, 0, 0, 0, 0, 0, 0, 0, 80, 1964700, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Mini Thrall - On Just Summoned - Run Script');

-- Thrall
DELETE FROM `smart_scripts` WHERE `source_type` = 9 AND `entryorguid` = 1955605;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(1955605, 9, 0, 0, 0, 0, 100, 0, 1000, 1000, 0, 0, 0, 0, 59, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Thrall - On Script - Set Run Off'),
(1955605, 9, 1, 0, 0, 0, 100, 0, 1000, 1000, 0, 0, 0, 0, 66, 0, 0, 0, 0, 0, 0, 8, 0, 0, 0, 0, 0, 0, 0, 3.68265, 'Thrall - On Script - Set Orientation'),
(1955605, 9, 2, 0, 0, 0, 100, 0, 2000, 2000, 0, 0, 0, 0, 1, 14, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Thrall - On Script - Say Line 14'),
(1955605, 9, 3, 0, 0, 0, 100, 0, 5000, 5000, 0, 0, 0, 0, 5, 15, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Thrall - On Script - Play Emote \'Roar\''),
(1955605, 9, 4, 0, 0, 0, 100, 0, 4000, 4000, 0, 0, 0, 0, 11, 34378, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Thrall - On Script - Cast \'Thrall Calls Thunder\''),
(1955605, 9, 5, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 86, 33271, 0, 10, 70074, 19646, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Thrall - On Script - Cross Cast \'Thrall Event Dummy\' (Internal Shake Camera w/ rumble sound)'),
(1955605, 9, 6, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 86, 33271, 0, 10, 70075, 19646, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Thrall - On Script - Cross Cast \'Thrall Event Dummy\' (Internal Shake Camera w/ rumble sound)'),
(1955605, 9, 7, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 86, 33271, 0, 10, 70076, 19646, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Thrall - On Script - Cross Cast \'Thrall Event Dummy\' (Internal Shake Camera w/ rumble sound)'),
(1955605, 9, 8, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 86, 33271, 0, 10, 70077, 19646, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Thrall - On Script - Cross Cast \'Thrall Event Dummy\' (Internal Shake Camera w/ rumble sound)'),
(1955605, 9, 9, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 86, 33271, 0, 10, 70078, 19646, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Thrall - On Script - Cross Cast \'Thrall Event Dummy\' (Internal Shake Camera w/ rumble sound)'),
(1955605, 9, 10, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 86, 33271, 0, 10, 70079, 19646, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Thrall - On Script - Cross Cast \'Thrall Event Dummy\' (Internal Shake Camera w/ rumble sound)'),
(1955605, 9, 11, 0, 0, 0, 100, 0, 15000, 15000, 0, 0, 0, 0, 12, 19647, 3, 151000, 0, 0, 0, 8, 0, 0, 0, 0, -1422.79, 7280.64, 25.6881, 5.35816, 'Thrall - On Script - Spawn Mini Thrall - Despawn after 151s'),
(1955605, 9, 12, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 12, 18075, 3, 111000, 0, 0, 0, 8, 0, 0, 0, 0, -1415.73, 7271.58, 25.4931, 2.40855, 'Thrall - On Script - Spawn Mannoroth - Despawn after 111s'),
(1955605, 9, 13, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 12, 18076, 3, 151000, 0, 0, 0, 8, 0, 0, 0, 0, -1426, 7276.04, 25.8075, 5.88176, 'Thrall - On Script - Spawn Grom Hellscream - Despawn after 151s');
