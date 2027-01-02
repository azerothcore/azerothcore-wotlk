-- The Kessel Run (9663): the quest credit is given before the gossip text is chosen, so the last NPC sees a complete quest
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 14 AND `ConditionTypeOrReference` IN (9, 47) AND `ConditionValue1` = 9663 AND ((`SourceGroup` = 7370 AND `SourceEntry` = 9040) OR (`SourceGroup` = 7399 AND `SourceEntry` = 9038) OR (`SourceGroup` = 7434 AND `SourceEntry` = 9039));
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(14, 7370, 9040, 0, 0, 47, 0, 9663, 10, 0, 0, 0, 0, '', 'Show gossip text 9040 if quest The Kessel Run is complete or in progress'),
(14, 7399, 9038, 0, 0, 47, 0, 9663, 10, 0, 0, 0, 0, '', 'Show gossip text 9038 if quest The Kessel Run is complete or in progress'),
(14, 7434, 9039, 0, 0, 47, 0, 9663, 10, 0, 0, 0, 0, '', 'Show gossip text 9039 if quest The Kessel Run is complete or in progress');
