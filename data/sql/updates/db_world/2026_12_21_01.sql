-- DB update 2026_12_21_00 -> 2026_12_21_01
-- Fishing Extravaganza: the "has a winner" world state moved from 198 to 20010
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 19 AND `SourceGroup` = 0 AND `SourceEntry` = 8194 AND `SourceId` = 0 AND `ElseGroup` = 0 AND `ConditionTypeOrReference` = 11 AND `ConditionTarget` = 0 AND `ConditionValue1` IN (198, 20010);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(19, 0, 8194, 0, 0, 11, 0, 20010, 1, 0, 0, 0, 0, '', 'Fishing Extravaganza - fishing event has a winner');
