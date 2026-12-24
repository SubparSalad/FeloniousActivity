// Two robots play one run at once, through every row of the two tables in
// docs/multiplayer.md ("Who owns what" and "Doing things at the same time"). The rules
// answer here; nothing is drawn and there is no room. A line says whose it is:
// "as 2 pour 250" is player 2 pouring.
//
// Usage: node seats.test.mjs <built web folder>

import { pathToFileURL } from 'node:url';
import { resolve } from 'node:path';
import assert from 'node:assert/strict';

const folder = resolve(process.argv[2] || 'Saved/Prototype/web');
const { loadCore } = await import(pathToFileURL(`${folder}/core.js`));
const core = await loadCore();
const awayMs = core.rules.tuning.AwayCountsAsleepMinutes * 60000;

const view = () => core.view();
const room = () => core.view().room;
const does = (line, why = '') => {
  const reply = core.send(line);
  assert.equal(reply.why, why, `"${line}" answered "${reply.why}", not "${why}"`);
  return reply;
};
const tick = (ms) => { for (let left = ms; left > 0; left -= 1000) core.tick(Math.min(left, 1000)); };
// Time passes while the named players keep doing something, so they are not idle.
const busy = (ms, ...seats) => {
  for (let left = ms; left > 0; left -= 30000) {
    tick(Math.min(left, 30000));
    for (const seat of seats) core.send(`as ${seat} getup`);
  }
};
const night = () => {
  core.send('as 1 sleep');
  core.send('as 2 sleep');
  assert.equal(view().phase, 'summary', 'both lay down and no night passed');
  does('as 2 wake');
};

let failed = 0;
function row(what, test) {
  try {
    test();
    console.log(`  ✓ ${what}`);
  } catch (error) {
    failed += 1;
    console.log(`  ✗ ${what}\n      ${String(error.message).split('\n').slice(0, 8).join('\n      ')}`);
  }
}

console.log('Two players in one run:');

row('a game alone says nothing about a room', () => {
  core.newGame({ seed: 7, tester: 'P1' });
  assert.equal(view().room, undefined);
  does('closet');
  assert.equal(view().room, undefined);
});

row('a seat is one of four, and only somebody in the room has a command', () => {
  does('as 2 closet', 'NotInRoom');
  does('as 9 closet', 'NotInRoom');
  does('join 5', 'BadNumber');
  does('join 1');
  does('join 2');
  assert.deepEqual(room().players, [1, 2]);
  for (const line of ['as 2 new 1', 'as 2 resume x', 'as 2 tick 1000', 'as 2 join 3', 'as 2 leave 1', 'as 2 as 1 closet', 'as 2']) does(line, 'NotForSeat');
});

row('the first to pour holds the can, and what others do doesn\'t end the pour', () => {
  does('as 1 closet');
  does('as 1 soil');
  does('as 2 seed');
  does('as 1 pour 250');
  assert.equal(room().can, 1);
  does('as 2 pour 250', 'Taken');
  does('as 2 closet');
  core.send('as 2 stash'); // whatever it answers
  assert.equal(room().can, 1, 'somebody else ended the pour');
  does('as 1 pour 250');
  does('as 1 pour end');
  assert.equal(room().can, 0);
  does('as 2 pour 250');
  does('as 2 phone'); // looking is not doing: the can stays up
  does('as 2 look');
  assert.equal(room().can, 2);
  does('as 2 closet'); // doing something else puts your own can down
  assert.equal(room().can, 0);
});

row('the lamp\'s chain is one player\'s until they let go', () => {
  does('as 2 lamp 55.0');
  assert.equal(room().lamp, 2);
  does('as 1 lamp 60.0', 'Taken');
  does('as 1 pour 250'); // the can is another thing
  does('as 1 pour end');
  does('as 2 lamp end');
  assert.equal(room().lamp, 0);
  does('as 1 lamp 60.0');
  does('as 1 lamp end');
});

row('the scale is one player\'s until the bag is sealed or they walk off', () => {
  does('as 1 size Gram');
  does('as 1 add pinch');
  assert.equal(room().scale, 1);
  for (const line of ['as 2 add pinch', 'as 2 take crumb', 'as 2 size Quarter', 'as 2 tray Tray1', 'as 2 seal']) does(line, 'Taken');
  const reading = view().scale.reading;
  does('as 1 phone');
  assert.equal(room().scale, 1, 'a look at the phone gave the scale away');
  does('as 2 letgo scale'); // only your own
  assert.equal(room().scale, 1);
  does('as 1 letgo scale'); // stepping away
  assert.equal(room().scale, 0);
  assert.equal(view().scale.reading, reading, 'the buds left the pan');
  does('as 2 add pinch');
  assert.equal(room().scale, 2);
  const bags = view().bags.length;
  does('as 2 seal');
  assert.equal(view().bags.length, bags + 1);
  assert.equal(room().scale, 0);
});

row('the price is the crew\'s: the last one set stands, and it says who set it', () => {
  does('as 2 price 1200');
  assert.equal(room().priceBy, 2);
  does('as 1 price 1100');
  assert.equal(room().priceBy, 1);
  assert.equal(view().phone.priceCents, 1100);
});

row('one shared inbox: the first answer to an order stands', () => {
  for (let i = 0; i < 900 && !view().orders.length; i += 1) busy(1000, 1, 2);
  assert.ok(view().orders.length, 'no order came in');
  const { id } = view().orders[0];
  does(`as 1 accept ${id}`);
  const second = core.send(`as 2 decline ${id}`);
  assert.equal(second.ok, false, 'the second answer was taken too');
  assert.equal(view().orders[0].status, 'Accepted');
});

row('the door is one player\'s until they turn away from it', () => {
  does('as 1 door open');
  assert.equal(room().door, 1);
  does('as 2 door close', 'Taken');
  does('as 2 offer 1', 'Taken');
  does('as 1 count'); // the jar is by the door
  assert.equal(room().door, 1);
  does('as 1 letgo door');
  assert.equal(room().door, 0);
  assert.equal(view().door.open, true);
  does('as 2 door close');
  assert.equal(view().door.open, false);
});

row('the night passes when everybody has lain down, and doing anything gets you up', () => {
  does('as 1 sleep');
  assert.equal(view().phase, 'awake');
  assert.deepEqual(room().asleep, [1]);
  does('as 1 closet');
  assert.deepEqual(room().asleep, []);
  does('as 2 sleep');
  core.send('as 2 read Lenny'); // reading in bed
  assert.deepEqual(room().asleep, [2]);
  does('as 2 getup');
  assert.deepEqual(room().asleep, []);
  night();
  assert.deepEqual(room().asleep, []);
});

row('a player who has done nothing for a while doesn\'t hold up the night', () => {
  busy(awayMs, 1); // player 2 walked off
  assert.deepEqual(room().asleep, [2]);
  assert.equal(view().phase, 'awake', 'nobody had lain down');
  does('as 1 sleep');
  assert.equal(view().phase, 'summary');
  does('wake');
});

row('a player who walked off lets go of what they held', () => {
  does('as 2 add pinch');
  assert.equal(room().scale, 2);
  busy(awayMs, 1);
  assert.equal(room().scale, 0);
  core.send('as 2 phone'); // back
});

row('a player who leaves lets go, and the others stop waiting for them', () => {
  does('as 2 add pinch');
  does('as 2 take crumb');
  does('leave 2');
  assert.equal(room().scale, 0);
  assert.deepEqual(room().players, [1]);
  does('as 2 add pinch', 'NotInRoom');
  does('join 2');
  does('as 1 sleep');
  assert.equal(view().phase, 'awake');
  does('leave 2');
  assert.equal(view().phase, 'awake', 'a reload would have been slept through');
  tick(core.rules.tuning.LeftStillCountsSeconds * 1000);
  assert.equal(view().phase, 'summary', 'the one still here was already lying down');
  does('wake');
  does('join 2');
});

row('the trim is the player\'s who cut, and everybody else carries on', () => {
  for (let day = 0; day < 40 && view().pot.harvest !== 'ready'; day += 1) {
    if (view().pot.soilLook === 'pale') {
      for (let i = 0; i < 30 && view().pot.soilWater < 0.6; i += 1) core.send('as 1 pour 250');
      core.send('as 1 pour end');
    }
    night();
  }
  assert.equal(view().pot.harvest, 'ready', 'the plant never ripened');
  does('as 1 cut');
  assert.equal(room().trim, 1);
  assert.equal(view().trim.open, true);
  does('as 2 cut', 'Taken');
  does('as 2 trim cancel', 'Taken');
  does('as 1 closet', 'TrimFirst');
  does('as 2 closet');
  does('as 2 phone');
  does('as 2 pour 250'); // still pouring as the plant is cut
  tick(30000);
  const trays = view().trays.length;
  does('as 1 trim 9 8', 'BadNumber');
  does('as 2 pour 250');
  does('as 1 trim 8 8');
  assert.equal(room().trim, 0);
  assert.equal(room().can, 0, 'the can stayed up over an empty pot');
  assert.equal(view().trays.length, trays + 1);
});

row('the naming box is the sealer\'s, and everybody else carries on', () => {
  const own = view().trays.findLast((tray) => tray.kind !== 'stash'); // not the Plumber's branch
  assert.ok(own, 'no tray of our own harvest');
  // Buds come off wet: hung on the line until the stems snap, and taken down.
  const branches = () => view().drying.line.branches;
  const ids = branches().filter((branch) => branch.place === 'basket').map((branch) => branch.id);
  ids.forEach((id, i) => does(`as 2 clip ${id} line ${i * 220}`));
  for (let i = 0; i < 4 && branches().some((branch) => branch.stem === 'bends' || branch.stem === 'creaks'); i += 1) night();
  for (const id of ids) does(`as 2 down ${id}`);
  // What the walked-off player left on the pan goes back first.
  for (let i = 0; i < 50 && core.send('as 2 take handful').ok; i += 1);
  does(`as 2 tray ${own.key}`);
  does('as 2 size Gram');
  does('as 2 add pinch');
  core.send('cross'); // only a strain you bred yourself waits for a name
  does('as 2 seal');
  assert.equal(view().naming.open, true);
  assert.equal(room().scale, 2);
  for (const line of ['as 1 add pinch', 'as 1 seal', 'as 1 name Mine', 'as 1 suggest']) does(line, 'Taken');
  does('as 1 closet'); // the others carry on
  does('as 2 phone', 'NameFirst');
  does('as 2 name Big Bud');
  assert.equal(view().naming.open, false);
  assert.equal(room().scale, 0);
});

row('opening a run again keeps who is here and nothing anybody held', () => {
  does('as 2 add pinch');
  does('as 1 sleep');
  const { save } = core.send('save');
  const reply = core.send(`resume ${save}`);
  assert.equal(reply.ok, true, reply.why);
  assert.deepEqual(room().players, [1, 2]);
  assert.deepEqual(room().asleep, []);
  assert.equal(room().scale, 0);
});

if (failed) {
  console.log(`${failed} of the two-player checks failed.`);
  process.exit(1);
}
console.log('Two players in one run: all good.');
