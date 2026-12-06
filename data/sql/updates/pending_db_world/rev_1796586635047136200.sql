-- On-cast healing trinkets: also proc from casting a HoT
UPDATE `spell_proc` SET `SpellTypeMask` = 7 WHERE `SpellId` IN (49622, 60490, 60519, 64738, 65002);
UPDATE `spell_proc` SET `SpellTypeMask` = 6 WHERE `SpellId` = 60510;
DELETE FROM `spell_script_names` WHERE `spell_id` IN (49622, 60490, 60519, 60524, 64738, 65002) AND `ScriptName` = 'spell_item_proc_on_hot_cast';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(49622, 'spell_item_proc_on_hot_cast'),
(60490, 'spell_item_proc_on_hot_cast'),
(60519, 'spell_item_proc_on_hot_cast'),
(60524, 'spell_item_proc_on_hot_cast'),
(64738, 'spell_item_proc_on_hot_cast'),
(65002, 'spell_item_proc_on_hot_cast');
