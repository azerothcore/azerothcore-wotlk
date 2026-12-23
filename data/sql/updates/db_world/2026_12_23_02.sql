-- DB update 2026_12_23_01 -> 2026_12_23_02
-- 34480 - Gravity Lapse
DELETE FROM `spell_script_names` WHERE `spell_id` = 34480;
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(34480, 'spell_kaelthas_gravity_lapse_knockback');
