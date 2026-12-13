-- DB update 2026_12_13_00 -> 2026_12_13_01
--
DELETE FROM `gossip_menu` WHERE `MenuID` = 3481 AND `TextID` = 4233;
INSERT INTO `gossip_menu` (`MenuID`, `TextID`) VALUES
(3481, 4233);

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 14 AND `SourceGroup` = 3481 AND `SourceEntry` = 4953;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(14, 3481, 4953, 0, 0, 8, 0, 5535, 0, 0, 0, 0, 0, '', 'Loh''atu - Show gossip text 4953 if player has quest ''Spiritual Unrest'' rewarded'),
(14, 3481, 4953, 0, 0, 8, 0, 5536, 0, 0, 0, 0, 0, '', 'Loh''atu - Show gossip text 4953 if player has quest ''A Land Filled with Hatred'' rewarded');
