import { extractPlaceholders, validateTranslationString } from '../../.ci-wraith/src/core/placeholders.ts';

const syntax = ['brace-format'];

// Preserve complete conversions and the distinctive %ll prefix even before units.
const conversion = /^(?:ll[sdiuxXfc]|[lh]?[sdiuxXfc]$)/;

function normalizePercentSpacing(english, localized) {
  if (!/\d\p{Zs}+%\p{Script=Latin}{2}/u.test(localized))
    return localized;

  // A number can also be a quest ID. Only allow a spaced percentage when
  // that value appears more often as a literal percentage in English.
  const literal = /(?<!\d)(\d+)\p{Zs}*%(?![\p{Script=Latin}\d])/gu;
  const missing = new Map();
  for (const [, number] of english.matchAll(literal))
    missing.set(number, (missing.get(number) ?? 0) + 1);
  for (const [, number] of localized.matchAll(literal))
    missing.set(number, (missing.get(number) ?? 0) - 1);

  for (const [number, count] of missing) {
    if (count <= 0)
      missing.delete(number);
  }

  // Ask Wraith which conversions are extra. A translated unit can turn
  // "%d seconds" into "%dsec" without changing the argument.
  const source = extractPlaceholders(english, syntax).counts;
  const target = extractPlaceholders(localized, syntax).counts;
  const candidates = /(?<!\d)(\d+)\p{Zs}+%(\p{Script=Latin}{2,})/gu;
  const replacements = new Set();
  for (const match of localized.matchAll(candidates)) {
    const [, number, word] = match;
    if (!missing.has(number) || conversion.test(word))
      continue;
    const [field] = extractPlaceholders('%' + word, syntax).names;
    if (!field || target[field] <= (source[field] ?? 0))
      continue;
    --target[field];
    missing.set(number, missing.get(number) - 1);
    replacements.add(match.index);
  }

  // If more conversions compete for a value than there are percentages,
  // leave them visible instead of choosing one based on word order.
  return localized.replace(candidates, (match, number, word, index) =>
    replacements.has(index) && missing.get(number) >= 0 ? `${number}% ${word}` : match);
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
