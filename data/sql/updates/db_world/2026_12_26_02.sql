-- DB update 2026_12_26_01 -> 2026_12_26_02
--
-- Crimson Courier (12337) leads her four Crimson Bodyguards (13118), who walk around her
DELETE FROM `creature_formations` WHERE `memberGUID` IN (92287, 92288, 92289, 92290, 92291);
INSERT INTO `creature_formations` (`leaderGUID`, `memberGUID`, `dist`, `angle`, `groupAI`) VALUES
(92287, 92287, 0, 0, 515),
(92287, 92288, 3, 45, 515),
(92287, 92289, 3, 135, 515),
(92287, 92290, 3, 225, 515),
(92287, 92291, 3, 315, 515);

-- The guards follow the courier, so they no longer need a path of their own
UPDATE `creature` SET `MovementType` = 0 WHERE `id` = 13118 AND `guid` IN (92288, 92289, 92290, 92291);
DELETE FROM `creature_addon` WHERE `guid` IN (92288, 92289, 92290, 92291);
DELETE FROM `waypoint_data` WHERE `id` IN (922880, 922890, 922900, 922910);
