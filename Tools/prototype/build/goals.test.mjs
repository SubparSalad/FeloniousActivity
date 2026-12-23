// The goal strip's line at every step of a first day, played on the real game core.
// The strip is the page's (web/goals.js), but what it says depends only on what the
// core reports, so it can be checked here without a browser.
//
// Usage: node goals.test.mjs <built web folder>

import { pathToFileURL } from 'node:url';
import { resolve } from 'node:path';

const folder = resolve(process.argv[2] || 'Saved/Prototype/web');
const { loadCore } = await import(pathToFileURL(`${folder}/core.js`));
const { nextGoal, rentProgress } = await import(pathToFileURL(`${folder}/goals.js`));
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
