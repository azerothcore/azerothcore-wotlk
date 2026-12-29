-- DB update 2026_12_27_00 -> 2026_12_27_01
-- BOTM - Empty Bottle Throw - Resolve
DELETE FROM `spell_script_names` WHERE `spell_id` = 51694 AND `ScriptName` = 'spell_brewfest_botm_empty_bottle_throw_resolve';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(51694, 'spell_brewfest_botm_empty_bottle_throw_resolve');
