-- Portal: Karazhan (Atiesh staves): not usable in battlegrounds
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 17 AND `SourceEntry` = 28148;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(17, 0, 28148, 0, 0, 22, 0, 30, 0, 0, 1, 166, 0, '', 'Portal: Karazhan - Not in Alterac Valley'),
(17, 0, 28148, 0, 0, 22, 0, 489, 0, 0, 1, 166, 0, '', 'Portal: Karazhan - Not in Warsong Gulch'),
(17, 0, 28148, 0, 0, 22, 0, 529, 0, 0, 1, 166, 0, '', 'Portal: Karazhan - Not in Arathi Basin'),
(17, 0, 28148, 0, 0, 22, 0, 566, 0, 0, 1, 166, 0, '', 'Portal: Karazhan - Not in Eye of the Storm'),
(17, 0, 28148, 0, 0, 22, 0, 607, 0, 0, 1, 166, 0, '', 'Portal: Karazhan - Not in Strand of the Ancients'),
(17, 0, 28148, 0, 0, 22, 0, 628, 0, 0, 1, 166, 0, '', 'Portal: Karazhan - Not in Isle of Conquest');
