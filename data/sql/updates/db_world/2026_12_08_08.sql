-- DB update 2026_12_08_07 -> 2026_12_08_08
-- Gormok's Snobold Vassal corpses last 8.5s, the rounded sniffed median
UPDATE `vehicle_template_accessory` SET `summontimer` = 8500
WHERE `entry` = 34796 AND `accessory_entry` = 34800 AND `seat_id` IN (0, 1, 2, 3);
