-- DB update 2026_12_13_01 -> 2026_12_13_02
-- Replace the SCRIPT_COMMAND_CAST_SPELL waypoint scripts 1038, 1077, 1079 and 1136 with SmartAI.
-- The old scripts logged "no target unit found" errors when the target creature was dead or out of range.
DELETE FROM `waypoint_scripts` WHERE `id` IN (1038, 1077, 1079, 1136);
UPDATE `waypoint_data` SET `action` = 0 WHERE `id` = 990290 AND `point` = 3;
UPDATE `waypoint_data` SET `action` = 0 WHERE `id` = 1147810 AND `point` IN (3, 8);

-- Invis Legion Hold Caster used a single static waypoint as a 3 second timer; use ON_UPDATE instead.
DELETE FROM `waypoint_data` WHERE `id` IN (748780, 748790, 748800, 748810);
UPDATE `creature_addon` SET `path_id` = 0 WHERE `guid` IN (74878, 74879, 74880, 74881);
UPDATE `creature` SET `MovementType` = 0 WHERE `guid` IN (74878, 74879, 74880, 74881) AND `id` = 21403;

UPDATE `creature_template` SET `AIName` = 'SmartAI' WHERE `entry` IN (28706, 29640, 21403);

DELETE FROM `smart_scripts` WHERE `entryorguid` IN (28706, 29640, 21403) AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(28706, 0, 0, 0, 108, 0, 100, 0, 3, 990290, 0, 0, 0, 0, 11, 746, 0, 0, 0, 0, 0, 19, 32652, 5, 0, 0, 0, 0, 0, 0, 'Olisarra the Kind - On Waypoint 3 Reached - Cast First Aid on Wounded Dalaran Watcher'),
(29640, 0, 0, 0, 108, 0, 100, 0, 3, 1147810, 0, 0, 0, 0, 11, 746, 0, 0, 0, 0, 0, 19, 32651, 5, 0, 0, 0, 0, 0, 0, 'Josie Birch - On Waypoint 3 Reached - Cast First Aid on Wounded Dalaran Shield Guard'),
(29640, 0, 1, 0, 108, 0, 100, 0, 8, 1147810, 0, 0, 0, 0, 11, 746, 0, 0, 0, 0, 0, 19, 32650, 5, 0, 0, 0, 0, 0, 0, 'Josie Birch - On Waypoint 8 Reached - Cast First Aid on Wounded Dalaran Protector'),
(21403, 0, 0, 0, 60, 0, 100, 0, 3000, 3000, 3000, 3000, 0, 0, 11, 36804, 0, 0, 0, 0, 0, 19, 21404, 30, 0, 0, 0, 0, 0, 0, 'Invis Legion Hold Caster - On Update - Cast Spell on Legion Hold Fel Reaver');
