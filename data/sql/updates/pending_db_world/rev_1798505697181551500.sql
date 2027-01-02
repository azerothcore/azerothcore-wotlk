-- --------------------------------------------------------------------------------------------
-- The Eye of Eternity (Northrend, map 616)
-- Hover Disk (Entry 30234)
-- Carries the Nexus Lord
-- -------------------------------------------
UPDATE `creature_template` SET `ScriptName` = 'npc_hover_disk' WHERE (`entry` = 30234);
-- Nexus Lord (Entry 30245)
-- Corpse removed 5.7 s after death; not a minion, so it keeps its own threat table and corpse
UPDATE `vehicle_template_accessory` SET `minion` = 0, `summontimer` = 5700 WHERE (`entry` = 30234) AND (`accessory_entry` = 30245);
-- Malygos (Entry 31734, 25 player)
-- Same speeds as 10 player: walk 10 and run 20 yd/s in both sizes
UPDATE `creature_template` SET `speed_walk` = 4, `speed_run` = 2.85714, `VerifiedBuild` = 46368 WHERE (`entry` = 31734);
-- Align Disk Aggro (61210)
-- Each Scion of Eternity and Nexus Lord casts it on the disk it rides
DELETE FROM `conditions` WHERE (`SourceTypeOrReferenceId` = 13) AND (`SourceEntry` = 61210);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(13, 1, 61210, 0, 0, 31, 0, 3, 30248, 0, 0, 0, 0, '', 'Align Disk Aggro - target Hover Disk (Scion of Eternity)'),
(13, 1, 61210, 0, 1, 31, 0, 3, 30234, 0, 0, 0, 0, '', 'Align Disk Aggro - target Hover Disk (Nexus Lord)');
-- Alexstrasza's Gift (61028)
-- Her beam goes to the gift's trigger at the chest
DELETE FROM `conditions` WHERE (`SourceTypeOrReferenceId` = 13) AND (`SourceEntry` = 61028);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
(13, 1, 61028, 0, 0, 31, 0, 3, 32448, 0, 0, 0, 0, '', 'Alexstrasza''s Gift - target Alexstrasza''s Gift');
-- Alexstrasza the Life-Binder (Entry 32295)
-- Her lines after the kill reach the whole raid, also players who cannot see her
UPDATE `creature_text` SET `TextRange` = 3 WHERE (`CreatureID` = 32295);
-- Alexstrasza the Life-Binder (Entry 31253, GUID 132302)
-- Invisible stand-in at the platform center that destroys the platform
UPDATE `creature` SET `position_x` = 754.255, `position_y` = 1301.72, `position_z` = 266.25336, `orientation` = 1.239183783531188964, `VerifiedBuild` = 48019, `CreateObject` = 1 WHERE (`guid` = 132302) AND (`id` = 31253);

-- Wyrmrest Skytalon (Entry 30161, 31752)
-- Walk and run 20 yd/s in both sizes
UPDATE `creature_template` SET `speed_walk` = 8, `speed_run` = 2.85714, `VerifiedBuild` = 47168 WHERE (`entry` IN (30161, 31752));
-- Flight (57403) is no button on the bar: the script casts the drake's Flight (60534) as the rider boards
DELETE FROM `creature_template_spell` WHERE (`CreatureID` IN (30161, 31752)) AND (`Index` = 6) AND (`Spell` = 57403);
