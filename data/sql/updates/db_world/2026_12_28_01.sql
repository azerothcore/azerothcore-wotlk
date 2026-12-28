-- DB update 2026_12_28_00 -> 2026_12_28_01
-- Remove obsolete spell script for Item - Rogue T10 4P Bonus (70803) so its finish-phase proc triggers Mayhem (70802)
DELETE FROM `spell_script_names` WHERE `spell_id` = 70803 AND `ScriptName` = 'spell_gen_proc_not_self';
