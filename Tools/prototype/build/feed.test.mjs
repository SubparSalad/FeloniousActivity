// Plant food (web/parts/feed.js over the core's 'feed'): a capful goes into the can and in with the next
// pour, and never to a seedling: fresh soil feeds it already, so a capful burns its leaf tips.
//
// Usage: node feed.test.mjs <built web folder> [wasm or js]

import assert from 'node:assert';
import { resolve } from 'node:path';
import { open } from './robot.mjs';
import { createCloset } from '../web/closet.js';
import feedPart from '../web/parts/feed.js';

const folder = resolve(process.argv[2] || 'Saved/Prototype/web');
const engine = process.argv[3] === 'js' ? 'js' : '';

// A week on one pot. fed is asked at each watering whether this can gets a capful.
async function grow(fed) {
  const call = await open(folder, engine ? 'sim-js.mjs' : 'sim.mjs');
  const view = {};
  const send = (line) => {
    const reply = JSON.parse(call(line));
    Object.assign(view, reply.view);
    return reply;
  };
  call('rules');
  send('new 1 careful');
  send('closet');
  return { view, send, call, water(capful) {
    if (capful) assert.equal(send('feed').ok, true);
    for (let slices = 0; view.pot.soilWater < 0.6 && slices < 60; slices += 1) { send('pour 100'); send('tick 100'); }
    send('pour end');
  } };
}

const until = (game, done, what) => {
  for (let second = 0; !done(); second += 1) {
    assert.ok(second < 3000, `never came: ${what}`);
    if (game.view.pot.soilWater < 0.3) game.water(false);
    game.send('tick 1000');
  }
};

// The highest the tips burn while the plant is a seedling. 'seed' puts a capful in with the first
// watering, 'seedling' with one after it has sprouted.
async function youngPlant(...capfuls) {
  const game = await grow();
  assert.equal(game.view.pot.feeding, true, 'the bottle is in play');
  assert.equal(game.view.can.feed, 'NothingPlanted');
  game.send('soil');
  game.send('seed');
  game.water(capfuls.includes('seed'));
  until(game, () => game.view.pot.stage === 'Seedling', 'a seedling');
  if (capfuls.includes('seedling')) {
    assert.equal(game.send('feed').ok, true);
    assert.equal(game.view.pot.capful, true);
    assert.deepEqual([game.send('feed').ok, game.view.can.feed], [false, 'CapfulInCan']);
  }
  for (let slices = 0; game.view.pot.soilWater < 0.75 && slices < 60; slices += 1) { game.send('pour 100'); game.send('tick 100'); }
  game.send('pour end');
  assert.equal(game.view.pot.capful, false, 'the capful went in with the water');
  assert.equal((game.call('log').match(/capfuls=1/g) || []).length, capfuls.length, 'the log says what went in');
  let worst = 0;
  for (let second = 0; second < 2000 && game.view.pot.stage === 'Seedling'; second += 1) {
    if (game.view.pot.soilWater < 0.3) game.water(false);
    game.send('tick 1000');
    worst = Math.max(worst, game.view.pot.tipBurn);
  }
  return worst;
}

const plain = await youngPlant();
const once = await youngPlant('seedling');
const twice = await youngPlant('seed', 'seedling');
assert.equal(plain, 0, 'fresh soil feeds a young plant by itself');
assert.ok(once > 0.01, `one capful marks a seedling's tips (${once})`);
assert.ok(twice > 0.1 && twice > once, `two capfuls burn them (${twice})`);
// The bottle is a flat drawing over the closet's pictures, so their dark doesn't reach it: with the
// lamp off it is dimmed like the timer, by a filter the closet's own drawing holds.
const drawing = createCloset({}).build(); // before the pretend page: with one, the closet asks for its pictures
globalThis.document = { createElement: () => ({}), head: { appendChild() {} } };
const node = { attributes: {}, writes: 0,
  getAttribute(key) { return this.attributes[key] ?? null; },
  setAttribute(key, value) { this.writes += 1; this.attributes[key] = value; } };
// Only the bottle's part of the update is under test: the closet's own is in closet.test.mjs.
const scene = feedPart({}).scenes.closet({ update() {} });
const root = { querySelector: () => node };
const lamp = (on) => ({ view: { closet: { opened: true }, lamp: { on }, pot: { feeding: true } }, page: { held: null } });
scene.update(root, lamp(true));
assert.equal(node.attributes.filter, 'none', 'the bottle is drawn as it is by lamp light');
scene.update(root, lamp(false));
assert.equal(node.attributes.filter, 'url(#closet-unlit)', 'and dimmed in an unlit closet');
assert.match(drawing, /<filter id="closet-unlit"/, 'the drawing has the filter it names');
scene.update(root, lamp(false));
assert.equal(node.writes, 2, 'and nothing is written while nothing changes');
scene.update(root, lamp(true));
assert.equal(node.attributes.filter, 'none', 'the light comes back');

console.log(`Plant food: a capful goes in with the next pour; a fed seedling burns (one capful ${once.toFixed(2)}, two ${twice.toFixed(2)}, none ${plain}).`);
