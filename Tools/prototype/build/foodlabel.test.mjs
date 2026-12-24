// The plant food's label (web/parts/foodlabel.js): "Read label" on the bottle's card opens the
// bottle up close, under the brand the shop sells it by, and Done goes back.
//
// Usage: node foodlabel.test.mjs <built web folder>

import assert from 'node:assert';
import { readFileSync } from 'node:fs';
import { resolve } from 'node:path';
import { pathToFileURL } from 'node:url';

const folder = resolve(process.argv[2] || 'Saved/Prototype/web');
const load = (file) => import(pathToFileURL(`${folder}/${file}`));
const { default: feedPart } = await load('parts/feed.js');
const { default: labelPart, LABEL } = await load('parts/foodlabel.js');

// Enough of a page for the two parts: nodes that keep what is written into them.
const node = () => {
  const found = {};
  const heard = {};
  return {
    found,
    heard,
    innerHTML: '',
    addEventListener(name, fn) { heard[name] = fn; },
    querySelector(selector) { found[selector] ??= node(); return found[selector]; },
  };
};
globalThis.document = { createElement: node, head: { appendChild() {} } };

const did = [];
const app = {
  view: { pot: { planted: true, capful: false, stage: 'Vegetative' } },
  page: { held: 'food' },
  room: { spot: 'closet' },
  game: { open: (name) => did.push(`open ${name}`), back: () => did.push('back') },
  sound: { play() {} },
};
const feed = feedPart(app);
const label = labelPart(app);

// The button is on the bottle's card in the closet, and it is never switched off: a label can
// be read with nothing planted, and with a capful already in the can.
assert.match(feed.hand().html, /data-act="foodlabel">Read label</);
app.view.pot = { planted: false, capful: false };
assert.match(feed.hand().html, /data-act="foodlabel">Read label</);
label.acts.foodlabel();
assert.deepEqual(did, ['open foodlabel']);

const screen = label.screens.foodlabel;
assert.equal(screen.region, 'full');
assert.ok(screen.pauses && screen.escapes, 'reading takes no game time, and Escape puts it down');
await screen.opened();
assert.match(screen.el.found['.foodlabel-bottle'].innerHTML, /^<svg viewBox="0 0 360 340">/, 'the bottle is drawn');
for (const [name, words] of LABEL.lines) {
  assert.ok(screen.el.innerHTML.includes(name) && screen.el.innerHTML.includes(words), `the label says "${name}"`);
}
screen.el.heard.click({ target: { closest: () => ({}) } });
assert.deepEqual(did, ['open foodlabel', 'back'], 'Done goes back');

// The brand is the one the shop sells plant food by, and it is one of the game's own.
const table = (file) => readFileSync(new URL(`../../../Data/${file}`, import.meta.url), 'utf8').split('\n');
const food = table('Growing/DT_Equipment.csv').find((row) => row.startsWith('Food_Plant,')).split(',');
assert.equal(LABEL.brand, food[4]);
assert.equal(LABEL.product, food[3]);
assert.ok(table('World/DT_Brands.csv').some((row) => row.startsWith(`${LABEL.brand},`) && row.includes(LABEL.slogan)), 'the brand and its slogan are in DT_Brands');

console.log('Food label: read from the bottle’s card, under the shop’s own brand.');
