-- DB update 2026_12_28_00 -> 2026_12_28_01
ALTER TABLE `character_achievement_progress`
    MODIFY COLUMN `counter` BIGINT UNSIGNED NOT NULL;
