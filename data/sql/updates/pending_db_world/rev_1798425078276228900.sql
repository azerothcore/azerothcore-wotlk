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
-- Targets the image bunny
DELETE FROM `conditions` WHERE (`SourceTypeOrReferenceId` = 13) AND (`SourceGroup` = 1) AND (`SourceEntry` = 60316);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(13, 1, 60316, 0, 0, 31, 0, 3, 32265, 0, 0, 0, 0, '', 'Northrend Heroic Image Channel - target Northrend Daily Dungeon Image Bunny');
-- Northrend Daily Dungeon Image Bunny (Entry 32265, GUID 97334)
-- Flies its existing path 973340 at its walk speed
UPDATE `creature` SET `MovementType` = 2 WHERE (`id` = 32265) AND (`guid` = 97334);
UPDATE `creature_addon` SET `bytes1` = 50331648 WHERE (`guid` = 97334);
-- Northrend Daily Dungeon Image Bunny (Entry 32265, GUID 97262)
-- Removed: its loop belongs to the heroic daily images, only one bunny flies there with the weekly images
DELETE FROM `creature` WHERE (`id` = 32265) AND (`guid` = 97262);
DELETE FROM `creature_addon` WHERE (`guid` = 97262);
