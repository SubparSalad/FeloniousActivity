// What the closet draws with lines: the things that lie over or beside its rendered pictures.
// How it looks takes a browser and eyes; this holds what made it look right.
// Run: node Tools/prototype/build/closet.test.mjs

import assert from 'node:assert/strict';
import { createCloset } from '../web/closet.js';

// Just enough of the drawing: each part remembers what was put in it.
function drawing() {
  const parts = {};
  const part = (name) => (parts[name] ??= {
    drawn: 0, html: '', attributes: {},
    set innerHTML(html) { this.drawn += 1; this.html = html; },
    writes: 0,
    getAttribute(key) { return this.attributes[key] ?? null; },
    setAttribute(key, value) { this.writes += 1; this.attributes[key] = value; },
    classList: { contains: () => false, toggle() {} },
  });
  return { part, root: { classList: { toggle() {}, add() {}, remove() {} }, querySelector: (query) => part(/data-part="([^"]+)"/.exec(query)[1]) } };
}

const pot = { planted: true, soil: true, stage: 'Flowering', size: 0.8, heightCm: 60, budFill: 0.5, droop: 0, yellowing: 0, tipBurn: 0, legginess: 0, soilWater: 0.5, maleFlowers: false, malesOpen: 0, waitingForNight: false };
const ui = (lampOn, more = {}) => ({
  view: { closet: { opened: false }, clock: { minute: 480 }, lamp: { on: lampOn, heightCm: 80, gapCm: 40 }, pot: { ...pot, ...more }, seeds: 1, trays: [] },
  page: { held: null }, rules: { lamp: { bestGapCm: 40, burnGapCm: 25 } },
});

const closet = createCloset({});
const { part, root } = drawing();

// The lamp's timer lies over the pictures, so it is dimmed when the lamp is off.
closet.update(root, ui(true));
assert.equal(part('timer').attributes.filter, 'none', 'the timer is drawn as it is by lamp light');
closet.update(root, ui(false));
assert.equal(part('timer').attributes.filter, 'url(#closet-unlit)', 'and dimmed in an unlit closet');
assert.match(closet.build(), /<filter id="closet-unlit"/, 'the drawing has the filter it names');
closet.update(root, ui(true));
assert.equal(part('timer').attributes.filter, 'none', 'the light comes back');
closet.update(root, ui(true));
assert.equal(part('timer').writes, 3, 'and nothing is written while nothing changes');

// The shut door's fade takes what is behind the door away at once. The cable's end is one of those
// things: left with the frame, it showed through the fading door.
const frame = part('frame').html;
const behind = /<g data-inside>[\s\S]*?<\/g>/.exec(frame)[0];
const ends = (markup) => [...markup.matchAll(/<path d="M[^"]*? (-?[\d.]+) (-?[\d.]+)" fill="none"/g)].map((m) => Number(m[1]));
assert.deepEqual(ends(behind), [104], 'the end of the cable goes with what is behind the door');
assert.deepEqual(ends(frame.replace(behind, '')), [96], 'and the rest of it stops where the door starts');

// Male flowers coming, opening or being picked, and a plant left waiting, all draw the plant again.
for (const more of [{ maleFlowers: true }, { maleFlowers: true, malesOpen: 1 }, {}, { waitingForNight: true }]) {
  const before = part('plant').drawn;
  closet.update(root, ui(true, more));
  assert.equal(part('plant').drawn, before + 1, `the plant is drawn again for ${JSON.stringify(more)}`);
}

console.log('the closet\'s drawn parts: all good');
