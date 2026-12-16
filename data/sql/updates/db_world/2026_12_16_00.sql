-- DB update 2026_12_15_06 -> 2026_12_16_00
--
DELETE FROM `spell_script_names` WHERE `spell_id` = 7386 AND `ScriptName` = 'spell_warr_sunder_armor';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(7386, 'spell_warr_sunder_armor');
