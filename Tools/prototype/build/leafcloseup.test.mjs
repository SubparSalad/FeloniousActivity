// The close look at one leaf (web/parts/leafcloseup.js): it shows the signs the rules give the plant,
// and tapping for it never takes a tap away from the pot, the lamp or the harvest.
//
// Usage: node leafcloseup.test.mjs <built web folder> [wasm or js]

import assert from 'node:assert';
import { resolve } from 'node:path';
import { open } from './robot.mjs';
import { createCloset } from '../web/closet.js';
import leafPart, { hasLeaves, leafLook } from '../web/parts/leafcloseup.js';

const folder = resolve(process.argv[2] || 'Saved/Prototype/web');
const engine = process.argv[3] === 'js' ? 'js' : '';

const call = await open(folder, engine ? 'sim-js.mjs' : 'sim.mjs');
const view = {};
const send = (line) => Object.assign(view, JSON.parse(call(line)).view);
const titles = (pot = view.pot) => leafLook(pot).lines.map(([title]) => title);
const until = (done, what, also) => {
  for (let second = 0; !done(); second += 1) {
    assert.ok(second < 3000, `never came: ${what}`);
    also?.();
    send('tick 1000');
  }
};
const water = (to = 0.6) => {
  for (let slices = 0; view.pot.soilWater < to && slices < 80; slices += 1) { send('pour 100'); send('tick 100'); }
  send('pour end');
};

call('rules');
send('new 1 careful');
send('closet');
assert.equal(hasLeaves(view.pot), false, 'an empty pot has no leaves');
send('soil');
send('seed');
water();
assert.equal(hasLeaves(view.pot), false, 'a seed in the soil has none yet');
until(() => view.pot.stage === 'Seedling', 'a seedling');
assert.deepEqual(titles(), ['Healthy'], 'a fresh seedling is healthy');
assert.equal(leafLook(view.pot).leaf.young, true, 'and has a seedling\'s leaf');
water(1.2);
until(() => view.pot.droop >= 0.1, 'a drooping plant');
assert.ok(titles().includes('Drooping'), 'a drowned pot droops');
assert.match(leafLook(view.pot).lines[0][1], /The soil is soaked now/);
assert.match(leafLook({ ...view.pot, rootsSoaked: false, soilLook: 'pale' }).lines[0][1], /The soil is dry now/);

// Each sign, as the view sends it.
const plant = { planted: true, stage: 'Vegetative', droop: 0, yellowing: 0, tipBurn: 0, soilLook: 'dark', feeding: true };
assert.deepEqual(titles(plant), ['Healthy']);
assert.deepEqual(titles({ ...plant, droop: 0.4, yellowing: 0.4, tipBurn: 0.4 }), ['Drooping', 'Pale', 'Burnt tips']);
assert.match(leafLook({ ...plant, tipBurn: 0.4 }).lines[0][1], /Too much food/);
assert.doesNotMatch(leafLook({ ...plant, tipBurn: 0.4, feeding: false }).lines[0][1], /food/, 'no bottle, no overfeeding');
assert.equal(leafLook(plant).joint, false);
assert.equal(leafLook({ ...plant, waitingForNight: true }).joint, true);
assert.deepEqual(titles({ ...plant, waitingForNight: true }), ['Healthy', 'Two white hairs']);
assert.equal(hasLeaves({ ...plant, stage: 'Dead' }), false);

// Where the tap goes, over the real closet's own things.
const closet = createCloset({});
globalThis.document = { createElement: () => ({}), head: { appendChild() {} } };
const scene = leafPart({ game: {} }).scenes.closet(closet);
const overlaps = ([x, y, w, h], [a, b, c, d]) => x < a + c && a < x + w && y < b + d && b < y + h;
const uiFor = (pot, heightCm = 60, page = {}) => ({
  view: { closet: { opened: true }, lamp: { heightCm, on: true }, trays: [], can: {}, clock: { day: 1 }, pot: { ...view.pot, ...plant, soil: true, ...pot } },
  page,
});
// The closet widens a small thing to 44 screen pixels (room.js). On a 320 by 568 phone that is:
const FINGER = 52;
const widened = ([x, y, w, h]) => [x - Math.max(0, (FINGER - w) / 2), y - Math.max(0, (FINGER - h) / 2), Math.max(w, FINGER), Math.max(h, FINGER)];
let onPlant = 0;
for (const heightCm of [30, 45, 60, 90, 120]) {
  for (let tall = 2; tall <= 110; tall += 4) {
    for (const harvest of ['no', 'early', 'ready', 'late']) {
      const things = scene.things(uiFor({ heightCm: tall, harvest }, heightCm));
      const leaf = things.find((t) => t.id === 'leaf');
      assert.ok(leaf, 'there is always somewhere to tap');
      for (const other of things) {
        if (other !== leaf) assert.ok(!overlaps(widened(leaf.box), widened(other.box)), `lamp at ${heightCm}, plant ${tall}, ${harvest}: over the ${other.id}`);
      }
      if (harvest !== 'no') assert.ok(leaf.box[0] >= 252, 'the whole plant stays the harvest\'s');
      else if (leaf.box[0] < 200) onPlant += 1;
    }
  }
}
assert.ok(onPlant > 0, 'a plant with room over it is tapped itself');
const tapped = (pot, page) => scene.things(uiFor(pot, 60, page)).some((t) => t.id === 'leaf');
assert.equal(tapped({ heightCm: 20, harvest: 'no' }, { held: 'can' }), false, 'not with the can in hand');
assert.equal(tapped({ planted: false, stage: '' }), false, 'not on an empty pot');
assert.equal(tapped({ stage: 'Dead' }), false, 'not on a dead plant');

console.log('The close look at a leaf: shows droop, pale, burnt tips and the white hairs, and takes no other tap.');
