-- DB update 2026_12_17_05 -> 2026_12_17_06
-- Tiny Arcane Construct (18237) and Trayanise (18230), Eversong Woods: the Construct runs its sniffed loop from
-- waypoint_data and Trayanise follows it as a formation member, replacing SAI WP_START on the waypoints table and
-- an SAI follow re-issued every 500 ms
UPDATE `creature` SET `MovementType` = 2 WHERE `id` = 18237 AND `guid` = 65505; -- Tiny Arcane Construct (was 0)
UPDATE `creature_addon` SET `path_id` = 655050 WHERE `guid` = 65505; -- Tiny Arcane Construct (was 0)

DELETE FROM `waypoint_data` WHERE `id` = 655050;
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(655050, 1, 9874.85, -7163.03, 30.9914, NULL, 0, 0, 0, 1, 0, 100, 0),
(655050, 2, 9867.52, -7139.58, 30.875, NULL, 0, 0, 0, 1, 0, 100, 0),
(655050, 3, 9854.37, -7131.53, 30.8774, NULL, 0, 0, 0, 1, 0, 100, 0),
(655050, 4, 9848.94, -7149.69, 30.8747, NULL, 0, 0, 0, 1, 0, 100, 0),
(655050, 5, 9847.66, -7158.15, 30.8734, NULL, 0, 0, 0, 1, 0, 100, 0),
(655050, 6, 9853.53, -7164.35, 30.9347, NULL, 0, 0, 0, 1, 0, 100, 0),
(655050, 7, 9862.18, -7171.12, 31.019, NULL, 0, 0, 0, 1, 0, 100, 0),
(655050, 8, 9873.93, -7174.14, 31.0385, NULL, 0, 0, 0, 1, 0, 100, 0),
(655050, 9, 9883.5, -7173.19, 31.0277, NULL, 0, 0, 0, 1, 0, 100, 0),
(655050, 10, 9890.32, -7171.36, 32.045, NULL, 0, 0, 0, 1, 0, 100, 0),
(655050, 11, 9895.21, -7175.82, 31.8748, NULL, 0, 0, 0, 1, 0, 100, 0),
(655050, 12, 9893.69, -7182.64, 31.0273, NULL, 0, 0, 0, 1, 0, 100, 0),
(655050, 13, 9895.6, -7193.97, 31.0411, NULL, 0, 0, 0, 1, 0, 100, 0),
(655050, 14, 9906.29, -7211.05, 30.9041, NULL, 0, 0, 0, 1, 0, 100, 0),
(655050, 15, 9914.21, -7215.01, 30.8341, NULL, 0, 0, 0, 1, 0, 100, 0),
(655050, 16, 9930.76, -7214.39, 30.863, NULL, 0, 0, 0, 1, 0, 100, 0),
(655050, 17, 9940.47, -7221.49, 30.8654, NULL, 0, 0, 0, 1, 0, 100, 0),
(655050, 18, 9954.36, -7211.77, 30.8724, NULL, 0, 0, 0, 1, 0, 100, 0),
(655050, 19, 9953.68, -7204.06, 30.874, NULL, 0, 0, 0, 1, 0, 100, 0),
(655050, 20, 9941.92, -7198.43, 30.8715, NULL, 0, 0, 0, 1, 0, 100, 0),
(655050, 21, 9926.17, -7194.54, 30.8717, NULL, 0, 0, 0, 1, 0, 100, 0),
(655050, 22, 9915.13, -7188.17, 30.9125, NULL, 0, 0, 0, 1, 0, 100, 0),
(655050, 23, 9897.4, -7190.36, 31.0304, NULL, 0, 0, 0, 1, 0, 100, 0),
(655050, 24, 9885.16, -7178.05, 31.0341, NULL, 0, 0, 0, 1, 0, 100, 0);

DELETE FROM `creature_formations` WHERE `memberGUID` IN (65505, 65501);
INSERT INTO `creature_formations` (`leaderGUID`, `memberGUID`, `dist`, `angle`, `groupAI`, `point_1`, `point_2`) VALUES
(65505, 65505, 0, 0, 515, 0, 0),
(65505, 65501, 5, 180, 515, 0, 0);

DELETE FROM `smart_scripts` WHERE `source_type` = 0 AND `entryorguid` IN (18237, 18230);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(18230, 0, 1, 0, 1, 0, 100, 0, 0, 60000, 180000, 300000, 0, 0, 1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 'Trayanise - OOC - Say Line 0');
UPDATE `creature_template` SET `AIName` = '' WHERE `entry` = 18237; -- Tiny Arcane Construct (was SmartAI)
DELETE FROM `waypoints` WHERE `entry` = 18237;
