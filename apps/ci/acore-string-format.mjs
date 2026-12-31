import { extractPlaceholders, validateTranslationString } from '../../.ci-wraith/src/core/placeholders.ts';

const syntax = ['brace-format'];

// Preserve complete conversions and the distinctive %ll prefix even before units.
const conversion = /^(?:ll[sdiuxXfc]|[lh]?[sdiuxXfc]$)/;

function normalizePercentSpacing(english, localized) {
  if (!/\d\p{Zs}+%\p{Script=Latin}{2}/u.test(localized))
    return localized;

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
        if (!candidates.has(number))
          candidates.set(number, []);
        candidates.get(number).push({ index: match.index, field });
      }
    }
  }

  // Only surplus conversions can be literals. If too many compete for
  // one number, revisit it after resolving the other percentages.
  const source = extractPlaceholders(english, syntax).counts;
  const target = extractPlaceholders(localized, syntax).counts;
  const replacements = new Set();
  let previous;
  do {
    previous = candidates.size;
    for (const [number, matches] of candidates) {
      const remaining = { ...target };
      const extra = matches.filter(({ field }) => remaining[field]-- > (source[field] ?? 0));
      if (extra.length > (missing.get(number) ?? 0))
        continue;
      for (const { index, field } of extra) {
        replacements.add(index);
        --target[field];
      }
      candidates.delete(number);
    }
  } while (candidates.size < previous);

  return localized.replace(tokens, (match, number, space, word, index) =>
    replacements.has(index) ? `${number}% ` : match);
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
  const target = normalizePercentSpacing(source, normalize(localized));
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
