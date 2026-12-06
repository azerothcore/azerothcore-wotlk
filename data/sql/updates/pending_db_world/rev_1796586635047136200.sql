-- Spark of Life, Embrace of the Spider and Soul Preserver: also proc from casting a HoT
UPDATE `spell_proc` SET `SpellTypeMask` = 7 WHERE `SpellId` IN (60490, 60519);
UPDATE `spell_proc` SET `SpellTypeMask` = 6 WHERE `SpellId` = 60510;
DELETE FROM `spell_script_names` WHERE `spell_id` IN (60490, 60519) AND `ScriptName` = 'spell_item_proc_on_hot_cast';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(60490, 'spell_item_proc_on_hot_cast'),
(60519, 'spell_item_proc_on_hot_cast');
