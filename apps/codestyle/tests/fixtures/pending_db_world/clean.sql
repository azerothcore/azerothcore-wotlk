-- Fixture for apps/codestyle/codestyle-sql.py: a file that passes every check without a warning.
SET @ENTRY := 9001;

DELETE FROM `command` WHERE `name` IN ('fixture one', 'fixture two');
INSERT INTO `command` (`name`, `security`, `help`) VALUES
('fixture one', 0, 'Syntax: .fixture one; it DELETEs nothing -- really'),
('fixture two', 0, 'Syntax: .fixture two');

-- A block of DELETEs, one of them for a dependent table, and a variable set inside the block
DELETE FROM `game_event` WHERE `eventEntry` = 9001;
DELETE FROM `game_event_pool` WHERE `eventEntry` = 9001;
SET @DESCRIPTION := 'fixture';
INSERT INTO `game_event` (`eventEntry`, `description`) VALUES
(9001, @DESCRIPTION);

-- INSERT IGNORE still has its DELETE above
DELETE FROM `game_tele` WHERE `id` = 9001;
INSERT IGNORE INTO `game_tele` (`id`, `position_x`, `position_y`, `position_z`, `orientation`, `map`, `name`) VALUES
(9001, 0, 0, 0, 0, 0, 'fixture');

-- A multi-table DELETE names its target before FROM
DELETE `gt` FROM `game_tele` `gt` JOIN `game_event` `ge` ON `gt`.`id` = `ge`.`eventEntry` WHERE `gt`.`id` = 9002;

-- Set one bit and keep the others
UPDATE `creature_template` SET `flags_extra` = `flags_extra` | 2 WHERE `entry` = @ENTRY;

-- Both id and guid on a spawn
DELETE FROM `creature` WHERE `guid` = 9001 AND `id` = @ENTRY;

-- A row with VerifiedBuild 0 is not backed by a sniff, so changing it raises no warning
UPDATE `page_text` SET `Text` = 'fixture' WHERE `ID` = 9001 AND `VerifiedBuild` = 0;

-- Locale tables are not held back for sniffs
DELETE FROM `page_text_locale` WHERE `ID` = 9001 AND `locale` = 'deDE';
INSERT INTO `page_text_locale` (`ID`, `locale`, `Text`, `VerifiedBuild`) VALUES
(9001, 'deDE', 'fixture', 0);

-- IF EXISTS and IF NOT EXISTS on a whole table are MySQL syntax
CREATE TABLE IF NOT EXISTS `codestyle_fixture_other` (
  `id` INT UNSIGNED NOT NULL,
  PRIMARY KEY (`id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
ALTER TABLE `codestyle_fixture_other` ADD COLUMN `amount` INT NOT NULL DEFAULT 0;

DROP TABLE IF EXISTS `codestyle_fixture`;
CREATE TABLE `codestyle_fixture` (
  `id` INT UNSIGNED NOT NULL,
  `enabled` TINYINT UNSIGNED NOT NULL DEFAULT 0,
  `label` VARCHAR(50) COLLATE utf8mb4_unicode_ci NOT NULL DEFAULT '',
  PRIMARY KEY (`id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
