import { extractPlaceholders, validateTranslationString } from '../../.ci-wraith/src/core/placeholders.ts';

const syntax = ['brace-format'];

// Preserve complete conversions and the distinctive %ll prefix even before units.
const conversion = /^(?:ll[sdiuxXfc]|[lh]?[sdiuxXfc]$)/;

// Match surplus printf fields to missing literal percentages. Each candidate
// is one occurrence in the translation and can account for at most one slot.
function matchPercentages(candidates, missing, source, target) {
  const chosen = new Map();
  for (const [number, count] of missing) {
    if (count > 0)
      chosen.set(number, new Set());
  }

  // A field can have more than one possible percentage. If a number is full,
  // try moving one of its matches to another number before giving up.
  function assign(field, visited) {
    for (const match of candidates.get(field)) {
      const slots = chosen.get(match.number);
      if (!slots || slots.has(match) || visited.has(match.number))
        continue;
      visited.add(match.number);
      if (slots.size === missing.get(match.number)) {
        const movable = Array.from(slots).find(other => assign(other.field, visited));
        if (!movable)
          continue;
        slots.delete(movable);
      }
      slots.add(match);
      return true;
    }
    return false;
  }

  const replacements = new Set();
  const conflicts = new Set();
  let extra = 0;
  for (const [field, matches] of candidates) {
    const surplus = target[field] - (source[field] ?? 0);
    const eligible = matches.filter(match => chosen.has(match.number));
    const needed = Math.min(surplus, eligible.length);
    for (let i = 0; i < needed; ++i) {
      const visited = new Set();
      if (!assign(field, visited)) {
        // Count only the unmatched occurrences. Any of the fields along
        // this path could be the extra one, so report them as a group.
        extra += needed - i;
        conflicts.add(field);
        for (const number of visited) {
          for (const match of chosen.get(number))
            conflicts.add(match.field);
        }
        break;
      }
    }
    // Wraith compares counts. Exclude the occurrences already accounted
    // for here, including conflicts, so it cannot report them a second time.
    for (let i = 0; i < needed; ++i)
      replacements.add(eligible[i].index);
  }
  return { replacements, extra, conflicts };
}

function normalizePercentSpacing(english, localized) {
  if (!/\d\p{Zs}+%\p{Script=Latin}{2}/u.test(localized))
    return { text: localized };

  // A field may move next to a number in translation. Count literal
  // percentages separately from printf fields, using Wraith for both sides.
  // Inspect the suffix without consuming the next number in "50%-100%".
  const tokens = /(?<!\d)(\d+)(\p{Zs}*)%(?=([\p{Script=Latin}\d.+#-]*))/gu;
  const missing = new Map();
  const candidates = new Map();
  for (const [text, delta] of [[english, 1], [localized, -1]]) {
    for (const match of text.matchAll(tokens)) {
      const [, number, space, word] = match;
      const [field] = extractPlaceholders('%' + word, syntax).names;
      const letters = word.match(/^\p{Script=Latin}+/u)?.[0] ?? '';
      if (!field) {
        missing.set(number, (missing.get(number) ?? 0) + delta);
      } else if (delta < 0 && space && letters.length >= 2 && !conversion.test(letters)) {
        if (!candidates.has(field))
          candidates.set(field, []);
        candidates.get(field).push({ index: match.index, field, number });
      }
    }
  }

  const source = extractPlaceholders(english, syntax).counts;
  const target = extractPlaceholders(localized, syntax).counts;
  const { replacements, extra, conflicts } = matchPercentages(candidates, missing, source, target);
  const text = localized.replace(tokens, (match, number, space, word, index) =>
    replacements.has(index) ? `${number}% ` : match);
  if (!extra)
    return { text };
  const fields = new Intl.ListFormat('en', { type: 'disjunction' }).format([...conflicts].sort());
  const noun = extra === 1 ? 'placeholder' : 'placeholders';
  return { text, issue: `${extra} extra printf ${noun} after accounting for percentages. Check ${fields}.` };
}

function normalize(text) {
  // Wraith also spots old printf fields. A percentage followed by a
  // Latin word ("100%sûr", "{}%libre") can look like %s or %li.
  text = text.normalize('NFC').replace(/(?<=[0-9}])%(\p{Script=Latin}{2,})/gu, (match, word) =>
    conversion.test(word) ? match : `% ${word}`);

  // Keep a separator for escaped braces so "%{{}}s" cannot become "%s".
  // Consume whole fields first, including their closing brace in "{{{0}}}".
  // Expose nested arguments too, e.g. "{0:{1}.{2}f}" references three.
  return text.replace(/\{\{|\}\}|\{(\d*)(?::((?:[^{}]|\{\d*\})*))?\}/g, (field, id, spec = '') => {
    if (id === undefined)
      return ' ';
    return `{${id}}` + (spec.match(/\{\d*\}/g) ?? []).join('');
  });
}

export function* mismatches(english, localized, locale) {
  const source = normalize(english);
  const { text: target, issue: conflict } = normalizePercentSpacing(source, normalize(localized));
  if (conflict)
    yield conflict;
  for (const text of [source, target]) {
    // fmt rejects both "{} {1}" and "{0} {}", even if the counts match.
    if (text.includes('{}') && /\{\d+\}/.test(text)) {
      yield 'Mixed automatic and numbered placeholders.';
      break;
    }
  }

  for (const issue of validateTranslationString(source, target, locale, syntax)) {
    if (issue.code !== 'placeholder_mismatch' || issue.advisory)
      continue;

    // Wraith lists absent names once, even if they occur multiple times.
    // Record both directions so the baseline cannot hide another occurrence.
    let message = issue.message;
    for (const [names, text] of [[issue.details?.missing, source], [issue.details?.extra, target]]) {
      if (!names?.length)
        continue;
      const { counts } = extractPlaceholders(text, syntax);
      for (const name of names) {
        if (counts[name] > 1)
          message += ` {${name}} occurs ${counts[name]} times.`;
      }
    }
    yield message;
  }
}
