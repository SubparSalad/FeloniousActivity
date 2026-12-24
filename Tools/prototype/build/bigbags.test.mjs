// Regulars order bigger bags, on the page: the text that asks for one, what the bag costs, which
// sizes the scale and the price page offer, and what the goal strip puts in somebody's hand
// (docs/proposals/lamps-and-gear.md, build step 3; the rule itself is tested in
// Plugins/FeloniousSim/Tests).
//
// A robot plays careful weeks until Lenny asks for a half.
//
// Usage: node bigbags.test.mjs [web folder]

import { strict as assert } from 'node:assert';
import { resolve } from 'node:path';
import { pathToFileURL } from 'node:url';
import { Robot, open } from './robot.mjs';

const folder = resolve(process.argv[2] || 'Tools/prototype/web');
const { canFill, sizesShown, waysToFill } = await import(pathToFileURL(`${folder}/goals.js`));

const played = await open(folder, 'sim.mjs');
const rules = JSON.parse(played('rules'));
const robot = new Robot(played, { style: 'Careful', seed: 1, days: 30, reopen: [] });
// A step up needs bags left over after day 15: this player waits for the weight of an amber bud.
robot.style = { ...robot.style, amber: 0.4 };
const send = robot.send.bind(robot);
const orders = new Map(); // order number -> what the phone showed when it came
let first = null; // the run as Lenny's first half came
robot.send = (line) => {
  const reply = send(line);
  for (const thread of robot.view.phone?.threads || []) {
    for (const entry of thread.entries) {
      if (!entry.order || orders.has(entry.order.id)) continue;
      orders.set(entry.order.id, { ...entry.order, contact: thread.contact, row: entry.line.row, day: robot.view.clock.day, price: robot.view.phone.priceCents });
      if (entry.order.package === 'Half' && !first) first = structuredClone(robot.view);
    }
  }
  return reply;
};
robot.play();

const size = (row) => rules.packages.find((p) => p.row === row);
const asked = [...orders.values()];
const half = asked.find((order) => order.package === 'Half');
const names = (view) => sizesShown(view, rules.packages).map((p) => p.row);
const nothing = { scale: { size: 'Eighth', reading: 0, baggies: 9 }, bags: [], orders: [], trays: [], phone: { threads: [] } };
const bagOf = (row, number = 1) => ({ number, size: row, product: 'Bud', grams: size(row).grams, moldy: false });

const tests = {
  'Nobody asks for more than their usual before day 15'() {
    const usual = { Lenny: 'Quarter', Kai: 'Eighth', Nadia: 'Eighth' };
    for (const order of asked.filter((one) => one.day < 15)) assert.equal(order.package, usual[order.contact], `${order.contact} on day ${order.day}`);
  },
  'The first text for a bigger size is the one written for it'() {
    assert.ok(half, 'somebody asked for a half by day 30');
    assert.equal(half.contact, 'Lenny');
    assert.match(half.row, /^Lenny_OrderStepUp_Half_/);
    const quarter = asked.find((order) => order.contact !== 'Lenny' && order.package === 'Quarter');
    assert.match(quarter.row, /_OrderStepUp_Quarter_/);
  },
  'A half goes at 60 percent of your price a gram'() {
    assert.equal(half.bagPriceCents, Math.round((half.price * 0.6 * 14) / 100) * 100);
    assert.equal(size('Half').share, 0.6);
    assert.equal(size('Half').bagCents[half.price], half.bagPriceCents, 'the price page says what the order says');
    assert.equal(size('Ounce').share, 0.5);
    for (const row of ['Gram', 'Eighth', 'Quarter']) assert.equal(size(row).share, 1, row);
  },
  'A half and an ounce show only once somebody has asked for them'() {
    assert.deepEqual(names(nothing), ['Gram', 'Eighth', 'Quarter']);
    assert.deepEqual(names({ ...nothing, bags: [bagOf('Ounce')] }), ['Gram', 'Eighth', 'Quarter', 'Ounce']);
    assert.ok(names(first).includes('Half'), 'the text is in');
    assert.ok(!names(first).includes('Ounce'), 'nobody has asked for an ounce');
    const later = { ...nothing, phone: { threads: [{ entries: [{ order: { package: 'Half' } }] }] } };
    assert.ok(names(later).includes('Half'), 'it stays once they have asked');
  },
  'Nobody is told to hand over more than twice what was asked for'() {
    const way = (bags, want) => waysToFill({ ...nothing, bags }, rules.packages, [{ id: 1, package: want }]).get(1);
    assert.equal(way([bagOf('Half')], 'Quarter').bigger.size, 'Half');
    assert.equal(way([bagOf('Ounce')], 'Eighth'), undefined);
    assert.equal(way([bagOf('Ounce')], 'Quarter'), undefined);
    assert.equal(way([bagOf('Ounce'), bagOf('Quarter', 2)], 'Eighth').bigger.size, 'Quarter');
    assert.equal(canFill({ ...nothing, door: {}, bags: [bagOf('Ounce')] }, rules.packages, { id: 1, package: 'Eighth' }), false);
  },
};

let failed = 0;
for (const [name, test] of Object.entries(tests)) {
  try {
    test();
  } catch (error) {
    failed += 1;
    console.error(`FAIL ${name}: ${error.message}`);
  }
}
console.log(failed ? `${failed} of ${Object.keys(tests).length} bigger bag checks failed` : `Bigger bags: ${Object.keys(tests).length} checks passed.`);
process.exit(failed ? 1 : 0);
