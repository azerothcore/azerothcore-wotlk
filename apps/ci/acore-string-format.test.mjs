import assert from 'node:assert/strict';
import test from 'node:test';
import { mismatches } from './acore-string-format.mjs';

const check = (source, target) => [...mismatches(source, target, 'deDE')];

test('allows reordering, escaped braces and literal percentages', () => {
  assert.deepEqual(check('{} {}', '{1} {0}'), []);
  assert.deepEqual(check('{{}} {}', '{{0}} {0}'), []);
  assert.deepEqual(check('Quest {}', 'Quest {0} %{{}}s'), []);
  assert.deepEqual(check('Quest {}', 'Quest {{{0}}}'), []);
  assert.deepEqual(check('{}% sure', '{}%ig sicher'), []);
  assert.deepEqual(check('100% sure', '100%sûr'), []);
  assert.deepEqual(check('100% sure', '100 %sûr'), []);
  assert.deepEqual(check('100% sure', '100\u202f%sûr'), []);
  assert.deepEqual(check('100% sure, 100% free', '100 %libre, 100 %sûr'), []);
  assert.deepEqual(check('100% sure, 100% free', '100 %sûr et gratuit'), []);
  for (const field of ['%lldms', '%s', '%d', '%dms', '%02d']) {
    const source = `100% sure, Quest 100 ${field}`;
    assert.deepEqual(check(source, `100 %sûr, Quest 100 ${field}`), []);
    assert.deepEqual(check(source, `Quest 100 ${field}, 100 %sûr`), []);
    assert.deepEqual(check(`100% sure, ${field} for Quest 100`, `100 %sûr, Quête 100 ${field}`), []);
    assert.deepEqual(check(source, `100 %sûr, ${field} pour Quête 100`), []);
  }
  for (const field of ['%d', '%s']) {
    const source = `100% sure, Quest 100 ${field} seconds`;
    assert.deepEqual(check(source, `100 %sûr, Quête 100 ${field}sec`), []);
    assert.deepEqual(check(source, `Quête 100 ${field}sec, 100 %sûr`), []);
  }
  const mixed = '100% finished, 50% available, Quest 100 %dms';
  assert.deepEqual(check(mixed, 'Quête 100 %dms, 100 %fini, 50 %disponible'), []);
  assert.deepEqual(check(mixed, '50 %disponible, 100 %fini, Quête 100 %dms'), []);
  const shared = '100% sure, 50% available, Quest 100 %dms, Quest 50 %sms';
  assert.deepEqual(check(shared, '100 %sûr, 50 %disponible, Quête 100 %dms, Quête 50 %sms'), []);
  assert.deepEqual(check(shared, 'Quête 50 %sms, Quête 100 %dms, 50 %disponible, 100 %sûr'), []);
  const conflict = '1 extra printf placeholder after accounting for percentages. Check %d or %s.';
  for (const text of ['100 %sûr, 50 %disponible, 100 %dms, 50 %sms, 100 %dms',
    '100 %dms, 50 %sms, 100 %dms, 50 %disponible, 100 %sûr']) {
    assert.deepEqual(check(shared, text), [conflict]);
    assert.deepEqual(check(shared + ' {}', text), [conflict, 'Placeholder mismatch: missing {#1}.']);
    assert.deepEqual(check(shared, text + ', 100 %dms'),
      ['2 extra printf placeholders after accounting for percentages. Check %d or %s.']);
  }
  assert.deepEqual(check('100% sure', '100%su\u0302r'), []);
  assert.deepEqual(check('100% free', '100%libre'), []);
  assert.deepEqual(check('100% sure', '100%ig sicher'), []);
});

test('reports missing, extra, repeated and old printf arguments', () => {
  assert.match(check('Quest {}', 'Quest')[0], /missing/);
  assert.match(check('Quest', 'Quest {}')[0], /unexpected/);
  assert.notDeepEqual(check('Quest', '{}'), check('Quest', '{0} {0}'));
  assert.notDeepEqual(check('{}', 'Quest'), check('{0} {0}', 'Quest'));
  assert.match(check('{} seconds', '{}%d秒')[0], /%d/);
  assert.match(check('{} seconds', '{} %dms')[0], /%d/);
  assert.match(check('Quest 1', 'Quest 1 %dms')[0], /%d/);
  assert.match(check('Quest 1 %dms', 'Quest 1')[0], /%d/);
  const repeated = '100% complete, Quest 100';
  assert.match(check(repeated, '100% complete, Quest 100 %dms')[0], /%d/);
  assert.match(check(repeated, 'Quest 100 %dms, 100 % complete')[0], /%d/);
  assert.match(check(repeated, '100 %prêt, Quête 100 %dms')[0], /%d/);
  assert.match(check(repeated, 'Quête 100 %dms, 100 %prêt')[0], /%d/);
  const range = '50% to 100% complete, Quest 100';
  assert.match(check(range, '50%-100% complete, Quest 100 %dms')[0], /%d/);
  assert.match(check(range, 'Quest 100 %dms, 50%-100% complete')[0], /%d/);
  for (const field of ['%lldms', '%s', '%d', '%dms', '%02d'])
    assert.match(check(`${repeated} ${field}`, `100% complete, ${field} pour Quête 100 %dms`)[0], /%d/);
  assert.match(check('100% sure, %d seconds', '100 %sûr, %dsec, %dsec')[0], /%d/);
  assert.match(check('100% complete, Quest 10', 'Quest 10 %dms, 100 %fini')[0], /%d/);
  for (const text of ['100 %sûr, 50 %fini, Quête 100 %dms', 'Quête 100 %dms, 50 %fini, 100 %sûr']) {
    const issues = check('100% sure, 50% finished, Quest 100', text);
    assert.match(issues.join(' '), /%d/);
    assert.doesNotMatch(issues.join(' '), /%f/);
    const shared = check('100% sure, 50% saved, Quest 100', text.replace('fini', 'sauvé'));
    assert.deepEqual(shared, issues);
  }
  assert.match(check('Quest {}', 'Quest {0} {{%s}}')[0], /%s/);
  assert.match(check('{} seconds', '{}%lldms')[0], /%lld/);
  assert.match(check('Quest 1', 'Quest 1%lld')[0], /%lld/);
  assert.match(check('Quest {}', 'Quest %s')[0], /%s/);
});

test('rejects mixed argument numbering in either order', () => {
  assert.match(check('{} {}', '{} {1}')[0], /Mixed/);
  assert.match(check('{} {}', '{0} {}')[0], /Mixed/);
});

test('counts nested width and precision arguments', () => {
  assert.deepEqual(check('{:{}.{}f}', '{0:{1}.{2}f}'), []);
  assert.match(check('{}', '{} {:{}}')[0], /unexpected/);
  assert.match(check('{:{}.{}f}', '{:f}')[0], /missing/);
});
