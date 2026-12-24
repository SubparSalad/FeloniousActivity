// The page's parts (web/registry.js): a new screen or feature is a file in web/parts/, listed
// when the page is built (parts.py), and main.js reads it through this.
//
// Usage: node registry.test.mjs <built web folder>

import { strict as assert } from 'node:assert';
import { readdirSync, readFileSync } from 'node:fs';
import { join, resolve } from 'node:path';
import { pathToFileURL } from 'node:url';

const folder = resolve(process.argv[2] || 'Saved/Prototype/web');
const { createParts } = await import(pathToFileURL(join(folder, 'registry.js')).href);
const check = (what, run) => { run(); console.log(`  ✓ ${what}`); };

check('the built page lists every file in parts/, and no other', () => {
  const listed = [...readFileSync(join(folder, 'parts.js'), 'utf8').matchAll(/from '\.\/parts\/([^']+)'/g)].map((found) => found[1]);
  assert.deepEqual(listed, readdirSync(join(folder, 'parts')).filter((name) => name.endsWith('.js')).sort());
});

check('two parts add to the same place, and hear the same cue', () => {
  const heard = [];
  const made = createParts([
    () => ({ screens: { a: 1 }, scenes: { bed: (scene) => ({ ...scene, n: scene.n + 1 }) }, cues: { Knock: () => heard.push('first') } }),
    () => ({ screens: { b: 2 }, scenes: { bed: (scene) => ({ ...scene, n: scene.n * 10 }) }, cues: { Knock: () => heard.push('second') } }),
  ], {});
  assert.deepEqual(made.claimed('screens'), { a: 1, b: 2 });
  made.cue({ cue: 'Knock' });
  made.cue({ cue: 'Unheard' });
  assert.deepEqual(heard, ['first', 'second']);
  assert.equal(made.scene({ id: 'bed', n: 1 }).n, 20);
  assert.equal(made.scene({ id: 'door', n: 1 }).n, 1);
});

check('the first part with an answer gives it, and a part with nothing to say is passed by', () => {
  const made = createParts([() => ({}), () => ({ front: () => null }), () => ({ front: () => 'age' }), () => ({ front: () => 'late' })], {});
  assert.equal(made.ask('front'), 'age');
  assert.equal(made.ask('wants', {}), null);
});

check('two parts can’t claim one name, nor one the page already has', () => {
  const made = createParts([() => ({ game: { feed() {} } }), () => ({ game: { feed() {} } })], {});
  assert.throws(() => made.claimed('game'), /Two parts claim the game "feed"/);
  assert.throws(() => createParts([() => ({ screens: { phone: 1 } })], {}).claimed('screens', ['phone']), /"phone"/);
});
