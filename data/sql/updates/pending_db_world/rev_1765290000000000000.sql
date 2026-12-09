-- Remove waypoint scripts that cast an AoE spell on a creature entry that may not be in range, which logs
-- "SCRIPT_COMMAND_CAST_SPELL ... no target unit found" errors (same fix as in DB update 2026_04_25_03).
DELETE FROM `waypoint_scripts` WHERE `id` IN (1038, 1077, 1079, 1136);
UPDATE `waypoint_data` SET `action` = 0 WHERE `action` IN (1038, 1077, 1079, 1136);
