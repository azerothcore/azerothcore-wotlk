--
DELETE FROM `disables` WHERE `sourceType` = 0 AND `entry` = 56161;
INSERT INTO `disables` (`sourceType`, `entry`, `flags`, `params_0`, `params_1`, `comment`) VALUES
(0, 56161, 64, '', '', 'Glyph of Prayer of Healing - Ignore LOS');
