-- --------------------------------------------------------------------------------------------
-- Dalaran (Northrend, map 571)
-- Archmage Lan'dalock (Entry 20735): weekly raid boss images
-- Image hover, anim tier, sheathed weapon, channel target; image bunny flight path
-- -------------------------------------------
-- Weekly raid boss images (Entry 37849-37864)
DELETE FROM `creature_template_movement` WHERE `CreatureId` IN (37849, 37850, 37851, 37853, 37854, 37855, 37856, 37858, 37859, 37861, 37862, 37864);
INSERT INTO `creature_template_movement` (`CreatureId`, `Ground`, `Swim`, `Flight`, `Rooted`, `Chase`, `Random`, `InteractionPauseTimer`) VALUES
(37849, 0, 0, 1, 0, 0, 0, NULL),
(37850, 0, 0, 1, 0, 0, 0, NULL),
(37851, 0, 0, 1, 0, 0, 0, NULL),
(37853, 0, 0, 1, 0, 0, 0, NULL),
(37854, 0, 0, 1, 0, 0, 0, NULL),
(37855, 0, 0, 1, 0, 0, 0, NULL),
(37856, 0, 0, 1, 0, 0, 0, NULL),
(37858, 0, 0, 1, 0, 0, 0, NULL),
(37859, 0, 0, 1, 0, 0, 0, NULL),
(37861, 0, 0, 1, 0, 0, 0, NULL),
(37862, 0, 0, 1, 0, 0, 0, NULL),
(37864, 0, 0, 1, 0, 0, 0, NULL);

DELETE FROM `creature_template_addon` WHERE `entry` IN (37849, 37850, 37851, 37853, 37854, 37855, 37856, 37858, 37859, 37861, 37862, 37864);
INSERT INTO `creature_template_addon` (`entry`, `path_id`, `mount`, `bytes1`, `bytes2`, `emote`, `visibilityDistanceType`, `auras`) VALUES
(37849, 0, 0, 50331648, 0, 0, 0, ''),
(37850, 0, 0, 50331648, 0, 0, 0, ''),
(37851, 0, 0, 50331648, 0, 0, 0, ''),
(37853, 0, 0, 50331648, 0, 0, 0, ''),
(37854, 0, 0, 50331648, 0, 0, 0, ''),
(37855, 0, 0, 50331648, 0, 0, 0, ''),
(37856, 0, 0, 50331648, 0, 0, 0, ''),
(37858, 0, 0, 50331648, 0, 0, 0, ''),
(37859, 0, 0, 50331648, 0, 0, 0, ''),
(37861, 0, 0, 50331648, 0, 0, 0, ''),
(37862, 0, 0, 50331648, 0, 0, 0, ''),
(37864, 0, 0, 50331648, 0, 0, 0, '');
-- Northrend Heroic Image Channel (Spell 60316)
-- Targets the image bunnies
DELETE FROM `conditions` WHERE (`SourceTypeOrReferenceId` = 13) AND (`SourceGroup` = 1) AND (`SourceEntry` = 60316);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(13, 1, 60316, 0, 0, 31, 0, 3, 32265, 0, 0, 0, 0, '', 'Northrend Heroic Image Channel - target Northrend Daily Dungeon Image Bunny');
-- Northrend Daily Dungeon Image Bunny (Entry 32265, GUID 97334)
-- Flies its existing path 973340
UPDATE `creature` SET `MovementType` = 2 WHERE (`id` = 32265) AND (`guid` = 97334);
UPDATE `creature_addon` SET `bytes1` = 50331648 WHERE (`guid` = 97334);
UPDATE `waypoint_data` SET `velocity` = 0.88 WHERE (`id` = 973340);
-- Northrend Daily Dungeon Image Bunny (Entry 32265, GUID 97262)
-- Flies its loop
UPDATE `creature` SET `MovementType` = 2 WHERE (`id` = 32265) AND (`guid` = 97262);
UPDATE `creature_addon` SET `path_id` = 972620 WHERE (`guid` = 97262);

DELETE FROM `waypoint_data` WHERE (`id` = 972620);
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(972620, 1, 5702.811, 581.7538, 653.74524, NULL, 0.88, 0, 1, 0, 0, 100, 0),
(972620, 2, 5705.1387, 582.55286, 653.74524, NULL, 0.88, 0, 1, 0, 0, 100, 0),
(972620, 3, 5705.592, 585.3252, 653.74524, NULL, 0.88, 0, 1, 0, 0, 100, 0),
(972620, 4, 5703.836, 586.7424, 653.74524, NULL, 0.88, 0, 1, 0, 0, 100, 0),
(972620, 5, 5701.0835, 585.70807, 653.74524, NULL, 0.88, 0, 1, 0, 0, 100, 0),
(972620, 6, 5700.9546, 583.2167, 653.74524, NULL, 0.88, 0, 1, 0, 0, 100, 0);
