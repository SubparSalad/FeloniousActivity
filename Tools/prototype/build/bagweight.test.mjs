// What the bag in your hand says about its weight (bagWeight in web/words.js): the scale's reading,
// and how far that is from the size it is sold as. No browser and no game core needed.
//
// Usage: node bagweight.test.mjs [web folder]

import { strict as assert } from 'node:assert';
import { resolve } from 'node:path';
import { pathToFileURL } from 'node:url';

const folder = resolve(process.argv[2] || 'Tools/prototype/web');
const { bagWeight } = await import(pathToFileURL(`${folder}/words.js`));

const CASES = [
  [3.5, 3.5, '3.5 g'],
  [3.4, 3.5, '3.4 g'], // a tenth off is a fair bag, either way
  [3.6, 3.5, '3.6 g'],
  [3.1, 3.5, '3.1 g, 0.4 under'],
  [3.3, 3.5, '3.3 g, 0.2 under'],
  [4, 3.5, '4.0 g, 0.5 over'],
  [7.2, 7, '7.2 g, 0.2 over'],
  [28, 28, '28.0 g'],
];
for (const [grams, size, words] of CASES) assert.equal(bagWeight(grams, size, 0.1), words);
console.log(`  ✓ a bag says its weight, and how far it is off (${CASES.length} weights)`);
