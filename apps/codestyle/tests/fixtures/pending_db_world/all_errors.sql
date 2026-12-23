-- Fixture for apps/codestyle/codestyle-sql.py. Every block provokes the finding named in the comment above it.
-- Run it with: python apps/codestyle/codestyle-sql.py --dry-run apps/codestyle/tests/fixtures
-- It lives outside data/sql on purpose and must never be applied to a database.
-- Three findings can't live in a saved file, apps/codestyle/tests/test_codestyle_sql.py generates them:
-- a last line without a newline, a file that is not UTF-8, and a double semicolon.

-- [Multiple blank lines check] two blank lines in a row
SET @FIXTURE := 1;


-- [Trailing whitespace check] spaces after the semicolon
SET @TRAILING := 1;   

-- [SQL codestyle check] tab at the start of a line
	SET @TAB := 1;

-- [SQL codestyle check] wrong spelling of entryorguid
DELETE FROM `smart_scripts` WHERE `EntryOrGuid` = 9001 AND `source_type` = 0;

-- [SQL codestyle check] the broadcast text table is sniffed data
UPDATE `broadcast_text` SET `Flags` = `Flags` | 1 WHERE `ID` = 9001;

-- [INSERT, UPDATE & DELETE safety usage check] REPLACE INTO
REPLACE INTO `command` (`name`, `security`, `help`) VALUES ('fixture replace', 0, 'Syntax: none');

-- [INSERT, UPDATE & DELETE safety usage check] INSERT without any DELETE
INSERT INTO `command` (`name`, `security`, `help`) VALUES ('fixture insert', 0, 'Syntax: none');

-- [INSERT, UPDATE & DELETE safety usage check] another statement between the DELETE and its INSERT
DELETE FROM `game_tele` WHERE `id` = 9001;
UPDATE `quest_template_addon` SET `MaxLevel` = 79 WHERE `ID` = 9008;
INSERT INTO `game_tele` (`id`, `position_x`, `position_y`, `position_z`, `orientation`, `map`, `name`) VALUES
(9001, 0, 0, 0, 0, 0, 'fixture');

-- [INSERT, UPDATE & DELETE safety usage check] two spaces between DELETE and FROM
DELETE  FROM `areatrigger_tavern` WHERE `id` = 9002;

-- [INSERT, UPDATE & DELETE safety usage check] DELETE and FROM on separate lines
DELETE
FROM `areatrigger_tavern` WHERE `id` = 9003;

-- [INSERT, UPDATE & DELETE safety usage check] two spaces between INSERT and INTO
DELETE FROM `areatrigger_tavern` WHERE `id` IN (9004);
INSERT  INTO `areatrigger_tavern` (`id`, `name`) VALUES (9004, 'fixture');

-- [INSERT, UPDATE & DELETE safety usage check] INSERT without its column list
DELETE FROM `skill_fishing_base_level` WHERE `entry` IN (9003);
INSERT INTO `skill_fishing_base_level` VALUES (9003, 1);

-- [INSERT, UPDATE & DELETE safety usage check] template rows must never be deleted
DELETE FROM `creature_template` WHERE `entry` IN (9001);

-- [INSERT, UPDATE & DELETE safety usage check] spawn DELETE without `guid`
DELETE FROM `creature` WHERE `id` IN (9001);

-- [INSERT, UPDATE & DELETE safety usage check] spawn UPDATE using OR
UPDATE `gameobject` SET `state` = 1 WHERE `guid` = 9001 OR `id` = 9001;

-- [INSERT, UPDATE & DELETE safety usage check] spawn UPDATE through a join
UPDATE `creature` `c` JOIN `creature_addon` `ca` ON `c`.`guid` = `ca`.`guid` SET `c`.`equipment_id` = 1 WHERE `c`.`id` = 9001;

-- [Backtick check] table name without backticks
UPDATE creature_template SET `flags_extra` = `flags_extra` | 2 WHERE `entry` = 9001;

-- [Missing semicolon check] missing comma between two rows
DELETE FROM `skill_fishing_base_level` WHERE `entry` IN (9001, 9002);
INSERT INTO `skill_fishing_base_level` (`entry`, `skill`) VALUES
(9001, 1)
(9002, 1);

-- [Table engine check] engine, row format, charset and collation
-- [Column type check] integer display width, BOOL, MEDIUMINT, and a warning for FLOAT UNSIGNED
DROP TABLE IF EXISTS `codestyle_fixture`;
CREATE TABLE `codestyle_fixture` (
  `id` INT(11) NOT NULL,
  `enabled` BOOL NOT NULL DEFAULT 0,
  `amount` MEDIUMINT NOT NULL DEFAULT 0,
  `ratio` FLOAT UNSIGNED NOT NULL DEFAULT 0,
  `label` VARCHAR(50) COLLATE utf8mb4_bin NOT NULL DEFAULT '',
  PRIMARY KEY (`id`)
) ENGINE=MyISAM ROW_FORMAT=DYNAMIC DEFAULT CHARSET=utf8 COLLATE=utf8_general_ci;

-- [Table engine check] a character name column must use utf8mb4_bin
DROP TABLE IF EXISTS `reserved_name`;
CREATE TABLE `reserved_name` (
  `name` VARCHAR(12) COLLATE utf8mb4_unicode_ci NOT NULL DEFAULT '',
  PRIMARY KEY (`name`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;

-- [MySQL compatibility check] syntax only MariaDB accepts
ALTER TABLE `codestyle_fixture` ADD COLUMN IF NOT EXISTS `extra` INT NOT NULL DEFAULT 0;
ALTER TABLE `codestyle_fixture` DROP COLUMN IF EXISTS `extra`;
ALTER TABLE IF EXISTS `codestyle_fixture` ADD COLUMN `more` INT NOT NULL DEFAULT 0;
CREATE INDEX IF NOT EXISTS `idx_label` ON `codestyle_fixture` (`label`);
DROP INDEX IF EXISTS `idx_label` ON `codestyle_fixture`;
CREATE OR REPLACE TABLE `codestyle_fixture_copy` (
  `id` INT NOT NULL
) ENGINE=InnoDB;
DELETE FROM `game_graveyard` WHERE `ID` IN (9009) RETURNING `ID`;

-- [USE statement check] the database name is configurable
USE `acore_world`;

-- [Bitwise mask check] absolute value assigned to a flag column
-- [Sniffed data check] warning: unit_flags is sniffed
UPDATE `creature_template` SET `unit_flags` = 33554432 WHERE `entry` = 9002;

-- [Compact queries check] two DELETE and two single-row INSERT in a row that could be one each
DELETE FROM `game_graveyard` WHERE `ID` = 9001;
DELETE FROM `game_graveyard` WHERE `ID` = 9002;
INSERT INTO `game_graveyard` (`ID`, `Map`, `x`, `y`, `z`, `Comment`) VALUES (9001, 0, 0, 0, 0, 'fixture');
INSERT INTO `game_graveyard` (`ID`, `Map`, `x`, `y`, `z`, `Comment`) VALUES (9002, 0, 0, 0, 0, 'fixture');

-- [Compact queries check] two UPDATE in a row with the same SET clause
UPDATE `quest_template_addon` SET `MaxLevel` = 80 WHERE `ID` = 9001;
UPDATE `quest_template_addon` SET `MaxLevel` = 80 WHERE `ID` = 9002;

-- [Compact queries check] warning only: the same UPDATE twice, but kept apart (the second one follows below)
UPDATE `quest_template_addon` SET `MaxLevel` = 60 WHERE `ID` = 9004;

-- [Compact queries check] warning only: the same UPDATE twice, each under its own comment
-- first quest
UPDATE `quest_template_addon` SET `RequiredSkillPoints` = 1 WHERE `ID` = 9006;
-- second quest
UPDATE `quest_template_addon` SET `RequiredSkillPoints` = 1 WHERE `ID` = 9007;

-- [Compact queries check] warning only: SmartAI and conditions are often kept apart on purpose
DELETE FROM `smart_scripts` WHERE `entryorguid` = 9003;
DELETE FROM `smart_scripts` WHERE `entryorguid` = 9004;

-- [Compact queries check] warning only: second half of the pair kept apart
UPDATE `quest_template_addon` SET `MaxLevel` = 60 WHERE `ID` = 9005;

-- [Bitwise mask check] warning only: a spawn flag at 0 inherits the template, so | would lose the template bits
UPDATE `creature` SET `unit_flags` = `unit_flags` | 256 WHERE `guid` = 9002 AND `id` = 9002;

-- [Bitwise mask check] warning only: a proc mask is usually written as a whole
UPDATE `spell_proc` SET `SpellPhaseMask` = 2 WHERE `SpellId` = 9001;

-- [Value range check] a number that does not fit the type of its column (INT UNSIGNED here)
UPDATE `creature` SET `phaseMask` = 4294967296 WHERE `guid` = 9003 AND `id` = 9003;

-- [Value range check] a number that breaks a CHECK constraint of the table (`Idx` <= 3 here)
UPDATE `creature_template_model` SET `Idx` = 5 WHERE `CreatureID` = 9003;

-- [Bitwise mask check] warning: a hex value is valid, the decimal one is easier to compare with the database
UPDATE `creature_template` SET `flags_extra` = `flags_extra` | 0x2000 WHERE `entry` = 9010;

-- [INSERT, UPDATE & DELETE safety usage check] warning: a JOIN is to be avoided where plain statements do
DELETE `gt` FROM `game_tele` `gt` JOIN `game_event` `ge` ON `gt`.`id` = `ge`.`eventEntry` WHERE `gt`.`id` = 9011;

-- [Client text check] warning: a symbol that is not in the font of every client language
UPDATE `acore_string` SET `content_default` = '¦ Fixture: {}' WHERE `entry` = 9001;

-- [Client text check] warnings: the colours of a text are named, a code with a digit missing, a colour left open
UPDATE `acore_string` SET `content_default` = '|cffff0000Fixture|r |cff00ff0 short |cff1eff00open' WHERE `entry` = 9002;

-- [SQL codestyle check] warning: a hash, nobody can read what the statement matches
UPDATE `acore_string` SET `content_default` = 'Fixture: {}'
WHERE `entry` = 9003 AND SHA2(`content_default`, 256) = '9f86d081884c7d659a2feaa0c55ad015';

-- [Sniffed data check] warning: the UPDATE changes which script drives the entry
UPDATE `creature_template` SET `AIName` = 'SmartAI', `ScriptName` = '' WHERE `entry` = 9003;

-- [Sniffed data check] warning: sniffed columns in an INSERT
DELETE FROM `page_text` WHERE `ID` = 9001;
INSERT INTO `page_text` (`ID`, `Text`, `NextPageID`, `VerifiedBuild`) VALUES
(9001, 'DELETE this text; it must not be read as SQL -- nor this', 0, 0);

-- [Missing semicolon check] unterminated statement, kept last so it can't swallow another block
UPDATE `quest_template_addon` SET `MaxLevel` = 70 WHERE `ID` = 9003
