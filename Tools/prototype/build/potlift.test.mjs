// Lifting the pot (web/parts/potlift.js): its weight says dry, wet or drowned, as the core has the
// pot, and lifting changes nothing in the game.
//
// Usage: node potlift.test.mjs <built web folder> [wasm or js]

import assert from 'node:assert';
import { resolve } from 'node:path';
import { open } from './robot.mjs';
import potlift, { WORDS, heft } from '../web/parts/potlift.js';

const folder = resolve(process.argv[2] || 'Saved/Prototype/web');
const call = await open(folder, process.argv[3] === 'js' ? 'sim-js.mjs' : 'sim.mjs');
const view = {};
const send = (line) => {
  const reply = JSON.parse(call(line));
  Object.assign(view, reply.view);
  return reply;
};
const pour = (enough) => {
  for (let slices = 0; !enough() && slices < 120; slices += 1) { send('pour 100'); send('tick 100'); }
  send('pour end');
};

const toasts = [];
const part = potlift({ view, toast: (words) => toasts.push(words), game: {} });
const scene = part.scenes.closet({ update() {}, things: () => [] });
const lifts = (page = {}) => scene.things({ view, page }).filter((thing) => thing.id === 'lift');

call('rules');
send('new 1 careful');
send('closet');
assert.equal(heft(view.pot), null, 'no soil: nothing to lift');
assert.equal(lifts().length, 0);

send('soil');
send('seed');
assert.equal(lifts().length, 1, 'a filled pot can be lifted');
assert.equal(lifts({ held: 'can' }).length, 0, 'not with full hands');

// Dry: left alone until the soil is pale.
for (let second = 0; view.pot.soilLook !== 'pale'; second += 1) {
  assert.ok(second < 3000, 'the soil never dried');
  send('tick 1000');
}
assert.equal(heft(view.pot), 'light');
const before = call('log');
part.game.liftPot();
assert.equal(toasts.at(-1), WORDS.light);
assert.equal(call('log'), before, 'lifting is not a move the game hears of');

// Watered.
pour(() => view.pot.soilWater >= 0.7);
assert.equal(heft(view.pot), 'heavy', `a watered pot (${view.pot.soilWater})`);
part.game.liftPot();
assert.equal(toasts.at(-1), WORDS.heavy);

// Drowned: filled to overflowing, day after day, until the roots sit in it.
for (let day = 0; !view.pot.rootsSoaked; day += 1) {
  assert.ok(day < 5, 'the roots never drowned');
  pour(() => view.pot.dripping);
  send('sleep');
  send('wake');
}
assert.equal(heft(view.pot), 'drowned');
part.game.liftPot();
assert.equal(toasts.at(-1), WORDS.drowned);

assert.equal(heft({ ...view.pot, stage: 'Dead' }), null, 'a dead plant is cleared, not lifted');
console.log('Lifting the pot: light when dry, heavy when watered, waterlogged when drowned.');
