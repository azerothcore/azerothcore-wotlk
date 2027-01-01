-- DB update 2027_01_01_09 -> 2027_01_01_10
-- Arzeth the Merciless (19354): repeat the patrol, it stopped after one lap
UPDATE `smart_scripts` SET `action_param2` = 1 WHERE `entryorguid` = 19354 AND `source_type` = 0 AND `id` = 7 AND `link` = 0;

-- Eye of Dar'Khan (16320): this spawn's path was stored under guid 82720, which doesn't exist
DELETE FROM `creature_addon` WHERE `guid` = 82897;
INSERT INTO `creature_addon` (`guid`, `path_id`, `mount`, `bytes1`, `bytes2`, `emote`, `visibilityDistanceType`, `auras`) VALUES
(82897, 827200, 0, 0, 1, 0, 0, '');
