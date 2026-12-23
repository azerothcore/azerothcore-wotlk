"""AzerothCore SQL codestyle check.

Usage, from any directory:

    python apps/codestyle/codestyle-sql.py [--dry-run] [--no-emoji] [--no-color] [--schema-dir DIR] [PATH ...]

Without PATH the files in data/sql/updates/pending_db_* are checked, and files changed in
data/sql/base or data/sql/archive (compared to origin/master) fail the directory check.
With PATH only those files, or the files below those directories, are checked.

Every file runs through every check and every finding is printed: nothing stops at the
first error. --dry-run prints the same report but always exits 0 and never fetches from git.
--no-emoji marks the lines with [FATAL], [ERROR], [WARNING], [PASS], [SKIP] and [INFO] instead of
symbols, which also happens by itself when the console can't show the symbols. On a console
and in a GitHub Actions log the lines are coloured unless --no-color or NO_COLOR is given.

Full description of every check: apps/codestyle/README.md
"""
import argparse
import colorsys
import io
import os
import sys
import re
import glob
import subprocess

# The repository root, two levels above this script, so the check runs from any directory
base_dir = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))

# Get the pending directory of the project
pattern = os.path.join(base_dir, 'data/sql/updates/pending_db_*')
src_directory = glob.glob(pattern)

# What marks a line of the report: a symbol, or a text label when the console can't show
# symbols or --no-emoji is given.
# - fatal: something could not be checked at all (unreadable file, missing path, no git), or a
#   file must not go in as it is whatever it holds (a pending file named like a merged update)
# - error: a codestyle finding. Fatal and error both fail the run, a warning never does.
# The text labels are padded so the messages line up. Fatal and error take the colours of the
# server console (red and light red), the others those of the aowow command line (yellow,
# green, grey, cyan).
SYMBOLS = {"fatal": "⛔", "error": "❌", "warning": "❗", "passed": "✅", "skipped": "➖", "info": ""}
TEXT_LABELS = {"fatal": "[FATAL]  ", "error": "[ERROR]  ", "warning": "[WARNING]", "passed": "[PASS]   ",
               "skipped": "[SKIP]   ", "info": "[INFO]   "}
ANSI_COLORS = {"fatal": "31", "error": "91", "warning": "33", "passed": "32", "skipped": "90", "info": "36"}
labels = SYMBOLS
use_color = False

# Paths of the files being judged, as they are printed, so they can be picked out of a message
known_paths = set()

# Make the place of a finding stand out: the path and the "at line N" that follows it, in cyan.
# Bold is no use here, a Windows console shows it like the normal text.
def highlight_location(text: str) -> str:
    for path in sorted(known_paths, key = len, reverse = True):
        location = re.escape(path) + r"(?: at lines? \d+(?:, \d+)*(?: and \d+(?: more)?)?)?"
        text, count = re.subn(location, lambda match: f"\x1b[36m{match.group(0)}\x1b[39m", text)
        if count:
            break
    return text

# A line of the report with its label. On a console that takes colours only the label carries
# the colour of its level, the message stays in the normal text colour so it is easy to read,
# with the location in cyan and the lines after the first one (hints) in grey.
def labelled(kind: str, text: str) -> str:
    if not use_color:
        return f"{labels[kind]} {text}" if labels[kind] else text  # no symbol for plain information
    first, newline, rest = text.partition("\n")
    line = highlight_location(first)
    if labels[kind]:
        line = f"\x1b[{ANSI_COLORS[kind]}m{labels[kind]}\x1b[0m {line}"
    if rest:
        line += f"\n\x1b[90m{rest}\x1b[0m"
    return line

PASSED = "Passed"
FAILED = "Failed"
SKIPPED = "Skipped"
WARNED = "Warnings"

# Global variables
error_handler = False
error_count = 0
fatal_count = 0
current_error_category = None
warnings_list = []
# Mandatory checks start as Passed. Optional checks start as Skipped and only turn into
# Passed or Failed once a file holds something they apply to.
results = {
    "Multiple blank lines check": PASSED,
    "Trailing whitespace check": PASSED,
    "Newline check": PASSED,
    "SQL codestyle check": PASSED,
    "INSERT, UPDATE & DELETE safety usage check": PASSED,
    "Missing semicolon check": PASSED,
    "Backtick check": PASSED,
    "Directory check": PASSED,
    "File name check": PASSED,
    "Table engine check": SKIPPED,
    "Column type check": SKIPPED,
    "USE statement check": SKIPPED,
    "MySQL compatibility check": SKIPPED,
    "Bitwise mask check": SKIPPED,
    "Compact queries check": SKIPPED,
    "Value range check": SKIPPED,
    "Sniffed data check": SKIPPED,
    "Client text check": SKIPPED
}
# The sentence that ends a finding a maintainer may wave through
NOTIFY_MAINTAINER = "\nIf this error is intended, please notify a maintainer"

# Tables whose rows must never be removed
NOT_DELETE_TABLES = ["creature_template", "gameobject_template", "item_template", "quest_template"]

# Tables where several single statements are often kept apart on purpose, one block per script
# or per condition group, so the compact queries check only warns about them
COMPACT_WARNING_TABLES = ["smart_scripts", "conditions"]

# Flag columns: an UPDATE has to set or clear bits (`x` = `x` | N, `x` = `x` & ~N) instead of
# overwriting the whole field, which would drop the other bits, sniffed ones included.
# Resetting a field to 0 is allowed.
BITWISE_COLUMNS = {
    "broadcast_text": ["Flags"],
    "creature_template": ["dynamicflags", "flags_extra", "npcflag", "type_flags", "unit_flags", "unit_flags2"],
    "game_event_npcflag": ["npcflag"],
    "gameobject_template_addon": ["flags"],
    "gossip_menu_option": ["OptionNpcFlag"],
    "item_template": ["Flags", "flagsCustom", "FlagsExtra"],
    "quest_template": ["Flags"],
    "quest_template_addon": ["SpecialFlags"]
}

# Flag columns of a spawn override the template: 0 means "use the template's value", any other
# value replaces it as a whole. So the absolute value is the correct way to write one, and
# `x` = `x` | N on a spawn still at 0 would store N alone and lose every template bit. Any
# write to them only warns, as a reminder to start from the template's value.
SPAWN_FLAG_COLUMNS = {
    "creature": ["dynamicflags", "npcflag", "unit_flags"]
}

# Mask columns that are usually written as a whole (a proc definition, a spawn or phase mask,
# a race or class mask): an absolute value only warns
BITWISE_WARNING_COLUMNS = {
    "creature": ["phaseMask", "spawnMask"],
    "disables": ["flags"],
    "game_event_battleground_holiday": ["bgflag"],
    "gameobject": ["phaseMask", "spawnMask"],
    "mail_level_reward": ["raceMask"],
    "npc_spellclick_spells": ["cast_flags"],
    "playercreateinfo_cast_spell": ["classMask", "raceMask"],
    "playercreateinfo_skills": ["classMask", "raceMask"],
    "playercreateinfo_spell_custom": ["classmask", "racemask"],
    "points_of_interest": ["Flags"],
    "quest_poi": ["Flags"],
    "smart_scripts": ["event_flags", "event_phase_mask"],
    "spell_area": ["racemask"],
    "spell_enchant_proc_data": ["attributeMask"],
    "spell_proc": ["AttributesMask", "HitMask", "ProcFlags", "SchoolMask", "SpellFamilyMask0", "SpellFamilyMask1",
                   "SpellFamilyMask2", "SpellPhaseMask", "SpellTypeMask"]
}

# Columns whose value the server sends to the client in a packet, so a sniff shows it: the fields
# WowPacketParser reads for 3.3.5a / 3.4.x, limited to columns that exist in the AzerothCore world
# database. Changing one needs sniff evidence. Left out on purpose:
# - the columns that only say which row it is (entry, guid, ID, ...);
# - what the parser fills with a placeholder or a default (guid, creature_text GroupID and ID,
#   spawntimesecs, wander_distance, MovementType, ...);
# - what the parser derives instead of reading: broadcast text ids (looked up from the text), the
#   emote and sound of a creature_text (separate packets matched by time), gossip option type and
#   action, and the zone, area, phase and spawn mask of a spawn (the sniffing player's own state);
# - the *_locale tables: sniffed translations are not expected to arrive, so they are filled
#   from other sources and not held back for a sniff.
# A row whose VerifiedBuild is 0 is not backed by a sniff either, so an UPDATE that only touches
# such rows (`VerifiedBuild` = 0 in its WHERE) gets no warning.
SNIFFED_COLUMNS = {
    "broadcast_text": [
        "LanguageID", "MaleText", "FemaleText", "EmoteID1", "EmoteID2", "EmoteID3", "EmoteDelay1", "EmoteDelay2",
        "EmoteDelay3", "SoundEntriesId", "EmotesID", "Flags", "VerifiedBuild"
    ],
    "creature": [
        "id", "map", "position_x", "position_y", "position_z", "orientation", "npcflag", "unit_flags", "dynamicflags",
        "VerifiedBuild", "CreateObject"
    ],
    "creature_addon": ["mount", "bytes1", "bytes2", "emote", "auras"],
    "creature_equip_template": ["ItemID1", "ItemID2", "ItemID3", "VerifiedBuild"],
    "creature_model_info": ["BoundingRadius", "CombatReach", "VerifiedBuild"],
    "creature_questitem": ["ItemId", "VerifiedBuild"],
    "creature_template": [
        "KillCredit1", "KillCredit2", "name", "subname", "IconName", "gossip_menu_id", "minlevel", "maxlevel",
        "faction", "npcflag", "speed_walk", "speed_run", "rank", "BaseAttackTime", "RangeAttackTime", "unit_class",
        "unit_flags", "unit_flags2", "dynamicflags", "family", "type", "type_flags", "VehicleId", "HoverHeight",
        "HealthModifier", "ManaModifier", "RacialLeader", "movementId", "VerifiedBuild"
    ],
    "creature_template_addon": ["mount", "bytes1", "bytes2", "emote", "auras"],
    "creature_template_model": ["CreatureDisplayID", "DisplayScale", "Probability", "VerifiedBuild"],
    "creature_template_spell": ["Spell", "VerifiedBuild"],
    "creature_text": ["Text", "Type", "Language"],
    "gameobject": [
        "id", "map", "position_x", "position_y", "position_z", "orientation", "rotation0", "rotation1", "rotation2",
        "rotation3", "animprogress", "state", "VerifiedBuild"
    ],
    "gameobject_addon": ["parent_rotation0", "parent_rotation1", "parent_rotation2", "parent_rotation3"],
    "gameobject_questitem": ["ItemId", "VerifiedBuild"],
    "gameobject_template": [
        "type", "displayId", "name", "IconName", "castBarCaption", "unk1", "size", "Data0", "Data1", "Data2", "Data3",
        "Data4", "Data5", "Data6", "Data7", "Data8", "Data9", "Data10", "Data11", "Data12", "Data13", "Data14",
        "Data15", "Data16", "Data17", "Data18", "Data19", "Data20", "Data21", "Data22", "Data23", "VerifiedBuild"
    ],
    "gameobject_template_addon": ["faction", "flags"],
    "gossip_menu_option": ["OptionIcon", "OptionText", "BoxCoded", "BoxMoney", "BoxText", "VerifiedBuild"],
    "item_template": [
        "class", "subclass", "SoundOverrideSubclass", "name", "displayid", "Quality", "Flags", "FlagsExtra",
        "BuyCount", "BuyPrice", "SellPrice", "InventoryType", "AllowableClass", "AllowableRace", "ItemLevel",
        "RequiredLevel", "RequiredSkill", "RequiredSkillRank", "requiredspell", "requiredhonorrank",
        "RequiredCityRank", "RequiredReputationFaction", "RequiredReputationRank", "maxcount", "stackable",
        "ContainerSlots", "stat_type1", "stat_value1", "stat_type2", "stat_value2", "stat_type3", "stat_value3",
        "stat_type4", "stat_value4", "stat_type5", "stat_value5", "stat_type6", "stat_value6", "stat_type7",
        "stat_value7", "stat_type8", "stat_value8", "stat_type9", "stat_value9", "stat_type10", "stat_value10",
        "ScalingStatDistribution", "ScalingStatValue", "dmg_min1", "dmg_max1", "dmg_type1", "dmg_min2", "dmg_max2",
        "dmg_type2", "armor", "holy_res", "fire_res", "nature_res", "frost_res", "shadow_res", "arcane_res", "delay",
        "ammo_type", "RangedModRange", "spellid_1", "spelltrigger_1", "spellcharges_1",
        "spellcooldown_1", "spellcategory_1", "spellcategorycooldown_1", "spellid_2", "spelltrigger_2",
        "spellcharges_2", "spellcooldown_2", "spellcategory_2", "spellcategorycooldown_2",
        "spellid_3", "spelltrigger_3", "spellcharges_3", "spellcooldown_3", "spellcategory_3",
        "spellcategorycooldown_3", "spellid_4", "spelltrigger_4", "spellcharges_4",
        "spellcooldown_4", "spellcategory_4", "spellcategorycooldown_4", "spellid_5", "spelltrigger_5",
        "spellcharges_5", "spellcooldown_5", "spellcategory_5", "spellcategorycooldown_5",
        "bonding", "description", "PageText", "LanguageID", "PageMaterial", "startquest", "lockid", "Material",
        "sheath", "RandomProperty", "RandomSuffix", "block", "itemset", "MaxDurability", "area", "Map", "BagFamily",
        "TotemCategory", "socketColor_1", "socketContent_1", "socketColor_2", "socketContent_2", "socketColor_3",
        "socketContent_3", "socketBonus", "GemProperties", "RequiredDisenchantSkill", "ArmorDamageModifier",
        "duration", "ItemLimitCategory", "HolidayId", "VerifiedBuild"
    ],
    "npc_text": [
        "text0_0", "text0_1", "lang0", "Probability0", "em0_0", "em0_1", "em0_2", "em0_3", "em0_4", "em0_5",
        "text1_0", "text1_1", "lang1", "Probability1", "em1_0", "em1_1", "em1_2", "em1_3", "em1_4", "em1_5",
        "text2_0", "text2_1", "lang2", "Probability2", "em2_0", "em2_1", "em2_2", "em2_3", "em2_4", "em2_5",
        "text3_0", "text3_1", "lang3", "Probability3", "em3_0", "em3_1", "em3_2", "em3_3", "em3_4", "em3_5",
        "text4_0", "text4_1", "lang4", "Probability4", "em4_0", "em4_1", "em4_2", "em4_3", "em4_4", "em4_5",
        "text5_0", "text5_1", "lang5", "Probability5", "em5_0", "em5_1", "em5_2", "em5_3", "em5_4", "em5_5",
        "text6_0", "text6_1", "lang6", "Probability6", "em6_0", "em6_1", "em6_2", "em6_3", "em6_4", "em6_5",
        "text7_0", "text7_1", "lang7", "Probability7", "em7_0", "em7_1", "em7_2", "em7_3", "em7_4", "em7_5",
        "VerifiedBuild"
    ],
    "npc_vendor": ["slot", "maxcount", "ExtendedCost", "VerifiedBuild"],
    "page_text": ["Text", "NextPageID", "VerifiedBuild"],
    "playercreateinfo": ["map", "zone", "position_x", "position_y", "position_z"],
    "points_of_interest": ["PositionX", "PositionY", "Icon", "Flags", "Importance", "Name"],
    "quest_details": [
        "Emote1", "Emote2", "Emote3", "Emote4", "EmoteDelay1", "EmoteDelay2", "EmoteDelay3", "EmoteDelay4",
        "VerifiedBuild"
    ],
    "quest_greeting": ["GreetEmoteType", "GreetEmoteDelay", "Greeting", "VerifiedBuild"],
    "quest_offer_reward": [
        "Emote1", "Emote2", "Emote3", "Emote4", "EmoteDelay1", "EmoteDelay2", "EmoteDelay3", "EmoteDelay4",
        "RewardText", "VerifiedBuild"
    ],
    "quest_poi": ["ObjectiveIndex", "MapID", "WorldMapAreaId", "Floor", "Priority", "Flags", "VerifiedBuild"],
    "quest_poi_points": ["X", "Y", "VerifiedBuild"],
    "quest_request_items": ["EmoteOnComplete", "EmoteOnIncomplete", "CompletionText", "VerifiedBuild"],
    "quest_template": [
        "QuestType", "QuestLevel", "MinLevel", "QuestSortID", "QuestInfoID", "SuggestedGroupNum",
        "RequiredFactionId1", "RequiredFactionId2", "RequiredFactionValue1", "RequiredFactionValue2",
        "RewardNextQuest", "RewardXPDifficulty", "RewardMoney", "RewardMoneyDifficulty", "RewardDisplaySpell",
        "RewardSpell", "RewardHonor", "RewardKillHonor", "StartItem", "Flags", "RequiredPlayerKills", "RewardItem1",
        "RewardAmount1", "RewardItem2", "RewardAmount2", "RewardItem3", "RewardAmount3", "RewardItem4",
        "RewardAmount4", "ItemDrop1", "ItemDropQuantity1", "ItemDrop2", "ItemDropQuantity2", "ItemDrop3",
        "ItemDropQuantity3", "ItemDrop4", "ItemDropQuantity4", "RewardChoiceItemID1", "RewardChoiceItemQuantity1",
        "RewardChoiceItemID2", "RewardChoiceItemQuantity2", "RewardChoiceItemID3", "RewardChoiceItemQuantity3",
        "RewardChoiceItemID4", "RewardChoiceItemQuantity4", "RewardChoiceItemID5", "RewardChoiceItemQuantity5",
        "RewardChoiceItemID6", "RewardChoiceItemQuantity6", "POIContinent", "POIx", "POIy", "POIPriority",
        "RewardTitle", "RewardTalents", "RewardArenaPoints", "RewardFactionID1", "RewardFactionValue1",
        "RewardFactionOverride1", "RewardFactionID2", "RewardFactionValue2", "RewardFactionOverride2",
        "RewardFactionID3", "RewardFactionValue3", "RewardFactionOverride3", "RewardFactionID4",
        "RewardFactionValue4", "RewardFactionOverride4", "RewardFactionID5", "RewardFactionValue5",
        "RewardFactionOverride5", "TimeAllowed", "AllowableRaces", "LogTitle", "LogDescription", "QuestDescription",
        "AreaDescription", "QuestCompletionLog", "RequiredNpcOrGo1", "RequiredNpcOrGo2", "RequiredNpcOrGo3",
        "RequiredNpcOrGo4", "RequiredNpcOrGoCount1", "RequiredNpcOrGoCount2", "RequiredNpcOrGoCount3",
        "RequiredNpcOrGoCount4", "RequiredItemId1", "RequiredItemId2", "RequiredItemId3", "RequiredItemId4",
        "RequiredItemId5", "RequiredItemId6", "RequiredItemCount1", "RequiredItemCount2", "RequiredItemCount3",
        "RequiredItemCount4", "RequiredItemCount5", "RequiredItemCount6", "Unknown0", "ObjectiveText1",
        "ObjectiveText2", "ObjectiveText3", "ObjectiveText4", "VerifiedBuild"
    ],
    "spell_target_position": ["MapID", "PositionX", "PositionY", "PositionZ", "VerifiedBuild"],
    "trainer": ["Type", "Greeting", "VerifiedBuild"],
    "trainer_spell": [
        "MoneyCost", "ReqSkillLine", "ReqSkillRank", "ReqAbility1", "ReqAbility2", "ReqAbility3", "ReqLevel",
        "VerifiedBuild"
    ],
}

# Server-side columns that decide which script drives an entry
SCRIPT_COLUMNS = ["AIName", "ScriptName"]

# Something that kept a file or a check from being looked at, or a file that can't go in as it
# is whatever it holds. It fails the run like an error, but it is not a codestyle finding, so it
# is counted and labelled apart.
def print_fatal(message: str) -> None:
    global current_error_category, fatal_count

    if current_error_category is not None and current_error_category != "fatal":
        print()

    print(labelled("fatal", message))
    current_error_category = "fatal"
    fatal_count += 1

def print_error_with_spacing(error_message: str, category: str) -> None:
    global current_error_category, error_count

    # Add spacing only when switching to a different category
    if current_error_category is not None and current_error_category != category:
        print()

    print(labelled("error", error_message))
    current_error_category = category
    error_count += 1

# Mark a check as failed, which also fails the whole run
def fail_check(check: str) -> None:
    global error_handler
    error_handler = True
    results[check] = FAILED

# A warning of a check. It never fails the run: the check shows Warnings unless it also failed.
def warn_check(check: str, warning: str) -> None:
    warnings_list.append(warning)
    if results[check] != FAILED:
        results[check] = WARNED

# "line 5", "lines 5, 8 and 12", or the first few lines and a count when there are many
def format_lines(line_numbers: list) -> str:
    if len(line_numbers) == 1:
        return f"line {line_numbers[0]}"
    shown = [str(line) for line in line_numbers[:6]]
    if len(line_numbers) > len(shown):
        return f"lines {', '.join(shown)} and {len(line_numbers) - len(shown)} more"
    return f"lines {', '.join(shown[:-1])} and {shown[-1]}"

# An optional check found something it applies to: Skipped becomes Passed, Failed stays Failed
def mark_applicable(check: str) -> None:
    if results[check] == SKIPPED:
        results[check] = PASSED

# Collect all files in all directories
def collect_files_from_directories(directories: list) -> list:
    all_files = []
    for directory in directories:
        for root, _, files in os.walk(directory):
            for file in sorted(files):
                if not file.endswith('.sh'):  # Skip .sh files
                    all_files.append(os.path.join(root, file))
    return all_files

# Files named on the command line: a file is taken as is, a directory is walked
def collect_files_from_paths(paths: list) -> list:
    all_files = []
    for path in paths:
        if os.path.isdir(path):
            all_files.extend(file for file in collect_files_from_directories([path]) if file.endswith('.sql'))
        elif os.path.isfile(path):
            all_files.append(path)
        else:
            print_fatal(f"Path not found: {display_path(path)}")
            fail_check("SQL codestyle check")
    return all_files

# Used to find changed or added files compared to master.
def get_changed_files(fetch: bool = True) -> list:
    if fetch:
        subprocess.run(["git", "fetch", "origin", "master"], check=True, cwd=base_dir)
    result = subprocess.run(
        # -z: paths as they are, each field ended by NUL. Without it git quotes and escapes a
        # path with a character outside ASCII, and such a path would not be recognised below.
        ["git", "diff", "--name-status", "-z", "origin/master"],
        cwd=base_dir,
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
        # git writes those paths as UTF-8, whatever encoding the system reads text in
        encoding="utf-8",
        errors="surrogateescape",
        check=True,
    )
    changed_files = []
    fields = result.stdout.split("\0")
    index = 0
    while index + 1 < len(fields):
        status = fields[index]
        # A rename or a copy (R100, C75) is followed by two paths, the old and the new one
        paths = 2 if status[:1] in ("R", "C") else 1
        if status in ("A", "M"):
            changed_files.append(fields[index + 1])
        index += 1 + paths
    return changed_files

# Path components of a file, relative to the repository when it lies inside it, so a
# directory called "base" or "archive" above the repository is never taken for data/sql/base
def relative_path_parts(file_path: str) -> list:
    absolute = os.path.abspath(file_path)
    try:
        relative = os.path.relpath(absolute, base_dir)
    except ValueError:  # another drive on Windows
        relative = absolute
    if relative.startswith(os.pardir):
        relative = absolute
    return os.path.normpath(relative).split(os.sep)

# "base" or "archive" when the path runs through data/sql/base or data/sql/archive, else None.
# Only that sequence counts: a folder merely called base or archive is like any other.
def protected_directory(file_path: str):
    parts = relative_path_parts(file_path)
    for index in range(len(parts) - 2):
        if parts[index] == "data" and parts[index + 1] == "sql" and parts[index + 2] in ("base", "archive"):
            return parts[index + 2]
    return None

def in_base_or_archive(file_path: str) -> bool:
    return protected_directory(file_path) is not None

# A path as it is printed: always with forward slashes, so a finding reads the same on Windows
# and on Linux and can be pasted into a git command
def display_path(path: str) -> str:
    return path.replace(os.sep, '/')

# A path relative to the working directory, or the path itself when there is no such thing:
# on Windows the working directory can be on another drive than the file
def from_working_directory(path: str) -> str:
    try:
        return os.path.relpath(path)
    except ValueError:
        return path

# The two parts of a DELETE that say what it removes rows from: the names before its table
# list (empty in the plain form) and the table list itself, as (targets, tables). None for
# anything that is no DELETE ... FROM.
def delete_parts(statement: str):
    match = re.match(
        r"DELETE\s+(?:(?:LOW_PRIORITY|QUICK|IGNORE)\s+)*(.*?)\bFROM\b(.*)", statement, re.IGNORECASE | re.DOTALL)
    if not match:
        return None
    before, after = match.group(1), match.group(2)
    # DELETE FROM `a` USING `t` `a`: the targets come after FROM. A USING (`column`) of a join,
    # in a statement that names its targets before FROM, is something else.
    # The same goes for a USING deeper in the statement, in a subquery of the WHERE: the
    # DELETE's own USING follows its list of names directly.
    using = re.match(r"([\s`\w.,*]+?)\bUSING\b(.*)", after, re.IGNORECASE | re.DOTALL)
    if using and not before.strip():
        before, after = using.group(1), using.group(2)
    # The tables the DELETE itself names: no subquery, which has names and aliases of its own,
    # and nothing from WHERE on. A join written in parentheses still counts.
    after = strip_subqueries(after).replace("(", " ").replace(")", " ")
    after = re.split(r"\bWHERE\b", after, maxsplit = 1, flags = re.IGNORECASE)[0]
    return before, after

# A name in table position in the table list of a DELETE: first in the list, after a comma, after
# JOIN. The second pattern also takes the alias the table is given, in backticks or bare. A bare
# word that is a keyword is no alias: in `a` JOIN `b` the table `a` has none.
TABLE_POSITION = r"(?:^|,|\b(?:STRAIGHT_)?JOIN\b)\s*(?:`?\w+`?\s*\.\s*)?`?(\w+)`?"
WORDS_AFTER_A_TABLE = ("AS", "ON", "USING", "JOIN", "INNER", "CROSS", "LEFT", "RIGHT", "NATURAL", "STRAIGHT_JOIN",
                       "PARTITION", "USE", "IGNORE", "FORCE", "ORDER", "LIMIT", "SET")
TABLE_AND_ALIAS = re.compile(
    TABLE_POSITION + r"(?:\s+(?:AS\s+)?(?:`(\w+)`|(?!(?:" + "|".join(WORDS_AFTER_A_TABLE) + r")\b)(\w+)))?",
    re.IGNORECASE)

# The tables out of `tables` a DELETE in one of the less common forms removes rows from:
# DELETE QUICK FROM `t`, DELETE `a` FROM `t` `a` JOIN ..., DELETE FROM `a` USING `t` `a` ...
def delete_targets(statement: str, tables: list) -> list:
    parts = delete_parts(statement)
    if not parts:
        return []
    before, after = parts
    if not before.strip():
        named = re.match(r"\s*(?:`?\w+`?\s*\.\s*)?`?(\w+)`?", after)
        return [named.group(1)] if named and named.group(1) in tables else []
    targets = set(re.findall(r"\w+", re.sub(r"\.\s*\*", "", before)))
    # Every name in table position (first in the list, after a comma, after JOIN) with the
    # alias it is given. A table that has an alias goes by that alias alone, and a name that is
    # the alias of one table is not another table of that name:
    #   DELETE `b` FROM `a` AS `b` JOIN `b` AS `c` ...   removes rows from `a`
    removed = set()
    for table, quoted_alias, bare_alias in TABLE_AND_ALIAS.findall(after):
        if (quoted_alias or bare_alias or table) in targets:
            removed.add(table.lower())
    return [table for table in tables if table.lower() in removed]

# Every table a DELETE in one of the less common forms removes rows from. A table that is only
# joined, to pick the rows, is not one of them.
#   DELETE `n` FROM `worldstates` AS `n` INNER JOIN `other` AS `o` ON ...   ->   worldstates
def deleted_from(statement: str) -> list:
    parts = delete_parts(statement)
    if not parts:
        return []
    named = re.findall(TABLE_POSITION, parts[1], re.IGNORECASE)
    return delete_targets(statement, list(dict.fromkeys(named)))

# The name a merged update has in data/sql/updates/db_*: 2026_12_12_00.sql
MERGED_UPDATE_NAME = re.compile(r"\d{4}_\d{2}_\d{2}_\d{2,}\.sql", re.IGNORECASE)

# A pending update is named rev_<timestamp>.sql by create_sql.sh. The date name is given by the
# bot that moves the file to data/sql/updates/db_* once the pull request is merged: a file that
# already carries one can collide with the name the bot hands out that day.
def file_name_check(path: str) -> None:
    folder = os.path.basename(os.path.dirname(os.path.abspath(path)))
    name = os.path.basename(path)
    if not folder.startswith("pending_db_") or not MERGED_UPDATE_NAME.fullmatch(name):
        return
    file_path = display_path(path)
    known_paths.add(file_path)
    print_fatal(
        f"{file_path} is named like a merged update. That name is only given by the bot, when the pull request "
        f"is merged.\nCreate the file with {display_path(os.path.join(os.path.dirname(path), 'create_sql.sh'))}, "
        f"which names it rev_<timestamp>.sql, and move your SQL into it.")
    fail_check("File name check")

# Run every check on one file. A file that can't be read is reported and the run goes on.
def check_file(path: str) -> None:
    file_path = display_path(path)
    known_paths.add(file_path)
    try:
        # utf-8-sig drops a byte order mark, which would otherwise hide the first statement
        with open(path, 'r', encoding='utf-8-sig') as file:
            multiple_blank_lines_check(file, file_path)
            trailing_whitespace_check(file, file_path)
            newline_check(file, file_path)
            sql_check(file, file_path)
            insert_delete_safety_check(file, file_path)
            semicolon_check(file, file_path)
            backtick_check(file, file_path)
            non_innodb_engine_check(file, file_path)
            column_type_check(file, file_path)
            use_statement_check(file, file_path)
            mysql_compatibility_check(file, file_path)
            unreadable_value_check(file, file_path)
            bitwise_mask_check(file, file_path)
            compact_queries_check(file, file_path)
            value_range_check(file, file_path)
            sniffable_data_check(file, file_path)
            client_text_check(file, file_path)
    except UnicodeDecodeError:
        print_fatal(f"Could not decode file {file_path} (it must be UTF-8)")
        fail_check("SQL codestyle check")
    except OSError as error:
        print_fatal(f"Could not read file {file_path}: {error}")
        fail_check("SQL codestyle check")

# Main function to parse all the files of the project
def parsing_file(files: list, explicit_paths: bool, dry_run: bool) -> None:
    print("Starting AzerothCore SQL Codestyle check...")
    print(" ")
    print("Please read the SQL Standards for AzerothCore:")
    print("https://www.azerothcore.org/wiki/sql-standards")
    print(" ")
    if dry_run:
        print(labelled("info", "Dry run: every finding is reported, the exit code stays 0."))
        print(" ")

    # Iterate over all files in data/sql/updates/pending_db_*, or over the given paths
    checked_files = 0
    for file_path in files:
        if in_base_or_archive(file_path):
            continue
        file_name_check(file_path)
        check_file(file_path)
        checked_files += 1

    if explicit_paths:
        # The given files are judged by where they lie, there is nothing to compare against
        for file_path in files:
            if in_base_or_archive(file_path):
                directory_check(None, display_path(file_path))
    else:
        # Make sure we only check changed or added files when we work with base/archive paths
        try:
            changed_files = get_changed_files(fetch = not dry_run)
        except (subprocess.CalledProcessError, OSError) as error:
            changed_files = []
            if dry_run:
                results["Directory check"] = SKIPPED
                warnings_list.append(f"Directory check skipped, git could not compare to origin/master: {error}")
            else:
                print_fatal(f"Could not compare to origin/master: {error}")
                fail_check("Directory check")
        # Iterate over all file paths, which git reports relative to the repository root. Only
        # data/sql/base and data/sql/archive count: a "base" directory elsewhere is no SQL base.
        for file_path in changed_files:
            if file_path.startswith(("data/sql/base/", "data/sql/archive/")):
                shown = from_working_directory(os.path.join(base_dir, file_path))
                directory_check(None, display_path(shown))

    # Warnings never fail the run, they are listed after the errors
    if warnings_list:
        print()
        for warning in warnings_list:
            print(labelled("warning", warning))

    # Output the results
    print("\n ")
    kinds = {PASSED: "passed", FAILED: "error", SKIPPED: "skipped", WARNED: "warning"}
    for check, result in results.items():
        suffix = " (nothing to check)" if result == SKIPPED else ""
        print(labelled(kinds[result], f"{check}: {result}{suffix}"))
    print(" ")
    print(labelled("info", f"{checked_files} file(s) checked, {fatal_count} fatal, {error_count} error(s), "
                           f"{len(warnings_list)} warning(s)"))
    print(" ")
    print("Please read the SQL Standards for AzerothCore:")
    print("https://www.azerothcore.org/wiki/sql-standards")
    if error_handler:
        print("\n" + labelled("error", "Please fix the codestyle issues above."))
        if dry_run:
            print(labelled("info", "Dry run: exiting with 0 anyway."))
        else:
            sys.exit(1)
    else:
        print("\n" + labelled("passed", "Everything looks good"))

# Codestyle patterns checking for multiple blank lines
def multiple_blank_lines_check(file: io, file_path: str) -> None:
    file.seek(0)  # Reset file pointer to the beginning
    check_failed = False
    consecutive_blank_lines = 0
    # Parse all the file
    for line_number, line in enumerate(file, start = 1):
        if line.strip() == '':
            consecutive_blank_lines += 1
            if consecutive_blank_lines > 1:
                print_error_with_spacing(
                    f"Multiple blank lines found in {file_path} at line {line_number - 1}", "blank_lines")
                check_failed = True
        else:
            consecutive_blank_lines = 0
    # Additional check for the end of the file
    if consecutive_blank_lines >= 1:
        print_error_with_spacing(f"Multiple blank lines found at the end of: {file_path}", "blank_lines")
        check_failed = True
    # Handle the script error and update the result output
    if check_failed:
        fail_check("Multiple blank lines check")

# Codestyle patterns checking for whitespace at the end of the lines
def trailing_whitespace_check(file: io, file_path: str) -> None:
    file.seek(0)  # Reset file pointer to the beginning
    check_failed = False
    # Parse all the file
    for line_number, line in enumerate(file, start = 1):
        content = line.rstrip('\n')
        if content != content.rstrip():
            print_error_with_spacing(f"Trailing whitespace found: {file_path} at line {line_number}", "whitespace")
            check_failed = True
    if check_failed:
        fail_check("Trailing whitespace check")

# Codestyle patterns checking for a newline at the end of the file
def newline_check(file: io, file_path: str) -> None:
    file.seek(0)  # Reset file pointer to the beginning
    lines = file.readlines()

    if lines and not lines[-1].endswith('\n'):
        print_error_with_spacing(
            f"The last line is not a newline (in case of false-positives, check your LF or CRLF). "
            f"Please add a newline: {file_path}", "newline")
        fail_check("Newline check")

# Codestyle patterns checking for various codestyle issues
def sql_check(file: io, file_path: str) -> None:
    file.seek(0)  # Reset file pointer to the beginning
    check_failed = False

    # Parse all the file
    for line_number, line in enumerate(file, start = 1):
        if [match for match in ['broadcast_text'] if match in line]:
            print_error_with_spacing(
                f"DON'T EDIT broadcast_text TABLE UNLESS YOU KNOW WHAT YOU ARE DOING!\nThis error "
                f"can safely be ignored if the changes are approved to be sniffed: {file_path} at "
                f"line {line_number}", "sql_codestyle")
            check_failed = True
        if "EntryOrGuid" in line:
            print_error_with_spacing(
                f"Please use entryorguid syntax instead of EntryOrGuid in {file_path} at line "
                f"{line_number}\nWe recommend to use keira to have the right syntax in auto-query "
                f"generation", "sql_codestyle")
            check_failed = True
        if [match for match in [';;'] if match in line]:
            print_error_with_spacing(
                f"Double semicolon (;;) found in {file_path} at line {line_number}", "sql_codestyle")
            check_failed = True
        if re.match(r"\t", line):
            print_error_with_spacing(
                f"Tab found! Replace it to 4 spaces: {file_path} at line {line_number}", "sql_codestyle")
            check_failed = True

    # Handle the script error and update the result output
    if check_failed:
        fail_check("SQL codestyle check")

# The file as (raw lines, sanitized lines): a sanitized line holds only the SQL of that line,
# without comments and with every string literal reduced to '', so a keyword, a ";" or a
# type name inside a text value is never read as SQL. Both lists have the same length.
def read_sql_lines(file: io) -> tuple:
    file.seek(0)  # Reset file pointer to the beginning
    lines = file.readlines()
    sql_lines = []
    in_block_comment = False
    string_quote = ''
    for line in lines:
        text, in_block_comment, string_quote = sanitize_sql_line(line.strip(), in_block_comment, string_quote)
        sql_lines.append(text)
    return lines, sql_lines

# Split sanitized lines into statements at each ";". Returns a list of
# (first line, last line, head, text): head is the part of the statement written on its first
# line, text the whole statement joined with single spaces.
def split_statements(sql_lines: list) -> list:
    statements = []
    segments = []
    first_line = 0
    for line_number, text in enumerate(sql_lines, start = 1):
        remainder = text
        while remainder:
            segment, terminator, remainder = remainder.partition(';')
            segment = segment.strip()
            if segment:
                if not segments:
                    first_line = line_number
                segments.append(segment)
            if terminator and segments:
                statements.append((first_line, line_number, segments[0], ' '.join(segments)))
                segments = []
            remainder = remainder.strip()
    # A statement left without its ";" is reported by semicolon_check, but still judged
    if segments:
        statements.append((first_line, len(sql_lines), segments[0], ' '.join(segments)))
    return statements

EXACT_DELETE = re.compile(r"DELETE FROM `([^`]+)`", re.IGNORECASE)
EXACT_INSERT = re.compile(r"INSERT (?:IGNORE )?INTO `([^`]+)`", re.IGNORECASE)

# A statement that changes data, and the JOIN keyword in it (not a column called `join`)
DATA_STATEMENT = re.compile(r"(?:DELETE|UPDATE|INSERT|REPLACE)\b", re.IGNORECASE)
JOIN_KEYWORD = re.compile(r"(?<!`)\b(?:STRAIGHT_)?JOIN\b(?!`)", re.IGNORECASE)

def insert_delete_safety_check(file: io, file_path: str) -> None:
    check_failed = False
    lines, sql_lines = read_sql_lines(file)

    # Tables made safe to INSERT into by the block of DELETEs right above. The block may hold
    # DELETEs for dependent tables too, and it stays open through the INSERTs that follow it:
    # a batch split over several INSERTs shares one DELETE. Setting a variable leaves the block
    # as it is, any other statement closes it.
    # deleted_tables holds every table that had a DELETE so far, to tell "no DELETE at all"
    # from "DELETE in the wrong place".
    block_tables = set()
    previous_was_delete = False
    deleted_tables = set()

    def report_protected_table(table: str, line_number: int) -> None:
        nonlocal check_failed
        print_error_with_spacing(
            f"Entries from {table} should not be deleted! {file_path} at line {line_number}{NOTIFY_MAINTAINER}",
            "insert_delete")
        check_failed = True

    join_lines = []  # statements that change data through a JOIN

    for first_line, last_line, head, statement in split_statements(sql_lines):
        # SET @variable changes no data, so it may sit anywhere in the block
        if re.match(r"SET\s+@", head, re.IGNORECASE):
            continue
        if DATA_STATEMENT.match(head) and JOIN_KEYWORD.search(statement):
            join_lines.append(first_line)
        is_delete = re.match(r"DELETE\b", head, re.IGNORECASE) is not None
        is_insert = re.match(r"INSERT\b", head, re.IGNORECASE) is not None

        truncated = re.match(r"TRUNCATE\s+(?:TABLE\s+)?(?:`?\w+`?\s*\.\s*)?`?(\w+)`?", statement, re.IGNORECASE)
        if truncated and truncated.group(1) in NOT_DELETE_TABLES:
            report_protected_table(truncated.group(1), first_line)

        if re.match(r"REPLACE\b", head, re.IGNORECASE):
            print_error_with_spacing(
                f"REPLACE INTO statement found in {file_path} at line {first_line}\nUse DELETE + "
                f"INSERT or UPDATE instead.", "insert_delete")
            check_failed = True

        elif is_delete:
            if not previous_was_delete:
                block_tables = set()  # a DELETE after anything else starts a new block
            match = EXACT_DELETE.match(head)
            delete_table = None
            if match:
                delete_table = match.group(1)
                # DELETE FROM `database`.`table`: the table is the second name
                qualified = re.match(r"DELETE FROM `[^`]+`\s*\.\s*`?(\w+)`?", statement, re.IGNORECASE)
                if qualified:
                    delete_table = qualified.group(1)
                # DELETE FROM `alias` USING `table` `alias`: the name after FROM is not the table
                if delete_table in NOT_DELETE_TABLES or delete_targets(statement, NOT_DELETE_TABLES):
                    delete_table = (delete_targets(statement, NOT_DELETE_TABLES) or [delete_table])[0]
                    report_protected_table(delete_table, first_line)
            elif re.match(r"DELETE\s+FROM\b", statement, re.IGNORECASE):
                # The plain form, written with other spacing, over two lines or without backticks
                print_error_with_spacing(
                    f"Invalid DELETE syntax, expected DELETE FROM `table` on one line, with "
                    f"exactly one space between DELETE and FROM and the table in backticks. "
                    f"{file_path} at line {first_line}{NOTIFY_MAINTAINER}", "insert_delete")
                check_failed = True
                # Still remember the table, so the INSERT below is not reported a second time
                loose = re.match(r"DELETE\s+FROM\s+`?(\w+)`?", statement, re.IGNORECASE)
                delete_table = loose.group(1) if loose else None
            # Anything else is another form of DELETE (multi-table, with modifiers): valid SQL
            # that names its targets before FROM. The tables it removes rows from are open for
            # an INSERT like those of a plain DELETE, a table it only joins is not.
            else:
                for protected_table in delete_targets(statement, NOT_DELETE_TABLES):
                    report_protected_table(protected_table, first_line)
                for table in deleted_from(statement):
                    block_tables.add(table)
                    deleted_tables.add(table)
            if delete_table:
                # DELETE FROM `x` USING `t` AS `x` removes rows from `t`: `x` is only its name here
                for table in (deleted_from(statement) if match else []) or [delete_table]:
                    block_tables.add(table)
                    deleted_tables.add(table)

        elif is_insert:
            match = EXACT_INSERT.match(head)
            if not match:
                print_error_with_spacing(
                    f"Invalid INSERT syntax, expected INSERT INTO `table` on one line, with "
                    f"exactly one space between INSERT and INTO and the table in backticks. "
                    f"{file_path} at line {first_line}{NOTIFY_MAINTAINER}", "insert_delete")
                check_failed = True
                loose = re.match(r"INSERT\s+(?:IGNORE\s+)?INTO\s+`?(\w+)`?", statement, re.IGNORECASE)
                table = loose.group(1) if loose else None
            else:
                table = match.group(1)
                # INSERT INTO `database`.`table`: the table is the second name, as for DELETE
                qualified = re.match(
                    r"INSERT (?:IGNORE )?INTO `[^`]+`\s*\.\s*`?(\w+)`?", statement, re.IGNORECASE)
                if qualified:
                    table = qualified.group(1)
                # Without its column list an INSERT breaks, or shifts its values, once the table changes
                if not re.match(r"INSERT (?:IGNORE )?INTO `[^`]+`(?:\s*\.\s*`?\w+`?)?\s*\(", statement, re.IGNORECASE):
                    print_error_with_spacing(
                        f"INSERT without a column list, name every column it fills: "
                        f"INSERT INTO `{table}` (`a`, `b`) VALUES ... {file_path} at line {first_line}",
                        "insert_delete")
                    check_failed = True
            if table and table not in block_tables:
                if table in deleted_tables:
                    print_error_with_spacing(
                        f"The DELETE for `{table}` must be in the block of DELETEs directly above its "
                        f"INSERT. {file_path} at line {first_line}", "insert_delete")
                else:
                    print_error_with_spacing(
                        f"No DELETE keyword found before the INSERT in {file_path} at line "
                        f"{first_line}{NOTIFY_MAINTAINER}", "insert_delete")
                check_failed = True

        else:
            block_tables = set()  # any other statement closes the block

        previous_was_delete = is_delete

    if spawn_filter_check(file, file_path):
        check_failed = True

    # A JOIN is to be avoided, not forbidden: it only warns
    if join_lines:
        warn_check(
            "INSERT, UPDATE & DELETE safety usage check",
            f"JOIN used to change data. Prefer a plain DELETE and INSERT with the values written out. A JOIN is "
            f"fine where they can't be: rows whose values differ per server, a large table, a table that is "
            f"split. Say why in a comment. {file_path} at {format_lines(join_lines)}")

    # Handle the script error and update the result output
    if check_failed:
        fail_check("INSERT, UPDATE & DELETE safety usage check")

# Reduce a line to the SQL it holds: block comments, inline comments and quoted literals are
# dropped, with a string literal replaced by '' so a ";" inside one is not a terminator.
# Returns the text plus the states carried to the next line: whether a block comment is still
# open, and the quote of a string literal that continues past the end of this line (help text
# written over several lines), which would otherwise read as SQL.
def sanitize_sql_line(text: str, in_block_comment: bool, string_quote: str, literals: list = None) -> tuple:
    kept = []
    index = 0
    continued = bool(string_quote)  # the line starts inside a string opened on a line above
    while index < len(text):
        if in_block_comment:
            closing = text.find('*/', index)
            if closing == -1:
                return ''.join(kept).strip(), True, ''
            in_block_comment = False
            index = closing + 2
            continue
        if string_quote:
            closing = index
            while closing < len(text):
                if text[closing] == '\\':
                    closing += 2
                    continue
                if text[closing] == string_quote:
                    # A doubled quote is a quote inside the string, not its end
                    if text.startswith(string_quote, closing + 1):
                        closing += 2
                        continue
                    break
                closing += 1
            if literals is not None:
                # One entry per string: the part on this line is added to what the lines above held
                if continued and literals:
                    literals[-1] += "\n" + text[index:closing]
                else:
                    literals.append(text[index:closing])
            continued = False
            if closing >= len(text):
                return ''.join(kept).strip(), False, string_quote
            index = closing + 1
            string_quote = ''
            continue
        if text.startswith('/*', index):
            in_block_comment = True
            index += 2
            continue
        # MySQL takes both -- and # as a comment up to the end of the line
        if text.startswith('--', index) or text[index] == '#':
            break
        if text[index] in "'\"":
            string_quote = text[index]
            index += 1
            kept.append("''")
            continue
        kept.append(text[index])
        index += 1
    return ''.join(kept).strip(), in_block_comment, ''

# Count how many parentheses are still open on a line, ignoring any that appear
# inside string literals. A positive result means a value tuple continues on the
# following line(s).
def open_paren_balance(text: str) -> int:
    without_strings = re.sub(r"'(?:\\.|[^'])*'", "", text)
    without_strings = re.sub(r'"(?:\\.|[^"])*"', "", without_strings)
    return without_strings.count('(') - without_strings.count(')')

SPAWN_STATEMENT_START = re.compile(r"\b(?:DELETE|UPDATE)\b", re.IGNORECASE)
# Statements that must end with a semicolon. A line beginning with one of these while
# another statement is still open means the previous one was left unterminated.
STATEMENT_START_KEYWORDS = ("SELECT", "INSERT", "UPDATE", "DELETE", "REPLACE")
STATEMENT_START_PATTERN = re.compile(r"^(SELECT|INSERT|UPDATE|DELETE|REPLACE)\b", re.IGNORECASE)
SPAWN_TABLE = r"(?:`(creature|gameobject)`|\b(creature|gameobject)\b)"
# The target list, captured whole rather than matched table-first, so a spawn table named second
# in a join or a comma list is seen too. Anchored and requiring FROM/SET, which keeps the
# `ON DELETE CASCADE` and `ON UPDATE CURRENT_TIMESTAMP` of a DDL statement out.
SPAWN_DELETE_TARGETS = re.compile(
    r"^\s*DELETE\s+(?:(?:LOW_PRIORITY|QUICK|IGNORE)\s+)*(.*?)\bFROM\s+(.*?)(?:\bWHERE\b|$)",
    re.IGNORECASE | re.DOTALL)
SPAWN_UPDATE_TARGETS = re.compile(
    r"^\s*UPDATE\s+(?:(?:LOW_PRIORITY|IGNORE)\s+)*(.*?)\bSET\b", re.IGNORECASE | re.DOTALL)
# One table, optionally aliased. Anything else is a join, a comma list or a schema qualifier.
PLAIN_SPAWN_TARGET = re.compile(rf"^\s*{SPAWN_TABLE}(?:\s+(?:AS\s+)?`?\w+`?)?\s*$", re.IGNORECASE)
# Only these bound a statement to known rows: `guid` > 0 or `id` != 5 match without limiting.
SPAWN_FILTER_OPERATORS = r"(?:=|\bIN\b|\bBETWEEN\b)"

# The column token has to be bounded on both sides, otherwise `guid` would satisfy the `id`
# requirement and `id1`/`id2`/`id3` (the pre-rename creature columns) would pass as `id`.
def has_column_filter(statement: str, column: str) -> bool:
    pattern = rf"(?:`{column}`|(?<![\w@`]){column}(?![\w`]))\s*{SPAWN_FILTER_OPERATORS}"
    return re.search(pattern, statement, re.IGNORECASE) is not None

SPAWN_TABLE_MENTION = re.compile(SPAWN_TABLE, re.IGNORECASE)
SUBQUERY_START = re.compile(r"\(\s*(?:SELECT|WITH)\b", re.IGNORECASE)

# A subquery bounds its own rows, not the ones the statement touches, so its predicates must not be
# read as filters. Parentheses that merely group a predicate are kept, those are part of the filter.
def strip_subqueries(text: str) -> str:
    while True:
        match = SUBQUERY_START.search(text)
        if not match:
            return text
        depth = 0
        for index in range(match.start(), len(text)):
            if text[index] == '(':
                depth += 1
            elif text[index] == ')':
                depth -= 1
                if depth == 0:
                    text = text[:match.start()] + " " + text[index + 1:]
                    break
        else:
            return text  # unbalanced, so leave it whole rather than judge half a statement

# Only the WHERE clause decides which rows are hit, so the `SET id` = ... of an UPDATE must not
# count as a filter. Returns "" when there is no WHERE at all, which then reads as unfiltered.
def where_clause(statement: str) -> str:
    # A backticked `where` column would otherwise split the statement mid-SET
    parts = re.split(r"(?<!`)\bWHERE\b(?!`)", strip_subqueries(statement), maxsplit = 1, flags = re.IGNORECASE)
    return parts[1] if len(parts) > 1 else ""

# Walk the line left to right dropping quoted literals and both comment styles, so a "--", a "/*"
# or a ";" inside a string is not taken for a comment or a statement terminator. Returns the
# sanitised text plus whether a block comment is left open for the following lines.
def strip_sql_noise(text: str, in_block_comment: bool) -> tuple:
    sanitized = []
    index = 0
    while index < len(text):
        if in_block_comment:
            closing = text.find('*/', index)
            if closing == -1:
                break
            in_block_comment = False
            index = closing + 2
            sanitized.append(' ')
            continue
        if text.startswith('/*', index):
            in_block_comment = True
            index += 2
            continue
        if text.startswith('--', index) or text[index] == '#':
            break
        if text[index] in "'\"":
            quote = text[index]
            index += 1
            while index < len(text):
                if text[index] == '\\':
                    index += 2
                    continue
                if text[index] == quote:
                    index += 1
                    break
                index += 1
            sanitized.append("''")
            continue
        sanitized.append(text[index])
        index += 1
    return ''.join(sanitized).strip(), in_block_comment

# Spawns in `creature` and `gameobject` must be matched by both `id` and `guid`: a guid-only
# statement hits whatever spawn owns that guid today, an id-only one hits every spawn of that entry
# in the world. Returns whether a violation was found; the caller owns the result state.
def spawn_filter_check(file: io, file_path: str) -> bool:
    file.seek(0)  # Reset file pointer to the beginning
    check_failed = False
    in_block_comment = False
    statement = ""
    statement_line = 0

    def report(clause: str, line_number: int, statement_name: str) -> bool:
        # A disjunction needs real boolean parsing to judge, so it is refused rather than guessed at
        if re.search(r"\bOR\b", clause, re.IGNORECASE):
            print_error_with_spacing(
                f"{statement_name} must not use OR. Use IN, or split it into one statement per spawn. "
                f"{file_path} at line {line_number}{NOTIFY_MAINTAINER}",
                "insert_delete")
            return True
        missing = [column for column in ("id", "guid") if not has_column_filter(clause, column)]
        if not missing:
            return False
        columns = " and ".join(f"`{column}`" for column in missing)
        print_error_with_spacing(
            f"{statement_name} must filter on both `id` and `guid` (missing: {columns}). "
            f"{file_path} at line {line_number}{NOTIFY_MAINTAINER}",
            "insert_delete")
        return True

    # Which rows a join or a comma list touches cannot be judged without resolving aliases, and a
    # schema qualifier is wrong anyway since the database name is configurable, so the form is
    # refused rather than guessed at.
    def report_indirect_target(targets: str, line_number: int, table: str) -> bool:
        print_error_with_spacing(
            f"A statement touching `{table}` must name it as its only target. Joins, comma-separated targets "
            f"and schema qualifiers are not supported. {file_path} at line {line_number}{NOTIFY_MAINTAINER}",
            "insert_delete")
        return True

    # Judged once the whole statement is accumulated, since DELETE, FROM and the table name can
    # each sit on their own line
    def report_when_spawn_statement(text: str, line_number: int) -> bool:
        statement = strip_subqueries(text)
        for pattern, keyword in ((SPAWN_DELETE_TARGETS, "DELETE FROM"), (SPAWN_UPDATE_TARGETS, "UPDATE")):
            match = pattern.match(statement)
            if not match:
                continue
            # A multi-table DELETE names its targets before FROM, so both halves have to be plain
            targets = " ".join(group for group in match.groups() if group).strip()
            table = SPAWN_TABLE_MENTION.search(targets)
            if not table:
                return False
            name = table.group(1) or table.group(2)
            if not PLAIN_SPAWN_TARGET.match(targets):
                return report_indirect_target(targets, line_number, name)
            return report(where_clause(statement), line_number, f"{keyword} `{name}`")
        return False

    for line_number, line in enumerate(file, start = 1):
        text, in_block_comment = strip_sql_noise(line.strip(), in_block_comment)
        if not text:
            continue

        remainder = text
        while remainder:
            if statement:
                segment, terminator, rest = remainder.partition(';')
                statement += " " + segment
            else:
                match = SPAWN_STATEMENT_START.search(remainder)
                if not match:
                    break
                statement_line = line_number
                segment, terminator, rest = remainder[match.start():].partition(';')
                statement = segment
            if not terminator:
                break
            if report_when_spawn_statement(statement, statement_line):
                check_failed = True
            statement = ""
            remainder = rest.strip()

    # An unterminated statement is reported by semicolon_check, but still judge it here
    if statement and report_when_spawn_statement(statement, statement_line):
        check_failed = True

    return check_failed

def semicolon_check(file: io, file_path: str) -> None:
    file.seek(0)  # Reset file pointer to the start
    check_failed = False

    query_open = False
    in_block_comment = False
    inside_values_block = False
    # Set while a string literal stays open past the end of a line
    string_quote = ''

    lines = file.readlines()
    total_lines = len(lines)

    # Leading keyword of the statement being read, when its first line identifies it,
    # and the last line that held SQL (comments and blank lines excluded).
    statement_keyword = None
    last_statement_line = 0
    last_statement_text = ''

    def get_next_non_blank_line(start):
        """ Get the next non-blank, non-comment line starting from `start` """
        for idx in range(start, total_lines):
            next_line = lines[idx].strip()
            if next_line and not next_line.startswith(('--', '#', '/*')):
                return next_line
        return None

    def report_missing_semicolon(line_number: int) -> None:
        nonlocal check_failed
        print_error_with_spacing(f"Missing semicolon in {file_path} at line {line_number}", "semicolon")
        check_failed = True

    for line_number, line in enumerate(lines, start=1):
        stripped_line = line.strip()

        # Reduce the line to SQL: comments gone, string literals replaced by ''
        stripped_line, in_block_comment, string_quote = sanitize_sql_line(
            stripped_line, in_block_comment, string_quote)

        # Skip single-line comments
        if stripped_line.startswith(('--', '#')):
            continue

        # Skip empty lines (unless inside values block)
        if not stripped_line and not inside_values_block:
            continue

        # Keep the line of the statement the reader is already inside, for messages
        previous_sql_line = last_statement_line
        previous_sql_text = last_statement_text
        last_statement_line = line_number
        last_statement_text = stripped_line.upper()

        # A `SET` statement ends with a semicolon. Inside an already open statement this
        # line is the SET clause of an UPDATE, which the statement's own terminator covers.
        if not query_open and stripped_line.upper().startswith("SET") and not stripped_line.endswith(";"):
            report_missing_semicolon(line_number)

        # Detect query start
        start_match = STATEMENT_START_PATTERN.match(stripped_line)
        if not query_open:
            if any(keyword in stripped_line.upper() for keyword in STATEMENT_START_KEYWORDS):
                query_open = True
                statement_keyword = start_match.group(1).upper() if start_match else None
        elif start_match:
            # A statement starting while another is still open means the previous one
            # was never terminated: MySQL reads "DELETE ...\nUPDATE ...;" as a single
            # statement and rejects it, which is how a broken update reaches the DB.
            keyword = start_match.group(1).upper()
            # A SELECT that carries on the open statement rather than starting a new one:
            # INSERT ... SELECT, REPLACE ... SELECT, and a UNION branch
            continues_statement = keyword == "SELECT" and (
                statement_keyword in ("INSERT", "REPLACE")
                or previous_sql_text.endswith(("UNION", "UNION ALL")))
            if not continues_statement:
                report_missing_semicolon(previous_sql_line)
                statement_keyword = keyword

        # Detect start of a VALUES block
        upper_line = stripped_line.upper()
        if any(kw in upper_line for kw in ["INSERT", "REPLACE"]) and "VALUES" in upper_line:
            query_open = True  # Ensure query is marked open too
            # Look at whatever follows the VALUES keyword on this same line
            tail = stripped_line[upper_line.rfind("VALUES") + len("VALUES"):].strip()
            if not tail or tail.endswith(','):
                # Multi-line VALUES block: value rows follow on subsequent lines
                inside_values_block = True
            elif open_paren_balance(stripped_line) > 0:
                # A value tuple is still open (row split across lines, or the line
                # ends with '('); leave the statement open so the terminator is
                # validated once the tuple closes on a following line.
                pass
            elif tail.endswith(';'):
                # Complete single-line insert
                query_open = False
                statement_keyword = None
            else:
                # Inline insert whose value tuple(s) are complete on this same line
                # but the statement is not terminated with a semicolon
                report_missing_semicolon(line_number)
                query_open = False
                statement_keyword = None

        if inside_values_block:
            if not stripped_line:
                continue  # Allow blank lines inside VALUES block

            if stripped_line.startswith('('):
                # Get next non-blank line to detect if we're at the last row
                next_line = get_next_non_blank_line(line_number)

                if next_line and next_line.startswith('('):
                    # Expect comma if another row follows
                    if not stripped_line.endswith(','):
                        print_error_with_spacing(f"Missing comma in {file_path} at line {line_number}", "semicolon")
                        check_failed = True
                else:
                    # Expect semicolon if this is the final row
                    if not stripped_line.endswith(';'):
                        report_missing_semicolon(line_number)
                        inside_values_block = False
                        query_open = False
                        statement_keyword = None
                    else:
                        inside_values_block = False  # Close block if semicolon was found
                        query_open = False  # The last row terminated the statement too
                        statement_keyword = None

        elif query_open and not inside_values_block:
            # Normal query handling (outside multi-row VALUES block)
            if stripped_line.endswith(';'):
                query_open = False
                statement_keyword = None

    # A statement still open once the file ends was never terminated, whether its
    # last line is the file's last line or is followed by blank lines or comments
    if query_open or inside_values_block:
        report_missing_semicolon(last_statement_line)

    if check_failed:
        fail_check("Missing semicolon check")

def backtick_check(file: io, file_path: str) -> None:
    file.seek(0)
    check_failed = False

    # Find SQL clauses
    pattern = re.compile(
        r'\b(SELECT|FROM|JOIN|WHERE|GROUP BY|ORDER BY|DELETE FROM|UPDATE|INSERT INTO|SET|REPLACE|REPLACE INTO)\s+'
        r'(.*?)(?=;$|(?=\b(?:WHERE|SET|VALUES)\b)|$)',
        re.IGNORECASE | re.DOTALL
    )

    # Make sure to ignore values enclosed in single- and doublequotes, with the X of a hex text X'4D79'
    quote_pattern = re.compile(r"(?:\b[xX])?'(?:\\'|[^'])*'|\"(?:\\\"|[^\"])*\"")

    lines = file.readlines()
    for line_number, line in enumerate(lines, start=1):
        # Ignore comments
        if line.strip().startswith(('--', '#')):
            continue

        # Sanitize single- and doublequotes to prevent false positives
        sanitized_line = quote_pattern.sub('', line)
        # Strip inline comments (safe to do after removing quoted strings)
        sanitized_line = re.sub(r'(?:--|#).*$', '', sanitized_line)
        next_line = lines[line_number] if line_number < len(lines) else ""

        for clause in pattern.finditer(sanitized_line):
            content = clause.group(2)
            # Find all words and exclude @variables
            words = re.finditer(r'\b(?<!@)([a-zA-Z_][a-zA-Z0-9_]*)\b', content)

            for found in words:
                word = found.group(1)
                # Skip MySQL keywords
                if word.upper() in {"SELECT", "FROM", "JOIN", "WHERE", "GROUP", "BY", "ORDER",
                                    "DELETE", "UPDATE", "INSERT", "INTO", "SET", "VALUES", "AND",
                                    "IN", "OR", "REPLACE", "NOT", "BETWEEN",
                                    "DISTINCT", "HAVING", "LIMIT", "OFFSET", "AS", "ON", "INNER", "USING", "RETURNING",
                                    "LEFT", "RIGHT", "FULL", "OUTER", "CROSS", "NATURAL", "STRAIGHT_JOIN",
                                    "EXISTS", "LIKE", "IS", "NULL", "UNION", "ALL", "ASC", "DESC",
                                    "CASE", "WHEN", "THEN", "ELSE", "END", "CREATE", "TABLE",
                                    "ALTER", "DROP", "DATABASE", "INDEX", "VIEW", "TRIGGER",
                                    "PROCEDURE", "FUNCTION", "PRIMARY", "KEY", "FOREIGN", "REFERENCES",
                                    "CONCAT", "SUBSTRING", "LOCATE",
                                    "CONSTRAINT", "DEFAULT", "AUTO_INCREMENT", "UNIQUE", "CHECK",
                                    "SHOW", "DESCRIBE", "EXPLAIN", "USE", "GRANT", "REVOKE",
                                    "BEGIN", "COMMIT", "ROLLBACK", "SAVEPOINT", "LOCK", "UNLOCK",
                                    "WITH", "RECURSIVE", "COLUMN", "ENGINE", "CHARSET", "COLLATE",
                                    "IF", "ELSEIF", "LOOP", "WHILE", "DO", "HANDLER", "LEAVE",
                                    "ITERATE", "DECLARE", "CURSOR", "FETCH", "OPEN", "CLOSE"}:
                    continue
                # Called as a function these get a warning of their own: the name with its "(" behind
                # it, on this line or as the first thing on the next. A column of that name, and a
                # table (INSERT INTO compress (...)), is still a name left without backticks.
                if word.upper() in UNREADABLE_FUNCTION_NAMES:
                    behind = sanitized_line[clause.start(2) + found.end():]
                    called = behind.lstrip().startswith("(") or (
                        not behind.strip() and next_line.lstrip().startswith("("))
                    if called and not NAMES_A_TABLE.search(sanitized_line[:clause.start(2) + found.start()]):
                        continue

                # Make sure the word is enclosed in backticks
                if not re.search(rf'`{re.escape(word)}`', content):
                    print_error_with_spacing(
                        f"Missing backticks around ({word}). {file_path} at line {line_number}", "backtick")
                    check_failed = True

    if check_failed:
        fail_check("Backtick check")

def directory_check(file: io, file_path: str) -> None:
    known_paths.add(file_path)
    check_failed = False

    directory = protected_directory(file_path)
    if directory:
        print_error_with_spacing(
            f"{file_path} is changed/added in the {directory} directory.\nIf this is intended, please notify "
            f"a maintainer.", "directory")
        check_failed = True

    if check_failed:
        fail_check("Directory check")

BACKTICKED_NAME = re.compile(r"`[^`]*`")
TABLE_DEFINITION = re.compile(
    r"(?:CREATE\s+(?:TEMPORARY\s+)?|ALTER\s+)TABLE\s+(?:IF\s+NOT\s+EXISTS\s+)?`?(\w+)`?", re.IGNORECASE)

# Tables holding a character name, the one place where the collation differs: utf8mb4_bin keeps
# the name accent-sensitive
NAME_COLLATION_TABLES = {"characters", "profanity_name", "reserved_name"}

# The lines of every CREATE TABLE and ALTER TABLE statement as (line number, sanitized text,
# table name). Table options and column types are only judged there, so a COLLATE in a query or
# a type name in a value is left alone.
def table_definition_lines(sql_lines: list) -> list:
    definition_lines = []
    for first_line, last_line, head, statement in split_statements(sql_lines):
        match = TABLE_DEFINITION.match(statement)
        if not match:
            continue
        for line_number in range(first_line, last_line + 1):
            if sql_lines[line_number - 1]:
                definition_lines.append((line_number, sql_lines[line_number - 1], match.group(1).lower()))
    return definition_lines

# The pieces of a line of a table definition, each with the column it defines or None: one
# piece for a line of its own, several when a whole CREATE or ALTER TABLE stands on one line.
#   CREATE TABLE `t` (`name` varchar(12) COLLATE utf8mb4_bin) ENGINE=InnoDB COLLATE=utf8mb4_unicode_ci
# gives the column `name` and, without a column, the options of the table.
def definition_clauses(text: str) -> list:
    prefix = re.match(
        r"(?:CREATE\s+(?:TEMPORARY\s+)?TABLE\s+(?:IF\s+NOT\s+EXISTS\s+)?`?\w+`?\s*\(?|ALTER\s+TABLE\s+`?\w+`?)\s*",
        text, re.IGNORECASE)
    rest = text[prefix.end():] if prefix else text
    pieces = []
    for clause in split_top_level(rest):
        # A ")" that closes the column list of a CREATE TABLE: the table options follow it
        depth = 0
        for index, character in enumerate(clause):
            depth += (character == '(') - (character == ')')
            if depth < 0:
                pieces += [clause[:index], clause[index + 1:]]
                break
        else:
            pieces.append(clause)
    clauses = []
    for piece in pieces:
        column = re.match(
            r"\s*(?:(?:ADD|MODIFY|CHANGE)\s+(?:COLUMN\s+)?(?:`\w+`\s+(?=`))?)?`(\w+)`", piece, re.IGNORECASE)
        clauses.append((column.group(1).lower() if column else None, piece))
    return clauses

# Engine, row format, charset and collation of a table definition
def non_innodb_engine_check(file: io, file_path: str) -> None:
    check_failed = False
    lines, sql_lines = read_sql_lines(file)

    engine_pattern = re.compile(r'\bENGINE\s*=\s*([a-zA-Z0-9_]+)', re.IGNORECASE)
    row_format_pattern = re.compile(r'\bROW_FORMAT\s*=\s*([a-zA-Z0-9_]+)', re.IGNORECASE)
    charset_pattern = re.compile(r'\b(?:CHARSET|CHARACTER\s+SET)\s*=?\s*([a-zA-Z0-9_]+)', re.IGNORECASE)
    collate_pattern = re.compile(r'\bCOLLATE\s*=?\s*([a-zA-Z0-9_]+)', re.IGNORECASE)

    for line_number, text, table_name in table_definition_lines(sql_lines):
        # Names are dropped so a column called `engine` or `collate` is not read as an option
        options = BACKTICKED_NAME.sub("``", text)

        match = engine_pattern.search(options)
        if match:
            mark_applicable("Table engine check")
            engine = match.group(1).lower()
            if engine != "innodb":
                print_error_with_spacing(
                    f"Non-InnoDB engine found: '{engine}' in {file_path} at line {line_number}", "engine")
                check_failed = True

        match = row_format_pattern.search(options)
        if match:
            mark_applicable("Table engine check")
            row_format = match.group(1).lower()
            if row_format != "default":
                print_error_with_spacing(
                    f"Non-DEFAULT ROW_FORMAT found: '{row_format}' in {file_path} at line {line_number}", "engine")
                check_failed = True

        match = charset_pattern.search(options)
        if match:
            mark_applicable("Table engine check")
            charset = match.group(1).lower()
            if charset != "utf8mb4":
                print_error_with_spacing(
                    f"Non-utf8mb4 CHARSET found: '{charset}' in {file_path} at line {line_number}", "engine")
                check_failed = True

        for column_name, clause in definition_clauses(text):
            match = collate_pattern.search(BACKTICKED_NAME.sub("``", clause))
            if not match:
                continue
            mark_applicable("Table engine check")
            collate = match.group(1).lower()
            if table_name in NAME_COLLATION_TABLES and column_name == "name":
                if collate != "utf8mb4_bin":
                    print_error_with_spacing(
                        f"A character name column has to use COLLATE utf8mb4_bin, the one exception to "
                        f"utf8mb4_unicode_ci, so the name stays accent-sensitive. Found '{collate}' for "
                        f"column '{column_name}' in table '{table_name}' in {file_path} at line "
                        f"{line_number}", "engine")
                    check_failed = True
            elif collate != "utf8mb4_unicode_ci":
                where = f" for column '{column_name}'" if column_name else ""
                print_error_with_spacing(
                    f"Non-utf8mb4_unicode_ci COLLATE found: '{collate}'{where} in {file_path} at line "
                    f"{line_number}", "engine")
                check_failed = True

    if check_failed:
        fail_check("Table engine check")

# Column types of a table definition: no integer display width, no BOOL, no MEDIUMINT.
# UNSIGNED on a FLOAT, DOUBLE or DECIMAL only warns.
def column_type_check(file: io, file_path: str) -> None:
    check_failed = False
    lines, sql_lines = read_sql_lines(file)

    int_width_pattern = re.compile(r'\b(tinyint|smallint|mediumint|bigint|integer|int)\s*\(\s*\d+\s*\)', re.IGNORECASE)

    for line_number, text, table_name in table_definition_lines(sql_lines):
        mark_applicable("Column type check")
        # Column names are dropped so a column called `bool` or `int` is not read as a type
        text = BACKTICKED_NAME.sub("``", text)

        match = int_width_pattern.search(text)
        if match:
            print_error_with_spacing(
                f"Do not specify a display width for {match.group(1).upper()} columns, it is "
                f"deprecated. Found in {file_path} at line {line_number}", "column_type")
            check_failed = True
        if re.search(r'\b(bool|boolean)\b', text, re.IGNORECASE):
            print_error_with_spacing(
                f"BOOL type is not allowed (use TINYINT instead). Found in {file_path} at line "
                f"{line_number}", "column_type")
            check_failed = True
        if re.search(r'\bmediumint\b', text, re.IGNORECASE):
            print_error_with_spacing(
                f"MEDIUMINT type is not allowed (use INT instead). Found in {file_path} at line "
                f"{line_number}", "column_type")
            check_failed = True
        if re.search(r'\b(float|double|decimal)\b[^,]*\bunsigned\b', text, re.IGNORECASE):
            warn_check(
                "Column type check",
                f"UNSIGNED is deprecated for FLOAT, DOUBLE and DECIMAL. Use a CHECK (column >= 0) constraint if "
                f"needed. Found in {file_path} at line {line_number}")

    if check_failed:
        fail_check("Column type check")

# USE `database`, but not the index hint USE INDEX (...) / USE KEY (...) of a query
USE_STATEMENT = re.compile(r"USE\s+(?!(?:INDEX|KEY)\b)\S", re.IGNORECASE)

# The database name is configurable, so a file must not select one
def use_statement_check(file: io, file_path: str) -> None:
    check_failed = False
    lines, sql_lines = read_sql_lines(file)

    # At the start of a statement, and at the start of a line: a statement left without its
    # ";" would otherwise hide the USE that follows it
    found = [line_number for line_number, last_line, head, statement in split_statements(sql_lines)
             if USE_STATEMENT.match(statement)]
    found += [line_number for line_number, text in enumerate(sql_lines, start = 1) if USE_STATEMENT.match(text)]
    for line_number in sorted(set(found)):
        mark_applicable("USE statement check")
        print_error_with_spacing(
            f"USE statement found in {file_path} at line {line_number}\nDatabase names should "
            f"not be specified in SQL queries.", "use_statement")
        check_failed = True

    if check_failed:
        fail_check("USE statement check")

# Functions that hash, encode or encrypt a value, and a text written as hex (X'...', or 0x with
# more digits than a 64-bit number has). What such a statement matches or writes can't be read
# in a review, and a hash of the old value makes the update do nothing on a database that
# differs from the author's.
UNREADABLE_FUNCTION_NAMES = ("MD5", "SHA", "SHA1", "SHA2", "CRC32", "HEX", "UNHEX", "TO_BASE64", "FROM_BASE64",
                             "AES_ENCRYPT", "AES_DECRYPT", "COMPRESS", "UNCOMPRESS")
UNREADABLE_FUNCTIONS = re.compile(
    r"\b(" + "|".join(UNREADABLE_FUNCTION_NAMES) + r")\s*\(", re.IGNORECASE)
# What stands in front of a name that is a table or a key, not a function: INSERT INTO compress (...),
# CREATE TABLE IF NOT EXISTS compress (...), KEY hex (...)
NAMES_A_TABLE = re.compile(r"\b(?:INTO|TABLE|KEY|INDEX|REFERENCES)\s+(?:IF\s+NOT\s+EXISTS\s+)?$", re.IGNORECASE)
HEX_TEXT = re.compile(r"\b(?:X''|0x[0-9A-F]{17,}\b)", re.IGNORECASE)

# Never fails: a value a reviewer can't read is to be looked at, it is not wrong by itself
def unreadable_value_check(file: io, file_path: str) -> None:
    lines, sql_lines = read_sql_lines(file)
    found = []       # the functions, in order of appearance
    line_numbers = []
    for first_line, last_line, head, statement in split_statements(sql_lines):
        names = [found.group(1).upper() for found in UNREADABLE_FUNCTIONS.finditer(statement)
                 if not NAMES_A_TABLE.search(statement[:found.start()])]
        if HEX_TEXT.search(statement):
            names.append("a hex text")
        if names:
            line_numbers.append(first_line)
            found.extend(name for name in names if name not in found)
    if found:
        warn_check(
            "SQL codestyle check",
            f"Hashed or encoded value ({', '.join(found)}). A reviewer can't read what it matches or writes: write "
            f"the value itself, and pick the rows by their key. {file_path} at {format_lines(line_numbers)}")

# Syntax MariaDB accepts and MySQL rejects with a syntax error. AzerothCore only supports MySQL
# (8.0 and later), so a file written and tried on MariaDB must not carry any of it.
# Each entry: (what the statement starts with, what to look for in it, how to name it).
MARIADB_ONLY_SYNTAX = [
    (r"ALTER\b", r"\bALTER\s+(?:ONLINE\s+)?(?:IGNORE\s+)?TABLE\s+IF\s+EXISTS\b", "ALTER TABLE IF EXISTS"),
    (r"ALTER\b", r"\b(?:ADD|DROP|CHANGE|MODIFY|RENAME)\b[^,]*?\bIF\s+(?:NOT\s+)?EXISTS\b",
     "IF EXISTS / IF NOT EXISTS inside ALTER TABLE"),
    (r"CREATE\b", r"\bCREATE\s+(?:UNIQUE\s+|FULLTEXT\s+|SPATIAL\s+)?INDEX\s+IF\s+NOT\s+EXISTS\b",
     "CREATE INDEX IF NOT EXISTS"),
    (r"DROP\b", r"\bDROP\s+INDEX\s+IF\s+EXISTS\b", "DROP INDEX IF EXISTS"),
    (r"CREATE\b", r"\bCREATE\s+OR\s+REPLACE\s+(?:TEMPORARY\s+)?(?:TABLE|DATABASE|SCHEMA)\b",
     "CREATE OR REPLACE TABLE / DATABASE"),
    (r"(?:DELETE|INSERT|REPLACE)\b", r"\bRETURNING\b", "RETURNING"),
]

# The statement without anything written in parentheses
def outside_parentheses(text: str) -> str:
    previous = None
    while previous != text:
        previous = text
        text = re.sub(r"\([^()]*\)", " ", text)
    return text

def mysql_compatibility_check(file: io, file_path: str) -> None:
    check_failed = False
    lines, sql_lines = read_sql_lines(file)

    for first_line, last_line, head, statement in split_statements(sql_lines):
        # Names are dropped so a column called `returning` is not read as the keyword
        text = BACKTICKED_NAME.sub("``", statement)
        if re.match(r"(?:ALTER|CREATE|DROP)\b", text, re.IGNORECASE):
            mark_applicable("MySQL compatibility check")
        for start, pattern, name in MARIADB_ONLY_SYNTAX:
            # RETURNING inside a call, JSON_VALUE(... RETURNING type), is MySQL's own
            subject = outside_parentheses(text) if name == "RETURNING" else text
            if re.match(start, text, re.IGNORECASE) and re.search(pattern, subject, re.IGNORECASE):
                mark_applicable("MySQL compatibility check")
                print_error_with_spacing(
                    f"{name} is MariaDB syntax, MySQL rejects it. AzerothCore only supports MySQL: write it in "
                    f"a form MySQL 8.0 accepts. {file_path} at line {first_line}", "mysql_compatibility")
                check_failed = True

    if check_failed:
        fail_check("MySQL compatibility check")

UPDATE_STATEMENT = re.compile(r"UPDATE\s+`?(\w+)`?\s+SET\s+(.*?)(?:\s+WHERE\b(.*))?$", re.IGNORECASE | re.DOTALL)
# The column list is optional here so a statement written without one is still recognised
INSERT_STATEMENT = re.compile(
    r"INSERT\s+(?:IGNORE\s+)?INTO\s+`?(\w+)`?\s*(?:\(([^)]*)\))?\s*VALUES?\s*(.*)$", re.IGNORECASE | re.DOTALL)
SIMPLE_DELETE = re.compile(r"DELETE\s+FROM\s+`?(\w+)`?\s+WHERE\s+`?(\w+)`?\s*=\s*(-?\d+|@\w+)$", re.IGNORECASE)
# A value an UPDATE can assign that does not depend on the row: a number, a string, NULL, a variable
PLAIN_VALUE = re.compile(r"-?\d+(?:\.\d+)?|0x[0-9a-fA-F]+|''|NULL|TRUE|FALSE|@\w+", re.IGNORECASE)
SIMPLE_FILTER = re.compile(r"`?(\w+)`?\s*=\s*(-?\d+|@\w+)$")

# Split on the commas that are not nested in parentheses
def split_top_level(text: str) -> list:
    parts = []
    depth = 0
    current = []
    for char in text:
        if char == '(':
            depth += 1
        elif char == ')':
            depth -= 1
        if char == ',' and depth == 0:
            parts.append(''.join(current).strip())
            current = []
        else:
            current.append(char)
    if ''.join(current).strip():
        parts.append(''.join(current).strip())
    return parts

# The (column, value) pairs of the SET clause of an UPDATE
def set_assignments(set_clause: str) -> list:
    assignments = []
    for part in split_top_level(set_clause):
        match = re.match(r"`?(\w+)`?\s*:?=\s*(.*)$", part, re.DOTALL)
        if match:
            assignments.append((match.group(1), match.group(2).strip()))
    return assignments

# Case-insensitive lookup of a column in one of the table -> columns maps above
def listed_columns(table_columns: dict, table: str, columns: list) -> list:
    known = {column.lower() for column in table_columns.get(table.lower(), [])}
    return [column for column in columns if column.lower() in known]

# An UPDATE of a flag column must set or clear bits, not overwrite the field
def bitwise_mask_check(file: io, file_path: str) -> None:
    check_failed = False
    lines, sql_lines = read_sql_lines(file)
    # (table, column) -> (values, line numbers)
    whole_field_writes = {}  # for the columns that only warn
    spawn_flag_writes = {}
    hex_writes = {}

    def remember(writes: dict, table: str, column: str, values: list, line_number: int) -> None:
        seen, line_numbers = writes.setdefault((table, column), ([], []))
        seen.extend(value for value in values if value not in seen)
        if line_number not in line_numbers:
            line_numbers.append(line_number)

    for first_line, last_line, head, statement in split_statements(sql_lines):
        match = UPDATE_STATEMENT.match(statement)
        if not match:
            continue
        table = match.group(1)
        for column, value in set_assignments(match.group(2)):
            is_flag = bool(listed_columns(BITWISE_COLUMNS, table, [column]))
            is_mask = bool(listed_columns(BITWISE_WARNING_COLUMNS, table, [column]))
            is_spawn_flag = bool(listed_columns(SPAWN_FLAG_COLUMNS, table, [column]))
            if not is_flag and not is_mask and not is_spawn_flag:
                continue
            mark_applicable("Bitwise mask check")
            # 0x2000 is valid and counts like 8192. The decimal form is the one to prefer.
            hex_values = [number for number in re.findall(r"\b0x[0-9a-fA-F]+\b", value) if not is_zero(number)]
            if hex_values:
                remember(hex_writes, table, column, hex_values, first_line)
            if is_spawn_flag:
                # 0 hands the field back to the template, everything else gets the reminder
                if not is_zero(value):
                    remember(spawn_flag_writes, table, column, [shortened(value)], first_line)
                continue
            # A plain number other than 0 replaces every bit of the field
            if not re.fullmatch(r"(?:\d+|0x[0-9a-fA-F]+)", value):
                continue
            if is_zero(value):
                continue
            if is_flag:
                print_error_with_spacing(
                    f"Absolute value {shortened(value)} assigned to flag column `{column}` of `{table}`. Set bits "
                    f"with `{column}` = `{column}` | N and clear them with `{column}` = `{column}` & ~N. "
                    f"{file_path} at line {first_line}{NOTIFY_MAINTAINER}", "bitwise")
                check_failed = True
            else:
                remember(whole_field_writes, table, column, [shortened(value)], first_line)

    for (table, column), (values, line_numbers) in whole_field_writes.items():
        warn_check(
            "Bitwise mask check",
            f"Absolute value {', '.join(values)} assigned to mask column `{column}` of `{table}`. Use | and & ~ "
            f"when only some of its bits change. {file_path} at {format_lines(line_numbers)}")

    for (table, column), (values, line_numbers) in spawn_flag_writes.items():
        warn_check(
            "Bitwise mask check",
            f"`{column}` of `{table}` overrides the template: at 0 the spawn uses the template's value. Assign the "
            f"full value, the template's bits plus your change. `{column}` | N on a spawn still at 0 keeps only N. "
            f"Written: {', '.join(values)}. {file_path} at {format_lines(line_numbers)}")

    for (table, column), (values, line_numbers) in hex_writes.items():
        # A value too long for any column is shown as it is: it has no decimal form worth printing
        decimal = ", ".join(
            f"{shortened(value)} is {int(value, 16)}" if len(value[2:].lstrip("0")) <= 38 else shortened(value)
            for value in values)
        warn_check(
            "Bitwise mask check",
            f"Hex value written to `{column}` of `{table}`. It is valid, but consider the decimal value, which is "
            f"how the column reads in the database: {decimal}. {file_path} at {format_lines(line_numbers)}")

    if check_failed:
        fail_check("Bitwise mask check")

# True for 0 however it is written: 0, 00, 0x0, 0x00. MySQL reads 0768 as 768, so the base is
# told apart by hand and not by int(value, 0).
def is_zero(value: str) -> bool:
    return re.fullmatch(r"(?:0+|0x0+)", value, re.IGNORECASE) is not None

# A value as a message shows it: a very long one is cut, a finding must stay readable
def shortened(value: str) -> str:
    return value if len(value) <= 40 else f"{value[:20]}... ({len(value)} characters)"

# The value of a whole number written in decimal or hex. A number with more digits than any
# column can hold is not converted, Python refuses very long ones: it comes back as a value
# beyond every range, with its sign.
def whole_number(value: str) -> int:
    negative = value.startswith("-")
    digits = value.lstrip("-")
    base = 10
    if digits.lower().startswith("0x"):
        digits, base = digits[2:], 16
    digits = digits.lstrip("0") or "0"
    number = int(digits, base) if len(digits) <= 40 else 10 ** 60
    return -number if negative else number

# The texts in the SET clause of an UPDATE, in order, read from the raw line. None when they
# can't be told for sure: the statement runs over several lines or shares its line.
def set_clause_texts(lines: list, sql_lines: list, first_line: int, last_line: int, set_clause: str):
    count = set_clause.count("''")
    if not count:
        return ()
    if first_line != last_line or sql_lines[first_line - 1].count(';') != 1:
        return None
    literals = []
    sanitize_sql_line(lines[first_line - 1].strip(), False, '', literals)
    return tuple(literals[:count])

# Statements that differ only in the row they name can be merged: DELETE and UPDATE with IN,
# INSERT with several rows. Statements written back to back, on consecutive lines, are an error.
# The same pattern kept apart by a comment, a blank line or another statement only warns:
# blocks per creature or quest, each with its own note, are easier to review.
def compact_queries_check(file: io, file_path: str) -> None:
    check_failed = False
    lines, sql_lines = read_sql_lines(file)

    patterns = {}  # pattern key -> list of runs, a run being the lines of back-to-back statements
    run_rows = set()      # for UPDATEs that compute from the row: the rows of the stretch in progress,
    previous_base = None  # the pattern of that stretch,
    stretches = {}        # and how many stretches each pattern had so far
    previous_key = None
    previous_last_line = 0

    for first_line, last_line, head, statement in split_statements(sql_lines):
        statement = re.sub(r"\s+", " ", statement)
        key = None
        row = None  # for an UPDATE that computes from the row: the row it names, None otherwise

        match = SIMPLE_DELETE.match(statement)
        if match:
            key = ("DELETE", match.group(1), match.group(2))
        if not key:
            match = INSERT_STATEMENT.match(statement)
            # Only a single-row INSERT can be merged into the one next to it
            if match and len(split_top_level(match.group(3))) == 1:
                # INSERT and INSERT IGNORE treat a duplicate key differently: they don't merge
                ignore = re.match(r"INSERT\s+IGNORE\b", statement, re.IGNORECASE) is not None
                key = ("INSERT", match.group(1), re.sub(r"\s+", "", match.group(2) or ""), ignore)
        if not key:
            match = UPDATE_STATEMENT.match(statement)
            if match and match.group(3):
                filter_match = SIMPLE_FILTER.match(match.group(3).strip())
                if filter_match:
                    set_clause = match.group(2).strip()
                    # The content of strings is gone by now, so the texts of the SET clause are read
                    # from the line itself: 'uno' and 'dos' are not the same SET
                    texts = set_clause_texts(lines, sql_lines, first_line, last_line, set_clause)
                    assignments = set_assignments(set_clause)
                    # `x` = `x` + 1 gives another result when it runs twice on a row. Merged with IN
                    # it runs once, so such UPDATEs only merge when they name different rows.
                    computed = any(not PLAIN_VALUE.fullmatch(value) for column, value in assignments)
                    changes_filter = filter_match.group(1).lower() in [column.lower() for column, value in assignments]
                    if texts is not None and not (computed and changes_filter):
                        key = ("UPDATE", match.group(1), set_clause + " WHERE " + filter_match.group(1), texts)
                        if computed:
                            # Only a stretch of such UPDATEs on different rows, each named by a number,
                            # can merge. A variable may name any row, so it merges with nothing; a row
                            # named again starts a new stretch.
                            row = filter_match.group(2)
                            if row.startswith("@"):
                                stretches[key] = stretches.get(key, 0) + 1
                                key = None
                                previous_base = None
                            else:
                                if key == previous_base and row in run_rows:
                                    stretches[key] = stretches.get(key, 0) + 1
                                    run_rows = set()
                                elif key != previous_base and key in stretches:
                                    # Another statement came in between: what follows is a stretch of
                                    # its own, the order of the statements must not change
                                    stretches[key] += 1
                                if key != previous_base:
                                    run_rows = set()
                                stretches.setdefault(key, 0)
                                previous_base = key
                                run_rows.add(row)
                                key = key + (stretches.get(key, 0),)

        if key:
            mark_applicable("Compact queries check")
            runs = patterns.setdefault(key, [])
            # Back to back means on the very next line. A comment or a blank line in between
            # keeps the two apart on purpose, one block per creature or quest with its own note.
            if key == previous_key and first_line <= previous_last_line + 1:
                runs[-1].append(first_line)
            else:
                runs.append([first_line])
        if row is None:
            previous_base = None  # any other statement ends the stretch
        previous_key = key
        previous_last_line = last_line

    advice = {
        "DELETE": "can be consolidated using an IN clause",
        "INSERT": "with the same columns can be consolidated into a multi-row INSERT",
        "UPDATE": "with the same SET clause can be consolidated using an IN clause"
    }
    for (kind, table, *detail), runs in patterns.items():
        message = f"Multiple {kind} statements for table `{table}` {advice[kind]}"
        all_lines = [line for run in runs for line in run]
        if len(all_lines) < 2:
            continue
        back_to_back = [run for run in runs if len(run) >= 2]
        if table in COMPACT_WARNING_TABLES or not back_to_back:
            warn_check(
                "Compact queries check",
                f"{message}, as long as the file stays readable: keep unrelated entries apart. Found "
                f"{len(all_lines)} statements in {file_path} at {format_lines(all_lines)}")
            continue
        for run in back_to_back:
            print_error_with_spacing(
                f"{message}. Found {len(run)} statements in a row in {file_path} at {format_lines(run)}", "compact")
            check_failed = True

    if check_failed:
        fail_check("Compact queries check")

INTEGER_BITS = {"tinyint": 8, "smallint": 16, "mediumint": 24, "int": 32, "integer": 32, "bigint": 64}
COLUMN_DEFINITION = re.compile(r"`(\w+)`\s+(\w+)(?:\s*\([^)]*\))?([^,]*)", re.IGNORECASE)
schema_cache = None

CHECK_CLAUSE = re.compile(r"\bCHECK\s*(\(.*\))", re.IGNORECASE | re.DOTALL)
CHECK_NUMBER = r"(-?\d+(?:\.\d+)?)"
CHECK_TERM = re.compile(
    r"`(\w+)`\s*(?:between\s+" + CHECK_NUMBER + r"\s+and\s+" + CHECK_NUMBER + r"|(>=|<=|=)\s*" + CHECK_NUMBER + ")",
    re.IGNORECASE)

# A number of a CHECK constraint, a whole one kept exact
def check_number(text: str):
    return float(text) if "." in text else int(text)

# The limits a CHECK constraint puts on single columns: column -> [lowest, highest], None for
# no limit. Understands `column` >= / <= / = number and BETWEEN, joined by AND. Anything else
# (OR, two columns compared, a function) gives no limits at all rather than a guess.
def check_limits(expression: str) -> dict:
    expression = expression.replace("(", " ").replace(")", " ")
    leftover = re.sub(r"\band\b", " ", CHECK_TERM.sub(" ", expression), flags = re.IGNORECASE)
    if leftover.strip():
        return {}
    limits = {}
    for column, low, high, operator, number in CHECK_TERM.findall(expression):
        limit = limits.setdefault(column.lower(), [None, None])
        if not operator:
            low, high = check_number(low), check_number(high)
        else:
            low = check_number(number) if operator in (">=", "=") else None
            high = check_number(number) if operator in ("<=", "=") else None
        if low is not None:
            limit[0] = low if limit[0] is None else max(limit[0], low)
        if high is not None:
            limit[1] = high if limit[1] is None else min(limit[1], high)
    return limits

# Store the limits of a CHECK constraint with the columns they are about
def apply_check(columns: dict, clause: str) -> None:
    match = CHECK_CLAUSE.search(clause)
    if not match:
        return
    for column, limit in check_limits(match.group(1).rstrip().rstrip(",")).items():
        if column in columns:
            # Every CHECK of a column has to hold: the new limits narrow the ones already there
            low, high = (columns[column][2:4] if len(columns[column]) == 4 else [None, None])
            if limit[0] is not None:
                low = limit[0] if low is None else max(low, limit[0])
            if limit[1] is not None:
                high = limit[1] if high is None else min(high, limit[1])
            columns[column] = columns[column][:2] + [low, high]

# The columns of one CREATE TABLE body: column -> [type, unsigned], followed by the lowest
# and highest value when a CHECK constraint of the table limits the column
def integer_columns(body: str) -> dict:
    columns = {}
    constraints = []
    for line in body.split("\n"):
        match = re.match(r"\s*" + COLUMN_DEFINITION.pattern, line, re.IGNORECASE)
        if match:
            columns[match.group(1).lower()] = [match.group(2).lower(), "unsigned" in match.group(3).lower()]
        elif re.match(r"\s*(?:CONSTRAINT\s+`\w+`\s+)?CHECK\b", line, re.IGNORECASE):
            constraints.append(line)
    for line in constraints:
        apply_check(columns, line)
    return columns

DDL_HINT = re.compile(rb"\b(?:ALTER|CREATE|DROP|RENAME)\s+TABLE\b", re.IGNORECASE)
# A base file is a dump: the table definition first, then all of its rows, which are not needed
BASE_FILE_HEAD = 256 * 1024
BASE_FILE_ROWS = re.compile(rb"\n(?:LOCK TABLES|INSERT INTO)\b")
# Where the table definitions are read from, --schema-dir changes it
schema_root = os.path.join(base_dir, "data", "sql")

# The SQL files the schema is read from, per database, as (path, is a base file): the base
# files, then the merged and the pending updates in file name order
def schema_files() -> dict:
    files = {}
    for database in ("db_auth", "db_characters", "db_world"):
        base_files = sorted(glob.glob(os.path.join(schema_root, "base", database, "*.sql")))
        files[database] = [(path, True) for path in base_files]
        for folder in (os.path.join("updates", database), os.path.join("updates", "pending_" + database)):
            update_files = sorted(glob.glob(os.path.join(schema_root, folder, "*.sql")))
            files[database] += [(path, False) for path in update_files]
    return files

SET_VARIABLE = re.compile(r"SET\s+@\w+\s*:?=", re.IGNORECASE)

# A whole file without its comments and with every string emptied, the lines kept apart. A
# commented-out ALTER TABLE or a word in a COMMENT '...' text must not change the schema.
#
# One kind of string does change it: the ALTER TABLE an update keeps in a variable to run it
# only where it is still needed,
#   SET @sql = IF(..., 'ALTER TABLE ...', 'SELECT 1'); PREPARE stmt FROM @sql; EXECUTE stmt;
# Such a string is added as a statement of its own, right after the SET that holds it, so the
# statements keep their order. Only a string of a SET @variable counts, and only a whole one:
# a text in an INSERT that starts with ALTER TABLE is data, and a SET that uses CONCAT is not read.
def sanitized_sql(content: str, prepared: bool = True) -> str:
    kept = []
    literals = []
    in_block_comment = False
    string_quote = ''
    statement_open = False
    statement_is_set = False
    statement_is_built = False  # uses CONCAT: which of its strings is the statement can't be told
    statement_literals = 0  # where the strings of the statement in progress start
    for line in content.split("\n"):
        strings_before = len(literals)
        text, in_block_comment, string_quote = sanitize_sql_line(
            line.strip(), in_block_comment, string_quote, literals if prepared else None)
        kept.append(text)
        if not prepared:
            continue
        parts = text.split(';')
        for index, part in enumerate(parts):
            if part.strip() and not statement_open:
                statement_open = True
                statement_is_set = SET_VARIABLE.match(part.strip()) is not None
                statement_is_built = False
                statement_literals = strings_before
            if statement_open and re.search(r"\bCONCAT(?:_WS)?\s*\(", part, re.IGNORECASE):
                statement_is_built = True
            if index < len(parts) - 1 and statement_open:  # a ";" ends the statement here
                if statement_is_set and not statement_is_built:
                    for literal in literals[statement_literals:]:
                        if re.match(r"\s*ALTER\s+TABLE\b", literal, re.IGNORECASE):
                            statement = literal.replace("''", "'").replace('""', '"').replace("\\'", "'")
                            kept.append(sanitized_sql(statement, prepared = False) + ";")
                statement_open = False
                statement_literals = len(literals)
    return "\n".join(kept)

# Apply one statement of a schema file to the tables read so far. Anything but CREATE, DROP,
# RENAME and ALTER TABLE changes nothing.
def apply_schema_statement(tables: dict, statement: str) -> None:
    match = re.match(r"DROP\s+TABLE\s+(?:IF\s+EXISTS\s+)?(.*)", statement, re.IGNORECASE | re.DOTALL)
    if match:
        for name in re.findall(r"`(\w+)`", match.group(1)):
            tables.pop(name.lower(), None)
        return

    match = re.match(
        r"CREATE\s+TABLE\s+(?:IF\s+NOT\s+EXISTS\s+)?`(\w+)`\s*\((.*)\)", statement, re.IGNORECASE | re.DOTALL)
    if match:
        tables[match.group(1).lower()] = integer_columns(match.group(2))
        return

    match = re.match(r"RENAME\s+TABLE\s+(.*)", statement, re.IGNORECASE | re.DOTALL)
    if match:
        for old, new in re.findall(r"`(\w+)`\s+TO\s+`(\w+)`", match.group(1), re.IGNORECASE):
            if old.lower() in tables:
                tables[new.lower()] = tables.pop(old.lower())
        return

    match = re.match(r"ALTER\s+TABLE\s+`(\w+)`(.*)", statement, re.IGNORECASE | re.DOTALL)
    if not match:
        return
    table = match.group(1).lower()
    columns = tables.setdefault(table, {})
    for clause in split_top_level(match.group(2)):
        change = re.match(
            r"(ADD|MODIFY|CHANGE)\s+(?:COLUMN\s+)?(?:`(\w+)`\s+(?=`))?" + COLUMN_DEFINITION.pattern,
            clause, re.IGNORECASE | re.DOTALL)
        if change:
            # MODIFY and CHANGE keep the CHECK constraints of the column, so its limits stay
            previous = columns.get((change.group(2) or change.group(3)).lower(), [])
            limits = previous[2:4] if change.group(1).upper() != "ADD" else []
            if change.group(2):
                columns.pop(change.group(2).lower(), None)  # CHANGE `old` `new` ...
            columns[change.group(3).lower()] = [
                change.group(4).lower(), "unsigned" in change.group(5).lower()] + limits
            continue
        if re.match(r"ADD\s+(?:CONSTRAINT\s+(?:`\w+`\s+)?)?CHECK\b", clause, re.IGNORECASE):
            apply_check(columns, clause)
            continue
        if re.match(r"DROP\s+(?:CHECK|CONSTRAINT)\b", clause, re.IGNORECASE):
            # The schema does not keep constraint names: forget every limit of the table
            for column in columns:
                columns[column] = columns[column][:2]
            continue
        change = re.match(r"DROP\s+(?:COLUMN\s+)?`(\w+)`", clause, re.IGNORECASE)
        if change:
            columns.pop(change.group(1).lower(), None)
            continue
        change = re.match(r"RENAME\s+COLUMN\s+`(\w+)`\s+TO\s+`(\w+)`", clause, re.IGNORECASE)
        if change and change.group(1).lower() in columns:
            columns[change.group(2).lower()] = columns.pop(change.group(1).lower())
            continue
        change = re.match(r"RENAME\s+(?:TO\s+|AS\s+)?`(\w+)`$", clause.strip(), re.IGNORECASE)
        if change:
            tables[change.group(1).lower()] = tables.pop(table)
            table = change.group(1).lower()

# The column types of every table, read from the SQL of the repository: the base files, then
# the updates, which add, change, rename and drop columns. Returns table -> {column: [type,
# unsigned]}, names in lower case. A table name used in more than one database is left out,
# the script can't tell which one a statement means. Read once per run, when a check needs it.
def load_schema() -> dict:
    global schema_cache
    if schema_cache is not None:
        return schema_cache

    databases = {}
    for database, paths in schema_files().items():
        tables = databases.setdefault(database, {})
        for path, is_base_file in paths:
            try:
                with open(path, "rb") as file:
                    raw = file.read(BASE_FILE_HEAD) if is_base_file else file.read()
            except OSError:
                continue
            # Most updates only hold data: skip them before paying for the reading
            if not DDL_HINT.search(raw):
                continue
            if is_base_file:
                rows = BASE_FILE_ROWS.search(raw)
                if rows:
                    raw = raw[:rows.start()]
            content = sanitized_sql(raw.decode("utf-8-sig", errors = "replace"))
            # One statement after the other, as the server runs them: a table renamed after its
            # column changed keeps the change
            for statement in content.split(";"):
                apply_schema_statement(tables, statement.strip())

    schema_cache = {}
    seen = {}
    for database, tables in databases.items():
        for table, columns in tables.items():
            seen[table] = seen.get(table, 0) + 1
            schema_cache[table] = columns
    for table, count in seen.items():
        if count > 1:
            del schema_cache[table]
    return schema_cache

# A whole number written into an integer column has to fit its type, and a number written into
# a column with a CHECK constraint has to keep to it: MySQL rejects the statement otherwise, and
# the update can't be imported. The types and constraints come from the SQL of the repository.
def value_range_check(file: io, file_path: str) -> None:
    check_failed = False
    lines, sql_lines = read_sql_lines(file)

    def judge(table: str, column: str, value: str, line_number: int) -> bool:
        if not re.fullmatch(r"-?\d+(?:\.\d+)?|0x[0-9a-fA-F]+", value):
            return False
        column_type = load_schema().get(table.lower(), {}).get(column.lower())
        if not column_type:
            return False
        shown_value = shortened(value)

        if len(column_type) == 4:
            mark_applicable("Value range check")
            low, high = column_type[2], column_type[3]
            # A whole number is compared as it is: as a float it would lose its last digits
            number = float(value) if "." in value else whole_number(value)
            if (low is not None and number < low) or (high is not None and number > high):
                if low is not None and high is not None:
                    allowed = f"{low} to {high}"
                else:
                    allowed = f"at least {low}" if high is None else f"at most {high}"
                print_error_with_spacing(
                    f"Value {shown_value} breaks the CHECK constraint on `{column}` of `{table}` ({allowed}). "
                    f"{file_path} at line {line_number}{NOTIFY_MAINTAINER}",
                    "value_range")
                return True

        if column_type[0] not in INTEGER_BITS or "." in value:
            return False
        mark_applicable("Value range check")
        bits = INTEGER_BITS[column_type[0]]
        lowest, highest = (0, 2 ** bits - 1) if column_type[1] else (-2 ** (bits - 1), 2 ** (bits - 1) - 1)
        number = whole_number(value)
        if lowest <= number <= highest:
            return False
        shown_type = column_type[0].upper() + (" UNSIGNED" if column_type[1] else "")
        print_error_with_spacing(
            f"Value {shown_value} does not fit `{column}` of `{table}` ({shown_type}: {lowest} to {highest}). "
            f"{file_path} at line {line_number}{NOTIFY_MAINTAINER}",
            "value_range")
        return True

    for first_line, last_line, head, statement in split_statements(sql_lines):
        match = UPDATE_STATEMENT.match(statement)
        if match:
            for column, value in set_assignments(match.group(2)):
                if judge(match.group(1), column, value, first_line):
                    check_failed = True
            continue

        match = INSERT_STATEMENT.match(statement)
        if match and match.group(2):
            columns = [column.strip().strip('`') for column in match.group(2).split(',')]
            for row in split_top_level(match.group(3)):
                if not (row.startswith('(') and row.endswith(')')):
                    continue
                values = split_top_level(row[1:-1])
                if len(values) != len(columns):
                    continue  # not a plain row of values
                for column, value in zip(columns, values):
                    if judge(match.group(1), column, value, first_line):
                        check_failed = True

    if check_failed:
        fail_check("Value range check")

# `VerifiedBuild` IS NULL OR `VerifiedBuild` = 0, in either order, with OR or ||, with or without
# the table name. It stands for "not verified" as a whole, so it only counts where it is a
# condition of its own: between the start, a "(", AND or && and the end, a ")", AND, &&,
# ORDER BY or LIMIT.
VERIFIED_BUILD = r"(?:`?\w+`?\s*\.\s*)?`?VerifiedBuild`?"
UNVERIFIED_OR_NULL = re.compile(
    r"(^|\(|\bAND\b|&&)(\s*)(?:"
    + VERIFIED_BUILD + r"\s+IS\s+NULL\s*(?:\bOR\b|\|\|)\s*" + VERIFIED_BUILD + r"\s*=\s*0|"
    + VERIFIED_BUILD + r"\s*=\s*0\s*(?:\bOR\b|\|\|)\s*" + VERIFIED_BUILD + r"\s+IS\s+NULL"
    r")(?=\s*(?:\)|$|\bAND\b|&&|\bORDER\s+BY\b|\bLIMIT\b))", re.IGNORECASE)

# The conditions every selected row has to meet: the parts of a WHERE clause joined by AND at
# its top level, each with the position it starts at and without parentheses around it. None
# when an OR or XOR at the top level offers another way in. What a part says inside (a NOT,
# a subquery, an OR in parentheses) is left to whoever reads the part.
def required_conditions(where: str, offset: int = 0) -> list:
    parts = []
    depth = 0
    start = 0
    # A backticked `limit` or `order` is a column, not the keyword
    for token in re.finditer(r"\(|\)|\bAND\b|&&|(?<!`)\bORDER\s+BY\b|(?<!`)\bLIMIT\b(?!`)", where, re.IGNORECASE):
        if token.group() == "(":
            depth += 1
        elif token.group() == ")":
            depth -= 1
        elif depth == 0 and token.group().upper() in ("AND", "&&"):
            parts.append((start, where[start:token.start()]))
            start = token.end()
        elif depth == 0:
            where = where[:token.start()]  # ORDER BY and LIMIT end the conditions
            break
    if re.search(r"\bX?OR\b|\|\|", outside_parentheses(where), re.IGNORECASE):
        return []
    parts.append((start, where[start:]))
    conditions = []
    for start, text in parts:
        position = offset + start + len(text) - len(text.lstrip())
        text = text.strip()
        if text.startswith("(") and text.endswith(")") and not outside_parentheses(text).strip():
            # (a AND b) holds for every row too: its parts count like the others
            conditions += required_conditions(text[1:-1], position + 1)
        else:
            conditions.append((position, text))
    return conditions

# True when the WHERE clause limits every row it selects by the condition: it is one of the
# conditions joined by AND, as it stands, not negated and not part of something larger
def filters_on(where: str, condition: str) -> bool:
    return any(re.fullmatch(condition, text, re.IGNORECASE) for position, text in required_conditions(where))

# Warn when a statement writes a column whose retail value comes from a sniff, or changes which
# script drives an entry. Warnings never fail the run: a reviewer decides with the evidence.
def sniffable_data_check(file: io, file_path: str) -> None:
    lines, sql_lines = read_sql_lines(file)
    script_columns = {name.lower() for name in SCRIPT_COLUMNS}
    sniffed_writes = {}  # (table, "changed" or "inserted") -> [columns, line numbers]
    script_writes = {}   # table -> [columns, line numbers]

    def remember(store: dict, key, columns: list, line_number: int) -> None:
        entry = store.setdefault(key, [[], []])
        entry[0].extend(column for column in columns if column not in entry[0])
        entry[1].append(line_number)

    for first_line, last_line, head, statement in split_statements(sql_lines):
        match = UPDATE_STATEMENT.match(statement)
        if match:
            mark_applicable("Sniffed data check")
            table = match.group(1)
            columns = [column for column, value in set_assignments(match.group(2))]
            sniffed = listed_columns(SNIFFED_COLUMNS, table, columns)
            # Rows stamped with VerifiedBuild 0 hold no sniffed data to protect
            # NULL is unverified too: (`VerifiedBuild` IS NULL OR `VerifiedBuild` = 0) is one condition
            where = UNVERIFIED_OR_NULL.sub(r"\1\2`VerifiedBuild` = 0", (match.group(3) or "").strip())
            only_unverified = filters_on(where, VERIFIED_BUILD + r"\s*=\s*0")
            if sniffed and not only_unverified:
                remember(sniffed_writes, (table, "changed"), sniffed, first_line)
            scripts = [column for column in columns if column.lower() in script_columns]
            if scripts:
                remember(script_writes, table, scripts, first_line)
            continue

        match = INSERT_STATEMENT.match(statement)
        if match:
            mark_applicable("Sniffed data check")
            table = match.group(1)
            columns = [column.strip().strip('`') for column in (match.group(2) or "").split(',')]
            sniffed = listed_columns(SNIFFED_COLUMNS, table, columns)
            if sniffed:
                remember(sniffed_writes, (table, "inserted"), sniffed, first_line)

    # One warning per table and file, however many statements it covers
    for (table, action), (columns, line_numbers) in sniffed_writes.items():
        shown = ', '.join(columns[:8]) + (f" and {len(columns) - 8} more" if len(columns) > 8 else "")
        warn_check("Sniffed data check",
                   f"Column(s) {shown} of `{table}` are being {action}, these values are sniffed. Make sure the "
                   f"change is backed by a sniff. {file_path} at {format_lines(line_numbers)}")
    for table, (columns, line_numbers) in script_writes.items():
        warn_check("Sniffed data check",
                   f"UPDATE changes {', '.join(columns)} in `{table}`. Check that the entry doesn't already have "
                   f"one defined, otherwise you may be overwriting or duplicating an existing AI/script. {file_path} "
                   f"at {format_lines(line_numbers)}")

# Symbols that are not in the font of every client language, so a player sees a missing-glyph
# box in their place: the broken bar and the box-drawing and block characters. They were taken
# out of the .pinfo output for that reason (#25917).
CLIENT_UNSAFE_CHARACTERS = re.compile("[\u00a6\u2500-\u259f]")

# Colours in a client text: |c or |C, then AARRGGBB in hex. The client does not use the alpha.
# |r ends the colour. The colour may also be a value the core fills in: |c{} or |c{:08x}.
# Anything else after |c is no colour code and is shown as it is written, which is fine for a
# word (bank|currency, faction|cfaction) and a mistake for a code with a digit missing. The two
# are told apart like this: a broken code is 3 to 7 hex digits with at least one of 0 to 9, or
# 6 or 7 of the letters a to f (|cffffff, white without its alpha).
COLOR_CODE = re.compile(r"\|[cC]([0-9a-fA-F]{8})")
COLOR_OR_RESTORE = re.compile(r"\|[cC](?:[0-9a-fA-F]{8}|\{[^{}]*\})|\|[rR]")
BROKEN_COLOR_CODE = re.compile(
    r"\|[cC](?![0-9a-fA-F]{8})(?:(?=[a-fA-F]*[0-9])[0-9a-fA-F]{3,7}|[a-fA-F]{6,7})")

# A word for a colour, for a report without colours and for a reader who does not read hex
def color_name(red: int, green: int, blue: int) -> str:
    hue, saturation, value = colorsys.rgb_to_hsv(red / 255, green / 255, blue / 255)
    if value < 0.2:
        return "black"
    if saturation < 0.15:
        return "white" if value > 0.85 else "grey"
    degrees = hue * 360
    for limit, name in ((15, "red"), (45, "orange"), (70, "yellow"), (165, "green"), (200, "cyan"), (260, "blue"),
                        (290, "purple"), (345, "pink")):
        if degrees < limit:
            return name
    return "red"

# "|cffff0000 (red)", with a block in that colour in front of it on a console that takes colours
def color_preview(code: str) -> str:
    red, green, blue = (int(code[index:index + 2], 16) for index in (2, 4, 6))
    block = f"\x1b[48;2;{red};{green};{blue}m  \x1b[49m " if use_color else ""
    return f"{block}|c{code} ({color_name(red, green, blue)})"

# The client languages whose own texts use these characters. A text is only shown by one of
# them when it sits in a column or a row of that language.
CJK_LOCALES = ("koKR", "zhCN", "zhTW")
CJK_LOCALE_COLUMN = re.compile(r"\w*_(?:koKR|zhCN|zhTW)", re.IGNORECASE)

# `locale` = 'koKR' or `locale` IN ('zhCN', 'zhTW'), as the sanitized statement shows them
LOCALE_CONDITION = re.compile(
    r"(?:`?\w+`?\s*\.\s*)?`?locale`?\s*(?:=\s*''|IN\s*\(\s*''(?:\s*,\s*'')*\s*\))", re.IGNORECASE)

# For each string of a statement, in order: True when only a Korean or Chinese client shows it.
# That is a string written to a column of that language (acore_string.locale_koKR), or any
# string of a row whose `locale` column names such a locale, or of an UPDATE whose WHERE limits
# it to such rows (`locale` = 'koKR', `locale` IN ('zhCN', 'zhTW')).
# When the strings can't be matched to their columns, none is exempt.
def cjk_only_strings(statement: str, literals: list) -> list:
    exempt = [False] * len(literals)
    if statement.count("''") != len(literals):
        return exempt

    def mark(values: list, columns: list, offset: int) -> None:
        position = offset
        spans = []
        for column, value in zip(columns, values):
            count = value.count("''")
            spans.append((column, position, position + count))
            position += count
        # The row is one of such a client when its `locale` column says so
        row_locale = any(
            column.lower() == "locale" and any(text in CJK_LOCALES for text in literals[start:end])
            for column, start, end in spans)
        for column, start, end in spans:
            if row_locale or CJK_LOCALE_COLUMN.fullmatch(column):
                exempt[start:end] = [True] * (end - start)

    match = UPDATE_STATEMENT.match(statement)
    if match:
        assignments = set_assignments(match.group(2))
        if sum(value.count("''") for column, value in assignments) != match.group(2).count("''"):
            return exempt
        mark([value for column, value in assignments], [column for column, value in assignments], 0)
        # An UPDATE limited to the rows of such a client: `locale` = 'koKR' in its WHERE
        where = match.group(3) or ""
        strings_in_set = match.group(2).count("''")
        for position, condition in required_conditions(where):
            if not LOCALE_CONDITION.fullmatch(condition):
                continue
            first = strings_in_set + where[:position].count("''")
            locales = literals[first:first + condition.count("''")]
            if locales and all(locale in CJK_LOCALES for locale in locales):
                exempt[:strings_in_set] = [True] * strings_in_set
        return exempt

    match = INSERT_STATEMENT.match(statement)
    if match and match.group(2) and "''" not in statement[:match.start(3)]:
        columns = [column.strip().strip('`') for column in match.group(2).split(',')]
        offset = 0
        for row in split_top_level(match.group(3)):
            if row.startswith('(') and row.endswith(')'):
                values = split_top_level(row[1:-1])
                if len(values) == len(columns):
                    mark(values, columns, offset)
            offset += row.count("''")
    return exempt

# Warn about text that may not show in every client language. Only the strings are looked at,
# not the comments, and not a string only a Korean or Chinese client shows.
def client_text_check(file: io, file_path: str) -> None:
    lines, sql_lines = read_sql_lines(file)
    found = []       # the characters, in order of appearance
    line_numbers = []
    colors, color_lines = [], []
    broken, broken_lines = [], []
    unclosed_lines = []
    previous_last_line = 0
    for first_line, last_line, head, statement in split_statements(sql_lines):
        literals = []
        literal_lines = []
        in_block_comment = False
        string_quote = ''
        for line_number in range(first_line, last_line + 1):
            _, in_block_comment, string_quote = sanitize_sql_line(
                lines[line_number - 1].strip(), in_block_comment, string_quote, literals)
            literal_lines.extend([line_number] * (len(literals) - len(literal_lines)))
        # A line shared with the statement before holds the strings of both: no exemption then
        shares_line = first_line <= previous_last_line
        previous_last_line = last_line
        exempt = [False] * len(literals) if shares_line else cjk_only_strings(statement, literals)
        for text, line_number, skipped in zip(literals, literal_lines, exempt):
            mark_applicable("Client text check")
            # Colours read the same in every client language. "||" is a pipe, not the start of a code.
            codes = text.replace("||", "")
            for code in COLOR_CODE.findall(codes):
                if code.lower() not in colors:
                    colors.append(code.lower())
                if line_number not in color_lines:
                    color_lines.append(line_number)
            for code in BROKEN_COLOR_CODE.findall(codes):
                if code not in broken:
                    broken.append(code)
                if line_number not in broken_lines:
                    broken_lines.append(line_number)
            color_open = False
            for code in COLOR_OR_RESTORE.findall(codes):
                color_open = code[1] in "cC"
            if color_open and line_number not in unclosed_lines:
                unclosed_lines.append(line_number)
            if skipped:
                continue
            characters = CLIENT_UNSAFE_CHARACTERS.findall(text)
            if characters:
                if line_number not in line_numbers:
                    line_numbers.append(line_number)
                found.extend(character for character in characters if character not in found)
    if found:
        warn_check(
            "Client text check",
            f"Character(s) {' '.join(found)} may not show in every client language. Use plain ASCII instead, "
            f"such as | and -. {file_path} at {format_lines(line_numbers)}")
    if colors:
        warn_check(
            "Client text check",
            f"Colour(s) in a text: {', '.join(color_preview(code) for code in colors)}. Check they are the ones "
            f"meant. {file_path} at {format_lines(color_lines)}")
    if broken:
        warn_check(
            "Client text check",
            f"Colour code {', '.join(broken)} is not |c followed by 8 hex digits (AARRGGBB). The client shows it as "
            f"text. {file_path} at {format_lines(broken_lines)}")
    if unclosed_lines:
        warn_check(
            "Client text check",
            f"Colour not closed with |r, it runs to the end of the text. {file_path} at "
            f"{format_lines(unclosed_lines)}")

def console_can_print(text: str) -> bool:
    try:
        text.encode(sys.stdout.encoding or "ascii")
    except (UnicodeEncodeError, LookupError):
        return False
    return True

# Colours only go to a real console, never into a file or a pipe. NO_COLOR turns them off and
# FORCE_COLOR turns them on, as in most command-line tools (https://no-color.org).
def console_takes_colors() -> bool:
    if os.environ.get("NO_COLOR"):
        return False
    if os.environ.get("FORCE_COLOR"):
        return True
    # The log viewer of GitHub Actions shows colour codes, but a workflow step has no console
    if os.environ.get("GITHUB_ACTIONS") == "true":
        return True
    if not sys.stdout.isatty():
        return False
    if os.name != "nt":
        return True
    # A Windows console only reads the colour codes once virtual terminal processing is on
    try:
        import ctypes
        kernel32 = ctypes.windll.kernel32
        handle = kernel32.GetStdHandle(-11)  # STD_OUTPUT_HANDLE
        mode = ctypes.c_uint32()
        if not kernel32.GetConsoleMode(handle, ctypes.byref(mode)):
            return False
        return bool(kernel32.SetConsoleMode(handle, mode.value | 0x0004))  # VIRTUAL_TERMINAL_PROCESSING
    except (AttributeError, OSError):
        return False

def main() -> None:
    parser = argparse.ArgumentParser(
        description = "AzerothCore SQL codestyle check. Every check is described in apps/codestyle/README.md.")
    parser.add_argument("paths", nargs = "*", metavar = "PATH",
                        help = "files or directories to check instead of data/sql/updates/pending_db_*")
    parser.add_argument("--dry-run", action = "store_true",
                        help = "report every finding but always exit 0, and never fetch from git")
    parser.add_argument("--no-emoji", action = "store_true",
                        help = "print [FATAL], [ERROR], [WARNING], [PASS], [SKIP] and [INFO] instead of the symbols")
    parser.add_argument("--no-color", action = "store_true", help = "never colour the report")
    parser.add_argument("--schema-dir", metavar = "DIR",
                        help = "read the table definitions for the value range check from DIR instead of data/sql "
                               "(same layout: base/db_*, updates/db_*)")
    arguments = parser.parse_args()
    wrong_schema_dir = None
    if arguments.schema_dir:
        global schema_root
        schema_root = os.path.abspath(arguments.schema_dir)
        # Files alone are not enough: a folder of updates without one table definition
        if not load_schema():
            wrong_schema_dir = arguments.schema_dir

    # A character the console can't encode, in a path for example, must not end the run
    for stream in (sys.stdout, sys.stderr):
        if hasattr(stream, "reconfigure"):
            stream.reconfigure(errors = "replace")

    # Text labels when asked for, or when the console can't show the symbols (a Windows code
    # page, output redirected to a file that is not UTF-8)
    global labels, use_color
    if arguments.no_emoji or not console_can_print("".join(SYMBOLS.values())):
        labels = TEXT_LABELS
    use_color = not arguments.no_color and console_takes_colors()

    if wrong_schema_dir:
        # Without table definitions the value range check would skip everything and pass
        print_fatal(f"No table definitions found in --schema-dir {display_path(wrong_schema_dir)}: it needs the "
                    f"layout of data/sql, base/db_*/*.sql and updates/db_*/*.sql")
        fail_check("Value range check")

    if arguments.paths:
        files = collect_files_from_paths(arguments.paths)
    else:
        # Collect all files from matching directories
        files = collect_files_from_directories(src_directory)

    # Main function
    parsing_file(files, bool(arguments.paths), arguments.dry_run)

if __name__ == "__main__":
    main()
