-- DB update 2026_12_23_03 -> 2026_12_23_04
-- Conjure Milton (DND) (21078): cast only if no Milton Beats (13082) is alive nearby, whoever casts it
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 17 AND `SourceGroup` = 0 AND `SourceEntry` = 21078;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(17, 0, 21078, 0, 0, 29, 0, 13082, 200, 0, 1, 0, 0, '', 'Conjure Milton (DND) - Only cast if no Milton Beats is alive within 200 yards');

-- Open To Pass Your Rite. (178325): the linked trap (178324) already casts 21078 when the chest is opened. Milton
-- appears after a short delay, so the condition cannot stop a second cast made at the same moment
DELETE FROM `smart_scripts` WHERE `entryorguid` = 178325 AND `source_type` = 1;
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 22 AND `SourceEntry` = 178325 AND `SourceId` = 1;
UPDATE `gameobject_template` SET `AIName` = '' WHERE `entry` = 178325;
