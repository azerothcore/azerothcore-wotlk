-- Use monster chat types for Nefarian and Khanok texts
UPDATE `creature_text` SET `Type` = 14 WHERE `CreatureID` = 11583 AND `GroupID` = 15 AND `ID` = 0;
UPDATE `creature_text` SET `Type` = 12 WHERE `CreatureID` = 32511 AND `GroupID` = 0 AND `ID` = 0;

-- Fix swapped and mismatched gossip option text links for Majordomo Executus and Rabine Saturna
UPDATE `gossip_menu_option` SET `OptionBroadcastTextID` = 7646 WHERE `MenuID` = 4093 AND `OptionID` = 0;
UPDATE `gossip_menu_option` SET `OptionBroadcastTextID` = 7675 WHERE `MenuID` = 4108 AND `OptionID` = 0;
UPDATE `gossip_menu_option` SET `OptionBroadcastTextID` = 9544 WHERE `MenuID` = 5768 AND `OptionID` = 0;

-- Fix Moodle creature text links and match text column to linked text
UPDATE `creature_text` SET `BroadcastTextId` = 28395 WHERE `CreatureID` = 28122 AND `GroupID` = 3 AND `ID` = 0;
UPDATE `creature_text` SET `BroadcastTextId` = 28394 WHERE `CreatureID` = 28122 AND `GroupID` = 3 AND `ID` = 1;
UPDATE `creature_text` SET `Text` = 'I\'m the most intelligent, strongest, most cultured gorloc here, yet Soo-say calls all the shots... does that seem right to you?' WHERE `CreatureID` = 28122 AND `GroupID` = 3 AND `ID` = 2;
UPDATE `creature_text` SET `Text` = 'Soo-say didn\'t look into anything when the mosswalkers mentioned strange weather, now they\'re all dead... does that seem right to you?' WHERE `CreatureID` = 28122 AND `GroupID` = 4 AND `ID` = 0;
UPDATE `creature_text` SET `BroadcastTextId` = 28401 WHERE `CreatureID` = 28122 AND `GroupID` = 4 AND `ID` = 1;
UPDATE `creature_text` SET `BroadcastTextId` = 28402 WHERE `CreatureID` = 28122 AND `GroupID` = 4 AND `ID` = 2;
UPDATE `creature_text` SET `BroadcastTextId` = 28399 WHERE `CreatureID` = 28122 AND `GroupID` = 4 AND `ID` = 3;
UPDATE `creature_text` SET `BroadcastTextId` = 28397 WHERE `CreatureID` = 28122 AND `GroupID` = 4 AND `ID` = 4;
UPDATE `creature_text` SET `BroadcastTextId` = 28398 WHERE `CreatureID` = 28122 AND `GroupID` = 4 AND `ID` = 5;

-- Add missing gossip menu rows for submenus and Lexlort
DELETE FROM `gossip_menu` WHERE (`MenuID`, `TextID`) IN ((269, 768), (2190, 2823), (2704, 3424), (4744, 5796), (4745, 5797), (5762, 6947), (8973, 12113));
INSERT INTO `gossip_menu` (`MenuID`, `TextID`) VALUES
(269, 768),
(2190, 2823),
(2704, 3424),
(4744, 5796),
(4745, 5797),
(5762, 6947),
(8973, 12113);

-- Remove unused gossip menu and UNIT_NPC_FLAG_GOSSIP from Winkey
UPDATE `creature_template` SET `gossip_menu_id` = 0, `npcflag` = `npcflag` & ~1 WHERE `entry` = 7770;

-- Switch Lexlort from menu 30200 to menu 5762
UPDATE `creature_template` SET `gossip_menu_id` = 5762 WHERE `entry` = 9080;
DELETE FROM `gossip_menu_option` WHERE `MenuID` = 30200 AND `OptionID` = 0;
DELETE FROM `gossip_menu_option_locale` WHERE `MenuID` = 30200 AND `OptionID` = 0 AND `Locale` IN ('koKR', 'zhCN');

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 15 AND `SourceGroup` IN (5762, 30200) AND `SourceEntry` = 0;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(15, 5762, 0, 0, 0, 2, 0, 11286, 1, 0, 1, 0, 0, '', 'No Item 11286'),
(15, 5762, 0, 0, 0, 8, 0, 4121, 0, 0, 1, 0, 0, '', 'Second Quest not rewarded'),
(15, 5762, 0, 0, 0, 14, 0, 4122, 0, 0, 1, 0, 0, '', 'First Quest Any state');

DELETE FROM `smart_scripts` WHERE `entryorguid` = 9080 AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param6`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(9080, 0, 0, 1, 62, 0, 100, 512, 5762, 0, 0, 0, 0, 0, 56, 11286, 1, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Lexlort - On Gossip Option Selected - Add Item'),
(9080, 0, 1, 0, 61, 0, 100, 512, 0, 0, 0, 0, 0, 0, 72, 0, 0, 0, 0, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0, 0, 'Lexlort - On Gossip Option Selected - Close Gossip');
