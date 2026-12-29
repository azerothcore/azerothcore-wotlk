-- --------------------------------------------------------------------------------------------
-- The Eye of Eternity (Northrend, map 616)
-- Portal (Entry 30118, GUIDs 132309-132312)
-- Malygos' intro portals
-- -------------------------------------------
DELETE FROM `creature` WHERE (`id` = 30118) AND (`guid` BETWEEN 132309 AND 132312);
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `spawnMask`, `phaseMask`, `equipment_id`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `currentwaypoint`, `curhealth`, `curmana`, `MovementType`, `npcflag`, `unit_flags`, `dynamicflags`, `ScriptName`, `VerifiedBuild`, `CreateObject`, `Comment`) VALUES
(132309, 30118, 616, 0, 0, 3, 1, 0, 652.4167, 1200.5209, 295.97223, 0.78539818525314331, 3600, 0, 0, 7212, 0, 0, 0, 0, 0, '', 48019, 1, NULL),
(132310, 30118, 616, 0, 0, 3, 1, 0, 843.1823, 1215.4202, 295.97223, 2.356194496154785156, 3600, 0, 0, 7212, 0, 0, 0, 0, 0, '', 48019, 1, NULL),
(132311, 30118, 616, 0, 0, 3, 1, 0, 647.67535, 1403.8004, 295.97223, 5.532693862915039062, 3600, 0, 0, 7212, 0, 0, 0, 0, 0, '', 48019, 1, NULL),
(132312, 30118, 616, 0, 0, 3, 1, 0, 847.67017, 1408.0504, 295.97223, 3.979350566864013671, 3600, 0, 0, 7212, 0, 0, 0, 0, 0, '', 48019, 1, NULL);
-- Portal (Entry 30118)
-- Closed portal visual
UPDATE `creature_template_addon` SET `auras` = '55949' WHERE (`entry` = 30118);
-- Portal Beam (56046)
DELETE FROM `spell_script_names` WHERE (`spell_id` = 56046) AND (`ScriptName` = 'spell_eoe_portal_open_visual');
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(56046, 'spell_eoe_portal_open_visual');
-- Malygos (Entry 28859, GUID 132313)
-- Appears high above the platform center
UPDATE `creature` SET `position_x` = 754.9, `position_y` = 1301.2, `position_z` = 319.9 WHERE (`guid` = 132313) AND (`id` = 28859);
