import { extractPlaceholders, validateTranslationString } from '../../.ci-wraith/src/core/placeholders.ts';

const syntax = ['brace-format'];

function normalize(text) {
  // Wraith also spots old printf fields. A percentage followed by a
  // Latin word ("100%sûr", "{}%libre") can look like %s or %li. Keep
  // complete conversions and the distinctive %ll prefix even before units.
  text = text.normalize('NFC').replace(/(?<=[0-9}])%(\p{Script=Latin}{2,})/gu, (match, word) =>
    /^(?:ll[sdiuxXfc]|[lh][sdiuxXfc]$)/.test(word) ? match : `% ${word}`);

  // Expose dynamic width and precision arguments before Wraith unescapes
  // doubled braces. For example, "{0:{1}.{2}f}" references three arguments.
  return text.replace(/\{\{|\{(\d*):((?:[^{}]|\{\d*\})*)\}/g, (field, id, spec) => {
    if (field === '{{')
      return field;
    return `{${id}}` + (spec.match(/\{\d*\}/g) ?? []).join('');
  });
}

export function* mismatches(english, localized, locale) {
  const source = normalize(english);
  const target = normalize(localized);
  for (const text of [source, target]) {
    // fmt rejects both "{} {1}" and "{0} {}", even if the counts match.
    const fields = text.replaceAll('{{', '');
    if (fields.includes('{}') && /\{\d+\}/.test(fields)) {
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
