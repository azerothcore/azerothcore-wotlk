-- DB update 2026_12_20_00 -> 2026_12_21_00
-- Fishing Extravaganza world states moved from 197-200 to 20009-20012, carrying the saved values over
DELETE `new_ws` FROM `worldstates` AS `new_ws` INNER JOIN `worldstates` AS `old_ws` ON `old_ws`.`entry` + 19812 = `new_ws`.`entry` WHERE `new_ws`.`entry` BETWEEN 20009 AND 20012;
INSERT INTO `worldstates` (`entry`, `value`, `comment`) SELECT `entry` + 19812, `value`, `comment` FROM `worldstates` WHERE `entry` BETWEEN 197 AND 200;
DELETE FROM `worldstates` WHERE `entry` BETWEEN 197 AND 200;
