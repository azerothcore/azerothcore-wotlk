-- DB update 2026_12_21_00 -> 2026_12_27_00
--
ALTER TABLE `pvpstats_players` ADD INDEX `idx_character_guid` (`character_guid`, `winner`);
ALTER TABLE `pvpstats_battlegrounds` ADD INDEX `idx_date` (`date`);
ALTER TABLE `log_arena_fights` ADD INDEX `idx_time` (`time`);
ALTER TABLE `log_arena_memberstats` ADD INDEX `idx_guid` (`guid`);
