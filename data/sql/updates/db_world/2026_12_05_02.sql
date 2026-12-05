-- DB update 2026_12_05_01 -> 2026_12_05_02
-- Argent Squire greeting
DELETE FROM `gossip_menu` WHERE `MenuID` = 10318 AND `TextID` = 14324;
INSERT INTO `gossip_menu` (`MenuID`, `TextID`) VALUES
(10318, 14324);

-- Argent Squire, Argent Gruntling: remove UNIT_NPC_FLAG_VENDOR
UPDATE `creature_template` SET `npcflag` = `npcflag` & ~128, `VerifiedBuild` = 50664 WHERE `entry` = 33238;
UPDATE `creature_template` SET `npcflag` = `npcflag` & ~128, `VerifiedBuild` = 52237 WHERE `entry` = 33239;

DELETE FROM `spell_script_names` WHERE `spell_id` IN (62727, 62728, 63438, 63439, 63440, 63441, 63442, 63443, 63444, 63445, 63446, 63448, 63449, 63450, 63451, 63452, 63453, 63454, 63455, 63456, 64880);
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(62728, 'spell_pet_gen_argent_pony_pennant_helper'),
(63448, 'spell_pet_gen_argent_pony_pennant_helper'),
(63449, 'spell_pet_gen_argent_pony_pennant_helper'),
(63450, 'spell_pet_gen_argent_pony_pennant_helper'),
(63451, 'spell_pet_gen_argent_pony_pennant_helper'),
(63452, 'spell_pet_gen_argent_pony_pennant_helper'),
(63453, 'spell_pet_gen_argent_pony_pennant_helper'),
(63454, 'spell_pet_gen_argent_pony_pennant_helper'),
(63455, 'spell_pet_gen_argent_pony_pennant_helper'),
(63456, 'spell_pet_gen_argent_pony_pennant_helper'),
(62727, 'spell_pet_gen_argent_pony_select_own_pony'),
(63438, 'spell_pet_gen_argent_pony_select_own_pony'),
(63439, 'spell_pet_gen_argent_pony_select_own_pony'),
(63440, 'spell_pet_gen_argent_pony_select_own_pony'),
(63441, 'spell_pet_gen_argent_pony_select_own_pony'),
(63442, 'spell_pet_gen_argent_pony_select_own_pony'),
(63443, 'spell_pet_gen_argent_pony_select_own_pony'),
(63444, 'spell_pet_gen_argent_pony_select_own_pony'),
(63445, 'spell_pet_gen_argent_pony_select_own_pony'),
(63446, 'spell_pet_gen_argent_pony_select_own_pony'),
(64880, 'spell_pet_gen_argent_pony_select_own_pony');
