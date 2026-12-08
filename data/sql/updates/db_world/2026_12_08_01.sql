-- DB update 2026_12_08_00 -> 2026_12_08_01
--
DELETE FROM `spell_script_names` WHERE `spell_id` = 61242 AND `ScriptName` = 'spell_gen_parachute';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(61242, 'spell_gen_parachute');
