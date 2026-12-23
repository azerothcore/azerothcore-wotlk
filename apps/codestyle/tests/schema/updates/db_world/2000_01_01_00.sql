-- An update that changes the table of the base file, as the files in data/sql/updates do
ALTER TABLE `codestyle_schema_fixture`
    ADD COLUMN `small_value` tinyint unsigned NOT NULL DEFAULT 0 AFTER `signed_value`,
    DROP COLUMN `dropped_value`,
    ADD CONSTRAINT `codestyle_schema_fixture_chk_1` CHECK (`small_value` <= 10);

-- Commented out, so it must not reach the schema:
-- ALTER TABLE `codestyle_schema_fixture` MODIFY `signed_value` tinyint unsigned NOT NULL DEFAULT 0;
/* ALTER TABLE `codestyle_schema_fixture` MODIFY `small_value` int NOT NULL DEFAULT 0; */

-- An ALTER TABLE that only runs where it is still needed: it is the text of a string
SET @sql = IF(1, 'ALTER TABLE `prep_fixture`
    MODIFY `val` INT UNSIGNED NOT NULL DEFAULT 0 COMMENT ''wider, not unsigned smallint'',
    ADD COLUMN `added` TINYINT UNSIGNED NOT NULL DEFAULT 0', 'SELECT 1');
PREPARE stmt FROM @sql;
EXECUTE stmt;
DEALLOCATE PREPARE stmt;

-- The same in a comment must not reach the schema, on a line of its own or after a statement:
-- SET @sql = 'ALTER TABLE `prep_fixture` MODIFY `val` TINYINT UNSIGNED NOT NULL DEFAULT 0';
SET @unused = 1; -- SET @sql = 'ALTER TABLE `prep_fixture` MODIFY `val` TINYINT UNSIGNED NOT NULL DEFAULT 0';

-- Put together by CONCAT, the statement is none of its strings: the first alone would make `val` a signed TINYINT
SET @sql = CONCAT('ALTER TABLE `prep_fixture` MODIFY `val` TINYINT', ' UNSIGNED NOT NULL DEFAULT 0');

-- A text that starts with ALTER TABLE is data when it is not the string of a SET @variable
DELETE FROM `prep_fixture_notes` WHERE `id` = 1;
INSERT INTO `prep_fixture_notes` (`id`, `note`) VALUES
(1, 'ALTER TABLE `prep_fixture` MODIFY `added` INT UNSIGNED NOT NULL DEFAULT 0');

-- A later statement wins over an earlier prepared one: `ordered` ends as SMALLINT
SET @sql = "ALTER TABLE `prep_fixture` ADD COLUMN `ordered` INT UNSIGNED NOT NULL DEFAULT 0";
PREPARE stmt FROM @sql;
EXECUTE stmt;
DEALLOCATE PREPARE stmt;
ALTER TABLE `prep_fixture` MODIFY `ordered` SMALLINT UNSIGNED NOT NULL DEFAULT 0;

-- Statements count in the order they stand: the column is narrowed, then the table renamed.
-- A second CHECK narrows the first, and a MODIFY of the column keeps both.
ALTER TABLE `order_fixture` MODIFY `n` TINYINT UNSIGNED NOT NULL DEFAULT 0;
RENAME TABLE `order_fixture` TO `order_fixture_renamed`;
ALTER TABLE `order_fixture_renamed` ADD CONSTRAINT `order_fixture_chk_3` CHECK (`pct` <= 50);
ALTER TABLE `order_fixture_renamed` MODIFY `pct` FLOAT NOT NULL DEFAULT 1;
