// Two and three pots in the closet, as the page has them (web/pots.js, web/closet.js): each pot is its own thing to
// tap, the screens are shown the pot last touched, and a command about a pot names that one.
// The rules of the two pots are the core's (pots.test.mjs).
//
// Usage: node twopots.test.mjs <built web folder> [wasm or js]

import assert from 'node:assert/strict';
import { resolve } from 'node:path';
import { open } from './robot.mjs';
import { createCloset } from '../web/closet.js';
import { crowded, focused, gapOf, namingThePot, potDx, potsOf, secondPlanted, tallestCm } from '../web/pots.js';
import { seen } from '../web/friends/seen.js';

const folder = resolve(process.argv[2] || 'Saved/Prototype/web');
const call = await open(folder, process.argv[3] === 'js' ? 'sim-js.mjs' : 'sim.mjs');

let whole = {};
let inHand = 'Pot1';
const send = (line) => {
  const reply = JSON.parse(call(line));
  assert.notEqual(reply.ok, false, `${line}: ${reply.why}`);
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

// Two places to tap, side by side, that don't meet. Each keeps its own id, and the one in hand also answers
// to 'pot', which other screens look for.
const [first, second] = pots();
assert.deepEqual([first.name, second.name, first.id, second.id], ['Pot 1', 'Pot 2', 'pot-Pot1', 'pot-Pot2']);
assert.deepEqual([first.alias, second.alias], ['pot', undefined]);
assert.ok(second.box[0] + second.box[2] <= first.box[0], `the second pot stands clear on the left (${second.box} and ${first.box})`);

// Soil into the second pot: that one is filled, and it is the pot in hand now.
tap('Pot 2', 'soil');
assert.equal(inHand, 'Pot2');
assert.deepEqual(potsOf(whole).map((one) => one.pot.soil), [false, true]);
assert.equal(view().pot.soil, true);
assert.deepEqual(pots().map((thing) => [thing.id, thing.alias]), [['pot-Pot1', undefined], ['pot-Pot2', 'pot']]);

// With one pot still empty, the bag is still worth picking up.
assert.equal(things().find((thing) => thing.id === 'soil').reason, '');
tap('Pot 1', 'soil');
assert.notEqual(things().find((thing) => thing.id === 'soil').reason, '', 'and not once both are full');

// A seed in the second: the first stays empty, and a tap on it only makes it the pot in hand.
tap('Pot 2', 'seeds');
assert.deepEqual(potsOf(whole).map((one) => one.pot.planted), [false, true]);
inHand = 'Pot2';
// (The room only says why on a tap, and calls this as it does.)
const idle = things().find((thing) => thing.name === 'Pot 1');
assert.ok(idle.reason, 'nothing to do to an empty pot with empty hands');
idle.onRefused();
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

// A friend who has the can or the scissors: both pots say so.
const shared = seen({ ...whole, room: { can: 2, trim: 2, players: [1, 2], asleep: [] } }, 1);
assert.equal(whole.pots[1].can.pour, '');
assert.equal(shared.pots[1].can.pour, 'Taken');
assert.ok(shared.pots.every((one) => one.can.cut && one.can.pour), 'nothing reads as free');

// One pot again: the page is told the lists are gone, and the trim part names no pot.
inHand = 'Pot1';
send('new 6 P1');
assert.deepEqual([whole.pots, whole.lamps, whole.trim.pot ?? null], [null, null, null]);

// Three pots: the third stands where the shelf and box did, so what was on them is on the floor, clear of
// every pot. The words about the outer pots are said when the second plant goes in.
send('new 7 P1');
send('closet');
send('sandbox');
const none = view();
send('own Pot_11L 2');
inHand = 'Pot1';
const three = pots();
assert.equal(three.length, 3);
const apart = (a, b) => a[0] + a[2] <= b[0] || b[0] + b[2] <= a[0] || a[1] + a[3] <= b[1] || b[1] + b[3] <= a[1];
for (const [i, one] of three.entries()) for (const other of three.slice(i + 1)) assert.ok(apart(one.box, other.box), `${one.name} and ${other.name} stand apart`);
for (const id of ['soil', 'seeds', 'stash', 'lamp']) {
  const thing = things().find((each) => each.id === id);
  for (const one of three) assert.ok(apart(thing.box, one.box), `${id} is clear of ${one.name} (${thing.box} and ${one.box})`);
}
act('soil');
act('seed');
const one = view();
assert.equal(secondPlanted(none, one), false, 'one plant says nothing');
inHand = 'Pot2';
act('soil');
act('seed');
assert.equal(secondPlanted(one, view()), true, 'the second one says it');
assert.equal(secondPlanted(view(), view()), false, 'and only as it goes in');
assert.equal(secondPlanted({ phase: 'title' }, view()), false, 'not for a saved run being opened');

// A second lamp: two things to drag, side by side, each sending its own height. `view.lamp` is the one in hand.
send('own Lamp_GC75 1');
assert.deepEqual(whole.lamps.map((one) => one.key), ['Lamp1', 'Lamp2']);
assert.ok(crowded(view()), 'the pictures of a pair light no corner, so its things are on the floor');
const hung = () => whole.lamps.map((one) => Math.round(one.heightCm));
const lamps = () => things().filter((thing) => thing.mode === 'drag');
assert.deepEqual(lamps().map((thing) => [thing.id, thing.name]), [['lamp', 'Left lamp'], ['lamp2', 'Right lamp']]);
const [left, right] = lamps();
assert.ok(apart(left.box, right.box), `the two lamps are two places to touch (${left.box} and ${right.box})`);
assert.equal(right.shared, true, 'one chip does for both');
const before = hung();
send(`lamp ${before[1] + 10} Lamp2`);
send('lamp end');
assert.deepEqual(hung(), [before[0], before[1] + 10], 'only the lamp that was moved moved');
const hand = focused(whole, inHand, 'Lamp2');
assert.equal(hand.lamp.heightCm, whole.lamps[1].heightCm);
assert.equal(hand.lampDx, potDx(whole.lamps[1]));
assert.ok(Math.abs(hand.lamp.gapCm - Math.max(0, hand.lamp.heightCm - tallestCm(view()))) < 0.01, 'its distance is to the tallest plant');
// A plant that has grown past the left lamp is still measured from the right one.
assert.equal(gapOf({ pot: { planted: true, heightCm: 70 }, lamp: { heightCm: 53, gapCm: 0 } }, { heightCm: 95 }), 25);
assert.equal(gapOf({ pot: { planted: true, heightCm: 2.3 } }, { heightCm: 32.3 }), 30);

console.log(`two and three pots and two lamps on the page: all good (${done.length} taps)`);
