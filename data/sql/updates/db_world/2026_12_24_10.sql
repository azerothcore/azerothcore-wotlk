-- DB update 2026_12_24_09 -> 2026_12_24_10
--
-- Twilight Marauder Morna (15541) leads her two Twilight Marauders (15542) in one formation
DELETE FROM `creature_formations` WHERE `memberGUID` IN (43201, 43202, 43203);
INSERT INTO `creature_formations` (`leaderGUID`, `memberGUID`, `dist`, `angle`, `groupAI`) VALUES
(43201, 43201, 0, 0, 515),
(43201, 43202, 5, 225, 515),
(43201, 43203, 5, 135, 515);

-- The guards follow Morna, so they no longer need a path of their own
UPDATE `creature` SET `MovementType` = 0 WHERE `id` = 15542 AND `guid` IN (43202, 43203);
DELETE FROM `creature_addon` WHERE `guid` IN (43202, 43203);
DELETE FROM `waypoint_data` WHERE `id` IN (432020, 432030);
