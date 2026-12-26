#
# This file is part of the AzerothCore Project. See AUTHORS file for Copyright information
#
# This program is free software; you can redistribute it and/or modify
# it under the terms of the GNU General Public License as published by
# the Free Software Foundation; either version 2 of the License, or
# (at your option) any later version.
#
# This program is distributed in the hope that it will be useful, but WITHOUT
# ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
# FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for
# more details.
#
# You should have received a copy of the GNU General Public License along
# with this program. If not, see <http://www.gnu.org/licenses/>.
#

"""Tests for apps/codestyle/codestyle-sql.py.

Run from the repository root:

    python -m unittest discover -s apps/codestyle/tests -v

The fixtures provoke every finding of the script a saved file can hold. The tests run it over them
and assert that each finding is reported in a single run, that a dry run exits 0, and that a clean
file passes. The other findings come from small files the tests write themselves.
"""
import os
import re
import subprocess
import sys
import tempfile
import unittest

TESTS_DIR = os.path.dirname(os.path.abspath(__file__))
REPO_ROOT = os.path.normpath(os.path.join(TESTS_DIR, "..", "..", ".."))
SCRIPT = os.path.join("apps", "codestyle", "codestyle-sql.py")
SCRIPT_FILE = os.path.join(REPO_ROOT, SCRIPT)  # to open it, from whatever directory the tests run
FIXTURES = os.path.join("apps", "codestyle", "tests", "fixtures")
# The table definitions of the tests, so they do not depend on the real ones in data/sql
SCHEMA = os.path.join("apps", "codestyle", "tests", "schema")
ALL_ERRORS = os.path.join(FIXTURES, "pending_db_world", "all_errors.sql")
CLEAN = os.path.join(FIXTURES, "pending_db_world", "clean.sql")

ALL_CHECKS = [
    "Multiple blank lines check",
    "Trailing whitespace check",
    "Newline check",
    "SQL codestyle check",
    "INSERT, UPDATE & DELETE safety usage check",
    "Missing semicolon check",
    "Backtick check",
    "Directory check",
    "File name check",
    "Table engine check",
    "Column type check",
    "USE statement check",
    "MySQL compatibility check",
    "Bitwise mask check",
    "Compact queries check",
    "Value range check",
]

# One fragment per finding the fixtures have to provoke
EXPECTED_ERRORS = [
    "Could not decode file",
    "The last line is not a newline",
    "Multiple blank lines found in",
    "Trailing whitespace found",
    "Tab found!",
    "Please use entryorguid syntax instead of EntryOrGuid",
    "DON'T EDIT broadcast_text TABLE",
    "REPLACE INTO statement found",
    "No DELETE keyword found before the INSERT",
    "The DELETE for `game_tele` must be in the block of DELETEs directly above its INSERT",
    "Invalid DELETE syntax",
    "Invalid INSERT syntax",
    "INSERT without a column list",
    "Entries from creature_template should not be deleted!",
    "DELETE FROM `creature` must filter on both `id` and `guid` (missing: `guid`)",
    "UPDATE `gameobject` must not use OR",
    "A statement touching `creature` must name it as its only target",
    "Missing backticks around (creature_template)",
    "Missing comma in",
    "Missing semicolon in",
    "Non-InnoDB engine found: 'myisam'",
    "Non-DEFAULT ROW_FORMAT found: 'dynamic'",
    "Non-utf8mb4 CHARSET found: 'utf8'",
    "Non-utf8mb4_unicode_ci COLLATE found: 'utf8_general_ci'",
    "Non-utf8mb4_unicode_ci COLLATE found: 'utf8mb4_bin' for column 'label'",
    "A character name column has to use COLLATE utf8mb4_bin",
    "Do not specify a display width for INT columns",
    "BOOL type is not allowed",
    "MEDIUMINT type is not allowed",
    "USE statement found",
    "IF EXISTS / IF NOT EXISTS inside ALTER TABLE is MariaDB syntax",
    "ALTER TABLE IF EXISTS is MariaDB syntax",
    "CREATE INDEX IF NOT EXISTS is MariaDB syntax",
    "DROP INDEX IF EXISTS is MariaDB syntax",
    "CREATE OR REPLACE TABLE / DATABASE is MariaDB syntax",
    "RETURNING is MariaDB syntax",
    "Absolute value 33554432 assigned to flag column `unit_flags`",
    "Multiple DELETE statements for table `game_graveyard`",
    "Multiple INSERT statements for table `game_graveyard`",
    "Multiple UPDATE statements for table `quest_template_addon`",
    "Value 4294967296 does not fit `phaseMask` of `creature` (INT UNSIGNED: 0 to 4294967295)",
    "Value 5 breaks the CHECK constraint on `Idx` of `creature_template_model` (at most 3)",
    "is changed/added in the base directory",
    "is changed/added in the archive directory",
]

EXPECTED_WARNINGS = [
    "UNSIGNED is deprecated for FLOAT, DOUBLE and DECIMAL",
    "Multiple DELETE statements for table `smart_scripts`",
    "Multiple UPDATE statements for table `quest_template_addon` with the same SET clause can be consolidated "
    "using an IN clause, as long as",
    "Absolute value 2 assigned to mask column `SpellPhaseMask` of `spell_proc`",
    "Hex value written to `flags_extra` of `creature_template`. It is valid, but consider the decimal value, "
    "which is how the column reads in the database: 0x2000 is 8192.",
    "`unit_flags` of `creature` overrides the template",
    "JOIN used to change data. Prefer a plain DELETE and INSERT with the values written out.",
    "Character(s) ¦ may not show in every client language",
    "Colour(s) in a text: |cffff0000 (red), |cff1eff00 (green). Check they are the ones meant.",
    "Colour code |cff00ff0 is not |c followed by 8 hex digits (AARRGGBB). The client shows it as text.",
    "Colour not closed with |r, it runs to the end of the text.",
    "Hashed or encoded value (SHA2). A reviewer can't read what it matches or writes",
    "Column(s) unit_flags of `creature_template` are being changed, these values are sniffed",
    "UPDATE changes AIName, ScriptName in `creature_template`",
    "Column(s) Text, NextPageID, VerifiedBuild of `page_text` are being inserted",
]

def run_script(*arguments: str) -> subprocess.CompletedProcess:
    # No colours, also when the tests themselves run in a GitHub Actions workflow
    environment = dict(os.environ, PYTHONIOENCODING = "utf-8", NO_COLOR = "1")
    return subprocess.run(
        [sys.executable, SCRIPT, "--schema-dir", SCHEMA, *arguments],
        cwd = REPO_ROOT, env = environment, stdout = subprocess.PIPE, stderr = subprocess.STDOUT,
        encoding = "utf-8")

class AllErrorsTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        # Two of the findings a saved fixture can't hold: an editor would add the final newline,
        # and a file that is not UTF-8 breaks tools that read the repository as text
        cls.temporary = tempfile.TemporaryDirectory()
        cls.undecodable = os.path.join(cls.temporary.name, "0_not_utf8.sql")
        with open(cls.undecodable, "wb") as file:
            file.write(b"-- \xff\xfe not UTF-8\n")
        cls.no_newline = os.path.join(cls.temporary.name, "1_no_newline.sql")
        with open(cls.no_newline, "wb") as file:
            file.write(b"SET @NO_NEWLINE := 1;")
        # The undecodable file goes first: everything after it must still be reported
        cls.paths = [cls.undecodable, cls.no_newline, FIXTURES]
        cls.dry = run_script("--dry-run", *cls.paths)
        cls.strict = run_script(*cls.paths)

    @classmethod
    def tearDownClass(cls) -> None:
        cls.temporary.cleanup()

    def test_dry_run_exits_zero(self) -> None:
        self.assertEqual(self.dry.returncode, 0, self.dry.stdout)
        self.assertIn("Dry run", self.dry.stdout)

    def test_normal_run_exits_one(self) -> None:
        self.assertEqual(self.strict.returncode, 1, self.strict.stdout)

    def test_both_runs_report_the_same_findings(self) -> None:
        def findings(output: str) -> list:
            return [line for line in output.splitlines() if line.startswith(("⛔", "❌", "❗"))]
        self.assertEqual(findings(self.dry.stdout), findings(self.strict.stdout))

    def test_every_error_is_reported_in_one_run(self) -> None:
        for fragment in EXPECTED_ERRORS:
            with self.subTest(error = fragment):
                self.assertIn(fragment, self.dry.stdout)

    def test_every_warning_is_reported(self) -> None:
        for fragment in EXPECTED_WARNINGS:
            with self.subTest(warning = fragment):
                self.assertIn(fragment, self.dry.stdout)

    def test_every_check_fails(self) -> None:
        for check in ALL_CHECKS:
            with self.subTest(check = check):
                self.assertIn(f"❌ {check}: Failed", self.dry.stdout)
        self.assertIn("❗ Sniffed data check: Warnings", self.dry.stdout)

    def test_text_values_are_not_read_as_sql(self) -> None:
        # The page_text row holds "DELETE", ";" and "--" inside its text
        with open(os.path.join(REPO_ROOT, ALL_ERRORS), encoding = "utf-8") as file:
            text_row = next(
                number for number, line in enumerate(file, start = 1) if "it must not be read as SQL" in line)
        self.assertNotIn(f"all_errors.sql at line {text_row}\n", self.dry.stdout)

    def test_paths_are_printed_with_forward_slashes(self) -> None:
        # On Windows the files below the given directory come back with backslashes
        findings = [line for line in self.dry.stdout.splitlines() if "fixtures" in line]
        self.assertTrue(findings)
        for line in findings:
            with self.subTest(line = line[:60]):
                self.assertNotIn("\\", line)

    def test_icons_match_the_outcome(self) -> None:
        # A finding that fails the run is printed with the error icon, one that doesn't with the
        # warning icon. Every warning comes after the last error.
        fixtures = "apps/codestyle/tests/fixtures/data/sql"
        self.assertIn(f"❌ {fixtures}/base/db_world/changed_in_base.sql", self.dry.stdout)
        self.assertIn(f"❌ {fixtures}/archive/db_world/changed_in_archive.sql", self.dry.stdout)
        findings = self.dry.stdout.split("❌ Multiple blank lines check:")[0]
        self.assertLess(findings.rindex("\n❌ "), findings.index("\n❗ "))

    def test_no_emoji_prints_text_labels(self) -> None:
        result = run_script("--dry-run", "--no-emoji", *self.paths)
        self.assertEqual(result.returncode, 0, result.stdout)
        for symbol in "❌❗✅➖":
            self.assertNotIn(symbol, result.stdout)
        self.assertIn("[ERROR]   Missing comma in", result.stdout)
        self.assertIn("[WARNING] UNSIGNED is deprecated", result.stdout)
        self.assertIn("[ERROR]   Backtick check: Failed", result.stdout)
        self.assertIn("[WARNING] Sniffed data check: Warnings", result.stdout)
        self.assertIn("[INFO]    Dry run: exiting with 0 anyway.", result.stdout)
        clean = run_script("--no-emoji", CLEAN)
        self.assertIn("[PASS]    Backtick check: Passed", clean.stdout)
        self.assertIn("[SKIP]    USE statement check: Skipped", clean.stdout)
        self.assertIn("[PASS]    Everything looks good", clean.stdout)

    def test_console_without_symbols_gets_text_labels(self) -> None:
        # A console that can only show ASCII: the labels switch by themselves and nothing crashes
        environment = dict(os.environ, PYTHONIOENCODING = "ascii", NO_COLOR = "1")
        result = subprocess.run(
            [sys.executable, SCRIPT, "--schema-dir", SCHEMA, "--dry-run", FIXTURES],
            cwd = REPO_ROOT, env = environment, stdout = subprocess.PIPE, stderr = subprocess.STDOUT,
            encoding = "ascii")
        self.assertEqual(result.returncode, 0, result.stdout)
        self.assertIn("[ERROR]   Missing comma in", result.stdout)
        self.assertIn("[WARNING] Sniffed data check: Warnings", result.stdout)

    def test_colors_only_when_asked_or_on_a_console(self) -> None:
        def run_with(variables: dict, *arguments: str) -> str:
            environment = dict(os.environ, PYTHONIOENCODING = "utf-8")
            for name in ("NO_COLOR", "FORCE_COLOR", "GITHUB_ACTIONS"):
                environment.pop(name, None)
            environment.update(variables)
            return subprocess.run(
                [sys.executable, SCRIPT, "--schema-dir", SCHEMA, "--dry-run", "--no-emoji", *arguments, FIXTURES],
                cwd = REPO_ROOT, env = environment, stdout = subprocess.PIPE, stderr = subprocess.STDOUT,
                encoding = "utf-8").stdout
        # The tests read the output through a pipe, which never gets colours by itself
        self.assertNotIn("\x1b[", run_with({}))
        forced = run_with({"FORCE_COLOR": "1"})
        errors_file = "apps/codestyle/tests/fixtures/pending_db_world/all_errors.sql"
        # Only the label carries the colour of its level, the location is cyan, a hint is grey
        # Line numbers are matched loosely, they move whenever a block is added to the fixture
        location = re.escape(errors_file)
        self.assertRegex(
            forced, rf"\x1b\[91m\[ERROR\]  \x1b\[0m Missing comma in \x1b\[36m{location} at line \d+\x1b\[39m\n")
        self.assertRegex(forced, rf"\x1b\[36m{location} at lines \d+ and \d+\x1b\[39m")
        self.assertIn("\x1b[90mIf this error is intended, please notify a maintainer\x1b[0m", forced)
        self.assertIn("\x1b[33m[WARNING]\x1b[0m UNSIGNED is deprecated", forced)
        self.assertIn("\x1b[32m[PASS]   \x1b[0m Newline check: Passed\n", forced)
        self.assertIn("\x1b[36m[INFO]   \x1b[0m ", forced)
        self.assertIn("\x1b[31m[FATAL]  \x1b[0m Path not found", run_with({"FORCE_COLOR": "1"}, "missing.sql"))
        self.assertIn("\x1b[91m[ERROR]  \x1b[0m ", run_with({"GITHUB_ACTIONS": "true"}))
        self.assertNotIn("\x1b[", run_with({"FORCE_COLOR": "1"}, "--no-color"))
        self.assertNotIn("\x1b[", run_with({"FORCE_COLOR": "1", "NO_COLOR": "1"}))

    def test_what_could_not_be_checked_is_fatal(self) -> None:
        # The undecodable file and a missing path are no codestyle findings: they are fatal, counted
        # apart, and still fail the run
        self.assertIn("⛔ Could not decode file", self.dry.stdout)
        self.assertIn("2026_01_01_00.sql is named like a merged update", self.dry.stdout)
        self.assertIn("2 fatal, ", self.dry.stdout)
        missing = run_script("--no-emoji", os.path.join(FIXTURES, "does_not_exist.sql"))
        self.assertEqual(missing.returncode, 1, missing.stdout)
        self.assertIn("[FATAL]   Path not found", missing.stdout)
        self.assertIn("1 fatal, 0 error(s)", missing.stdout)

    def test_spawn_flags_take_an_absolute_value(self) -> None:
        # A spawn flag at 0 inherits the template, so the full value is the correct way to write
        # one: it must never fail, and it gets the same reminder as the bitwise form
        with tempfile.TemporaryDirectory() as directory:
            path = os.path.join(directory, "spawn_flags.sql")
            with open(path, "w", encoding = "utf-8", newline = "\n") as file:
                file.write("UPDATE `creature` SET `unit_flags` = 33536 WHERE `guid` = 1 AND `id` = 2;\n")
                file.write("UPDATE `creature` SET `npcflag` = 0 WHERE `guid` = 1 AND `id` = 2;\n")
            result = run_script(path)
        self.assertEqual(result.returncode, 0, result.stdout)
        self.assertNotIn("❌", result.stdout)
        self.assertIn("❗ `unit_flags` of `creature` overrides the template", result.stdout)
        # 0 hands the field back to the template: no reminder needed
        self.assertNotIn("`npcflag` of `creature` overrides the template", result.stdout)

    def test_scattered_statements_only_warn(self) -> None:
        self.assertIn("Found 2 statements in a row", self.dry.stdout)
        self.assertNotIn("Found 3 statements in a row", self.dry.stdout)

    def test_runs_from_any_directory(self) -> None:
        environment = dict(os.environ, PYTHONIOENCODING = "utf-8", NO_COLOR = "1")
        result = subprocess.run(
            [sys.executable, os.path.join(REPO_ROOT, SCRIPT), "--schema-dir", os.path.join(REPO_ROOT, SCHEMA),
             "--dry-run", os.path.join(REPO_ROOT, FIXTURES)],
            cwd = self.temporary.name, env = environment, stdout = subprocess.PIPE, stderr = subprocess.STDOUT,
            encoding = "utf-8")
        self.assertEqual(result.returncode, 0, result.stdout)
        for check in ALL_CHECKS:
            if check != "Newline check":
                with self.subTest(check = check):
                    self.assertIn(f"❌ {check}: Failed", result.stdout)

class CleanFileTest(unittest.TestCase):
    def test_clean_file_passes_without_findings(self) -> None:
        result = run_script(CLEAN)
        self.assertEqual(result.returncode, 0, result.stdout)
        self.assertNotIn("❌", result.stdout)
        self.assertNotIn("❗", result.stdout)
        self.assertIn("Everything looks good", result.stdout)

    def test_default_run_only_reports_the_real_base_and_archive(self) -> None:
        # A repository of its own with a copy of the script: a changed file in data/sql/base has to be
        # reported, the fixtures that mirror that layout below apps/codestyle/tests must not be
        changed = ["data/sql/base/db_world/real.sql", "data/sql/archive/db_world/9.x/real.sql",
                   "data/sql/base/db_world/caf\u00e9.sql",
                   "apps/codestyle/tests/fixtures/data/sql/base/db_world/fixture.sql", "base/other.sql"]
        with tempfile.TemporaryDirectory() as repository:
            def git(*arguments: str) -> None:
                subprocess.run(
                    ["git", "-c", "user.name=test", "-c", "user.email=test@localhost", "-c", "commit.gpgsign=false",
                     *arguments], cwd = repository, check = True, stdout = subprocess.DEVNULL,
                    stderr = subprocess.DEVNULL)

            def write(path: str, content: str) -> None:
                target = os.path.join(repository, *path.split("/"))
                os.makedirs(os.path.dirname(target), exist_ok = True)
                with open(target, "w", encoding = "utf-8", newline = "\n") as file:
                    file.write(content)

            with open(SCRIPT_FILE, "r", encoding = "utf-8") as file:
                write("apps/codestyle/codestyle-sql.py", file.read())
            for path in changed:
                write(path, "-- as it is on master\n")
            write("data/sql/base/db_world/untouched.sql", "-- as it is on master\n")
            git("init", "-q")
            git("add", "-A")
            git("commit", "-q", "-m", "master")
            git("update-ref", "refs/remotes/origin/master", "HEAD")
            for path in changed:
                write(path, "-- changed on the branch\n")

            # git's output has to be read as UTF-8 also where that is not the default, as with the code
            # page of a Windows system. These three make it ASCII on Linux, whatever the locale is.
            environment = dict(os.environ, PYTHONIOENCODING = "utf-8", NO_COLOR = "1", PYTHONUTF8 = "0",
                               LC_ALL = "C", PYTHONCOERCECLOCALE = "0")
            result = subprocess.run(
                [sys.executable, os.path.join(repository, "apps", "codestyle", "codestyle-sql.py"), "--dry-run"],
                cwd = repository, env = environment, stdout = subprocess.PIPE, stderr = subprocess.STDOUT,
                text = True, encoding = "utf-8")

        output = result.stdout.replace(os.sep, "/")
        self.assertIn("data/sql/base/db_world/real.sql is changed/added in the base directory", output)
        # git quotes and escapes such a path unless it is asked not to
        self.assertIn("data/sql/base/db_world/caf\u00e9.sql is changed/added in the base directory", output)
        self.assertIn("data/sql/archive/db_world/9.x/real.sql is changed/added in the archive directory", output)
        self.assertNotIn("tests/fixtures", output)
        self.assertNotIn("other.sql", output)
        self.assertNotIn("untouched.sql", output)
        self.assertIn("Directory check: Failed", output)

    def test_missing_path_is_an_error(self) -> None:
        result = run_script(os.path.join(FIXTURES, "does_not_exist.sql"))
        self.assertEqual(result.returncode, 1, result.stdout)
        self.assertIn("Path not found", result.stdout)

class RegressionTest(unittest.TestCase):
    """One small file per case: what has to pass, warn or fail, and never crash."""

    def check(self, content: bytes, name: str = "case.sql", folder: str = "") -> subprocess.CompletedProcess:
        with tempfile.TemporaryDirectory() as directory:
            target = os.path.join(directory, folder)
            os.makedirs(target, exist_ok = True)
            path = os.path.join(target, name)
            with open(path, "wb") as file:
                file.write(content)
            return run_script(path)

    def assert_clean(self, result: subprocess.CompletedProcess) -> None:
        self.assertEqual(result.returncode, 0, result.stdout)
        self.assertNotIn("❌", result.stdout)
        self.assertNotIn("⛔", result.stdout)
        self.assertNotIn("Traceback", result.stdout)

    def test_statements_kept_apart_by_a_comment_only_warn(self) -> None:
        result = self.check(
            b"-- first\nDELETE FROM `game_tele` WHERE `id` = 1;\n"
            b"-- second\nDELETE FROM `game_tele` WHERE `id` = 2;\n")
        self.assert_clean(result)
        self.assertIn("❗ Multiple DELETE statements for table `game_tele`", result.stdout)
        self.assertIn("❗ Compact queries check: Warnings", result.stdout)

    def test_statements_kept_apart_by_a_blank_line_only_warn(self) -> None:
        result = self.check(
            b"DELETE FROM `game_tele` WHERE `id` = 1;\n\nDELETE FROM `game_tele` WHERE `id` = 2;\n")
        self.assert_clean(result)
        self.assertIn("❗ Multiple DELETE statements for table `game_tele`", result.stdout)

    def test_multi_table_delete_is_accepted(self) -> None:
        self.assert_clean(self.check(
            b"DELETE `a` FROM `game_tele` `a` JOIN `game_event` `b` ON `a`.`id` = `b`.`eventEntry` "
            b"WHERE `a`.`id` = 1;\n"))

    def test_multi_table_delete_opens_its_table_for_the_insert(self) -> None:
        # As merged in #29067: rows are removed from `worldstates`, named by an alias
        self.assert_clean(self.check(
            b"DELETE `new_ws` FROM `worldstates` AS `new_ws` INNER JOIN `worldstates` AS `old_ws` "
            b"ON `old_ws`.`entry` + 19812 = `new_ws`.`entry` WHERE `new_ws`.`entry` BETWEEN 20009 AND 20012;\n"
            b"INSERT INTO `worldstates` (`entry`, `value`, `comment`) SELECT `entry` + 19812, `value`, `comment` "
            b"FROM `worldstates` WHERE `entry` BETWEEN 197 AND 200;\n"
            b"DELETE FROM `worldstates` WHERE `entry` BETWEEN 197 AND 200;\n"))
        # Every table rows are removed from, also with a modifier or through USING
        self.assert_clean(self.check(
            b"DELETE `a`, `b` FROM `game_tele` `a`, `game_event` `b` WHERE `a`.`id` = `b`.`eventEntry`;\n"
            b"INSERT INTO `game_event` (`eventEntry`, `description`) VALUES\n(3, 'x');\n"
            b"\n"
            b"DELETE QUICK FROM `game_tele` WHERE `id` = 2;\n"
            b"INSERT INTO `game_tele` (`id`, `name`) VALUES\n(2, 'x');\n"
            b"\n"
            b"DELETE FROM `x` USING `game_tele` AS `x` WHERE `x`.`id` = 4;\n"
            b"INSERT INTO `game_tele` (`id`, `name`) VALUES\n(4, 'x');\n"))

    def test_join_only_warns(self) -> None:
        # Avoided, not forbidden: the run passes and the lines are named once
        result = self.check(
            b"DELETE `gt` FROM `game_tele` `gt` JOIN `game_event` `ge` ON `gt`.`id` = `ge`.`eventEntry` "
            b"WHERE `gt`.`id` = 1;\n"
            b"\n"
            b"UPDATE `game_tele` `gt` INNER JOIN `game_event` `ge` ON `gt`.`id` = `ge`.`eventEntry` "
            b"SET `gt`.`name` = 'x' WHERE `gt`.`id` = 2;\n"
            b"\n"
            b"DELETE FROM `game_event` WHERE `eventEntry` = 3;\n"
            b"INSERT INTO `game_event` (`eventEntry`, `description`) SELECT `a`.`id`, `a`.`name` FROM `game_tele` `a` "
            b"LEFT JOIN `game_graveyard` `b` ON `a`.`id` = `b`.`ID` WHERE `a`.`id` = 3;\n")
        self.assertEqual(result.returncode, 0, result.stdout)
        self.assertEqual(result.stdout.count("JOIN used to change data"), 1, result.stdout)
        self.assertIn("at lines 1, 3 and 6", result.stdout)
        self.assertIn("INSERT, UPDATE & DELETE safety usage check: Warnings", result.stdout)
        # Not a JOIN: a column of that name, a text, a comment, a SELECT that changes nothing
        result = self.check(
            b"UPDATE `game_tele` SET `join` = 1, `name` = 'INNER JOIN' WHERE `id` = 1; -- no JOIN here\n"
            b"SELECT 1 FROM `game_tele` `a` JOIN `game_event` `b` ON `a`.`id` = `b`.`eventEntry`;\n")
        self.assertNotIn("JOIN used to change data", result.stdout)

    def test_table_that_is_only_joined_is_not_open_for_an_insert(self) -> None:
        result = self.check(
            b"DELETE `gt` FROM `game_tele` `gt` JOIN `game_event` `ge` ON `gt`.`id` = `ge`.`eventEntry` "
            b"WHERE `gt`.`id` = 1;\n"
            b"INSERT INTO `game_event` (`eventEntry`, `description`) VALUES\n(1, 'x');\n")
        self.assertEqual(result.returncode, 1, result.stdout)
        self.assertIn("No DELETE keyword found before the INSERT", result.stdout)
        # Nor is a table whose name is the alias of the one rows are removed from
        result = self.check(
            b"DELETE `game_event` FROM `game_tele` AS `game_event` JOIN `game_event` AS `x` "
            b"ON `x`.`eventEntry` = `game_event`.`id`;\n"
            b"INSERT INTO `game_event` (`eventEntry`, `description`) VALUES\n(1, 'x');\n")
        self.assertEqual(result.returncode, 1, result.stdout)
        self.assertIn("No DELETE keyword found before the INSERT", result.stdout)
        # A table without alias followed by a plain JOIN: the joined table is still listed
        result = self.check(
            b"DELETE `ge` FROM `game_tele` JOIN `game_event` AS `ge` ON `ge`.`eventEntry` = `game_tele`.`id` "
            b"WHERE `ge`.`eventEntry` = 1;\n"
            b"INSERT INTO `game_event` (`eventEntry`, `description`) VALUES\n(1, 'x');\n"
            b"\n"
            b"DELETE `game_tele`, `game_event` FROM `game_tele` STRAIGHT_JOIN `game_event` "
            b"ON `game_event`.`eventEntry` = `game_tele`.`id` WHERE `game_tele`.`id` = 2;\n"
            b"INSERT INTO `game_event` (`eventEntry`, `description`) VALUES\n(2, 'x');\n")
        self.assert_clean(result)
        self.assertIn("JOIN used to change data", result.stdout)
        self.assertIn("at lines 1 and 5", result.stdout)
        # Nor is the name a DELETE ... USING gives its table
        result = self.check(
            b"DELETE FROM `game_event` USING `game_tele` AS `game_event` WHERE `game_event`.`id` = 4;\n"
            b"INSERT INTO `game_event` (`eventEntry`, `description`) VALUES\n(4, 'x');\n")
        self.assertEqual(result.returncode, 1, result.stdout)
        self.assertIn("No DELETE keyword found before the INSERT", result.stdout)

    def test_insert_ignore_is_accepted_after_its_delete(self) -> None:
        self.assert_clean(self.check(
            b"DELETE FROM `command` WHERE `name` = 'x';\n"
            b"INSERT IGNORE INTO `command` (`name`, `security`, `help`) VALUES ('x', 0, 'y');\n"))

    def test_insert_ignore_still_needs_a_delete(self) -> None:
        result = self.check(b"INSERT IGNORE INTO `command` (`name`, `security`, `help`) VALUES ('x', 0, 'y');\n")
        self.assertEqual(result.returncode, 1, result.stdout)
        self.assertIn("No DELETE keyword found before the INSERT", result.stdout)

    def test_delete_of_a_dependent_table_may_sit_in_the_block(self) -> None:
        self.assert_clean(self.check(
            b"DELETE FROM `creature_text` WHERE `CreatureID` = 1 AND `GroupID` = 0;\n"
            b"DELETE FROM `creature_text_locale` WHERE `CreatureID` = 1 AND `GroupID` = 0;\n"
            b"INSERT INTO `creature_text` (`CreatureID`, `GroupID`, `ID`, `comment`) VALUES\n(1, 0, 0, 'x');\n"))

    def test_variable_may_be_set_inside_the_delete_block(self) -> None:
        self.assert_clean(self.check(
            b"DELETE FROM `command` WHERE `name` = 'x';\nSET @HELP := 'y';\n"
            b"INSERT INTO `command` (`name`, `security`, `help`) VALUES ('x', 0, @HELP);\n"))

    def test_other_statement_closes_the_delete_block(self) -> None:
        result = self.check(
            b"DELETE FROM `command` WHERE `name` = 'x';\n"
            b"UPDATE `game_tele` SET `name` = 'y' WHERE `id` = 1;\n"
            b"INSERT INTO `command` (`name`, `security`, `help`) VALUES ('x', 0, 'y');\n")
        self.assertEqual(result.returncode, 1, result.stdout)
        self.assertIn("must be in the block of DELETEs directly above its INSERT", result.stdout)

    def test_whitespace_only_line_is_trailing_whitespace(self) -> None:
        result = self.check(b"SET @A := 1;\n   \nSET @B := 2;\n")
        self.assertEqual(result.returncode, 1, result.stdout)
        self.assertIn("Trailing whitespace found", result.stdout)

    def test_number_with_a_leading_zero_does_not_crash(self) -> None:
        result = self.check(b"UPDATE `creature_template` SET `flags_extra` = 0768 WHERE `entry` = 1;\n")
        self.assertNotIn("Traceback", result.stdout)
        self.assertEqual(result.returncode, 1, result.stdout)
        self.assertIn("Absolute value 0768 assigned to flag column `flags_extra`", result.stdout)

    def test_byte_order_mark_is_ignored(self) -> None:
        self.assert_clean(self.check(
            b"\xef\xbb\xbfDELETE FROM `command` WHERE `name` = 'x';\n"
            b"INSERT INTO `command` (`name`, `security`, `help`) VALUES ('x', 0, 'y');\n"))

    def test_temporary_table_is_a_table_definition(self) -> None:
        result = self.check(b"CREATE TEMPORARY TABLE `t` (\n  `id` INT(11) NOT NULL\n) ENGINE=MyISAM;\n")
        self.assertEqual(result.returncode, 1, result.stdout)
        self.assertIn("Non-InnoDB engine found", result.stdout)
        self.assertIn("Do not specify a display width for INT columns", result.stdout)

    def test_folder_called_base_is_linted_like_any_other(self) -> None:
        result = self.check(b"SET @A := 1;;\n", folder = "base")
        self.assertEqual(result.returncode, 1, result.stdout)
        self.assertIn("Double semicolon (;;) found", result.stdout)
        self.assertNotIn("is changed/added in the base directory", result.stdout)

    def test_update_with_a_text_is_not_called_mergeable(self) -> None:
        # The texts differ, so there is nothing to merge. Numbers that are the same still are.
        result = self.check(
            b"UPDATE `creature_text` SET `Text` = 'uno' WHERE `CreatureID` = 1;\n"
            b"UPDATE `creature_text` SET `Text` = 'dos' WHERE `CreatureID` = 2;\n")
        self.assertEqual(result.returncode, 0, result.stdout)
        self.assertNotIn("consolidated", result.stdout)
        result = self.check(
            b"UPDATE `creature_text` SET `Sound` = 5 WHERE `CreatureID` = 1;\n"
            b"UPDATE `creature_text` SET `Sound` = 5 WHERE `CreatureID` = 2;\n")
        self.assertEqual(result.returncode, 1, result.stdout)
        self.assertIn("consolidated", result.stdout)

    def test_hash_starts_a_comment(self) -> None:
        # The apostrophe of the comment must not open a string that hides the rest of the file
        result = self.check(
            b"# don't run twice\n"
            b"USE `acore_world`;\n"
            b"INSERT INTO `game_tele` (`id`, `name`) VALUES\n(1, 'x'); # delete from nothing\n")
        self.assertEqual(result.returncode, 1, result.stdout)
        self.assertIn("USE statement found", result.stdout)
        self.assertIn("No DELETE keyword found before the INSERT", result.stdout)
        self.assertNotIn("Missing backticks", result.stdout)

    def test_every_form_of_delete_keeps_the_template_tables(self) -> None:
        result = self.check(
            b"DELETE `ct` FROM `creature_template` `ct` WHERE `ct`.`entry` = 1;\n"
            b"DELETE QUICK FROM `gameobject_template` WHERE `entry` = 2;\n"
            b"DELETE FROM `qt` USING `quest_template` AS `qt` WHERE `qt`.`ID` = 3;\n"
            b"DELETE LOW_PRIORITY `item_template`.* FROM `item_template` WHERE `entry` = 4;\n"
            b"DELETE `gt` FROM `game_tele` `gt` JOIN `creature_template` `ct` ON `gt`.`id` = `ct`.`entry` "
            b"WHERE `gt`.`id` = 5;\n")
        self.assertEqual(result.returncode, 1, result.stdout)
        for table in ("creature_template", "gameobject_template", "quest_template", "item_template"):
            self.assertEqual(result.stdout.count(f"Entries from {table} should not be deleted"), 1, result.stdout)
        self.assertNotRegex(result.stdout, r"should not be deleted! \S+ at line 5")
        self.assertNotIn("Missing backticks", result.stdout)

    def test_hex_value_is_valid_and_gets_the_decimal_one_suggested(self) -> None:
        # 0x2000 and 8192 are the same value and both pass. Hex only gets a suggestion, with both forms.
        result = self.check(
            b"UPDATE `creature_template` SET `flags_extra` = `flags_extra` | 0x2000 WHERE `entry` IN (33259, 34257);\n"
            b"UPDATE `creature_template` SET `flags_extra` = `flags_extra` & ~0x80 WHERE `entry` = 1;\n"
            b"UPDATE `creature_template` SET `unit_flags` = `unit_flags` | 8192 WHERE `entry` = 2;\n"
            b"UPDATE `creature_template` SET `unit_flags2` = 0x0 WHERE `entry` = 3;\n")
        self.assertEqual(result.returncode, 0, result.stdout)
        self.assertIn("Hex value written to `flags_extra` of `creature_template`", result.stdout)
        self.assertIn("0x2000 is 8192, 0x80 is 128.", result.stdout)
        self.assertIn("at lines 1 and 2", result.stdout)
        self.assertEqual(result.stdout.count("Hex value written"), 1, result.stdout)

    def test_bitwise_findings_name_the_value(self) -> None:
        result = self.check(
            b"UPDATE `creature_template` SET `npcflag` = 0x80 WHERE `entry` = 1;\n"
            b"UPDATE `creature` SET `phaseMask` = 6 WHERE `guid` = 1 AND `id` = 2;\n"
            b"UPDATE `creature` SET `unit_flags` = 768 WHERE `guid` = 1 AND `id` = 2;\n")
        self.assertIn("Absolute value 0x80 assigned to flag column `npcflag`", result.stdout)
        self.assertIn("Hex value written to `npcflag` of `creature_template`", result.stdout)
        self.assertIn("0x80 is 128.", result.stdout)
        self.assertIn("Absolute value 6 assigned to mask column `phaseMask` of `creature`", result.stdout)
        self.assertIn("keeps only N. Written: 768.", result.stdout)

    def test_zero_is_zero_in_hex_too(self) -> None:
        result = self.check(
            b"UPDATE `creature` SET `npcflag` = 0x0 WHERE `guid` = 1 AND `id` = 2;\n"
            b"UPDATE `creature_template` SET `unit_flags` = 0x00 WHERE `entry` = 1;\n"
            b"UPDATE `creature_template` SET `npcflag` = `npcflag` | 0x80 WHERE `entry` = 3;\n"
            b"UPDATE `creature_template` SET `npcflag` = `npcflag` & ~0x80 WHERE `entry` = 4;\n")
        self.assertEqual(result.returncode, 0, result.stdout)
        self.assertNotIn("overrides the template", result.stdout)
        self.assertNotIn("Absolute value", result.stdout)
        result = self.check(b"UPDATE `creature_template` SET `npcflag` = 0x80 WHERE `entry` = 2;\n")
        self.assertEqual(result.returncode, 1, result.stdout)
        self.assertIn("Absolute value 0x80 assigned to flag column `npcflag`", result.stdout)

    def test_path_on_another_drive_is_printed_as_it_is(self) -> None:
        # os.path.relpath raises ValueError on Windows when the two paths are on different drives
        import importlib.util
        from unittest import mock
        spec = importlib.util.spec_from_file_location("codestyle_sql", SCRIPT_FILE)
        module = importlib.util.module_from_spec(spec)
        write_bytecode, sys.dont_write_bytecode = sys.dont_write_bytecode, True  # no __pycache__ beside the script
        try:
            spec.loader.exec_module(module)
        finally:
            sys.dont_write_bytecode = write_bytecode
        with mock.patch("os.path.relpath", side_effect = ValueError("path is on mount 'D:', start on mount 'C:'")):
            self.assertEqual(module.from_working_directory("D:/repo/data/sql/base/a.sql"),
                             "D:/repo/data/sql/base/a.sql")
            self.assertIn("a.sql", module.relative_path_parts(os.path.join("data", "sql", "base", "a.sql")))
            self.assertEqual(module.protected_directory(os.path.join("x", "data", "sql", "base", "a.sql")), "base")

    def test_same_text_twice_is_mergeable(self) -> None:
        result = self.check(
            b"UPDATE `creature_template` SET `AIName` = 'SmartAI' WHERE `entry` = 1;\n"
            b"UPDATE `creature_template` SET `AIName` = 'SmartAI' WHERE `entry` = 2;\n"
            b"UPDATE `creature_template` SET `AIName` = 'NullAI' WHERE `entry` = 3;\n")
        self.assertEqual(result.returncode, 1, result.stdout)
        self.assertIn("Found 2 statements in a row", result.stdout)
        self.assertIn("at lines 1 and 2", result.stdout)

    def test_template_delete_through_a_join_after_a_table_without_alias(self) -> None:
        for statement in (
                b"DELETE `ct` FROM `npc_vendor` JOIN `creature_template` `ct` ON `ct`.`entry` = `npc_vendor`.`entry` "
                b"WHERE `ct`.`entry` = 1;\n",
                b"DELETE `creature_template` FROM `npc_vendor` JOIN `creature_template` "
                b"ON `creature_template`.`entry` = `npc_vendor`.`entry` WHERE `npc_vendor`.`entry` = 1;\n",
                b"DELETE `ct` FROM `npc_vendor` STRAIGHT_JOIN `creature_template` `ct` "
                b"ON `ct`.`entry` = `npc_vendor`.`entry` WHERE `ct`.`entry` = 1;\n"):
            with self.subTest(statement = statement):
                result = self.check(statement)
                self.assertEqual(result.returncode, 1, result.stdout)
                self.assertIn("Entries from creature_template should not be deleted", result.stdout)

    def test_colours_of_a_text_are_named(self) -> None:
        # Also in a text only a Chinese client shows, in upper case, and once per colour
        result = self.check(
            "UPDATE `acore_string_locale` SET `content` = '|cffff0000[战场]:|r {}' "
            "WHERE `entry` = 1 AND `locale` = 'zhCN';\n"
            "UPDATE `acore_string` SET `content_default` = '|CFF0070DDblue|r |cffFF0000red|r' "
            "WHERE `entry` = 2;\n".encode("utf-8"))
        self.assert_clean(result)
        self.assertIn("Colour(s) in a text: |cffff0000 (red), |cff0070dd (blue). Check", result.stdout)
        self.assertIn("at lines 1 and 2", result.stdout)
        self.assertNotIn("not closed", result.stdout)
        self.assertNotIn("Colour code", result.stdout)
        self.assertNotIn("\x1b[", result.stdout)
        for code, name in (("ffffffff", "white"), ("ff808080", "grey"), ("ff000000", "black"),
                           ("ffff7f00", "orange"), ("ffffff00", "yellow"), ("ff00ccff", "cyan"),
                           ("ff9932cd", "purple"), ("ffff00ff", "pink")):
            with self.subTest(code = code):
                result = self.check(
                    f"UPDATE `acore_string` SET `content_default` = '|c{code}x|r' WHERE `entry` = 1;\n".encode())
                self.assertIn(f"|c{code} ({name})", result.stdout)

    def test_colour_is_shown_on_a_console_that_takes_colours(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            path = os.path.join(directory, "case.sql")
            with open(path, "wb") as file:
                file.write(b"UPDATE `acore_string` SET `content_default` = '|cff1eff00x|r' WHERE `entry` = 1;\n")
            environment = dict(os.environ, PYTHONIOENCODING = "utf-8", FORCE_COLOR = "1")
            environment.pop("NO_COLOR", None)
            result = subprocess.run(
                [sys.executable, SCRIPT, "--schema-dir", SCHEMA, path], cwd = REPO_ROOT, env = environment,
                stdout = subprocess.PIPE, stderr = subprocess.STDOUT, encoding = "utf-8")
        self.assertIn("\x1b[48;2;30;255;0m  \x1b[49m |cff1eff00 (green)", result.stdout)

    def test_what_is_no_colour_code_is_left_alone(self) -> None:
        # A colour the core fills in, a pipe written twice, a word after a pipe, a comment
        result = self.check(
            b"UPDATE `acore_string` SET `content_default` = '{}x |c{:08x}|Hitem:{}|h[{}]|h|r and |c{}{}|r' "
            b"WHERE `entry` = 1; -- |cff00 |cffff0000\n"
            b"UPDATE `command` SET `help` = 'Syntax: .list bank||cffff0000 bank|keyring|currency|cache "
            b"faction|cfaction |cafe |cdead |cfeature |cfaced' "
            b"WHERE `name` = 'x';\n")
        self.assert_clean(result)
        self.assertNotIn("Colour", result.stdout)
        self.assertIn("Client text check: Passed", result.stdout)

    def test_broken_and_open_colour_codes(self) -> None:
        result = self.check(
            b"UPDATE `acore_string` SET `content_default` = '|cff00f red, |cffgg0000 and |cfff0000 seven' "
            b"WHERE `entry` = 1;\n"
            b"UPDATE `acore_string` SET `content_default` = '|cffff0000a|R then |cff00ff00b' WHERE `entry` = 2;\n"
            b"UPDATE `acore_string` SET `content_default` = '|c{:08x}open' WHERE `entry` = 3;\n")
        self.assert_clean(result)
        self.assertIn("Colour code |cff00f, |cfff0000 is not |c followed by 8 hex digits", result.stdout)
        # White without its alpha: six letters and no digit
        white = self.check(b"UPDATE `acore_string` SET `content_default` = '|cffffffText|r' WHERE `entry` = 1;\n")
        self.assertIn("Colour code |cffffff is not |c followed by 8 hex digits", white.stdout)
        white = self.check(b"UPDATE `acore_string` SET `content_default` = '|cfffffffText|r' WHERE `entry` = 1;\n")
        self.assertIn("Colour code |cfffffff is not |c followed by 8 hex digits", white.stdout)
        self.assertIn("Colour not closed with |r", result.stdout)
        self.assertIn("at lines 2 and 3", result.stdout)
        # |R closes a colour like |r does
        result = self.check(b"UPDATE `acore_string` SET `content_default` = '|cffff0000a|R' WHERE `entry` = 1;\n")
        self.assertNotIn("not closed", result.stdout)

    def test_hashed_or_encoded_value_only_warns(self) -> None:
        result = self.check(
            b"UPDATE `acore_string_locale` SET `content` = 'x'\n"
            b"WHERE `entry` = 1 AND `locale` = 'deDE'\n"
            b"  AND SHA2(`content`, 256) = '70175b1629130e027ab685f0cc9ee027455eba21aa4828f1136329a38c50977d';\n"
            b"UPDATE `game_tele` SET `name` = unhex('4D79'),\n    `map` = X'4D79'\nWHERE `id` = 2;\n"
            b"UPDATE `game_tele` SET `name` = 0x4D7953514C4D7953514C WHERE `id` = 3 AND MD5(`name`) = 'x';\n")
        self.assert_clean(result)
        self.assertEqual(result.stdout.count("Hashed or encoded value"), 1, result.stdout)
        self.assertIn("Hashed or encoded value (SHA2, UNHEX, a hex text, MD5).", result.stdout)
        self.assertIn("at lines 1, 4 and 7", result.stdout)
        self.assertIn("SQL codestyle check: Warnings", result.stdout)
        # Each form alone, written on one line
        for statement, name in ((b"UPDATE `game_tele` SET `name` = X'4D79' WHERE `id` = 2;\n", "a hex text"),
                                (b"UPDATE `game_tele` SET `name` = 0x4D7953514C4D7953514C WHERE `id` = 3;\n",
                                 "a hex text"),
                                (b"UPDATE `game_tele` SET `name` = x'4d79' WHERE `id` = 2;\n", "a hex text"),
                                (b"UPDATE `game_tele` SET `name` = 'x' WHERE CRC32(`name`) = 1;\n", "CRC32"),
                                (b"UPDATE `game_tele` SET `name` = 'x' WHERE SHA(`name`) = 'y';\n", "SHA"),
                                (b"UPDATE `game_tele` SET `name` = md5 ('a') WHERE `id` = 2;\n", "MD5"),
                                # The "(" of the call may be the first thing on the next line
                                (b"UPDATE `game_tele` SET `name` = MD5\n('a') WHERE `id` = 2;\n", "MD5")):
            with self.subTest(statement = statement):
                result = self.check(statement)
                self.assert_clean(result)
                self.assertIn(f"Hashed or encoded value ({name}).", result.stdout)
        # A column or a table of such a name is no function: it needs its backticks and gets no warning
        result = self.check(b"UPDATE `game_tele` SET hex = 1 WHERE sha = 2 AND compress = 3;\n")
        self.assertEqual(result.returncode, 1, result.stdout)
        for word in ("hex", "sha", "compress"):
            self.assertIn(f"Missing backticks around ({word}).", result.stdout)
        self.assertNotIn("Hashed or encoded value", result.stdout)
        result = self.check(b"DELETE FROM `compress` WHERE `a` = 1;\nINSERT INTO compress (`a`) VALUES\n(1);\n")
        self.assertIn("Missing backticks around (compress).", result.stdout)
        self.assertNotIn("Hashed or encoded value", result.stdout)
        result = self.check(
            b"CREATE TABLE IF NOT EXISTS compress (\n  `a` INT NOT NULL,\n  KEY hex (`a`)\n) ENGINE=InnoDB;\n"
            b"CREATE TABLE sha (\n  `a` INT NOT NULL\n) ENGINE=InnoDB;\n")
        self.assertNotIn("Hashed or encoded value", result.stdout)
        for statement in (b"ALTER TABLE `game_tele` ADD INDEX hex (`id`);\n",
                          b"ALTER TABLE `game_tele` ADD CONSTRAINT `c` FOREIGN KEY (`id`) REFERENCES sha (`a`);\n"):
            with self.subTest(statement = statement):
                self.assertNotIn("Hashed or encoded value", self.check(statement).stdout)
        # The "(" on the next line only makes a call of a name that ends its line
        result = self.check(b"UPDATE `game_tele` SET `name` = 'x' WHERE sha = 2 AND `id` IN\n(1, 2);\n")
        self.assertIn("Missing backticks around (sha).", result.stdout)
        self.assertNotIn("Hashed or encoded value", result.stdout)
        # Not one: the word in a text or a comment, a column of that name, a number as wide as 64 bits
        result = self.check(
            b"UPDATE `game_tele` SET `name` = 'MD5(x) and SHA2(y)', `md5` = 1, `map` = `hex` -- UNHEX('00')\n"
            b"WHERE `id` = 0xFFFFFFFFFFFFFFFF;\n")
        self.assertNotIn("Hashed or encoded value", result.stdout)

    def test_blank_line_at_the_end_of_a_file_is_reported(self) -> None:
        result = self.check(b"SET @A := 1;\n\n")
        self.assertEqual(result.returncode, 1, result.stdout)
        self.assertIn("Multiple blank lines found at the end of", result.stdout)

    def test_dry_run_outside_a_git_repository_skips_the_directory_check(self) -> None:
        # A copy of the script alone: there is nothing git could compare to. It lies one folder down,
        # so git stops looking at the temporary folder, also where that one is inside a repository.
        with tempfile.TemporaryDirectory() as directory:
            repository = os.path.join(directory, "copy")
            target = os.path.join(repository, "apps", "codestyle")
            os.makedirs(target)
            with open(SCRIPT_FILE, "rb") as source, open(os.path.join(target, "codestyle-sql.py"), "wb") as copy:
                copy.write(source.read())
            environment = dict(os.environ, PYTHONIOENCODING = "utf-8", NO_COLOR = "1",
                               GIT_CEILING_DIRECTORIES = directory)
            result = subprocess.run(
                [sys.executable, os.path.join(target, "codestyle-sql.py"), "--dry-run"],
                cwd = repository, env = environment, stdout = subprocess.PIPE, stderr = subprocess.STDOUT,
                encoding = "utf-8")
        self.assertEqual(result.returncode, 0, result.stdout)
        self.assertNotIn("Traceback", result.stdout)
        self.assertIn("Directory check skipped, git could not compare to origin/master", result.stdout)
        self.assertIn("Directory check: Skipped", result.stdout)

    def test_join_using_a_template_table_is_no_delete_from_it(self) -> None:
        result = self.check(
            b"DELETE `gt` FROM `game_tele` `gt` JOIN `creature_template` USING (`entry`) WHERE `gt`.`id` = 1;\n")
        self.assertEqual(result.returncode, 0, result.stdout)
        self.assertNotIn("should not be deleted", result.stdout)

    def test_qualified_delete_and_truncate_keep_the_template_tables(self) -> None:
        result = self.check(
            b"DELETE FROM `acore_world`.`creature_template` WHERE `entry` = 1;\n"
            b"TRUNCATE TABLE `quest_template`;\n"
            b"TRUNCATE `item_template`;\n"
            b"TRUNCATE TABLE `game_tele`;\n")
        self.assertEqual(result.returncode, 1, result.stdout)
        self.assertIn("Entries from creature_template should not be deleted", result.stdout)
        self.assertIn("Entries from quest_template should not be deleted", result.stdout)
        self.assertIn("Entries from item_template should not be deleted", result.stdout)
        self.assertEqual(result.stdout.count("should not be deleted"), 3, result.stdout)

    def test_returning_inside_a_call_is_not_mariadb_syntax(self) -> None:
        result = self.check(
            b"DELETE FROM `game_tele` WHERE `id` = JSON_VALUE(`name`, '$.id' RETURNING UNSIGNED);\n")
        self.assertNotIn("MariaDB syntax", result.stdout)

    def test_client_text_only_looks_at_strings_other_clients_show(self) -> None:
        # Comments, and texts in a column or a row of a Korean or Chinese client
        clean = (
            "/* a box \u2500 in a block comment */\n"
            "UPDATE `game_tele` SET `name` = 'x' WHERE `id` = 1; -- and \u2500 after a statement\n"
            "UPDATE `item_template_locale` SET `Description` = '\u6212\u6307\u2500\u8303' "
            "WHERE `ID` = 1 AND `locale` = 'zhTW';\n"
            "UPDATE `acore_string` SET `locale_koKR` = '\u00a6 \uc628\ub77c\uc778' WHERE `entry` = 1;\n"
            "DELETE FROM `page_text_locale` WHERE `ID` = 9;\n"
            "INSERT INTO `page_text_locale` (`ID`, `locale`, `Text`) VALUES\n"
            "(9, 'koKR', '\u2500 \ud14d\uc2a4\ud2b8'),\n"
            "(9, 'esES', 'texto');\n")
        result = self.check(clean.encode("utf-8"))
        self.assertNotIn("may not show in every client language", result.stdout)

    def test_client_text_goes_by_the_column_not_by_the_language_of_the_text(self) -> None:
        # Korean text in content_default is shown by every client; so is the esES row and the frFR column
        shown = (
            "UPDATE `acore_string` SET `content_default` = '\u00a6 \uc628\ub77c\uc778', "
            "`locale_koKR` = '\u2502 \uc628\ub77c\uc778' WHERE `entry` = 1;\n"
            "\n"
            "DELETE FROM `page_text_locale` WHERE `ID` = 9;\n"
            "INSERT INTO `page_text_locale` (`ID`, `locale`, `Text`) VALUES\n"
            "(9, 'koKR', '\u2500 \ud14d\uc2a4\ud2b8'),\n"
            "(9, 'esES', '\u2588 texto');\n"
            "\n"
            "DELETE FROM `acore_string` WHERE `entry` = 5;\n"
            "INSERT INTO `acore_string` (`entry`, `content_default`, `locale_koKR`, `locale_frFR`) VALUES\n"
            "(5, 'plain', '\u251c \uc628\ub77c\uc778', '\u2551 fr');\n")
        result = self.check(shown.encode("utf-8"))
        self.assertIn("Character(s) \u00a6 \u2588 \u2551 may not show in every client language", result.stdout)
        self.assertIn("at lines 1, 6 and 10", result.stdout)

    def test_using_in_a_subquery_is_not_the_using_of_the_delete(self) -> None:
        result = self.check(
            b"DELETE FROM `game_tele` WHERE `id` IN (SELECT `ct`.`entry` FROM `npc_vendor` `v` JOIN `npc_trainer` "
            b"USING (`entry`) JOIN `creature_template` `ct` ON `ct`.`entry` = `v`.`entry`);\n"
            b"INSERT INTO `game_tele` (`id`, `name`) VALUES\n(1, 'x');\n")
        self.assertEqual(result.returncode, 0, result.stdout)
        self.assertNotIn("should not be deleted", result.stdout)
        self.assertNotIn("DELETE keyword", result.stdout)
        self.assertNotIn("block of DELETEs", result.stdout)

    def test_returning_needs_no_backticks(self) -> None:
        result = self.check(b"DELETE FROM `game_tele` WHERE `id` IN (9009) RETURNING `id`;\n")
        self.assertIn("RETURNING is MariaDB syntax", result.stdout)
        self.assertNotIn("Missing backticks", result.stdout)

    def test_hex_numbers_have_to_fit_too(self) -> None:
        result = self.check(
            b"UPDATE `creature` SET `phaseMask` = 0x100000000 WHERE `guid` = 1 AND `id` = 2;\n"
            b"UPDATE `creature` SET `phaseMask` = 0xFFFFFFFF WHERE `guid` = 2 AND `id` = 2;\n")
        self.assertIn("Value 0x100000000 does not fit `phaseMask` of `creature`", result.stdout)
        self.assertEqual(result.stdout.count("does not fit"), 1, result.stdout)

    def test_hash_comment_between_rows_keeps_the_insert_whole(self) -> None:
        result = self.check(
            b"DELETE FROM `game_tele` WHERE `id` IN (1, 2);\n"
            b"INSERT INTO `game_tele` (`id`, `name`) VALUES\n"
            b"(1, 'x'),\n"
            b"# the second one\n"
            b"(2, 'y');\n")
        self.assertEqual(result.returncode, 0, result.stdout)
        self.assertNotIn("Missing semicolon in", result.stdout)
        self.assertNotIn("Missing comma in", result.stdout)

    def test_update_with_a_text_over_several_lines_is_not_compared(self) -> None:
        # Only the first line of each would be read, where the two look the same
        result = self.check(
            b"UPDATE `game_tele` SET `name` = 'same',\n    `map` = 'uno' WHERE `id` = 1;\n"
            b"UPDATE `game_tele` SET `name` = 'same',\n    `map` = 'dos' WHERE `id` = 2;\n")
        self.assertNotIn("consolidated", result.stdout)

    def test_prepared_alter_table_reaches_the_schema(self) -> None:
        # tests/schema: `val` is SMALLINT in the base file and widened to INT by an ALTER TABLE that is
        # the text of a string, which also adds `added`. The same statement in a comment changes nothing.
        result = self.check(
            b"UPDATE `prep_fixture` SET `val` = 70000 WHERE `id` = 1;\n"
            b"UPDATE `prep_fixture` SET `added` = 255 WHERE `id` = 2;\n")
        self.assertEqual(result.returncode, 0, result.stdout)
        self.assertIn("Value range check: Passed", result.stdout)
        result = self.check(b"UPDATE `prep_fixture` SET `added` = 256 WHERE `id` = 2;\n")
        self.assertIn("Value 256 does not fit `added` of `prep_fixture` (TINYINT UNSIGNED", result.stdout)

    def test_prepared_alter_table_is_only_the_string_of_a_set(self) -> None:
        # tests/schema: the ALTER after a statement's "--", the one that is a text in an INSERT and the
        # first string of a CONCAT change nothing. `ordered` is added as INT by a prepared ALTER in double
        # quotes, then made SMALLINT by a plain one below it, and the later statement wins.
        result = self.check(
            b"UPDATE `prep_fixture` SET `val` = 300 WHERE `id` = 1;\n"
            b"UPDATE `prep_fixture` SET `ordered` = 65535 WHERE `id` = 2;\n")
        self.assertEqual(result.returncode, 0, result.stdout)
        self.assertIn("Value range check: Passed", result.stdout)
        result = self.check(
            b"UPDATE `prep_fixture` SET `added` = 256 WHERE `id` = 1;\n"
            b"UPDATE `prep_fixture` SET `ordered` = 70000 WHERE `id` = 2;\n")
        self.assertIn("Value 256 does not fit `added` of `prep_fixture` (TINYINT UNSIGNED", result.stdout)
        self.assertIn("Value 70000 does not fit `ordered` of `prep_fixture` (SMALLINT UNSIGNED", result.stdout)

    def test_schema_dir_with_files_but_no_table_is_fatal(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            os.makedirs(os.path.join(directory, "schema", "updates", "db_world"))
            with open(os.path.join(directory, "schema", "updates", "db_world", "2000_01_01_00.sql"), "wb") as file:
                file.write(b"UPDATE `game_tele` SET `name` = 'x' WHERE `id` = 1;\n")
            path = os.path.join(directory, "case.sql")
            with open(path, "wb") as file:
                file.write(b"UPDATE `creature` SET `phaseMask` = 4294967296 WHERE `guid` = 1 AND `id` = 2;\n")
            environment = dict(os.environ, PYTHONIOENCODING = "utf-8", NO_COLOR = "1")
            result = subprocess.run(
                [sys.executable, SCRIPT, "--no-emoji", "--schema-dir", os.path.join(directory, "schema"), path],
                cwd = REPO_ROOT, env = environment, stdout = subprocess.PIPE, stderr = subprocess.STDOUT,
                encoding = "utf-8")
        self.assertEqual(result.returncode, 1, result.stdout)
        self.assertIn("[FATAL]   No table definitions found in --schema-dir", result.stdout)

    def test_delete_by_alias_through_a_join_using_keeps_the_template_tables(self) -> None:
        result = self.check(
            b"DELETE `ct` FROM `npc_vendor` `t1` JOIN `creature_template` `ct` USING (`entry`) "
            b"WHERE `ct`.`entry` = 1;\n")
        self.assertEqual(result.returncode, 1, result.stdout)
        self.assertIn("Entries from creature_template should not be deleted", result.stdout)

    def test_updates_with_texts_sharing_a_line_are_not_compared(self) -> None:
        result = self.check(
            b"UPDATE `game_tele` SET `name` = 'uno' WHERE `id` = 1; "
            b"UPDATE `game_tele` SET `name` = 'dos' WHERE `id` = 2;\n")
        self.assertNotIn("consolidated", result.stdout)

    def test_doubled_quote_stays_inside_its_string(self) -> None:
        # 'it''s; DELETE ...' is one text: the ";" and the DELETE in it are no SQL
        result = self.check(
            b"UPDATE `game_tele` SET `name` = 'it''s; DELETE FROM `creature_template`' WHERE `id` = 1;\n")
        self.assertEqual(result.returncode, 0, result.stdout)
        self.assertNotIn("should not be deleted", result.stdout)

    def test_qualified_delete_opens_its_table_for_the_insert(self) -> None:
        result = self.check(
            b"DELETE FROM `acore_world`.`game_tele` WHERE `id` = 1;\n"
            b"INSERT INTO `acore_world`.`game_tele` (`id`, `name`) VALUES\n(1, 'x');\n"
            b"\n"
            b"DELETE FROM `acore_world`.`game_event` WHERE `eventEntry` = 1;\n"
            b"INSERT INTO `game_event` (`eventEntry`, `description`) VALUES\n(1, 'x');\n")
        self.assertEqual(result.returncode, 0, result.stdout)
        self.assertNotIn("No DELETE keyword found", result.stdout)
        self.assertNotIn("without a column list", result.stdout)

    def test_schema_dir_without_table_definitions_is_fatal(self) -> None:
        with tempfile.TemporaryDirectory() as directory:
            path = os.path.join(directory, "case.sql")
            with open(path, "wb") as file:
                file.write(b"UPDATE `creature` SET `phaseMask` = 4294967296 WHERE `guid` = 1 AND `id` = 2;\n")
            environment = dict(os.environ, PYTHONIOENCODING = "utf-8", NO_COLOR = "1")
            result = subprocess.run(
                [sys.executable, SCRIPT, "--no-emoji", "--schema-dir", os.path.join(directory, "nothing"), path],
                cwd = REPO_ROOT, env = environment, stdout = subprocess.PIPE, stderr = subprocess.STDOUT,
                encoding = "utf-8")
        self.assertEqual(result.returncode, 1, result.stdout)
        self.assertIn("[FATAL]   No table definitions found in --schema-dir", result.stdout)
        self.assertIn("Value range check: Failed", result.stdout)

    def test_schema_below_a_folder_called_base_reads_its_updates_whole(self) -> None:
        # The update holds an INSERT before the ALTER TABLE that widens the column. Only a base file,
        # a dump, is cut at its rows; which one a file is depends on its own folder, not on one above.
        with tempfile.TemporaryDirectory() as directory:
            schema = os.path.join(directory, "base", "schema")
            for folder, name, content in (
                    ("base", "t.sql",
                     "CREATE TABLE `range_fixture` (\n  `v` tinyint unsigned NOT NULL\n) ENGINE=InnoDB;\n"
                     "INSERT INTO `range_fixture` VALUES (1);\n"),
                    ("updates", "2000_01_01_00.sql",
                     "-- rows first, the change of the table after them\n"
                     "INSERT INTO `range_fixture` (`v`) VALUES (2);\n"
                     "ALTER TABLE `range_fixture` MODIFY `v` int unsigned NOT NULL;\n")):
                os.makedirs(os.path.join(schema, folder, "db_world"))
                with open(os.path.join(schema, folder, "db_world", name), "wb") as file:
                    file.write(content.encode("utf-8"))
            path = os.path.join(directory, "case.sql")
            with open(path, "wb") as file:
                file.write(b"UPDATE `range_fixture` SET `v` = 300 WHERE `v` = 1;\n"
                           b"UPDATE `range_fixture` SET `v` = -1 WHERE `v` = 2;\n")
            environment = dict(os.environ, PYTHONIOENCODING = "utf-8", NO_COLOR = "1")
            result = subprocess.run(
                [sys.executable, SCRIPT, "--schema-dir", schema, path],
                cwd = REPO_ROOT, env = environment, stdout = subprocess.PIPE, stderr = subprocess.STDOUT,
                encoding = "utf-8")
        self.assertNotIn("Value 300 does not fit", result.stdout)
        self.assertIn("Value -1 does not fit `v` of `range_fixture` (INT UNSIGNED", result.stdout)

    def test_schema_is_read_without_comments_and_strings(self) -> None:
        # tests/schema: `signed_value` is INT with the word unsigned in its COMMENT, and an ALTER that
        # would change it is commented out. `small_value` comes from a real ALTER, `dropped_value` is gone.
        result = self.check(
            b"UPDATE `codestyle_schema_fixture` SET `signed_value` = -1 WHERE `id` = 1;\n"
            b"UPDATE `codestyle_schema_fixture` SET `small_value` = 10 WHERE `id` = 2;\n"
            b"UPDATE `codestyle_schema_fixture` SET `dropped_value` = -5 WHERE `id` = 3;\n")
        self.assertEqual(result.returncode, 0, result.stdout)
        self.assertIn("Value range check: Passed", result.stdout)
        result = self.check(
            b"UPDATE `codestyle_schema_fixture` SET `small_value` = 300 WHERE `id` = 1;\n"
            b"UPDATE `codestyle_schema_fixture` SET `small_value` = 11 WHERE `id` = 2;\n")
        self.assertIn("Value 300 breaks the CHECK constraint on `small_value`", result.stdout)
        self.assertIn("Value 11 breaks the CHECK constraint on `small_value` of `codestyle_schema_fixture` (at most "
                      "10)", result.stdout)

    def test_pending_file_must_not_carry_the_name_of_a_merged_update(self) -> None:
        statement = b"UPDATE `game_tele` SET `name` = 'x' WHERE `id` = 1;\n"
        result = self.check(statement, name = "2026_12_12_00.sql", folder = "pending_db_world")
        self.assertEqual(result.returncode, 1, result.stdout)
        self.assertIn("2026_12_12_00.sql is named like a merged update", result.stdout)
        self.assertIn("pending_db_world/create_sql.sh, which names it rev_<timestamp>.sql", result.stdout)
        self.assertIn("File name check: Failed", result.stdout)
        self.assertIn("1 fatal, 0 error(s)", result.stdout)
        # The name create_sql.sh gives, and the date name where the bot puts it
        for name, folder in (("rev_1796727212354337700.sql", "pending_db_world"), ("2026_12_12_00.sql", "db_world")):
            result = self.check(statement, name = name, folder = folder)
            self.assertEqual(result.returncode, 0, result.stdout)
            self.assertIn("File name check: Passed", result.stdout)

    def test_very_long_number_does_not_end_the_run(self) -> None:
        # Python refuses to convert a number of several thousand digits
        result = self.check(
            b"UPDATE `creature_template` SET `npcflag` = " + b"0" * 5000 + b" WHERE `entry` = 1;\n"
            b"UPDATE `creature` SET `phaseMask` = 0x" + b"F" * 400 + b" WHERE `guid` = 1 AND `id` = 2;\n"
            b"UPDATE `creature` SET `phaseMask` = " + b"9" * 5000 + b" WHERE `guid` = 2 AND `id` = 2;\n")
        self.assertNotIn("Traceback", result.stdout)
        self.assertNotIn("assigned to flag column `npcflag`", result.stdout)
        self.assertEqual(result.stdout.count("does not fit `phaseMask` of `creature`"), 2, result.stdout)
        self.assertIn("Value 0xFFFFFFFFFFFFFFFFFF... (402 characters) does not fit", result.stdout)

    def test_schema_statements_count_in_their_order(self) -> None:
        # tests/schema: `n` is narrowed to TINYINT UNSIGNED before the table is renamed; `pct` gets a
        # second CHECK and is modified afterwards; `big` has a limit a float can't hold exactly
        result = self.check(
            b"UPDATE `order_fixture_renamed` SET `n` = 255 WHERE `id` = 1;\n"
            b"UPDATE `order_fixture_renamed` SET `pct` = 50 WHERE `id` = 2;\n"
            b"UPDATE `order_fixture_renamed` SET `big` = 9007199254740992 WHERE `id` = 3;\n")
        self.assertEqual(result.returncode, 0, result.stdout)
        self.assertIn("Value range check: Passed", result.stdout)
        result = self.check(
            b"UPDATE `order_fixture_renamed` SET `n` = 300 WHERE `id` = 1;\n"
            b"UPDATE `order_fixture_renamed` SET `pct` = 75 WHERE `id` = 2;\n"
            b"UPDATE `order_fixture_renamed` SET `pct` = -1 WHERE `id` = 3;\n"
            b"UPDATE `order_fixture_renamed` SET `big` = 9007199254740993 WHERE `id` = 4;\n")
        self.assertIn("Value 300 does not fit `n` of `order_fixture_renamed` (TINYINT UNSIGNED", result.stdout)
        self.assertIn("Value 75 breaks the CHECK constraint on `pct` of `order_fixture_renamed` (0 to 50)",
                      result.stdout)
        self.assertIn("Value -1 breaks the CHECK constraint on `pct`", result.stdout)
        self.assertIn("Value 9007199254740993 breaks the CHECK constraint on `big` of `order_fixture_renamed` "
                      "(at most 9007199254740992)", result.stdout)

    def test_alias_in_a_subquery_is_not_the_alias_of_the_delete(self) -> None:
        result = self.check(
            b"DELETE `gt` FROM `game_tele` `gt` WHERE EXISTS "
            b"(SELECT 1 FROM `creature_template` `gt` WHERE `gt`.`entry` = 1);\n")
        self.assertEqual(result.returncode, 0, result.stdout)
        self.assertNotIn("should not be deleted", result.stdout)

    def test_name_collation_exception_holds_on_one_line(self) -> None:
        result = self.check(
            b"ALTER TABLE `characters` MODIFY COLUMN `name` VARCHAR(12) COLLATE utf8mb4_bin NOT NULL;\n"
            b"CREATE TABLE `reserved_name` (`name` varchar(12) COLLATE utf8mb4_bin NOT NULL) ENGINE=InnoDB "
            b"DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;\n")
        self.assertEqual(result.returncode, 0, result.stdout)
        self.assertNotIn("COLLATE", result.stdout)
        result = self.check(
            b"CREATE TABLE `reserved_name` (`name` varchar(12) COLLATE utf8mb4_unicode_ci NOT NULL, "
            b"`note` varchar(12) COLLATE utf8mb4_bin NOT NULL) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 "
            b"COLLATE=utf8mb4_general_ci;\n")
        self.assertIn("A character name column has to use COLLATE utf8mb4_bin", result.stdout)
        self.assertIn("Non-utf8mb4_unicode_ci COLLATE found: 'utf8mb4_bin' for column 'note'", result.stdout)
        self.assertIn("Non-utf8mb4_unicode_ci COLLATE found: 'utf8mb4_general_ci' in", result.stdout)

    def test_update_that_computes_only_merges_over_different_rows(self) -> None:
        # Run twice on one row, `x` = `x` + 1 adds 2; merged with IN it would add 1
        apart = (
            b"UPDATE `game_tele` SET `map` = `map` + 1 WHERE `id` = 1;\n"
            b"UPDATE `game_tele` SET `map` = `map` + 1 WHERE `id` = 1;\n"
            b"\n"
            b"UPDATE `game_event` SET `occurence` = `occurence` + 1 WHERE `eventEntry` = @A;\n"
            b"UPDATE `game_event` SET `occurence` = `occurence` + 1 WHERE `eventEntry` = @B;\n"
            b"\n"
            b"UPDATE `game_graveyard` SET `Map` = `Map` + 1 WHERE `Map` = 1;\n"
            b"UPDATE `game_graveyard` SET `Map` = `Map` + 1 WHERE `Map` = 2;\n")
        result = self.check(apart)
        self.assertEqual(result.returncode, 0, result.stdout)
        self.assertNotIn("consolidated", result.stdout)
        # In either order, a variable row merges with nothing
        for rows in ((b"@A", b"5"), (b"5", b"@A"), (b"@A", b"@A")):
            result = self.check(b"".join(
                b"UPDATE `game_tele` SET `map` = `map` + 1 WHERE `id` = " + row + b";\n" for row in rows))
            self.assertEqual(result.returncode, 0, result.stdout)
            self.assertNotIn("consolidated", result.stdout, rows)
        # A row named again starts over: 1 | 1, 2 can merge its last two, 1, 2 | 1 its first two
        result = self.check(b"".join(
            b"UPDATE `game_tele` SET `map` = `map` + 1 WHERE `id` = " + row + b";\n" for row in (b"1", b"1", b"2")))
        self.assertIn("Found 2 statements in a row", result.stdout)
        self.assertIn("at lines 2 and 3", result.stdout)
        # Another statement in between ends the stretch too: the same row again, or a variable
        for second in (b"1", b"@A"):
            result = self.check(
                b"UPDATE `game_tele` SET `map` = `map` + 1 WHERE `id` = 1;\n"
                b"SET @X := 3;\n"
                b"UPDATE `game_tele` SET `map` = `map` + 1 WHERE `id` = " + second + b";\n")
            self.assertNotIn("consolidated", result.stdout, second)
        # Different rows kept apart by a comment are still worth a hint
        result = self.check(
            b"UPDATE `game_tele` SET `map` = `map` + 1 WHERE `id` = 1;\n"
            b"-- another one\n"
            b"UPDATE `game_tele` SET `map` = `map` + 1 WHERE `id` = 2;\n")
        self.assertEqual(result.returncode, 0, result.stdout)
        self.assertIn("consolidated using an IN clause, as long as the file stays readable", result.stdout)
        result = self.check(
            b"UPDATE `game_tele` SET `map` = `map` + 1 WHERE `id` = 1;\n"
            b"UPDATE `game_tele` SET `map` = `map` + 1 WHERE `id` = 2;\n")
        self.assertEqual(result.returncode, 1, result.stdout)
        self.assertIn("consolidated using an IN clause. Found 2 statements in a row", result.stdout)

    def test_insert_and_insert_ignore_do_not_merge(self) -> None:
        result = self.check(
            b"DELETE FROM `game_tele` WHERE `id` IN (1, 2);\n"
            b"INSERT INTO `game_tele` (`id`, `name`) VALUES (1, 'a');\n"
            b"INSERT IGNORE INTO `game_tele` (`id`, `name`) VALUES (2, 'b');\n")
        self.assertNotIn("consolidated", result.stdout)

    def test_use_is_found_after_another_statement_on_its_line(self) -> None:
        result = self.check(b"SELECT 1; USE `world`;\n")
        self.assertEqual(result.returncode, 1, result.stdout)
        self.assertIn("USE statement found", result.stdout)

    def test_use_is_found_after_a_statement_without_semicolon(self) -> None:
        result = self.check(b"SELECT 1\nUSE `world`;\n")
        self.assertIn("USE statement found", result.stdout)
        self.assertIn("at line 2", result.stdout)
        # Once, also when it is both the start of a statement and of a line
        result = self.check(b"USE `world`;\n")
        self.assertEqual(result.stdout.count("USE statement found"), 1, result.stdout)

    def test_index_hint_is_no_use_statement(self) -> None:
        result = self.check(
            b"DELETE FROM `game_tele` WHERE `id` IN (SELECT `entry` FROM `creature_template`\n"
            b"USE INDEX (`PRIMARY`) WHERE `entry` = 1);\n"
            b"DELETE FROM `game_event` WHERE `eventEntry` IN (SELECT `entry` FROM `creature_template`\n"
            b"USE KEY (`PRIMARY`) WHERE `entry` = 2);\n")
        self.assertNotIn("USE statement found", result.stdout)
        # A database whose name starts like the hint is still a database
        result = self.check(b"USE indexes;\nUSE keys;\n")
        self.assertEqual(result.stdout.count("USE statement found"), 2, result.stdout)

    def test_cte_in_a_delete_is_no_template_delete(self) -> None:
        result = self.check(
            b"DELETE `gt` FROM `game_tele` `gt` JOIN (WITH `c` AS (SELECT `entry` FROM `creature_template`) "
            b"SELECT `entry` FROM `c`) `x` ON `x`.`entry` = `gt`.`id` WHERE `gt`.`id` = 1;\n"
            b"DELETE `gt` FROM `game_event` `gt` JOIN (WITH `c` AS (SELECT 1) "
            b"SELECT `gt`.`entry` FROM `creature_template` `gt`) `x` ON `x`.`entry` = `gt`.`eventEntry` "
            b"WHERE `gt`.`eventEntry` = 1;\n")
        self.assertNotIn("should not be deleted", result.stdout)

    def test_hex_value_too_long_to_convert_is_shown_as_it_is(self) -> None:
        result = self.check(
            b"UPDATE `creature_template` SET `flags_extra` = `flags_extra` | 0x" + b"F" * 60 + b" WHERE `entry` = 1;\n")
        self.assertIn("in the database: 0xFFFFFFFFFFFFFFFFFF... (62 characters). ", result.stdout)
        self.assertNotIn(" is 1000000", result.stdout)
        # Leading zeros do not make a value too long
        result = self.check(
            b"UPDATE `creature_template` SET `flags_extra` = `flags_extra` | 0x" + b"0" * 50
            + b"1 WHERE `entry` = 1;\n")
        self.assertIn("0x000000000000000000... (53 characters) is 1. ", result.stdout)

    def test_template_delete_through_a_join_in_parentheses(self) -> None:
        result = self.check(
            b"DELETE `ct` FROM (`creature_template` `ct` JOIN `npc_vendor` `v` ON `v`.`entry` = `ct`.`entry`) "
            b"WHERE `v`.`item` = 1;\n")
        self.assertIn("Entries from creature_template should not be deleted", result.stdout)

    def test_long_value_is_cut_in_the_bitwise_message(self) -> None:
        result = self.check(b"UPDATE `creature_template` SET `npcflag` = " + b"7" * 5000 + b" WHERE `entry` = 1;\n")
        self.assertIn("Absolute value 77777777777777777777... (5000 characters) assigned to flag column", result.stdout)

    def test_verified_build_zero_has_to_hold_for_every_row(self) -> None:
        for where in (b"`VerifiedBuild` = 0 OR `ID` = 1", b"NOT `VerifiedBuild` = 0", b"`VerifiedBuild` != 0",
                      b"`VerifiedBuild` = 0 || `ID` = 1", b"`VerifiedBuild` = 0 XOR `ID` = 1",
                      b"!(`VerifiedBuild` = 0)", b"NOT (`ID` = 1 AND `VerifiedBuild` = 0)",
                      b"`ID` IN (SELECT `ID` FROM `page_text` WHERE `VerifiedBuild` = 0)",
                      b"`ID` = 1 AND (`VerifiedBuild` = 0 OR `ID` = 2)",
                      # AND binds first: these read (`VerifiedBuild` = 0 AND `ID` = 1) OR `ID` = 2
                      b"`VerifiedBuild` = 0 AND `ID` = 1 OR `ID` = 2",
                      b"`VerifiedBuild` = 0 AND `ID` = 1 || `ID` = 2",
                      b"`VerifiedBuild` = 0 AND `ID` = 1 XOR `ID` = 2",
                      # Not a condition of its own: the OR reaches further
                      b"`ID` = 1 OR `VerifiedBuild` IS NULL OR `VerifiedBuild` = 0",
                      b"`VerifiedBuild` IS NULL OR `VerifiedBuild` = 0 OR `ID` = 1",
                      b"`VerifiedBuild` = 0 AND `limit` = 5 OR `ID` = 1"):
            result = self.check(b"UPDATE `page_text` SET `Text` = 'changed' WHERE " + where + b";\n")
            self.assertIn("Column(s) Text of `page_text` are being changed", result.stdout, where)
        for where in (b"`ID` = 1 AND `VerifiedBuild` = 0", b"(`VerifiedBuild` = 0) AND `ID` BETWEEN 1 AND 5",
                      b"`ID` = 1 && `VerifiedBuild` = 0", b"`page_text`.`VerifiedBuild` = 0",
                      b"`VerifiedBuild` = 0 ORDER BY `ID` LIMIT 5", b"`ID` > 1 AND `VerifiedBuild` = 0 LIMIT 5",
                      b"`ID` = 1 AND (`VerifiedBuild` IS NULL OR `VerifiedBuild` = 0)",
                      b"`VerifiedBuild` IS NULL OR `VerifiedBuild` = 0",
                      b"`VerifiedBuild` IS NULL OR `VerifiedBuild` = 0 LIMIT 5",
                      b"`VerifiedBuild` = 0 || `VerifiedBuild` IS NULL ORDER BY `ID`",
                      b"`VerifiedBuild` IS NULL || `VerifiedBuild` = 0",
                      b"`ID` = 1 && (`page_text`.`VerifiedBuild` IS NULL OR `page_text`.`VerifiedBuild` = 0)",
                      # `limit` and `order` are columns here, not the end of the conditions
                      b"`limit` = 5 AND `VerifiedBuild` = 0", b"`order` = 5 AND `VerifiedBuild` = 0"):
            result = self.check(b"UPDATE `page_text` SET `Text` = 'changed' WHERE " + where + b";\n")
            self.assertNotIn("are being changed", result.stdout, where)

    def test_locale_code_only_counts_in_the_locale_column(self) -> None:
        shown = (
            "UPDATE `game_tele` SET `name` = '\u2502' WHERE `name` = 'zhCN';\n"
            "UPDATE `page_text_locale` SET `Text` = '\u2500' WHERE `locale` = 'koKR' OR `ID` = 1;\n"
            "DELETE FROM `game_tele` WHERE `id` = 9;\n"
            "INSERT INTO `game_tele` (`id`, `name`, `note`) VALUES\n(9, 'koKR', '\u2588');\n")
        result = self.check(shown.encode("utf-8"))
        self.assertIn("Character(s) \u2502 \u2500 \u2588 may not show in every client language", result.stdout)
        self.assertIn("at lines 1, 2 and 5", result.stdout)
        # A list of such locales limits the UPDATE to their rows too, a list with another one does not
        result = self.check(
            "UPDATE `page_text_locale` SET `Text` = '\u2500' WHERE `ID` = 1 AND `locale` IN ('zhCN', 'zhTW');\n"
            .encode("utf-8"))
        self.assertNotIn("may not show in every client language", result.stdout)
        result = self.check(
            "UPDATE `page_text_locale` SET `Text` = '\u2500' WHERE `ID` = 1 AND `locale` IN ('zhCN', 'deDE');\n"
            .encode("utf-8"))
        self.assertIn("may not show in every client language", result.stdout)
        # Written with the table name it is the same condition
        result = self.check(
            "UPDATE `page_text_locale` SET `Text` = '\u2500' WHERE `page_text_locale`.`locale` = 'koKR';\n"
            .encode("utf-8"))
        self.assertNotIn("may not show in every client language", result.stdout)

    def test_double_semicolon_is_reported(self) -> None:
        # Not in the fixtures: code quality services flag the saved line as a defect of the repository
        result = self.check(b"SET @DOUBLE := 1;;\n")
        self.assertEqual(result.returncode, 1, result.stdout)
        self.assertIn("Double semicolon (;;) found", result.stdout)
        self.assertIn("at line 1", result.stdout)

    def test_value_has_to_fit_the_column_type(self) -> None:
        result = self.check(
            b"UPDATE `creature` SET `spawntimesecs` = -1 WHERE `guid` = 1 AND `id` = 2;\n"
            b"UPDATE `creature` SET `spawntimesecs` = 4294967295 WHERE `guid` = 1 AND `id` = 2;\n"
            b"DELETE FROM `game_event` WHERE `eventEntry` IN (255, 256);\n"
            b"INSERT INTO `game_event` (`eventEntry`, `description`) VALUES\n(256, 'a'),\n(255, 'b');\n")
        self.assertEqual(result.returncode, 1, result.stdout)
        self.assertIn("Value -1 does not fit `spawntimesecs` of `creature` (INT UNSIGNED", result.stdout)
        self.assertIn("Value 256 does not fit `eventEntry` of `game_event` (TINYINT UNSIGNED", result.stdout)
        self.assertEqual(result.stdout.count("does not fit"), 2, result.stdout)

    def test_value_has_to_keep_to_the_check_constraints(self) -> None:
        result = self.check(
            b"UPDATE `creature_sparring` SET `SparringPCT` = 100.5 WHERE `GUID` = 1;\n"
            b"UPDATE `creature_sparring` SET `SparringPCT` = 100 WHERE `GUID` = 2;\n"
            b"UPDATE `creature_template_spell` SET `Index` = 8 WHERE `CreatureID` = 1;\n"
            b"UPDATE `creature_formations` SET `dist` = -1 WHERE `memberGUID` = 1;\n"
            b"UPDATE `creature_formations` SET `dist` = 0.5 WHERE `memberGUID` = 2;\n")
        self.assertEqual(result.returncode, 1, result.stdout)
        self.assertIn("Value 100.5 breaks the CHECK constraint on `SparringPCT` of `creature_sparring` (0 to 100)",
                      result.stdout)
        self.assertIn("Value 8 breaks the CHECK constraint on `Index` of `creature_template_spell` (0 to 7)",
                      result.stdout)
        self.assertIn("Value -1 breaks the CHECK constraint on `dist` of `creature_formations` (at least 0)",
                      result.stdout)
        self.assertEqual(result.stdout.count("breaks the CHECK"), 3, result.stdout)

    def test_check_that_only_warned_shows_warnings(self) -> None:
        result = self.check(b"UPDATE `spell_proc` SET `SpellPhaseMask` = 2 WHERE `SpellId` = 1;\n")
        self.assert_clean(result)
        self.assertIn("❗ Bitwise mask check: Warnings", result.stdout)

if __name__ == "__main__":
    unittest.main()
