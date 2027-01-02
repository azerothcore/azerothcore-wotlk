-- --------------------------------------------------------------------------------------------
-- The Eye of Eternity (Northrend, map 616)
-- Vortex (Entry 30090, GUIDs 132304-132308)
-- Bind each Vortex control-vehicle spell to its own Vortex
-- -------------------------------------------
DELETE FROM `conditions` WHERE (`SourceTypeOrReferenceId` = 13) AND (`SourceEntry` IN (55853, 56263, 61071, 61072, 61073, 61074, 61075));
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(13, 1, 55853, 0, 0, 31, 0, 3, 30090, 132306, 0, 0, 0, '', 'Vortex (10) - target Vortex GUID 132306'),
(13, 1, 56263, 0, 0, 31, 0, 3, 30090, 132304, 0, 0, 0, '', 'Vortex (10) - target Vortex GUID 132304'),
(13, 1, 61071, 0, 0, 31, 0, 3, 30090, 132306, 0, 0, 0, '', 'Vortex (25) - target Vortex GUID 132306'),
(13, 1, 61072, 0, 0, 31, 0, 3, 30090, 132304, 0, 0, 0, '', 'Vortex (25) - target Vortex GUID 132304'),
(13, 1, 61073, 0, 0, 31, 0, 3, 30090, 132307, 0, 0, 0, '', 'Vortex (25) - target Vortex GUID 132307'),
(13, 1, 61074, 0, 0, 31, 0, 3, 30090, 132305, 0, 0, 0, '', 'Vortex (25) - target Vortex GUID 132305'),
(13, 1, 61075, 0, 0, 31, 0, 3, 30090, 132308, 0, 0, 0, '', 'Vortex (25) - target Vortex GUID 132308');
-- Vortex (55873)
-- Malygos' script now drops the players and lands him
DELETE FROM `spell_script_names` WHERE (`spell_id` = 55873) AND (`ScriptName` = 'spell_malygos_vortex_visual');
