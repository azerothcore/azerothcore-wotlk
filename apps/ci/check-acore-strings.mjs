import { readFileSync } from 'node:fs';
import { createInterface } from 'node:readline';
import { mismatches } from './acore-string-format.mjs';

// MySQL emits one JSON array per row so embedded tabs, quotes and newlines survive.
// Empty translations fall back to English and are excluded by the query.
const baseline = new URL('./acore-string-mismatches.txt', import.meta.url);
const known = new Set(readFileSync(baseline, 'utf8').split(/\r?\n/).filter(Boolean));
let checked = 0;
let failures = 0;

for await (const line of createInterface({ input: process.stdin })) {
  const [entry, locale, source, translation] = JSON.parse(line);
  ++checked;
  for (const message of mismatches(source, translation, locale)) {
    const mismatch = `${entry} ${locale} ${message}`;
    if (known.delete(mismatch))
      continue;

    ++failures;
    console.error(`acore_string_locale: ${JSON.stringify(mismatch)}`);
    console.error(`  English: ${JSON.stringify(source)}`);
    console.error(`  Translation: ${JSON.stringify(translation)}`);
  }
}

if (!checked)
  throw new Error('No acore_string translations were returned by MySQL.');

// Retire each exception with its fix so a later regression cannot reuse it.
if (known.size) {
  console.error('Remove these resolved lines from apps/ci/acore-string-mismatches.txt:');
  for (const mismatch of known)
    console.error(`  ${mismatch}`);
}

console.log(`Checked ${checked} translations. New mismatches: ${failures}. Resolved: ${known.size}.`);
if (failures || known.size)
  process.exitCode = 1;
