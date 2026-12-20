-- DB update 2026_12_20_05 -> 2026_12_20_06
--
DELETE FROM `smart_scripts` WHERE `entryorguid` = 2690200 AND `source_type` = 9;
DELETE FROM `creature_text` WHERE `CreatureID` = 26902 AND `GroupID` = 0;
DELETE FROM `creature_text_locale` WHERE `CreatureID` = 26902 AND `GroupID` = 0;
