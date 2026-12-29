-- The reference template with the battleground maps is replaced by CONDITION_MAP_TYPE (107)
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = -10059;

-- Mage portals and the Atiesh portal: not usable in battlegrounds (map type 3)
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 17 AND `SourceEntry` IN (10059, 11416, 11417, 11418, 11419, 11420, 28148, 32266, 32267, 33691, 35717, 49360, 49361, 53142);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(17, 0, 10059, 0, 0, 107, 0, 3, 0, 0, 1, 166, 0, '', 'Portal: Stormwind - Not in battlegrounds'),
(17, 0, 11416, 0, 0, 107, 0, 3, 0, 0, 1, 166, 0, '', 'Portal: Ironforge - Not in battlegrounds'),
(17, 0, 11417, 0, 0, 107, 0, 3, 0, 0, 1, 166, 0, '', 'Portal: Orgrimmar - Not in battlegrounds'),
(17, 0, 11418, 0, 0, 107, 0, 3, 0, 0, 1, 166, 0, '', 'Portal: Undercity - Not in battlegrounds'),
(17, 0, 11419, 0, 0, 107, 0, 3, 0, 0, 1, 166, 0, '', 'Portal: Darnassus - Not in battlegrounds'),
(17, 0, 11420, 0, 0, 107, 0, 3, 0, 0, 1, 166, 0, '', 'Portal: Thunder Bluff - Not in battlegrounds'),
(17, 0, 28148, 0, 0, 107, 0, 3, 0, 0, 1, 166, 0, '', 'Portal: Karazhan - Not in battlegrounds'),
(17, 0, 32266, 0, 0, 107, 0, 3, 0, 0, 1, 166, 0, '', 'Portal: Exodar - Not in battlegrounds'),
(17, 0, 32267, 0, 0, 107, 0, 3, 0, 0, 1, 166, 0, '', 'Portal: Silvermoon - Not in battlegrounds'),
(17, 0, 33691, 0, 0, 107, 0, 3, 0, 0, 1, 166, 0, '', 'Portal: Shattrath (Alliance) - Not in battlegrounds'),
(17, 0, 35717, 0, 0, 107, 0, 3, 0, 0, 1, 166, 0, '', 'Portal: Shattrath (Horde) - Not in battlegrounds'),
(17, 0, 49360, 0, 0, 107, 0, 3, 0, 0, 1, 166, 0, '', 'Portal: Theramore - Not in battlegrounds'),
(17, 0, 49361, 0, 0, 107, 0, 3, 0, 0, 1, 166, 0, '', 'Portal: Stonard - Not in battlegrounds'),
(17, 0, 53142, 0, 0, 107, 0, 3, 0, 0, 1, 166, 0, '', 'Portal: Dalaran - Not in battlegrounds');
