# Codestyle checks

Two scripts lint the repository in CI: `codestyle-cpp.py` (C++) and `codestyle-sql.py` (SQL updates). This page
documents the SQL one. The rules it enforces are the [SQL standards](https://www.azerothcore.org/wiki/sql-standards).

## Running it

```
python apps/codestyle/codestyle-sql.py [--dry-run] [--no-emoji] [--no-color] [--schema-dir DIR] [PATH ...]
```

- No `PATH`: checks every file in `data/sql/updates/pending_db_*`, and fails the directory check for files changed in
  `data/sql/base` or `data/sql/archive` compared to `origin/master` (it runs `git fetch origin master`). This is what
  CI runs (`.github/workflows/sql-codestyle.yml`).
- `PATH`: checks only those files, or the `.sql` files below those directories. Nothing is fetched.
- `--dry-run`: same report, but the exit code is always 0 and git is never fetched.
- `--no-emoji`: marks the lines with text labels instead of symbols (see below).
- `--no-color`: never colours the report.
- `--schema-dir DIR`: reads the table definitions for the value range check from `DIR` instead of `data/sql`. `DIR` has
  the same layout (`base/db_*`, `updates/db_*`), and a folder without table definitions is fatal. The tests use it
  with a small schema of their own.
- It runs from any directory, needs Python 3.10+ and no extra packages.
- Paths in the report always use forward slashes, on Windows too.

Every file goes through every check and every finding is printed: the script never stops at the first error, not
even for a file it can't read. Fatals (⛔) and errors (❌) fail the run with exit code 1. A fatal is what could not
be checked at all, or a file that can't go in as it is whatever it holds. Warnings (❗) are listed after the errors
and never fail it. The summary gives each check one status: Failed, Warnings when it only warned, Passed, or Skipped
when no file held anything the check applies to.

| Symbol | Text label | Colour | Meaning |
| --- | --- | --- | --- |
| ⛔ | `[FATAL]` | red | Could not be checked (unreadable file, missing path, no git, no schema), or a date-named file. |
| ❌ | `[ERROR]` | light red | A codestyle finding that fails the run, or a check that failed. |
| ❗ | `[WARNING]` | yellow | A finding that never fails the run, or a check that only warned. |
| ✅ | `[PASS]` | green | A check that passed. |
| ➖ | `[SKIP]` | grey | A check that had nothing to look at. |
| | `[INFO]` | cyan | Information about the run, such as the totals. |

The text labels are used with `--no-emoji`, and by themselves when the console can't show the symbols, for example
a Windows code page or output redirected to a file that is not UTF-8. Fatal and error use the colours of the server
console (red and light red), the others those of the aowow command line.

Colours are used on a console and in a GitHub Actions log, never in a file or a pipe. Only the label or symbol takes
the colour of its level. The message stays in the normal text colour, with the file and line in cyan and any hint on
the following lines in grey. `--no-color` or the
`NO_COLOR` environment variable turns the colours off, `FORCE_COLOR` turns them on anywhere.

Most checks read the statements without their comments (`--`, `#` and `/* */`) and with every string literal emptied,
also one that runs over several lines, so a keyword or a `;` inside a text value is not read as SQL. The blank lines,
whitespace, newline and SQL codestyle checks read the raw lines. The backtick check has its own, simpler handling: it
drops comments and the quoted text of each line by itself.

## Checks

What each check fails on:

- **Multiple blank lines**: two blank lines in a row, or a blank line at the end of the file.
- **Trailing whitespace**: spaces or tabs at the end of a line, also on a line that holds nothing else.
- **Newline**: a last line without a newline.
- **SQL codestyle**: any mention of `broadcast_text`, `EntryOrGuid` instead of `entryorguid`, `;;`, a line starting
  with a tab, a file that is not UTF-8.
  - Only warns: a value that is hashed, encoded or encrypted (`MD5`, `SHA`, `SHA1`, `SHA2`, `CRC32`, `HEX`,
    `UNHEX`, `TO_BASE64`, `FROM_BASE64`, `AES_ENCRYPT`, `AES_DECRYPT`, `COMPRESS`, `UNCOMPRESS`) or a text written as
    hex (`X'4D79'`, or `0x` with more digits than a 64-bit number has). A reviewer can't read what such a statement
    matches or writes, and an `UPDATE` guarded by the hash of the old text does nothing on a database where that
    text differs. The backtick check does not take these functions for columns when they are called, with their
    `(` on the same line or first on the next. A column or a table of such a name without backticks still fails
    it.
- **INSERT, UPDATE & DELETE safety usage**:
  - `REPLACE INTO`.
  - An `INSERT` whose table has no `DELETE` in the block of `DELETE`s directly above it. That block may also delete from
    dependent tables, and a batch split over several `INSERT`s shares it. A `SET @variable` may sit in it, any other
    statement ends it. A `DELETE` in another form opens the tables it removes rows from, not the ones it only
    joins: multi-table (`` DELETE `a` FROM `t` AS `a` JOIN ... ``), with a modifier (`DELETE QUICK FROM`), through
    `USING` (`` DELETE FROM `a` USING `t` AS `a` ``).
  - A plain `DELETE FROM` or an `INSERT INTO` / `INSERT IGNORE INTO` not written on one line, with single spaces and
    the table in backticks. Other forms of `DELETE`, such as a multi-table one, are not held to this.
  - An `INSERT` without its column list.
  - Only warns: a `JOIN` in a `DELETE`, `UPDATE`, `INSERT` or `REPLACE`. It is to be avoided where a plain `DELETE`
    and `INSERT` with the values written out do the same, and fine where they can't: rows whose values differ per
    server, a large table, a table that is split.
  - A `DELETE` or `TRUNCATE` on `creature_template`, `gameobject_template`, `item_template` or `quest_template`. The
    `DELETE` forms it knows: plain, with a database name, with a modifier (`DELETE QUICK FROM`), with an alias
    (`` DELETE `a` FROM `t` `a` ``) and `DELETE FROM ... USING`.
  - A `DELETE` or `UPDATE` on `creature` or `gameobject` that joins, uses `OR`, or doesn't filter on both `id` and
    `guid`.
- **Missing semicolon**: a statement without its `;`, a missing comma between two value rows.
- **Backtick**: a table or column name without backticks.
- **Directory**: a file added or changed in `data/sql/base` or `data/sql/archive`.
- **File name** (fatal): a file in a `pending_db_*` folder named like a merged update, `2026_12_12_00.sql`. Only the
  bot gives that name, when it moves the file to `data/sql/updates/db_*` after the merge. A pending file is created
  with the `create_sql.sh` of its folder, which names it `rev_<timestamp>.sql`.
- **Table engine**, in `CREATE TABLE` / `ALTER TABLE`: an engine other than InnoDB, a `ROW_FORMAT` other than
  `DEFAULT`, a charset other than `utf8mb4`, a collation other than `utf8mb4_unicode_ci`. The `name` column of
  `characters`, `profanity_name` and `reserved_name` must use `utf8mb4_bin`.
- **Column type**, in `CREATE TABLE` / `ALTER TABLE`: an integer display width (`INT(11)`), `BOOL`, `MEDIUMINT`.
  Warns on `UNSIGNED` with `FLOAT`, `DOUBLE` or `DECIMAL`.
- **USE statement**: `USE <database>`, since the database name is configurable. The index hint `USE INDEX (...)` of a
  query is not meant.
- **MySQL compatibility**: syntax MariaDB accepts and MySQL rejects. AzerothCore only supports MySQL (8.0 and later),
  so a file tried on MariaDB can break the import. Caught: `IF EXISTS` / `IF NOT EXISTS` inside `ALTER TABLE` (`ADD
  COLUMN IF NOT EXISTS`, `DROP COLUMN IF EXISTS`, ...), `ALTER TABLE IF EXISTS`, `CREATE INDEX IF NOT EXISTS`, `DROP
  INDEX IF EXISTS`, `CREATE OR REPLACE TABLE` / `DATABASE`, and `RETURNING` on `DELETE`, `INSERT` or `REPLACE`. The
  list is `MARIADB_ONLY_SYNTAX`, it is not complete.
- **Bitwise mask**: an `UPDATE` assigning a number other than 0 to a flag column (`BITWISE_COLUMNS`: `unit_flags`,
  `npcflag`, `flags_extra`, ... of the template tables) instead of `` `x` = `x` | N `` or `` `x` = `x` & ~N ``. Numbers
  can be decimal or hex: `0x80` is read like `128`, `0x00` like `0`. A hex value is valid but gets a warning that
  suggests the decimal one, with both shown (`0x2000 is 8192`), since decimal is how the column reads in the database.
  Every finding of this check names the value written. Only warns for masks usually written whole
  (`BITWISE_WARNING_COLUMNS`: `spell_proc`, `phaseMask`, `spawnMask`, ...). Any write other than 0 to a flag of a
  `creature` spawn (`SPAWN_FLAG_COLUMNS`) only warns too: at 0 the spawn uses the template's value, so the full value is
  the correct way to write one and `| N` would lose the template's bits.
- **Compact queries**: statements on consecutive lines that differ only in the row they name: `DELETE ... WHERE x = N`,
  single-row `INSERT`s with the same columns, `UPDATE`s with the same `SET`, texts included (`'uno'` and `'dos'` are not
  the same; an `UPDATE` with a text that runs over several lines is not compared). `INSERT` and `INSERT IGNORE` are not
  merged with each other. An `UPDATE` that computes from the row (`` `x` = `x` + 1 ``) only counts over different rows
  named by a number (a row named by a variable merges with nothing; a row named again, or another statement in between,
  starts over), and never when it changes the column it filters on: merged, it would run once where it ran twice. Only
  warns when a comment, a blank line or another statement keeps them apart, and always only warns for `smart_scripts`
  and `conditions`.
- **Value range**: a whole number written into an integer column by an `UPDATE` or an `INSERT` with a column list that
  does not fit the type of the column, for example 4294967296 in `creature.phaseMask` (`INT UNSIGNED`) or -1 in an
  unsigned column, or a number that breaks a `CHECK` constraint of the table, for example 5 in
  `creature_template_model.Idx` (`Idx` <= 3). MySQL rejects such a statement, so the update can't be imported. The types
  and constraints are read on every run from `data/sql/base` and the `ALTER TABLE`s in `data/sql/updates` (or from
  `--schema-dir`), comments and string contents left out, except an `ALTER TABLE` kept whole in the string of a `SET
  @variable` for a prepared statement (a `SET` that uses `CONCAT` is not read); nothing is stored. The statements of an
  update count in the order they stand, and every `CHECK` of a column has to hold, also after a `MODIFY` of the column.
  A table name used in more than one database is not checked, and neither is a constraint that is more than limits on
  single columns. A finding in a multi-row `INSERT` names the line the statement starts on.
- **Sniffed data**: never fails. Warns when an `UPDATE` or `INSERT` writes a sniffed column (`SNIFFED_COLUMNS`), and
  when an `UPDATE` changes `AIName` or `ScriptName`. No warning for the `*_locale` tables, nor for an `UPDATE` limited
  to rows that are not sniff-backed (`` `VerifiedBuild` = 0 ``, alone or with `IS NULL`, as one of the conditions its
  `WHERE` joins with `AND`: not negated, not inside a subquery, and without an `OR` that lets other rows in).
- **Client text**: never fails. Warns about the broken bar `¦` and box-drawing or block characters (`│`, `├`, `─`, ...)
  in a string. They are not in the font of every client language, which is why #25917 replaced them with ASCII in the
  `.pinfo` output. Comments are not looked at. Neither is a string only a Korean or Chinese client shows, whose own
  texts use these characters: one written to a column of that language (`locale_koKR`, `locale_zhCN`, `locale_zhTW`), or
  in a row or an `UPDATE` whose `locale` column names such a locale (`` `locale` = 'koKR' `` or an `IN` list of such
  locales). The same text in `content_default` is shown by every client and warns.
  Colours are looked at in every string, whatever the language:
  - The colours a file writes are named once, so they can be checked without reading hex: `|cffff0000 (red)`. On a
    console that takes colours a block in that colour stands in front of each. The client reads `|c` or `|C` followed
    by `AARRGGBB` and does not use the alpha.
  - A colour code with a digit missing (`|cff00ff0`, `|cffffff`), which the client shows as text. Reported are 3 to
    7 hex digits after `|c` with at least one of 0 to 9 among them, and 6 or 7 of the letters a to f. A shorter run
    of letters is taken for a word and not reported.
  - A colour that is not closed with `|r`. Each string is judged alone: a text put together from several strings
    (`CONCAT('|cffff0000', 'text', '|r')`) or a colour in a `LIKE` filter warns although nothing is wrong.
  - Left alone: a colour the core fills in (`|c{}`, `|c{:08x}`), a pipe written twice (`||c...`), and a word after a
    pipe (`bank|currency`, `faction|cfaction`).

The lists the checks use (`NOT_DELETE_TABLES`, `COMPACT_WARNING_TABLES`, `BITWISE_COLUMNS`, `SPAWN_FLAG_COLUMNS`,
`BITWISE_WARNING_COLUMNS`, `SNIFFED_COLUMNS`, `SCRIPT_COLUMNS`, `MARIADB_ONLY_SYNTAX`) are at the top of the script or
above their check.

When a finding is intended, say so in the pull request and ask a maintainer: there is no inline switch to silence
a check.

## Tests

```
python -m unittest discover -s apps/codestyle/tests -v
python apps/codestyle/codestyle-sql.py --dry-run --schema-dir apps/codestyle/tests/schema apps/codestyle/tests/fixtures
```

`tests/fixtures/pending_db_world/all_errors.sql` holds one block per finding a saved file can provoke, `clean.sql`
passes without one, and the two files under `tests/fixtures/data/sql` stand in for a change in `data/sql/base` and
`data/sql/archive`. The tests assert that a single run reports all of them, that a dry run exits 0 and that the clean
file passes. What a saved fixture can't hold (a missing final newline, a file that is not UTF-8), a double semicolon,
which code quality services would report as a defect of the repository, and the cases found in review are small files
the tests write themselves. `tests/schema` holds the table definitions the tests give to `--schema-dir`, so a change to
the real tables does not break them. A new check needs a block in `all_errors.sql` and its message in
`tests/test_codestyle_sql.py`. The fixtures hold whitespace mistakes on purpose: `tests/fixtures/.editorconfig` keeps
editors from repairing them.
