# Codestyle checks

Two scripts lint the repository in CI: `codestyle-cpp.py` (C++) and `codestyle-sql.py` (SQL updates). This page
documents the SQL one. The rules it enforces are the [SQL standards](https://www.azerothcore.org/wiki/sql-standards).

<table>
<tr>
<td valign="top">

1. [Files](#files)
2. [Running it](#running-it)
3. [Reading the report](#reading-the-report)

</td>
<td valign="top">

4. [Checks](#checks)
5. [Lists the checks use](#lists-the-checks-use)
6. [When a finding is intended](#when-a-finding-is-intended)

</td>
<td valign="top">

7. [Tests](#tests)
8. [Adding a check](#adding-a-check)

</td>
</tr>
</table>

## Files

| File | What it is |
| --- | --- |
| `apps/codestyle/codestyle-sql.py` | The script. One function per check, the lists they use at the top. |
| `apps/codestyle/codestyle-cpp.py` | The C++ script. Not covered here. |
| `apps/codestyle/tests/test_codestyle_sql.py` | The tests, plain `unittest`. |
| `apps/codestyle/tests/fixtures/pending_db_world/all_errors.sql` | One block per finding a saved file can provoke. |
| `apps/codestyle/tests/fixtures/pending_db_world/clean.sql` | A file that passes without a finding. |
| `apps/codestyle/tests/fixtures/pending_db_world/2026_01_01_00.sql` | A pending file named like a merged update. |
| `apps/codestyle/tests/fixtures/data/sql/` | Stand-ins for a change in `data/sql/base` and `data/sql/archive`. |
| `apps/codestyle/tests/schema/` | Table definitions the tests give to `--schema-dir`. |
| `.github/workflows/sql-codestyle.yml` | Runs the script on pull requests that change `data/` or the script. |

## Running it

```
python apps/codestyle/codestyle-sql.py [--dry-run] [--no-emoji] [--no-color] [--schema-dir DIR] [PATH ...]
```

| Argument | What it does |
| --- | --- |
| no `PATH` | Checks every file in `data/sql/updates/pending_db_*`. This is what CI runs. |
| `PATH` | Checks only those files, or the `.sql` files below those directories. Nothing is fetched. |
| `--dry-run` | Same report, but the exit code is always 0 and git is never fetched. |
| `--no-emoji` | Marks the lines with text labels instead of symbols. |
| `--no-color` | Never colours the report. |
| `--schema-dir DIR` | Reads the table definitions for the value range check from `DIR` instead of `data/sql`. |

> [!TIP]
> To see what a file would get in CI without failing anything:
> `python apps/codestyle/codestyle-sql.py --dry-run data/sql/updates/pending_db_world/your_file.sql`

<details>
<summary>More on the arguments</summary>

- Without a `PATH` the script also fails the directory check for files changed in `data/sql/base` or
  `data/sql/archive` compared to `origin/master`. For that it runs `git fetch origin master`.
- `--schema-dir DIR`: `DIR` has the same layout as `data/sql` (`base/db_*`, `updates/db_*`), and a folder without
  table definitions is fatal. The tests use it with a small schema of their own.
- The script runs from any directory, needs Python 3.10+ and no extra packages.
- Paths in the report always use forward slashes, on Windows too.

</details>

## Reading the report

> [!NOTE]
> Every file goes through every check and every finding is printed. The script never stops at the first error, not
> even for a file it can't read.

| Symbol | Text label | Colour | Fails the run | Meaning |
| --- | --- | --- | --- | --- |
| ⛔ | `[FATAL]` | red | yes | Could not be checked (unreadable file, missing path, no git), or a date-named file. |
| ❌ | `[ERROR]` | light red | yes | A codestyle finding that fails the run, or a check that failed. |
| ❗ | `[WARNING]` | yellow | no | A finding that never fails the run, or a check that only warned. |
| ✅ | `[PASS]` | green | no | A check that passed. |
| ➖ | `[SKIP]` | grey | no | A check that had nothing to look at. |
| | `[INFO]` | cyan | no | Information about the run, such as the totals. |

A run that fails exits with code 1. Warnings are listed after the errors. The summary gives each check one status:
Failed, Warnings when it only warned, Passed, or Skipped when no file held anything the check applies to.

<details>
<summary>Fatal or error</summary>

A fatal is what could not be checked at all, or a file that can't go in as it is whatever it holds. An error is a
finding in a file that was read. Both fail the run, and they are counted apart in the totals.

</details>

<details>
<summary>Symbols, text labels and colours</summary>

The text labels are used with `--no-emoji`, and by themselves when the console can't show the symbols, for example
a Windows code page or output redirected to a file that is not UTF-8. Fatal and error use the colours of the server
console (red and light red), the others those of the aowow command line.

Colours are used on a console and in a GitHub Actions log, never in a file or a pipe. Only the label or symbol takes
the colour of its level. The message stays in the normal text colour, with the file and line in cyan and any hint on
the following lines in grey. `--no-color` or the `NO_COLOR` environment variable turns the colours off, `FORCE_COLOR`
turns them on anywhere.

</details>

<details>
<summary>How the script reads a file</summary>

Most checks read the statements without their comments (`--`, `#` and `/* */`) and with every string literal emptied,
also one that runs over several lines, so a keyword or a `;` inside a text value is not read as SQL. The blank lines,
whitespace, newline and SQL codestyle checks read the raw lines. The backtick check has its own, simpler handling: it
drops comments and the quoted text of each line by itself.

</details>

## Checks

The first nine run on every file. The others show as Skipped until a file holds something they apply to.

[Multiple blank lines](#check-blank-lines) ·
[Trailing whitespace](#check-whitespace) ·
[Newline](#check-newline) ·
[SQL codestyle](#check-sql-codestyle) ·
[INSERT, UPDATE & DELETE safety usage](#check-safety) ·
[Missing semicolon](#check-semicolon) ·
[Backtick](#check-backtick) ·
[Directory](#check-directory) ·
[File name](#check-file-name) ·
[Table engine](#check-table-engine) ·
[Column type](#check-column-type) ·
[USE statement](#check-use) ·
[MySQL compatibility](#check-mysql) ·
[Bitwise mask](#check-bitwise) ·
[Compact queries](#check-compact) ·
[Value range](#check-value-range) ·
[Sniffed data](#check-sniffed) ·
[Client text](#check-client-text)

| Check | A finding is | Function in `codestyle-sql.py` |
| --- | --- | --- |
| [Multiple blank lines](#check-blank-lines) | error | `multiple_blank_lines_check` |
| [Trailing whitespace](#check-whitespace) | error | `trailing_whitespace_check` |
| [Newline](#check-newline) | error | `newline_check` |
| [SQL codestyle](#check-sql-codestyle) | error, some warnings | `sql_check`, `unreadable_value_check` |
| [Safety usage](#check-safety) | error, some warnings | `insert_delete_safety_check`, `spawn_filter_check` |
| [Missing semicolon](#check-semicolon) | error | `semicolon_check` |
| [Backtick](#check-backtick) | error | `backtick_check` |
| [Directory](#check-directory) | error | `directory_check` |
| [File name](#check-file-name) | fatal | `file_name_check` |
| [Table engine](#check-table-engine) | error | `non_innodb_engine_check` |
| [Column type](#check-column-type) | error, some warnings | `column_type_check` |
| [USE statement](#check-use) | error | `use_statement_check` |
| [MySQL compatibility](#check-mysql) | error | `mysql_compatibility_check` |
| [Bitwise mask](#check-bitwise) | error, some warnings | `bitwise_mask_check` |
| [Compact queries](#check-compact) | error, some warnings | `compact_queries_check` |
| [Value range](#check-value-range) | error | `value_range_check` |
| [Sniffed data](#check-sniffed) | warning only | `sniffable_data_check` |
| [Client text](#check-client-text) | warning only | `client_text_check` |

<a id="check-blank-lines"></a>
### Multiple blank lines

Two blank lines in a row, or a blank line at the end of the file.

<a id="check-whitespace"></a>
### Trailing whitespace

Spaces or tabs at the end of a line, also on a line that holds nothing else.

<a id="check-newline"></a>
### Newline

A last line without a newline.

<a id="check-sql-codestyle"></a>
### SQL codestyle

Fails on any mention of `broadcast_text`, `EntryOrGuid` instead of `entryorguid`, `;;`, a line starting with a tab,
and a file that is not UTF-8. Warns on a hashed or encoded value.

<details>
<summary>The warning for hashed or encoded values</summary>

Only warns: a value that is hashed, encoded or encrypted (`MD5`, `SHA`, `SHA1`, `SHA2`, `CRC32`, `HEX`, `UNHEX`,
`TO_BASE64`, `FROM_BASE64`, `AES_ENCRYPT`, `AES_DECRYPT`, `COMPRESS`, `UNCOMPRESS`) or a text written as hex
(`X'4D79'`, or `0x` with more digits than a 64-bit number has).

A reviewer can't read what such a statement matches or writes, and an `UPDATE` guarded by the hash of the old text
does nothing on a database where that text differs.

The backtick check does not take these functions for columns when they are called, with their `(` on the same line
or first on the next. A column or a table of such a name without backticks still fails it.

Known limit: a table, key or column named like one of these functions is told from a call by what stands in front of
it (`INTO`, `TABLE`, `KEY`, `INDEX`, `REFERENCES`). Behind a database name (`` `db`.compress (...) ``), behind
`UNIQUE`, or as an index prefix (`hex(10)`) it is read as a call and gets the warning.

</details>

<a id="check-safety"></a>
### INSERT, UPDATE & DELETE safety usage

Fails on `REPLACE INTO`, an `INSERT` without a `DELETE` above it or without its column list, a `DELETE` from a
template table, and a spawn `DELETE` or `UPDATE` that is not filtered on `id` and `guid`. Warns on a `JOIN`.

<details>
<summary>All rules of this check</summary>

- `REPLACE INTO`.
- An `INSERT` whose table has no `DELETE` in the block of `DELETE`s directly above it. That block may also delete
  from dependent tables, and a batch split over several `INSERT`s shares it. A `SET @variable` may sit in it, any
  other statement ends it. A `DELETE` in another form opens the tables it removes rows from, not the ones it only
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

</details>

<a id="check-semicolon"></a>
### Missing semicolon

A statement without its `;`, a missing comma between two value rows.

<a id="check-backtick"></a>
### Backtick

A table or column name without backticks.

<a id="check-directory"></a>
### Directory

A file added or changed in `data/sql/base` or `data/sql/archive`.

<a id="check-file-name"></a>
### File name

Fatal: a file in a `pending_db_*` folder named like a merged update, `2026_12_12_00.sql`.

<details>
<summary>Why, and how to name the file</summary>

Only the bot gives that name, when it moves the file to `data/sql/updates/db_*` after the merge. A pending file is
created with the `create_sql.sh` of its folder, which names it `rev_<timestamp>.sql`.

</details>

<a id="check-table-engine"></a>
### Table engine

In `CREATE TABLE` / `ALTER TABLE`: an engine other than InnoDB, a `ROW_FORMAT` other than `DEFAULT`, a charset other
than `utf8mb4`, a collation other than `utf8mb4_unicode_ci`. The `name` column of `characters`, `profanity_name` and
`reserved_name` must use `utf8mb4_bin`.

<a id="check-column-type"></a>
### Column type

In `CREATE TABLE` / `ALTER TABLE`: an integer display width (`INT(11)`), `BOOL`, `MEDIUMINT`. Warns on `UNSIGNED`
with `FLOAT`, `DOUBLE` or `DECIMAL`.

<a id="check-use"></a>
### USE statement

`USE <database>`, since the database name is configurable. The index hint `USE INDEX (...)` of a query is not meant.

<a id="check-mysql"></a>
### MySQL compatibility

Syntax MariaDB accepts and MySQL rejects. AzerothCore only supports MySQL (8.0 and later), so a file tried on
MariaDB can break the import.

<details>
<summary>What is caught</summary>

`IF EXISTS` / `IF NOT EXISTS` inside `ALTER TABLE` (`ADD COLUMN IF NOT EXISTS`, `DROP COLUMN IF EXISTS`, ...),
`ALTER TABLE IF EXISTS`, `CREATE INDEX IF NOT EXISTS`, `DROP INDEX IF EXISTS`, `CREATE OR REPLACE TABLE` /
`DATABASE`, and `RETURNING` on `DELETE`, `INSERT` or `REPLACE`. The list is `MARIADB_ONLY_SYNTAX`, it is not
complete.

</details>

<a id="check-bitwise"></a>
### Bitwise mask

An `UPDATE` assigning a number other than 0 to a flag column (`unit_flags`, `npcflag`, `flags_extra`, ... of the
template tables) instead of `` `x` = `x` | N `` or `` `x` = `x` & ~N ``.

<details>
<summary>Hex values, masks written whole and spawn flags</summary>

- The flag columns are `BITWISE_COLUMNS`.
- Numbers can be decimal or hex: `0x80` is read like `128`, `0x00` like `0`. A hex value is valid but gets a warning
  that suggests the decimal one, with both shown (`0x2000 is 8192`), since decimal is how the column reads in the
  database. Every finding of this check names the value written.
- Only warns for masks usually written whole (`BITWISE_WARNING_COLUMNS`: `spell_proc`, `phaseMask`, `spawnMask`,
  ...).
- Any write other than 0 to a flag of a `creature` spawn (`SPAWN_FLAG_COLUMNS`) only warns too: at 0 the spawn uses
  the template's value, so the full value is the correct way to write one and `| N` would lose the template's bits.

</details>

<a id="check-compact"></a>
### Compact queries

Statements on consecutive lines that differ only in the row they name: `DELETE ... WHERE x = N`, single-row
`INSERT`s with the same columns, `UPDATE`s with the same `SET`.

<details>
<summary>What counts as the same, and when it only warns</summary>

- `UPDATE`s are compared with their texts: `'uno'` and `'dos'` are not the same. An `UPDATE` with a text that runs
  over several lines is not compared.
- `INSERT` and `INSERT IGNORE` are not merged with each other.
- An `UPDATE` that computes from the row (`` `x` = `x` + 1 ``) only counts over different rows named by a number. A
  row named by a variable merges with nothing; a row named again, or another statement in between, starts over. It
  never counts when it changes the column it filters on: merged, it would run once where it ran twice.
- Only warns when a comment, a blank line or another statement keeps the statements apart, and always only warns
  for `smart_scripts` and `conditions` (`COMPACT_WARNING_TABLES`).

</details>

<a id="check-value-range"></a>
### Value range

A whole number written into an integer column by an `UPDATE` or an `INSERT` with a column list that does not fit the
type of the column, or that breaks a `CHECK` constraint of the table. MySQL rejects such a statement, so the update
can't be imported.

<details>
<summary>Examples, where the types come from, and what is not checked</summary>

- Examples: 4294967296 in `creature.phaseMask` (`INT UNSIGNED`), -1 in an unsigned column, 5 in
  `creature_template_model.Idx` (`Idx` <= 3).
- The types and constraints are read on every run from `data/sql/base` and the `ALTER TABLE`s in `data/sql/updates`
  (or from `--schema-dir`), comments and string contents left out. Nothing is stored.
- An `ALTER TABLE` kept whole in the string of a `SET @variable` for a prepared statement is read too. A `SET` that
  uses `CONCAT` is not read.
- The statements of an update count in the order they stand, and every `CHECK` of a column has to hold, also after
  a `MODIFY` of the column.
- Not checked: a table name used in more than one database, and a constraint that is more than limits on single
  columns.
- A finding in a multi-row `INSERT` names the line the statement starts on.

</details>

<a id="check-sniffed"></a>
### Sniffed data

Never fails. Warns when an `UPDATE` or `INSERT` writes a sniffed column (`SNIFFED_COLUMNS`), and when an `UPDATE`
changes `AIName` or `ScriptName`.

<details>
<summary>When there is no warning</summary>

No warning for the `*_locale` tables, nor for an `UPDATE` limited to rows that are not sniff-backed
(`` `VerifiedBuild` = 0 ``, alone or with `IS NULL`, as one of the conditions its `WHERE` joins with `AND`: not
negated, not inside a subquery, and without an `OR` that lets other rows in).

</details>

<a id="check-client-text"></a>
### Client text

Never fails. Warns about characters that are not in the font of every client language, and names the colours a text
uses.

<details>
<summary>Characters</summary>

Warns about the broken bar `¦` and box-drawing or block characters (`│`, `├`, `─`, ...) in a string. They are not in
the font of every client language, which is why #25917 replaced them with ASCII in the `.pinfo` output. Comments are
not looked at.

A string only a Korean or Chinese client shows is not looked at either, since those clients' own texts use these
characters: one written to a column of that language (`locale_koKR`, `locale_zhCN`, `locale_zhTW`), or in a row or
an `UPDATE` whose `locale` column names such a locale (`` `locale` = 'koKR' `` or an `IN` list of such locales). The
same text in `content_default` is shown by every client and warns.

</details>

<details>
<summary>Colours</summary>

Colours are looked at in every string, whatever the language:

- The colours a file writes are named once, so they can be checked without reading hex: `|cffff0000 (red)`. On a
  console that takes colours a block in that colour stands in front of each. The client reads `|c` or `|C` followed
  by `AARRGGBB` and does not use the alpha.
- A colour code with a digit missing (`|cff00ff0`, `|cffffff`), which the client shows as text. Reported are 3 to 7
  hex digits after `|c` with at least one of 0 to 9 among them, and 6 or 7 of the letters a to f. A shorter run of
  letters is taken for a word and not reported.
- A colour that is not closed with `|r`. Each string is judged alone: a text put together from several strings
  (`CONCAT('|cffff0000', 'text', '|r')`) or a colour in a `LIKE` filter warns although nothing is wrong.
- Left alone: a colour the core fills in (`|c{}`, `|c{:08x}`), a pipe written twice (`||c...`), and a word after a
  pipe (`bank|currency`, `faction|cfaction`).

</details>

## Lists the checks use

All of them are in `codestyle-sql.py`, at the top of the script or above their check.

| List | Used by | Holds |
| --- | --- | --- |
| `NOT_DELETE_TABLES` | [Safety usage](#check-safety) | Template tables a file must not delete from. |
| `COMPACT_WARNING_TABLES` | [Compact queries](#check-compact) | Tables where mergeable statements only warn. |
| `BITWISE_COLUMNS` | [Bitwise mask](#check-bitwise) | Flag columns of the template tables. |
| `SPAWN_FLAG_COLUMNS` | [Bitwise mask](#check-bitwise) | Flag columns of a spawn, which only warn. |
| `BITWISE_WARNING_COLUMNS` | [Bitwise mask](#check-bitwise) | Masks usually written whole, which only warn. |
| `SNIFFED_COLUMNS` | [Sniffed data](#check-sniffed) | Columns that come from sniffs, per table. |
| `SCRIPT_COLUMNS` | [Sniffed data](#check-sniffed) | `AIName` and `ScriptName`. |
| `MARIADB_ONLY_SYNTAX` | [MySQL compatibility](#check-mysql) | Syntax only MariaDB accepts. |
| `UNREADABLE_FUNCTION_NAMES` | [SQL codestyle](#check-sql-codestyle) | Functions that hash, encode or encrypt. |

## When a finding is intended

> [!IMPORTANT]
> There is no inline switch to silence a check. When a finding is intended, say so in the pull request and ask a
> maintainer.

## Tests

```
python -m unittest discover -s apps/codestyle/tests -v
python apps/codestyle/codestyle-sql.py --dry-run --schema-dir apps/codestyle/tests/schema apps/codestyle/tests/fixtures
```

The tests assert that a single run over the fixtures reports every finding, that a dry run exits 0 and that the clean
file passes.

<details>
<summary>What the fixtures hold, and what the tests write themselves</summary>

- `tests/fixtures/pending_db_world/all_errors.sql` holds one block per finding a saved file can provoke, and
  `clean.sql` passes without one.
- The two files under `tests/fixtures/data/sql` stand in for a change in `data/sql/base` and `data/sql/archive`.
- Small files the tests write themselves: what a saved fixture can't hold (a missing final newline, a file that is
  not UTF-8), a double semicolon, which code quality services would report as a defect of the repository, and the
  cases found in review.
- `tests/schema` holds the table definitions the tests give to `--schema-dir`, so a change to the real tables does
  not break them.

</details>

> [!WARNING]
> The fixtures hold whitespace mistakes on purpose. `tests/fixtures/.editorconfig` keeps editors from repairing them,
> so do not reformat those files.

## Adding a check

1. Write the check as a function in `codestyle-sql.py` and call it from `check_file`.
2. Give it a line in `results`: `PASSED` if it runs on every file, `SKIPPED` if it only applies to some.
3. Add a block to `tests/fixtures/pending_db_world/all_errors.sql` and its message to `EXPECTED_ERRORS` or
   `EXPECTED_WARNINGS` in `tests/test_codestyle_sql.py`.
4. Describe it on this page: a row in the table of checks and a section of its own.
