--
ALTER TABLE `dungeon_access_template` ADD COLUMN `failed_text` TEXT NULL COMMENT 'Shown instead of the default raid group and minimum level messages' AFTER `min_avg_item_level`;

UPDATE `dungeon_access_template` SET `failed_text` = 'You must be at least level 65 and in a raid group to enter. You must also have The Burning Crusade installed.' WHERE `id` = 32;
