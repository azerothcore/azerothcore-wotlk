-- DB update 2026_12_21_02 -> 2026_12_21_03
--
ALTER TABLE `warden_checks` MODIFY COLUMN `result` VARCHAR(48) DEFAULT NULL;
DELETE FROM `warden_checks` WHERE `id` IN (797, 798, 799);
INSERT INTO `warden_checks` (`id`, `type`, `data`, `str`, `address`, `length`, `result`, `comment`) VALUES
(797, 243, '', '', 8491536, 16, '558BEC518305A013D40001A19C13D400', 'FrameScript::Execute'),
(798, 243, '', '', 8714336, 15, '558BEC8B4D108B450C83EC0883F903', 'FrameScript::lua_loadbuffer'),
(799, 243, '', '', 5316832, 16, '56E88A973000E8B5BA1000E8D0A90D00', 'LoadScriptFunctions');
