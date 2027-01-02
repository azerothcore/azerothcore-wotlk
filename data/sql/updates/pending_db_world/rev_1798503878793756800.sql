-- --------------------------------------------------------------------------------------------
-- The Eye of Eternity (Northrend, map 616)
-- Power Spark (Entry 30084)
-- Summoned by a random portal
-- -------------------------------------------
DELETE FROM `conditions` WHERE (`SourceTypeOrReferenceId` = 13) AND (`SourceEntry` = 56140);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(13, 3, 56140, 0, 0, 31, 0, 3, 30118, 0, 0, 0, 0, '', 'Summon Power Spark - target Portal (Malygos)');
-- Portal Opened Visual (61236)
DELETE FROM `spell_script_names` WHERE (`spell_id` = 61236) AND (`ScriptName` = 'spell_eoe_portal_open_visual');
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(61236, 'spell_eoe_portal_open_visual');
