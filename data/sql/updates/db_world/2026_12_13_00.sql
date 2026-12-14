-- DB update 2026_12_12_06 -> 2026_12_13_00
--
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 23 AND `SourceGroup` = 6779 AND `SourceEntry` = 18160;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(23, 6779, 18160, 0, 0, 8, 0, 2359, 0, 0, 0, 0, 0, '', 'Smudge Thunderwood - Sell Recipe: Thistle Tea if quest Klaven''s Tower is rewarded'),
(23, 6779, 18160, 0, 1, 8, 0, 2478, 0, 0, 0, 0, 0, '', 'Smudge Thunderwood - Sell Recipe: Thistle Tea if quest Mission: Possible But Not Probable is rewarded');
