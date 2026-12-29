-- --------------------------------------------------------------------------------------------
-- The Eye of Eternity (Northrend, map 616)
-- Hover Disk (Entry 30234)
-- Carries the Nexus Lord
-- -------------------------------------------
UPDATE `creature_template` SET `ScriptName` = 'npc_hover_disk' WHERE (`entry` = 30234);
-- Nexus Lord (Entry 30245)
-- Corpse removed 5.7 s after death
UPDATE `vehicle_template_accessory` SET `summontimer` = 5700 WHERE (`entry` = 30234) AND (`accessory_entry` = 30245);
-- Malygos (Entry 31734, 25 player)
-- Same speeds as 10 player: walk 10 and run 20 yd/s in both sizes
UPDATE `creature_template` SET `speed_walk` = 4, `speed_run` = 2.85714 WHERE (`entry` = 31734);
