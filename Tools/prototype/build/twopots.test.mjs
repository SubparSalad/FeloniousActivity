// Two pots in the closet, as the page has them (web/pots.js, web/closet.js): each pot is its own thing to
// tap, the screens are shown the pot last touched, and a command about a pot names that one.
// The rules of the two pots are the core's (pots.test.mjs).
//
// Usage: node twopots.test.mjs <built web folder> [wasm or js]

import assert from 'node:assert/strict';
import { resolve } from 'node:path';
import { open } from './robot.mjs';
import { createCloset } from '../web/closet.js';
import { focused, namingThePot, potsOf, tallestCm } from '../web/pots.js';

const folder = resolve(process.argv[2] || 'Saved/Prototype/web');
const call = await open(folder, process.argv[3] === 'js' ? 'sim-js.mjs' : 'sim.mjs');

let whole = {};
let inHand = 'Pot1';
const send = (line) => {
  const reply = JSON.parse(call(line));
  assert.ok(!reply.refused, `${line}: ${reply.refused}`);
  whole = { ...whole, ...reply.view };
};
const view = () => focused(whole, inHand);
const act = (command) => send(namingThePot(command, view()));

const rules = JSON.parse(call('rules'));
send('new 5 P1');

// One pot: the core's own view, and commands as they always were.
assert.equal(view(), whole);
assert.equal(namingThePot('soil', view()), 'soil');
assert.deepEqual(potsOf(whole).map((one) => one.key), ['Pot1']);

send('closet');
send('sandbox');
send('own Pot_11L 1');
assert.deepEqual(potsOf(whole).map((one) => one.key), ['Pot1', 'Pot2']);

const done = [];
const closet = createCloset({
  focusPot: (key) => { inHand = key; },
  fillPot: () => act('soil'),
  plantSeed: () => act('seed'),
});
const things = (held = null) => closet.things({ view: view(), page: { held, canAt: 'table' }, rules });
const pots = (held) => things(held).filter((thing) => thing.name.startsWith('Pot') || thing.name.startsWith('Plant '));
const tap = (name, held) => { const thing = things(held).find((each) => each.name === name); assert.equal(thing.reason || '', '', `${name} can be tapped`); thing.onTap(); done.push(name); };

// Two places to tap, side by side, that don't meet. The one in hand is the one other screens look for.
const [first, second] = pots();
assert.deepEqual([first.name, second.name, first.id, second.id], ['Pot 1', 'Pot 2', 'pot', 'pot-Pot2']);
assert.ok(second.box[0] + second.box[2] <= first.box[0], `the second pot stands clear on the left (${second.box} and ${first.box})`);

// Soil into the second pot: that one is filled, and it is the pot in hand now.
tap('Pot 2', 'soil');
assert.equal(inHand, 'Pot2');
assert.deepEqual(potsOf(whole).map((one) => one.pot.soil), [false, true]);
assert.equal(view().pot.soil, true);
assert.deepEqual(pots().map((thing) => thing.id), ['pot-Pot1', 'pot']);

// With one pot still empty, the bag is still worth picking up.
assert.equal(things().find((thing) => thing.id === 'soil').reason, '');
tap('Pot 1', 'soil');
assert.notEqual(things().find((thing) => thing.id === 'soil').reason, '', 'and not once both are full');

// A seed in the second: the first stays empty, and a tap on it only makes it the pot in hand.
tap('Pot 2', 'seeds');
assert.deepEqual(potsOf(whole).map((one) => one.pot.planted), [false, true]);
inHand = 'Pot2';
things().find((thing) => thing.name === 'Pot 1').onTap();
assert.equal(inHand, 'Pot1');
assert.equal(view().pot.planted, false);
assert.equal(tallestCm(view()), potsOf(whole)[1].pot.heightCm, 'the lamp keeps clear of the tallest plant, in either pot');

// Commands about a pot name the one in hand; the rest, and ones that name a pot, are left alone.
for (const [command, sent] of [['soil', 'soil Pot1'], ['seed Maui', 'seed Maui Pot1'], ['pour 100', 'pour 100 Pot1'], ['pour end', 'pour end'], ['cut Pot2', 'cut Pot2'], ['closet', 'closet'], ['lamp 80', 'lamp 80'], ['jar', 'jar']]) {
  assert.equal(namingThePot(command, view()), sent, command);
}

// The can stands left of both pots, where neither is.
const can = closet.things({ view: view(), page: { held: null, canAt: 'closet' }, rules }).find((thing) => thing.id === 'can');
assert.ok(can.box[0] + can.box[2] <= pots()[1].box[0] + 6, `the can stands clear of the second pot (${can.box})`);

console.log(`two pots on the page: all good (${done.length} taps)`);
