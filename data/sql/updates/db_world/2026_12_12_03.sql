-- DB update 2026_12_12_02 -> 2026_12_12_03
--
DELETE FROM `waypoints` WHERE `entry` = 3984;

DELETE FROM `waypoint_data` WHERE `id` IN (170900, 170901);
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `delay`, `smoothTransition`, `move_type`) VALUES
(170900, 1, 892.09406, -114.06673, 38.315624, NULL, 0, 1, 0),
(170900, 2, 897.07404, -106.28049, 35.39191, NULL, 0, 1, 0),
(170900, 3, 899.12006, -102.96088, 34.44824, NULL, 0, 1, 0),
(170900, 4, 901.42505, -99.777725, 33.797966, NULL, 0, 1, 0),
(170900, 5, 904.47125, -97.75999, 33.867405, NULL, 0, 1, 0),
(170900, 6, 907.62836, -93.57444, 33.8674, NULL, 0, 1, 0),
(170900, 7, 909.2841, -90.86426, 33.8674, NULL, 0, 1, 0),
(170901, 1, 904.07446, -97.975914, 33.867405, NULL, 0, 1, 0),
(170901, 2, 900.892, -102.92393, 34.20761, NULL, 0, 1, 0),
(170901, 3, 897.8737, -107.04454, 35.471855, NULL, 0, 1, 0),
(170901, 4, 892.82324, -113.75391, 38.0799, NULL, 0, 1, 0),
(170901, 5, 890.92395, -116.76308, 38.476776, NULL, 0, 1, 0),
(170901, 6, 888.1424, -121.85043, 38.476776, NULL, 0, 1, 0);

UPDATE `creature_text` SET `Emote` = 6 WHERE `CreatureID` = 3984 AND `GroupID` = 0 AND `ID` = 0;
UPDATE `creature_text` SET `Emote` = 1 WHERE `CreatureID` = 3985 AND `GroupID` = 0 AND `ID` = 0;
UPDATE `creature_text` SET `Emote` = 1 WHERE `CreatureID` = 3984 AND `GroupID` = 1 AND `ID` = 0;
UPDATE `creature_text` SET `Emote` = 11 WHERE `CreatureID` = 3985 AND `GroupID` = 1 AND `ID` = 0;
UPDATE `creature_text` SET `Emote` = 1 WHERE `CreatureID` = 3984 AND `GroupID` = 2 AND `ID` = 0;

UPDATE `creature` SET `position_x` = 888.1424, `position_y` = -121.85043, `position_z` = 38.476776, `orientation` = 1.082104, `VerifiedBuild` = 52237 WHERE `id` = 3984 AND `guid` = 17090;

DELETE FROM `smart_scripts` WHERE (`source_type` = 0 AND `entryorguid` = 3984);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(3984, 0, 0, 0, 11, 0, 100, 0, 0, 0, 0, 0, 0, 0, 80, 398400, 0, 1, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Nancy Vishas - On Respawn - Run Script'),
(3984, 0, 1, 0, 109, 0, 100, 0, 0, 170900, 0, 0, 0, 0, 80, 398401, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Nancy Vishas - On Path 170900 Finished - Run Script'),
(3984, 0, 2, 0, 109, 0, 100, 0, 0, 170901, 0, 0, 0, 0, 66, 0, 0, 0, 0, 0, 0, 8, 0, 0, 0, 0, 0, 0, 0, 1.082104, 'Nancy Vishas - On Path 170901 Finished - Set Orientation 1.082104'),
(3984, 0, 3, 0, 109, 0, 100, 0, 0, 170901, 0, 0, 0, 0, 101, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Nancy Vishas - On Path 170901 Finished - Set Home Position'),
(3984, 0, 4, 0, 109, 0, 100, 0, 0, 170901, 0, 0, 0, 0, 80, 398402, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Nancy Vishas - On Path 170901 Finished - Run Script'),
(3984, 0, 5, 0, 2, 0, 100, 1, 1, 15, 0, 0, 0, 0, 25, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 'Nancy Vishas - Between 1-15% Health - Flee For Assist (No Repeat)');

DELETE FROM `smart_scripts` WHERE (`source_type` = 9 AND `entryorguid` = 398400);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(398400, 9, 0, 0, 0, 0, 100, 0, 60000, 180000, 0, 0, 0, 0, 66, 0, 0, 0, 0, 0, 0, 19, 3985, 6, 0, 0, 0, 0, 0, 0, 'Nancy Vishas - Actionlist - Set Orientation Closest Creature \'Grandpa Vishas\''),
(398400, 9, 1, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Nancy Vishas - Actionlist - Say Line 0'),
(398400, 9, 2, 0, 0, 0, 100, 0, 3235, 3246, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 19, 3985, 6, 0, 0, 0, 0, 0, 0, 'Nancy Vishas - Actionlist - Say Line 0 (Grandpa Vishas)'),
(398400, 9, 3, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 231, 2, 0, 0, 0, 0, 0, 19, 3985, 6, 0, 0, 0, 0, 0, 0, 'Nancy Vishas - Actionlist - Set Target Orientation'),
(398400, 9, 4, 0, 0, 0, 100, 0, 3221, 3232, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Nancy Vishas - Actionlist - Say Line 1'),
(398400, 9, 5, 0, 0, 0, 100, 0, 3230, 3251, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 19, 3985, 6, 0, 0, 0, 0, 0, 0, 'Nancy Vishas - Actionlist - Say Line 1 (Grandpa Vishas)'),
(398400, 9, 6, 0, 0, 0, 100, 0, 3233, 3251, 0, 0, 0, 0, 1, 2, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Nancy Vishas - Actionlist - Say Line 2'),
(398400, 9, 7, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 232, 170900, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Nancy Vishas - Actionlist - Start Path 170900');

DELETE FROM `smart_scripts` WHERE (`source_type` = 9 AND `entryorguid` = 398401);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(398401, 9, 0, 0, 0, 0, 100, 0, 81056, 107172, 0, 0, 0, 0, 1, 3, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Nancy Vishas - Actionlist - Say Line 3'),
(398401, 9, 1, 0, 0, 0, 100, 0, 6341, 6444, 0, 0, 0, 0, 232, 170901, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Nancy Vishas - Actionlist - Start Path 170901'),
(398401, 9, 2, 0, 0, 0, 100, 0, 107, 136, 0, 0, 0, 0, 1, 4, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Nancy Vishas - Actionlist - Say Line 4');

DELETE FROM `smart_scripts` WHERE (`source_type` = 9 AND `entryorguid` = 398402);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(398402, 9, 0, 0, 0, 0, 100, 0, 318963, 336701, 0, 0, 0, 0, 66, 0, 0, 0, 0, 0, 0, 19, 3985, 6, 0, 0, 0, 0, 0, 0, 'Nancy Vishas - Actionlist - Set Orientation Closest Creature \'Grandpa Vishas\''),
(398402, 9, 1, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Nancy Vishas - Actionlist - Say Line 0'),
(398402, 9, 2, 0, 0, 0, 100, 0, 3235, 3246, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 19, 3985, 6, 0, 0, 0, 0, 0, 0, 'Nancy Vishas - Actionlist - Say Line 0 (Grandpa Vishas)'),
(398402, 9, 3, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 231, 2, 0, 0, 0, 0, 0, 19, 3985, 6, 0, 0, 0, 0, 0, 0, 'Nancy Vishas - Actionlist - Set Target Orientation'),
(398402, 9, 4, 0, 0, 0, 100, 0, 3221, 3232, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Nancy Vishas - Actionlist - Say Line 1'),
(398402, 9, 5, 0, 0, 0, 100, 0, 3230, 3251, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 19, 3985, 6, 0, 0, 0, 0, 0, 0, 'Nancy Vishas - Actionlist - Say Line 1 (Grandpa Vishas)'),
(398402, 9, 6, 0, 0, 0, 100, 0, 3233, 3251, 0, 0, 0, 0, 1, 2, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Nancy Vishas - Actionlist - Say Line 2'),
(398402, 9, 7, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 232, 170900, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Nancy Vishas - Actionlist - Start Path 170900');
