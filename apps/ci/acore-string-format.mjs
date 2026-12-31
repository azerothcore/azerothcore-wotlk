import { extractPlaceholders, validateTranslationString } from '../../.ci-wraith/src/core/placeholders.ts';

const syntax = ['brace-format'];

function normalize(text, percentages) {
  // Accept French spacing in "100 %sûr" only for percentages also present
  // in English. Otherwise "Quest 1 %dms" would hide a real printf argument.
  text = text.replace(/(?<!\d)(\d+)\p{Zs}+(?=%)/gu, (match, number) =>
    percentages.has(number) ? number : match);

  // Wraith also spots old printf fields. A percentage followed by a
  // Latin word ("100%sûr", "{}%libre") can look like %s or %li. Keep
  // complete conversions and the distinctive %ll prefix even before units.
  text = text.normalize('NFC').replace(/(?<=[0-9}])%(\p{Script=Latin}{2,})/gu, (match, word) =>
    /^(?:ll[sdiuxXfc]|[lh][sdiuxXfc]$)/.test(word) ? match : `% ${word}`);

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
  const literals = english.matchAll(/(?<!\d)(\d+)\p{Zs}*%(?!\p{Script=Latin})/gu);
  const percentages = new Set(Array.from(literals, match => match[1]));
  const source = normalize(english, percentages);
  const target = normalize(localized, percentages);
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
