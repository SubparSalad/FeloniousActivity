// Cuts of a trim stopped half way belong to one plant (web/trim.js). With friends, someone
// else can harvest or clear that plant and sow the next one, and this window's trim screen
// is never told. The game is the real core; the page is just enough to build the screen.
//
// Usage: node trimcuts.test.mjs <built web folder>

import { pathToFileURL } from 'node:url';
import { resolve } from 'node:path';
import assert from 'node:assert/strict';

const folder = resolve(process.argv[2] || 'Saved/Prototype/web');
const web = (name) => import(pathToFileURL(`${folder}/${name}`));
const { loadCore } = await web('core.js');
const core = await loadCore({ engine: process.argv[3] });

// The page: elements that take what they're given, a store, and a clock the test moves.
const element = () => {
  const inside = new Map();
  return {
    listeners: {},
    firstElementChild: { setAttribute() {} },
    setAttribute() {},
    addEventListener(type, run) { this.listeners[type] = run; },
    querySelector(what) { if (!inside.has(what)) inside.set(what, element()); return inside.get(what); },
  };
};
const kept = new Map();
Object.defineProperty(globalThis, 'localStorage', {
  configurable: true,
  value: { getItem: (key) => kept.get(key) ?? null, setItem: (key, value) => kept.set(key, value), removeItem: (key) => kept.delete(key) },
});
globalThis.document = { createElement: element };
globalThis.requestAnimationFrame = () => 1;
globalThis.cancelAnimationFrame = () => {};
let clock = 0;
performance.now = () => clock;

const { createTrim } = await web('trim.js');

let view = {};
const take = (reply) => { view = reply.view; return reply; };
function send(command) {
  const reply = take(core.send(command));
  assert.ok(reply.ok, `"${command}" was refused: ${reply.why}`);
}
function newRun(seed = 7) {
  if (seed === 7) kept.clear();
  take(core.newGame({ seed, tester: 'P1', numbers: {} }));
  for (const line of ['closet', 'soil', 'seed']) send(line);
}
// Days with one watering each, until the plant can be cut.
function grow() {
  for (let days = 0; days < 30 && view.pot.harvest === 'no'; days += 1) {
    for (let i = 0; i < 40 && view.pot.soilWater < 0.6; i += 1) { send('pour 250'); take(core.tick(250)); }
    send('pour end');
    send(`lamp ${(view.pot.heightCm + core.rules.lamp.bestGapCm).toFixed(1)}`);
    send('lamp end');
    send('sleep');
    if (view.phase === 'summary') send('wake');
  }
  assert.notEqual(view.pot.harvest, 'no', 'the plant never got there');
}

const window_ = () => createTrim({ send: (line) => take(core.send(line)), sound() {}, buzz() {}, refuse() {}, harvested() {} });
const open = (screen) => screen.opened({ view, core, rules: core.rules });
function snip(screen) {
  clock += 1000; // past the pause between two leaves
  screen.el.listeners.pointerdown({ target: { closest: () => null }, preventDefault() {} });
}
// Cut two leaves of the plant in the pot, then press Stop.
function trimHalfWay(screen) {
  send('cut');
  open(screen);
  snip(screen);
  snip(screen);
  screen.closed();
  send('trim cancel');
  assert.equal(screen.state.cuts, 2);
}
// How many cuts a window shows as already made when it opens the trim.
function cutsAtOpening(screen) {
  send('cut');
  open(screen);
  const { cuts } = screen.state;
  screen.closed();
  send('trim cancel');
  return cuts;
}
// Somebody else's window trims the plant to the end. Nothing of ours is called.
function friendHarvests() {
  send('cut');
  for (let i = 0; i < 40; i += 1) take(core.tick(250));
  send('trim 8 8');
  assert.equal(view.pot.planted, false, 'the friend took the harvest');
}
function friendSows() {
  if (view.can.soil === '') send('soil');
  send('seed');
  grow();
}

const steps = {
  'the same plant keeps its cuts, also after the page was closed'() {
    newRun();
    grow();
    const mine = window_();
    trimHalfWay(mine);
    assert.equal(cutsAtOpening(mine), 2, 'the same window');
    assert.equal(cutsAtOpening(window_()), 2, 'the page opened again');
  },
  'a friend harvests it and sows again: the new plant starts uncut'() {
    newRun();
    grow();
    const mine = window_();
    trimHalfWay(mine);
    friendHarvests();
    friendSows();
    assert.equal(cutsAtOpening(window_()), 0, 'the page opened again');
    assert.equal(cutsAtOpening(mine), 0, 'the window that made the cuts');
  },
  'a later run that another window started: its first plant starts uncut'() {
    newRun();
    grow();
    trimHalfWay(window_());
    newRun(8); // what this window kept stays
    grow();
    assert.equal(cutsAtOpening(window_()), 0);
  },
  'it dies, a friend clears the pot and sows again: the new plant starts uncut'() {
    newRun();
    grow();
    const mine = window_();
    trimHalfWay(mine);
    for (let days = 0; days < 30 && view.pot.stage !== 'Dead'; days += 1) {
      send('sleep');
      if (view.phase === 'summary') send('wake');
    }
    assert.equal(view.pot.stage, 'Dead', 'an unwatered plant dies');
    send('clear');
    friendSows();
    assert.equal(cutsAtOpening(mine), 0);
  },
};

let failed = 0;
for (const [name, play] of Object.entries(steps)) {
  try {
    play();
    console.log(`  ✓ ${name}`);
  } catch (error) {
    failed += 1;
    console.log(`  ✗ ${name}\n      ${String(error.message).split('\n').slice(0, 8).join('\n      ')}`);
  }
}
process.exit(failed ? 1 : 0);
