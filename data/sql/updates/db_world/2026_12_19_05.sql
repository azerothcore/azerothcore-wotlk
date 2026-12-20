-- DB update 2026_12_19_04 -> 2026_12_19_05
-- Nether Vapor (Kael'thas Sunstrider): four summon spells, lightning visual, player targeting, flight, not selectable
DELETE FROM `spell_script_names` WHERE `spell_id` IN (35861, 35862, 35863, 35864, 35880, 45960);
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(35861, 'spell_kaelthas_summon_nether_vapor_effect'),
(35862, 'spell_kaelthas_summon_nether_vapor_effect'),
(35863, 'spell_kaelthas_summon_nether_vapor_effect'),
(35864, 'spell_kaelthas_summon_nether_vapor_effect'),
(35880, 'spell_kaelthas_nether_vapor_target_player'),
(45960, 'spell_kaelthas_nether_vapor_lightning');

UPDATE `creature_template_addon` SET `auras` = '35858 35879 45960' WHERE `entry` = 21002;

UPDATE `creature_template` SET `AIName` = '', `ScriptName` = 'npc_kaelthas_nether_vapor' WHERE `entry` = 21002;

-- CREATURE_FLAG_EXTRA_IGNORE_PATHFINDING: within 7 yd of the floor, pathfinding would route the vapor's moves along it
UPDATE `creature_template` SET `flags_extra` = `flags_extra` | 536870912 WHERE `entry` = 21002;

-- UNIT_FLAG_NOT_SELECTABLE
UPDATE `creature_template` SET `unit_flags` = `unit_flags` | 33554432, `VerifiedBuild` = 54261 WHERE `entry` = 21002;

DELETE FROM `creature_template_movement` WHERE `CreatureId` = 21002;
INSERT INTO `creature_template_movement` (`CreatureId`, `Ground`, `Swim`, `Flight`, `Rooted`, `Chase`, `Random`, `InteractionPauseTimer`) VALUES
(21002, 1, 0, 1, 0, 0, 0, NULL);
