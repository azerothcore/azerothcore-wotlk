-- DB update 2026_12_24_05 -> 2026_12_24_06
--
DELETE FROM `creature_text_option_sets` WHERE `SetID` = 9;
INSERT INTO `creature_text_option_sets` (`SetID`, `Cooldown`, `TriggerChance`, `PlayerOnly`, `comment`) VALUES
(9, 0, 17, 0, 'Chance-based: 17% trigger, no cooldown');

-- Sartharion SAY_SARTHARION_CYCLONE
DELETE FROM `creature_text_options` WHERE `CreatureID` = 28860 AND `GroupID` = 7;
INSERT INTO `creature_text_options` (`CreatureID`, `GroupID`, `OptionSetID`) VALUES
(28860, 7, 9);
