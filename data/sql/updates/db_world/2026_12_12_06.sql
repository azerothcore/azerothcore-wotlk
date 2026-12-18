-- DB update 2026_12_12_05 -> 2026_12_12_06
--
DELETE FROM `spell_script_names` WHERE `spell_id` = 34701 AND `ScriptName` = 'spell_pet_snake_trap_random_aggro';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(34701, 'spell_pet_snake_trap_random_aggro');
