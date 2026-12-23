// The goal strip's line at every step of a first day, played on the real game core.
// The strip is the page's (web/goals.js), but what it says depends only on what the
// core reports, so it can be checked here without a browser.
//
// Usage: node goals.test.mjs <built web folder>

import { pathToFileURL } from 'node:url';
import { resolve } from 'node:path';

const folder = resolve(process.argv[2] || 'Saved/Prototype/web');
const { loadCore } = await import(pathToFileURL(`${folder}/core.js`));
const { canFill, nextGoal, rentProgress, stepDone } = await import(pathToFileURL(`${folder}/goals.js`));
const { countAt } = await import(pathToFileURL(`${folder}/juice.js`));
const core = await loadCore({ engine: process.argv[3] });

let view = {};
const page = { held: '', canAt: 'table', get heldBag() { return page.held.startsWith('bag:') ? Number(page.held.slice(4)) : 0; } };
const ui = () => ({ view, page, core, rules: core.rules });
const take = (reply) => { view = reply.view; return reply; };
const check = (true_, what) => { if (!true_) throw new Error(what); };
function send(command) {
  const reply = take(core.send(command));
  check(reply.ok, `"${command}" was refused: ${reply.why}`);
}
function until(done, what) {
  for (let i = 0; i < 2400; i += 1) {
    if (done()) return;
    take(core.tick(1000));
  }
  throw new Error(`waited 40 minutes for ${what}`);
}
// The strip must say this now: its key, where it points, and words it has to contain.
function says(key, spot = '', thing = '', ...words) {
  const goal = nextGoal(ui());
  const got = `${goal.key} at "${goal.spot}" on "${goal.thing}"`;
  check(goal.key === key && goal.spot === spot && goal.thing === thing, `expected ${key} at "${spot}" on "${thing}", but the strip says ${got}: ${goal.text}`);
  for (const word of words) check(goal.text.includes(word), `"${goal.text}" should mention ${word}`);
  check(goal.text.length <= 46, `"${goal.text}" is too long for one or two lines on a small phone`);
}

const steps = {
  'the first minute leads from the closet to the stash jar'() {
    take(core.newGame({ seed: 7, tester: 'P1', numbers: {} }));
    says('closet', 'closet', 'closet-door');
    send('closet');
    says('soil', 'closet', 'soil');
    page.held = 'soil';
    says('soil', 'closet', 'pot');
    send('soil'); page.held = '';
    says('seed', 'closet', 'seeds');
    page.held = 'seeds';
    says('seed', 'closet', 'pot');
    send('seed'); page.held = '';
    says('stash', 'closet', 'stash');
    send('stash'); page.held = 'stash';
    says('stash', 'table', '');
    page.held = '';
    says('listen');
  },
  'a text, a bag and a sale each get their line'() {
    until(() => view.orders.length > 0, 'the first text');
    const order = view.orders[0];
    const who = core.rules.contacts.find((c) => c.row === order.customer).displayName;
    says('answer', 'table', 'phone', who);
    send('phone'); send(`read ${order.customer}`); send(`accept ${order.id}`);
    says('bag', 'table', 'scale', who, core.clockText(view.orders[0].visitMinute));
    send(`size ${order.package}`);
    send('add handful');
    for (let i = 0; i < 60 && !view.scale.exact; i += 1) {
      const off = view.scale.reading - view.scale.targetGrams;
      send(`${off < 0 ? 'add' : 'take'} ${Math.abs(off) > 1.5 ? 'handful' : Math.abs(off) > 0.25 ? 'pinch' : 'crumb'}`);
    }
    send('seal');
    says('wait', '', '', who);
    until(() => view.door.knocking, 'the knock');
    says('knock', 'door', 'door');
    send('door open');
    says('fetch', 'table', 'bag-1', who);
    page.held = 'bag:1';
    says('hand', 'door', 'gap', who);
    const before = view.jar.cents;
    send('offer 1');
    if (view.door.caller && view.door.caller.status === 'Haggling') {
      says('haggle', 'door');
      send('middle');
    }
    page.held = '';
    check(view.jar.cents > before, 'the sale paid nothing');
    const rent = rentProgress(ui());
    check(rent.text.startsWith(core.moneyText(view.jar.cents).replace(/\.00$/, '')), `the bar says "${rent.text}" with ${view.jar.cents} cents in the jar`);
    check(rent.part > 0 && rent.part <= 1, `the bar is ${rent.part} full`);
  },
  'after the first day it never reads the plant for you'() {
    const allowed = ['answer', 'read', 'bag', 'wait', 'bed', 'rent', 'knock', 'fetch', 'rush', 'hand', 'haggle', 'soil', 'seed', 'clear', 'stash'];
    const seen = new Set();
    while (view.phase === 'awake' && view.clock.day < 6) {
      send('sleep');
      if (view.phase !== 'summary') break;
      send('wake');
      for (let i = 0; i < 620 && view.phase === 'awake'; i += 1) { // until half past eleven at night
        take(core.tick(1000));
        // Nobody waters and every order is turned down, so the quiet lines get their turn too.
        if (view.phone.unread > 0) { send('phone'); for (const thread of view.phone.threads) send(`read ${thread.contact}`); }
        for (const order of view.orders.filter((o) => o.status === 'Texted')) send(`decline ${order.id}`);
        const goal = nextGoal(ui());
        seen.add(goal.key);
        check(allowed.includes(goal.key), `day ${view.clock.day}: the strip says "${goal.text}" (${goal.key})`);
        check(goal.text.length <= 46, `"${goal.text}" is too long`);
      }
    }
    check(view.clock.day >= 5, `the week stopped on day ${view.clock.day}`);
    for (const key of ['rent', 'bed', 'clear']) check(seen.has(key), `a week with a dying plant never showed the "${key}" line`);
  },
  'an order that can\'t be filled is known before it is accepted'() {
    const { packages } = core.rules;
    const order = (id, size, status = 'Texted') => ({ id, package: size, status });
    const room = (grams, { bags = [], orders = [], pan = 0, baggies = 100 } = {}) => ({
      trays: grams.map((g, i) => ({ key: `Tray${i + 1}`, grams: g })),
      scale: { tray: 'Tray1', reading: pan, baggies }, bags: bags.map((size) => ({ size })), orders,
    });
    const fill = (view, size) => canFill(view, packages, order(99, size));
    check(fill(room([8]), 'Quarter'), 'the jar holds a quarter');
    check(!fill(room([5.8]), 'Quarter'), '5.8 g is not a quarter');
    check(fill(room([5.8]), 'Eighth'), 'it is an eighth');
    check(fill(room([5.2], { pan: 1.8 }), 'Quarter'), 'what is on the pan counts');
    check(fill(room([0], { bags: ['Quarter'] }), 'Quarter'), 'a sealed quarter counts');
    check(fill(room([0], { bags: ['Quarter'] }), 'Eighth'), 'a bigger bag can be handed over');
    check(!fill(room([0], { bags: ['Eighth', 'Eighth'] }), 'Quarter'), 'two eighths are not a quarter');
    check(!fill(room([4, 4]), 'Quarter'), 'two trays do not go on the pan together');
    check(fill(room([4, 4], { orders: [order(1, 'Eighth', 'Accepted')] }), 'Eighth'), 'one eighth from each tray');
    check(!fill(room([8], { orders: [order(1, 'Quarter', 'Accepted')] }), 'Eighth'), 'the quarter is promised already');
    check(!fill(room([13.2], { orders: [order(1, 'Quarter', 'AtDoor')] }), 'Quarter'), '13.2 g is not two quarters');
    check(fill(room([0], { bags: ['Eighth', 'Quarter'], orders: [order(1, 'Eighth', 'Haggling')] }), 'Quarter'), 'the small bag goes to the small order');
    check(fill(room([8], { orders: [order(1, 'Quarter', 'Texted')] }), 'Quarter'), 'a text not answered takes nothing');
    check(!fill(room([8], { baggies: 0 }), 'Quarter'), 'buds with no baggie can\'t be sold');
    // A promise nobody can keep doesn't stand in the way of one that can be kept.
    check(fill(room([1], { bags: ['Eighth', 'Eighth'], orders: [order(1, 'Quarter', 'Accepted')] }), 'Eighth'), 'a bag for this one is on the table, whatever else was promised');
    check(!fill(room([1], { bags: ['Eighth'], orders: [order(1, 'Quarter', 'Accepted'), order(2, 'Eighth', 'Accepted')] }), 'Eighth'), 'the only eighth is promised');
    check(!fill(room([7], { orders: [order(1, 'Eighth', 'Accepted')] }), 'Quarter'), 'a yes to this one would break a promise that can be kept');
    // A quarter on offer for an eighth is as good as gone, and so is the order it is haggled for.
    const haggle = (sizes) => ({ ...room([0], { orders: [order(1, 'Eighth', 'Haggling')] }),
      bags: sizes.map((size, i) => ({ number: i + 1, size })), door: { caller: { status: 'Haggling', order: 1, bag: 1 } } });
    check(!fill(haggle(['Quarter', 'Eighth']), 'Quarter'), 'the quarter on offer can\'t be promised again');
    check(fill(haggle(['Quarter', 'Eighth']), 'Eighth'), 'the eighth left over still can');
    // And on the real core: the jar covers the first quarter, and not an eighth on top of it.
    take(core.newGame({ seed: 7, tester: 'P1', numbers: {} }));
    send('closet');
    until(() => view.orders.length > 0, 'the first text');
    const first = view.orders[0];
    check(canFill(view, packages, first), 'the first order can be filled from the jar');
    send('phone'); send(`read ${first.customer}`); send(`accept ${first.id}`);
    check(!canFill(view, packages, order(99, 'Eighth')), 'the jar is spoken for');
  },
  'the strip never asks for a bag that can\'t be made'() {
    const names = core.rules.contacts.map((c) => c.row);
    const order = (id, size, status = 'Accepted', minute = 1440 + 1100 + id) => ({ id, package: size, status, customer: names[id % 2], visitMinute: minute });
    const day2 = (change) => ({ ...ui(), view: { ...view, clock: { ...view.clock, day: 2 }, closet: { opened: true }, orders: [], bags: [], trays: [],
      pot: { ...view.pot, soil: true, planted: true, stage: 'Vegetative' }, phone: { ...view.phone, unread: 0 }, mattress: { lit: false }, ...change } });
    const at = (caller) => ({ open: true, knocking: false, caller: { customer: names[0], order: 9, status: 'AtDoor', ...caller } });
    const tray = (grams, where = 'table') => ({ key: 'Tray1', kind: 'stash', product: 'x', grams, where });
    const bag = (number, size) => ({ number, size, product: 'x' });
    const say = (change, key, thing, ...words) => {
      const goal = nextGoal(day2(change));
      check(goal.key === key && goal.thing === thing, `"${goal.text}" (${goal.key}, ${goal.thing}), expected ${key}, ${thing || 'nothing to touch'}`);
      for (const word of words) check(goal.text.includes(word), `"${goal.text}" does not say "${word}"`);
      check(goal.text.length <= 46, `"${goal.text}" is too long`);
    };
    say({ trays: [tray(8)], orders: [order(1, 'Eighth')] }, 'bag', 'scale', 'eighth');
    say({ trays: [tray(8, 'closet')], orders: [order(1, 'Eighth')] }, 'stash', 'stash', 'Carry');
    say({ trays: [tray(1)], bags: [bag(1, 'Quarter')], orders: [order(1, 'Eighth')] }, 'wait', '', 'Hand', 'quarter');
    say({ trays: [tray(1)], orders: [order(1, 'Eighth')] }, 'wait', '', 'Not enough bud');
    say({ trays: [tray(1)], orders: [order(1, 'Eighth'), order(2, 'Gram')] }, 'bag', 'scale', 'gram');
    // The quarter is for the customer who asked for one, so there is nothing for the first.
    say({ trays: [tray(1)], bags: [bag(1, 'Quarter')], orders: [order(1, 'Eighth'), order(2, 'Quarter')] }, 'wait', '', 'comes at');
    // And at the open door.
    say({ trays: [tray(8)], door: at({ package: 'Eighth' }) }, 'rush', 'scale', 'Weigh an eighth');
    say({ trays: [tray(1)], bags: [bag(1, 'Quarter')], door: at({ package: 'Eighth' }) }, 'fetch', 'bag-1', 'Take a quarter');
    say({ trays: [tray(1)], bags: [bag(1, 'Eighth')], door: at({ package: 'Quarter' }) }, 'short', 'door', 'nothing to sell');
    page.held = 'bag:1';
    say({ trays: [tray(1)], bags: [bag(1, 'Quarter')], door: at({ package: 'Eighth' }) }, 'hand', 'gap', 'Hand');
    page.held = '';
    // Rent that is in the jar is not asked for.
    const paid = { jar: { cents: view.rent.cents } };
    say(paid, 'rent', '', 'covered');
    say({ jar: { cents: 0 } }, 'rent', '', 'rent by');
  },
  'the page is told which bag is being haggled over'() {
    take(core.newGame({ seed: 7, tester: 'P1', numbers: {} }));
    send('closet'); send('stash');
    until(() => view.orders.length > 0, 'the first text');
    const first = view.orders[0];
    send('phone'); send(`read ${first.customer}`); send(`accept ${first.id}`);
    send('size Quarter');
    for (let i = 0; i < 200 && view.scale.reading < view.scale.targetGrams - 0.05; i += 1) send(view.scale.targetGrams - view.scale.reading > 1 ? 'add pinch' : 'add crumb');
    send('seal');
    until(() => view.door.knocking, 'the knock');
    send('door open'); send(`offer ${view.bags[0].number}`);
    check(view.door.caller && view.door.caller.status === 'Haggling', `the caller haggles (${view.door.caller && view.door.caller.status})`);
    check(view.door.caller.bag === view.bags[0].number, `the bag on offer is named (${view.door.caller.bag})`);
  },
  'an empty seed packet is said, not left to be found'() {
    take(core.newGame({ seed: 7, tester: 'P1', numbers: {} }));
    send('closet');
    const day2 = { ...view, clock: { ...view.clock, day: 2 }, orders: [], trays: [], bags: [], mattress: { ...view.mattress, lit: false }, pot: { ...view.pot, soil: true, planted: false, seeds: 0, stage: 'Seed' } };
    const said = nextGoal({ ...ui(), view: day2 });
    check(said.key === 'noseeds' && said.text === 'No seeds left to plant', `the strip says "${said.text}"`);
    check(!stepDone('noseeds', 'bed'), 'waiting is never a finished step');
    const due = { ...day2, jar: { cents: 0 }, rent: { ...day2.rent, daysUntil: 1 } };
    check(nextGoal({ ...ui(), view: due }).text === 'Rent is due tomorrow', 'a rent still to make is not hidden by the empty packet');
    check(nextGoal({ ...ui(), view: { ...due, jar: { cents: due.rent.cents } } }).key === 'noseeds', 'a covered rent leaves room for the packet');
    const more = nextGoal({ ...ui(), view: { ...day2, pot: { ...day2.pot, seeds: 1 } } });
    check(more.key === 'seed', `with a seed left the strip says "${more.text}"`);
  },
  'somebody waiting with the pan short and no more on the table: the stash jar comes over first'() {
    take(core.newGame({ seed: 7, tester: 'P1', numbers: {} }));
    send('closet');
    const jar = { key: 'stash', kind: 'stash', where: 'closet', grams: 8, product: '' };
    const caller = { customer: 'Lenny', package: 'Quarter', status: 'AtDoor' };
    const tray = { key: 'Tray1', kind: 'harvest', where: 'table', grams: 0, product: '' }; // all of it is on the pan
    const waiting = { ...view, bags: [], orders: [{ id: 1, ...caller, visitMinute: 0 }], door: { ...view.door, caller }, trays: [jar, tray] };
    const said = (reading) => nextGoal({ ...ui(), view: { ...waiting, scale: { ...view.scale, tray: 'Tray1', reading } } }).key;
    check(said(0) === 'stash', `with an empty pan the strip says ${said(0)}`);
    check(said(2) === 'stash', `with 2 g of a quarter on the pan it says ${said(2)}`);
    check(said(8.9) === 'rush', `with a quarter already on the pan it says ${said(8.9)}`);
  },
  'a tick is for a step you finished, never for something that came up'() {
    for (const [from, to] of [['closet', 'soil'], ['soil', 'seed'], ['seed', 'stash'], ['stash', 'listen'], ['answer', 'bag'], ['bag', 'wait'],
      ['knock', 'fetch'], ['knock', 'rush'], ['rush', 'fetch'], ['fetch', 'hand'], ['hand', 'rent'], ['hand', 'bed'], ['water', 'listen'], ['read', 'bag']]) {
      check(stepDone(from, to), `${from} to ${to} should be ticked off`);
    }
    for (const [from, to] of [['bag', 'knock'], ['wait', 'knock'], ['listen', 'answer'], ['rent', 'read'], ['fetch', 'haggle'], ['rent', 'clear'],
      ['wait', 'bed'], ['rent', 'bed'], ['listen', 'rent'], ['bag', 'rush'], ['wait', 'fetch'], ['bag', 'bag'], ['', 'closet'], ['bed', '']]) {
      check(!stepDone(from, to), `${from || 'nothing'} to ${to || 'nothing'} is not a finished step`);
    }
    // Shutting the door on somebody, or losing them over the price, finishes nothing.
    for (const from of ['rush', 'fetch', 'hand', 'haggle', 'short']) check(!stepDone(from, 'rent', true), `a caller turned away at "${from}" is not a finished step`);
  },
  'cash counts up without going back, and ends on the exact sum'() {
    for (const [from, to] of [[0, 4000], [12550, 16550], [0, 250], [9999, 10000], [500, 500], [7000, 3000]]) {
      check(countAt(from, to, 0) === from && countAt(from, to, -1) === from, `a count from ${from} starts there`);
      check(countAt(from, to, 1) === to && countAt(from, to, 3) === to, `a count to ${to} ends there`);
      let last = from;
      for (let i = 1; i <= 60; i += 1) {
        const now = countAt(from, to, i / 60);
        check(Number.isInteger(now), `${from} to ${to}: ${now} is not whole cents`);
        check(to >= from ? now >= last && now <= to : now <= last && now >= to, `${from} to ${to} went from ${last} to ${now}`);
        last = now;
      }
    }
    // A sale's worth of cash steps in whole dollars, so the cents don't flicker.
    for (let i = 1; i < 30; i += 1) check(countAt(2000, 6000, i / 30) % 100 === 0, 'a big sum counts in whole dollars');
    // While the count runs, the words follow the sum on the strip, and the bar the jar.
    const sums = { view: { jar: { cents: 9000 }, rent: { cents: 8000 } }, core };
    check(rentProgress(sums, 7000).text.includes('of') && !rentProgress(sums, 7000).made, 'the rent is not covered until the count gets there');
    check(rentProgress(sums, 7000).part === 1, 'the bar shows the jar itself');
    check(rentProgress(sums).made && rentProgress(sums).text.includes('rent covered'), 'the rent is covered once it is');
  },
};

let failed = 0;
for (const [name, play] of Object.entries(steps)) {
  try {
    play();
    console.log(`  ✓ ${name}`);
  } catch (error) {
    failed += 1;
    console.log(`  ✗ ${name}\n      ${error.message}`);
  }
}
process.exit(failed ? 1 : 0);
