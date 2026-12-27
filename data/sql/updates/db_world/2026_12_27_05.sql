-- DB update 2026_12_27_04 -> 2026_12_27_05
-- Kalecgos (24844): run instead of walk on his flight to the terrace
UPDATE `waypoint_data` SET `move_type` = 1 WHERE `id` = 248440;
