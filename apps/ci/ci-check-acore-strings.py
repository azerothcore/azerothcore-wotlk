"""Compare the placeholders of acore_string translations with the English text.

Reads one JSON array per line from stdin: entry, locale, English text, translation.
Rows listed in acore-string-mismatches.txt are known to be wrong and don't fail the check.
"""
import json
import os
import re
import sys
from collections import Counter

MISMATCHES = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'acore-string-mismatches.txt')
FMT = re.compile(r'\{\{|\}\}|\{(\d*)(?::[^{}]*)?\}')
# The server no longer replaces these. Some translations have a full-width percent sign.
PRINTF = re.compile(r'[%％][\d.]*(?:ll?|h|I64)?[sdiuxXfc]')


def parse(text: str) -> tuple:
    ids = [field[1] for field in FMT.finditer(text) if field[1] is not None]
    rest = FMT.sub(' ', text)
    fields = Counter(f'{{{number or position}}}' for position, number in enumerate(ids))
    fields.update(field.replace('％', '%') for field in PRINTF.findall(rest))
    return fields, ids, rest


def find_problems(english: str, translation: str) -> list:
    expected = parse(english)[0]
    fields, ids, rest = parse(translation)
    problems = [f'missing {field}' for field in (expected - fields).elements()]
    problems += [f'unexpected {field}' for field in (fields - expected).elements()]
    # fmt throws on both of these, even if the number of fields is right
    problems += [f'stray {brace}' for brace in re.findall('[{}]', rest)]
    if '' in ids and any(ids):
        problems.append('mixes {} and {N}')
    return problems


with open(MISMATCHES, encoding='utf-8') as file:
    known = set(file.read().splitlines())

checked = 0
mismatches = set()
failed = False
for line in sys.stdin:
    entry, locale, english, translation = json.loads(line)
    checked += 1
    problems = find_problems(english, translation)
    if not problems:
        continue
    row = f'{entry} {locale}'
    mismatches.add(row)
    if row not in known:
        failed = True
        print(f'acore_string_locale {row}: {", ".join(problems)}')
        print(f'  English:     {english!r}')
        print(f'  Translation: {translation!r}')

if not checked:
    sys.exit('No translations to check, did the query fail?')

# Otherwise a fixed row could break again unnoticed
for row in sorted(known - mismatches):
    failed = True
    print(f'{row} is fixed, remove it from apps/ci/acore-string-mismatches.txt')

print(f'Checked {checked} translations, {len(mismatches & known)} known mismatches')
sys.exit(failed)
