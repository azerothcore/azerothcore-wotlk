-- --------------------------------------------------------------------------------------------
-- The Eye of Eternity (Northrend, map 616)
-- Hover Disk (Entry 30234)
-- Carries the Nexus Lord
-- -------------------------------------------
UPDATE `creature_template` SET `ScriptName` = 'npc_hover_disk' WHERE (`entry` = 30234);
-- Nexus Lord (Entry 30245)
-- Corpse removed 5.7 s after death
UPDATE `vehicle_template_accessory` SET `summontimer` = 5700 WHERE (`entry` = 30234) AND (`accessory_entry` = 30245);
