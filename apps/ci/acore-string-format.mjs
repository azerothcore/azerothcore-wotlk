import { extractPlaceholders, validateTranslationString } from '../../.ci-wraith/src/core/placeholders.ts';

const syntax = ['brace-format'];

// Preserve complete conversions and the distinctive %ll prefix even before units.
const conversion = /^(?:ll[sdiuxXfc]|[lh]?[sdiuxXfc]$)/;

function normalizePercentSpacing(english, localized) {
  if (!/\d\p{Zs}+%\p{Script=Latin}{2}/u.test(localized))
    return localized;

  // Keep matching fields such as "%dms" intact even next to a repeated number.
  const fields = new Set(Array.from(english.matchAll(/%(\p{Script=Latin}+)/gu), match => match[1]));
  const isField = word => conversion.test(word) || fields.has(word);

  // Count before replacing so word order cannot decide which % is literal.
  // In "100% complete, Quest 100 %dms" only one 100% belongs to the source.
  const balance = new Map();
  for (const [, number] of english.matchAll(/(?<!\d)(\d+)\p{Zs}*%(?!\p{Script=Latin})/gu))
    balance.set(number, (balance.get(number) ?? 0) + 1);
  for (const [, number, word] of localized.matchAll(/(?<!\d)(\d+)\p{Zs}*%(\p{Script=Latin}*)/gu)) {
    if (!isField(word))
      balance.set(number, (balance.get(number) ?? 0) - 1);
  }

  // Accept "100 %sûr" unless the translation has more 100% tokens than English.
  return localized.replace(/(?<!\d)(\d+)\p{Zs}+%(\p{Script=Latin}{2,})/gu, (match, number, word) =>
    balance.get(number) >= 0 && !isField(word) ? `${number}% ${word}` : match);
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
