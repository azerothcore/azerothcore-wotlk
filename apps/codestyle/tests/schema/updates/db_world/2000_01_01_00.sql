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

-- The same in a comment must not reach the schema:
-- SET @sql = 'ALTER TABLE `prep_fixture` MODIFY `val` TINYINT UNSIGNED NOT NULL DEFAULT 0';
