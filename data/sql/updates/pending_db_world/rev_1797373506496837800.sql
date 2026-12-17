-- Nether Vapor (Kael'thas Sunstrider): four summon spells, lightning visual, flight
DELETE FROM `spell_script_names` WHERE `spell_id` IN (35861, 35862, 35863, 35864, 45960);
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(35861, 'spell_kaelthas_summon_nether_vapor_effect'),
(35862, 'spell_kaelthas_summon_nether_vapor_effect'),
(35863, 'spell_kaelthas_summon_nether_vapor_effect'),
(35864, 'spell_kaelthas_summon_nether_vapor_effect'),
(45960, 'spell_kaelthas_nether_vapor_lightning');

UPDATE `creature_template_addon` SET `auras` = '35858 35879 45960' WHERE `entry` = 21002;

DELETE FROM `creature_template_movement` WHERE `CreatureId` = 21002;
INSERT INTO `creature_template_movement` (`CreatureId`, `Ground`, `Swim`, `Flight`, `Rooted`, `Chase`, `Random`, `InteractionPauseTimer`) VALUES
(21002, 1, 0, 1, 0, 0, 0, NULL);
