-- Conflagration (42380): effect 0 deals a percentage of maximum health
DELETE FROM `spell_script_names` WHERE `spell_id` = 42380;
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(42380, 'spell_hallows_end_conflagration');
