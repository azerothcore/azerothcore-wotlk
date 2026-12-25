-- DB update 2026_12_25_00 -> 2026_12_25_01
-- Revantusk Watchers (14730) on the pier: one shared two-way path, walked in formation
DELETE FROM `waypoint_scripts` WHERE `id` IN (928980, 928990);

DELETE FROM `waypoint_data` WHERE `id` IN (928980, 928990);
INSERT INTO `waypoint_data` (`id`, `point`, `position_x`, `position_y`, `position_z`, `orientation`, `velocity`, `delay`, `smoothTransition`, `move_type`, `action`, `action_chance`, `wpguid`) VALUES
(928980, 1, -614.1932, -4653.834, 5.040805, NULL, 0, 0, 0, 0, 0, 100, 0),
(928980, 2, -620.4515, -4667.109, 5.066647, NULL, 0, 0, 0, 0, 0, 100, 0),
(928980, 3, -630.2896, -4686.361, 5.10806, NULL, 0, 0, 0, 0, 0, 100, 0),
(928980, 4, -644.1071, -4714.346, 5.219751, NULL, 0, 0, 0, 0, 0, 100, 0),
(928980, 5, -630.2896, -4686.361, 5.10806, NULL, 0, 0, 0, 0, 0, 100, 0),
(928980, 6, -620.4515, -4667.109, 5.066647, NULL, 0, 0, 0, 0, 0, 100, 0);

-- 92899 no longer walks a path of its own: it follows 92898
UPDATE `creature` SET `MovementType` = 0 WHERE `id` = 14730 AND `guid` = 92899;
UPDATE `creature_addon` SET `path_id` = 0 WHERE `guid` = 92899;

DELETE FROM `creature_formations` WHERE `memberGUID` IN (92898, 92899);
INSERT INTO `creature_formations` (`leaderGUID`, `memberGUID`, `dist`, `angle`, `groupAI`, `point_1`, `point_2`) VALUES
(92898, 92898, 0, 0, 3, 0, 0),
(92898, 92899, 3, 180, 515, 0, 0);
